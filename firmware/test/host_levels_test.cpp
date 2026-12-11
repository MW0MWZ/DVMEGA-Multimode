#include "modem.h"
#include "rf_tx_plan.h"
#include "rf_bus.h"
#include "adf_rx_plan.h"
#include <vector>
#include <cassert>
#include <cstdio>
static std::vector<uint8_t> output;
void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
int main(){
 const uint8_t modes[]={1,2,3,4,5,7},offsets[]={9,10,11,12,15,21};
 const uint32_t hz=433450300;unsigned long cases=0;
 std::vector<uint8_t> cfg(23),f(10);cfg[0]=0x80;cfg[1]=0x5f;cfg[6]=1;
 for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);
 for(unsigned low=0;low<2;low++)for(unsigned k=0;k<6;k++){
  cfg[0]=0x80|(low?8:0);cfg[3]=modes[k];
  for(unsigned l=0;l<256;l++){
   cfg[offsets[k]]=l;send(2,cfg);assert(output[2]==0x70&&modemTxLevel()==l);
   uint32_t p[RX_PLAN_WORDS];assert(adfRxPlan(modes[k],hz,low,p));p[5]=(p[5]&0x07ffffffUL)|(3UL<<27);
   for(unsigned power=0;power<256;power++){
    f[9]=power;send(4,f);assert(output[2]==0x70&&modemRFPower()==power);
    uint32_t r0,r2;assert(adfTxHostWords(hz,p[6],modemTxLevel(),modemRFPower(),r0,r2));
    assert(((r2&TX_DEVIATION_MASK)>>19)==(((p[6]&TX_DEVIATION_MASK)>>19)*l/128));
    assert((r2&TX_PA_MASK)==(power?((power>>2)<<13)|(0x31<<7):0));
    RfBus b;for(auto w:p)b.writeRXWord(w);assert(b.ready(p[5],p[6])&&b.stageTX(r0,r2)&&b.latchTX()&&b.stageRX()&&b.latchRX());assert(b.latched2()==p[6]);++cases;
   }
  }
 }
 f.resize(9);send(4,f);assert(modemRFPower()==255);cfg[6]=16;send(2,cfg);assert(output[2]==0x7f&&modemTxLevel()==255);
 printf("%lu host deviation/power combinations and RX restore PASS (no RF)\n",cases);
}
