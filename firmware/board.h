// Copyright (C) 2026 MW0MWZ
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The DVMEGA's pins, by Arduino pin number, on the two MCUs it runs on:
// the ATmega328P (the Raspberry Pi boards, and the shield on an Arduino Uno)
// and the ATmega2560 (the shield on an Arduino Mega, MEGA=1). The stock
// HR3.26 firmware is one Arduino sketch built for both, using the same
// Arduino pins. A dual-band board has two ADF7021s on shared SDATA and
// SCLK; stock selects one (slot 0 VHF, 0x3340; slot 1 UHF, 0x32EA) and uses
// only its SLE, clock interrupt and data pins:
//
//   D2  VHF ADF7021 CLKOUT (RF clock interrupt)    Uno PD2 INT0   Mega PE4 INT4
//   D3  UHF ADF7021 CLKOUT (RF clock interrupt)    Uno PD3 INT1   Mega PE5 INT5
//   D5  VHF RX data                                Uno PD5        Mega PE3
//   D6  VHF TX data                                Uno PD6        Mega PH3
//   D8  UHF RX data                                Uno PB0        Mega PH5
//   D9  UHF TX data                                Uno PB1        Mega PH6
//   D11 UHF SLE                                    Uno PB3        Mega PB5
//   D12 VHF SLE                                    Uno PB4        Mega PB6
//   D7  SCLK (both radios)                         Uno PD7        Mega PH4
//   D10 SDATA (both radios)                        Uno PB2        Mega PB4
//   D4  status LED                                 Uno PD4        Mega PG5
//   A0-A5 status outputs (A0 TX, A1 RX)            Uno PC0-PC5    Mega PF0-PF5
//
// rfVHF selects the radio. It changes only while the RF interrupts are
// masked; the unselected radio's SLE stays low, so it ignores the shared bus.
#pragma once
#ifdef __AVR__
#include <avr/io.h>
#include <util/atomic.h>
static volatile bool rfVHF;

#if defined(__AVR_ATmega2560__)
#define RF_CLOCK_IRQ INT5_vect
#define RF_CLOCK_IRQ_VHF INT4_vect
#define RF_CLOCK_MASK (rfVHF?_BV(INT4):_BV(INT5))
#define RF_CLOCK_FLAG (rfVHF?_BV(INTF4):_BV(INTF5))
#define RF_CLOCK_ALL (_BV(INT4)|_BV(INT5))
#define HOST_RX_IRQ USART0_RX_vect
// Any change of either RF clock interrupts.
static inline void rfClockIrqConfig(){EICRB=_BV(ISC40)|_BV(ISC50);}
static inline bool rfClockLevel(){return rfVHF?PINE&_BV(PE4):PINE&_BV(PE5);}
static inline bool rfDataLevel(){return rfVHF?PINE&_BV(PE3):PINH&_BV(PH5);}
static inline void rfInputs(){
 DDRE&=uint8_t(~(_BV(PE3)|_BV(PE4)|_BV(PE5)));PORTE&=uint8_t(~(_BV(PE3)|_BV(PE4)|_BV(PE5)));
 DDRH&=uint8_t(~_BV(PH5));PORTH&=uint8_t(~_BV(PH5));
}
// The VHF clock's pull-up, on only for the boot probe: with no VHF radio
// the pin would float.
static inline void rfVHFClockPullup(bool v){if(v)PORTE|=_BV(PE4);else PORTE&=uint8_t(~_BV(PE4));}
// SDATA and the SLEs are on port B (sbi/cbi, atomic). SCLK and both TX data
// pins share port H, which sbi/cbi cannot reach: the RF interrupt writes TX
// data, so SCLK, written outside it, is changed with interrupts off.
static inline void rfData(bool v){if(v)PORTB|=_BV(PB4);else PORTB&=uint8_t(~_BV(PB4));}
static inline void rfSclk(bool v){ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(v)PORTH|=_BV(PH4);else PORTH&=uint8_t(~_BV(PH4));}}
static inline void rfLatch(bool v){
 if(rfVHF){if(v)PORTB|=_BV(PB6);else PORTB&=uint8_t(~_BV(PB6));}
 else{if(v)PORTB|=_BV(PB5);else PORTB&=uint8_t(~_BV(PB5));}
}
static inline __attribute__((always_inline)) void rfTx(bool v){
 if(rfVHF){if(v)PORTH|=_BV(PH3);else PORTH&=uint8_t(~_BV(PH3));}
 else{if(v)PORTH|=_BV(PH6);else PORTH&=uint8_t(~_BV(PH6));}
}
static inline void rfOutputs(){
 PORTH&=uint8_t(~(_BV(PH4)|_BV(PH6)));PORTB&=uint8_t(~(_BV(PB4)|_BV(PB5)));
 DDRH|=_BV(PH4)|_BV(PH6);DDRB|=_BV(PB4)|_BV(PB5);
}
// D4 (LED), D6 (VHF TX data), D12 (VHF SLE) and A0-A5: outputs, low.
static inline void boardOutputs(){
 PORTG&=uint8_t(~_BV(PG5));DDRG|=_BV(PG5);
 PORTH&=uint8_t(~_BV(PH3));DDRH|=_BV(PH3);
 PORTB&=uint8_t(~_BV(PB6));DDRB|=_BV(PB6);
 PORTF&=uint8_t(~0x3F);DDRF|=0x3F;
}
static inline void statusTX(bool v){if(v)PORTF|=_BV(PF0);else PORTF&=uint8_t(~_BV(PF0));}
static inline void statusRX(bool v){if(v)PORTF|=_BV(PF1);else PORTF&=uint8_t(~_BV(PF1));}
static inline void statusLED(bool v){if(v)PORTG|=_BV(PG5);else PORTG&=uint8_t(~_BV(PG5));}

