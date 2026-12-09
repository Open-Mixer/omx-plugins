#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# round-trip.sh [--self-test|--write-losses] — author, generate both faces, scan them back through plugin-hostd, compare
# (docs/declaration-as-descriptor.md, "The round trip"; Open-Mixer/omx-plugins#210, decision B). For every plugin with a
# descriptor: `node tools/gen.mjs`, build both faces, `plugin-hostd-probe describe` each built face, and
# tools/round-trip.mjs compares the scanned descriptors with the authored ones word by word (equal, lost <format>
# <word>, differs). --self-test breaks the first described plugin twice and wants each red: one range changed in a
# copy of its authored descriptor, and one lv2:maximum changed in a copy of its built .ttl. --write-losses writes the ledger from the run. Scratch lives under
# build/tmp. Exit 1 when it does not pass, or an arm stays green.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PROBE=${PLUGIN_HOSTD_PROBE:-plugin-hostd-probe}
command -v "$PROBE" >/dev/null 2>&1 || { echo "FAIL round-trip: no $PROBE on PATH (plugin-hostd >= 0.7.0, its describe verb)"; exit 1; }
mkdir -p "$ROOT/build/tmp"
TMP=$(mktemp -d "$ROOT/build/tmp/round-trip.XXXXXX") || exit 1
trap 'rm -rf "$TMP"' EXIT INT TERM
field() { node -e 'console.log(JSON.parse(require("fs").readFileSync(process.argv[1], "utf8")).plugin[process.argv[2]])' "$1" "$2"; }
stems=$(cd "$ROOT" && node --input-type=module -e 'import { described } from "./tools/round-trip.mjs"; console.log(described().inside.join(" "))') || exit 1
[ -n "$stems" ] || { echo "FAIL round-trip: no plugin is described"; exit 1; }

(cd "$ROOT" && node tools/gen.mjs >/dev/null) || { echo "FAIL round-trip: node tools/gen.mjs"; exit 1; }
# the probe writes a control's meaning from the role meanings of the contract directory it reads: this tree's
# omx-plugins beside every other installed package, never an installed omx-plugins-contract (#35)
OMX_CONTRACT_PATH=$(sh "$ROOT/tools/round-trip-contract-dir.sh" "$TMP/contract.d") || { echo "FAIL round-trip: the contract directory"; exit 1; }
export OMX_CONTRACT_PATH
mkdir -p "$TMP/scans"
for stem in $stems; do
  P=$ROOT/plugins/$stem
  D=$P/$stem.descriptor.json
  make -s -C "$P" all >"$TMP/build.txt" 2>&1 || { cat "$TMP/build.txt"; echo "FAIL round-trip $stem: the faces do not build"; exit 1; }
  "$PROBE" describe "clap:$P/build/$stem.clap#$(field "$D" id)" >"$TMP/scans/$stem.clap.json" || { echo "FAIL round-trip $stem: describe clap"; exit 1; }
  LV2_PATH=$P/build "$PROBE" describe "lv2:$(field "$D" uri)" >"$TMP/scans/$stem.lv2.json" || { echo "FAIL round-trip $stem: describe lv2"; exit 1; }
done

if [ "${1:-}" = "--write-losses" ]; then
  # the ledger (tools/round-trip-losses.generated.json) is the run's counts, never raised by hand (omx-plugins#77)
  node "$ROOT/tools/round-trip.mjs" "$TMP/scans" --write-losses
  exit $?
fi
if [ "${1:-}" != "--self-test" ]; then
  node "$ROOT/tools/round-trip.mjs" "$TMP/scans"
  exit $?
fi

