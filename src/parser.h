#ifndef bash_parser_h
#define bash_parser_h

#include "common.h"
#include "scanner.h"

// ============ REDIRECT ============

typedef enum {
    REDIRECT_STDOUT,
    REDIRECT_STDERR,
} RedirectFd;

typedef struct {
    RedirectFd fd;
    const char *filename;
    bool append;
} Redirect;

// ============ BUILTIN NAMES ============

#define BUILTIN_CD "cd"
#define BUILTIN_ECHO "echo"
#define BUILTIN_EXIT "exit"
#define BUILTIN_HISTORY "history"
#define BUILTIN_PWD "pwd"
#define BUILTIN_TYPE "type"

// ============ SIMPLE COMMAND ============

typedef enum {
    NODE_COMMAND,
    NODE_PIPE,
    NODE_AND,
    NODE_OR,
} NodeType;

typedef enum {
    CMD_BUILTIN_CD,
    CMD_BUILTIN_ECHO,
    CMD_BUILTIN_EXIT,
    CMD_BUILTIN_HISTORY,
    CMD_BUILTIN_PWD,
    CMD_BUILTIN_TYPE,
    CMD_EXTERNAL,
    CMD_NONE,
} CommandType;

typedef struct {
    CommandType type;
    const char **argv;
    int argc;
} SimpleCommand;

// ============ AST NODE TYPES ============

typedef struct ASTNode { // forward declaration
    NodeType type;

    union {
        SimpleCommand cmd;
        struct {
            struct ASTNode *left;
            struct ASTNode *right;
        } binary;
    };

    Redirect **redirects;
    int redirects_count;
    bool incomplete;
} ASTNode;

typedef struct {
    Scanner *scanner;
    Token current;
} Parser;

ASTNode *parse(const char *input);
void initASTNode(ASTNode *node, NodeType type);
void freeASTNode(ASTNode *node);

#endif
