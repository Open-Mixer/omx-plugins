#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/test/perturb-contract.sh — the plugins follow a moved declaration: built against a contract whose values moved,
# their oracles still pass. A plugin that restates a declared value (a rate, a travel, a limit typed in its C) keeps the
# old one, and the oracle that reads the declaration goes red, naming it.
#
#   OMX_CONTRACT_INC=<dir> tools/test/perturb-contract.sh [plugins/<stem>...]
#     <dir> is ONE include directory compiled before the installed headers: <dir>/omxcontract/ (every omx-contract
#     header) and <dir>/omxdsp/omxdsp_definitions.h. The values are moved by whoever wrote it, never here: openmixer's
#     harness/declaration-perturbation-native.sh --render-out writes the moved one from its rule table, and its nightly
#     (harness/declaration-perturbation-nightly.sh) runs `make perturb-contract` on the unmoved directory (the control)
#     and on the moved one. A red only counts where the control is green.
#     Exit 0: every plugin's test-heavy passed; 1: the plugins it names did not, or the directory did not reach the
#     compiler; 2: no usable OMX_CONTRACT_INC.
#   tools/test/perturb-contract.sh --self-test
#     the refusals (no directory, a directory without omx_contract_limits.h) and the reach proof (a directory whose
#     headers the compiler does not take) each answer as they must; builds nothing.
#
# The tree is copied to build/tmp/perturb-contract (removed on success) and every plugin's `make test-heavy` (its
# kernel-identity oracle on both faces at every declared rate, its hand-written oracles, host-check.sh) runs there with
# CPATH=<dir>: CPATH reaches every compile line, the generated plugin Makefiles' included, which name no CPPFLAGS. That
# the directory reached the compiler is proved first, by the headers `cc -H` reports, never assumed. The moved headers
# reach the inline kernels; omx-dsp's prebuilt archive keeps its own objects (openmixer's nightly rebuilds omx-dsp for
# its own tiers). `make perturb-contract`; nightly only (tools/test/test-split.json `elsewhere`).
set -uo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)
J=${J:-${OMX_JOBS:-$(nproc)}}
LIMITS=omxcontract/omx_contract_limits.h
DEFS=omxdsp/omxdsp_definitions.h

# usable <dir>: nothing, or the one-line refusal (exit 2)
usable() {
  [ -n "${1:-}" ] || { echo "perturb-contract: OMX_CONTRACT_INC is unset: name the include directory to build against" >&2; return 2; }
  [ -f "$1/$LIMITS" ] || { echo "perturb-contract: OMX_CONTRACT_INC=$1 has no $LIMITS" >&2; return 2; }
}

# reaches <dir> [<path>]: the compiler, with the flags the plugins build with and CPATH=<path> (default <dir>), takes
# every header <dir> holds of the two from <dir>
reaches() {
  local dir hs h
  dir=$(cd "$1" && pwd -P)
  # shellcheck disable=SC2046
  hs=$(printf '#include <omxdsp/omx_contract.h>\n#include <%s>\n' "$LIMITS" | CPATH=${2:-$dir} ${CC:-cc} -std=gnu11 -H -fsyntax-only \
       $(${PKG_CONFIG:-pkg-config} --cflags omxdsp omx-contract) -x c - 2>&1 >/dev/null | sed -n 's/^\.* //p') || true
  for h in "$LIMITS" "$DEFS"; do
    [ -f "$dir/$h" ] || continue
    printf '%s\n' "$hs" | grep -qx "$dir/$h" || { echo "perturb-contract: the compiler did not take $h from $dir (it read: $(printf '%s\n' "$hs" | grep -F "$h" | head -1))" >&2; return 1; }
  done
}

self_test() {
  local s fail=0 rc
  s=$(mktemp -d "${TMPDIR:-/tmp}/omx-perturb-contract-selftest-XXXXXX")
  usable "" 2>/dev/null; rc=$?; [ $rc = 2 ] || { echo "perturb-contract: self-test: an unset directory answered $rc, not 2" >&2; fail=1; }
  usable "$s" 2>/dev/null; rc=$?; [ $rc = 2 ] || { echo "perturb-contract: self-test: a directory without $LIMITS answered $rc, not 2" >&2; fail=1; }
  # the installed headers copied: the compiler must take them from the copy
  mkdir -p "$s/ok/omxcontract" "$s/ok/omxdsp"
  local inc
  # shellcheck disable=SC2046
  inc=$(printf '#include <%s>\n' "$LIMITS" | ${CC:-cc} -H -fsyntax-only $(${PKG_CONFIG:-pkg-config} --cflags omx-contract) -x c - 2>&1 >/dev/null | sed -n "s|^\.* \(.*\)/$LIMITS\$|\1|p" | head -1)
  cp "$inc/$LIMITS" "$s/ok/$LIMITS"
  reaches "$s/ok" || { echo "perturb-contract: self-test: a copy of the installed header was not taken" >&2; fail=1; }
  # the sabotage: the same copy left off the compiler's path, so it reads the installed one and the proof must say so
  mkdir -p "$s/miss/omxcontract"; cp "$inc/$LIMITS" "$s/miss/$LIMITS"
  reaches "$s/miss" /nonexistent 2>/dev/null && { echo "perturb-contract: self-test: a directory the compiler never read passed the reach proof" >&2; fail=1; }
  rm -rf "$s"
  [ $fail = 0 ] && echo "perturb-contract: self-test ok (refusals 2, reach proof taken and refused)"
  return $fail
}
[ "${1:-}" = --self-test ] && { self_test; exit $?; }
usable "${OMX_CONTRACT_INC:-}" || exit 2
INC=$(cd "$OMX_CONTRACT_INC" && pwd -P)
reaches "$INC" || exit 1

stems=("$@")
[ ${#stems[@]} -gt 0 ] || mapfile -t stems < <(cd "$ROOT" && for m in plugins/*/Makefile; do basename "$(dirname "$m")"; done)
stems=("${stems[@]#plugins/}"); stems=("${stems[@]%/}")
SCRATCH=$ROOT/build/tmp/perturb-contract
rm -rf "$SCRATCH" && mkdir -p "$SCRATCH/tree"
(cd "$ROOT" && tar --exclude=./.git --exclude=./build --exclude='./plugins/*/build' -cf - .) | tar -xf - -C "$SCRATCH/tree"
echo "perturb-contract: ${#stems[@]} plugins' test-heavy against $INC ($J at a time)"
export CPATH=$INC SCRATCH
# shellcheck disable=SC2016
printf '%s\n' "${stems[@]}" | xargs -P "$J" -I{} sh -c \
  'make -s -C "$SCRATCH/tree/plugins/{}" test-heavy >"$SCRATCH/{}.log" 2>&1 && echo ok >"$SCRATCH/{}.rc" || echo red >"$SCRATCH/{}.rc"'
red=()
for s in "${stems[@]}"; do
  [ "$(cat "$SCRATCH/$s.rc" 2>/dev/null)" = ok ] || { red+=("$s"); echo "perturb-contract: RED $s (tail of its log):" >&2; tail -12 "$SCRATCH/$s.log" >&2; }
done
if [ ${#red[@]} -gt 0 ]; then
  echo "perturb-contract: red against $INC: ${red[*]} (logs in $SCRATCH)" >&2
  exit 1
fi
rm -rf "$SCRATCH"
echo "perturb-contract: ${#stems[@]} plugins green against $INC"
