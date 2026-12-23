#define TEMPLATE_NAME inspire_matrix
#define CH32V003_I2C_IMPLEMENTATION
#define INSPIRE_MATRIX_COLORS_IMPLEMENTATION

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ch32v003fun.h"
#include "ch32v003_i2c.h"
#if __has_include("selected_modules.h")
#include "selected_modules.h"
#endif
#define WS2812BSIMPLE_IMPLEMENTATION
#include "InspireRV-computer/driver.h"
#include "colors.h"
#include "fonts.h"
#include "music.h"
#include "matrix_display.h"
#define EEPROM_ADDR 0x52 // obtained from i2c_scan(), before shifting by 1 bit
#define init_status_addr_begin 0
#define init_status_addr_end 7
#define init_status_reg_size (init_status_addr_end - init_status_addr_begin + 1) // size  = 8
#define init_status_format "  %c "
#define init_status_data (uint8_t *)"IL000001"
#define page_status_addr_begin 8 // page 8
#define page_status_addr_end 511 // page 511
#define page_status_reg_size (page_status_addr_end - page_status_addr_begin + 1) // page size = 504

#define delay 1000

#include "matrix_app.h"
{{ module_for(i) {
{{ module_name::headers }}
}}}

app_selected appChosen;
canvas_t canvas[NUM_LEDS] = {0};

color_t clearground = {0, 0, 0};

static MatrixDisplay matrix_display;
static uint8_t matrix_brightness_divider = 10;

void init_storage(void) {
    if (!is_storage_initialized()) {
        reset_storage();
        printf("Storage initialized\n");
    }
    else {
        printf("Storage already initialized\n");
    }
}

uint8_t is_storage_initialized(void) {
    uint8_t data[init_status_reg_size];
    i2c_read(EEPROM_ADDR, init_status_addr_begin, I2C_REGADDR_2B, data, init_status_reg_size);
    for (uint8_t i = 0; i < init_status_reg_size; i++) {
        if (data[i] != *(init_status_data + i)) {
            return 0;
        }
    }
    return 1;
}

void reset_storage(void) {
    i2c_write(EEPROM_ADDR, init_status_addr_begin, I2C_REGADDR_2B, init_status_data,
        init_status_reg_size);
    Delay_Ms(3);
    for (uint16_t addr = page_status_addr_begin;
         addr < page_status_addr_begin + page_status_reg_size; addr++) {
        i2c_write(EEPROM_ADDR, addr, I2C_REGADDR_2B, (uint8_t[]){0}, sizeof(uint8_t));
        Delay_Ms(3);
    }
    printf("Storage reset\n");
}

static void set_page_status(uint16_t page_no, uint8_t status) {
    if (status > 1) return;
    if (page_no < page_status_addr_begin || page_no > page_status_addr_end) return;
    i2c_write(EEPROM_ADDR, page_no, I2C_REGADDR_2B, &status, sizeof(status));
    Delay_Ms(3);
}

uint8_t is_page_used(uint16_t page_no) {
    if (page_no < page_status_addr_begin || page_no > page_status_addr_end) return 0;
    uint8_t data = 0;
    i2c_read(EEPROM_ADDR, page_no, I2C_REGADDR_2B, &data, sizeof(data));
    return data;
}

void matrix_storage_save(uint16_t page_no, uint8_t page_count,
    uint8_t *data, uint16_t size) {
    for (uint16_t i = page_no; i < page_no + page_count; i++) {
        set_page_status(i, 1);
    }
    i2c_result_e err = i2c_write_pages(EEPROM_ADDR, page_no * page_size,
        I2C_REGADDR_2B, data, size);
    (void)err;
    Delay_Ms(3);
}

void matrix_storage_load(uint16_t page_no, uint8_t *data, uint16_t size) {
    i2c_read_pages(EEPROM_ADDR, page_no * page_size,
        I2C_REGADDR_2B, data, size);
    Delay_Ms(3);
}

void flushCanvas(void) {
    for (int i = 0; i < NUM_LEDS; i++) {
        set_color(i, canvas[i].color);
    }
    sendLedArray();
}

void red_screen(void) {
    fill_color((color_t){.r = 100, .g = 0, .b = 0});
    sendLedArray();
}

void blue_screen(void) {
    fill_color((color_t){.r = 0, .g = 0, .b = 100});
    sendLedArray();
}

void sendLedArray(void) {
    MatrixDisplay_Update(&matrix_display, led_array);
}

{{ module_for(i) {
int {{ module_name }}_main(void);
}}}

