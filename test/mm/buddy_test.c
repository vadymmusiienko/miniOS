/*
 *   1. process lifetime: allocate an address space, then reclaim it on exit
 *   2. exhaustion: allocate until failure, free, allocate again
 *   3. requests larger than the largest chunk fail cleanly
 *   4. buddies merge only once both halves are free
 *   5. random alloc/free stress with overlap checking
 */

#include <stdio.h>
#include <stdlib.h>

#include "buddy_allocator.h"
#include "sys/mem/mem.h"

#define NUM_LISTS 5

static int failures = 0;
static long initial[NUM_LISTS];

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if (cond) {                                                            \
            printf("  PASS: %s\n", msg);                                       \
        } else {                                                               \
            printf("  FAIL: %s (line %d)\n", msg, __LINE__);                   \
            failures++;                                                        \
        }                                                                      \
    } while (0)

// A list can never hold more blocks than there are pages, so a longer walk
// means a corrupted (cyclic) list; it is reported as -1 instead of hanging
static void snapshot(long counts[NUM_LISTS]) {
    for (int k = 0; k < NUM_LISTS; k++) {
        counts[k] = 0;
        for (chunk_t *c = free_list->lists[k]; c != NULL; c = c->next) {
            if (++counts[k] > mem_size / PAGE_SIZE) {
                printf("  free list %d is cyclic\n", k);
                counts[k] = -1;
                break;
            }
        }
    }
}

static long free_pages(void) {
    long counts[NUM_LISTS], total = 0;
    snapshot(counts);
    for (int k = 0; k < NUM_LISTS; k++)
        total += counts[k] << k;
    return total;
}

static int lists_restored(void) {
    long now[NUM_LISTS];
    snapshot(now);
    for (int k = 0; k < NUM_LISTS; k++)
        if (now[k] != initial[k])
            return 0;
    return 1;
}

// Bytes actually reserved for a request: rounded up to a power-of-two pages
static long block_bytes(long size) {
    long bytes = PAGE_SIZE;
    while (bytes < size)
        bytes *= 2;
    return bytes;
}

static void fill(void *p, long size, unsigned char byte) {
    for (long i = 0; i < size; i++)
        ((unsigned char *)p)[i] = byte;
}

static int holds(void *p, long size, unsigned char byte) {
    for (long i = 0; i < size; i++)
        if (((unsigned char *)p)[i] != byte)
            return 0;
    return 1;
}

static void test_process_lifetime(void) {
    printf("\nTest 1: process allocates its address space, then exits\n");

    // code, data, heap, stack, two buffers
    long sizes[] = {12288, 5000, 40960, 8192, 4096, 1};
    int n = sizeof(sizes) / sizeof(sizes[0]);
    void *seg[n];

    int ok = 1;
    for (int i = 0; i < n; i++) {
        seg[i] = buddy_obj_alloc(sizes[i]);
        ok &= seg[i] != NULL;
    }
    CHECK(ok, "every segment allocated");

    // Write each full block; a later write clobbering an earlier one means
    // two blocks overlap
    for (int i = 0; i < n; i++)
        fill(seg[i], block_bytes(sizes[i]), 0xA0 + i);
    ok = 1;
    for (int i = 0; i < n; i++)
        ok &= holds(seg[i], block_bytes(sizes[i]), 0xA0 + i);
    CHECK(ok, "segments do not overlap");

    // Exit: free in a different order than allocated
    int order[] = {3, 0, 5, 2, 1, 4};
    for (int i = 0; i < n; i++)
        buddy_obj_free(sizes[order[i]], seg[order[i]]);
    CHECK(lists_restored(), "all memory reclaimed and merged");
}

static void test_exhaustion(void) {
    printf("\nTest 2: allocate all memory, fail, free, allocate again\n");

    long total = free_pages();
    void **pages = malloc(sizeof(void *) * total);
    long got = 0;
    void *p;
    while (got < total && (p = page_alloc_n(1)) != NULL)
        pages[got++] = p;

    printf("  allocated %ld of %ld pages\n", got, total);
    CHECK(got == total, "every free page can be allocated");
    CHECK(page_alloc_n(1) == NULL, "next allocation fails when memory is full");

    void *freed = pages[got / 2];
    page_free_n(freed, 1);
    void *again = page_alloc_n(1);
    CHECK(again == freed, "a freed page is handed out again");

    for (long i = 0; i < got; i++)
        page_free_n(pages[i], 1);
    free(pages);
    CHECK(lists_restored(), "all memory reclaimed and merged");

    void *big = page_alloc_n(16);
    CHECK(big != NULL, "a 64 KB allocation works after recovery");
    page_free_n(big, 16);
}

