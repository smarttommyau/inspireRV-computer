# Creating a Module or Game

> **FIXME: draft**

## Module contents

Create `modules/<module_name>/` with:

- A C source file whose basename matches the module directory.
- `Makefile`; add `Makefile-emulator` for standalone host-emulated modules.
- `metadata.json` for future Manager tool integration.
- `README.md` describing purpose, hardware, and controls.

Use the platform-specific starters under [template/](../template/) as a
starting point. Keep hardware access in the existing driver APIs; do not copy
driver implementations into modules. Platform configuration belongs in the
firmware template when a module is integrated into one.

For applications integrated into an existing firmware template, keep only
the app-specific source in the module and use its `Makefile` to build the
complete template. Share platform state and services through a template-owned
interface instead of duplicating the template's app picker or hardware setup.

## Build

Run commands from the repository root:

```sh
make -C modules/pong
make -C modules/pong emulator
make -C modules/pong clean
```

The default target builds a CH32V003 `.bin` using the RISC-V toolchain configured
by [drivers/Hardware/ch32v003fun.mk](../drivers/Hardware/ch32v003fun.mk).
`emulator` builds a host executable from the shared emulator backend and the
module source. Run the emulator executable from its module directory so its
web-based hardware view can connect to the backend.

## Metadata

Use JSON with these fields:

```json
{
  "name": "My Module",
  "description": "What the module does.",
  "type": "module",
  "author": "Author name",
  "required_hardwares": ["Inspire3D-display", "Inspire3D-risc-v"],
  "applicable_hardwares": {}
}
```

`type` is `tests`, `game`, or `module`. `required_hardwares` lists the driver
directories required to build and run the module. Device/display APIs and
board-specific implementations may be separate required entries. Use `applicable_hardwares`
for optional feature defines, with each entry containing `def_name` and `desc`.
