// Rotation motor alone, without the encoder. "0" turns right, "1" turns left, 'a' stops.
// Two buttons do the same on the arm, on the pins 12 and 4.
// NEVER TRIED ON THE REAL ARM since the stop was added. First try with nobody in the chair.
#include <ArmSafety.h>

const uint8_t SPEED = 250;
const uint32_t MAX_TIME = 5000;   // ms, nothing else limits the angle here

// The motor turns only while one button is held. The two together, or releasing it, stops
const uint8_t BUTTON_RIGHT = 12;
const uint8_t BUTTON_LEFT = 4;
const uint32_t DEBOUNCE = 50;     // ms
uint8_t lastButtons = 3;          // 1 right, 2 left. 3 at power on, so a button already pressed does nothing
uint8_t buttons = 3;
uint32_t buttonsAt = 0;
bool turningByButton = false;

void readButtons(){
  uint8_t now = (digitalRead(BUTTON_RIGHT) == HIGH ? 1 : 0) | (digitalRead(BUTTON_LEFT) == HIGH ? 2 : 0);
  if(now != lastButtons){
    lastButtons = now;
    buttonsAt = millis();
    // Releasing stops without waiting for the debounce
    if(turningByButton){
      turningByButton = false;
      arm.stop(F("button"));
    }
  }
  if(now == buttons || millis() - buttonsAt < DEBOUNCE) return;
  uint8_t before = buttons;
  buttons = now;
  // Only from "nothing pressed", so after a stop the button must be released first
  if(before == 0 && (now == 1 || now == 2))
    turningByButton = arm.rotate(now == 1, SPEED, 0, MAX_TIME, true);
}

void setup(){
  pinMode(BUTTON_RIGHT, INPUT);
  pinMode(BUTTON_LEFT, INPUT);
  arm.begin(false);
}

void loop(){
  arm.update();
  if(arm.wasStopped()) turningByButton = false;
  readButtons();
  const char *text = arm.command();
  if(!text) return;
  if(strcmp(text, "0") == 0) arm.rotate(true, SPEED, 0, MAX_TIME);
  else if(strcmp(text, "1") == 0) arm.rotate(false, SPEED, 0, MAX_TIME);
  else arm.refuse(F("unknown command"));
}
