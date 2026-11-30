#pragma once
// HR3.26 UHF path: 0x32ea, selected by 0x3394/0x290e for >=200 MHz.
// This establishes stock software routing, not electrical validation of a PCB.
#ifdef __AVR__
#include <avr/io.h>
#define RF_CLOCK_IRQ INT1_vect
#define RF_CLOCK_MASK _BV(INT1)
#define RF_CLOCK_FLAG _BV(INTF1)
#define RF_CLOCK_CHANGE _BV(ISC10)
#define RF_CLOCK_RISING (_BV(ISC11)|_BV(ISC10))
static inline bool rfClockLevel(){return PIND&_BV(PD3);}
static inline bool rfDataLevel(){return PINB&_BV(PB0);}
static inline void rfInputs(){
 DDRD&=uint8_t(~_BV(PD3));PORTD&=uint8_t(~_BV(PD3));
 DDRB&=uint8_t(~(_BV(PB0)|_BV(PB1)));PORTB&=uint8_t(~(_BV(PB0)|_BV(PB1)));
}
#endif
