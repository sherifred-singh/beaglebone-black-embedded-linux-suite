/**
 * @file test_app.c
 * @brief Userspace Verification Program for /dev/bbb_ramdev Driver
 * @details Opens the virtual character device node, writes a structured string,
 *          reads it back into a verification buffer, and confirms zero data corruption.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#define DEVICE_PATH "/dev/bbb_ramdev"
#define TEST_STRING "BeagleBone Black Virtual RAM Driver Communication Test - 2026"

int main(void)
{
    printf("============================================================\n");
    printf("  BEAGLEBONE BLACK CHARACTER DRIVER USERSPACE TEST APP\n");
    printf("  Target Node: %s\n", DEVICE_PATH);
    printf("============================================================\n");

    int fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", DEVICE_PATH, strerror(errno));
        fprintf(stderr, "Ensure kernel module is inserted (sudo insmod ram_char_driver.ko)\n");
        return EXIT_FAILURE;
    }

    printf("[1/3] Device node opened successfully.\n");

    /* 1. Write test payload */
    size_t write_len = strlen(TEST_STRING);
    printf("[2/3] Writing payload (%zu bytes): \"%s\"\n", write_len, TEST_STRING);

    ssize_t bytes_written = write(fd, TEST_STRING, write_len);
    if (bytes_written < 0) {
        perror("write error");
        close(fd);
        return EXIT_FAILURE;
    }
    printf("      Successfully wrote %zd bytes to kernel buffer.\n", bytes_written);

    /* 2. Reposition file offset or reopen */
    close(fd);
    fd = open(DEVICE_PATH, O_RDONLY);
    if (fd < 0) {
        perror("Reopen error");
        return EXIT_FAILURE;
    }

    /* 3. Read back from kernel buffer */
    char read_buffer[256];
    memset(read_buffer, 0, sizeof(read_buffer));

    ssize_t bytes_read = read(fd, read_buffer, sizeof(read_buffer) - 1);
    if (bytes_read < 0) {
        perror("read error");
        close(fd);
        return EXIT_FAILURE;
    }

    printf("[3/3] Read %zd bytes back from /dev/bbb_ramdev: \"%s\"\n", bytes_read, read_buffer);

    /* 4. Compare */
    if (strcmp(TEST_STRING, read_buffer) == 0) {
        printf("\n>>> VERIFICATION SUCCESS: Data matches byte-for-byte! <<<\n\n");
    } else {
        printf("\n>>> VERIFICATION ERROR: Data mismatch detected! <<<\n\n");
    }

    close(fd);
    return EXIT_SUCCESS;
}
