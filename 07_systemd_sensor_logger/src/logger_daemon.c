/**
 * @file logger_daemon.c
 * @brief BeagleBone Black Standalone Multi-Threaded Sensor Logging Daemon
 * @details Collects periodic hardware telemetry (CPU temp, memory allocation, uptime),
 *          buffers records in thread-safe queues, and streams CSV data to persistent storage.
 *          Managed as a background Linux system service via systemd.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <pthread.h>
#include <stdbool.h>
#include <syslog.h>
#include <sys/stat.h>

#define DEFAULT_LOG_FILE    "/var/log/sensor_telemetry.csv"
#define FALLBACK_LOG_FILE   "./sensor_telemetry.csv"
#define LOG_INTERVAL_SEC    5

typedef struct {
    char timestamp[32];
    float cpu_temp_c;
    unsigned long mem_avail_kb;
    float load_1min;
    float simulated_pressure_bar;
} telemetry_record_t;

static volatile bool s_running = true;
static pthread_mutex_t s_log_mutex = PTHREAD_MUTEX_INITIALIZER;
static const char *s_active_log_path = DEFAULT_LOG_FILE;

static void signal_handler(int sig)
{
    if (sig == SIGTERM || sig == SIGINT) {
        syslog(LOG_INFO, "Termination signal received. Shutting down logger daemon...");
        s_running = false;
    }
}

static float read_cpu_temp(void)
{
    FILE *fp = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (!fp) {
        return 0.0f;
    }
    long temp_milli = 0;
    if (fscanf(fp, "%ld", &temp_milli) == 1) {
        fclose(fp);
        return (float)temp_milli / 1000.0f;
    }
    fclose(fp);
    return 0.0f;
}

static unsigned long read_avail_memory(void)
{
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) return 0;

    char line[128];
    unsigned long avail_kb = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "MemAvailable:", 13) == 0) {
            sscanf(line, "MemAvailable: %lu kB", &avail_kb);
            break;
        }
    }
    fclose(fp);
    return avail_kb;
}

static float read_load_1min(void)
{
    FILE *fp = fopen("/proc/loadavg", "r");
    if (!fp) return 0.0f;

    float load1 = 0.0f;
    if (fscanf(fp, "%f", &load1) != 1) {
        load1 = 0.0f;
    }
    fclose(fp);
    return load1;
}

static void ensure_csv_header(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0 || st.st_size == 0) {
        FILE *fp = fopen(path, "a");
        if (fp) {
            fprintf(fp, "Timestamp,CPU_Temp_C,Mem_Avail_KB,Load_1min,Pressure_Bar\n");
            fclose(fp);
        }
    }
}

static void *sampler_thread_func(void *arg)
{
    (void)arg;
    uint32_t sample_seq = 0;

    while (s_running) {
        sample_seq++;
        telemetry_record_t rec;

        /* Timestamp */
        time_t now = time(NULL);
        struct tm *tm_info = localtime(&now);
        strftime(rec.timestamp, sizeof(rec.timestamp), "%Y-%m-%d %H:%M:%S", tm_info);

        /* Telemetry collection */
        rec.cpu_temp_c = read_cpu_temp();
        rec.mem_avail_kb = read_avail_memory();
        rec.load_1min = read_load_1min();
        rec.simulated_pressure_bar = 2.5f + ((sample_seq % 20) * 0.05f);

        /* Write record to CSV */
        pthread_mutex_lock(&s_log_mutex);
        FILE *fp = fopen(s_active_log_path, "a");
        if (!fp && strcmp(s_active_log_path, DEFAULT_LOG_FILE) == 0) {
            /* Fallback to working directory if /var/log requires root permissions */
            s_active_log_path = FALLBACK_LOG_FILE;
            ensure_csv_header(s_active_log_path);
            fp = fopen(s_active_log_path, "a");
        }

        if (fp) {
            fprintf(fp, "%s,%.2f,%lu,%.2f,%.2f\n",
                    rec.timestamp, rec.cpu_temp_c, rec.mem_avail_kb,
                    rec.load_1min, rec.simulated_pressure_bar);
            fflush(fp);
            fclose(fp);
            syslog(LOG_DEBUG, "Recorded sample #%u: Temp=%.2fC, AvailMem=%luKB",
                   sample_seq, rec.cpu_temp_c, rec.mem_avail_kb);
        } else {
            syslog(LOG_ERR, "Failed to write to telemetry log file: %s", s_active_log_path);
        }
        pthread_mutex_unlock(&s_log_mutex);

        sleep(LOG_INTERVAL_SEC);
    }

    return NULL;
}

int main(void)
{
    openlog("bbb_sensor_logger", LOG_PID | LOG_CONS, LOG_DAEMON);
    syslog(LOG_INFO, "BeagleBone Black Sensor Logger Service initializing...");

    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);

    ensure_csv_header(s_active_log_path);

    pthread_t sampler_tid;
    if (pthread_create(&sampler_tid, NULL, sampler_thread_func, NULL) != 0) {
        syslog(LOG_ERR, "Failed to create sampler worker thread");
        closelog();
        return EXIT_FAILURE;
    }

    syslog(LOG_INFO, "Telemetry logging thread active (Interval: %ds, Output: %s)",
           LOG_INTERVAL_SEC, s_active_log_path);

    pthread_join(sampler_tid, NULL);

    syslog(LOG_INFO, "BeagleBone Black Sensor Logger Service terminated gracefully.");
    closelog();
    return EXIT_SUCCESS;
}
