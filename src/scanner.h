#ifndef bash_scanner_h
#define bash_scanner_h

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char **argv;
    int argc;

} Command;

bool scan(Command *cmd, const char *input);

void initCommand(Command *cmd);

void freeCommand(Command *cmd);

#endif
