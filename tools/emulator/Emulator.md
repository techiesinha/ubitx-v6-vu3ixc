# UI Emulator

Compiles the firmware's UI code on a Windows PC and renders the 320×240 display in an SDL2 window. No hardware required. Use it to see your UI changes immediately without flashing the radio.

---

## How it works

The emulator compiles the **real firmware files** (`ubitx_ui.cpp`, `callsign.cpp`, `ubitx-v6-vu3ixc.ino`) unchanged on your PC. Only the hardware layer is replaced:

| Replaced | With |
|---|---|
| `nano_gui.cpp` (ILI9341 SPI display driver) | `nano_gui_sdl.cpp` — writes pixels to an SDL2 window |
| `encoder.cpp` | Arrow keys on keyboard |
| `ubitx_si5351.cpp`, `keyer.cpp`, `morse.cpp` | Silent no-ops |
| Arduino `EEPROM` | `eeprom.bin` file next to the exe — frequencies and settings persist between runs |
| `digitalRead(FBUTTON)` | Space / Enter key held down |

The window is 640×480 pixels — an exact 2× scale of the radio's 320×240 display.

---

## Prerequisites (one-time)

Install [MSYS2](https://www.msys2.org). After installation, open the **MSYS2 MinGW64** terminal and run:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-make
```

This installs the C++ compiler, CMake, SDL2, and make. You only do this once per machine.

---

## Build and run

Double-click `tools/emulator/build.bat` or run it from any terminal:

```
tools\emulator\build.bat
```

The script:
1. Configures the build with CMake (always runs; fast no-op when nothing changed)
2. Compiles only the files that changed since the last build
3. Copies the required SDL DLLs next to the exe
4. Launches the emulator

The first build takes about 10–15 seconds. Subsequent builds after a single-file change take 2–3 seconds.

---

## Controls

| Input | Action |
|---|---|
| `↑` / `↓` arrow keys | Encoder turn (one tick per press) |
| `Page Up` / `Page Down` | Encoder fast-step (10 ticks) |
| `Space` or `Enter` (hold) | Front button held down |
| Left mouse click (hold) | Touch screen tap |

---

## Workflow: testing a UI change

1. Edit the firmware UI file — `ubitx_ui.cpp`, `callsign.cpp`, or the `.ino`
2. Run `build.bat` — only changed files recompile
3. The emulator launches automatically
4. Test the change with keyboard and mouse
5. Close the window, repeat from step 1

No flashing, no serial port, no radio needed.

---

## What is committed vs generated

**Committed to git** (present after `git clone`):

```
tools/emulator/
  CMakeLists.txt          build recipe
  build.bat               one-click build script
  main.cpp                entry point
  nano_gui_sdl.cpp        SDL2 display + input
  hardware_stubs.cpp      hardware no-ops
  sdl_input.h             shared input state
  include/Arduino.h       Arduino API shim
  include/EEPROM.h        file-backed EEPROM
  include/Wire.h          I2C stub
  include/SPI.h           SPI stub
  include/avr/pgmspace.h  PROGMEM shim
  .gitignore
```

**Generated locally** (not in git, rebuilt automatically):

```
tools/emulator/build/
  ubitx_emulator.exe      compiled by build.bat
  SDL2.dll                copied from MSYS2 by CMake post-build step
  SDL3.dll                copied from MSYS2 by CMake post-build step
  eeprom.bin              created by the emulator on first use
```

A fresh clone on a new machine only needs MSYS2 installed, then `build.bat` regenerates everything in `build/`.

---

## Known limitations

- **Touch requires a held click** — mouse clicks shorter than one frame (~16 ms) may not register. Hold the mouse button briefly rather than single-clicking.
- **Setup menu is not accessible** — `doSetup2()` is stubbed as a no-op. Hold the front button for 3 seconds: nothing happens. Frequency calibration and BFO setup must be done on hardware.
- **No RF output** — Si5351 calls are silent stubs. Frequencies displayed are correct; nothing is transmitted.
- **EEPROM persists between runs** — `build/eeprom.bin` stores frequencies and callsign. Delete it to reset to factory defaults.
