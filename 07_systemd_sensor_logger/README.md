# Project 07: Systemd Sensor Logger Daemon

Multithreaded Linux background daemon that monitors hardware metrics and logs timestamped records to a CSV file. Demonstrates POSIX threading (`pthread`), syslog integration, signal trapping, and `systemd` service lifecycle management.

## Compilation and Local Testing
```bash
make
./bbb_sensor_logger
```
View generated data:
```bash
cat sensor_telemetry.csv
```

## Systemd Service Installation
To install as an auto-starting system service on the BeagleBone Black:
```bash
sudo make install
sudo systemctl enable sensor_logger.service
sudo systemctl start sensor_logger.service
```

## Monitoring Service
Check status and view logs via journalctl:
```bash
sudo systemctl status sensor_logger.service
sudo journalctl -u sensor_logger.service -f
```
Tail recorded CSV data:
```bash
tail -f /var/log/sensor_telemetry.csv
```
