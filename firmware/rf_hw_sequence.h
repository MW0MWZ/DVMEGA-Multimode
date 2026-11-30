#pragma once
#include "rf_shift.h"
#include "rf_tx_plan.h"
#include "rx_guard.h"
#ifdef __AVR__
#include <util/atomic.h>
#define RF_SHORT_ATOMIC ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
#else
#define RF_SHORT_ATOMIC if(true)
#endif
// Candidate physical transaction sequence, deliberately NOT connected to the
// full modem. Caller must serialize foreground stages vs edge commits; do not
// hold all interrupts off across a shift. No CE mapping established.
// Fault request is a latch-inhibit, not electrical shutdown. The foreground
// must execute shutdown() promptly; no RF clock is required for that operation.
template<class Pins> class RfHardwareSequence {
 RfShift<Pins> shift;
 uint32_t rx0=0,rx2=0;
 volatile uint8_t state=OFF;
 volatile bool inhibited=true;
 void write(uint32_t word){shift.stage(word);shift.latch();}
 bool writeNormal(uint32_t word){shift.stage(word);bool ok=false;RF_SHORT_ATOMIC {if(!inhibited)ok=shift.latch();}return ok;}
 bool advance(uint8_t next){bool ok=false;RF_SHORT_ATOMIC {if(!inhibited){state=next;ok=true;}}return ok;}
public:
 enum Phase:uint8_t {OFF,RX,TX_PREP,TX_ARMED,TX,RX_PREP,RX_ARMED,RX_CLEANUP,FAULT};
 uint8_t phase()const{return state;}
 bool inhibitPending()const{return inhibited;}
 // Call only with edge commits disabled. RX plan must already be validated
 // and written. This explicitly establishes the PA-off receive state.
 template<class Permit> bool beginRX(uint32_t r0,uint32_t r2,Permit permit){
  if((r0&15)||(r0>>27)!=3||(r2&15)!=2||(r2&TX_PA_MASK))return false;
  rx0=r0;rx2=r2;shift.discard();bool ok=false;
  // Clear inhibition only if the live transport still permits it, in the
  // same IRQ-excluded section. A fault after this point inhibits writes.
  RF_SHORT_ATOMIC {if(permit()){inhibited=false;state=RX_PREP;ok=true;}}
  if(!ok)return false;
  if(!writeNormal(rx2)||!writeNormal(rx0))return false;
  return advance(RX);
 }
 bool beginRX(uint32_t r0,uint32_t r2){return beginRX(r0,r2,[](){return true;});}
 // Foreground only, no edge commit permitted in TX_PREP. R2 is written
 // first as upstream does with RX R0 active. Electrical safety unverified.
 bool prepareTX(uint32_t r0,uint32_t r2){
  if(inhibited||state!=RX||(r0&15)||(r0>>27)!=2||(r2&15)!=2||(r2&~(TX_PA_MASK|TX_DEVIATION_MASK))!=(rx2&~TX_DEVIATION_MASK))return false;
  if(!advance(TX_PREP)||!writeNormal(r2))return false;
  shift.stage(r0);return !inhibited;
 }
 // Publish only in an IRQ-excluded short critical section.
 bool armTX(){if(inhibited||state!=TX_PREP||!shift.staged())return false;state=TX_ARMED;return true;}
 // Edge ISR: caller presents first TX data bit and respects setup timing.
 bool commitTX(){if(inhibited||state!=TX_ARMED||!shift.latch())return false;state=TX;return true;}
 // Foreground only, after TX commit. Clock ISR may still stream bits; cannot
 // commit RX until armRX publishes the completed shift.
 bool prepareRX(){if(inhibited||state!=TX)return false;if(!advance(RX_PREP))return false;shift.stage(rx0);return !inhibited;}
 bool armRX(){if(inhibited||state!=RX_PREP||!shift.staged())return false;state=RX_ARMED;return true;}
 // Edge ISR: caller enforces end-of-dibit and mode-specific latch timing.
 bool commitRX(){if(inhibited||state!=RX_ARMED||!shift.latch())return false;state=RX_CLEANUP;return true;}
 bool finishRX(){if(inhibited||state!=RX_CLEANUP)return false;if(!writeNormal(rx2))return false;
  return advance(RX);}
 // ISR-safe flag only; no long SPI transaction inside UART/RF ISR.
 void requestFault(){inhibited=true;state=FAULT;}
 // Foreground with RF commits disabled: cancel pending TX word, then write
 // PA-off R2 BEFORE RX R0. Never depend on a further recovered clock edge.
 // If no RX configuration exists, only PA-off is attempted. SPI failure or
 // lack of CE hardware interlock still cannot be detected here.
 void shutdown(){requestFault();shift.discard();write(PA_OFF_WORD);if(rx0){write(rx0);write(rx2);}state=FAULT;}
};

#undef RF_SHORT_ATOMIC
