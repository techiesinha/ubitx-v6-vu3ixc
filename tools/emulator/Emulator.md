# UI Emulator

Compiles the firmware's UI code on a Windows PC and renders the 320×240 display in an SDL2 window. No hardware required. Use it to see your UI changes immediately without flashing the radio.

**Platform: Windows only.** The build toolchain (MSYS2 + MinGW64) and the `build.bat` script are Windows-specific. The emulator code itself is portable C++/SDL2, but no build script or setup instructions are provided for Linux or macOS.

<details>
<summary>How it works</summary>

The emulator compiles the **real firmware files** (`ubitx_ui.cpp`, `callsign.cpp`, `ubitx-v6-vu3ixc.ino`) unchanged on your PC. Only the hardware layer is replaced:

| Replaced | With |
|---|---|
| `nano_gui.cpp` (ILI9341 SPI display driver) | `nano_gui_sdl.cpp` — writes pixels to an SDL2 window |
| `encoder.cpp` | Arrow keys on keyboard |
| `ubitx_si5351.cpp`, `keyer.cpp`, `morse.cpp` | Silent no-ops |
| Arduino `EEPROM` | `eeprom.bin` file next to the exe — frequencies and settings persist between runs |
| `digitalRead(FBUTTON)` | Space / Enter key held down |

The window is 640×480 pixels — an exact 2× scale of the radio's 320×240 display.

</details>

<details>
<summary>Architecture: abstraction layers</summary>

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

</details>

<details>
<summary>Prerequisites (one-time)</summary>

