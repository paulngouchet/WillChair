// Fake board for the tests: pins, clock and serial port in memory
#ifndef FAKE_ARDUINO_H
#define FAKE_ARDUINO_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <string>
#include <deque>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define FALLING 3
#define F(text) text
typedef char __FlashStringHelper;

extern uint32_t fakeNow;
extern int fakePins[20], fakeModes[20];
extern void (*fakeInterrupt)();
void fakePinChanged(int pin, int value);

inline uint32_t millis(){ return fakeNow; }
inline void digitalWrite(int pin, int value){ fakePinChanged(pin, value); }
inline void analogWrite(int pin, int value){ fakePinChanged(pin, value); }
inline int digitalRead(int pin){ return fakePins[pin]; }
inline void pinMode(int pin, int mode){ fakeModes[pin] = mode; }
inline int digitalPinToInterrupt(int pin){ return pin; }
inline void attachInterrupt(int, void (*f)(), int){ fakeInterrupt = f; }
inline void noInterrupts(){}
inline void interrupts(){}

struct FakeSerial {
  std::deque<char> in;
  std::string out;
  void begin(long){}
  int available(){ return (int) in.size(); }
  int read(){ char c = in.front(); in.pop_front(); return c; }
  void print(const char *t){ out += t; }
  void println(const char *t){ out += t; out += "\n"; }
  void println(uint32_t n){ out += std::to_string(n) + "\n"; }
};
extern FakeSerial Serial;
#endif
