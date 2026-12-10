/**
 * @file main.c
 * @brief BeagleBone Black Userspace I2C Bus Communication Driver
 * @details Interfaces with I2C slave devices over Linux /dev/i2c-X character nodes
 *          using the standard ioctl(I2C_SLAVE) API. Demonstrates reading from both
 *          the on-board system EEPROM and external digital sensors (BMP280/MPU6050).
 * @author S. Sherifred Singh
 * @date 2026-11-18
 *
 * BEAGLEBONE BLACK I2C BUS ALLOCATION:
 * - I2C0: Internal power management IC (TPS65217C) and Board EEPROM (Address 0x50)
 * - I2C1: Available on P9_17 (SCL) and P9_18 (SDA)
 * - I2C2: Default user bus on P9_19 (SCL) and P9_20 (SDA) -> /dev/i2c-2
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#define DEFAULT_I2C_BUS         "/dev/i2c-0"
#define ONBOARD_EEPROM_ADDR     0x50

#define SENSOR_I2C_BUS          "/dev/i2c-2"
#define SENSOR_BMP280_ADDR      0x76
#define REG_BMP280_CHIP_ID      0xD0

static int i2c_set_slave(int fd, uint8_t addr)
{
    if (ioctl(fd, I2C_SLAVE, addr) < 0) {
        perror("Failed to acquire bus access / talk to slave");
        return -1;
    }
    return 0;
}

static int i2c_read_reg8(int fd, uint8_t reg, uint8_t *val)
{
    if (write(fd, &reg, 1) != 1) {
        return -1;
    }
    if (read(fd, val, 1) != 1) {
        return -1;
    }
    return 0;
}

static int i2c_read_bytes(int fd, uint16_t offset, uint8_t *buf, size_t len)
{
    /* 16-bit address for 24C32/24C256 EEPROMs */
    uint8_t addr_buf[2] = {
        (uint8_t)((offset >> 8) & 0xFF),
        (uint8_t)(offset & 0xFF)
    };

    if (write(fd, addr_buf, 2) != 2) {
        /* Fallback: 8-bit offset for standard devices */
        uint8_t reg = (uint8_t)(offset & 0xFF);
        if (write(fd, &reg, 1) != 1) {
            return -1;
        }
    }

    if (read(fd, buf, len) != (ssize_t)len) {
        return -1;
    }

    return 0;
}

static void read_onboard_eeprom(void)
{
    printf("\n--- [TEST 1: On-Board BeagleBone Identification EEPROM] ---\n");
    int fd = open(DEFAULT_I2C_BUS, O_RDWR);
    if (fd < 0) {
        perror("Unable to open /dev/i2c-0 (Run as root or check group permissions)");
        return;
    }

    if (i2c_set_slave(fd, ONBOARD_EEPROM_ADDR) < 0) {
        close(fd);
        return;
    }

    uint8_t header[28];
    memset(header, 0, sizeof(header));

    if (i2c_read_bytes(fd, 0x0000, header, sizeof(header)) == 0) {
        uint32_t magic = ((uint32_t)header[0] << 24) |
                         ((uint32_t)header[1] << 16) |
                         ((uint32_t)header[2] << 8)  |
                         ((uint32_t)header[3]);

        char board_name[9] = {0};
        memcpy(board_name, &header[4], 8);

        char version[5] = {0};
        memcpy(version, &header[12], 4);

        char serial_num[13] = {0};
        memcpy(serial_num, &header[16], 12);

        printf("  I2C Bus:          %s\n", DEFAULT_I2C_BUS);
        printf("  Slave Address:    0x%02X\n", ONBOARD_EEPROM_ADDR);
        printf("  Header Signature: 0x%08X (Expected: 0xAA5533EE)\n", magic);
        printf("  Board Name:       %s\n", board_name);
        printf("  Hardware Rev:     %s\n", version);
        printf("  Board Serial:     %s\n", serial_num);
    } else {
        printf("  Notice: EEPROM byte read returned error. Kernel nvmem driver may hold exclusive lock.\n");
    }

    close(fd);
}

static void probe_external_i2c2(void)
{
    printf("\n--- [TEST 2: External Peripheral Bus (I2C2 on P9 Header)] ---\n");
    int fd = open(SENSOR_I2C_BUS, O_RDWR);
    if (fd < 0) {
        printf("  Notice: %s not open. Verify pinmux or load cape overlay (BB-I2C2).\n", SENSOR_I2C_BUS);
        return;
    }

    printf("  Scanning %s for connected sensors...\n", SENSOR_I2C_BUS);

    /* Test BMP280 at 0x76 */
    if (i2c_set_slave(fd, SENSOR_BMP280_ADDR) == 0) {
        uint8_t chip_id = 0;
        if (i2c_read_reg8(fd, REG_BMP280_CHIP_ID, &chip_id) == 0) {
            printf("  [FOUND] Device at 0x%02X! Chip ID: 0x%02X (BMP280 = 0x58, BME280 = 0x60)\n",
                   SENSOR_BMP280_ADDR, chip_id);
        } else {
            printf("  [IDLE]  No response from address 0x%02X (Bus idle)\n", SENSOR_BMP280_ADDR);
        }
    }

    close(fd);
}

int main(void)
{
    printf("============================================================\n");
    printf("  BEAGLEBONE BLACK I2C USERSPACE DRIVER\n");
    printf("  POSIX ioctl(I2C_SLAVE) Interface\n");
    printf("============================================================\n");

    read_onboard_eeprom();
    probe_external_i2c2();

    printf("\n============================================================\n");
    printf("  I2C Communication Cycle Complete\n");
    printf("============================================================\n\n");
    return 0;
}
