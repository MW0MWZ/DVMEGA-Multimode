#pragma once
#include <stdint.h>
#include "bit_mask.h"
// Single ISR producer / foreground consumer, one byte index per owner.
// 255 usable bits; overflow latches a fault until reset with IRQs disabled.
class RxBitQueue {
 volatile uint8_t data[32]={},head=0,tail=0; volatile bool fault=false;
public:
 bool push(bool bit){uint8_t h=head,n=uint8_t(h+1);if(fault||n==tail){fault=true;return false;}uint8_t mask=bitMask(h);if(bit)data[h>>3]|=mask;else data[h>>3]&=uint8_t(~mask);head=n;return true;}
 bool pop(bool&bit){uint8_t t=tail;if(fault||t==head)return false;bit=(data[t>>3]&bitMask(t))!=0;tail=uint8_t(t+1);return true;}
 bool failed()const{return fault;}
 void reset(){head=tail=0;fault=false;}
};
