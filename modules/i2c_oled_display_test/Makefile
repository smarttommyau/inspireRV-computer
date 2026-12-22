.DEFAULT_GOAL := all
TARGET := i2c_oled_display_test
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers/SH1106

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
