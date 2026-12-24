MODULES := pong maze color_selector 3dpaint test_buttons_detection servo_control \
	servo_control_with_oled_insights i2c_oled_display_test pin_test test_led_strip
EMULATOR_MODULES := pong maze color_selector 3dpaint test_buttons_detection
MATRIX_TEMPLATE := ../template/inspire-matrix

.PHONY: all emulator clean

all:
	@set -e; for module in $(MODULES); do $(MAKE) -C $$module; done
	$(MAKE) -C $(MATRIX_TEMPLATE) build

emulator:
	@set -e; for module in $(EMULATOR_MODULES); do $(MAKE) -C $$module emulator; done

clean:
	@set -e; for module in $(MODULES); do $(MAKE) -C $$module clean; done
	$(MAKE) -C $(MATRIX_TEMPLATE) clean
