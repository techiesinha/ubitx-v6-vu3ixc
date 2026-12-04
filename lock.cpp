/**
 * lock.cpp — PIN-based radio lock implementation.
 * See lock.h for the public interface and removal instructions.
 */

#include <Arduino.h>
#include <EEPROM.h>
#include "ubitx.h"
#include "nano_gui.h"
#include "locale_en.h"

/* ---- Globals ----------------------------------------------------------- */

byte lockOn  = 0;

static byte lockPin[4];   /* stored digits, each 0-9 */

/* ---- EEPROM helpers ---------------------------------------------------- */

void initLock(void) {
  bool needsInit = false;
  for (uint8_t i = 0; i < 4; i++) {
    lockPin[i] = EEPROM.read(LOCK_PIN_EEPROM + i);
    if (lockPin[i] > 9) needsInit = true;
  }
  if (needsInit) {
    memset(lockPin, 0, 4);
    for (uint8_t i = 0; i < 4; i++)
      EEPROM.write(LOCK_PIN_EEPROM + i, 0);
  }

  byte state = EEPROM.read(LOCK_STATE_EEPROM);
  if (state == 1) {
    lockOn = 1;
  } else {
    lockOn = 0;
    if (state == 0xFF)
      EEPROM.write(LOCK_STATE_EEPROM, 0);
  }
}

void lockRadio(void) {
  lockOn = 1;
  EEPROM.write(LOCK_STATE_EEPROM, 1);
}

void lockUnlock(void) {
  lockOn = 0;
  EEPROM.write(LOCK_STATE_EEPROM, 0);
}

bool lockCheckPin(const byte *digits) {
  for (uint8_t i = 0; i < 4; i++)
    if (digits[i] != lockPin[i]) return false;
  return true;
}

void lockSavePin(const byte *digits) {
  for (uint8_t i = 0; i < 4; i++) {
    lockPin[i] = digits[i];
    EEPROM.write(LOCK_PIN_EEPROM + i, digits[i]);
  }
}

/* ---- Display ----------------------------------------------------------- */

void drawLockOverlay(void) {
  displayRect(LOCK_CALLSIGN_X, LOCK_CALLSIGN_Y,
              LOCK_CALLSIGN_W, LOCK_CALLSIGN_H, DISPLAY_DARKGREY);
  if (lockOn)
    displayRawText("L", LOCK_CALLSIGN_X - 14, 210, DISPLAY_RED, DISPLAY_NAVY);
}

/* ---- Touch handlers ---------------------------------------------------- */

/* enterFreq() is in ubitx_ui.cpp; lockOn=1 at call time puts it in unlock mode. */
void enterFreq(void);

void checkLockTouch(void) {
  if (!readTouch()) return;
  while (readTouch()) checkCAT();
  scaleTouch(&ts_point);

  if (ts_point.x >= LOCK_CALLSIGN_X &&
      ts_point.x <  LOCK_CALLSIGN_X + LOCK_CALLSIGN_W &&
      ts_point.y >= LOCK_CALLSIGN_Y &&
      ts_point.y <  LOCK_CALLSIGN_Y + LOCK_CALLSIGN_H) {
    enterFreq();
  }
}

void lockHandleCallsignTap(int16_t x, int16_t y) {
  if (x >= LOCK_CALLSIGN_X &&
      x <  LOCK_CALLSIGN_X + LOCK_CALLSIGN_W &&
      y >= LOCK_CALLSIGN_Y &&
      y <  LOCK_CALLSIGN_Y + LOCK_CALLSIGN_H) {
    lockRadio();
    guiUpdate();
  }
}
