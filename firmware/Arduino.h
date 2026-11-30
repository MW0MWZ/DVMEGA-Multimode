#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#else
#define PROGMEM
#define pgm_read_byte(p) (*(p))
#define pgm_read_word(p) (*(p))
#define pgm_read_dword(p) (*(p))
#endif
