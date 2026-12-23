# Painting Space

Painting Space is the Inspire Matrix painting application extracted from
`inspireRV/User/main.c`. The source is compiled into the Inspire Matrix
firmware template. The module owns its paint/icon EEPROM layout, save/load
helpers, color palette selection, and bucket-fill behavior. The template
provides shared app state, hardware input, display output, and generic EEPROM
storage access.

Build the integrated firmware with `make` from this directory or directly with
`make -C template/inspire-matrix` from the repository root.
