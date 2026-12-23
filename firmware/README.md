# Firmware

> **FIXME: draft**

This directory contains generated firmware projects and the Mount River IDE
project location.

- [`project_codes/`](project_codes/README.md): self-contained projects produced
  by [Manager_tool](../Manager_tool/README.md). Generated project files can be
  built directly with their Makefile. You could optimize up on this project code, to optimize space or stuff. And call make can also generate the firmware.
- [`build/`](build/README.md): stores each generated project's firmware image
  at `<project-name>/output.hex`.
- [`mount_river_prj/`](mount_river_prj/README.md): reserved for the Mount River
  IDE project structure. Do not edit the firmware root README as a generated
  project file; it documents this layout.

Do not overwrite or replace this README when generating a project. Generation
is confined to a new child directory of `project_codes/`.
