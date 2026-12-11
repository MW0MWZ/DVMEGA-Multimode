#include "tx_service.h"
#include "rf_edge.h"
#include "rf_bus.h"
#include "adf_rx_plan.h"
#include "rf_tx_plan.h"
#include <vector>
#include <cassert>
#include <cstdio>
static RfBus bus;static TxService svc;static RfEdge rf;static std::vector<uint8_t> output;
uint16_t transportSpace(){return svc.space();}void transportWrite(bool b){svc.write(b);}bool transportBusy(){return svc.clock.busy();}bool transportAccepting(){return svc.accepting();}
bool transportClaimData(){return svc.claimData();}
bool transportReleaseData(){return svc.releaseData();}void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
int main(){std::vector<uint8_t> cfg(23);cfg[0]=0x80;cfg[1]=0x5f;cfg[6]=1;send(2,cfg);assert(output[2]==0x70);std::vector<uint8_t> f(9);uint32_t hz=433450300;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);send(4,f);assert(output[2]==0x70);
const uint8_t modes[]={1,2,3,4,5,7},cmds[]={0x10,0x1a,0x20,0x31,0x40,0x45},sizes[]={41,34,121,217,49,49};
for(int i=0;i<6;i++){rf.reset(true);bus.reset();uint32_t p[RX_PLAN_WORDS],r0,r2;assert(adfRxPlan(modes[i],hz,false,p));p[5]=(p[5]&0x07ffffffUL)|(3UL<<27);for(unsigned k=0;k<RX_PLAN_WORDS;k++)bus.writeRXWord(p[k]);assert(bus.ready(p[5],p[6]));assert(adfTxWords(hz,p[6],0,r0,r2));send(cmds[i],std::vector<uint8_t>(sizes[i]));assert(output.empty());uint32_t start=modemBits();unsigned tx=0,rx=0,count=0;bool b=false,armed=false;for(int j=0;j<30000;j++){if(!svc.before())break;modemTick();svc.after();if(!armed&&svc.clock.phase()==TxClock::RUNNING){assert(bus.stageTX(r0,r2));assert(rf.arm(svc.clock,modes[i]!=1,true));armed=true;}if(armed){uint8_t ev=rf.edge(false,false,svc.clock,b);assert(!(ev&RfEdge::FAULT));if(ev&RfEdge::TX_BIT)count++;if(ev&RfEdge::TX_LATCH){tx++;assert(bus.latchTX());assert(bus.latched0()==r0);assert(bus.stageRX());assert(rf.stageRX());}if(ev&RfEdge::RX_LATCH){rx++;assert(bus.latchRX());assert(bus.latched0()==p[5]&&bus.latched2()==p[6]);}rf.edge(true,false,svc.clock,b);}}assert(tx==1&&rx==1&&count==modemBits()-start&&count>0);assert(!svc.clock.busy()&&!modemTxPending());send(3,{0});assert(output[2]==0x70);printf("mode %u host-to-external-edge handoff: %u bits, exactly one TX and RX latch PASS\n",modes[i],count);}
}
