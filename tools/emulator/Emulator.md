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

## Architecture: abstraction layers

The emulator is built on three explicit contracts. Each layer only knows about the one immediately below it.

```
main.cpp
  │  knows only: setup() and loop() exist
  ↓
ubitx-v6-vu3ixc.ino  (+ ubitx_ui.cpp, callsign.cpp, ...)
  │  knows only: the drawing functions declared in nano_gui.h exist
  ↓
nano_gui.h
  │  the seam — declares displayText, displayFillrect, displayChar, etc.
  ↓
nano_gui_sdl.cpp
     implements those functions using SDL2 instead of SPI hardware
```

**`main.cpp` is the emulator's only entry point.**
It declares two symbols and calls them:

```cpp
extern void setup();
extern void loop();

int main() {
    setup();
    while (true) { loop(); }
}
```

That is the entire contract between the emulator and the firmware. What runs inside `setup()` and `loop()` is completely opaque to `main.cpp`.

**`nano_gui.h` is the display seam.**
The firmware UI code calls the functions declared there. On hardware, `nano_gui.cpp` implements them by sending SPI commands to the ILI9341 chip. In the emulator, `nano_gui_sdl.cpp` implements them by writing pixels into an SDL2 window. The UI code has no idea which implementation it got.

**What this means for future changes:**

- Replace the entire UI engine inside the `.ino` with something else — the emulator picks it up with zero changes, because `main.cpp` still just calls `setup()` and `loop()`.
- Change which files `ubitx-v6-vu3ixc.ino` delegates to — no emulator change needed as long as those files draw through `nano_gui.h`.
- Add a new drawing primitive to `nano_gui.h` — `nano_gui_sdl.cpp` must implement it or the build breaks.
- Change the signature of an existing drawing primitive in `nano_gui.h` — both `nano_gui.cpp` (hardware) and `nano_gui_sdl.cpp` (emulator) must be updated.

The emulator is not isolated from the UI code — it compiles and links the UI code directly. The abstraction is that neither side knows the other's internals. `main.cpp` does not know what UI is running. The UI code does not know whether it is running on hardware or in SDL.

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

## Scope: what the emulator can and cannot test

**What it covers:**
- Everything drawn on the 320×240 display — VFO frequency, mode buttons, status bar, menus, dialogs, callsign
- Touch input — button taps, frequency entry keypad
- Encoder turns and button presses
- EEPROM-backed settings — frequencies, callsign, any value read/written via `EEPROM.get` / `EEPROM.put`
- Menu navigation and all UI state machines in `ubitx_ui.cpp`

**What it does not cover:**
- RF — Si5351 calls are silent; frequencies shown are correct but nothing is transmitted
- CW keying and morse tone — `keyer.cpp` and `morse.cpp` are no-ops
- CAT/serial control — `checkCAT()` is a no-op; no serial port is opened
- Setup menu (`doSetup2()`) — stubbed as a no-op; calibration must be done on hardware
- Any behavior that depends on real hardware timing (AGC, PTT, Band switching)

The emulator is a **UI correctness tool**, not a full radio simulator. If a change is purely about what appears on screen and how the user interacts with it, the emulator is sufficient. If it touches RF, timing, or hardware registers, test on the radio.

---

## Adding a new firmware file to the emulator

When you add a new `.cpp` file to the firmware and it contains UI code (draws to the display, reads the encoder, reads EEPROM), you need to register it in the emulator build.

**The rule — a file belongs in the emulator build if:**
- It calls display functions (`displayText`, `displayFillrect`, `displayRect`, etc.), AND
- It does **not** directly access hardware registers (`TCCR`, `OCR`, `PORTB`, etc.), AND
- It does **not** include driver headers like `ubitx_si5351.h`, `keyer.h`, or `morse.h` that have no emulator stub

If a file calls both UI functions and hardware registers, it cannot be included as-is. Split the hardware part into a separate file and include only the UI part.

**How to add it:**

Open `tools/emulator/CMakeLists.txt` and add one line inside the `add_executable` block:

```cmake
add_executable(ubitx_emulator
    main.cpp
    nano_gui_sdl.cpp
    hardware_stubs.cpp
    "${FW}/ubitx_ui.cpp"
    "${FW}/callsign.cpp"
    "${FW}/ubitx-v6-vu3ixc.ino"
    "${FW}/your_new_file.cpp"    ← add here
)
```

Then run `build.bat`. CMake will pick up the change automatically — no other configuration needed.

**If the new file pulls in a header that does not exist on the PC** (e.g. an AVR-only header), add a stub header under `tools/emulator/include/` with the minimum declarations needed to make it compile. See `Wire.h` and `SPI.h` as examples — they declare the class interface but all methods are no-ops.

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
