# Coding Space

Coding Space is the Inspire Matrix coding and program-running application
extracted from `inspireRV/User/main.c`. The source is compiled into the Inspire
Matrix firmware template. The module owns its opcode EEPROM layout and
save/load functions. The template provides shared app state, hardware input,
display output, generic EEPROM storage access, and the coding-page selector.
Loading a paint icon from a program is enabled when Painting Space is selected
as well.

Controls follow the original `inspireRV/User/main.c` behavior:

- Joy 1 loads an opcode save; Joy 3 saves the current 28-line program. Select
  page 0–7 and confirm with matrix button 8; cancel with button 15 or Joy 9.
- Joy 2 opens the shared brightness control.
- Joy 4 opens the coding workspace; buttons 4–7 select code page 1–4.
- Joy 5 runs the program at full speed; Joy 6 runs the simulation.
- Joy 7 restarts Coding Space; Joy 8 clears the current code page. Joy 9
  switches to Painting Space when that module is selected.
- In the workspace, tap matrix pixels to toggle opcode/value bits. The top
  row's buttons 4–7 select the active page.

Build the integrated firmware with `make` from this directory or directly with
`make -C template/inspire-matrix` from the repository root.
