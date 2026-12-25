#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * presets-check.mjs — every factory preset file parses, holds to the preset schema (omx-clap's domain omx-clap/preset), belongs to a shipped plugin, names only that
 * plugin's parameters, and keeps each value inside the travel its generated header declares (whole
 * steps where the parameter is stepped, a choice's label where it has one). Every shipped plugin has
 * at least one preset. The two presets measured on the console are pinned to their values here, and to their
 * measured figures through the DSP by tools/test/preset-figures.mjs (`make presets-figures`).
 * `make presets`, part of `make test`; `--self-test` breaks a copy of a preset each way and wants each red, the schema reader refuses a word it does not know,
 * and a copy of the contract directory whose omx-clap/preset domain is another package's, or lacks, is refused by name.
 */
import { spawnSync } from 'node:child_process';
import { cpSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { installedContractDir } from '../omx-contract.mjs';
import { PRESET_DOMAIN, ROOT, plugins, presetFiles, presetSchema, problems, schemaProblems } from '../preset-lib.mjs';

const shipped = plugins();
const byId = new Map(shipped.map((p) => [p.id, p]));
const files = presetFiles();
const errors = [];
for (const { file, dir, preset } of files) errors.push(...problems(file, dir, preset, byId.get(dir)));
for (const p of shipped) if (!files.some((f) => f.dir === p.id)) errors.push(`${p.id}: no factory presets`);

// The figures measured on the console (the console's catalogue): the guitar amp's two stages and the dimension.
const value = (dir, id, symbol) => files.find((f) => f.dir === dir && f.preset.id === id)?.preset.params.find((p) => p.symbol === symbol)?.value;
const pinned = [
  ['org.openmixer.eq8', 'amp-input', 'b1_freq', 2500], ['org.openmixer.eq8', 'amp-input', 'b1_gain', 4], ['org.openmixer.eq8', 'amp-input', 'b1_q', 1], ['org.openmixer.eq8', 'amp-input', 'b1_on', 1], ['org.openmixer.eq8', 'amp-input', 'b1_type', 0],
  ['org.openmixer.drive', 'amp-tube', 'amount', 18], ['org.openmixer.drive', 'amp-tube', 'character', 0.6], ['org.openmixer.drive', 'amp-tube', 'curve', 2], ['org.openmixer.drive', 'amp-tube', 'hfRolloff', 1],
  ['org.openmixer.chorus', 'dimension', 'voices', 2], ['org.openmixer.chorus', 'dimension', 'spread', 0.5], ['org.openmixer.chorus', 'dimension', 'mix', 100],
];
for (const [dir, id, symbol, want] of pinned) if (value(dir, id, symbol) !== want) errors.push(`${dir}/${id}: ${symbol} is ${value(dir, id, symbol)}, measured at ${want}`);

if (process.argv.includes('--self-test')) {
  const drive = byId.get('org.openmixer.drive');
  const good = JSON.parse(readFileSync(join(ROOT, 'presets/org.openmixer.drive/amp-tube.json'), 'utf8'));
  const run = (mutate) => { const c = structuredClone(good); mutate(c); return problems('presets/org.openmixer.drive/amp-tube.json', 'org.openmixer.drive', c, drive).length; };
  const arms = {
    'a value above its travel': (c) => { c.params.find((p) => p.symbol === 'amount').value = 37; },
    'a value below its travel': (c) => { c.params.find((p) => p.symbol === 'trim').value = -25; },
    'a fractional step': (c) => { c.params.find((p) => p.symbol === 'bandFreq').value = 2000.5; },
    'a parameter the plugin lacks': (c) => { c.params.push({ symbol: 'wobble', unit: 'none', value: 0 }); },
    'a label the plugin does not give': (c) => { c.params.find((p) => p.symbol === 'curve').label = 'Fuzz'; },
    'a plugin that is a string': (c) => { c.plugin = c.plugin.id; },
    'a plugin with an empty id': (c) => { c.plugin.id = ''; },
    'a date with no UTC mark': (c) => { c.createdAt = '2026-10-17T00:00:00'; },
    'a state in a params-only format': (c) => { c.state = { encoding: 'base64', context: 'preset', bytes: '' }; },
  };
  if (problems('presets/org.openmixer.drive/amp-tube.json', 'org.openmixer.drive', good, drive).length) errors.push('self-test: the untouched copy is red');
  for (const [name, mutate] of Object.entries(arms)) if (run(mutate) === 0) errors.push(`self-test: ${name} stays green`);
  let refused = false;
  try { schemaProblems({}, { ...presetSchema(), oneOf: [] }); } catch { refused = true; }
  if (!refused) errors.push('self-test: the schema reader takes a word it does not know');
  // the schema is read from omx-clap's domain only: a copy whose owner is plugin-hostd, and one without the domain, are refused
  mkdirSync(join(ROOT, 'build', 'tmp'), { recursive: true });
  const scratch = mkdtempSync(join(ROOT, 'build', 'tmp', 'presets-owner-'));
  const read = (dir) => spawnSync(process.execPath, ['--input-type=module', '-e', `import { presetSchema } from ${JSON.stringify(join(ROOT, 'tools', 'preset-lib.mjs'))}; presetSchema();`], { env: { ...process.env, OMX_INSTALLED_CONTRACTDIR: dir }, encoding: 'utf8' });
  try {
    const owned = join(scratch, 'owned');
    cpSync(join(installedContractDir(), PRESET_DOMAIN), join(owned, PRESET_DOMAIN), { recursive: true });
    const doc = join(owned, PRESET_DOMAIN, 'preset.json'), d = JSON.parse(readFileSync(doc, 'utf8'));
    d.info['x-owner'] = 'plugin-hostd';
    writeFileSync(doc, JSON.stringify(d));
    let r = read(owned);
    if (!(r.status !== 0 && /the domain omx-clap\/preset is "plugin-hostd"'s, not omx-clap's/.test(r.stderr))) errors.push('self-test: a preset schema that is not omx-clap\'s is taken');
    r = read(join(scratch, 'none'));
    if (!(r.status !== 0 && /the preset schema, the domain omx-clap\/preset, is not installed/.test(r.stderr))) errors.push('self-test: no omx-clap/preset domain is not refused by name');
  } finally {
    rmSync(scratch, { recursive: true, force: true });
  }
}

if (errors.length) {
  for (const e of errors) console.error(`presets: ${e}`);
  process.exit(1);
}
console.log(`presets: ${files.length} presets of ${shipped.length} plugins, every value inside its declared travel`);
