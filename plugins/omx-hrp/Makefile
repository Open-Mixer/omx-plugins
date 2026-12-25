#!/usr/bin/make -f
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# omx-hrp as a CLAP and an LV2 effect (spec 7.7, 7.13, 7.16): the harmonic resonance processor's face, hand-written C over omx-dsp's live
# shell (omx_hrp_lv2.h) because the generated faces (lib/omx_lv2_face.c) have no worker. Its descriptor, panel
# and TTLs are written by tools/live-faces.mjs (`make -C ../.. live-faces` holds them fresh and equal to the C enum).
#
#   make            build/omx-hrp.clap and build/omx-hrp.lv2/ (omx-hrp.so, the TTLs)
#   make test       the report/live-set oracle
#   make install    DESTDIR/PREFIX/LIBDIR/CLAPDIR: $(CLAPDIR)/omx-hrp.clap, $(LIBDIR)/lv2/omx-hrp.lv2/
#
# Build deps: omx-dsp (pkg-config omx-dsp), omx-clap and clap (the CLAP face), lv2.

NAME       := omx-hrp
URI        := urn:openmixer:hrp
CLAP_ID    := org.openmixer.hrp
ROOT       := $(abspath ../..)
GEN        := generated
B          := build
BUNDLE     := $(B)/$(NAME).lv2

PKG_CONFIG ?= pkg-config
ifeq ($(shell $(PKG_CONFIG) --exists omx-dsp && echo y),)
$(error omx-dsp is not installed: install omx-dsp-devel or libomxdsp-dev from the channel (BUILDING.md))
endif

CC         ?= cc
CFLAGS     ?= -O2 -g
WARN       := -std=gnu11 -Wall -Wextra -Werror
DSP_CFLAGS := $(shell $(PKG_CONFIG) --cflags omx-dsp)
DSP_LIBS   := $(shell $(PKG_CONFIG) --libs omx-dsp)
LV2_CFLAGS := $(shell $(PKG_CONFIG) --cflags lv2 2>/dev/null)
ABI_CFLAGS := $(shell $(PKG_CONFIG) --cflags omx-clap clap 2>/dev/null)
# the tree's own path never reaches the binary, as in every generated plugin (tools/test/reproducible-check.sh)
# NDEBUG: the audio thread's own conditions (OMXC_RT_PRE, OMXC_RT_POST) are checked where a test compiles a face itself,
# without NDEBUG, and never in what ships: a false one would print and abort the host from the audio thread
PLUGIN     := -DNDEBUG -fPIC -shared -Wl,-z,defs -fvisibility=hidden -ffile-prefix-map=$(ROOT)=.

