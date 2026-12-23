// Rotation with the encoder: "90split45" turns right by 90 degrees, waits, turns left by 45. 'a' stops.
// NEVER TRIED ON THE REAL ARM since the stop was added. First try with nobody in the chair.
#include <ArmSafety.h>

const uint16_t MAX_ANGLE = 250;   // degrees
const uint8_t SPEED = 80;
const uint32_t PAUSE = 15000;     // ms for each rotation

enum Step { WAITING, RIGHT, LEFT };
Step step = WAITING;
uint32_t stepAt = 0;
uint16_t left_angle = 0;

void newCommand(const char *text){
  uint16_t angle;
  if(step != WAITING) return arm.stop(F("new command during a move"));
  bool good = ArmSafety::readNumber(text, MAX_ANGLE, angle) && strncmp(text, "split", 5) == 0;
  if(good){
    text += 5;
    good = ArmSafety::readNumber(text, MAX_ANGLE, left_angle) && *text == '\0';
  }
  if(!good) return arm.refuse(F("angle not accepted"));
  if(angle > 0 && !arm.rotate(true, SPEED, angle, PAUSE)) return;
  arm.setSequence(true);
  step = RIGHT;
  stepAt = millis();
}

void setup(){
  arm.begin(false);
}

void loop(){
  arm.update();
  if(arm.wasStopped()) step = WAITING;
  const char *text = arm.command();
  if(text) newCommand(text);

  if(step == WAITING || arm.moving()) return;
  if(step == RIGHT && millis() - stepAt < PAUSE) return;
  if(step == RIGHT && left_angle > 0){
    if(arm.rotate(false, SPEED, left_angle, PAUSE)) step = LEFT;
    return;
  }
  step = WAITING;
  arm.setSequence(false);
}
