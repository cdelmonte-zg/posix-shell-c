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

void test_simple_pipe() {
    printf("test_simple_pipe... ");

    ASTNode *node = parse("ls | grep foo\n");

    assert(node->type == NODE_PIPE);
    assert(node->binary.left->type == NODE_COMMAND);
    assert(node->binary.left->cmd.type == CMD_EXTERNAL);
    assert(strcmp(node->binary.left->cmd.argv[0], "ls") == 0);
    assert(node->binary.right->type == NODE_COMMAND);
    assert(node->binary.right->cmd.type == CMD_EXTERNAL);
    assert(strcmp(node->binary.right->cmd.argv[0], "grep") == 0);
    assert(strcmp(node->binary.right->cmd.argv[1], "foo") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_triple_pipe() {
    printf("test_triple_pipe... ");

    ASTNode *node = parse("cat file | grep pattern | wc -l\n");

    // Structure: PIPE(cat, PIPE(grep, wc))
    assert(node->type == NODE_PIPE);
    assert(node->binary.left->type == NODE_COMMAND);
    assert(strcmp(node->binary.left->cmd.argv[0], "cat") == 0);

    assert(node->binary.right->type == NODE_PIPE);
    assert(node->binary.right->binary.left->type == NODE_COMMAND);
    assert(strcmp(node->binary.right->binary.left->cmd.argv[0], "grep") == 0);

    assert(node->binary.right->binary.right->type == NODE_COMMAND);
    assert(strcmp(node->binary.right->binary.right->cmd.argv[0], "wc") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_pipe_with_builtin() {
    printf("test_pipe_with_builtin... ");

    ASTNode *node = parse("echo hello | cat\n");

    assert(node->type == NODE_PIPE);
    assert(node->binary.left->type == NODE_COMMAND);
    assert(node->binary.left->cmd.type == CMD_BUILTIN_ECHO);
    assert(node->binary.right->type == NODE_COMMAND);
    assert(node->binary.right->cmd.type == CMD_EXTERNAL);

    freeASTNode(node);
    printf("OK\n");
}

void test_no_pipe_single_command() {
    printf("test_no_pipe_single_command... ");

    ASTNode *node = parse("ls -la\n");

    // Should be a simple command, not a pipe node
    assert(node->type == NODE_COMMAND);
    assert(node->cmd.type == CMD_EXTERNAL);
    assert(strcmp(node->cmd.argv[0], "ls") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_pipe_with_redirect() {
    printf("test_pipe_with_redirect... ");

    ASTNode *node = parse("cat file | grep foo > out.txt\n");

    assert(node->type == NODE_PIPE);
    assert(node->binary.left->type == NODE_COMMAND);
    assert(strcmp(node->binary.left->cmd.argv[0], "cat") == 0);

    // Right side has redirect
    assert(node->binary.right->type == NODE_COMMAND);
    assert(strcmp(node->binary.right->cmd.argv[0], "grep") == 0);
    assert(node->binary.right->redirects_count == 1);
    assert(strcmp(node->binary.right->redirects[0]->filename, "out.txt") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_pipe_four_commands() {
    printf("test_pipe_four_commands... ");

    ASTNode *node = parse("cat | grep | sed | awk\n");

    // Structure: PIPE(cat, PIPE(grep, PIPE(sed, awk)))
    assert(node->type == NODE_PIPE);
    assert(strcmp(node->binary.left->cmd.argv[0], "cat") == 0);

    assert(node->binary.right->type == NODE_PIPE);
    assert(strcmp(node->binary.right->binary.left->cmd.argv[0], "grep") == 0);

    assert(node->binary.right->binary.right->type == NODE_PIPE);
    assert(strcmp(node->binary.right->binary.right->binary.left->cmd.argv[0], "sed") == 0);

    assert(node->binary.right->binary.right->binary.right->type == NODE_COMMAND);
    assert(strcmp(node->binary.right->binary.right->binary.right->cmd.argv[0], "awk") == 0);

    freeASTNode(node);
    printf("OK\n");
}

void test_pipe_with_quotes() {
    printf("test_pipe_with_quotes... ");

    ASTNode *node = parse("echo \"hello world\" | cat\n");

    assert(node->type == NODE_PIPE);
    assert(node->binary.left->cmd.type == CMD_BUILTIN_ECHO);
    assert(strcmp(node->binary.left->cmd.argv[0], "hello world") == 0);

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

    // Pipeline tests
    test_simple_pipe();
    test_triple_pipe();
    test_pipe_with_builtin();
    test_no_pipe_single_command();
    test_pipe_with_redirect();
    test_pipe_four_commands();
    test_pipe_with_quotes();

    printf("\nAll tests passed!\n\n");
    return 0;
}
