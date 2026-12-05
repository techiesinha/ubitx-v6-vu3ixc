# UI Emulator

Compiles the firmware's UI code on a Windows PC and renders the 320×240 display in an SDL2 window. No hardware required. Use it to see your UI changes immediately without flashing the radio.

**Platform: Windows only.** The build toolchain (MSYS2 + MinGW64) and the `launch.bat` script are Windows specific. The emulator code itself is portable C++/SDL2, but no build script or setup instructions are provided for Linux or macOS.

<details>
<summary>How it works</summary>

```
The emulator compiles the real firmware files (ubitx_ui.cpp, callsign.cpp,
ubitx-v6-vu3ixc.ino) unchanged on your PC. Only the hardware layer is replaced:

Replaced                                      With
--------------------------------------------  -----------------------------------------------
nano_gui.cpp (ILI9341 SPI display driver)     nano_gui_sdl.cpp — writes pixels to an SDL2 window
encoder.cpp                                   Arrow keys on keyboard
ubitx_si5351.cpp, keyer.cpp, morse.cpp        Silent stubs
Arduino EEPROM                                eeprom.bin next to the exe — settings persist between runs
digitalRead(FBUTTON)                          Enter key (tap = click, hold ~3 s = long press)

The window is 960x480 pixels: a 2x scaled 320x240 firmware display on the left,
plus a 160x240 help panel on the right showing keyboard controls.
```

</details>

<details>
<summary>Architecture: abstraction layers</summary>

```
The emulator is built on three explicit contracts.
Each layer only knows about the one immediately below it.

main.cpp
  |  knows only: setup() and loop() exist
  v
ubitx-v6-vu3ixc.ino  (+ ubitx_ui.cpp, callsign.cpp, ...)
  |  knows only: the drawing functions declared in nano_gui.h exist
  v
nano_gui.h
  |  the seam — declares displayText, displayFillrect, displayChar, etc.
  v
nano_gui_sdl.cpp
     implements those functions using SDL2 instead of SPI hardware


main.cpp is the emulator's only entry point.
It declares two symbols and calls them:

    extern void setup();
    extern void loop();

    int main() {
        setup();
        while (true) { loop(); }
    }

That is the entire contract between the emulator and the firmware.
What runs inside setup() and loop() is completely opaque to main.cpp.


nano_gui.h is the display seam.
The firmware UI code calls the functions declared there. On hardware,
nano_gui.cpp implements them by sending SPI commands to the ILI9341 chip.
In the emulator, nano_gui_sdl.cpp implements them by writing pixels into
an SDL2 window. The UI code has no idea which implementation it got.


What this means for future changes:

- Replace the entire UI engine inside the .ino with something else — the
  emulator picks it up with zero changes, because main.cpp still just calls
  setup() and loop().

- Change which files ubitx-v6-vu3ixc.ino delegates to — no emulator change
  needed as long as those files draw through nano_gui.h.

- Add a new drawing primitive to nano_gui.h — nano_gui_sdl.cpp must
  implement it or the build breaks.

- Change the signature of an existing drawing primitive in nano_gui.h —
  both nano_gui.cpp (hardware) and nano_gui_sdl.cpp (emulator) must be
  updated.

The emulator is not isolated from the UI code — it compiles and links the
UI code directly. The abstraction is that neither side knows the other's
internals. main.cpp does not know what UI is running. The UI code does not
know whether it is running on hardware or in SDL.
```

</details>

<details>
<summary>Prerequisites (one time)</summary>

```
Install MSYS2 from https://www.msys2.org. After installation, open the
MSYS2 MinGW64 terminal — the one labelled MinGW64, not MSYS2 or UCRT64 —
and run:

    pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-make

This installs the C++ compiler, CMake, SDL2, and make. You only do this
once per machine. Internet is required only for this step. All subsequent
builds are fully offline — launch.bat uses only the tools and libraries
already on disk.

Note on SDL2 and SDL3:
MSYS2's SDL2 package is actually sdl2-compat — an SDL2 compatible API layer
built on top of SDL3. This means the emulator needs both SDL2.dll and
SDL3.dll at runtime. CMake's post build step copies both from your local
MSYS2 installation (C:\msys64\mingw64\bin\) — no internet required, no
download happens at build time.
```

</details>

<details>
<summary>Build and run</summary>

```
Double-click tools/emulator/launch.bat or run it from any terminal:

    tools\emulator\launch.bat

The script:
1. Configures the build with CMake (always runs; fast when nothing changed)
2. Compiles only the files that changed since the last build
3. Copies the required SDL DLLs next to the exe
4. Launches the emulator

The first build takes about 10 to 15 seconds.
Subsequent builds after a single file change take 2 to 3 seconds.
```

</details>

<details>
<summary>Controls</summary>

