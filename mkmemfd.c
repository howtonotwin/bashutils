// Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
// SPDX-LicenseIdentifier: GPL-3.0-or-later
#include <errno.h>
#include <sys/mman.h>

#include <bash/builtins.h>
#include <bash/shell.h>
#include <bash/builtins/common.h>

static int mkmemfd_builtin(WORD_LIST *list) {
  char const *name;
  if(!list) goto usage;
  name = list->word->word;
  list = list->next;

  if(list) goto usage;

  int memfd = memfd_create(name, 0);
  if(memfd == -1) {
    builtin_error("cannot create memfd: %s", strerror(errno));
    return EXECUTION_FAILURE;
  }

  SHELL_VAR *reply = builtin_bind_var_to_int("REPLY", memfd, 0);
  if(!reply || readonly_p(reply) || noassign_p(reply)) {
    builtin_error("cannot set REPLY");
    close(memfd);
    return EXECUTION_FAILURE;
  }
  return EXECUTION_SUCCESS;

usage:
  builtin_usage();
  return EX_USAGE;
}

static char const *const mkmemfd_doc[] = {
  "Create an anonymous in-memory file, just like memfd_create(2).",
  "",
  "Create an ephemeral file that does not belong to any filesystem in",
  "particular, existing only in memory (or swap), as by memfd_create(2). On",
  "success, this command exits with status 0 and sets the shell variable",
  "REPLY to a file descriptor referring to the new file. (The file",
  "descriptor is formatted as a decimal string.) On failure, the exit",
  "status is nonzero and an error message is sent to stderr.",
  "",
  "The returned file descriptor is opened O_RDWR, and is the only way to",
  "refer to the new file. Like any other file that is not linked into a",
  "directory, the file will be deleted once all open file descriptions",
  "referring to it are closed.",
  "",
  "It may be convenient to use this command in a ${|;} substitution:",
  "",
  "\tmemfd=${|mkmemfd name;}",
  "\techo words >&$memfd",
  "\tseek $memfd",
  "\tcat <&$memfd             # output: words",
  "",
  "New open file descriptions can be opened for the file by opening the",
  "magic symlink in /proc/self/fd (if procfs is mounted). The mandatory",
  "NAME argument will appear in the target of the link, for informative",
  "purposes. NAME otherwise has no effect. The flags argument of",
  "memfd_create(2) currently cannot be specified, so the new file will",
  "immediately have F_SEAL_SEAL (and no other seals).",
  NULL
};

struct builtin mkmemfd_struct = {
  "mkmemfd",
  mkmemfd_builtin,
  BUILTIN_ENABLED,
  (char *const*)mkmemfd_doc,
  "mkmemfd {name}",
  0
};
