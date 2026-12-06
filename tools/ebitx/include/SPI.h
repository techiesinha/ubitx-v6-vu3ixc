#pragma once
#include "Arduino.h"

#ifdef __cplusplus

struct SPISettings {
    SPISettings(long, int, int) {}
};

class SPIClass {
public:
    void begin() {}
    void end() {}
    void setClockDivider(int) {}
    void setBitOrder(int) {}
    void setDataMode(int) {}
    void beginTransaction(SPISettings) {}
    void endTransaction() {}
    uint8_t  transfer(uint8_t) { return 0; }
    uint16_t transfer16(uint16_t) { return 0; }
    void     transfer(void*, size_t) {}
};

extern SPIClass SPI;

#endif /* __cplusplus */
