#pragma once
#include <stdint.h>
// Only a complete, valid GET_STATUS renews the host lease. Call tick on every
// main-loop pass (including UART quarantine). 2 s matches upstream MMDVM_HS.
class HostWatchdog {
 uint16_t since=0; bool live=false;
public:
 static constexpr uint16_t TIMEOUT_MS=2000;
 bool ready() const {return live;}
 void renew(uint16_t now){since=now;live=true;}
 void invalidate(){live=false;}
 bool tick(uint16_t now){if(live&&uint16_t(now-since)>=TIMEOUT_MS){invalidate();return true;}return false;}
};
