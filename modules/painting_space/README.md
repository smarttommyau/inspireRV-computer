# Painting Space

Painting Space is the Inspire Matrix painting application extracted from
`inspireRV/User/main.c`. The source is compiled into the Inspire Matrix
firmware template, which supplies the shared app state, button handling,
palette, brightness, fill, and EEPROM save/load helpers.

Build the integrated firmware with `make` from this directory or directly with
`make -C template/inspire-matrix` from the repository root.
