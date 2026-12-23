// Server of second_deliverable.ino: RIGHT asks the vision program where the button is, then moves the arm
const { createArm, openSerialPort, listen } = require('./arm')
const { findDoor } = require('./vision')

function start(options) {
	return createArm({
		password: process.env.ARM_PASSWORD,
		openPort: openSerialPort,
		// LEFT is refused: the sketch only turns right, before it was turning right for every button, OFF too
		commands: ['0', 'r'],
		move: function (msg, id, arm) {
			if (msg === 'r') return arm.send(id, 'r')
			findDoor(() => arm.isCurrent(id), function (err, coordinates) {
				if (!arm.isCurrent(id)) return
				if (err) return arm.stop(err.message)
				arm.send(id, coordinates)
			})
		},
		...options
	})
}

if (require.main === module) listen(start())
module.exports = start
