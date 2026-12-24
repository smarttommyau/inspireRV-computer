# Test LED Strip Module

A simple testing firmware module that sends a smooth red-to-blue gradient to an external WS2812B LED strip.

## Configuration
- Define `LED_STRIP_LEN` at the top of [`test_led_strip.c`](file:///D:/my_programs/inspirerv-computer/modules/test_led_strip/test_led_strip.c) to set the number of LEDs in your strip.
- Outputs WS2812B data on `PA2` (`LED_PORT GPIOA`, `LED_PIN 2`).
