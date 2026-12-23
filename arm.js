// Common part of the two servers: login, page, serial port and safety link with the arm.
// The Arduino stops when it does not receive 'k' for 1 second. We send it only during a move,
// and only while the page that started the move still answers. So a closed page, a lost wifi
// or a server that stops also stop the arm. See ArmSafety/ArmSafety.h
const crypto = require('crypto')
const http = require('http')
const path = require('path')
const express = require('express')
const { rateLimit } = require('express-rate-limit')
const { Server } = require('socket.io')

const KEEP_ALIVE = 200               // ms between two 'k'
const PAGE_TIMEOUT = 1000            // ms without news of the page
const MOVE_TIMEOUT = 90 * 1000       // ms, longer than the complete sequence of the arm
const SESSION_TIME = 8 * 3600 * 1000 // ms

const hash = text => crypto.createHash('sha256').update(text).digest()

// openPort() returns the serial port, moves(msg, arm) starts a command of the page
function createArm(options) {
	const password = options.password
	if (!password) throw new Error('Set ARM_PASSWORD before starting, see README.md')

	const app = express()
	const server = http.createServer(app)
	const sessions = new Map()       // hash of the cookie -> end of the session
	let owner = null                 // socket that started the move, null when the arm is off
	let ownerAt = 0                  // last news of its page
	let startedAt = 0
	let moveId = 0                   // changes at each stop, so a move being prepared is forgotten
	let port = null

	function loggedIn(req) {
		const cookie = /(?:^|;\s*)arm=([0-9a-f]{64})/.exec(req.headers.cookie || '')
		const end = cookie && sessions.get(hash(cookie[1]).toString('hex'))
		return !!end && end > Date.now()
	}

	const io = new Server(server, {
		// The page of another site can open a websocket with the cookie of the user, so its address is checked
		allowRequest: function (req, callback) {
			let same = false
			try { same = new URL(req.headers.origin || 'http://' + req.headers.host).host === req.headers.host } catch (e) {}
			callback(null, same && loggedIn(req))
		}
	})
	const show = text => { console.log(text); io.emit('chat message', text) }

	// Writes only on an open port. A write that fails stops the arm, because no 'k' follows
	function write(text) {
		if (!port || !port.isOpen) return false
		port.write(text, function (err) { if (err) stop('the serial port has an error: ' + err.message) })
		return true
	}

	// Always possible, for everybody and in every state
	function stop(reason) {
		moveId++
		owner = null // no more 'k': the arm stops even when the next line is lost
		if (port && port.isOpen) port.write('a', function () {})
		show('STOP: ' + reason)
	}

	const arm = {
		app, server, io, stop, show,
		// True while the same move is wanted. Used by the programs that prepare a move for some seconds
		isCurrent: id => id === moveId && owner !== null,
		// Sends one command. The 'k' comes first, the arm refuses a command without it
		send: function (id, command) {
			if (!arm.isCurrent(id)) return
			if (!write('k' + command + '\n')) stop('the arm is not connected')
		}
	}

	const keepAlive = setInterval(function () {
		if (!owner) return
		const now = Date.now()
		if (now - ownerAt > PAGE_TIMEOUT) return stop('the page does not answer')
		if (now - startedAt > MOVE_TIMEOUT) return stop('the move is too long')
		if (!write('k')) stop('the arm is not connected')
	}, KEEP_ALIVE)

	// The messages of the arm
	let received = ''
	function onData(data) {
		received = (received + data).slice(-1000)
		const lines = received.split('\n')
		received = lines.pop()
		lines.map(line => line.trim()).filter(Boolean).forEach(function (line) {
			show('The arm says: ' + line)
			// The arm is off after these messages, READY means that the board restarted
			if (/^(DONE|STOPPED|REFUSED|READY)/.test(line)) { moveId++; owner = null }
		})
	}
	// Without a port the server still works and shows it, it tries again every 5 seconds
	function openPort() {
		port = options.openPort()
		port.on('open', () => show('The arm is connected'))
		port.on('data', onData)
		port.on('error', err => stop('serial port: ' + err.message))
		port.on('close', () => stop('the arm is disconnected'))
	}
	openPort()
	const reconnect = setInterval(function () {
		if (port.isOpen || port.opening) return
		port.removeAllListeners()
		port.on('error', function () {})
		openPort()
	}, 5000)
	arm.close = function () {
		clearInterval(keepAlive)
		clearInterval(reconnect)
		io.close()
	}

	app.use(function (req, res, next) {
		// Another site can not put the buttons in its page
		res.set('Content-Security-Policy', "frame-ancestors 'none'")
		res.set('X-Content-Type-Options', 'nosniff')
		next()
	})
	// Works without the login: stopping is never dangerous
	app.post('/stop', function (req, res) {
		stop('OFF without login')
		res.type('text').send('The arm is off')
	})
	app.use(express.static(path.join(__dirname, 'src'), { index: false }))
	app.get('/', (req, res) => res.sendFile(path.join(__dirname, loggedIn(req) ? 'index2.html' : 'login.html')))
	app.post('/login', rateLimit({ windowMs: 60 * 1000, limit: 10, skipSuccessfulRequests: true }),
		express.urlencoded({ extended: false, limit: '1kb' }), function (req, res) {
			const sent = req.body && typeof req.body.password === 'string' ? req.body.password : ''
			// Same time for a good or a wrong password
			if (!crypto.timingSafeEqual(hash(sent), hash(password))) return res.status(401).sendFile(path.join(__dirname, 'login.html'))
			const token = crypto.randomBytes(32).toString('hex')
			sessions.forEach((end, key) => { if (end < Date.now()) sessions.delete(key) })
			sessions.set(hash(token).toString('hex'), Date.now() + SESSION_TIME)
			res.cookie('arm', token, { httpOnly: true, sameSite: 'strict', maxAge: SESSION_TIME })
			res.redirect(303, '/')
		})

	io.on('connection', function (socket) {
		console.log('a user connected')
		socket.on('disconnect', () => { if (socket === owner) stop('the page was closed') })
		// The page sends it several times per second
		socket.on('alive', () => { if (socket === owner) ownerAt = Date.now() })
		socket.on('chat message', function (msg) {
			msg = String(msg)
			if (msg === 'a' || msg === '20') return stop('OFF')
			// Any click during a move is a stop, it never starts a second one
			if (owner) return stop('a second command was sent during a move')
			if (!options.commands.includes(msg)) return socket.emit('chat message', 'This button is not available')
			owner = socket
			ownerAt = startedAt = Date.now()
			show('Command ' + msg)
			options.move(msg, ++moveId, arm)
		})
	})
	return arm
}

// The real port. serialport is loaded here, the tests do not need it
function openSerialPort() {
	const { SerialPort } = require('serialport')
	return new SerialPort({ path: process.env.ARM_PORT || 'COM4', baudRate: 9600 })
}

function listen(arm) {
	// Only this computer. Set HOST=0.0.0.0 to use a phone or a tablet of the same network
	arm.server.listen(3000, process.env.HOST || '127.0.0.1', () => console.log('listening on *:3000'))
	// Ctrl C and the other stops of the program: off first
	for (const signal of ['SIGINT', 'SIGTERM', 'SIGHUP'])
		process.on(signal, () => { arm.stop('the server was closed'); setTimeout(() => process.exit(0), 300) })
}

module.exports = { createArm, openSerialPort, listen }
