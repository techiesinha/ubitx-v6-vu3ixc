#pragma once
// Shared SDL input state: written by nano_gui_sdl.cpp, read by hardware_stubs.cpp
extern volatile bool g_sdl_btn_down;
extern volatile int  g_enc_delta;

// Poll SDL events and render at ~60 fps.
// Called from hardware_stubs.cpp (digitalRead, checkCAT) so that button-hold
// loops and active_delay() keep the window alive and see keyup events.
void sdlPollEvents();
