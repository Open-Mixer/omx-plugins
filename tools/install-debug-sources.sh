#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/install-debug-sources.sh <destdir> <binary>...: the sources the binaries' debug info names, installed where it
# names them (BUILDING.md, "The debug sources"). Every face is compiled with -ffile-prefix-map=<tree>=$DEBUG_SRC, so its
# debug info names each source as $DEBUG_SRC/<the source's path in the tree>; rpm's find-debuginfo collects only the
# sources under the build directory, and none is there, so the spec installs them with this. debugedit lists the
# names (-l, on a copy of each binary: it rewrites what it reads); each listed file of the tree is installed under
# <destdir>$DEBUG_SRC. Exit 1, naming it, for a listed source that is not a file of the tree, and when no binary names
# any (a map that no longer says $DEBUG_SRC); exit 2 when debugedit is missing.
set -eu
DEBUG_SRC=${DEBUG_SRC:-/usr/src/debug/omx-plugins}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
DEST=${1:?destdir}; shift
command -v debugedit >/dev/null 2>&1 || { echo "install-debug-sources: debugedit is not installed (rpm's debugedit package)" >&2; exit 2; }
T=$(mktemp -d "${TMPDIR:-/tmp}/debug-sources.XXXXXX")
trap 'rm -rf "$T"' EXIT
: > "$T/all"
for b in "$@"; do
  cp "$b" "$T/copy"
  debugedit -n -b "$DEBUG_SRC" -d "$DEBUG_SRC" -l "$T/list" "$T/copy"
  # a directory, and the compiler's pseudo-files (<built-in>, <artificial> of LTO), as find-debuginfo leaves them out
  tr '\0' '\n' < "$T/list" | grep -v -e '/$' -e '/<[^/]*>$' -e '^<[^/]*>$' >> "$T/all" || true
done
LC_ALL=C sort -u "$T/all" > "$T/sources"
n=$(grep -c . "$T/sources" || true)
[ "$n" -gt 0 ] || { echo "install-debug-sources: the debug info of $# binaries names no source under $DEBUG_SRC: is the tree still mapped there (-ffile-prefix-map)?" >&2; exit 1; }
fail=0
while read -r s; do
  case "$s" in /*|*../*) echo "install-debug-sources: $DEBUG_SRC/$s is not a path in the tree" >&2; fail=1; continue;; esac
  if [ -f "$ROOT/$s" ]; then install -Dm644 "$ROOT/$s" "$DEST$DEBUG_SRC/$s"
  else echo "install-debug-sources: the debug info names $DEBUG_SRC/$s, which is no file of the tree" >&2; fail=1; fi
done < "$T/sources"
[ "$fail" -eq 0 ] && echo "install-debug-sources: $n sources of $# binaries in $DEST$DEBUG_SRC"
exit "$fail"
