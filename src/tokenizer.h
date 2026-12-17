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

typedef enum TokenizeResult {
  TOKENIZE_OK,
  TOKENIZE_SYNTAX_ERR,
  TOKENIZE_OUT_OF_MEM_ERR,
  TOKENIZE_INCOMPLETE
} TokenizeResult;

/*
 * Split the first n bytes of line into tokens.
 *
 * line need not be NUL-terminated.
 * token_vec must be empty on entry.
 * On TOKENIZE_OK it holds the tokens and caller must free with
 * free_token_vec(). On any error, token_vec is left empty.
 */
TokenizeResult tokenize(const char *line, size_t n, TokenVec *token_vec);
const char *tokenize_strerror(TokenizeResult e);
const char *token_type_name(TokenType type);
void print_token(FILE *out, const Token *t);
void print_token_vec(FILE *out, const TokenVec *v);
void free_token_vec(TokenVec *v);

#endif /* TOKENIZER_H */
