// Test of the C# program alone: runs it, then prints the first two lines of the file it writes.
var exec = require('child_process').execFile;

// Starts the program, the log appears when its window is closed
var fun =function(){
   console.log("fun() start");
   exec('dummyTransferData.exe', function(err, data) {
        console.log(err)
        console.log(data.toString());
    });
}
fun();

var fs  = require("fs");

// The program writes only one line, so the second print gives undefined
var reading = function(){
  var array = fs.readFileSync("coordinate.txt").toString().split('\n')
  console.log(array[0])
  console.log(array[1])
}

// 100 ms can be too short, the file is deleted and written again by the program
setTimeout(reading, 100)