```
Key / Mouse                 Action
--------------------------  --------------------------------------------------
Up / Down arrow             Encoder turn  (+1 / -1 tick per press)
Left / Right arrow          Encoder fast-step  (+10 / -10 ticks per press)
Enter  (tap)                Encoder button click
Enter  (hold ~3 s)          Encoder button long press (opens setup menu)
Left mouse click            Touch screen tap  (firmware display area only)
```

The right hand help panel inside the window shows the same reference at a glance.

</details>

<details>
<summary>Workflow: testing a UI change</summary>

```
There is no hot deployment. Every change requires a rebuild and relaunch —
the emulator is a compiled native executable, not a script. When you edit
ubitx_ui.cpp, the binary is stale until recompiled.

The cycle is:

1. Edit the firmware UI file — ubitx_ui.cpp, callsign.cpp, or the .ino
2. Close the emulator window if it is already running
3. Run launch.bat — only changed files recompile (2 to 3 seconds for a single file)
4. The emulator launches automatically
5. Test the change with keyboard and mouse
6. Repeat from step 1

Steps 3 and 4 are one action — launch.bat compiles and launches in sequence.
In practice the loop is: edit → close window → double-click launch.bat.

IMPORTANT: Always close the emulator before rebuilding. The linker overwrites
the exe — if it is still running, Windows locks the file and the build fails
with "permission denied".

No flashing, no serial port, no radio needed.
```

</details>

<details>
<summary>Scope: what the emulator can and cannot test</summary>

```
What it covers:

- Everything drawn on the 320x240 display — VFO frequency, mode buttons,
  status bar, menus, dialogs, callsign
- Touch input — button taps, frequency entry keypad
- Encoder turns and button presses
- EEPROM backed settings — frequencies, callsign, any value read/written
  via EEPROM.get / EEPROM.put
- Menu navigation and all UI state machines in ubitx_ui.cpp


What it does not cover:

- RF — Si5351 calls are silent; frequencies shown are correct but nothing
  is transmitted
- CW keying and morse tone — keyer.cpp and morse.cpp are stubs
- CAT/serial control — checkCAT() is a stub; no serial port is opened
- Frequency calibration and BFO setup — these write to Si5351 which is a
  stub in the emulator; must be done on hardware
- Any behavior that depends on real hardware timing (AGC, PTT, band switching)


The emulator is a UI correctness tool, not a full radio simulator. If a
change is purely about what appears on screen and how the user interacts
with it, the emulator is sufficient. If it touches RF, timing, or hardware
registers, test on the radio.
```

</details>

<details>
<summary>Adding a new firmware file to the emulator</summary>

```
When you add a new .cpp file to the firmware and it contains UI code
(draws to the display, reads the encoder, reads EEPROM), register it in
the emulator build.

A file belongs in the emulator build if:
- It calls display functions (displayText, displayFillrect, displayRect, etc.)
- It does NOT directly access hardware registers (TCCR, OCR, PORTB, etc.)
- It does NOT include driver headers like ubitx_si5351.h, keyer.h, or
  morse.h that have no emulator stub

If a file calls both UI functions and hardware registers, it cannot be
included as-is. Split the hardware part into a separate file and include
only the UI part.


How to add it:

Open tools/emulator/sources.json and append the filename to the
firmware_sources array:

    {
      "firmware_root": "../../",
      "firmware_sources": [
        "ubitx_ui.cpp",
        "callsign.cpp",
        "setup.cpp",
        "ubitx-v6-vu3ixc.ino",
        "your_new_file.cpp"
      ]
    }

Use only the bare filename — no path prefix. CMakeLists.txt automatically
prepends firmware_root. .ino files are detected automatically and compiled
as C++. No changes to CMakeLists.txt are needed.

Then run launch.bat. CMake will pick up the change automatically.

If the new file pulls in a header that does not exist on the PC (e.g. an
AVR-only header), add a stub header under tools/emulator/include/ with the
minimum declarations needed to make it compile. See Wire.h and SPI.h as
examples — they declare the class interface but all methods are stubs.


Configuring the firmware root:

By default firmware_root is "../../" — two directories up from
tools/emulator/, which is the repo root when the emulator lives inside the
standard tools/emulator/ folder.

To point the emulator at a different firmware directory, set firmware_root
in sources.json. The path may be absolute or relative to tools/emulator/.

Absolute path:

    {
      "firmware_root": "C:/projects/ubitx-experimental/",
      "firmware_sources": [ ... ]
    }

Relative path (sibling directory two levels up from tools/emulator/):

    {
      "firmware_root": "../../../ubitx-experimental/",
      "firmware_sources": [ ... ]
    }

If the directory does not exist, CMake stops at configure time with a clear
error message pointing back to sources.json.

This makes it possible to keep one copy of tools/emulator/ and test
multiple firmware versions side by side — each version gets its own
sources.json pointing at its own root.
```

</details>

<details>
<summary>File map: what each file does</summary>

