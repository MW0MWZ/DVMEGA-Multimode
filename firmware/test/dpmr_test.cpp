// Copyright (C) 2026 MW0MWZ
// SPDX-License-Identifier: GPL-2.0-or-later
// dPMR (mode 8) as MMDVM_HS with dPMR and MMDVM-Host speak it: enabled by
// SET_CONFIG byte 23 bit 0, TX level in byte 24, space in status byte 14,
// " dPMR" in the version text, NXDN's register set, a place in the scan.
// Then a loopback: frames sent for TX, clocked out, fed to the receiver,
// must come back to the host unchanged. Native only; no RF.
#include "modem.h"
#include "tx_service.h"
#include "rf_edge.h"
#include "adf_rx_plan.h"
#include "rx_guard.h"
#include "scan.h"
#include "DPMRDefines.h"
#include <vector>
#include <string>
#include <cassert>
#include <cstdio>
#include <initializer_list>
static TxService svc;static RfEdge rf;static std::vector<uint8_t> output;
uint16_t transportSpace(){return svc.space();}void transportWrite(bool b){svc.write(b);}bool transportBusy(){return svc.clock.busy();}bool transportAccepting(){return svc.accepting();}bool transportClaimData(){return svc.claimData();}bool transportReleaseData(){return svc.releaseData();}void modemOutput(uint8_t b){output.push_back(b);}
static void send(uint8_t c,const std::vector<uint8_t>&p={}){output.clear();modemFeed(0xe0);modemFeed(p.size()+3);modemFeed(c);for(auto b:p)modemFeed(b);}
static void ack(uint8_t c){assert((output==std::vector<uint8_t>{0xe0,4,0x70,c}));}
static void nak(uint8_t c,uint8_t e){assert((output==std::vector<uint8_t>{0xe0,5,0x7f,c,e}));}
static std::vector<uint8_t> status(){send(1);assert(output.size()==15&&output[1]==15&&output[2]==1);return output;}
static std::vector<uint8_t> config(uint8_t mode,size_t n,uint8_t dpmr,uint8_t level){std::vector<uint8_t> c(n,0);c[0]=0x80;c[1]=0x10;c[3]=mode;c[6]=1;c[15]=77;if(n>23)c[23]=dpmr;if(n>24)c[24]=level;return c;}
static std::vector<uint8_t> frame(uint8_t flag,const uint8_t* sync,unsigned syncLen,unsigned len,uint8_t seed){std::vector<uint8_t> f(len+1);f[0]=flag;for(unsigned i=0;i<len;i++)f[1+i]=i<syncLen?sync[i]:uint8_t(seed+i*37);return f;}
// Host frames in the output: {command, payload}.
static std::vector<std::pair<uint8_t,std::vector<uint8_t>>> frames(){std::vector<std::pair<uint8_t,std::vector<uint8_t>>> r;for(size_t i=0;i+2<output.size();){assert(output[i]==0xe0);uint8_t n=output[i+1];r.push_back({output[i+2],std::vector<uint8_t>(output.begin()+i+3,output.begin()+i+n)});i+=n;}return r;}
int main(){
 const uint32_t hz=433450300;
 std::vector<uint8_t> f(9,0);for(int i=0;i<4;i++)f[1+i]=f[5+i]=hz>>(8*i);
 // A host that does not know dPMR (23 bytes): mode 8 is refused, no space.
 send(2,config(0,23,0,0));ack(2);send(4,f);ack(4);
 send(3,{8});nak(3,4);assert(status()[14]==0);
 send(2,config(8,23,0,0));nak(2,4);
 // Byte 23 bit 0 enables it; byte 24 is its TX level, else NXDN's.
 send(2,config(0,25,1,200));ack(2);
 auto s=status();assert(s[14]==8&&s[3]==0x10); // 8 frames when idle; dPMR is not shown as M17 (0x80 there)
 send(3,{8});ack(3);assert(modemActiveMode()==8&&modemTxLevel()==200);
 s=status();assert(s[4]==8&&s[14]==8);
 send(3,{0});ack(3);
 send(2,config(8,24,1,0));ack(2);assert(modemActiveMode()==8&&modemTxLevel()==77);
 send(2,config(0,25,1,200));ack(2);
 send(0);{std::string v(output.begin()+4,output.end());assert(v.find(" dPMR")!=std::string::npos);}
 puts("dPMR enable byte 23, TX level byte 24 (else NXDN's), status byte 14, version text PASS");

 // NXDN's register set on both radios, passing the RX guard.
 modemSetVHF(true);
 for(uint32_t r:{hz,uint32_t(145000000UL)}){uint32_t a[RX_PLAN_WORDS],b[RX_PLAN_WORDS];assert(adfRxPlan(8,r,false,a)&&adfRxPlan(5,r,false,b));for(unsigned i=0;i<RX_PLAN_WORDS;i++)assert(a[i]==b[i]);assert(guardedRxPlanFor(8,r,false,a));}
 puts("dPMR RF plan: NXDN 4800's words, guarded, UHF and VHF PASS");

 // The scan: NXDN (5) and dPMR (8) enabled, 200 ms each, in turn.
 {ModeScan scan;assert(scan.tick(0)&&modemActiveMode()==5);assert(!scan.tick(100));assert(scan.tick(300)&&modemActiveMode()==8);assert(scan.tick(600)&&modemActiveMode()==5);send(3,{0});ack(3);}
 puts("dPMR in the mode scan after M17's place PASS");

 // Loopback. Header, a superframe (FS2, channel code, FS2, channel code),
 // the end frame. The flag bytes are what the receiver will report.
 const uint8_t cc[3]={0x12,0x34,0x56};
 std::vector<std::pair<uint8_t,std::vector<uint8_t>>> sent={
  {0x35,frame(1,DPMR_FS1_BYTES,6,DPMR_HEADER_LENGTH_BYTES,1)},
  {0x36,frame(1,DPMR_FS2_BYTES,3,DPMR_DATA_LENGTH_BYTES,2)},
  {0x36,frame(0,cc,3,DPMR_DATA_LENGTH_BYTES,3)},
  {0x36,frame(1,DPMR_FS2_BYTES,3,DPMR_DATA_LENGTH_BYTES,4)},
  {0x36,frame(0,cc,3,DPMR_DATA_LENGTH_BYTES,5)},
  {0x38,frame(1,DPMR_FS3_BYTES,3,DPMR_END_LENGTH_BYTES,6)}};
 send(0x36,std::vector<uint8_t>(DPMR_DATA_LENGTH_BYTES));nak(0x36,4); // wrong length
 for(auto& x:sent){send(x.first,x.second);assert(output.empty());}
 assert(modemActiveMode()==8&&modemTxPending());
 rf.reset(true);std::vector<bool> bits;bool b=false,armed=false;unsigned latches=0;
 for(int j=0;j<200000;j++){
  if(!svc.before())break;modemTick();svc.after();
  if(!armed&&svc.clock.phase()==TxClock::RUNNING){assert(rf.arm(svc.clock,true,true));armed=true;}
  if(armed){auto ev=rf.edge(false,false,svc.clock,b);assert(!(ev&RfEdge::FAULT));if(ev&RfEdge::TX_BIT)bits.push_back(b);if(ev&RfEdge::TX_LATCH){latches++;assert(rf.stageRX());}rf.edge(true,false,svc.clock,b);}
 }
 assert(latches==1&&!modemTxPending());
 // Preamble, then 9 bytes of preamble before the header, as on air.
 unsigned frameBits=(9+DPMR_HEADER_LENGTH_BYTES+4*DPMR_DATA_LENGTH_BYTES+DPMR_END_LENGTH_BYTES+1)*8;
 assert(bits.size()>frameBits);
 send(3,{8});ack(3);output.clear();
 for(bool x:bits)modemRxBit(x);
 auto got=frames();
 assert(got.size()==sent.size());
 for(size_t i=0;i<sent.size();i++)assert(got[i]==sent[i]);
 printf("dPMR loopback: %zu bits, header, 4 payload frames and end frame returned exactly PASS\n",bits.size());
}
