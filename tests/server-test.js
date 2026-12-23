// The real servers and the real sketch on a fake board, without a serial port. npm test
const assert = require('assert')
const fs = require('fs')
const os = require('os')
const path = require('path')
const { Duplex } = require('stream')
const { execFileSync, spawn } = require('child_process')
const { describe, it, before, after, afterEach } = require('node:test')
const { io } = require('socket.io-client')

const root = path.join(__dirname, '..')
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'arm-'))
process.env.COORDINATE_FILE = path.join(tmp, 'coordinate.txt')
process.env.VISION_PROGRAM = path.join(tmp, 'vision')
const direct = require('../communication')
const vision = require('../communication _Copy')

const wait = ms => new Promise(r => setTimeout(r, ms))
// The vision program: writes text after some ms and keeps its window open
const visionWrites = (text, ms) => fs.writeFileSync(process.env.VISION_PROGRAM,
	`#!/bin/sh\nsleep ${ms / 1000}\nprintf '%s' '${text}' > '${process.env.COORDINATE_FILE}'\nexec sleep 3\n`, { mode: 0o755 })

let arm, board, base, clients = []

// The program of the sketch behind something that looks like a serial port
function openBoard() {
	const child = spawn(path.join(tmp, 'board'))
	board = { child, moving: false, received: '', states: [] }
	const me = board
	const port = new Duplex({
		read() {},
		write(data, encoding, done) { me.received += data; child.stdin.write(data, done) },
	})
	port.isOpen = true
	child.stdin.on('error', () => {})
	child.stdout.on('data', d => port.push(d))
	child.stderr.on('data', d => String(d).trim().split('\n').forEach(s => { me.moving = s === 'moving'; me.states.push(s) }))
	child.on('exit', () => { port.isOpen = false; port.destroy() })
	return port
}

async function start(kind) {
	arm = kind({ password: 'only for the tests', openPort: openBoard })
	await new Promise(r => arm.server.listen(0, '127.0.0.1', r))
	base = 'http://127.0.0.1:' + arm.server.address().port
	await wait(100)
}

async function login(password) {
	const answer = await fetch(base + '/login', { method: 'POST', redirect: 'manual', body: new URLSearchParams({ password: password || 'only for the tests' }) })
	return { status: answer.status, cookie: (answer.headers.getSetCookie()[0] || '').split(';')[0] }
}

// A page: logs in, connects and says that it is alive
async function page(extraHeaders) {
	const cookie = extraHeaders ? '' : (await login()).cookie
	const socket = io(base, { extraHeaders: extraHeaders || { cookie }, transports: ['websocket'], reconnection: false })
	clients.push(socket)
	socket.texts = []
	socket.on('chat message', t => socket.texts.push(t))
	await new Promise((resolve, reject) => { socket.on('connect', resolve); socket.on('connect_error', () => reject(new Error('refused'))) })
	socket.timer = setInterval(() => socket.emit('alive'), 200)
	return socket
}

