/**
 * lock.h — PIN-based radio lock via the FRQ keypad Loc button.
 *
 * EEPROM layout (follows callsign at 360-365):
 *   366-369  4 PIN digits (one byte each, value 0-9)
 *   370      lock state   (0 = unlocked, 1 = locked)
 *
 * Default PIN is 0000 on first boot (written if EEPROM uninitialized).
 *
 * Usage:
 *   - Lock    : tap the callsign / version area in the status bar
 *   - Unlock  : tap callsign area → FRQ keypad opens → enter PIN → OK
 *   - Set PIN : while unlocked, FRQ → Loc → enter 4 digits → OK
 *
 * To remove this feature:
 *   1. Delete lock.h and lock.cpp
 *   2. Remove `#include "lock.h"` from ubitx.h
 *   3. Remove `initLock()` call from initSettings() in ubitx-v6-vu3ixc.ino
 *   4. Remove the `if (lockOn)` gate at the top of loop()
 *   5. Remove `lockHandleCallsignTap()` call from checkTouch() in ubitx_ui.cpp
 *   6. Remove `drawLockOverlay()` call from drawCallsign() in callsign.cpp
 *   7. Restore keypad[] indices 3 and 13 to {"",""} in ubitx_ui.cpp; remove lock-tagged branches from enterFreq()
 */

#pragma once

#include <Arduino.h>

/* ---- EEPROM addresses -------------------------------------------------- */

#define LOCK_PIN_EEPROM    366   /* 4 bytes, digits 0-9 */
#define LOCK_STATE_EEPROM  370   /* 1 byte,  0=unlocked 1=locked */

/* ---- Status-bar touch target ------------------------------------------- */

#define LOCK_CALLSIGN_X    180   /* left edge of callsign tap area */
#define LOCK_CALLSIGN_Y    201   /* top of status bar              */
#define LOCK_CALLSIGN_W    140   /* width  (180..319)              */
#define LOCK_CALLSIGN_H     38   /* height (201..238)              */

/* ---- Global ------------------------------------------------------------ */

extern byte lockOn;   /* 1 while the radio is locked */

/* ---- Public API -------------------------------------------------------- */

/** Load PIN and lock state from EEPROM. Call once from initSettings(). */
void initLock(void);

/** Lock the radio: set lockOn=1, write state to EEPROM. */
void lockRadio(void);

/** Clear lockOn=0, write state to EEPROM. */
void lockUnlock(void);

/**
 * Compare four digit bytes (each 0-9) against the stored PIN.
 * Returns true if they match.
 */
bool lockCheckPin(const byte *digits);

/**
 * Save four digit bytes as the new PIN.
 * Writes to EEPROM and updates the in-memory copy.
 */
void lockSavePin(const byte *digits);

/**
 * Draw the callsign-area border and the "L" locked indicator.
 * Called from drawCallsign() in callsign.cpp.
 */
void drawLockOverlay(void);

/**
 * Touch handler used while locked (called from loop() only when lockOn=1).
 * Watches the callsign touch target; on tap opens enterFreq() which
 * auto-starts in locMode because lockOn=1.
 */
void checkLockTouch(void);

/**
 * Called from checkTouch() in ubitx_ui.cpp after the btn_set scan.
 * If the tap landed in the callsign area and radio is unlocked, locks it.
 */
void lockHandleCallsignTap(int16_t x, int16_t y);
