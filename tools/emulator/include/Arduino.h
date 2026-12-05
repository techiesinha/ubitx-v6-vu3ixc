#pragma once

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// --- Arduino type aliases ---
typedef bool     boolean;
typedef uint8_t  byte;

// --- Pin constants ---
#define HIGH 1
#define LOW  0
#define INPUT       0
#define OUTPUT      1
#define INPUT_PULLUP 2
#define DEFAULT     0

// --- Numeric base constants (for ultoa/itoa) ---
#define DEC 10
#define HEX 16
#define OCT  8
#define BIN  2

// --- Analog pin numbers (Nano) ---
#define A0  14
#define A1  15
#define A2  16
#define A3  17
#define A4  18
#define A5  19
#define A6  20
#define A7  21

// --- SPI constants (used by SPI.h stubs) ---
#define SPI_MODE0       0
#define MSBFIRST        0
#define SPI_CLOCK_DIV4  4

// --- millis / delay ---
// delay() is a no-op in the emulator: active_delay() uses millis() to gate
// its own loop, so the millis() check IS the timing authority. Making delay()
// sleep would cause each active_delay(N) iteration to overshoot by one Sleep
// period (the <= boundary condition), doubling every wait.  Timing accuracy
// is preserved; checkCAT() adds SDL_Delay(1) to throttle busy-wait loops.
#ifdef _WIN32
inline unsigned long millis() { return (unsigned long)GetTickCount(); }
#else
#  include <time.h>
inline unsigned long millis() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long)(ts.tv_sec * 1000UL + ts.tv_nsec / 1000000UL);
}
#endif
// cppcheck-suppress blockingDelay
inline void delay(unsigned long) {}

// --- Arduino I/O ---
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
int  digitalRead(int pin);  // implemented in hardware_stubs.cpp
inline void analogReference(int) {}
inline int  analogRead(int)   { return 0; }

// --- Tone (CW sidetone) ---
inline void tone(int, int) {}
inline void noTone(int) {}

// --- ultoa: MinGW declares it deprecated but provides no linkable symbol.
// hardware_stubs.cpp defines it for Windows. Here we provide it for POSIX
// (Linux/macOS) where avr-libc's version is also absent.
#ifndef _WIN32
static inline char* ultoa(unsigned long val, char* buf, int base) {
    if (base == 16) sprintf(buf, "%lx", val);
    else             sprintf(buf, "%lu", val);
    return buf;
}
#endif

// --- Serial stub (C++ only; wrapped so cppcheck C-mode linting passes) ---
#ifdef __cplusplus
class HardwareSerial {
public:
    void begin(int) {}
    void flush() {}
    void print(const char* s) { fputs(s ? s : "", stdout); }
    void print(int v) { printf("%d", v); }
    void println(const char* s) { puts(s ? s : ""); }
    void println(int v) { printf("%d\n", v); }
    int  available() { return 0; }
    int  read() { return -1; }
    void write(uint8_t ch) { putchar(ch); }
};

extern HardwareSerial Serial;
#endif
