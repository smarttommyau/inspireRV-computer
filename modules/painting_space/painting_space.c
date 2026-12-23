#include "matrix_app.h"
#include "painting_space.h"
#include <stdio.h>

color_t foreground = {100, 0, 0};
color_t background = {0, 0, 100};

#ifndef FIRMWARE_BUILD_AS_MODULE
void matrix_save_paint(uint16_t paint_no, color_t *data, uint8_t is_icon) {
    uint16_t first_paint = is_icon ? app_icon_page_no : paint_page_no;
    if (paint_no + first_paint >= num_paint_saves) return;
    uint16_t page_no = paint_addr_begin +
        (paint_no + first_paint) * sizeof_paint_data_aspage;
    matrix_storage_save(page_no, sizeof_paint_data_aspage,
        (uint8_t *)data, sizeof_paint_data);
}

void matrix_load_paint(uint16_t paint_no, color_t *data, uint8_t is_icon) {
    uint16_t first_paint = is_icon ? app_icon_page_no : paint_page_no;
    if (paint_no + first_paint >= num_paint_saves) return;
    uint16_t page_no = paint_addr_begin +
        (paint_no + first_paint) * sizeof_paint_data_aspage;
    matrix_storage_load(page_no, (uint8_t *)data, sizeof_paint_data);
}

void iconShow(void) {
    clear();
    uint16_t icon_page_no = app_icon_page_no * sizeof_paint_data_aspage;
    if (!is_page_used(paint_addr_begin + icon_page_no) ||
        !is_page_used(paint_addr_begin + icon_page_no + 1) ||
        !is_page_used(paint_addr_begin + icon_page_no + 2)) {
        fill_logo();
    } else {
        matrix_load_paint(app_icon_page_no, led_array, 1);
    }
    sendLedArray();
}

int colorPaletteSelection(color_t *selected_color) {
    if (!selected_color) return -1;

    fill_logo();
    sendLedArray();
    for (;;) {
        int8_t selected = matrix_pressed_two();
        if (selected >= 0 && selected < NUM_LEDS) {
            *selected_color = colors[(uint8_t)selected];
            flushCanvas();
            return selected;
        }
        Delay_Ms(20);
    }
}

void bucketFill(void) {
    int8_t selected = no_button_pressed;
    while (selected == no_button_pressed) {
        selected = matrix_pressed_two();
        if (selected == no_button_pressed) Delay_Ms(20);
    }
    if (selected < 0 || selected >= NUM_LEDS) return;

    color_t target = canvas[(uint8_t)selected].color;
    uint8_t queue[NUM_LEDS];
    bool queued[NUM_LEDS] = {false};
    uint8_t head = 0;
    uint8_t tail = 0;
    queue[tail++] = (uint8_t)selected;
    queued[(uint8_t)selected] = true;

    while (head < tail) {
        uint8_t index = queue[head++];
        canvas[index].color = foreground;
        canvas[index].layer = FOREGROUND_LAYER;

        uint8_t neighbors[4];
        uint8_t count = 0;
        if (index % 8 > 0) neighbors[count++] = index - 1;
        if (index % 8 < 7) neighbors[count++] = index + 1;
        if (index >= 8) neighbors[count++] = index - 8;
        if (index + 8 < NUM_LEDS) neighbors[count++] = index + 8;

        for (uint8_t i = 0; i < count; i++) {
            uint8_t neighbor = neighbors[i];
            if (!queued[neighbor] &&
                canvas[neighbor].color.r == target.r &&
                canvas[neighbor].color.g == target.g &&
                canvas[neighbor].color.b == target.b) {
                queue[tail++] = neighbor;
                queued[neighbor] = true;
            }
        }
    }
}
#endif

int main(void) {
#ifndef FIRMWARE_BUILD_AS_MODULE
    SystemInit();
    ADC_init();
    i2c_init();
    init_storage();
#endif

    for (int i = 0; i < NUM_LEDS; i++) {
        canvas[i].layer = CLEARROUND_LAYER;
        canvas[i].color = clearground;
    }
    flushCanvas();
    while (1) {
        Delay_Ms(200);
        int8_t user_input = matrix_pressed_two();
        if (user_input == no_button_pressed) {
            if (matrix_joy_1_pressed()) {
                printf("Enter paint loading screen!\n");
                choose_load_page(rv_paint);
                Delay_Ms(1000);
                printf("Exit paint loading screen!\n");
            }
            else if (matrix_joy_2_pressed()) {
                brightness_control();
            }
            else if (matrix_joy_3_pressed()) {
                printf("Exit paint mode, entering save\n");
                choose_save_page(rv_paint);
                Delay_Ms(1000);
                printf("Exit paint Saving screen!\n");
            }
            else if (matrix_joy_4_pressed()) {
                colorPaletteSelection(&foreground);
            }
            else if (matrix_joy_6_pressed()) {
                colorPaletteSelection(&background);
            }
            else if (matrix_joy_7_pressed()) {
                appChosen = rv_code;
                printf("Exit paint mode, entering coding\n");
                Delay_Ms(500);
                break;
            }
            else if (matrix_joy_8_pressed()) {
                bucketFill();
                flushCanvas();
            }
            else if (matrix_joy_9_pressed()) {
                appChosen = rv_paint;
                printf("Clear\n");
                Delay_Ms(500);
                break;
            }
            continue;
        }
        printf("User input: %d\n", user_input);
        if (canvas[user_input].layer == CLEARROUND_LAYER) {
            canvas[user_input].color = foreground;
        }
        else if (canvas[user_input].layer == FOREGROUND_LAYER) {
            canvas[user_input].color = background;
        }
        else {
            canvas[user_input].color = clearground;
        }
        canvas[user_input].layer += 1;
        canvas[user_input].layer %= (CLEARROUND_LAYER + 1);
        flushCanvas();
    }
    return 0;
}
