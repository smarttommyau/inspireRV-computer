#define CH32V003_I2C_IMPLEMENTATION

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "funconfig.h"
#include "ch32v003fun.h"
#include "ch32v003_i2c.h"
#include "music.h"
#include "driver.h"

int main(void) {
    SystemInit();
    i2c_init(); // Must have i2c_init() before JOY_sound() to ensure proper initialization of the speaker pin (PC3).

    // Startup beep test (matches template.c startup sound)
    JOY_sound(1000, 100);
    Delay_Ms(300);

    while (1) {
        // Play a simple musical scale: C4, D4, E4, F4, G4, A4, B4, C5
        int scale[] = {NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5};
        for (int i = 0; i < 8; i++) {
            JOY_sound(scale[i], 300);
            Delay_Ms(100);
        }
        Delay_Ms(1000);
    }

    return 0;
}
