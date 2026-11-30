#include "modem.h"
#include "scan.h"
#include <vector>
#include <cassert>
#include <cstdio>
static std::vector<uint8_t> out;
void modemOutput(uint8_t b){out.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){out.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
static void ack(uint8_t c){assert((out==std::vector<uint8_t>{0xe0,4,0x70,c}));}
static void nak(uint8_t c){assert((out==std::vector<uint8_t>{0xe0,5,0x7f,c,2}));}
int main(){std::vector<uint8_t> cfg(23);cfg[0]=0x83;cfg[1]=0x5f;cfg[6]=1;send(2,cfg);ack(2);assert(!modemRxReady()&&modemInvertRX()&&modemInvertTX());
 std::vector<uint8_t> f(9);uint32_t hz=433450300;for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(i*8);send(4,f);ack(4);assert(!modemRxReady());
 ModeScan scan;assert(scan.tick(0));assert(modemRxReady());const uint8_t modes[]={1,2,3,4,5,7},cmds[]={0x10,0x1a,0x20,0x31,0x40,0x45};
 for(int i=0;i<6;i++){uint16_t g=modemRFGeneration();send(3,{modes[i]});ack(3);assert(modemRxReady());if(i)assert(g!=modemRFGeneration());send(1);assert(out.size()==14);for(int n=6;n<14;n++)assert(out[n]==0);send(cmds[i],std::vector<uint8_t>(217));nak(cmds[i]);modemTick();assert(modemBits()==0);}
 uint16_t g=modemRFGeneration();send(4,f);ack(4);assert(g!=modemRFGeneration());send(3,{5});ack(3);out.clear();uint8_t frame[48]={0xcd,0xf5,0x90};for(auto b:frame)for(int i=7;i>=0;i--)modemRxBit((b>>i)&1);assert(modemDecoded()&&out.size()==52&&out[2]==0x40);g=modemRFGeneration();modemRxReset();assert(g!=modemRFGeneration()&&!modemDecoded());puts("RX-only: six mode TX rejection, zero TX credits, retune generation, NXDN receive and reset PASS");}
