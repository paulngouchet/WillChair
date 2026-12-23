// Moves and stops of the arm, used by every sketch. Copy the folder ArmSafety in Documents/Arduino/libraries.
// NEVER TRIED ON THE REAL ARM. Try it first with nobody in the chair and an emergency switch on the power.
//
// The rules:
// - nothing moves at power on, only a complete command starts a move
// - 'a' stops everything as soon as it is received, also in the middle of a command
// - the server sends 'k' several times per second. After 1 second without it everything stops
// - a move that is too long, or an encoder that does not count, stops everything
// - after a stop nothing starts again without a new command
// The sketches must never call delay(), it blocks the stop.
#ifndef ARM_SAFETY_H
#define ARM_SAFETY_H
#include <Arduino.h>
#ifdef __AVR__
#include <avr/wdt.h>
#endif

const uint8_t ENCODER_PIN = 2;
const uint8_t MOTOR_A = 7;       // direction
const uint8_t MOTOR_B = 8;       // direction
const uint8_t MOTOR_SPEED = 9;   // 0 to 255
const uint8_t RELAY_EXTEND = 4;
const uint8_t RELAY_RETRACT = 5;

const uint32_t PULSES_PER_TURN = 8400;
const uint32_t ACTUATOR_SPEED = 30;      // mm per second
const uint32_t LINK_TIMEOUT = 1000;      // ms without 'k' from the server
const uint32_t ENCODER_TIMEOUT = 500;    // ms without a pulse while the motor turns
const uint32_t LINE_TIMEOUT = 1000;      // ms to receive a complete command
const uint32_t RETRACT_STEP = 1000;      // ms, when the position is not known after a power on

// Written by the interrupt of the encoder
extern volatile uint32_t armPulses;
extern volatile uint32_t armTarget;      // 0 when there is no target
extern volatile bool armReached;

inline void armMotorOff(){
  analogWrite(MOTOR_SPEED, 0);
  digitalWrite(MOTOR_A, LOW);
  digitalWrite(MOTOR_B, HIGH);
}

// One pulse of the encoder. The motor stops here, without waiting for loop
inline void armCount(){
  armPulses++;
  if(armTarget > 0 && armPulses >= armTarget){
    armMotorOff();
    armReached = true;
  }
}

