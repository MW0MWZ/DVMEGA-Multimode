// The DVMEGA's radio: ADF7021 set-up, receive and transmit, the host UART
// and the main loop.
#include "modem.h"
#include "ms_clock.h"
#include "adf_rx_plan.h"
#include "rf_bit_queue.h"
#include "scan.h"
#include "tx_service.h"
#include "rf_edge.h"
#include "rf_edge_dispatch.h"
#include "rx_latch_timing.h"
#include "rf_tx_plan.h"
#include "edge_watchdog.h"
#include "host_watchdog.h"
#include "uart_ingress.h"
#include "rf_hw_sequence.h"
#include "board.h"
#include "rf_profile.h"
#include "rx_guard.h"
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
static TxService txService;
static RfEdge rfEdge;
static volatile uint8_t edgeCount;
// The UHF ADF7021's SPI and TX data pins.
struct RadioPins {
 static void data(bool v){rfData(v);}
 static void clock(bool v){rfSclk(v);}
 static void latch(bool v){rfLatch(v);}
 static inline __attribute__((always_inline)) void tx(bool v){rfTx(v);}
 static void init(){rfOutputs();}
 static void delay(){_delay_us(1);}
 static uint8_t edgeTime;
 static bool txDeadline(){return RxLatchTiming::txOnTime(edgeTime,TCNT0);}
 static bool rxDelay(){
  RxLatchTiming::Result r;
  do {r=RxLatchTiming::classify(edgeTime,TCNT0);} while(r==RxLatchTiming::WAIT);
  return r==RxLatchTiming::READY;
 }
};
uint8_t RadioPins::edgeTime;
static RfHardwareSequence<RadioPins> bus;
static volatile bool fourFsk;
static volatile bool shutdownPending;
static void failISR(){rfEdge.fault(txService.clock);bus.requestFault();shutdownPending=true;EIMSK&=uint8_t(~RF_CLOCK_ALL);RadioPins::tx(false);}

static EdgeWatchdog watchdog;
static HostWatchdog host;
static bool rxWordStaged;
uint16_t transportSpace(){return txService.space();}
void transportWrite(bool b){txService.write(b);}
bool transportBusy(){return txService.clock.busy();}
bool transportAccepting(){
 return !shutdownPending&&host.ready()&&txService.accepting();
}
bool transportClaimData(){bool ok;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ok=!shutdownPending&&host.ready()&&txService.claimData();}return ok;}
bool transportReleaseData(){bool ok;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ok=txService.releaseData();}return ok;}
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
#include <util/delay.h>
static UartIngress uart;
static RxBitQueue bits;
static ModeScan scanner;
static uint16_t seenGeneration, settleSince;
static bool settling, receiving;
static uint8_t planIndex;
static uint32_t plan[RX_PLAN_WORDS];
static uint16_t hostNow;

