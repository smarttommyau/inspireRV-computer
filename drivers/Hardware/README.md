# Hardware Helper Functions & Core Subsystem

> **FIXME: draft**

## Overview
This directory contains lower-level hardware support files and CH32V003 core peripherals drivers (`ch32v003fun`).

## Files & Functions
- `ch32v003fun.h` / `ch32v003fun.c`: Core CH32V003 hardware definitions and startup routines.
- `ch32v003fun.mk`: Primary Makefile fragment included by modules to compile RISC-V firmware binaries.
- `ch32v003fun.ld` / `ch32v003fun-bootloader.ld`: Linker scripts for CH32V003.
- `ch32v003_GPIO_branchless.h`: High-speed branchless GPIO manipulation macros.
- `ch32v003_i2c.h` / `i2c_tx.h` / `i2c_tx.c` / `i2c_events.h`: Hardware I2C peripheral drivers.
- `ws2812b_simple.h`: Shared low-level CH32V003 WS2812B signal driver; include it from device drivers that use WS2812B LEDs.

Reusable protocol implementations belong here. Device-specific LED layouts,
color mapping, and APIs remain in their corresponding driver directories.
