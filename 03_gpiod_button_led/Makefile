# Makefile for 03_gpiod_button_led
# Requires libgpiod library on target (sudo apt install libgpiod-dev)

CC ?= arm-linux-gnueabihf-gcc
CFLAGS ?= -Wall -Wextra -O2 -std=gnu11
LDFLAGS ?= -lgpiod
TARGET = bbb_gpiod_ctrl
SRCS = src/main.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
