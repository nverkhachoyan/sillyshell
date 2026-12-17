#include "../src/tokenizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

static void test_tokens(const char *input, const char *expected) {
  TokenVec v = {0};
  char *actual = NULL;
  size_t sizep = 0;

  FILE *out = open_memstream(&actual, &sizep);
  if (out == NULL) {
    perror("open_memstream");
    exit(EXIT_FAILURE);
  }
  TokenizeResult tokenize_result = tokenize(input, strlen(input), &v);
  if (tokenize_result != TOKENIZE_OK) {
    fprintf(out, "%s\n", tokenize_strerror(tokenize_result));
    // tokenize() promises to leave the vector empty on any error
    if (v.len != 0 || v.arr != NULL) {
      fprintf(out, "vector not empty after error (len=%zu)\n", v.len);
    }
  } else {
    print_token_vec(out, &v);
  }
  fclose(out);

  if (strcmp(actual, expected) != 0) {
    failures++;
    fprintf(
        stderr,
        "FAIL: %s\n\n***** Expected *****:\n\n%s\n***** Actual *****:\n\n%s\n",
        input, expected, actual);
  }

  free(actual);
  free_token_vec(&v);
}

static void test_single_and_double_operators() {
  test_tokens("&", "tokens (1):\n"
                   "  [0] BACKGROUND\n");

  test_tokens("&&", "tokens (1):\n"
                    "  [0] AND\n");

  test_tokens("|", "tokens (1):\n"
                   "  [0] PIPE\n");

  test_tokens("||", "tokens (1):\n"
                    "  [0] OR\n");

  test_tokens(">", "tokens (1):\n"
                   "  [0] REDIR_OUT(fd=1, truncate)\n");

  test_tokens(">>", "tokens (1):\n"
                    "  [0] REDIR_OUT(fd=1, append)\n");

  test_tokens("<", "tokens (1):\n"
                   "  [0] REDIR_IN(fd=0)\n");

  test_tokens("<<", "tokens (1):\n"
                    "  [0] HEREDOC(fd=0)\n");

  test_tokens(";", "tokens (1):\n"
                   "  [0] SEQUENCE\n");

  test_tokens(";;", "tokens (2):\n"
                    "  [0] SEQUENCE\n"
                    "  [1] SEQUENCE\n");

  test_tokens("\n\n", "tokens (2):\n"
                      "  [0] EOL\n"
                      "  [1] EOL\n");
}

static void test_adjacent_and_greedy_operators() {
  test_tokens(">>>", "tokens (2):\n"
                     "  [0] REDIR_OUT(fd=1, append)\n"
                     "  [1] REDIR_OUT(fd=1, truncate)\n"

  );

  test_tokens("|||", "tokens (2):\n"
                     "  [0] OR\n"
                     "  [1] PIPE\n");

  test_tokens("|&", "tokens (2):\n"
                    "  [0] PIPE\n"
                    "  [1] BACKGROUND\n");

  test_tokens("<>", "tokens (2):\n"
                    "  [0] REDIR_IN(fd=0)\n"
                    "  [1] REDIR_OUT(fd=1, truncate)\n");

  test_tokens("ls|", "tokens (2):\n"
                     "  [0] WORD(\"ls\")\n"
                     "  [1] PIPE\n");

  test_tokens("a&&b||c>>out<<EOF", "tokens (9):\n"
                                   "  [0] WORD(\"a\")\n"
                                   "  [1] AND\n"
                                   "  [2] WORD(\"b\")\n"
                                   "  [3] OR\n"
                                   "  [4] WORD(\"c\")\n"
                                   "  [5] REDIR_OUT(fd=1, append)\n"
                                   "  [6] WORD(\"out\")\n"
                                   "  [7] HEREDOC(fd=0)\n"
                                   "  [8] WORD(\"EOF\")\n");
}

