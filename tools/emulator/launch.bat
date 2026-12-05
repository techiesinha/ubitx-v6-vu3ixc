@echo off
:: Build the uBitx v6 UI emulator on Windows (requires MSYS2 + MinGW64).
:: Run once to configure; subsequent runs only recompile changed files.
::
:: Controls when running (also shown in the right-hand help panel):
::   Up / Down arrows    encoder fine step   (+1 / -1)
::   Right / Left arrows encoder coarse step (+10 / -10)
::   Enter (tap)         encoder button click
::   Enter (hold ~3s)    encoder button long press
::   Left mouse click    touch screen tap (display area only)

set MINGW=C:\msys64\mingw64\bin
if not exist "%MINGW%\g++.exe" (
    echo ERROR: MinGW64 not found at %MINGW%
    echo Install MSYS2 from https://www.msys2.org then run:
    echo   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-make
    pause
    exit /b 1
)

set PATH=%MINGW%;%PATH%
set BUILD=%~dp0build

echo Configuring...
"%MINGW%\cmake.exe" -S "%~dp0." -B "%BUILD%" -G "MinGW Makefiles" ^
    -DCMAKE_CXX_COMPILER="%MINGW%\g++.exe" ^
    -DCMAKE_MAKE_PROGRAM="%MINGW%\mingw32-make.exe"
if errorlevel 1 ( echo CMake configure failed. & pause & exit /b 1 )

echo Building...
"%MINGW%\mingw32-make.exe" -C "%BUILD%"
if errorlevel 1 ( echo Build failed. & pause & exit /b 1 )

echo.
echo Done. Running emulator...
start "" "%BUILD%\ubitx_emulator.exe"
