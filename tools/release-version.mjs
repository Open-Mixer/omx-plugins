// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
//
// Two versions, never one for the other (BUILDING.md, "A plugin's own version"). The tree's release version is the
// spec's Version: (the Makefile's VERSION reads it), the one line a release bumps: it names the package and its archive and reaches no plugin's
// bytes. A plugin's version is its own, declared once in its own contract and written by tools/gen.mjs into the
// generated header, the descriptor and the LV2 version lines.
import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { join } from 'node:path';
import { FACES } from './live-faces.mjs';

const SEMVER = /^\d+\.\d+\.\d+$/;

export function releaseVersion(root) {
  const file = join(root, 'packaging', 'omx-plugins.spec');
  const m = readFileSync(file, 'utf8').match(/^Version:\s*(\d+\.\d+\.\d+)\s*$/m);
  if (!m) throw new Error(`${file}: no Version: x.y.z`);
  return m[1];
}

/** The version plugin `stem` declares, read from its declaration `d` as loaded from `file`: a described plugin's
 * descriptor plugin.version (viewOf put it in d.version), a whole declaration's version, a variant's entry of the
 * base's variants.of[] (expandVariant put it in d.version). Throws, naming the file, when none is declared. */
export function pluginVersion(file, d, stem) {
  const v = d.described && d.descriptor ? d.descriptor.plugin?.version : d.version;
  if (typeof v !== 'string' || !SEMVER.test(v))
    throw new Error(`${file}: plugin ${stem} declares no version of its own (MAJOR.MINOR.PATCH): ${d.variantOf ? `its entry of ${d.variantOf.stem}'s variants.of[] says` : d.described ? 'its descriptor\'s plugin.version says' : 'its declaration\'s version says'} ${JSON.stringify(v)}`);
  return v;
}

const json = (f) => JSON.parse(readFileSync(f, 'utf8'));
const isWhole = (d) => d.variants !== undefined || d.binding === 'chain';

/** Each plugin's declared version under `root`, by stem, and the file that declares it: a described plugin's
 * descriptor, a whole declaration (a chain, a test instrument), a variant's entry of its base's variants.of[]. */
export function declaredVersions(root) {
  const out = new Map();
  const plugins = join(root, 'plugins');
  for (const stem of readdirSync(plugins)) {
    const decl = join(plugins, stem, `${stem}.decl.json`), desc = join(plugins, stem, `${stem}.descriptor.json`);
    if (!existsSync(decl)) continue;
    const d = json(decl);
    if (d.variants) { for (const v of d.variants.of) out.set(v.stem, { version: v.version, file: `plugins/${stem}/${stem}.decl.json (variants.of ${v.stem})` }); continue; }
    if (!isWhole(d) && existsSync(desc)) out.set(stem, { version: json(desc).plugin.version, file: `plugins/${stem}/${stem}.descriptor.json` });
    else out.set(stem, { version: d.version, file: `plugins/${stem}/${stem}.decl.json` });
  }
  // a worker-threaded face (omx-fbs, omx-hrp) has no declaration file: tools/live-faces.mjs's FACES entry is its declaration
  for (const [stem, f] of Object.entries(FACES))
    if (existsSync(join(plugins, stem))) out.set(stem, { version: f.version, file: `tools/live-faces.mjs (FACES ${stem})` });
  return out;
}

