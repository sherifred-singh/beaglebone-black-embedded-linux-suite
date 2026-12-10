# Project 03: GPIO Push-Button & LED Controller (`libgpiod`)

Demonstrates GPIO control on the BeagleBone Black using the modern Linux GPIO character device ABI (`/dev/gpiochip*`) via `libgpiod`. Replaces the deprecated sysfs `/sys/class/gpio` interface.

## Hardware Connections

| Peripheral | Component Pin | BeagleBone Header Pin | AM335x GPIO Signal | Note |
|---|---|---|---|---|
| **LED** | Anode (+) via 330Ω | **P9_12** | `GPIO1_28` (GPIO 60) | Active High |
| **LED** | Cathode (-) | **P9_01** or **P9_02** | `DGND` | Digital Ground |
| **Button** | Terminal A | **P9_27** | `GPIO3_19` (GPIO 115)| Active Low (Pull-up) |
| **Button** | Terminal B | **P9_01** or **P9_02** | `DGND` | Ground |

> **Safety Reminder:** BeagleBone Black GPIO pins operate strictly at **3.3V logic**. Never supply 5V to any P8 or P9 header pin.

## Prerequisites
On the BeagleBone Black, install the development library:
```bash
sudo apt update && sudo apt install -y libgpiod-dev gpiod
```

## Compilation and Execution
```bash
make
./bbb_gpiod_ctrl
```
Press the push button to toggle the external LED state. Press `Ctrl + C` to cleanly release all GPIO lines.
