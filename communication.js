// Web server that sends what the page writes to the Arduino through the serial port. Used with the sketches of Old_code.
// The page index.html was deleted from the repository, index2.html has the buttons.

var SerialPort = require("serialport");
var express=require('express');
var app = require('express')();
var http = require('http').Server(app);
var io = require('socket.io')(http);

// Files of src are public, only style.css is there
app.use(express.static('src'));

// Serial port of the XBee on the Windows PC, 9600 bauds like in the sketches. One message per line.
var portName = "COM4",
portConfig = {
	baudRate: 9600,
	parser: SerialPort.parsers.readline("\n")
};
var sp;
sp = new SerialPort.SerialPort(portName, portConfig);

// Main page
app.get('/', function(req, res){
    res.sendFile('index.html' , { root : __dirname});
});

io.on('connection', function(socket){
  console.log('a user connected');
  socket.on('disconnect', function(){
  });

	//sp.write(Buffer([0x02]))
  // Showing the command on all the pages, then sending it as it is to the Arduino
  socket.on('chat message', function(msg){
    io.emit('chat message', msg);
		console.log(msg)
    sp.write(msg + "\n");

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
