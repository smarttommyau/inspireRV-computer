# I2C OLED Display Test

> **FIXME: draft**

Initializes an SH1106 OLED over I2C and displays “Hello World!” as a hardware
smoke test. The OLED address, dimensions, and controller settings are in
`funconfig.h`.

Build the CH32V003 firmware with `make` from this directory. The emulator
backend is not implemented; this is a hardware-only test module.
