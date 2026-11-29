#ifndef __CPU_H__
#define __CPU_H__

#include <pthread.h>

extern pthread_t *cores; // one host thread per simulated core

void *kernel_start(void *);
int cpu_init(pthread_t **_cores, int *num_cores);

#endif // __CPU_H__
