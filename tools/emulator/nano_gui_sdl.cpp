/**
 * nano_gui_sdl.cpp — SDL2 replacement for nano_gui.cpp
 *
 * Provides all display, touch and encoder functions declared in nano_gui.h.
 * Firmware source files are compiled unchanged; only nano_gui.cpp is excluded
 * from the build and replaced by this file.
 *
 * Window: 640×480 (2× logical 320×240).
 * Mouse left-click  → touch event at display coordinates.
 * Up / Down arrows  → encoder tick (±1).
 * Page Up/Down      → encoder fast-step (±10).
 * Space / Enter     → encoder pushbutton.
 */

#include <SDL2/SDL.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "Arduino.h"
#include "ubitx.h"
#include "nano_gui.h"
#include "sdl_input.h"

// ---------------------------------------------------------------------------
// SDL state
// ---------------------------------------------------------------------------

static SDL_Window*   g_win  = nullptr;
static SDL_Renderer* g_rend = nullptr;
static SDL_Texture*  g_tex  = nullptr;

// 16-bit RGB565 framebuffer [row y][col x]
static uint16_t g_fb[240][320];

// ---------------------------------------------------------------------------
// Input state (written here, shared via sdl_input.h with hardware_stubs.cpp)
// ---------------------------------------------------------------------------

volatile int  g_enc_delta  = 0;   // read + cleared by enc_read()
volatile bool g_sdl_btn_down = false; // read by digitalRead(FBUTTON) in hardware_stubs.cpp
static volatile bool g_touched = false;
static volatile int  g_touch_x = 0;
static volatile int  g_touch_y = 0;

// ---------------------------------------------------------------------------
// Point (extern in nano_gui.h)
// ---------------------------------------------------------------------------

struct Point ts_point;

// ---------------------------------------------------------------------------
// Font pointer — set once in displayInit()
// ---------------------------------------------------------------------------

static const GFXfont* gfxFont = nullptr;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Present framebuffer to the SDL window.
static void renderFrame() {
    if (!g_tex) return;
    SDL_UpdateTexture(g_tex, nullptr, g_fb, 320 * (int)sizeof(uint16_t));
    SDL_RenderClear(g_rend);
    SDL_RenderCopy(g_rend, g_tex, nullptr, nullptr);
    SDL_RenderPresent(g_rend);
}

// Poll SDL events and update input state. Also renders at ~60 fps.
// Declared in sdl_input.h so hardware_stubs.cpp can call it from digitalRead()
// and checkCAT(), keeping button-hold loops and active_delay() responsive.
void sdlPollEvents() {
    // Guard: digitalRead() and checkCAT() call this before displayInit() is ever
    // possible in a modified setup(). SDL_PollEvent on uninitialized SDL is UB.
    if (!g_win) return;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT:
            SDL_DestroyTexture(g_tex);
            SDL_DestroyRenderer(g_rend);
            SDL_DestroyWindow(g_win);
            SDL_Quit();
            exit(0);

        case SDL_KEYDOWN:
            if (ev.key.repeat) break;  // ignore OS key-repeat; one press = one encoder tick
            switch (ev.key.keysym.sym) {
            case SDLK_UP:       g_enc_delta++;      break;
            case SDLK_DOWN:     g_enc_delta--;      break;
            case SDLK_PAGEUP:   g_enc_delta += 10;  break;
            case SDLK_PAGEDOWN: g_enc_delta -= 10;  break;
            case SDLK_SPACE:
            case SDLK_RETURN:   g_sdl_btn_down = true; break;
            }
            break;

        case SDL_KEYUP:
            switch (ev.key.keysym.sym) {
            case SDLK_SPACE:
            case SDLK_RETURN: g_sdl_btn_down = false; break;
            }
            break;

        case SDL_MOUSEBUTTONDOWN:
            if (ev.button.button == SDL_BUTTON_LEFT) {
                // ev.button.x/y are in window pixels (0–639 / 0–479).
                // Logical display is 320×240, so divide by 2. Clamp for safety
                // (matches the same guard applied in SDL_MOUSEMOTION).
                int bx = ev.button.x / 2;
                int by = ev.button.y / 2;
                g_touch_x = (bx < 0) ? 0 : (bx > 319) ? 319 : bx;
                g_touch_y = (by < 0) ? 0 : (by > 239) ? 239 : by;
                g_touched = true;
            }
            break;

        case SDL_MOUSEBUTTONUP:
            if (ev.button.button == SDL_BUTTON_LEFT)
                g_touched = false;
            break;

        case SDL_MOUSEMOTION:
            if (ev.motion.state & SDL_BUTTON_LMASK) {
                // ev.motion.x/y are signed and can be negative when dragging
                // outside the window. Clamp to display bounds before storing.
                int mx = ev.motion.x / 2;
                int my = ev.motion.y / 2;
                g_touch_x = (mx < 0) ? 0 : (mx > 319) ? 319 : mx;
                g_touch_y = (my < 0) ? 0 : (my > 239) ? 239 : my;
            }
            break;
        }
    }

    // Throttled render: at most 60 fps.
    static uint32_t lastRender = 0;
    uint32_t now = SDL_GetTicks();
    if (now - lastRender >= 16) {
        renderFrame();
        lastRender = now;
    }
}

// ---------------------------------------------------------------------------
// Display init
// ---------------------------------------------------------------------------

void displayInit() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        exit(1);
    }

    g_win = SDL_CreateWindow(
        "uBitx v6 Emulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        640, 480, 0);
    if (!g_win) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); exit(1); }

    g_rend = SDL_CreateRenderer(g_win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_rend)
        g_rend = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);
    if (!g_rend) { fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); exit(1); }

    g_tex = SDL_CreateTexture(g_rend,
        SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING,
        320, 240);
    if (!g_tex) { fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError()); exit(1); }

    memset(g_fb, 0, sizeof(g_fb));
    gfxFont = &ubitx_font;
}

