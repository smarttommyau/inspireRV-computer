#pragma once

#include "buttons.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

/* FIXME: draft - InspireRV-computer emulator driver header */

static inline void gpio_init_act(void) {}
static inline uint32_t gpio_act_pressed(void) { return 0; }
static inline void ADC_init(void) {}
static inline uint16_t ADC_read(void) { return 30; }
static inline uint16_t ADC_read_pad(void) { return 30; }
