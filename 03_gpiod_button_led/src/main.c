/**
 * @file main.c
 * @brief BeagleBone Black GPIO Button & LED Controller via libgpiod
 * @details Implements tactile push-button event detection with software debouncing
 *          and controls an external LED using the modern Linux GPIO character device ABI.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 *
 * PIN ASSIGNMENT:
 * - Output LED:    Header P9_12 (AM335x GPIO1_28 -> Chip 1, Line 28)
 * - Input Button:  Header P9_27 (AM335x GPIO3_19 -> Chip 3, Line 19)
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <stdbool.h>
#include <gpiod.h>

#define CONSUMER_NAME       "bbb_gpiod_ctrl"

#define LED_CHIP_NUM        1
#define LED_LINE_OFFSET     28  /* P9_12 (GPIO 60) */

#define BUTTON_CHIP_NUM     3
#define BUTTON_LINE_OFFSET  19  /* P9_27 (GPIO 115) */

#define DEBOUNCE_TIME_US    (50 * 1000) /* 50 ms debouncing */

static volatile bool s_running = true;

static void sigint_handler(int sig)
{
    (void)sig;
    s_running = false;
}

int main(void)
{
    struct gpiod_chip *chip_led = NULL;
    struct gpiod_chip *chip_btn = NULL;
    struct gpiod_line *line_led = NULL;
    struct gpiod_line *line_btn = NULL;

    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    printf("============================================================\n");
    printf("  BEAGLEBONE BLACK GPIO CONTROLLER (libgpiod)\n");
    printf("  LED Pin:    P9_12 (Chip %d, Line %d)\n", LED_CHIP_NUM, LED_LINE_OFFSET);
    printf("  Button Pin: P9_27 (Chip %d, Line %d)\n", BUTTON_CHIP_NUM, BUTTON_LINE_OFFSET);
    printf("============================================================\n");

    /* 1. Open GPIO chip for LED */
    chip_led = gpiod_chip_open_by_number(LED_CHIP_NUM);
    if (!chip_led) {
        perror("Failed to open GPIO chip for LED");
        return EXIT_FAILURE;
    }

    line_led = gpiod_chip_get_line(chip_led, LED_LINE_OFFSET);
    if (!line_led) {
        perror("Failed to get LED line");
        gpiod_chip_close(chip_led);
        return EXIT_FAILURE;
    }

    /* Configure LED as output, initial state 0 (OFF) */
    if (gpiod_line_request_output(line_led, CONSUMER_NAME, 0) < 0) {
        perror("Failed to request LED line as output");
        gpiod_chip_close(chip_led);
        return EXIT_FAILURE;
    }

    /* 2. Open GPIO chip for Button */
    chip_btn = gpiod_chip_open_by_number(BUTTON_CHIP_NUM);
    if (!chip_btn) {
        perror("Failed to open GPIO chip for Button");
        gpiod_line_release(line_led);
        gpiod_chip_close(chip_led);
        return EXIT_FAILURE;
    }

    line_btn = gpiod_chip_get_line(chip_btn, BUTTON_LINE_OFFSET);
    if (!line_btn) {
        perror("Failed to get Button line");
        gpiod_line_release(line_led);
        gpiod_chip_close(chip_led);
        gpiod_chip_close(chip_btn);
        return EXIT_FAILURE;
    }

    /* Configure Button as input */
    if (gpiod_line_request_input(line_btn, CONSUMER_NAME) < 0) {
        perror("Failed to request Button line as input");
        gpiod_line_release(line_led);
        gpiod_chip_close(chip_led);
        gpiod_chip_close(chip_btn);
        return EXIT_FAILURE;
    }

    printf("[INFO] System active. Press tactile button to toggle LED (Ctrl+C to exit).\n");

    int last_btn_state = 1; /* Pull-up active-low: idle = 1, pressed = 0 */
    int led_state = 0;

    while (s_running) {
        int raw_btn = gpiod_line_get_value(line_btn);
        if (raw_btn < 0) {
            perror("Error reading button line");
            break;
        }

        /* Check for falling edge (1 -> 0 transition = button press) */
        if (last_btn_state == 1 && raw_btn == 0) {
            usleep(DEBOUNCE_TIME_US); /* Software debounce delay */
            if (gpiod_line_get_value(line_btn) == 0) {
                led_state = !led_state;
                gpiod_line_set_value(line_led, led_state);
                printf("[EVENT] Button Pressed -> LED toggled to %s\n", led_state ? "ON" : "OFF");
            }
        }

        last_btn_state = raw_btn;
        usleep(10000); /* 10 ms polling period */
    }

    /* Clean resource shutdown */
    printf("\n[INFO] Releasing GPIO lines...\n");
    gpiod_line_set_value(line_led, 0);
    gpiod_line_release(line_led);
    gpiod_line_release(line_btn);
    gpiod_chip_close(chip_led);
    gpiod_chip_close(chip_btn);

    printf("[INFO] GPIO controller stopped.\n");
    return EXIT_SUCCESS;
}
