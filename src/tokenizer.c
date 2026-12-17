#include "tokenizer.h"
#include <assert.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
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
static int is_quote(char c) { return c == '\"' || c == '\''; }
static int is_NUL(char c) { return c == '\0'; }

static char peek_ahead(const char *line, size_t n, size_t i) {
  if (i + 1 >= n)
    return '\0';
  return line[i + 1];
}

static void advance_cursor(size_t *cursor) { (*cursor)++; }

static int malloc_word_token(Token *out, const char *s, size_t len) {
  char *copy = malloc(len + 1);
  if (copy == NULL)
    return -1;
  memcpy(copy, s, len);
  copy[len] = '\0';
  *out = (Token){.type = TOK_WORD, .value.word = {.data = copy, .len = len}};
  return 0;
}

static TokenizeResult tokenize_word(const char *line, size_t n, TokenVec *v,
                                    size_t *cursor) {
  size_t start = *cursor;
  char quote = '\0';

  while (*cursor < n) {
    if (quote != '\'' && line[*cursor] == '\\') {
      assert(*cursor + 1 < n);

      advance_cursor(cursor);
      advance_cursor(cursor);
      continue;
    }

    if (is_quote(line[*cursor])) {
      if (is_NUL(quote)) { // Opening quote
        quote = line[*cursor];
      } else if (line[*cursor] == quote) { // Closing quote
        quote = '\0';
      }
    }

    if (is_NUL(quote) && (is_blank(line[*cursor]) ||
                          is_operator((unsigned char)line[*cursor]))) {
      break;
    }

    advance_cursor(cursor);
  }

  assert(quote == '\0');

  Token tok;
  if (malloc_word_token(&tok, line + start, *cursor - start) == -1) {
    return TOKENIZE_OUT_OF_MEM_ERR;
  }

  if (push_token(v, tok) == -1) {
    free(tok.value.word.data);
    return TOKENIZE_OUT_OF_MEM_ERR;
  }

  return TOKENIZE_OK;
}

static TokenizeResult pre_tokenize_pass(char **out, size_t *out_len,
                                        const char *input, size_t n) {
  *out = NULL;
  *out_len = 0;

  if (n == 0) {
    return TOKENIZE_OK;
  }

  char *buf = malloc(n);
  if (buf == NULL) {
    return TOKENIZE_OUT_OF_MEM_ERR;
  }

  TokenizeResult status = TOKENIZE_OK;
  char quote = '\0';
  size_t buf_len = 0;

  for (size_t i = 0; i < n; i++) {
    char c = input[i];

    if (quote != '\'' && c == '\\') {
      if (i + 1 == n) {
        status = TOKENIZE_INCOMPLETE;
        goto cleanup;
      }

      char next = input[i + 1];
      i++;

      if (next == '\n') {
        if (i + 1 == n) {
          status = TOKENIZE_INCOMPLETE;
          goto cleanup;
        }
        continue;
      }

      buf[buf_len++] = c;
      buf[buf_len++] = next;
      continue;
    }

    if (is_quote(c)) {
      if (is_NUL(quote)) {
        quote = c;
      } else if (c == quote) {
        quote = '\0';
      }
    }

    buf[buf_len++] = c;
  }

  if (quote != '\0') {
    status = TOKENIZE_INCOMPLETE;
    goto cleanup;
  }

  *out_len = buf_len;
  *out = buf;
  return TOKENIZE_OK;

cleanup:
  free(buf);
  return status;
}

TokenizeResult tokenize(const char *input, size_t n, TokenVec *token_vec) {
  assert(token_vec != NULL);
  assert(token_vec->len == 0);

  TokenizeResult status = TOKENIZE_OK;
  char *buf = NULL;
  size_t buf_len = 0;

  TokenizeResult pre_pass_result = pre_tokenize_pass(&buf, &buf_len, input, n);
  if (pre_pass_result != TOKENIZE_OK) {
    status = pre_pass_result;
    goto cleanup;
  }

  size_t i = 0;
  while (i < buf_len) {
    while (i < buf_len && (is_blank(buf[i]))) {
      advance_cursor(&i);
    }

    if (i >= buf_len)
      break;

    unsigned char current = buf[i];
    unsigned char next = peek_ahead(buf, buf_len, i);

    if (is_operator(current)) {
      Token tok = operators[current].single;
      advance_cursor(&i);

      if (current == next && operators[current].doubled.type != TOK_WORD) {
        tok = operators[current].doubled;
        advance_cursor(&i);
      }

      if (push_token(token_vec, tok) != 0) {
        status = TOKENIZE_OUT_OF_MEM_ERR;
        goto cleanup;
      }
    } else {
      TokenizeResult word_result = tokenize_word(buf, buf_len, token_vec, &i);
      if (word_result != TOKENIZE_OK) {
        status = word_result;
        goto cleanup;
      }
    }
  }

cleanup:
  free(buf);
  if (status != TOKENIZE_OK) {
    free_token_vec(token_vec);
  }
  return status;
}

const char *tokenize_strerror(TokenizeResult e) {
  switch (e) {
  case TOKENIZE_OK:
    return "success";
  case TOKENIZE_OUT_OF_MEM_ERR:
    return "out of memory";
  case TOKENIZE_SYNTAX_ERR:
    return "syntax error";
  case TOKENIZE_INCOMPLETE:
    return "incomplete input";
  }

  return "unknown error";
}

void free_token_vec(TokenVec *v) {
  for (size_t i = 0; i < v->len; i++) {
    if (v->arr[i].type == TOK_WORD) {
      free(v->arr[i].value.word.data);
    }
  }

  free(v->arr);

  v->arr = NULL;
  v->len = 0;
  v->cap = 0;
}

const char *token_type_name(TokenType type) {
  switch (type) {
  case TOK_WORD:
    return "WORD";
  case TOK_REDIR_OUT:
    return "REDIR_OUT";
  case TOK_REDIR_IN:
    return "REDIR_IN";
  case TOK_PIPE:
    return "PIPE";
  case TOK_OR:
    return "OR";
  case TOK_BACKGROUND:
    return "BACKGROUND";
  case TOK_AND:
    return "AND";
  case TOK_SEQUENCE:
    return "SEQUENCE";
  case TOK_HEREDOC:
    return "HEREDOC";
  case TOK_EOL:
    return "EOL";
  }
  return "UNKNOWN";
}

void print_token(FILE *out, const Token *t) {
  fprintf(out, "%s", token_type_name(t->type));

  switch (t->type) {
  case TOK_WORD:
    fprintf(out, "(\"%s\")", t->value.word.data);
    break;
  case TOK_REDIR_OUT:
    fprintf(out, "(fd=%d, %s)", t->value.redir.fd,
            (t->value.redir.flags & O_APPEND) ? "append" : "truncate");
    break;
  case TOK_REDIR_IN:
  case TOK_HEREDOC:
    fprintf(out, "(fd=%d)", t->value.redir.fd);
    break;
  default:
    break;
  }
}

void print_token_vec(FILE *out, const TokenVec *v) {
  fprintf(out, "tokens (%zu):\n", v->len);
  for (size_t i = 0; i < v->len; i++) {
    fprintf(out, "  [%zu] ", i);
    print_token(out, &v->arr[i]);
    fputc('\n', out);
  }
}
