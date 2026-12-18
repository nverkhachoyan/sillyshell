#include "../src/tokenizer.h"
#include "tests.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check_token_vec(const char *file, int line, const TokenVec *v) {
  int before = test_failures;

  if (v->len > v->cap) {
    TEST_FAIL_AT(file, line, "token vec len %zu exceeds cap %zu", v->len,
                 v->cap);
    return -1;
  }
  if ((v->arr == NULL) != (v->cap == 0)) {
    TEST_FAIL_AT(file, line, "token vec arr=%p inconsistent with cap=%zu",
                 (void *)v->arr, v->cap);
    return -1;
  }
  for (size_t i = 0; i < v->len; i++) {
    const Token *t = &v->arr[i];
    if (t->type == TOK_WORD) {
      if (t->value.word.data == NULL) {
        TEST_FAIL_AT(file, line, "token [%zu] WORD has NULL data", i);
      } else if (t->value.word.len == 0) {
        TEST_FAIL_AT(file, line, "token [%zu] WORD has len 0", i);
      } else if (t->value.word.data[t->value.word.len] != '\0') {
        TEST_FAIL_AT(file, line, "token [%zu] WORD has no NUL at data[len]", i);
      } else if (strlen(t->value.word.data) != t->value.word.len) {
        TEST_FAIL_AT(file, line, "token [%zu] WORD len is %zu, strlen is %zu",
                     i, t->value.word.len, strlen(t->value.word.data));
      }
    }
  }

  return test_failures == before ? 0 : -1;
}

static void test_tokens_at(const char *file, int line, const char *input,
                           const char *expected) {
  TokenVec v = {0};
  char *actual = NULL;
  size_t sizep = 0;

  test_debug_bytes("input", input, strlen(input));

  TokenizeResult tokenize_result = tokenize(input, strlen(input), &v);
  if (tokenize_result == TOKENIZE_OK) {
    if (check_token_vec(file, line, &v) != 0) {
      if (v.arr != NULL && v.len <= v.cap) {
        free_token_vec(&v);
      }
      return;
    }
  } else if (v.len != 0 || v.cap != 0 || v.arr != NULL) {
    TEST_FAIL_AT(file, line,
                 "vector not empty after error (len=%zu cap=%zu arr=%p)",
                 v.len, v.cap, (void *)v.arr);
  }

  FILE *out = open_memstream(&actual, &sizep);
  if (out == NULL) {
    perror("open_memstream");
    exit(EXIT_FAILURE);
  }
  if (tokenize_result != TOKENIZE_OK) {
    fprintf(out, "%s\n", tokenize_strerror(tokenize_result));
  } else {
    print_token_vec(out, &v);
  }
  fclose(out);

  test_debugf("%s\n", actual);

  if (strcmp(actual, expected) != 0) {
    TEST_FAIL_AT(
        file, line,
        "input: %s\n\n***** Expected *****:\n\n%s\n***** Actual *****:\n\n%s",
        input, expected, actual);
  }

  free(actual);
  free_token_vec(&v);
}

#define test_tokens(input, expected)                                           \
  test_tokens_at(__FILE__, __LINE__, (input), (expected))

static void test_single_and_double_operators(void) {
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

static void test_adjacent_and_greedy_operators(void) {
  test_tokens(">>>", "tokens (2):\n"
                     "  [0] REDIR_OUT(fd=1, append)\n"
                     "  [1] REDIR_OUT(fd=1, truncate)\n");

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

static void test_whitespace_and_escape_sequences(void) {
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

static void test_quoted_words(void) {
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

static void test_quotes_inside_quotes(void) {
  test_tokens("\"'\"", "tokens (1):\n"
                       "  [0] WORD(\"\"'\"\")\n");

  test_tokens("'\"'", "tokens (1):\n"
                      "  [0] WORD(\"'\"'\")\n");

  test_tokens("'it'\"'\"'s'", "tokens (1):\n"
                              "  [0] WORD(\"'it'\"'\"'s'\")\n");
}

static void test_operators_and_blanks_inside_quotes(void) {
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

static void test_unclosed_quotes(void) {
  test_tokens(" \"", "incomplete input\n");

  test_tokens("ls \"", "incomplete input\n");

  test_tokens("echo 'abc", "incomplete input\n");

  test_tokens("a | b \"c", "incomplete input\n");

  test_tokens("\"abc'", "incomplete input\n");
}

static void test_backslash_escapes(void) {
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

  test_tokens("\"a\\\"b\"", "tokens (1):\n"
                            "  [0] WORD(\"\"a\\\"b\"\")\n");

  test_tokens("\"a\\\\\"", "tokens (1):\n"
                           "  [0] WORD(\"\"a\\\\\"\")\n");

  test_tokens("\"a\\\\\" b", "tokens (2):\n"
                             "  [0] WORD(\"\"a\\\\\"\")\n"
                             "  [1] WORD(\"b\")\n");

  test_tokens("'a\\'", "tokens (1):\n"
                       "  [0] WORD(\"'a\\'\")\n");

  test_tokens("'a\\' b", "tokens (2):\n"
                         "  [0] WORD(\"'a\\'\")\n"
                         "  [1] WORD(\"b\")\n");

  test_tokens("a\\\\", "tokens (1):\n"
                       "  [0] WORD(\"a\\\\\")\n");

  test_tokens("a\\\\\n", "tokens (2):\n"
                         "  [0] WORD(\"a\\\\\")\n"
                         "  [1] EOL\n");

  test_tokens("a\\\nb", "tokens (1):\n"
                        "  [0] WORD(\"ab\")\n");
}

static void test_backslash_errors(void) {
  test_tokens("\\", "incomplete input\n");

  test_tokens("a\\", "incomplete input\n");

  test_tokens("ls \\", "incomplete input\n");

  test_tokens("\\\n", "incomplete input\n");

  test_tokens("ls \\\n", "incomplete input\n");

  test_tokens("a\\\\\\", "incomplete input\n");

  test_tokens("a\\\\\\\n", "incomplete input\n");

  test_tokens("\"a\\\"", "incomplete input\n");
}

static void test_line_continuations(void) {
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

void run_tokenizer_tests(void) {
  RUN_TEST(test_single_and_double_operators);
  RUN_TEST(test_adjacent_and_greedy_operators);
  RUN_TEST(test_whitespace_and_escape_sequences);
  RUN_TEST(test_quoted_words);
  RUN_TEST(test_quotes_inside_quotes);
  RUN_TEST(test_operators_and_blanks_inside_quotes);
  RUN_TEST(test_unclosed_quotes);
  RUN_TEST(test_backslash_escapes);
  RUN_TEST(test_backslash_errors);
  RUN_TEST(test_line_continuations);
}