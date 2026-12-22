# Servo Driver

> **FIXME: draft**

> Based on SG90 servo driver, but should be generic enough to support other servo motors.

Servo motor control is kept separate from display drivers.

- `servo_driver.h`: CH32V003 servo PWM implementation.
- `Emu/servo_driver.h`: host-side servo stub.
- `Emu/index.html`: browser view for the servo emulator.

The emulator HTML is opened by the servo emulator initialization. Keep its
web UI and any future backend specific to Servo in this directory.
