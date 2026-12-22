.DEFAULT_GOAL := all
TARGET := template
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers/InspireRV-computer -I../../drivers/inspire-matrix-display
ADDITIONAL_C_FILES += \
	../../drivers/inspire-matrix-display/matrix_display.c \
	../../modules/painting_space/painting_space.c \
	../../modules/coding_space/coding_space.c

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
