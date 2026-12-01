# ubitxv6
uBitx v6.3.1 Arduino sketch — VU3IXC fork

IMPORTANT: It will compile only if you place this in the Arduino's own sketch directory! This is because of the restricted places that the Arduino searches for its include files (the headers).

- Refactored to remove dependencies on any library except the standard Arduino libraries of SPI, I2C, EEPROM, etc.
- Works with ILI9341 display controller. The pins used by the TFT display are the same as that of the 16x2 LCD display of the previous versions.
- As the files are now split into .cpp files, the nano gui, morse reader, etc. can be reused in other projects as well.

This is released under GPL v3 license.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for branch naming, PR process, and commit message format.

---

## Optimizations

<details>
<summary>Show table</summary>

<small>

| # | PR | Description | Saving |
|---|-----|-------------|--------|
| 1 | [PR #33](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/33) | **Centralise UI strings in `locale_en.h`** — All user-visible string literals moved to `#define` macros (`BTN_*`, `KEY_*`, `MNU_*`, `STR_*`). Three variants of the save-instruction string unified to one. Trailing `...` removed from six setup-menu items. Cross-file `" KHz"` merge guaranteed. | 78 bytes flash · 78 bytes SRAM |
| 2 | [PR #35](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/35) | **Trim unused font glyphs** — The embedded font included 12 unused control-character glyphs (0x14–0x1F) and the DEL glyph (0x7F). None are printable or used anywhere in the firmware. | 480 bytes flash |
| 3 | [PR #37](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/37) | **Shrink oversized globals** — Seven globals narrowed to their minimum type (`cwMode`, `cwDelayTime`, `splitOn`, `cwAdcSTFrom/To/BothFrom`, `sideTone`). Two dead globals deleted (`dbgCount`, `skipTimeCount`). All EEPROM-backed type changes are safe on little-endian AVR. | 288 bytes flash · 6 bytes SRAM |

</small>

</details>

---

## Bugs Fixed

<details>
<summary>Show table</summary>

<small>

| # | PR | Description | Fix |
|---|-----|-------------|-----|
| 1 | [PR #3](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/3) | **VFO frequency box border erasure** — Switching to RIT, WPM, TON or entering a frequency via touch erased the bottom border of the active VFO frequency box. The VFO box height was 36 px, whose bottom fell exactly on the row those dialogs cleared. | Reduced VFO box height from 36 to 30 px, moving the bottom border above the cleared area. |
| 2 | [PR #4](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/4) | **Fast tune clips button borders** — Exiting Fast tune mode erased parts of the top borders of the USB, LSB and CW mode buttons on both VFO-A and VFO-B display areas. | Corrected the command-bar clear rectangle so it no longer overlaps the button row above it. |
| 3 | [PR #5](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/5) | **Setting dialogs overwrite RIT TX frequency** — With RIT enabled the WPM, TON and Fast tune command bars were drawn over the same display area as the TX frequency, corrupting it. | Command bars for these settings are now drawn in the half of the bar that does not overlap the TX frequency; a vertical divider separates the two regions. |
| 4 | [PR #6](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/6) | **CW Tone dialog shows blank value on open** — Opening the TON dialog showed no value in the command bar until the encoder was first turned, leaving the user with no feedback on the current setting. | Added `showCwTone()` and called it both on dialog open and on every encoder step. |
| 5 | [PR #8](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/8) | **Stray blue rectangle appears during button navigation** — Rotating the encoder after a short press drew a blue focus rectangle at a garbage screen position. Two root causes: `drawFocus()` was passed the raw encoder step counter instead of the button index, and `prevButton` was left uninitialized so the first erase call targeted a random position. | Fixed `drawFocus(select, …)` → `drawFocus(select/10, …)` and initialised `prevButton = 0` in `doCommands()`. |
| 6 | [PR #11](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/11) | **`setCwSpeed()` declared `int` with no return statement** — The function had return type `int` but no `return` statement, which is undefined behaviour in C++. No visible symptom on the radio as the return value was never used by the caller. | Changed return type from `int` to `void`. |
| 7 | [PR #12](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/12) | **`vfoReset()` uses assignment instead of comparison** — `if (vfoActive = VFO_A)` assigned `VFO_A` (16) to `vfoActive` on every call, making the condition always true and the `else` branch unreachable. The active VFO was also silently corrupted. | Changed `=` to `==`. |
| 8 | [PR #13](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/13) | **Display fill rectangles exceed screen bounds** — `drawCWStatus()` and `displayRIT()` both passed `w=320` to `displayFillrect`, writing to x=320 which is beyond the valid screen width of 0–319. `drawCWStatus()` also passed `h=39`, writing to y=240 beyond the valid screen height of 0–239. | Corrected `drawCWStatus()` to `(319, 38)` and `displayRIT()` to `(319, 30)`. |
| 9 | [PR #17](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/17) | **Morse table: K, F and Y transmit wrong code** — `K` stored G's code (`0xf6`), sending `--. ` instead of `-.-`. `F` stored L's code (`0xe4`), sending `.-..` instead of `..-. `. `Y` stored `0xe3` which decodes to `..--`, not a valid letter, instead of `-.--`. | Corrected to `K=0xf5`, `F=0xe2`, `Y=0xeb`. |
| 10 | [PR #18](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/18) | **`MAX_KEYS` set to 17 but `keypad[]` has 15 entries** — `enterFreq()` looped up to index 16, reading 2 entries beyond the `keypad[]` PROGMEM array. The extra reads returned flash code bytes, producing garbage button coordinates that were drawn and checked for touch hits. | Changed `#define MAX_KEYS 17` to `#define MAX_KEYS 15`. |

</small>

</details>

---

## New Features

<details>
<summary>Show table</summary>

<small>

| # | PR | Feature | Description |
|---|-----|---------|-------------|
| 1 | [PR #7](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/7) | **Operator callsign entry and persistent status bar display** | Adds a 6-character operator callsign entered via a new "Callsign..." item in the Setup menu, stored in EEPROM (addresses 360–365), and displayed right-aligned in the bottom status bar. The encoder cycles through space, A–Z and 0–9 for each character; a short press advances to the next position (saving on the last); a long press (≥ 500 ms) cancels without saving. If no callsign is set (all spaces), the firmware version is shown instead. The callsign is redrawn as part of the existing status bar refresh — no additional screen updates introduced. Also resolves the pre-existing issue where the firmware version text was permanently erased by any `drawStatusbar()` call. |
| 2 | [PR #XX](https://github.com/techiesinha/ubitx-v6-vu3ixc/pull/XX) | **PIN-based radio lock** | Adds a 4-digit PIN lock that prevents transmission. A new "Lock PIN..." item in the Setup menu (Setup → Lock PIN...) sets the PIN; the user enters it twice for confirmation. Once a PIN is set, the callsign label in the status bar gains a visible border and becomes a touch target — tapping it immediately locks the radio and shows the lock screen. The lock state is stored in EEPROM (address 370) and survives power cycles: on boot, if the radio is locked, the lock screen is shown before any normal operation. Unlocking requires entering the correct 4 digits on the touch keypad. A wrong PIN shows "WRONG PIN" briefly then resets for another attempt. The PIN itself cannot be reset from the radio — a forgotten PIN requires reflashing. Implemented in new files `lock.h` / `lock.cpp` with minimal hooks into existing code (≈ 25 lines changed across 5 existing files). |

</small>

</details>
