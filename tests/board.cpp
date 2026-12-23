// The fake board in real time for server-test.js: serial port on stdin and stdout, the state of the motors on stderr
#include "board.h"
#include <fcntl.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

int main(){
  fcntl(0, F_SETFL, O_NONBLOCK);
  setup();
  timespec begin, now;
  clock_gettime(CLOCK_MONOTONIC, &begin);
  bool was = true;
  while(true){
    char buffer[64];
    ssize_t n = ::read(0, buffer, sizeof(buffer));
    if(n == 0) return 0;
    for(ssize_t i = 0 ; i < n ; i++) Serial.in.push_back(buffer[i]);
    clock_gettime(CLOCK_MONOTONIC, &now);
    uint32_t ms = (now.tv_sec - begin.tv_sec) * 1000 + (now.tv_nsec - begin.tv_nsec) / 1000000;
    while(fakeNow < ms) tick();
    if(!Serial.out.empty()){
      fwrite(Serial.out.data(), 1, Serial.out.size(), stdout);
      fflush(stdout);
      Serial.out.clear();
    }
    if(still() != was){
      was = still();
      fprintf(stderr, was ? "still\n" : "moving\n");
    }
    usleep(500);
  }
}
