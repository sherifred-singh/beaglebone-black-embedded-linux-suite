# Project 02: Onboard LED Pattern Sequencer

POSIX Shell sequencer controlling the BeagleBone Black's four user LEDs (`USR0` to `USR3`) via the Linux sysfs LED class interface (`/sys/class/leds/`).

## Features
- Automatic LED path resolution for BeagleBone Debian kernels.
- Caches original kernel triggers (`heartbeat`, `mmc0`, `cpu0`, `mmc1`) and restores them on process termination (`SIGINT` / `Ctrl+C`).
- Supports three sequencing modes:
  - Knight Rider bouncing chase (`--chase`)
  - 4-bit binary up-counter (`--binary`)
  - High-frequency synchronized strobe (`--strobe`)

## Execution
Make the script executable and run with `sudo`:
```bash
chmod +x led_sequencer.sh
sudo ./led_sequencer.sh --chase
sudo ./led_sequencer.sh --binary
sudo ./led_sequencer.sh --strobe
```