describe('servers of the arm', function () {
	before(function () {
		const build = (sketch, file) => execFileSync('c++', ['-std=c++11', '-DSKETCH="' + path.join(root, sketch) + '"', '-DACTUATOR=1',
			'-I' + path.join(__dirname, 'fake'), '-I' + path.join(root, 'ArmSafety'), path.join(__dirname, 'board.cpp'),
			path.join(root, 'ArmSafety/ArmSafety.cpp'), '-o', path.join(tmp, file)])
		build('second_deliverable/second_deliverable.ino', 'board')
	})
	afterEach(function () {
		clients.forEach(c => { clearInterval(c.timer); c.close() })
		clients = []
		if (arm) arm.close()
		if (board) board.child.kill()
	})
	after(() => fs.rmSync(tmp, { recursive: true, force: true }))

	it('does not start without a password', function () {
		assert.throws(() => direct({ password: '', openPort: openBoard }), /ARM_PASSWORD/)
		board = arm = null
	})

	it('refuses the page and the commands without the login', async function () {
		await start(vision)
		assert.ok(!(await (await fetch(base + '/')).text()).includes('RIGHT'))
		assert.strictEqual((await login('wrong')).status, 401)
		await assert.rejects(page({}))
		await assert.rejects(page({ cookie: 'arm=' + '0'.repeat(64) }))
		// With the cookie of the user, but from the page of another site
		await assert.rejects(page({ cookie: (await login()).cookie, origin: 'http://other.example' }))
		const { cookie } = await login()
		assert.ok((await (await fetch(base + '/', { headers: { cookie } })).text()).includes('RIGHT'))
		for (let i = 0; i < 10; i++) await login('wrong')
		assert.strictEqual((await login('wrong')).status, 429)
	})

	it('OFF stops and moves nothing, also without the login', async function () {
		visionWrites('90split60', 100)
		await start(vision)
		const user = await page()
		user.emit('chat message', 'a')
		await wait(1500)
		assert.deepStrictEqual(board.states, []) // it was starting the arm
		user.emit('chat message', '0')
		await wait(900)
		assert.strictEqual(board.moving, true)
		user.emit('chat message', 'a')
		await wait(100)
		assert.strictEqual(board.moving, false)
		user.emit('chat message', '0')
		await wait(900)
		assert.strictEqual(board.moving, true)
		await fetch(base + '/stop', { method: 'POST' })
		await wait(100)
		assert.strictEqual(board.moving, false)
	})

	it('OFF while the vision program works cancels the move', async function () {
		visionWrites('90split60', 600)
		await start(vision)
		const user = await page()
		user.emit('chat message', '0')
		await wait(200)
		user.emit('chat message', 'a')
		await wait(1500)
		assert.deepStrictEqual(board.states, [])
		assert.ok(!board.received.includes('split'))
	})

	it('LEFT is refused by the final sketch, it was turning right', async function () {
		await start(vision)
		const user = await page()
		user.emit('chat message', '1')
		await wait(500)
		assert.deepStrictEqual(board.states, [])
		assert.ok(user.texts.includes('This button is not available'))
	})

	it('old or wrong coordinates are never sent', async function () {
		fs.writeFileSync(process.env.COORDINATE_FILE, '90split60')
		visionWrites('90split', 100)
		await start(vision)
		const user = await page()
		user.emit('chat message', '0')
		await wait(5600)
		assert.deepStrictEqual(board.states, [])
		assert.ok(user.texts.some(t => t.includes('did not write good coordinates')))
	})

	it('closed page, blocked page and other users', async function () {
		visionWrites('200split60', 50)
		await start(vision)
		let user = await page()
		const other = await page()
		user.emit('chat message', '0')
		await wait(700)
		assert.strictEqual(board.moving, true)
		user.close()
		await wait(150)
		assert.strictEqual(board.moving, false)
		user = await page()
		user.emit('chat message', '0')
		await wait(700)
		assert.strictEqual(board.moving, true)
		clearInterval(user.timer) // the page is open but blocked
		await wait(1500)
		assert.strictEqual(board.moving, false)
		// Everybody logged in can stop, and a click of another page never starts a second move
		user = await page()
		user.emit('chat message', '0')
		await wait(700)
		assert.strictEqual(board.moving, true)
		other.emit('chat message', '0')
		await wait(150)
		assert.strictEqual(board.moving, false)
	})

	it('a server that stops answering stops the arm', async function () {
		visionWrites('200split60', 50)
		await start(vision)
		const user = await page()
		user.emit('chat message', '0')
		await wait(700)
		assert.strictEqual(board.moving, true)
		// Blocks the server like a crash: no 'k' and no 'a'. The board has its own process
		const end = Date.now() + 1600
		while (Date.now() < end);
		await wait(50)
		assert.deepStrictEqual(board.states.slice(0, 2), ['moving', 'still'])
		await wait(1500)
		assert.strictEqual(board.moving, false)
	})

	it('the arm unplugged is shown and the server stays alive', async function () {
		await start(vision)
		const user = await page()
		board.child.kill()
		await wait(200)
		assert.ok(user.texts.some(t => t.includes('disconnected')))
		user.emit('chat message', 'r')
		await wait(100)
		assert.ok(user.texts.some(t => t.includes('not connected')))
		assert.strictEqual((await fetch(base + '/')).status, 200)
	})

	it('communication.js sends the click with the safety link', async function () {
		await start(direct)
		const user = await page()
		user.emit('chat message', 'r') // the final sketch retracts 1 second
		await wait(500)
		assert.strictEqual(board.moving, true)
		await wait(900)
		assert.strictEqual(board.moving, false)
		assert.ok(user.texts.some(t => t.includes('DONE')))
		user.emit('chat message', '0; rm')
		await wait(300)
		assert.ok(!board.received.includes('rm'))
	})
})
