#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/test/rt-gate-test.sh: tools/rt-gate.sh (omx-dsp-rt-gate over the faces) held by planted violations. Every arm
# works in a scratch copy of the shared faces and three plugins: omx-comp (reads no tempo), omx-delay (reads one) and
# omx-hrp (an LV2 worker). The copy unchanged is green first, so a red is the plant's; each plant is named by the gate's
# code, symbol and root. The driver's own guards come last: whatever leaves a face unjudged is exit 2, never a pass.
#
# Needs omx-dsp-rt-gate and the faces' build dependencies (BUILDING.md).
set -u
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd) || exit 2
GATE=${OMX_RT_GATE:-omx-dsp-rt-gate}
GATE=$(command -v "$GATE") || { echo "rt-gate-test: $GATE is not installed: install the package omx-dsp-rt-gate" >&2; exit 2; }
W=$(mktemp -d) || exit 2
trap 'rm -rf "$W"' EXIT
fail=0
fresh() { # a clean copy in $W/t
  rm -rf "$W/t" && mkdir -p "$W/t/plugins" "$W/t/tools" && cp -r "$HERE/lib" "$HERE/include" "$W/t/" &&
    cp "$HERE/tools/rt-gate.sh" "$W/t/tools/" || exit 2
  for p in omx-comp omx-delay omx-hrp; do
    mkdir "$W/t/plugins/$p" && cp -r "$HERE/plugins/$p"/{Makefile,generated,*.[ch]} "$W/t/plugins/$p/" || exit 2
  done
}
# plant <file> <sed expression>: one edit of the copy; an edit that changes nothing is a broken arm, not a proof
plant() {
  cp "$W/t/$1" "$W/before" && sed -i "$2" "$W/t/$1"
  ! cmp -s "$W/before" "$W/t/$1" || { echo "FAIL the plant in $1 changed nothing"; fail=1; }
}
gate() { "$W/t/tools/rt-gate.sh" --out "$W/out" --faces "$@" 2>&1; }
# arm <name> <exit> <pattern> <command...>
arm() {
  local name=$1 want=$2 pat=$3 out rc
  shift 3
  out=$("$@"); rc=$?
  if [ "$rc" -eq "$want" ] && grep -qE -- "$pat" <<<"$out"; then echo "PASS $name"; return; fi
  echo "FAIL $name: exit $rc, wanted $want and a line of /$pat/"; tail -8 <<<"$out" | sed 's/^/    /'; fail=1
}
DENORMALS='s|^  omx_denormals_off();$|  omx_denormals_off(); free(malloc(8));|'

fresh
arm "control: the copy's LV2 faces are green, the worker's roots among them" 0 'rt-gate: 3 faces, [0-9]+ roots, 0 red, 0 not judged' gate lv2
arm "control: the worker face's two worker roots and its result were judged" 0 '^3$' grep -cE '^ROOT hrp_[a-z_]+\[(worker|audio)\] LV2_Worker_Interface\.' "$W/out/omx-hrp.lv2.txt"

# the positive control: a malloc on the audio path, in both formats' faces
plant lib/omx_lv2_face.c "$DENORMALS"
arm "a malloc planted in the LV2 run is red, by name" 1 'RT-ALLOC malloc at .*omx_lv2_face.c:[0-9]+:[0-9]+ via omx_lv2_face_run\[audio\]' gate lv2 omx-comp
fresh
# the CLAP control arm's other half: before the plant the shipped CLAP faces read no line of the plant's kind (they are
# red on two host callbacks the gate's CLAP roles do not name, see the Makefile's rt-gate)
none_of() { gate clap omx-comp omx-hrp >/dev/null; grep -hE "$1" "$W"/out/omx-*.clap.txt && return 1; grep -hE '^SUMMARY' "$W"/out/omx-*.clap.txt; }
arm "the CLAP faces, no malloc planted, read no allocation, lock, block, I/O or log" 0 '^SUMMARY roots=[1-9]' none_of '^RT-(ALLOC|LOCK|BLOCK|IO|LOG) '
plant lib/omx_clap_face.c "$DENORMALS"
arm "a malloc planted in the CLAP process is red, by name" 1 'RT-ALLOC malloc at .*omx_clap_face.c:[0-9]+:[0-9]+ via g_process\[audio\]' gate clap omx-comp

# below the shared face: a sleep in one plugin's own core
fresh; plant plugins/omx-comp/comp_core.h '1i #include <unistd.h>'
plant plugins/omx-comp/comp_core.h 's|^\(  *omx_comp_core_run(.*\)$|  usleep(1); \1|'
arm "a sleep planted in a plugin's core is red" 1 'RT-BLOCK usleep at .*comp_core.h' gate lv2 omx-comp

# an indirect call no function is stored for
fresh; plant plugins/omx-delay/omx_delay_lv2.c '/^ *\.tempo = /d'
arm "a face that reads a tempo and names no function for it is red" 1 'RT-INDIRECT s->face->tempo' gate lv2 omx-delay

# the worker: its own thread may not allocate, and its result crosses by value
fresh; plant plugins/omx-hrp/omx_hrp_lv2.c 's|^  omx_hrp_lv2_answer(.*|  free(malloc(8));\n&|'
arm "a malloc planted in the LV2 worker is red, by name" 1 'RT-ALLOC malloc at .*via hrp_work\[worker\]' gate lv2 omx-hrp

fresh; plant plugins/omx-hrp/omx_hrp_lv2.c 's|omx_hrp_lv2_adopt(&f->core, &set)|omx_hrp_lv2_adopt(\&f->core, (const OmxHrpLv2Set *)data)|'
arm "the worker's body adopted in place, not by value, is red" 1 'RT-RESULT .*hrp_work_response' gate lv2 omx-hrp

# a descriptor whose fields are not named derives no root: not judged, never green
fresh; plant include/omx-plugins/lv2_face.h 's|\.run = ||'
arm "a run the gate cannot derive is not judged" 2 'NOT-JUDGED' gate lv2 omx-comp

# the driver's guards
missing() { OMX_RT_GATE=/nonexistent/omx-dsp-rt-gate gate lv2 omx-comp; }
fresh
arm "the gate not installed is exit 2" 2 'is not installed' missing
arm "a plugin the tree does not have is exit 2" 2 'no plugin omx-nothing' gate lv2 omx-nothing
src=$(cd "$(dirname "$GATE")/../share/omx-dsp/rt-gate" && pwd) || exit 2
cp -r "$src" "$W/rt-gate" # the tables, the tags and the kernels' graphs
copied() { OMX_RT_GATE_DATA=$W/rt-gate gate lv2 omx-comp; }
arm "a copy of the gate's tables, unchanged, is green" 0 '0 red, 0 not judged' copied
: >"$W/rt-gate/tables/forbidden.tbl"
arm "the forbidden list emptied is exit 2" 2 '1 not judged' copied
cp "$src/tables/forbidden.tbl" "$W/rt-gate/tables/" && : >"$W/rt-gate/tables/lv2.abi"
arm "the ABI's roles emptied is exit 2" 2 '1 not judged' copied
rm "$W/t/plugins/omx-comp/omx_comp_lv2.c"
arm "a unit the build names and the tree lacks is exit 2" 2 '1 not judged' gate lv2 omx-comp

[ "$fail" -eq 0 ] || { echo "rt-gate-test: FAILED"; exit 1; }
echo "rt-gate-test: ok"
