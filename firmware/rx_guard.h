#pragma once
#include <stdint.h>
#include "adf_rx_plan.h"
// Checks a receive register set before it is written: only the expected
// registers and values, no TX R0, PA bits, test register or test DAC mode.
static inline bool rxPlanWord(uint8_t i,uint32_t w){
 switch(i){
 case 0:return w==0x00575011UL||w==0x0047D011UL||w==0x021F5021UL||w==0x021FD021UL;
 case 1:return (w&15)==3;
 case 2:return (w&15)==4;
 case 3:
  return w==0x05070E06UL||w==0x05070E16UL;
 case 4:return w==0x000024F5UL;
 case 5:return (w&15)==0&&(w>>27)==3;
 case 6:return (w&15)==2&&!(w&0x0007FF80UL);
 case 7:return w==0x0000000EUL;
 case 8:return w==ADF_R9_GAIN;
 case 9:
  return w==0x027E472AUL||w==0x049E472AUL||w==0x3296473AUL||w==0x3296472AUL;
 case 10:return w==0x0000003BUL;
 case 11:return w==0x0000010CUL;
 case 12:return (w&15)==13;
 case 13:return w==0x000E000FUL;
 default:return false;
 }
}
static inline bool guardedRxPlan(const uint32_t (&w)[RX_PLAN_WORDS]){
 for(uint8_t i=0;i<RX_PLAN_WORDS;i++)if(!rxPlanWord(i,w[i]))return false;
 return true;
}
constexpr uint32_t PA_OFF_WORD=0x00000002UL;

// Binds the whole register set to the requested mode, frequency and
// deviation, rather than trusting only register addresses.
static inline bool guardedRxPlanFor(uint8_t mode,uint32_t hz,bool lowYSF,const uint32_t (&w)[RX_PLAN_WORDS]){
 if(!guardedRxPlan(w))return false;
 return adfRxPlanMatches(mode,hz,lowYSF,w);
}
