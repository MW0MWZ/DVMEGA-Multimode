#include "adf_rx_plan.h"
#include "host_watchdog.h"
#include "modem.h"
#include "tx_service.h"
#include "rf_bus.h"
#include <vector>
#include <cassert>
#include <cstdio>
static HostWatchdog host;
static TxService tx;
static RfBus bus;
static uint16_t now;
static std::vector<uint8_t> out;
void transportStatusPoll(){host.renew(now);}
void modemOutput(uint8_t b){out.push_back(b);}
uint16_t transportSpace(){return tx.space();}
void transportWrite(bool b){tx.write(b);}
bool transportBusy(){return tx.clock.busy();}
bool transportAccepting(){return host.ready()&&tx.accepting();}
bool transportClaimData(){return host.ready()&&tx.claimData();}
bool transportReleaseData(){return tx.releaseData();}
static void send(uint8_t c,const std::vector<uint8_t>& p={}){out.clear();modemFeed(0xe0);modemFeed(uint8_t(p.size()+3));modemFeed(c);for(auto b:p)modemFeed(b);}
static void abortHost(){bus.abort();tx.clock.reset();modemHostLost();}
static void tick(uint16_t t){now=t;if(host.tick(now))abortHost();}
static void config(){std::vector<uint8_t> cfg(23);cfg[0]=0x80;cfg[1]=0x5f;send(2,cfg);assert(out[2]==0x70);std::vector<uint8_t> f(9);uint32_t hz=433450000;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);send(4,f);assert(out[2]==0x70);}
int main(){
 unsigned cases=0;
 // Exhaust every 16-bit timer start, including wrap, with deadline boundaries.
 for(unsigned t=0;t<65536;t++){HostWatchdog w;assert(!w.ready());w.renew(t);assert(!w.tick(uint16_t(t+1999)));assert(w.ready());assert(w.tick(uint16_t(t+2000)));assert(!w.ready());assert(!w.tick(uint16_t(t+2001)));cases++;}
 config();send(0x40,std::vector<uint8_t>(49));assert(out[2]==0x7f&&out[4]==5);send(1,{1});assert(!host.ready());
 const uint8_t modes[]={1,2,3,4,5,7},cmds[]={0x10,0x1a,0x20,0x31,0x40,0x45},sizes[]={41,34,121,217,49,49};
 for(unsigned i=0;i<6;i++)for(unsigned phase=0;phase<3;phase++){
   now=uint16_t(64000+phase*100);send(1);assert(host.ready()&&out[1]==14);send(cmds[i],std::vector<uint8_t>(sizes[i]));assert(out.empty()&&modemTxPending()&&modemActiveMode()==modes[i]);
   if(phase){modemTick();assert(tx.clock.phase()==TxClock::PRIMING);tx.after();assert(tx.clock.phase()==TxClock::RUNNING);}
   if(phase==2){uint32_t w[RX_PLAN_WORDS],r0,r2;assert(adfRxPlan(modes[i],433450000,false,w));w[5]=(w[5]&0x07ffffffUL)|(3UL<<27);bus.reset();bus.writeRXWord(w[5]);bus.writeRXWord(w[6]);assert(bus.ready(w[5],w[6]));assert(adfTxHostWords(433450000,w[6],128,255,r0,r2));assert(bus.stageTX(r0,r2)&&bus.latchTX());}
   uint16_t start=now;tick(uint16_t(start+1999));assert(host.ready()&&modemTxPending());send(1,{0});assert(out[2]==0x7f);tick(uint16_t(start+2000));assert(!host.ready()&&!modemTxPending()&&!transportBusy()&&modemActiveMode()==0&&bus.phase()==RfBus::FAULT);assert(!bus.latchTX());send(cmds[i],std::vector<uint8_t>(sizes[i]));assert(out[2]==0x7f&&out[4]==5);cases++;
 }
 now=500;send(1);tick(2499);send(1);tick(4498);assert(host.ready());tick(4499);assert(!host.ready());
 printf("%u timer and six-mode queued/priming/latched host-loss cases PASS (dry-run)\n",cases);
}
