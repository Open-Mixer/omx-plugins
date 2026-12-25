#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * plugin-category-check.mjs — every shipped plugin declares what a console needs to offer it and draw it: its one
 * `category` (the row a console's folded strip line groups it under, schema/plugin.decl.schema.json `$defs.category`)
 * and a panel `family` other than `none` (the house view a console draws instead of its generic editor). A test
 * plugin (omx-test-*) declares neither: it is never offered.
 * `make plugin-category`, part of `make test`.
 *
 * A plugin no design gives a family, whose parameters play no family's roles, declares panel family `none` and says why
 * in its declaration's `familyWhy` (schema/plugin.decl.schema.json), a sentence of its own; the list of such plugins is
 * derived from the declarations, never kept here. A family other than none with a `familyWhy` is red: the reason went
 * stale.
 *
 *   node tools/test/plugin-category-check.mjs               the check, over every declaration
 *   node tools/test/plugin-category-check.mjs --self-test   the check, then: no category, a category outside the
 *                                                           schema's, a test plugin with one, family none with no
 *                                                           familyWhy or an empty one, a family with a familyWhy:
 *                                                           each red; a declared plugin, a family-none plugin that
 *                                                           says why and a bare test plugin: each green
 */
import { readdirSync, readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const SCHEMA = 'schema/plugin.decl.schema.json';

/** Whether `stem` is a test plugin, which is never offered and declares no category. */
export const isTestPlugin = (stem) => stem.startsWith('omx-test-');

/** The categories the schema allows. */
export function categories(schema) {
  const list = schema?.$defs?.category?.enum;
  if (!Array.isArray(list) || list.length < 2) throw new Error(`${SCHEMA}: $defs.category has no enum of the categories`);
  return list;
}

/** The refusals of one declaration `decl` of plugin `stem`. */
export function drift(stem, decl, allowed) {
  const errors = [];
  if (isTestPlugin(stem)) {
    if (decl.category !== undefined) errors.push('a test plugin declares a category; it is never offered');
    return errors;
  }
  if (decl.category === undefined) errors.push(`declares no category (one of ${allowed.join(', ')})`);
  else if (!allowed.includes(decl.category)) errors.push(`declares category ${JSON.stringify(decl.category)}, not one of ${allowed.join(', ')}`);
  const family = decl.panel?.family;
  const why = decl.familyWhy;
  if (family === 'none' && (typeof why !== 'string' || why.trim() === '')) errors.push('declares panel family none and no "familyWhy": give it the family its design names and its roles, or say why it has none');
  if (family !== 'none' && why !== undefined) errors.push(`declares panel family ${JSON.stringify(family)} and still says "familyWhy": drop the reason`);
  return errors;
}

const allowed = categories(JSON.parse(readFileSync(join(root, SCHEMA), 'utf8')));
const errors = [];
const counts = {};
const none = [];
let read = 0;
for (const e of readdirSync(join(root, 'plugins'), { withFileTypes: true })) {
  if (!e.isDirectory()) continue;
  const rel = join('plugins', e.name, `${e.name}.decl.json`);
  let decl;
  try { decl = JSON.parse(readFileSync(join(root, rel), 'utf8')); } catch { continue; }
  read++;
  for (const m of drift(e.name, decl, allowed)) errors.push(`${rel}: ${m}`);
  if (decl.category !== undefined) counts[decl.category] = (counts[decl.category] ?? 0) + 1;
  if (decl.panel?.family === 'none') none.push(e.name);
}
if (read === 0) errors.push('no declaration was read');
if (errors.length) {
  for (const e of errors) console.error(`plugin-category: ${e}`);
  process.exit(1);
}
console.log(`plugin-category: ${read} declarations; ${Object.entries(counts).map(([c, n]) => `${c} ${n}`).join(', ')}; ${none.length} keep family none, each saying why (${none.join(', ')})`);

if (process.argv.includes('--self-test')) {
  let fail = 0;
  const want = (arm, stem, decl, red) => {
    const out = drift(stem, decl, allowed);
    if (Boolean(out.length) === red) console.log(`SABOTAGE ${arm}: ${red ? `red (${out[0]})` : 'green'}`);
    else {
      console.error(`SABOTAGE ${arm}: ${red ? 'STAYED GREEN' : `went red (${out[0]})`}`);
      fail++;
    }
  };
  const fam = { family: 'dynamics' };
  want('no category', 'omx-comp', { panel: fam }, true);
  want('a category outside the schema', 'omx-comp', { category: 'space', panel: fam }, true);
  want('a test plugin with a category', 'omx-test-sine-voice', { category: allowed[0] }, true);
  want('family none with no familyWhy', 'omx-plosive', { category: allowed[0], panel: { family: 'none' } }, true);
  want('family none with an empty familyWhy', 'omx-plosive', { category: allowed[0], panel: { family: 'none' }, familyWhy: ' ' }, true);
  want('a family with a familyWhy', 'omx-strip', { category: allowed[0], panel: fam, familyWhy: 'a chain' }, true);
  want('a declared plugin', 'omx-comp', { category: allowed[0], panel: fam }, false);
  want('family none saying why', 'omx-plosive', { category: allowed[0], panel: { family: 'none' }, familyWhy: 'no family has its roles' }, false);
  want('a bare test plugin', 'omx-test-sine-voice', {}, false);
  if (fail) process.exit(1);
  console.log('plugin-category self-test: every sabotage red, every declared plugin green');
}
