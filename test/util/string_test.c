// Unit tests for util/string: results must match the C standard library

#include "util/string.h"

#include <assert.h>
#include <stdio.h>

static int sign(int x) { return (x > 0) - (x < 0); }

int main(void) {
    assert(strlen("") == 0);
    assert(strlen("hello") == 5);

    // strncpy pads with '\0' and does not terminate when src is too long
    char buf[8];
    memset(buf, 'x', sizeof(buf));
    assert(strncpy(buf, "abc", 6) == buf);
    assert(buf[0] == 'a' && buf[2] == 'c' && buf[3] == '\0' && buf[5] == '\0');
    assert(buf[6] == 'x');
    strncpy(buf, "abcdefgh", 4);
    assert(buf[3] == 'd' && buf[4] == '\0'); // buf[4] still from the padding

    char cat[16] = "foo";
    assert(strncat(cat, "barbaz", 3) == cat);
    assert(strncmp(cat, "foobar", 16) == 0);

    assert(strncmp("abc", "abc", 3) == 0);
    assert(strncmp("abc", "abd", 2) == 0);
    assert(sign(strncmp("abc", "abd", 3)) == -1);
    assert(sign(strncmp("b", "a", 1)) == 1);
    assert(sign(strncmp("ab", "abc", 5)) == -1);
    assert(sign(strncmp("\xff", "a", 1)) == 1); // compared as unsigned char
    assert(strncmp("exit", "exit", 5) == 0);
    assert(strncmp("exitx", "exit", 5) != 0);

    const char *hay = "find the needle here";
    assert(strstr(hay, "needle") == hay + 9);
    assert(strstr(hay, "") == hay);
    assert(strstr(hay, "missing") == NULL);
    assert(strstr("ab", "abc") == NULL);

    unsigned char bytes[4] = {1, 2, 3, 4};
    assert(memset(bytes, 0x1ff, 3) == bytes); // only the low byte is used
    assert(bytes[0] == 0xff && bytes[2] == 0xff && bytes[3] == 4);

    unsigned char copy[4] = {0};
    assert(memcpy(copy, bytes, 4) == copy);
    assert(copy[0] == 0xff && copy[3] == 4);

    printf("string_test: all tests passed\n");
    return 0;
}
