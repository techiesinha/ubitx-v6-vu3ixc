/**
 * callsign.cpp — Operator callsign storage and display
 *
 * See callsign.h for the public interface and design notes.
 */

#include <Arduino.h>
#include <EEPROM.h>
#include "ubitx.h"     /* active_delay, btnDown, enc_read, menuOn, c[] */
#include "nano_gui.h"  /* displayText, displayRawText, displayTextExtent, displayDialog */
#include "locale_en.h"

/* ---- Global callsign buffer -------------------------------------------- */

/** Defined here; declared extern in callsign.h. */
char myCallsign[CALLSIGN_LENGTH + 1];

int callsignTouchX = 0;
int callsignTouchW = 0;

/* ---- Internal constants ------------------------------------------------- */

/** Characters the user can cycle through for each callsign position.
 *  Space first so an unused position starts at ' '. */
static const char CALLSIGN_CHAR_SET[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

/** Length of the character set, excluding the null terminator. */
static const uint8_t CALLSIGN_CHAR_SET_LEN = sizeof(CALLSIGN_CHAR_SET) - 1;

/* ---- Internal helpers --------------------------------------------------- */

/** Returns true when every character of myCallsign is a space (callsign unset). */
static bool callsignIsEmpty(void) {
  for (uint8_t pos = 0; pos < CALLSIGN_LENGTH; pos++) {
    if (myCallsign[pos] != ' ')
      return false;
  }
  return true;
}

/** Returns the left-edge x pixel of character box at boxIndex (0–5). */
static int callsignBoxX(uint8_t boxIndex) {
  return CALLSIGN_BOX_LEFT_MARGIN + boxIndex * (CALLSIGN_BOX_WIDTH + CALLSIGN_BOX_GAP);
}

/**
 * Draws all 6 character boxes for the callsign input dialog.
 * The box at cursorPosition is highlighted in CYAN; all others are WHITE.
 */
static void drawCallsignBoxes(char *callsignBuffer, uint8_t cursorPosition) {
  for (uint8_t boxIndex = 0; boxIndex < CALLSIGN_LENGTH; boxIndex++) {
    int boxX = callsignBoxX(boxIndex);
    unsigned int borderColor = (boxIndex == cursorPosition) ? DISPLAY_CYAN : DISPLAY_WHITE;
    char charStr[2] = { callsignBuffer[boxIndex], '\0' };
    displayText(charStr, boxX, CALLSIGN_BOX_Y,
                CALLSIGN_BOX_WIDTH, CALLSIGN_BOX_HEIGHT,
                DISPLAY_WHITE, DISPLAY_NAVY, borderColor);
  }
}

/* ---- Public functions --------------------------------------------------- */

void initCallsign(void) {
  for (uint8_t pos = 0; pos < CALLSIGN_LENGTH; pos++) {
    byte storedByte = EEPROM.read(CALLSIGN_EEPROM_ADDR + pos);
    /* Uninitialized EEPROM reads 0xFF; replace with space. */
    myCallsign[pos] = (storedByte == 0xFF) ? ' ' : (char)storedByte;
  }
  myCallsign[CALLSIGN_LENGTH] = '\0';
}

void drawCallsign(void) {
  char *textToDisplay;

  if (callsignIsEmpty()) {
    /* Copy version string into global buffer c[] to avoid passing a
     * const-char-pointer to displayRawText which expects char*. */
    strcpy(c, FIRMWARE_VERSION);
    textToDisplay = c;
  } else {
    textToDisplay = myCallsign;
  }

  int textWidth = displayTextExtent(textToDisplay);
  int textX     = CALLSIGN_DISPLAY_RIGHT_X - textWidth;

  /* Store touch target (left edge and width of the 2 px border around the text). */
  callsignTouchX = textX - 2;
  callsignTouchW = textWidth + 4;

  /* Background NAVY matches the fill done by drawCWStatus() — no extra screen refresh. */
  displayRawText(textToDisplay, textX, 210, DISPLAY_LIGHTGREY, DISPLAY_NAVY);

  /* Border makes the callsign visually tappable. Only shown when a PIN is set. */
  if (lockPinSet)
    displayRect(callsignTouchX, 209, callsignTouchW, 20, DISPLAY_LIGHTGREY);
}

void setupCallsign(void) {
  char workingCallsign[CALLSIGN_LENGTH + 1];
  uint8_t cursorPosition = 0;

  /* Start from the currently saved callsign so the user edits incrementally. */
  memcpy(workingCallsign, myCallsign, CALLSIGN_LENGTH);
  workingCallsign[CALLSIGN_LENGTH] = '\0';

  displayDialog(STR_DLG_SET_CALLSIGN, STR_INSTR_CALLSIGN);
  drawCallsignBoxes(workingCallsign, cursorPosition);

  /* Consume the button press that opened this dialog before entering the loop. */
  while (btnDown())
    active_delay(50);
  active_delay(50);

  while (true) {
    int encoderDelta = enc_read();

    if (encoderDelta != 0) {
      /* Find the index of the current character in the character set. */
      uint8_t charIndex = 0;
      for (uint8_t charSetPos = 0; charSetPos < CALLSIGN_CHAR_SET_LEN; charSetPos++) {
        if (CALLSIGN_CHAR_SET[charSetPos] == workingCallsign[cursorPosition]) {
          charIndex = charSetPos;
          break;
        }
      }

      /* Advance or retreat in the character set, wrapping around. */
      int newIndex = (int)charIndex + encoderDelta;
      newIndex = newIndex % (int)CALLSIGN_CHAR_SET_LEN;
      if (newIndex < 0)
        newIndex += CALLSIGN_CHAR_SET_LEN;
      workingCallsign[cursorPosition] = CALLSIGN_CHAR_SET[newIndex];

      /* Redraw only the active box — no full-screen refresh needed. */
      char charStr[2] = { workingCallsign[cursorPosition], '\0' };
      displayText(charStr, callsignBoxX(cursorPosition), CALLSIGN_BOX_Y,
                  CALLSIGN_BOX_WIDTH, CALLSIGN_BOX_HEIGHT,
                  DISPLAY_WHITE, DISPLAY_NAVY, DISPLAY_CYAN);
    }

    if (!btnDown()) {
      active_delay(10);
      continue;
    }

    /* Button is down — time the hold to distinguish short vs long press. */
    unsigned long pressStartMs = millis();
    while (btnDown())
      active_delay(10);
    unsigned long holdDurationMs = millis() - pressStartMs;

    if (holdDurationMs >= CALLSIGN_CANCEL_HOLD_MS) {
      /* Long press — cancel without saving.
       * menuOn stays at 2 so doSetup2() redraws the setup menu on return. */
      return;
    }

    /* Short press — advance cursor to the next position. */
    if (cursorPosition < CALLSIGN_LENGTH - 1) {
      cursorPosition++;
      drawCallsignBoxes(workingCallsign, cursorPosition);
    } else {
      /* Last position: save to EEPROM and return to main screen. */
      memcpy(myCallsign, workingCallsign, CALLSIGN_LENGTH);
      myCallsign[CALLSIGN_LENGTH] = '\0';

      for (uint8_t pos = 0; pos < CALLSIGN_LENGTH; pos++)
        EEPROM.write(CALLSIGN_EEPROM_ADDR + pos, (byte)myCallsign[pos]);

      /* Setting menuOn to 0 causes doSetup2() to exit its loop and call
       * guiUpdate(), which redraws the main screen and calls drawCallsign()
       * via drawStatusbar() — displaying the newly saved callsign. */
      menuOn = 0;
      return;
    }
  }
}
