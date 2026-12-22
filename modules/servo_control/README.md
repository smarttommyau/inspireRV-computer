# Servo Control

> **FIXME: draft**

Three-channel SG90 servo control for the InspireRV Matrix board. Servo PWM is
provided by the separate `Servo` driver; the board buttons and matrix display
are separate required hardware drivers.

## Controls

- Matrix buttons 8–15 set Servo 0, 16–23 set Servo 1, and 24–31 set Servo 2.
- Joypad 1/3 steps Servo 0 down/up.
- Joypad 6/4 steps Servo 1 down/up.
- Joypad 7/9 steps Servo 2 down/up.
- Joypad 5 resets all channels to their middle slot.
- The display shows each servo's slot with a colored bar.

Build the CH32V003 firmware binary with `make` from this directory. The servo
signals use R0/PC6, R1/PC7, and L0/PC5; all three are configured for timer remap
set 1. Power the servos from an appropriate external supply with a common ground.
