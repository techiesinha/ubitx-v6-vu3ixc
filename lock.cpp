/**
 * lock.cpp — PIN-based radio lock
 * See lock.h for the public interface and design notes.
 */

#include <Arduino.h>
#include <EEPROM.h>
#include "ubitx.h"    /* guiUpdate, checkCAT, active_delay, menuOn, btnDown */
#include "nano_gui.h" /* display functions, readTouch, scaleTouch, ts_point */

byte lockOn    = 0;
byte lockPinSet = 0;
static byte lockPin[4];

/* ---- Keypad layout ----------------------------------------------------- */
/*
 * Matches button positions in ubitx_ui.cpp keypad[].
 * value 0-9 = that digit; value 10 = CLR (backspace).
 *
 * Layout on screen:
 *   Row y=80  :  1   2   3   --  --
 *   Row y=120 :  4   5   6   0  CLR
 *   Row y=160 :  7   8   9   --  --
 */
struct LockKey { int x, y; byte value; };

static const PROGMEM struct LockKey lockKeys[] = {
  {   0,  80, 1}, { 64,  80, 2}, {128,  80, 3},
  {   0, 120, 4}, { 64, 120, 5}, {128, 120, 6}, {192, 120, 0}, {256, 120, 10},
  {   0, 160, 7}, { 64, 160, 8}, {128, 160, 9}
};

#define LOCK_KEY_COUNT 11
#define LOCK_KEY_W 60
#define LOCK_KEY_H 36

/* ---- Internal helpers -------------------------------------------------- */

