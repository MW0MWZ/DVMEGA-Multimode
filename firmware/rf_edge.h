#pragma once
#include "tx_clock.h"
// Candidate ADF7021 clock-edge handoff. All state transitions outside edge()
// must be made with RF IRQ excluded. Events do not themselves drive GPIO.
class RfEdge {
public:
 enum Event:uint8_t { NONE=0, RX_BIT=1, TX_BIT=2, TX_LATCH=4, RX_LATCH=8, FAULT=16 };
 enum Phase:uint8_t { RX, ARMED, TX, DRAIN, FAILED };
private:
 volatile uint8_t state=RX;
 volatile bool last=false, four=false, odd=false, rxStaged=false;
public:
 uint8_t phase() const {return state;}
 void reset(bool level){state=RX;last=level;odd=false;rxStaged=false;}
 bool arm(TxClock& q,bool fourFsk,bool level){if(state!=RX||q.phase()!=TxClock::RUNNING||!q.queued())return false;four=fourFsk;last=level;odd=false;rxStaged=false;state=ARMED;return true;}
 bool stageRX(){if(state!=TX&&state!=DRAIN)return false;rxStaged=true;return true;}
 void fault(TxClock& q){q.abort();state=FAILED;}
 uint8_t edge(bool level,bool rxBit,TxClock& q,bool& data){
   if(level==last)return NONE;
   last=level;
   if(state==RX){if(level){data=rxBit;return RX_BIT;}return NONE;}
   if(state==FAILED||level)return NONE;
   if(state==ARMED){if(!q.edge(data)){fault(q);return FAULT;}state=TX;odd=true;return TX_BIT|TX_LATCH;}
   if(state==TX){
     if(q.edge(data)){odd=!odd;return TX_BIT;}
     if(q.phase()==TxClock::FAULT){fault(q);return FAULT;}
     if(q.phase()!=TxClock::TAIL){fault(q);return FAULT;}
     state=DRAIN;
   }
   // Current falling edge is a transitional bit, not payload. Complete
   // the last dibit if necessary; only latch RX once its word is staged.
   if(four&&odd){data=false;odd=false;return TX_BIT;}
   if(!rxStaged){fault(q);return FAULT;}
   // Queue tail completion is now tied to the candidate RF latch event.
   if(!q.completeTail()){fault(q);return FAULT;}
   state=RX;rxStaged=false;return RX_LATCH;
 }
};
