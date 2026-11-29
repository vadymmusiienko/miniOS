#include "sys/config/config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int config_get_str(const char *key, char *out, long outlen) {
    FILE *cfg = fopen(CONFIG_FILE, "r");
    if (!cfg) {
        fprintf(stderr, "Could not read " CONFIG_FILE ". Make sure that you "
                        "are running from the repository root...\n");
        return -1;
    }

    char line[CONFIG_MAX_LINE];
    char name[CONFIG_MAX_LINE];
    char value[CONFIG_MAX_LINE];
    int found = 0;
    while (!found && fgets(line, sizeof(line), cfg) != NULL) {
        // "%255[^ \t:]" reads the key up to whitespace or ':'
        if (line[0] == '#' ||
            sscanf(line, " %255[^ \t:] : %255s", name, value) != 2) {
            continue;
        }
        found = strcmp(name, key) == 0;
    }
    fclose(cfg);

    if (!found) {
        fprintf(stderr, "Missing \"%s : <value>\" in " CONFIG_FILE "\n", key);
        return -1;
    }
    if ((long)strlen(value) >= outlen) {
        fprintf(stderr, "Value of \"%s\" in " CONFIG_FILE " is too long\n",
                key);
        return -1;
    }
    strcpy(out, value);
    return 0;
}

int config_get_long(const char *key, long *out) {
    char value[CONFIG_MAX_LINE];
    if (config_get_str(key, value, sizeof(value)) != 0) {
        return -1;
    }

    char *end;
    long parsed = strtol(value, &end, 10);
    if (end == value || *end != '\0') {
        fprintf(stderr, "Value of \"%s\" in " CONFIG_FILE " is not a number\n",
                key);
        return -1;
    }
    *out = parsed;
    return 0;
}
