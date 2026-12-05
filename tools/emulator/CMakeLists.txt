cmake_minimum_required(VERSION 3.19)  # 3.19+ required for string(JSON ...) parsing
project(ubitx_emulator CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

# ---------------------------------------------------------------------------
# Firmware root — read from sources.json; falls back to "../../" if the key
# is absent.  Resolved relative to this CMakeLists.txt so a custom path may
# be absolute or relative.  A clear FATAL_ERROR is raised if the directory
# does not exist.
# ---------------------------------------------------------------------------
set(_cfg "${CMAKE_SOURCE_DIR}/sources.json")
if(NOT EXISTS "${_cfg}")
    message(FATAL_ERROR "Source config not found: ${_cfg}")
endif()
file(READ "${_cfg}" _json)

string(JSON _fwRootRaw ERROR_VARIABLE _fwRootErr GET "${_json}" firmware_root)
if(_fwRootErr OR NOT _fwRootRaw)
    set(_fwRootRaw "../../")
endif()

if(IS_ABSOLUTE "${_fwRootRaw}")
    set(FW "${_fwRootRaw}")
else()
    get_filename_component(FW "${CMAKE_SOURCE_DIR}/${_fwRootRaw}" ABSOLUTE)
endif()

if(NOT EXISTS "${FW}")
    message(FATAL_ERROR
        "Firmware root not found: ${FW}\n"
        "Edit 'firmware_root' in tools/emulator/sources.json to point at your firmware directory.")
endif()

# ---------------------------------------------------------------------------
# Emulator-local sources — files that live in tools/emulator/.
# These are infrastructure files that never change when adding firmware UI.
# ---------------------------------------------------------------------------
set(EMU_SRCS
    main.cpp
    nano_gui_sdl.cpp
    hardware_stubs.cpp
)

# ---------------------------------------------------------------------------
# Firmware sources — read from sources.json.
# To add a new firmware UI file: append its name to "firmware_sources" in
# sources.json.  No changes to this CMakeLists.txt are needed.
# ---------------------------------------------------------------------------
string(JSON _n LENGTH "${_json}" firmware_sources)
set(FW_SRCS "")
if(_n GREATER 0)
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE 0 ${_last})
        string(JSON _f GET "${_json}" firmware_sources ${_i})
        list(APPEND FW_SRCS "${FW}/${_f}")
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Existence checks — catch missing files at configure time with a clear
# FATAL_ERROR instead of a cryptic compiler error at build time.
# Headers are not checked here: they are found via include paths, and the
# compiler already reports a clear error if one is missing.
# ---------------------------------------------------------------------------
foreach(_f ${EMU_SRCS})
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/${_f}")
        message(FATAL_ERROR "Emulator source not found: ${CMAKE_SOURCE_DIR}/${_f}")
    endif()
endforeach()

foreach(_f ${FW_SRCS})
    if(NOT EXISTS "${_f}")
        message(FATAL_ERROR
            "Firmware source not found: ${_f}\n"
            "Make sure the emulator is built from inside the ubitx-v6-vu3ixc repo.")
    endif()
endforeach()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/include/avr/pgmspace.h")
    message(FATAL_ERROR
        "Required shim not found: ${CMAKE_SOURCE_DIR}/include/avr/pgmspace.h")
endif()

# Any .ino file in FW_SRCS is plain C++ — tell CMake to compile it as such
# so MinGW's g++ doesn't mistake the unknown extension for a linker input.
foreach(_src ${FW_SRCS})
    get_filename_component(_ext "${_src}" EXT)
    if(_ext STREQUAL ".ino")
        set_source_files_properties("${_src}" PROPERTIES
            LANGUAGE CXX
            COMPILE_FLAGS "-x c++"
        )
    endif()
endforeach()

# ---------------------------------------------------------------------------
# Executable — built entirely from the two lists above.
# ---------------------------------------------------------------------------
add_executable(ubitx_emulator ${EMU_SRCS} ${FW_SRCS})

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
