# Project 05: UART Serial Terminal & Loopback Echo

Configures serial communication on the BeagleBone Black using the standard POSIX `termios` API. Operates at 115200 baud, 8N1 in raw binary transmission mode.

## UART Header Connections

| BeagleBone Header Pin | AM335x Function | Signal | Device Node |
|---|---|---|---|
| **P9_24** | `UART1_TXD` | Transmit Data Out (3.3V) | `/dev/ttyS1` |
| **P9_26** | `UART1_RXD` | Receive Data In (3.3V) | `/dev/ttyS1` |
| **P9_01** / **P9_02** | `DGND` | Digital Ground | Reference GND |

### Loopback Verification Setup
To run the automated zero-hardware loopback test:
1. Connect a jumper wire directly between **P9_24** (TX) and **P9_26** (RX).
2. Execute the application.

## Enabling UART1 on Debian
If `/dev/ttyS1` is not created by default on your Debian kernel image, load the Device Tree Overlay:
```bash
sudo config-pin P9.24 uart
sudo config-pin P9.26 uart
```

## Compilation and Execution
```bash
make
./bbb_uart_echo /dev/ttyS1
```
