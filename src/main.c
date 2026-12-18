#include "error.h"
#include "strbuf.h"
#include "tokenizer.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  int status = EXIT_SUCCESS;
  char *line = NULL;
  size_t cap = 0;
  ssize_t nread;
  TokenVec v = {0};
  StrBuf str_buf = {0};
  TokenizeResult tokenize_result = TOKENIZE_OK;

  sh_error_init(argc > 0 ? argv[0] : NULL);

  for (;;) {
    const char *prompt = tokenize_result == TOKENIZE_INCOMPLETE ? "> " : "$ ";
    fprintf(stdout, "%s", prompt);
    fflush(stdout);

    nread = getline(&line, &cap, stdin);
    if (nread == -1) {
      if (!feof(stdin)) {
        sh_error("getline: %s", strerror(errno));
        status = EXIT_FAILURE;
      } else {
        printf("\n");
        if (tokenize_result == TOKENIZE_INCOMPLETE) {
          sh_error("%s", tokenize_strerror(tokenize_result));
          status = EXIT_FAILURE;
        }
      }

      break;
    }

    if (strbuf_append(&str_buf, line, nread) != 0) {
      sh_error("out of memory");
      status = EXIT_FAILURE;
      break;
    }

    tokenize_result = tokenize(str_buf.data, str_buf.len, &v);
    if (tokenize_result != TOKENIZE_OK) {
      if (tokenize_result == TOKENIZE_INCOMPLETE) {
        continue;
      }

      sh_error("%s", tokenize_strerror(tokenize_result));
      if (tokenize_result == TOKENIZE_OUT_OF_MEM_ERR) {
        status = EXIT_FAILURE;
        break;
      }

      strbuf_clear(&str_buf);
      continue;
    }

    strbuf_clear(&str_buf);

    if (getenv("SILLYSHELL_DEBUG")) {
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
  strbuf_free(&str_buf);

  exit(status);
}
