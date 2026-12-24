#ifndef INSPIRE_TREE_DRIVER_H
#define INSPIRE_TREE_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ch32v003fun.h"
#include "ch32v003_GPIO_branchless.h"
#include "buttons.h"
#include "color.h"
#include "ws2812b_simple.h"

#define INSPIRE_TREE_NO_BUTTON (-1)

typedef struct {
    GPIO_TypeDef *led_port;
    int led_pin;
    enum GPIO_analog_inputs front_button_input;
    enum GPIO_analog_inputs back_button_input;
} InspireTree;

static inline bool InspireTree_analog_input_gpio(
    enum GPIO_analog_inputs input, uint8_t *gpio) {
    switch (input) {
        case GPIO_Ain0_A2:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_A, 2);
            return true;
        case GPIO_Ain1_A1:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_A, 1);
            return true;
        case GPIO_Ain2_C4:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_C, 4);
            return true;
        case GPIO_Ain3_D2:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_D, 2);
            return true;
        case GPIO_Ain4_D3:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_D, 3);
            return true;
        case GPIO_Ain5_D5:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_D, 5);
            return true;
        case GPIO_Ain6_D6:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_D, 6);
            return true;
        case GPIO_Ain7_D4:
            *gpio = GPIOv_from_PORT_PIN(GPIO_port_D, 4);
            return true;
        default:
            return false;
    }
}

static inline int8_t InspireTree_read_button_level(
    enum GPIO_analog_inputs input) {
    uint32_t total = 0;
    for (uint8_t sample = 0; sample < 5; sample++) {
        total += GPIO_analogRead(input);
    }
    uint16_t reading = (uint16_t)(total / 5);

    for (uint8_t button = 0; button < NUM_BUTTONS; button++) {
        uint16_t expected = (uint16_t)buttons[button];
        uint16_t difference = reading > expected
            ? reading - expected : expected - reading;
        if (difference <= BUTTON_DEVIATION) {
            return (int8_t)button;
        }
    }
    return INSPIRE_TREE_NO_BUTTON;
}

static inline bool InspireTree_Init(InspireTree *tree, GPIO_TypeDef *led_port,
    int led_pin, enum GPIO_analog_inputs front_button_input,
    enum GPIO_analog_inputs back_button_input) {
    uint8_t front_gpio;
    uint8_t back_gpio;
    if (tree == NULL || led_port == NULL || led_pin < 0 || led_pin > 7 ||
        !InspireTree_analog_input_gpio(front_button_input, &front_gpio) ||
        !InspireTree_analog_input_gpio(back_button_input, &back_gpio)) {
        return false;
    }

    tree->led_port = led_port;
    tree->led_pin = led_pin;
    tree->front_button_input = front_button_input;
    tree->back_button_input = back_button_input;

    GPIO_ADCinit();
    GPIO_pinMode(front_gpio, GPIO_pinMode_I_analog, GPIO_Speed_In);
    GPIO_pinMode(back_gpio, GPIO_pinMode_I_analog, GPIO_Speed_In);
    return true;
}

static inline int8_t InspireTree_ReadFrontButton(const InspireTree *tree) {
    if (tree == NULL) return INSPIRE_TREE_NO_BUTTON;
    return InspireTree_read_button_level(tree->front_button_input);
}

static inline int8_t InspireTree_ReadBackButton(const InspireTree *tree) {
    if (tree == NULL) return INSPIRE_TREE_NO_BUTTON;
    return InspireTree_read_button_level(tree->back_button_input);
}

static inline bool InspireTree_ShowLevels(const InspireTree *tree,
    const color_t *level_colors, uint8_t level_count) {
    if (tree == NULL || level_colors == NULL || level_count == 0) {
        return false;
    }

    uint8_t output[level_count * 3];
    for (uint8_t level = 0; level < level_count; level++) {
        output[level * 3] = level_colors[level].g;
        output[level * 3 + 1] = level_colors[level].r;
        output[level * 3 + 2] = level_colors[level].b;
    }
    WS2812BSimpleSend(tree->led_port, tree->led_pin, output, level_count * 3);
    return true;
}

#endif
