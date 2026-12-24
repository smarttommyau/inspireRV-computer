.DEFAULT_GOAL := all
TARGET := inspire_tree_test
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers \
	-I../../drivers/inspire-matrix-display \
	-I../../drivers/Hardware \
	-I../../data
ADDITIONAL_C_FILES += ../../drivers/inspire-matrix-display/matrix_display.c

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
