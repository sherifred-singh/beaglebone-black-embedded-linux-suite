#!/bin/bash
# ==============================================================================
# Script:  led_sequencer.sh
# Purpose: BeagleBone Black Onboard USR0-USR3 LED Pattern Sequencer
# Author:  S. Sherifred Singh
# Date:    2026-11-18
# ==============================================================================

set -e

# Detect LED base directories
LED_PATHS=()
for i in 0 1 2 3; do
    if [ -d "/sys/class/leds/beaglebone:green:usr$i" ]; then
        LED_PATHS[$i]="/sys/class/leds/beaglebone:green:usr$i"
    elif [ -d "/sys/class/leds/usr$i" ]; then
        LED_PATHS[$i]="/sys/class/leds/usr$i"
    else
        echo "Error: USR$i LED not found under /sys/class/leds/"
        exit 1
    fi
done

# Save original triggers to restore upon exit
ORIGINAL_TRIGGERS=()
for i in 0 1 2 3; do
    TRG=$(cat "${LED_PATHS[$i]}/trigger" | grep -o '\[.*\]' | tr -d '[]' || echo "none")
    ORIGINAL_TRIGGERS[$i]="$TRG"
done

cleanup() {
    echo ""
    echo "[INFO] Restoring original hardware LED triggers..."
    for i in 0 1 2 3; do
        if [ -n "${ORIGINAL_TRIGGERS[$i]}" ]; then
            echo "${ORIGINAL_TRIGGERS[$i]}" | sudo tee "${LED_PATHS[$i]}/trigger" > /dev/null 2>&1 || true
        fi
    done
    echo "[INFO] Exiting LED sequencer cleanly."
    exit 0
}

trap cleanup SIGINT SIGTERM EXIT

set_led() {
    local idx=$1
    local val=$2
    echo "$val" | sudo tee "${LED_PATHS[$idx]}/brightness" > /dev/null
}

disable_triggers() {
    for i in 0 1 2 3; do
        echo "none" | sudo tee "${LED_PATHS[$i]}/trigger" > /dev/null
        set_led "$i" 0
    done
}

run_chase() {
    local delay=0.1
    echo "[MODE] Running Knight Rider / Chase Sequence (Ctrl+C to stop)"
    while true; do
        # Forward sweep: 0 -> 1 -> 2 -> 3
        for i in 0 1 2 3; do
            set_led "$i" 1
            sleep "$delay"
            set_led "$i" 0
        done
        # Backward sweep: 2 -> 1
        for i in 2 1; do
            set_led "$i" 1
            sleep "$delay"
            set_led "$i" 0
        done
    done
}

run_binary() {
    local delay=0.4
    echo "[MODE] Running 4-Bit Binary Counter: 0 to 15 (Ctrl+C to stop)"
    while true; do
        for val in $(seq 0 15); do
            for bit in 0 1 2 3; do
                state=$(( (val >> bit) & 1 ))
                set_led "$bit" "$state"
            done
            sleep "$delay"
        done
    done
}

run_strobe() {
    local delay=0.15
    echo "[MODE] Running Synchronized Strobe Pattern (Ctrl+C to stop)"
    while true; do
        for i in 0 1 2 3; do set_led "$i" 1; done
        sleep "$delay"
        for i in 0 1 2 3; do set_led "$i" 0; done
        sleep "$delay"
    done
}

show_usage() {
    echo "Usage: $0 [MODE]"
    echo "Available modes:"
    echo "  --chase   : Bouncing Knight Rider sweep across USR0-USR3 (default)"
    echo "  --binary  : 4-bit binary up-counter from 0000 to 1111"
    echo "  --strobe  : Synchronous multi-LED alert strobe"
    exit 1
}

# Main entrypoint
disable_triggers

MODE="${1:---chase}"
case "$MODE" in
    --chase)
        run_chase
        ;;
    --binary)
        run_binary
        ;;
    --strobe)
        run_strobe
        ;;
    *)
        show_usage
        ;;
esac
