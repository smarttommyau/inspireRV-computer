.DEFAULT_GOAL := all
TARGET := main
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers $(addprefix -I,$(wildcard ../../drivers/*)) -I../../data -I../../Utils -DFIRMWARE_BUILD_AS_MODULE
ADDITIONAL_C_FILES += \
	../../drivers/inspire-matrix-display/matrix_display.c

-include selected_modules.mk

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
