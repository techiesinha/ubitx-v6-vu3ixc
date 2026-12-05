/**
 * nano_gui_sdl.cpp — SDL2 replacement for nano_gui.cpp
 *
 * Provides all display, touch and encoder functions declared in nano_gui.h.
 * Firmware source files are compiled unchanged; only nano_gui.cpp is excluded
 * from the build and replaced by this file.
 *
 * Window: 960×480 (2× logical 480×240).
 *   Left 640px  = 2× scaled 320×240 display (firmware framebuffer).
 *   Right 320px = 2× scaled 160×240 help panel (key bindings legend).
 *
 * Mouse left click      → touch event at display coordinates (left pane only).
 * Up / Down arrows     → encoder tick (±1).
 * Left / Right arrows  → encoder fast-step (±10).
 * Enter (tap)          → encoder button click.
 * Enter (hold ~3 s)    → encoder button long press.
 */

#include <SDL2/SDL.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "Arduino.h"
#include "EEPROM.h"
#include "ubitx.h"
#include "nano_gui.h"
#include "sdl_input.h"

// ---------------------------------------------------------------------------
// Layout constants
// ---------------------------------------------------------------------------

#define DISPLAY_W 320
#define DISPLAY_H 240
#define PANEL_W   160
#define TOTAL_W   480   // DISPLAY_W + PANEL_W

// Single source of truth for the emulator name and version.
// Both the window title-bar and the in-window help panel read from here.
#define EMULATOR_NAME    "EBitx"
#define EMULATOR_VERSION "v1.0.0"

// ---------------------------------------------------------------------------
// SDL state
// ---------------------------------------------------------------------------

static SDL_Window*   gWin  = nullptr;
static SDL_Renderer* gRend = nullptr;
static SDL_Texture*  gTex  = nullptr;

// 16-bit RGB565 framebuffer [row y][col x]
// Columns 0..319 = firmware display; columns 320..479 = help panel.
static uint16_t gFb[DISPLAY_H][TOTAL_W];

// ---------------------------------------------------------------------------
// Input state (written here, shared via sdl_input.h with hardware_stubs.cpp)
// ---------------------------------------------------------------------------

volatile int  gEncDelta    = 0;     // read + cleared by enc_read()
volatile bool gBtnDown = false; // read by digitalRead(FBUTTON) in hardware_stubs.cpp
static bool     gEnterHeld     = false; // Enter key is physically down
static uint32_t gBtnReleaseAt = 0;    // earliest tick to release (0 = none pending)
static volatile bool gTouched = false;
static volatile int  gTouchX = 0;
static volatile int  gTouchY = 0;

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

static void renderPanel();  // defined after font table; forward-declared for renderFrame

// Present framebuffer to the SDL window.
// renderPanel() is called every frame so any stray write to cols 320-479
// cannot permanently corrupt the help panel.
static void renderFrame() {
    if (!gTex) return;
    renderPanel();
    SDL_UpdateTexture(gTex, nullptr, gFb, TOTAL_W * (int)sizeof(uint16_t));
    SDL_RenderClear(gRend);
    SDL_RenderCopy(gRend, gTex, nullptr, nullptr);
    SDL_RenderPresent(gRend);
}

