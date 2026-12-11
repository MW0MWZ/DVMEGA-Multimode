#pragma once
#include <stdint.h>
// Transmit register words.
bool adfTxWords(uint32_t hz,uint32_t rxR2,uint8_t power,uint32_t& r0,uint32_t& r2);

// Host level scaling: the RX plan's R2 deviation, for either radio, scaled by
// the host's TX level.
constexpr uint32_t TX_DEVIATION_MASK=0x0ff80000UL;
constexpr uint32_t TX_PA_MASK=0x0007ff80UL;
// lowBias selects the stock HR3.26 DMR/YSF PA bias (R2 PA_BIAS 2, 9 uA),
// used for all 4FSK modes, instead of the D-Star one (3, 11 uA).
bool adfTxHostWords(uint32_t hz,uint32_t rxR2,uint8_t level,uint8_t power,uint32_t& r0,uint32_t& r2,bool lowBias=false);
bool adfTxHostR2(uint32_t rxR2,uint8_t level,uint8_t power,uint32_t& r2,bool lowBias=false);
