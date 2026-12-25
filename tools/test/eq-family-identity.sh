#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# eq-family-identity.sh [<ref>] — the channel EQ's ONE family core header (include/omx-plugins/eq_family_core.h,
# Open-Mixer/omx-plugins#298) against the per-variant core headers it replaced, bit for bit, for omx-eq8, omx-eq16 and
# omx-eq32 (tools/test/eq-family-identity.c: an impulse, a logarithmic sweep and white noise, at every rate the contract
# declares, under the defaults, every band engaged and seeded random values, in uneven blocks, in place on every other
# block):
#
#   identity  each variant's core from this tree: <ref>'s output, bit for bit.
#   sabotage  each variant's core with the family header's Q of every band 1 % off: NOT <ref>'s output (the guard of the
#             identity arm, broken on purpose; it must go red).
#
# <ref> is by default the newest first-parent commit whose eq8_core.h does not include the family header; both
# sides are built against the omx-dsp installed (the one this tree builds with). Exit 0 when every arm is as stated,
# 1 when one is not, 2 when a side cannot be built.
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd -P)
REF=${1:-}
# a release tarball (a package's %check) has no history to build the old headers from: said, never silent
if [ -z "$REF" ] && [ "$(git -C "$ROOT" rev-parse --show-toplevel 2>/dev/null)" != "$ROOT" ]; then
  echo "eq-family-identity: NOTE no git history here (a release tarball): the per-variant cores cannot be built, nothing compared; CI's make test runs it" >&2
  exit 0
fi
if [ -z "$REF" ]; then
  # the core is eq8_core.h since the standard names (n23) and omx_eq8_core.h before; the family header is named the same way
  for c in $(git -C "$ROOT" rev-list --first-parent HEAD); do
    core=$(git -C "$ROOT" show "$c:plugins/omx-eq8/eq8_core.h" 2>/dev/null || git -C "$ROOT" show "$c:plugins/omx-eq8/omx_eq8_core.h" 2>/dev/null) || continue
    printf '%s\n' "$core" | grep -q 'eq_family_core\.h' || { REF=$c; break; }
  done
fi
[ -n "$REF" ] || { echo "eq-family-identity: no commit holds the per-variant EQ cores" >&2; exit 2; }
W=$(mktemp -d)
trap 'rm -rf "$W"' EXIT INT TERM
PKG_CONFIG=${PKG_CONFIG:-pkg-config}
CC=${CC:-cc}
CFLAGS_ID="-O2 -std=gnu11 -Wall -Wextra -Werror $($PKG_CONFIG --cflags omx-dsp omx-contract omx-clap clap)"
LIBS_ID="$($PKG_CONFIG --libs omx-dsp) -lm"
VARIANTS="8 16 32"

mkdir -p "$W/old" "$W/sab/plugins"
git -C "$ROOT" archive "$REF" include $(for n in $VARIANTS; do printf 'plugins/omx-eq%s ' "$n"; done) | tar -x -C "$W/old"
# <ref> may be from before the standard names: the names it reads from other packages become today's by omx-contract's
# migrate-names table (a tree already in them is left as it is), its own files keep the names they had
command -v omx-contract >/dev/null || { echo "eq-family-identity: omx-contract is not installed: <ref>'s tree cannot be given today's names" >&2; exit 2; }
(cd "$W/old" && omx-contract migrate-names . >/dev/null) || { echo "eq-family-identity: omx-contract migrate-names refused <ref>'s tree" >&2; exit 2; }
# <ref> includes the resource hints' header by its first owner's path; omx-clap's host.h brings the type, whoever owns it
grep -rlF '<omx-contract/resource_hints.h>' "$W/old" | while read -r f; do sed -i 's|<omx-contract/resource_hints.h>|<omx-clap/host.h>|' "$f"; done
cp -r "$ROOT/include" "$W/sab/"
for n in $VARIANTS; do cp -r "$ROOT/plugins/omx-eq$n" "$W/sab/plugins/"; done
sed -i 's/a_q\[b\] = values\[OMX_EQ_FAMILY_BAND(b, Q)\];/a_q[b] = values[OMX_EQ_FAMILY_BAND(b, Q)] * 1.01f;/' "$W/sab/include/omx-plugins/eq_family_core.h"
! cmp -s "$ROOT/include/omx-plugins/eq_family_core.h" "$W/sab/include/omx-plugins/eq_family_core.h" ||
  { echo "eq-family-identity: the sabotage found nothing to break in eq_family_core.h" >&2; exit 2; }

# out <side> <tree> <n>: the output of variant <n>'s core from <tree>, in $W/<side>-<n>.f32
out() {
  d=$2/plugins/omx-eq$3
  # the variant's core header, as this tree names it: eq<n>_core.h, or omx_eq<n>_core.h in a tree from before the standard names
  core=eq$3_core.h
  [ -f "$d/$core" ] || core=omx_$core
  # shellcheck disable=SC2086
  $CC $CFLAGS_ID -DV=EQ$3 -Dv=eq$3 -DT=Eq$3 -DCORE_H="$core" -I"$d" -I"$d/generated" -I"$2/include" -o "$W/$1-$3" \
    "$ROOT/tools/test/eq-family-identity.c" $LIBS_ID || { echo "eq-family-identity: omx-eq$3's core ($1) does not build" >&2; exit 2; }
  "$W/$1-$3" > "$W/$1-$3.f32" 2> "$W/$1-$3.log" || { echo "eq-family-identity: omx-eq$3's core ($1) did not run" >&2; exit 2; }
}
fail=0
for n in $VARIANTS; do
  out old "$W/old" "$n"
  out new "$ROOT" "$n"
  out sab "$W/sab" "$n"
  bytes=$(wc -c < "$W/old-$n.f32")
  if cmp -s "$W/old-$n.f32" "$W/new-$n.f32"; then echo "eq-family-identity: omx-eq$n identity: green, $bytes bytes bit for bit ($REF)"
  else echo "eq-family-identity: omx-eq$n identity: RED, the family core's output is not $REF's" >&2; fail=1; fi
  if cmp -s "$W/old-$n.f32" "$W/sab-$n.f32"; then echo "eq-family-identity: omx-eq$n sabotage: RED, a Q 1 % off was not seen" >&2; fail=1
  else echo "eq-family-identity: omx-eq$n sabotage: red as it must be (a Q 1 % off is seen)"; fi
done
exit $fail