# the arms, on the first described plugin
fails=0
stem=${stems%% *}
P=$ROOT/plugins/$stem
red() { # red <name> <word> <output file>: the run failed, on a differs of that word
  if grep -q "^differs .* $2:" "$3" && grep -q '^FAIL round-trip' "$3"; then echo "SABOTAGE $1: red ($(grep -m1 "^differs .* $2:" "$3" | cut -c1-140))"; else echo "FAIL round-trip self-test: $1 stays green"; fails=$((fails + 1)); fi
}
node -e '
const fs = require("fs"), d = JSON.parse(fs.readFileSync(process.argv[1], "utf8"));
d.controls.find((x) => x.kind === "travel").travel.max += 1;
fs.writeFileSync(process.argv[2], JSON.stringify(d));
' "$P/$stem.descriptor.json" "$TMP/moved.json"
node "$ROOT/tools/round-trip.mjs" "$TMP/scans" --authored "$stem=$TMP/moved.json" >"$TMP/arm1.txt" 2>&1
red "a range changed in the authored descriptor" 'controls\[\]\.travel\.max' "$TMP/arm1.txt"
mkdir -p "$TMP/lv2"
cp -r "$P/build/$stem.lv2" "$TMP/lv2/"
# the first declared control's lv2:maximum, never the face's own enabled port (lv2:index 0 since 0.19.0)
node -e '
const fs = require("node:fs");
const t = fs.readFileSync(process.argv[1], "utf8");
const at = [...t.matchAll(/lv2:symbol "([^"]*)"/g)].find((m) => !["enabled", "latency"].includes(m[1]) && /^[^\]]*lv2:maximum/.test(t.slice(m.index)));
if (!at) process.exit(1);
const i = t.indexOf("lv2:maximum", at.index);
fs.writeFileSync(process.argv[1], t.slice(0, i) + t.slice(i).replace(/lv2:maximum [0-9.e+-]* ;/, "lv2:maximum 12345 ;"));
' "$TMP/lv2/$stem.lv2/$stem.ttl" || exit 1
cp -r "$TMP/scans" "$TMP/scans2"
LV2_PATH=$TMP/lv2 "$PROBE" describe "lv2:$(field "$P/$stem.descriptor.json" uri)" >"$TMP/scans2/$stem.lv2.json" || exit 1
node "$ROOT/tools/round-trip.mjs" "$TMP/scans2" >"$TMP/arm2.txt" 2>&1
red "an lv2:maximum changed in the built .ttl" 'controls\[\]\.travel\.max' "$TMP/arm2.txt"
# the ledger's versions: LOSSES is counted against the versions LOSSES_COUNTED names (each package whose tables or
# contract decide what a face loses). A run where one of them is another version, or a package the count had absent is
# installed, and counts moved, reads as that, once, naming the package, 'ledger for <package> <v>, installed <w>', not as
# one unnamed loss a moved count (two counts moved: one failure for each package changed alone; two unnamed losses
# against the ledger's own versions)
node --input-type=module -e '
import { LOSSES, LOSSES_COUNTED, ledgerLines } from "'"$ROOT"'/tools/round-trip.mjs";
const [k0, k1] = Object.keys(LOSSES);
const moved = { ...LOSSES, [k0]: LOSSES[k0] + 1, [k1]: LOSSES[k1] + 1 };
const shown = (v) => v ?? "(not installed)";
const pkgs = Object.keys(LOSSES_COUNTED);
const named = pkgs.every((p) => {
  const other = ledgerLines(moved, { ...LOSSES_COUNTED, [p]: "9.9.9" });
  return other.fails === 1 && other.lines.some((l) => l.startsWith(`ledger for ${p} ${shown(LOSSES_COUNTED[p])}, installed 9.9.9:`))
    && !other.lines.some((l) => l.startsWith("unnamed loss"));
});
const same = ledgerLines(moved, LOSSES_COUNTED);
const ok = pkgs.length >= 4 && named && same.fails === 2 && same.lines.filter((l) => l.startsWith("unnamed loss")).length === 2;
process.exit(ok ? 0 : 1);
' >"$TMP/arm3.txt" 2>&1 && echo "SABOTAGE a ledger counted against other versions: each package named as that, once" || { echo "FAIL round-trip self-test: a ledger counted against other versions is not named as that ($(head -c 200 "$TMP/arm3.txt"))"; fails=$((fails + 1)); }
[ "$fails" -eq 0 ] && echo "round-trip self-test: every sabotage red"
exit $((fails > 0))
