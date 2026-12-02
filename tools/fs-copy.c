// Copy a host file into the root directory of the disk image
//   fs-copy <host file> <name>

#include "buddy_allocator.h"
#include "svfs.h"
#include "util/string.h"

#include <stdio.h>

static char data[SV_MAX_FILE_SIZE]; // room for the largest possible file

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: fs-copy <host file> <name>\n");
        return 1;
    }

    FILE *host = fopen(argv[1], "rb");
    if (host == NULL) {
        perror(argv[1]);
        return 1;
    }
    long len = fread(data, 1, sizeof(data), host);
    fclose(host);

    mem_init();
    buddy_init();
    svfs_init();

    vnode_t *root = vfs_root_fs.fs_root;
    vnode_t *file;

    // Create the file and write to it
    if (root->vn_ops->mknod(root, argv[2], strlen(argv[2]), &file) != 0 ||
        file->vn_ops->write(file, 0, data, len) != len) {
        fprintf(stderr, "fs-copy: could not write /%s\n", argv[2]);
        return 1;
    }

    mobj_flush(&file->vn_mobj); // save it to disk

    printf("fs-copy: copied %s\n", argv[1]);
    return 0;
}
