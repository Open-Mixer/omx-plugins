#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * gen-content-check.mjs — `node tools/gen.mjs --check` holds a generated file to its CONTENT, never to the
 * dependency releases it was read at (tools/descriptor.mjs contentOf). Every descriptor stamps its links'
 * provenance, `"at": "omx-dsp@<version>"`; before this check an omx-dsp release that changed no linked value
 * made all 34 descriptors stale (850 lines, the stamp alone) and forced a regeneration and a wave order for
 * nothing. Held over a copy of the render read (the union render beside owners.json, through OMX_CONTRACT_DIR)
 * whose omx-dsp owner states another version:
 *
 *   1. the whole tree is fresh under it (`gen --check`, every plugin and the shared files), and the generator
 *      run over a copy of a plugin rewrites nothing (the committed stamp stays);
 *   2. a real change of content is still stale, each its own arm on a copy of one plugin: a travel's max
 *      edited by hand, and a link's owner package moved (owners.json naming the files another package's);
 *   3. contentOf takes the version alone: two texts differing in any other byte of the stamp's line differ.
 *
 * `make gen-content`, part of `make test`; it reads omx-contract as `make test` does.
 */
import { spawnSync } from 'node:child_process';
import { cpSync, existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join, relative } from 'node:path';
import { contentOf, descriptorFile, sameContent } from '../descriptor.mjs';
import { ROOT, pluginDirs } from '../gen.mjs';
import { OWNERS, locateContract } from '../omx-contract.mjs';

let bad = 0, n = 0;
function check(what, got, want) {
  n++;
  const ok = JSON.stringify(got) === JSON.stringify(want);
  if (!ok) bad++;
  console.log(`${ok ? 'PASS' : 'FAIL'} gen-content ${what}${ok ? '' : `: got ${JSON.stringify(got)}, want ${JSON.stringify(want)}`}`);
}

// 3. the comparator, by value, before anything leans on it
{
  const line = (at, max) => `{\n  "travel": { "max": ${max} },\n  "source": { "from": { "link": "data/kernels/eq.json#EQ_Q", "at": "${at}" } }\n}\n`;
  check('contentOf: another omx-dsp version is the same content', sameContent(line('omx-dsp@0.34.3', 1), line('omx-dsp@0.34.4', 1)), true);
  check('contentOf: another owner package is another content', sameContent(line('omx-dsp@0.34.3', 1), line('omx-contract@0.34.3', 1)), false);
  check('contentOf: another value beside the same stamp is another content', sameContent(line('omx-dsp@0.34.3', 1), line('omx-dsp@0.34.4', 2)), false);
  check('contentOf: a missing file is never fresh', sameContent(null, line('omx-dsp@0.34.3', 1)), false);
  check('contentOf: the stamp keeps its package', contentOf(line('omx-dsp@0.34.3', 1)).includes('"at": "omx-dsp@"'), true);
}

const where = locateContract();
if (!where.dir || !existsSync(join(where.dir, OWNERS))) {
  check(`the render read carries ${OWNERS} (${where.at ?? where.why})`, false, true);
  process.exit(1);
}
const owners = JSON.parse(readFileSync(join(where.dir, OWNERS), 'utf8'));
const dspFiles = Object.entries(owners).filter(([, o]) => o.package === 'omx-dsp');
check('the render read names omx-dsp the owner of some linked files', dspFiles.length > 0, true);
const installed = dspFiles[0]?.[1].version;

const scratch = join(ROOT, 'build', 'tmp', 'gen-content');
rmSync(scratch, { recursive: true, force: true });
mkdirSync(scratch, { recursive: true });
/** A copy of the render read whose omx-dsp files are owned as `f(owner)` says. */
const render = (name, f) => {
  const dir = join(scratch, name);
  cpSync(where.dir, dir, { recursive: true });
  const o = Object.fromEntries(Object.entries(owners).map(([rel, v]) => [rel, v.package === 'omx-dsp' ? f(v) : v]));
  writeFileSync(join(dir, OWNERS), `${JSON.stringify(o, null, 2)}\n`);
  return dir;
};
const gen = (dir, args) => {
  const r = spawnSync(process.execPath, [join(ROOT, 'tools', 'gen.mjs'), ...args], { cwd: ROOT, encoding: 'utf8', env: { ...process.env, OMX_CONTRACT_DIR: dir } });
  return { status: r.status, stale: (r.stderr.match(/^gen: STALE .*$/gm) ?? []).map((l) => l.split(' ')[2]), wrote: (r.stdout.match(/^gen: wrote .*$/gm) ?? []).length, err: r.status > 1 ? r.stderr.trim().split('\n').slice(-3).join(' | ') : '' };
};

