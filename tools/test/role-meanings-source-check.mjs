#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
//
// tools/test/role-meanings-source-check.mjs — the meaning a declared role plays is read from THIS tree's
// contract/role-meanings.json, never from an installed omx-plugins-contract of another release (or none). A family
// stands only when its required roles carry meanings (dynamics: threshold or ratio), so a build box with no
// omx-plugins installed read every meaning as none and refused omx-comp (panel.describe.family-not-backed), while a
// box with an older release installed read that release's meanings.
//
// `gen.mjs --check` (every generated file of every plugin fresh, every family backed) runs under two contract
// directories, each holding every installed package but omx-plugins:
//   none   no omx-plugins package at all (a clean build box);
//   stale  an omx-plugins package (its MANIFEST.json naming one file) whose role-meanings.json maps every role to
//          unknown (another release's file).
// Both must pass: the tree's file decides.
//
//   node tools/test/role-meanings-source-check.mjs              the check
// Exit: 0 pass, 1 refused, 2 the check could not run.
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, symlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { installedDataDir } from '../omx-contract.mjs';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');

/** The `$schema` an install writes: the `$id` of the schema omx-contract installs in its data directory `dir`. Its own
 * package in the contract directory may hold no file to read it off (a package of domains only). */
export function installedSchemaOf(dir) {
  const file = join(dir, 'omx-contract.schema.json');
  const id = existsSync(file) ? JSON.parse(readFileSync(file, 'utf8')).$id : undefined;
  if (typeof id !== 'string' || !id.startsWith('https://')) throw new Error(`role-meanings-source: ${file} states no https $id, the $schema an install writes`);
  return id;
}

/** Mirror installed contract roots into `at`: every package and every domain directory of a root but omx-plugins (each
 * sits one level under the contract directory, no schema-major level), the first root that holds a name winning, as the
 * reader's search order does. */
export function mirrorContract(contractRoots, at) {
  mkdirSync(at, { recursive: true });
  for (const root of contractRoots) for (const e of readdirSync(root, { withFileTypes: true })) {
    if (!e.isDirectory() || e.name === 'omx-plugins' || existsSync(join(at, e.name))) continue;
    symlinkSync(join(root, e.name), join(at, e.name));
  }
}

if (process.argv.includes('--self-test')) {
  const t = mkdtempSync(join(tmpdir(), 'rms-self-'));
  const put = (name, doc) => {
    const d = join(t, name);
    mkdirSync(d, { recursive: true });
    if (doc) writeFileSync(join(d, 'omx-contract.schema.json'), JSON.stringify(doc));
    return d;
  };
  const bad = [];
  try {
    if (installedSchemaOf(put('one', { $id: 'https://x/v3.json' })) !== 'https://x/v3.json') bad.push('the $id is not returned');
    for (const [arm, doc] of [['no-id', {}], ['no-file', undefined]]) {
      try { installedSchemaOf(put(arm, doc)); bad.push(`${arm}: not refused`); } catch (e) { if (!/states no https \$id/.test(e.message)) bad.push(`${arm}: ${e.message}`); }
    }
    // the mirror carries a domain (param/param.json) beside the packages, and leaves omx-plugins out
    const root = join(t, 'root');
    for (const [f, text] of [['omx-contract/a.json', '{}'], ['omx-plugins/b.json', '{}'], ['param/param.json', '{}']]) {
      mkdirSync(dirname(join(root, f)), { recursive: true });
      writeFileSync(join(root, f), text);
    }
    mirrorContract([root], join(t, 'mirror'));
    if (!existsSync(join(t, 'mirror', 'param', 'param.json'))) bad.push('mirror: the param domain is not carried');
    if (!existsSync(join(t, 'mirror', 'omx-contract', 'a.json'))) bad.push('mirror: a package is not carried');
    if (existsSync(join(t, 'mirror', 'omx-plugins'))) bad.push('mirror: omx-plugins is carried');
  } finally { rmSync(t, { recursive: true, force: true }); }
  for (const b of bad) console.error(`FAIL self-test: ${b}`);
  if (bad.length) process.exit(1);
  console.log('role-meanings-source self-test: the $id of the schema read, a schema without one and no schema refused by name; the mirror carries the param domain beside the packages');
  process.exit(0);
}

const { contractDirs } = await import('../omx-panel.mjs').then(() => import(join(process.env.OMX_PANEL_DIR || '/usr/share/omx-panel', 'tools', 'vocabulary.mjs')));
const roots = contractDirs().filter((d) => existsSync(join(d, 'omx-contract')));
if (!roots.length) { console.error('role-meanings-source: no installed contract directory to build from'); process.exit(2); }
let installedSchema;
try { installedSchema = installedSchemaOf(installedDataDir()); } catch (e) { console.error(e.message); process.exit(2); }

const tmp = mkdtempSync(join(tmpdir(), 'role-meanings-source-'));
/** A contract directory holding every installed package but omx-plugins and every installed domain (param's PARAM_UNITS,
 * which omx-panel's layout reads, among them), plus `omxPlugins` files when given. */
function contractDir(name, omxPlugins) {
  mirrorContract(roots, join(tmp, name));
  if (omxPlugins) {
    const at = join(tmp, name, 'omx-plugins');
    mkdirSync(at);
    const files = {};
    for (const [f, doc] of Object.entries(omxPlugins)) {
      // as an install writes it: the major's URL, which omx-contract's reader requires of every file of the directory
      const text = `${JSON.stringify({ ...doc, $schema: installedSchema }, null, 2)}\n`;
      writeFileSync(join(at, f), text);
      files[f] = createHash('sha256').update(text).digest('hex');
    }
    writeFileSync(join(at, 'MANIFEST.json'), `${JSON.stringify({ package: 'omx-plugins', version: '0.0.1', files }, null, 2)}\n`);
  }
  return join(tmp, name);
}

const own = JSON.parse(readFileSync(join(ROOT, 'contract', 'role-meanings.json'), 'utf8'));
const stale = structuredClone(own);
for (const row of Object.values(stale.OMX_PLUGINS_ROLE_MEANINGS.roles)) row.meaning = 'unknown';

const fails = [];
try {
  for (const [name, dir] of [['none', contractDir('none')], ['stale', contractDir('stale', { 'role-meanings.json': stale })]]) {
    const env = { ...process.env, OMX_CONTRACT_PATH: dir };
    delete env.OMX_ROLE_MEANINGS;
    const r = spawnSync(process.execPath, [join(ROOT, 'tools', 'gen.mjs'), '--check'], { cwd: ROOT, env, encoding: 'utf8' });
    if (r.status === 0) console.log(`ok   ${name}: gen --check passes over every plugin`);
    else fails.push(`${name}: gen --check exit ${r.status}: ${(r.stderr + r.stdout).trim().split('\n').filter((l) => /FamilyNotBacked|STALE|Error/.test(l)).slice(-2).join(' | ')}`);
  }
} finally {
  rmSync(tmp, { recursive: true, force: true });
}
for (const f of fails) console.error(`FAIL ${f}`);
process.exit(fails.length ? 1 : 0);
