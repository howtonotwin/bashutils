// Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
// SPDX-LicenseIdentifier: GPL-3.0-or-later
#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <bash/builtins.h>
#include <bash/shell.h>
#include <bash/builtins/common.h>

static char *fdtostr(
  char out[restrict static INT_BITS_STRLEN_BOUND(INT_WIDTH - 1)]
, int  in) {
  char   *rout  = out + INT_BITS_STRLEN_BOUND(INT_WIDTH - 1);
  size_t digits = 0;
  do {
    *--rout = '0' + in % 10;
    digits++;
  } while(in /= 10);
  return memmove(out, rout, digits) + digits;
}
static int pipe_builtin(WORD_LIST *list) {
  if(list) goto usage;

  int ends[2];
  if(pipe(ends)) {
    builtin_error("cannot create pipe: %s", strerror(errno));
    return EXECUTION_FAILURE;
  }

  char buf[2 * INT_BITS_STRLEN_BOUND(INT_WIDTH - 1) + 2], *out = buf;
  out = fdtostr(out, ends[0]);
  *out++ = ' ';
  out = fdtostr(out, ends[1]);
  *out++ = 0;
  SHELL_VAR *reply = builtin_bind_variable("REPLY", buf, 0);
  if(!reply || readonly_p(reply) || noassign_p(reply)) {
    builtin_error("cannot set REPLY");
    close(ends[1]);
    close(ends[0]);
    return EXECUTION_FAILURE;
  }
  return EXECUTION_SUCCESS;

usage:
  builtin_usage();
  return EX_USAGE;
}

static char const *const pipe_doc[] = {
  "Create a pipe, just like pipe(2).",
  "",
  "Create a pipe, as by pipe(2), and set the shell variable REPLY to a pair",
  "of file descriptors, first a file descriptor for reading from the pipe",
  "and then a file descriptor for writing. (The file descriptors are",
  "formatted into REPLY as decimal strings separated by a space.)",
  "",
  "It may be convenient to use this command in a ${|;} substitution:",
  "",
  "\tpipe=(${|pipe;})",
  "\techo words >&${pipe[1]}",
  "\texec {pipe[1]}>&-",
  "\tcat <&${pipe[0]}        # output: words",
  NULL
};

struct builtin pipe_struct = {
  "pipe",
  pipe_builtin,
  BUILTIN_ENABLED,
  (char* const*)pipe_doc,
  "pipe {no arguments}",
  0
};
