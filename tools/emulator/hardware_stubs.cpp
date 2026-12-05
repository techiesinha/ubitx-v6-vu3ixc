/**
 * hardware_stubs.cpp — No-op implementations for hardware-only code.
 *
 * This file replaces: encoder.cpp, ubitx_si5351.cpp, keyer.cpp,
 *                     ubitx_cat.cpp, morse.cpp.
 * setup.cpp is compiled directly (not stubbed).
 *
 * Also defines the global singleton objects for EEPROM, Serial, Wire, SPI.
 */

#include <SDL2/SDL.h>
#include "Arduino.h"
#include "EEPROM.h"
#include "Wire.h"
#include "SPI.h"
#include "ubitx.h"
#include "sdl_input.h"

// ---------------------------------------------------------------------------
// Singleton instances (declared extern in the stub headers)
// ---------------------------------------------------------------------------

HardwareSerial Serial;
EEPROMClass    EEPROM;
TwoWire        Wire;
SPIClass       SPI;

// ---------------------------------------------------------------------------
// digitalRead — override declared (non-inline) in Arduino.h
// FBUTTON (A2 = pin 16) reflects the SDL spacebar/enter state.
// PTT and all other pins return HIGH (not active).
// ---------------------------------------------------------------------------

int digitalRead(int pin) {
    // Always drain SDL events so keyup is seen inside while(btnDown()) loops.
    sdlPollEvents();
    if (pin == FBUTTON)
        return gBtnDown ? LOW : HIGH;
    return HIGH;
}

// ---------------------------------------------------------------------------
// ultoa — MinGW declares it deprecated in stdlib.h but provides no linkable
// symbol. Define it here so ubitx_ui.cpp can link.
// ---------------------------------------------------------------------------

#ifdef _WIN32
extern "C" char* ultoa(unsigned long val, char* buf, int radix) {
    if (radix == 16) sprintf(buf, "%lx", val);
    else             sprintf(buf, "%lu", val);
    return buf;
}
#endif

// ---------------------------------------------------------------------------
// Encoder setup (encoder.cpp not compiled, so we provide it here)
// ---------------------------------------------------------------------------

void enc_setup() {}

// ---------------------------------------------------------------------------
// Si5351 oscillator (ubitx_si5351.cpp)
// ---------------------------------------------------------------------------

int32_t calibration = 0;

void si5351bx_setfreq(uint8_t, uint32_t) {}
void initOscillators() {}
void si5351_set_calibration(int32_t cal) { calibration = cal; }

// ---------------------------------------------------------------------------
// CW keyer (keyer.cpp)
// ---------------------------------------------------------------------------

void cwKeyer() {}

// ---------------------------------------------------------------------------
// CAT control (ubitx_cat.cpp)
// ---------------------------------------------------------------------------

void checkCAT() {
    // SDL_Delay(1) throttles the busy wait produced by delay() being a stub,
    // keeping active_delay(N) approximately N ms without burning 100% CPU.
    SDL_Delay(1);
    sdlPollEvents();
}

// setup.cpp is compiled directly — no stubs needed.

// ---------------------------------------------------------------------------
// Morse output (morse.cpp)
// ---------------------------------------------------------------------------

void morseText(char*) {}
