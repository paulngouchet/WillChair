// The arm behind the fake pins: the motor makes encoder pulses, the relays move the actuator
#include "Arduino.h"
#include SKETCH

uint32_t fakeNow = 0;
int fakePins[20], fakeModes[20];
void (*fakeInterrupt)() = NULL;
FakeSerial Serial;
bool encoderConnected = true;
bool slowMotor = false;   // one pulse every 20 ms
bool relaysTogether = false;
double actuator = 0;   // mm out
int turned = 0;        // pulses, right is positive

void fakePinChanged(int pin, int value){
  fakePins[pin] = value;
  if(ACTUATOR && fakePins[4] && fakePins[5]) relaysTogether = true;
}

int motor(){ return fakePins[9]; }
bool out(){ return ACTUATOR && fakePins[4]; }
bool in(){ return ACTUATOR && fakePins[5]; }
bool still(){ return motor() == 0 && !out() && !in(); }

// One ms of the real world, then one loop
void tick(){
  fakeNow++;
  for(int i = 0 ; i < (slowMotor ? fakeNow % 20 == 0 : 2) && motor() > 0 ; i++){
    turned += fakePins[8] ? 1 : -1;
    if(encoderConnected) fakeInterrupt();
  }
  if(out()) actuator += 0.030;
  if(in()) actuator -= 0.030;
  loop();
}

void receive(const char *text){ while(*text) Serial.in.push_back(*text++); }
