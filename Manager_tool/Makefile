.DEFAULT_GOAL := all
CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
TARGET := manager_tool
SOURCES := manager.c template_engine.c project_builder.c
HEADERS := manager_internal.h project_builder.h

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $@

run: $(TARGET)
	cd .. && ./Manager_tool/$(TARGET) --root .

clean:
	rm -f $(TARGET)