// Arm of the wheelchair: receives an angle and a distance from the PC, rotates by the angle, then extends and retracts by the distance.
// Sent by "communication _Copy.js" as one line, for example 218split191.
#include <elapsedMillis.h>

// The two relays give the direction of the linear actuator, both LOW means no power
const int relay1 = 4;
const int relay2 = 5;
// Not used, the functions below declare their own
uint32_t period;
//int a, b;
// 1 to extend, 0 to retract, changes after each move
int direct;
int a ;
// Number of pulses since the start of the rotation. Changed by the interrupt and by loop, and not declared volatile.
double encoderValue=0; void count();
double rotation_angle = 0.0;
// Target in degrees
double to_be_rotated_by = 0.0;

// Speed 0 for the rotation motor. Only the encoder calls it, there is no stop command in this sketch.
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

// Interrupt at each pulse of the encoder on pin 2. This is the only thing that stops the rotation, so without pulses it never stops.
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


// Not used here
void rotate_left_by(int angle){
 turnLeft();
 to_be_rotated_by = angle;
}

// angle in degrees. Starts the motor and returns, the interrupt stops it.
void rotate_right_by(int angle){
 turnRight();
 to_be_rotated_by = angle;
}

// Powers the actuator outward until the relays change
void extendActuator(){
 digitalWrite(relay1, HIGH);
 digitalWrite(relay2, LOW);
}

// Powers the actuator inward until the relays change
void retractActuator(){
 digitalWrite(relay1, LOW);
 digitalWrite(relay2, HIGH);
}

// Cuts the power. Nobody calls this function.
void stopActuator(){
 digitalWrite(relay1, LOW);
 digitalWrite(relay2, LOW);
}

// distance in mm at 30 mm per second. Blocks until the time has passed and returns with the relay still on.
void moveFixedDistance(int distance){
 const int actuator_speed = 30;
 const int reqtime = distance/30;
 // int is 16 bits here, 990 mm or more overflows and gives about 49 days
 uint32_t period = reqtime * 1000;
 elapsedMillis timeElapsed;
 
 while(timeElapsed < period){
  extendActuator();
 }

}

// Same as above in the other direction
void moveFixedDistanceDown(int distance){
 const int actuator_speed = 30;
 const int reqtime = distance/30;
 uint32_t newperiod = reqtime * 1000;
 elapsedMillis newtimeElapsed;
 
 while(newtimeElapsed < newperiod){
  retractActuator();
 }

}

// One move in the current direction, then changes the direction for the next one
void singleFunction(int distance){
 Serial.println(direct);
 Serial.println("starting");
 
 if(1 == direct){
  Serial.println("starting2");
  moveFixedDistance(distance);
 }
 else{
  Serial.println("starting3");
  moveFixedDistanceDown(distance);
 }
 
 if(1 == direct){
  direct = 0;
 }
 else{
  direct = 1;
 }
 
 // Waiting 15 s with the actuator still powered. No command is read during this time.
 delay(15000);
}

// Out and back
void repeat(int distance){ 
 for(int i = 0 ; i < 2 ; i++)
  singleFunction(distance);
}

// Encoder on pin 2, rotation motor on 7 8 9, relays on 4 and 5
void setup() {
 pinMode(2,INPUT_PULLUP);
 attachInterrupt(digitalPinToInterrupt(2),count,FALLING);
 encoderValue=0;
 // put your setup code here, to run once:
 pinMode(7, OUTPUT);
 pinMode(8,OUTPUT);
 pinMode(9,OUTPUT);
 a = 0;
 direct = 1;
 pinMode(relay1, OUTPUT);
 pinMode(relay2, OUTPUT);
 Serial.begin(9600);
}

// Prints the angle, waits for the two numbers, then does the full sequence without reading the port
void loop(){
 Serial.print("Starting\n");
 Serial.print("angle of rotation =");
 rotation_angle = encToAngle(encoderValue);
 Serial.println(rotation_angle);
 Serial.println(encoderValue);
 
 while(Serial.available() > 0){
  // parseInt skips the letters. The values are used without any limit.
  int x =  Serial.parseInt();
  int y =  Serial.parseInt();
  delay(1000) ;
  Serial.println("the first coordinate is ");
  Serial.print(x);
  if(x > 0)
   rotate_right_by(x);  
  // 15 s for the rotation to finish. After it the arm extends even if the rotation is not done.
  delay(15000); 
  if(y>0)
   repeat(y) ;
 }
 
 delay(500);

}
