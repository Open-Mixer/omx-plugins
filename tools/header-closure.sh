#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# tools/header-closure.sh <header>...: the include closure of the headers named, inside this tree. One path per
# line, sorted, the roots included: every <omx-plugins/x.h> a header includes is include/omx-plugins/x.h, and every
# "x.h" is x.h beside the including header, followed to its end. The Makefile's HEADERS is this closure of its
# roots, so a public header that includes another one installs it (omx-plugins 0.23.0 shipped eq32_core.h, whose
# <omx-plugins/eq_family_core.h> no package installed). A name that is in neither place is system or another
# package's and is not followed.
set -euo pipefail
seen=$(mktemp); trap 'rm -f "$seen"' EXIT
queue=("$@")
while [ ${#queue[@]} -gt 0 ]; do
  h=${queue[0]}; queue=("${queue[@]:1}")
  grep -qxF "$h" "$seen" && continue
  [ -f "$h" ] || continue
  echo "$h" >> "$seen"
  while IFS= read -r inc; do
    case $inc in
      omx-plugins/*) dep=include/$inc ;;
      *) dep=$(dirname "$h")/$inc ;;
    esac
    [ -f "$dep" ] && queue+=("$dep")
  done < <(sed -n 's/^[[:space:]]*#[[:space:]]*include[[:space:]]*[<"]\([^>"]*\)[>"].*/\1/p' "$h")
done
sort -u "$seen"
