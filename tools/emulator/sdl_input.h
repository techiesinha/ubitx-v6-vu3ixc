#pragma once
// Shared SDL input state: written by nano_gui_sdl.cpp, read by hardware_stubs.cpp
extern volatile bool g_sdl_btn_down;
extern volatile int  g_enc_delta;
