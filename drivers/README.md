# Drivers Directory

> **FIXME: draft**

## Overview
This directory contains all hardware and emulator drivers for the InspireRV ecosystem.

## Guidelines & Caution
- **Adding New Drivers:** Users and contributors are encouraged to add new drivers in dedicated subdirectories (e.g. `drivers/DriverName/`).
- **Modifying Existing Drivers:** Refrain from modifying existing production drivers unless fixing critical hardware bugs or driver compatibility issues.
- **Driver Structure:** Each hardware has its own directory (for example `Inspire3D-display/`, `Inspire3D-risc-v/`, `inspire-matrix-display/`, `InspireTree/`, `Servo/`, and `SH1106/`). Keep device/display APIs separate from board-specific drivers, and do not combine unrelated hardware.
- **Shared Implementations:** Reusable MCU/protocol implementations belong under `Hardware/`; reusable host-emulator support belongs under `Emulators/`.
- **Emulator Pages:** Each implemented hardware emulator owns its own `Emu/index.html`. Initialize each selected hardware emulator once so it opens that page once; an unimplemented emulator has no page until its backend exists.

For step-by-step driver creation instructions, see [GUIDES.md](GUIDES.md).
Start a new hardware driver by copying [template_driver/](template_driver/).
