# InspireTree Driver

> **FIXME: draft**

The driver sends one logical WS2812B color for each tree level. Physical LEDs
within a level are treated as one logical light. It also reads the front and
back button ladders as matrix-style ADC values; the returned button index is
the logical level index, or `INSPIRE_TREE_NO_BUTTON` when no button is detected.

The caller supplies all three connections when calling `InspireTree_Init`:
the WS2812 data GPIO, the front-button ADC channel, and the back-button ADC
channel. This keeps board-specific wiring in the application rather than
hardcoding it in the driver. Initialization returns `false` if the object,
GPIO, pin number, or ADC channel is invalid.

`InspireTree_ShowLevels` accepts a color array and its logical level count.
The count must be between 1 and `INSPIRE_TREE_MAX_LEVELS`. WS2812 output uses
GRB byte order.

The Inspire Matrix test module demonstrates initialization and control:
[`inspire_tree_test.c`](../../modules/inspire_tree_test/inspire_tree_test.c).
No emulator is provided yet.
