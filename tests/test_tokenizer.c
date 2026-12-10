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

  if (tokenize(input, strlen(input), &v) != TOKENIZE_OK) {
    fprintf(out, "ERROR");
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

int main(void) {
  test_single_and_double_operators();
  test_adjacent_and_greedy_operators();
  test_whitespace_and_escape_sequences();

  if (failures > 0) {
    fprintf(stderr, "%d test(s) failed\n", failures);
    return EXIT_FAILURE;
  }
  printf("all tests passed\n");

  return EXIT_SUCCESS;
}