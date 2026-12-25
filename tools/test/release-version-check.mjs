// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
//
// Every generated file that states a version states its PLUGIN's: the version the plugin declares in its own contract
// (BUILDING.md, "A plugin's own version"), never the package's VERSION. Reads the committed plugins/*/generated
// headers (<NAME>_VERSION), each plugin's descriptor and each LV2 plugin .ttl, and fails naming the file when one
// differs from the plugin's declared version. `--self-test` sabotages a copy of each kind of file, and a declared
// version moved alone, and expects red.
import { cpSync, existsSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { isMain } from '../omx-contract.mjs';
import { declaredVersions } from '../release-version.mjs';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..');

function walk(dir, out = []) {
  for (const e of readdirSync(dir, { withFileTypes: true })) {
    const p = join(dir, e.name);
    if (e.isDirectory()) { if (e.name !== 'build') walk(p, out); } else out.push(p);
  }
  return out;
}

/** The disagreements under `root`: [{ file, said, want }]. */
export function check(root) {
  const declared = declaredVersions(root);
  const bad = [], seen = { header: 0, descriptor: 0, ttl: 0 };
  for (const f of walk(join(root, 'plugins'))) {
    const rel = f.slice(root.length + 1), stem = rel.split('/')[1];
    const text = f.endsWith('.h') || f.endsWith('.json') || f.endsWith('.ttl') ? readFileSync(f, 'utf8') : '';
    const want = declared.get(stem)?.version;
    const say = (kind, said) => { seen[kind]++; if (said !== want) bad.push({ file: rel, said, want: want ?? '(no declared version)' }); };
    if (/\/generated\/[^/]*\.h$/.test(f)) { const m = text.match(/^#define OMX_\w+_VERSION "([^"]*)"/m); if (m) say('header', m[1]); }
    else if (/\.descriptor\.json$/.test(f)) say('descriptor', JSON.parse(text).plugin.version);
    else if (/\/generated\/[^/]*\.lv2\/(?!manifest)[^/]*\.ttl$/.test(f)) {
      const mi = text.match(/lv2:minorVersion (\d+)/), mu = text.match(/lv2:microVersion (\d+)/);
      if (mi && mu) say('ttl', `${(want ?? '0').split('.')[0]}.${mi[1]}.${mu[1]}`);
    }
  }
  return { bad, seen, declared };
}

if (isMain(import.meta.url)) {
  const { bad, seen, declared } = check(ROOT);
  if (!seen.header || !seen.descriptor || !seen.ttl) { console.error(`FAIL release-version: read ${JSON.stringify(seen)}; a kind of file was not found`); process.exit(1); }
  for (const b of bad) console.error(`FAIL ${b.file} says ${b.said}, its plugin declares ${b.want}`);
  if (bad.length) process.exit(1);
  console.log(`ok   ${seen.header} headers, ${seen.descriptor} descriptors, ${seen.ttl} LV2 plugin files carry their plugin's own version (${declared.size} plugins)`);
  if (process.argv.includes('--self-test')) {
    const tmp = mkdtempSync(join(tmpdir(), 'relver-'));
    try {
      cpSync(join(ROOT, 'plugins'), join(tmp, 'plugins'), { recursive: true, filter: (s) => !/\/build(\/|$)/.test(s) });
      cpSync(join(ROOT, 'packaging'), join(tmp, 'packaging'), { recursive: true });
      const arms = {
        'a header': (f) => /\/generated\/[^/]*\.h$/.test(f) && /^#define OMX_\w+_VERSION "/m.test(readFileSync(f, 'utf8')),
        'a generated descriptor': (f) => /omx-strip\.descriptor\.json$/.test(f),
        'a plugin .ttl': (f) => /\.lv2\/(?!manifest)[^/]*\.ttl$/.test(f) && /lv2:microVersion/.test(readFileSync(f, 'utf8')),
        'a declared version moved alone': (f) => /omx-comp\.descriptor\.json$/.test(f),
        "a variant's declared version moved alone": (f) => /omx-eq\.decl\.json$/.test(f),
      };
      for (const [name, pick] of Object.entries(arms)) {
        const f = walk(join(tmp, 'plugins')).find(pick);
        const t = readFileSync(f, 'utf8');
        writeFileSync(f, t.replace(/("version": ")[\d.]+|(_VERSION ")[\d.]+|(lv2:microVersion )\d+/, (m, a, b, c) => `${a ?? b ?? c}${c ? '999' : '0.0.1'}`));
        if (!check(tmp).bad.length) { console.error(`FAIL self-test: ${name} went unnoticed`); process.exit(1); }
        writeFileSync(f, t);
      }
      const spec = join(tmp, 'packaging', 'omx-plugins.spec');
      writeFileSync(spec, readFileSync(spec, 'utf8').replace(/^Version:.*/m, 'Version: 9.9.9'));
      if (check(tmp).bad.length) { console.error('FAIL self-test: a moved package VERSION reached a plugin\'s version'); process.exit(1); }
      console.log('ok   self-test: a header, a generated descriptor, a .ttl and a declared version moved alone each go red; a moved package VERSION does not');
    } finally { rmSync(tmp, { recursive: true, force: true }); }
  }
}
