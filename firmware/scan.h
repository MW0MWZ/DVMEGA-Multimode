#pragma once
#include "modem.h"
// Time in monotonic milliseconds modulo 65536. Call more often than wrap.
// DMR gets twice the dwell, following MMDVM_HS IO.cpp. No retune while locked.
class ModeScan {
 uint16_t since=0; uint8_t last=0; bool running=false;
 public:
 bool tick(uint16_t now){
   if(!modemCanScan()){running=false;return false;}
   uint8_t active=modemActiveMode();
   if(!running||last!=active){since=now;last=active;running=true;if(active)return false;}
   else if(active&&uint16_t(now-since)<(active==2?400:200))return false;
   uint8_t next=active;
   // 1-5, 7 (M17), 8 (dPMR); 6 (POCSAG) transmits only.
   for(uint8_t i=0;i<7;i++){
     next=next==8?1:next==5?7:next+1;
     uint8_t mask=uint8_t(1U<<(next-1));
     if(modemEnabled()&mask){since=now;if(next==active)return false;last=next;return modemScanSelect(next);}
   }
   return false;
 }
};
