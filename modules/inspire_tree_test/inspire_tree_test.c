#include <stdbool.h>
#include <stdint.h>

#include "ch32v003fun.h"
#include "ch32v003_GPIO_branchless.h"
#include "InspireTree/driver.h"
#include "matrix_display.h"

#define TREE_TEST_LEVELS 8
#define MATRIX_LED_PORT GPIOA
#define MATRIX_LED_PIN 2

static InspireTree tree;
static MatrixDisplay matrix_display;
static color_t level_colors[TREE_TEST_LEVELS];
static uint16_t level_phases[TREE_TEST_LEVELS];
static bool level_running[TREE_TEST_LEVELS];
static color_t matrix_pixels[MATRIX_DISPLAY_PIXEL_COUNT];

static color_t color_at_phase(uint16_t phase) {
    phase %= 768;
    if (phase < 256) {
        return (color_t){.r = (uint8_t)(255 - phase), .g = (uint8_t)phase, .b = 0};
    }
    if (phase < 512) {
        phase -= 256;
        return (color_t){.r = 0, .g = (uint8_t)(255 - phase), .b = (uint8_t)phase};
    }
    phase -= 512;
    return (color_t){.r = (uint8_t)phase, .g = 0, .b = (uint8_t)(255 - phase)};
}

static void draw_matrix_status(void) {
    for (uint8_t pixel = 0; pixel < MATRIX_DISPLAY_PIXEL_COUNT; pixel++) {
        matrix_pixels[pixel] = (color_t){0};
    }
    for (uint8_t level = 0; level < TREE_TEST_LEVELS; level++) {
        matrix_pixels[level] = level_colors[level];
        matrix_pixels[56 + level] = level_running[level]
            ? (color_t){.r = 0, .g = 120, .b = 0}
            : (color_t){.r = 120, .g = 0, .b = 0};
    }
    MatrixDisplay_Update(&matrix_display, matrix_pixels);
}

int main(void) {
#ifndef FIRMWARE_BUILD_AS_MODULE
    SystemInit();
#endif

    MatrixDisplay_Init(&matrix_display, MATRIX_LED_PORT, MATRIX_LED_PIN);

    // Inspire Matrix R1/PC7 -> Tree IN; use ADC-capable pins for S1 and S2.
    if (!InspireTree_Init(&tree, GPIOC, 7, GPIO_Ain3_D2, GPIO_Ain1_A1)) {
        for (uint8_t pixel = 0; pixel < MATRIX_DISPLAY_PIXEL_COUNT; pixel++) {
            matrix_pixels[pixel] = (color_t){.r = 120, .g = 0, .b = 0};
        }
        MatrixDisplay_Update(&matrix_display, matrix_pixels);
        while (1) {
            Delay_Ms(1000);
        }
    }

    for (uint8_t level = 0; level < TREE_TEST_LEVELS; level++) {
        level_phases[level] = (uint16_t)(level * 96);
        level_running[level] = true;
        level_colors[level] = color_at_phase(level_phases[level]);
    }

    while (1) {
        int8_t front_button = InspireTree_ReadFrontButton(&tree);
        if (front_button >= 0 && front_button < TREE_TEST_LEVELS) {
            level_running[(uint8_t)front_button] = false;
        }

        int8_t back_button = InspireTree_ReadBackButton(&tree);
        if (back_button >= 0 && back_button < TREE_TEST_LEVELS) {
            level_running[(uint8_t)back_button] = true;
        }

        for (uint8_t level = 0; level < TREE_TEST_LEVELS; level++) {
            if (level_running[level]) {
                level_phases[level] = (uint16_t)((level_phases[level] + 4) % 768);
                level_colors[level] = color_at_phase(level_phases[level]);
            }
        }

        InspireTree_ShowLevels(&tree, level_colors, TREE_TEST_LEVELS);
        draw_matrix_status();
        Delay_Ms(30);
    }
}
