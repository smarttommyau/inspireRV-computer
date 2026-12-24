# InspireTree Test

> **FIXME: draft**

Build with `make` from this directory. The test drives eight logical levels;
change `TREE_TEST_LEVELS` in `inspire_tree_test.c` to match the attached tree.

Connect Inspire Matrix R1/PC7 to InspireTree IN, an ADC-capable MCU pin to S1,
and an ADC-capable MCU pin to S2. The current example assigns PD2 to S1 and
PA1 to S2. Those ADC channels are set in the test program, not the driver.

Each front-button press stops color animation for its reported level. The
corresponding back-button press resumes it. The Inspire Matrix display shows
the current level colors on its top row and running/stopped state on its
bottom row.
