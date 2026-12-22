#ifndef INSPIRE_MATRIX_DISPLAY_H
#define INSPIRE_MATRIX_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "ch32v003fun.h"

#define MATRIX_DISPLAY_WIDTH 8
#define MATRIX_DISPLAY_HEIGHT 8
#define MATRIX_DISPLAY_PIXEL_COUNT (MATRIX_DISPLAY_WIDTH * MATRIX_DISPLAY_HEIGHT)

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} MatrixDisplay_Color;

typedef struct {
    uint8_t pixels[MATRIX_DISPLAY_PIXEL_COUNT][3];
    GPIO_TypeDef *port;
    int pin;
    uint8_t brightness;
} MatrixDisplay;

void MatrixDisplay_Init(MatrixDisplay *display, GPIO_TypeDef *port, int pin);
bool MatrixDisplay_SetPixel(MatrixDisplay *display, uint8_t index, MatrixDisplay_Color color);
bool MatrixDisplay_SetPixelXY(MatrixDisplay *display, uint8_t x, uint8_t y, MatrixDisplay_Color color);
void MatrixDisplay_SetBrightness(MatrixDisplay *display, uint8_t brightness);
void MatrixDisplay_Clear(MatrixDisplay *display);
void MatrixDisplay_Update(MatrixDisplay *display);

#endif
