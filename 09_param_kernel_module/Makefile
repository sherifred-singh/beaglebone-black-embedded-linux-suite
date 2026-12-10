# Out-Of-Tree Linux Kernel Module Makefile
# Target: BeagleBone Black (TI AM3358)

obj-m += param_module.o
param_module-objs := src/param_module.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f src/*.o src/.*.cmd *.mod.c *.mod *.o .*.cmd

.PHONY: all clean
