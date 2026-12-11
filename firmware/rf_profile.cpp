#include "rf_profile.h"
bool adfReg0(uint32_t hz,bool rx,uint32_t& word){
 uint32_t pfd;
 if(hz>=VHF_MIN_HZ&&hz<=VHF_MAX_HZ)pfd=3686400UL;
 else if(hz>=UHF_MIN_HZ&&hz<=UHF_MAX_HZ)pfd=7372800UL;
 else return false;
 uint32_t f=hz-(rx?100000UL:0UL),n=f/pfd,r=f%pfd;
 uint16_t frac=0;
 // 15-bit fractional divider, round to nearest, without 64-bit arithmetic.
 for(uint8_t i=0;i<15;i++){r*=2;frac<<=1;if(r>=pfd){r-=pfd;frac|=1;}}
 if(r*2>=pfd){++frac;if(frac==32768U){frac=0;++n;}}
 if(n>255)return false;
 word=(uint32_t(rx?3:2)<<27)|(n<<19)|(uint32_t(frac)<<4);
 return true;
}
