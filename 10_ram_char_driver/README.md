# Project 10: Virtual RAM Character Device Driver (`/dev/bbb_ramdev`)

A complete Linux character device driver that creates a virtual device node `/dev/bbb_ramdev` backed by a 4 KB internal kernel memory buffer. Demonstrates dynamic major/minor allocation, automatic udev device creation via `class_create` / `device_create`, and safe userspace data exchange via `copy_to_user` and `copy_from_user` with kernel mutex serialization.

## Compilation
Build both the kernel module and the userspace test application:
```bash
make
```

## Insertion and Testing
1. Load driver into kernel:
   ```bash
   sudo insmod ram_char_driver.ko
   dmesg | tail -n 10
   ```
2. Verify device creation in `/dev/`:
   ```bash
   ls -l /dev/bbb_ramdev
   ```
3. Set read/write permissions for normal user (optional):
   ```bash
   sudo chmod 666 /dev/bbb_ramdev
   ```
4. Test with standard Linux CLI utilities:
   ```bash
   echo "Hello from Linux Terminal" > /dev/bbb_ramdev
   cat /dev/bbb_ramdev
   ```
5. Run automated C test suite:
   ```bash
   ./test_app
   ```
6. Unload module:
   ```bash
   sudo rmmod ram_char_driver
   dmesg | tail -n 5
   ```
