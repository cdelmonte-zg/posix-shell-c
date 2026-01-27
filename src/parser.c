#include "parser.h"

static void parseArgumentsAndRedirects(Command *cmd, Scanner *scanner,
                                       Token *first) {
    cmd->argv = malloc(8 * sizeof(char *));
    cmd->redirects = malloc(4 * sizeof(Redirect *));

    if (first != NULL) {
        cmd->argv[cmd->argc++] = first->start;
    }

    Token tok = nextToken(scanner);
    while (tok.type != TOK_EOL) {
        if (tok.type == TOK_WORD) {
            cmd->argv[cmd->argc++] = tok.start;
        } else if (tok.type == TOK_REDIRECT_OUT ||
                   tok.type == TOK_REDIRECT_OUT_APPEND ||
                   tok.type == TOK_REDIRECT_ERR ||
                   tok.type == TOK_REDIRECT_ERR_APPEND) {

            Redirect *redir = malloc(sizeof(Redirect));

            redir->append = (tok.type == TOK_REDIRECT_OUT_APPEND ||
                             tok.type == TOK_REDIRECT_ERR_APPEND);

            redir->type = (tok.type == TOK_REDIRECT_ERR ||
                           tok.type == TOK_REDIRECT_ERR_APPEND)
                              ? REDIRECT_ERR
                              : REDIRECT_STD;

            tok = nextToken(scanner);

            redir->filename = tok.start;

            cmd->redirects[cmd->redirects_count++] = redir;
        }

        tok = nextToken(scanner);
    }
    cmd->argv[cmd->argc] = NULL;
}

Command *parse(const char *input) {
    Scanner scanner;
    initScanner(&scanner, input);

    Command *cmd = malloc(sizeof(Command));
    initCommand(cmd);

    Token tok = nextToken(&scanner);

    if (tok.type != TOK_WORD) {
        return cmd;
    }

    if (strcmp(tok.start, "exit") == 0) {
        cmd->type = CMD_EXIT;
        parseArgumentsAndRedirects(cmd, &scanner, NULL);
        return cmd;
    }

    if (strcmp(tok.start, "type") == 0) {
        cmd->type = CMD_TYPE;
        parseArgumentsAndRedirects(cmd, &scanner, NULL);
        return cmd;
    }

    if (strcmp(tok.start, "echo") == 0) {
        cmd->type = CMD_ECHO;
        parseArgumentsAndRedirects(cmd, &scanner, NULL);
        return cmd;
    }

    cmd->type = CMD_EXTERNAL;
    parseArgumentsAndRedirects(cmd, &scanner, &tok);
    return cmd;
}

void initCommand(Command *cmd) {
    cmd->type = CMD_NONE;
    cmd->redirects = NULL;
    cmd->argv = NULL;
    cmd->redirects_count = 0;
    cmd->argc = 0;
}

void freeCommand(Command *cmd) {
    if (cmd == NULL)
        return;

    if (cmd->argv) {
        for (int i = 0; i < cmd->argc; i++) {
            free((char *)cmd->argv[i]);
        }
        free(cmd->argv);
    }

    if (cmd->redirects != NULL) {
        for (int i = 0; i < cmd->redirects_count; i++) {
            free((char *)cmd->redirects[i]->filename);
            free(cmd->redirects[i]);
        }
        free(cmd->redirects);
    }

    free(cmd);
}