#include "tx_service.h"
#include "rf_edge.h"
#include <vector>
#include <cassert>
#include <cstdio>
static TxService svc;static RfEdge rf;static std::vector<uint8_t> output;
uint16_t transportSpace(){return svc.space();}void transportWrite(bool b){svc.write(b);}bool transportBusy(){return svc.clock.busy();}bool transportAccepting(){return svc.accepting();}bool transportClaimData(){return svc.claimData();}bool transportReleaseData(){return svc.releaseData();}void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
static void ack(){assert(output.size()==4&&output[2]==0x70);}
static std::vector<bool> run(uint8_t mode,uint8_t cmd,unsigned size,unsigned gap,bool delayed){
 rf.reset(true);std::vector<uint8_t> first(size),second(mode==1?12:size);for(unsigned i=1;i<first.size();i++)first[i]=i*17;for(unsigned i=1;i<second.size();i++)second[i]=i*31;
 const uint8_t secondCmd=mode==1?0x11:mode==7?0x46:cmd;
 send(cmd,first);assert(output.empty());if(!delayed){send(secondCmd,second);assert(output.empty());}
 unsigned tx=0,rx=0,wait=0;bool b=false,armed=false,added=!delayed;std::vector<bool> stream;
 for(int j=0;j<50000;j++){
   if(!svc.before())break;modemTick();svc.after();
   if(!armed&&svc.clock.phase()==TxClock::RUNNING){assert(rf.arm(svc.clock,mode!=1,true));armed=true;}
   if(armed){if(!added&&!modemTxPending()&&svc.clock.phase()==TxClock::RUNNING){if(wait++==gap){assert(svc.clock.queued()>0);send(1);assert(output.size()==14);assert(output[5]&1);unsigned offset=mode==1?6:mode==2?8:mode==3?9:mode==4?10:mode==5?11:13;assert(output[offset]>0);send(secondCmd,second);assert(output.empty());added=true;}}
     auto ev=rf.edge(false,false,svc.clock,b);assert(!(ev&RfEdge::FAULT));if(ev&RfEdge::TX_BIT)stream.push_back(b);if(ev&RfEdge::TX_LATCH){tx++;assert(rf.stageRX());}if(ev&RfEdge::RX_LATCH)rx++;rf.edge(true,false,svc.clock,b);
   }
 }
 assert(added&&tx==1&&rx==1&&!svc.clock.busy()&&!modemTxPending());send(3,{0});ack();return stream;
}
int main(){std::vector<uint8_t> cfg(23);cfg[0]=0x80;cfg[1]=0x5f;cfg[6]=1;send(2,cfg);ack();std::vector<uint8_t> f(9);uint32_t hz=433450300;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);send(4,f);ack();
 const uint8_t modes[]={1,2,3,4,5,7},cmds[]={0x10,0x1a,0x20,0x31,0x40,0x45},sizes[]={41,34,121,217,49,49};
 for(int i=0;i<6;i++){auto ref=run(modes[i],cmds[i],sizes[i],0,false);for(unsigned gap: {0U,1U,32U,64U,128U,200U}){auto actual=run(modes[i],cmds[i],sizes[i],gap,true);assert(actual==ref);}printf("mode %u delayed frame at 6 gap lengths: %zu exact bits, single TX/RX transition PASS\n",modes[i],ref.size());}
 // A frame cannot resurrect a queue after the consumer has committed to tail.
 TxClock q;assert(q.begin());assert(q.put(1));assert(q.start());q.setProducerIdle(true);bool bit;assert(q.edge(bit));assert(!q.edge(bit));assert(q.phase()==TxClock::TAIL&&!q.accepting());puts("late frame after tail commit rejected PASS");
}
