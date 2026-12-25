#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# pc-name-check.sh — the packaging and CI name this library's pkg-config module only by the name lib/omx-plugins.pc.in
# installs (its Name:, the file omx-plugins.pc). The naming standard renamed omxplugins.pc to omx-plugins.pc and a CI check
# kept the old name (omx-plugins#305), so the deb job went red on a correct package. Read: debian/* but the changelog,
# packaging/*.spec up to %changelog, and .github/workflows/*. A spelling of the module is <name>.pc or the module argument
# of pkg-config, where <name> is omx-plugins written any way (omxplugins, omx_plugins, libomx-plugins, ...), across a line
# break too, so a debian/control description that wraps "(pkg-config\n omxplugins)" is read.
#
#   tools/pc-name-check.sh              the check
#   tools/pc-name-check.sh --self-test  each sabotage must go red
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"

check() {
  local root="$1" name f
  name=$(sed -n 's/^Name: *//p' "$root/lib/omx-plugins.pc.in")
  [ "$name" = omx-plugins ] || { echo "pc-name-check: lib/omx-plugins.pc.in is Name: '$name', not the file's own name omx-plugins" >&2; return 1; }
  # every spelling of the module, file:line:spelling; a scan that fails is red, never an empty (green) list
  local -a files=()
  for f in "$root"/debian/* "$root"/packaging/*.spec "$root"/.github/workflows/*; do
    [ -f "$f" ] && [ "$f" != "$root/debian/changelog" ] && files+=("${f#"$root"/}")
  done
  local found bad
  # shellcheck disable=SC2016 # the variables are perl's
  found=$(cd "$root" && perl -e '
    for my $f (@ARGV) {
      open(my $h, "<", $f) or die "$f: $!"; local $/; my $t = <$h>; close $h;
      $t =~ s/^%changelog\b.*//ms if $f =~ /\.spec$/;
      # <name>.pc, the dot escaped or not (a grep pattern in a workflow)
      while ($t =~ /(?<![\w-])((?:lib)?omx[-_]?plugins)\\?\.pc\b/gi) {
        printf "%s:%d:%s.pc\n", $f, 1 + (substr($t, 0, $-[0]) =~ tr/\n//), $1;
      }
      # pkg-config [--options] <module>, across line breaks and leading blanks
      while ($t =~ /\bpkg-config((?:\s+--?[\w-]+(?:=\S+)?)*)\s+((?:lib)?omx[-_]?plugins)(?![\w.-])/gi) {
        printf "%s:%d:pkg-config %s\n", $f, 1 + (substr($t, 0, $-[2]) =~ tr/\n//), $2;
      }
    }' "${files[@]}") || { echo "pc-name-check: the scan failed" >&2; return 1; }
  grep -q ':pkg-config omx-plugins$' <<<"$found" || { echo "pc-name-check: the scan found no pkg-config omx-plugins at all (the deb or rpm static-table step names it)" >&2; return 1; }
  bad=$(grep -vE ':(omx-plugins\.pc|pkg-config omx-plugins)$' <<<"$found" || true)
  [ -z "$bad" ] || { sed 's/^/pc-name-check: names a module that is not omx-plugins (lib\/omx-plugins.pc.in): /' <<<"$bad" >&2; return 1; }
  return 0
}

if [ "${1:-}" = --self-test ]; then
  scratch="$(mktemp -d)"; trap 'rm -rf "${scratch:?}"' EXIT
  fail=0
  for s in ci-old-grep control-wrapped spec-pc rules-pkgconfig install-file scan-blind; do
    t="$scratch/$s"; mkdir -p "$t"
    (cd "$HERE" && tar -cf - debian packaging lib/omx-plugins.pc.in .github/workflows) | tar -xf - -C "$t"
    case "$s" in
      # the check that kept the old name (devel 3eea2393)
      ci-old-grep) sed -i 's#pkgconfig/omx-plugins\\\.pc\$#pkgconfig/omxplugins\\.pc$#' "$t/.github/workflows/ci.yml" ;;
      control-wrapped) sed -i 's/^ omx-plugins): every plugin/ omxplugins): every plugin/' "$t/debian/control" ;;
      spec-pc) sed -i 's#^%{_libdir}/pkgconfig/omx-plugins\.pc$#%{_libdir}/pkgconfig/omx_plugins.pc#' "$t/packaging/omx-plugins.spec" ;;
      rules-pkgconfig) sed -i '$a # pkg-config --cflags libomxplugins' "$t/debian/rules" ;;
      install-file) sed -i 's#pkgconfig/omx-plugins\.pc$#pkgconfig/omxplugins.pc#' "$t/debian/omx-plugins-dev.install" ;;
      # the positive control: a scan that matches nothing must not read green
      scan-blind) sed -i "s/pkg-config --cflags --libs omx-plugins/pkg-config --cflags --libs omx-dsp/" "$t/.github/workflows/ci.yml"
        sed -i "s/(pkg-config omx-plugins)/(pkg-config omx-dsp)/" "$t/packaging/omx-plugins.spec"
        sed -i "s/^ omx-plugins): every plugin/ omx-dsp): every plugin/" "$t/debian/control" ;;
    esac
    if (cd "$t" && find . -type f -exec cmp -s {} "$HERE/{}" \; -o -type f -print) > "$scratch/planted"; [ -s "$scratch/planted" ]; then :; else echo "SABOTAGE $s: PLANTED NOTHING"; fail=1; fi
    if (check "$t") >/dev/null 2>&1; then echo "SABOTAGE $s: STAYED GREEN"; fail=1; else echo "SABOTAGE $s: red"; fi
  done
  (check "$HERE") || { echo "self-test: the unsabotaged check is not green" >&2; exit 1; }
  [ "$fail" = 0 ] || exit 1
  echo "pc-name-check self-test: every sabotage red"
  exit 0
fi

check "$HERE"
echo "pc-name-check: the packaging and CI name the pkg-config module omx-plugins only"
