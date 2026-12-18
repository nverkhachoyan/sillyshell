#include "error.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char *shell_name = "sillyshell";

void sh_error(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);

  fprintf(stderr, "%s: ", shell_name);
  vfprintf(stderr, fmt, args);
  fprintf(stderr, "\n");

  va_end(args);
}

void sh_error_init(const char *argv0) {
  if (argv0 == NULL || argv0[0] == '\0')
    return;
  const char *slash = strrchr(argv0, '/');
  shell_name = slash ? slash + 1 : argv0;
}