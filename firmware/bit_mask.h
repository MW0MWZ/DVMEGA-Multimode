#pragma once
#include <stdint.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
static const uint8_t bitMasks[8] PROGMEM={1,2,4,8,16,32,64,128};
static inline uint8_t bitMask(uint8_t i){return pgm_read_byte(bitMasks+(i&7));}
#else
static inline uint8_t bitMask(uint8_t i){return uint8_t(1U<<(i&7));}
#endif
