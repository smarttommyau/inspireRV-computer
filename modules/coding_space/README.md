# Coding Space

Coding Space is the Inspire Matrix coding and program-running application
extracted from `inspireRV/User/main.c`. The source is compiled into the Inspire
Matrix firmware template. The module owns its opcode EEPROM layout and
save/load functions. The template provides shared app state, hardware input,
display output, and generic EEPROM storage access. Loading a paint icon from a
program is enabled when Painting Space is selected as well.

Build the integrated firmware with `make` from this directory or directly with
`make -C template/inspire-matrix` from the repository root.
