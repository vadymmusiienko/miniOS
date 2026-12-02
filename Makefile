#   make - build everything, make test - run all tests, make disk - create a fresh disk image,
#   make shell-disk - fresh disk image with the shell at /shell

CC     := gcc
CFLAGS := -std=gnu11 -g -Og -Wall -fno-builtin -fno-pie -no-pie \
          -Wno-int-conversion -I. -Iinclude -Iuser/shell/include

KERNEL  := $(wildcard util/*.c src/*/*.c) sys/config/config.c sys/disk/disk.c \
           sys/mem/mem.c
HEADERS := $(wildcard include/*.h util/*.h sys/*/*.h user/shell/include/*.h)
SH_SRCS := $(wildcard user/shell/src/*.c) util/string.c

UTIL_TESTS := bin/test/util/list_test bin/test/util/string_test
PROC_TESTS := bin/test/proc/boot_test bin/test/proc/fork_test bin/test/proc/kill_test
FS_TESTS   := bin/test/fs/test1_host_to_fs bin/test/fs/test2_fs_to_host \
              bin/test/fs/test3_persist bin/test/fs/test4_paths

all: $(UTIL_TESTS) $(PROC_TESTS) $(FS_TESTS) bin/shell bin/readfile bin/fs-maker \
     bin/fs-copy

# Every kernel test is built with the whole kernel
bin/test/%: test/%.c $(KERNEL) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(KERNEL) -o $@

bin/fs-copy: tools/fs-copy.c $(KERNEL) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(KERNEL) -o $@

bin/shell bin/readfile: bin/%: user/shell/test/%.c $(SH_SRCS) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(SH_SRCS) -o $@

bin/fs-maker: tools/fs-maker.c sys/disk/disk.c sys/config/config.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

test: test-util test-proc test-fs test-shell shell-disk

test-util: $(UTIL_TESTS)
	./bin/test/util/list_test
	./bin/test/util/string_test

test-proc: $(PROC_TESTS)
	./bin/test/proc/boot_test
	./bin/test/proc/fork_test
	./bin/test/proc/kill_test

# The fs tests share one disk image and must run in this order
test-fs: $(FS_TESTS) disk
	./bin/test/fs/test1_host_to_fs
	./bin/test/fs/test2_fs_to_host
	cmp test/fs/test1_host_to_fs.c bin/hello.txt
	./bin/test/fs/test3_persist write
	./bin/test/fs/test3_persist read
	./bin/test/fs/test4_paths

test-shell: bin/readfile
	./bin/readfile user/shell/test/input0.sh > bin/input0.out
	diff user/shell/test/input0.expected bin/input0.out

disk: bin/fs-maker
	./bin/fs-maker

# Fresh disk with the shell binary at /shell
shell-disk: bin/fs-maker bin/fs-copy bin/shell
	./bin/fs-maker
	./bin/fs-copy bin/shell shell

clean:
	rm -rf bin

.PHONY: all test test-util test-proc test-fs test-shell disk shell-disk clean
