# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# Top-level build: every plugin under plugins/<name>/ has its own Makefile with `all`, `test`,
# `install` and `clean`.
#
#   make            build every plugin
#   make test       the fast set (what the package builds run): declaration checks, in-process probes, hints, manual;
#                   every part runs whatever an earlier part answered (the fast checks with -k, every plugin, each step)
#   make test-heavy the built plugins through a host: oracles, host-check.sh, the round trip, the curve proof; CI runs
#                   it on every pull request in slices (OMX_HEAVY_SHARD=i/n); tools/test/test-split.json lists both
#   make units      the declared units' contract codes (tools/param-contract.mjs) are omx-clap's header's
#                   (OMX_PARAM_CONTRACT_UNITS, omx-clap/param_units.h), its vendor block is dbfs, dbu, ratio, lufs, a unit
#                   changed on either side red (tools/test/param-units-check.mjs)
#   make lv2-units  every unit a declaration uses has an LV2 unit, and every port states the unit it declares
#                   (tools/test/lv2-units-check.mjs, with its sabotage arms; part of `make test`)
#   make lv2-maintainer  every generated TTL gives its doap:maintainer a foaf:homepage (tools/test/lv2-maintainer-check.mjs; part of `make test`)
#   make no-modgui  omx-plugins ships no generated MOD GUI: no tracked MOD GUI file, no manifest pointing at one, no build step that
#                   writes or checks one (tools/test/no-modgui-check.mjs; part of `make test`); a host generates it (omx-modgui-sync)
#   make format-tables  the generators read plugin-hostd's installed format tables backwards (tools/format-tables.mjs):
#                   the units, the 169 lv2:designation lines and the ratio unit, the CLAP modules from the descriptors'
#                   groups (tools/test/format-tables-test.mjs, with its sabotage arms; part of `make test`)
#   make round-trip  every described plugin generated, both faces built and scanned back by plugin-hostd-probe describe,
#                   compared with its authored descriptor word by word: equal, lost <format> <word> or differs
#                   (tools/round-trip.{sh,mjs}, with its two sabotage arms; by hand with plugin-hostd installed)
#   make curve-proof  every display a declaration marks `basis: exact` is measured: omx-comp's transfer curve and
#                   omx-eq8/16/32's EQ response at three settings each, at 48 and 96 kHz, the curve omx-dsp's
#                   omx_curve_points draws over the description's roles against the plugin's static response through
#                   libomx-clap (a level sweep, a sine sweep), within 0.5 dB at every point; a display marked exact and
#                   not measured, or measured and not marked, refused (tools/test/curve-proof.{mjs,c}, with its
#                   sabotage arms; part of `make test-heavy`, in its first slice)
#   make contract-union  parallel make targets render omx-contract's union into private directories and read it whole
#                   (tools/test/contract-union-race-test.mjs; part of `make test` and `make test-faces`)
#   make face-header  include/omx-plugins/face_ids.h is contract/plugin-face.json's render, byte for byte with the omx-contract
#                   command (tools/test/face-header-check.mjs; part of `make test`)
#   make face-ids   the host's bypass and LV2 enabled and latency sit at the permanent ids of contract/plugin-face.json (OMX_PLUGIN_FACE_IDS), none
#                   moved by an appended parameter (tools/test/face-ids-test.mjs, with its self-test; part of `make test`)
#   make probe-checks  clap-params-check, panel-check, clap-ext-check and port-groups-check each fail on a built face that is wrong,
#                   one change at a time (tools/test/probe-checks-selftest.mjs; part of `make test`)
#   make eq-probe-race  parallel make targets each build build/eq-default-probe privately and run it whole
#                   (tools/test/eq-probe-race-test.mjs; part of `make test` and `make test-faces`)
#   make own-units   a plugin's own units (its declaration's `units` block) flow to every face as a standard unit does, and
#                   an own name that is PARAM_UNITS', or a parameter naming an undeclared unit, is refused
#                   (Open-Mixer/omx-plugins#172; tools/test/own-units-test.mjs; part of `make test`)
#   make param-tie   every by-reference parameter's symbol is its control's words or says its `control`: swapped refs are refused
#                   (Open-Mixer/omx-plugins#58; tools/test/param-tie-test.mjs; part of `make test`)
#   make summary-numbers  a plugin summary reads its numbers from the declaration: none types a limit or default of its parameters,
#                   and a moved contract moves the catalogue row (Open-Mixer/omx-plugins#174; tools/test/summary-numbers-test.mjs; part of `make test`)
#   make phaser-depth  omx-phaser's generated panel publishes its depth role on depthOct, in octaves (Open-Mixer/omx-plugins#232;
#                   tools/test/phaser-depth-role-test.mjs and its --self-test; part of `make test`)
#   make strip-visible-when  omx-strip's panel follows its band count: at eqBands 4 bands 1..4 are shown and 5..32
#                   hidden, and no page holds a hidden band (tools/test/strip-visible-when-test.mjs; part of `make test`)
#   make strip-pages-follow  omx-strip's CLAP remote-control pages follow Bands: 4, 32, 9 and 4 bands read back through the
#                   extension from the built face, the host told by changed() (tools/test/strip-pages-follow-test.mjs; part of `make test`)
#   make band-groups  omx-eq8's generated descriptor and TTL hold one LV2 port group per band, Band 1 ... Band 8 in band
#                   order, each its five controls (tools/test/eq8-band-groups-test.mjs; part of `make test`)
#                   and every plugin whose model repeats a band of several controls holds one port group per band in
#                   its generated TTL, read by serdi, each group its lv2:symbol, lv2:name and rdfs:label: omx-eq8, 16
#                   and 32, omx-dyneq, omx-multiband, and omx-strip's EQ 1 ... EQ 32
#                   (tools/test/band-port-groups-check.mjs, with its sabotage arms)
#   make live-faces  omx-fbs and omx-hrp as effects (spec 7.7): descriptor, panel and TTLs are what tools/live-faces.mjs writes, the
#                   port table is the C face's enum, omx-panel draws one exact eq_response with a mark per band and drags none
#                   (tools/test/live-faces-test.mjs, with its sabotage arms; part of `make test`)
#   make geq-widgets  omx-geq declares the fader for its 31 bands, and its panel description and generated header serve them
#                   (tools/test/geq-widgets-test.mjs; part of `make test`)
#   make families   every effect serves the panel family it is, every role it binds published; the ones no family fits wait
#                   named (tools/test/families-test.mjs; part of `make test`)
#   make decl-schema-panel-ref  the declaration schema reaches omx-panel's definitions by panel.schema.json's name, under an
#                   omx-panel whose schema prints another $id (tools/test/decl-schema-panel-ref-test.mjs; part of `make test`)
#   make hints      no LV2 face lost a port hint: tools/port-hints.mjs against each declaration's `portHints` pin
#   make perturb-contract OMX_CONTRACT_INC=<dir>  every plugin's test-heavy built against <dir> (omx-contract/ and
#                   omx-dsp/definitions.h compiled before the installed headers): green when the plugins follow a
#                   moved declaration, red naming each one that restates a value (tools/test/perturb-contract.sh, with its
#                   --self-test; nightly, by openmixer's declaration-perturbation-nightly.sh, never in make test)
#   make manual     each declaration's manual follows omx-contract: a travel moved in a copy of the release moves
#                   the catalogue section's range and default (tools/test/manual-perturb.mjs)
#   make params-doc  write docs/plugins/: one page of every parameter for each plugin and the index (tools/params-doc.mjs, from the declarations)
#   make check-params-doc  the committed pages are what the declarations generate, and say what the generated TTLs say (tools/test/params-doc-test.mjs); run by CI beside `node tools/gen.mjs --check`
#   make reproducible  every plugin built twice at two paths is the same bytes, so an unchanged plugin keeps its SHA-256 and
#                      its qualification (tools/test/reproducible-check.sh, with its --self-test); run by CI beside `make test`
#   make gen-content   gen --check holds content, never the omx-dsp release a link was read at (tools/test/gen-content-check.mjs; part of `make test`)
#   make panel-copies  no tracked file is a film strip or a fixture omx-panel renders or ships: `omx-panel copies`
#                      over the tree, with its --self-test; run by CI beside `make test`
#   make recipe-test   the repository's own checks, run by CI beside `make test`:
#     make completeness  every plugin against recipes/plugin.recipe.json, each gap naming its wizard step;
#                        a gap not in recipes/completeness-debt.json fails, and so does a paid debt entry
#     make selftest      the recipe's checkers, wizard and commit protocol, each sabotaged (needs git)
#   make meter-held  a built face (omx-comp) keeps a 10 ms burst of level, gain reduction and clip until the host reads it, at
#                   every oracle rate and quantum, and each sabotage of the ring goes red (tools/meter-held-check.sh; part of
#                   `make test`); `make meter-rows` holds the generator's held and clip words, and `make meter-words`
#                   (part of `make test`) the descriptors' held, clip and measurement (omx-contract's descriptorMeter)
#   make meter-law  every shipped plugin with a meter shows what docs/meters.md rules, on drawn blocks with bad samples among
#                   them, and three planted faults go red (tools/test/meter-law.c; part of `make test`)
#   make number-text  a state, a preset and a typed value hold the same numbers in a host whose language has a decimal
#                   comma, for every shipped plugin, and five planted faults go red (tools/test/number-text.c; part of
#                   `make test`)
#   make meters-abi  the clap.meters/1 header omx-clap installs has the id, enums, sizeof and offsetof the
#                    plugins are built for (tools/test/meters-abi-test.c, compile and run; part of `make test`)
#   make param-contract-abi  include/omx-plugins/param_contract.h's extension table and entry are the layout omx-clap's
#                    omx_clap_ext.h reads (tools/test/param-contract-abi-test.c, compile and run; part of `make test`)
#   make panel-abi   include/omx-plugins/panel_description.h's structures, codes and omx_panel_get read-back are the layout
#                    omx-clap's installed omx_clap_ext.h declares (tools/test/panel-abi-test.c, compile and run;
#                    part of `make test`)
#   make comp-published-scan  omx-comp.clap as built, read by omx-clap-scan: its four meters and four contract rows by
#                    value, each expected value changed once and found (tools/test/published-comp-scan.py; part of
#                    `make test` and `make test-faces`; OMX_CLAP_SCAN names the scanner)
#   make host-contract  every shipped face opened by libomx-clap, whose own fingerprint of what get_info and the
#   make panel-abi-refuses  panel-abi refuses by name when omx-clap-core's omx_clap_ext.h is absent, never a compiler
#                    error (tools/test/panel-abi-refuses-check.sh, against an include directory without it; part
#                    of `make test` and `make test-faces`)
#   make control-layout  every shipped face serves org.openmixer.control-layout.draft/1, the panel cut down, and
#                    omx-clap-scan's host rules leave none of it out (tools/test/control-layout-check.mjs; part of
#                    `make test`; OMX_CLAP_SCAN names the scanner)
#   make host-contract  every shipped face opened by libomx-clap-core, whose own fingerprint of what get_info and the
#                    contract serve must match the face's: omx_clap_host_param_contract() trusts it
#                    (tools/test/host-contract-accept.c; part of `make test` and `make test-faces`)
#   make strip-crosscheck   omx-strip, a chain, against the hand-ported strip it replaced, bit for bit at
#                    the old plugin's settings (tools/test/strip-crosscheck.sh; needs the git history, and builds the
#                    omx-contract and omx-dsp releases the old commit pinned, from sibling checkouts' tags or GitHub).
#                    Known gap: the low-pass above 0.6 of Nyquist at 44.1 and 48 kHz is not compared (omx-dsp's hand-over,
#                    omx-dsp#105/#116/#119, removed a passband lift the hand-ported strip had); the map's @cap line says so
#   make strip-bands  omx-strip's band count (#308) against the strip before it had one, bit for bit at every declared
#                   rate: at its default count with every band past it boosted, and with the extra bands flat, it is
#                   that strip; with the count reaching a boosted band it is not; built to process every band
#                   whatever the count it is not (the sabotage); and that strip's factory presets, as presets and as the
#                   sessions it saves, load into this one with the same values and output (tools/test/strip-bands-check.sh,
#                   tools/test/clap-session-crosscheck.c; needs the git history; part of `make test`)
#   make eq-family  the channel EQ's ONE family core header (include/omx-plugins/eq_family_core.h, #298) against the per-variant
#                   core headers it replaced, bit for bit for omx-eq8, omx-eq16 and omx-eq32 at every declared rate over an
#                   impulse, a sweep and noise; with one coefficient sabotaged it is not (tools/test/eq-family-identity.sh,
#                   tools/test/eq-family-identity.c; needs the git history; part of `make test`)
#   make strip-bands-bench  omx-strip's CPU cost by band count (4, 8, 16, 32, and its EQ off) through the built CLAP
#                   face, at BENCH_RATES (default 48000 96000): microseconds per 128-frame block and the share of a core
#                   (tools/test/strip-bands-bench.c; a figure for one machine, not part of `make test`)
#   make presets    the factory presets: fresh against tools/gen-presets.mjs, each value inside its declared travel (part of `make test`)
#   make transient-readouts  omx-transient's attack and sustain readouts, read by the faces from the kernel: through
#                   the core they equal the onset's and the steady tone's measured gain, the attack arm sabotaged by
#                   --self-test (tools/test/transient-readouts-test.mjs; part of `make test`)
#   make gate-key-listen  omx-keyed-gate's key listen and key tilt: ports read from the gate kernel's declaration,
#                   appended, not held, and measured through the core against the key high-pass's and the tilt's closed
#                   forms, each control's arm sabotaged by --self-test (tools/test/gate-key-listen-test.mjs; part of `make test`)
#   make presets-figures  the measured figures of the console's two catalogue presets, through omx-dsp's instance faces: the
#                   amp-input bell (+4.00 dB at 2.5 kHz), the amp-tube harmonics (H2/H3 on the closed form), the dimension's
#                   L - R null; each sabotaged by --self-test (tools/test/preset-figures.mjs; part of `make test` and `make test-faces`)
#   make install    DESTDIR, PREFIX, LIBDIR, CLAPDIR, DATADIR: $(CLAPDIR)/<name>.clap, $(LIBDIR)/lv2/<name>.lv2/ and the
#                   factory presets in $(DATADIR)/omx/presets/<plugin id>/<preset id>.json
#   make install-contract  DESTDIR, CONTRACTDIR: each shipped plugin's descriptor into omx-contract's contract directory,
#                   $(CONTRACTDIR)/omx-plugins/plugins/<stem>.json and its MANIFEST.json, and the labels domain,
#                   $(CONTRACTDIR)/omx-plugin-labels/ with the catalogs (run by install-devel; alone: install-labels-domain)
#   make install-catalogs  DESTDIR, DATADIR: the labels' catalogs, $(DATADIR)/omx-plugins/catalogs/<lang>.json, one per
#                   listed language (run by install; each is its language pack's)
#   make plugin-labels  every shipped plugin's section titles, choice labels and preset names are each a key of the
#                   labels domain (contract.d/omx-plugin-labels, written by tools/gen.mjs) with its English source
#                   sentence, no parameter name is a key, every listed language has its catalog, and omx-contract
#                   validate reads the domain with its catalogs (tools/test/plugin-labels-check.mjs and
#                   plugin-labels-validate.sh, with their sabotage arms; part of `make test`)
#   make catalogs-gate  the catalogs through omx-contract's release gate, translate --check: a listed language with no
#                   catalog, a key a catalog lacks or a stale entry is red (tools/catalogs-gate.sh; CI's language packs step)
#   make new-plugin-diff  a range that adds a plugin folder changes nothing else by hand: each other file is what
#                   node tools/gen.mjs writes, each catalog entry a person's or a machine draft of its key's sentence
#   make catalogs-draft  every catalog's missing and stale entries made as machine drafts (by: machine) through the
#                   operator's endpoint (OMX_TRANSLATE_URL, OMX_TRANSLATE_MODEL), one run per language, then the gate
#   make contract-dir  the installed tree carries one descriptor per shipped plugin that has one, byte for byte, and
#                   omx-contract's reader reads it (tools/test/contract-dir-check.sh, with its sabotage arms; part of `make test`)
#   make lib        build/lib/libomxplugins.a: every shipped plugin's CLAP face and the table of their
#                   entries (include/omx-plugins/clap_static.h), for a host that runs them in-process
#   make lib-test   a C host linked against the archive opens every face through the table, then
#                   again through the installed omx-plugins.pc (part of `make test`)
#   make installed-headers  every header a staged install-devel installs includes only headers it installs too
#                   (tools/installed-headers-check.sh, with its --self-test; part of `make test`)
#   make install-devel   the public headers other projects include: $(INCLUDEDIR)/omx-plugins/*.h,
#                   and $(LIBDIR)/libomxplugins.a with $(LIBDIR)/pkgconfig/omx-plugins.pc
#   make clap-validate  clap-validator on every built .clap (tools/clap-validate.sh): one JSON report each in build/clap-validator;
#                   the factory presets must be installed (make install-presets); in CI a failed test fails the job, except the one
#                   accepted failure (activate refusing a rate outside the nine oracle rates; tools/clap-validate-summary.mjs), which is printed as `accepted`
#   make release-version  every generated header, descriptor and LV2 plugin file carries VERSION, with its sabotage arms
#                   (tools/test/release-version-check.mjs; part of `make test`)
#   make version    the release version, the one packaging/omx-plugins.spec and debian/changelog carry
#   make install-test  DESTDIR, PREFIX, TESTCLAPDIR: each test plugin's .clap in $(TESTCLAPDIR), outside every
#                   CLAP search path (default $(PREFIX)/libexec/omx-plugins/test), for the omx-plugins-test package:
#                   a host's tests and the qualifier open them there by path; no host or picker finds them
#   make test-role  a test plugin (`"role": "test"`) is linked into the archive and `make install` never
#                   installs it: tools/test-role-check.sh over a staged install, with its --self-test
#                   (part of `make test`)
#   make package-lists  every plugin the build makes is installed and listed by exactly the package it belongs
#                   to, in the RPM spec and the Debian .install files: tools/package-lists-check.sh over a staged
#                   install, with its --self-test (part of `make test`)
#   make instrument-packs  the instrument packs' structure in the RPM spec and debian/control (each -studio pack its
#                   whole group, each -live pack inside it, the -all packs the four), with the live check's
#                   --self-test: tools/instrument-packs.mjs (part of `make test`). Which member is live is read from
#                   the qualification store: `make instrument-packs-check` re-derives both regions through the store's
#                   reader and refuses a -live pack whose plugin's record says otherwise; `make instrument-packs-write`
#                   refills them
# the release version is the spec's Version:, the one declared version a raise moves (version-sites.txt); never a copy here
VERSION := $(shell sed -n 's/^Version:[[:space:]]*//p' packaging/omx-plugins.spec)
PLUGINS := $(sort $(dir $(wildcard plugins/*/Makefile)))
# A test plugin is built, tested and linked into libomxplugins.a like the others; `make install` never installs
# it, and `make install-test` puts it outside the CLAP path: its declaration says `"role": "test"`
# (tools/test-plugins.mjs).
TEST_PLUGINS := $(sort $(dir $(shell grep -l '"role": *"test"' plugins/*/*.decl.json 2>/dev/null)))
SHIP_PLUGINS := $(filter-out $(TEST_PLUGINS),$(PLUGINS))
PREFIX     ?= /usr
INCLUDEDIR ?= $(PREFIX)/include
LIBDIR     ?= $(PREFIX)/lib
TESTCLAPDIR ?= $(PREFIX)/libexec/omx-plugins/test
DATADIR    ?= $(PREFIX)/share
# the path every plugin's own Makefile installs its .clap to (the CLAP specification's, whatever LIBDIR is)
CLAPDIR    ?= $(PREFIX)/lib/clap
# Every header a consumer includes: the shared parameter type, the panel description and parameter contract rows, then each shipped plugin's generated
# parameter header and its instance header (the DSP shell around the omx-dsp kernel). A plugin's
# headers are the .h files beside its Makefile and in its generated/ directory.
# A test plugin's own hand-written header (an extension a host's test reads, test_transport_probe.h)
# is installed with them, and so is its generated generated/omx_<kernel>_decl.h: the constants a
# proof predicts from (and the CLAP id) have one home, the declaration, not a hardcoded second copy
# in the host that reads it. Neither declares anything a picker lists: macros only.
HEADERS := include/omx-plugins/param.h include/omx-plugins/panel_description.h include/omx-plugins/param_contract.h include/omx-plugins/preset_file.h include/omx-plugins/clap_static.h include/omx-plugins/face.h include/omx-plugins/face_ids.h include/omx-plugins/resource_hints.h $(foreach p,$(SHIP_PLUGINS),$(wildcard $(p)*.h) $(wildcard $(p)generated/*.h)) $(foreach p,$(TEST_PLUGINS),$(wildcard $(p)*.h) $(wildcard $(p)generated/*.h))
# ... and every header those include, followed to its end (tools/header-closure.sh): a header another installed header includes is installed too,
# not named here by hand (omx-plugins 0.23.0 shipped eq32_core.h without the eq_family_core.h it includes; tools/installed-headers-check.sh).
HEADERS := $(sort $(shell tools/header-closure.sh $(HEADERS)))

# libomxplugins.a: each shipped plugin's CLAP face built with -DOMX_CLAP_STATIC (no `clap_entry`;
# its `omx_clap_entry_<kernel>` stays) and lib/omx_clap_static.c, the table of those entries by CLAP
# id that tools/gen.mjs fills. Position-independent, so a shared object (the console's engine) can
# link it. omx-plugins.pc requires omx-dsp, whose archive the faces call.
B          := build
LIB_B      := $(B)/lib
LIB        := $(LIB_B)/libomxplugins.a
LIB_PC     := $(LIB_B)/omx-plugins.pc
CLAP_FACES := $(foreach p,$(PLUGINS),$(wildcard $(p)omx_*_clap.c))
LIB_OBJS   := $(LIB_B)/omx_clap_static.o $(LIB_B)/omx_clap_face.o $(LIB_B)/omx_live_clap_face.o $(patsubst %.c,$(LIB_B)/%.o,$(notdir $(CLAP_FACES)))
# What this tree builds against is what is installed: the packaging names each dependency with no version
# (tools/deps-check.sh). Building the archive stops first, naming what pkg-config does not find.
SPEC       := packaging/omx-plugins.spec
# $(call dep_check,<pkg-config name>): nothing, or a stop naming the package
dep_check = $(if $(shell $(PKG_CONFIG) --exists $(1) && echo y),,$(error $(1) is not installed. Install omx-dsp-devel and omx-contract-devel (or libomxdsp-dev and libomx-contract-dev) from the channel (BUILDING.md)))
PKG_CONFIG ?= pkg-config
CC         ?= cc
AR         ?= ar
CFLAGS     ?= -O2 -g
LIB_WARN   := -std=gnu11 -Wall -Wextra -Werror
# the tree's own path never reaches the objects (plugins built from the same sources are the same bytes anywhere)
# the tree written as the debug sources' path, as in every plugin's Makefile (BUILDING.md, "The same sources, the same bytes")
DEBUG_SRC  := /usr/src/debug/omx-plugins
LIB_FLAGS  := -DNDEBUG -fPIC -fvisibility=hidden -ffile-prefix-map=$(CURDIR)=$(DEBUG_SRC) -DOMX_CLAP_STATIC -Iinclude
# read only by the targets that build the archive, so `make version` and the rest need no omx-dsp
lib_cflags = $(call dep_check,omx-dsp)$(call dep_check,omx-contract)$(shell $(PKG_CONFIG) --cflags omx-dsp omx-contract omx-clap clap)

.PHONY: face-reset live-reset rt-gate rt-gate-clap perturb-contract install-debug-sources plugin-versions plugin-versions-record release-identical control-layout reproducible test-checks graph-enum refusal-line oracle-rates comp-published-scan schema-urls face-header role-meanings plugin-labels catalogs-gate catalogs-draft new-plugin-diff wizard-round-trip install-catalogs install-labels-domain print-install-contract-dir meter-binding meanings meter-binding summary-numbers param-tie own-units presets presets-figures test-role all lib lib-test test test-faces units panel-words panel-layout descriptor-view gen-content descriptor-features choice-units placement-strips lv2-units round-trip-loss-units lv2-deprecated lv2-maintainer no-modgui release-version plugin-versions resource-hints format-tables contract-union probe-checks face-ids comp-release-mode gate-key-listen eq-probe-race band-groups strip-visible-when strip-pages-follow phaser-depth live-faces geq-widgets families round-trip hints manual install install-test package-lists installed-headers install-devel install-contract contract-dir lv2bench-ran ci-scope no-ci-bridge deb-cells full-matrix clean version recipe-test completeness selftest params-doc check-params-doc panel-images check-panel-images docs-site strip-crosscheck strip-bands eq-family strip-bands-bench meters-abi panel-abi meter-level meter-law number-text dsp-copies panel-copies meter-ring meter-held meter-rows meter-words meter-words-restated clap-validate face-dirty-order core-init-answers lv2-refuse-rate param-contract-abi host-contract curve-proof test-split test-heavy test-installed debt-base selftest-shards decl-schema-panel-ref filter-response artifact-retention release-same-pass release-publish-gate from-channel panel-abi-refuses plugin-category face-refs face-refs-sabotage reference-inputs transient-readouts
all: lib
	@for p in $(PLUGINS); do $(MAKE) -C $$p all || exit 1; done
lib: $(LIB) $(LIB_PC)
# every fast check, each its own target: `make test` runs them with -k, so one red does not hide the others
test-checks: entry-symlink units panel-words schema-urls graph-enum refusal-line oracle-rates face-header role-meanings plugin-labels meanings meter-binding panel-layout descriptor-view gen-content descriptor-features filter-response choice-units placement-strips lv2-units round-trip-loss-units lv2-deprecated lv2-maintainer no-modgui release-version plugin-versions resource-hints format-tables contract-union contract-dir lv2bench-ran ci-scope no-ci-bridge deb-cells full-matrix probe-checks eq-probe-race band-groups phaser-depth live-faces geq-widgets families decl-schema-panel-ref summary-numbers param-tie own-units face-ids comp-release-mode strip-visible-when strip-pages-follow face-dirty-order core-init-answers selftest-shards meter-words meter-words-restated artifact-retention test-no-host-nproc release-same-pass release-publish-gate from-channel plugin-category reference-inputs chain-positions rt-gate debt-base test-split
# make test runs every part whatever an earlier part answered, and is red when any part was: the fast checks (-k),
# then every plugin's test, then the steps that read the built plugins. A red check never hides a plugin's test
# (tools/test/test-split-check.mjs holds the recipe to that).
test: lib
	@if [ -z "$(PLUGINS)" ]; then echo "no plugins yet"; fi
	@rc=0; red=; \
	$(MAKE) -k test-checks || { rc=1; red="$$red test-checks"; }; \
	for p in $(PLUGINS); do $(MAKE) -C $$p test || { rc=1; red="$$red $$p"; }; done; \
	$(MAKE) -s presets-figures || { rc=1; red="$$red presets-figures"; }; \
	$(MAKE) -s transient-readouts || { rc=1; red="$$red transient-readouts"; }; \
	$(MAKE) -s gate-key-listen || { rc=1; red="$$red gate-key-listen"; }; \
	$(MAKE) -s lib-test || { rc=1; red="$$red lib-test"; }; \
	$(MAKE) -s hints || { rc=1; red="$$red hints"; }; \
	$(MAKE) -s manual || { rc=1; red="$$red manual"; }; \
	$(MAKE) -s presets || { rc=1; red="$$red presets"; }; \
	$(MAKE) -s meters-abi || { rc=1; red="$$red meters-abi"; }; \
	$(MAKE) -s lv2-refuse-rate || { rc=1; red="$$red lv2-refuse-rate"; }; \
	$(MAKE) -s face-reset || { rc=1; red="$$red face-reset"; }; \
	$(MAKE) -s live-reset || { rc=1; red="$$red live-reset"; }; \
	$(MAKE) -s face-refs || { rc=1; red="$$red face-refs"; }; \
	$(MAKE) -s face-refs-sabotage || { rc=1; red="$$red face-refs-sabotage"; }; \
	$(MAKE) -s param-contract-abi || { rc=1; red="$$red param-contract-abi"; }; \
	$(MAKE) -s panel-abi || { rc=1; red="$$red panel-abi"; }; \
	$(MAKE) -s host-contract || { rc=1; red="$$red host-contract"; }; \
	$(MAKE) -s control-layout || { rc=1; red="$$red control-layout"; }; \
	$(MAKE) -s meter-level || { rc=1; red="$$red meter-level"; }; \
	$(MAKE) -s meter-law || { rc=1; red="$$red meter-law"; }; \
	$(MAKE) -s number-text || { rc=1; red="$$red number-text"; }; \
	$(MAKE) -s comp-published-scan || { rc=1; red="$$red comp-published-scan"; }; \
	$(MAKE) -s meter-held || { rc=1; red="$$red meter-held"; }; \
	$(MAKE) -s meter-rows || { rc=1; red="$$red meter-rows"; }; \
	$(MAKE) -s strip-bands || { rc=1; red="$$red strip-bands"; }; \
	$(MAKE) -s eq-family || { rc=1; red="$$red eq-family"; }; \
	$(MAKE) -s test-role || { rc=1; red="$$red test-role"; }; \
	$(MAKE) -s package-lists || { rc=1; red="$$red package-lists"; }; \
	$(MAKE) -s installed-headers || { rc=1; red="$$red installed-headers"; }; \
	$(MAKE) -s instrument-packs || { rc=1; red="$$red instrument-packs"; }; \
	$(MAKE) -s panel-abi-refuses || { rc=1; red="$$red panel-abi-refuses"; }; \
	$(MAKE) -s panel-abi-refuses || { rc=1; red="$$red panel-abi-refuses"; }; \
	if [ $$rc -ne 0 ]; then echo "make test: red:$$red" >&2; fi; exit $$rc
# the set that runs the built plugins through a host: each plugin's kernel-identity and hand-written oracles on both
# faces, host-check.sh's external scanners, then the curve proof (the round trip of the installed plugins is
# test-installed, below). It runs on
# every pull request in its own CI jobs, not in the package build. OMX_HEAVY_SHARD=i/n runs the i-th of n slices of
# the plugins (the round trip in slice 1); unset, it runs all of them (tools/test/test-split.json lists both sets)
OMX_HEAVY_SHARD ?=
HEAVY_I = $(word 1,$(subst /, ,$(OMX_HEAVY_SHARD)))
HEAVY_N = $(word 2,$(subst /, ,$(OMX_HEAVY_SHARD)))
HEAVY_PLUGINS = $(if $(OMX_HEAVY_SHARD),$(shell printf '%s\n' $(PLUGINS) | awk -v i=$(HEAVY_I) -v n=$(HEAVY_N) '(NR - 1) % n == i - 1'),$(PLUGINS))
HEAVY_ROUND_TRIP = $(if $(OMX_HEAVY_SHARD),$(filter 1,$(HEAVY_I)),all)
test-heavy: lib
	@case '$(OMX_HEAVY_SHARD)' in ''|[1-9]/[1-9]|[1-9]/[1-9][0-9]|[1-9][0-9]/[1-9][0-9]) ;; \
	  *) echo "test-heavy: OMX_HEAVY_SHARD='$(OMX_HEAVY_SHARD)' is not i/n" >&2; exit 2;; esac
	@echo "test-heavy: $(words $(HEAVY_PLUGINS)) plugins$(if $(HEAVY_ROUND_TRIP), plus the curve proof)$(if $(OMX_HEAVY_SHARD), (slice $(OMX_HEAVY_SHARD)))"
	@for p in $(HEAVY_PLUGINS); do $(MAKE) -C $$p test-heavy || exit 1; done
	@if [ -n '$(HEAVY_ROUND_TRIP)' ]; then $(MAKE) -s curve-proof; fi
# THE ROUND TRIP OF THE INSTALLED PLUGINS (tests/installed/round_trip.py): every descriptor omx-plugins-contract installs
# against both installed faces, read by host-neutral readers, omx-clap-scan --fields for CLAP and lilv for LV2, with its
# self-test (omx-contract's CLAP kind vectors, and its sabotage arms) first. A test lives in the repo of what it checks
# (owner ruling 2026-12-17, Open-Mixer/omx-plugins#13): this one checks these plugins, so it is here, and it reads no host
# of ours; plugin-hostd's panel_get and curve tests are plugin-hostd's, on omx-clap-host-tests' fixtures. Not part of
# make test: the package build has nothing installed to read (ci.yml's `installed` job installs the packages).
.PHONY: test-installed
test-installed:
	python3 tests/installed/round_trip.py --self-test
	python3 tests/installed/round_trip.py
# what runs with no omx-contract command (debian/rules: no .deb ships the command yet): the built faces, the static
# table and the ABI checks; nothing here reads the contract directory (the round trip generates, so it runs in make test)
test-faces: all lib contract-union eq-probe-race
	@$(MAKE) -s lib-test
	@$(MAKE) -s meters-abi
	@$(MAKE) -s lv2-refuse-rate
	@$(MAKE) -s face-reset
	@$(MAKE) -s live-reset
	@$(MAKE) -s face-refs
	@$(MAKE) -s face-refs-sabotage
	@$(MAKE) -s param-contract-abi
	@$(MAKE) -s panel-abi
	@$(MAKE) -s panel-abi-refuses
	@$(MAKE) -s host-contract
	@$(MAKE) -s meter-level
	@$(MAKE) -s meter-law
	@$(MAKE) -s number-text
	@$(MAKE) -s comp-published-scan
	@$(MAKE) -s meter-held
	@$(MAKE) -s test-role
	@$(MAKE) -s package-lists
	@$(MAKE) -s installed-headers
units:
	node tools/test/param-units-check.mjs --self-test
panel-words:
	node tools/test/panel-words-check.mjs --self-test
# schema/*.json names the project's own domain, never a code host (tools/test/schema-urls-check.mjs, with its sabotage arms)
schema-urls:
	node tools/test/schema-urls-check.mjs --self-test
# include/omx-plugins/face_ids.h is contract/plugin-face.json's render (tools/test/face-header-check.mjs, with its sabotage arms)
face-header:
	node tools/test/face-header-check.mjs
	node tools/test/face-header-check.mjs --self-test
# contract/role-meanings.json holds every role of every family once, and none other (tools/test/role-meanings-check.mjs),
# and it is the file the tools read, never an installed omx-plugins-contract (tools/test/role-meanings-source-check.mjs)
# every control of every shipped descriptor states its meaning, a word of the installed schema, never unknown, and the
# renderer refuses one that states none (tools/test/meanings-check.mjs; omx-contract docs/descriptors.md "Meanings")
meanings:
	node tools/test/meanings-check.mjs --self-test
# every section title, choice label and preset name is a key with its English sentence, no parameter name is one, and
# omx-contract validate reads the domain with its catalogs (tools/test/plugin-labels-check.mjs, plugin-labels-validate.sh)
plugin-labels:
	node tools/test/plugin-labels-check.mjs
	node tools/test/plugin-labels-check.mjs --self-test
	tools/test/plugin-labels-validate.sh
	tools/test/plugin-labels-validate.sh --self-test
# the catalogs whole and none stale: omx-contract's release gate (not part of `make test`: the entries are made at
# release preparation, or by CI's language packs step)
catalogs-gate:
	tools/catalogs-gate.sh
# every catalog's missing entries as machine drafts, through the operator's endpoint (OMX_TRANSLATE_URL, OMX_TRANSLATE_MODEL)
catalogs-draft:
	tools/catalogs-gate.sh --draft
role-meanings:
	node tools/test/role-meanings-check.mjs
	node tools/test/role-meanings-check.mjs --self-test
	node tools/test/role-meanings-source-check.mjs --self-test
	node tools/test/role-meanings-source-check.mjs
# every meter a shipped plugin exports is bound by a display of its panel, or listed unbound with a reason (tools/test/meter-binding-check.mjs)
meter-binding:
	node tools/test/meter-binding-check.mjs
	node tools/test/meter-binding-check.mjs --self-test
panel-layout:
	node tools/test/panel-layout-test.mjs
descriptor-view:
	node tools/test/descriptor-view-test.mjs
# a plugin built from the same sources is the same bytes wherever it was built (its SHA-256, its qualification pin, moves only
# when it does): every plugin built twice at two paths and compared, after the check's own sabotage arms
# (tools/test/reproducible-check.sh); CFLAGS and LDFLAGS pass through, and CI runs it with the distribution's
reproducible:
	tools/test/reproducible-check.sh --self-test
	tools/test/reproducible-check.sh
# the plugins built and their oracles run against a moved contract (tools/test/perturb-contract.sh); exit 2 without one
perturb-contract:
	tools/test/perturb-contract.sh --self-test
	OMX_CONTRACT_INC='$(OMX_CONTRACT_INC)' tools/test/perturb-contract.sh
# gen --check holds a file's content, never the omx-dsp release its links were read at: another omx-dsp version with
# the same values regenerates nothing, and a real change stays stale (tools/test/gen-content-check.mjs, with its arms)
gen-content:
	node tools/test/gen-content-check.mjs
# the unit of a choice is the descriptor's, never an option beside it (tools/test/choice-units-check.mjs)
choice-units:
	node tools/test/choice-units-check.mjs --self-test
# an EQ states the response of its fixed filters, and none on a band a type choice shapes (tools/test/filter-response-check.mjs)
filter-response:
	node tools/test/filter-response-check.mjs --self-test
descriptor-features:
	node tools/test/descriptor-features-check.mjs --self-test
placement-strips:
	node tools/test/placement-strips-check.mjs --self-test
# every shipped plugin declares its category and a panel family; a test plugin declares no category (self-tested)
plugin-category:
	node tools/test/plugin-category-check.mjs --self-test
# a tool run through a symlink answers as by its own path; no entry point compares argv[1] by hand (self-tested)
entry-symlink:
	node tools/test/entry-symlink-check.mjs --self-test
# every declared unit is stated by its port in the generated TTL, with its sabotage arms
lv2-units:
	node tools/test/lv2-units-check.mjs --self-test
# every unit tools/round-trip.mjs's ledger keys a loss by is a PARAM_UNITS id a descriptor states, with its sabotage arms
round-trip-loss-units:
	node tools/test/round-trip-loss-units-check.mjs --self-test
# no generated TTL states a term LV2 has deprecated (lv2:reportsLatency), with its sabotage arm
lv2-deprecated:
	node tools/test/lv2-deprecated-check.mjs --self-test
# every generated maintainer states foaf:homepage (mod-ui segfaults without it, #244), with its sabotage arm
lv2-maintainer:
	node tools/test/lv2-maintainer-check.mjs --self-test
# omx-plugins ships no generated MOD GUI (owner decision 2026-11-19), with its sabotage arms
no-modgui:
	node tools/test/no-modgui-check.mjs --self-test
# every plugin states its resource hints, and its TTL (omxres:) and CLAP header say what it states, with its sabotage arms
resource-hints:
	node tools/test/resource-hints-check.mjs --self-test
# the generators read plugin-hostd's format tables backwards, held by value, with its sabotage arms
format-tables:
	node tools/test/format-tables-test.mjs
# the union render is read whole while other processes render it (make -j): a fake CLI, readers a little apart
contract-union:
	node tools/test/contract-union-race-test.mjs
# the four probe checkers (params, panel, CLAP extensions, port groups) each go red on a face that is wrong, one change at a time
probe-checks:
	node tools/test/probe-checks-selftest.mjs
# the host's bypass (CLAP) and enabled and latency (LV2) at contract/plugin-face.json's permanent ids in every plugin, none moved by an
# appended parameter or an added sidechain; the self-test holds the rule it replaced red
# schema/plugin.decl.schema.json's graph kinds are omx-dsp's CURVE_KINDS rendered (tools/graph-enum.mjs; tools/test/graph-enum-check.mjs)
graph-enum:
	node tools/test/graph-enum-check.mjs
# a refused contract directory is reported as its refusal, never as the run-time-only notices printed before it (tools/test/refusal-line-test.mjs)
refusal-line:
	node tools/test/refusal-line-test.mjs
# the oracle rates are omx-dsp's ORACLE_FULL_RATES, read from nowhere else (tools/test/oracle-rates-check.mjs)
oracle-rates:
	node tools/test/oracle-rates-check.mjs
face-ids:
	node tools/test/face-ids-test.mjs
	node tools/test/face-ids-test.mjs --self-test

comp-release-mode:
	node tools/test/comp-release-mode-test.mjs
# omx-transient's two readouts (FX-16): meters the faces read from the kernel, measured through the core
transient-readouts:
	node tools/test/transient-readouts-test.mjs --self-test
# the keyed gate's key listen and key tilt (FX-5): parameters read from the kernel, measured through the core
gate-key-listen:
	node tools/test/gate-key-listen-test.mjs --self-test
# the EQ default probe is run whole while other processes build it (make -j): a fake compiler, readers a little apart
eq-probe-race:
	node tools/test/eq-probe-race-test.mjs
param-tie:
	node tools/test/param-tie-test.mjs
# a plugin's own units, over a fixture plugin: they flow to every face, and the refusals (one name, one home)
own-units:
	node tools/test/own-units-test.mjs
# the CLAP face reads its dirty flag acquire and publishes it release, so the audio thread never sees the flag
# before the values (weak-memory targets), with its sabotage arms
face-dirty-order:
	node tools/test/face-dirty-order-check.mjs --self-test
# every core's init answers 1 only when every kernel instance it holds took the rate: a chain's elements accept almost
# the same rates, so no rate shows a dropped element answer and the source is read instead, with its sabotage arms
core-init-answers:
	node tools/test/core-init-answers-check.mjs --self-test
# the shared LV2 face refuses a rate outside the 32-bit rate every core holds, and a rate the core's own answer refuses
lv2-refuse-rate:
	@mkdir -p build
	$(CC) -std=gnu11 -Wall -Wextra -Werror -Iinclude $(shell $(PKG_CONFIG) --cflags lv2 omx-clap omx-contract) -o build/lv2-refuse-rate-test tools/test/lv2-refuse-rate-test.c lib/omx_lv2_face.c -lm
	build/lv2-refuse-rate-test
# CLAP's reset runs on the audio thread: a generated face's is the core as its activation left it, sample for sample
# (tools/test/face-reset.c, every shipped plugin with a generated CLAP face), and red with the reset left out
RESET_CLAPS = $(foreach p,$(SHIP_PLUGINS),$(if $(shell grep -l '^LIVE_CLAP' $(p)Makefile),,$(p)build/$(notdir $(patsubst %/,%,$(p))).clap))
face-reset: all
	@mkdir -p build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags clap) -o build/face-reset tools/test/face-reset.c -ldl -lm
	build/face-reset $(RESET_CLAPS)
	@if build/face-reset --no-reset $(RESET_CLAPS) >/dev/null; then echo "FAIL face-reset: green with no reset made"; exit 1; fi; echo "PASS face-reset sabotage: no reset made is red"
# a live face's reset never restarts the shell beside an analysis pass (tools/test/live-reset.c, over a stub shell), and
# red with the face restarting it at once
live-reset:
	@mkdir -p build/live-reset
	$(CC) -std=gnu11 -Wall -Wextra -Werror -Iinclude $(shell $(PKG_CONFIG) --cflags omx-dsp omx-contract omx-clap clap) -o build/live-reset/test tools/test/live-reset.c lib/omx_live_clap_face.c -lm
	build/live-reset/test
	@grep -q '^  l->restart_due = l_in_flight(l);$$' lib/omx_live_clap_face.c || { echo "live-reset: FAIL, the line its sabotage breaks is not in lib/omx_live_clap_face.c" >&2; exit 1; }
	sed 's/^  l->restart_due = l_in_flight(l);$$/  l->restart_due = false;/' lib/omx_live_clap_face.c > build/live-reset/sabotage.c
	$(CC) -std=gnu11 -Iinclude $(shell $(PKG_CONFIG) --cflags omx-dsp omx-contract omx-clap clap) -o build/live-reset/sabotage tools/test/live-reset.c build/live-reset/sabotage.c -lm
	@if build/live-reset/sabotage >/dev/null; then echo "FAIL live-reset: green with the restart made beside a pass"; exit 1; fi; echo "PASS live-reset sabotage: a restart beside a pass is red"
# the shared CLAP face's reference port (docs/reference-inputs.md): a mono main, one port of K legs, each leg to its slot
# (tools/test/face-refs.c over omx-ducker's generated tables and a marking stub; no referenced plugin needed)
face-refs:
	@mkdir -p build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude -Iplugins/omx-ducker -Iplugins/omx-ducker/generated $(shell $(PKG_CONFIG) --cflags omx-dsp omx-contract omx-clap clap) -o build/face-refs-test tools/test/face-refs.c lib/omx_clap_face.c $(shell $(PKG_CONFIG) --libs omx-dsp) -lm
	build/face-refs-test
# its sabotage: the face with its legs mis-wired (every leg reads the port's first channel) must turn face-refs red
face-refs-sabotage:
	@mkdir -p build/face-refs-sabotage
	@grep -q 'refs\[j\] = ar->data32\[j\];' lib/omx_clap_face.c || { echo "face-refs-sabotage: FAIL — the leg wiring it breaks is not in lib/omx_clap_face.c" >&2; exit 1; }
	sed 's/refs\[j\] = ar->data32\[j\];/refs[j] = ar->data32[0];/' lib/omx_clap_face.c > build/face-refs-sabotage/omx_clap_face.c
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude -Ilib -Iplugins/omx-ducker -Iplugins/omx-ducker/generated $(shell $(PKG_CONFIG) --cflags omx-dsp omx-contract omx-clap clap) -o build/face-refs-sabotage/test tools/test/face-refs.c build/face-refs-sabotage/omx_clap_face.c $(shell $(PKG_CONFIG) --libs omx-dsp) -lm
	@if build/face-refs-sabotage/test >/dev/null; then echo "face-refs-sabotage: FAIL — mis-wired legs passed face-refs" >&2; exit 1; fi
	@echo "face-refs-sabotage: ok — mis-wired legs turn face-refs red"
# the generator's half (tools/instance-face.mjs, tools/gen.mjs) over a fixture referenced face, no real kernel
reference-inputs:
	node tools/test/reference-inputs-test.mjs
# make test and make test-heavy together run every check tools/test/test-split.json lists, each in its own target,
# and CI runs the heavy set on every pull request, every shard (tools/test/test-split-check.mjs, its sabotage arms)
debt-base:
	node tools/test/debt-base-test.mjs
test-split:
	node tools/test/test-split-check.mjs --self-test
# make selftest runs in CI as shards packed by measured time (tools/test/selftest-shards.json), each part in exactly
# one, each shard under its budget, the fewest that fit, the CI matrix the table's (tools/test/selftest-shards-check.mjs,
# its sabotage arms)
selftest-shards:
	node tools/test/selftest-shards-check.mjs --self-test
summary-numbers:
	node tools/test/summary-numbers-test.mjs --self-test
# omx-fbs and omx-hrp, the correctors as effects (spec 7.7): their descriptor, panel and TTLs are what tools/live-faces.mjs writes,
# the port table is the C face's enum, omx-panel draws one exact eq_response with a mark per band and drags none; with its sabotage arms
live-faces:
	node tools/live-faces.mjs --check
	node tools/test/live-faces-test.mjs --self-test
phaser-depth:
	node tools/test/phaser-depth-role-test.mjs
	node tools/test/phaser-depth-role-test.mjs --self-test

# omx-eq8's generated descriptor and TTL hold a port group per band, HPF and LPF as before (#257); and every plugin
# with a band of several controls holds a port group per band in its generated TTL
band-groups:
	node tools/test/eq8-band-groups-test.mjs
	node tools/test/band-port-groups-check.mjs --self-test
# a chain's order is one position parameter per element, sorted by (position, declared index), and omx-strip's packed
# order is declared but unused, hidden everywhere (docs/chain-order-positions.md; tools/test/chain-positions-test.mjs)
chain-positions:
	node tools/test/chain-positions-test.mjs
strip-visible-when:
	node tools/test/strip-visible-when-test.mjs
# the strip's CLAP remote-control pages follow Bands: the built face and a host that offers clap.remote-controls,
# read back through the extension at 4, 32, 9, 9 and 4 bands (tools/test/clap-pages-follow-probe.c)
strip-pages-follow:
	@mkdir -p build
	@$(MAKE) -s -C plugins/omx-strip all
	$(CC) -std=gnu11 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags omx-clap clap) -o build/clap-pages-follow-probe tools/test/clap-pages-follow-probe.c -ldl
	@id=$$(node -e "import('./tools/gen.mjs').then(m=>{const d=m.loadDecl('plugins/omx-strip');console.log(d.params.findIndex(p=>p.symbol==='eqBands'))})"); \
	  build/clap-pages-follow-probe plugins/omx-strip/build/omx-strip.clap $$id 4 32 9 9 4 > build/strip-pages-follow.txt && \
	  node tools/test/strip-pages-follow-test.mjs build/strip-pages-follow.txt
geq-widgets:
	node tools/test/geq-widgets-test.mjs
families:
	node tools/test/families-test.mjs
# the declaration schema reaches omx-panel's definitions by the document's name, whatever address its $id prints
# (tools/test/decl-schema-panel-ref-test.mjs; part of `make test`)
decl-schema-panel-ref:
	node tools/test/decl-schema-panel-ref-test.mjs
# the parameter reference of every plugin, written from the declarations (docs/plugins/)
params-doc:
	node tools/params-doc.mjs
check-params-doc:
	node tools/params-doc.mjs --check
	node tools/test/params-doc-test.mjs
# the picture of every plugin's panel, drawn from its declaration alone by omx-panel's `omx-panel picture` and its renderer
# (tools/panel-images.mjs): docs/images/panels/<stem>.png, which the parameter reference shows. Needs omx-panel >= 0.17.3 and
# omx-panel-render ($$OMX_PANEL_DIR and $$OMX_PANEL_RENDER name a tree's); check-panel-images is red on a picture missing, stale
# against its declaration or of no plugin, after the self-test reds each of those on purpose.
panel-images:
	node tools/panel-images.mjs
check-panel-images:
	node tools/panel-images.mjs --self-test
	node tools/panel-images.mjs --check
# The published reference: Open-Mixer/.github's docs-publish.yml runs this with DOCS_OUT, an empty absolute directory,
# then renders the Markdown and, at a release tag, publishes the tree under
# https://www.openmixer.org/reference/omx-plugins/<version>/. check-params-doc runs first: every page of docs/plugins/ is
# what tools/params-doc.mjs writes from the plugin's descriptor and declaration, and a page that is not is red. Then only
# what the tree generates or keeps: those pages, the other pages of docs/ with their images, README, BUILDING, LICENSE.
docs-site: check-params-doc
	@case "$(DOCS_OUT)" in /*) ;; *) echo "docs-site: FAIL - DOCS_OUT '$(DOCS_OUT)' is not an absolute directory: name the directory the reference is written to" >&2; exit 1;; esac
	mkdir -p $(DOCS_OUT)/docs
	cp README.md BUILDING.md LICENSE $(DOCS_OUT)/
	cp -a docs/. $(DOCS_OUT)/docs/
# author, generate both faces, scan them back through plugin-hostd and compare, with its two sabotage arms; the probe
# reads this tree's role meanings (tools/round-trip-contract-dir.sh), never an installed omx-plugins-contract's
round-trip:
	tools/test/round-trip-contract-dir-check.sh
	tools/round-trip.sh
	tools/round-trip.sh --self-test
hints:
	node tools/gen.mjs --check
	node tools/gen.mjs
	node tools/port-hints.mjs
manual:
	node tools/test/manual-perturb.mjs
# the factory presets: fresh against tools/gen-presets.mjs, every value inside its declared travel
presets:
	node tools/gen-presets.mjs --check
	node tools/test/presets-check.mjs --self-test
# the presets' measured figures: the values through the DSP (omx-dsp, the generated headers)
presets-figures:
	node tools/test/preset-figures.mjs --self-test
# A plugin is complete when it has every artifact the recipe lists and keeps every law; a new plugin
# starts with `node tools/omx-new-plugin.mjs --from-contract <kernel>` (docs/new-plugin-from-contract.md).
recipe-test: selftest completeness
completeness:
	node tools/plugin-recipe.mjs
	node tools/round-trip.mjs --check
# a range that adds a plugin adds its folder and nothing else by hand: every other changed file is what node tools/gen.mjs
# writes, and every catalog entry a person's or a draft of its key (tools/test/new-plugin-diff.mjs; NEW_PLUGIN_BASE, else
# the merge-base with origin/devel)
new-plugin-diff:
	node tools/test/new-plugin-diff.mjs
	node tools/test/new-plugin-diff.mjs --self-test
# a new plugin made with the wizard end to end (draft, settle, write, make test, catalog drafts, new-plugin-diff, the
# wizard again with no change) touches nothing by hand outside its folder; a hand row put back is red
wizard-round-trip:
	node tools/test/wizard-round-trip-test.mjs
# OMX_SELFTEST_SHARD=i/n runs the i-th of the n shards of the selftest's parts (tools/test/selftest-shards.json, packed
# by measured time; CI runs each in its own job), the round-trip ledger's self-test (seconds) in the first; unset, all
OMX_SELFTEST_SHARD ?=
selftest:
	@case '$(OMX_SELFTEST_SHARD)' in ''|[1-9]/[1-9]|[1-9]/[1-9][0-9]|[1-9][0-9]/[1-9][0-9]) ;; \
	  *) echo "selftest: OMX_SELFTEST_SHARD='$(OMX_SELFTEST_SHARD)' is not i/n" >&2; exit 2;; esac
	OMX_SELFTEST_SHARD='$(OMX_SELFTEST_SHARD)' node tools/test/recipe-selftest.mjs
	@case '$(OMX_SELFTEST_SHARD)' in ''|1/*) set -e; node tools/test/round-trip-ledger-check.mjs;; esac
OMX_PANEL ?= omx-panel
panel-copies:
	$(OMX_PANEL) copies --self-test
	$(OMX_PANEL) copies .
meters-abi:
	@mkdir -p build
	$(CC) -std=gnu11 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags omx-clap clap) -o build/meters-abi-test tools/test/meters-abi-test.c
	build/meters-abi-test
	@echo "ok   clap.meters/1 as omx-clap installs it: id, enums, sizeof and offsetof"
param-contract-abi:
	@mkdir -p build
	$(CC) -std=gnu11 -Wall -Wextra -Werror -Iinclude $(shell $(PKG_CONFIG) --cflags omx-contract omx-clap clap) -o build/param-contract-abi-test tools/test/param-contract-abi-test.c
	build/param-contract-abi-test
	@echo "ok   org.openmixer.param-contract/1 as omx-clap reads it: id, sizeof and offsetof"
panel-abi:
	@mkdir -p build
	$(CC) -std=gnu11 -Wall -Wextra -Werror -Iinclude $(shell $(PKG_CONFIG) --cflags omx-clap clap) -o build/panel-abi-test tools/test/panel-abi-test.c
	build/panel-abi-test
	@echo "ok   org.openmixer.panel-description/1 as omx-clap declares it: id, codes, sizeof, offsetof and the omx_panel_get read-back"
# the displays marked `basis: exact` against the measured plugins: the sabotage arms, then the guard and every case
curve-proof:
	@for p in $$(node tools/test/curve-proof.mjs --stems); do $(MAKE) -s -C plugins/$$p build/$$p.clap || exit 1; done
	@mkdir -p build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags omx-clap clap omx-dsp omx-contract) -o build/curve-proof tools/test/curve-proof.c $(shell $(PKG_CONFIG) --libs omx-clap omx-dsp) -lm
	node tools/test/curve-proof.mjs build/curve-proof --self-test
	node tools/test/curve-proof.mjs build/curve-proof
host-contract: all
	@mkdir -p build
	$(CC) -std=gnu11 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags omx-clap clap) -o build/host-contract-accept tools/test/host-contract-accept.c $(shell $(PKG_CONFIG) --libs omx-clap)
	build/host-contract-accept $(foreach p,$(SHIP_PLUGINS),$(p)build/$(notdir $(patsubst %/,%,$(p))).clap)
# every level meter of the metered faces reads what tools/test/<face>.meter-level.txt holds within the bound
# omx-dsp's fast-maths bound gives (meter-level-digest --tolerance), and a level moved past that bound is red; every
# other meter (a gain reduction, float through libm) reads within a tolerance what tools/test/<face>.meter-others.txt holds
METER_LEVEL_FACES := omx-comp omx-deesser
# faces whose meters are all gain reductions: no level to digest, only the values within the tolerance
METER_GR_FACES := omx-keyed-gate omx-limiter
meter-level:
	@mkdir -p build
	@for f in $(METER_LEVEL_FACES) $(METER_GR_FACES); do $(MAKE) -s -C plugins/$$f all || exit 1; done
	$(CC) -std=gnu11 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags omx-dsp omx-clap clap) -o build/meter-level-digest tools/test/meter-level-digest.c -ldl -lm
	node tools/test/meter-values-check.mjs --self-test
	@tol=$$(build/meter-level-digest --tolerance) || exit 1; \
	for f in $(METER_LEVEL_FACES); do \
	  build/meter-level-digest plugins/$$f/build/$$f.clap --others build/$$f.meter-others.txt > build/$$f.meter-level.txt || exit 1; \
	  node tools/test/meter-values-check.mjs --tolerance-db $$tol build/$$f.meter-level.txt tools/test/$$f.meter-level.txt || exit 1; \
	  node tools/test/meter-values-check.mjs build/$$f.meter-others.txt tools/test/$$f.meter-others.txt || exit 1; \
	  build/meter-level-digest plugins/$$f/build/$$f.clap --input-gain-db $$(awk "BEGIN { print 4 * $$tol }") > build/$$f.meter-level-moved.txt || exit 1; \
	  if node tools/test/meter-values-check.mjs --tolerance-db $$tol build/$$f.meter-level-moved.txt tools/test/$$f.meter-level.txt >/dev/null 2>&1; then \
	    echo "FAIL meter-level $$f: a level moved by four times the bound ($$tol dB) passed" >&2; exit 1; fi; \
	  echo "ok   meter-level $$f: a level moved by four times the bound is red"; \
	done
	@for f in $(METER_GR_FACES); do \
	  build/meter-level-digest plugins/$$f/build/$$f.clap --others build/$$f.meter-others.txt >/dev/null || exit 1; \
	  node tools/test/meter-values-check.mjs build/$$f.meter-others.txt tools/test/$$f.meter-others.txt || exit 1; \
	done
# a test over the whole archive links it, and omx-dsp's
LIB_LINK = $(LIB) $(shell $(PKG_CONFIG) --libs --static omx-dsp) -lm
# what a meter must show (docs/meters.md), on every shipped plugin that has one, with samples that are no sound among the
# good: a level is its leg's peak, a reading and the sound are the core's (tools/test/meter-law.c: no plugin is named there,
# no reading recorded). Red with three planted faults, each in a build of its own: a level without the last frame of its
# block, a reading left as it was while bypassed, and omx-comp over a kernel that lets a NaN in
meter-law: lib
	@mkdir -p build/meter-law/peak/omx-plugins build/meter-law/stale/omx-plugins build/meter-law/nan
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude $(lib_cflags) -c -o build/meter-law/law.o tools/test/meter-law.c
	$(CC) -o build/meter-law/law build/meter-law/law.o $(LIB_LINK)
	build/meter-law/law
	sed 's/omx_meter_level_db(r, frames, /omx_meter_level_db(r, frames - 1u, /' include/omx-plugins/face_meters.h > build/meter-law/peak/omx-plugins/face_meters.h
	sed 's/mv\[row->at\] = bypassed ? (/mv[row->at] = (bypassed \&\& 0) ? (/' include/omx-plugins/face_meters.h > build/meter-law/stale/omx-plugins/face_meters.h
	printf '%s\n' '#include <omx-dsp/sample.h>' '#define omx_sample_clean(x) (x)' '#define omx_sample_clean_block(b, n) ((void)(b), (void)(n))' > build/meter-law/nan/let-in.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) -Ibuild/meter-law/peak $(LIB_FLAGS) $(lib_cflags) -c -o build/meter-law/peak/fault.o lib/omx_clap_face.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) -Ibuild/meter-law/stale $(LIB_FLAGS) $(lib_cflags) -c -o build/meter-law/stale/fault.o lib/omx_clap_face.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) -include build/meter-law/nan/let-in.h -Iplugins/omx-comp/generated $(LIB_FLAGS) $(lib_cflags) -c -o build/meter-law/nan/fault.o plugins/omx-comp/omx_comp_clap.c
	@for arm in peak:compIn stale:bypassed nan:sound; do d=build/meter-law/$${arm%%:*}; rc=0; \
	  $(CC) -o $$d/law build/meter-law/law.o $$d/fault.o $(LIB_LINK) || exit 1; \
	  $$d/law org.openmixer.comp > $$d/law.txt || rc=$$?; \
	  if [ $$rc -ne 1 ] || ! grep -q "$${arm#*:}" $$d/law.txt; then echo "FAIL meter-law: the fault planted in $$d is not seen (exit $$rc)" >&2; exit 1; fi; \
	  echo "PASS meter-law sabotage $${arm%%:*}: red"; \
	done
# a number as text (include/omx-plugins/number_text.h), in a host whose language has a decimal comma: the states, presets
# and typed values of every shipped plugin (tools/test/number-text.c), and no setlocale in the archive, which would change
# the host's own language. Red with five planted faults, on a plugin of each shared face: a number read, or written, in
# the host's language; the host's language not given back; a decimal comma refused, in a number and in a preset's file
number-text: lib
	@mkdir -p $(foreach a,read write kept comma skip,build/number-text/$(a)/omx-plugins)
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Werror -Iinclude $(lib_cflags) -c -o build/number-text/law.o tools/test/number-text.c
	$(CC) -o build/number-text/law build/number-text/law.o $(LIB_LINK)
	build/number-text/law build/number-text presets
	@nm -u $(LIB) > build/number-text/calls.txt && grep -qw uselocale build/number-text/calls.txt && ! grep -w setlocale build/number-text/calls.txt \
	  || { echo "FAIL number-text: the archive calls setlocale, or its calls cannot be read" >&2; exit 1; }
	sed 's/^  OMXC_PRE(text);$$/  return strtod(text, end);/' include/omx-plugins/number_text.h > build/number-text/read/omx-plugins/number_text.h
	sed 's/^  OMXC_PRE(out);$$/  snprintf(out, OMX_NUMBER_TEXT, "%.9g", (double)v); return;/' include/omx-plugins/number_text.h > build/number-text/write/omx-plugins/number_text.h
	sed 's/ mine = uselocale(host);/ mine = host;/; /OMXC_POST(uselocale/d' include/omx-plugins/number_text.h > build/number-text/kept/omx-plugins/number_text.h
	sed "s/if (comma\[0\] == ','/if (0 \&\& comma[0] == ','/" include/omx-plugins/number_text.h > build/number-text/comma/omx-plugins/number_text.h
	sed "s/(\*s != ',' || (s\[1\] >= '0' && s\[1\] <= '9'))/*s != ','/" include/omx-plugins/preset_file.h > build/number-text/skip/omx-plugins/preset_file.h
	@for arm in 'read:delay hrp:from a host with a point, loaded by a host with a comma' 'write:delay hrp:a state saved by a host with a comma' \
	  'kept:delay hrp:left the host in another language' 'comma:delay hrp:a state with commas, loaded' 'skip:delay:a preset with commas, loaded'; do \
	  d=build/number-text/$${arm%%:*}; ids=$${arm#*:}; says=$${ids#*:}; ids=$${ids%%:*}; rc=0; \
	  for f in clap_face live_clap_face; do $(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) -I$$d $(LIB_FLAGS) $(lib_cflags) -c -o $$d/$$f.o lib/omx_$$f.c || exit 1; done; \
	  $(CC) -o $$d/law build/number-text/law.o $$d/clap_face.o $$d/live_clap_face.o $(LIB_LINK) || exit 1; \
	  $$d/law build/number-text presets $$(printf 'org.openmixer.%s ' $$ids) > $$d/law.txt || rc=$$?; \
	  for id in $$ids; do \
	    if [ $$rc -ne 1 ] || ! grep -q "^FAIL number-text org.openmixer.$$id, .*$$says" $$d/law.txt; then \
	      echo "FAIL number-text: the fault planted in $$d is not seen on omx-$$id (exit $$rc)" >&2; exit 1; fi; done; \
	  echo "PASS number-text sabotage $${arm%%:*}: red"; \
	done
# omx-comp as this tree builds it, read by omx-clap-scan (omx-clap-host's): the scan states its clap.meters/1 meters and its
# org.openmixer.param-contract/1 entries by value, as text, JSON and field dump (tools/test/published-comp-scan.py), and
# each expected value changed once is found. The scanner is a build dependency of the package, not built here
OMX_CLAP_SCAN ?= omx-clap-scan
# every shipped face serves org.openmixer.control-layout.draft/1, the panel cut down, and omx-clap-scan's host rules
# leave nothing of it out (tools/test/control-layout-check.mjs; part of `make test`)
control-layout: all
	node tools/test/control-layout-check.mjs $(OMX_CLAP_SCAN) $(foreach p,$(SHIP_PLUGINS),$(p)build/$(notdir $(patsubst %/,%,$(p))).clap)
comp-published-scan:
	@$(MAKE) -s -C plugins/omx-comp all
	python3 -I tools/test/published-comp-scan.py --self-test $(OMX_CLAP_SCAN) plugins/omx-comp/build/omx-comp.clap
	python3 -I tools/test/published-comp-scan.py $(OMX_CLAP_SCAN) plugins/omx-comp/build/omx-comp.clap
# no source, hand-written or generated, carries a copy of a function omx-dsp exports (omx-dsp-copy-check --enforce)
dsp-copies:
	tools/dsp-copies-check.sh
	tools/dsp-copies-check.sh --self-test
meter-ring:
	tools/meter-ring-check.sh
	tools/meter-ring-check.sh --self-test
# a built face holds its meters until the host reads them, through the whole path (omx-comp), and each sabotage goes red
meter-held:
	tools/meter-held-check.sh
	tools/meter-held-check.sh --self-test
# the meter words held and clip reach the face rows the generator emits
meter-rows:
	node tools/test/meter-rows-test.mjs
# every descriptor meter states omx-contract's meter words as the declaration spells them
meter-words:
	node tools/test/meter-words-check.mjs
# the meter words are omx-contract's one list: no file here writes them again (its restated-words gate), arms red
meter-words-restated:
	node tools/test/meter-words-restated-check.mjs
strip-crosscheck:
	sh tools/test/strip-crosscheck.sh
strip-bands:
	sh tools/test/strip-bands-check.sh
eq-family:
	sh tools/test/eq-family-identity.sh
strip-bands-bench:
	@$(MAKE) -s -C plugins/omx-strip build/omx-strip.clap
	@mkdir -p build
	$(CC) -O2 -std=gnu11 -Wall -Wextra -Werror $(shell $(PKG_CONFIG) --cflags clap) -o build/strip-bands-bench tools/test/strip-bands-bench.c -ldl -lm
	build/strip-bands-bench plugins/omx-strip/build/omx-strip.clap $(BENCH_RATES)
install:
	@for p in $(SHIP_PLUGINS); do $(MAKE) -C $$p install || exit 1; done
	$(MAKE) -s install-presets
	$(MAKE) -s install-catalogs
# the factory presets, where every plugin's preset-discovery factory declares them
install-presets:
	find presets -type f -name '*.json' | while read -r f; do install -D -m644 "$$f" "$(DESTDIR)$(DATADIR)/omx/$$f"; done
# the labels' catalogs, where a surface reads them (omx-contract's catalog.mjs catalogPathOf): each is its language pack's
LABELS_CATALOGS := catalogs
install-catalogs:
	install -d $(DESTDIR)$(DATADIR)/omx-plugins/catalogs
	install -m644 $(wildcard $(LABELS_CATALOGS)/*.json) $(DESTDIR)$(DATADIR)/omx-plugins/catalogs/
# the sources every shipped plugin's and test instrument's debug info names, under DEBUG_SRC (BUILDING.md, "The debug
# sources"): the RPM spec's %install, before find-debuginfo makes omx-plugins-debugsource of them
install-debug-sources:
	@for p in $(SHIP_PLUGINS) $(TEST_PLUGINS); do $(MAKE) -s -C $$p all || exit 1; done
	DEBUG_SRC=$(DEBUG_SRC) tools/install-debug-sources.sh $(DESTDIR) $$(for p in $(SHIP_PLUGINS) $(TEST_PLUGINS); do n=$$(basename $$p); \
	  ls $$p/build/$$n.clap $$p/build/$$n.lv2/*.so 2>/dev/null; done)
install-test:
	@for p in $(TEST_PLUGINS); do $(MAKE) -C $$p all || exit 1; \
	  n=$$(basename $$p); install -Dm755 $$p/build/$$n.clap $(DESTDIR)$(TESTCLAPDIR)/$$n.clap || exit 1; done
test-role:
	tools/test-role-check.sh
	tools/test-role-check.sh --self-test
package-lists:
	tools/package-lists-check.sh
	tools/package-lists-check.sh --self-test
installed-headers:
	tools/installed-headers-check.sh
	tools/installed-headers-check.sh --self-test
.PHONY: instrument-packs instrument-packs-check instrument-packs-write
instrument-packs:
	node tools/instrument-packs.mjs --structure
	node tools/instrument-packs.mjs --self-test
instrument-packs-check:
	node tools/instrument-packs.mjs --check
instrument-packs-write:
	node tools/instrument-packs.mjs --write
# Each shipped plugin's descriptor, plugins/<stem>/<stem>.descriptor.json, installed byte for byte into omx-contract's
# contract directory as $(CONTRACTDIR)/omx-plugins/plugins/<stem>.json, and each definition file of
# contract/ (a definition file this tree owns: role-meanings.json, the meaning each panel role plays) as
# $(CONTRACTDIR)/omx-plugins/<file>.json, with a MANIFEST.json naming this
# version (omx-contract docs/contract-dir.md); the packages ship it in omx-plugins-contract. The directory is
# omx-contract-data's, under the same data directory
# (`pkg-config --variable=contractdir omx-contract`); the install script too, or OMX_CONTRACT_DIR's, an omx-contract
# checkout, when no package is installed.
CONTRACTDIR ?= $(DATADIR)/omx-contract/contract.d
INSTALL_CONTRACT_DIR = $(firstword $(wildcard $(shell $(PKG_CONFIG) --variable=datadir omx-contract 2>/dev/null)/install-contract-dir.sh) $(wildcard $(OMX_CONTRACT_DIR)/tools/install-contract-dir.sh))
DESCRIPTORS = $(foreach p,$(SHIP_PLUGINS),$(wildcard $(p)$(notdir $(p:/=)).descriptor.json))
CONTRACT_FILES = $(wildcard contract/*.json)
# the source commit each installed descriptor is stamped with (#32): the build's (a package build passes the commit its
# tarball or checkout was made from), else this tree's HEAD; none refuses the install (tools/stamp-integrity.mjs). HEAD is
# read whoever owns the checkout, as debian/rules reads it: a CI container runs as root over the runner's checkout, and
# git's dubious-ownership refusal left it empty, so every union render refused (clap-validator, wave n3)
SOURCE_COMMIT ?= $(shell git -c safe.directory='*' rev-parse HEAD 2>/dev/null)
install-contract:
	@test -n "$(INSTALL_CONTRACT_DIR)" || { echo "install-contract: no install-contract-dir.sh: install omx-contract-devel, or set OMX_CONTRACT_DIR to a checkout" >&2; exit 1; }
	@stage=$$(mktemp -d) && trap 'rm -rf "$$stage"' EXIT && mkdir -p "$$stage/plugins" && \
	  for f in $(DESCRIPTORS); do cp "$$f" "$$stage/plugins/$$(basename "$$f" .descriptor.json).json" || exit 1; done && \
	  node tools/stamp-integrity.mjs --commit "$(SOURCE_COMMIT)" "$$stage"/plugins/*.json && \
	  for f in $(CONTRACT_FILES); do cp "$$f" "$$stage/" || exit 1; done && \
	  sh $(INSTALL_CONTRACT_DIR) omx-plugins $(VERSION) "$$stage" $(DESTDIR)$(CONTRACTDIR)
	$(MAKE) -s install-labels-domain
# the labels domain: its document (contract.d/omx-plugin-labels, tools/gen.mjs) and the tree's catalogs/ beside it, staged
# as omx-contract's domain layout (<domain>/<domain>.json, <domain>/catalogs/<lang>.json) and installed by its script
install-labels-domain:
	@test -n "$(INSTALL_CONTRACT_DIR)" || { echo "install-labels-domain: no install-contract-dir.sh: install omx-contract-devel, or set OMX_CONTRACT_DIR to a checkout" >&2; exit 1; }
	@stage=$$(mktemp -d) && trap 'rm -rf "$$stage"' EXIT && mkdir -p "$$stage/contract.d/omx-plugin-labels/catalogs" && \
	  cp contract.d/omx-plugin-labels/omx-plugin-labels.json "$$stage/contract.d/omx-plugin-labels/" && \
	  cp $(wildcard $(LABELS_CATALOGS)/*.json) "$$stage/contract.d/omx-plugin-labels/catalogs/" && \
	  sh $(INSTALL_CONTRACT_DIR) --domain "$$stage/contract.d/omx-plugin-labels" $(DESTDIR)$(CONTRACTDIR) omx-plugins
# the install script the targets above run, for the checks that stage a contract directory the same way
print-install-contract-dir:
	@echo $(INSTALL_CONTRACT_DIR)
# lv2bench's two output shapes (Debian, Fedora lilv 0.26.4) are both read by the Zynthian bundle probe, with its refusals
lv2bench-ran:
	tools/test/lv2bench-ran-check.sh
# the selftest runs for a change that can move it (tools/ci-scope.sh)
ci-scope:
	tools/test/ci-scope-check.sh
no-ci-bridge:
	tools/test/no-ci-bridge-check.sh
release-same-pass:
	tools/test/release-same-pass-check.sh
# publish only by tagging: no publish input, no read of inputs.publish, every publish: and every step writing to the
# GitHub release held to github.event_name == 'push' && startsWith(github.ref, 'refs/tags/'); sabotaged first
release-publish-gate:
	tools/test/release-publish-gate-check.sh --self-test
	tools/test/release-publish-gate-check.sh
# a DEB job runs on its check-matrix cell's runner, never a hand-written runner or arch list
deb-cells:
	tools/test/workflow-deb-cells-check.sh --self-test
	tools/test/workflow-deb-cells-check.sh .
# a push releases the full matrix: release.yml's arch-matrix names both architectures of its format (owner 2026-11-26)
full-matrix:
	tools/test/workflow-full-matrix-check.sh --self-test
	tools/test/workflow-full-matrix-check.sh .
artifact-retention:
	tools/test/artifact-retention-check.sh --self-test
	tools/test/artifact-retention-check.sh .
# an ordinary CI run takes every omx package from the channel, never staging: the check ci.yml runs after builddep, sabotaged
from-channel:
	tools/from-channel-check.sh --self-test
contract-dir:
	tools/test/contract-dir-check.sh
	tools/test/contract-dir-check.sh --self-test
	tools/test/tree-contract-check.sh
install-devel: lib install-contract
	install -d $(DESTDIR)$(INCLUDEDIR)/omx-plugins $(DESTDIR)$(LIBDIR)/pkgconfig
	install -m644 $(HEADERS) $(DESTDIR)$(INCLUDEDIR)/omx-plugins/
	install -m644 $(LIB) $(DESTDIR)$(LIBDIR)/
	sed -e 's,@PREFIX@,$(PREFIX),' -e 's,@LIBDIR@,$(LIBDIR),' -e 's,@INCLUDEDIR@,$(INCLUDEDIR),' $(LIB_PC) \
	  > $(DESTDIR)$(LIBDIR)/pkgconfig/omx-plugins.pc
	chmod 644 $(DESTDIR)$(LIBDIR)/pkgconfig/omx-plugins.pc
clean:
	@for p in $(PLUGINS); do $(MAKE) -C $$p clean; done
	rm -rf $(LIB_B)

$(LIB): $(LIB_OBJS)
	rm -f $@
	$(AR) rcs $@ $^

$(LIB_B)/omx_clap_static.o: lib/omx_clap_static.c include/omx-plugins/clap_static.h | $(LIB_B)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) $(LIB_FLAGS) $(lib_cflags) -c -o $@ $<

# The CLAP face every plugin's descriptor file names, once in the archive.
$(LIB_B)/omx_clap_face.o: lib/omx_clap_face.c include/omx-plugins/clap_face.h include/omx-plugins/clap_rows.h include/omx-plugins/face.h include/omx-plugins/face_ids.h include/omx-plugins/face_meters.h include/omx-plugins/panel_description.h include/omx-plugins/param.h include/omx-plugins/param_contract.h include/omx-plugins/resource_hints.h include/omx-plugins/meter_ring.h include/omx-plugins/preset_file.h include/omx-plugins/number_text.h | $(LIB_B)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) $(LIB_FLAGS) $(lib_cflags) -c -o $@ $<

# The CLAP face the live-shell plugins share (omx-fbs, omx-hrp: include/omx-plugins/live_face.h), once in the archive.
$(LIB_B)/omx_live_clap_face.o: lib/omx_live_clap_face.c include/omx-plugins/live_clap_face.h include/omx-plugins/live_face.h include/omx-plugins/clap_rows.h include/omx-plugins/number_text.h | $(LIB_B)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) $(LIB_FLAGS) $(lib_cflags) -c -o $@ $<

# One rule per face: its generated headers sit in its own folder.
define face_rule
$(LIB_B)/$(notdir $(1:.c=.o)): $(1) $(wildcard $(dir $(1))*.h $(dir $(1))generated/*.h) include/omx-plugins/panel_description.h include/omx-plugins/param_contract.h include/omx-plugins/preset_file.h include/omx-plugins/number_text.h include/omx-plugins/face.h include/omx-plugins/resource_hints.h include/omx-plugins/clap_face.h | $(LIB_B)
	$$(CC) $$(CPPFLAGS) $$(CFLAGS) $$(LIB_WARN) $$(LIB_FLAGS) -I$(dir $(1))generated $$(lib_cflags) -c -o $$@ $$<
endef
$(foreach f,$(CLAP_FACES),$(eval $(call face_rule,$(f))))

# The prefix, libdir and includedir are filled at install; the version here.
$(LIB_PC): lib/omx-plugins.pc.in Makefile $(SPEC) | $(LIB_B)
	sed -e 's,@VERSION@,$(VERSION),' $< > $@

$(LIB_B):
	@mkdir -p $@

# The consumer's proof: install-devel into a stage, then a C host built only from the staged
# omx-plugins.pc (no -ldl, and dlopen must not be among its symbols) opens every face through the
# table. The ids it expects are each plugin folder's CLAP_ID, in folder order: the plugins' own; the
# test plugins' after `--test`, in their own table.
LIB_STAGE := $(abspath $(LIB_B)/stage)
CLAP_IDS   = $(foreach p,$(SHIP_PLUGINS),$(shell sed -n 's/^CLAP_ID *:= *//p' $(p)Makefile))
TEST_IDS   = $(foreach p,$(TEST_PLUGINS),$(shell sed -n 's/^CLAP_ID *:= *//p' $(p)Makefile))
lib-test: lib
	rm -rf $(LIB_STAGE)
	$(MAKE) -s install-devel DESTDIR= PREFIX=$(LIB_STAGE) LIBDIR=$(LIB_STAGE)/lib
	PKG_CONFIG_PATH=$(LIB_STAGE)/lib/pkgconfig$${PKG_CONFIG_PATH:+:$$PKG_CONFIG_PATH} && export PKG_CONFIG_PATH && \
	  $(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_WARN) $$($(PKG_CONFIG) --cflags omx-plugins) -o $(LIB_B)/static-table-host \
	    tools/test/static-table-host.c $(LDFLAGS) $$($(PKG_CONFIG) --libs omx-plugins)
	@if nm -u $(LIB_B)/static-table-host | grep -qw dlopen; then echo "FAIL static-table-host calls dlopen"; exit 1; fi
	@echo "PASS static-table-host links libomxplugins through omx-plugins.pc, without dlopen"
	$(LIB_B)/static-table-host $(CLAP_IDS) --test $(TEST_IDS)
version:
	@echo $(VERSION)
# every generated header, descriptor and LV2 plugin file states the release's version, the VERSION above
release-version:
	node tools/test/release-version-check.mjs --self-test
# a plugin's own version rises when its content changes, and only then (BUILDING.md, "A plugin's own version"):
# tools/plugin-versions.mjs against tools/plugin-versions.json, the record of the last release, with its self-test
plugin-versions:
	node tools/plugin-versions.mjs --self-test
	node tools/plugin-versions.mjs
# the record, at a release's own commit (refused on a tree plugin-versions is red on)
plugin-versions-record:
	node tools/plugin-versions.mjs --record
# a release of one plugin leaves every other plugin byte-identical (two builds compared; CI beside make reproducible)
release-identical:
	tools/test/release-identical-check.sh

clap-validate: all
	tools/clap-validate.sh build/clap-validator

# no workflow sizes its parallel jobs from the host's nproc (tools/no-host-nproc.sh: its self-test, then the scan)
.PHONY: test-no-host-nproc
test-no-host-nproc:
	sh tools/no-host-nproc.sh --self-test
	sh tools/no-host-nproc.sh

# The real-time gate (omx-dsp's omx-dsp-rt-gate, never a copy here): every function a host calls on its audio thread or
# its LV2 worker, walked down every call, red on what can allocate, lock, block, do I/O or log (tools/rt-gate.sh). First
# its own arms, a planted malloc among them (tools/test/rt-gate-test.sh). Judged here and in CI: every LV2 face, and the
# test plugins' CLAP faces. The shipped plugins' CLAP faces are rt-gate-clap's, which is red today and so no part of make
# test: the gate's CLAP roles hold no clap_host.request_callback and no clap_host.request_restart, which CLAP allows on
# any thread and these faces call. Those are the gate's tables to state, for every tree at once, and never excused here.
RT_GATE_CLAP = $(filter omx-test-%,$(notdir $(patsubst %/,%,$(PLUGINS))))
rt-gate:
	tools/test/rt-gate-test.sh
	tools/rt-gate.sh --faces lv2 --out build/rt-gate/lv2
	tools/rt-gate.sh --faces clap --out build/rt-gate/clap $(RT_GATE_CLAP)
	@echo "rt-gate: NOT judged here: the shipped plugins' CLAP faces (make rt-gate-clap)"
rt-gate-clap:
	tools/rt-gate.sh --faces clap --out build/rt-gate/clap

# The contract ratchet (omx-contract's omx-contract-ratchet, installed with omx-contract; never a copy here): every function
# a change touches, internal ones too, states PRE: and POST: (or doxygen's @pre and @post) in its doc comment and checks
# both, and a C struct that keeps state between calls says its invariant and checks it. Judged against the merge base with
# origin/devel (CONTRACT_BASE=<ref> names another), so only touched code is held to it. CI runs it on every pull request.
OMX_CONTRACT_RATCHET ?= omx-contract-ratchet
.PHONY: contract-ratchet
contract-ratchet:
	$(OMX_CONTRACT_RATCHET) --self-test
	$(OMX_CONTRACT_RATCHET) .
