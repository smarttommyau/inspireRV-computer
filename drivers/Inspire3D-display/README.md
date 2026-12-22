# Inspire3D Display Driver

> **FIXME: draft**

## Overview
Hardware and emulator display APIs for the Inspire3D 3D matrix. Board-specific
input, EEPROM, and calibration code lives separately in
[Inspire3D-risc-v](../Inspire3D-risc-v/).

## Files
- `inspire3d_display.h`: 3D matrix display driving algorithms.
- `../Hardware/ws2812b_simple.h`: Shared low-level WS2812B timing driver. The
  display header opts into its implementation with `WS2812BSIMPLE_IMPLEMENTATION`
  before including it.
- `Emu/`:
  - `inspire3d_display.h`: Emulator 3D display rendering engine.
  - `index.html`: Web-based 3D LED matrix renderer and interactive control panel.

The board-specific emulator driver initializes the WebSocket server and opens
this page once per process. Configure its port/page with
`WS2812B_EMULATOR_PORT` and `WS2812B_EMULATOR_HTML_PATH` before including
`Inspire3D-risc-v/Emu/driver.h`.
