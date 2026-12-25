#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * meter-words-restated-check.mjs — the meter words are omx-contract's ONE list (its meter domain, METER_KINDS and
 * METER_MEASUREMENTS; operator ruling 2026-12-04): a declaration's meter `kind` is the installed descriptor schema's
 * kind by reference, the generator reads the words from that schema, and no file of this tree writes them again. The
 * ratchet is omx-contract's `restated-words` gate (omx-contract 0.28.0), run from the installed command (pkg-config
 * `clidir`'s bin/omx-contract.mjs, or $OMX_CONTRACT_CLI, the command file, as the rest of the tools read it) over this tree. Its arm: the kind map and the
 * underscore kind this tree held (tools/descriptor.mjs METER_KIND_WORDS, a decl's "gain_reduction") planted in a
 * scratch git tree are refused by file and line. Part of `make test`.
 *
 *   node tools/test/meter-words-restated-check.mjs
 */
import { execFileSync, spawnSync } from 'node:child_process';
import { existsSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { withGit } from './tree-files.mjs';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const clidir = (() => { try { return execFileSync('pkg-config', ['--variable=clidir', 'omx-contract'], { encoding: 'utf8' }).trim(); } catch { return ''; } })();
const CLI = process.env.OMX_CONTRACT_CLI || (clidir && join(clidir, 'bin', 'omx-contract.mjs'));
if (!CLI || !existsSync(CLI)) { console.error(`meter-words-restated: no omx-contract command (${CLI || 'no clidir'}): install omx-contract 0.28.0 or name the command in $OMX_CONTRACT_CLI`); process.exit(2); }
const gate = (tree, env = process.env) => spawnSync(process.execPath, [CLI, 'restated-words', tree, '--item', 'METER_KINDS', '--item', 'METER_MEASUREMENTS'], { encoding: 'utf8', env });

let red = 0;
const say = (ok, line) => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${line}`); if (!ok) red++; };

const here = withGit(ROOT, (env) => gate(ROOT, env));
if (here.status === 2 || /unknown command restated-words/.test(here.stderr)) { console.error(`meter-words-restated: ${CLI} has no restated-words (omx-contract 0.28.0 adds it): ${here.stderr.trim()}`); process.exit(2); }
say(here.status === 0, `this tree writes no meter word list again: ${(here.status === 0 ? here.stdout : here.stderr).trim()}`);

const dir = mkdtempSync(join(tmpdir(), 'meter-words-restated-'));
try {
  execFileSync('git', ['init', '-q', dir]);
  writeFileSync(join(dir, 'descriptor.mjs'), "const METER_KIND_WORDS = { gain_reduction: 'gain-reduction', level: 'level' };\n");
  writeFileSync(join(dir, 'x.decl.json'), '{ "meters": [ { "id": "gr", "kind": "gain_reduction" } ] }\n');
  execFileSync('git', ['-C', dir, 'add', '.']);
  const r = gate(dir);
  say(r.status === 1 && /^descriptor\.mjs:1: respelt-word: gain_reduction \(a key\)/m.test(r.stderr), 'arm: the kind map this tree held is refused');
  say(r.status === 1 && /^x\.decl\.json:1: respelt-word: "gain_reduction"/m.test(r.stderr), 'arm: a decl\'s gain_reduction is refused');
} finally {
  rmSync(dir, { recursive: true, force: true });
}
if (red) { console.error(`meter-words-restated: ${red} failed`); process.exit(1); }
console.log('meter-words-restated: the tree is clean and each arm is red');
