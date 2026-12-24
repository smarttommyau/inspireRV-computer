.DEFAULT_GOAL := all
TARGET := test_music
CH32V003FUN ?= ../../drivers/Hardware
EXTRA_CFLAGS += -I../../drivers/InspireRV-computer -I../../data

include $(CH32V003FUN)/ch32v003fun.mk

.PHONY: all clean
all: build

clean: cv_clean
