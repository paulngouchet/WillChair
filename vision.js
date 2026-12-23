// Runs the vision program and gives the coordinates it writes in coordinate.txt, "angle split distance"
const fs = require('fs')
const path = require('path')
const { execFile } = require('child_process')

const FILE = process.env.COORDINATE_FILE || path.join(__dirname, 'coordinate.txt')
const PROGRAM = process.env.VISION_PROGRAM || path.join(__dirname, 'dummyTransferData.exe')
const WAIT = 5000   // ms for the program to write the file
let running = null

const read = () => { try { return fs.readFileSync(FILE, 'utf8').split('\n')[0].trim() } catch (e) { return null } }

// wanted() is false when somebody pressed OFF. done(error, coordinates)
function findDoor(wanted, done) {
	// The old coordinates are deleted first, they must never be sent for a new command
	try {
		fs.rmSync(FILE, { force: true })
	} catch (err) {
		return done(new Error('the old coordinate.txt can not be deleted'))
	}
	if (running) running.kill() // its window stays open after the previous move
	running = execFile(PROGRAM, { cwd: path.dirname(FILE) }, function (err) {
		if (err && !err.killed) console.log(err.message)
	})
	const end = Date.now() + WAIT
	let previous = null
	const timer = setInterval(function () {
		const text = read()
		if (!wanted()) return clearInterval(timer)
		// Twice the same, so the program is not in the middle of writing
		if (text && text === previous && /^\d{1,3}split\d{1,3}$/.test(text)) {
			clearInterval(timer)
			return done(null, text)
		}
		previous = text
		if (Date.now() > end) {
			clearInterval(timer)
			done(new Error('the vision program did not write good coordinates'))
		}
	}, 100)
}

module.exports = { findDoor }
