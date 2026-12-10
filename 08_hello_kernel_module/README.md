# Project 08: Hello World Kernel Module (LKM)

Introductory Loadable Kernel Module (LKM) running in Ring 0 kernel space on the BeagleBone Black. Demonstrates kernel entry (`module_init`), exit (`module_exit`), and logging via `pr_info()`.

## Prerequisites
Ensure kernel development headers are installed on your BeagleBone Black:
```bash
sudo apt update && sudo apt install -y linux-headers-$(uname -r) build-essential
```

## Compilation
Build the kernel module `.ko` file:
```bash
make
```

## Insertion and Testing
1. Load module into kernel space:
   ```bash
   sudo insmod hello_module.ko
   ```
2. View kernel ring buffer:
   ```bash
   dmesg | tail -n 10
   ```
3. Inspect module metadata:
   ```bash
   modinfo hello_module.ko
   lsmod | grep hello_module
   ```
4. Unload module:
   ```bash
   sudo rmmod hello_module
   dmesg | tail -n 5
   ```
