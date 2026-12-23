// Test of the actuator alone: "1" extends by 400 mm, waits 15 s and retracts. "r" retracts. 'a' stops.
// It was moving alone at power on. NEVER TRIED ON THE REAL ARM since the stop was added
#include <ArmSafety.h>

const uint16_t DISTANCE = 400;   // mm
const uint32_t PAUSE = 15000;    // ms

enum Step { WAITING, EXTENDING, PRESSING, RETRACTING };
Step step = WAITING;
uint32_t stepAt = 0;

void go(Step next){
  step = next;
  stepAt = millis();
  arm.setSequence(next != WAITING);
}

void setup(){
  arm.begin(true);
}

void loop(){
  arm.update();
  if(arm.wasStopped()) step = WAITING;

  const char *text = arm.command();
  if(text){
    if(step != WAITING) arm.stop(F("new command during a move"));
    else if(strcmp(text, "r") == 0){
      if(arm.retract()) go(RETRACTING);
    }
    else if(strcmp(text, "1") != 0) arm.refuse(F("unknown command"));
    else if(arm.isOut()) arm.refuse(F("retract the arm first"));
    else if(arm.extend(DISTANCE)) go(EXTENDING);
    return;
  }

  if(step == WAITING || arm.moving()) return;
  if(step == EXTENDING) go(PRESSING);
  else if(step == PRESSING && millis() - stepAt >= PAUSE){
    if(arm.retract()) go(RETRACTING);
  }
  else if(step == RETRACTING) go(WAITING);
}
