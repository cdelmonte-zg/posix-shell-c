#define _POSIX_C_SOURCE 200809L

#include "parser.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void applyRedirects(Command *cmd, int *saved_stdout, int *saved_stderr) {
    *saved_stdout = -1;
    *saved_stderr = -1;

    for (int i = 0; i < cmd->redirects_count; i++) {
        Redirect *r = cmd->redirects[i];
        int flags = O_WRONLY | O_CREAT | (r->append ? O_APPEND : O_TRUNC);
        int fd = open(r->filename, flags, 0644);

        if (fd < 0) {
            perror("open");
            continue;
        }

        if (r->type == REDIRECT_STD) {
            if (*saved_stdout == -1) {
                *saved_stdout = dup(STDOUT_FILENO);
            }
            dup2(fd, STDOUT_FILENO);
        } else {
            if (*saved_stderr == -1) {
                *saved_stderr = dup(STDERR_FILENO);
            }
            dup2(fd, STDERR_FILENO);
        }
        close(fd);
    }
}

static void restoreRedirects(int saved_stdout, int saved_stderr) {
    if (saved_stdout != -1) {
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdout);
    }
    if (saved_stderr != -1) {
        dup2(saved_stderr, STDERR_FILENO);
        close(saved_stderr);
    }
}

static char *find_in_path(const char *cmd) {
    static char fullpath[1024];

    char *path = getenv("PATH");

    if (path == NULL) {
        return NULL;
    }

    char *path_copy = strdup(path);
    char *dir = strtok(path_copy, ":");

    while (dir != NULL) {
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, cmd);
        if (access(fullpath, X_OK) == 0) {
            free(path_copy);
            return fullpath;
        }
        dir = strtok(NULL, ":");
    }

    free(path_copy);
    return NULL;
}

int main(int argc, char *argv[]) {
    while (1) {

        // Flush after every printf
        setbuf(stdout, NULL);
        printf("$ ");

        char input[1024];
        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        Command *cmd = parse(input);

        switch (cmd->type) {
        case CMD_NONE: {
            freeCommand(cmd);
            continue;
        }

        case CMD_EXIT: {
            int code = (cmd->argc > 0) ? atoi(cmd->argv[0]) : 0;
            freeCommand(cmd);
            exit(code);
            break;
        }
        case CMD_ECHO: {
            int saved_stdout, saved_stderr;
            applyRedirects(cmd, &saved_stdout, &saved_stderr);

            for (int i = 0; i < cmd->argc; i++) {
                if (i > 0) {
                    printf(" ");
                }
                printf("%s", cmd->argv[i]);
            }
            printf("\n");

            restoreRedirects(saved_stdout, saved_stderr);
            freeCommand(cmd);
            continue;
        }
        case CMD_TYPE: {
            int saved_stdout, saved_stderr;
            applyRedirects(cmd, &saved_stdout, &saved_stderr);

            for (int i = 0; i < cmd->argc; i++) {
                if (strcmp(cmd->argv[i], "echo") == 0 ||
                    strcmp(cmd->argv[i], "type") == 0 ||
                    strcmp(cmd->argv[i], "exit") == 0) {
                    printf("%s is a shell builtin\n", cmd->argv[i]);
                } else {
                    char *path = find_in_path(cmd->argv[i]);

                    if (path) {
                        printf("%s is %s\n", cmd->argv[i], path);
                    } else {
                        printf("%s: not found\n", cmd->argv[i]);
                    }
                }
            }

            restoreRedirects(saved_stdout, saved_stderr);
            freeCommand(cmd);
            continue;
        }
        case CMD_EXTERNAL: {
            char *path = find_in_path(cmd->argv[0]);
            if (path) {
                pid_t pid = fork();

                if (pid < 0) {
                    perror("fork failed");
                    freeCommand(cmd);
                    exit(EXIT_FAILURE);
                } else if (pid == 0) {
                    int saved_stdout, saved_stderr;
                    applyRedirects(cmd, &saved_stdout, &saved_stderr);

                    execv(path, (char *const *)cmd->argv);
                    exit(1);
                } else {
                    waitpid(pid, NULL, 0);
                }
            } else {
                printf("%s: command not found\n", cmd->argv[0]);
            }
            freeCommand(cmd);
            continue;
        }
        }
    }
    return 0;
}