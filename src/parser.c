#include "parser.h"

static void parseRedirects(ASTNode *node, Scanner *scanner, TokenType type) {
    if (node->redirects == NULL) {
        node->redirects = malloc(4 * sizeof(Redirect *));
    }

    Redirect *redir = malloc(sizeof(Redirect));
    redir->append =
        (type == TOK_REDIRECT_OUT_APPEND || type == TOK_REDIRECT_ERR_APPEND);

    redir->fd = (type == TOK_REDIRECT_ERR || type == TOK_REDIRECT_ERR_APPEND)
                    ? REDIRECT_STDERR
                    : REDIRECT_STDOUT;

    Token tok = nextToken(scanner);
    redir->filename = tok.start;

    node->redirects[node->redirects_count++] = redir;
}

CommandType resolveCommandType(const char *start) {
    if (strcmp(start, BUILTIN_CD) == 0) {
        return CMD_BUILTIN_CD;
    }
    if (strcmp(start, BUILTIN_EXIT) == 0) {
        return CMD_BUILTIN_EXIT;
    }

    if (strcmp(start, BUILTIN_HISTORY) == 0) {
        return CMD_BUILTIN_HISTORY;
    }

    if (strcmp(start, BUILTIN_PWD) == 0) {
        return CMD_BUILTIN_PWD;
    }

    if (strcmp(start, BUILTIN_TYPE) == 0) {
        return CMD_BUILTIN_TYPE;
    }

    if (strcmp(start, BUILTIN_ECHO) == 0) {
        return CMD_BUILTIN_ECHO;
    }

    return CMD_EXTERNAL;
}

ASTNode *parseSimpleCommand(Scanner *scanner) {
    ASTNode *node = malloc(sizeof(ASTNode));
    initASTNode(node, NODE_COMMAND);
    node->cmd.argv = malloc(8 * sizeof(char *));

    bool commandFound = false;

    Token tok;
    while (true) {
        tok = peekToken(scanner);
        if (tok.type == TOK_EOL || tok.type == TOK_EOF ||
            tok.type == TOK_PIPE) {
            break;
        }
        tok = nextToken(scanner);

        if (isRedirect(tok.type)) {
            parseRedirects(node, scanner, tok.type);
        } else if (tok.type == TOK_WORD) {
            if (!commandFound) {
                commandFound = true;
                node->cmd.type = resolveCommandType(tok.start);

                if (node->cmd.type == CMD_EXTERNAL) {
                    node->cmd.argv[node->cmd.argc++] = tok.start;
                } else {
                    free((char *)tok.start);
                }
            } else {
                node->cmd.argv[node->cmd.argc++] = tok.start;
            }
        }
    }

    if (tok.type == TOK_EOF) {
        node->incomplete = true;
    }

    node->cmd.argv[node->cmd.argc] = NULL;
    return node;
}

ASTNode *parsePipe(Scanner *scanner) {
    ASTNode *left = parseSimpleCommand(scanner);

    Token tok = peekToken(scanner);

    if (tok.type == TOK_PIPE) {
        nextToken(scanner);

        ASTNode *pipeNode = malloc(sizeof(ASTNode));
        initASTNode(pipeNode, NODE_PIPE);
        pipeNode->binary.left = left;
        pipeNode->binary.right = parsePipe(scanner);
        return pipeNode;
    }

    return left;
}

ASTNode *parse(const char *input) {
    Scanner scanner;
    initScanner(&scanner, input);

    return parsePipe(&scanner);
}

void initASTNode(ASTNode *node, NodeType type) {
    node->type = type;

    if (type == NODE_COMMAND) {
        node->cmd.type = CMD_NONE;
        node->cmd.argc = 0;
        node->cmd.argv = NULL;
    } else {
        node->binary.left = NULL;
        node->binary.right = NULL;
    }

    node->redirects = NULL;
    node->redirects_count = 0;
    node->incomplete = false;
}

void freeASTNode(ASTNode *node) {
    if (node == NULL)
        return;

    if (node->type == NODE_COMMAND) {
        if (node->cmd.argv) {
            for (int i = 0; i < node->cmd.argc; i++) {
                free((char *)node->cmd.argv[i]);
            }
            free(node->cmd.argv);
        }
    } else {
        freeASTNode(node->binary.left);
        freeASTNode(node->binary.right);
    }

    if (node->redirects != NULL) {
        for (int i = 0; i < node->redirects_count; i++) {
            free((char *)node->redirects[i]->filename);
            free(node->redirects[i]);
        }
        free(node->redirects);
    }

    free(node);
}