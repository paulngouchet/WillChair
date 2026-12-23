// Server that sends each click as it is, for the sketches of Old_code and FixedDistance_final
const { createArm, openSerialPort, listen } = require('./arm')

function start(options) {
	return createArm({
		password: process.env.ARM_PASSWORD,
		openPort: openSerialPort,
		commands: ['0', '1', '10', '15', 'r'],
		move: (msg, id, arm) => arm.send(id, msg),
		...options
	})
}

if (require.main === module) listen(start())
module.exports = start
