#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# deps-check.sh — no version relation on a package of ours is typed by hand (the devel wave of 2026-11-24, #221): not in
# packaging/omx-plugins.spec, debian/control, lib/omx-plugins.pc.in, the Makefiles or their template. A build uses what is
# installed; a relation that must exist is generated (soname dependencies, `= %{version}-%{release}`). A third party's
# floor (Node.js) stays, with no ceiling, but not CLAP's: the headers are named without a version, because a floor above
# the one the distribution serves (1.2.10 beside Fedora 45's 1.2.7) made the devel package impossible to install from a
# channel that does not carry our own clap-devel. Also held here: no Breaks, Replaces, Conflicts or Obsoletes between our
# packages but a MOVE's (a package another source shipped that a package here now takes over, carried for one release:
# the spec's Obsoletes + Provides, debian/control's Replaces + Breaks + Provides, all four present), the recommendation of
# omx-panel, NO dependency on any package of plugin-hostd, its daemon, development package or contract (owner 2026-12-03:
# our plugins run in any host; owner 2026-12-17/18: the format tables and the preset schema, the contract's last reasons,
# are omx-clap's), and debian/rules running make test.
#
#   tools/deps-check.sh              the check
#   tools/deps-check.sh --self-test  each sabotage must go red
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OURS='((lib)?(omx|plugin)-[a-z0-9-]+|libomx[a-z0-9-]+)'
# the moves, each "<old package>:<the package here that takes it over>": openmixer-lv2-hrp, omx-hrp.lv2's package in
# openmixer up to 0.2.12. A move's relations live one release; its entry goes with them.
MOVED='openmixer-lv2-hrp:lv2'

