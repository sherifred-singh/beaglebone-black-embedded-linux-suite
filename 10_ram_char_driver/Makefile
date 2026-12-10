# Makefile for 10_ram_char_driver (Kernel Driver + Userspace Test App)
# Target: BeagleBone Black (TI AM3358)

obj-m += ram_char_driver.o
ram_char_driver-objs := driver/ram_char_driver.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)
CC ?= arm-linux-gnueabihf-gcc

all: modules test_app

modules:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

test_app: test/test_app.c
	$(CC) -Wall -Wextra -O2 -o $@ $^

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f driver/*.o driver/.*.cmd *.mod.c *.mod *.o .*.cmd test_app

.PHONY: all modules clean
