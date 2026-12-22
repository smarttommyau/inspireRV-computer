#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "ch32v003fun.h"
#include "ch32v003_GPIO_branchless.h"
#define WS2812BSIMPLE_IMPLEMENTATION
#include "InspireRV-computer/driver.h"
#include "servo_driver.h"
#include "colors.h"
#include "matrix_display.h"

#define LED_PIN GPIOA, 2
#define SERVO_R0 GPIOv_from_PORT_PIN(GPIO_port_C, 6)
#define SERVO_R1 GPIOv_from_PORT_PIN(GPIO_port_C, 7)
#define SERVO_L0 GPIOv_from_PORT_PIN(GPIO_port_C, 5)

static const uint8_t slot_pos[8] = {
    36, 67, 99, 130, 161, 192, 224, 255
};

static const uint8_t slot_pos_for_reverse[8] = {
    244, 213, 183, 152, 122, 91, 61, 30
};

static servo_t *servos[3];
static uint8_t slots[3] = {4, 4, 4};
static MatrixDisplay display;

static void send_led_array(void) {
    for (uint8_t i = 0; i < NUM_LEDS; i++) {
        (void)MatrixDisplay_SetPixel(&display, i, (MatrixDisplay_Color){
            .r = led_array[i].r,
            .g = led_array[i].g,
            .b = led_array[i].b
        });
    }
    MatrixDisplay_Update(&display);
}

static void set_bar(uint8_t first_led, uint8_t slot, color_t active, color_t dim) {
    for (uint8_t column = 0; column < 8; column++) {
        uint8_t led = first_led + 7 - column;
        set_color(led, column <= slot ? active : dim);
    }
}

static void update_light_bars(void) {
    clear();
    set_color(0, (color_t){.r = 0, .g = 150, .b = 255});
    set_color(1, (color_t){.r = 0, .g = 220, .b = 50});
    set_color(2, (color_t){.r = 255, .g = 100, .b = 0});
    set_bar(8, slots[0], (color_t){.r = 0, .g = 150, .b = 255},
        (color_t){.r = 0, .g = 12, .b = 20});
    set_bar(16, slots[1], (color_t){.r = 0, .g = 220, .b = 50},
        (color_t){.r = 0, .g = 20, .b = 4});
    set_bar(24, slots[2], (color_t){.r = 255, .g = 100, .b = 0},
        (color_t){.r = 25, .g = 8, .b = 0});
    send_led_array();
}

static void refresh_servos(uint8_t frames) {
    while (frames-- > 0) {
        servo_pulse_multiple(servos, 3);
    }
}

static void set_servo_position(uint8_t servo_index) {
    uint8_t position = servo_index == 1
        ? slot_pos_for_reverse[slots[servo_index]]
        : slot_pos[slots[servo_index]];
    servo_set_pos(servos[servo_index], position);
    printf("Servo %u set to pos=%d, %d us\r\n",
        servo_index, servos[servo_index]->target_pos, servos[servo_index]->pulse_us);
}

int main(void) {
    SystemInit();
    ledDivider = 12;
    ADC_init();
    MatrixDisplay_Init(&display, LED_PIN);

    servos[0] = servo_init(SERVO_R0, SERVO_PWM_TIM1_CH1, slot_pos[4], 1);
    servos[1] = servo_init(SERVO_R1, SERVO_PWM_TIM1_CH2, slot_pos_for_reverse[4], 1);
    servos[2] = servo_init(SERVO_L0, SERVO_PWM_TIM2_CH1, slot_pos[4], 1);
    if (servos[0] == NULL || servos[1] == NULL || servos[2] == NULL) {
        printf("Failed to initialize the three servo channels\n");
        while (1) {}
    }

    printf("\r\n===================================================\r\n");
    printf("  InspireRV Flexible PWM Mode Servo Control\r\n");
    printf("  Half Brightness LED Screen (ledDivider = 12)\r\n");
    printf("  Servo 0 (R0 / PC6): TIM1_CH1 (ptr=%p)\r\n", (void *)servos[0]);
    printf("  Servo 1 (R1 / PC7): TIM1_CH2 (ptr=%p)\r\n", (void *)servos[1]);
    printf("  Servo 2 (L0 / PC5): TIM2_CH1 (ptr=%p)\r\n", (void *)servos[2]);
    printf("===================================================\r\n");

    update_light_bars();

    printf("Initial SG90 Servo Positions:\r\n");
    printf("  Servo 0: pos=%d, %d us\r\n", servos[0]->target_pos, servos[0]->pulse_us);
    printf("  Servo 1: pos=%d, %d us\r\n", servos[1]->target_pos, servos[1]->pulse_us);
    printf("  Servo 2: pos=%d, %d us\r\n", servos[2]->target_pos, servos[2]->pulse_us);

    while (1) {
        bool updated[3] = {false, false, false};
        int8_t matrix_button = matrix_pressed_two();
        if (matrix_button >= 8 && matrix_button <= 15) {
            slots[0] = (uint8_t)(15 - matrix_button);
            updated[0] = true;
        } else if (matrix_button >= 16 && matrix_button <= 23) {
            slots[1] = (uint8_t)(23 - matrix_button);
            updated[1] = true;
        } else if (matrix_button >= 24 && matrix_button <= 31) {
            slots[2] = (uint8_t)(31 - matrix_button);
            updated[2] = true;
        }

        if (matrix_pressed_panel() != no_button_pressed) {
            if (JOY_1_pressed()) {
                if (slots[0] > 0) slots[0]--;
                updated[0] = true;
            } else if (JOY_3_pressed()) {
                if (slots[0] < 7) slots[0]++;
                updated[0] = true;
            } else if (JOY_4_pressed()) {
                if (slots[1] < 7) slots[1]++;
                updated[1] = true;
            } else if (JOY_6_pressed()) {
                if (slots[1] > 0) slots[1]--;
                updated[1] = true;
            } else if (JOY_7_pressed()) {
                if (slots[2] > 0) slots[2]--;
                updated[2] = true;
            } else if (JOY_9_pressed()) {
                if (slots[2] < 7) slots[2]++;
                updated[2] = true;
            } else if (JOY_5_pressed()) {
                slots[0] = 4;
                slots[1] = 4;
                slots[2] = 4;
                updated[0] = true;
                updated[1] = true;
                updated[2] = true;
            }
        }

        bool any_updated = false;
        for (uint8_t i = 0; i < 3; i++) {
            if (updated[i]) {
                set_servo_position(i);
                any_updated = true;
            }
        }
        if (any_updated) {
            update_light_bars();
            refresh_servos(5);
        }

        servo_pulse_multiple(servos, 3);
    }
}
