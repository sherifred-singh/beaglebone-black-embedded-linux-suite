# Project 09: Kernel Module with Configurable Parameters

Demonstrates passing command-line parameters to a Linux kernel module during insertion (`insmod`) and updating them dynamically through `/sys/module/<module>/parameters/` at runtime.

## Compilation
```bash
make
```

## Insertion with Parameters
Pass custom arguments during module loading:
```bash
sudo insmod param_module.ko dev_name="AM3358-PROD" delay_sec=10 repeat_count=5
dmesg | tail -n 10
```

## Runtime Sysfs Interaction
Inspect parameters exposed to user space:
```bash
cat /sys/module/param_module/parameters/dev_name
cat /sys/module/param_module/parameters/delay_sec
cat /sys/module/param_module/parameters/repeat_count
```
Dynamically update parameters without reloading the driver:
```bash
echo "BBB-CUSTOM" | sudo tee /sys/module/param_module/parameters/dev_name
echo 20 | sudo tee /sys/module/param_module/parameters/delay_sec
```

## Unloading Module
```bash
sudo rmmod param_module
dmesg | tail -n 5
```
