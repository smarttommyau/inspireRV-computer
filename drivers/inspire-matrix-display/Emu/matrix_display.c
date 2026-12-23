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
    WS2812BEmulatorSend(INSPIRE_MATRIX_DISPLAY_EMULATOR_PORT, output, sizeof(output));
}