```
File                         Role                                                           Required?
---------------------------  -------------------------------------------------------------  ---------
CMakeLists.txt               Build recipe — lists source files, include paths, compiler    Yes
                             flags, DLL copy steps
sources.json                 Firmware file list and optional firmware_root path — read      Yes
                             by CMakeLists.txt at configure time
launch.bat                   One click script: runs cmake, runs make, launches the exe     No
main.cpp                     Entry point — calls setup() once, then calls loop() forever   Yes
nano_gui_sdl.cpp             SDL2 display + input — implements every function declared in  Yes
                             nano_gui.h using an SDL2 window instead of SPI hardware
hardware_stubs.cpp           Stub implementations for Si5351, keyer, morse, encoder, CAT;  Yes
                             also defines Serial, EEPROM, Wire, SPI singleton instances
sdl_input.h                  Shared volatile state (gBtnDown, gEncDelta) and declaration   Yes
                             of sdlPollEvents() — the bridge between nano_gui_sdl.cpp
                             (writes input state) and hardware_stubs.cpp (reads it)
include/Arduino.h            Arduino API shim — millis(), delay(), pinMode(),              Yes
                             digitalRead(), boolean, byte, pin constants
include/EEPROM.h             File backed EEPROM — reads/writes build/eeprom.bin instead    Yes
                             of the ATmega chip
include/Wire.h               I2C stub — declares TwoWire class with stub methods           Yes
include/SPI.h                SPI stub — declares SPIClass with stub methods                Yes
include/avr/pgmspace.h       PROGMEM shim — strips AVR-specific attributes so font         Yes
                             arrays in nano_gui.h compile as plain C++ arrays on the PC
.gitignore                   Excludes build/ and eeprom.bin from git                       No
```

</details>

<details>
<summary>What is committed vs generated</summary>

```
Committed to git (present after git clone):

    tools/emulator/
      CMakeLists.txt
      sources.json
      launch.bat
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


Generated locally (not in git, rebuilt automatically by launch.bat):

    tools/emulator/build/
      ubitx_emulator.exe      compiled binary
      SDL2.dll                copied from MSYS2 by CMake post build step
      SDL3.dll                copied from MSYS2 by CMake post build step
      eeprom.bin              created by the emulator on first run


A fresh clone on a new machine only needs MSYS2 installed, then launch.bat
regenerates everything in build/.
```

</details>

<details>
<summary>Troubleshooting</summary>

```
Symptom                                        Cause                               Fix
---------------------------------------------  ----------------------------------  -----------------------------------------------
ERROR: MinGW64 not found at C:\msys64          MSYS2 installed to a               Open launch.bat in a text editor and change
                                               non default path                    the MINGW= line to match your actual install path

CMake configure failed                         cmake not found, or source          Make sure the MINGW path is correct; launch.bat
                                               path corrupt                        must be run from within the repo — do not move it

Build failed: "permission denied" on the exe  Emulator still running              Close the emulator window, then run launch.bat again

Window opens then immediately crashes:         SDL3.dll missing next               Run launch.bat again — the CMake post build step
  Failed loading SDL3 library                  to the exe                          copies it; if it still fails, verify SDL2 was
                                                                                   installed via pacman in the MinGW64 terminal

Antivirus quarantines ubitx_emulator.exe       Windows Defender flags              Add tools\emulator\build\ to your antivirus
                                               MinGW compiled exes                 exclusion list; the exe is built from source
                                                                                   you can inspect

pacman: command not found or package errors    Wrong MSYS2 terminal used           Use the MSYS2 MinGW64 terminal (labelled MinGW64),
                                                                                   not the plain MSYS2 or UCRT64 terminal

Black console window appears behind SDL window Old build without -mwindows         Delete tools\emulator\build\ and run launch.bat
                                               flag                                again to force a full rebuild

Touch does not register                        Mouse click too short               Hold the mouse button down briefly — clicks shorter
                                                                                   than one frame (~16 ms) may not register

Settings or callsign reset on every run        eeprom.bin not found next           The file is created on first run in build\; if it
                                               to the exe                          keeps resetting, check that the exe is launching
                                                                                   from build\ via launch.bat
```

</details>

<details>
<summary>Known limitations</summary>

```
- Touch requires a held click — mouse clicks shorter than one frame (~16 ms)
  may not register. Hold the mouse button briefly rather than single clicking.

- No RF output — Si5351 calls are silent stubs. Frequencies displayed are
  correct; nothing is transmitted.

- Frequency calibration and BFO setup write to Si5351 which is a stub in
  the emulator. These must be done on hardware.

- EEPROM persists between runs — build/eeprom.bin stores frequencies and
  callsign. Delete it to reset to factory defaults.

- Frequency entry accepts unlimited digits — enterFreq() does not cap input
  length. Pressing more than 29 digit buttons without pressing OK, BACK, or
  CANCEL overflows the internal buffer into adjacent globals. Not reachable
  in normal use (frequencies are 5 digits).
```

</details>
