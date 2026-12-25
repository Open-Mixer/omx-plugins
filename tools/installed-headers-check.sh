#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/installed-headers-check.sh — every header the devel package installs includes only headers it installs
# too. omx-plugins 0.23.0 installed eq32_core.h, whose line 25 is #include <omx-plugins/eq_family_core.h>, and
# no package installed that one: a consumer's first compile stopped on it. The check follows each installed
# header's include lines, <omx-plugins/x.h> against the stage's include/omx-plugins and "x.h" beside the header,
# and names every include that is not in the stage. Names that live outside this package (<clap/...>,
# <omx-dsp/...>, system) are another package's and are not checked here. It also reads that the spec's
# %files devel and the Debian omx-plugins-dev.install list the whole include directory, the only way the Makefile's
# derived HEADERS reach a package.
#
#   tools/installed-headers-check.sh               `make install-devel` into a scratch stage, then the check
#   tools/installed-headers-check.sh --self-test   hand-made stages: an include no one installs (named), a quoted
#                                                  one, a spec or .install missing the directory refuse; a right stage passes
# Exit: 0 pass, 1 refused, 2 the check could not run.
set -euo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)

# check <stage> <spec> <dev.install>: one line per refusal, the count is the status
check() {
  local stage=$1 spec=$2 inst=$3 bad=0 inc h dir
  dir=$stage/usr/include/omx-plugins
  [ -d "$dir" ] || { echo "FAIL installed-headers: $dir does not exist"; return 1; }
  while IFS= read -r h; do
    while IFS= read -r inc; do
      case $inc in
        omx-plugins/*) [ -f "$stage/usr/include/$inc" ] || { echo "FAIL installed-headers: ${h#"$stage"} includes <$inc>, which no package installs"; bad=$((bad + 1)); } ;;
      esac
    done < <(sed -n 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*<\(omx-plugins\/[^>]*\)>.*/\1/p' "$h")
    while IFS= read -r inc; do
      [ -f "$(dirname "$h")/$inc" ] || [ -f "$stage/usr/include/omx-plugins/$inc" ] || { echo "FAIL installed-headers: ${h#"$stage"} includes \"$inc\", which no package installs"; bad=$((bad + 1)); }
    done < <(sed -n 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*"\([^"]*\)".*/\1/p' "$h")
  done < <(find "$dir" -name '*.h' -type f | sort)
  awk '/^%files/{s=($2=="devel")} s' "$spec" | grep -qE '^%\{_includedir\}/omx-plugins/?$' \
    || { echo "FAIL installed-headers: the spec's %files devel does not list %{_includedir}/omx-plugins/ (the whole directory)"; bad=$((bad + 1)); }
  grep -qxE 'usr/include/omx-plugins/?' "$inst" \
    || { echo "FAIL installed-headers: debian/omx-plugins-dev.install does not list usr/include/omx-plugins (the whole directory)"; bad=$((bad + 1)); }
  return "$bad"
}

if [ "${1:-}" = --self-test ]; then
  scratch=$(mktemp -d "${TMPDIR:-/tmp}/installed-headers.XXXXXX"); trap 'rm -rf "$scratch"' EXIT
  fail=0
  tree() {
    rm -rf "$scratch/s" && mkdir -p "$scratch/s/usr/include/omx-plugins/sub"
    printf '#include <omx-plugins/b.h>\n#include <clap/clap.h>\n#include "c.h"\n' > "$scratch/s/usr/include/omx-plugins/a.h"
    : > "$scratch/s/usr/include/omx-plugins/b.h"; : > "$scratch/s/usr/include/omx-plugins/c.h"
    printf '%s\n' '%files devel' '%license LICENSE' '%{_includedir}/omx-plugins/' '%files contract' > "$scratch/spec"
    echo 'usr/include/omx-plugins' > "$scratch/inst"
  }
  arm() { local rc=0 out
    out=$(check "$scratch/s" "$scratch/spec" "$scratch/inst") || rc=$?
    if { [ "$2" = 0 ] && [ "$rc" -ne 0 ]; } || { [ "$2" = 1 ] && [ "$rc" -eq 0 ]; }; then
      echo "FAIL installed-headers self-test: arm '$1' exit $rc"; [ -z "$out" ] || echo "$out"; fail=1
    else echo "ok   installed-headers self-test: $1 ($([ "$rc" -eq 0 ] && echo passes || echo "refused: ${out%%$'\n'*}"))"; fi; }
  tree; arm "a right stage" 0
  tree; rm "$scratch/s/usr/include/omx-plugins/b.h"; arm "an <omx-plugins/> include no one installs" 1
  tree; rm "$scratch/s/usr/include/omx-plugins/c.h"; arm "a quoted include no one installs" 1
  tree; echo '%files devel' > "$scratch/spec"; arm "a spec that does not list the include directory" 1
  tree; echo 'usr/lib/*' > "$scratch/inst"; arm "a .install that does not list the include directory" 1
  exit "$fail"
fi

stage=$(mktemp -d "${TMPDIR:-/tmp}/installed-headers.XXXXXX"); trap 'rm -rf "$stage"' EXIT
make -s -C "$HERE" install-devel DESTDIR="$stage" PREFIX=/usr LIBDIR=/usr/lib >/dev/null || { echo "installed-headers: make install-devel failed"; exit 2; }
rc=0; check "$stage" "$HERE/packaging/omx-plugins.spec" "$HERE/debian/omx-plugins-dev.install" || rc=1
[ "$rc" -eq 0 ] && echo "ok   installed-headers: every installed header's omx-plugins includes are installed"
exit "$rc"