// ---------------------------------------------------------------------------
// Display primitives
// ---------------------------------------------------------------------------

void displayClear(unsigned int color) {
    uint16_t col = (uint16_t)color;
    for (int row = 0; row < 240; row++)
        for (int col2 = 0; col2 < 320; col2++)
            g_fb[row][col2] = col;
}

void displayPixel(unsigned int px, unsigned int py, unsigned int color) {
    if (px < 320 && py < 240)
        g_fb[py][px] = (uint16_t)color;
}

void displayHline(unsigned int xc, unsigned int yc, unsigned int len, unsigned int color) {
    if (yc >= 240) return;
    uint16_t col = (uint16_t)color;
    // Hardware quickFill(x,y, x+l,y) is inclusive: draws l+1 pixels.
    for (unsigned int dx = 0; dx <= len && xc + dx < 320; dx++)
        g_fb[yc][xc + dx] = col;
}

void displayVline(unsigned int xc, unsigned int yc, unsigned int len, unsigned int color) {
    if (xc >= 320) return;
    uint16_t col = (uint16_t)color;
    // Hardware quickFill(x,y, x,y+l) is inclusive: draws l+1 pixels.
    for (unsigned int dy = 0; dy <= len && yc + dy < 240; dy++)
        g_fb[yc + dy][xc] = col;
}

void displayRect(unsigned int xc, unsigned int yc, unsigned int wd, unsigned int ht, unsigned int color) {
    displayHline(xc,      yc,      wd, color);
    displayHline(xc,      yc + ht, wd, color);
    displayVline(xc,      yc,      ht, color);
    displayVline(xc + wd, yc,      ht, color);
}

void displayFillrect(unsigned int xc, unsigned int yc, unsigned int wd, unsigned int ht, unsigned int color) {
    uint16_t col = (uint16_t)color;
    for (unsigned int row = yc; row <= yc + ht && row < 240; row++)
        for (unsigned int col2 = xc; col2 <= xc + wd && col2 < 320; col2++)
            g_fb[row][col2] = col;
}

// ---------------------------------------------------------------------------
// Character / text rendering  (mirrors nano_gui.cpp logic)
// ---------------------------------------------------------------------------

void displayChar(int16_t cx, int16_t cy, unsigned char ch, uint16_t color, uint16_t bg) {
    if (!gfxFont) return;

    uint8_t first = gfxFont->first;
    uint8_t last  = gfxFont->last;
    if (ch < first || ch > last) return;

    uint8_t  ci     = ch - first;
    GFXglyph* glyph  = &gfxFont->glyph[ci];
    uint8_t*  bitmap = gfxFont->bitmap;

    uint16_t bo = glyph->bitmapOffset;
    uint8_t  gw = glyph->width;
    uint8_t  gh = glyph->height;
    int8_t   xo = glyph->xOffset;
    int8_t   yo = glyph->yOffset;

    uint8_t bits = 0, bit = 0;

    for (uint8_t row = 0; row < gh; row++) {
        for (uint8_t col = 0; col < gw; col++) {
            if (!(bit++ & 7)) bits = bitmap[bo++];
            int px = cx + xo + col;
            int py = cy + yo + row;
            if (px >= 0 && px < 320 && py >= 0 && py < 240)
                g_fb[py][px] = (bits & 0x80) ? color : bg;
            bits <<= 1;
        }
    }
}

int displayTextExtent(char* text) {
    if (!gfxFont || !text) return 0;
    int ext = 0;
    uint8_t first = gfxFont->first;
    uint8_t last  = gfxFont->last;
    while (*text) {
        uint8_t ch = (uint8_t)*text++;
        if (ch >= first && ch <= last)
            ext += gfxFont->glyph[ch - first].xAdvance;
    }
    return ext;
}

void displayRawText(char* text, int x1, int y1, int color, int background) {
    if (!gfxFont || !text) return;
    uint8_t first = gfxFont->first;
    uint8_t last  = gfxFont->last;
    while (*text) {
        uint8_t ch = (uint8_t)*text++;
        if (ch >= first && ch <= last) {
            GFXglyph* g = &gfxFont->glyph[ch - first];
            if (g->width > 0 && g->height > 0)
                displayChar(x1, y1 + TEXT_LINE_HEIGHT, ch, (uint16_t)color, (uint16_t)background);
            x1 += g->xAdvance;
        }
    }
}

void displayText(char* text, int x1, int y1, int wd, int ht, int color, int background, int border) {
    displayFillrect(x1, y1, wd, ht, (unsigned int)background);
    displayRect(x1, y1, wd, ht, (unsigned int)border);
    if (!text || !*text) return;
    int tx = x1 + (wd - displayTextExtent(text)) / 2;
    int ty = y1 + (ht - TEXT_LINE_HEIGHT) / 2;
    displayRawText(text, tx, ty, color, background);
}

// ---------------------------------------------------------------------------
// Touch
// ---------------------------------------------------------------------------

boolean readTouch() {
    sdlPollEvents();
    if (g_touched) {
        ts_point.x = g_touch_x;
        ts_point.y = g_touch_y;
        return true;
    }
    return false;
}

void scaleTouch(struct Point*) {
    // No-op: mouse coordinates are already in display space.
}

void setupTouch() {
    // No-op: no hardware calibration needed in the emulator.
}

// ---------------------------------------------------------------------------
// Encoder (enc_read comes from here; btnDown is in ubitx_ui.cpp using digitalRead)
// ---------------------------------------------------------------------------

int enc_read() {
    sdlPollEvents();
    int delta = g_enc_delta;
    g_enc_delta = 0;
    return delta;
}
