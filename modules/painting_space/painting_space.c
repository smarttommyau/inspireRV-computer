#include "../../template/inspire-matrix/matrix_app.h"
#include <stdio.h>

int main(void) {
#ifndef FIRMWARE_BUILD_AS_MODULE
    SystemInit();
    ADC_init();
    i2c_init();
    init_storage();
#endif

    for (int i = 0; i < NUM_LEDS; i++) {
        canvas[i].layer = CLEARROUND_LAYER;
        canvas[i].color = clearground;
    }
    flushCanvas();
    while (1) {
        Delay_Ms(200);
        int8_t user_input = matrix_pressed_two();
        if (user_input == no_button_pressed) {
            if (matrix_joy_1_pressed()) {
                printf("Enter paint loading screen!\n");
                choose_load_page(rv_paint);
                Delay_Ms(1000);
                printf("Exit paint loading screen!\n");
            }
            else if (matrix_joy_2_pressed()) {
                brightness_control();
            }
            else if (matrix_joy_3_pressed()) {
                printf("Exit paint mode, entering save\n");
                choose_save_page(rv_paint);
                Delay_Ms(1000);
                printf("Exit paint Saving screen!\n");
            }
            else if (matrix_joy_4_pressed()) {
                colorPaletteSelection(&foreground);
            }
            else if (matrix_joy_6_pressed()) {
                colorPaletteSelection(&background);
            }
            else if (matrix_joy_7_pressed()) {
                appChosen = rv_code;
                printf("Exit paint mode, entering coding\n");
                Delay_Ms(500);
                break;
            }
            else if (matrix_joy_8_pressed()) {
                bucketFill();
                flushCanvas();
            }
            else if (matrix_joy_9_pressed()) {
                appChosen = rv_paint;
                printf("Clear\n");
                Delay_Ms(500);
                break;
            }
            continue;
        }
        printf("User input: %d\n", user_input);
        if (canvas[user_input].layer == CLEARROUND_LAYER) {
            canvas[user_input].color = foreground;
        }
        else if (canvas[user_input].layer == FOREGROUND_LAYER) {
            canvas[user_input].color = background;
        }
        else {
            canvas[user_input].color = clearground;
        }
        canvas[user_input].layer += 1;
        canvas[user_input].layer %= (CLEARROUND_LAYER + 1);
        flushCanvas();
    }
    return 0;
}
