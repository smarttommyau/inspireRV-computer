# Manager Generation and Build Internals

This document describes what the Firmware Manager does automatically and how
generated projects are laid out. For using the browser UI, see
[README.md](./README.md). For writing the source template and its directives,
see the [template authoring guide](../template/GUIDE.md) and
[directive reference](../template/DIRECTIVES.md).

## Generation flow

When the UI submits a project, the Manager performs these steps:

1. **Validate the request.** The project and template identifiers must be safe
   directory names. A template project must select a known template. A
   **No template** project must select exactly one module that has a matching
   `TARGET := <module-name>` in its Makefile and a `main()` in its source.
2. **Resolve module requirements.** Start with the submitted modules, add
   `required_modules` from the template and modules, then repeat until no new
   modules are added. Validate that each module's required hardware is
   provided by the template or its `applicable_hardwares`.
3. **Collect hardware.** Combine template and selected-module
   `required_hardwares`. Optional/applied hardware is also validated when
   supplied. The current browser UI does not expose a separate optional
   hardware picker.
4. **Stage the project.** Create a temporary project directory next to the
   destination. The Manager renders/copies files into the temporary tree rather
   than modifying the existing project in place.
5. **Install the result.** If replacement was requested, rename the current
   project to a temporary backup, install the new directory, then remove the
   backup. If installation fails, the Manager attempts to restore the previous
   directory. Without replacement enabled, an existing project is left intact
   and generation fails with an explanatory error.

## What is copied and rendered

For template projects, the generated layout is:

```text
firmware/project_codes/<project>/
├── Makefile
├── README.md
├── main_program/
│   └── <template-name>/
│       ├── main.c
│       ├── Makefile
│       ├── selected_modules.h
│       ├── selected_modules.mk
│       └── other template files
├── modules/
│   └── <selected-module>/
│       ├── <selected-module>.c
│       ├── headers and module-specific files
│       └── module_entry.c   # generated for wrapper-based templates
├── drivers/
├── data/
└── Utils/
```

The source template in the repository is named `template.c`; generation writes
that file as `main.c` under `main_program/<template-name>/`. Other text files
in a template are passed through the template renderer. Any filename ending
in `.in` is emitted without that suffix (for example,
`selected_modules.mk.in` becomes `selected_modules.mk`). Binary files are
copied unchanged.

The Manager copies the selected template, selected module directories,
required/applied driver directories, and shared `data/` and `Utils/`
directories. `drivers/Hardware` and `drivers/Emulators` are included in every
generated project; additional drivers come from collected hardware
requirements.

## How selected modules are incorporated

### Inspire Matrix and Inspire3D

For each selected module, the Manager writes this wrapper in its copied
module directory:

```c
#define TEMPLATE_NAME <template-specific-name>
#if __has_include("funconfig.h")
#include "funconfig.h"
#endif
#define main <template-specific-entry-symbol>
#include "<module-name>.c"
#undef main
```

This compiles the module's full source in one translation unit. Its local
configuration, globals, static helpers, and entry function are therefore
compiled together. The renamed entry function is linked into the same firmware
as `main.c`; the wrapper defines `TEMPLATE_NAME` so module code can distinguish
template builds from standalone builds, and the template declares and calls
the entry function. A generated header containing the module's function body
is neither created nor needed.

`selected_modules.mk.in` adds each wrapper to
`ADDITIONAL_C_FILES` and provides a `MODULE_HAS_<name>` compiler define.
`selected_modules.h.in` emits the selected-module count, order, and selection
defines. Inspire Matrix uses `<module-name>_main()` entry symbols. Inspire3D
uses `module_<module-name>_main()` so names such as `3dpaint` produce valid C
identifiers. The template's UI dispatch order matches the order in these
generated files.

For Inspire3D, module-local display initialization is retained in each
module's entry function, while shared system, ADC, I2C, and WS2812 setup remains
in the template. The driver/display header helpers use internal-linkage inline
definitions so including them in multiple module wrappers does not create
duplicate linker symbols. The shared I2C and WS2812 implementations are emitted
by the template rather than each selected module. As with other firmware
targets, a selected combination must fit the MCU's flash and RAM; a valid
selection can still fail at link time when it exceeds those limits.

## Build and artifact publication

The generated project root Makefile delegates to
`main_program/<template-name>/` for a template project. That template's Makefile
uses `TARGET := main`, so the toolchain produces `main.elf`, `main.bin`,
`main.hex`, and related listing/map files. The root build does not invoke each
selected template module's standalone firmware target.

For **No template**, the generated root Makefile delegates to the selected
module directory and uses the module's own target.

When **Build generated project** is requested, the Manager runs `make` in the
generated project directory, captures stdout and stderr, verifies the expected
image exists, then copies it through a temporary file to
`firmware/build/<project>/output.hex`. The final rename publishes the image
atomically. If Make fails, the image is missing, or copying fails, the
previously published `output.hex` is not replaced.

The browser displays captured Make output for both successful and failed
builds. Logs are bounded to roughly 6 KB; a truncation marker is included when
the output exceeds the display buffer.

## Catalog and module eligibility

The catalog is built from `metadata.json` files in `template/` and `modules/`.
It supplies IDs from directory names and includes metadata fields such as
`name`, `description`, `author`, `type`, `required_hardwares`,
`applicable_hardwares`, and `required_modules`.

For a selected template, the browser lists a module only when all of the
module's required hardware is either:

- listed in the template's `required_hardwares`; or
- listed as a key in the template's `applicable_hardwares` object.

This is a hardware compatibility rule, not a template-name allowlist. The
Manager repeats the compatibility check on generation requests instead of
trusting the browser.

The **No template** list instead uses the Manager's firmware-project check:
the module must have the expected Make target and its source must contain a
`main()` function. Modules meant to be linked into a template, such as
Painting Space and Coding Space, are not standalone firmware targets.

## Troubleshooting

- **A module is missing from the list:** compare its `required_hardwares`
  against the template's `required_hardwares` and
  `applicable_hardwares`. Required modules are added automatically only after
  generation begins; they need valid metadata and source files.
- **Generation says the project already exists:** enable replacement only if
  it is safe to replace the project directory. Keep any user-edited files
  elsewhere first.
- **A generated compile fails on a module symbol:** inspect the generated
  `selected_modules.mk`, wrapper (if applicable), `main.c`, and the build log.
  A declaration in `main.c` does not supply a function body: the body must be
  defined by a compiled module source or wrapper.
- **The build succeeds but no image is published:** confirm the generated
  Makefile's `TARGET`, expected `.hex` filename, and generated project type
  agree. Check the full visible build log for compiler and linker errors.
- **The UI reports an outdated Manager:** stop older Manager processes, rebuild
  `Manager_tool`, start it from the intended repository root, and reload the
  page.
