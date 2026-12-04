cmake_minimum_required(VERSION 3.16)
project(ubitx_emulator CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

# ---------------------------------------------------------------------------
# Firmware root (two levels up from this CMakeLists.txt)
# ---------------------------------------------------------------------------
set(FW "${CMAKE_SOURCE_DIR}/../..")

# The .ino file is plain C++ — tell CMake to compile it as such.
# LANGUAGE CXX selects the right compiler; COMPILE_FLAGS adds -x c++ so
# MinGW's g++ doesn't mistake the unknown extension for a linker input.
set_source_files_properties("${FW}/ubitx-v6-vu3ixc.ino" PROPERTIES
    LANGUAGE CXX
    COMPILE_FLAGS "-x c++"
)

# ---------------------------------------------------------------------------
# Executable
#
# Two source file formats are used:
#   bare name         e.g. main.cpp          — file lives in tools/emulator/
#   "${FW}/name.cpp"  e.g. "${FW}/ubitx_ui.cpp" — file lives in the firmware
#                                               root (two levels up from here)
#
# To add a new emulator-side file:   add its bare filename below.
# To add a new firmware UI file:     add "${FW}/your_new_file.cpp" below.
#
# If the new file has a .ino extension, also add a set_source_files_properties
# block (see the one above for ubitx-v6-vu3ixc.ino) so MinGW treats it as C++.
# ---------------------------------------------------------------------------
add_executable(ubitx_emulator
    main.cpp
    nano_gui_sdl.cpp
    hardware_stubs.cpp
    "${FW}/ubitx_ui.cpp"
    "${FW}/callsign.cpp"
    "${FW}/ubitx-v6-vu3ixc.ino"
)

# ---------------------------------------------------------------------------
# Include paths
# ---------------------------------------------------------------------------
target_include_directories(ubitx_emulator PRIVATE
    "${CMAKE_SOURCE_DIR}/include"   # shim Arduino.h, EEPROM.h, etc.
    "${CMAKE_SOURCE_DIR}"           # sdl_input.h
    "${FW}"                         # ubitx.h, nano_gui.h, locale_en.h, ...
    ${SDL2_INCLUDE_DIRS}
)

# ---------------------------------------------------------------------------
# Link SDL2
# ---------------------------------------------------------------------------
# SDL2_LIBRARIES includes SDL2main which expects main() to be renamed SDL_main().
# We supply our own entry point, so link only the core SDL2 library.
if(TARGET SDL2::SDL2)
    target_link_libraries(ubitx_emulator PRIVATE SDL2::SDL2)
else()
    # MinGW: mingw32 must precede SDL2 for correct entry-point resolution.
    target_link_libraries(ubitx_emulator PRIVATE mingw32 SDL2)
endif()

# ---------------------------------------------------------------------------
# Compiler flags
# ---------------------------------------------------------------------------
if(MSVC)
    target_compile_definitions(ubitx_emulator PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    # Force-include pgmspace shim so PROGMEM is defined before any firmware header.
    target_compile_options(ubitx_emulator PRIVATE
        -include "${CMAKE_SOURCE_DIR}/include/avr/pgmspace.h"
    )
    # Suppress warnings from firmware headers (const-cast in PROGMEM font arrays, etc.)
    target_compile_options(ubitx_emulator PRIVATE
        -Wno-write-strings
        -Wno-cast-qual
        -Wno-narrowing
        -Wno-unused-variable
        -Wno-unused-function
    )
endif()

if(WIN32 AND NOT MSVC)
    # GUI subsystem: suppresses the black console window behind the SDL window.
    # mingw32 (already linked) bridges WinMain → main() so our entry point works.
    target_link_options(ubitx_emulator PRIVATE -mwindows)
endif()

if(WIN32)
    # sdl2-compat (MSYS2) wraps SDL3, so both SDL2.dll and SDL3.dll must sit
    # next to the exe. Derive the bin path from SDL2_INCLUDE_DIRS.
    get_filename_component(_sdl2_inc_parent "${SDL2_INCLUDE_DIRS}" PATH)
    get_filename_component(_sdl2_prefix     "${_sdl2_inc_parent}"  PATH)
    foreach(_dll SDL2.dll SDL3.dll)
        if(EXISTS "${_sdl2_prefix}/bin/${_dll}")
            add_custom_command(TARGET ubitx_emulator POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_sdl2_prefix}/bin/${_dll}"
                    $<TARGET_FILE_DIR:ubitx_emulator>
            )
        endif()
    endforeach()
endif()
