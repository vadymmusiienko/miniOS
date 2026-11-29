#include "exec.h"
#include "input.h"

#include "util/string.h"

#include <stdio.h>    // to print output
#include <stdlib.h>   // for malloc, realloc, free
#include <sys/wait.h> // for waitpid

/*
 * Read one line (of any length) from in into a newly allocated string
 * Returns the line length, 0 at end of input (*line is NULL), -1 on error
 */
static long read_line(FILE *in, char **line) {
    *line = NULL;
    long line_length = 0;
    while (fgets(input_buffer, BUFFER_SIZE, in) != NULL) {
        long n = strlen(input_buffer);
        char *grown = realloc(*line, line_length + n + 1);
        if (grown == NULL) {
            free(*line);
            *line = NULL;
            return -1;
        }
        *line = grown;
        memcpy(*line + line_length, input_buffer, n + 1);
        line_length += n;

        if (n > 0 && input_buffer[n - 1] == '\n') {
            break; // we have reached the end of the command
        }
    }
    return line_length;
}

/*
 * Run commands read from in until "exit" or end of input
 */
static int run_commands(FILE *in, int interactive) {
    while (1) {
        if (interactive) {
            fprintf(stdout, "> ");
            fflush(stdout);
        }

        char *line;
        long line_length = read_line(in, &line);
        if (line_length < 0) {
            return -1;
        }
        if (line == NULL) {
            break; // end of input
        }

        // clean the messy input string up
        char *command = NULL;
        long command_length = handle_user_input(line, line_length, &command);
        free(line);
        if (command_length < 0) {
            return -1;
        }

        if (command_length == 0) {
            free(command); // blank line
            continue;
        }

        if (strncmp(command, "exit", 5) == 0) {
            // we have reached the end! exit out of the main loop
            free(command);
            break;
        }

        // tokenize input... (num_)tokens are a field of the input.h header
        num_tokens = tokenize_input(command, command_length, &tokens);

        pid_t child_pid = execute_process(command, tokens);
        if (child_pid == -1) {
            // this is our child returning from a bad input!
            fprintf(stderr, "Could not execute command \"%s\"...\n", command);
            return -1;
        } else {
            int stat_loc;
            waitpid(child_pid, &stat_loc, 0);
        }

        free(command);
        userinput_reset();
    }

    return 0;
}

void system_setup() {
    userinput_init();
    exec_init("PATH=/bin:/usr/bin/");
}

void system_cleanup() {
    userinput_cleanup();
    exec_cleanup();
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <script>\n", argv[0]);
        return 1;
    }

    FILE *readfile = fopen(argv[1], "r");
    if (readfile == NULL) {
        fprintf(stderr, "Could not open input file %s... exiting\n", argv[1]);
        return 1;
    }

    system_setup();
    int to_ret = run_commands(readfile, 0);
    system_cleanup();
    fclose(readfile);

    return to_ret;
}
