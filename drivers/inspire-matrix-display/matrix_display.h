#ifndef INSPIRE_MATRIX_DISPLAY_H
#define INSPIRE_MATRIX_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "ch32v003fun.h"
#include "color.h"

#define MATRIX_DISPLAY_WIDTH 8
#define MATRIX_DISPLAY_HEIGHT 8
#define MATRIX_DISPLAY_PIXEL_COUNT (MATRIX_DISPLAY_WIDTH * MATRIX_DISPLAY_HEIGHT)
#define MATRIX_DISPLAY_DEFAULT_BRIGHTNESS 25

typedef struct {
    GPIO_TypeDef *port;
    int pin;
    uint8_t brightness;
} MatrixDisplay;

void MatrixDisplay_Init(MatrixDisplay *display, GPIO_TypeDef *port, int pin);
void MatrixDisplay_SetBrightness(MatrixDisplay *display, uint8_t brightness);
void MatrixDisplay_Update(const MatrixDisplay *display,
    const color_t pixels[MATRIX_DISPLAY_PIXEL_COUNT]);

#endif
