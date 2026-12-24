#define CH32V003_I2C_IMPLEMENTATION
#include <stdlib.h>
#include "ch32v003fun.h"
#include <stdbool.h>
#define WS2812BSIMPLE_IMPLEMENTATION
#include "InspireRV-computer/driver.h"
#ifndef FIRMWARE_BUILD_AS_MODULE
#define INSPIRE_MATRIX_COLORS_IMPLEMENTATION
#endif
#include "colors.h"
#include "fonts.h"
#include "matrix_display.h"

#define LED_PIN GPIOA, 2

typedef struct {
    const char *name;
    int pin_code;
    uint8_t display_num;
} test_pin_info_t;

static const test_pin_info_t test_pins[] = {
    {"PA1", PA1, 11},
    {"PA2", PA2, 12},
    {"PC0", PC0, 30},
    {"PC1", PC1, 31},
    {"PC2", PC2, 32},
    {"PC3", PC3, 33},
    {"PC4", PC4, 34},
    {"PC5", PC5, 35},
    {"PC6", PC6, 36},
    {"PC7", PC7, 37},
    {"PD0", PD0, 40},
    {"PD1", PD1, 41},
    {"PD2", PD2, 42},
    {"PD3", PD3, 43},
    {"PD4", PD4, 44},
    {"PD5", PD5, 45},
    {"PD6", PD6, 46},
    {"PD7", PD7, 47}
};

#define NUM_TEST_PINS (sizeof(test_pins) / sizeof(test_pins[0]))

static MatrixDisplay display;
static void send_led_array(void) {
    MatrixDisplay_Update(&display, led_array);
}

int main(void) {
#ifndef FIRMWARE_BUILD_AS_MODULE
    SystemInit();
    GPIO_ADCinit();
#endif
    MatrixDisplay_Init(&display, LED_PIN);

    uint8_t pin_idx = 0;
    bool write_mode = false; // false = read mode, true = write mode
    uint8_t pin_out_val = 0; // 0 or 1 for write mode

    while (1) {
        const test_pin_info_t *curr_pin = &test_pins[pin_idx];

        // Configure pin mode based on current mode
        if (write_mode) {
            funPinMode(curr_pin->pin_code, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
            funDigitalWrite(curr_pin->pin_code, pin_out_val ? FUN_HIGH : FUN_LOW);
        } else {
            funPinMode(curr_pin->pin_code, GPIO_Speed_In | GPIO_CNF_IN_PUPD);
        }

        // Read pin state
        int pin_reading = funDigitalRead(curr_pin->pin_code);

        printf("Pin: %s (Code: %d, Display Num: %d) | Mode: %s | State: %d\n",
               curr_pin->name, curr_pin->pin_code, curr_pin->display_num,
               write_mode ? "WRITE" : "READ", pin_reading);
        Delay_Ms(100);
        // Update display entirely on matrix 
        clear();

        // Top row (row 0): Mode indicator (Red = Write, Blue = Read)
        for (int x = 0; x < 8; x++) {
            set_color(x, write_mode ? (color_t){255, 0, 0} : (color_t){0, 0, 255});
        }

        // Draw pin number (tens and units) in middle rows
        uint8_t num = curr_pin->display_num;
        uint8_t tens = num / 10;
        uint8_t units = num % 10;

        if (units < 10) {
            font_draw(font_list[units], (color_t){255, 255, 255}, 8); // row 1, col 4
        }
        if (tens > 0 && tens < 10) {
            font_draw(font_list[tens], (color_t){255, 255, 255}, 12); // row 1, col 0
        }

        // Row 6: State / Value Indicator (Green if HIGH/1, Dark Red if LOW/0)
        color_t state_color = (write_mode ? pin_out_val : pin_reading)
            ? (color_t){0, 255, 0}
            : (color_t){40, 0, 0};
        for (int x = 0; x < 8; x++) {
            set_color(48 + x, state_color);
        }

        // Row 7: Pin index position indicator (lights up LED corresponding to current pin index)
        uint8_t pos_indicator = pin_idx % 8;
        set_color(56 + pos_indicator, (color_t){255, 150, 0});

        send_led_array();

        // Handle buttons / input
        if (JOY_left_pressed()) {
            if (pin_idx > 0) pin_idx--;
            else pin_idx = NUM_TEST_PINS - 1;
            Delay_Ms(250);
        } else if (JOY_right_pressed()) {
            if (pin_idx < NUM_TEST_PINS - 1) pin_idx++;
            else pin_idx = 0;
            Delay_Ms(250);
        } else if (JOY_middle_pressed()) {
            write_mode = !write_mode;
            Delay_Ms(300);
        } else if (write_mode && (JOY_up_pressed() || JOY_down_pressed())) {
            pin_out_val = !pin_out_val;
            Delay_Ms(250);
        } else {
            int8_t matrix_btn = matrix_pressed_two();
            if (matrix_btn >= 0 && matrix_btn < NUM_TEST_PINS) {
                pin_idx = (uint8_t)matrix_btn;
                Delay_Ms(250);
            }
        }

        Delay_Ms(100);
    }

    return 0;
}
