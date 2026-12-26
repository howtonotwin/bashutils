// Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
// SPDX-LicenseIdentifier: GPL-3.0-or-later
#pragma once
#include <ctype.h>
#include <fcntl.h>
#include <stdlib.h>

#define STRICT1(M, x) M(x)

#ifdef __STDC_DEFER_TS25755__
#include <stddefer.h>
#else
struct __defer_anchor { };
#define defer STRICT1(_DEFER, __COUNTER__)
#define _DEFER(U) \
  auto inline void __deferred_ ## U [[gnu::always_inline]]( \
    struct __defer_anchor*); \
  struct __defer_anchor __defer_anchor_ ## U \
    [[gnu::cleanup(__deferred_ ## U)]]; \
  auto inline void __deferred_ ## U [[gnu::always_inline]]( \
    struct __defer_anchor*)
#endif

static inline int strtofd(char const *str) {
  if(!isdigit(*str)) return -1;
  unsigned long parsed = strtoul(str, (char**)&str, 10);
  int fd = parsed;
  if(*str || fd < 0 || fd != parsed) return -1;
  return fd;
}
static inline int opendirat(int relfd, char const *path) {
  return openat(relfd, *path ? path : ".", O_PATH | O_DIRECTORY | O_CLOEXEC);
}
