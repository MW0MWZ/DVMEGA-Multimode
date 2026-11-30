// AVR compile-only object: no main, no HEX, no RF activation target.
#include <avr/io.h>
#include <util/delay.h>
#include "rf_hw_sequence.h"
struct UHFPins {
 static void data(bool v){if(v)PORTB|=_BV(PB2);else PORTB&=uint8_t(~_BV(PB2));}
 static void clock(bool v){if(v)PORTD|=_BV(PD7);else PORTD&=uint8_t(~_BV(PD7));}
 static void latch(bool v){if(v)PORTB|=_BV(PB3);else PORTB&=uint8_t(~_BV(PB3));}
 static void delay(){_delay_us(1);}
};
static RfHardwareSequence<UHFPins> seq;
bool hw_begin(uint32_t a,uint32_t b){return seq.beginRX(a,b);}
bool hw_prepare_tx(uint32_t a,uint32_t b){return seq.prepareTX(a,b);}
bool hw_arm_tx(){return seq.armTX();} bool hw_commit_tx(){return seq.commitTX();}
bool hw_prepare_rx(){return seq.prepareRX();} bool hw_arm_rx(){return seq.armRX();}
bool hw_commit_rx(){return seq.commitRX();} bool hw_finish_rx(){return seq.finishRX();}
void hw_fault(){seq.requestFault();} void hw_shutdown(){seq.shutdown();}
