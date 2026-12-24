# Modules

> **FIXME: draft**

Modules are standalone firmware applications, games, and hardware tests. Each module directory contains its source, `metadata.json`, a `Makefile`, and
a `README.md`. Firmware-integrated modules use the platform template's
`funconfig.h` and shared application services.

## Included modules

| Module | Type | Purpose |
| --- | --- | --- |
| `pong` | game | Two-sided Inspire3D Pong |
| `maze` | game | Inspire3D maze game |
| `color_selector` | module | Select and display an RGB color |
| `3dpaint` | module | Draw on the Inspire3D display |
| `test_buttons_detection` | tests | Inspect Inspire3D RISC-V button input |
| `painting_space` | module | Inspire Matrix Painting Space |
| `coding_space` | module | Inspire Matrix Coding Space |
| `servo_control` | module | Three-channel InspireRV Matrix servo control |
| `servo_control_with_oled_insights` | module | Servo control with SH1106 neuron visualizations |
| `i2c_oled_display_test` | tests | SH1106 I2C display smoke test |
| `pin_test` | module | Inspire Matrix GPIO pin test (read and write modes) |
| `test_led_strip` | module | WS2812B external LED strip red-to-blue gradient test |

Build a firmware binary from a module directory with `make`, or build its host
emulator with `make emulator`. Both can also be run through `make -C` from the
repository root. The firmware build requires the CH32V003 RISC-V toolchain;
the emulator build requires a host C compiler. Programs using the physical
Inspire3D display include both `Inspire3D-display` and `Inspire3D-risc-v`
drivers; the button detection test only needs the RISC-V driver.

`painting_space` and `coding_space` are app-source modules, not standalone
firmware images. Their `make` targets build the integrated Inspire Matrix
firmware from `template/inspire-matrix`, which provides the app picker and
shared input, display, palette, and storage services.

`servo_control` is a standalone firmware module using the separate `Servo`,
`InspireRV-computer`, and `inspire-matrix-display` drivers. It currently has no
host emulator target, so the aggregate `emulator` target only builds modules
with an implemented emulator.

`servo_control_with_oled_insights` adds the separate SH1106 display to servo
control, and `i2c_oled_display_test` is a hardware-only SH1106 test. Neither
currently has a host emulator target.

Copy [template_module/](template_module/) to start a featureless module.
Use the platform-specific starters under [the template directory](../template/)
when creating firmware for Inspire Matrix or Inspire3D RISC-V hardware. See
[GUIDES.md](GUIDES.md) for module authoring instructions.
