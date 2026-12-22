# Data Directory

> **FIXME: draft**

Shared application data based on `inspireRV/User/data`.

The Inspire3D button calibration and display color definitions are board
specific and live in [drivers/Inspire3D-risc-v/](../drivers/Inspire3D-risc-v/).
OLED font data
is kept with [drivers/SH1106/](../drivers/SH1106/).

## Files

- `buttons.h`: InspireRV button calibration and matrix button mapping.
- `colors.h`: InspireRV LED color palette and drawing helpers.
- `fonts.h`: InspireRV font glyphs and drawing helpers.
- `music.h`: Note frequencies and sound helpers.
