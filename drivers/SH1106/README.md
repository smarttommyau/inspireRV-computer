# SH1106 OLED Driver

> **FIXME: draft**

This directory contains the SH1106 I2C OLED display driver and its font data.
It is a separate hardware driver from the servo motor driver.

- `SH1106_oled_i2c.h`: CH32V003 I2C display implementation.
- `oled_font.h`: glyph data included by the OLED driver when text support is enabled.
- `Emu/SH1106_oled_i2c.h`: host-side stub.

The web emulator is not implemented yet; add its own `Emu/index.html` when it is.
