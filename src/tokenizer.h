#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

#define DEFAULT_CAP 8

typedef enum {
  TOK_WORD,
  TOK_REDIR_OUT,
  TOK_REDIR_IN,
  TOK_PIPE,
  TOK_OR,
  TOK_BACKGROUND,
  TOK_AND,
  TOK_SEQUENCE,
  TOK_HEREDOC,
  TOK_EOL
} TokenType;

typedef struct WordPayload {
  char *data;
  size_t len;
} WordPayload;

typedef struct RedirPayload {
  int fd;
  int flags;
} RedirPayload;

typedef union TokenValue {
  WordPayload word;
  RedirPayload redir;
} TokenValue;

typedef struct Token {
  TokenType type;
  TokenValue value;
} Token;

typedef struct TokenVec {
  Token *arr;
  size_t len;
  size_t cap;
} TokenVec;

int tokenize(const char *line, size_t n, TokenVec *token_vec);
const char *token_type_name(TokenType type);
void print_token(FILE *out, const Token *t);
void print_token_vec(FILE *out, const TokenVec *v);
void free_token_vec(TokenVec *v);

#endif /* TOKENIZER_H */
