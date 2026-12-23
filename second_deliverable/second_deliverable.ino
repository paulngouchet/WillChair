// Final sketch of the arm: turns right by an angle, extends the actuator, waits, retracts it.
// Commands, one per line: "218split191" (degrees, mm) and "r" (retract). 'a' stops, see ArmSafety.h
// NEVER TRIED ON THE REAL ARM since the stop was added. First try with nobody in the chair.
#include <ArmSafety.h>

// Biggest values of the vision program. Measure the real arm before making them bigger
const uint16_t MAX_ANGLE = 250;      // degrees
const uint16_t MAX_DISTANCE = 250;   // mm
const uint8_t SPEED = 80;
const uint32_t PAUSE = 15000;        // ms, for the rotation and then to press the button

enum Step { WAITING, TURNING, EXTENDING, PRESSING, RETRACTING };
Step step = WAITING;
uint32_t stepAt = 0;
uint16_t distance = 0;

void go(Step next){
  step = next;
  stepAt = millis();
}

void end(){
  step = WAITING;
  arm.setSequence(false);
}

// "angle split distance", nothing else is accepted
bool readMove(const char *text, uint16_t &angle, uint16_t &mm){
  if(!ArmSafety::readNumber(text, MAX_ANGLE, angle)) return false;
  if(strncmp(text, "split", 5) != 0) return false;
  text += 5;
  return ArmSafety::readNumber(text, MAX_DISTANCE, mm) && *text == '\0';
}

void newCommand(const char *text){
  uint16_t angle;
  // A new command during a move is not expected, the safest answer is to stop
  if(step != WAITING) return arm.stop(F("new command during a move"));

  if(strcmp(text, "r") == 0){
    if(arm.retract()){
      arm.setSequence(true);
      go(RETRACTING);
    }
    return;
  }
  if(!readMove(text, angle, distance)) return arm.refuse(F("angle or distance not accepted"));
  // The arm must not turn with the actuator out
  if(arm.isOut()) return arm.refuse(F("retract the arm first"));

  if(angle > 0 && !arm.rotate(true, SPEED, angle, PAUSE)) return;
  arm.setSequence(true);
  go(TURNING);
}

void setup(){
  arm.begin(true);
}

void loop(){
  arm.update();
  // After a stop the rest of the sequence is forgotten
  if(arm.wasStopped()) step = WAITING;

  const char *text = arm.command();
  if(text) newCommand(text);

  uint32_t elapsed = millis() - stepAt;
  if(step == WAITING || arm.moving()) return;

  if(step == TURNING && elapsed >= PAUSE){
    if(distance == 0) end();
    else if(arm.extend(distance)) go(EXTENDING);
  }
  else if(step == EXTENDING) go(PRESSING);
  else if(step == PRESSING && elapsed >= PAUSE){
    if(arm.retract()) go(RETRACTING);
  }
  else if(step == RETRACTING) end();
}
