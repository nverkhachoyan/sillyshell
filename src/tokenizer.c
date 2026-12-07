#include "tokenizer.h"
#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct OperatorEntry {
  Token single;
  Token doubled;
} OperatorEntry;

static const OperatorEntry operators[256] = {
    ['|'] = {.single = {.type = TOK_PIPE}, .doubled = {.type = TOK_OR}},
    ['&'] = {.single = {.type = TOK_BACKGROUND}, .doubled = {.type = TOK_AND}},
    [';'] = {.single = {.type = TOK_SEQUENCE}},
    ['>'] = {.single = {.type = TOK_REDIR_OUT,
                        .value.redir = {.fd = 1,
                                        .flags = O_WRONLY | O_CREAT | O_TRUNC}},
             .doubled = {.type = TOK_REDIR_OUT,
                         .value.redir = {.fd = 1,
                                         .flags =
                                             O_WRONLY | O_CREAT | O_APPEND}}},
    ['<'] = {.single = {.type = TOK_REDIR_IN,
                        .value.redir.fd = 0,
                        .value.redir.flags = O_RDONLY},
             .doubled = {.type = TOK_HEREDOC, .value.redir.fd = 0}},
    ['\n'] = {.single = {.type = TOK_EOL}}};

static_assert(TOK_WORD == 0, "unlisted operators rely on TOK_WORD being 0");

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
static int is_operator(unsigned char c) {
  return operators[c].single.type != TOK_WORD;
}
static int is_word_char(char c) {
  return !is_blank(c) && !is_operator((unsigned char)c);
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

ssize_t tokenize(const char *line, size_t n, TokenVec *token_vec) {
  size_t i = 0;

  while (i < n) {
    while (i < n && (is_blank(line[i]))) {
      advance_cursor(&i);
    }

    if (i >= n)
      break;

    unsigned char current = line[i];
    unsigned char next = peek_ahead(line, n, i);

    if (is_operator(current)) {
      Token tok = operators[current].single;
      advance_cursor(&i);

      if (current == next && operators[current].doubled.type != TOK_WORD) {
        tok = operators[current].doubled;
        advance_cursor(&i);
      }

      if (push_token(token_vec, tok) != 0) {
        return -1;
      }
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

  free(v->arr);

  v->arr = NULL;
  v->len = 0;
  v->cap = 0;

  return 0;
}
