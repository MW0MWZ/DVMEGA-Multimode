#include "rf_hw_sequence.h"
#include <cassert>
#include <cstdio>
#include <vector>
struct Pins{
 static bool d,c,l;static void (*hook)();static unsigned countdown;static uint32_t word;static std::vector<uint32_t> writes;
 static void data(bool v){assert(!c);d=v;}
 static void clock(bool v){if(v&&!c){assert(!l);word=(word<<1)|d;if(hook&&countdown&&!--countdown)hook();}c=v;}
 static void latch(bool v){if(v&&!l){assert(!c);writes.push_back(word);}l=v;}
 static void delay(){}
};
void (*Pins::hook)()=nullptr;unsigned Pins::countdown=0;
bool Pins::d=false,Pins::c=false,Pins::l=false;uint32_t Pins::word=0;std::vector<uint32_t> Pins::writes;
static RfHardwareSequence<Pins>* current;
static void inject(){current->requestFault();}
int main(){unsigned count=0;for(uint8_t m:{1,2,3,4,5,7})for(bool low:{false,true})for(uint32_t hz=430000000;hz<=450000000;hz+=1000000){uint32_t p[RX_PLAN_WORDS],t0,t2;assert(adfRxPlan(m,hz,low,p));assert(adfTxHostWords(hz,p[6],128,255,t0,t2));for(unsigned fault=0;fault<8;fault++){
 Pins::writes.clear();RfHardwareSequence<Pins> hw;assert(hw.beginRX(p[5],p[6]));assert(!hw.commitTX()&&!hw.commitRX());assert(Pins::writes.size()==2);
 if(fault!=1){assert(hw.prepareTX(t0,t2));assert(Pins::writes.back()==t2);assert(!hw.commitTX());if(fault!=2){assert(hw.armTX());if(fault!=3){assert(hw.commitTX());assert(Pins::writes.back()==t0);if(fault!=4){assert(hw.prepareRX());assert(!hw.commitRX());if(fault!=5){assert(hw.armRX());if(fault!=6){assert(hw.commitRX());assert(Pins::writes.back()==p[5]);if(fault!=7){assert(hw.finishRX());assert(hw.phase()==hw.RX);assert(Pins::writes.back()==p[6]);}}}}}}}
 if(fault){auto n=Pins::writes.size();hw.requestFault();assert(!hw.armTX()&&!hw.commitTX()&&!hw.armRX()&&!hw.commitRX());assert(Pins::writes.size()==n);hw.shutdown();assert(Pins::writes.size()==n+3);assert(Pins::writes[n]==PA_OFF_WORD&&Pins::writes[n+1]==p[5]&&Pins::writes[n+2]==p[6]);assert(hw.inhibitPending()&&hw.phase()==hw.FAULT);assert(!hw.prepareTX(t0,t2));}count++;
 }}
 unsigned injected=0;uint32_t p[RX_PLAN_WORDS],t0,t2;assert(adfRxPlan(2,435000000,false,p));assert(adfTxHostWords(435000000,p[6],128,255,t0,t2));
 for(unsigned i=1;i<=64;i++) {Pins::writes.clear();RfHardwareSequence<Pins> hw;current=&hw;assert(hw.beginRX(p[5],p[6]));Pins::hook=inject;Pins::countdown=i;assert(!hw.prepareTX(t0,t2));Pins::hook=nullptr;assert(!hw.armTX()&&!hw.commitTX());assert(Pins::writes.size()==(i<=32?2:3));hw.shutdown();assert(Pins::writes[Pins::writes.size()-3]==PA_OFF_WORD);injected++;}
 // Reproduce a transport fault between the outer check and beginRX.
 // The inner permission gate must leave the inhibit asserted, without latching.
 unsigned rxFaults=0;
 for(unsigned i=0;i<=64;i++){
  Pins::writes.clear();RfHardwareSequence<Pins> hw;current=&hw;hw.requestFault();
  if(i==0){assert(!hw.beginRX(p[5],p[6],[](){return false;}));assert(Pins::writes.empty());}
  else {Pins::hook=inject;Pins::countdown=i;assert(!hw.beginRX(p[5],p[6],[](){return true;}));Pins::hook=nullptr;assert(Pins::writes.size()==(i<=32?0:1));}
  assert(hw.inhibitPending()&&hw.phase()==hw.FAULT);assert(!hw.prepareTX(t0,t2)&&!hw.commitTX());
  hw.shutdown();assert(Pins::writes[Pins::writes.size()-3]==PA_OFF_WORD);rxFaults++;
 }
 printf("%u RX entry and mid-shift fault cases PASS\n",rxFaults);
 printf("%u injected fault points during TX preparation shifts PASS\n",injected);printf("%u candidate physical sequence cases, including 7 fault positions: no stale latch, PA-off first on shutdown, no RF clock dependency PASS\n",count);}
