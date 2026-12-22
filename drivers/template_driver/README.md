# New Driver

Minimal driver starter. It intentionally declares no API and includes no
hardware-specific headers. `Emu/template_driver.h` is the matching empty
emulator-side starter.

Copy this directory, rename it and the header, then add only the interface and
implementation needed for the hardware. Keep shared MCU or protocol support
in `drivers/Hardware/`. Add emulator behavior to `Emu/` only when emulation is
supported; add an `Emu/index.html` only if the emulator needs a browser UI.
