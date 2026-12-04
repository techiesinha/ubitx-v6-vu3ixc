#pragma once
#include <string.h>
#include <stdint.h>

// On the emulator PROGMEM data lives in normal RAM.
#define PROGMEM
#define PGM_P        const char*
#define PSTR(s)      (s)
#define F(s)         (s)

#define pgm_read_byte(p)   (*(const uint8_t  *)(p))
#define pgm_read_word(p)   (*(const uint16_t *)(p))
#define pgm_read_dword(p)  (*(const uint32_t *)(p))

#define memcpy_P   memcpy
#define strlen_P   strlen
#define strncpy_P  strncpy
#define strcmp_P   strcmp
