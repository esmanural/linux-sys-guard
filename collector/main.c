#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    long total_kb;
    long available_kb;
    double used_percent;
} MemStats;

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

int main() {
    MemStats mem;
    if (read_memory_stats(&mem) != 0) {
        fprintf(stderr, "Error reading memory stats\n");
        return 1;
    }

    printf("{\"mem_total_mb\": %ld, \"mem_available_mb\": %ld, \"mem_used_percent\": %.2f}\n",
           mem.total_kb / 1024,
           mem.available_kb / 1024,
           mem.used_percent);

    return 0;
}