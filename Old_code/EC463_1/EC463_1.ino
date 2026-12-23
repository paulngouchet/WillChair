// First motor test: 0 turns right, 1 turns left, a stops. The letters come from the serial port.
void setup() {
  // Pins 7 and 8 give the direction, pin 9 the speed (0 to 255)
  // put your setup code here, to run once:
  pinMode(7, OUTPUT);
  pinMode(8,OUTPUT);
  pinMode(9,OUTPUT);
  Serial.begin(9600);

}

// Reads the commands, each one stays active until the next
void loop(){
  while(Serial.available() > 0 ){
    // One character, the end of line is ignored
    char number = (char) Serial.read();
    if(number == '0'){
      turnRight();
    }
    if(number == '1'){
      turnLeft();
    }
    if(number == 'a'){
      turnOff();
    }
  }

  delay(500);

}


// Speed 0
void turnOff(){
  digitalWrite(8, HIGH);
  digitalWrite(7, LOW);
  analogWrite(9, 0);
}


// Speed 250 out of 255
void turnRight(){
 digitalWrite(8, HIGH);
 digitalWrite(7, LOW);
 analogWrite(9, 250);
}

// Same speed, other direction
void turnLeft(){
  digitalWrite(8, LOW);
  digitalWrite(7, HIGH);
  analogWrite(9, 250);
}
