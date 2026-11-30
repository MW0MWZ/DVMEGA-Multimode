// Compile-only experimental receive transport. No supported flash image.
// Physical writes require explicit RX_GPIO_EXPERIMENT; this is NOT a validated board driver.
#include "modem.h"
#include "adf_rx_plan.h"
#include "rf_bit_queue.h"
#include "scan.h"
#include "uhf_pins.h"
#include "rx_guard.h"
#include "rf_shift.h"
#include "uart_ingress.h"
#include "ms_clock.h"
#include "host_watchdog.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
static UartIngress uart;
static RxBitQueue bits;
#ifndef STOCK_DMR_RX_DIAGNOSTIC
static ModeScan scanner;
#endif
static uint16_t seenGeneration, settleSince;
static bool settling, receiving;
static uint32_t plan[RX_PLAN_WORDS];
#ifdef RX_GPIO_EXPERIMENT
static HostWatchdog host;
static uint16_t hostNow, rxOverflows, hostTimeouts;
static volatile uint16_t rxEdges, uartFaults;
static volatile uint8_t maxRxWorkTicks;

// The CRT has set SP and cleared r1. Seed free SRAM before the CRT calls
// constructors, using only registers and falling through to .init4.
extern "C" uint8_t __heap_start;
extern "C" void __attribute__((used, naked, section(".init3"))) seedStackWatermark()
{
 asm volatile(
  "ldi r30, lo8(__heap_start)\n\t"
  "ldi r31, hi8(__heap_start)\n\t"
  "ldi r24, lo8(%[end] + 1)\n\t"
  "ldi r25, hi8(%[end] + 1)\n\t"
  "ldi r18, 0xA5\n"
  "1: cp r30, r24\n\t"
  "cpc r31, r25\n\t"
  "breq 2f\n\t"
  "st Z+, r18\n\t"
  "rjmp 1b\n"
  "2:"
  : : [end] "n" (RAMEND) : "r18", "r24", "r25", "r30", "r31", "memory", "cc");
}

static void outputCounter(uint16_t value)
{
 modemOutput(uint8_t(value));
 modemOutput(uint8_t(value >> 8));
}

void transportDiagnostics()
{
 uint16_t edges, faults;
 uint8_t workTicks;
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){edges=rxEdges; faults=uartFaults; workTicks=maxRxWorkTicks;}
 uintptr_t p=reinterpret_cast<uintptr_t>(&__heap_start);
 const uintptr_t start=p;
 while(p<=RAMEND&&*reinterpret_cast<volatile const uint8_t*>(p)==0xA5)++p;
 modemOutput(0xe0);
 modemOutput(14);
 modemOutput(RX_DIAGNOSTICS_COMMAND);
 outputCounter(edges);
 outputCounter(faults);
 outputCounter(rxOverflows);
 outputCounter(hostTimeouts);
 outputCounter(uint16_t(p-start));
 modemOutput(workTicks);
}

void transportStatusPoll(){host.renew(hostNow);}
#else
static volatile uint32_t dryRunWord;
#endif

ISR(USART_RX_vect)
{
 uint8_t f=UCSR0A,b=UDR0;
 if(uart.push(b,f&(_BV(FE0)|_BV(DOR0)|_BV(UPE0)))){
  EIMSK&=uint8_t(~RF_CLOCK_MASK);
#ifdef RX_GPIO_EXPERIMENT
  ++uartFaults;
#endif
 }
}

ISR(RF_CLOCK_IRQ)
{
#ifdef RX_GPIO_EXPERIMENT
 uint8_t start=TCNT0;
#endif
 bits.push(rfDataLevel());
#ifdef RX_GPIO_EXPERIMENT
 uint8_t ticks=uint8_t(TCNT0-start);
 if(ticks>maxRxWorkTicks)maxRxWorkTicks=ticks;
 ++rxEdges;
#endif
}
void modemOutput(uint8_t b){while(!(UCSR0A&_BV(UDRE0))){}UDR0=b;}
static void stopRX(){EIMSK&=uint8_t(~RF_CLOCK_MASK);bits.reset();receiving=false;settling=false;}
#ifdef RX_GPIO_EXPERIMENT
// UHF stock pin routing. ADF7021 electrical timing still unverified.
struct UHFBusPins {
 static void data(bool v){if(v)PORTB|=_BV(PB2);else PORTB&=uint8_t(~_BV(PB2));}
 static void clock(bool v){if(v)PORTD|=_BV(PD7);else PORTD&=uint8_t(~_BV(PD7));}
 static void latch(bool v){if(v)PORTB|=_BV(PB3);else PORTB&=uint8_t(~_BV(PB3));}
 static void delay(){_delay_us(1);}
};
static RfShift<UHFBusPins> rfShift;
#endif
static bool writeWord(uint32_t word){
#ifdef RX_GPIO_EXPERIMENT
 rfShift.stage(word);
 bool committed=false;
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
  if(word==PA_OFF_WORD||!uart.quarantined())committed=rfShift.latch();
 }
 return committed;
