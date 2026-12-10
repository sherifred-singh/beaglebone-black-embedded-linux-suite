# BeagleBone Black Embedded Linux Firmware & Driver Suite

A structured, 10-project embedded Linux software suite for the **BeagleBone Black (Rev C)** development platform. Progresses from userspace virtual filesystem interrogation and communication bus drivers (I2C, UART, PWM, GPIO via `libgpiod`) up to systemd services and loadable Linux kernel modules (LKM) in Ring 0.

**Author**: S. Sherifred Singh  
**Target Hardware**: BeagleBone Black Rev C (TI Sitara AM3358BZCZ100, ARM Cortex-A8 @ 1 GHz, 512 MB DDR3L, 4 GB eMMC)  
**Target OS**: Debian GNU/Linux (Kernel 4.19 / 5.10 / 6.1)  
**Cross-Toolchain**: `arm-linux-gnueabihf-gcc` (ARMv7-A Hard-Float)

---

## Hardware Specification & Architecture

| Parameter | Specification | Engineering Details |
|---|---|---|
| **SoC** | **TI Sitara AM3358BZCZ100** | ARM Cortex-A8 32-bit superscalar processor with NEON SIMD engine |
| **Clock Frequency** | **1.0 GHz (1000 MHz)** | High-throughput industrial application processor |
| **System Memory** | **512 MB DDR3L** | 800 MHz low-power DRAM |
| **On-board Storage** | **4 GB 8-bit eMMC** | Pre-flashed with Debian Linux |
| **Co-Processors** | **2× 32-bit PRU-ICSS @ 200 MHz** | Dual Programmable Real-Time Units for sub-microsecond deterministic I/O |
| **Expansion Headers** | **P8 & P9 (92 Pins total)** | 65 GPIOs, 5 UARTs, 2 I2C buses, 2 SPI buses, 8 PWMs, 7 ADCs |

### Critical Safety Guidelines
- **GPIO Logic Level:** All pins on headers P8 and P9 operate strictly at **3.3V logic**. Supplying 5V to any GPIO pin will permanently destroy the AM3358 processor.
- **ADC Voltage Range:** Analog input pins (`AIN0` to `AIN6` on P9) only tolerate **0.0V to 1.8V**. Exceeding 1.8V will permanently damage the on-chip analog-to-digital converter.
- **Power Supply:** External 5V 2A DC regulated barrel jack (2.1mm center-positive) is recommended during heavy peripheral and network operation.

---

## Project Curriculum

```
beaglebone-black-embedded-linux-suite/
├── 01_system_info_utility/        # Phase 1: Virtual filesystem telemetry (/proc, /sys)
├── 02_usr_led_sequencer/          # Phase 1: Onboard USR0-USR3 LED sequencer script
├── 03_gpiod_button_led/           # Phase 1: Modern Linux GPIO control via libgpiod
├── 04_i2c_sensor_reader/          # Phase 2: Userspace I2C driver (ioctl I2C_SLAVE)
├── 05_uart_serial_echo/           # Phase 2: Asynchronous UART terminal (POSIX termios)
├── 06_pwm_buzzer_player/          # Phase 2: Hardware PWM melody engine (/sys/class/pwm)
├── 07_systemd_sensor_logger/      # Phase 3: Multi-threaded background logging daemon
├── 08_hello_kernel_module/        # Phase 4: First Ring 0 Loadable Kernel Module (LKM)
├── 09_param_kernel_module/        # Phase 4: Kernel module with dynamic sysfs parameters
├── 10_ram_char_driver/            # Phase 4: Virtual RAM character device (/dev/bbb_ramdev)
├── build_all.sh                   # Global build script for all userspace applications
├── deploy.sh                      # Network deployment script (SCP / Rsync over SSH)
└── .gitignore                     # Repository exclusion rules
```

---

## Detailed Project Descriptions

### Phase 1: Userspace Architecture & Hardware Control
1. **01_system_info_utility**: Interrogates virtual filesystems (`/proc/version`, `/proc/meminfo`, `/proc/loadavg`, `/sys/class/thermal/thermal_zone0/temp`) to extract runtime operational telemetry (CPU core temperature, RAM allocation, uptime, load).
2. **02_usr_led_sequencer**: Bash shell sequencer driving the four onboard blue LEDs (`USR0`–`USR3`) via `/sys/class/leds/`. Supports Knight Rider sweep, 4-bit binary counter, and alert strobe. Automatically restores default triggers on exit.
3. **03_gpiod_button_led**: Modern Linux GPIO interfacing using `libgpiod` character device ABI (`/dev/gpiochip*`). Debounces tactile button inputs on P9_27 and toggles an external LED on P9_12.

### Phase 2: Communication Protocols
4. **04_i2c_sensor_reader**: Communicates over Linux I2C buses (`/dev/i2c-0` and `/dev/i2c-2`) using standard POSIX `ioctl(I2C_SLAVE)`. Reads board identification header from on-board EEPROM and polls digital environmental sensors.
5. **05_uart_serial_echo**: Configures serial UART1 (`/dev/ttyS1`, pins P9_24 TX / P9_26 RX) at 115200 baud, 8N1 in raw mode via `termios`. Implements automated loopback self-testing and bidirectional terminal echo.
6. **06_pwm_buzzer_player**: Generates acoustic frequencies on hardware PWM pin P9_14 (`ehrpwm1A`) via the sysfs class `/sys/class/pwm/`. Translates note pitches into nanosecond periods and 50% duty cycles to play audible alert melodies.

### Phase 3: System Services & Concurrency
7. **07_systemd_sensor_logger**: Production multi-threaded background daemon (`pthread`) logging telemetry records to a structured CSV file. Managed as an autonomous Linux service via `systemd` with automatic restart and syslog integration.

### Phase 4: Linux Kernel Space Drivers
8. **08_hello_kernel_module**: Basic Loadable Kernel Module (LKM) operating in Ring 0. Demonstrates kernel initialization (`module_init`), cleanup (`module_exit`), and logging via `pr_info()`.
9. **09_param_kernel_module**: Dynamic kernel module supporting parameter injection via `insmod` and runtime inspection / mutation via `/sys/module/param_module/parameters/`.
10. **10_ram_char_driver**: Complete character device driver registering `/dev/bbb_ramdev` with dynamic major/minor numbering, automatic udev node instantiation, kernel mutex serialization, and safe user-kernel data copying (`copy_to_user` / `copy_from_user`).

---

## Build & Deployment Workflow

### 1. Build All Userspace Projects
On your Linux host machine or directly on the BeagleBone:
```bash
chmod +x build_all.sh
./build_all.sh
```

### 2. Cross-Compilation Setup (Ubuntu / Debian Host)
Install the ARM cross-compiler:
```bash
sudo apt update && sudo apt install -y gcc-arm-linux-gnueabihf make
```
Compile individual modules specifying the cross-compiler:
```bash
make -C 01_system_info_utility CC=arm-linux-gnueabihf-gcc
```

### 3. Deploying to BeagleBone Black
Deploy compiled binaries directly over SSH:
```bash
chmod +x deploy.sh
./deploy.sh 192.168.7.2 debian
```

### 4. Building Kernel Modules (08, 09, 10)
Kernel modules require kernel development headers matching the running kernel:
```bash
sudo apt install -y linux-headers-$(uname -r) build-essential
cd 08_hello_kernel_module
make
sudo insmod hello_module.ko
dmesg | tail -n 10
sudo rmmod hello_module
```

---

## License

Developed by S. Sherifred Singh. Provided for reference, testing, and production embedded Linux engineering.
