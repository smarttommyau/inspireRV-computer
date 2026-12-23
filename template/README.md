# Firmware Templates

> **FIXME: draft**

Platform-specific firmware starters live here. Each subdirectory contains a
`template.c` source template and `metadata.json` describing the hardware target.
The Manager renders it as `main.c` in generated projects.

- [inspire-matrix](inspire-matrix/) is the starter for the 8×8 matrix
  platform and requires the [InspireRV-computer](../drivers/InspireRV-computer/)
  input hardware and [inspire-matrix-display](../drivers/inspire-matrix-display/).
- [inspire3d-risc-v](inspire3d-risc-v/) is the starter for the CH32V003
  Inspire3D platform.

The Inspire Matrix template includes a buildable firmware source. The Manager
uses each module's `required_hardwares` and the template's supported hardware
to determine which modules can be selected. Painting Space and Coding Space
are optional selections rather than forced template dependencies. The
Inspire3D template includes a starter source and Makefile.
