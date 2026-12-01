/**
 * lock.h — PIN-based radio lock
 *
 * A 4-digit PIN prevents transmission when the radio is locked.
 * Locking is triggered by touching the callsign label in the status bar.
 * Unlocking requires the correct PIN on the lock screen.
 * Lock state persists across power cycles via EEPROM.
 *
 * EEPROM layout:
 *   LOCK_PIN_EEPROM   366-369  one byte per digit (values 0-9)
 *   LOCK_STATE_EEPROM 370      0 = unlocked, 1 = locked
 *
 * When no PIN has been configured (EEPROM uninitialized), lockPinSet == 0
 * and the callsign touch target is inactive — the radio cannot be locked
 * until a PIN is set via Setup -> Lock PIN...
 */

#ifndef _LOCK_H_
#define _LOCK_H_

#define LOCK_PIN_EEPROM    366
#define LOCK_STATE_EEPROM  370

/** 1 when the radio is locked, 0 when unlocked. */
extern byte lockOn;

/** 1 when a valid 4-digit PIN has been saved to EEPROM, 0 otherwise. */
extern byte lockPinSet;

/** Read LOCK_STATE and LOCK_PIN from EEPROM. Called from initSettings(). */
void initLock(void);

/**
 * Activate the lock: write lockOn=1 to EEPROM and show the lock screen.
 * Returns only after the correct PIN is entered.
 * Called from checkTouch() when the callsign label is tapped.
 */
void lockRadio(void);

/**
 * Blocking loop that shows the locked screen and waits for correct PIN.
 * Writes lockOn=0 to EEPROM and calls guiUpdate() on success.
 * Called from loop() when lockOn == 1 at boot.
 */
void runLockScreen(void);

/**
 * Interactive 4-digit PIN setup screen.
 * Prompts for a new PIN twice; saves to EEPROM when both entries match.
 * Called from doSetup2() in setup.cpp.
 */
void setupLockPin(void);

#endif /* _LOCK_H_ */
