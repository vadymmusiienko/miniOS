#include "sys/disk/disk.h"

#include "sys/config/config.h"

#include <stdio.h>
#include <stdlib.h>

static char disk_name[MAX_DISK_NAME_LEN]; // cached config.cfg "diskname"

/*
 * Return the path of the disk image (looked up in config.cfg once)
 */
static const char *get_disk_name() {
    if (disk_name[0] == '\0' &&
        config_get_str("diskname", disk_name, sizeof(disk_name)) != 0) {
        abort();
    }
    return disk_name;
}

/*
 * Open the disk image positioned at the start of block frame_id
 */
static FILE *open_block(long frame_id, const char *mode) {
    FILE *disk = fopen(get_disk_name(), mode);
    if (!disk) {
        fprintf(stderr, "Could not open disk %s (run `make disk`)...\n",
                disk_name);
        abort();
    }
    if (fseek(disk, DISK_BLOCK_SIZE * frame_id, SEEK_SET) != 0) {
        fprintf(stderr, "Could not seek to disk block %ld...\n", frame_id);
        abort();
    }
    return disk;
}

static void close_disk(FILE *disk) {
    if (fclose(disk) == EOF) {
        fprintf(stderr, "Error closing disk...\n");
        abort();
    }
}

int disk_init() {
    char name[MAX_DISK_NAME_LEN];
    if (config_get_str("diskname", name, sizeof(name)) != 0) {
        return -1;
    }
    FILE *disk = fopen(name, "r+");
    if (!disk) {
        fprintf(stderr, "Could not open disk %s (run `make disk`)...\n", name);
        return -1;
    }
    fclose(disk);
    return 0;
}

void read_disk_block(long frame_id, char *buf) {
    FILE *disk = open_block(frame_id, "r");

    long bytes_read = 0;
    unsigned long result;
    while (bytes_read < DISK_BLOCK_SIZE &&
           (result = fread(buf + bytes_read, 1, DISK_BLOCK_SIZE - bytes_read,
                           disk)) > 0) {
        bytes_read += result;
    }
    if (ferror(disk)) {
        fprintf(stderr, "Error reading disk block %ld...\n", frame_id);
        abort();
    }

    // Past the end of the image the disk reads as zeros
    for (long i = bytes_read; i < DISK_BLOCK_SIZE; i++) {
        buf[i] = 0;
    }

    close_disk(disk);
}

void write_disk_block(long frame_id, const char *buf) {
    // "r+" so writing one block never truncates the rest of the disk
    FILE *disk = open_block(frame_id, "r+");

    // Always write the entire block
    long bytes_written = 0;
    unsigned long result;
    while (bytes_written < DISK_BLOCK_SIZE &&
           (result = fwrite(buf + bytes_written, 1,
                            DISK_BLOCK_SIZE - bytes_written, disk)) > 0) {
        bytes_written += result;
    }
    if (bytes_written != DISK_BLOCK_SIZE) {
        fprintf(stderr, "Error writing disk block %ld...\n", frame_id);
        abort();
    }

    close_disk(disk);
}
