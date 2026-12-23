# Painting Space

Painting Space is the Inspire Matrix painting application extracted from
`inspireRV/User/main.c`. The source is compiled into the Inspire Matrix
firmware template. The module owns its paint/icon EEPROM layout, save/load
helpers, color palette selection, bucket-fill behavior, and paint-page
save/load selection. Palette controls adjust individual RGB channels, while
bucket fill lets the user choose a fill color and a connected region. The
template provides shared app state, hardware input, display output, brightness
control, and generic EEPROM storage access.

Controls match the original `inspireRV/User/main.c` flow:

- Joy 1 loads a paint page; Joy 3 saves one. Select a page with matrix buttons
  0–7, then confirm with button 8 or cancel with button 15 / Joy 9.
- Joy 4 chooses the foreground color; Joy 6 chooses the background color.
  In the palette, Joy 1–3 increase red/green/blue and Joy 4–6 decrease them.
  Select a matrix button to accept a color, or press Joy 9 to cancel.
- Joy 8 starts bucket fill: choose a fill color, then select the connected
  region's starting pixel. Joy 9 cancels either selection.
- Joy 2 opens the brightness bar. Select a level with buttons 8–15; button 0
  or Joy 9 exits.

Build the integrated firmware with `make` from this directory or directly with
`make -C template/inspire-matrix` from the repository root.
