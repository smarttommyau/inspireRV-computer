# Firmware Template Guide

## Choosing and creating templates

Select the directory matching the target hardware:

- `inspire-matrix/` for the Inspire Matrix 8x8 display.
- `inspire3d-risc-v/` for the Inspire3D display and CH32V003 board.

Each template has `template.c` and `metadata.json`; the Manager renders that
source as `main.c` in generated projects. A template may also contain a
Makefile, headers, and other source files. Every template source should define
`TEMPLATE_NAME` before using template-specific module code:

```c
#define TEMPLATE_NAME inspire_matrix
```

Keep app-specific behavior in modules and shared picker, storage, and hardware
services in the template. Update metadata whenever hardware or module
requirements change.

## Template expansion

The Manager_tool expands `{{ ... }}` expressions in text files under the
selected template directory. It recursively expands the body of conditional
and loop blocks. Keep block directives in this form, including the three
closing braces at the end:

```c
{{ module_for(i) {
    /* recursively expanded block body */
}}}
```

The examples below use `module_name` and `hardware_name` as placeholders for
metadata directory names. Replace them with actual names when writing a
template.

### Values and indices

- `{{ template_name }}` is the selected template directory name.
- `{{ module_name }}` is the current module name inside `module_for`; outside
  that loop it is empty.
- `{{ module_count }}` and `{{ lengthof_modules }}` are the number of selected
  modules, including modules automatically added as requirements.
- `{{ applied_hardware_count }}` and `{{ lengthof_applied_modules }}` are the
  number of optional applied-hardware items supplied to generation.
- `{{ lengthof_optional_applied_modules }}` is an alias for the optional
  applied-hardware count.
- `{{ required_hardware_count }}` is the number of required hardware items
  declared by the template and selected modules.
- `{{ module_get(i) }}` and `{{ hardware_applied_get(i) }}` return the module
  or optional hardware name at index `i`.
- `{{ module_name::(i) }}` returns the selected module name at index `i`.

The index may be a non-negative integer or the active loop variable. Any
unknown index variable or index outside the relevant list is a generation
error, not an empty substitution.

### Module directives

- `{{ module_name::main }}` inserts the selected module's `main` function,
  renamed to `<module_name>_main`.
- `{{ module_name::headers }}` emits includes for that module's `.h` files
  from the repository's `modules/` directory.
- `{{ module_name::function_name }}` inserts the named function from that
  module's source file.
- `{{ module_name::if { ... } }}` includes the recursively expanded body only
  if that module is selected.
- `{{ module_for(i) { ... } }}` repeats the recursively expanded body once
  for every selected module. `i` is zero-based, and `module_name` refers to
  the current module inside the body.

`module_get(i)` can be used inside a loop to look up any module, not only the
current one. Required modules declared in template/module metadata are added
automatically and are part of the selected-module list.

### Hardware directives

- `{{ hardware_name::applied { ... } }}` includes the recursively expanded
  body if that hardware is either required or supplied as applied hardware.
- `{{ hardware_apply::for(i) { ... } }}` loops over optional applied
  hardware only.
- `{{ hardware_apply::forall(i) { ... } }}` loops over required and optional
  hardware; duplicate names are emitted only once.
- `{{ hardware_applied_get(i) }}` indexes optional applied hardware only.

Hardware support comes from the `applicable_hardwares` object in
template/module metadata. Required hardware is derived from
`required_hardwares`. The Manager browser does not currently have a separate
optional-hardware selection list.

Module applicability is derived from hardware metadata, not template names.
The manager lists a module when every `required_hardwares` entry in its
metadata is provided by the template's `required_hardwares` or declared in the
template's `applicable_hardwares`. Declare extra supported devices in the
template's `applicable_hardwares` so modules that need them remain selectable.
The manager validates the same relationship during generation.

The Inspire Matrix template does not force any modules. The Manager provides
the module selector. `selected_modules.h.in` generates module selection
defines, while `selected_modules.mk.in` compiles selected module entry-point
wrappers as part of the template firmware build. The Manager copies selected
module sources and headers into the generated project's `modules/` directory.

## Generated projects

The Manager_tool creates a project under `firmware/project_codes/`. It copies
the selected template, selected module files, required and selected hardware
drivers, and shared `data/` and `Utils/` directories. The generated project
contains the rendered template in `main_program/<template-name>/` as
`main.c`. Its root `make` target builds only that firmware, not separate
module firmware images.