// Poll SDL events and update input state. Also renders at ~60 fps.
// Declared in sdl_input.h so hardware_stubs.cpp can call it from digitalRead()
// and checkCAT(), keeping button hold loops and active_delay() responsive.
void sdlPollEvents() {
    // Guard: digitalRead() and checkCAT() call this before displayInit() is ever
    // possible in a modified setup(). SDL_PollEvent on uninitialized SDL is UB.
    if (!gWin) return;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT:
            EEPROM.commit();
            SDL_DestroyTexture(gTex);
            SDL_DestroyRenderer(gRend);
            SDL_DestroyWindow(gWin);
            SDL_Quit();
            exit(0);

        case SDL_KEYDOWN:
            if (ev.key.repeat) break;  // ignore OS key repeat; one press = one encoder tick
            switch (ev.key.keysym.sym) {
            case SDLK_UP:    if (gEncDelta <  1000) gEncDelta++;      break;
            case SDLK_DOWN:  if (gEncDelta > -1000) gEncDelta--;      break;
            case SDLK_RIGHT: if (gEncDelta <=  990) gEncDelta += 10;  break;
            case SDLK_LEFT:  if (gEncDelta >= -990) gEncDelta -= 10;  break;
            case SDLK_RETURN:
                gEnterHeld     = true;
                gBtnDown   = true;
                gBtnReleaseAt = SDL_GetTicks() + 100; // 100 ms minimum for debounce
                break;
            }
            break;

        case SDL_KEYUP:
            if (ev.key.keysym.sym == SDLK_RETURN) {
                gEnterHeld = false;
                // If min hold already elapsed, release immediately.
                // If not, the timer above releases at the 100 ms mark.
                // Use subtraction (not >=) so uint32_t wraparound is safe.
                if ((int32_t)(SDL_GetTicks() - gBtnReleaseAt) >= 0) {
                    gBtnDown   = false;
                    gBtnReleaseAt = 0;
                }
            }
            break;

        case SDL_MOUSEBUTTONDOWN:
            if (ev.button.button == SDL_BUTTON_LEFT) {
                // Window is 2× scaled. Divide by 2 to get logical coordinates.
                // Ignore clicks in the right panel (logical x >= DISPLAY_W).
                int btnX = ev.button.x / 2;
                int btnY = ev.button.y / 2;
                if (btnX >= 0 && btnX < DISPLAY_W && btnY >= 0 && btnY < DISPLAY_H) {
                    gTouchX = btnX;
                    gTouchY = btnY;
                    gTouched = true;
                }
            }
            break;

        case SDL_MOUSEBUTTONUP:
            if (ev.button.button == SDL_BUTTON_LEFT)
                gTouched = false;
            break;

        case SDL_MOUSEMOTION:
            if (ev.motion.state & SDL_BUTTON_LMASK) {
                // Only update touch coords while drag stays within display area.
                int motX = ev.motion.x / 2;
                int motY = ev.motion.y / 2;
                if (motX >= 0 && motX < DISPLAY_W && motY >= 0 && motY < DISPLAY_H) {
                    gTouchX = motX;
                    gTouchY = motY;
                }
            }
            break;
        }
    }

    // Release once key is up AND the minimum hold time has elapsed.
    // While Enter is still held, gEnterHeld stays true so the timer never
    // fires — the firmware measures the real hold duration itself.
    // Use subtraction (not >=) so uint32_t wraparound is safe.
    if (!gEnterHeld && gBtnReleaseAt > 0 &&
            (int32_t)(SDL_GetTicks() - gBtnReleaseAt) >= 0) {
        gBtnDown   = false;
        gBtnReleaseAt = 0;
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
// Help panel — drawn once into the right 160 columns of gFb.
// All firmware display functions bound their writes to x < DISPLAY_W so this
// area is never overwritten by firmware rendering.
//
// Uses an embedded 5×7 pixel bitmap font (public-domain Adafruit/Arduino
// glcdfont) instead of the large firmware GFX font, so the legend stays
// compact and readable.  Each glyph is 5 bytes wide; bit 0 of each byte is
// the top pixel of that column.
// ---------------------------------------------------------------------------

// 5-column × 7-row glyphs for ASCII 0x20 (' ') … 0x7E ('~').
static const uint8_t PANEL_FONT5X7[95][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // ' '
    {0x00,0x00,0x5F,0x00,0x00}, // '!'
    {0x00,0x07,0x00,0x07,0x00}, // '"'
    {0x14,0x7F,0x14,0x7F,0x14}, // '#'
    {0x24,0x2A,0x7F,0x2A,0x12}, // '$'
    {0x23,0x13,0x08,0x64,0x62}, // '%'
    {0x36,0x49,0x55,0x22,0x50}, // '&'
    {0x00,0x05,0x03,0x00,0x00}, // '\''
    {0x00,0x1C,0x22,0x41,0x00}, // '('
    {0x00,0x41,0x22,0x1C,0x00}, // ')'
    {0x14,0x08,0x3E,0x08,0x14}, // '*'
    {0x08,0x08,0x3E,0x08,0x08}, // '+'
    {0x00,0x50,0x30,0x00,0x00}, // ','
    {0x08,0x08,0x08,0x08,0x08}, // '-'
    {0x00,0x60,0x60,0x00,0x00}, // '.'
    {0x20,0x10,0x08,0x04,0x02}, // '/'
    {0x3E,0x51,0x49,0x45,0x3E}, // '0'
    {0x00,0x42,0x7F,0x40,0x00}, // '1'
    {0x42,0x61,0x51,0x49,0x46}, // '2'
    {0x21,0x41,0x45,0x4B,0x31}, // '3'
    {0x18,0x14,0x12,0x7F,0x10}, // '4'
    {0x27,0x45,0x45,0x45,0x39}, // '5'
    {0x3C,0x4A,0x49,0x49,0x30}, // '6'
    {0x01,0x71,0x09,0x05,0x03}, // '7'
    {0x36,0x49,0x49,0x49,0x36}, // '8'
    {0x06,0x49,0x49,0x29,0x1E}, // '9'
    {0x00,0x36,0x36,0x00,0x00}, // ':'
    {0x00,0x56,0x36,0x00,0x00}, // ';'
    {0x08,0x14,0x22,0x41,0x00}, // '<'
    {0x14,0x14,0x14,0x14,0x14}, // '='
    {0x00,0x41,0x22,0x14,0x08}, // '>'
    {0x02,0x01,0x51,0x09,0x06}, // '?'
    {0x32,0x49,0x79,0x41,0x3E}, // '@'
    {0x7E,0x11,0x11,0x11,0x7E}, // 'A'
    {0x7F,0x49,0x49,0x49,0x36}, // 'B'
    {0x3E,0x41,0x41,0x41,0x22}, // 'C'
    {0x7F,0x41,0x41,0x22,0x1C}, // 'D'
    {0x7F,0x49,0x49,0x49,0x41}, // 'E'
    {0x7F,0x09,0x09,0x01,0x01}, // 'F'
    {0x3E,0x41,0x41,0x49,0x7A}, // 'G'
    {0x7F,0x08,0x08,0x08,0x7F}, // 'H'
    {0x00,0x41,0x7F,0x41,0x00}, // 'I'
    {0x20,0x40,0x41,0x3F,0x01}, // 'J'
    {0x7F,0x08,0x14,0x22,0x41}, // 'K'
    {0x7F,0x40,0x40,0x40,0x40}, // 'L'
    {0x7F,0x02,0x04,0x02,0x7F}, // 'M'
    {0x7F,0x04,0x08,0x10,0x7F}, // 'N'
    {0x3E,0x41,0x41,0x41,0x3E}, // 'O'
    {0x7F,0x09,0x09,0x09,0x06}, // 'P'
    {0x3E,0x41,0x51,0x21,0x5E}, // 'Q'
    {0x7F,0x09,0x19,0x29,0x46}, // 'R'
    {0x46,0x49,0x49,0x49,0x31}, // 'S'
    {0x01,0x01,0x7F,0x01,0x01}, // 'T'
    {0x3F,0x40,0x40,0x40,0x3F}, // 'U'
    {0x1F,0x20,0x40,0x20,0x1F}, // 'V'
    {0x3F,0x40,0x38,0x40,0x3F}, // 'W'
    {0x63,0x14,0x08,0x14,0x63}, // 'X'
    {0x07,0x08,0x70,0x08,0x07}, // 'Y'
    {0x61,0x51,0x49,0x45,0x43}, // 'Z'
    {0x00,0x7F,0x41,0x41,0x00}, // '['
    {0x02,0x04,0x08,0x10,0x20}, // '\\'
    {0x00,0x41,0x41,0x7F,0x00}, // ']'
    {0x04,0x02,0x01,0x02,0x04}, // '^'
    {0x40,0x40,0x40,0x40,0x40}, // '_'
    {0x00,0x01,0x02,0x04,0x00}, // '`'
    {0x20,0x54,0x54,0x54,0x78}, // 'a'
    {0x7F,0x48,0x44,0x44,0x38}, // 'b'
    {0x38,0x44,0x44,0x44,0x20}, // 'c'
    {0x38,0x44,0x44,0x48,0x7F}, // 'd'
    {0x38,0x54,0x54,0x54,0x18}, // 'e'
    {0x08,0x7E,0x09,0x01,0x02}, // 'f'
    {0x0C,0x52,0x52,0x52,0x3E}, // 'g'
    {0x7F,0x08,0x04,0x04,0x78}, // 'h'
    {0x00,0x44,0x7D,0x40,0x00}, // 'i'
    {0x20,0x40,0x44,0x3D,0x00}, // 'j'
    {0x7F,0x10,0x28,0x44,0x00}, // 'k'
    {0x00,0x41,0x7F,0x40,0x00}, // 'l'
    {0x7C,0x04,0x18,0x04,0x7C}, // 'm'
    {0x7C,0x08,0x04,0x04,0x78}, // 'n'
    {0x38,0x44,0x44,0x44,0x38}, // 'o'
    {0x7C,0x14,0x14,0x14,0x08}, // 'p'
    {0x08,0x14,0x14,0x18,0x7C}, // 'q'
    {0x7C,0x08,0x04,0x04,0x08}, // 'r'
    {0x48,0x54,0x54,0x54,0x20}, // 's'
    {0x04,0x3F,0x44,0x40,0x20}, // 't'
    {0x3C,0x40,0x40,0x20,0x7C}, // 'u'
    {0x1C,0x20,0x40,0x20,0x1C}, // 'v'
    {0x3C,0x40,0x30,0x40,0x3C}, // 'w'
    {0x44,0x28,0x10,0x28,0x44}, // 'x'
    {0x0C,0x50,0x50,0x50,0x3C}, // 'y'
    {0x44,0x64,0x54,0x4C,0x44}, // 'z'
    {0x00,0x08,0x36,0x41,0x00}, // '{'
    {0x00,0x00,0x7F,0x00,0x00}, // '|'
    {0x00,0x41,0x36,0x08,0x00}, // '}'
    {0x08,0x04,0x08,0x10,0x08}, // '~'
};

#define PFONT_ADVANCE 6  // pixel columns per character (5 glyph + 1 gap)
#define PFONT_LEADING 9  // pixel rows per line (7 glyph + 2 gap)
#define PFONT_H       7  // visible glyph rows

static void panelFill(int x1, int y1, int wd, int ht, uint16_t color) {
    // Use subtraction form (row - y1 < ht) to avoid signed integer overflow
    // that would arise from computing y1 + ht directly.
    for (int row = y1; row - y1 < ht && row < DISPLAY_H; row++)
        for (int col = x1; col - x1 < wd && col < TOTAL_W; col++)
            if (row >= 0 && col >= 0) gFb[row][col] = color;
}

static void panelHline(int x1, int y1, int wd, uint16_t color) {
    if (y1 < 0 || y1 >= DISPLAY_H) return;
    for (int col = x1; col - x1 < wd && col < TOTAL_W; col++)
        if (col >= 0) gFb[y1][col] = color;
}

static void panelChar5x7(int x1, int y1, unsigned char ch, uint16_t fg, uint16_t bg) {
    if (ch < 0x20 || ch > 0x7E) return;
    const uint8_t* glyph = PANEL_FONT5X7[ch - 0x20];
    for (int col = 0; col < PFONT_ADVANCE; col++) {
        uint8_t bits = (col < 5) ? glyph[col] : 0;
        for (int row = 0; row < PFONT_LEADING; row++) {
            int px = x1 + col;
            int py = y1 + row;
            if (px >= 0 && px < TOTAL_W && py >= 0 && py < DISPLAY_H)
                gFb[py][px] = (row < PFONT_H && (bits & (1 << row))) ? fg : bg;
        }
    }
}

static void panelStr5x7(const char* text, int x1, int y1, uint16_t fg, uint16_t bg) {
    if (!text) return;
    int cx = x1;
    while (*text) {
        panelChar5x7(cx, y1, (unsigned char)*text++, fg, bg);
        cx += PFONT_ADVANCE;
    }
}

static void renderPanel() {
    const uint16_t bgColor     = 0x1082;         // ~RGB(16,16,16) very dark
    const uint16_t sepColor    = 0x4208;         // ~RGB(64,64,64) separator / version text
    const uint16_t headerColor = DISPLAY_YELLOW; // section headers
    const uint16_t textColor   = DISPLAY_LIGHTGREY;
    const uint16_t titleColor  = DISPLAY_CYAN;   // title

    const int panelX  = DISPLAY_W;               // 320: panel left edge
    const int marginX = panelX + 4;              // 324: text margin
    const int indentX = marginX + PFONT_ADVANCE; // 330: indented entries
    const int dividerW = PANEL_W - 6;            // 154: divider width

    panelFill(panelX, 0, PANEL_W, DISPLAY_H, bgColor);
    for (int row = 0; row < DISPLAY_H; row++)
        gFb[row][panelX] = sepColor;

    int lineY = 3;
    panelStr5x7(EMULATOR_NAME,    marginX, lineY, titleColor, bgColor); lineY += PFONT_LEADING + 1;
    panelStr5x7(EMULATOR_VERSION, marginX, lineY, sepColor,   bgColor); lineY += PFONT_LEADING + 2;
    panelHline(marginX, lineY, dividerW, sepColor);                      lineY += 4;

    panelStr5x7("TOUCH",      marginX, lineY, headerColor, bgColor); lineY += PFONT_LEADING + 1;
    panelStr5x7("Left click", indentX, lineY, textColor,   bgColor); lineY += PFONT_LEADING + 4;

    panelHline(marginX, lineY, dividerW, sepColor);                      lineY += 4;

    panelStr5x7("ENCODER",               marginX, lineY, headerColor, bgColor); lineY += PFONT_LEADING + 1;
    panelStr5x7("Up/Dn Arrow  = +/-1",  indentX, lineY, textColor,   bgColor); lineY += PFONT_LEADING;
    panelStr5x7("Lt/Rt Arrow  = +/-10", indentX, lineY, textColor,   bgColor); lineY += PFONT_LEADING + 4;

    panelHline(marginX, lineY, dividerW, sepColor);                      lineY += 4;

    panelStr5x7("ENCODER BUTTON",      marginX, lineY, headerColor, bgColor); lineY += PFONT_LEADING + 1;
    panelStr5x7("Tap  Enter = click",  indentX, lineY, textColor,   bgColor); lineY += PFONT_LEADING;
    panelStr5x7("Hold Enter = long",   indentX, lineY, textColor,   bgColor);
}

// ---------------------------------------------------------------------------
// Display init
// ---------------------------------------------------------------------------

void displayInit() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        exit(1);
    }

    gWin = SDL_CreateWindow(
        EMULATOR_NAME "  " EMULATOR_VERSION,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        TOTAL_W * 2, DISPLAY_H * 2, 0);
    if (!gWin) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); exit(1); }

    gRend = SDL_CreateRenderer(gWin, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!gRend)
        gRend = SDL_CreateRenderer(gWin, -1, SDL_RENDERER_SOFTWARE);
    if (!gRend) { fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); exit(1); }

    gTex = SDL_CreateTexture(gRend,
        SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING,
        TOTAL_W, DISPLAY_H);
    if (!gTex) { fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError()); exit(1); }

    memset(gFb, 0, sizeof(gFb));
    gfxFont = &ubitx_font;
    // renderPanel() is called by renderFrame() on every frame; no need to call it here.
}

