#define _POSIX_C_SOURCE 200809L

#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

char *find_in_path(const char *cmd) {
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

        input[strcspn(input, "\n")] = 0;

        Command cmd;
        initCommand(&cmd);
        scan(&cmd, input);

        if (cmd.argc == 0) {
            freeCommand(&cmd);
            continue;
        }

        if (strcmp(cmd.argv[0], "exit") == 0) {
            int code = 0;

            if (cmd.argc > 1)
                code = atoi(cmd.argv[1]);

            freeCommand(&cmd);
            exit(code);
        }

        if (strcmp(cmd.argv[0], "echo") == 0) {

            for (int i = 1; i < cmd.argc; i++) {
                if (i > 1)
                    printf(" ");
                printf("%s", cmd.argv[i]);
            }

            printf("\n");

            freeCommand(&cmd);
            continue;
        }

        if (strcmp(cmd.argv[0], "type") == 0) {

            for (int i = 1; i < cmd.argc; i++) {
                char *arg = cmd.argv[i];

                if (strcmp(arg, "echo") == 0 || strcmp(arg, "type") == 0 ||
                    strcmp(arg, "exit") == 0) {
                    printf("%s is a shell builtin\n", arg);
                } else {
                    char *path = find_in_path(arg);

                    if (path) {
                        printf("%s is %s\n", arg, path);
                    } else {
                        printf("%s: not found\n", arg);
                    }
                }
            }

            freeCommand(&cmd);
            continue;
        }

        char *path = find_in_path(cmd.argv[0]);

        if (path) {
            pid_t pid = fork();

            if (pid < 0) {
                perror("fork failed");
                freeCommand(&cmd);
                exit(EXIT_FAILURE);
            } else if (pid == 0) {
                execv(path, cmd.argv);
                exit(1);
            } else {
                waitpid(pid, NULL, 0);
            }
            freeCommand(&cmd);
            continue;
        }

        printf("%s: command not found\n", cmd.argv[0]);
        freeCommand(&cmd);
    }

    return 0;
}