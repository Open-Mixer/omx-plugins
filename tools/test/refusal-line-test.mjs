#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * refusal-line-test.mjs — what a refused contract directory is reported as. The omx-contract CLI prints one notice line per
 * sheet or scalar whose value has no data form (omx-panel's gestures, plugin-hostd-protocol's search paths: "<item> has no
 * data form (...): read at run time only, rendered nowhere") BEFORE it refuses anything, and refuses nothing for them
 * (omx-contract docs/render.md). tools/omx-contract.mjs reported the first stderr line, so every refusal, whatever its
 * cause, read as "GESTURES_HEAD has no data form" and the layers were blamed for the notice (integ 2026-12-18: the cause was
 * a `guard` word in contract/plugin-face.json). The line named is the first that is no notice; a stderr of notices
 * alone names its first. `make refusal-line`, part of `make test`.
 */
import { refusalLine } from '../omx-contract.mjs';

const NOTE1 = 'omx-contract: gestures/gestures.json: GESTURES_HEAD has no data form (/GESTURES_HEAD/value/title must be number): read at run time only, rendered nowhere';
const NOTE2 = 'omx-contract: search-paths/search-paths.json: SEARCH_PATHS_LV2 has no data form (/SEARCH_PATHS_LV2/value/lv2 must be number): read at run time only, rendered nowhere';
const REFUSAL = 'contract.file.invalid omx-plugins/plugin-face.json: render: schema: /render/c/0 must NOT have additional properties';
let bad = 0;
const check = (what, got, want) => { const ok = got === want; console.log(`${ok ? 'PASS' : 'FAIL'} refusal-line ${what}${ok ? '' : `: got ${JSON.stringify(got)}`}`); if (!ok) bad++; };
check('the refusal after two notices is the line named', refusalLine(`${NOTE1}\n${NOTE2}\n${REFUSAL}\n`), REFUSAL);
check('a refusal before the notices is the line named', refusalLine(`${REFUSAL}\n${NOTE1}\n`), REFUSAL);
check('no notice: the first line', refusalLine(`${REFUSAL}\nmore\n`), REFUSAL);
check('notices alone: the first of them', refusalLine(`${NOTE1}\n${NOTE2}\n`), NOTE1);
check('empty stderr: empty', refusalLine('  \n'), '');
if (bad) process.exit(1);
console.log('refusal-line: all pass');
