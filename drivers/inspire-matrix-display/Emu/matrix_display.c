#include "../matrix_display.h"
#include "open_html.h"
#include "ws2812b_simple.h"
#include "ws.h"

#include <stdbool.h>
#include <stdio.h>

#ifndef INSPIRE_MATRIX_DISPLAY_EMULATOR_PORT
#define INSPIRE_MATRIX_DISPLAY_EMULATOR_PORT 8001
#endif

#ifndef INSPIRE_MATRIX_DISPLAY_EMULATOR_HTML_PATH
#define INSPIRE_MATRIX_DISPLAY_EMULATOR_HTML_PATH \
    "../../drivers/inspire-matrix-display/Emu/index.html"
#endif

static bool matrix_display_emulator_initialized;

static void matrix_display_emulator_onopen(ws_cli_conn_t client) {
    printf("Inspire Matrix display emulator connected: %s:%s\n",
        ws_getaddress(client), ws_getport(client));
}

static void matrix_display_emulator_init(void) {
    if (matrix_display_emulator_initialized) {
        return;
    }

    if (ws_socket(&(struct ws_server){
            .host = "127.0.0.1",
            .port = INSPIRE_MATRIX_DISPLAY_EMULATOR_PORT,
            .thread_loop = 1,
            .timeout_ms = 1000,
            .evs = {.onopen = matrix_display_emulator_onopen}
        }) != 0) {
        fprintf(stderr, "Failed to start Inspire Matrix display emulator server\n");
        return;
    }

    matrix_display_emulator_initialized = true;
    if (emulator_open_html(INSPIRE_MATRIX_DISPLAY_EMULATOR_HTML_PATH) != 0) {
        fprintf(stderr, "Failed to open Inspire Matrix emulator page: %s\n",
            INSPIRE_MATRIX_DISPLAY_EMULATOR_HTML_PATH);
    }
}

void MatrixDisplay_Init(MatrixDisplay *display, GPIO_TypeDef *port, int pin) {
    matrix_display_emulator_init();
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
    WS2812BEmulatorSend(INSPIRE_MATRIX_DISPLAY_EMULATOR_PORT, output, sizeof(output));
}
