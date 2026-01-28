#ifndef bash_completion_h
#define bash_completion_h

#include "common.h"

typedef enum {
    COMPLETE_COMMAND,
    COMPLETE_ARGUMENT,
    COMPLETE_FILENAME,
    COMPLETE_NONE,
} CompletionContext;

typedef struct {
    CompletionContext context;
    const char *prefix;
    int prefix_len;
} CompletionInfo;

typedef struct {
    const char **matches;
    int count;
} CompletionResult;

CompletionInfo getCompletionInfo(const char *input);
CompletionResult completeCommand(const char *prefix, int prefix_len);
void freeCompletionResult(CompletionResult *result);

#endif