#include "completion.h"
#include "parser.h"
#include "scanner.h"

static const char *builtins[] = {
    BUILTIN_ECHO,
    BUILTIN_EXIT,
    BUILTIN_TYPE,
    NULL,
};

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
    CompletionResult result;
    result.count = 0;
    result.matches = malloc(16 * sizeof(char *));

    for (int i = 0; builtins[i] != NULL; i++) {
        if (strncmp(builtins[i], prefix, prefix_len) == 0) {
            result.matches[result.count++] = builtins[i];
        }
    }

    return result;
}

void freeCompletionResult(CompletionResult *result) {
    free(result->matches);
    result = NULL;
}
