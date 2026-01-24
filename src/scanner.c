#include "scanner.h"

const char *read_until(const char *input, char delim, bool handle_escape,
                       char *buffer, int *buf_len) {
    while (*input != delim && *input != '\0') {

        if (handle_escape && *input == '\\' &&
            (input[1] == '\"' || input[1] == '\\' || input[1] == '$')) {
            input++;
        }

        buffer[(*buf_len)++] = *input++;
    }

    if (*input == '\0') {
        return NULL;
    }

    return input;
}

bool scan(Command *cmd, const char *input) {
    int capacity = 8;
    cmd->argv = malloc(capacity * sizeof(char *));
    cmd->argc = 0;

    char buffer[1024];
    int buf_len = 0;

    while (*input != '\0') {

        while (*input == ' ') {
            input++;
        }

        if (*input == '\0') {
            break;
        }

        buf_len = 0;

        while (*input != ' ' && *input != '\0') {
            if (*input == '\\' && input[1] != '\0') {
                input++;
                buffer[buf_len++] = *input++;
            } else if (*input == '\'') {
                input++;

                input = read_until(input, '\'', false, buffer, &buf_len);

                if (input == NULL) {
                    return false;
                }

                input++;
            } else if (*input == '\"') {
                input++;

                input = read_until(input, '\"', true, buffer, &buf_len);

                if (input == NULL) {
                    return false;
                }

                input++;
            } else {
                buffer[buf_len++] = *input++;
            }
        }

        if (buf_len > 0) {
            buffer[buf_len] = '\0';
            cmd->argv[cmd->argc++] = strdup(buffer);
        }
    }

    cmd->argv[cmd->argc] = NULL;

    return true;
}

void initCommand(Command *cmd) {
    cmd->argv = NULL;
    cmd->argc = 0;
}

void freeCommand(Command *cmd) {
    for (int i = 0; i < cmd->argc; i++) {
        free(cmd->argv[i]);
    }
    free(cmd->argv);
    cmd->argv = NULL;
    cmd->argc = 0;
}