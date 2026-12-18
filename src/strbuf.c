#include "strbuf.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define STRBUF_INITIAL_CAP 256

int strbuf_append(StrBuf *str_buf, const char *input, size_t input_len) {
  if (str_buf->len >= SIZE_MAX - input_len) {
    return -1;
  }

  size_t needed = str_buf->len + input_len + 1;

  if (needed > str_buf->cap) {
    size_t new_cap = str_buf->cap ? str_buf->cap : STRBUF_INITIAL_CAP;
    while (new_cap < needed) {
      if (new_cap > SIZE_MAX / 2) {
        new_cap = needed;
        break;
      }
      new_cap *= 2;
    }

    char *p = realloc(str_buf->data, new_cap);
    if (p == NULL)
      return -1;
    str_buf->data = p;
    str_buf->cap = new_cap;
  }

  if (input_len > 0) {
    memcpy(str_buf->data + str_buf->len, input, input_len);
    str_buf->len += input_len;
  }
  str_buf->data[str_buf->len] = '\0';

  return 0;
}

void strbuf_free(StrBuf *buf) {
  free(buf->data);
  buf->data = NULL;
  buf->cap = 0;
  buf->len = 0;
}

void strbuf_clear(StrBuf *buf) {
  if (buf->data != NULL)
    buf->data[0] = '\0';
  buf->len = 0;
}
