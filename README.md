# uBitxV6 (Firmware)
Arduino firmware for the uBitx v6 HF transceiver, VU3IXC fork

![Build](https://img.shields.io/github/actions/workflow/status/techiesinha/ubitx-v6-vu3ixc/build.yml?label=build)
![Flash](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/techiesinha/ubitx-v6-vu3ixc/badges/flash.json)
![RAM](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/techiesinha/ubitx-v6-vu3ixc/badges/ram.json)
![Firmware](https://img.shields.io/github/v/tag/techiesinha/ubitx-v6-vu3ixc?label=firmware&color=blue)
![License](https://img.shields.io/github/license/techiesinha/ubitx-v6-vu3ixc)
![Last Commit](https://img.shields.io/github/last-commit/techiesinha/ubitx-v6-vu3ixc)
![Radio](https://img.shields.io/badge/radio-uBitx%20v6-red)
![Platform](https://img.shields.io/badge/platform-Arduino%20Nano-teal)
![MCU](https://img.shields.io/badge/MCU-ATmega328P-green)

A maintained fork of the original uBitx v6 firmware, actively developed to make the
radio more reliable and useful for everyday operation.
Contributions are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

To test UI changes on a PC without hardware, we created a [UI Emulator](tools/emulator/Emulator.md).

**What this fork adds:**
- Operator callsign displayed permanently in the status bar
- Active bug fixes for issues found in the original firmware
- Leaner firmware for more stable radio operation
- Every change documented with cause, fix, and PR reference

---

<details>
<summary>About the original firmware</summary>

IMPORTANT: It will compile only if you place this in the Arduino's own sketch directory! This is because of the restricted places that the Arduino searches for its include files (the headers).

- Refactored to remove dependencies on any library except the standard Arduino libraries of SPI, I2C, EEPROM, etc.
- Works with ILI9341 display controller. The pins used by the TFT display are the same as that of the 16x2 LCD display of the previous versions.
- As the files are now split into .cpp files, the nano gui, morse reader, etc. can be reused in other projects as well.

This is released under GPL v3 license.

</details>

---

<details>
<summary>Flashing the Firmware</summary>

### What you need

```
- Arduino IDE    arduino.cc/en/software
- USB cable (USB-A to USB-B mini) to connect to the Raduino
- Firmware source for the version you want (see Tags on this repo)
```

### Steps

```
1. Download the source
   Go to this repo on GitHub → Tags → pick your version → click zip to download

2. Place the sketch in the Arduino sketch directory
   Unzip the download and move the folder into your Arduino sketch directory
   (e.g. Documents/Arduino/)
   REQUIRED: Arduino cannot find the header files if opened from anywhere else

3. Select the board in Arduino IDE
   Tools → Board → Arduino Nano
   Tools → Processor → ATmega328P (Old Bootloader)
   Must be Old Bootloader. The Nano clone on the Raduino uses it.
   Selecting the wrong one causes an upload sync error.

4. Select the port
   Connect the radio via USB
   Tools → Port → select the COM port that appears

5. Upload
   Click Upload (Ctrl+U)
   Arduino IDE will compile and flash in one step
```

### Common failures

| Symptom | Cause | Fix |
|---------|-------|-----|
| `fatal error: ubitx.h: No such file` | Sketch not in Arduino sketch directory | Move the folder to `Documents/Arduino/` |
| `avrdude: stk500_recv(): programmer is not responding` | Wrong bootloader selected | Switch to ATmega328P **(Old Bootloader)** |
| `avrdude: ser_open(): can't open device` | Wrong COM port or driver missing | Check Device Manager, install CH340 driver if needed |

</details>

---

<details>
<summary>Firmware Optimizations</summary>

<small>

| # | PR | Version | Description | Saving |
|---|-----|---------|-------------|--------|
| 1 | [PR #33](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/33) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **Centralise UI strings in `locale_en.h`**: All user-visible string literals moved to `#define` macros (`BTN_*`, `KEY_*`, `MNU_*`, `STR_*`). Three variants of the save-instruction string unified to one. Trailing `...` removed from six setup-menu items. Cross-file `" KHz"` merge guaranteed. | 78 bytes flash · 78 bytes SRAM |
| 2 | [PR #35](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/35) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **Trim unused font glyphs**: The embedded font included 12 unused control-character glyphs (0x14–0x1F) and the DEL glyph (0x7F). None are printable or used anywhere in the firmware. | 480 bytes flash |
| 3 | [PR #37](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/37) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **Shrink oversized globals**: Seven globals narrowed to their minimum type (`cwMode`, `cwDelayTime`, `splitOn`, `cwAdcSTFrom/To/BothFrom`, `sideTone`). Two dead globals deleted (`dbgCount`, `skipTimeCount`). All EEPROM-backed type changes are safe on little-endian AVR. | 288 bytes flash · 6 bytes SRAM |
| 4 | [PR #44](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/44) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **Replace `doCommand()` strcmp chain with switch(i)**: `doCommand()` previously identified buttons by calling `strcmp` against each label string in a 17-arm if-else chain, O(N) per touch event. Replaced with `switch(i)` on the button's positional index in `btn_set[]`, which the compiler lowers to a jump table — O(1). `BI_*` index constants defined above `btn_set[]` with a warning comment that documents the coupling. `checkTouch()` now breaks after the first hit instead of scanning the remaining entries. Two dead branches (`"A=B"` and `"13"`) that had no matching entry in `btn_set[]` and were therefore unreachable are removed. | 1030 bytes flash |

</small>

</details>

---

<details>
<summary>Bugs Fixed</summary>

<small>

| # | PR | Version | Description | Fix |
|---|-----|---------|-------------|-----|
| 1 | [PR #3](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/3) | [v6.2](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2) | **VFO frequency box border erasure**: Switching to RIT, WPM, TON or entering a frequency via touch erased the bottom border of the active VFO frequency box. The VFO box height was 36 px, whose bottom fell exactly on the row those dialogs cleared. | Reduced VFO box height from 36 to 30 px, moving the bottom border above the cleared area. |
| 2 | [PR #4](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/4) | [v6.2](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2) | **Fast tune clips button borders**: Exiting Fast tune mode erased parts of the top borders of the USB, LSB and CW mode buttons on both VFO-A and VFO-B display areas. | Corrected the command-bar clear rectangle so it no longer overlaps the button row above it. |
| 3 | [PR #5](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/5) | [v6.2](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2) | **Setting dialogs overwrite RIT TX frequency**: With RIT enabled the WPM, TON and Fast tune command bars were drawn over the same display area as the TX frequency, corrupting it. | Command bars for these settings are now drawn in the half of the bar that does not overlap the TX frequency; a vertical divider separates the two regions. |
| 4 | [PR #6](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/6) | [v6.2](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2) | **CW Tone dialog shows blank value on open**: Opening the TON dialog showed no value in the command bar until the encoder was first turned, leaving the user with no feedback on the current setting. | Added `showCwTone()` and called it both on dialog open and on every encoder step. |
| 5 | [PR #8](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/8) | [v6.2](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2) | **Stray blue rectangle appears during button navigation**: Rotating the encoder after a short press drew a blue focus rectangle at a garbage screen position. Two root causes: `drawFocus()` was passed the raw encoder step counter instead of the button index, and `prevButton` was left uninitialized so the first erase call targeted a random position. | Fixed `drawFocus(select, …)` → `drawFocus(select/10, …)` and initialised `prevButton = 0` in `doCommands()`. |
| 6 | [PR #11](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/11) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **`setCwSpeed()` declared `int` with no return statement**: The function had return type `int` but no `return` statement, which is undefined behaviour in C++. No visible symptom on the radio as the return value was never used by the caller. | Changed return type from `int` to `void`. |
| 7 | [PR #12](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/12) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **`vfoReset()` uses assignment instead of comparison**: `if (vfoActive = VFO_A)` assigned `VFO_A` (16) to `vfoActive` on every call, making the condition always true and the `else` branch unreachable. The active VFO was also silently corrupted. | Changed `=` to `==`. |
| 8 | [PR #13](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/13) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **Display fill rectangles exceed screen bounds**: `drawCWStatus()` and `displayRIT()` both passed `w=320` to `displayFillrect`, writing to x=320 which is beyond the valid screen width of 0–319. `drawCWStatus()` also passed `h=39`, writing to y=240 beyond the valid screen height of 0–239. | Corrected `drawCWStatus()` to `(319, 38)` and `displayRIT()` to `(319, 30)`. |
| 9 | [PR #17](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/17) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **Morse table: K, F and Y transmit wrong code**: `K` stored G's code (`0xf6`), sending `--. ` instead of `-.-`. `F` stored L's code (`0xe4`), sending `.-..` instead of `..-. `. `Y` stored `0xe3` which decodes to `..--`, not a valid letter, instead of `-.--`. | Corrected to `K=0xf5`, `F=0xe2`, `Y=0xeb`. |
| 10 | [PR #18](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/18) | [v6.2.1](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2.1) | **`MAX_KEYS` set to 17 but `keypad[]` has 15 entries**: `enterFreq()` looped up to index 16, reading 2 entries beyond the `keypad[]` PROGMEM array. The extra reads returned flash code bytes, producing garbage button coordinates that were drawn and checked for touch hits. | Changed `#define MAX_KEYS 17` to `#define MAX_KEYS 15`. |

</small>

</details>

---

<details>
<summary>Features</summary>

<small>

| # | PR | Version | Feature | Description |
|---|-----|---------|---------|-------------|
| 1 | [PR #7](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/7) | [v6.2](https://github.com/techiesinha/ubitx-v6-vu3ixc/releases/tag/v6.2) | **Operator callsign entry and persistent status bar display** | Adds a 6-character operator callsign entered via a new "Callsign..." item in the Setup menu, stored in EEPROM (addresses 360–365), and displayed right-aligned in the bottom status bar. The encoder cycles through space, A–Z and 0–9 for each character; a short press advances to the next position (saving on the last); a long press (≥ 500 ms) cancels without saving. If no callsign is set (all spaces), the firmware version is shown instead. The callsign is redrawn as part of the existing status bar refresh; no additional screen updates introduced. Also resolves the pre-existing issue where the firmware version text was permanently erased by any `drawStatusbar()` call. |

</small>

</details>

---

<details>
<summary>UI Emulator</summary>

<small>

Compiles the firmware's UI code on a Windows PC and renders the 320×240 display in an SDL2 window. No hardware required — see UI changes immediately without flashing the radio. Full documentation: [UI Emulator](tools/emulator/Emulator.md).

**Platform:** Windows only (MSYS2 MinGW64 + SDL2). One-time tool install, then double-click `tools\emulator\build.bat` to build and launch.

**What it covers:**

```
- Everything drawn on the 320×240 display — VFO frequency, mode buttons, status bar, menus, dialogs, callsign
- Touch input — button taps, frequency entry keypad
- Encoder turns and button presses
- EEPROM-backed settings — frequencies, callsign, any value read/written via EEPROM.get / EEPROM.put
- Menu navigation and all UI state machines in ubitx_ui.cpp
```

**What it does not cover:**

```
- RF — Si5351 calls are silent stubs; frequencies shown are correct but nothing is transmitted
- CW keying and morse tone — keyer.cpp and morse.cpp are no-ops
- CAT/serial control — checkCAT() is a no-op; no serial port is opened
- Setup menu (doSetup2()) — stubbed as a no-op; calibration must be done on hardware
- Any behavior that depends on real hardware timing (AGC, PTT, Band switching)
```

</small>

</details>
