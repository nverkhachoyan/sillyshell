#ifndef SILLYSHELL_TESTS_H
#define SILLYSHELL_TESTS_H

#include <stddef.h>
#include <stdio.h>

extern int test_failures;

void run_strbuf_tests(void);
void run_tokenizer_tests(void);

void test_debugf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void test_debug_bytes(const char *label, const char *s, size_t n);

#define TEST_FAIL_AT(file, line, ...)                                          \
  do {                                                                         \
    fprintf(stderr, "FAIL %s:%d: ", (file), (line));                           \
    fprintf(stderr, __VA_ARGS__);                                              \
    fputc('\n', stderr);                                                       \
    test_failures++;                                                           \
  } while (0)

#define TEST_FAIL(...) TEST_FAIL_AT(__FILE__, __LINE__, __VA_ARGS__)

#define RUN_TEST(fn)                                                           \
  do {                                                                         \
    int failures_before_ = test_failures;                                      \
    test_debugf("=== RUN  %s\n", #fn);                                         \
    fn();                                                                      \
    test_debugf("--- %s %s\n\n",                                               \
                test_failures == failures_before_ ? "PASS" : "FAIL", #fn);     \
  } while (0)

#endif
