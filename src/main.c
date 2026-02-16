#define _POSIX_C_SOURCE 200809L
#define EXIT_REQUESTED -1

#include "completion.h"
#include "parser.h"
#include <errno.h>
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
static int exit_code = 0;
static int latest_append_history;

typedef enum {
    READ_HISTORY,
    LOAD_HISTORY,
    SAVE_HISTORY,
    APPEND_HISTORY,
} HistoryOp;

void cleanup(void) {
    char *history_file = getenv("HISTFILE");
    if (history_file != NULL) {
        write_history(history_file);
    }
}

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

static void displayMatches(char **matches, int num_matches, int max_length) {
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

static int execCommand(ASTNode *node) {
    switch (node->cmd.type) {
    case CMD_NONE:
        break;

    case CMD_BUILTIN_CD: {
        const char *path =
            (node->cmd.argc != 1) ? getenv("HOME") : node->cmd.argv[0];

        if (path == NULL) {
            fprintf(stderr, "cd: HOME not set.\n");
            break;
        }

        if (path[0] == '~') {
            const char *home = getenv("HOME");

            if (home == NULL) {
                fprintf(stderr, "cd: HOME not set.\n");
                break;
            }

            char *expanded =
                malloc(strlen(home) + strlen(path));
            sprintf(expanded, "%s%s", home, path + 1);
            path = expanded;
        }

        if (chdir(path) == -1) {
            switch (errno) {
            case ENOENT:
                fprintf(stderr, "cd: %s: No such file or directory\n", path);
                break;
            }
        } else {
            char *pwd = getcwd(NULL, 0);
            if (pwd != NULL) {
                setenv("PWD", pwd, 1);
                free(pwd);
            }
        }
        break;
    }

    case CMD_BUILTIN_EXIT: {
        exit_code = (node->cmd.argc > 0) ? atoi(node->cmd.argv[0]) : 0;
        return EXIT_REQUESTED;
    }

    case CMD_BUILTIN_HISTORY: {
        int limit = 0;
        HistoryOp op = READ_HISTORY;
        const char *file = NULL;

        static const struct {
            const char *flag;
            HistoryOp op;
        } flag_map[] = {
            {"-r", LOAD_HISTORY},
            {"-w", SAVE_HISTORY},
            {"-a", APPEND_HISTORY},
        };

        if (node->cmd.argc > 0) {
            int i = 0;
            if (isdigit(**node->cmd.argv)) {
                limit = atoi(node->cmd.argv[0]);
                i = 1;
            }

            for (; i < node->cmd.argc; i++) {
                for (int f = 0; f < 3; f++) {
                    if (strcmp(node->cmd.argv[i], flag_map[f].flag) == 0) {
                        if (i + 1 >= node->cmd.argc) {
                            fprintf(stderr, "history: %s: missing filename\n",
                                    flag_map[f].flag);
                            goto done_parsing;
                        }
                        file = node->cmd.argv[++i];
                        op = flag_map[f].op;
                        goto done_parsing;
                    }
                }
            }
        }
    done_parsing:

        switch (op) {
        case LOAD_HISTORY:
            read_history(file);
            break;
        case SAVE_HISTORY:
            write_history(file);
            break;
        case APPEND_HISTORY: {
            int new_entries = history_length - latest_append_history;
            if (new_entries > 0)
                append_history(new_entries, file);
            latest_append_history = history_length;
            break;
        }
        default: {
            HISTORY_STATE *hist_state = history_get_history_state();
            HIST_ENTRY **hist_entries = history_list();

            if (limit == 0 || limit > hist_state->length)
                limit = hist_state->length;

            int start = hist_state->length - limit;
            for (int i = start; i < hist_state->length; i++)
                printf("%5d %s\n", i + 1, hist_entries[i]->line);

            free(hist_state);
        }
        }
        break;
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

    case CMD_BUILTIN_PWD: {
        int saved_stdout, saved_stderr;
        applyRedirects(node, &saved_stdout, &saved_stderr);

        char *path = getcwd(NULL, 0);
        if (path == NULL) {
            fprintf(stderr, "Error executing pwd.");
        } else {
            printf("%s\n", path);
            free(path);
        }

        restoreRedirects(saved_stdout, saved_stderr);
        break;
    }

    case CMD_BUILTIN_TYPE: {
        int saved_stdout, saved_stderr;
        applyRedirects(node, &saved_stdout, &saved_stderr);

        for (int i = 0; i < node->cmd.argc; i++) {
            if (strcmp(node->cmd.argv[i], BUILTIN_ECHO) == 0 ||
                strcmp(node->cmd.argv[i], BUILTIN_TYPE) == 0 ||
                strcmp(node->cmd.argv[i], BUILTIN_HISTORY) == 0 ||
                strcmp(node->cmd.argv[i], BUILTIN_PWD) == 0 ||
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
                return 1;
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
    return 0;
}

static int execPipe(ASTNode *node) {
    if (node->type == NODE_PIPE) {

        int pipefd[2];
        pipe(pipefd);

        pid_t left_pid = fork();

        if (left_pid == 0) {
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);
            int r = execPipe(node->binary.left);
            exit(r == EXIT_REQUESTED ? exit_code : r);
        }
        pid_t right_pid = fork();
        if (right_pid == 0) {
            close(pipefd[1]);
            dup2(pipefd[0], STDIN_FILENO);
            close(pipefd[0]);
            int r = execPipe(node->binary.right);
            exit(r == EXIT_REQUESTED ? exit_code : r);
        }

        close(pipefd[0]);
        close(pipefd[1]);

        int status;
        waitpid(left_pid, NULL, 0);
        waitpid(right_pid, &status, 0);

        return WEXITSTATUS(status);

    } else {
        return execCommand(node);
    }
}

static int interpret(char *input) {
    ASTNode *node = parse(input);

    int result = execPipe(node);
    freeASTNode(node);
    return result;
}

int main(int argc, char *argv[]) {
    rl_attempted_completion_function = shellCompletion;
    rl_completion_display_matches_hook = displayMatches;
    atexit(cleanup);

    char *history_file = getenv("HISTFILE");
    if (history_file != NULL) {
        read_history(history_file);
    }
    latest_append_history = history_length;

    while (1) {
        char *input = readline("$ ");
        if (input == NULL)
            break;

        if (*input) {
            add_history(input);
        }

        size_t len = strlen(input);
        char *tmp = realloc(input, len + 2);

        if (tmp == NULL) {
            free(input);
            perror("Failed to realloc input");
            continue;
        }
        input = tmp;
        input[len] = '\n';
        input[len + 1] = '\0';

        int result = interpret(input);
        free(input);

        if (result == EXIT_REQUESTED)
            exit(exit_code);
    }

    return 0;
}
