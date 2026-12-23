# InspireRV-computer Driver

> **FIXME: draft**

## Overview
Hardware driver and emulator header for InspireRV-computer system.

## Files
- `driver.h`: Hardware driver definitions, ADC pin reading, and joypad calibration.
- WS2812B signal generation is shared from `drivers/Hardware/ws2812b_simple.h`.
- `Emu/`:
  - `driver.h`: Emulator headers for web simulation.
  - `index.html`: Web interface for InspireRV-computer emulator.


## Some Pins info
- R0 -> PC6
- R1 -> PC7
- L0 -> PC5
- L1 -> PA1
- A  -> PD0
- B  -> PD1