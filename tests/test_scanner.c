#include "../src/scanner.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// gcc -o tests/test_scanner tests/test_scanner.c src/scanner.c &&
// ./tests/test_scanner

// ============ HELPERS =============

void assert_argc(Line *line, int expected) {
    // Count excludes the final TOK_EOL
    int actual = line->count;
    if (line->count > 0 && line->tokens[line->count - 1]->type == TOK_EOL) {
        actual--;
    }
    if (actual != expected) {
        printf("FAIL: argc expected: %d, found %d\n", expected, actual);
        assert(0);
    }
}

void assert_argv(Line *line, int index, const char *expected) {
    fflush(stdout);
    if (index >= line->count) {
        printf("FAIL: argv[%d] out of bounds (count=%d)\n", index, line->count);
        fflush(stdout);
        assert(0);
    }
    if (line->tokens[index]->type != TOK_WORD) {
        printf("FAIL: argv[%d] not a word token (type=%d)\n", index, line->tokens[index]->type);
        fflush(stdout);
        assert(0);
    }
    if (strcmp(line->tokens[index]->start, expected) != 0) {
        printf("FAIL: argv[%d] expected '%s', got '%s'\n", index, expected,
               line->tokens[index]->start);
        fflush(stdout);
        assert(0);
    }
}

// ============ TESTS =============

void test_simple_command() {
    printf("test_simple_command... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "echo hello\n"));
    assert_argc(&line, 2);
    assert_argv(&line, 0, "echo");
    assert_argv(&line, 1, "hello");

    freeLine(&line);
    printf("OK\n");
}

void test_consecutive_spaces() {
    printf("test_consecutive_spaces... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "echo hello      world\n"));
    assert_argc(&line, 3);
    assert_argv(&line, 0, "echo");
    assert_argv(&line, 1, "hello");
    assert_argv(&line, 2, "world");

    freeLine(&line);
    printf("OK\n");
}

void test_simple_quotes() {
    printf("test_simple_quotes... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "echo 'hello world'\n"));
    assert_argc(&line, 2);
    assert_argv(&line, 0, "echo");
    assert_argv(&line, 1, "hello world");

    freeLine(&line);
    printf("OK\n");
}

void test_empty_quotes() {
    printf("test_empty_quotes... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "echo hello''world\n"));
    assert_argc(&line, 2);
    assert_argv(&line, 0, "echo");
    assert_argv(&line, 1, "helloworld");

    freeLine(&line);
    printf("OK\n");
}

void test_backslashes() {
    printf("test_backslashes... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "echo three\\ \\ \\ spaces\n"));
    assert_argc(&line, 2);
    assert_argv(&line, 0, "echo");
    assert_argv(&line, 1, "three   spaces");

    freeLine(&line);
    printf("OK\n");
}

void test_single_quotes_in_double() {
    printf("test_single_quotes_in_double... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "\"exe with 'single quotes'\"\n"));
    assert_argc(&line, 1);
    assert_argv(&line, 0, "exe with 'single quotes'");

    freeLine(&line);
    printf("OK\n");
}

void test_double_quotes_with_escaped_single() {
    // In bash, \' inside double quotes is NOT an escape - it stays as \'
    printf("test_double_quotes_with_escaped_single... ");
    Line line;
    initLine(&line);

    assert(scan(&line, "\"exe with \\'single quotes\\'\" /tmp/dog/f3\n"));
    assert_argc(&line, 2);
    assert_argv(&line, 0, "exe with \\'single quotes\\'");
    assert_argv(&line, 1, "/tmp/dog/f3");

    freeLine(&line);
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
