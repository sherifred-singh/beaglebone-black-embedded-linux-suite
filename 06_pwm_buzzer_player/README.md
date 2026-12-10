# Project 06: Hardware PWM Buzzer & Tone Generator

Generates square-wave audio frequencies using the BeagleBone Black hardware PWM (eHRPWM) controller via the Linux sysfs interface (`/sys/class/pwm/`).

## Hardware Wiring

| Component | Pin | BeagleBone Header | AM335x Function |
|---|---|---|---|
| **Piezo Buzzer** | Positive (+) | **P9_14** | `ehrpwm1A` |
| **Piezo Buzzer** | Negative (-) | **P9_01** / **P9_02** | `DGND` |

## Pinmux Setup
Enable the PWM peripheral on pin P9_14:
```bash
sudo config-pin P9.14 pwm
```

## Compilation and Execution
```bash
make
sudo ./bbb_pwm_player
```
