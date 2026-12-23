# Firmware Manager

Build and run the local browser manager from the repository root:

```sh
make -C Manager_tool
./Manager_tool/manager_tool --root .
```

Open the printed `http://127.0.0.1:8765/` address. Stop the local server with
Ctrl+C. The server binds to loopback only; it is not exposed to the LAN.

The UI reads template/module metadata and generates a new project under
`firmware/project_codes/<project-name>/`. It refuses to overwrite an existing
project. The output preserves repository-relative paths, includes selected
module sources and declared required drivers, and renders every text file in
the selected template directory. Files ending in `.in` are written without
that suffix.

Template and module authors are shown from their metadata. Module eligibility
is derived from hardware metadata: a module appears when every item in its
`required_hardwares` is either required by the selected template or listed in
that template's `applicable_hardwares`. The manager validates this relationship
during generation as well; module metadata does not name specific templates.

The generated project root has a Makefile. Running `make` builds each selected
standalone module image and the template image. Modules listed by the template
as `required_modules` are built as part of the template and are not separate
top-level build targets.

After generating a project in the browser, choose **Build generated project**
to run its Makefile. On success, the selected template's `template.bin` is
atomically copied to `firmware/build/output.bin`. This is the image for the
selected template; standalone module images remain separate. A failed build
does not replace a previously successful `output.bin`.

The **No template** option creates a module-only firmware project. Select
exactly one module with its own firmware target and `main` function; modules
that are components of a template, such as Painting Space and Coding Space,
are not offered. The manager copies the module and its required drivers into
the generated project, and the browser build action publishes that module's
firmware image to the same `firmware/build/output.bin` path. This mode does not
include or build a template.

The manager currently requires a POSIX environment (Linux or WSL) with a C
compiler and Make. Firmware builds use the CH32V003 RISC-V toolchain configured
by `drivers/Hardware/ch32v003fun.mk`.

The manager is split by responsibility: `manager.c` serves the UI and catalog
and coordinates project generation, `template_engine.c` expands template
directives, and `project_builder.c` builds a generated project and publishes
its firmware image. Shared types and helper declarations are in
`manager_internal.h`.

## Template expansion

Template placeholders are expanded recursively in every text file under the
selected template directory:

- `{{ template_name }}` and `{{ module_name }}` are string values.
- `{{ module_count }}`, `{{ lengthof_modules }}`,
  `{{ required_hardware_count }}`, and `{{ lengthof_applied_modules }}` are
  counts. `lengthof_optional_applied_modules` is an alias for the optional
  applied-hardware count.
- `{{ module_get(i) }}` and `{{ hardware_applied_get(i) }}` return names.
  `i` may be a numeric index or the active loop variable; invalid indices stop
  generation with an error.
- `{{ module_name::(i) }}` returns the name at index `i`.
- `{{ module_name::main }}`, `{{ module_name::headers }}`, and
  `{{ module_name::function_name }}` insert source from a selected module.
- `{{ module_for(i) { ... } }}` iterates selected modules. The loop body is
  recursively expanded and `{{ module_name }}` is the current module.
- `{{ module_name::if { ... } }}` emits its body only when that module is
  selected.
- `{{ hardware_name::applied { ... } }}` emits its body when the hardware is
  supplied as applied or required.
- `{{ hardware_apply::for(i) { ... } }}` iterates optional applied hardware;
  `{{ hardware_apply::forall(i) { ... } }}` iterates required and optional
  hardware together.

For generic module names in these examples, replace `module_name` and
`hardware_name` with the actual metadata directory names. Hardware support is
declared through `applicable_hardwares`; the browser UI does not offer a
separate optional-hardware selection.