#pragma once
#include <stdint.h>
// Single ISR producer, foreground consumer. Foreground methods require IRQ
// exclusion on AVR. After a lost byte, arbitrary payload must not be parsed
// as a new frame; discard until a full quiet interval has elapsed.
class UartIngress {
 volatile uint8_t data[128]={},head=0,tail=0;
 volatile bool blocked=false, activity=false, pending=false;
 uint16_t quietSince=0;
public:
 enum Result:uint8_t { EMPTY, BYTE, FAULT, BLOCKED, RECOVERED };
 static constexpr uint16_t QUIET_MS=200;
 // Returns true on the first fault of an episode (caller aborts RF).
 bool push(uint8_t b,bool error=false){
  if(blocked){activity=true;return false;}
  uint8_t n=(head+1)&127;
  if(error||n==tail){blocked=true;activity=true;pending=true;return true;}
  data[head]=b;head=n;return false;
 }
 bool quarantined()const{return blocked;}
 Result poll(uint16_t now,uint8_t& b){
  if(blocked){
   if(activity){quietSince=now;activity=false;}
   if(pending){tail=head;pending=false;return FAULT;}
   if(uint16_t(now-quietSince)>=QUIET_MS){blocked=false;return RECOVERED;}
   return BLOCKED;
  }
  if(tail==head)return EMPTY;
  b=data[tail];tail=(tail+1)&127;return BYTE;
 }
};