static void test_whitespace_and_escape_sequences() {
  test_tokens(" \t ls \t\t -l \t\n", "tokens (3):\n"
                                     "  [0] WORD(\"ls\")\n"
                                     "  [1] WORD(\"-l\")\n"
                                     "  [2] EOL\n");

  test_tokens("\n", "tokens (1):\n"
                    "  [0] EOL\n");

  test_tokens("", "tokens (0):\n");

  test_tokens("ls        > f\n", "tokens (4):\n"
                                 "  [0] WORD(\"ls\")\n"
                                 "  [1] REDIR_OUT(fd=1, truncate)\n"
                                 "  [2] WORD(\"f\")\n"
                                 "  [3] EOL\n");
}

static void test_quoted_words() {
  test_tokens(" \"", "incomplete input\n");

  test_tokens("\"\"", "tokens (1):\n"
                      "  [0] WORD(\"\"\"\")\n");

  test_tokens("\"a\"b", "tokens (1):\n"
                        "  [0] WORD(\"\"a\"b\")\n");

  test_tokens("\"a\" b", "tokens (2):\n"
                         "  [0] WORD(\"\"a\"\")\n"
                         "  [1] WORD(\"b\")\n");

  test_tokens("a\"b\"", "tokens (1):\n"
                        "  [0] WORD(\"a\"b\"\")\n");

  test_tokens("--name=\"x y\"", "tokens (1):\n"
                                "  [0] WORD(\"--name=\"x y\"\")\n");

  test_tokens("\"\"hello world\"\"", "tokens (2):\n"
                                     "  [0] WORD(\"\"\"hello\")\n"
                                     "  [1] WORD(\"world\"\"\")\n");

  test_tokens("\"\"\"\"", "tokens (1):\n"
                          "  [0] WORD(\"\"\"\"\"\")\n");

  test_tokens("'' ''", "tokens (2):\n"
                       "  [0] WORD(\"''\")\n"
                       "  [1] WORD(\"''\")\n");
}

static void test_quotes_inside_quotes() {
  test_tokens("\"'\"", "tokens (1):\n"
                       "  [0] WORD(\"\"'\"\")\n");

  test_tokens("'\"'", "tokens (1):\n"
                      "  [0] WORD(\"'\"'\")\n");

  test_tokens("'it'\"'\"'s'", "tokens (1):\n"
                              "  [0] WORD(\"'it'\"'\"'s'\")\n");
}

static void test_operators_and_blanks_inside_quotes() {
  test_tokens("\"a b\"", "tokens (1):\n"
                         "  [0] WORD(\"\"a b\"\")\n");

  test_tokens("a\"|\"b", "tokens (1):\n"
                         "  [0] WORD(\"a\"|\"b\")\n");

  test_tokens("echo \"a;b\";ls", "tokens (4):\n"
                                 "  [0] WORD(\"echo\")\n"
                                 "  [1] WORD(\"\"a;b\"\")\n"
                                 "  [2] SEQUENCE\n"
                                 "  [3] WORD(\"ls\")\n");

  test_tokens("\"a\nb\"\n", "tokens (2):\n"
                            "  [0] WORD(\"\"a\nb\"\")\n"
                            "  [1] EOL\n");
}

static void test_unclosed_quotes() {
  test_tokens("ls \"", "incomplete input\n");

  test_tokens("echo 'abc", "incomplete input\n");

  test_tokens("a | b \"c", "incomplete input\n");

  test_tokens("\"abc'", "incomplete input\n");
}

