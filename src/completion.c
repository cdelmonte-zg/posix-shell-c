#include "completion.h"
#include "parser.h"
#include "scanner.h"
#include <dirent.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>

static const char *builtins[] = {
    BUILTIN_CD,
    BUILTIN_ECHO,
    BUILTIN_EXIT,
    BUILTIN_HISTORY,
    BUILTIN_PWD,
    BUILTIN_TYPE,
    NULL,
};

static const char **cachedCommands = NULL;
static int cachedCount = 0;
static int cachedCapacity = 0;

void buildCachedCommands() {

    if (cachedCommands != NULL) {
        return;
    }

    cachedCapacity = 4096;
    cachedCommands = malloc(cachedCapacity * sizeof(char *));

    for (int i = 0; builtins[i] != NULL; i++) {
        cachedCommands[cachedCount++] = builtins[i];
    }

    char *env_vars_path = getenv("PATH");
    if (env_vars_path == NULL) {
        return;
    }

    char *path_copy = strdup(env_vars_path);
    char *dir = strtok(path_copy, ":");

    while (dir != NULL) {
        DIR *d = opendir(dir);

        if (d != NULL) {
            struct dirent *entry;

            while ((entry = readdir(d)) != NULL) {
                if (entry->d_name[0] == '.') {
                    continue;
                }

                static char fullpath[1024];
                snprintf(fullpath, sizeof(fullpath), "%s/%s", dir,
                         entry->d_name);

                if ((access(fullpath, X_OK)) == 0) {
                    bool dup = false;
                    for (int i = 0; i < cachedCount; i++) {
                        if (strcmp(entry->d_name, cachedCommands[i]) == 0) {
                            dup = true;
                            break;
                        }
                    }

                    if (!dup) {
                        if (cachedCount >= cachedCapacity) {
                            cachedCapacity *= 2;
                            cachedCommands = realloc(cachedCommands, cachedCapacity * sizeof(char *));
                        }
                        cachedCommands[cachedCount++] = strdup(entry->d_name);
                    }
                }
            }
            closedir(d);
        }
        
        dir = strtok(NULL, ":");
    }

    free(path_copy);
}

CompletionInfo getCompletionInfo(const char *input) {
    CompletionInfo completionInfo;
    completionInfo.context = COMPLETE_COMMAND;
    completionInfo.prefix = input;
    completionInfo.prefix_len = 0;

    Scanner scanner;
    initScanner(&scanner, input);

    Token lastToken = {0};
    TokenType prevType = TOK_EOF;

    int wordCount = 0;
    bool endsWithSpace = (strlen(input) > 0 && input[strlen(input) - 1] == ' ');

    Token tok = nextToken(&scanner);

    while (tok.type != TOK_EOF && tok.type != TOK_EOL) {
        if (tok.type == TOK_WORD) {
            lastToken = tok;
            wordCount++;
        }
        prevType = tok.type;
        tok = nextToken(&scanner);
    }

    if (isRedirect(prevType)) {
        completionInfo.context = COMPLETE_FILENAME;
        completionInfo.prefix = "";
        completionInfo.prefix_len = 0;
    } else if (wordCount == 0) {
        completionInfo.context = COMPLETE_COMMAND;
        completionInfo.prefix = lastToken.start ? lastToken.start : "";
        completionInfo.prefix_len = lastToken.length;
    } else if (wordCount == 1 && !endsWithSpace) {
        completionInfo.context = COMPLETE_COMMAND;
        completionInfo.prefix = lastToken.start ? lastToken.start : "";
        completionInfo.prefix_len = lastToken.length;
    } else {
        completionInfo.context = COMPLETE_ARGUMENT;
        completionInfo.prefix = lastToken.start ? lastToken.start : "";
        completionInfo.prefix_len = lastToken.length;
    }

    return completionInfo;
}

CompletionResult completeCommand(const char *prefix, int prefix_len) {
    buildCachedCommands();

    CompletionResult result;
    result.count = 0;
    result.matches = malloc(cachedCount * sizeof(char *));

    for (int i = 0; i < cachedCount; i++) {
        if (strncmp(cachedCommands[i], prefix, prefix_len) == 0) {
            result.matches[result.count++] = cachedCommands[i];
        }
    }

    return result;
}

void freeCompletionResult(CompletionResult *result) {
    free(result->matches);
    result = NULL;
}
