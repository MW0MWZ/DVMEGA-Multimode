#pragma once
#include <stdint.h>
// The ADF7021 frequency (R0) calculation, for the DVMEGA's two radios.
// As stock HR3.26, the radio is chosen by frequency: below 200 MHz the VHF
// ADF7021, from 200 MHz the UHF one (0x33B6-0x33D8).
// The amateur bands: 2 m 144-148 MHz and 70 cm 430-450 MHz, or 144-146 and
// 430-440 MHz in Japan (JAPAN=1). The modem refuses (NAKs) anything else.
constexpr uint32_t VHF_MIN_HZ=144000000UL;
constexpr uint32_t UHF_MIN_HZ=430000000UL;
#ifdef DVMEGA_JAPAN
constexpr uint32_t VHF_MAX_HZ=146000000UL;
constexpr uint32_t UHF_MAX_HZ=440000000UL;
#else
constexpr uint32_t VHF_MAX_HZ=148000000UL;
constexpr uint32_t UHF_MAX_HZ=450000000UL;
#endif
static inline bool isVHF(uint32_t hz){return hz<200000000UL;}
// Stock: 14.7456 MHz crystal and RF divide-by-2 on both radios, with R=2
// at VHF (3.6864 MHz per N) and R=1 at UHF (7.3728 MHz per N). RX R0 sets
// the LO 100 kHz below the channel on both.
bool adfReg0(uint32_t hz, bool rx, uint32_t& word);
