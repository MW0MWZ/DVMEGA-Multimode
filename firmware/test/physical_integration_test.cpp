#include "tx_service.h"
#include "rf_edge_dispatch.h"
#include "rf_hw_sequence.h"
#include <vector>
#include <cassert>
#include <cstdio>
struct Pins {
 static bool d,c,l,txbit; static uint32_t word; static unsigned delayCalls; static std::vector<uint32_t> writes; static std::vector<bool> dataAtLatch;
 static void data(bool v){assert(!c);d=v;} static void clock(bool v){if(v&&!c){assert(!l);word=(word<<1)|d;}c=v;} static void latch(bool v){if(v&&!l){assert(!c);writes.push_back(word);dataAtLatch.push_back(txbit);}l=v;} static void delay(){} static void tx(bool b){txbit=b;} static bool txDeadline(){return true;} static bool rxDelay(){++delayCalls;return true;}
};
bool Pins::d=false,Pins::c=false,Pins::l=false,Pins::txbit=false;uint32_t Pins::word=0;unsigned Pins::delayCalls=0;std::vector<uint32_t> Pins::writes;std::vector<bool> Pins::dataAtLatch;
static TxService svc;static RfEdge rf;static std::vector<uint8_t> output;
uint16_t transportSpace(){return svc.space();}void transportWrite(bool b){svc.write(b);}bool transportBusy(){return svc.clock.busy();}bool transportAccepting(){return svc.accepting();}bool transportClaimData(){return svc.claimData();}bool transportReleaseData(){return svc.releaseData();}void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
int main(){std::vector<uint8_t> cfg(23);cfg[0]=0x82;cfg[1]=0x5f;cfg[6]=1;for(auto i:{9,10,11,12,15,21})cfg[i]=128;send(2,cfg);assert(output[2]==0x70);std::vector<uint8_t> f(10);uint32_t hz=433450300;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);f[9]=255;send(4,f);assert(output[2]==0x70);
const uint8_t modes[]={1,2,3,4,5,7},cmds[]={0x10,0x1a,0x20,0x31,0x40,0x45},sizes[]={41,34,121,217,49,49};unsigned scenarios=0;
for(int i=0;i<6;i++)for(unsigned fault=0;fault<4;fault++){
 RfHardwareSequence<Pins> hw;rf.reset(true);Pins::writes.clear();Pins::dataAtLatch.clear();Pins::delayCalls=0;Pins::tx(false);uint32_t p[RX_PLAN_WORDS],r0,r2;assert(adfRxPlan(modes[i],hz,false,p));assert(hw.beginRX(p[5],p[6]));assert(adfTxHostWords(hz,p[6],128,255,r0,r2));send(cmds[i],std::vector<uint8_t>(sizes[i]));assert(output.empty());uint32_t start=modemBits();unsigned tx=0,rx=0,count=0;bool b=false,armed=false,staged=false,failed=false;
 for(int j=0;j<30000;j++){
  if(!svc.before())break;modemTick();svc.after();
  if(!armed&&svc.clock.phase()==TxClock::RUNNING){assert(hw.prepareTX(r0,r2));assert(hw.armTX());assert(rf.arm(svc.clock,modes[i]!=1,true));armed=true;if(fault==1){failed=true;break;}}
  if(armed){uint8_t ev=rf.edge(false,false,svc.clock,b);assert(dispatchRfTransition<Pins>(hw,ev,b,modes[i]!=1,modemTxPinInvert()));if(ev&RfEdge::TX_BIT)count++;
   if(ev&RfEdge::TX_LATCH){tx++;assert(Pins::writes.back()==r0&&Pins::dataAtLatch.back()==(modes[i]==1?b:!b));assert(hw.prepareRX());assert(hw.armRX());assert(rf.stageRX());staged=true;if(fault==2){failed=true;break;}}
   if(fault==3&&staged&&count>=32){failed=true;break;}
   if(ev&RfEdge::RX_LATCH){rx++;assert(Pins::writes.back()==p[5]);assert(hw.finishRX());assert(Pins::writes.back()==p[6]);}
   rf.edge(true,false,svc.clock,b);
  }
 }
 if(fault){assert(failed);hw.requestFault();rf.fault(svc.clock);assert(!dispatchRfTransition<Pins>(hw,RfEdge::TX_LATCH,false,false));assert(!dispatchRfTransition<Pins>(hw,RfEdge::RX_LATCH,false,false));auto n=Pins::writes.size();hw.shutdown();assert(Pins::writes.size()==n+3&&Pins::writes[n]==PA_OFF_WORD&&Pins::writes[n+1]==p[5]&&Pins::writes[n+2]==p[6]);assert(!svc.before());}
 else {assert(tx==1&&rx==1&&count==modemBits()-start&&count>0&&Pins::txbit==(modes[i]!=1));assert(Pins::delayCalls==(modes[i]!=1));assert((Pins::writes==std::vector<uint32_t>{p[6],p[5],r2,r0,p[5],p[6]}));printf("mode %u: %u %s bits, GPIO shift/latch order and RX cleanup PASS\n",modes[i],count,modes[i]==1?"non-inverted (stock D-Star)":"inverted");}
 assert(!svc.clock.busy()&&!modemTxPending());send(3,{0});assert(output[2]==0x70);scenarios++;
}
printf("%u combined host/edge/physical-register scenarios, including 18 fault cases PASS\n",scenarios);
}
