#include "tokenizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
  char *line = NULL;
  size_t cap = 0;
  ssize_t nread;
  TokenVec v = {0};

  printf("$ ");
  while ((nread = getline(&line, &cap, stdin)) != -1) {
    if (tokenize(line, nread, &v) == -1) {
      fprintf(stderr, "Tokenize failed, catastrophic error!!\n");
      exit(EXIT_FAILURE);
    }

    if ((v.len > 0) && v.arr[0].type == TOK_WORD &&
        (strcmp(v.arr[0].value.word.data, "exit") == 0)) {
      break;
    }

    printf("TOKEN COUNT: %ld\n", v.len);
    for (int i = 0; i < v.len; i++) {
      printf("TOKEN TYPE: %d\n", v.arr[i].type);
    }

    printf("$ ");
    free_token_vec(&v);
  }

  free(line);
  free_token_vec(&v);

  printf("\n");
  exit(EXIT_SUCCESS);
}
