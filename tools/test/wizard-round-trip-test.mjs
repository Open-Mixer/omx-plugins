#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * wizard-round-trip-test.mjs — a new plugin made with the wizard, end to end, writes nothing by hand outside its folder
 * (`make wizard-round-trip`, omx-plugins#308). On a throwaway repository made of the tree, as a person adds a plugin:
 *
 *   1. `node tools/omx-new-plugin.mjs --from-contract align --stem omx-wizproof` drafts the declaration (omx-dsp's align
 *      face has no plugin of ours, so the kernel is a real one no folder reads);
 *   2. the person settles every REVIEW mark in the folder (category, description, CLAP kind, LV2 class, the meaning,
 *      the placement), states the noun and why the panel family is none, and writes the presets file;
 *   3. the wizard again: it validates, writes the folder's two files, runs tools/gen.mjs, then the plugin's
 *      `make test` and the completeness test for it (its exit is theirs);
 *   4. `make catalogs-draft` through a stand-in endpoint fills the six catalogs' new keys as machine drafts;
 *   5. committed, tools/test/new-plugin-diff.mjs over the range finds no hand edit, and the folder holds only what the
 *      person wrote and what was generated;
 *   6. the wizard a third time over its own finished output: exit 0 and not one file changed.
 *
 * Sabotage: one hand row put back outside the folder (the effects named by hand in debian/control's description, as
 * before this lane) is red in new-plugin-diff, naming the file.
 *
 * Needs what the plugins build with (omx-dsp, omx-contract, omx-clap) and git. Exit 1 on any failed check.
 */
import { execFileSync, spawn, spawnSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { judge } from './new-plugin-diff.mjs';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..');
const KERNEL = 'align', STEM = 'omx-wizproof', DIR = `plugins/${STEM}`;
let fails = 0;
const expect = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'} wizard-round-trip ${what}`); if (!ok) fails++; };
const tail = (r) => `${r.stdout ?? ''}${r.stderr ?? ''}`.trim().split('\n').filter((l) => /REFUSED|FAIL|RED|Error|owed/.test(l)).slice(0, 3).join(' | ');

const work = mkdtempSync(join(tmpdir(), 'wizard-round-trip-'));
const standin = join(work, '..', `${work.split('/').pop()}-standin.mjs`);
let server;
try {
  execFileSync('sh', ['-c', 'git -C "$0" ls-files -z | (cd "$0" && xargs -0 cp --parents -t "$1")', ROOT, work]);
  const g = (...a) => execFileSync('git', ['-C', work, '-c', 'user.email=t@t', '-c', 'user.name=t', '-c', 'commit.gpgsign=false', ...a], { encoding: 'utf8' });
  g('init', '-q'); g('add', '-A'); g('commit', '-qm', 'base', '--no-verify');
  const base = g('rev-parse', 'HEAD').trim();
  const wizard = (...extra) => spawnSync('node', ['tools/omx-new-plugin.mjs', '--from-contract', KERNEL, '--stem', STEM, '--root', '.', ...extra], { cwd: work, encoding: 'utf8', maxBuffer: 1 << 28 });

  // 1. the draft
  const draft = wizard();
  expect(draft.status === 0 && /drafted plugins\/omx-wizproof\/omx-wizproof\.decl\.json/.test(draft.stdout), `the wizard drafts ${DIR}/${STEM}.decl.json (${draft.status === 0 ? 'drafted' : tail(draft)})`);
  // 2. a person settles it, in the folder only
  const declFile = join(work, DIR, `${STEM}.decl.json`);
  const d = JSON.parse(readFileSync(declFile, 'utf8'));
  d.category = 'utility';
  d.description = 'Delays the input by a set time, to line one source up with another.';
  d.noun = 'input aligner';
  d.clap.features[1] = 'utility';
  d.lv2.class = 'lv2:DelayPlugin';
  for (const p of d.params) p.meaning = 'delay';
  d.console.placement.group = 'plugins';
  const settled = {};
  for (const [k, v] of Object.entries(d)) { settled[k] = v; if (k === 'panel') settled.familyWhy = 'one delay: no design names its family and no family is a lone delay'; }
  writeFileSync(declFile, `${JSON.stringify(settled, null, 2)}\n`);
  writeFileSync(join(work, DIR, `${STEM}.presets.json`), `${JSON.stringify({ presets: [{ id: 'none', name: 'No Delay', values: {} }] }, null, 2)}\n`);
  // 3. the wizard writes the plugin, generates, and runs its make test and completeness
  const write = wizard();
  expect(write.status === 0 && /make -C plugins\/omx-wizproof test: green/.test(write.stdout) && /completeness for omx-wizproof: complete/.test(write.stdout),
    `the wizard writes it, make test green and completeness complete (${write.status === 0 ? 'exit 0' : tail(write)})`);
  // 4. the catalogs' new keys, drafted through a stand-in endpoint (each entry its source sentence, tagged)
  writeFileSync(standin, `import { createServer } from 'node:http';
const s = createServer((q, r) => { let b = ''; q.on('data', (c) => (b += c)); q.on('end', () => {
  if (!q.url.endsWith('/chat/completions')) { r.writeHead(404); return r.end(); }
  const m = JSON.parse(b).messages.at(-1).content, { lang, entries } = JSON.parse(m.slice(m.indexOf('{')));
  r.writeHead(200, { 'content-type': 'application/json' });
  r.end(JSON.stringify({ model: 'stand-in', choices: [{ message: { content: JSON.stringify(Object.fromEntries(Object.entries(entries).map(([k, e]) => [k, e.text + ' [' + lang + ']']))) } }] }));
}); });
s.listen(0, '127.0.0.1', () => console.log(s.address().port));
`);
  server = spawn('node', [standin], { stdio: ['ignore', 'pipe', 'inherit'] });
  const port = await new Promise((ok) => server.stdout.once('data', (b) => ok(String(b).trim())));
  const drafts = spawnSync('make', ['-s', 'catalogs-draft'], { cwd: work, encoding: 'utf8', env: { ...process.env, OMX_TRANSLATE_URL: `http://127.0.0.1:${port}`, OMX_TRANSLATE_MODEL: 'stand-in' } });
  expect(drafts.status === 0 && /whole and none stale/.test(drafts.stdout), `make catalogs-draft fills the new keys and the gate is green (${drafts.status === 0 ? 'green' : tail(drafts)})`);
  // 5. the range: the folder's hand files, and everything else what the tools wrote
  g('add', '-A'); g('commit', '-qm', 'omx-wizproof', '--no-verify');
  const v = await judge(work, base, 'HEAD');
  expect(v.added.join() === STEM && v.edits.length === 0, `new-plugin-diff: the range adds ${STEM} with no hand edit (${v.edits[0] ?? `${v.checked} files checked`})`);
  const outside = g('diff', '--name-only', base, 'HEAD').split('\n').filter((f) => f && !f.startsWith(`${DIR}/`));
  console.log(`  outside the folder, written by the tools: ${outside.join(', ')}`);
  // 6. the wizard over its own finished output
  const again = wizard('--no-run');
  const changed = g('status', '--short').trim();
  expect(again.status === 0 && changed === '', `the wizard run again over its own pair: exit 0, no file changed (${again.status === 0 ? changed || 'clean' : tail(again)})`);
  g('checkout', '-q', '--', '.');
  g('clean', '-qfd', '--', DIR);
  // sabotage: the effects named by hand in a description, a row this lane derives
  const control = join(work, 'debian/control');
  writeFileSync(control, readFileSync(control, 'utf8').replace(' Take the sound of the OpenMixer console into your DAW or onto your own rig.\n', ' Take the sound of the OpenMixer console into your DAW or onto your own rig,\n input aligner included.\n'));
  g('add', '-A'); g('commit', '-qm', 'hand row', '--no-verify');
  const red = await judge(work, base, 'HEAD');
  expect(red.edits.some((e) => /^debian\/control: not what gen writes/.test(e)), `sabotage: the description's effect named by hand is red (${red.edits[0] ?? 'STAYED GREEN'})`);
} finally {
  server?.kill();
  rmSync(standin, { force: true });
  rmSync(work, { recursive: true, force: true });
}
if (fails) process.exit(1);
console.log('wizard-round-trip: a new plugin from the wizard is its folder, everything else generated; a hand row is red');
