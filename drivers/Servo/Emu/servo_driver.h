#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "open_html.h"

#ifndef SERVO_EMULATOR_HTML_PATH
#define SERVO_EMULATOR_HTML_PATH "../../drivers/Servo/Emu/index.html"
#endif

/* FIXME: draft - Servo emulator backend */
static inline void servo_init(void) {
    static bool page_opened;
    if (page_opened) {
        return;
    }
    page_opened = true;
    if (emulator_open_html(SERVO_EMULATOR_HTML_PATH) != 0) {
        fprintf(stderr, "Failed to open servo emulator page: %s\n", SERVO_EMULATOR_HTML_PATH);
    }
}
static inline void servo_write_angle(uint8_t channel, uint8_t angle) {
    printf("[Emu Servo] Channel %d set to angle %d\n", channel, angle);
}