static void test_too_big(void) {
    printf("\nTest 3: requests larger than the largest chunk\n");

    CHECK(buddy_obj_alloc(MAX_CHUNK_SIZE + 1) == NULL, "obj_alloc(64 KB + 1)");
    CHECK(buddy_obj_alloc(1L << 40) == NULL, "obj_alloc(1 TB)");
    CHECK(page_alloc_n(17) == NULL, "page_alloc_n(17)");
    CHECK(buddy_obj_alloc(0) == NULL, "obj_alloc(0)");
    CHECK(page_alloc_n(-1) == NULL, "page_alloc_n(-1)");
    CHECK(lists_restored(), "failed requests leave the free lists untouched");

    // Frees of pointers the allocator never returned must be ignored
    char *p = page_alloc_n(2);
    buddy_obj_free(PAGE_SIZE, NULL);
    buddy_obj_free(PAGE_SIZE, dram);       // metadata, not a managed page
    buddy_obj_free(PAGE_SIZE, p + 100);    // not page-aligned
    page_free_n(p + PAGE_SIZE, 2);         // not aligned to a 2-page block
    buddy_obj_free(MAX_CHUNK_SIZE + 1, p); // impossible size
    page_free_n(p, 2);
    CHECK(lists_restored(), "invalid frees are ignored");

    void *edge = page_alloc_n(16);
    CHECK(edge != NULL, "page_alloc_n(16), exactly 64 KB, works");
    page_free_n(edge, 16);
    CHECK(lists_restored(), "all memory reclaimed and merged");
}

static void test_buddy_merge(void) {
    printf("\nTest 4: buddies merge only when both halves are free\n");

    // Two consecutive 1-page allocations are split from the same block
    char *a = page_alloc_n(1);
    char *b = page_alloc_n(1);
    CHECK(a != NULL && b != NULL && (b - a == PAGE_SIZE || a - b == PAGE_SIZE),
          "two adjacent pages allocated");

    long before[NUM_LISTS], after[NUM_LISTS];
    snapshot(before);
    page_free_n(a, 1);
    snapshot(after);
    CHECK(after[0] == before[0] + 1 && after[1] == before[1],
          "freeing one half does not merge while its buddy is in use");

    page_free_n(b, 1);
    CHECK(lists_restored(), "freeing the second half merges all the way up");

    a = page_alloc_n(1);
    b = page_alloc_n(1);
    page_free_n(b, 1);
    page_free_n(a, 1);
    CHECK(lists_restored(), "merging works in either free order");
}

static void test_random_stress(void) {
    printf("\nTest 5: random alloc/free stress\n");

    enum { MAX_LIVE = 256, ROUNDS = 100000 };
    struct {
        char *addr;
        long size;
        unsigned char tag;
    } live[MAX_LIVE];
    int nlive = 0, corrupt = 0;
    srand(134);

    for (int round = 0; round < ROUNDS; round++) {
        if (nlive > 0 && (rand() % 2 || nlive == MAX_LIVE)) {
            int i = rand() % nlive;
            corrupt +=
                !holds(live[i].addr, block_bytes(live[i].size), live[i].tag);
            buddy_obj_free(live[i].size, live[i].addr);
            live[i] = live[--nlive];
        } else {
            long size = 1 + rand() % MAX_CHUNK_SIZE;
            char *p = buddy_obj_alloc(size);
            if (p == NULL)
                continue;
            unsigned char tag = rand();
            fill(p, block_bytes(size), tag);
            live[nlive].addr = p;
            live[nlive].size = size;
            live[nlive].tag = tag;
            nlive++;
        }
    }
    while (nlive > 0) {
        nlive--;
        corrupt += !holds(live[nlive].addr, block_bytes(live[nlive].size),
                          live[nlive].tag);
        buddy_obj_free(live[nlive].size, live[nlive].addr);
    }

    CHECK(corrupt == 0, "no block was overwritten by another allocation");
    CHECK(lists_restored(), "all memory reclaimed and merged");
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0); // show progress even if a test hangs
    if (mem_init() != 0)
        return 1;
    buddy_init();

    snapshot(initial);
    printf("memory: %ld bytes, %ld pages free after buddy_init\n", mem_size,
           free_pages());
    printf("free lists: 4K=%ld 8K=%ld 16K=%ld 32K=%ld 64K=%ld\n", initial[0],
           initial[1], initial[2], initial[3], initial[4]);

    test_process_lifetime();
    test_exhaustion();
    test_too_big();
    test_buddy_merge();
    test_random_stress();

    printf("\n%s: %d failure(s)\n", failures ? "FAILED" : "ALL TESTS PASSED",
           failures);
    return failures != 0;
}