// ---------------------------------------------------------------------------
// Display primitives
// ---------------------------------------------------------------------------

void displayClear(unsigned int color) {
    uint16_t pixColor = (uint16_t)color;
    for (int row = 0; row < DISPLAY_H; row++)
        for (int colIdx = 0; colIdx < DISPLAY_W; colIdx++)
            gFb[row][colIdx] = pixColor;
}

void displayPixel(unsigned int px, unsigned int py, unsigned int color) {
    if (px < DISPLAY_W && py < DISPLAY_H)
        gFb[py][px] = (uint16_t)color;
}

void displayHline(unsigned int xc, unsigned int yc, unsigned int len, unsigned int color) {
    if (yc >= 240 || xc >= 320) return;
    // Hardware quickFill(x,y, x+l,y) is inclusive: draws l+1 pixels.
    // Pre-clamp end coordinate; the (xEnd < xc) check catches unsigned overflow.
    unsigned int xEnd = xc + len;
    if (xEnd >= 320 || xEnd < xc) xEnd = 319;
    uint16_t pixColor = (uint16_t)color;
    for (unsigned int px = xc; px <= xEnd; px++)
        gFb[yc][px] = pixColor;
}

void displayVline(unsigned int xc, unsigned int yc, unsigned int len, unsigned int color) {
    if (xc >= 320 || yc >= 240) return;
    // Hardware quickFill(x,y, x,y+l) is inclusive: draws l+1 pixels.
    // Pre-clamp end coordinate; the (yEnd < yc) check catches unsigned overflow.
    unsigned int yEnd = yc + len;
    if (yEnd >= 240 || yEnd < yc) yEnd = 239;
    uint16_t pixColor = (uint16_t)color;
    for (unsigned int py = yc; py <= yEnd; py++)
        gFb[py][xc] = pixColor;
}

