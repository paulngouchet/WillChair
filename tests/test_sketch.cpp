// Tests of one sketch on the fake board, compiled by run.sh with SKETCH and one KIND
#include "board.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define CHECK(x) if(!(x)){ printf("FAILED line %d: %s\nserial: %s\n", __LINE__, #x, Serial.out.c_str()); exit(1); }

bool link = true;
// ms milliseconds, with the 'k' of the server every 200 ms when link is true
void run(uint32_t ms){ for(uint32_t i = 0 ; i < ms ; i++){ if(link && fakeNow % 200 == 0) receive("k"); tick(); } }
bool said(const char *text){ return Serial.out.find(text) != std::string::npos; }
void check(const char *name){ printf("  ok %s\n", name); CHECK(!relaysTogether); Serial.out.clear(); }

// Starts from an arm at rest with the server connected
void rest(){ link = true; encoderConnected = true; receive("a"); run(1500); if(arm.isOut()){ receive("r\n"); run(15000); } CHECK(still()); Serial.out.clear(); }

// START: a command that moves the motor or the actuator
void common(const char *START){
  setup();
  CHECK(still() && fakeModes[9] == OUTPUT);
  link = false;
  run(40000); // also with noise on the port, and a complete command without the server
  receive("\n\n7zz\n"); run(3000);
  CHECK(still());
  receive(START); run(50); CHECK(still());
  check("nothing moves at power on or without the server");

  rest(); receive(START); run(50); CHECK(!still());
  receive("a"); tick(); CHECK(still());
  run(60000); CHECK(still());
  check("OFF stops in one loop and nothing starts again");

  rest(); receive(START); run(50); CHECK(!still());
  receive("9a"); tick(); CHECK(still());
  check("OFF in the middle of another text");

  rest(); slowMotor = true; receive(START); run(50); CHECK(!still());
  link = false; run(1001); CHECK(still() && said("connection lost"));
  link = true; run(60000); CHECK(still()); slowMotor = false;
  check("connection lost stops, and nothing starts again when it comes back");

  rest(); receive(START); run(50); CHECK(!still());
  receive(START); run(5); CHECK(still());
  check("a second command stops");

  rest(); receive("999999999999999999999999\n"); run(3000); CHECK(still());
  receive("-5\n"); run(3000); CHECK(still());
  std::string cut(START); cut.pop_back();
  receive(cut.c_str()); run(3000); CHECK(still());
  receive("\n"); run(3000); CHECK(still());
  check("wrong or incomplete commands move nothing");

  // The clock goes back to 0 after 49 days
  rest(); fakeNow = 0xFFFFFFFF - 1400; run(1000); receive(START); run(50); CHECK(!still());
  receive("a"); tick(); CHECK(still());
  check("clock going back to 0");
}

void noEncoder(const char *START){
  rest(); encoderConnected = false; receive(START); run(600); CHECK(still() && said("encoder does not count"));
  run(60000); CHECK(still());
  check("encoder cut stops");
}

void testButtons(){
  rest(); link = false; run(2000);
  fakePins[12] = 1; run(40); CHECK(still()); run(40); CHECK(motor() > 0 && fakePins[8]);
  fakePins[12] = 0; tick(); CHECK(still());
  run(200); fakePins[4] = 1; run(100); CHECK(motor() > 0 && !fakePins[8]);
  fakePins[12] = 1; tick(); CHECK(still()); run(500); CHECK(still());
  fakePins[12] = 0; run(500); CHECK(still());
  fakePins[4] = 0; run(500); CHECK(still());
  fakePins[12] = 1; run(60000); CHECK(still());
  receive("a"); run(500); CHECK(still());
  fakePins[12] = 0; run(500);
  fakePins[12] = 1; run(100); CHECK(motor() > 0); receive("a"); tick(); CHECK(still()); run(500); CHECK(still());
  fakePins[12] = 0; run(500);
  check("the motor turns only while one button is held");
  setup(); fakePins[4] = 1; for(int i = 0 ; i < 3000 ; i++){ tick(); }
  fakePins[4] = 0; run(100);
  check("button");
}