#elif defined(__AVR_ATmega328P__)
#define RF_CLOCK_IRQ INT1_vect
#define RF_CLOCK_IRQ_VHF INT0_vect
#define RF_CLOCK_MASK (rfVHF?_BV(INT0):_BV(INT1))
#define RF_CLOCK_FLAG (rfVHF?_BV(INTF0):_BV(INTF1))
#define RF_CLOCK_ALL (_BV(INT0)|_BV(INT1))
#define HOST_RX_IRQ USART_RX_vect
// Any change of either RF clock interrupts.
static inline void rfClockIrqConfig(){EICRA=_BV(ISC00)|_BV(ISC10);}
static inline bool rfClockLevel(){return rfVHF?PIND&_BV(PD2):PIND&_BV(PD3);}
static inline bool rfDataLevel(){return rfVHF?PIND&_BV(PD5):PINB&_BV(PB0);}
static inline void rfInputs(){
 DDRD&=uint8_t(~(_BV(PD2)|_BV(PD3)|_BV(PD5)));PORTD&=uint8_t(~(_BV(PD2)|_BV(PD3)|_BV(PD5)));
 DDRB&=uint8_t(~(_BV(PB0)|_BV(PB1)));PORTB&=uint8_t(~(_BV(PB0)|_BV(PB1)));
}
// The VHF clock's pull-up, on only for the boot probe: with no VHF radio
// the pin would float.
static inline void rfVHFClockPullup(bool v){if(v)PORTD|=_BV(PD2);else PORTD&=uint8_t(~_BV(PD2));}
static inline void rfData(bool v){if(v)PORTB|=_BV(PB2);else PORTB&=uint8_t(~_BV(PB2));}
static inline void rfSclk(bool v){if(v)PORTD|=_BV(PD7);else PORTD&=uint8_t(~_BV(PD7));}
static inline void rfLatch(bool v){
 if(rfVHF){if(v)PORTB|=_BV(PB4);else PORTB&=uint8_t(~_BV(PB4));}
 else{if(v)PORTB|=_BV(PB3);else PORTB&=uint8_t(~_BV(PB3));}
}
static inline __attribute__((always_inline)) void rfTx(bool v){
 if(rfVHF){if(v)PORTD|=_BV(PD6);else PORTD&=uint8_t(~_BV(PD6));}
 else{if(v)PORTB|=_BV(PB1);else PORTB&=uint8_t(~_BV(PB1));}
}
static inline void rfOutputs(){PORTD&=uint8_t(~_BV(PD7));PORTB&=uint8_t(~(_BV(PB1)|_BV(PB2)|_BV(PB3)));DDRD|=_BV(PD7);DDRB|=_BV(PB1)|_BV(PB2)|_BV(PB3);}
// D4 (LED), D6 (VHF TX data), D12 (VHF SLE) and A0-A5: outputs, low.
static inline void boardOutputs(){
 PORTD&=uint8_t(~(_BV(PD4)|_BV(PD6)));DDRD|=_BV(PD4)|_BV(PD6);
 PORTB&=uint8_t(~_BV(PB4));DDRB|=_BV(PB4);
 PORTC&=uint8_t(~0x3F);DDRC|=0x3F;
}
static inline void statusTX(bool v){if(v)PORTC|=_BV(PC0);else PORTC&=uint8_t(~_BV(PC0));}
static inline void statusRX(bool v){if(v)PORTC|=_BV(PC1);else PORTC&=uint8_t(~_BV(PC1));}
static inline void statusLED(bool v){if(v)PORTD|=_BV(PD4);else PORTD&=uint8_t(~_BV(PD4));}

#else
#error The DVMEGA firmware builds for the ATmega328P or the ATmega2560.
#endif
#endif
