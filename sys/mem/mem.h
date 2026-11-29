#ifndef __MEM_H__
#define __MEM_H__

#define PAGE_SIZE 4096 // size of a page of simulated physical memory

extern void *dram;    // where "memory" lives
extern long mem_size; // size of the memory device (config.cfg "mem_size")

int mem_init(); // construct memory

#endif // __MEM_H__
