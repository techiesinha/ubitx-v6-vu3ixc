/**
 * callsign.h — Operator callsign storage and display
 *
 * Stores a fixed 6-character callsign in EEPROM and displays it right-aligned
 * in the bottom-right of the main screen status bar. If no callsign is set
 * (all spaces), FIRMWARE_VERSION is shown instead.
 *
 * The callsign is always exactly CALLSIGN_LENGTH characters; unused positions
 * are stored as spaces. Display and EEPROM storage are always 6 bytes.
 *
 * EEPROM layout: bytes CALLSIGN_EEPROM_ADDR .. CALLSIGN_EEPROM_ADDR + CALLSIGN_LENGTH - 1
 */

#ifndef _CALLSIGN_H_
#define _CALLSIGN_H_

/* ---- EEPROM ------------------------------------------------------------ */

/** First free EEPROM byte after CW_KEY_TYPE (address 358, 2 bytes). */
#define CALLSIGN_EEPROM_ADDR  360

/** Callsign is always this many characters; spaces fill unused positions. */
#define CALLSIGN_LENGTH         6

/* ---- Main screen display ----------------------------------------------- */

/**
 * Callsign text is right-aligned so its right edge ends at this x pixel.
 * Leaves a 5-pixel margin from the 320px display edge.
 * CW status text ("100wpm,2000hz") is 180px wide at x=0 (glyph xAdvance
 * sum: 3×13 + w19 + p15 + m21 + ,7 + 4×13 + h15 + z12 = 180px).
 * A realistic 6-char callsign with the most W's possible while still
 * containing a digit (e.g. "WW0WWW" = 128px) starts at 315-128 = 187px,
 * giving a gap of 7px.  An all-W callsign ("WWWWWW" = 138px, x=177) is
 * not a valid ITU callsign and would overlap by 3px — acceptable.
 */
#define CALLSIGN_DISPLAY_RIGHT_X  315

/* ---- Input dialog — character box layout ------------------------------- */

/**
 * Six boxes are laid out across the full 320px display width:
 *   left_margin + (6 x box_width) + (5 x gap) + right_margin
 *   = 12 + (6 x 46) + (5 x 4) + 12 = 320px exactly.
 */
#define CALLSIGN_BOX_WIDTH       46   /* px width of each character box   */
#define CALLSIGN_BOX_HEIGHT      40   /* px height of each character box  */
#define CALLSIGN_BOX_GAP          4   /* px gap between adjacent boxes    */
#define CALLSIGN_BOX_LEFT_MARGIN 12   /* px left (and right) margin       */

/** Y position of the top of the character boxes within the dialog. */
#define CALLSIGN_BOX_Y           80

/** Button hold duration in milliseconds that triggers a cancel. */
#define CALLSIGN_CANCEL_HOLD_MS 500

/* ---- Global callsign buffer -------------------------------------------- */

/**
 * Always CALLSIGN_LENGTH chars + null terminator.
 * Defined in callsign.cpp; populated by initCallsign() at startup.
 */
extern char myCallsign[CALLSIGN_LENGTH + 1];

/**
 * Left x pixel and width of the callsign touch target (including 2 px border).
 * Set by drawCallsign() each time it draws. Used by checkTouch() to detect a
 * tap that triggers lockRadio(). Both are 0 until drawCallsign() is first called.
 */
extern int callsignTouchX;
extern int callsignTouchW;

/* ---- Public functions -------------------------------------------------- */

/**
 * Load callsign from EEPROM into myCallsign[].
 * Sanitizes uninitialized EEPROM (0xFF bytes) by filling with spaces.
 * Must be called once from initSettings() before the display is used.
 */
void initCallsign(void);

/**
 * Draw callsign right-aligned at CALLSIGN_DISPLAY_RIGHT_X in the status bar.
 * Falls back to FIRMWARE_VERSION when myCallsign is all spaces.
 * Called only from drawStatusbar() — no additional screen refresh triggered.
 */
void drawCallsign(void);

/**
 * Interactive 6-character callsign entry screen.
 *   Rotate encoder  — cycle character at cursor position
 *   Short press     — advance cursor; on last position: save and exit
 *   Long press      — cancel without saving, return to setup menu
 * Called from doSetup2() in setup.cpp.
 */
void setupCallsign(void);

#endif /* _CALLSIGN_H_ */
