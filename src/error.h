#ifndef SH_ERROR_H
#define SH_ERROR_H

/* Print "basename: <message>\n" to stderr. */
void sh_error(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void sh_error_init(const char *argv0);

#endif