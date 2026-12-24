#define CH32V003_I2C_IMPLEMENTATION
#define WS2812BSIMPLE_IMPLEMENTATION

#include "ch32v003fun.h"
#include "ws2812b_simple.h"
#include <stdint.h>

// ==========================================
// CONFIGURATION: Set LED strip length here
// ==========================================
#define LED_STRIP_LEN 10

// set this yourself, the GPIO port and pin where the LED strip is connected
#define LED_PORT GPIOC
#define LED_PIN  7

// Helper to generate a completely different, vibrant color for each LED index
static void get_distinct_color(int index, uint8_t *r, uint8_t *g, uint8_t *b) {

    switch (index%6) {
        case 0: *r = 100; *g = 0; *b = 0; break;          // Red to Yellow
        case 1: *r = 0; *g = 100; *b = 0; break;    // Yellow to Green
        case 2: *r = 0; *g = 0; *b = 100; break;          // Green to Cyan
        case 3: *r = 0; *g = 100; *b = 100; break;    // Cyan to Blue
        case 4: *r = 100; *g = 0; *b = 100; break;          // Blue to Magenta
        default: *r = 100; *g = 0; *b = 100; break;   // Magenta to Red
    }
}

int main(void) {
    SystemInit();

    // WS2812B buffer in GRB order
    // 3 bytes per LED: [Green, Red, Blue]
    uint8_t strip_buffer[LED_STRIP_LEN * 3];

    // Populate buffer so that every LED has a completely different color across the color spectrum
    for (int i = 0; i < LED_STRIP_LEN; i++) {
        uint8_t r, g, b;
        get_distinct_color(i, &r, &g, &b);

        // WS2812B expects GRB order
        strip_buffer[i * 3 + 0] = g;
        strip_buffer[i * 3 + 1] = r;
        strip_buffer[i * 3 + 2] = b;
    }

    while (1) {
        // Send distinct color buffer to LED strip
        WS2812BSimpleSend(LED_PORT, LED_PIN, strip_buffer, sizeof(strip_buffer));
        Delay_Ms(100);
    }

    return 0;
}
