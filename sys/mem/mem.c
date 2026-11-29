#include "sys/mem/mem.h"

#include "sys/config/config.h"

#include <stdio.h>  // for fprintf
#include <stdlib.h> // for malloc

void *dram;
long mem_size;

int mem_init() {
    long size;
    if (config_get_long("mem_size", &size) != 0) {
        return -1;
    }
    if (size < PAGE_SIZE) {
        fprintf(stderr, "mem_size must be at least one page (%d bytes)\n",
                PAGE_SIZE);
        return -1;
    }

    dram = malloc(size);
    if (!dram) {
        fprintf(stderr, "Could not allocate memory\n");
        return -1;
    }

    // Expose memory size to the allocator
    mem_size = size;
    return 0;
}
