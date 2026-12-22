# Emulator Helper Functions

> **FIXME: draft**

## Overview
This directory contains generic host-side emulation server helper files (`.c` and `.h`).

## Files
- `ws.c` / `ws.h`: Lightweight WebSocket server implementation for browser-to-emulator communication.
- `sha1.c` / `sha1.h`: SHA-1 calculation helper for WebSocket handshake.
- `base64.c` / `base64.h`: Base64 encoding helper for WebSocket handshake.
- `utf8.c` / `utf8.h`: UTF-8 decoding helper for WebSocket frames.
- `handshake.c`: Handshake logic for WebSocket server.
- `system_mac.c` / `system_mac.h`: Platform abstraction layer for macOS/Linux/Windows system calls.
- `ch32v003fun.h`: Emulator stub header for `ch32v003fun` registers.
- `open_html.h`: Shared launcher used by each hardware emulator to open its own browser page.
- `ws2812b_simple.h`: Shared WS2812B emulator send helper; device-specific WebSocket handlers and input mappings stay in the device's `Emu/` directory.

Each device emulator should initialize once and open only its own `Emu/index.html`.
The shared launcher handles Windows, macOS, Linux, and WSL browser launching.
