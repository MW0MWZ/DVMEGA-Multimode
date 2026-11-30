#pragma once
#include <stdint.h>
// Timer1 ticks at 250 kHz, modulo 65536. Poll at least once per wrap.
// Common short iterations avoid AVR's expensive 32-bit divide and remainder.
class MillisecondClock {
 uint16_t last_, ms_=0, rem_=0;
public:
 explicit MillisecondClock(uint16_t initial):last_(initial){}
 uint16_t poll(uint16_t now){
  uint16_t delta=uint16_t(now-last_);last_=now;
  if(delta>=250){uint16_t whole=delta/250;ms_+=whole;delta-=whole*250;}
  rem_+=delta;if(rem_>=250){rem_-=250;++ms_;}return ms_;
 }
};
