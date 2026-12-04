#pragma once
#include "Arduino.h"
#include <string.h>
#include <stdio.h>

#define EEPROM_SIZE 1024

#ifdef __cplusplus

class EEPROMClass {
    uint8_t data_[EEPROM_SIZE];
    bool    loaded_;

    void load() {
        if (loaded_) return;
        loaded_ = true;
        FILE* fp = fopen("eeprom.bin", "rb");
        if (fp) {
            fread(data_, 1, EEPROM_SIZE, fp);
            fclose(fp);
        } else {
            memset(data_, 0xFF, EEPROM_SIZE);
        }
    }

    void save() {
        FILE* fp = fopen("eeprom.bin", "wb");
        if (fp) { fwrite(data_, 1, EEPROM_SIZE, fp); fclose(fp); }
    }

public:
    EEPROMClass() : loaded_(false) { memset(data_, 0xFF, EEPROM_SIZE); }

    uint8_t read(int addr) {
        load();
        return (addr >= 0 && addr < EEPROM_SIZE) ? data_[addr] : 0xFF;
    }

    void write(int addr, uint8_t val) {
        load();
        if (addr >= 0 && addr < EEPROM_SIZE) { data_[addr] = val; save(); }
    }

    template<typename T>
    void get(int addr, T& val) {
        load();
        if (addr >= 0 && addr + (int)sizeof(T) <= EEPROM_SIZE)
            memcpy(&val, data_ + addr, sizeof(T));
    }

    template<typename T>
    void put(int addr, const T& val) {
        load();
        if (addr >= 0 && addr + (int)sizeof(T) <= EEPROM_SIZE) {
            memcpy(data_ + addr, &val, sizeof(T));
            save();
        }
    }
};

extern EEPROMClass EEPROM;

#endif /* __cplusplus */
