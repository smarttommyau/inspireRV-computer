.DEFAULT_GOAL := all
TARGET := servo_control_with_oled_insights
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers/InspireRV-computer -I../../drivers/Servo \
	-I../../drivers/SH1106 -I../../data -I../../drivers/inspire-matrix-display
ADDITIONAL_C_FILES += ../../drivers/inspire-matrix-display/matrix_display.c

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean emulator
all: build

clean: cv_clean
	$(MAKE) -f Makefile-emulator clean

emulator:
	$(MAKE) -f Makefile-emulator
