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

static uint8_t palette_channel(uint8_t color, int16_t offset);

int colorPaletteSelection(color_t *selected_color) {
    if (!selected_color) return -1;

    int16_t offsetr = 0;
    int16_t offsetg = 0;
    int16_t offsetb = 0;
    displayColorPalette(offsetr, offsetg, offsetb);

    while (1) {
        Delay_Ms(200);
        int8_t selected = matrix_pressed_two();
        if (matrix_joy_1_pressed()) {
            offsetr = (offsetr + 10) % 250;
        } else if (matrix_joy_2_pressed()) {
            offsetg = (offsetg + 10) % 250;
        } else if (matrix_joy_3_pressed()) {
            offsetb = (offsetb + 10) % 250;
        } else if (matrix_joy_4_pressed()) {
            offsetr = (offsetr - 10) % 250;
        } else if (matrix_joy_5_pressed()) {
            offsetg = (offsetg - 10) % 250;
        } else if (matrix_joy_6_pressed()) {
            offsetb = (offsetb - 10) % 250;
        } else if (matrix_joy_9_pressed()) {
            flushCanvas();
            return 1;
        } else if (selected >= 0 && selected < NUM_LEDS) {
            *selected_color = (color_t) {
                .r = palette_channel(colors[(uint8_t)selected].r, offsetr),
                .g = palette_channel(colors[(uint8_t)selected].g, offsetg),
                .b = palette_channel(colors[(uint8_t)selected].b, offsetb)
            };
            printf("Selected color: R:%d G:%d B:%d\n",
                selected_color->r, selected_color->g, selected_color->b);
            flushCanvas();
            return 0;
        } else {
            continue;
        }
        displayColorPalette(offsetr, offsetg, offsetb);
    }
}

static uint8_t palette_channel(uint8_t color, int16_t offset) {
    int16_t adjusted = ((int16_t)color + offset) % 256;
    if (adjusted < 0) adjusted = -adjusted;
    return (uint8_t)adjusted;
}

void displayColorPalette(int16_t offsetr, int16_t offsetg, int16_t offsetb) {
    for (uint8_t i = 0; i < NUM_LEDS; i++) {
        set_color(i, (color_t) {
            .r = palette_channel(colors[i].r, offsetr),
            .g = palette_channel(colors[i].g, offsetg),
            .b = palette_channel(colors[i].b, offsetb)
        });
    }
    sendLedArray();
}

void bucketFill(void) {
    color_t fill_color = {0, 0, 0};
    if (colorPaletteSelection(&fill_color) != 0) return;

    Delay_Ms(500);
    int8_t selected = no_button_pressed;
    while (selected == no_button_pressed && !matrix_joy_9_pressed()) {
        selected = matrix_pressed_two();
        if (selected == no_button_pressed) Delay_Ms(200);
    }
    if (selected < 0 || selected >= NUM_LEDS) return;

    color_t target = canvas[(uint8_t)selected].color;
    uint8_t queue[NUM_LEDS];
    bool visited[NUM_LEDS] = {false};
    uint8_t head = 0;
    uint8_t tail = 0;
    queue[tail++] = (uint8_t)selected;
    visited[(uint8_t)selected] = true;

    while (head < tail) {
        uint8_t index = queue[head++];
        if (canvas[index].color.r != target.r ||
            canvas[index].color.g != target.g ||
            canvas[index].color.b != target.b) {
            continue;
        }
        canvas[index].color = fill_color;

        uint8_t neighbors[4];
        uint8_t count = 0;
        if (index % 8 > 0) neighbors[count++] = index - 1;
        if (index % 8 < 7) neighbors[count++] = index + 1;
        if (index >= 8) neighbors[count++] = index - 8;
        if (index + 8 < NUM_LEDS) neighbors[count++] = index + 8;

        for (uint8_t i = 0; i < count; i++) {
            uint8_t neighbor = neighbors[i];
            if (!visited[neighbor] &&
                canvas[neighbor].color.r == target.r &&
                canvas[neighbor].color.g == target.g &&
                canvas[neighbor].color.b == target.b) {
                queue[tail++] = neighbor;
                visited[neighbor] = true;
            }
        }
    }
}

void led_display_paint_page_status(bool save_or_load) {
    static const color_t savefile_exists = {.r = 0, .g = 0, .b = 100};
    static const color_t savefile_empty = {.r = 0, .g = 100, .b = 0};

    clear();
    font_draw(save_or_load ? font_5 : font_L,
        (color_t){.r = 100, .g = save_or_load ? 50 : 0, .b = 0}, 19);
    for (uint8_t page = 0; page < num_paint_saves; page++) {
        uint16_t first_status_page =
            paint_addr_begin + page * sizeof_paint_data_aspage;
        bool exists = true;
        for (uint8_t part = 0; part < sizeof_paint_data_aspage; part++) {
            if (!is_page_used(first_status_page + part)) {
                exists = false;
                break;
            }
        }
        set_color(page, exists ? savefile_exists : savefile_empty);
    }
    sendLedArray();
}

bool confirm_save_load(uint8_t page, bool save_or_load) {
    clear();
    font_draw(save_or_load ? font_5 : font_L,
        (color_t){.r = 100, .g = save_or_load ? 50 : 0, .b = 0}, 21);
    font_draw(font_list[page], (color_t){.r = 100, .g = 0, .b = 0}, 17);
    set_color(8, (color_t){.r = 0, .g = 100, .b = 0});
    set_color(15, (color_t){.r = 100, .g = 0, .b = 0});
    sendLedArray();

    while (1) {
        int8_t selection = matrix_pressed_two();
        if (selection == 8 || selection == 15) return selection == 8;
        if (matrix_joy_9_pressed()) return false;
        Delay_Ms(200);
    }
}

void choose_paint_page(bool save_or_load) {
    led_display_paint_page_status(save_or_load);

    while (1) {
        int8_t page = matrix_pressed_two();
        if (page >= 0 && page < num_paint_saves) {
            uint16_t first_status_page =
                paint_addr_begin + (uint8_t)page * sizeof_paint_data_aspage;
            bool exists = true;
            for (uint8_t part = 0; part < sizeof_paint_data_aspage; part++) {
                if (!is_page_used(first_status_page + part)) {
                    exists = false;
                    break;
                }
            }

            if (!save_or_load && !exists) {
                fill_color((color_t){.r = 100, .g = 0, .b = 0});
                sendLedArray();
                Delay_Ms(1000);
                led_display_paint_page_status(false);
                continue;
            }
            if (!confirm_save_load((uint8_t)page, save_or_load)) {
                led_display_paint_page_status(save_or_load);
                continue;
            }

            if (save_or_load) {
                color_t paint_data[NUM_LEDS];
                for (uint8_t i = 0; i < NUM_LEDS; i++) {
                    paint_data[i] = canvas[i].color;
                }
                matrix_save_paint((uint8_t)page, paint_data, 1);
            } else {
                color_t paint_data[NUM_LEDS];
                matrix_load_paint((uint8_t)page, paint_data, 1);
                for (uint8_t i = 0; i < NUM_LEDS; i++) {
                    canvas[i].color = paint_data[i];
                }
            }
            break;
        }

        if (matrix_joy_9_pressed()) break;
        Delay_Ms(200);
    }
    flushCanvas();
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
