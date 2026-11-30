// AVR UART transport with no RF GPIO initialization or writes.
// Only the uart-diagnostic target is intended for the UART-only hardware check.
#include "modem.h"
#ifdef RF_PLAN_BUDGET
#include "adf_rx_plan.h"
#include "rf_bit_queue.h"
static RxBitQueue rfQueue;
#endif
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
static volatile uint8_t uartBuffer[64],head,tail;
static volatile bool fault;
#ifdef RF_BUDGET_ONLY
volatile uint8_t injectedBit,injectedReady;
volatile uint32_t budgetCheck;
#endif
ISR(USART_RX_vect){uint8_t flags=UCSR0A,b=UDR0;uint8_t next=(head+1)&63;if((flags&(_BV(FE0)|_BV(DOR0)|_BV(UPE0)))||next==tail){fault=true;return;}uartBuffer[head]=b;head=next;}
void modemOutput(uint8_t b){while(!(UCSR0A&_BV(UDRE0))){} UDR0=b;}
static bool readByte(uint8_t&b){bool ok=false;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(fault){tail=head;fault=false;modemResetParser();}if(tail!=head){b=uartBuffer[tail];tail=(tail+1)&63;ok=true;}}return ok;}
int main(){
 // AVR 16MHz double-speed 115200 nominal (actual 117647 baud, +2.12%).
 UCSR0A=_BV(U2X0);UBRR0H=0;UBRR0L=16;UCSR0C=_BV(UCSZ01)|_BV(UCSZ00);UCSR0B=_BV(RXEN0)|_BV(TXEN0)|_BV(RXCIE0);
 // Free-running 16-bit timer: 4 us/tick. 200ms parser idle timeout.
 TCCR1A=0;TCCR1B=_BV(CS11)|_BV(CS10);sei();uint16_t last=TCNT1;bool active=false;
 for(;;){uint8_t b;if(readByte(b)){modemFeed(b);last=TCNT1;active=true;}else if(active&&uint16_t(TCNT1-last)>=50000U){modemResetParser();active=false;}modemTick();
#ifdef RF_BUDGET_ONLY
 #ifdef RF_PLAN_BUDGET
 if(injectedReady){injectedReady=0;rfQueue.push(injectedBit&1);}
 bool rfBit;if(rfQueue.pop(rfBit))modemRxBit(rfBit);
 if(rfQueue.failed())rfQueue.reset();
 uint32_t words[RX_PLAN_WORDS];
 if(adfRxPlan(injectedBit,modemRxHz(),false,words))for(auto word:words)budgetCheck=word;
#else
 if(injectedReady){injectedReady=0;modemRxBit(injectedBit&1);}
#endif
 budgetCheck=modemBits()^modemRxReg()^modemTxReg();
#endif
 }
}
