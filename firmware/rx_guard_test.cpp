#include "rx_guard.h"
#include <cassert>
#include <cstdio>
int main(){
 const uint8_t modes[]={1,2,3,4,5,7}; unsigned long accepted=0,rejected=0,strictRejected=0;
 for(auto m:modes)for(unsigned low=0;low<2;low++)for(uint32_t hz=420000000;hz<=450000000;hz+=1000000){
  uint32_t w[RX_PLAN_WORDS];assert(adfRxPlan(m,hz,low,w));w[5]=(w[5]&0x07ffffffUL)|(3UL<<27);
  assert(guardedRxPlan(w));assert(guardedRxPlanFor(m,hz,low,w));++accepted;
  for(uint8_t i=0;i<RX_PLAN_WORDS;i++)for(uint8_t b=0;b<32;b++){
   w[i]^=1UL<<b;assert(!guardedRxPlanFor(m,hz,low,w));w[i]^=1UL<<b;++strictRejected;
  }
  assert(!guardedRxPlanFor(m,hz==450000000?hz-1000:hz+1000,low,w));
  assert(!guardedRxPlanFor(m==1?2:1,hz,low,w));
  if(m==3)assert(!guardedRxPlanFor(m,hz,!low,w));
  // Every changed address bit must fail before the first GPIO write.
  for(uint8_t i=0;i<RX_PLAN_WORDS;i++)for(uint8_t b=0;b<4;b++){
   w[i]^=1UL<<b;assert(!guardedRxPlan(w));w[i]^=1UL<<b;++rejected;
  }
  // RX R0 direction/mux bits and every PA-related R2 bit.
  for(uint8_t b=27;b<32;b++){w[5]^=1UL<<b;assert(!guardedRxPlan(w));w[5]^=1UL<<b;++rejected;}
  for(uint8_t b=7;b<19;b++){w[6]^=1UL<<b;assert(!guardedRxPlan(w));w[6]^=1UL<<b;++rejected;}
  // Reject arbitrary test-register words and out-of-order plans.
  w[13]^=1UL<<4;assert(!guardedRxPlan(w));w[13]^=1UL<<4;++rejected;
  uint32_t tmp=w[0];w[0]=w[5];w[5]=tmp;assert(!guardedRxPlan(w));++rejected;
 }
 static_assert((PA_OFF_WORD&15)==2&&!(PA_OFF_WORD&0x0007ff80UL),"PA disable word");
 printf("%lu valid plans and %lu unsafe plan mutations rejected PASS\n",accepted,rejected);
 printf("%lu full-plan bit mutations rejected; wrong frequency/mode/YSF profile rejected PASS\n",strictRejected);
}
