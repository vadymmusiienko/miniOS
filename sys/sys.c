#include "sys/cpu/cpu.h"
#include "sys/disk/disk.h"
#include "sys/mem/mem.h"
#include "sys/config/config.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

int
main()
{
    printf("Welcome to your CS134 OS!\n");

    // open log file and notify user where to find output
    char logname[CONFIG_MAX_LINE];
    if (config_get_str("logname", logname, sizeof(logname)) != 0) {
        return -1;
    }
    char log_filename[CONFIG_MAX_LINE + 5];
    snprintf(log_filename, sizeof(log_filename), "logs/%s", logname);

    FILE *log = fopen(log_filename, "w");
    if (!log) {
        fprintf(stderr, "Could not open output log...\n");
        return -1;
    }

    fprintf(log, "\nWaking things up...\n");

    fprintf(log, "... turning on the disk...  ");
    if (disk_init() != 0) {
        fprintf(stderr, "Error opening file for simulated disk... exiting!\n");
        return -1;
    }
    fprintf(log, "Success!\n");

    fprintf(log, "... booting up memory...  ");
    if (mem_init() != 0) {
        fprintf(stderr, "Error allocating memory for simulated memory... exiting!\n");
        return -1;
    }
    fprintf(log, "Success!\n");


    fprintf(log, "... booting up cpu...  ");
    pthread_t *core_threads;
    int num_cores;
    if (cpu_init(&core_threads, &num_cores) != 0) {
        fprintf(stderr, "Error starting threads for simulated cpu... exiting!\n");
        return -1;
    }
    fprintf(log, "Success!\n");


    fprintf(log, "... executing kernel...  ");

    for (int i = 0; i < num_cores; i++) {
        pthread_join(core_threads[i], NULL);
    }
    free(core_threads);

    return 0;
}
