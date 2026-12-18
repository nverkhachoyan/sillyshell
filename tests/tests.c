#include "tests.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

int test_failures = 0;

static int test_debug_enabled(void) {
  static int enabled = -1;

  if (enabled == -1) {
    enabled = getenv("SILLYSHELL_DEBUG") != NULL;
  }
  return enabled;
}

void test_debugf(const char *fmt, ...) {
  if (!test_debug_enabled()) {
    return;
  }

  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
}

void test_debug_bytes(const char *label, const char *s, size_t n) {
  if (!test_debug_enabled()) {
    return;
  }

  fprintf(stderr, "%s: ", label);
  if (s == NULL) {
    fprintf(stderr, "NULL\n");
    return;
  }

  fputc('"', stderr);
  for (size_t i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    switch (c) {
    case '\n':
      fputs("\\n", stderr);
      break;
    case '\t':
      fputs("\\t", stderr);
      break;
    case '\\':
      fputs("\\\\", stderr);
      break;
    case '"':
      fputs("\\\"", stderr);
      break;
    case '\0':
      fputs("\\0", stderr);
      break;
    default:
      if (isprint(c)) {
        fputc(c, stderr);
      } else {
        fprintf(stderr, "\\x%02x", c);
      }
    }
  }
  fprintf(stderr, "\" (%zu bytes)\n", n);
}

typedef struct {
  const char *name;
  void (*run)(void);
} Suite;

static const Suite suites[] = {
    {"strbuf", run_strbuf_tests},
    {"tokenizer", run_tokenizer_tests},
};

int main(void) {
  for (size_t i = 0; i < sizeof suites / sizeof suites[0]; i++) {
    test_debugf("##### suite %s #####\n\n", suites[i].name);
    int before = test_failures;
    suites[i].run();
    int n = test_failures - before;
    if (n == 0) {
      printf("%s: all tests passed\n", suites[i].name);
    } else {
      fprintf(stderr, "%s: %d test(s) failed\n", suites[i].name, n);
    }
  }

  if (test_failures > 0) {
    fprintf(stderr, "%d test(s) failed in total\n", test_failures);
    return EXIT_FAILURE;
  }
  printf("all tests passed\n");
  return EXIT_SUCCESS;
}
