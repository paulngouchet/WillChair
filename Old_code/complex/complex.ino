// Rotation with the encoder. "10" turns right by 10 degrees, "15" turns left by 15 degrees, "20" or 'a' stops.
// NEVER TRIED ON THE REAL ARM since the stop was added. First try with nobody in the chair.
#include <ArmSafety.h>

const uint32_t MAX_TIME = 5000;   // ms

void setup(){
  arm.begin(false);
}

void loop(){
  arm.update();
  const char *text = arm.command();
  if(!text) return;
  if(strcmp(text, "10") == 0) arm.rotate(true, 60, 10, MAX_TIME);
  else if(strcmp(text, "15") == 0) arm.rotate(false, 100, 15, MAX_TIME);
  else if(strcmp(text, "20") == 0) arm.stop(F("OFF"));
  else arm.refuse(F("unknown command"));
}
