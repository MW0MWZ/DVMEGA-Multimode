// External-clock bench transport. GPIO input only; RF words and TX bits stay in SRAM.
// This target deliberately prohibits all RF writes. Not for flashing.
#include "modem.h"
#include "adf_rx_plan.h"
#include "rf_bit_queue.h"
#include "scan.h"
#include "tx_service.h"
#include "rf_edge.h"
#include "rf_tx_plan.h"
#include "edge_watchdog.h"
#include "host_watchdog.h"
#include "uart_ingress.h"
#include "rf_bus.h"
#include "uhf_pins.h"
#include "rx_guard.h"
#include <avr/interrupt.h>
#include <util/atomic.h>
#ifdef RX_GPIO_EXPERIMENT
#error TX bench must never enable RF GPIO
#endif
static TxService txService;
static RfEdge rfEdge;
static volatile uint8_t lastBit, edgeCount, lastEvent;
static RfBus bus;
static EdgeWatchdog watchdog;
static HostWatchdog host;
static bool rxWordStaged;
uint16_t transportSpace(){return txService.space();}
void transportWrite(bool b){txService.write(b);}
bool transportBusy(){return txService.clock.busy();}
bool transportAccepting(){return host.ready()&&txService.accepting();}
bool transportClaimData(){bool ok;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ok=host.ready()&&txService.claimData();}return ok;}
bool transportReleaseData(){bool ok;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ok=txService.releaseData();}return ok;}
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
static UartIngress uart;
static RxBitQueue bits;
static ModeScan scanner;
static uint16_t seenGeneration, settleSince;
static bool settling, receiving;
static uint8_t planIndex;
static uint32_t plan[RX_PLAN_WORDS];

