#define _DEFAULT_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_PROCS 1024

typedef struct {
    long total_kb;
    long available_kb;
    double used_percent;
} MemStats;

typedef struct {
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
    unsigned long long steal;
} CpuTimes;

typedef struct {
    int pid;
    char name[64];
    long rss_kb;
} ProcInfo;

int read_memory_stats(MemStats *stats) {
    FILE *fp = fopen("/proc/meminfo", "r");
    if (fp == NULL) {
        perror("Failed to open /proc/meminfo");
        return -1;
    }

    char line[256];
    long mem_total = 0;
    long mem_available = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "MemTotal: %ld kB", &mem_total) == 1) continue;
        if (sscanf(line, "MemAvailable: %ld kB", &mem_available) == 1) continue;
        if (mem_total > 0 && mem_available > 0) break;
    }
    fclose(fp);

    if (mem_total == 0) return -1;

    stats->total_kb = mem_total;
    stats->available_kb = mem_available;
    stats->used_percent = ((double)(mem_total - mem_available) / mem_total) * 100.0;
    return 0;
}

int read_cpu_times(CpuTimes *cpu_stats) {
    FILE *fp = fopen("/proc/stat", "r");
    if (fp == NULL) {
        perror("Failed to open /proc/stat");
        return -1;
    }

    char line[256];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);

    int parsed = sscanf(line, "cpu  %llu %llu %llu %llu %llu %llu %llu %llu",
                        &cpu_stats->user, &cpu_stats->nice, &cpu_stats->system, &cpu_stats->idle,
                        &cpu_stats->iowait, &cpu_stats->irq, &cpu_stats->softirq, &cpu_stats->steal);
    return (parsed >= 4) ? 0 : -1;
}

double calculate_cpu_usage(void) {
    CpuTimes t1, t2;
    if (read_cpu_times(&t1) != 0) return -1.0;

    usleep(500000);

    if (read_cpu_times(&t2) != 0) return -1.0;

    unsigned long long idle1 = t1.idle + t1.iowait;
    unsigned long long idle2 = t2.idle + t2.iowait;

    unsigned long long non_idle1 = t1.user + t1.nice + t1.system + t1.irq + t1.softirq + t1.steal;
    unsigned long long non_idle2 = t2.user + t2.nice + t2.system + t2.irq + t2.softirq + t2.steal;

    unsigned long long total1 = idle1 + non_idle1;
    unsigned long long total2 = idle2 + non_idle2;

    unsigned long long total_diff = total2 - total1;
    unsigned long long idle_diff = idle2 - idle1;

    if (total_diff == 0) return 0.0;
    return ((double)(total_diff - idle_diff) / total_diff) * 100.0;
}

int is_numeric_dir(const char *name) {
    for (int i = 0; name[i] != '\0'; i++) {
        if (!isdigit((unsigned char)name[i])) return 0;
    }
    return 1;
}

int compare_procs_desc(const void *a, const void *b) {
    const ProcInfo *p1 = (const ProcInfo *)a;
    const ProcInfo *p2 = (const ProcInfo *)b;
    if (p2->rss_kb > p1->rss_kb) return 1;
    if (p2->rss_kb < p1->rss_kb) return -1;
    return 0;
}

int get_top_memory_processes(ProcInfo *procs, int max_count) {
    DIR *dir = opendir("/proc");
    if (dir == NULL) return 0;

    struct dirent *entry;
    int count = 0;

    while ((entry = readdir(dir)) != NULL && count < max_count) {
        if (!is_numeric_dir(entry->d_name)) continue;

        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/status", entry->d_name);

        FILE *fp = fopen(path, "r");
        if (fp == NULL) continue;

        ProcInfo info;
        info.pid = atoi(entry->d_name);
        strcpy(info.name, "unknown");
        info.rss_kb = 0;

        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "Name:", 5) == 0) {
                sscanf(line + 5, " %63s", info.name);
            } else if (strncmp(line, "VmRSS:", 6) == 0) {
                sscanf(line + 6, " %ld kB", &info.rss_kb);
                break;
            }
        }
        fclose(fp);

        if (info.rss_kb > 0) {
            procs[count++] = info;
        }
    }
    closedir(dir);

    qsort(procs, count, sizeof(ProcInfo), compare_procs_desc);
    return count;
}

int main(void) {
    MemStats mem;
    if (read_memory_stats(&mem) != 0) {
        fprintf(stderr, "Error reading memory stats\n");
        return 1;
    }

    double cpu_percent = calculate_cpu_usage();
    if (cpu_percent < 0.0) {
        fprintf(stderr, "Error reading CPU stats\n");
        return 1;
    }

    ProcInfo procs[MAX_PROCS];
    int proc_count = get_top_memory_processes(procs, MAX_PROCS);
    int top_n = (proc_count < 3) ? proc_count : 3;

    printf("{\"cpu_used_percent\": %.2f, \"mem_total_mb\": %ld, \"mem_available_mb\": %ld, \"mem_used_percent\": %.2f, \"top_processes\": [",
           cpu_percent,
           mem.total_kb / 1024,
           mem.available_kb / 1024,
           mem.used_percent);

    for (int i = 0; i < top_n; i++) {
        printf("{\"pid\": %d, \"name\": \"%s\", \"mem_mb\": %.2f}%s",
               procs[i].pid,
               procs[i].name,
               procs[i].rss_kb / 1024.0,
               (i < top_n - 1) ? ", " : "");
    }

    printf("]}\n");
    return 0;
}