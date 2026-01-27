#include "../src/parser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// gcc -o tests/test_parser tests/test_parser.c src/parser.c src/scanner.c

void test_echo_simple() {
    printf("test_echo_simple... ");

    Command *cmd = parse("echo hello world\n");

    assert(cmd->type == CMD_ECHO);
    assert(cmd->argc == 2);
    assert(strcmp(cmd->argv[0], "hello") == 0);
    assert(strcmp(cmd->argv[1], "world") == 0);
    assert(cmd->argv[2] == NULL);
    assert(cmd->redirects_count == 0);

    freeCommand(cmd);
    printf("OK\n");
}

void test_exit_no_arg() {
    printf("test_exit_no_arg... ");

    Command *cmd = parse("exit\n");

    assert(cmd->type == CMD_EXIT);
    assert(cmd->argc == 0);

    freeCommand(cmd);
    printf("OK\n");
}

void test_exit_with_code() {
    printf("test_exit_with_code... ");

    Command *cmd = parse("exit 42\n");

    assert(cmd->type == CMD_EXIT);
    assert(cmd->argc == 1);
    assert(strcmp(cmd->argv[0], "42") == 0);

    freeCommand(cmd);
    printf("OK\n");
}

void test_type() {
    printf("test_type... ");

    Command *cmd = parse("type echo exit\n");

    assert(cmd->type == CMD_TYPE);
    assert(cmd->argc == 2);
    assert(strcmp(cmd->argv[0], "echo") == 0);
    assert(strcmp(cmd->argv[1], "exit") == 0);

    freeCommand(cmd);
    printf("OK\n");
}

void test_external() {
    printf("test_external... ");

    Command *cmd = parse("ls -la /tmp\n");

    assert(cmd->type == CMD_EXTERNAL);
    assert(cmd->argc == 3);
    assert(strcmp(cmd->argv[0], "ls") == 0);
    assert(strcmp(cmd->argv[1], "-la") == 0);
    assert(strcmp(cmd->argv[2], "/tmp") == 0);

    freeCommand(cmd);
    printf("OK\n");
}

void test_redirect_stdout() {
    printf("test_redirect_stdout... ");

    Command *cmd = parse("echo hello > out.txt\n");

    assert(cmd->type == CMD_ECHO);
    assert(cmd->argc == 1);
    assert(strcmp(cmd->argv[0], "hello") == 0);
    assert(cmd->redirects_count == 1);
    assert(cmd->redirects[0]->type == REDIRECT_STD);
    assert(cmd->redirects[0]->append == false);
    assert(strcmp(cmd->redirects[0]->filename, "out.txt") == 0);

    freeCommand(cmd);
    printf("OK\n");
}

void test_redirect_append() {
    printf("test_redirect_append... ");

    Command *cmd = parse("echo hello >> out.txt\n");

    assert(cmd->type == CMD_ECHO);
    assert(cmd->redirects_count == 1);
    assert(cmd->redirects[0]->type == REDIRECT_STD);
    assert(cmd->redirects[0]->append == true);

    freeCommand(cmd);
    printf("OK\n");
}

void test_redirect_stderr() {
    printf("test_redirect_stderr... ");

    Command *cmd = parse("echo hello 2> err.txt\n");

    assert(cmd->type == CMD_ECHO);
    assert(cmd->redirects_count == 1);
    assert(cmd->redirects[0]->type == REDIRECT_ERR);
    assert(cmd->redirects[0]->append == false);

    freeCommand(cmd);
    printf("OK\n");
}

void test_empty_line() {
    printf("test_empty_line... ");

    Command *cmd = parse("\n");

    assert(cmd->type == CMD_NONE);
    assert(cmd->argc == 0);

    freeCommand(cmd);
    printf("OK\n");
}

int main() {
    printf("\nParser Tests\n\n");

    test_echo_simple();
    test_exit_no_arg();
    test_exit_with_code();
    test_type();
    test_external();
    test_redirect_stdout();
    test_redirect_append();
    test_redirect_stderr();
    test_empty_line();

    printf("\nAll tests passed!\n\n");
    return 0;
}
