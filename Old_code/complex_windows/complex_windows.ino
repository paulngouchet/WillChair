// Receives two numbers from the PC, turns right by the first one and left by the second one.
// Number of pulses since the start of the move
double encoderValue=0; void count();
double rotation_angle = 0.0;
// Target in degrees
double to_be_rotated_by = 0.0;

// Speed 0
void turnOff(){
  digitalWrite(8, HIGH);
  digitalWrite(7, LOW);
  analogWrite(9, 0);
  encoderValue = 0 ;
}


// Speed 80 out of 255
void turnRight(){
  encoderValue = 0 ;
  digitalWrite(8, HIGH);
  digitalWrite(7, LOW);
  analogWrite(9, 80);
}


// Same speed, other direction
void turnLeft(){
  encoderValue = 0 ;
  digitalWrite(8, LOW);
  digitalWrite(7, HIGH);
  analogWrite(9, 80);
}



// Interrupt at each pulse of the encoder, stops the motor when the angle is reached
void count(){
  encoderValue++;

  if((int) encToAngle(encoderValue) == (int) to_be_rotated_by){
    Serial.println("The instant angle is ");
    Serial.println(encToAngle(encoderValue));
    turnOff();
    encoderValue = 0 ;
  }
}

// 8400 pulses for one full turn, returns degrees
double encToAngle(double encoder){
  double angle =  (encoder*360)/8400.0;
  return angle ;
}


// angle in degrees. Starts the motor and returns, the interrupt stops it.
void rotate_left_by(int angle){
  turnLeft();
  to_be_rotated_by = angle;
}

// angle in degrees, other direction
void rotate_right_by(int angle){
  turnRight();
  to_be_rotated_by = angle ;
}

// Encoder on pin 2, motor pins
void setup(){
  pinMode(2,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(2),count,FALLING);
  encoderValue=0;
  // put your setup code here, to run once:
  pinMode(7, OUTPUT);
  pinMode(8,OUTPUT);
  pinMode(9,OUTPUT);
  Serial.begin(9600);
}

// Waits for a line such as 90split45, parseInt skips the letters
void loop(){
  Serial.print("Starting\n");
  Serial.print("angle of rotation =");
  rotation_angle = encToAngle(encoderValue);
  Serial.println(rotation_angle);
  Serial.println(encoderValue);

  while(Serial.available() > 0){
    int x =  Serial.parseInt();
    int y =  Serial.parseInt();
    delay(1000);
    Serial.println("the first coordinate is ");
    Serial.print(x);
    
    if(x > 0)
      rotate_right_by(x);

    // 15 s for the first rotation. No command is read during this time, not even a stop.
    delay(15000);

     if(y>0)
     rotate_left_by(y);
    
  }

  delay(500);

}
