.DEFAULT_GOAL := all
TARGET := 3dpaint
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers/Inspire3D-risc-v -I../../drivers/Inspire3D-display -DINSPIRE3D_PAINT_MCU

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean emulator
all: build

clean: cv_clean
	$(MAKE) -f Makefile-emulator clean

emulator:
	$(MAKE) -f Makefile-emulator
