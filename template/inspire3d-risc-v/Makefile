.DEFAULT_GOAL := all
TARGET := main
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers/Inspire3D-risc-v -I../../drivers/Inspire3D-display -DFIRMWARE_BUILD_AS_MODULE

-include selected_modules.mk

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
