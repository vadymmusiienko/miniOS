#ifndef __CONFIG_H__
#define __CONFIG_H__

/*
 * Reader for config.cfg
 */

#define CONFIG_FILE "config.cfg"
#define CONFIG_MAX_LINE 256

/*
 * Copy the value of key into out (at most outlen bytes, always terminated)
 * Returns 0 on success, -1 if the file or key is missing or the value is too
 * long (an error is printed to stderr)
 */
int config_get_str(const char *key, char *out, long outlen);

/*
 * Parse the value of key as a decimal integer into out
 * Returns 0 on success, -1 on any error (printed to stderr)
 */
int config_get_long(const char *key, long *out);

#endif // __CONFIG_H__
