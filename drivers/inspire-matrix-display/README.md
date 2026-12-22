# Inspire Matrix Display Driver

> **FIXME: draft**

Driver for the Inspire Matrix 8×8 WS2812B display. Pixels are addressed in
row-major order and written in WS2812B GRB channel order. The hardware API is
declared in `matrix_display.h`; the matching browser emulator is in `Emu/`.

Firmware must compile `matrix_display.c` and provide CH32V003Fun headers plus
the shared WS2812B hardware driver. Emulator builds use the matching
`Emu/matrix_display.c` implementation and shared host WebSocket backend; the
display page is opened when the emulator driver initializes and receives 64
pixels on port 8001. Override `INSPIRE_MATRIX_DISPLAY_EMULATOR_PORT` and
`INSPIRE_MATRIX_DISPLAY_EMULATOR_HTML_PATH` when a different port or page
location is needed.
