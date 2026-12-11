#include "rf_bus.h"
#include "rf_edge.h"
#include "rf_tx_plan.h"
#include "adf_rx_plan.h"
#include <cassert>
#include <cstdio>
static void setup(RfBus& b,uint32_t* p){b.reset();for(unsigned i=0;i<RX_PLAN_WORDS;i++)b.writeRXWord(p[i]);assert(b.ready(p[5],p[6]));}
int main(){unsigned cases=0;const unsigned modes[]={1,2,3,4,5,7};for(unsigned mode:modes)for(unsigned low=0;low<2;low++)for(uint32_t hz=430000000;hz<=450000000;hz+=1000000){uint32_t p[RX_PLAN_WORDS],r0,r2;assert(adfRxPlan(mode,hz,low,p));p[5]=(p[5]&0x07ffffffUL)|(3UL<<27);assert(adfTxWords(hz,p[6],0,r0,r2));for(unsigned fault=0;fault<5;fault++){
 RfBus b;setup(b,p);assert(!b.latchTX()&&!b.latchRX());assert(!b.stageTX(p[5],r2));assert(b.latched0()==p[5]&&b.latched2()==p[6]);
 if(fault!=1){assert(b.stageTX(r0,r2));assert(b.latched0()==p[5]&&b.latched2()==r2&&b.staged()==r0);assert(!b.stageRX()&&!b.latchRX());
 if(fault!=2){assert(b.latchTX());assert(b.latched0()==r0&&b.staged()==0);assert(!b.latchTX());if(fault!=3){assert(b.stageRX());assert(b.latched0()==r0&&b.staged()==p[5]);if(fault!=4){assert(b.latchRX());assert(b.phase()==RfBus::RX&&b.latched0()==p[5]&&b.latched2()==p[6]);}}}}
 if(fault){b.abort();assert(b.phase()==RfBus::FAULT&&b.staged()==0&&b.latched0()==p[5]&&b.latched2()==p[6]);assert(!b.latchTX()&&!b.latchRX()&&!b.stageTX(r0,r2));setup(b,p);assert(b.stageTX(r0,r2));}cases++;
 }}printf("%u register lifecycle cases: all six modes, invalid transitions, faults before and after TX latch, RX staging, recovery PASS (dry run)\n",cases);}