ISR(HOST_RX_IRQ){uint8_t f=UCSR0A,b=UDR0;if(uart.push(b,f&(_BV(FE0)|_BV(DOR0)|_BV(UPE0)))){failISR();}}
ISR(RF_CLOCK_IRQ){
 RadioPins::edgeTime=TCNT0;
 bool bit=false;uint8_t ev=rfEdge.edge(rfClockLevel(),rfDataLevel(),txService.clock,bit);
 if(!ev)return;
 ++edgeCount;
 if(!dispatchRfTransition<RadioPins>(bus,ev,bit,fourFsk,modemTxPinInvert())){failISR();return;}
 if(ev&RfEdge::RX_BIT){if(!txService.clock.busy())bits.push(bit);}

}
// The VHF radio's clock vector runs the same handler.
ISR(RF_CLOCK_IRQ_VHF,ISR_ALIASOF(RF_CLOCK_IRQ));
void transportStatusPoll(){host.renew(hostNow);}
void modemOutput(uint8_t b){while(!(UCSR0A&_BV(UDRE0))){if(shutdownPending)return;}if(!shutdownPending)UDR0=b;}
static void stopRX(){ATOMIC_BLOCK(ATOMIC_RESTORESTATE){EIMSK&=uint8_t(~RF_CLOCK_ALL);bits.reset();rfEdge.reset(rfClockLevel());receiving=false;settling=false;}}
static void serviceShutdown(){
 stopRX();bus.requestFault();RadioPins::tx(false);bus.shutdown();
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){shutdownPending=false;}
}
static void hostLost(){serviceShutdown();ATOMIC_BLOCK(ATOMIC_RESTORESTATE){txService.clock.reset();}modemHostLost();}
static RfShift<RadioPins> initShift;
static bool writeWord(uint32_t word){
 if(uart.quarantined()||shutdownPending)return false;
 initShift.stage(word);
 bool ok=false;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(!uart.quarantined()&&!shutdownPending)ok=initShift.latch();}
 return ok;
}
static void retune(uint16_t now){stopRX();if(uart.quarantined()||shutdownPending)return;bus.requestFault();seenGeneration=modemRFGeneration();if(!modemRxReady()||!adfRxPlan(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 // R0/R1 use stock SPI routing and PLL.
 if(!guardedRxPlanFor(modemActiveMode(),modemRxHz(),modemLowYSF(),plan))return;
 // The radio follows the RX frequency (stock 0x33B6-0x33D8). Leave the old
 // one receiving with its PA off, then switch; the RF interrupts are masked.
 if(isVHF(modemRxHz())!=rfVHF){if(!writeWord(PA_OFF_WORD))return;rfVHF=!rfVHF;}
 if(!writeWord(PA_OFF_WORD))return;
 for(planIndex=0;planIndex<5;planIndex++)if(!writeWord(plan[planIndex]))return;
 settling=true;settleSince=now;
}
static void startRX(){
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
  if(uart.quarantined()||shutdownPending){failISR();return;}
  EIFR=RF_CLOCK_FLAG;
  rfEdge.reset(rfClockLevel());
  EIMSK|=RF_CLOCK_MASK;
  receiving=true;
 }
}
// Stock HR3.26 pin setup (0x4078-0x414C): D4 (status LED), D6 (VHF TX data),
// D12 (VHF ADF7021 SLE) and A0-A5 are outputs, driven low. D12 shares SDATA
// and SCLK with the UHF chip, so it must not float on a dual-band board.
static void boardPins(){boardOutputs();}
// Stock status outputs (0x3198, changelog 3.19): A0 high in TX, A1 high while
// receiving, and the D4 LED: steady in TX, 0.5 s on/off while receiving, a
// 25 ms flash every 100 ms with no host, otherwise a 50 ms flash each second.
// Stock times the LED from the radio's bit clock; this uses the ms clock.
static void statusLights(uint16_t ms){
 bool tx=transportBusy(),rx=!tx&&modemDecoded();
 statusTX(tx);
 statusRX(rx);
 uint8_t p=modemProtocol();uint16_t period=1000,on=50;
 if(tx)on=period;else if(rx)on=500;else if(!p||(p==1&&!host.ready())){period=100;on=25;}
 statusLED(ms%period<on);
}
// How long the part-written plan must sit before the rest goes out. R6 bit 4
// is IF_FINE_CAL: with it the IF filter calibration takes 5.2 ms, without it
// the coarse pass alone takes 0.2 ms (ADF7021 Table 21). The VCO wants 0.7 ms
// either way and R0, which needs it, is not written until this is over. The ms
// clock counts whole milliseconds, so N here guarantees only N-1 of them.
static uint8_t settleMs(){return (plan[3]&0x10)?8:3;}
static void advanceRF(uint16_t now){if(seenGeneration!=modemRFGeneration())retune(now);if(settling&&uint16_t(now-settleSince)>=settleMs()){for(;planIndex<RX_PLAN_WORDS;planIndex++)if(!writeWord(plan[planIndex])){settling=false;return;}settling=false;
 if(uart.quarantined()||shutdownPending||!bus.beginRX(plan[5],plan[6],[](){return !uart.quarantined()&&!shutdownPending;}))return;
 startRX();}}
// Stock's boot probe for the VHF radio (0x418C-0x41D4): set it receiving
// D-Star on 145 MHz and count its clock; more than 100 rising edges in
// 50 ms means a dual-band board. Then back to the UHF radio, which is
// always there.
// It uses the RX plan buffer, unused until the first retune, and is kept
// out of main() so it adds nothing to main()'s stack frame.
static __attribute__((noinline)) bool probeVHF(){
 bool found=false;
 rfVHF=true;
 if(adfRxPlan(1,145000000UL,false,plan)){
  for(uint8_t i=0;i<RX_PLAN_WORDS;i++)writeWord(plan[i]);
  rfVHFClockPullup(true);
  uint16_t t=TCNT1;while(uint16_t(TCNT1-t)<2500){} // 10 ms to settle (4 us ticks)
  uint8_t edges=0;bool last=rfClockLevel();t=TCNT1;
  while(uint16_t(TCNT1-t)<12500){bool l=rfClockLevel();if(l&&!last&&edges<255)++edges;last=l;}
  found=edges>100;
  rfVHFClockPullup(false);
 }
 rfVHF=false;
 return found;
}
int main(){
 // HR3.26 UHF: D3 clock, D8 receive data, D9 TX data.
 EIMSK=0;rfInputs();boardPins();RadioPins::init();bus.shutdown();

 rfClockIrqConfig();EIFR=RF_CLOCK_ALL;
 UCSR0A=_BV(U2X0);UBRR0H=0;UBRR0L=16;UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);
 TCCR0A=0;TCCR0B=_BV(CS01);TCNT0=0;TIMSK0=0;
 TCCR1A=0;TCCR1B=_BV(CS11)|_BV(CS10);modemSetVHF(probeVHF());MillisecondClock elapsed(TCNT1);uint16_t packetLast=0;bool packetActive=false;sei();
 for(;;){uint16_t ms=elapsed.poll(TCNT1);
   hostNow=ms;if(host.tick(ms)){hostLost();packetActive=false;}
   statusLights(ms);
   uint8_t b=0;UartIngress::Result ur;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ur=uart.poll(ms,b);}
   if(ur==UartIngress::FAULT){host.invalidate();hostLost();packetActive=false;continue;}
   if(ur==UartIngress::BLOCKED)continue;
   if(ur==UartIngress::RECOVERED){retune(ms);continue;}
   if(ur==UartIngress::BYTE){modemFeed(b);packetLast=ms;packetActive=true;}else if(packetActive&&uint16_t(ms-packetLast)>=200){modemResetParser();packetActive=false;}
   if(uart.quarantined())continue;
   if(shutdownPending){serviceShutdown();txService.before();advanceRF(ms);continue;}
   // Retune and finish settling before receiving.
   advanceRF(ms);if(!settling&&scanner.tick(ms))advanceRF(ms);
   if(receiving){
     uint8_t phase=txService.clock.phase();
     if(phase==TxClock::FAULT||phase==TxClock::COMPLETE){
       stopRX();
       if(phase==TxClock::COMPLETE&&bus.finishRX()){
         // R0 was latched by the RF ISR, and finishRX restored RX R2.
         // The host cannot reconfigure RF during TX. Acknowledge only the
         // generation increment from resetting the mode's frame state.
         txService.before();
         seenGeneration=modemRFGeneration();
         startRX();
       }else{
         serviceShutdown();
         txService.before();
         advanceRF(ms);
       }
     }else{
       modemTick();
       bool prepareTX;
       ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
         txService.after();
         // The RX latch ISR updates both phases. Read them together so a
         // completed burst cannot look like a new burst awaiting TX.
         prepareTX=txService.clock.phase()==TxClock::RUNNING&&rfEdge.phase()==RfEdge::RX;
       }
       if(prepareTX){
         uint32_t r2;
         uint8_t power=modemRFPower();
         // D-Star (GMSK) and POCSAG (2FSK) are two-level; the rest are 4FSK.
         // 4FSK uses stock HR3.26's DMR/YSF PA bias (9 uA), the others its
         // D-Star bias (11 uA).
         uint8_t m=modemActiveMode();bool four=m!=1&&m!=6;
         if(adfTxHostR2(plan[6],modemTxLevel(),power,r2,four)){
           // Shift with interrupts enabled. Publish both state machines atomically.
           // SET_FREQ already validated and calculated the transmit PLL word.
           bool prepared=bus.prepareTX(modemTxReg(),r2);
           ATOMIC_BLOCK(ATOMIC_RESTORESTATE){bits.reset();rxWordStaged=false;fourFsk=four;if(prepared&&!uart.quarantined()&&bus.armTX()&&rfEdge.arm(txService.clock,fourFsk,rfClockLevel()))watchdog.arm(ms,edgeCount);else{failISR();}}
         }else{ATOMIC_BLOCK(ATOMIC_RESTORESTATE){failISR();}}
       }
       if(!rxWordStaged&&rfEdge.phase()==RfEdge::TX){
         bool prepared=bus.prepareRX();
         ATOMIC_BLOCK(ATOMIC_RESTORESTATE){rxWordStaged=prepared&&bus.armRX()&&rfEdge.stageRX();if(!rxWordStaged)failISR();}
       }
       ATOMIC_BLOCK(ATOMIC_RESTORESTATE){
         if(rfEdge.phase()!=RfEdge::RX&&rfEdge.phase()!=RfEdge::FAILED){
           if(watchdog.expired(ms,edgeCount)){failISR();}
         }
       }
     }
   }
   if(receiving&&!transportBusy()){if(bits.failed()){stopRX();modemRxReset();advanceRF(ms);}else{bool invert=modemRxInvert();
     bool bit;
     for(uint8_t i=0;i<16&&bits.pop(bit);i++)modemRxBit(bit^invert);}}
 }
}
