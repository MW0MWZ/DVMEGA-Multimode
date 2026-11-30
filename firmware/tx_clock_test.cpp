#include "tx_service.h"
#include <vector>
#include <cassert>
#include <cstdio>
static TxService svc;
static std::vector<uint8_t> output;
uint16_t transportSpace(){return svc.space();}
void transportWrite(bool b){svc.write(b);}
bool transportBusy(){return svc.clock.busy();}
bool transportAccepting(){return svc.accepting();}
bool transportClaimData(){return svc.claimData();}
bool transportReleaseData(){return svc.releaseData();}
void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
static void nak(uint8_t c,uint8_t e){assert((output==std::vector<uint8_t>{0xe0,5,0x7f,c,e}));}
static void step(){if(svc.before()){modemTick();svc.after();}}
int main(){
 TxClock q;assert(q.begin());for(int i=0;i<255;i++)assert(q.put(i&1));assert(!q.put(0));assert(q.start());bool b;for(int i=0;i<255;i++){assert(q.edge(b));assert(b==bool(i&1));}assert(!q.edge(b)&&q.phase()==TxClock::FAULT);q.reset();assert(q.begin());assert(q.put(1));assert(q.start());q.finish();assert(q.edge(b)&&b);assert(!q.edge(b)&&q.phase()==TxClock::TAIL);assert(!q.edge(b));assert(!q.edge(b)&&q.phase()==TxClock::COMPLETE);puts("queue full, order, underflow and tail PASS");
 std::vector<uint8_t> cfg(23);cfg[0]=0x80;cfg[1]=0x5f;cfg[6]=1;send(2,cfg);assert(output[2]==0x70);std::vector<uint8_t> f(9);uint32_t hz=433450300;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);send(4,f);assert(output[2]==0x70);
 const uint8_t modes[]={1,2,3,4,5,7},cmds[]={0x10,0x1a,0x20,0x31,0x40,0x45},sizes[]={41,34,121,217,49,49};
 for(int i=0;i<6;i++){send(cmds[i],std::vector<uint8_t>(sizes[i]));assert(output.empty());unsigned consumed=0;uint32_t start=modemBits();bool checkedTail=false;for(int j=0;j<30000;j++){step();if(svc.clock.phase()==TxClock::RUNNING||svc.clock.phase()==TxClock::TAIL){if(svc.clock.edge(b))consumed++;}assert(svc.clock.phase()!=TxClock::FAULT);if(svc.clock.phase()==TxClock::TAIL&&!checkedTail){send(3,{0});nak(3,5);send(cmds[i],std::vector<uint8_t>(sizes[i]));nak(cmds[i],5);checkedTail=true;}if(!svc.clock.busy()&&!modemTxPending())break;}assert(consumed==modemBits()-start&&consumed>0&&checkedTail);send(3,{0});assert(output[2]==0x70);printf("mode %u clocked TX %u bits, busy through tail PASS\n",modes[i],consumed);}
 send(0x40,std::vector<uint8_t>(49));for(int j=0;j<100;j++)step();assert(svc.clock.phase()==TxClock::RUNNING);while(svc.clock.phase()==TxClock::RUNNING)svc.clock.edge(b);assert(svc.clock.phase()==TxClock::FAULT);step();assert(!svc.clock.busy()&&!modemTxPending());send(3,{0});assert(output[2]==0x70);puts("underrun abort and recovery PASS");
}
