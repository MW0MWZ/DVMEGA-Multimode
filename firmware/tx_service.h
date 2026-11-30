#pragma once
#include "tx_clock.h"
#include "modem.h"
// Caller provides IRQ exclusion around service transitions on AVR.
class TxService {
public:
 TxClock clock;
 bool accepting() const {return clock.accepting();}
 uint16_t space() const {return accepting()?clock.space():0;}
 void write(bool b){if(clock.phase()==TxClock::IDLE)clock.begin();if(!clock.put(b))clock.abort();}
 // Claim before mutating the shared frame FIFO; caller excludes the RF IRQ.
 bool claimData(){if(!accepting())return false;clock.setProducerIdle(false);return true;}
 bool releaseData(){clock.setProducerIdle(!modemTxPending());return accepting();}
 bool before(){
   if(clock.phase()==TxClock::FAULT){clock.reset();modemTxAbort();return false;}
   if(clock.phase()==TxClock::COMPLETE){clock.reset();modemTxAbort();return false;}
   return true;
 }
 void after(){
   if(clock.phase()==TxClock::PRIMING && (clock.queued()>=128||!modemTxPending()))clock.start();
   clock.setProducerIdle(!modemTxPending());
 }
};
