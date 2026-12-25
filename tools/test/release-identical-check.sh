#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/test/release-identical-check.sh — a release that changes one plugin leaves every other plugin byte-identical
# (BUILDING.md, "A plugin's own version"): the same pin, so the same qualification records. The tree is copied twice.
# The second copy is the next release: the package's VERSION raised, omx-comp changed (its descriptor's doc, which
# both faces carry) and its own version raised, every generated file written again (node tools/gen.mjs), as a release
# does. Both are built (make all, the environment's CFLAGS and LDFLAGS) and every plugin file compared:
# plugins/*/build/*.clap and every file of plugins/*/build/*.lv2/. Exit 0 when every file of every other plugin is the
# same and omx-comp's .clap and LV2 binary differ (the change reached them), 1 naming what is not so, 2 when a build or
# a generation failed. `make plugin-versions` must be green on the second copy, and red when omx-comp's version is not
# raised: left at the version tools/plugin-versions.json records for it (the last release's), which is the tree's only
# right after a release, so the tree's own version would pass as raised whenever omx-comp changed since. Scratch under
# build/tmp/release-identical, removed on success. `make release-identical`.
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
SCRATCH=$ROOT/build/tmp/release-identical
J=${J:-${OMX_JOBS:-2}}
ONE=omx-comp
rm -rf "$SCRATCH"; mkdir -p "$SCRATCH"
copy() { mkdir -p "$1"; (cd "$ROOT" && tar --exclude=./.git --exclude=./build --exclude='./plugins/*/build' -cf - .) | tar -xf - -C "$1"; }
build() { # <tree>: the sums of every built plugin file
  make -s -C "$1" -j"$J" lib >"$1.log" 2>&1 || { echo "release-identical: the library did not build in $1" >&2; tail -15 "$1.log" >&2; return 2; }
  for m in "$1"/plugins/*/Makefile; do
    make -s -C "$(dirname "$m")" -j"$J" all >>"$1.log" 2>&1 || { echo "release-identical: $(dirname "$m") did not build" >&2; tail -15 "$1.log" >&2; return 2; }
  done
  (cd "$1" && { find plugins -path '*/build/*.clap' -type f; find plugins -path '*/build/*.lv2/*' -type f; } | LC_ALL=C sort | xargs -r sha256sum)
}
now=$SCRATCH/release-a/omx-plugins next=$SCRATCH/release-b/omx-plugins
copy "$now"; copy "$next"
v=$(sed -n 's/^Version:[[:space:]]*//p' "$next/packaging/omx-plugins.spec")
nv=${v%.*}.$(( ${v##*.} + 1 ))
sed -i "s/^Version:.*/Version: $nv/" "$next/packaging/omx-plugins.spec"
desc=$next/plugins/$ONE/$ONE.descriptor.json
pv=$(node -e 'console.log(JSON.parse(require("fs").readFileSync(process.argv[1])).plugin.version)' "$desc")
npv=${pv%.*}.$(( ${pv##*.} + 1 ))
node -e '
const fs = require("fs"), [f, npv] = process.argv.slice(1), d = JSON.parse(fs.readFileSync(f));
d.plugin.doc += " (The release that changed it alone.)"; d.plugin.version = npv;
fs.writeFileSync(f, JSON.stringify(d, null, 2) + "\n");' "$desc" "$npv"
(cd "$next" && node tools/gen.mjs >"$next.gen.log" 2>&1) || { echo "release-identical: node tools/gen.mjs failed in the next release" >&2; tail -15 "$next.gen.log" >&2; exit 2; }
rc=0
if [ -f "$next/tools/plugin-versions.mjs" ]; then
  if node "$next/tools/plugin-versions.mjs" --root "$next" >/dev/null; then echo "release-identical: plugin-versions is green on the next release ($ONE $pv -> $npv, package $v -> $nv)"
  else echo "release-identical: FAIL plugin-versions is red on the next release"; rc=1; fi
  rv=$(node -e 'const r=JSON.parse(require("fs").readFileSync(process.argv[1])).plugins[process.argv[2]];if(!r)process.exit(2);console.log(r.version)' "$next/tools/plugin-versions.json" "$ONE") \
    || { echo "release-identical: tools/plugin-versions.json records no $ONE" >&2; exit 2; }
  node -e 'const fs=require("fs"),[f,v]=process.argv.slice(1),d=JSON.parse(fs.readFileSync(f));d.plugin.version=v;fs.writeFileSync(f,JSON.stringify(d,null,2)+"\n")' "$desc" "$rv"
  if node "$next/tools/plugin-versions.mjs" --root "$next" >/dev/null 2>&1; then echo "release-identical: FAIL plugin-versions is green with $ONE changed and its version kept at the recorded $rv"; rc=1
  else echo "release-identical: plugin-versions is red with $ONE changed and its version kept at the recorded $rv"; fi
  node -e 'const fs=require("fs"),[f,v]=process.argv.slice(1),d=JSON.parse(fs.readFileSync(f));d.plugin.version=v;fs.writeFileSync(f,JSON.stringify(d,null,2)+"\n")' "$desc" "$npv"
fi
a=$(build "$now") || exit 2
b=$(build "$next") || exit 2
others=$(join -j 2 <(printf '%s\n' "$a" | grep -v " plugins/$ONE/" | sort -k2) <(printf '%s\n' "$b" | grep -v " plugins/$ONE/" | sort -k2))
n=$(printf '%s\n' "$others" | grep -c . || true)
same=$(printf '%s\n' "$others" | awk '$2 == $3' | grep -c . || true)
printf '%s\n' "$others" | awk '$2 != $3 { print "release-identical: NOT IDENTICAL " $1 " (a plugin the release did not change)" }'
[ "$n" -gt 0 ] && [ "$same" -eq "$n" ] || rc=1
mine=$(join -j 2 <(printf '%s\n' "$a" | grep " plugins/$ONE/" | sort -k2) <(printf '%s\n' "$b" | grep " plugins/$ONE/" | sort -k2) | awk '$2 != $3 { print $1 }')
for f in "plugins/$ONE/build/$ONE.clap" "plugins/$ONE/build/$ONE.lv2/$ONE.so"; do
  printf '%s\n' "$mine" | grep -qx "$f" || { echo "release-identical: FAIL $f is the same in both releases: the change did not reach it"; rc=1; }
done
echo "release-identical: $same of $n files of the other plugins identical across the release; $ONE: $(printf '%s\n' "$mine" | grep -c . || true) files differ"
[ "$rc" -ne 0 ] || rm -rf "$SCRATCH"
exit "$rc"
