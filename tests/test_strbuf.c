#include "../src/strbuf.h"
#include "tests.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void debug_strbuf(const char *label, const StrBuf *buf) {
  test_debugf("%s: len=%zu cap=%zu\n", label, buf->len, buf->cap);
  test_debug_bytes("  data", buf->data, buf->len);
}

static int append_at(const char *file, int line, StrBuf *buf, const char *input,
                     size_t n) {
  test_debug_bytes("append", input, n);
  int r = strbuf_append(buf, input, n);
  if (r == -1) {
    TEST_FAIL_AT(file, line, "strbuf_append of %zu bytes returned -1", n);
  }
  return r;
}

#define append(buf, input, n) append_at(__FILE__, __LINE__, (buf), (input), (n))

static void expect_strbuf_at(const char *file, int line, const char *what,
                             const StrBuf *buf, const char *want,
                             size_t want_len) {
  debug_strbuf(what, buf);
  test_debug_bytes("  want", want, want_len);

  if (buf->data == NULL) {
    TEST_FAIL_AT(file, line, "%s: data is NULL", what);
    return;
  }
  if (buf->len != want_len) {
    TEST_FAIL_AT(file, line, "%s: len is %zu, want %zu", what, buf->len,
                 want_len);
    return;
  }
  if (buf->cap <= buf->len) {
    TEST_FAIL_AT(file, line,
                 "%s: cap %zu leaves no room for the NUL after len %zu", what,
                 buf->cap, buf->len);
    return;
  }
  if (memcmp(buf->data, want, want_len) != 0) {
    TEST_FAIL_AT(file, line,
                 "%s: data differs (set SILLYSHELL_DEBUG to see both)", what);
    return;
  }
  if (buf->data[buf->len] != '\0') {
    TEST_FAIL_AT(file, line, "%s: no NUL at data[len]", what);
  }
}

#define expect_strbuf(what, buf, want, want_len)                               \
  expect_strbuf_at(__FILE__, __LINE__, (what), (buf), (want), (want_len))

static void test_append_empty(void) {
  StrBuf buf = {0};

  if (append(&buf, "henlo", 5) == 0) {
    expect_strbuf("after append", &buf, "henlo", 5);
  }

  strbuf_free(&buf);
}

static void test_append_existing(void) {
  StrBuf buf = {0};

  if (append(&buf, "greetings", 9) == 0 && append(&buf, "henlo", 5) == 0) {
    expect_strbuf("after two appends", &buf, "greetingshenlo", 14);
  }

  strbuf_free(&buf);
}

static void test_append_takes_only_n_bytes(void) {
  StrBuf buf = {0};

  if (append(&buf, "hello world", 5) == 0) {
    expect_strbuf("first 5 bytes", &buf, "hello", 5);
  }

  strbuf_free(&buf);
}

static void test_append_zero_bytes(void) {
  StrBuf buf = {0};

  if (append(&buf, "", 0) == 0) {
    expect_strbuf("after empty append", &buf, "", 0);
  }
  if (append(&buf, "abc", 3) == 0 && append(&buf, "", 0) == 0) {
    expect_strbuf("empty append to non-empty", &buf, "abc", 3);
  }

  strbuf_free(&buf);
}

static void test_append_embedded_nul(void) {
  StrBuf buf = {0};

  if (append(&buf, "a\0b", 3) == 0 && append(&buf, "\0c", 2) == 0) {
    expect_strbuf("with NULs inside", &buf, "a\0b\0c", 5);
  }

  strbuf_free(&buf);
}

static void test_many_small_appends(void) {
  char want[600];
  StrBuf buf = {0};

  for (size_t i = 0; i < sizeof want; i++) {
    want[i] = (char)('a' + i % 26);
    if (strbuf_append(&buf, &want[i], 1) == -1) {
      TEST_FAIL("strbuf_append returned -1 at byte %zu", i);
      strbuf_free(&buf);
      return;
    }
  }
  expect_strbuf("after 600 one-byte appends", &buf, want, sizeof want);

  strbuf_free(&buf);
}

static void test_one_big_append(void) {
  char big[1000];
  char want[6 + sizeof big];
  StrBuf buf = {0};

  memset(big, 'x', sizeof big);
  memcpy(want, "start:", 6);
  memcpy(want + 6, big, sizeof big);

  if (append(&buf, "start:", 6) == 0 && append(&buf, big, sizeof big) == 0) {
    expect_strbuf("after big append", &buf, want, sizeof want);
  }

  strbuf_free(&buf);
}

static void test_clear_keeps_memory(void) {
  StrBuf buf = {0};

  if (append(&buf, "hello", 5) != 0) {
    strbuf_free(&buf);
    return;
  }

  char *data = buf.data;
  size_t cap = buf.cap;
  strbuf_clear(&buf);
  expect_strbuf("after clear", &buf, "", 0);
  if (buf.data != data || buf.cap != cap) {
    TEST_FAIL("strbuf_clear should keep data and cap for reuse");
  }

  if (append(&buf, "bye", 3) == 0) {
    expect_strbuf("append after clear", &buf, "bye", 3);
  }

  strbuf_free(&buf);
}

static void test_clear_never_used(void) {
  StrBuf buf = {0};

  strbuf_clear(&buf);
  debug_strbuf("after clear", &buf);
  if (buf.data != NULL || buf.len != 0 || buf.cap != 0) {
    TEST_FAIL("clearing an unused buffer should leave it all zero");
  }
}

static void test_free_resets_for_reuse(void) {
  StrBuf buf = {0};

  append(&buf, "hello", 5);
  strbuf_free(&buf);
  debug_strbuf("after free", &buf);
  if (buf.data != NULL || buf.len != 0 || buf.cap != 0) {
    TEST_FAIL("strbuf_free should leave data NULL and len, cap 0");
  }

  strbuf_free(&buf);
  if (append(&buf, "again", 5) == 0) {
    expect_strbuf("append after free", &buf, "again", 5);
  }

  strbuf_free(&buf);
}

static void test_append_refuses_overflow(void) {
  StrBuf buf = {.data = NULL, .len = SIZE_MAX - 5, .cap = 0};

  test_debugf("before: len=SIZE_MAX-5 cap=0\n");
  if (strbuf_append(&buf, "henlo", 5) != -1) {
    TEST_FAIL("an append past SIZE_MAX should return -1");
  }
  if (buf.data != NULL || buf.len != SIZE_MAX - 5 || buf.cap != 0) {
    TEST_FAIL("a refused append should leave the buffer unchanged");
  }
}

void run_strbuf_tests(void) {
  RUN_TEST(test_append_empty);
  RUN_TEST(test_append_existing);
  RUN_TEST(test_append_takes_only_n_bytes);
  RUN_TEST(test_append_zero_bytes);
  RUN_TEST(test_append_embedded_nul);
  RUN_TEST(test_many_small_appends);
  RUN_TEST(test_one_big_append);
  RUN_TEST(test_clear_keeps_memory);
  RUN_TEST(test_clear_never_used);
  RUN_TEST(test_free_resets_for_reuse);
  RUN_TEST(test_append_refuses_overflow);
}
