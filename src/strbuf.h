#ifndef STRBUF_H
#define STRBUF_H

#include <stddef.h>

typedef struct StrBuf {
  char *data;
  size_t len;
  size_t cap;
} StrBuf;

/*
 * Append input_len bytes of input, keeping data NUL-terminated.
 * Returns 0, or -1 (buffer unchanged) on overflow or out of memory.
 *
 * input must not point into str_buf->data: growing the buffer may realloc()
 * it to a new address and free the old one, leaving input dangling.
 */
int strbuf_append(StrBuf *str_buf, const char *input, size_t input_len);
void strbuf_free(StrBuf *str_buf);
void strbuf_clear(StrBuf *buf);

#endif