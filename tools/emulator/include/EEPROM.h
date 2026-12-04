#pragma once
#include "Arduino.h"
#include <string.h>
#include <stdio.h>

#define EEPROM_SIZE 1024

#ifdef __cplusplus

class EEPROMClass {
    uint8_t data_[EEPROM_SIZE];
    bool    loaded_;
    char    path_[512];

    // Resolve eeprom.bin path once: same directory as the exe on Windows,
    // or next to the binary on POSIX. Falls back to CWD if resolution fails.
    void resolvePath() {
        path_[0] = '\0';
#ifdef _WIN32
        char exePath[512];
        DWORD n = GetModuleFileNameA(NULL, exePath, sizeof(exePath));
        if (n > 0 && n < sizeof(exePath)) {
            char *last = exePath + n - 1;
            while (last > exePath && *last != '\\' && *last != '/') last--;
            if (last > exePath) {
                size_t dirLen = (size_t)(last - exePath + 1);
                if (dirLen + 10 < sizeof(path_)) {
                    memcpy(path_, exePath, dirLen);
                    memcpy(path_ + dirLen, "eeprom.bin", 11);
                    return;
                }
            }
        }
#endif
        memcpy(path_, "eeprom.bin", 11);
    }

    void load() {
        if (loaded_) return;
        loaded_ = true;
        if (path_[0] == '\0') resolvePath();
        FILE* fp = fopen(path_, "rb");
        if (fp) {
            fread(data_, 1, EEPROM_SIZE, fp);
            fclose(fp);
        } else {
            memset(data_, 0xFF, EEPROM_SIZE);
        }
    }

    void save() {
        if (path_[0] == '\0') resolvePath();
        FILE* fp = fopen(path_, "wb");
        if (fp) {
            fwrite(data_, 1, EEPROM_SIZE, fp);
            fclose(fp);
        } else {
            fprintf(stderr, "EEPROM: cannot write %s\n", path_);
        }
    }

public:
    EEPROMClass() : loaded_(false) { memset(data_, 0xFF, EEPROM_SIZE); path_[0] = '\0'; }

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
