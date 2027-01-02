# SPDX-License-Identifier: MIT
CC ?= cc
AR ?= ar
PREFIX ?= /usr
LIBDIR ?= $(PREFIX)/lib
INCLUDEDIR ?= $(PREFIX)/include
PKGCONFIGDIR ?= $(LIBDIR)/pkgconfig
BUILD_DIR ?= build
VERSION := 0.1.0-alpha.1
ABI_VERSION := 0.1.0
SOVERSION := 0
TARGET_MACHINE := $(shell $(CC) -dumpmachine 2>/dev/null)
ifneq ($(filter aarch64%,$(TARGET_MACHINE)),)
ARCH_CFLAGS := -march=armv8-a -mtune=generic -mbranch-protection=standard
ARCH_LDFLAGS := -Wl,-z,max-page-size=65536
else
ARCH_CFLAGS := -march=x86-64 -mtune=generic
ARCH_LDFLAGS :=
endif
CPPFLAGS ?= -D_FORTIFY_SOURCE=3
CFLAGS ?= -O2 -g -std=c11 -Wall -Wextra -Wpedantic -Werror -fstack-protector-strong -fPIC $(ARCH_CFLAGS)
LDFLAGS ?= -Wl,-z,relro,-z,now $(ARCH_LDFLAGS)

SHARED := $(BUILD_DIR)/libsynapse-core.so.$(ABI_VERSION)
STATIC := $(BUILD_DIR)/libsynapse-core.a
OBJECT := $(BUILD_DIR)/core.o
TEST := $(BUILD_DIR)/test-core
PC := $(BUILD_DIR)/synapse-core.pc

.PHONY: all clean test install
all: $(SHARED) $(STATIC) $(PC)

$(BUILD_DIR):
	install -d -m 0755 "$@"

$(OBJECT): src/core.c include/synapse/core.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -c -o "$@" src/core.c

$(SHARED): $(OBJECT)
	$(CC) -shared -Wl,-soname,libsynapse-core.so.$(SOVERSION) -o "$@" $(OBJECT) $(LDFLAGS)
	ln -sfn "libsynapse-core.so.$(ABI_VERSION)" "$(BUILD_DIR)/libsynapse-core.so.$(SOVERSION)"
	ln -sfn "libsynapse-core.so.$(SOVERSION)" "$(BUILD_DIR)/libsynapse-core.so"

$(STATIC): $(OBJECT)
	$(AR) rcs "$@" $(OBJECT)

$(PC): pkgconfig/synapse-core.pc.in | $(BUILD_DIR)
	sed -e 's|@PREFIX@|$(PREFIX)|g' -e 's|@LIBDIR@|$(LIBDIR)|g' \
	    -e 's|@INCLUDEDIR@|$(INCLUDEDIR)|g' -e 's|@VERSION@|$(VERSION)|g' \
	    "$<" >"$@"

$(TEST): tests/test_core.c $(SHARED)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -o "$@" tests/test_core.c \
		-L"$(BUILD_DIR)" -lsynapse-core -Wl,-rpath,'$$ORIGIN' $(LDFLAGS)

test: $(TEST)
	"$(TEST)"

install: all
	install -d -m 0755 "$(DESTDIR)$(LIBDIR)" "$(DESTDIR)$(INCLUDEDIR)/synapse" "$(DESTDIR)$(PKGCONFIGDIR)"
	install -m 0755 "$(SHARED)" "$(DESTDIR)$(LIBDIR)/libsynapse-core.so.$(ABI_VERSION)"
	ln -sfn "libsynapse-core.so.$(ABI_VERSION)" "$(DESTDIR)$(LIBDIR)/libsynapse-core.so.$(SOVERSION)"
	ln -sfn "libsynapse-core.so.$(SOVERSION)" "$(DESTDIR)$(LIBDIR)/libsynapse-core.so"
	install -m 0644 "$(STATIC)" "$(DESTDIR)$(LIBDIR)/libsynapse-core.a"
	install -m 0644 include/synapse/core.h "$(DESTDIR)$(INCLUDEDIR)/synapse/core.h"
	install -m 0644 "$(PC)" "$(DESTDIR)$(PKGCONFIGDIR)/synapse-core.pc"

clean:
	rm -rf "$(BUILD_DIR)"
