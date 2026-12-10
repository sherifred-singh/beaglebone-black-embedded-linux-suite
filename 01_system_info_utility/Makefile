# Makefile for 01_system_info_utility
# Target Architecture: ARMv7-A (TI AM3358 BeagleBone Black)

CC ?= arm-linux-gnueabihf-gcc
CFLAGS ?= -Wall -Wextra -O2 -std=gnu11
TARGET = bbb_sysinfo
SRCS = src/main.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

# Native compilation target for local x86 testing
native:
	gcc $(CFLAGS) -o $(TARGET)_x86 $(SRCS)

.PHONY: all clean native
