# Inspire3D RISC-V Driver

> **FIXME: draft**

CH32V003-specific support for using the Inspire3D display hardware. The display
API itself lives in the separate [Inspire3D-display](../Inspire3D-display/)
driver.

## Files

- `driver.h`: CH32V003 EEPROM and button-reading driver.
- `buttons.h`: RISC-V board button ADC calibration.
- `colors.h`: Colors and helpers used by the Inspire3D display.
- `Emu/driver.h`: Host input/EEPROM simulation and WebSocket setup for the
  Inspire3D display emulator.

Define `WS2812B_EMULATOR_PORT` or `WS2812B_EMULATOR_HTML_PATH` before including
the emulator `driver.h` to customize its WebSocket port or display page.
