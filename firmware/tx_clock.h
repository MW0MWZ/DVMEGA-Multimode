#pragma once
#include <stdint.h>
#include "bit_mask.h"
// Foreground producer, interrupt consumer. All reset/abort transitions are
// serialized by the caller. No RF register or GPIO accesses in this class.
class TxClock {
 volatile uint8_t data[32]={},head=0,tail=0;
 volatile uint8_t state=0; // idle, priming, running, tail, complete, fault
 volatile bool done=false, producerIdle=false; volatile uint8_t tailEdges=0;
public:
 enum {IDLE,PRIMING,RUNNING,TAIL,COMPLETE,FAULT};
 uint8_t phase()const{return state;}
 uint8_t queued()const{return uint8_t(head-tail);}
 uint8_t space()const{return uint8_t(tail-head-1);}
 bool busy()const{return state!=IDLE;}
 bool accepting()const{return state<=RUNNING&&!done;}
 void reset(){head=tail=0;done=false;producerIdle=false;tailEdges=0;state=IDLE;}
 bool begin(){if(state!=IDLE)return false;state=PRIMING;return true;}
 bool put(bool bit){if((state!=PRIMING&&state!=RUNNING)||done||!space())return false;uint8_t h=head,mask=bitMask(h);if(bit)data[h>>3]|=mask;else data[h>>3]&=uint8_t(~mask);head=uint8_t(h+1);return true;}
 void finish(){done=true;}
 // A temporarily empty producer does not seal the bit queue. New data may
 // arrive until the consumer actually commits to the tail.
 void setProducerIdle(bool idle){producerIdle=idle;}
 bool start(){if(state!=PRIMING||!queued())return false;state=RUNNING;return true;}
 // Falling edge supplies the next bit. Two extra edges after final bit
 // are a conservative drain; the RX latch (completeTail) normally ends it.
 bool edge(bool& bit){if(state==TAIL){if(++tailEdges>=2)state=COMPLETE;return false;}if(state!=RUNNING)return false;uint8_t t=tail;if(t==head){if(done||producerIdle){state=TAIL;tailEdges=0;}else state=FAULT;return false;}bit=(data[t>>3]&bitMask(t))!=0;tail=uint8_t(t+1);return true;}
 // Physical RX latch replaces the two synthetic tail edges.
 bool completeTail(){if(state!=TAIL)return false;state=COMPLETE;return true;}
 void abort(){state=FAULT;}
};
