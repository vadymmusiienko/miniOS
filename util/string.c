#include "util/string.h"

#include "util/ktypes.h" // for NULL

unsigned long strlen(const char *str) {
    unsigned long length = 0;
    while (str[length] != '\0') {
        length++;
    }
    return length;
}

char *strncpy(char *dest, const char *src, unsigned long n) {
    unsigned long i = 0;
    for (; i < n && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
    return dest;
}

char *strncat(char *dest, const char *src, unsigned long n) {
    unsigned long dest_len = strlen(dest);
    unsigned long i = 0;
    for (; i < n && src[i] != '\0'; i++) {
        dest[dest_len + i] = src[i];
    }
    dest[dest_len + i] = '\0';
    return dest;
}

int strncmp(const char *s1, const char *s2, unsigned long n) {
    for (unsigned long i = 0; i < n; i++) {
        // Compare as unsigned char, as the C standard requires
        unsigned char c1 = s1[i];
        unsigned char c2 = s2[i];
        if (c1 != c2) {
            return c1 - c2;
        }
        if (c1 == '\0') {
            return 0;
        }
    }
    return 0;
}

char *strstr(const char *haystack, const char *needle) {
    unsigned long haystack_len = strlen(haystack);
    unsigned long needle_len = strlen(needle);

    // Needle cannot be longer than the haystack
    if (needle_len > haystack_len) {
        return NULL;
    }

    for (unsigned long i = 0; i <= haystack_len - needle_len; i++) {
        if (strncmp(haystack + i, needle, needle_len) == 0) {
            return (char *)(haystack + i);
        }
    }

    return NULL;
}

void *memset(void *s, int c, unsigned long n) {
    unsigned char *p = s;
    for (unsigned long i = 0; i < n; i++) {
        p[i] = (unsigned char)c;
    }
    return s;
}

void *memcpy(void *dest, const void *src, unsigned long n) {
    unsigned char *d = dest;
    const unsigned char *s = src;
    for (unsigned long i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dest;
}
