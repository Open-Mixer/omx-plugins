#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/test/reproducible-check.sh — a plugin built from the same sources is the same bytes, wherever and whenever it
# was built. A plugin's qualification pin is the SHA-256 of the files a host loads (plugin-qualify: the .clap, the LV2
# bundle's binary), and a record applies while those files are unchanged; a byte that is not the plugin's (the build
# directory in the debug info, a date, a random build id) would change the pin of a plugin nobody changed and force a
# re-qualification for nothing. The tree is copied twice, to two directories of different names and depths, each
# built with `make all` (CFLAGS and LDFLAGS from the environment, so CI can hand it the distribution's flags), and every
# built plugin file is compared: plugins/*/build/*.clap and every file of plugins/*/build/*.lv2/.
#
#   tools/test/reproducible-check.sh [plugins/<stem>...]   the check (no stem: every plugin); exit 1 names each file
#                                                          whose two builds differ, exit 2 a build that failed
#   tools/test/reproducible-check.sh --self-test           the check over a sabotaged build, one plugin: a random build id
#                                                          (LDFLAGS -Wl,--build-id=uuid) and the build directory baked into
#                                                          the binary (a later -fdebug-prefix-map undoing the tree's map)
#                                                          each go red; the plain build passes
# Scratch lives under build/tmp/reproducible, removed on success. `make reproducible`; CI runs it beside `make test`.
set -euo pipefail
# the physical path (pwd -P): make -C resolves each build's directory, so the compiler's working directory (DW_AT_comp_dir)
# never carries a symlink; a logical ROOT (/home -> /var/home, a symlinked checkout) gave the self-test's map a prefix the
# compiler never sees, and the planted build directory read 0 where it wants 1
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)
SCRATCH=$ROOT/build/tmp/reproducible
J=${J:-${OMX_JOBS:-2}}

# copy <dest>: the tree's sources into <dest>, without any build output or git directory
copy() {
  mkdir -p "$1"
  (cd "$ROOT" && tar --exclude=./.git --exclude=./build --exclude='./plugins/*/build' -cf - .) | tar -xf - -C "$1"
}

# build <dest> <stem>...: make the shared library and each plugin in <dest>; the sums of every built plugin file on stdout
build() {
  local d=$1; shift
  make -s -C "$d" -j"$J" lib >"$d.log" 2>&1 || { echo "reproducible: the library did not build in $d (tail of $d.log):" >&2; tail -15 "$d.log" >&2; return 2; }
  for s in "$@"; do
    make -s -C "$d/plugins/$s" -j"$J" all >>"$d.log" 2>&1 || { echo "reproducible: $s did not build in $d (tail of $d.log):" >&2; tail -15 "$d.log" >&2; return 2; }
  done
  (cd "$d" && for s in "$@"; do find "plugins/$s/build" -maxdepth 1 -name '*.clap' -type f; find "plugins/$s/build" -path '*.lv2/*' -type f; done | LC_ALL=C sort | xargs -r sha256sum)
}

# check <label> <stem>...: two builds at two paths, compared; 0 identical, 1 some differ, 2 a build failed
check() {
  local label=$1; shift
  local one=$SCRATCH/$label/one/omx-plugins two=$SCRATCH/$label/a-second/deeper/tree/omx-plugins-elsewhere
  rm -rf "$SCRATCH/$label"
  copy "$one"; copy "$two"
  local a b rc=0
  a=$(build "$one" "$@") || return 2
  b=$(build "$two" "$@") || return 2
  local n same
  n=$(printf '%s\n' "$a" | grep -c . || true)
  [ "$n" -gt 0 ] || { echo "reproducible: $label: no plugin file was built" >&2; return 2; }
  same=$(LC_ALL=C comm -12 <(printf '%s\n' "$a" | LC_ALL=C sort) <(printf '%s\n' "$b" | LC_ALL=C sort) | grep -c . || true)
  if [ "$same" -ne "$n" ]; then
    rc=1
    LC_ALL=C diff <(printf '%s\n' "$a" | sort -k2) <(printf '%s\n' "$b" | sort -k2) | sed -n 's/^< [0-9a-f]* *//p' | while read -r f; do echo "reproducible: NOT REPRODUCIBLE $f (two builds of the same sources differ)"; done || true
  fi
  echo "reproducible: $label: $same of $n plugin files identical across two builds at two paths ($# plugins)"
  [ "$rc" -ne 0 ] || rm -rf "$SCRATCH/$label"
  return "$rc"
}

stems() {
  if [ $# -gt 0 ]; then for p in "$@"; do basename "$p"; done
  else for m in "$ROOT"/plugins/*/Makefile; do basename "$(dirname "$m")"; done; fi
}

if [ "${1:-}" = --self-test ]; then
  one=omx-eq8
  fail=0
  check self-plain "$one" || { echo "FAIL reproducible self-test: the plain build of $one is not reproducible"; fail=1; }
  rc=0; LDFLAGS="${LDFLAGS:-} -Wl,--build-id=uuid" check self-uuid "$one" >/dev/null || rc=$?
  [ "$rc" -eq 1 ] && echo "PASS reproducible self-test: a random build id is red" || { echo "FAIL reproducible self-test: a random build id read $rc, want 1"; fail=1; }
  # the last matching map wins, and LDFLAGS come last on a face's one compile-and-link line: mapping the scratch root
  # back onto itself undoes the tree's -ffile-prefix-map and puts each build's own directory in its debug info
  rc=0; LDFLAGS="${LDFLAGS:-} -fdebug-prefix-map=$SCRATCH=$SCRATCH" check self-path "$one" >/dev/null || rc=$?
  [ "$rc" -eq 1 ] && echo "PASS reproducible self-test: the build directory in the binary is red" || { echo "FAIL reproducible self-test: the build directory in the binary read $rc, want 1"; fail=1; }
  rm -rf "$SCRATCH"
  exit "$fail"
fi

mapfile -t S < <(stems "$@")
check all "${S[@]}"
