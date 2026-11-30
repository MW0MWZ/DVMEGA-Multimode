// Combined clocked TX/RX bench transport. No RF writes, no supported flash image.
// Physical writes require explicit RX_GPIO_EXPERIMENT; this is NOT a validated board driver.
#include "modem.h"
#include "adf_rx_plan.h"
#include "rf_bit_queue.h"
#include "scan.h"
#include "tx_service.h"
#include <avr/interrupt.h>
#include <util/atomic.h>
#ifdef RX_GPIO_EXPERIMENT
#error TX bench must never enable RF GPIO
#endif
static TxService txService;
static volatile uint8_t lastBit;
static volatile uint16_t edgeCount;
ISR(TIMER2_COMPA_vect){bool bit;if(txService.clock.edge(bit)){lastBit=bit;++edgeCount;}}
uint16_t transportSpace(){return txService.space();}
void transportWrite(bool b){txService.write(b);}
bool transportBusy(){return txService.clock.busy();}
bool transportAccepting(){return txService.accepting();}
bool transportClaimData(){bool ok;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ok=txService.claimData();}return ok;}
bool transportReleaseData(){bool ok;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ok=txService.releaseData();}return ok;}
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
static volatile uint8_t uartBuf[64], uh, ut;
static volatile bool uartFault;
static RxBitQueue bits;
static ModeScan scanner;
static uint16_t seenGeneration, settleSince;
static bool settling, receiving;
static uint8_t planIndex;
static uint32_t plan[RX_PLAN_WORDS];
static volatile uint32_t dryRunWord;
volatile uint8_t injectedReady,injectedBit;
ISR(USART_RX_vect){uint8_t f=UCSR0A,b=UDR0,n=(uh+1)&63;if((f&(_BV(FE0)|_BV(DOR0)|_BV(UPE0)))||n==ut){uartFault=true;return;}if(!uartFault){uartBuf[uh]=b;uh=n;}}
ISR(INT0_vect){bits.push((PIND&_BV(PD5))!=0);}
void modemOutput(uint8_t b){while(!(UCSR0A&_BV(UDRE0))){}UDR0=b;}
static bool readByte(uint8_t&b){bool ok=false,reset=false;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(uartFault){ut=uh;uartFault=false;reset=true;}if(ut!=uh){b=uartBuf[ut];ut=(ut+1)&63;ok=true;}}if(reset)modemResetParser();return ok;}
static void stopRX(){EIMSK&=uint8_t(~_BV(INT0));bits.reset();receiving=false;settling=false;}
static bool safeWord(uint32_t word){
 // Only receive mux, no TX test mode, no PA-power bits.
 const uint8_t reg=word&15;
 return !((reg==0&&(word>>27)!=3)||(reg==15&&word!=0x000E000FUL)||(reg==2&&(word&0x0007FF80UL)));
}
static void writeWord(uint32_t word){
#ifdef RX_GPIO_EXPERIMENT
 // Confirmed historical serial pins; mux/clock compatibility remains unverified.
 for(uint8_t i=0;i<32;i++){if(word&0x80000000UL)PORTB|=_BV(PB2);else PORTB&=uint8_t(~_BV(PB2));_delay_us(1);PORTD|=_BV(PD7);_delay_us(1);PORTD&=uint8_t(~_BV(PD7));word<<=1;}
 PORTB&=uint8_t(~_BV(PB2));PORTB|=_BV(PB4);_delay_us(1);PORTB&=uint8_t(~_BV(PB4));
#else
 dryRunWord=word;
#endif
}
static void retune(uint16_t now){stopRX();seenGeneration=modemRFGeneration();if(!modemRxReady()||!adfRxPlan(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 // Stock firmware's separate-data/clock receive mux, not upstream mux 11.
 // R1/PLL remains the internally consistent upstream R=4 candidate.
 plan[5]=(plan[5]&0x07FFFFFFUL)|(3UL<<27);
 for(uint8_t i=0;i<RX_PLAN_WORDS;i++)if(!safeWord(plan[i]))return;
 for(planIndex=0;planIndex<5;planIndex++)writeWord(plan[planIndex]);
 settling=true;settleSince=now;
}
static void advanceRF(uint16_t now){if(seenGeneration!=modemRFGeneration())retune(now);if(settling&&uint16_t(now-settleSince)>=50){for(;planIndex<RX_PLAN_WORDS;planIndex++)writeWord(plan[planIndex]);settling=false;EIFR=_BV(INTF0);
#ifdef RX_GPIO_EXPERIMENT
 EIMSK|=_BV(INT0);
#endif
 receiving=true;}}
int main(){
 // D2/D5 inputs; D6 TX data remains input. No PTT output configured.
 EIMSK=0;DDRD&=uint8_t(~(_BV(PD2)|_BV(PD5)|_BV(PD6)));PORTD&=uint8_t(~(_BV(PD2)|_BV(PD5)|_BV(PD6)));
#ifdef RX_GPIO_EXPERIMENT
 PORTD&=uint8_t(~_BV(PD7));PORTB&=uint8_t(~(_BV(PB2)|_BV(PB4)));DDRD|=_BV(PD7);DDRB|=_BV(PB2)|_BV(PB4);
#endif
 EICRA=_BV(ISC01)|_BV(ISC00);EIFR=_BV(INTF0);
 UCSR0A=_BV(U2X0);UBRR0H=0;UBRR0L=16;UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);
 TCCR1A=0;TCCR1B=_BV(CS11)|_BV(CS10);uint16_t last=TCNT1,ms=0,rem=0,packetLast=0;bool packetActive=false;sei();
 for(;;){uint16_t t=TCNT1,delta=uint16_t(t-last);last=t;uint32_t ticks=uint32_t(rem)+delta;ms+=ticks/250;rem=ticks%250;
   uint8_t b;if(readByte(b)){modemFeed(b);packetLast=ms;packetActive=true;}else if(packetActive&&uint16_t(ms-packetLast)>=200){modemResetParser();packetActive=false;}
   // A synthetic bit clock substitutes for ADF7021 clock edges. No TX GPIO.
   // Reset only outside the producer and with the clock IRQ disabled.
   bool run;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){run=txService.before();}
   if(run){modemTick();ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
     uint8_t prior=txService.clock.phase();txService.after();
     if(prior==TxClock::PRIMING&&txService.clock.phase()==TxClock::RUNNING){
       // DSTAR/NXDN 4800 bit/s; others 9600 bit/s. Nominal timer rates.
       TCCR2B=0;TCNT2=0;TCCR2A=_BV(WGM21);OCR2A=(modemActiveMode()==1||modemActiveMode()==5)?103:207;
       TIFR2=_BV(OCF2A);TIMSK2=_BV(OCIE2A);TCCR2B=(modemActiveMode()==1||modemActiveMode()==5)?(_BV(CS21)|_BV(CS20)):_BV(CS21);
     }
   }}else {TIMSK2=0;TCCR2B=0;}
   // Apply host changes before consuming any bit from a previous RF mode.
   advanceRF(ms);if(!settling&&scanner.tick(ms))advanceRF(ms);
   if(injectedReady){injectedReady=0;bits.push(injectedBit&1);}
   if(receiving&&!transportBusy()){if(bits.failed()){stopRX();modemRxReset();advanceRF(ms);}else{bool bit;for(uint8_t i=0;i<16&&bits.pop(bit);i++)modemRxBit(bit^modemInvertRX());}}
 }
}