static void drawLockKeypad() {
  displayText("1",   0,  80, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("2",  64,  80, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("3", 128,  80, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("4",   0, 120, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("5",  64, 120, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("6", 128, 120, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("0", 192, 120, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("CLR", 256, 120, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("7",   0, 160, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("8",  64, 160, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
  displayText("9", 128, 160, 60, 36, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
}

/*
 * Four PIN boxes centered on the 320 px display at y=42.
 * Each box: 60 × 36 px. Gap between boxes: 8 px.
 * Total width: 4*60 + 3*8 = 264 px. Left margin: (320-264)/2 = 28 px.
 * Box left edges: 28, 96, 164, 232.
 */
static void drawPinBoxes(byte *digits, byte count) {
  for (uint8_t i = 0; i < 4; i++) {
    char label[2] = { (i < count) ? '*' : '_', '\0' };
    unsigned int col = (i < count) ? DISPLAY_CYAN : DISPLAY_LIGHTGREY;
    displayText(label, 28 + (int)i * 68, 42, 60, 36, col, DISPLAY_NAVY, DISPLAY_WHITE);
  }
}

static bool pinMatches(byte *digits) {
  for (uint8_t i = 0; i < 4; i++) {
    if (digits[i] != lockPin[i])
      return false;
  }
  return true;
}

/*
 * Blocking touch loop — collects digits one at a time into 'out' until
 * *count reaches 4. CLR decrements count (backspace).
 *
 * allowCancel: when true, a press of the encoder button cancels and returns
 * false (used by setupLockPin() so the user can escape to the setup menu).
 * When false (used by runLockScreen()), the encoder button is ignored and
 * this function only returns when 4 digits have been entered.
 */
static bool collectPin(byte *out, byte *count, bool allowCancel) {
  while (*count < 4) {
    checkCAT();

    if (allowCancel && btnDown()) {
      while (btnDown())
        active_delay(10);
      active_delay(50);
      return false;
    }

    if (!readTouch())
      continue;
    while (readTouch())
      checkCAT();
    scaleTouch(&ts_point);

    int tx = ts_point.x;
    int ty = ts_point.y;

    for (uint8_t k = 0; k < LOCK_KEY_COUNT; k++) {
      struct LockKey lk;
      memcpy_P(&lk, lockKeys + k, sizeof(struct LockKey));
      if (tx > lk.x && tx < lk.x + LOCK_KEY_W &&
          ty > lk.y && ty < lk.y + LOCK_KEY_H) {
        if (lk.value == 10) {        /* CLR */
          if (*count > 0) {
            (*count)--;
            drawPinBoxes(out, *count);
          }
        } else {
          out[(*count)++] = lk.value;
          drawPinBoxes(out, *count);
        }
        break;
      }
    }
  }
  return true;
}

static void drawLockHeader(char *title) {
  displayFillrect(0, 0, 319, 239, DISPLAY_NAVY);
  displayText(title, 10, 8, 300, 30, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
}

/* ---- Public API -------------------------------------------------------- */

void initLock(void) {
  byte allValid = 1;
  for (uint8_t i = 0; i < 4; i++) {
    byte d = EEPROM.read(LOCK_PIN_EEPROM + i);
    if (d > 9) { allValid = 0; break; }
    lockPin[i] = d;
  }
  lockPinSet = allValid;

  byte state = EEPROM.read(LOCK_STATE_EEPROM);
  lockOn = (lockPinSet && state == 1) ? 1 : 0;
}

void runLockScreen(void) {
  byte entered[4];
  byte count = 0;

  drawLockHeader("LOCKED");
  drawPinBoxes(entered, 0);
  drawLockKeypad();

  while (1) {
    collectPin(entered, &count, false);  /* no cancel: radio stays locked */

    if (pinMatches(entered)) {
      lockOn = 0;
      EEPROM.write(LOCK_STATE_EEPROM, 0);
      guiUpdate();
      return;
    }

    displayText("WRONG PIN", 10, 8, 300, 30, DISPLAY_WHITE, DISPLAY_RED, DISPLAY_WHITE);
    active_delay(1000);
    displayText("LOCKED", 10, 8, 300, 30, DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_WHITE);
    count = 0;
    drawPinBoxes(entered, 0);
  }
}

void lockRadio(void) {
  lockOn = 1;
  EEPROM.write(LOCK_STATE_EEPROM, 1);
  runLockScreen();
}

void setupLockPin(void) {
  /*
   * Retry loop: on mismatch the user is dropped straight back to phase 1
   * without having to navigate the setup menu again. The encoder button
   * cancels at any point and returns to the setup menu.
   */
  while (1) {
    byte newPin[4];
    byte newCount = 0;

    /* Phase 1: enter new PIN. */
    drawLockHeader("New PIN");
    drawPinBoxes(newPin, 0);
    drawLockKeypad();
    if (!collectPin(newPin, &newCount, true))
      return;  /* cancelled — menuOn stays 2, doSetup2() redraws setup menu */

    /* Phase 2: confirm PIN. */
    byte confirm[4];
    byte confirmCount = 0;
    drawLockHeader("Confirm PIN");
    drawPinBoxes(confirm, 0);
    drawLockKeypad();
    if (!collectPin(confirm, &confirmCount, true))
      return;  /* cancelled */

    /* Compare */
    bool match = true;
    for (uint8_t i = 0; i < 4; i++) {
      if (newPin[i] != confirm[i]) { match = false; break; }
    }

    if (!match) {
      /* Show the error then loop back to phase 1 — no menu navigation needed. */
      displayText("MISMATCH", 10, 8, 300, 30, DISPLAY_WHITE, DISPLAY_RED, DISPLAY_WHITE);
      active_delay(1500);
      continue;
    }

    for (uint8_t i = 0; i < 4; i++) {
      EEPROM.write(LOCK_PIN_EEPROM + i, newPin[i]);
      lockPin[i] = newPin[i];
    }
    lockPinSet = 1;

    displayText("PIN SAVED", 10, 8, 300, 30, DISPLAY_WHITE, DISPLAY_DARKGREEN, DISPLAY_WHITE);
    active_delay(1500);
    menuOn = 0;  /* exit setup menu entirely after a successful PIN save */
    return;
  }
}
