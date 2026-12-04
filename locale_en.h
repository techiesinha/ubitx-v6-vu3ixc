#pragma once

/* =====================================================================
 * locale_en.h — All user-visible strings for the English locale.
 *
 * Zero flash/SRAM overhead: each entry is a preprocessor #define.
 * Identical expansions at different call sites are merged by the linker
 * into a single copy in flash.
 *
 * Naming conventions:
 *   BTN_* — main-screen button labels
 *   KEY_* — numeric keypad labels
 *   MNU_* — setup-menu item labels (no trailing "...")
 *   STR_* — all other UI strings
 * ===================================================================== */

/* ---- Main-screen button labels (alphabetical) ------------------------- */
#define BTN_10M   "10"
#define BTN_15M   "15"
#define BTN_17M   "17"
#define BTN_20M   "20"
#define BTN_30M   "30"
#define BTN_40M   "40"
#define BTN_80M   "80"
#define BTN_CW    "CW"
#define BTN_FRQ   "FRQ"
#define BTN_LSB   "LSB"
#define BTN_RIT   "RIT"
#define BTN_SPL   "SPL"
#define BTN_TON   "TON"
#define BTN_USB   "USB"
#define BTN_VFOA  "VFOA"
#define BTN_VFOB  "VFOB"
#define BTN_WPM   "WPM"

/* ---- Numeric keypad labels -------------------------------------------- */
#define KEY_BACK    "<-"
#define KEY_CANCEL  "Can"
#define KEY_OK      "OK"

/* ---- Setup-menu item labels ------------------------------------------- */
#define MNU_CALLSIGN  "Callsign"
#define MNU_CW_DELAY  "CW Delay"
#define MNU_CW_KEYER  "CW Keyer"
#define MNU_EXIT      "Exit"
#define MNU_SET_BFO   "Set BFO"
#define MNU_SET_FREQ  "Set Freq"
#define MNU_SETUP     "Setup"
#define MNU_TOUCH     "Touch Screen"

/* ---- Dialog titles ---------------------------------------------------- */
/* MNU_SET_BFO is reused — dialog title matches the menu item exactly.    */
#define STR_DLG_SET_CALLSIGN  "Set Callsign"
#define STR_DLG_SET_CW_DELAY  "Set CW T/R Delay"
#define STR_DLG_SET_CW_KEYER  "Set CW Keyer"
#define STR_DLG_SET_FREQ      "Set Frequency"

/* ---- Dialog instruction lines ----------------------------------------- */
#define STR_INSTR_CALLSIGN   "Press=Next Hold=Exit"
#define STR_INSTR_TUNE_SAVE  "Press TUNE to Save"

/* ---- CW / keyer strings ----------------------------------------------- */
#define STR_CW_PREFIX  "CW: "
#define STR_CW_TONE    "CW Tone:"
#define STR_FAST_TUNE  "Fast tune"
#define STR_HAND_KEY   "< Hand Key >"
#define STR_HZ         "hz"
#define STR_IAMBIC_A   "< Iambic A >"
#define STR_IAMBIC_B   "< Iambic B >"
#define STR_WPM        " WPM"
#define STR_WPM_COMMA  "wpm,"

/* ---- Frequency setup helper text -------------------------------------- */
#define STR_HAVE_SIGNAL   "You should have a"
#define STR_ROTATE_ZBEAT  "Rotate to zerobeat"
#define STR_SIGNAL_AT     "signal exactly at "

/* ---- Status / TX indicator -------------------------------------------- */
#define STR_TX  "TX"

/* ---- Touch calibration ------------------------------------------------ */
#define STR_TOUCH_CALIB  "Click on the cross"

/* ---- Units / suffixes ------------------------------------------------- */
#define STR_KHZ   " KHz"
#define STR_MSEC  " msec"

/* ---- Lock feature ----------------------------------------------------- */
/* KEY_LOC removed — lock now uses "#" and "*" keypad buttons directly. */
