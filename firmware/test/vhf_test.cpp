// Copyright (C) 2026 MW0MWZ
// SPDX-License-Identifier: GPL-2.0-or-later
// The VHF radio of a dual-band DVMEGA: its register words against stock
// HR3.26's, and the host protocol's band rules. Native only; no RF.
#include "modem.h"
#include "adf_rx_plan.h"
#include "rf_profile.h"
#include "rf_tx_plan.h"
#include "rx_guard.h"
#include <vector>
#include <cassert>
#include <cstdio>
#include <initializer_list>
static std::vector<uint8_t> output;
void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
static void ack(uint8_t c){assert((output==std::vector<uint8_t>{0xe0,4,0x70,c}));}
static void nak(uint8_t c,uint8_t e){assert((output==std::vector<uint8_t>{0xe0,5,0x7f,c,e}));}
static std::vector<uint8_t> freq(uint32_t rx,uint32_t tx,uint32_t poc){std::vector<uint8_t> f(14,0);for(int i=0;i<4;i++){f[1+i]=rx>>(8*i);f[5+i]=tx>>(8*i);f[10+i]=poc>>(8*i);}f[9]=255;return f;}
static unsigned dev(uint32_t r2){return (r2>>19)&511;}
int main(){
 unsigned cases=0;
 // R0: stock's formula at VHF, PFD_eff 3.6864 MHz, LO 100 kHz low in RX.
 uint32_t w;
 assert(adfReg0(145000000UL,true,w)&&w==((3UL<<27)|(39UL<<19)|(10048UL<<4)));++cases;
 assert(adfReg0(145000000UL,false,w)&&(w>>27)==2);++cases;
 // Register words per mode against UHF and stock VHF.
 for(uint8_t m:{1,2,3,4,5,6,7})for(bool low:{false,true}){
  if(m==6)continue; // POCSAG has its own check below
  uint32_t v[RX_PLAN_WORDS],u[RX_PLAN_WORDS];
  assert(adfRxPlan(m,145000000UL,low,v)&&adfRxPlan(m,435000000UL,low,u));
  assert(guardedRxPlanFor(m,145000000UL,low,v));
  assert(v[0]==(m==1?0x021F5021UL:0x021FD021UL));
  if(m==1){
   assert(v[1]==0x2A4D8053UL&&v[2]==0x00293814UL);
   assert(v[6]==(0x00B01892UL&~TX_PA_MASK)); // stock D-Star VHF TX word, PA off
  }else{
   assert(v[1]==u[1]&&v[2]==u[2]);
   assert(dev(v[6])==2*dev(u[6])&&(v[6]&~TX_DEVIATION_MASK)==(u[6]&~TX_DEVIATION_MASK));
  }
  if(m==2)assert(v[6]==(0x0065D0F2UL&~TX_PA_MASK)); // stock DMR VHF
  if(m==3&&!low)assert(v[6]==(0x0085D0F2UL&~TX_PA_MASK)); // stock YSF VHF
  for(unsigned i=3;i<RX_PLAN_WORDS;i++)if(i!=5&&i!=6)assert(v[i]==u[i]);
  ++cases;
 }
 {uint32_t v[RX_PLAN_WORDS],u[RX_PLAN_WORDS];
  assert(adfRxPlan(6,145000000UL,false,v)&&adfRxPlan(6,435000000UL,false,u));
  assert(dev(v[6])==2*dev(u[6])&&dev(u[6])==40);++cases;} // 4.5 kHz on both

 // Host protocol.
 std::vector<uint8_t> cfg(23,0);cfg[0]=0x82;cfg[1]=0x7f;cfg[2]=10;cfg[6]=1;cfg[17]=100;
 send(2,cfg);ack(2);
 // No VHF radio found: 2 m is refused, 70 cm works.
 send(4,freq(145000000UL,145000000UL,145000000UL));nak(4,4);
 send(4,freq(435000000UL,435000000UL,145000000UL));ack(4);
 send(3,{6});nak(3,4); // POCSAG on 2 m: disabled, voice unaffected
 ++cases;
 // A dual-band board.
 modemSetVHF(true);
 send(4,freq(145000000UL,145000000UL,145000000UL));ack(4);
 assert(adfReg0(145000000UL,false,w)&&modemTxReg()==w);
 // RX and TX on different radios: refused, the old frequencies stay.
 send(4,freq(145000000UL,435000000UL,145000000UL));nak(4,4);
 send(4,freq(435000000UL,145000000UL,145000000UL));nak(4,4);
 assert(modemRxHz()==145000000UL&&modemTxHz()==145000000UL);
 // Out of band on 2 m.
 send(4,freq(143999999UL,143999999UL,435000000UL));nak(4,4);
 send(4,freq(VHF_MAX_HZ+1,VHF_MAX_HZ+1,435000000UL));nak(4,4);
 // Voice on 70 cm, paging on 2 m: a page moves the modem, and so the radio
 // (which follows modemRxHz), to the paging frequency on the VHF radio.
 send(4,freq(435000000UL,435000000UL,145000000UL));ack(4);
 assert(modemRxHz()==435000000UL&&!isVHF(modemRxHz()));
 send(3,{6});ack(3);
 send(0x50,std::vector<uint8_t>(68,0x55));assert(output.empty());
 assert(modemActiveMode()==6&&modemRxHz()==145000000UL&&isVHF(modemRxHz())&&modemTxReg()==w);
 cases+=2;
 printf("%u VHF register and band protocol cases PASS\n",cases);
}
