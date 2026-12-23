#ifndef INSPIRE_RV_COLOR_H
#define INSPIRE_RV_COLOR_H

#include <stdint.h>

/* WS2812B byte order is GRB. */
typedef struct color_256 {
    uint8_t g;
    uint8_t r;
    uint8_t b;
} color_t;

#endif
