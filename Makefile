# Copyright 2026 Rasheeq Azad <rasheeqazad@howtonotwin.net>
# SPDX-LicenseIdentifier: GPL-3.0-or-later
PKG_CONFIG ?= pkg-config
PREFIX     ?= $(EXEC_PREFIX.bash)
# $(*.%) variables come from %.make, generated and included below

override CFLAGS.deps   =
override CPPFLAGS.deps =
override LDFLAGS.deps  =
override LIBS.deps     =
define DRIVE.c
$(CC) $(CFLAGS.deps) -std=c2y -g3 -O2 -Wall $(CFLAGS) \$ 
	  $(CPPFLAGS.deps) -Iinclude -DNDEBUG -D_GNU_SOURCE $(CPPFLAGS) \$ 
	 
endef
COMPILE.c = $(DRIVE.c) -c
LINK.c    = $(DRIVE.c) $(LDFLAGS.deps) $(LDFLAGS)

ALL_PLUGINS := \
  capset chdir chroot fsync lnat mkmemfd open pipe \
  renameat scriptlocal seek unlink
ALL_DEPS    := bash libcap

.PHONY: all clean install
all: $(addprefix plugins/,$(ALL_PLUGINS))
clean:
	rm -vf $(ALL_DEPS:=.make)
	rm -rf include/bash
	rm -rvf *.o plugins
install: all
	install -Dt $(DESTDIR)$(PREFIX)/lib/bash plugins/*

%.make: %.make.sh
	PKG_CONFIG=$(PKG_CONFIG) ./$<
include $(ALL_DEPS:=.make)

plugins/%: %.c
	@mkdir -p $(@D)
	exec $(LINK.c) $(filter %.c %.o,$+) $(LIBS.deps) $(LDLIBS) -o $@
plugins/scriptlocal: unused.o
$(addprefix plugins/,$(ALL_PLUGINS)): CFLAGS.deps   += $(CFLAGS.bash)
$(addprefix plugins/,$(ALL_PLUGINS)): CPPFLAGS.deps += $(CPPFLAGS.bash)
$(addprefix plugins/,$(ALL_PLUGINS)): LDFLAGS.deps  += $(LDFLAGS.bash)
$(addprefix plugins/,$(ALL_PLUGINS)): LIBS.deps     += $(LIBS.bash)
plugins/capset:                       CFLAGS.deps   += $(CFLAGS.libcap)
plugins/capset:                       CPPFLAGS.deps += $(CPPFLAGS.libcap)
plugins/capset:                       LDFLAGS.deps  += $(LDFLAGS.libcap)
plugins/capset:                       LIBS.deps     += $(LIBS.libcap)

# bash's include files are set up stupidly and the .pc file insists on infecting
# us with it (by -Iing every include/bash/**/ directory)
# Reject this by patching the headers
bash_headers := $(patsubst ./%,%,$(patsubst $(includedir.bash)/bash/%,%,$\
  $(foreach sub,. builtins include,$\
    $(wildcard $(includedir.bash)/bash/$(sub)/*.h))))
bash-headers.sed:
	$(file  >$@, /^#include/{)
	$(foreach header,$(bash_headers), \
	  $(file >>$@,  s|["<]$(notdir $(header))[">]|<bash/$(header)>|))
	$(file >>$@,})
include/bash/%.h: bash-headers.sed
	$(if $(wildcard $(@D)),,@mkdir -pv $(@D))
	exec sed -f bash-headers.sed <$(includedir.bash)/bash/$*.h >$@
  $(patsubst %.c,plugins/%,$(wildcard *.c)) \
  $(patsubst %.c,%.o,$(wildcard *.c)) \
: $(addprefix include/bash/,$(bash_headers)) $(wildcard *.h)
.INTERMEDIATE: bash-headers.sed
