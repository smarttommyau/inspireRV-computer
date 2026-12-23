# Firmware Manager

The Firmware Manager is a local browser UI for selecting a firmware template
and compatible modules, generating a project, and building its firmware image.
It is a project generator and build runner; it does not flash a connected board.

## Run the Manager

From the repository root in Linux or WSL:

```sh
make -C Manager_tool
./Manager_tool/manager_tool --root . --port 8765
```

Open the printed `http://127.0.0.1:8765/` address. The server binds to loopback
only. Stop it with Ctrl+C. `--root` may point to the repository root and
`--port` changes the listening port.

The Manager requires a POSIX environment (Linux or WSL), a C compiler and
Make. Firmware builds use the CH32V003 RISC-V toolchain configured by
`drivers/Hardware/ch32v003fun.mk`.

## Use the browser UI

1. Choose a project name. Names may contain letters, numbers, `_`, and `-`.
2. Choose a firmware template, or choose **No template** to build one
   firmware-capable module directly.
3. Select one or more modules. The list is filtered according to the selected
   template's declared hardware support.
4. Choose **Generate project**. Existing projects are preserved unless
   **Replace existing project with this name** is checked. Replacement is
   staged so the previous project can be restored if generation fails.
5. Choose **Build generated project**. The build log can be expanded after a
   success or failure. Failed builds do not replace a previously published
   `output.hex`.

Generated projects are written under
`firmware/project_codes/<project-name>/`. Successful builds publish
`firmware/build/<project-name>/output.hex`.

### Template and No template builds

- **Template project:** selected module code is incorporated into one template
  firmware build. Inspire Matrix and Inspire3D use generated `module_entry.c`
  wrappers to compile each full module source and rename its `main()` to a
  template-specific entry symbol. The generated template `main.c` dispatches
  to those linked entry points. Modules are not built as separate firmware
  images. The **CH32V003 Basic Firmware** template is a minimal starter with
  no module integration or specialized hardware requirements.
- **No template:** exactly one module with its own `TARGET := <module-name>`
  Makefile setting and a `main()` in its source is required. The module is
  built directly as the project firmware.

Template firmware builds produce `main.hex` under
`main_program/<template-name>/`; No template builds use the selected module's
Intel HEX output. Both are copied to `output.hex`.

## What the Manager automates

- Reads template and module metadata for display names, descriptions, authors,
  hardware requirements, and supported hardware.
- Filters modules whose `required_hardwares` are not supported by the selected
  template. It repeats this validation during generation.
- Adds modules declared as required by a template or another module, and
  collects their required hardware.
- Renders template text files, maps the source template `template.c` to
  generated `main.c`, and removes `.in` suffixes from other rendered files.
- Copies selected module sources, supported drivers, `data/`, and `Utils/`
  into the generated project.
- Writes Makefiles and a project README, runs `make`, captures its output, and
  publishes the resulting Intel HEX image as `output.hex`.

See the detailed references:

- [Generation and build internals](./GENERATION.md): generation sequence,
  generated layout, module integration, overwrite behavior, and troubleshooting.
- [Template authoring guide](../template/GUIDE.md): creating a template,
  metadata, build contract, and author workflow.
- [Template directive reference](../template/DIRECTIVES.md): supported
  placeholders, loops, and conditional blocks.
- [Module guide](../modules/GUIDES.md): module authoring and module metadata.

## Source layout

- `manager.c` serves the UI/catalog endpoints and coordinates generation.
- `template_engine.c` expands template directives.
- `project_builder.c` runs Make and publishes the firmware image.
- `manager_internal.h` contains shared types and declarations.

The Manager's behavior and generated file layout are described in
[GENERATION.md](./GENERATION.md).