say() { echo "deps-check: $1" >&2; fail=1; }
# check <root>: PRE <root> holds packaging/omx-plugins.spec, debian/, lib/omx-plugins.pc.in, the Makefiles, contract/ and
# plugins/. POST one line on stderr for each refusal; the status is 0 exactly when there is none
check() {
  local root="$1" fail=0 spec="$1/packaging/omx-plugins.spec" control="$1/debian/control" hits
  hits=$(sed '/^%changelog/q' "$spec" | grep -nE "^(BuildRequires|Requires|Recommends|Suggests)[(:].*$OURS[^ ]* *(>=|<=?|=) *[0-9]" || true)
  [ -z "$hits" ] || say "the spec types a version of a package of ours: $hits"
  hits=$(tr ',' '\n' < "$control" | grep -nE "$OURS \((>=|<<|<=|=) *[0-9]" || true)
  [ -z "$hits" ] || say "debian/control types a version of a package of ours: $hits"
  hits=$({ sed '/^%changelog/q' "$spec"; tr ',' '\n' < "$control"; } | grep -E '(clap-devel|clap-headers|pkgconfig\(clap\)) *\(?(>=|<<|<=|=|>|<)' || true)
  [ -z "$hits" ] || say "the CLAP headers have a version, they are named without one: $hits"
  hits=$(grep -nE '^Requires:.*(>=|<|=)' "$root/lib/omx-plugins.pc.in" || true)
  [ -z "$hits" ] || say "omx-plugins.pc.in types a version: $hits"
  hits=$(cd "$root" && grep -nE 'atleast-version|OMXDSP_MIN' Makefile recipes/templates/plugin/Makefile.tmpl plugins/*/Makefile || true)
  [ -z "$hits" ] || say "a Makefile checks a version: $hits"
  hits=$(cd "$root" && grep -lE '"requires": \{|"omx-contract-schema"' contract/*.json plugins/*/*.descriptor.json || true)
  [ -z "$hits" ] || say "a requires is a map of floors: $hits"
  # no ceiling on any dependency, a third party's included
  if sed '/^%changelog/q' "$spec" | grep -E '^(BuildRequires|Requires|Recommends|Suggests)[(:].*<' > /dev/null; then say "the spec states a ceiling (<) on a dependency"; fi
  if grep -vE '^(Breaks|Replaces|Conflicts):' "$control" | grep '(<' > /dev/null; then say "debian/control states a ceiling (<< or <) on a dependency"; fi
  # no Breaks, Replaces or Conflicts between any of our packages, a package of this source included, but a move's
  local moved_re m old sub
  moved_re=$(for m in $MOVED; do printf '%s|' "${m%%:*}"; done); moved_re="(${moved_re%|})"
  hits=$(grep -E '^(Breaks|Replaces|Conflicts):' "$control" | grep -vE "^(Breaks|Replaces): $moved_re \(<< [0-9.]+~\)$" || true)
  [ -z "$hits" ] || say "debian/control has a Breaks, Replaces or Conflicts field that is no move's: $hits"
  if sed '/^%changelog/q' "$spec" | grep -E '^Conflicts:' > /dev/null; then say "the spec has a Conflicts line"; fi
  hits=$(sed '/^%changelog/q' "$spec" | grep -E '^Obsoletes:' | grep -vE "^Obsoletes: $moved_re < [0-9.]+$" || true)
  [ -z "$hits" ] || say "the spec has an Obsoletes line that is no move's: $hits"
  # each move whole, on the package that takes it over: an Obsoletes without its Provides, or a Replaces without its
  # Breaks, is the half of a move an upgrade fails on
  for m in $MOVED; do
    old=${m%%:*} sub=${m#*:}
    for f in "Obsoletes: $old < " "Provides: $old = " "Provides: $old%{?_isa} = "; do
      sed -n "/^%package $sub\$/,/^%description $sub\$/p" "$spec" | grep -qF "$f" || say "the spec's $sub package does not carry the move of $old ($f)"
    done
    for f in "Replaces: $old (<< " "Breaks: $old (<< " "Provides: $old (= "; do
      sed -n "/^Package: omx-plugins-$sub\$/,/^Description:/p" "$control" | grep -qF "$f" || say "debian/control's omx-plugins-$sub does not carry the move of $old ($f)"
    done
  done
  # the LV2 package recommends omx-panel, so omx-modgui-sync (the host's MOD GUI generator) is there; plugin-hostd at run time
  sed -n '/^%package lv2$/,/^%description lv2$/p' "$spec" | grep -x 'Recommends: omx-panel' > /dev/null || say "the spec's lv2 package does not recommend omx-panel (omx-modgui-sync)"
  sed -n '/^Package: omx-plugins-lv2$/,/^Description:/p' "$control" | grep -x 'Recommends: omx-panel' > /dev/null || say "debian/control's omx-plugins-lv2 does not recommend omx-panel (omx-modgui-sync)"
  # no dependency on the plugin-hostd daemon (owner 2026-12-03): the round trip through it is plugin-hostd's own CI
  ! grep -qE '^BuildRequires: plugin-hostd(-devel|-contract)?$' "$spec" || say "the spec builds against a package of plugin-hostd (daemon, development package or contract)"
  ! grep -qE '^(Requires|Recommends|Suggests): plugin-hostd$' "$spec" || say "the spec names the plugin-hostd daemon at run time"
  ! grep -qE '^ *plugin-hostd(-dev|-contract)?( <!nocheck>)?,?$' "$control" || say "debian/control builds against a package of plugin-hostd (daemon, development package or contract)"
  ! grep -qE '^(Depends|Recommends|Suggests):.*\bplugin-hostd\b([^-]|$)' "$control" || say "debian/control names the plugin-hostd daemon at run time"
  # the DEB build runs the generator checks as the RPM build does: the omx-contract command is a build dependency
  if grep -q 'NO-CONTRACT-COMMAND\|make test-faces' "$root/debian/rules"; then say "debian/rules skips the generator checks where the omx-contract command is absent: it is a Build-Depends, run make test"; fi
  grep -q 'make test\b\|\$(MAKE) test OMX_LV2_SPEC_DIR' "$root/debian/rules" || say "debian/rules does not run make test"
  return "$fail"
}

if [ "${1:-}" = --self-test ]; then
  scratch="$(mktemp -d)"; trap 'rm -rf "${scratch:?}"' EXIT
  fail=0
  for s in spec-floor spec-ceiling control-floor clap-spec clap-control pc-floor makefile-check map-requires breaks obsoletes moved-conflicts moved-half-spec moved-half-control panel-recommends hostd-recommends hostd-contract hostd-builddep hostd-devel rules-skip; do
    t="$scratch/$s"; mkdir -p "$t"
    (cd "$HERE" && tar -cf - packaging debian lib/omx-plugins.pc.in Makefile recipes/templates contract plugins/*/Makefile plugins/*/*.descriptor.json) | tar -xf - -C "$t"
    case "$s" in
      spec-floor) sed -i 's/^BuildRequires: omx-dsp-devel$/BuildRequires: omx-dsp-devel >= 0.34.0/' "$t/packaging/omx-plugins.spec" ;;
      spec-ceiling) sed -i 's/^BuildRequires: make$/BuildRequires: (make with make < 9)/' "$t/packaging/omx-plugins.spec" ;;
      control-floor) sed -i 's/libomxdsp-dev,/libomxdsp-dev (>= 0.34.0~),/' "$t/debian/control" ;;
      clap-spec) sed -i 's/^Requires: clap-devel$/Requires: clap-devel >= 1.2.10/' "$t/packaging/omx-plugins.spec" ;;
      clap-control) sed -i 's/ clap-headers,/ clap-headers (>= 1.2.10~),/' "$t/debian/control" ;;
      pc-floor) sed -i 's/^Requires: omx-dsp,/Requires: omx-dsp >= 0.34.0,/' "$t/lib/omx-plugins.pc.in" ;;
      makefile-check) sed -i 's/--exists omx-dsp/--atleast-version=0.34.0 omx-dsp/' "$t/plugins/omx-eq8/Makefile" ;;
      map-requires) sed -i '1a "requires": {' "$t/contract/plugin-face.json" ;;
      breaks) sed -i 's/^Package: omx-plugins-lv2$/&\nBreaks: omx-panel/' "$t/debian/control" ;;
      obsoletes) sed -i 's/^Name:.*/&\nObsoletes: omx-x/' "$t/packaging/omx-plugins.spec" ;;
      moved-conflicts) sed -i 's/^Breaks: openmixer-lv2-hrp /Conflicts: openmixer-lv2-hrp /' "$t/debian/control" ;;
      moved-half-spec) sed -i '/^Provides: openmixer-lv2-hrp = /d' "$t/packaging/omx-plugins.spec" ;;
      moved-half-control) sed -i '/^Breaks: openmixer-lv2-hrp /d' "$t/debian/control" ;;
      panel-recommends) sed -i '/^Recommends: omx-panel$/d' "$t/packaging/omx-plugins.spec" ;;
      hostd-recommends) sed -i 's/^Name:.*/&\nRecommends: plugin-hostd/' "$t/packaging/omx-plugins.spec" ;;
      hostd-builddep) sed -i 's/^               omx-clap-host <!nocheck>$/               plugin-hostd <!nocheck>,\n&/' "$t/debian/control" ;;
      hostd-devel) sed -i 's/^BuildRequires: omx-clap-host$/BuildRequires: plugin-hostd-devel\n&/' "$t/packaging/omx-plugins.spec" ;;
      hostd-contract) sed -i 's/^BuildRequires: omx-clap-host$/&\nBuildRequires: plugin-hostd-contract/' "$t/packaging/omx-plugins.spec" ;;
      rules-skip) sed -i '$a # make test-faces' "$t/debian/rules" ;;
    esac
    if (cd "$t" && find . -type f -exec cmp -s {} "$HERE/{}" \; -o -type f -print) > "$scratch/planted"; [ -s "$scratch/planted" ]; then :; else echo "SABOTAGE $s: PLANTED NOTHING"; fail=1; fi
    if (check "$t") >/dev/null 2>&1; then echo "SABOTAGE $s: STAYED GREEN"; fail=1; else echo "SABOTAGE $s: red"; fi
  done
  (check "$HERE") >/dev/null || { echo "self-test: the unsabotaged check is not green" >&2; exit 1; }
  [ "$fail" = 0 ] || exit 1
  echo "deps-check self-test: every sabotage red"
  exit 0
fi

check "$HERE"
echo "deps-check: no version of a package of ours is typed"
