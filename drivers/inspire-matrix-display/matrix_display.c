#include "matrix_display.h"

#define WS2812BSIMPLE_IMPLEMENTATION
#include "ws2812b_simple.h"

void MatrixDisplay_Init(MatrixDisplay *display, GPIO_TypeDef *port, int pin) {
    display->port = port;
    display->pin = pin;
    display->brightness = MATRIX_DISPLAY_DEFAULT_BRIGHTNESS;
}

void MatrixDisplay_SetBrightness(MatrixDisplay *display, uint8_t brightness) {
    display->brightness = brightness;
}

void MatrixDisplay_Update(const MatrixDisplay *display,
    const color_t pixels[MATRIX_DISPLAY_PIXEL_COUNT]) {
    uint8_t output[MATRIX_DISPLAY_PIXEL_COUNT * 3];
    for (uint8_t i = 0; i < MATRIX_DISPLAY_PIXEL_COUNT; i++) {
        output[i * 3] =
            (uint16_t)pixels[i].g * display->brightness / 255;
        output[i * 3 + 1] =
            (uint16_t)pixels[i].r * display->brightness / 255;
        output[i * 3 + 2] =
            (uint16_t)pixels[i].b * display->brightness / 255;
    }
    WS2812BSimpleSend(display->port, display->pin, output, sizeof(output));
}
