#include "../src/parser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// gcc -o tests/test_parser tests/test_parser.c src/parser.c src/scanner.c

void test_echo_simple() {
    printf("test_echo_simple... ");

    ASTNode *node = parse("echo hello world\n");

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->cmd.argc == 2);
    assert(strcmp(node->cmd.argv[0], "hello") == 0);
    assert(strcmp(node->cmd.argv[1], "world") == 0);
    assert(node->cmd.argv[2] == NULL);
    assert(node->redirects_count == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_exit_no_arg() {
    printf("test_exit_no_arg... ");

    ASTNode *node = parse("exit\n");

    assert(node->cmd.type == CMD_BUILTIN_EXIT);
    assert(node->cmd.argc == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_exit_with_code() {
    printf("test_exit_with_code... ");

    ASTNode *node = parse("exit 42\n");

    assert(node->cmd.type == CMD_BUILTIN_EXIT);
    assert(node->cmd.argc == 1);
    assert(strcmp(node->cmd.argv[0], "42") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_type() {
    printf("test_type... ");

    ASTNode *node = parse("type echo exit\n");

    assert(node->cmd.type == CMD_BUILTIN_TYPE);
    assert(node->cmd.argc == 2);
    assert(strcmp(node->cmd.argv[0], "echo") == 0);
    assert(strcmp(node->cmd.argv[1], "exit") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_external() {
    printf("test_external... ");

    ASTNode *node = parse("ls -la /tmp\n");

    assert(node->cmd.type == CMD_EXTERNAL);
    assert(node->cmd.argc == 3);
    assert(strcmp(node->cmd.argv[0], "ls") == 0);
    assert(strcmp(node->cmd.argv[1], "-la") == 0);
    assert(strcmp(node->cmd.argv[2], "/tmp") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_redirect_stdout() {
    printf("test_redirect_stdout... ");

    ASTNode *node = parse("echo hello > out.txt\n");

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->cmd.argc == 1);
    assert(strcmp(node->cmd.argv[0], "hello") == 0);
    assert(node->redirects_count == 1);
    assert(node->redirects[0]->fd == REDIRECT_STDOUT);
    assert(node->redirects[0]->append == false);
    assert(strcmp(node->redirects[0]->filename, "out.txt") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_redirect_append() {
    printf("test_redirect_append... ");

    ASTNode *node = parse("echo hello >> out.txt\n");

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->redirects_count == 1);
    assert(node->redirects[0]->fd == REDIRECT_STDOUT);
    assert(node->redirects[0]->append == true);

    freeASTNode(node);
    printf("OK\n");
}

void test_redirect_stderr() {
    printf("test_redirect_stderr... ");

    ASTNode *node = parse("echo hello 2> err.txt\n");

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->redirects_count == 1);
    assert(node->redirects[0]->fd == REDIRECT_STDERR);
    assert(node->redirects[0]->append == false);

    freeASTNode(node);
    printf("OK\n");
}

void test_redirect_before_command() {
    printf("test_redirect_before_command... ");

    ASTNode *node = parse("> out.txt echo hello\n");

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->cmd.argc == 1);
    assert(strcmp(node->cmd.argv[0], "hello") == 0);
    assert(node->redirects_count == 1);
    assert(node->redirects[0]->fd == REDIRECT_STDOUT);
    assert(strcmp(node->redirects[0]->filename, "out.txt") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_redirect_only() {
    printf("test_redirect_only... ");

    ASTNode *node = parse("> out.txt\n");

    assert(node->cmd.type == CMD_NONE);
    assert(node->cmd.argc == 0);
    assert(node->redirects_count == 1);
    assert(node->redirects[0]->fd == REDIRECT_STDOUT);
    assert(strcmp(node->redirects[0]->filename, "out.txt") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_incomplete_input() {
    printf("test_incomplete_input... ");

    ASTNode *node = parse("echo hel");  // no \n

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->cmd.argc == 1);
    assert(strcmp(node->cmd.argv[0], "hel") == 0);
    assert(node->incomplete == true);

    freeASTNode(node);
    printf("OK\n");
}

void test_complete_input() {
    printf("test_complete_input... ");

    ASTNode *node = parse("echo hello\n");  // with \n

    assert(node->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->incomplete == false);

    freeASTNode(node);
    printf("OK\n");
}

void test_empty_line() {
    printf("test_empty_line... ");

    ASTNode *node = parse("\n");

    assert(node->cmd.type == CMD_NONE);
    assert(node->cmd.argc == 0);

    freeASTNode(node);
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
    test_redirect_before_command();
    test_redirect_only();
    test_incomplete_input();
    test_complete_input();
    test_empty_line();

    printf("\nAll tests passed!\n\n");
    return 0;
}
