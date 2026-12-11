#include "rf_tx_plan.h"
#include "adf_rx_plan.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
int main(){unsigned n=0;for(unsigned mode: {1u,2u,3u,4u,5u,7u})for(unsigned low=0;low<2;low++)for(uint32_t hz=430000000;hz<=450000000;hz+=1250){uint32_t p[RX_PLAN_WORDS],r0,r2;assert(adfRxPlan(mode,hz,low,p));assert(adfTxWords(hz,p[6],17,r0,r2));assert((r0>>27)==2);double f=7372800.0*(((r0>>19)&255)+((r0>>4)&32767)/32768.0);assert(fabs(f-hz)<=112.501);assert((r2&0x0007FF80UL)==((17UL<<13)|(0x31UL<<7)));assert((r2&~0x0007FF80UL)==p[6]);n++;}uint32_t a,b;assert(!adfTxWords(429999999,2,0,a,b));assert(!adfTxWords(433000000,2,64,a,b));assert(!adfTxWords(433000000,3,0,a,b));printf("%u candidate TX PLL/PA word cases PASS (no RF)\n",n);}
