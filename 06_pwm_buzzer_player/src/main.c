/**
 * @file main.c
 * @brief BeagleBone Black Hardware PWM Melody and Buzzer Player
 * @details Interfaces with the Linux PWM sysfs class (/sys/class/pwm/pwmchipX)
 *          to generate audio tones, calculate nanosecond period/duty cycle,
 *          and reproduce musical chime sequences.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 *
 * PINOUT & OVERLAY:
 * - PWM Pin: Header P9_14 (AM335x ehrpwm1A)
 * - Configuration command: config-pin P9.14 pwm
 * - Target sysfs node: /sys/class/pwm/pwmchipX/
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <glob.h>

/* Musical note frequencies in Hertz (Hz) */
#define NOTE_C4   262
#define NOTE_D4   294
#define NOTE_E4   330
#define NOTE_F4   349
#define NOTE_G4   392
#define NOTE_A4   440
#define NOTE_B4   494
#define NOTE_C5   523
#define NOTE_REST 0

typedef struct {
    int frequency;
    int duration_ms;
} note_t;

static const note_t s_alert_melody[] = {
    { NOTE_C4, 200 },
    { NOTE_E4, 200 },
    { NOTE_G4, 200 },
    { NOTE_C5, 400 },
    { NOTE_REST, 100 },
    { NOTE_G4, 200 },
    { NOTE_C5, 500 }
};

static char s_pwm_path[128] = {0};
static volatile bool s_running = true;

static void sigint_handler(int sig)
{
    (void)sig;
    s_running = false;
}

static int sysfs_write(const char *subpath, const char *val)
{
    char fullpath[256];
    snprintf(fullpath, sizeof(fullpath), "%s/%s", s_pwm_path, subpath);

    int fd = open(fullpath, O_WRONLY);
    if (fd < 0) {
        return -1;
    }
    ssize_t ret = write(fd, val, strlen(val));
    close(fd);
    return (ret > 0) ? 0 : -1;
}

static int locate_pwm_channel(void)
{
    glob_t glob_result;

    /* Check for exported pwm0 or pwm1 across all pwmchips */
    if (glob("/sys/class/pwm/pwmchip*/pwm*", 0, NULL, &glob_result) == 0) {
        if (glob_result.gl_pathc > 0) {
            strncpy(s_pwm_path, glob_result.gl_pathv[0], sizeof(s_pwm_path) - 1);
            globfree(&glob_result);
            return 0;
        }
        globfree(&glob_result);
    }

    /* If not already exported, attempt to export channel 0 on pwmchip0 or pwmchip1 */
    if (glob("/sys/class/pwm/pwmchip*", 0, NULL, &glob_result) == 0) {
        if (glob_result.gl_pathc > 0) {
            char export_path[128];
            snprintf(export_path, sizeof(export_path), "%s/export", glob_result.gl_pathv[0]);
            int fd = open(export_path, O_WRONLY);
            if (fd >= 0) {
                ssize_t w = write(fd, "0", 1);
                (void)w;
                close(fd);
                usleep(100000);
            }
            snprintf(s_pwm_path, sizeof(s_pwm_path), "%s/pwm0", glob_result.gl_pathv[0]);
            globfree(&glob_result);
            return 0;
        }
        globfree(&glob_result);
    }

    return -1;
}

static void play_tone(int freq_hz, int duration_ms)
{
    if (freq_hz <= 0) {
        sysfs_write("enable", "0");
        usleep(duration_ms * 1000);
        return;
    }

    unsigned long period_ns = 1000000000UL / (unsigned long)freq_hz;
    unsigned long duty_ns = period_ns / 2;

    char period_str[32];
    char duty_str[32];

    snprintf(period_str, sizeof(period_str), "%lu", period_ns);
    snprintf(duty_str, sizeof(duty_str), "%lu", duty_ns);

    sysfs_write("enable", "0");
    sysfs_write("duty_cycle", "0");
    sysfs_write("period", period_str);
    sysfs_write("duty_cycle", duty_str);
    sysfs_write("enable", "1");

    usleep(duration_ms * 1000);

    sysfs_write("enable", "0");
}

int main(void)
{
    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    printf("============================================================\n");
    printf("  BEAGLEBONE BLACK HARDWARE PWM MELODY PLAYER\n");
    printf("  Sysfs Interface: /sys/class/pwm/\n");
    printf("============================================================\n");

    if (locate_pwm_channel() < 0) {
        fprintf(stderr, "Error: No active PWM sysfs nodes found under /sys/class/pwm/\n");
        fprintf(stderr, "Verify pinmux overlay using:\n");
        fprintf(stderr, "  sudo config-pin P9.14 pwm\n");
        return EXIT_FAILURE;
    }

    printf("[INFO] Located PWM channel at: %s\n", s_pwm_path);
    printf("[INFO] Playing alert melody sequence...\n");

    size_t total_notes = sizeof(s_alert_melody) / sizeof(s_alert_melody[0]);

    for (size_t i = 0; i < total_notes && s_running; i++) {
        printf("  -> Note: %4d Hz, Duration: %3d ms\n",
               s_alert_melody[i].frequency, s_alert_melody[i].duration_ms);
        play_tone(s_alert_melody[i].frequency, s_alert_melody[i].duration_ms);
        usleep(30000);
    }

    sysfs_write("enable", "0");
    printf("[INFO] Playback complete. PWM muted.\n");

    return EXIT_SUCCESS;
}
