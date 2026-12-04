#pragma once
#include "Arduino.h"

#ifdef __cplusplus

class TwoWire {
public:
    void begin() {}
    void beginTransmission(int) {}
    void write(uint8_t) {}
    uint8_t endTransmission() { return 0; }
    uint8_t requestFrom(int, int) { return 0; }
    int read() { return 0; }
    int available() { return 0; }
};

extern TwoWire Wire;

#endif /* __cplusplus */
