#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/rt-gate.sh [--faces clap|lv2|all] [--out DIR] [--jobs N] [plugin ...]
#
# omx-dsp-rt-gate (omx-dsp's static real-time gate) over the faces the tree builds: from every function a host calls on
# its audio thread or its LV2 worker, down every call, red on code that can allocate, lock, block, do I/O or log. A
# face's units and flags are read from the plugin's own build (`make -n`), so what is judged is what ships. One report
# a face in DIR (default build/rt-gate): <plugin>.<face>.txt, the gate's lines whole, the roots it judged among them.
#
#   exit 0  every face judged, and none red
#   exit 1  some face is red: its lines are printed. There is no list of known reds and no waiver: a red is mended in
#           the code, or named once for every tree in the gate's own tables (omx-dsp)
#   exit 2  something was not judged: the gate is missing, a plugin has no face, a face's build names no unit, or a face
#           derives no root for its audio call. Never a pass in place of a judgement.
#
# The gate and its data (tables, the kernels' thread tags and call graphs) are the installed ones; OMX_RT_GATE names
# another command, OMX_RT_GATE_DATA another data directory (tools/test/rt-gate-test.sh, or an omx-dsp built from a branch).
set -u
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd) || exit 2
export HERE
export OMX_RT_GATE=${OMX_RT_GATE:-omx-dsp-rt-gate} OMX_RT_GATE_DATA=${OMX_RT_GATE_DATA:-}
OUT=$HERE/build/rt-gate
FACES="clap lv2"
JOBS=$(nproc)
PLUGINS=()
refuse() { echo "rt-gate: $*" >&2; exit 2; }
while [ $# -gt 0 ]; do
  case $1 in
    --out) OUT=${2:?--out needs a directory}; shift 2 ;;
    --jobs) JOBS=${2:?--jobs needs a number}; shift 2 ;;
    --faces) case ${2:-} in clap | lv2) FACES=$2 ;; all) ;; *) refuse "--faces clap|lv2|all" ;; esac; shift 2 ;;
    -*) refuse "unknown option $1" ;;
    *) PLUGINS+=("$1"); shift ;;
  esac
done
command -v "$OMX_RT_GATE" >/dev/null 2>&1 || refuse "$OMX_RT_GATE is not installed: install the package omx-dsp-rt-gate (BUILDING.md)"
[ ${#PLUGINS[@]} -gt 0 ] || for d in "$HERE"/plugins/*/Makefile; do PLUGINS+=("$(basename "$(dirname "$d")")"); done
mkdir -p "$OUT" && OUT=$(cd "$OUT" && pwd) || exit 2
export OUT
rm -f "$OUT"/*.txt "$OUT"/*.rc

# judge <plugin> <face>: one face's report and exit status in $OUT
judge() {
  local name=$1 face=$2 dir=$HERE/plugins/$1 rep=$OUT/$1.$2.txt target line w skip=
  local -a flags=() units=() data=() must
  case $face in
    clap) target=build/$name.clap; must=('\[audio\] clap_plugin\.process ') ;;
    lv2) target=build/$name.lv2/$name.so; must=('\[audio\] LV2_Descriptor\.run ' '\[audio\] LV2_Descriptor\.connect_port ') ;;
  esac
  echo 2 >"$OUT/$name.$face.rc"
  # CFLAGS and LDFLAGS empty: a distribution's (LTO, specs files) say how the units are optimised, never what they call
  line=$(env -u MAKEFLAGS -u MAKELEVEL make --no-print-directory -C "$dir" CFLAGS= LDFLAGS= -Bn "$target" 2>&1 | grep -- " -o $target ") ||
    { echo "NOT-JUDGED the build of $target prints no compile line" >"$rep"; return; }
  for w in $line; do
    [ -z "$skip" ] || { skip=; continue; }
    case $w in
      -o) skip=1 ;;
      *.c) units+=("$w") ;;
      -shared | -Wl,* | -l* | -L* | -ffile-prefix-map=*) ;; # the link's, and the path the reports would lose
      -*) flags+=("$w") ;;
      *) ;; # the compiler
    esac
  done
  [ ${#units[@]} -gt 0 ] || { echo "NOT-JUDGED the build of $target names no unit" >"$rep"; return; }
  [ -z "$OMX_RT_GATE_DATA" ] || data=(--tables "$OMX_RT_GATE_DATA/tables" --graphs "$OMX_RT_GATE_DATA/graphs" --tags "$OMX_RT_GATE_DATA/omx-dsp.tags")
  # -fkeep-inline-functions: a root that is a header's static inline function keeps its body
  (cd "$dir" && "$OMX_RT_GATE" --abi "$face" "${data[@]}" --list-roots -- "${CC:-cc}" "${flags[@]}" -fkeep-inline-functions "${units[@]}") >"$rep" 2>&1
  w=$?
  # a face judged without its audio call is not judged: the gate derived some other root
  if [ "$w" -lt 2 ]; then
    for line in "${must[@]}"; do
      grep -q "^ROOT [^ ]*$line" "$rep" || { echo "NOT-JUDGED no root matches $line" >>"$rep"; w=2; }
    done
  fi
  echo "$w" >"$OUT/$name.$face.rc"
}
export -f judge

list=()
for name in "${PLUGINS[@]}"; do
  [ -f "$HERE/plugins/$name/Makefile" ] || refuse "no plugin $name in plugins/"
  had=0
  for face in $FACES; do
    case $face in clap) rule='$(B)/$(NAME).clap:' ;; lv2) rule='$(BUNDLE)/$(NAME).so:' ;; esac
    if grep -qF "$rule" "$HERE/plugins/$name/Makefile"; then list+=("$name $face"); had=1; fi
  done
  # a test plugin has one face, so asking for the other finds none; a plugin with no face at all is a rule this reads wrong
  [ "$had" = 1 ] || [ "$FACES" != "clap lv2" ] || refuse "plugins/$name/Makefile builds no face this reads"
done
[ ${#list[@]} -gt 0 ] || refuse "no face to judge"
printf '%s\n' "${list[@]}" | xargs -P "$JOBS" -L 1 bash -c 'judge "$1" "$2"' _

red=0; bad=0; roots=0
for f in "${list[@]}"; do
  rep=$OUT/${f/ /.}.txt; rc=$(cat "$OUT/${f/ /.}.rc" 2>/dev/null || echo 2)
  roots=$((roots + $(grep -c '^ROOT ' "$rep" 2>/dev/null || true)))
  case $rc in
    0) ;;
    1) red=$((red + 1)); echo "rt-gate: $f: RED"; grep -E '^RT-' "$rep" | sed 's/^/  /' ;;
    *) bad=$((bad + 1)); echo "rt-gate: $f: NOT JUDGED"; grep -v '^ROOT ' "$rep" | tail -20 | sed 's/^/  /' ;;
  esac
done
echo "rt-gate: ${#list[@]} faces, $roots roots, $red red, $bad not judged"
[ "$bad" -eq 0 ] || exit 2
[ "$red" -eq 0 ] || exit 1