// the omx-dsp release the committed descriptors do not name: another version, the same values
const bumped = render('bumped', (v) => ({ ...v, version: `${installed}.99` }));
const committed = pluginDirs().filter((d) => existsSync(join(d, descriptorFile(d.split('/').pop()))));
const stamped = committed.filter((d) => readFileSync(join(d, descriptorFile(d.split('/').pop())), 'utf8').includes('"at": "omx-dsp@'));
check('some committed descriptors stamp an omx-dsp link', stamped.length > 0, true);
check(`no committed descriptor already names omx-dsp@${installed}.99`, stamped.some((d) => readFileSync(join(d, descriptorFile(d.split('/').pop())), 'utf8').includes(`omx-dsp@${installed}.99`)), false);

// 1. the whole tree, under the other omx-dsp version
const whole = gen(bumped, ['--check']);
check(`1. the whole tree is fresh under omx-dsp ${installed}.99 (${stamped.length} descriptors stamp another version)`, { status: whole.status, stale: whole.stale, err: whole.err }, { status: 0, stale: [], err: '' });
// the live faces (omx-fbs, omx-hrp) have their own generator, held to the same content rule
{
  const r = spawnSync(process.execPath, [join(ROOT, 'tools', 'live-faces.mjs'), '--check'], { cwd: ROOT, encoding: 'utf8', env: { ...process.env, OMX_CONTRACT_DIR: bumped } });
  const stale = (r.stderr.match(/^live-faces: \S+ is stale/gm) ?? []).map((l) => l.split(' ')[1]);
  check(`1. live-faces --check: every live face is fresh under omx-dsp ${installed}.99`, { status: r.status, stale }, { status: 0, stale: [] });
}

// one plugin copied, to write in and to break
const src = stamped[0], stem = src.split('/').pop(), DESC = descriptorFile(stem);
const copy = join(scratch, 'plugins', stem), rel = relative(ROOT, copy);
const fresh = () => { rmSync(copy, { recursive: true, force: true }); mkdirSync(join(scratch, 'plugins'), { recursive: true }); cpSync(src, copy, { recursive: true, filter: (s) => !s.includes('/build') }); };
fresh();
const before = readFileSync(join(copy, DESC), 'utf8');
const run = gen(bumped, [rel]);
check(`1. ${stem}: the generator under another omx-dsp version writes nothing`, { status: run.status, wrote: run.wrote, err: run.err }, { status: 0, wrote: 0, err: '' });
check(`1. ${stem}: its descriptor keeps the stamp it was generated at, byte for byte`, readFileSync(join(copy, DESC), 'utf8') === before, true);

// 2. real changes of content stay stale
fresh();
const d = JSON.parse(before);
const travelled = d.controls.find((c) => c.kind === 'travel' && c.source?.from);
travelled.travel.max += 1;
writeFileSync(join(copy, DESC), `${JSON.stringify(d, null, 2)}\n`);
const edited = gen(bumped, ['--check', rel]);
check(`2. arm: ${stem}'s ${travelled.symbol} max edited by hand is stale under another omx-dsp version`, edited.stale.some((s) => s.endsWith(DESC)), true);
check(`2. arm: ${stem}'s edited descriptor fails --check (exit 1)`, edited.status, 1);

fresh();
const moved = render('moved', (v) => ({ ...v, package: 'omx-dsp-moved' }));
const owner = gen(moved, ['--check', rel]);
check(`2. arm: ${stem}'s links moved to another owner package are stale`, { status: owner.status, stale: owner.stale.some((s) => s.endsWith(DESC)) }, { status: 1, stale: true });

rmSync(scratch, { recursive: true, force: true });
console.log(`gen-content: ${n - bad}/${n} PASS`);
process.exit(bad ? 1 : 0);
