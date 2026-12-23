#ifndef INSPIRE_MATRIX_APP_H
#define INSPIRE_MATRIX_APP_H

#include <stdbool.h>
#include <stdint.h>
#ifndef WS2812BSIMPLE_IMPLEMENTATION
#define WS2812BSIMPLE_IMPLEMENTATION
#define INSPIRE_MATRIX_UNDEFINE_DRIVER_IMPLEMENTATION
#endif
#include "InspireRV-computer/driver.h"
#ifdef INSPIRE_MATRIX_UNDEFINE_DRIVER_IMPLEMENTATION
#undef INSPIRE_MATRIX_UNDEFINE_DRIVER_IMPLEMENTATION
#undef WS2812BSIMPLE_IMPLEMENTATION
#endif

#include "colors.h"

#define page_size 64

#ifndef no_button_pressed
#define no_button_pressed (-1)
#endif

typedef enum _app_selected {
    paint = 0,
    music = 1,
    rec = 2,
    risc_v_code = 3,
    game_tic_tac_toe = 4,
    game_snake = 5,
    robot_car = 6,
    rv_code = 7,
    rv_music = 8,
    rv_paint = 9
} app_selected;

typedef struct {
    enum {
        FOREGROUND_LAYER,
        BACKGROUND_LAYER,
        CLEARROUND_LAYER,
        PAGEGROUND_LAYER
    } layer;
    color_t color;
} canvas_t;

extern app_selected appChosen;
extern canvas_t canvas[NUM_LEDS];
extern color_t clearground;
extern const int rvCodeNotes[];

void matrix_play_tone(uint16_t freq, uint16_t dur);
bool matrix_joy_1_pressed(void);
bool matrix_joy_2_pressed(void);
bool matrix_joy_3_pressed(void);
bool matrix_joy_4_pressed(void);
bool matrix_joy_5_pressed(void);
bool matrix_joy_6_pressed(void);
bool matrix_joy_7_pressed(void);
bool matrix_joy_8_pressed(void);
bool matrix_joy_9_pressed(void);

void choose_page(app_selected app_current, bool save_or_load);
#define choose_save_page(app_current) choose_page(app_current, true)
#define choose_load_page(app_current) choose_page(app_current, false)

void matrix_storage_save(uint16_t page_no, uint8_t page_count,
    uint8_t *data, uint16_t size);
void matrix_storage_load(uint16_t page_no, uint8_t *data, uint16_t size);

void init_storage(void);
void reset_storage(void);
uint8_t is_storage_initialized(void);
uint8_t is_page_used(uint16_t page_no);
void brightness_control(void);
void flushCanvas(void);
void red_screen(void);
void sendLedArray(void);

#endif
