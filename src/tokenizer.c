#include "tokenizer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int push_token(TokenVec *v, Token t) {
  assert(v != NULL);
  static_assert(DEFAULT_CAP > 0, "DEFAULT_CAP must be positive");

  Token *p = NULL;
  size_t elem_size = sizeof *p;
  size_t new_cap;

  if (v->len == v->cap) {
    if (v->cap == 0) {
      new_cap = DEFAULT_CAP;
    } else {
      if (v->cap > SIZE_MAX / 2)
        return -1;
      new_cap = v->cap * 2;
    }

    if (new_cap > SIZE_MAX / elem_size)
      return -1;

    p = realloc(v->arr, new_cap * elem_size);
    if (p == NULL)
      return -1;
    v->arr = p;
    v->cap = new_cap;
  }

  v->arr[v->len++] = t;
  return 0;
}

static int is_blank(char c) { return c == ' ' || c == '\t'; }
static int is_word_break(char c) {
  return is_blank(c) || c == '\n' || c == '>';
}

static Token tok_eol(void) { return (Token){.type = TOK_EOL}; }
static Token tok_redir_out(void) {
  return (Token){.type = TOK_REDIR_OUT, .value.redir.fd = 1};
}

static int tok_word(Token *out, const char *s, size_t len) {
  char *copy = malloc(len + 1);
  if (copy == NULL)
    return -1;
  memcpy(copy, s, len);
  copy[len] = '\0';
  *out = (Token){.type = TOK_WORD, .value.word = {.data = copy, .len = len}};
  return 0;
}

ssize_t tokenize(char *line, size_t n, TokenVec *token_vec) {
  size_t i = 0;

  while (i < n) {
    while (i < n && (is_blank(line[i]))) {
      i++;
    }

    if (i >= n)
      break;

    if (line[i] == '\n') {
      if (push_token(token_vec, tok_eol()) != 0) {
        return -1;
      }
      i++;
    } else if (line[i] == '>') {
      if (push_token(token_vec, tok_redir_out()) != 0) {
        return -1;
      }
      i++;
    } else {

      size_t start = i;
      while ((i < n) && !is_word_break(line[i])) {
        (i)++;
      }

      Token tok;
      if (tok_word(&tok, line + start, i - start) == -1)
        return -1;
      if (push_token(token_vec, tok) == -1) {
        free(tok.value.word.data);
        return -1;
      }
    }
  }

  return 0;
}

int free_token_vec(TokenVec *v) {
  for (size_t i = 0; i < v->len; i++) {
    if (v->arr[i].type == TOK_WORD) {
      free(v->arr[i].value.word.data);
    }
  }

  if (v->arr != NULL)
    free(v->arr);

  v->arr = NULL;
  v->len = 0;
  v->cap = 0;

  return 0;
}
