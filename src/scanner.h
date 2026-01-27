#ifndef bash_scanner_h
#define bash_scanner_h

#include "common.h"

typedef enum {
    TOK_REDIRECT_OUT,
    TOK_REDIRECT_OUT_APPEND,
    TOK_REDIRECT_ERR,
    TOK_REDIRECT_ERR_APPEND,
    TOK_WORD,
    TOK_EOL,
} TokenType;

typedef struct {
    TokenType type;
    const char *start;
    int length;
} Token;

typedef struct {
    Token **tokens;
    int count;
} Line;

typedef struct Scanner {
    const char *current;
} Scanner;

void initScanner(Scanner *scanner, const char *input);
Token nextToken(Scanner *scanner);
Token peekToken(Scanner *scanner);

bool scan(Line *line, const char *input);
void initLine(Line *line);
void freeLine(Line *line);

#endif
