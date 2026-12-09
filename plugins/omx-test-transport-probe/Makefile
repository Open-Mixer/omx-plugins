#!/usr/bin/make -f
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# omx-test-transport-probe, a TEST plugin (its declaration says "role": "test"): a CLAP face only, linked into
# libomxplugins.a by the top Makefile and installed by no target. Written by hand; tools/gen.mjs writes
# generated/omx_test_transport_probe_decl.h from the declaration.
#
#   make            build/omx-test-transport-probe.clap (for the oracle; never installed)
#   make test       the generated header is fresh, the oracle at every oracle rate
#                   (test/transport-probe-oracle.c), and its sabotage arms (test/sabotage.sh)

NAME       := omx-test-transport-probe
CLAP_ID    := org.openmixer.test-transport-probe
ROOT       := $(abspath ../..)
GEN        := generated
B          := build

PKG_CONFIG ?= pkg-config
ABI_CFLAGS := $(shell $(PKG_CONFIG) --cflags clap 2>/dev/null)
DSP_CFLAGS := $(shell $(PKG_CONFIG) --cflags omxdsp 2>/dev/null)

CC      ?= cc
CFLAGS  ?= -O2 -g
WARN    := -std=gnu11 -Wall -Wextra -Werror
# the tree's own path never reaches the binary (debug info, __FILE__): it is written as the path the debug sources are
# installed at, with no version, so one plugin built from the same sources is the same bytes wherever and in whichever
# release it was built, and a debugger finds its sources there (BUILDING.md; tools/test/reproducible-check.sh)
DEBUG_SRC := /usr/src/debug/omx-plugins
PLUGIN  := -fPIC -shared -Wl,-z,defs -fvisibility=hidden -ffile-prefix-map=$(ROOT)=$(DEBUG_SRC) -I$(GEN) -I.

all: $(B)/$(NAME).clap

$(B)/$(NAME).clap: omx_test_transport_probe_clap.c $(GEN)/omx_test_transport_probe_decl.h omx_test_transport_probe.h | $(B)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(PLUGIN) $(ABI_CFLAGS) -o $@ $< $(LDFLAGS) -lm

$(B)/transport-probe-oracle: test/transport-probe-oracle.c omx_test_transport_probe.h | $(B)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) -I. $(ABI_CFLAGS) $(DSP_CFLAGS) -o $@ $< -ldl -lm

$(B):
	@mkdir -p $@

check:
	node $(ROOT)/tools/gen.mjs --check $(CURDIR)

test: all check $(B)/transport-probe-oracle
	$(B)/transport-probe-oracle $(B)/$(NAME).clap
	CC="$(CC)" CFLAGS="$(CFLAGS) $(WARN)" PLUGIN="$(PLUGIN) $(ABI_CFLAGS)" sh test/sabotage.sh $(B)/sabotage $(B)/transport-probe-oracle

clean:
	rm -rf $(B)

# a test plugin's own oracle and sabotage are its whole check and run in `test`: nothing of it is left for the
# heavy set, so its `test-heavy` (which make test-heavy reaches in every plugin) does nothing
test-heavy: ;

.PHONY: all check test test-heavy clean
