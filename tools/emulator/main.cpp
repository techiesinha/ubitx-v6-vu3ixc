/**
 * main.cpp — Emulator entry point.
 *
 * Calls the firmware's setup() once then drives loop() continuously.
 * Both are defined in ubitx-v6-vu3ixc.ino (compiled as C++ by CMake).
 * SDL window lifetime is managed by displayInit() / exit() in nano_gui_sdl.cpp.
 */

#include "Arduino.h"

// Declared in ubitx-v6-vu3ixc.ino
extern void setup();
extern void loop();

int main(int, char**) {
    setup();
    while (true) {
        loop();
    }
    return 0;
}
