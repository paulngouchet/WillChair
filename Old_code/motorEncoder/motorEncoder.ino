// Counts the pulses of the encoder to calibrate it: "0" turns slowly, 'a' stops, the count is printed.
// Send 'a' after one full turn and put the number in PULSES_PER_TURN of ArmSafety.h.
// It was turning alone at power on.
// NEVER TRIED ON THE REAL ARM since the stop was added. First try with nobody in the chair.
#include <ArmSafety.h>

const uint32_t MAX_TIME = 60000;  // ms
uint32_t printedAt = 0;

void printPulses(){
  Serial.print(F("pulses "));
  Serial.println(arm.readPulses());
}

void setup(){
  arm.begin(false);
}

void loop(){
  arm.update();
  if(arm.wasStopped()) printPulses();
  if(arm.moving() && millis() - printedAt >= 250){
    printedAt = millis();
    printPulses();
  }
  const char *text = arm.command();
  if(!text) return;
  if(strcmp(text, "0") == 0) arm.rotate(true, 50, 0, MAX_TIME);
  else arm.refuse(F("unknown command"));
}
