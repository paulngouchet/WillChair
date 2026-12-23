// Moves the linear actuator out by 400 mm then back in, once after power on. Test of the actuator alone.
#include <elapsedMillis.h>

// The two relays give the direction of the actuator, both LOW means no power
const int relay1 = 4;
const int relay2 = 5;
// Not used, the functions below declare their own
uint32_t period;
// 1 to extend, 0 to retract, changes after each move
int direct;
// Becomes 1 after the first turn of loop so the test runs only once
int a ;

// Ports and starting direction, nothing moves yet
void setup() {
  a = 0;
  direct = 1;
  pinMode(relay1, OUTPUT);
  pinMode(relay2, OUTPUT);
  Serial.begin(9600);
}

// Powers the actuator outward. It keeps moving until something else changes the relays.
void extendActuator() {
  digitalWrite(relay1, HIGH);
  digitalWrite(relay2, LOW);
}

// Powers the actuator inward. It keeps moving until something else changes the relays.
void retractActuator() {
  digitalWrite(relay1, LOW);
  digitalWrite(relay2, HIGH);
}


// Cuts the power. Nobody calls this function.
void stopActuator() {
  digitalWrite(relay1, LOW);
  digitalWrite(relay2, LOW);
}

// distance in mm. Computes the time from the speed (30 mm per second) and blocks until it has passed.
void moveFixedDistance(int distance)
{
  const int actuator_speed = 30;
  // Whole seconds only, 400 mm gives 13 s and not 13.3
  const int reqtime = distance/30;
  // int is 16 bits here, so 33 s or more (990 mm) overflows and gives a period of about 49 days
  uint32_t period = reqtime * 1000;
  elapsedMillis timeElapsed;

   while(timeElapsed < period  ){
      extendActuator();
   }

// Returns without stopActuator, the relays stay on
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

  if (1 == direct){
    direct = 0;
  }
  else{
    direct = 1;
  }

  // Waiting 15 s. The actuator is still powered during this time.
  delay(15000);
}

// Two moves, out and back
void repeat(int distance){
  for(int i = 0 ; i < 2 ; i++)
    singleFunction(distance);
}

// Runs the test at the first turn only, the relay of the last move stays on after it
void loop(){

  if(a == 0 ){
    a++;
    repeat(400) ;
  }
}