volatile uint8_t injectedReady,injectedBit;
ISR(USART_RX_vect){uint8_t f=UCSR0A,b=UDR0;if(uart.push(b,f&(_BV(FE0)|_BV(DOR0)|_BV(UPE0)))){rfEdge.fault(txService.clock);bus.abort();}}
ISR(RF_CLOCK_IRQ){
 bool bit;uint8_t ev=rfEdge.edge(rfClockLevel(),rfDataLevel(),txService.clock,bit);
 if(ev){++edgeCount;lastEvent=ev;}
 if(ev&RfEdge::TX_BIT)lastBit=bit;
 if(((ev&RfEdge::TX_LATCH)&&!bus.latchTX())||((ev&RfEdge::RX_LATCH)&&!bus.latchRX())||(ev&RfEdge::FAULT)){rfEdge.fault(txService.clock);bus.abort();}
 if(ev&RfEdge::RX_BIT){if(!txService.clock.busy())bits.push(bit);}
 // No artificial delay in the ISR: physical latch timing is not implemented.
}
static uint16_t hostNow;
void transportStatusPoll(){host.renew(hostNow);}
void modemOutput(uint8_t b){while(!(UCSR0A&_BV(UDRE0))){}UDR0=b;}
static void stopRX(){ATOMIC_BLOCK(ATOMIC_RESTORESTATE){EIMSK&=uint8_t(~RF_CLOCK_MASK);bits.reset();rfEdge.reset(rfClockLevel());receiving=false;settling=false;}}
static void hostLost(){stopRX();ATOMIC_BLOCK(ATOMIC_RESTORESTATE){bus.abort();txService.clock.reset();}modemHostLost();}
static void writeWord(uint32_t word){ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(!uart.quarantined())bus.writeRXWord(word);}}
static void retune(uint16_t now){stopRX();ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(uart.quarantined())return;bus.reset();}seenGeneration=modemRFGeneration();if(!modemRxReady()||!adfRxPlan(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 // R0/R1 use stock SPI routing and PLL; candidate mode profiles remain unvalidated.
 if(!guardedRxPlanFor(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 for(planIndex=0;planIndex<5;planIndex++)writeWord(plan[planIndex]);
 settling=true;settleSince=now;
}
static void advanceRF(uint16_t now){if(seenGeneration!=modemRFGeneration())retune(now);if(settling&&uint16_t(now-settleSince)>=50){for(;planIndex<RX_PLAN_WORDS;planIndex++)writeWord(plan[planIndex]);settling=false;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(uart.quarantined()||!bus.ready(plan[5],plan[6])){bus.abort();return;}EIFR=RF_CLOCK_FLAG;rfEdge.reset(rfClockLevel());EIMSK|=RF_CLOCK_MASK;receiving=true;}}}
int main(){
 // HR3.26 UHF: D3 clock, D8 receive data, D9 TX remains input.
 EIMSK=0;rfInputs();

 EICRA=RF_CLOCK_CHANGE;EIFR=RF_CLOCK_FLAG;
 UCSR0A=_BV(U2X0);UBRR0H=0;UBRR0L=16;UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);
 TCCR1A=0;TCCR1B=_BV(CS11)|_BV(CS10);uint16_t last=TCNT1,ms=0,rem=0,packetLast=0;bool packetActive=false;sei();
 for(;;){uint16_t t=TCNT1,delta=uint16_t(t-last);last=t;uint32_t ticks=uint32_t(rem)+delta;ms+=ticks/250;rem=ticks%250;
   hostNow=ms;if(host.tick(ms)){hostLost();packetActive=false;}
   uint8_t b=0;UartIngress::Result ur;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ur=uart.poll(ms,b);}
   if(ur==UartIngress::FAULT){host.invalidate();hostLost();packetActive=false;continue;}
   if(ur==UartIngress::BLOCKED)continue;
   if(ur==UartIngress::RECOVERED){retune(ms);continue;}
   if(ur==UartIngress::BYTE){modemFeed(b);packetLast=ms;packetActive=true;}else if(packetActive&&uint16_t(ms-packetLast)>=200){modemResetParser();packetActive=false;}
   if(uart.quarantined())continue;
   // Retune and finish settling before starting the external-edge experiment.
   advanceRF(ms);if(!settling&&scanner.tick(ms))advanceRF(ms);
   if(receiving){
     uint8_t phase=txService.clock.phase();
     if(phase==TxClock::FAULT||phase==TxClock::COMPLETE){
       stopRX();ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(phase==TxClock::FAULT)bus.abort();}txService.before();advanceRF(ms);
     }else{
       modemTick();
       ATOMIC_BLOCK(ATOMIC_RESTORESTATE){txService.after();}
       if(txService.clock.phase()==TxClock::RUNNING&&rfEdge.phase()==RfEdge::RX){
         uint32_t r0,r2;
         if(adfTxHostWords(modemTxHz(),plan[6],modemTxLevel(),modemRFPower(),r0,r2)){
           ATOMIC_BLOCK(ATOMIC_RESTORESTATE){bits.reset();rxWordStaged=false;if(!uart.quarantined()&&bus.stageTX(r0,r2)&&rfEdge.arm(txService.clock,modemActiveMode()!=1,rfClockLevel()))watchdog.arm(ms,edgeCount);else{rfEdge.fault(txService.clock);bus.abort();}}
         }else{ATOMIC_BLOCK(ATOMIC_RESTORESTATE){rfEdge.fault(txService.clock);bus.abort();}}
       }
       ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
         if(!rxWordStaged&&rfEdge.phase()==RfEdge::TX){rxWordStaged=bus.stageRX()&&rfEdge.stageRX();if(!rxWordStaged){rfEdge.fault(txService.clock);bus.abort();}}
         if(rfEdge.phase()!=RfEdge::RX&&rfEdge.phase()!=RfEdge::FAILED){
           if(watchdog.expired(ms,edgeCount)){rfEdge.fault(txService.clock);bus.abort();}
         }
       }
     }
   }
   if(injectedReady){injectedReady=0;bits.push(injectedBit&1);}
   if(receiving&&!transportBusy()){if(bits.failed()){stopRX();modemRxReset();advanceRF(ms);}else{bool bit;for(uint8_t i=0;i<16&&bits.pop(bit);i++)modemRxBit(bit^modemInvertRX());}}
 }
}