class ArmSafety {
 public:
  // actuator is false in the sketches that use the pins 4 or 5 for something else
  void begin(bool actuator){
    #ifdef __AVR__
    MCUSR = 0;
    wdt_disable();
    #endif
    hasActuator = actuator;
    // The value is written before the pin becomes an output, so there is no pulse at power on
    digitalWrite(MOTOR_SPEED, LOW);
    digitalWrite(MOTOR_A, LOW);
    digitalWrite(MOTOR_B, LOW);
    pinMode(MOTOR_SPEED, OUTPUT);
    pinMode(MOTOR_A, OUTPUT);
    pinMode(MOTOR_B, OUTPUT);
    if(hasActuator){
      digitalWrite(RELAY_EXTEND, LOW);
      digitalWrite(RELAY_RETRACT, LOW);
      pinMode(RELAY_EXTEND, OUTPUT);
      pinMode(RELAY_RETRACT, OUTPUT);
    }
    allOff();
    pinMode(ENCODER_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN), armCount, FALLING);
    Serial.begin(9600);
    Serial.println(F("READY"));
    #ifdef __AVR__
    // Restarts the board when loop is blocked for 500 ms, and a restart turns everything off.
    // Some old Mega boards stay in the restart until the power is cut, the arm is off there too
    wdt_enable(WDTO_500MS);
    #endif
  }

  // To call first in every loop
  void update(){
    #ifdef __AVR__
    wdt_reset();
    #endif
    readSerial();
    uint32_t now = millis();
    if((motion != NONE || sequence) && !byButton && !linkAlive(now)) stop(F("connection lost"));
    if(motion == NONE) return;

    uint32_t elapsed = now - startedAt;
    if(motion == ROTATE){
      if(armReached){
        finish();
        return;
      }
      if(armTarget > 0){
        uint32_t pulses = readPulses();
        if(pulses != lastPulses){
          lastPulses = pulses;
          lastPulseAt = now;
        }
        else if(now - lastPulseAt >= ENCODER_TIMEOUT){
          stop(F("the encoder does not count"));
          return;
        }
      }
      if(elapsed >= maxTime) stop(F("rotation too long"));
    }
    else if(elapsed >= maxTime) finish(); // the actuator has no encoder, the time is its target
  }

  // Everything off, and the sequence of the sketch is cancelled. reason goes to the page
  void stop(const __FlashStringHelper *reason){
    allOff();
    remember();
    motion = NONE;
    sequence = false;
    byButton = false;
    stopped = true;
    lineLength = 0;
    lineReady = false;
    Serial.print(F("STOPPED: "));
    Serial.println(reason);
  }

  // True one time after a stop, the sketch forgets its sequence
  bool wasStopped(){
    bool result = stopped;
    stopped = false;
    return result;
  }

  bool moving(){ return motion != NONE; }

  // True between the start and the end of a list of moves. The connection is needed during the pauses too
  void setSequence(bool active){
    if(sequence && !active) Serial.println(F("DONE"));
    sequence = active;
  }

  // Next complete command, or NULL. Valid until the next update
  const char *command(){
    if(!lineReady) return NULL;
    lineReady = false;
    return line;
  }

  void refuse(const __FlashStringHelper *reason){
    Serial.print(F("REFUSED: "));
    Serial.println(reason);
  }

  // Turns by angle degrees with the encoder. With angle 0 it turns until a stop or maxMs
  bool rotate(bool right, uint8_t speed, uint16_t angle, uint32_t maxMs, bool button = false){
    if(!canStart(button)) return false;
    noInterrupts();
    armPulses = 0;
    armTarget = (uint32_t) angle * PULSES_PER_TURN / 360;
    armReached = false;
    interrupts();
    lastPulses = 0;
    start(ROTATE, maxMs, button);
    lastPulseAt = startedAt;
    digitalWrite(MOTOR_A, right ? LOW : HIGH);
    digitalWrite(MOTOR_B, right ? HIGH : LOW);
    analogWrite(MOTOR_SPEED, speed);
    return true;
  }

  bool extend(uint16_t distance){
    if(!hasActuator || !canStart(false)) return false;
    start(EXTEND, (uint32_t) distance * 1000 / ACTUATOR_SPEED, false);
    digitalWrite(RELAY_RETRACT, LOW); // never the two relays together
    digitalWrite(RELAY_EXTEND, HIGH);
    return true;
  }

  // Goes back by the time it went out. After a power on the position is not known, so only 3 cm per command
  bool retract(){
    if(!hasActuator || !canStart(false)) return false;
    start(RETRACT, outTime > 0 ? outTime : RETRACT_STEP, false);
    digitalWrite(RELAY_EXTEND, LOW);
    digitalWrite(RELAY_RETRACT, HIGH);
    return true;
  }

  bool isOut(){ return outTime > 0; }

  // Reads the number at the start of text, 5 digits maximum, and moves text after it
  static bool readNumber(const char *&text, uint16_t max, uint16_t &value){
    uint32_t result = 0;
    uint8_t digits = 0;
    while(*text >= '0' && *text <= '9'){
      if(++digits > 5) return false;
      result = result * 10 + (*text++ - '0');
    }
    if(digits == 0 || result > max) return false;
    value = (uint16_t) result; // max is never above 65535
    return true;
  }

  uint32_t readPulses(){
    noInterrupts(); // 4 bytes, the interrupt could change them in the middle
    uint32_t pulses = armPulses;
    interrupts();
    return pulses;
  }

 private:
  enum Motion { NONE, ROTATE, EXTEND, RETRACT };
  Motion motion = NONE;
  bool hasActuator = false;
  bool sequence = false;
  bool byButton = false;
  bool stopped = false;
  bool linkSeen = false;
  uint32_t lastLink = 0;
  uint32_t startedAt = 0;
  uint32_t maxTime = 0;
  uint32_t lastPulses = 0;
  uint32_t lastPulseAt = 0;
  uint32_t outTime = 0;      // ms, how far the actuator is out
  char line[17];
  uint8_t lineLength = 0;
  bool lineReady = false;
  uint32_t lineAt = 0;

  void allOff(){
    armMotorOff();
    if(hasActuator){
      digitalWrite(RELAY_EXTEND, LOW);
      digitalWrite(RELAY_RETRACT, LOW);
    }
  }

  bool linkAlive(uint32_t now){ return linkSeen && now - lastLink < LINK_TIMEOUT; }

  bool canStart(bool button){
    if(motion != NONE){
      stop(F("a second move was asked"));
      return false;
    }
    if(!button && !linkAlive(millis())){
      stop(F("no connection with the server"));
      return false;
    }
    return true;
  }

  void start(Motion what, uint32_t maxMs, bool button){
    motion = what;
    maxTime = maxMs;
    byButton = button;
    startedAt = millis();
  }

  // Normal end of a move
  void finish(){
    allOff();
    remember();
    motion = NONE;
    byButton = false;
    if(!sequence) Serial.println(F("DONE")); // the server stops sending 'k'
  }

  // Keeps how far the actuator is, from the time it was on
  void remember(){
    uint32_t elapsed = millis() - startedAt;
    if(motion == EXTEND) outTime += elapsed;
    if(motion == RETRACT) outTime = elapsed < outTime ? outTime - elapsed : 0;
  }

  void readSerial(){
    if(lineLength > 0 && !lineReady && millis() - lineAt >= LINE_TIMEOUT) lineLength = 0; // the end never came
    // lineReady: a command waits for the sketch, but the stop is still read
    while(Serial.available() > 0){
      char c = (char) Serial.read();
      if(c == 'a') stop(F("OFF"));
      else if(c == 'k'){
        lastLink = millis();
        linkSeen = true;
      }
      else if(c == '\r') continue;
      else if(c == '\n'){
        if(lineReady) stop(F("two commands together"));
        else if(lineLength > 0){
          line[lineLength] = '\0';
          lineLength = 0;
          lineReady = true;
        }
      }
      else if(lineReady) stop(F("two commands together"));
      else if(lineLength >= sizeof(line) - 1) stop(F("wrong command"));
      else {
        if(lineLength == 0) lineAt = millis();
        line[lineLength++] = c;
      }
    }
  }
};

extern ArmSafety arm;

#endif
