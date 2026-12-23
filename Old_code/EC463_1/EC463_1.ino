// Rotation motor alone, without the encoder. "0" turns right, "1" turns left, 'a' stops.
// NEVER TRIED ON THE REAL ARM since the stop was added. First try with nobody in the chair.
#include <ArmSafety.h>

const uint8_t SPEED = 250;
const uint32_t MAX_TIME = 5000;   // ms, nothing else limits the angle here

void setup(){
  arm.begin(false);
}

void loop(){
  arm.update();
  const char *text = arm.command();
  if(!text) return;
  // A click during a move stops it, see canStart in ArmSafety.h
  if(strcmp(text, "0") == 0) arm.rotate(true, SPEED, 0, MAX_TIME);
  else if(strcmp(text, "1") == 0) arm.rotate(false, SPEED, 0, MAX_TIME);
  else arm.refuse(F("unknown command"));
}
