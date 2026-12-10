# Makefile for 07_systemd_sensor_logger

CC ?= arm-linux-gnueabihf-gcc
CFLAGS ?= -Wall -Wextra -O2 -std=gnu11 -pthread
LDFLAGS ?= -pthread
TARGET = bbb_sensor_logger
SRCS = src/logger_daemon.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/
	install -m 644 service/sensor_logger.service /etc/systemd/system/
	systemctl daemon-reload

clean:
	rm -f $(TARGET)

.PHONY: all clean install