void displayRect(unsigned int xc, unsigned int yc, unsigned int wd, unsigned int ht, unsigned int color) {
    unsigned int yb = yc + ht; if (yb < yc) yb = 239;  // overflow guard for bottom edge
    unsigned int xr = xc + wd; if (xr < xc) xr = 319;  // overflow guard for right edge
    displayHline(xc, yc, wd, color);
    displayHline(xc, yb, wd, color);
    displayVline(xc, yc, ht, color);
    displayVline(xr, yc, ht, color);
}

void displayFillrect(unsigned int xc, unsigned int yc, unsigned int wd, unsigned int ht, unsigned int color) {
    if (xc >= 320 || yc >= 240) return;
    // Pre-clamp end coordinates; the (end < start) check catches unsigned overflow.
    unsigned int xEnd = xc + wd; if (xEnd >= 320 || xEnd < xc) xEnd = 319;
    unsigned int yEnd = yc + ht; if (yEnd >= 240 || yEnd < yc) yEnd = 239;
    uint16_t pixColor = (uint16_t)color;
    for (unsigned int row = yc; row <= yEnd; row++)
        for (unsigned int colIdx = xc; colIdx <= xEnd; colIdx++)
            gFb[row][colIdx] = pixColor;
}

// ---------------------------------------------------------------------------
// Character / text rendering  (mirrors nano_gui.cpp logic)
// ---------------------------------------------------------------------------