static void test_backslash_escapes() {
  // Unquoted: backslash prevents blanks, operators, and quotes from splitting
  test_tokens("a\\ b", "tokens (1):\n"
                       "  [0] WORD(\"a\\ b\")\n");

  test_tokens("a\\\tb", "tokens (1):\n"
                        "  [0] WORD(\"a\\\tb\")\n");

  test_tokens("\\ a", "tokens (1):\n"
                      "  [0] WORD(\"\\ a\")\n");

  test_tokens("a\\ ", "tokens (1):\n"
                      "  [0] WORD(\"a\\ \")\n");

  test_tokens("a\\|b", "tokens (1):\n"
                       "  [0] WORD(\"a\\|b\")\n");

  test_tokens("\\|", "tokens (1):\n"
                     "  [0] WORD(\"\\|\")\n");

  test_tokens("a\\;b;c", "tokens (3):\n"
                         "  [0] WORD(\"a\\;b\")\n"
                         "  [1] SEQUENCE\n"
                         "  [2] WORD(\"c\")\n");

  test_tokens("\\\"", "tokens (1):\n"
                      "  [0] WORD(\"\\\"\")\n");

  test_tokens("\\'", "tokens (1):\n"
                     "  [0] WORD(\"\\'\")\n");

  test_tokens("\\\"a b", "tokens (2):\n"
                         "  [0] WORD(\"\\\"a\")\n"
                         "  [1] WORD(\"b\")\n");

  // Double quotes: escaped quote stays inside; escaped backslash lets quote
  // close
  test_tokens("\"a\\\"b\"", "tokens (1):\n"
                            "  [0] WORD(\"\"a\\\"b\"\")\n");

  test_tokens("\"a\\\\\"", "tokens (1):\n"
                           "  [0] WORD(\"\"a\\\\\"\")\n");

  test_tokens("\"a\\\\\" b", "tokens (2):\n"
                             "  [0] WORD(\"\"a\\\\\"\")\n"
                             "  [1] WORD(\"b\")\n");

  // Single quotes: backslash is ordinary and cannot escape the closing quote
  test_tokens("'a\\'", "tokens (1):\n"
                       "  [0] WORD(\"'a\\'\")\n");

  test_tokens("'a\\' b", "tokens (2):\n"
                         "  [0] WORD(\"'a\\'\")\n"
                         "  [1] WORD(\"b\")\n");

  // Even trailing backslashes and mid-input escaped newline
  test_tokens("a\\\\", "tokens (1):\n"
                       "  [0] WORD(\"a\\\\\")\n");

  test_tokens("a\\\\\n", "tokens (2):\n"
                         "  [0] WORD(\"a\\\\\")\n"
                         "  [1] EOL\n");

  test_tokens("a\\\nb", "tokens (1):\n"
                        "  [0] WORD(\"ab\")\n");
}

static void test_backslash_errors() {
  test_tokens("\\", "incomplete input\n");

  test_tokens("a\\", "incomplete input\n");

  test_tokens("ls \\", "incomplete input\n");

  test_tokens("\\\n", "incomplete input\n");

  test_tokens("ls \\\n", "incomplete input\n");

  test_tokens("a\\\\\\", "incomplete input\n");

  test_tokens("a\\\\\\\n", "incomplete input\n");

  test_tokens("\"a\\\"", "incomplete input\n");
}

static void test_line_continuations() {
  test_tokens("echo \\\n hello\n", "tokens (3):\n"
                                    "  [0] WORD(\"echo\")\n"
                                    "  [1] WORD(\"hello\")\n"
                                    "  [2] EOL\n");

  test_tokens("\"a\\\nb\"\n", "tokens (2):\n"
                              "  [0] WORD(\"\"ab\"\")\n"
                              "  [1] EOL\n");

  test_tokens("'a\\\nb'\n", "tokens (2):\n"
                            "  [0] WORD(\"'a\\\nb'\")\n"
                            "  [1] EOL\n");

  test_tokens("\"a\\\\\nb\"\n", "tokens (2):\n"
                                "  [0] WORD(\"\"a\\\\\nb\"\")\n"
                                "  [1] EOL\n");

  test_tokens("|\\\n|\n", "tokens (2):\n"
                          "  [0] OR\n"
                          "  [1] EOL\n");

  test_tokens("a\\\n\n", "tokens (2):\n"
                         "  [0] WORD(\"a\")\n"
                         "  [1] EOL\n");

  test_tokens("\\\n\\\n", "incomplete input\n");
}

int main(void) {
  test_single_and_double_operators();
  test_adjacent_and_greedy_operators();
  test_whitespace_and_escape_sequences();
  test_quoted_words();
  test_quotes_inside_quotes();
  test_operators_and_blanks_inside_quotes();
  test_unclosed_quotes();
  test_backslash_escapes();
  test_backslash_errors();
  test_line_continuations();

  if (failures > 0) {
    fprintf(stderr, "%d test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("all tests passed\n");

  return EXIT_SUCCESS;
}