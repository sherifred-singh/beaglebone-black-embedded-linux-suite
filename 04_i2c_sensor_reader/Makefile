# Makefile for 04_i2c_sensor_reader

CC ?= arm-linux-gnueabihf-gcc
CFLAGS ?= -Wall -Wextra -O2 -std=gnu11
TARGET = bbb_i2c_reader
SRCS = src/main.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