Install [MSYS2](https://www.msys2.org). After installation, open the **MSYS2 MinGW64** terminal — the one labelled **MinGW64**, not MSYS2 or UCRT64 — and run:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-make
```

This installs the C++ compiler, CMake, SDL2, and make. You only do this once per machine. **Internet is required only for this step.** All subsequent builds are fully offline — `build.bat` uses only the tools and libraries already on disk.

> **Note on SDL2 and SDL3:** MSYS2's SDL2 package is actually sdl2-compat — an SDL2-compatible API layer built on top of SDL3. This means the emulator needs both `SDL2.dll` and `SDL3.dll` at runtime. CMake's post-build step copies both from your local MSYS2 installation (`C:\msys64\mingw64\bin\`) — no internet required, no download happens at build time.

</details>

<details>
<summary>Build and run</summary>

Double-click `tools/emulator/build.bat` or run it from any terminal:

```
tools\emulator\build.bat
```

The script:
1. Configures the build with CMake (always runs; fast no-op when nothing changed)
2. Compiles only the files that changed since the last build
3. Copies the required SDL DLLs next to the exe
4. Launches the emulator

The first build takes about 10-15 seconds. Subsequent builds after a single-file change take 2-3 seconds.

</details>

<details>
<summary>Controls</summary>

| Input | Action |
|---|---|
| `↑` / `↓` arrow keys | Encoder turn (one tick per press) |
| `Page Up` / `Page Down` | Encoder fast-step (10 ticks) |
| `Space` or `Enter` (hold) | Front button held down |
| Left mouse click (hold) | Touch screen tap |

</details>

<details>
<summary>Workflow: testing a UI change</summary>

There is no hot deployment. Every change requires a rebuild and relaunch — the emulator is a compiled native executable, not a script. When you edit `ubitx_ui.cpp`, the binary is stale until recompiled.

The cycle is:

1. Edit the firmware UI file — `ubitx_ui.cpp`, `callsign.cpp`, or the `.ino`
2. **Close the emulator window** if it is already running
3. Run `build.bat` — only changed files recompile (2-3 seconds for a single file)
4. The emulator launches automatically
5. Test the change with keyboard and mouse
6. Repeat from step 1

Steps 3 and 4 are one action — `build.bat` compiles and launches in sequence. In practice the loop is: edit → close window → double-click `build.bat`.

> **Important:** Always close the emulator before rebuilding. The linker overwrites the exe — if it is still running, Windows locks the file and the build fails with "permission denied".

No flashing, no serial port, no radio needed.

</details>

<details>
<summary>Scope: what the emulator can and cannot test</summary>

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

</details>

<details>
<summary>Adding a new firmware file to the emulator</summary>

When you add a new `.cpp` file to the firmware and it contains UI code (draws to the display, reads the encoder, reads EEPROM), you need to register it in the emulator build.

**The rule — a file belongs in the emulator build if:**
- It calls display functions (`displayText`, `displayFillrect`, `displayRect`, etc.), AND
- It does **not** directly access hardware registers (`TCCR`, `OCR`, `PORTB`, etc.), AND
- It does **not** include driver headers like `ubitx_si5351.h`, `keyer.h`, or `morse.h` that have no emulator stub

If a file calls both UI functions and hardware registers, it cannot be included as-is. Split the hardware part into a separate file and include only the UI part.

**How to add it:**

Open `tools/emulator/CMakeLists.txt` and add one line inside the `add_executable` block. The format depends on where the file lives:

| File location | Format to use | Example |
|---|---|---|
| `tools/emulator/` (emulator-side) | bare filename | `new_stub.cpp` |
| Firmware root (repo root) | `"${FW}/filename"` | `"${FW}/ubitx_menu.cpp"` |

`${FW}` is defined at the top of CMakeLists.txt as the firmware root — two directory levels up from `tools/emulator/`. Do not use a relative path like `../../file.cpp`; always use `${FW}` so the path works regardless of where cmake is invoked from.

```cmake
add_executable(ubitx_emulator
    main.cpp
    nano_gui_sdl.cpp
    hardware_stubs.cpp
    "${FW}/ubitx_ui.cpp"
    "${FW}/callsign.cpp"
    "${FW}/ubitx-v6-vu3ixc.ino"
    "${FW}/your_new_file.cpp"    # firmware file — add here
)
```

If the new file has a `.ino` extension, also add a `set_source_files_properties` block immediately before `add_executable` (copy the existing one for `ubitx-v6-vu3ixc.ino` and change the filename) so MinGW treats it as C++ rather than a linker input.

Then run `build.bat`. CMake will pick up the change automatically — no other configuration needed.

**If the new file pulls in a header that does not exist on the PC** (e.g. an AVR-only header), add a stub header under `tools/emulator/include/` with the minimum declarations needed to make it compile. See `Wire.h` and `SPI.h` as examples — they declare the class interface but all methods are no-ops.

</details>

<details>
<summary>File map: what each file does</summary>

Every file under `tools/emulator/` has a specific role. This table explains each one and whether removing it would break the build.

| File | Role | Required? |
|------|------|-----------|
| `CMakeLists.txt` | Build recipe — lists source files, include paths, compiler flags, DLL copy steps | **Yes** — without it cmake has nothing to configure |
| `build.bat` | One-click script: runs cmake, runs make, launches the exe | No — you can run cmake + make manually; this is convenience only |
| `main.cpp` | Entry point — calls `setup()` once, then calls `loop()` forever | **Yes** — provides `main()`; without it the exe has no entry point |
| `nano_gui_sdl.cpp` | SDL2 display + input — implements every function declared in `nano_gui.h` using an SDL2 window instead of SPI hardware | **Yes** — without it all display calls are unresolved symbols |
| `hardware_stubs.cpp` | No-op implementations for Si5351, keyer, morse, encoder, CAT, Setup; also defines `Serial`, `EEPROM`, `Wire`, `SPI` singleton instances | **Yes** — without it all hardware function calls are unresolved symbols |
| `sdl_input.h` | Shared volatile state (`g_sdl_btn_down`, `g_enc_delta`) and declaration of `sdlPollEvents()` — the bridge between `nano_gui_sdl.cpp` (writes input state) and `hardware_stubs.cpp` (reads it) | **Yes** — removing it breaks both files that include it |
| `include/Arduino.h` | Arduino API shim — `millis()`, `delay()`, `pinMode()`, `digitalRead()`, `boolean`, `byte`, pin constants | **Yes** — every firmware file includes it; without it the firmware won't compile |
| `include/EEPROM.h` | File-backed EEPROM — reads/writes `build/eeprom.bin` instead of the ATmega chip | **Yes** — firmware reads/writes EEPROM at startup; without it settings are lost every run |
| `include/Wire.h` | I2C stub — declares `TwoWire` class with no-op methods | **Yes** — `ubitx.h` includes it; without it compilation fails |
| `include/SPI.h` | SPI stub — declares `SPIClass` with no-op methods | **Yes** — `ubitx.h` includes it; without it compilation fails |
| `include/avr/pgmspace.h` | PROGMEM shim — strips AVR-specific attributes so font arrays in `nano_gui.h` compile as plain C++ arrays on the PC | **Yes** — force-included before all TUs; without it PROGMEM is undefined and compilation fails |
| `.gitignore` | Excludes `build/` and `eeprom.bin` from git | No — only affects what git tracks |

</details>

<details>
<summary>What is committed vs generated</summary>

**Committed to git** (present after `git clone`):

```
tools/emulator/
  CMakeLists.txt
  build.bat
  main.cpp
  nano_gui_sdl.cpp
  hardware_stubs.cpp
  sdl_input.h
  include/Arduino.h
  include/EEPROM.h
  include/Wire.h
  include/SPI.h
  include/avr/pgmspace.h
  .gitignore
```

**Generated locally** (not in git, rebuilt automatically by `build.bat`):

```
tools/emulator/build/
  ubitx_emulator.exe      compiled binary
  SDL2.dll                copied from MSYS2 by CMake post-build step
  SDL3.dll                copied from MSYS2 by CMake post-build step
  eeprom.bin              created by the emulator on first run
```

A fresh clone on a new machine only needs MSYS2 installed, then `build.bat` regenerates everything in `build/`.

</details>

<details>
<summary>Troubleshooting</summary>

| Symptom | Cause | Fix |
|---------|-------|-----|
| `ERROR: MinGW64 not found at C:\msys64` | MSYS2 installed to a non-default path | Open `build.bat` in a text editor and change the `set MINGW=C:\msys64\mingw64\bin` line to match your actual install path |
| `CMake configure failed` | cmake not found, or source path corrupt | Make sure the MINGW path is correct; `build.bat` must be run from within the repo — do not move it |
| `Build failed` with `permission denied` on the exe | The emulator is still running from a previous build | Close the emulator window, then run `build.bat` again |
| Window opens then immediately crashes: `Failed loading SDL3 library` | `SDL3.dll` missing next to the exe | Run `build.bat` again — the CMake post-build step copies it automatically; if it still fails, verify `SDL2` was installed via pacman in the MinGW64 terminal |
| Antivirus quarantines or blocks `ubitx_emulator.exe` | Windows Defender (or other AV) flags MinGW-compiled executables as suspicious | Add `tools\emulator\build\` to your antivirus exclusion list. The exe is built from source you can inspect — it contains no malware |
| `pacman: command not found` or package errors | Wrong MSYS2 terminal used | Use the **MSYS2 MinGW64** terminal (labelled MinGW64), not the plain MSYS2 or UCRT64 terminal |
| Black console window appears behind the SDL window | Old build without `-mwindows` flag | Delete `tools\emulator\build\` and run `build.bat` again to force a full rebuild |
| Touch does not register | Mouse click too short | Hold the mouse button down briefly — clicks shorter than one frame (~16 ms) may not register |
| Settings or callsign reset on every run | `eeprom.bin` not found next to the exe | The file is created automatically on first run in `build\`; if it keeps resetting, check that the exe is launching from `build\` via `build.bat` |

</details>

<details>
<summary>Known limitations</summary>

- **Touch requires a held click** — mouse clicks shorter than one frame (~16 ms) may not register. Hold the mouse button briefly rather than single-clicking.
- **Setup menu is not accessible** — `doSetup2()` is stubbed as a no-op. Hold the front button for 3 seconds: nothing happens. Frequency calibration and BFO setup must be done on hardware.
- **No RF output** — Si5351 calls are silent stubs. Frequencies displayed are correct; nothing is transmitted.
- **EEPROM persists between runs** — `build/eeprom.bin` stores frequencies and callsign. Delete it to reset to factory defaults.
- **Frequency entry keypad freezes window for 300 ms per tap** — `enterFreq()` calls `delay(300)` after each keypad button press. This is a firmware-level `Sleep()` with no SDL event processing during it. The window is unresponsive for 300 ms on each tap; closing the window during that window may be delayed by one frame. This is in firmware code and cannot be changed in the emulator.
- **Frequency entry accepts unlimited digits** — `enterFreq()` does not cap input length. Pressing more than 29 digit buttons without pressing OK, BACK, or CANCEL overflows the internal buffer into adjacent globals. Not reachable in normal use (frequencies are 5 digits), but the keypad has no built-in guard.

</details>
