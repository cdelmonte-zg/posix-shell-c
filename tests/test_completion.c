#include "../src/completion.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// gcc -o tests/test_completion tests/test_completion.c src/completion.c src/scanner.c

void test_empty_input() {
    printf("test_empty_input... ");

    CompletionInfo info = getCompletionInfo("");

    assert(info.context == COMPLETE_COMMAND);
    assert(strcmp(info.prefix, "") == 0);
    assert(info.prefix_len == 0);

    printf("OK\n");
}

void test_partial_command() {
    printf("test_partial_command... ");

    CompletionInfo info = getCompletionInfo("ech");

    assert(info.context == COMPLETE_COMMAND);
    assert(strcmp(info.prefix, "ech") == 0);
    assert(info.prefix_len == 3);

    printf("OK\n");
}

void test_command_with_space() {
    printf("test_command_with_space... ");

    CompletionInfo info = getCompletionInfo("echo ");

    assert(info.context == COMPLETE_ARGUMENT);
    assert(strcmp(info.prefix, "echo") == 0);  // last token

    printf("OK\n");
}

void test_partial_argument() {
    printf("test_partial_argument... ");

    CompletionInfo info = getCompletionInfo("echo hel");

    assert(info.context == COMPLETE_ARGUMENT);
    assert(strcmp(info.prefix, "hel") == 0);
    assert(info.prefix_len == 3);

    printf("OK\n");
}

void test_after_redirect() {
    printf("test_after_redirect... ");

    CompletionInfo info = getCompletionInfo("echo hello >");

    assert(info.context == COMPLETE_FILENAME);
    assert(strcmp(info.prefix, "") == 0);
    assert(info.prefix_len == 0);

    printf("OK\n");
}

void test_after_redirect_with_space() {
    printf("test_after_redirect_with_space... ");

    CompletionInfo info = getCompletionInfo("echo hello > ");

    assert(info.context == COMPLETE_FILENAME);
    assert(strcmp(info.prefix, "") == 0);
    assert(info.prefix_len == 0);

    printf("OK\n");
}

void test_partial_filename() {
    printf("test_partial_filename... ");

    CompletionInfo info = getCompletionInfo("echo hello > /tm");

    // Dopo il redirect con filename parziale
    assert(info.context == COMPLETE_ARGUMENT);  // torna a argument dopo WORD
    assert(strcmp(info.prefix, "/tm") == 0);

    printf("OK\n");
}

void test_redirect_stderr() {
    printf("test_redirect_stderr... ");

    CompletionInfo info = getCompletionInfo("echo hello 2>");

    assert(info.context == COMPLETE_FILENAME);

    printf("OK\n");
}

void test_complete_command_empty() {
    printf("test_complete_command_empty... ");

    CompletionResult result = completeCommand("", 0);

    assert(result.count == 3);  // echo, exit, type

    freeCompletionResult(&result);
    printf("OK\n");
}

void test_complete_command_e() {
    printf("test_complete_command_e... ");

    CompletionResult result = completeCommand("e", 1);

    assert(result.count == 2);  // echo, exit
    assert(strcmp(result.matches[0], "echo") == 0);
    assert(strcmp(result.matches[1], "exit") == 0);

    freeCompletionResult(&result);
    printf("OK\n");
}

void test_complete_command_ech() {
    printf("test_complete_command_ech... ");

    CompletionResult result = completeCommand("ech", 3);

    assert(result.count == 1);
    assert(strcmp(result.matches[0], "echo") == 0);

    freeCompletionResult(&result);
    printf("OK\n");
}

void test_complete_command_no_match() {
    printf("test_complete_command_no_match... ");

    CompletionResult result = completeCommand("xyz", 3);

    assert(result.count == 0);

    freeCompletionResult(&result);
    printf("OK\n");
}

int main() {
    printf("\nCompletion Tests\n\n");

    test_empty_input();
    test_partial_command();
    test_command_with_space();
    test_partial_argument();
    test_after_redirect();
    test_after_redirect_with_space();
    test_partial_filename();
    test_redirect_stderr();
    test_complete_command_empty();
    test_complete_command_e();
    test_complete_command_ech();
    test_complete_command_no_match();

    printf("\nAll tests passed!\n\n");
    return 0;
}
