/**
 * @file main.c
 * @brief BeagleBone Black Asynchronous Serial UART Driver & Echo Engine
 * @details Configures a hardware UART peripheral via POSIX termios APIs (115200 8N1 raw mode)
 *          and performs framed bidirectional packet exchange and loopback self-testing.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 *
 * BEAGLEBONE BLACK UART PIN MAPPING:
 * - UART0: Dedicated 6-pin serial debug header J1 (115200 baud, 3.3V TTL)
 * - UART1: P9_24 (TX) & P9_26 (RX) -> Linux device: /dev/ttyS1 (or /dev/ttyO1)
 * - UART2: P9_21 (TX) & P9_22 (RX) -> Linux device: /dev/ttyS2
 * - UART4: P9_13 (TX) & P9_11 (RX) -> Linux device: /dev/ttyS4
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <signal.h>
#include <stdbool.h>

#define DEFAULT_UART_DEV    "/dev/ttyS1"
#define BAUDRATE_DEF        B115200
#define BUFFER_SIZE         256

static volatile bool s_running = true;

static void sigint_handler(int sig)
{
    (void)sig;
    s_running = false;
}

static int configure_uart(int fd, speed_t baud)
{
    struct termios tty;

    if (tcgetattr(fd, &tty) != 0) {
        perror("tcgetattr error");
        return -1;
    }

    /* Set baud rate for input and output */
    cfsetispeed(&tty, baud);
    cfsetospeed(&tty, baud);

    /* 8N1: 8 data bits, no parity, 1 stop bit */
    tty.c_cflag &= ~PARENB;         /* No parity */
    tty.c_cflag &= ~CSTOPB;         /* 1 stop bit */
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;             /* 8 data bits */
    tty.c_cflag &= ~CRTSCTS;        /* No hardware flow control */
    tty.c_cflag |= CREAD | CLOCAL;  /* Enable receiver, ignore modem control */

    /* Configure raw mode: disable canonical mode, echo, and special signal chars */
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

    /* Disable software flow control and special input handling */
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL);

    /* Disable output post-processing */
    tty.c_oflag &= ~OPOST;

    /* Non-blocking read timeout: VTIME in tenths of a second, VMIN minimum bytes */
    tty.c_cc[VMIN] = 0;   /* Return immediately if data is available */
    tty.c_cc[VTIME] = 10; /* 1.0 second read timeout */

    tcflush(fd, TCIFLUSH);

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("tcsetattr error");
        return -1;
    }

    return 0;
}

static int run_loopback_test(int fd)
{
    const char *test_payload = "BBB-UART-LOOPBACK-TEST-OK-2026\r\n";
    size_t len = strlen(test_payload);
    char rx_buf[BUFFER_SIZE];
    memset(rx_buf, 0, sizeof(rx_buf));

    printf("\n[LOOPBACK TEST] Transmitting %zu bytes...\n", len);

    ssize_t written = write(fd, test_payload, len);
    if (written < 0) {
        perror("UART write error");
        return -1;
    }

    usleep(50000); /* 50 ms transmission latency allowance */

    ssize_t bytes_read = read(fd, rx_buf, sizeof(rx_buf) - 1);
    if (bytes_read > 0) {
        rx_buf[bytes_read] = '\0';
        printf("[LOOPBACK TEST] Received %zd bytes: %s", bytes_read, rx_buf);
        if (strcmp(test_payload, rx_buf) == 0) {
            printf("[STATUS] LOOPBACK VERIFICATION: PASSED (Zero data corruption)\n\n");
            return 0;
        } else {
            printf("[STATUS] LOOPBACK VERIFICATION: MISMATCH\n\n");
            return -1;
        }
    } else {
        printf("[NOTICE] No loopback bytes received. To test loopback, jumper P9_24 (TX) directly to P9_26 (RX).\n\n");
        return 0;
    }
}

static void run_echo_terminal(int fd)
{
    char rx_buf[BUFFER_SIZE];
    printf("[ECHO MODE] Listening for incoming characters (Ctrl+C to quit)...\n");

    while (s_running) {
        memset(rx_buf, 0, sizeof(rx_buf));
        ssize_t n = read(fd, rx_buf, sizeof(rx_buf) - 1);
        if (n > 0) {
            rx_buf[n] = '\0';
            printf("Received: %s", rx_buf);

            /* Echo back with prefix */
            char echo_msg[BUFFER_SIZE + 16];
            int echo_len = snprintf(echo_msg, sizeof(echo_msg), "[ECHO] %s", rx_buf);
            if (echo_len > 0) {
                ssize_t w = write(fd, echo_msg, (size_t)echo_len);
                (void)w;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    const char *dev = (argc > 1) ? argv[1] : DEFAULT_UART_DEV;

    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    printf("============================================================\n");
    printf("  BEAGLEBONE BLACK SERIAL UART TERMINAL (POSIX termios)\n");
    printf("  Port: %s | Baud: 115200 | Config: 8N1 Raw\n", dev);
    printf("============================================================\n");

    int fd = open(dev, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", dev, strerror(errno));
        fprintf(stderr, "Hint: Enable UART cape pinmux or run as root/dialout user.\n");
        return EXIT_FAILURE;
    }

    fcntl(fd, F_SETFL, 0);

    if (configure_uart(fd, BAUDRATE_DEF) < 0) {
        close(fd);
        return EXIT_FAILURE;
    }

    printf("[INFO] %s configured successfully.\n", dev);

    /* Run one-shot loopback check first */
    run_loopback_test(fd);

    /* Enter continuous echo processing */
    run_echo_terminal(fd);

    printf("\n[INFO] Closing serial port %s\n", dev);
    close(fd);
    return EXIT_SUCCESS;
}
