#include "util/list.h"

void list_link_init(list_link_t *link, void *parent) {
    link->next = NULL;
    link->prev = NULL;
    link->parent = parent;
}

void list_init(list_t *l) {
    l->head = NULL;
    l->tail = NULL;
    l->size = 0;
}

void list_insert_front(list_t *l, list_link_t *link) {
    link->prev = NULL;
    link->next = l->head;
    if (l->head != NULL) {
        l->head->prev = link;
    } else {
        l->tail = link;
    }
    l->head = link;
    l->size++;
}

void list_insert_back(list_t *l, list_link_t *link) {
    link->next = NULL;
    link->prev = l->tail;
    if (l->tail != NULL) {
        l->tail->next = link;
    } else {
        l->head = link;
    }
    l->tail = link;
    l->size++;
}

void list_insert(list_t *l, list_link_t *link) { list_insert_back(l, link); }

/*
 * Unlink a link that is known to be on l, fixing head/tail and clearing the
 * link's own pointers so a stale link can never be used to walk the list
 */
static void list_unlink(list_t *l, list_link_t *link) {
    if (link->prev != NULL) {
        link->prev->next = link->next;
    } else {
        l->head = link->next;
    }
    if (link->next != NULL) {
        link->next->prev = link->prev;
    } else {
        l->tail = link->prev;
    }
    link->next = NULL;
    link->prev = NULL;
    l->size--;
}

list_link_t *list_remove_front(list_t *l) {
    list_link_t *link = l->head;
    if (link != NULL) {
        list_unlink(l, link);
    }
    return link;
}

list_link_t *list_remove_back(list_t *l) {
    list_link_t *link = l->tail;
    if (link != NULL) {
        list_unlink(l, link);
    }
    return link;
}

void list_remove_link(list_t *l, list_link_t *link) {
    // Only unlink links that are actually on this list
    for (list_link_t *element = l->head; element != NULL;
         element = element->next) {
        if (element == link) {
            list_unlink(l, link);
            return;
        }
    }
}
