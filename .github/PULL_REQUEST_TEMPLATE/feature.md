## Summary
<!-- One line: what this PR adds -->

## Feature
<!-- What can the user do now that they could not do before? -->

### User interaction
<!-- How does the user activate or use this feature? (menu path, button press, encoder, etc.) -->

## Implementation
<!-- Which files were added or changed and why -->

| File | Change |
|------|--------|
|      |        |

### EEPROM impact (Optional)
<!-- If new settings are stored: list addresses used and confirm no overlap with existing layout -->
- New addresses:
- Next free address after this PR:

### Display / performance impact
<!-- Does this add any new screen refresh or guiUpdate() calls? If so, justify. -->

## Evidence (Optional)
<!-- Photo of the LCD or serial output showing the feature in action -->

## Testing
- Radio:
- Steps performed:
- Result:

## Checklist
- [ ] New code is in its own file where possible, not patched into existing files
- [ ] No magic numbers — named `#define` constants used
- [ ] No additional `guiUpdate()` or screen-clear calls added
- [ ] EEPROM addresses do not overlap with existing layout
- [ ] Tested on radio
- [ ] README updated (New Features section)
