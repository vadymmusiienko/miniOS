#ifndef __STRING_H__
#define __STRING_H__

#define MAX_STRING_LEN 256

/* See "man 3 strlen" */
unsigned long strlen(const char *str);

/*
 * See "man 3 strncpy": copies at most n bytes and pads with '\0'. If src is n
 * bytes or longer, dest is NOT terminated - callers must terminate it.
 */
char *strncpy(char *dest, const char *src, unsigned long n);

/* See "man 3 strncat": appends at most n bytes of src, always terminates */
char *strncat(char *dest, const char *src, unsigned long n);

/* See "man 3 strncmp" */
int strncmp(const char *s1, const char *s2, unsigned long n);

/* See "man 3 strstr" */
char *strstr(const char *haystack, const char *needle);

/* See "man 3 memset" */
void *memset(void *s, int c, unsigned long n);

/* See "man 3 memcpy" */
void *memcpy(void *dest, const void *src, unsigned long n);

#endif // __STRING_H__
