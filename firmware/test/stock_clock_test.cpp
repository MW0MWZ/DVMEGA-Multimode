#include "adf_rx_plan.h"
#include "rf_tx_plan.h"
#include "rx_guard.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <initializer_list>
int main(){
 const uint8_t modes[]={1,2,3,4,5,7};
 const unsigned hsDev[]={43,23,32,22,13,28};
 unsigned count=0;
 for(unsigned i=0;i<6;i++)for(bool low: {false,true}){
  uint32_t p[RX_PLAN_WORDS],r0,r2;
  assert(adfRxPlan(modes[i],435000000UL,low,p));
  assert(guardedRxPlan(p));
  // R1 fields: R=1, doubler off, RF /2 enabled.
  assert(((p[0]>>4)&7)==1 && !(p[0]&(1UL<<11)) && (p[0]&(1UL<<18)));
  // R0 stock literal in DMR and YSF branches at 0x3c80 and 0x3e1a.
  assert(p[5]==0x19D7E590UL);
  // UART bit + R15 0b111 selects SPI, not asynchronous UART.
  assert(p[5]&(1UL<<28)); assert(((p[13]>>17)&7)==7);
  // D-Star, DMR and YSF high use stock HR3.26's own words; the others
  // MMDVM_HS's deviation, scaled for R=1.
  bool stock=modes[i]<=2||(modes[i]==3&&!low);
  unsigned ref=modes[i]==3&&low?16:hsDev[i];
  unsigned dev=(p[6]>>19)&511;
  if(!stock){assert(dev==(ref+2)/4); assert((dev*4>ref?dev*4-ref:ref-dev*4)<=2);}
  assert(adfTxHostWords(435000000UL,p[6],128,0,r0,r2));
  assert((r0>>27)==2 && !(r2&TX_PA_MASK));
  assert(((r2>>19)&511)==dev);
  ++count;
 }
 puts("12 stock-clock mode/YSF variants: R0 literal match, R1, SPI selection, nominal deviation and PA-off PASS");
}
