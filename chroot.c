// Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
// SPDX-LicenseIdentifier: GPL-3.0-or-later
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>

#include <bash/builtins.h>
#include <bash/shell.h>
#include <bash/builtins/common.h>
#include <bash/builtins/bashgetopt.h>

#include "util.h"

static int local_fchroot(int fd, unsigned flags) {
#ifdef __NR_fchroot
  return syscall(__NR_fchroot, (unsigned long)fd, (unsigned long)flags);
#else
  errno = ENOSYS;
  return -1;
#endif
}

static int chroot_builtin(WORD_LIST *list) {
  int relfd = AT_FDCWD;
  reset_internal_getopt();
getopts:
  while(true) switch(internal_getopt(list, "u:")) {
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

  char const *newrd;
  if(list) {
    newrd = list->word->word;
    list = list->next;
  } else newrd = nullptr;

  if(list) goto usage;

  // `chrootat(int dirfd, const char *path)` does not exist, but it is what is
  // needed to get a consistent command interface. We must emulate it with a
  // `fchroot(openat(relfd, newwd))` two-step. (`fchroot`/`chroot` is even more
  // of a no-go than with `chdir`!). Also, `fchroot(AT_FDCWD)` doesn't work,
  // which seems a little odd, but whatever.
  const bool have_newrd = newrd && *newrd, have_relfd = relfd != AT_FDCWD;
  if(have_relfd) {
    int oldfd = relfd;
    if(relfd < 0) unreachable();
    if(have_newrd) relfd = openat(relfd, newrd, O_PATH | O_DIRECTORY);
    if(relfd == -1) {
      builtin_error("{%d}:%s: %s", oldfd, newrd, strerror(errno));
      return EXECUTION_FAILURE;
    }
    defer { if(have_newrd) close(relfd); }
    if(local_fchroot(relfd, 0)) {
      if(have_newrd) {
        builtin_error("{%d}:%s: %s", oldfd, newrd, strerror(errno));
      } else builtin_error("fd %d: %s", relfd, strerror(errno));
      return EXECUTION_FAILURE;
    }
  } else if(chroot(newrd = have_newrd ? newrd : ".")) {
    builtin_error("%s: %s", newrd, strerror(errno));
    return EXECUTION_FAILURE;
  }
  return EXECUTION_SUCCESS;

usage:
  builtin_usage();
  return EX_USAGE;
}

static char const *const chroot_doc[] = {
  "Set the current root directory, just like chroot(2).",
  "",
  "Set the directory specified by the file descriptor RELFD and the path",
  "NEWRD as the root directory of the shell process. If NEWRD is relative,",
  "it is interpreted relative to RELFD when RELFD is specified (RELFD must",
  "refer to a directory) and to the current directory when RELFD is not",
  "specified. If NEWRD is absolute, it is interpreted without reference to",
  "RELFD. NEWRD may be unspecified or the empty string, in which case the",
  "target directory is taken to be RELFD, if specified, or the current",
  "directory (i.e., an empty or absent NEWRD acts mostly like .).",
  "",
  "The -u flag calls for the use of fchroot(2), which is extremely new",
  "(Linux ≥7.3) and thus may fail with ENOSYS (Function not implemented).",
  // TODO
  "Fancy \"file descriptors\" such as FD_FAILFS_ROOT cannot (yet) be",
  "specified, either.",
  NULL
};

struct builtin chroot_struct = {
  "chroot",
  chroot_builtin,
  BUILTIN_ENABLED,
  (char *const*)chroot_doc,
  "chroot [-u relfd] [--] [newrd]",
  0
};
