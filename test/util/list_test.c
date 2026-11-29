// Unit tests for util/list: head/tail/size stay correct and removed links are
// fully detached, whichever end or middle element is removed

#include "util/list.h"

#include <assert.h>
#include <stdio.h>

#define N 5

static list_link_t links[N];

// Walk the list both ways and check it holds exactly expected[0..n)
static void check(list_t *l, int *expected, int n) {
    assert(l->size == n);
    list_link_t *link = l->head;
    for (int i = 0; i < n; i++, link = link->next) {
        assert(link == &links[expected[i]]);
        assert(link->parent == &links[expected[i]]);
    }
    assert(link == NULL);
    link = l->tail;
    for (int i = n - 1; i >= 0; i--, link = link->prev) {
        assert(link == &links[expected[i]]);
    }
    assert(link == NULL);
}

static void fill(list_t *l) {
    list_init(l);
    for (int i = 0; i < N; i++) {
        list_link_init(&links[i], &links[i]);
        list_insert_back(l, &links[i]);
    }
}

static void assert_detached(list_link_t *link) {
    assert(link->next == NULL && link->prev == NULL);
}

int main(void) {
    list_t l;

    list_init(&l);
    check(&l, NULL, 0);
    assert(list_remove_front(&l) == NULL);
    assert(list_remove_back(&l) == NULL);

    fill(&l);
    check(&l, (int[]){0, 1, 2, 3, 4}, 5);

    assert(list_remove_front(&l) == &links[0]);
    assert_detached(&links[0]);
    check(&l, (int[]){1, 2, 3, 4}, 4);

    assert(list_remove_back(&l) == &links[4]);
    assert_detached(&links[4]);
    check(&l, (int[]){1, 2, 3}, 3);

    list_remove_link(&l, &links[1]); // head
    assert_detached(&links[1]);
    check(&l, (int[]){2, 3}, 2);

    list_remove_link(&l, &links[3]); // tail
    check(&l, (int[]){2}, 1);

    list_remove_link(&l, &links[0]); // not on the list: ignored
    check(&l, (int[]){2}, 1);

    list_remove_link(&l, &links[2]); // last one
    check(&l, NULL, 0);

    fill(&l);
    list_remove_link(&l, &links[2]); // middle
    check(&l, (int[]){0, 1, 3, 4}, 4);
    list_insert_front(&l, &links[2]);
    check(&l, (int[]){2, 0, 1, 3, 4}, 5);

    // Draining from the head (as proc_destroy does) visits each link once
    int drained = 0;
    while (l.size > 0) {
        list_link_t *head = l.head;
        list_remove_link(&l, head);
        assert(l.head != head);
        drained++;
    }
    assert(drained == N && l.head == NULL && l.tail == NULL);

    printf("list_test: all tests passed\n");
    return 0;
}
