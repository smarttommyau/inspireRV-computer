# Template Authoring Guide

This guide covers the overall template contract. Use the
[directive reference](./DIRECTIVES.md) for exact template syntax and
[Manager generation internals](../Manager_tool/GENERATION.md) for the complete
generation/build sequence.

## What a template provides

A template owns platform-level startup, shared hardware initialization,
application selection, and the final firmware entry point. A selected module
is feature/application code integrated into that firmware; it is not
automatically an independent firmware image.

Current templates:

| Template | Platform | Module integration |
| --- | --- | --- |
| `ch32v003-basic` | CH32V003 | No module integration; produces a minimal idle firmware that can be customized after generation. |
| `inspire-matrix` | Inspire Matrix 8x8 | Selected module sources are included through generated `module_entry.c` wrappers; each module `main()` becomes `<module-name>_main()`. |
| `inspire3d-risc-v` | Inspire3D / CH32V003 | Selected module sources use generated wrappers; each `main()` becomes `module_<module-name>_main()`. |

The source file is named `template.c` in the repository and emitted as
`main.c` in a generated project. `TARGET := main` in the template Makefile
causes the firmware build to produce `main.hex`.

## Directory contents

A template directory typically contains:

| File | Purpose |
| --- | --- |
| `metadata.json` | Display information, hardware requirements, and supported hardware. |
| `template.c` | Source rendered as generated `main.c`. |
| `Makefile` | Build target and selected-module integration. |
| `selected_modules.h.in` | Optional generated module count, names, and feature defines. |
| `selected_modules.mk.in` | Optional generated module source/wrapper list and compiler defines. |
| `funconfig.h` | Platform configuration consumed by the CH32V003 toolchain. |
| Other `.h`, `.c`, or data files | Additional template-owned files copied into the generated template directory. |

The Manager renders text files, removes a trailing `.in` from rendered
filenames, and copies binary files unchanged. `template.c` is a special case:
it is rendered to `main.c`, not copied with its original name.

## Metadata

Template metadata is JSON. For example:

```json
{
  "name": "Inspire Matrix Firmware Template",
  "description": "Firmware selector for modules compatible with Inspire Matrix.",
  "type": "template",
  "author": "InspireRV project",
  "required_hardwares": [
    "InspireRV-computer",
    "inspire-matrix-display"
  ],
  "applicable_hardwares": {
    "Servo": {"description": "Servo motor hardware"},
    "SH1106": {"description": "SH1106 I2C OLED display"}
  }
}
```

- `name`, `description`, and `author` are shown in the catalog/UI.
- `required_hardwares` lists drivers every generated project needs.
- `applicable_hardwares` lists additional hardware a template can support.
  Module eligibility is calculated from this object and the required
  hardware; modules do not declare a template-name allowlist.
- `required_modules`, when present, lists modules that generation adds
  automatically.

The browser currently does not offer a separate optional-hardware picker.
`applicable_hardwares` is still used to determine which modules are compatible.

## Build contract

The generated project root Makefile delegates a template build to
`main_program/<template-name>/`. The template Makefile must:

1. set `TARGET := main`;
2. include the CH32V003 build rules using the generated project's
   `drivers/Hardware` directory;
3. provide all template-owned source files and shared hardware libraries;
4. include the generated `selected_modules.mk` when the template uses it.

Typical pattern:

```make
.DEFAULT_GOAL := all
TARGET := main
CH32V003FUN ?= ../../drivers/Hardware

-include selected_modules.mk

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
```

`TARGET := main` is significant: `ch32v003fun.mk` compiles `$(TARGET).c`.
The generated image is `main.hex`, which the Manager copies to
`firmware/build/<project>/output.hex`.

## Shared initialization and modules

The template's `main()` should initialize system-wide facilities once:
clock/system startup, shared input/ADC initialization, shared I2C setup, and
any shared display or storage services that it owns. Module code should not
repeat global startup when `FIRMWARE_BUILD_AS_MODULE` is set.

A module may still own a separate device object or display configuration. In
that case, initialize that module-owned instance when its entry function runs,
even in template mode. For example, a module-local `MatrixDisplay` object must
be initialized before the module updates it. Distinguish shared platform
startup from module-owned device-instance setup.

### Inspire Matrix entry points

The Manager generates one `modules/<name>/module_entry.c` per selected module.
It optionally includes that module's `funconfig.h`, then includes the complete
module `.c` file with `main` renamed to `<name>_main`. The wrapper compiles the
module's globals and helper functions along with the entry function. The
template must declare and call the matching `<name>_main()` symbol.

Do not expect the Manager to create a header containing a module's function
body. A declaration in the template tells the compiler about a symbol; the
compiled module wrapper supplies the definition at link time.

The Inspire Matrix template can select up to nine modules because its selector
uses nine physical selection buttons. Keep the generated module ordering
consistent across `selected_modules.h.in`, `selected_modules.mk.in`, and the
template dispatch logic; the same selected-module order is used throughout.

### Inspire3D entry points

The Manager generates a `module_entry.c` wrapper for each selected module.
The wrapper defines the matching `TEMPLATE_NAME`, includes the module's local
configuration when present, and includes its source with `main` renamed to
`module_<module-name>_main()`, which the template calls in the selected-module
order. The `module_` prefix is required for module names that start with a
digit, such as `3dpaint`.

The template owns shared system, ADC, I2C, and WS2812 startup. A module keeps
its own display storage and initializes its display from its renamed entry
function. When adding a module, keep template-wide hardware startup outside
`main()`-only guards, and avoid defining another I2C/WS2812 implementation in
module-build mode. Applied hardware gets its driver include path through the
template's generated Make fragment.

## Template expansion

Template files can use `{{ ... }}` expressions for selected modules, hardware,
counts, and conditionals. Blocks support loops and nested conditional content.
An unknown variable, invalid index, unclosed block, or excessive expansion
depth stops generation with an error.

See [DIRECTIVES.md](./DIRECTIVES.md) for the full list and examples.

## Validation checklist

When adding or changing a template:

1. Validate `metadata.json` as JSON and check every driver/module directory
   name against the repository.
2. Confirm every selected module's required hardware is supported.
3. Check that the generated `main.c` includes/declares only APIs available to
   the generated project.
4. Check `selected_modules.h` and `selected_modules.mk` after generation:
   selected module count/order and compile inputs must agree.
5. Build a fresh generated project with at least one module, then build a
   multi-module combination if the template supports it.
6. Confirm the Make target produces `main.hex` and the Manager publishes
   `firmware/build/<project>/output.hex`.
7. Check template and module-owned initialization separately: shared platform
   services must be initialized once, while each module-owned device object
   must be initialized before it is used.
