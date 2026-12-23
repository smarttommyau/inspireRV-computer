#ifndef PAINTING_SPACE_H
#define PAINTING_SPACE_H

#include "colors.h"

#define paint_addr_begin 8
#define sizeof_paint_data (3 * NUM_LEDS)
#define sizeof_paint_data_aspage (sizeof_paint_data / page_size)
#define paint_addr_end (paint_addr_begin + 8 * sizeof_paint_data_aspage - 1)
#define paint_page_no 0
#define paint_page_no_max (8 * sizeof_paint_data_aspage)
#define num_paint_saves (paint_page_no_max / sizeof_paint_data_aspage)
#define app_icon_page_no 0
#define app_icon_page_no_max paint_page_no_max

extern color_t foreground;
extern color_t background;

void matrix_save_paint(uint16_t paint_no, color_t *data, uint8_t is_icon);
void matrix_load_paint(uint16_t paint_no, color_t *data, uint8_t is_icon);
void iconShow(void);
void displayColorPalette(int16_t offsetr, int16_t offsetg, int16_t offsetb);
int colorPaletteSelection(color_t *selected_color);
void bucketFill(void);
void led_display_paint_page_status(bool save_or_load);
bool confirm_save_load(uint8_t page, bool save_or_load);
void choose_paint_page(bool save_or_load);

#define save_paint(paint_no, data, is_icon) \
    matrix_save_paint((paint_no), (data), (is_icon))
#define load_paint(paint_no, data, is_icon) \
    matrix_load_paint((paint_no), (data), (is_icon))

#endif
