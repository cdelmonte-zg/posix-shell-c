#include "../src/scanner.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// gcc -o tests/test_scanner tests/test_scanner.c src/scanner.c &&
// ./tests/test_scanner

// ============ HELPERS =============

void assert_argc(Command *cmd, int expected) {
    if (cmd->argc != expected) {
        printf("FAIL: argc expected: %d, found %d\n", expected, cmd->argc);
        assert(0);
    }
}

void assert_argv(Command *cmd, int index, const char *expected) {
    if (strcmp(cmd->argv[index], expected) != 0) {
        printf("FAIL: argv[%d] expected '%s', got '%s'\n", index, expected,
               cmd->argv[index]);
        assert(0);
    }
}

// ============ TESTS =============

void test_simple_command() {
    printf("test_simple_command... ");
    Command cmd;
    initCommand(&cmd);

    assert(scan(&cmd, "echo hello"));
    assert_argc(&cmd, 2);
    assert_argv(&cmd, 0, "echo");
    assert_argv(&cmd, 1, "hello");

    freeCommand(&cmd);
    printf("OK\n");
}

void test_consecutive_spaces() {
    printf("test_consecutive_spaces... ");
    Command cmd;
    initCommand(&cmd);

    assert(scan(&cmd, "echo hello      world"));
    assert_argc(&cmd, 3);
    assert_argv(&cmd, 0, "echo");
    assert_argv(&cmd, 1, "hello");
    assert_argv(&cmd, 2, "world");

    freeCommand(&cmd);
    printf("OK\n");
}

void test_simple_quotes() {
    printf("test_simple_quotes... ");
    Command cmd;
    initCommand(&cmd);

    assert(scan(&cmd, "echo 'hello world'"));
    assert_argc(&cmd, 2);
    assert_argv(&cmd, 0, "echo");
    assert_argv(&cmd, 1, "hello world");

    freeCommand(&cmd);
    printf("OK\n");
}

void test_empty_quotes() {
    printf("test_empty_quotes... ");
    Command cmd;
    initCommand(&cmd);

    assert(scan(&cmd, "echo hello''world"));
    assert_argc(&cmd, 2);
    assert_argv(&cmd, 0, "echo");
    assert_argv(&cmd, 1, "helloworld");

    freeCommand(&cmd);
    printf("OK\n");
}

void test_backslashes() {
    printf("test_backslashes");
    Command cmd;
    initCommand(&cmd);

    assert(scan(&cmd, "echo three\\ \\ \\ spaces"));
    // assert_argc(&cmd, 2);
    assert_argv(&cmd, 0, "echo");
    assert_argv(&cmd, 1, "three   spaces");
    printf("Ok\n");
}

void test_single_quotes_in_double() {
    printf("test_single_quotes_in_double... ");
    Command cmd;
    initCommand(&cmd);

    assert(scan(&cmd, "\"exe with \'single quotes\'\""));
    assert_argc(&cmd, 1);
    assert_argv(&cmd, 0, "exe with 'single quotes'");

    freeCommand(&cmd);
    printf("OK\n");
}

void test_double_quotes_with_escaped_single() {
      printf("test_double_quotes_with_escaped_single... ");
      Command cmd;
      initCommand(&cmd);

      assert(scan(&cmd, "\"exe with \\'single quotes\\'\" /tmp/dog/f3"));
      assert_argc(&cmd, 2);
      assert_argv(&cmd, 0, "exe with 'single quotes'");
      assert_argv(&cmd, 1, "/tmp/dog/f3");

      freeCommand(&cmd);
      printf("OK\n");
  }

// ============ MAIN =============

int main() {
    printf("\nScanner Tests\n\n");

    test_simple_command();
    test_consecutive_spaces();
    test_simple_quotes();
    test_empty_quotes();

    test_backslashes();
    test_single_quotes_in_double();
    test_double_quotes_with_escaped_single();

    printf("\nAll tests passed!\n\n");
    return 0;
}