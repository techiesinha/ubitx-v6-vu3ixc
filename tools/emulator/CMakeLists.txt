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
set_source_files_properties("${FW}/ubitx-v6-vu3ixc.ino" PROPERTIES LANGUAGE CXX)

# ---------------------------------------------------------------------------
# Executable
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
target_link_libraries(ubitx_emulator PRIVATE ${SDL2_LIBRARIES})

# ---------------------------------------------------------------------------
# Compiler flags
# ---------------------------------------------------------------------------
if(MSVC)
    target_compile_definitions(ubitx_emulator PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    # Suppress warnings from firmware headers (const-cast in PROGMEM font arrays, etc.)
    target_compile_options(ubitx_emulator PRIVATE
        -Wno-write-strings
        -Wno-cast-qual
        -Wno-narrowing
        -Wno-unused-variable
        -Wno-unused-function
    )
endif()

if(WIN32)
    # Works with CMake ≥ 3.21; silently skips on older versions.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.21")
        add_custom_command(TARGET ubitx_emulator POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:ubitx_emulator>
                $<TARGET_FILE_DIR:ubitx_emulator>
            COMMAND_EXPAND_LISTS
        )
    endif()
endif()
