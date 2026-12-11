// Register profiles adapted from MMDVM_HS ADF7021.h/.cpp, GPL-2.0-or-later.
// Copyright Jonathan Naylor G4KLX, Jim McLaughlin KI6ZUM, Andy Uribe CA6JAU,
// Danilo DB4PLE; see LICENCE. The ADF7021 receive register set for each mode
// and band.
#include "Arduino.h"
#include "adf_rx_plan.h"
#include "rf_profile.h"
struct Profile {
 uint32_t r3, r4, r2, r10;
 uint16_t r13;
};
constexpr Profile profile(uint32_t r3,uint16_t disc,uint8_t post,uint8_t slicer,
                          uint8_t dev,bool wide,bool invertTX){
 return {
  r3,
  uint32_t(0x334UL|(uint32_t(disc)<<10)|(uint32_t(post)<<20)|(wide?2UL<<30:0)),
  uint32_t(2UL|0x70UL|(invertTX?1UL<<29:0)|(uint32_t((dev+2U)/4U)<<19)),
  0x049E472AUL,
  uint16_t(13U|(uint16_t(slicer)<<4))
 };
}
static const Profile profiles[] PROGMEM={
 {0x2A4CC093UL,0x0045C414UL,0x00500012UL,0x3296473AUL,0x000D}, // stock D-STAR
 {0x364C80D3UL,0x81F6E834UL,0x00300072UL,0x027E472AUL,0x039D}, // stock DMR
 {0x2A4CC093UL,0x80781034UL,0x00400072UL,0x3296472AUL,0x03BD}, // stock YSF high
 profile(0x2A4C80D3,394,6,47,22,false,false), // P25: apply TXInvert in the ISR
 profile(0x2A4CC113,295,7,26,13,false,false), // NXDN: apply TXInvert in the ISR
 // POCSAG 1200 2FSK, TX only. MMDVM_HS 14.7456 MHz R3/R4 (DEMOD_CLK 7.3728 MHz,
 // CDR 192: 1200 bit/s); 4.5 kHz deviation (HS 160, /4 at R=1). No R2 data
 // inversion: TXInvert is applied in the ISR, as for DMR, P25 and NXDN.
 {0x2A4F0093UL,0x80165A84UL,0x01400002UL,0x049E472AUL,0x000D},
 profile(0x2A4CC093,590,7,59,28,true,false), // M17
 profile(0x2A4C80D3,393,20,38,16,true,false) // YSF Narrow: apply TXInvert in the ISR
};
static __attribute__((noinline)) bool planImpl(uint8_t mode,uint32_t hz,bool lowYSF,uint32_t* out,const uint32_t* expected){
#define WORD(i,v) do { const uint32_t value=(v); if(out)out[i]=value; else if(expected[i]!=value)return false; } while(0)
 if(mode<1||mode>8)return false;
 // dPMR (8) is the NXDN 4800 physical layer (TS 102 658: 2400 symbols/s,
 // +-350/+-1050 Hz), so NXDN's register set, as MMDVM_HS with dPMR.
 uint8_t i=mode==3&&lowYSF?7:mode==8?4:mode-1;
 Profile p;
#ifdef __AVR__
 memcpy_P(&p,&profiles[i],sizeof p);
#else
 p=profiles[i];
#endif
 // HR3.26 uses RF divide-by-two and the SPI data interface on both radios.
 uint32_t r0;
 if(!adfReg0(hz,true,r0))return false;
 uint32_t r1;
 if(isVHF(hz)){
  // Stock VHF: R=2 and the external VCO inductor (R1 0x021F5021 D-Star,
  // 0x021FD021 DMR/YSF). D-Star has its own clocks, demodulator and
  // deviation (R3 0x2A4D8053, R4 0x00293814, R2 TFD 22). The other modes
  // keep their UHF words; at R=2 one deviation step is half as many Hz, so
  // the TFD doubles, as stock's DMR (6 to 12) and YSF (8 to 16) do.
  r1=mode==1?0x021F5021UL:0x021FD021UL;
  if(mode==1){p.r3=0x2A4D8053UL;p.r4=0x00293814UL;p.r2=0x00B00012UL;}
  else p.r2=(p.r2&~0x0ff80000UL)|((p.r2&0x0ff80000UL)<<1);
 }else r1=mode==1?0x00575011UL:0x0047D011UL;
 WORD(0,r1);
 // Stock's IF filter for DMR and YSF high deviation, as HR3.26.
 bool stockIF=mode==2;
 stockIF|=mode==3&&!lowYSF;
 WORD(1,p.r3);WORD(2,p.r4);WORD(3,stockIF?0x05070E06UL:0x05070E16UL);
 WORD(4,0x000024F5UL);WORD(5,r0);WORD(6,p.r2);WORD(7,0x0000000EUL);
 WORD(8,ADF_R9_GAIN);WORD(9,p.r10);WORD(10,0x0000003BUL);WORD(11,0x0000010CUL);
 WORD(12,p.r13);WORD(13,0x000E000FUL);
#undef WORD
 return true;
}

bool adfRxPlan(uint8_t mode,uint32_t hz,bool lowYSF,uint32_t (&out)[RX_PLAN_WORDS]){return planImpl(mode,hz,lowYSF,out,nullptr);}
bool adfRxPlanMatches(uint8_t mode,uint32_t hz,bool lowYSF,const uint32_t (&expected)[RX_PLAN_WORDS]){return planImpl(mode,hz,lowYSF,nullptr,expected);}