void displayChar(int16_t cx, int16_t cy, unsigned char ch, uint16_t color, uint16_t bg) {
    if (!gfxFont) return;

    uint8_t first = gfxFont->first;
    uint8_t last  = gfxFont->last;
    if (ch < first || ch > last) return;

    uint8_t   charIdx = ch - first;
    GFXglyph* glyph   = &gfxFont->glyph[charIdx];
    uint8_t*  bitmap  = gfxFont->bitmap;

    uint16_t bitmapOff = glyph->bitmapOffset;
    uint8_t  glyphW    = glyph->width;
    uint8_t  glyphH    = glyph->height;
    int8_t   xOff      = glyph->xOffset;
    int8_t   yOff      = glyph->yOffset;

    uint8_t bits = 0; uint16_t bit = 0;

    for (uint8_t row = 0; row < glyphH; row++) {
        for (uint8_t col = 0; col < glyphW; col++) {
            if (!(bit++ & 7)) bits = bitmap[bitmapOff++];
            int px = cx + xOff + col;
            int py = cy + yOff + row;
            if (px >= 0 && px < DISPLAY_W && py >= 0 && py < DISPLAY_H)
                gFb[py][px] = (bits & 0x80) ? color : bg;
            bits <<= 1;
        }
    }
}

int displayTextExtent(char* text) {
    if (!gfxFont || !text) return 0;
    int totalWidth = 0;
    uint8_t first = gfxFont->first;
    uint8_t last  = gfxFont->last;
    while (*text) {
        uint8_t ch = (uint8_t)*text++;
        if (ch >= first && ch <= last)
            totalWidth += gfxFont->glyph[ch - first].xAdvance;
    }
    return totalWidth;
}

