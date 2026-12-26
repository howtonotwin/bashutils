// Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
// SPDX-LicenseIdentifier: GPL-3.0-or-later
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include <bash/builtins.h>
#include <bash/shell.h>
#include <bash/builtins/common.h>
#include <bash/builtins/bashgetopt.h>
#include <bash/builtins/builtext.h>

#include "util.h"

static int chdir_builtin(WORD_LIST *list) {
  int  relfd      = AT_FDCWD;
  bool pwd_errors = false;
  reset_internal_getopt();
getopts:
  while(true) switch(internal_getopt(list, "eu:")) {
  case 'e':
    pwd_errors = true;
    break;
  case 'u':
    relfd = strtofd(list_optarg);
    if(relfd == -1) {
      builtin_error("-u: bad file descriptor");
      return EX_USAGE;
    }
    break;
  case -1:
    break getopts;
  default:
    goto usage;
  }
  list = loptend;

  char const *newwd;
  if(list) {
    newwd = list->word->word;
    list = list->next;
  } else newwd = nullptr;

  if(list) goto usage;

  // `chdirat(int dirfd, const char *path)` does not exist, but it is what is
  // needed to get a consistent command interface. We must emulate it with a
  // `fchdir(openat(relfd, newwd))` two-step. (Note that an `fchdir`/`chdir`
  // sequence is a no-go: we must not strand the shell outside of the current
  // directory on failure.)
  const bool have_newwd = newwd && *newwd, have_relfd = relfd != AT_FDCWD;
  if(have_relfd) {
    int oldfd = relfd;
    if(relfd < 0) unreachable();
    if(have_newwd) relfd = openat(relfd, newwd, O_PATH | O_DIRECTORY);
    if(relfd == -1) {
      builtin_error("{%d}:%s: %s", oldfd, newwd, strerror(errno));
      return EXECUTION_FAILURE;
    }
    defer { if(have_newwd) close(relfd); }
    if(fchdir(relfd)) {
      if(have_newwd) {
        builtin_error("{%d}:%s: %s", oldfd, newwd, strerror(errno));
      } else builtin_error("fd %d: %s", relfd, strerror(errno));
      return EXECUTION_FAILURE;
    }
  } else if(have_newwd && chdir(newwd)) {
    builtin_error("%s: %s", newwd, strerror(errno));
    return EXECUTION_FAILURE;
  }
  // Bash tracks directory changes in several places, which we must update:
  // * The `PWD` variable.
  // * The `OLDPWD` variable.
  // * `the_current_working_directory`.
  // Bash's CWD handling is complicated enough that other builtins that modify
  // the CWD (pushd and popd, namely) call into cd to get things right. We can
  // do about the same. We, however, want to make sure cd recalculates
  // everything from a fresh `getcwd`. This we can actually do by setting
  // `the_current_working_directory = nullptr`.
  FREE(the_current_working_directory);
  the_current_working_directory = nullptr;
  {
    WORD_LIST *cd_args = nullptr;
    cd_args = add_string_to_list(".",  cd_args);
    if(pwd_errors) cd_args = add_string_to_list("-e", cd_args);
    cd_args = add_string_to_list("-P", cd_args);
    defer { dispose_words(cd_args); }
    return cd_builtin(cd_args);
  }

usage:
  builtin_usage();
  return EX_USAGE;
}

static char const *const chdir_doc[] = {
  "Set the current directory, just like chdir(2).",
  "",
  "Set the directory specified by the file descriptor RELFD and the path",
  "NEWWD as the current directory of the shell process. If NEWWD is",
  "relative, it is interpreted relative to RELFD when RELFD is specified",
  "(RELFD must refer to a directory) and to the current directory when",
  "RELFD is not specified. If NEWWD is absolute, it is interpreted without",
  "reference to RELFD. NEWWD may be unspecified or the empty string, in",
  "which case the target directory is taken to be RELFD, if specified, or",
  "the current directory (i.e., an empty or absent NEWWD acts mostly like .).",
  "",
  "None of the symlink shenanigans that cd(1) does by default are performed",
  "by this command. PWD is recalculated afresh as a side effect, even if no",
  "actual change of directory occurred. With -e, and only with -e, errors",
  "during the recalculation of PWD are reported in the exit status. (In",
  "other words, without RELFD, this command acts very much like cd -P.)",
  NULL
};

struct builtin chdir_struct = {
  "chdir",
  chdir_builtin,
  BUILTIN_ENABLED,
  (char *const*)chdir_doc,
  "chdir [-e] [-u relfd] [--] [newwd]",
  0
};
