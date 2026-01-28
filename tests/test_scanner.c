#include "../src/scanner.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// gcc -o tests/test_scanner tests/test_scanner.c src/scanner.c &&
// ./tests/test_scanner

// ============ HELPERS =============

static void assert_token_word(Token tok, const char *expected) {
    if (tok.type != TOK_WORD) {
        printf("FAIL: expected TOK_WORD, got type=%d\n", tok.type);
        fflush(stdout);
        assert(0);
    }
    if (strcmp(tok.start, expected) != 0) {
        printf("FAIL: expected '%s', got '%s'\n", expected, tok.start);
        fflush(stdout);
        assert(0);
    }
}

static void assert_token_eol(Token tok) {
    if (tok.type != TOK_EOL) {
        printf("FAIL: expected TOK_EOL, got type=%d\n", tok.type);
        fflush(stdout);
        assert(0);
    }
}

// ============ TESTS =============

void test_simple_command() {
    printf("test_simple_command... ");
    Scanner scanner;
    initScanner(&scanner, "echo hello\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "hello");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_consecutive_spaces() {
    printf("test_consecutive_spaces... ");
    Scanner scanner;
    initScanner(&scanner, "echo hello      world\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "hello");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "world");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_simple_quotes() {
    printf("test_simple_quotes... ");
    Scanner scanner;
    initScanner(&scanner, "echo 'hello world'\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "hello world");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_empty_quotes() {
    printf("test_empty_quotes... ");
    Scanner scanner;
    initScanner(&scanner, "echo hello''world\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "helloworld");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_backslashes() {
    printf("test_backslashes... ");
    Scanner scanner;
    initScanner(&scanner, "echo three\\ \\ \\ spaces\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "three   spaces");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_single_quotes_in_double() {
    printf("test_single_quotes_in_double... ");
    Scanner scanner;
    initScanner(&scanner, "\"exe with 'single quotes'\"\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "exe with 'single quotes'");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_double_quotes_with_escaped_single() {
    // In bash, \' inside double quotes is NOT an escape - it stays as \'
    printf("test_double_quotes_with_escaped_single... ");
    Scanner scanner;
    initScanner(&scanner, "\"exe with \\'single quotes\\'\" /tmp/dog/f3\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "exe with \\'single quotes\\'");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "/tmp/dog/f3");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_redirect_stdout() {
    printf("test_redirect_stdout... ");
    Scanner scanner;
    initScanner(&scanner, "echo hello > out.txt\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "hello");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert(tok.type == TOK_REDIRECT_OUT);

    tok = nextToken(&scanner);
    assert_token_word(tok, "out.txt");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_redirect_append() {
    printf("test_redirect_append... ");
    Scanner scanner;
    initScanner(&scanner, "echo hello >> out.txt\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "echo");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_word(tok, "hello");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert(tok.type == TOK_REDIRECT_OUT_APPEND);

    tok = nextToken(&scanner);
    assert_token_word(tok, "out.txt");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

    printf("OK\n");
}

void test_redirect_stderr() {
    printf("test_redirect_stderr... ");
    Scanner scanner;
    initScanner(&scanner, "cmd 2> err.txt\n");

    Token tok = nextToken(&scanner);
    assert_token_word(tok, "cmd");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert(tok.type == TOK_REDIRECT_ERR);

    tok = nextToken(&scanner);
    assert_token_word(tok, "err.txt");
    free((char *)tok.start);

    tok = nextToken(&scanner);
    assert_token_eol(tok);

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
    test_redirect_stdout();
    test_redirect_append();
    test_redirect_stderr();

    printf("\nAll tests passed!\n\n");
    return 0;
}
