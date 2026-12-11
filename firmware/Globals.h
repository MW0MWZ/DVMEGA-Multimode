#pragma once
#include "Arduino.h"
#include "Config.h"
#include "Debug.h"
extern bool m_tx;
class ModemIO { public: void setDecode(bool); uint16_t getSpace() const; void write(uint8_t*,uint16_t); };
extern ModemIO io;
class ModemSerial { public:
void writeDStarHeader(const uint8_t*,uint8_t);
void writeDStarData(const uint8_t*,uint8_t);
void writeYSFData(const uint8_t*,uint8_t);
void writeP25Hdr(const uint8_t*,uint8_t);
void writeP25Ldu(const uint8_t*,uint8_t);
void writeNXDNData(const uint8_t*,uint8_t);
void writeM17LinkSetup(const uint8_t*,uint8_t);
void writeM17Stream(const uint8_t*,uint8_t);
void writeM17Packet(const uint8_t*,uint8_t);
void writeDStarLost();
void writeDStarEOT();
void writeYSFLost();
void writeP25Lost();
void writeNXDNLost();
void writeDPMR(uint8_t,const uint8_t*,uint8_t);
void writeM17EOT();
void writeM17Lost();
void writeDMRData(bool,const uint8_t*,uint8_t); void writeDMRLost(bool);
}; extern ModemSerial serial;
// MMDVM_HS's DMR calibration state; the DVMEGA has none.
constexpr uint8_t STATE_DMRCAL=98; constexpr uint8_t m_calState=0;
extern uint32_t m_modeTimerCnt;
