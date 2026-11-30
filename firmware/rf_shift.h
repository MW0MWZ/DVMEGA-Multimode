#pragma once
#include <stdint.h>
// ADF7021 write-only bus, separating shift from latch so a clock ISR can
// commit a fully staged word without bit-banging 32 clocks in the ISR.
// Caller serializes access and supplies the board-specific GPIO operations.
// Discarding a staged word does not alter any already latched RF register.
template<class Pins> class RfShift {
 bool staged_=false;
public:
 void stage(uint32_t word){
  staged_=false;Pins::latch(false);Pins::clock(false);
  for(uint8_t i=0;i<32;i++){
   Pins::data((word&0x80000000UL)!=0);Pins::delay();
   Pins::clock(true);Pins::delay();Pins::clock(false);word<<=1;
  }
  Pins::data(false);staged_=true;
 }
 bool latch(){if(!staged_)return false;staged_=false;Pins::latch(true);Pins::delay();Pins::latch(false);return true;}
 void discard(){staged_=false;Pins::latch(false);Pins::clock(false);Pins::data(false);}
 bool staged()const{return staged_;}
};