void displayRawText(char* text, int x1, int y1, int color, int background) {
    if (!gfxFont || !text) return;
    uint8_t first = gfxFont->first;
    uint8_t last  = gfxFont->last;
    while (*text) {
        uint8_t ch = (uint8_t)*text++;
        if (ch >= first && ch <= last) {
            GFXglyph* glyph = &gfxFont->glyph[ch - first];
            if (glyph->width > 0 && glyph->height > 0)
                displayChar(x1, y1 + TEXT_LINE_HEIGHT, ch, (uint16_t)color, (uint16_t)background);
            x1 += glyph->xAdvance;
        }
    }
}

void displayText(char* text, int x1, int y1, int wd, int ht, int color, int background, int border) {
    displayFillrect(x1, y1, wd, ht, (unsigned int)background);
    displayRect(x1, y1, wd, ht, (unsigned int)border);
    if (!text || !*text) return;
    int textX = x1 + (wd - displayTextExtent(text)) / 2;
    int textY = y1 + (ht - TEXT_LINE_HEIGHT) / 2;
    displayRawText(text, textX, textY, color, background);
}

// ---------------------------------------------------------------------------
// Touch
// ---------------------------------------------------------------------------

boolean readTouch() {
    sdlPollEvents();
    if (gTouched) {
        ts_point.x = gTouchX;
        ts_point.y = gTouchY;
        return true;
    }
    return false;
}

void scaleTouch(struct Point*) {
    // Mouse coordinates are already in display space; no scaling needed.
}

void setupTouch() {
    // No hardware calibration needed in the emulator.
}

// ---------------------------------------------------------------------------
// Encoder (enc_read comes from here; btnDown is in ubitx_ui.cpp using digitalRead)
// ---------------------------------------------------------------------------

int enc_read() {
    sdlPollEvents();
    int delta = gEncDelta;
    gEncDelta = 0;
    return delta;
}
