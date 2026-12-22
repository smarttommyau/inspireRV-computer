CC ?= gcc
ROOT_DIR := ../..
EMULATOR_DIR := $(ROOT_DIR)/drivers/Emulators
INSPIRE3D_RISCV_DIR := $(ROOT_DIR)/drivers/Inspire3D-risc-v
INSPIRE3D_DISPLAY_DIR := $(ROOT_DIR)/drivers/Inspire3D-display
DRIVER_EMU_DIR := $(INSPIRE3D_RISCV_DIR)/Emu
DISPLAY_EMU_DIR := $(INSPIRE3D_DISPLAY_DIR)/Emu

CPPFLAGS += -I$(EMULATOR_DIR) -I$(DRIVER_EMU_DIR) -I$(DISPLAY_EMU_DIR)
CPPFLAGS += -I$(INSPIRE3D_RISCV_DIR) -I$(INSPIRE3D_DISPLAY_DIR)
CPPFLAGS += -I$(ROOT_DIR)/drivers -DINSPIRE3D_RISCV_EMULATOR
CPPFLAGS += -I$(ROOT_DIR)/drivers/Hardware
CPPFLAGS += -I$(ROOT_DIR)/data -I$(ROOT_DIR)/Utils -I.
CFLAGS ?= -g -O0 -Wall -Wextra -Wshadow
ifeq ($(OS),Windows_NT)
LDFLAGS += -lws2_32
else
LDFLAGS += -pthread
endif

SOURCES := $(TARGET).c $(wildcard $(EMULATOR_DIR)/*.c)
HEADERS := $(wildcard $(EMULATOR_DIR)/*.h $(INSPIRE3D_RISCV_DIR)/*.h $(INSPIRE3D_DISPLAY_DIR)/*.h)
HEADERS += $(wildcard $(DRIVER_EMU_DIR)/*.h $(DISPLAY_EMU_DIR)/*.h $(ROOT_DIR)/drivers/Hardware/*.h)
HEADERS += $(wildcard $(ROOT_DIR)/data/*.h $(ROOT_DIR)/Utils/*.h)

.DEFAULT_GOAL := all
.PHONY: all clean

all: $(TARGET)-emulator

$(TARGET)-emulator: $(SOURCES) $(HEADERS) Makefile-emulator ../emulator.mk
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) -o $@

clean:
	rm -f $(TARGET)-emulator
