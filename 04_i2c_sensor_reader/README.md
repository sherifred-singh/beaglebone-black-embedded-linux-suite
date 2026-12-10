# Project 04: Userspace I2C Sensor Reader

Demonstrates communication over I2C on the BeagleBone Black using standard POSIX file operations and `ioctl(I2C_SLAVE)`.

## I2C Bus Details

1. **Onboard I2C0 Bus (`/dev/i2c-0`)**:
   - Internal to the board.
   - Address `0x50`: 32 KB Board Identification EEPROM (Stores board revision, serial number, and hardware profile).
   - Address `0x24`: TPS65217C Power Management Integrated Circuit (PMIC).

2. **External User I2C2 Bus (`/dev/i2c-2`)**:
   - **SCL**: Header `P9_19` (3.3V logic)
   - **SDA**: Header `P9_20` (3.3V logic)

## Bus Verification Tooling
Scan active devices using `i2c-tools`:
```bash
sudo apt install -y i2c-tools
sudo i2cdetect -y -r 0
sudo i2cdetect -y -r 2
```

## Compilation and Execution
```bash
make
sudo ./bbb_i2c_reader
```
