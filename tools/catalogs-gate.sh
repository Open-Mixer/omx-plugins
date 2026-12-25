#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# The labels' catalogs through omx-contract's release gate (translate --check): every listed language has its
# catalog, no key of the omx-plugin-labels domain is missing from one and no entry is stale. The gate reads the keys
# from a contract directory, so the domain is installed into a scratch one first (make install-labels-domain); the
# catalogs read and written are the tree's, catalogs/.
#
#   tools/catalogs-gate.sh [translate options]   (default --check; e.g. --lang es --model <alias> to make a language)
#   tools/catalogs-gate.sh --draft [--model <alias>]
#                                                 every catalog's missing and stale entries made as machine drafts
#                                                 (`by: machine`, the model that served each named), one translate run
#                                                 per language of catalogs/, then the gate; a person's entry (any `by`
#                                                 but machine) is never touched. The endpoint is the operator's:
#                                                 OMX_TRANSLATE_URL, OMX_TRANSLATE_MODEL or --model (`make catalogs-draft`)
#
# The keys are named by the domain (--package omx-plugin-labels): translate counts a domain's words under the domain's
# name, its catalogs' owner (omx-plugins, the domain's info.x-owner) finds none.

set -eu
cd "$(dirname "$0")/.."
domain=omx-plugin-labels
dir=$(mktemp -d)
trap 'rm -r "$dir"' EXIT
make -s --no-print-directory install-labels-domain DESTDIR= CONTRACTDIR="$dir" >/dev/null
if [ "${1-}" = --draft ]; then
  shift
  # a new plugin's keys are missing in every language at once: the languages are the catalogs the tree ships, which
  # the gate below holds to omx-contract's list
  for c in catalogs/*.json; do
    omx-contract translate --lang "$(basename "$c" .json)" "$@" --contract-dir "$dir" --catalogs catalogs --package "$domain"
  done
  set -- --check
fi
[ "$#" -gt 0 ] || set -- --check
omx-contract translate "$@" --contract-dir "$dir" --catalogs catalogs --package "$domain"
