#pragma once
#include <stdint.h>
// Timer0 at F_CPU/8: one tick = 0.5 us at 16 MHz. Candidate budget is
// measured from the first timer sample in the ISR, NOT the external edge.
// Allow for interrupt entry and the subsequent checked latch operation.
// Must be confirmed on a scope; interrupt latency is not bounded here.
struct RxLatchTiming {
 enum : uint8_t { TARGET=44, LATEST=48, TX_LATEST=36 };
 enum Result : uint8_t { WAIT, READY, LATE };
 static bool txOnTime(uint8_t start,uint8_t now) {return uint8_t(now-start)<=TX_LATEST;}
 static Result classify(uint8_t start,uint8_t now) {
  uint8_t elapsed=uint8_t(now-start);
  return elapsed<TARGET?WAIT:elapsed<=LATEST?READY:LATE;
 }
};
