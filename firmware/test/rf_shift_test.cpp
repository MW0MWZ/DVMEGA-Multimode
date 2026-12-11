#include "rf_shift.h"
#include <cassert>
#include <cstdio>
struct Pins {
 static bool d,c,l;static uint32_t shift,active;static unsigned clocks,commits;
 static void data(bool v){assert(!c);d=v;}
 static void clock(bool v){if(v&&!c){assert(!l);shift=(shift<<1)|d;++clocks;}c=v;}
 static void latch(bool v){if(v&&!l){assert(!c);active=shift;++commits;}l=v;}
 static void delay(){}
};
bool Pins::d=false,Pins::c=false,Pins::l=false;uint32_t Pins::shift=0,Pins::active=0;unsigned Pins::clocks=0,Pins::commits=0;
int main(){RfShift<Pins> bus;uint32_t word=0x12345678;
 for(unsigned i=0;i<10000;i++){
  word=word*1664525UL+1013904223UL;uint32_t prior=Pins::active;unsigned n=Pins::commits,clocks=Pins::clocks;
  bus.stage(word);assert(bus.staged()&&Pins::clocks-clocks==32&&Pins::active==prior&&Pins::shift==word&&!Pins::l&&!Pins::d&&!Pins::c);
  if(i%3==0){bus.discard();assert(!bus.latch()&&Pins::commits==n&&Pins::active==prior);}
  else if(i%3==1){bus.stage(~word);assert(Pins::active==prior);assert(bus.latch()&&Pins::active==~word&&Pins::commits==n+1);}
  else{assert(bus.latch()&&Pins::active==word&&Pins::commits==n+1);}
  assert(!bus.staged()&&!bus.latch());
 }
 puts("10000 physical-bus-model sequences: 32 MSB-first edges, stage/commit, cancel, replace, duplicate latch rejection PASS");
}
