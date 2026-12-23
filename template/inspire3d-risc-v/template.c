#define TEMPLATE_NAME inspire3d_risc_v
#define INSPIRE3D_DISPLAY_COMMON_COLOR
#define CH32V003_I2C_IMPLEMENTATION

#include "ch32v003fun.h"
#include <stdio.h>
#include <stdbool.h>
#include "Inspire3D-risc-v/driver.h"
#include "inspire3d_display.h"

#if __has_include("selected_modules.h")
#include "selected_modules.h"
#endif

{{ module_for(i) {
int module_{{ module_get(i) }}_main(void);
}}}

static char display_buffer[sizeof(Inspire3D_Display)];
static Inspire3D_Display *display = (Inspire3D_Display *)display_buffer;

static void run_module_by_index(uint8_t index) {
    switch (index) {
{{ module_for(i) {
        case {{ i }}:
            module_{{ module_get(i) }}_main();
            break;
}}}
        default:
            break;
    }
}

void setup(void) {
    SystemInit();
    GPIO_ADCinit();
    MY_I2C_init();

    Inspire3D_Display_Init(display, GPIOA, PA2);
    Inspire3D_Display_Clear(display);
}

int main(void) {
    setup();
#if SELECTED_MODULE_COUNT == 1
    run_module_by_index(0);
#elif SELECTED_MODULE_COUNT > 1
    uint8_t current_selection = 0;
    while (1) {
        Inspire3D_Display_Clear(display);
        for (uint8_t i = 0; i < SELECTED_MODULE_COUNT && i < 125; i++) {
            Inspire3D_Color col = (i == current_selection) ? Inspire3D_Color_Green : Inspire3D_Color_Blue;
            Inspire3D_Display_SetColor(display, i, col);
        }
        Inspire3D_Display_Update(display);
        Delay_Ms(150);

        ARROW_KEY arrow = arrow_key_down(arrow_key_read_ADC());
        ABCD_KEY abcd = abcd_key_down(abcd_key_read_ADC());

        if (arrow == ARROW_RIGHT || arrow == ARROW_DOWN) {
            current_selection = (current_selection + 1) % SELECTED_MODULE_COUNT;
        } else if (arrow == ARROW_LEFT || arrow == ARROW_UP) {
            current_selection = (current_selection + SELECTED_MODULE_COUNT - 1) % SELECTED_MODULE_COUNT;
        } else if (abcd == ABCD_A || abcd == ABCD_C) {
            run_module_by_index(current_selection);
        }
    }
#else
    while (1) {
        Inspire3D_Display_SetBGColor(display, Inspire3D_Color_Red);
        Inspire3D_Display_Update(display);
        Delay_Ms(1000);
    }
#endif
    return 0;
}