PREFIX  ?= /usr
LIBDIR  ?= $(PREFIX)/lib
# the path the CLAP specification gives Linux distributions, on every distribution and architecture
CLAPDIR ?= $(PREFIX)/lib/clap
TTL_SRCS := $(wildcard $(GEN)/$(NAME).lv2/*.ttl)

all: $(B)/$(NAME).clap $(BUNDLE)/$(NAME).so $(BUNDLE)/manifest.ttl

# The CLAP face: this plugin's shell behind the face the live-shell plugins share (lib/omx_live_clap_face.c), its
# parameter table generated/hrp_face.h (tools/live-faces.mjs).
LIVE_CLAP := $(ROOT)/lib/omx_live_clap_face.c $(ROOT)/include/omx-plugins/live_clap_face.h $(ROOT)/include/omx-plugins/live_face.h $(ROOT)/include/omx-plugins/clap_rows.h $(ROOT)/include/omx-plugins/number_text.h $(GEN)/hrp_face.h
$(B)/$(NAME).clap: omx_hrp_clap.c $(LIVE_CLAP) | $(B)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(PLUGIN) -I$(GEN) -I$(ROOT)/include $(DSP_CFLAGS) $(ABI_CFLAGS) -o $@ $(filter %.c,$^) $(LDFLAGS) $(DSP_LIBS) -lm

$(BUNDLE)/$(NAME).so: omx_hrp_lv2.c | $(B)
	@mkdir -p $(BUNDLE)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(PLUGIN) $(DSP_CFLAGS) $(LV2_CFLAGS) -o $@ $< $(LDFLAGS) $(DSP_LIBS) -lm

# The bundle's text is generated and committed (tools/live-faces.mjs); the build copies it beside the binary.
$(BUNDLE)/manifest.ttl: $(TTL_SRCS) | $(B)
	@mkdir -p $(BUNDLE)
	cp $(TTL_SRCS) $(BUNDLE)/

$(B):
	@mkdir -p $@

$(B)/hrp_report_matches_live_set.test: test/hrp_report_matches_live_set.test.c omx_hrp_lv2.c | $(B)
	$(CC) $(CFLAGS) $(WARN) $(DSP_CFLAGS) $(LV2_CFLAGS) omx_hrp_lv2.c test/hrp_report_matches_live_set.test.c \
		$(DSP_LIBS) -lm -o $@

$(B)/hrp_drawn_curve_oracle.test: test/hrp_drawn_curve_oracle.test.c omx_hrp_lv2.c | $(B)
	$(CC) $(CFLAGS) $(WARN) $(DSP_CFLAGS) $(LV2_CFLAGS) omx_hrp_lv2.c test/hrp_drawn_curve_oracle.test.c \
		$(DSP_LIBS) -lm -o $@

# The oracle: the report ports equal the live set, adopted through the real work_response() callback.
# The drawn curve: within 0.5 dB of the measured response at 48, 96 and 192 kHz, with a sabotage arm.
test: all round-trip $(B)/hrp_report_matches_live_set.test $(B)/hrp_drawn_curve_oracle.test
	./$(B)/hrp_report_matches_live_set.test
	./$(B)/hrp_drawn_curve_oracle.test
	./$(B)/hrp_drawn_curve_oracle.test --self-test

# the top Makefile's `test-heavy` runs every plugin's (tools/test/test-split.json). An LV2-only face has no CLAP
# binary for host-check.sh, so its heavy set is its oracles over the built bundle: the measured-response one at 48
# and 96 kHz with its sabotage arms, and the report/live-set one. `test` keeps running them too (the package %check).
test-heavy: all round-trip $(B)/hrp_report_matches_live_set.test $(B)/hrp_drawn_curve_oracle.test
	./$(B)/hrp_report_matches_live_set.test
	./$(B)/hrp_drawn_curve_oracle.test
	./$(B)/hrp_drawn_curve_oracle.test --self-test

# The job, round trip (tools/test/live-faces-round-trip.c): the fault this corrector exists for played through both
# built faces as hosts drive them (lilv and its worker; dlopen and on_main_thread), at 48, 96 and 192 kHz: the fault
# down at least 2 dB with a band on, the LV2 and the CLAP output byte-identical, report mode bit-exact; and the
# sabotage arm, a CLAP host that never calls on_main_thread, must be red.
LIVE_HOST := $(B)/live-faces-round-trip
$(LIVE_HOST): $(ROOT)/tools/test/live-faces-round-trip.c | $(B)
	$(CC) $(CFLAGS) $(WARN) $(ABI_CFLAGS) $(LV2_CFLAGS) $(shell $(PKG_CONFIG) --cflags lilv-0) -o $@ $< $(shell $(PKG_CONFIG) --libs lilv-0) -ldl -lm
round-trip: all $(LIVE_HOST)
	@for r in 48000 96000 192000; do \
	  a="--kind hrp --rate $$r --seconds 19 --set amount=1 --lv2 $(BUNDLE) --clap $(B)/$(NAME).clap"; \
	  $(LIVE_HOST) $$a --expect-cut 2 --expect-same || exit 1; \
	  $(LIVE_HOST) $$a --set mode=1 --expect-pass --expect-same >/dev/null || { echo "RED hrp report mode at $$r"; exit 1; }; \
	  if $(LIVE_HOST) $$a --no-worker clap --expect-cut 2 >/dev/null; then echo "RED hrp sabotage (no on_main_thread) stayed green at $$r"; exit 1; fi; \
	done; echo "GREEN hrp round trip: 48, 96, 192 kHz, report bit-exact, the no-worker sabotage red"

install: all
	mkdir -p $(DESTDIR)$(LIBDIR)/lv2 $(DESTDIR)$(CLAPDIR)
	install -m755 $(B)/$(NAME).clap $(DESTDIR)$(CLAPDIR)/
	cp -r $(BUNDLE) $(DESTDIR)$(LIBDIR)/lv2/

clean:
	rm -rf $(B)

.PHONY: all test test-heavy round-trip install clean
