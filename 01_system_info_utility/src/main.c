/**
 * @file main.c
 * @brief BeagleBone Black Linux System Telemetry and Hardware Monitor
 * @details Reads system runtime metrics from virtual file systems (/proc and /sys),
 *          including CPU core temperature, RAM allocation, load average, and kernel release.
 * @author S. Sherifred Singh
 * @date 2026-11-18
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PROC_VERSION_PATH   "/proc/version"
#define PROC_MEMINFO_PATH   "/proc/meminfo"
#define PROC_LOADAVG_PATH   "/proc/loadavg"
#define PROC_UPTIME_PATH    "/proc/uptime"
#define PROC_CPUINFO_PATH   "/proc/cpuinfo"
#define SYS_THERMAL_PATH    "/sys/class/thermal/thermal_zone0/temp"

typedef struct {
    char kernel_version[128];
    char cpu_model[64];
    float cpu_mhz;
    float cpu_temp_c;
    unsigned long mem_total_kb;
    unsigned long mem_free_kb;
    unsigned long mem_avail_kb;
    float uptime_sec;
    float load_1min;
    float load_5min;
    float load_15min;
} bbb_sysinfo_t;

static int read_file_line(const char *path, char *buffer, size_t max_len)
{
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return -1;
    }
    if (!fgets(buffer, max_len, fp)) {
        fclose(fp);
        return -1;
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
    fclose(fp);
    return 0;
}

static int collect_thermal(bbb_sysinfo_t *info)
{
    char buf[32];
    if (read_file_line(SYS_THERMAL_PATH, buf, sizeof(buf)) == 0) {
        long temp_milli = atol(buf);
        info->cpu_temp_c = (float)temp_milli / 1000.0f;
        return 0;
    }
    info->cpu_temp_c = -1.0f;
    return -1;
}

static int collect_memory(bbb_sysinfo_t *info)
{
    FILE *fp = fopen(PROC_MEMINFO_PATH, "r");
    if (!fp) {
        return -1;
    }

    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "MemTotal:", 9) == 0) {
            sscanf(line, "MemTotal: %lu kB", &info->mem_total_kb);
        } else if (strncmp(line, "MemFree:", 8) == 0) {
            sscanf(line, "MemFree: %lu kB", &info->mem_free_kb);
        } else if (strncmp(line, "MemAvailable:", 13) == 0) {
            sscanf(line, "MemAvailable: %lu kB", &info->mem_avail_kb);
        }
    }
    fclose(fp);
    return 0;
}

static int collect_cpu_and_kernel(bbb_sysinfo_t *info)
{
    char line[256];

    /* Kernel release */
    if (read_file_line(PROC_VERSION_PATH, line, sizeof(line)) == 0) {
        char *p = strstr(line, "Linux version ");
        if (p) {
            sscanf(p, "Linux version %127s", info->kernel_version);
        } else {
            strncpy(info->kernel_version, "Linux (Standard)", sizeof(info->kernel_version) - 1);
        }
    }

    /* CPU model from /proc/cpuinfo */
    FILE *fp = fopen(PROC_CPUINFO_PATH, "r");
    if (fp) {
        strncpy(info->cpu_model, "TI AM3358 (ARM Cortex-A8)", sizeof(info->cpu_model) - 1);
        info->cpu_mhz = 1000.0f;
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "model name", 10) == 0) {
                char *colon = strchr(line, ':');
                if (colon) {
                    colon++;
                    while (*colon == ' ') colon++;
                    colon[strcspn(colon, "\r\n")] = '\0';
                    strncpy(info->cpu_model, colon, sizeof(info->cpu_model) - 1);
                }
            } else if (strncmp(line, "BogoMIPS", 8) == 0) {
                char *colon = strchr(line, ':');
                if (colon) {
                    sscanf(colon + 1, "%f", &info->cpu_mhz);
                }
            }
        }
        fclose(fp);
    }

    /* Uptime and load */
    if (read_file_line(PROC_UPTIME_PATH, line, sizeof(line)) == 0) {
        sscanf(line, "%f", &info->uptime_sec);
    }

    if (read_file_line(PROC_LOADAVG_PATH, line, sizeof(line)) == 0) {
        sscanf(line, "%f %f %f", &info->load_1min, &info->load_5min, &info->load_15min);
    }

    return 0;
}

static void print_telemetry_report(const bbb_sysinfo_t *info)
{
    printf("\n============================================================\n");
    printf("  BEAGLEBONE BLACK SYSTEM TELEMETRY MONITOR\n");
    printf("  Target: TI AM3358 (ARMv7-A) | Host ABI: armhf\n");
    printf("============================================================\n");
    printf("  [KERNEL]   Release:      %s\n", info->kernel_version);
    printf("  [PROCESSOR]Model:        %s\n", info->cpu_model);

    if (info->cpu_temp_c >= 0.0f) {
        printf("  [THERMAL]  Core Temp:    %.2f C\n", info->cpu_temp_c);
    } else {
        printf("  [THERMAL]  Core Temp:    Sensor unavailable (sysfs node inactive)\n");
    }

    unsigned long mem_used_kb = info->mem_total_kb - info->mem_avail_kb;
    float mem_used_pct = (info->mem_total_kb > 0) ?
        ((float)mem_used_kb / (float)info->mem_total_kb) * 100.0f : 0.0f;

    printf("  [MEMORY]   Total RAM:    %lu MB\n", info->mem_total_kb / 1024);
    printf("             Used RAM:     %lu MB (%.1f%%)\n", mem_used_kb / 1024, mem_used_pct);
    printf("             Free RAM:     %lu MB\n", info->mem_avail_kb / 1024);

    unsigned long days = (unsigned long)info->uptime_sec / 86400;
    unsigned long hours = ((unsigned long)info->uptime_sec % 86400) / 3600;
    unsigned long mins = ((unsigned long)info->uptime_sec % 3600) / 60;
    unsigned long secs = (unsigned long)info->uptime_sec % 60;

    printf("  [UPTIME]   System Run:   %lud %luh %lum %lus\n", days, hours, mins, secs);
    printf("  [LOAD AVG] 1m: %.2f | 5m: %.2f | 15m: %.2f\n",
           info->load_1min, info->load_5min, info->load_15min);
    printf("============================================================\n\n");
}

int main(void)
{
    bbb_sysinfo_t sysinfo;
    memset(&sysinfo, 0, sizeof(sysinfo));

    collect_thermal(&sysinfo);
    collect_memory(&sysinfo);
    collect_cpu_and_kernel(&sysinfo);

    print_telemetry_report(&sysinfo);

    return 0;
}
