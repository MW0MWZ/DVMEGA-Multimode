#include "ms_clock.h"
#include <cassert>
#include <cstdio>
int main(){
 unsigned cases=0;
 for(unsigned delta=0;delta<65536;delta++){
  for(unsigned rem=0;rem<250;rem++){
   MillisecondClock c(65500);uint16_t t=uint16_t(65500+rem);assert(c.poll(t)==0);
   assert(c.poll(uint16_t(t+delta))==(rem+delta)/250);cases++;
  }
 }
 MillisecondClock c(0);uint16_t t=0;uint64_t total=0;for(unsigned i=0;i<1000000;i++){unsigned d=(i*173U)%65536;t+=d;total+=d;assert(c.poll(t)==uint16_t(total/250));}
 printf("%u exhaustive delta/remainder cases plus 1000000 rollover iterations PASS\n",cases);
}
