#include "rf_profile.h"
bool uhfReg0(uint32_t hz,bool rx,uint32_t& word){
 if(hz<420000000UL||hz>450000000UL)return false;
 constexpr uint32_t pfd=7372800UL;
 uint32_t f=hz-(rx?100000UL:0UL),n=f/pfd,r=f%pfd;
 uint16_t frac=0;
 // 15-bit fractional divider, round to nearest, without 64-bit arithmetic.
 for(uint8_t i=0;i<15;i++){r*=2;frac<<=1;if(r>=pfd){r-=pfd;frac|=1;}}
 if(r*2>=pfd){++frac;if(frac==32768U){frac=0;++n;}}
 if(n>255)return false;
 word=(uint32_t(rx?3:2)<<27)|(n<<19)|(uint32_t(frac)<<4);
 return true;
}