#if SELECTED_MODULE_COUNT > 0
static void run_module_by_index(uint8_t index) {
    switch (index) {
{{ module_for(i) {
        case {{ i }}:
            {{ module_name }}_main();
            break;
}}}
        default:
            red_screen();
            Delay_Ms(1000);
            break;
    }
}

static int8_t module_index_for_app(app_selected app) {
{{ module_for(i) {
    if (app == rv_code && strcmp(SELECTED_MODULE_{{ i }}, "coding_space") == 0) {
        return {{ i }};
    }
    if (app == rv_paint && strcmp(SELECTED_MODULE_{{ i }}, "painting_space") == 0) {
        return {{ i }};
    }
}}}
    return -1;
}

static void run_module_flow(uint8_t index) {
    while (1) {
        appChosen = (app_selected)-1;
        run_module_by_index(index);

        int8_t next_index = module_index_for_app(appChosen);
        if (next_index >= 0) {
            index = (uint8_t)next_index;
            continue;
        }
#if SELECTED_MODULE_COUNT == 1
        index = 0;
#else
        break;
#endif
    }
}
#endif

#if SELECTED_MODULE_COUNT > 1
static const color_t module_button_colors[9] = {
    {.r = 200, .g = 0,   .b = 0},   // Button 0 / JOY_1: Red
    {.r = 0,   .g = 200, .b = 0},   // Button 1 / JOY_2: Green
    {.r = 0,   .g = 0,   .b = 200}, // Button 2 / JOY_3: Blue
    {.r = 200, .g = 200, .b = 0},   // Button 3 / JOY_4: Yellow
    {.r = 0,   .g = 200, .b = 200}, // Button 4 / JOY_5: Cyan
    {.r = 200, .g = 0,   .b = 200}, // Button 5 / JOY_6: Magenta
    {.r = 255, .g = 120, .b = 0},   // Button 6 / JOY_7: Orange
    {.r = 200, .g = 200, .b = 200}, // Button 7 / JOY_8: White
    {.r = 120, .g = 0,   .b = 255}  // Button 8 / JOY_9: Purple
};
#endif

bool matrix_joy_1_pressed(void) { return JOY_1_pressed(); }
bool matrix_joy_2_pressed(void) { return JOY_2_pressed(); }
bool matrix_joy_3_pressed(void) { return JOY_3_pressed(); }
bool matrix_joy_4_pressed(void) { return JOY_4_pressed(); }
bool matrix_joy_5_pressed(void) { return JOY_5_pressed(); }
bool matrix_joy_6_pressed(void) { return JOY_6_pressed(); }
bool matrix_joy_7_pressed(void) { return JOY_7_pressed(); }
bool matrix_joy_8_pressed(void) { return JOY_8_pressed(); }
bool matrix_joy_9_pressed(void) { return JOY_9_pressed(); }
void matrix_play_tone(uint16_t freq, uint16_t dur) { JOY_sound(freq, dur); }

{{ coding_space::if {
{{ coding_space::matrix_save_opcode }}
{{ coding_space::matrix_load_opcode }}
}}}

{{ painting_space::if {
{{ painting_space::matrix_save_paint }}
{{ painting_space::matrix_load_paint }}
{{ painting_space::iconShow }}
{{ painting_space::palette_channel }}
{{ painting_space::displayColorPalette }}
{{ painting_space::colorPaletteSelection }}
{{ painting_space::bucketFill }}
{{ painting_space::led_display_paint_page_status }}
{{ painting_space::confirm_save_load }}
{{ painting_space::choose_paint_page }}
}}}

void brightness_control(void) {
    clear();
    set_color(0, (color_t){.r = 200, .g = 0, .b = 0});
    for (int i = 15; i >= 8; i--) {
        if (i > matrix_brightness_divider / 5 + 7) {
            set_color((uint8_t)i, (color_t){.r = 50, .g = 150, .b = 255});
        } else {
            set_color((uint8_t)i, (color_t){.r = 255, .g = 255, .b = 255});
        }
    }
    sendLedArray();

    while (1) {
        int8_t button = matrix_pressed_two();
        if (matrix_joy_9_pressed() || button == 0) break;
        if (button >= 8 && button <= 15) {
            matrix_brightness_divider = (uint8_t)((button - 8) * 5);
            uint8_t brightness = matrix_brightness_divider == 0
                ? 255 : (uint8_t)(255 / matrix_brightness_divider);
            MatrixDisplay_SetBrightness(&matrix_display, brightness);
            clear();
            set_color(0, (color_t){.r = 200, .g = 0, .b = 0});
            for (int i = 15; i >= 8; i--) {
                if (i > matrix_brightness_divider / 5 + 7) {
                    set_color((uint8_t)i,
                        (color_t){.r = 50, .g = 150, .b = 255});
                } else {
                    set_color((uint8_t)i,
                        (color_t){.r = 255, .g = 255, .b = 255});
                }
            }
            sendLedArray();
        }
        Delay_Ms(200);
    }
    flushCanvas();
}

