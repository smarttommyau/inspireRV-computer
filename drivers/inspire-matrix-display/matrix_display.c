#include "matrix_display.h"

#define WS2812BSIMPLE_IMPLEMENTATION
#include "ws2812b_simple.h"

void MatrixDisplay_Init(MatrixDisplay *display, GPIO_TypeDef *port, int pin) {
    display->port = port;
    display->pin = pin;
    display->brightness = 255;
    MatrixDisplay_Clear(display);
}

bool MatrixDisplay_SetPixel(MatrixDisplay *display, uint8_t index, MatrixDisplay_Color color) {
    if (index >= MATRIX_DISPLAY_PIXEL_COUNT) {
        return false;
    }

    display->pixels[index][0] = color.g;
    display->pixels[index][1] = color.r;
    display->pixels[index][2] = color.b;
    return true;
}

bool MatrixDisplay_SetPixelXY(MatrixDisplay *display, uint8_t x, uint8_t y, MatrixDisplay_Color color) {
    if (x >= MATRIX_DISPLAY_WIDTH || y >= MATRIX_DISPLAY_HEIGHT) {
        return false;
    }

    return MatrixDisplay_SetPixel(display, (uint8_t)(y * MATRIX_DISPLAY_WIDTH + x), color);
}

void MatrixDisplay_SetBrightness(MatrixDisplay *display, uint8_t brightness) {
    display->brightness = brightness;
}

void MatrixDisplay_Clear(MatrixDisplay *display) {
    for (uint8_t i = 0; i < MATRIX_DISPLAY_PIXEL_COUNT; i++) {
        display->pixels[i][0] = 0;
        display->pixels[i][1] = 0;
        display->pixels[i][2] = 0;
    }
}

void MatrixDisplay_Update(MatrixDisplay *display) {
    uint8_t output[MATRIX_DISPLAY_PIXEL_COUNT * 3];
    for (uint8_t i = 0; i < MATRIX_DISPLAY_PIXEL_COUNT; i++) {
        for (uint8_t channel = 0; channel < 3; channel++) {
            output[i * 3 + channel] =
                (uint16_t)display->pixels[i][channel] * display->brightness / 255;
        }
    }
    WS2812BSimpleSend(display->port, display->pin, output, sizeof(output));
}
