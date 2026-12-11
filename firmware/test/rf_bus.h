#pragma once
#include <stdint.h>
#include "rf_tx_plan.h"
// Test model of the ADF7021 serial bus (native tests only). No GPIO/CE/PA access. All methods must be serialized
// between foreground and ISR. A staged word is not an active register.
class RfBus {
 volatile uint32_t shift=0, active0=0, active2=0, last=0;
 volatile uint8_t phase_=0;
 uint32_t rx0=0,rx2=0;
public:
 enum Phase:uint8_t { OFF,RX,TX_STAGED,TX,RX_STAGED,FAULT };
 uint8_t phase()const{return phase_;}
 uint32_t latched0()const{return active0;}
 uint32_t latched2()const{return active2;}
 uint32_t staged()const{return shift;}
 uint32_t lastWord()const{return last;}
 void reset(){phase_=OFF;shift=active0=active2=last=rx0=rx2=0;}
 void writeRXWord(uint32_t word){last=word;if((word&15)==0)active0=word;if((word&15)==2)active2=word;}
 bool ready(uint32_t r0,uint32_t r2){
  if((r0&15)||(r0>>27)!=3||(r2&15)!=2||(r2&0x0007ff80UL)||active0!=r0||active2!=r2)return false;
  rx0=r0;rx2=r2;shift=0;phase_=RX;return true;
 }
 bool stageTX(uint32_t r0,uint32_t r2){
  if(phase_!=RX||(r0&15)||(r0>>27)!=2||(r2&15)!=2||(r2&~(TX_PA_MASK|TX_DEVIATION_MASK))!=(rx2&~TX_DEVIATION_MASK))return false;
  // In this model power/modulation is latched before R0; no PA is driven.
  active2=last=r2;shift=r0;phase_=TX_STAGED;return true;
 }
 bool latchTX(){if(phase_!=TX_STAGED)return false;active0=last=shift;shift=0;phase_=TX;return true;}
 bool stageRX(){if(phase_!=TX)return false;shift=rx0;phase_=RX_STAGED;return true;}
 bool latchRX(){if(phase_!=RX_STAGED)return false;active0=last=shift;shift=0;active2=last=rx2;phase_=RX;return true;}
 // Invalidate the staged word before restoring receive words. This is a
 // logical fail-safe only; real emergency shutdown requires CE/pin validation.
 void abort(){shift=0;active0=rx0;active2=last=rx2;phase_=FAULT;}
};
