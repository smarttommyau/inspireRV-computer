# Firmware Templates

Templates are platform-specific firmware entry points, build rules, and
metadata used by the Firmware Manager.

## Included templates

- [ch32v003-basic](ch32v003-basic/) is a minimal, buildable CH32V003 starter
  with no specialized hardware or module integration.
- [inspire-matrix](inspire-matrix/) targets the Inspire Matrix 8x8 display.
- [inspire3d-risc-v](inspire3d-risc-v/) targets the Inspire3D display and
  CH32V003 board.

Each template's `template.c` is rendered by the Manager as `main.c` in the
generated project's `main_program/<template-name>/` directory.

## Authoring references

- [Template authoring guide](./GUIDE.md): directory structure, metadata,
  generated build contract, module integration, and validation workflow.
- [Directive reference](./DIRECTIVES.md): all supported values, loops,
  conditionals, and module/hardware directives.
- [Manager generation internals](../Manager_tool/GENERATION.md): automatic
  generation, file copying, selected module compilation, and build publishing.

Module metadata and source conventions are documented in
[modules/GUIDES.md](../modules/GUIDES.md).
