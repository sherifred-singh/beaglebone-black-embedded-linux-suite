# Project 01: System Information Utility

Cross-compiled Linux userspace telemetry tool for the BeagleBone Black. Interrogates `/proc` and `/sys` virtual file systems to retrieve CPU architecture, on-chip thermal sensor readings, RAM allocation, and system load.

## Compilation

### Cross-Compilation (Host PC for BeagleBone):
```bash
make CC=arm-linux-gnueabihf-gcc
```

### Native Build (Directly on BeagleBone):
```bash
make
```

## Execution
```bash
./bbb_sysinfo
```
