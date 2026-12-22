#include "../../template/inspire-matrix/matrix_app.h"
#include <stdio.h>

void painting_routine(void) {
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
                // save paint
                printf("Exit paint mode, entering save\n");
                choose_save_page(rv_paint);
                 Delay_Ms(1000);
                 printf("Exit paint Saving screen!\n");
                //break;
            }
            else if (matrix_joy_4_pressed()) {
                colorPaletteSelection(&foreground);
            }
            else if (matrix_joy_6_pressed()) {
                colorPaletteSelection(&background);
            }
            else if (matrix_joy_7_pressed()) {
                // save paint
                appChosen = rv_code;
                printf("Exit paint mode, entering coding\n");
                Delay_Ms(500);
                break;
            }
            else if (matrix_joy_8_pressed()) {
                // for (int i = 0; i < NUM_LEDS; i++) {
                //    canvas[i].layer = CLEARROUND_LAYER;
                //    canvas[i].color = clearground;
                // }
                bucketFill();
                flushCanvas();
            }
            else if (matrix_joy_9_pressed()) {
                // save paint
                appChosen = rv_paint;
                printf("Clear\n");
                Delay_Ms(500);
                break;
            }

            continue;
        }
        printf("User input: %d\n",user_input);
        // user sets canvas color
        if(canvas[user_input].layer == CLEARROUND_LAYER){
            canvas[user_input].color = foreground;
        }
        else if (canvas[user_input].layer == FOREGROUND_LAYER) {
            canvas[user_input].color = background;
        }
        else {// CLEARROUND_LAYER
            canvas[user_input].color = clearground;
        }
        canvas[user_input].layer += 1;
        canvas[user_input].layer %= (CLEARROUND_LAYER+1);
        printf("Canvas[%d] set to %s layer\n", user_input,
            canvas[user_input].layer == FOREGROUND_LAYER ? "FOREGROUND" : canvas[user_input].layer == BACKGROUND_LAYER ? "BACKGROUND":"CLEARGROUND");
        printf("Canvas color set to R:%d G:%d B:%d\n", canvas[user_input].color.r,
            canvas[user_input].color.g, canvas[user_input].color.b);
        /*for (int i = 0; i < NUM_LEDS; i++) {
            printf("Canva: %d\n",canvas[i].color);
        }*/
        flushCanvas();
    }
}

