// Rotation by an angle using the encoder: 10 turns right by 10 degrees, 15 turns left by 15 degrees, 20 stops.
// Number of pulses since the start of the move. Changed by the interrupt and by loop, and not declared volatile.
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

// Speed 60 out of 255
void turnRight(){
  encoderValue = 0 ;
  digitalWrite(8, HIGH);
  digitalWrite(7, LOW);
  analogWrite(9, 60);
}


// Speed 100 out of 255, faster than to the right
void turnLeft(){
  encoderValue = 0 ;
  digitalWrite(8, LOW);
  digitalWrite(7, HIGH);
  analogWrite(9, 100);
}

// Interrupt, runs at each pulse of the encoder on pin 2. Stops the motor when the angle is reached, nothing else does.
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
  return angle;
}


// The encoder is on pin 2, one of the pins that accept interrupts
void setup() {
  pinMode(2,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(2),count,FALLING);
  encoderValue=0;
  // put your setup code here, to run once:
  pinMode(7, OUTPUT);
  pinMode(8,OUTPUT);
  pinMode(9,OUTPUT);
  Serial.begin(9600);
}

// Prints the angle and reads the commands, every half second
void loop() {
  Serial.print("Starting\n");
  Serial.print("angle of rotation =");
  rotation_angle = encToAngle(encoderValue);
  Serial.println(rotation_angle);
  Serial.println(encoderValue);

  while(Serial.available() > 0){
    int number =  Serial.parseInt();

    if(number == 10){
      turnRight();
      to_be_rotated_by = 10.0 ;
      Serial.println("to be rotated by is");
      Serial.println(to_be_rotated_by);
    }

     if(number == 15){
       turnLeft();
       to_be_rotated_by = 15.0 ;
     }

     if(number == 20){
       turnOff();
     }

  }

  delay(500);

}