#else
 dryRunWord=word;
 return true;
#endif
}
static void retune(uint16_t now){stopRX();seenGeneration=modemRFGeneration();if(!modemRxReady()||!adfRxPlan(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 // R0/R1 use stock SPI routing and PLL; candidate mode profiles remain unvalidated.
 if(!guardedRxPlanFor(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 writeWord(PA_OFF_WORD); // PA disable before any synthesizer changes.
 for(uint8_t i=0;i<5;i++){if(!writeWord(plan[i]))return;}
 settling=true;settleSince=now;
}
static void advanceRF(uint16_t now){
 if(seenGeneration!=modemRFGeneration())retune(now);
 if(!settling||uint16_t(now-settleSince)<50)return;
 settling=false;
 for(uint8_t i=5;i<RX_PLAN_WORDS;++i){if(!writeWord(plan[i]))return;}
#ifdef RX_GPIO_EXPERIMENT
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
  if(!uart.quarantined()){EIFR=RF_CLOCK_FLAG;EIMSK|=RF_CLOCK_MASK;receiving=true;}
 }
#else
 receiving=true;
#endif
}
int main(){
 // HR3.26 UHF: D3 clock, D8 RX data; D9 remains input.
 EIMSK=0;rfInputs();
#ifdef RX_GPIO_EXPERIMENT
 PORTD&=uint8_t(~_BV(PD7));PORTB&=uint8_t(~(_BV(PB2)|_BV(PB3)));DDRD|=_BV(PD7);DDRB|=_BV(PB2)|_BV(PB3);
 writeWord(PA_OFF_WORD); // Best-effort PA disable at startup; not an electrical interlock.
 TCCR0A=0;TCCR0B=_BV(CS01);TCNT0=0;TIMSK0=0;
#endif
 EICRA=RF_CLOCK_RISING;EIFR=RF_CLOCK_FLAG;
 UCSR0A=_BV(U2X0);UBRR0H=0;UBRR0L=16;UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);
 TCCR1A=0;TCCR1B=_BV(CS11)|_BV(CS10);MillisecondClock elapsed(TCNT1);uint16_t packetLast=0;bool packetActive=false;sei();
 for(;;){uint16_t ms=elapsed.poll(TCNT1);
#ifdef RX_GPIO_EXPERIMENT
   hostNow=ms;
   if(host.tick(ms)){
     ++hostTimeouts;
     stopRX();writeWord(PA_OFF_WORD);modemHostLost();packetActive=false;
   }
#endif
   uint8_t b=0;UartIngress::Result ur;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ur=uart.poll(ms,b);}
   if(ur==UartIngress::FAULT){
     stopRX();writeWord(PA_OFF_WORD);modemHostLost();packetActive=false;
#ifdef RX_GPIO_EXPERIMENT
     host.invalidate();
#endif
     continue;
   }
   if(ur==UartIngress::BLOCKED)continue;
   if(ur==UartIngress::RECOVERED){retune(ms);continue;}
   if(ur==UartIngress::BYTE){modemFeed(b);packetLast=ms;packetActive=true;}else if(packetActive&&uint16_t(ms-packetLast)>=200){modemResetParser();packetActive=false;}
   if(uart.quarantined())continue;
#ifdef RX_GPIO_EXPERIMENT
   if(!host.ready())continue;
#endif
   // Apply host changes before consuming any bit from a previous RF mode.
   advanceRF(ms);
#ifdef STOCK_DMR_RX_DIAGNOSTIC
   if(!settling&&modemActiveMode()==0&&modemScanSelect(2))advanceRF(ms);
#else
   if(!settling&&scanner.tick(ms))advanceRF(ms);
#endif
   if(receiving){if(bits.failed()){
#ifdef RX_GPIO_EXPERIMENT
     ++rxOverflows;
#endif
     stopRX();modemRxReset();advanceRF(ms);
   }else{
     bool invert=modemInvertRX();
#ifdef STOCK_DMR_RX_DIAGNOSTIC
     // HR3.26 complements the UHF RX pin sample before matching DMR sync.
     invert=!invert;
#elif defined(P25_NXDN_M17_RX_DIAGNOSTIC)
     if(modemActiveMode()==2)invert=!invert;
#endif
     bool bit;
     for(uint8_t i=0;i<16&&bits.pop(bit);i++)modemRxBit(bit^invert);
   }}
 }
}
