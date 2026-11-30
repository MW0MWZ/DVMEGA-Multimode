#pragma once
#include <stdint.h>
// Called by foreground with the edge IRQ excluded. Modulo-16-bit ms time.
class EdgeWatchdog {
 uint16_t since=0; uint8_t count=0;
public:
 void arm(uint16_t now,uint8_t edges){since=now;count=edges;}
 bool expired(uint16_t now,uint8_t edges){if(edges!=count){arm(now,edges);return false;}return uint16_t(now-since)>=10;}
};
