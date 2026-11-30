#pragma once
#include <stdint.h>
// Offline RF register calculation only; no hardware access.
// HR3.26 stock disassembly suggests UHF PFD=14.7456 MHz, RF output divider=7.3728 MHz (RF divide by 2).
bool uhfReg0(uint32_t hz, bool rx, uint32_t& word);
