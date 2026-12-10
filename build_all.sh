#!/bin/bash
# ==============================================================================
# Script:  build_all.sh
# Purpose: Compiles all userspace projects for BeagleBone Black
# Author:  S. Sherifred Singh
# Date:    2026-11-18
# ==============================================================================

set -e

echo "============================================================"
echo "  BeagleBone Black Embedded Linux Suite: Global Build"
echo "  Compiler: ${CC:-arm-linux-gnueabihf-gcc}"
echo "============================================================"

PROJECTS=(
    "01_system_info_utility"
    "03_gpiod_button_led"
    "04_i2c_sensor_reader"
    "05_uart_serial_echo"
    "06_pwm_buzzer_player"
    "07_systemd_sensor_logger"
)

for p in "${PROJECTS[@]}"; do
    if [ -d "$p" ]; then
        echo ""
        echo "[BUILDING] $p..."
        make -C "$p"
        echo "[SUCCESS]  $p compiled cleanly."
    fi
done

echo ""
echo "============================================================"
echo "  All Userspace Projects Compiled Successfully!"
echo "  To build kernel modules (08, 09, 10):"
echo "  Run 'make' directly on your BeagleBone Black target."
echo "============================================================"