int main(){
#if defined(FINAL)
  common("90split60\n");
  noEncoder("90split60\n");
  rest(); actuator = 0; turned = 0; receive("218split191\n"); run(100); CHECK(motor() == 80);
  run(14000); CHECK(still() && turned == 218 * 8400 / 360);
  run(1000); CHECK(out()); run(6400); CHECK(still() && fabs(actuator - 191) < 1);
  run(14000); CHECK(still()); run(1000); CHECK(in());
  run(6400); CHECK(still() && fabs(actuator) < 1 && said("DONE"));
  run(60000); CHECK(still());
  check("218split191: exact angle, 191 mm, both relays off after each move");
  for(const char *bad : {"251split10\n", "10split251\n", "990split990\n", "10split\n", "split10\n", "10split10x\n", "10 10\n", "70000split1\n"}){
    receive(bad); run(3000); CHECK(still() && said("REFUSED")); Serial.out.clear();
  }
  check("values out of the limits are refused");
  rest(); receive("90split60\n"); run(16000); CHECK(out()); receive("a"); tick(); CHECK(still());
  receive("90split60\n"); run(2000); CHECK(still() && said("retract the arm first"));
  double was = actuator; CHECK(was > 5);
  receive("r\n"); run(4000); CHECK(still() && fabs(actuator) < 1);
  check("OFF with the actuator out: no rotation before the retract");
  rest(); receive("0split60\n"); run(15100); CHECK(out()); receive("a"); run(10);
  link = true; receive("r\n"); run(50); CHECK(in()); link = false; run(1000); CHECK(still());
  link = true; run(300); receive("r\n"); run(3000);
  // Stop during the pause, both off: the retract must not come alone
  rest(); actuator = 0; receive("0split60\n"); run(18000); CHECK(still()); link = false; run(30000); CHECK(still() && said("connection lost"));
  check("connection lost during a pause cancels the rest");
#elif defined(FIXED)
  common("1\n");
  rest(); receive("r\n"); run(15000); actuator = 0; receive("1\n"); run(13000); CHECK(!still()); run(400); CHECK(still() && fabs(actuator - 400) < 1);
  run(15000); CHECK(in()); run(13400); CHECK(still() && fabs(actuator) < 1);
  check("400 mm out and back, both relays off");
#elif defined(MANUAL)
  common("0\n");
  rest(); receive("0\n"); run(300); CHECK(fakePins[8] && !fakePins[7]);
  run(4800); CHECK(still() && said("rotation too long"));
  rest(); receive("1\n"); run(300); CHECK(!fakePins[8] && fakePins[7]);
  check("directions and maximum time");
#elif defined(CLICKS)
  common("10\n");
  noEncoder("10\n");
  rest(); turned = 0; receive("10\n"); run(2000); CHECK(still() && turned == 10 * 8400 / 360);
  turned = 0; receive("15\n"); run(2000); CHECK(still() && turned == -15 * 8400 / 360);
  receive("15\n"); run(50); CHECK(!still()); receive("20\n"); run(3); CHECK(still());
  check("10, 15 and 20");
#elif defined(WINDOWS)
  common("90split45\n");
  noEncoder("90split45\n");
  rest(); turned = 0; receive("90split45\n"); run(14000); CHECK(still() && turned == 2100);
  run(5000); CHECK(still() && turned == 1050 && said("DONE"));
  check("right then left");
#elif defined(CALIBRATE)
  common("0\n");
  rest(); receive("0\n"); run(1000); receive("a"); run(2); CHECK(still() && said("pulses 2000"));
  check("prints the pulses");
#endif
#ifdef BUTTONS
  testButtons();
#endif
  return 0;
}
