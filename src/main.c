#define _POSIX_C_SOURCE 200809L

#include "completion.h"
#include "parser.h"
#include <fcntl.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static CompletionResult currentResult;
static int currentIndex;

static char *commandGenerator(const char *text, int state) {
    if (state == 0) {
        currentResult = completeCommand(text, strlen(text));
        currentIndex = 0;
    }

    if (currentIndex < currentResult.count) {
        return strdup(currentResult.matches[currentIndex++]);
    }

    freeCompletionResult(&currentResult);
    return NULL;
}

static char **shellCompletion(const char *text, int start, int end) {
    rl_attempted_completion_over = 1;

    char *buffer = strndup(rl_line_buffer, rl_point);
    CompletionInfo info = getCompletionInfo(buffer);
    free(buffer);

    if (info.context == COMPLETE_COMMAND) {
        return rl_completion_matches(text, commandGenerator);
    }

    return NULL;
}

static void displayMatches(char **matches, int num_matches,
                           int max_length) {
    printf("\n");
    for (int i = 1; i <= num_matches; i++) {
        if (i > 1) {
            printf("  ");
        }
        printf("%s", matches[i]);
    }
    printf("\n");

    rl_on_new_line();
    rl_redisplay();
}

static void applyRedirects(ASTNode *node, int *saved_stdout,
                           int *saved_stderr) {
    *saved_stdout = -1;
    *saved_stderr = -1;

    for (int i = 0; i < node->redirects_count; i++) {
        Redirect *r = node->redirects[i];
        int flags = O_WRONLY | O_CREAT | (r->append ? O_APPEND : O_TRUNC);
        int fd = open(r->filename, flags, 0644);

        if (fd < 0) {
            perror("open");
            continue;
        }

        if (r->fd == REDIRECT_STDOUT) {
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
    rl_attempted_completion_function = shellCompletion;
    rl_completion_display_matches_hook = displayMatches;

    while (1) {
        char *input = readline("$ ");
        if (input == NULL)
            break;

        if (*input) {
            add_history(input);
        }

        char *line = malloc(strlen(input) + 2);
        sprintf(line, "%s\n", input);

        ASTNode *node = parse(line);

        switch (node->cmd.type) {
        case CMD_NONE:
            break;

        case CMD_BUILTIN_EXIT: {
            int code = (node->cmd.argc > 0) ? atoi(node->cmd.argv[0]) : 0;
            freeASTNode(node);
            free(line);
            free(input);
            exit(code);
        }

        case CMD_BUILTIN_ECHO: {
            int saved_stdout, saved_stderr;
            applyRedirects(node, &saved_stdout, &saved_stderr);

            for (int i = 0; i < node->cmd.argc; i++) {
                if (i > 0) {
                    printf(" ");
                }
                printf("%s", node->cmd.argv[i]);
            }
            printf("\n");

            restoreRedirects(saved_stdout, saved_stderr);
            break;
        }

        case CMD_BUILTIN_TYPE: {
            int saved_stdout, saved_stderr;
            applyRedirects(node, &saved_stdout, &saved_stderr);

            for (int i = 0; i < node->cmd.argc; i++) {
                if (strcmp(node->cmd.argv[i], BUILTIN_ECHO) == 0 ||
                    strcmp(node->cmd.argv[i], BUILTIN_TYPE) == 0 ||
                    strcmp(node->cmd.argv[i], BUILTIN_EXIT) == 0) {
                    printf("%s is a shell builtin\n", node->cmd.argv[i]);
                } else {
                    char *path = find_in_path(node->cmd.argv[i]);

                    if (path) {
                        printf("%s is %s\n", node->cmd.argv[i], path);
                    } else {
                        printf("%s: not found\n", node->cmd.argv[i]);
                    }
                }
            }

            restoreRedirects(saved_stdout, saved_stderr);
            break;
        }

        case CMD_EXTERNAL: {
            char *path = find_in_path(node->cmd.argv[0]);
            if (path) {
                pid_t pid = fork();

                if (pid < 0) {
                    perror("fork failed");
                    freeASTNode(node);
                    free(line);
                    free(input);
                    exit(EXIT_FAILURE);
                } else if (pid == 0) {
                    int saved_stdout, saved_stderr;
                    applyRedirects(node, &saved_stdout, &saved_stderr);

                    execv(path, (char *const *)node->cmd.argv);
                    exit(1);
                } else {
                    waitpid(pid, NULL, 0);
                }
            } else {
                printf("%s: command not found\n", node->cmd.argv[0]);
            }
            break;
        }
        }

        freeASTNode(node);
        free(line);
        free(input);
    }

    return 0;
}
