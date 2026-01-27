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

void initScanner(Scanner *scanner, const char *input) {
    scanner->current = input;
}

Token nextToken(Scanner *scanner) {
    Token token;
    token.type = TOK_EOL;
    token.length = 0;
    token.start = NULL;

    char buffer[1024];
    int buf_len = 0;

    while (*scanner->current == ' ') {
        scanner->current++;
    }

    if (*scanner->current == '\n') {
        return token;
    }

    if (*scanner->current == '>' ||
        ((*scanner->current == '1' || *scanner->current == '2') &&
         scanner->current[1] == '>')) {

        int fd = 1;
        if ((*scanner->current == '1' || *scanner->current == '2')) {
            fd = (*scanner->current == '2') ? 2 : 1;
            scanner->current++;
        }

        scanner->current++;

        bool append = ((*scanner->current == '>'));

        if (append) {
            scanner->current++;
        }

        if (fd == 1) {
            token.type = append ? TOK_REDIRECT_OUT_APPEND : TOK_REDIRECT_OUT;
        } else {
            token.type = append ? TOK_REDIRECT_ERR_APPEND : TOK_REDIRECT_ERR;
        }

        return token;
    }

    buf_len = 0;

    while (*scanner->current != ' ' && *scanner->current != '\0' &&
           *scanner->current != '\n' && *scanner->current != '>') {
        if (*scanner->current == '\\' && scanner->current[1] != '\0') {
            scanner->current++;
            buffer[buf_len++] = *scanner->current++;
        } else if (*scanner->current == '\'') {
            scanner->current++;

            scanner->current =
                read_until(scanner->current, '\'', false, buffer, &buf_len);

            if (scanner->current == NULL) {
                return token;
            }

            scanner->current++;
        } else if (*scanner->current == '\"') {
            scanner->current++;

            scanner->current =
                read_until(scanner->current, '\"', true, buffer, &buf_len);

            if (scanner->current == NULL) {
                return token;
            }

            scanner->current++;
        } else {
            buffer[buf_len++] = *scanner->current++;
        }
    }

    if (buf_len > 0) {
        buffer[buf_len] = '\0';
        token.type = TOK_WORD;
        token.length = buf_len;
        token.start = strdup(buffer);

        return token;
    }

    return token;
}

Token peekToken(Scanner *scanner) {
    const char *saved = scanner->current;
    Token token = nextToken(scanner);
    scanner->current = saved;

    return token;
}

bool scan(Line *line, const char *input) {
    int capacity = 8;
    line->tokens = malloc(capacity * sizeof(Token *));
    line->count = 0;

    Scanner scanner;
    initScanner(&scanner, input);

    for (;;) {
        Token tok = nextToken(&scanner);
        Token *token = malloc(sizeof(Token));
        *token = tok;

        line->tokens[line->count] = token;
        line->count++;

        if (token->type == TOK_EOL) {
            break;
        }
    }

    line->tokens[line->count] = NULL;
    return true;
}

void initLine(Line *line) {
    line->tokens = NULL;
    line->count = 0;
}

void freeLine(Line *line) {
    for (int i = 0; i < line->count; i++) {
        free((char *)line->tokens[i]->start);
        free(line->tokens[i]);
    }
    free(line->tokens);
    line->tokens = NULL;
    line->count = 0;
}