# Firmware Manager

Build and run the local browser manager from the repository root:

```sh
make -C Manager_tool
./Manager_tool/manager_tool --root .
```

Open the printed `http://127.0.0.1:8765/` address. Stop the local server with
Ctrl+C. The server binds to loopback only; it is not exposed to the LAN.

The UI reads template/module metadata and generates a project under
`firmware/project_codes/<project-name>/`. Existing projects are preserved
unless **Replace existing project with this name** is checked and confirmed.
Replacement is staged; if generation fails, the previous project is restored.
The output includes declared required drivers, renders every text file in the
selected template directory, and copies selected module files into the
generated project’s `modules/` directory. Files ending in `.in` are written
without that suffix.

Template and module authors are shown from their metadata. Module eligibility
is derived from hardware metadata: a module appears when every item in its
`required_hardwares` is either required by the selected template or listed in
that template's `applicable_hardwares`. The manager validates this relationship
during generation as well; module metadata does not name specific templates.

The generated project root has a Makefile. For template projects, running
`make` builds only the generated template firmware; selected module source
files are compilation inputs for that build, not separate firmware targets.

Template firmware builds produce `main.hex` inside
`main_program/<template-name>/`. After generating a
project in the browser, choose **Build generated project**
to run its Makefile. On success, the project's firmware image is atomically
copied to `firmware/build/<project-name>/output.hex`. For template projects
this is `main.hex`; for No template projects it is the selected module's
Intel HEX image. A failed build does not replace a previously successful
output for that project.
Expand **Make build output** below the status message to inspect the captured
Make stdout and stderr. It is expanded automatically when the build fails and
can also be opened after a successful build. Output is capped at roughly 6 KB;
truncated logs are marked.

The **No template** option creates a module-only firmware project. Select
exactly one module with its own firmware target and `main` function; modules
that are components of a template, such as Painting Space and Coding Space,
are not included. The selected standalone module is copied into that project
and built on its own.

The manager currently requires a POSIX environment (Linux or WSL) with a C
compiler and Make. Firmware builds use the CH32V003 RISC-V toolchain configured
by `drivers/Hardware/ch32v003fun.mk`.

The manager is split by responsibility: `manager.c` serves the UI and catalog
and coordinates project generation, `template_engine.c` expands template
directives, and `project_builder.c` builds a generated project and publishes
its firmware image. Shared types and helper declarations are in
`manager_internal.h`.

## Automated Project Generation & Code Inclusion Mechanism

When generating a project with a template (such as `inspire-matrix` or `inspire3d-risc-v`), the manager performs the following automated steps:

1. **Validation & Resolution**:
   - Validates that the selected modules are applicable to the chosen template based on `metadata.json` hardware requirements.
   - Enforces a maximum limit of **9 modules** (validated via C preprocessor `#if SELECTED_MODULE_COUNT > 9` `#error` in `selected_modules.h`) corresponding to the 9 hardware selection buttons.

2. **Template Rendering (`template_engine.c`)**:
   - **`selected_modules.h.in`**: Automatically generates `SELECTED_MODULE_COUNT`, module index enums (`selected_module_index_e`), and feature defines (`#define MODULE_HAS_<module_name>`) for every selected module.
   - **`selected_modules.mk.in`**: Automatically generates the build-system inclusion directives using `module_for(i)`:
     ```make
     {{ module_for(i) {
     ADDITIONAL_C_FILES += ../../modules/{{ module_get(i) }}/module_entry.c
     EXTRA_CFLAGS += -DMODULE_HAS_{{ module_get(i) }}
     }}}
     ```
     This compiles generated `module_entry.c` wrappers from the generated
     project's `modules/` directory into one firmware and exposes each
     selected module's feature macro to every translation unit. Each wrapper
     includes the module's local `funconfig.h` when present, then its complete
     `.c` source with `main` renamed, so module-specific configuration,
     globals, helpers, and entry function are compiled and linked.
   - **`main.c`**: Generates entry-point declarations and the dispatch router
     using `module_for(i)`. The declarations refer to the symbols defined by
     the compiled wrappers; the function bodies are not duplicated into a
     generated header.
     ```c
     {{ module_for(i) {
     int {{ module_get(i) }}_main(void);
     }}}
     ```
     This routes user button presses on the hardware directly to the
     corresponding selected module entry function.

3. **Standalone vs. Template Module Mode (`FIRMWARE_BUILD_AS_MODULE`)**:
   - **Standalone Mode (`template = none`)**: `FIRMWARE_BUILD_AS_MODULE` is not defined. The module's `main()` function executes normally, initializing hardware and running standalone.
   - **Template Mode**: `FIRMWARE_BUILD_AS_MODULE` is defined by the Makefile.
     The generated wrapper renames the module's `main()` to
     `<module_name>_main()` to avoid a collision with the template's `main()`.
     That function is invoked by the template's module selector.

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
- `{{ module_name::main }}` inserts the selected module's `main()` function,
  renamed to `<module_name>_main()`. The current template build compiles a
  wrapper that includes the full module source instead, preserving its
  supporting globals and helper functions.
- `{{ module_name::headers }}`, and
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
