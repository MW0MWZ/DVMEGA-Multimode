#include "tx_service.h"
#include "rf_edge.h"
#include <vector>
#include <cassert>
#include <cstdio>
static TxService svc;static RfEdge rf;static std::vector<uint8_t> out;
uint16_t transportSpace(){return svc.space();}void transportWrite(bool b){svc.write(b);}bool transportBusy(){return svc.clock.busy();}bool transportAccepting(){return svc.accepting();}bool transportClaimData(){return svc.claimData();}bool transportReleaseData(){return svc.releaseData();}void modemOutput(uint8_t b){out.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){out.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
static void ack(){assert(out.size()==4&&out[2]==0x70);}
static void testHostPolling() {
 send(3,{4});ack();
 rf.reset(true);
 const std::vector<uint8_t> header(100,0x55), ldu(217,0x33), term(19,0x21);
 unsigned sent=0;
 size_t bits=0;
 bool armed=false, bit=false;
 // A 250 ms host poll at 9600 bps. WPSD keeps one credit in reserve.
 for(unsigned edge=0;edge<24000;edge++){
  if(edge%2400==0&&sent<10){
   send(1);
   uint8_t credits=out[10];
   while(credits>1&&sent<10){
    send(sent==0?0x30:0x31,sent==0?header:sent==9?term:ldu);
    assert(out.empty());
    ++sent;
    --credits;
   }
  }
  if(!svc.before())break;
  modemTick();svc.after();
  if(!armed&&svc.clock.phase()==TxClock::RUNNING){
   assert(rf.arm(svc.clock,true,true));
   armed=true;
  }
  if(armed){
   const auto event=rf.edge(false,false,svc.clock,bit);
   assert(!(event&RfEdge::FAULT));
   if(event&RfEdge::TX_BIT)++bits;
   if(event&RfEdge::TX_LATCH)assert(rf.stageRX());
   rf.edge(true,false,svc.clock,bit);
  }
 }
 assert(sent==10&&!svc.clock.busy()&&bits==(60+99+8*216+18)*8);
 send(3,{0});ack();
}

int main(){std::vector<uint8_t> cfg(23);cfg[0]=0x80;cfg[1]=8;send(2,cfg);ack();std::vector<uint8_t> f(9);uint32_t hz=433450300;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);send(4,f);ack();
 unsigned cases=0;
 for(unsigned n=18;n<=250;n++){
  send(3,{4});ack();rf.reset(true);std::vector<uint8_t> a(n+1),b(n+1);for(unsigned i=1;i<=n;i++){a[i]=(i*37+n)&255;b[i]=(i*19+n)&255;}
  send(0x31,a);assert(out.empty());bool added=false,armed=false,bit=false;std::vector<bool> actual,expected;
  auto append=[&](uint8_t v){for(int k=7;k>=0;k--)expected.push_back((v>>k)&1);};for(int i=0;i<60;i++)append(0x77);for(unsigned i=1;i<=n;i++)append(a[i]);for(unsigned i=1;i<=n;i++)append(b[i]);
  for(unsigned j=0;j<30000;j++){
   if(!svc.before())break;modemTick();svc.after();
   if(!armed&&svc.clock.phase()==TxClock::RUNNING){assert(rf.arm(svc.clock,true,true));armed=true;}
   if(armed){if(!added&&actual.size()>=480+8*n-128){send(0x31,b);assert(out.empty());added=true;}
    auto ev=rf.edge(false,false,svc.clock,bit);assert(!(ev&RfEdge::FAULT));if(ev&RfEdge::TX_BIT)actual.push_back(bit);if(ev&RfEdge::TX_LATCH)assert(rf.stageRX());rf.edge(true,false,svc.clock,bit);}
  }
  assert(added&&!svc.clock.busy()&&actual==expected);send(3,{0});ack();cases++;
 }
 printf("%u P25 length cases, 18..250 bytes, two frames, exact preamble/payload bits, delayed second frame PASS\n",cases);
 testHostPolling();
 puts("P25 header, eight LDUs and terminator under 250 ms host polling PASS");
}
