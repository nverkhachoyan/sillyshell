#include "tokenizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
  int status = EXIT_SUCCESS;
  char *line = NULL;
  size_t cap = 0;
  ssize_t nread;
  TokenVec v = {0};

  for (;;) {
    printf("$ ");
    fflush(stdout);
    nread = getline(&line, &cap, stdin);
    if (nread == -1) {
      if (!feof(stdin)) {
        perror("someshell: getline");
        status = EXIT_FAILURE;
      } else {
        printf("\n");
      }

      break;
    }

    TokenizeResult tokenize_result = tokenize(line, nread, &v);
    if (tokenize_result != TOKENIZE_OK) {
      fprintf(stderr, "%s\n", tokenize_strerror(tokenize_result));

      if (tokenize_result == TOKENIZE_OUT_OF_MEM_ERR) {
        status = EXIT_FAILURE;
        break;
      }

      continue;
    }

    if (getenv("SOMESHELL_DEBUG")) {
      print_token_vec(stderr, &v);
    }

    if ((v.len > 0) && v.arr[0].type == TOK_WORD &&
        (strcmp(v.arr[0].value.word.data, "exit") == 0)) {
      break;
    }

    free_token_vec(&v);
  }

  free(line);
  free_token_vec(&v);

  exit(status);
}
