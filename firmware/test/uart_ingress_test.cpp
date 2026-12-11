#include "uart_ingress.h"
#include "rf_edge.h"
#include <cassert>
#include <cstdio>
int main(){
 unsigned episodes=0;
 const unsigned starts[]={0,65000,65535};
 for(unsigned start:starts)for(unsigned error=0;error<2;error++)for(unsigned offset=0;offset<128;offset++){
  UartIngress u; uint8_t b=0; uint16_t now=start;
  for(unsigned i=0;i<offset;i++){assert(!u.push(i));assert(u.poll(now,b)==UartIngress::BYTE&&b==i);}
  for(unsigned i=0;i<127;i++)assert(!u.push(i));
  assert(u.push(0xe0,error));assert(u.quarantined());
  assert(u.poll(now,b)==UartIngress::FAULT);
  // A false version query in corrupted payload must be discarded.
  assert(!u.push(0xe0));assert(!u.push(3));assert(!u.push(0));
  now+=199;assert(u.poll(now,b)==UartIngress::BLOCKED);
  now+=199;assert(u.poll(now,b)==UartIngress::BLOCKED);
  now++;assert(u.poll(now,b)==UartIngress::RECOVERED);
  assert(!u.quarantined()&&u.poll(now,b)==UartIngress::EMPTY);
  for(unsigned i=0;i<127;i++)assert(!u.push(i));
  for(unsigned i=0;i<127;i++)assert(u.poll(now,b)==UartIngress::BYTE&&b==i);
  assert(u.poll(now,b)==UartIngress::EMPTY);episodes++;
 }
 for(unsigned pos=0;pos<127;pos++){
  UartIngress u;uint8_t b;for(unsigned i=0;i<pos;i++)assert(!u.push(i));assert(u.push(0,true));assert(u.poll(0,b)==UartIngress::FAULT);assert(u.poll(200,b)==UartIngress::RECOVERED);assert(u.poll(201,b)==UartIngress::EMPTY);episodes++;
 }
 for(unsigned phase=0;phase<5;phase++){
  UartIngress u;TxClock q;RfEdge rf;bool bit;
  if(phase){assert(q.begin());assert(q.put(1));}
  if(phase>=2){assert(q.start());assert(rf.arm(q,true,true));}
  if(phase>=3){assert(rf.edge(false,false,q,bit)&RfEdge::TX_LATCH);assert(rf.stageRX());}
  if(phase>=4){q.setProducerIdle(true);rf.edge(true,false,q,bit);rf.edge(false,false,q,bit);assert(q.phase()==TxClock::TAIL);}
  if(u.push(0,true))rf.fault(q);assert(q.phase()==TxClock::FAULT&&rf.phase()==RfEdge::FAILED);assert(!rf.edge(true,false,q,bit));assert(!rf.edge(false,false,q,bit));
 }
 printf("%u UART fault/quarantine cases; wrap, corrupted payload, quiet timer and recovery PASS\n",episodes);
 puts("UART fault abort in five TX phases PASS");
}
