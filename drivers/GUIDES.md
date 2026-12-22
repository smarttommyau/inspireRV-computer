# How to Add New Hardware & Drivers

> **FIXME: draft**

## Introduction
This guide explains how to integrate a new hardware driver into the repository architecture.

## Step-by-Step Instructions

1. **Create Driver Directory**
   Start by copying [template_driver/](template_driver/) and rename it to
   `drivers/<HardwareName>/`. The starter header has no API or hardware
   behavior. Keep each distinct hardware component in its own directory.
   Keep board-specific drivers (for example `Inspire3D-risc-v/`) separate
   from reusable device/display drivers (for example `Inspire3D-display/`).

2. **Add Hardware Header Files**
   - Provide `<HardwareName>.h` or `driver.h` inside `drivers/<HardwareName>/`.
   - Reuse shared MCU/protocol implementations from `drivers/Hardware/` instead of copying them into device directories. Define customization macros before including a shared header.

3. **Create Emulator Directory (`Emu/`)**
   - The driver starter includes an empty `Emu/` header. Add emulator behavior there when desktop emulation is supported.
   - Add that hardware's own `index.html` only when the emulator has a browser interface. Do not combine unrelated hardware UIs into one page.
   - Initialize each selected hardware emulator once so it opens one page for that hardware. Reuse shared browser/WebSocket helpers from `drivers/Emulators/`; keep hardware-specific input mapping and page content in that hardware's `Emu/` directory.
   - The Inspire3D RISC-V emulator accepts `WS2812B_EMULATOR_PORT` and `WS2812B_EMULATOR_HTML_PATH` definitions before including its emulator driver. Make the display page's WebSocket URL match the configured port.

4. **Document the Driver**
   - Add a `README.md` inside `drivers/<HardwareName>/` describing pin connections, registers, and usage.

5. **Register in `metadata.json` for Modules**
   - Include your new hardware define name in module `metadata.json` files under `required_hardwares` or `applicable_hardwares`.
