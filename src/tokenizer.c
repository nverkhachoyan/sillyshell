#include "tokenizer.h"
#include <assert.h>
#include <fcntl.h>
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
static int is_operator_start(char c) {
  return c == '>' || c == '<' || c == '|' || c == '&' || c == ';';
}
static int is_word_char(char c) {
  return !(is_blank(c) || c == '\n' || is_operator_start(c));
}

static Token tok_eol(void) { return (Token){.type = TOK_EOL}; }
static Token tok_redir_out(int flags) {
  return (Token){
      .type = TOK_REDIR_OUT, .value.redir.fd = 1, .value.redir.flags = flags};
}
static Token tok_redir_in(int flags) {
  return (Token){
      .type = TOK_REDIR_IN, .value.redir.fd = 0, .value.redir.flags = flags};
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

static char peek_ahead(const char *line, size_t n, size_t i) {
  if (i + 1 >= n)
    return '\0';
  return line[i + 1];
}

static void advance_cursor(size_t *cursor) { (*cursor)++; }

ssize_t tokenize(char *line, size_t n, TokenVec *token_vec) {
  size_t i = 0;

  while (i < n) {
    while (i < n && (is_blank(line[i]))) {
      advance_cursor(&i);
    }

    if (i >= n)
      break;

    if (line[i] == '\n') {
      if (push_token(token_vec, tok_eol()) != 0) {
        return -1;
      }
      advance_cursor(&i);
    } else if (line[i] == '>') {
      int flags = O_WRONLY | O_CREAT;

      if (peek_ahead(line, n, i) == '>') {

        flags = flags | O_APPEND;
        advance_cursor(&i);
      } else {
        flags = flags | O_TRUNC;
      }

      if (push_token(token_vec, tok_redir_out(flags)) != 0) {
        return -1;
      }
      advance_cursor(&i);
    } else if (line[i] == '<') {
      int flags = O_RDONLY;

      if (push_token(token_vec, tok_redir_in(flags)) != 0) {
        return -1;
      }
      advance_cursor(&i);
    } else if (line[i] == '|') {
      Token tok = (Token){.type = TOK_PIPE};

      if (peek_ahead(line, n, i) == '|') {
        tok.type = TOK_OR;
        advance_cursor(&i);
      }

      if (push_token(token_vec, tok) != 0) {
        return -1;
      }
      advance_cursor(&i);
    } else if (line[i] == '&') {

      Token tok = (Token){.type = TOK_BACKGROUND};
      if (peek_ahead(line, n, i) == '&') {
        tok.type = TOK_AND;
        advance_cursor(&i);
      }

      if (push_token(token_vec, tok) != 0) {
        return -1;
      }
      advance_cursor(&i);
    } else if (line[i] == ';') {
      if (push_token(token_vec, (Token){.type = TOK_SEQUENCE}) != 0) {
        return -1;
      }
      advance_cursor(&i);
    } else {
      size_t start = i;
      while ((i < n) && is_word_char(line[i])) {
        advance_cursor(&i);
      }
      assert(i > start); // At least one word character must have been consumed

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
