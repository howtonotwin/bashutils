// Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
// SPDX-LicenseIdentifier: GPL-3.0-or-later
#include <errno.h>
#include <fcntl.h>

#include <bash/builtins.h>
#include <bash/shell.h>
#include <bash/builtins/common.h>
#include <bash/builtins/bashgetopt.h>

#include "util.h"

static int renameat_builtin(WORD_LIST *list) {
  unsigned mode = 0;
  int srcrel = AT_FDCWD, tgtrel = AT_FDCWD;
  int expected_usage_error = 0;

  reset_internal_getopt();
getopts:
  while(true) switch(internal_getopt(list, "xnS:T:")) {
  case 'x':
    if(mode & RENAME_NOREPLACE) {
      builtin_error("warning: -x and -n are incompatible");
      expected_usage_error = EINVAL;
    }
    mode |= RENAME_EXCHANGE;
    break;
  case 'n':
    if(mode & RENAME_EXCHANGE) {
      builtin_error("warning: -n and -x are incompatible");
      expected_usage_error = EINVAL;
    }
    mode |= RENAME_NOREPLACE;
    break;
  case 'S':
    srcrel = strtofd(list_optarg);
    if(srcrel == -1) {
      builtin_error("-S: bad file descriptor");
      return EX_USAGE;
    }
    break;
  case 'T':
    tgtrel = strtofd(list_optarg);
    if(tgtrel == -1) {
      builtin_error("-T: bad file descriptor");
      return EX_USAGE;
    }
    break;
  case -1:
    break getopts;
  default:
    goto usage;
  }
  list = loptend;

  if(!list) goto usage;
  char const *srcpth = list->word->word;
  if(!*srcpth) {
    builtin_error("warning: SRCPTH cannot be empty");
    expected_usage_error = EINVAL;
  }
  list = list->next;

  if(!list) goto usage;
  char const *tgtpth = list->word->word;
  if(!*tgtpth) {
    builtin_error("warning: TGTPTH cannot be empty");
    expected_usage_error = EINVAL;
  }
  list = list->next;

  if(list) goto usage;

  if(renameat2(srcrel, srcpth, tgtrel, tgtpth, mode)) {
    int error = errno;
    builtin_error("%s", strerror(errno));
    return error == expected_usage_error ? EX_USAGE : EXECUTION_FAILURE;
  }
  if(expected_usage_error) {
    builtin_error(
      "bug?: expected at least %s, but got no error at all"
    , strerrorname_np(expected_usage_error));
  }
  return EXECUTION_SUCCESS;

usage:
  builtin_usage();
  return EX_USAGE;
}

static char const *const renameat_doc[] = {
  "Replace a directory entry for a file, like mv(1) or renameat(2).",
  "",
  "Delete the directory entry specified by the file descriptor SRCREL and",
  "path SRCPTH and (re)create the directory entry specified by the file",
  "descriptor TGTREL and path TGTPTH, linking it to the same file as the",
  "removed source entry. On failure, and in a certain special case (see",
  "below), the source directory entry is not removed. Any existing",
  "directory entry at the target position is, by default, overwritten by",
  "this command. The action of this command on the target directory entry",
  "is always atomic. The overall action may not be atomic; e.g. both the",
  "source and updated target entries may be visible for some time, or the",
  "source may disappear before the target is updated.",
  "",
  "WARNING: the default behavior of renameat(2), and thus of this command,",
  "is nonsensical if the source and target directory entries are distinct",
  "entries that refer to the same file (i.e., if they are distinct hard",
  "links). In this case, POSIX specifies that the source entry is not",
  "removed, and there is not even an error. There is no general workaround",
  "for this irregularity. If concurrent (re)writers of the source entry can",
  "be excluded, a follow-up unlink may be the best solution.",
  "",
  "The -n (RENAME_NOREPLACE) flag causes this command to fail when the",
  "target directory entry already exists. The -x (RENAME_EXCHANGE) flag",
  "causes this command to (atomically) exchange the source and target",
  "directory entries, which must both exist. -n and -x cannot be combined.",
  "",
  "When the target entry already exists and refers to a directory, the",
  "basename of SRCPTH is *not* appended to TGTPTH. This is unlike mv(1).",
  "Usually, the OS prohibits overwriting a directory entry that refers to a",
  "directory, and this command will simply fail and report the error from",
  "the OS in that case. However, such a target can be overwritten if the",
  "linked-to directory is empty. (To achieve the same with mv(1), one would",
  "need the GNU -T flag.)",
  "",
  "If SRCPTH is a relative path, it is interpreted relative to SRCREL when",
  "SRCREL is specified and relative to the current directory when SRCREL is",
  "not specified. If SRCPTH is an absolute path, it is interpreted without",
  "reference to SRCREL.",
  "",
  "Similarly, if TGTPTH is a relative path, it is interpreted relative to",
  "TGTREL when TGTREL is specified and relative to the current directory",
  "when TGTREL is not specified. If TGTPTH is an absolute path, it is",
  "interpreted without reference to TGTREL.",
  NULL
};

struct builtin renameat_struct = {
  "renameat",
  renameat_builtin,
  BUILTIN_ENABLED,
  (char *const*)renameat_doc,
  "renameat [-n|-x] [-S srcrel] [-T tgtrel] [--] {srcpth} {tgtpth}",
  0
};
