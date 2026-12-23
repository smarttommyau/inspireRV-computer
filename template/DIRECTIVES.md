# Template Directive Reference

The Manager expands `{{ ... }}` expressions in text files copied from a
template directory. It recursively expands loop and conditional block bodies.
The same renderer is used for generated template text files such as `main.c`,
`selected_modules.h`, and `selected_modules.mk`.

For file layout, metadata, and build rules, see the
[template authoring guide](./GUIDE.md). For the complete generation sequence,
see [Manager generation internals](../Manager_tool/GENERATION.md).

## Syntax rules

- A simple value uses `{{ expression }}`.
- A block has a header, an opening `{`, a body, and three closing braces:

  ```text
  {{ block_header {
      block body
  }}}
  ```

- Whitespace around a header or expression is trimmed.
- Block bodies are recursively expanded when included or iterated.
- A bad variable, invalid index, malformed/unclosed block, or recursion depth
  beyond 32 causes project generation to fail; it is not silently left empty.

Use the exact closing-brace pattern shown in the examples.

## Values and loop indices

| Expression | Meaning |
| --- | --- |
| `{{ template_name }}` | Selected template directory name. |
| `{{ module_name }}` | Current module loop item; outside a module loop it is empty. Within a hardware loop, it is the current hardware loop item because both loops share the current-item context. |
| `{{ module_count }}` | Number of selected modules after required-module expansion. |
| `{{ lengthof_modules }}` | Alias for selected module count. |
| `{{ required_hardware_count }}` | Number of collected required hardware names. |
| `{{ applied_hardware_count }}` | Number of optional/applied hardware names supplied to generation. |
| `{{ lengthof_applied_modules }}` | Alias for applied hardware count. |
| `{{ lengthof_optional_applied_modules }}` | Alias for applied hardware count. |
| `{{ module_get(i) }}` | Module name at index `i`. |
| `{{ module_name::(i) }}` | Module name at index `i`. |
| `{{ hardware_applied_get(i) }}` | Optional/applied hardware name at index `i`; does not index required hardware. |

Other accepted count aliases are `module_length`, `modules_length`,
`applied_hardware_length`, `hardware_applied_length`,
`optional_applied_hardware_count`, `optional_applied_hardware_length`, and
`required_hardware_length`.

An index can be a non-negative integer or the variable of the active loop.
Indices are zero-based. Unknown index variables and out-of-range indices are
generation errors. Avoid nesting loops that depend on the outer loop index:
the renderer exposes one active loop variable at a time.

## Module blocks and loops

### Iterate over selected modules

```c
{{ module_for(i) {
int {{ module_name }}_main(void);
}}}
```

The body is expanded once for each selected module, in selection order.
`{{ module_name }}` is the current module name and `{{ i }}` is its zero-based
index.

### Include a block only when a module is selected

Use a literal module name:

```c
{{ painting_space::if {
void painting_space_support(void);
}}}
```

Or test the current module inside `module_for`:

```c
{{ module_for(i) {
{{ module_name::if {
/* This is emitted only for the current selected module. */
}}}
}}}
```

Required modules added from metadata are part of the selected list and pass
these checks.

### Insert module code

These member directives resolve a selected module in the repository's
`modules/<name>/` directory:

```c
{{ painting_space::headers }}
{{ painting_space::main }}
{{ painting_space::some_function }}
```

- `::headers` emits `#include` lines for the module's `.h` files. It excludes
  `funconfig.h`; the Inspire Matrix wrapper handles that file separately.
- `::main` extracts the module's `main()` definition and renames the entry
  function to `<module-name>_main()`.
- `::<function_name>` extracts the named function definition from the module
  source.

The module name may be literal, the current loop item, or selected by index:

```c
{{ module_for(i) {
{{ module_name::headers }}
{{ module_get(i)::main }}
}}}
```

`::main` and other function extraction directives insert source text; they do
not automatically include module globals, static helper functions, or every
dependent header. For the current Inspire Matrix build, prefer the generated
`module_entry.c` approach described in the
[generation internals](../Manager_tool/GENERATION.md), which compiles the full
module source and links the renamed entry point.

## Hardware conditionals and loops

### Include content for required or applied hardware

`<hardware-id>::applied` includes its body when that hardware ID appears in
collected required hardware or supplied applied hardware:

```make
{{ Servo::applied {
EXTRA_CFLAGS += -DSERVO_HARDWARE_PRESENT
}}}
```

This is a hardware ID/name check, not a check against the current loop item.

### Iterate over optional/applied hardware

```make
{{ hardware_apply::for(i) {
EXTRA_CFLAGS += -DHW_{{ hardware_applied_get(i) }}
}}}
```

`hardware_apply::for(i)` iterates over optional/applied hardware only.
`hardware_apply::forall(i)` iterates over required hardware followed by
optional/applied hardware. Names already present in required hardware are
skipped when they also appear in the applied list.

The current browser UI does not expose a separate optional hardware selection
list, so its generated projects normally have no applied-hardware entries.
The directives remain available to other generation callers that supply them.

## Worked examples

### Generate a module define list

```c
{{ module_for(i) {
#define MODULE_HAS_{{ module_get(i) }} 1
}}}
```

### Generate the selected module count and module identifiers

```c
#define SELECTED_MODULE_COUNT {{ module_count }}

{{ module_for(i) {
#define SELECTED_MODULE_{{ i }} "{{ module_name }}"
}}}
```

### Generate a switch that dispatches to module entry functions

```c
{{ module_for(i) {
int {{ module_name }}_main(void);
}}}

static void run_module(unsigned int index) {
    switch (index) {
{{ module_for(i) {
    case {{ i }}:
        (void){{ module_name }}_main();
        break;
}}}
    }
}
```

The prototypes must match actual linked definitions. The renderer does not
create a function body just because a prototype or dispatch call was emitted.

## Common errors

- **A directive remains unknown:** check spelling and capitalization; hardware
  and module names must match their metadata directory IDs.
- **Index out of bounds:** check the loop count and ensure the list being
  indexed is the intended one. Applied hardware indices do not include required
  hardware.
- **Unresolved function at link time:** a declaration only announces the
  function signature. Add the source that defines it to the Makefile inputs or
  use the platform's module wrapper mechanism.
- **Module code lacks a header or configuration macro:** `::headers` includes
  `.h` files but excludes `funconfig.h`; check whether the platform integration
  includes local module configuration before the `.c` source.
- **Required module is missing in the UI:** required modules are expanded
  during generation; the UI's visible list is the user's selection, while
  generated selected-module lists can contain metadata-required modules too.
