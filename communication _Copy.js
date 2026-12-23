// Version for second_deliverable: a click runs the vision program, reads the angle and the distance it wrote, and sends them to the Arduino.

var SerialPort = require("serialport");
var express=require('express');
var app = require('express')();
var http = require('http').Server(app);
var io = require('socket.io')(http);
var fs  = require("fs");
var exec = require('child_process').execFile;
// First line of coordinate.txt, for example 218split191
var location
// Files of src are public, only style.css is there
app.use(express.static('src'));

// Starts the C# program that writes coordinate.txt. The log appears only when its window is closed.
var fun =function(){
	console.log("fun() start");
	
	exec('dummyTransferData.exe', function(err, data){
		console.log(err)
		console.log(data.toString());
	});
}

// Reads the coordinates. Stops the whole server if the file does not exist.
var reading = function(){
	var array = fs.readFileSync("coordinate.txt").toString().split('\n')
	location = array[0]
	console.log(location)
}

// Serial port of the XBee on the Windows PC, 9600 bauds like in the sketch
var portName = "COM4",
portConfig = {
	baudRate: 9600,
	parser: SerialPort.parsers.readline("\n")
};

var sp;
sp = new SerialPort.SerialPort(portName, portConfig);

// Sends the line, the sketch reads the two numbers in it
var sending = function(){
	sp.write(location + "\n")
}

// Main page
app.get('/', function(req, res){
	res.sendFile('index.html' , { root : __dirname});
});

io.on('connection', function(socket){
	console.log('a user connected');
	socket.on('disconnect', function(){
	});
	
	socket.on('chat message', function(msg){
		io.emit('chat message', msg);
		
		// = gives the value "0" to msg instead of comparing, so this branch runs for every message, the OFF button included
		if(msg = "0"){
			fun();
			// 1 second for the C# program to write the file, then sending right after reading
			setTimeout(reading, 1000)
			setTimeout(sending, 1000)
		}
		// Never reached because of the line above
		else if(msg = "1"){
			fun();
			setTimeout(reading, 1000)
			setTimeout(sending, 1000)
		}
		else if(msg = "a "){
			fun();
			setTimeout(reading, 1000)
			setTimeout(sending, 1000)
		}
	
	});

});

// Listens on all the network interfaces, not only this computer
http.listen(3000, function(){
	console.log('listening on *:3000');
});

// Everything the Arduino prints goes back to the pages
sp.on("open", function () {
	console.log('open');
	sp.on('data', function(data) {
		console.log('data received: ' + data);
		io.emit("chat message", "An XBee says: " + data);
	});
});
