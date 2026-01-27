#ifndef bash_parser_h
#define bash_parser_h

#include "common.h"
#include "scanner.h"

typedef enum {
    REDIRECT_STD,
    REDIRECT_ERR,

} OutputType;

typedef enum {
    CMD_ECHO,
    CMD_EXIT,
    CMD_TYPE,
    CMD_EXTERNAL,
    CMD_NONE,
} CommandType;

typedef struct {
    OutputType type;
    const char *filename;
    bool append;
} Redirect;

typedef struct {
    CommandType type;
    const char **argv;
    int argc;
    Redirect **redirects;
    int redirects_count;
} Command;

typedef struct {
    Scanner *scanner;
    Token current;
} Parser;

Command *parse(const char *input);
void initCommand(Command *cmd);
void freeCommand(Command *cmd);

#endif