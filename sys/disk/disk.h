#ifndef __DISK_H__
#define __DISK_H__

#define DISK_BLOCK_SIZE 4096 // bytes per disk block
#define MAX_DISK_NAME_LEN 256

/*
 * Check that the disk image named by config.cfg "diskname" can be opened
 * Returns 0 on success, -1 otherwise
 */
int disk_init();

/* Read/write exactly one DISK_BLOCK_SIZE block (aborts on I/O errors) */
void read_disk_block(long frame_id, char *buf);
void write_disk_block(long frame_id, const char *buf);

#endif // __DISK_H__
