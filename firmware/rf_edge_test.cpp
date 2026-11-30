#include "rf_edge.h"
#include "edge_watchdog.h"
#include <cassert>
#include <cstdio>
static uint8_t fall(RfEdge& e,TxClock& q,bool& bit){assert(e.edge(true,false,q,bit)==RfEdge::NONE);return e.edge(false,false,q,bit);}
int main(){
 unsigned cases=0;bool data=false;
 for(int mode=0;mode<2;mode++)for(int n=1;n<=255;n++)for(int initial=0;initial<2;initial++){
  TxClock q;RfEdge e;e.reset(initial);assert(q.begin());for(int i=0;i<n;i++)assert(q.put(i&1));assert(q.start());q.finish();assert(e.arm(q,mode,initial));
  if(!initial){assert(e.edge(false,false,q,data)==0);assert(e.edge(true,false,q,data)==0);}
  assert(e.edge(false,false,q,data)==(RfEdge::TX_BIT|RfEdge::TX_LATCH)&&!data);assert(e.edge(false,false,q,data)==0);assert(e.stageRX());
  for(int i=1;i<n;i++){assert(fall(e,q,data)==RfEdge::TX_BIT);assert(data==bool(i&1));}
  if(mode&&(n&1)){assert(fall(e,q,data)==RfEdge::TX_BIT&&!data);}
  assert(fall(e,q,data)==RfEdge::RX_LATCH);assert(q.phase()==TxClock::COMPLETE&&e.phase()==RfEdge::RX);assert(e.edge(true,true,q,data)==RfEdge::RX_BIT&&data);assert(e.edge(true,false,q,data)==0);cases++;
 }
 {TxClock q;RfEdge e;assert(q.begin());assert(q.put(1));assert(q.start());assert(e.arm(q,true,false));assert(fall(e,q,data)==(RfEdge::TX_BIT|RfEdge::TX_LATCH));assert(e.stageRX());assert(fall(e,q,data)==RfEdge::FAULT);assert(q.phase()==TxClock::FAULT);}
 {TxClock q;RfEdge e;assert(q.begin());assert(q.put(1));assert(q.start());q.finish();assert(e.arm(q,false,false));assert(fall(e,q,data)==(RfEdge::TX_BIT|RfEdge::TX_LATCH));assert(fall(e,q,data)==RfEdge::FAULT);}
 {TxClock q;RfEdge e;assert(q.begin());assert(q.put(1));assert(q.start());assert(e.arm(q,true,false));e.fault(q);assert(e.phase()==RfEdge::FAILED);assert(fall(e,q,data)==0);}
 {EdgeWatchdog w;w.arm(65530,255);assert(!w.expired(3,255));assert(w.expired(4,255));assert(!w.expired(4,0));assert(!w.expired(13,0));assert(w.expired(14,0));puts("clock watchdog, timer and edge-count rollover PASS");}
 printf("%u edge handoff cases; duplicate edges, bit order, dibit alignment, RX resume, underrun, unstaged RX, abort PASS\n",cases);
}
