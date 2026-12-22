# Coding Space

Coding Space is the Inspire Matrix coding and program-running application
extracted from `inspireRV/User/main.c`. The source is compiled into the Inspire
Matrix firmware template, which retains shared app state, button handling, and
EEPROM save/load helpers.

Build the integrated firmware with `make` from this directory or directly with
`make -C template/inspire-matrix` from the repository root.
