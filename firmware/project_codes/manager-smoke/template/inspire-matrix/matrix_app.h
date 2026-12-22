#ifndef INSPIRE_MATRIX_APP_H
#define INSPIRE_MATRIX_APP_H

#include <stdbool.h>
#include <stdint.h>
#include "ch32v003fun.h"

#ifndef INSPIRE_MATRIX_COLORS_INCLUDED
#define INSPIRE_MATRIX_COLORS_DECLARATIONS_ONLY
#include "colors.h"
#undef INSPIRE_MATRIX_COLORS_DECLARATIONS_ONLY
#endif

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
extern const color_t opcodeColor;
extern const color_t valueColor;
extern color_t foreground;
extern color_t background;
extern color_t clearground;
extern color_t pageground;
extern color_t rvPointerColor;
extern color_t rvPendownColor;
extern color_t rvClearColor;
extern const int rvCodeNotes[];

extern uint8_t opCodeStorage[4][7];
extern uint8_t opCodeToStored[28];
extern uint8_t currentPage;

int8_t matrix_pressed_two(void);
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

void matrix_save_paint(uint16_t paint_no, color_t *data, uint8_t is_icon);
void matrix_load_paint(uint16_t paint_no, color_t *data, uint8_t is_icon);
void matrix_save_opcode(uint16_t opcode_no, uint8_t *data);
void matrix_load_opcode(uint16_t opcode_no, uint8_t *data);

#define save_paint(paint_no, data, is_icon) \
    matrix_save_paint((paint_no), (data), (is_icon))
#define load_paint(paint_no, data, is_icon) \
    matrix_load_paint((paint_no), (data), (is_icon))
#define save_opCode(opcode_no, data) matrix_save_opcode((opcode_no), (data))
#define load_opCode(opcode_no, data) matrix_load_opcode((opcode_no), (data))

void painting_routine(void);
void rv_code_routine(void);
void rvCodeRun(uint8_t direct_result);
void toCodingSpace(uint8_t curr_page);
void logoDisplay(void);

void init_storage(void);
void reset_storage(void);
void iconShow(void);
void brightness_control(void);
void led_display_paint_page_status(app_selected app_current, bool save_or_load);
bool confirm_save_load(int8_t button, bool save_or_load);
void flushCanvas(void);
int colorPaletteSelection(color_t *selectedColor);
void bucketFill(void);
void red_screen(void);
void sendLedArray(void);

#endif
