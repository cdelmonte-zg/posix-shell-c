#ifndef bash_scanner_h
#define bash_scanner_h

#include "common.h"

typedef enum {
    TOK_REDIRECT_OUT,
    TOK_REDIRECT_OUT_APPEND,
    TOK_REDIRECT_ERR,
    TOK_REDIRECT_ERR_APPEND,
    TOK_WORD,
    TOK_PIPE,
    TOK_EOL,
    TOK_EOF,
} TokenType;

typedef struct {
    TokenType type;
    const char *start;
    int length;
} Token;

typedef struct Scanner {
    const char *current;
} Scanner;

void initScanner(Scanner *scanner, const char *input);
Token nextToken(Scanner *scanner);
Token peekToken(Scanner *scanner);

bool isRedirect(TokenType type);

#endif
