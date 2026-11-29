#include "sys/cpu/cpu.h"

#include "kmain.h"
#include "sys/config/config.h"

#include <stdio.h>
#include <stdlib.h>

pthread_t *cores;

void *kernel_start(void *arg) {
    kmain();
    return NULL;
}

int cpu_init(pthread_t **_cores, int *num_cores) {
    long ncores;
    if (config_get_long("cores", &ncores) != 0) {
        return -1;
    }
    if (ncores < 1) {
        fprintf(stderr, "cores must be at least 1\n");
        return -1;
    }

    cores = malloc(sizeof(pthread_t) * ncores);
    if (!cores) {
        fprintf(stderr, "Could not allocate cores\n");
        return -1;
    }
    for (int i = 0; i < ncores; i++) {
        if (pthread_create(&cores[i], NULL, kernel_start, NULL) != 0) {
            fprintf(stderr, "Failed to start core!\n");
            return -1;
        }
    }

    *num_cores = (int)ncores;
    *_cores = cores;
    return 0;
}
