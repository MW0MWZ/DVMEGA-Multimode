#include "rx_latch_timing.h"
#include "rf_edge_dispatch.h"
#include <cassert>
#include <cstdio>
struct Pins {static bool ok; static unsigned calls; static void tx(bool){} static bool txDeadline(){return ok;} static bool rxDelay(){++calls;return ok;}};
bool Pins::ok=false;unsigned Pins::calls=0;
struct Bus{unsigned tx=0,rx=0;bool commitTX(){++tx;return true;}bool commitRX(){++rx;return true;}};
int main(){unsigned n=0;for(unsigned s=0;s<256;s++)for(unsigned d=0;d<256;d++){auto r=RxLatchTiming::classify(s,uint8_t(s+d));assert(r==(d<44?RxLatchTiming::WAIT:d<=48?RxLatchTiming::READY:RxLatchTiming::LATE));assert(RxLatchTiming::txOnTime(s,uint8_t(s+d))==(d<=36));++n;}Bus b;assert(!dispatchRfTransition<Pins>(b,RfEdge::TX_LATCH,false,true));assert(b.tx==0);Pins::ok=true;assert(dispatchRfTransition<Pins>(b,RfEdge::TX_LATCH,false,true));assert(b.tx==1);Pins::ok=false;assert(dispatchRfTransition<Pins>(b,RfEdge::TX_LATCH,false,false));assert(b.tx==2);assert(!dispatchRfTransition<Pins>(b,RfEdge::RX_LATCH,false,true));assert(b.rx==0);Pins::ok=true;assert(dispatchRfTransition<Pins>(b,RfEdge::RX_LATCH,false,true));assert(b.rx==1);Pins::ok=false;assert(dispatchRfTransition<Pins>(b,RfEdge::RX_LATCH,false,false));assert(b.rx==2&&Pins::calls==2);printf("%u timer classifications for RX/TX and late-latch rejection, D-STAR bypass PASS\n",n);}
