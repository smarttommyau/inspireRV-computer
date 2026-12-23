#define TEMPLATE_NAME inspire_matrix
#define CH32V003_I2C_IMPLEMENTATION
#define INSPIRE_MATRIX_COLORS_IMPLEMENTATION

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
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
{{ painting_space::colorPaletteSelection }}
{{ painting_space::bucketFill }}
}}}

void brightness_control(void) {
    if (matrix_brightness_divider == 1) matrix_brightness_divider = 6;
    else if (matrix_brightness_divider == 6) matrix_brightness_divider = 12;
    else matrix_brightness_divider = 1;
    MatrixDisplay_SetBrightness(&matrix_display,
        (uint8_t)(255 / matrix_brightness_divider));
}

void choose_page(app_selected app_current, bool save_or_load) {
    (void)app_current;
    (void)save_or_load;
}

static void appRunningRoutine(void) {
#if SELECTED_MODULE_COUNT == 0
    while (1) {
        red_screen();
        Delay_Ms(1000);
    }
#elif SELECTED_MODULE_COUNT == 1
    while (1) {
        run_module_by_index(0);
        Delay_Ms(500);
    }
#else
    while (1) {
        clear();
        for (uint8_t i = 0; i < SELECTED_MODULE_COUNT && i < 9; i++) {
            set_color(i, module_button_colors[i]);
        }
        sendLedArray();

        int8_t pressed = matrix_pressed_two();
        if (pressed >= 0 && pressed < SELECTED_MODULE_COUNT) {
            JOY_sound(1200, 100);
            run_module_by_index((uint8_t)pressed);
        }
        Delay_Ms(100);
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