#ifdef MODULE_HAS_coding_space
static void display_opcode_page_status(bool save_or_load) {
    static const color_t savefile_exists = {.r = 0, .g = 0, .b = 100};
    static const color_t savefile_empty = {.r = 0, .g = 100, .b = 0};

    clear();
    font_draw(save_or_load ? font_5 : font_L,
        (color_t){.r = 100, .g = save_or_load ? 50 : 0, .b = 0}, 19);
    for (uint8_t page = 0; page < opcode_page_no_max; page++) {
        uint16_t status_page = opcode_addr_begin +
            page * sizeof_opcode_data_aspage + opcode_page_no;
        set_color(page, is_page_used(status_page)
            ? savefile_exists : savefile_empty);
    }
    sendLedArray();
}

static bool confirm_opcode_page(uint8_t page, bool save_or_load) {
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

static void choose_opcode_page(bool save_or_load) {
    display_opcode_page_status(save_or_load);
    while (1) {
        int8_t page = matrix_pressed_two();
        if (page >= 0 && page < opcode_page_no_max) {
            uint16_t status_page = opcode_addr_begin +
                (uint8_t)page * sizeof_opcode_data_aspage + opcode_page_no;
            bool exists = is_page_used(status_page) != 0;
            if (!save_or_load && !exists) {
                fill_color((color_t){.r = 100, .g = 0, .b = 0});
                sendLedArray();
                Delay_Ms(1000);
                display_opcode_page_status(false);
                continue;
            }
            if (!confirm_opcode_page((uint8_t)page, save_or_load)) {
                display_opcode_page_status(save_or_load);
                continue;
            }

            if (save_or_load) {
                matrix_save_opcode((uint8_t)page, opCodeToStored);
            } else {
                matrix_load_opcode((uint8_t)page, opCodeToStored);
                for (uint8_t i = 0; i < _TOTAL_CODE_LINE; i++) {
                    opCodeStorage[i / 7][i % 7] = opCodeToStored[i];
                }
                currentPage = 1;
                toCodingSpace(currentPage);
            }
            Delay_Ms(1000);
            break;
        }
        if (matrix_joy_9_pressed()) break;
        Delay_Ms(200);
    }
    flushCanvas();
}
#endif

void choose_page(app_selected app_current, bool save_or_load) {
#ifdef MODULE_HAS_painting_space
    if (app_current == rv_paint) {
        choose_paint_page(save_or_load);
        return;
    }
#endif
#ifdef MODULE_HAS_coding_space
    if (app_current == rv_code) {
        choose_opcode_page(save_or_load);
        return;
    }
#endif
}

static void appRunningRoutine(void) {
#if SELECTED_MODULE_COUNT == 0
    while (1) {
        red_screen();
        Delay_Ms(1000);
    }
#else
    while (1) {
#if SELECTED_MODULE_COUNT == 1
        run_module_flow(0);
#else
        clear();
        for (uint8_t i = 0; i < SELECTED_MODULE_COUNT && i < 9; i++) {
            set_color(i, module_button_colors[i]);
        }
        sendLedArray();

        int8_t pressed = matrix_pressed_two();
        if (pressed >= 0 && pressed < SELECTED_MODULE_COUNT) {
            JOY_sound(1200, 100);
            run_module_flow((uint8_t)pressed);
        }
        Delay_Ms(100);
#endif
    }
#endif
}

int main(void) {
    SystemInit();
    ADC_init();
    clear();
    MatrixDisplay_Init(&matrix_display, GPIOA, 2);
    sendLedArray();
    Delay_Ms(delay);
    i2c_init();
    init_storage();
    JOY_sound(1000, 100);
{{ painting_space::if {
    // We can only display the icon if the painting space is included
    // , otherwise we do not have the underlying code to support it.
    iconShow();
}}}
    Delay_Ms(delay * 3);
    appRunningRoutine();
    Delay_Ms(delay);
    while (1) {
        if (JOY_Y_pressed()) {
            NVIC_SystemReset();
        }
        Delay_Ms(200);
    }
}
