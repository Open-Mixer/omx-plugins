#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * gen-presets.mjs — the factory presets: presets/<plugin id>/<preset id>.json, one file per preset,
 * in the console's preset format (org.openmixer.preset/1), from each plugin's own presets file,
 * plugins/<stem>/<stem>.presets.json (a variant's folder reads its base's; docs/presets.md). A preset there names the
 * values it changes; the rest come up at the plugin's declared defaults, so each file carries the whole plugin. A
 * choice is written by its label ('Tube') and the file records both the value and the label. A presets file's
 * `leftOut` names the parameters a preset must not decide (the gate's and the compressor's key source, the mix of the
 * reverb and the delay: they belong to the place the plugin sits in), and `leftOutWhy` says why.
 * A shipped plugin with no presets file is refused, naming the file to write; so is a presets file no plugin reads.
 *
 * Usage: `node tools/gen-presets.mjs [--check]` — `--check` writes nothing and fails on a stale,
 * missing or extra file. The files are installed read only to $(PREFIX)/share/omx/presets.
 *
 * From the same presets, each LV2 bundle's plugins/<stem>/generated/<stem>.lv2/presets.ttl: one
 * pset:Preset per file (docs/presets.md); tools/gen.mjs lists them in the bundle's manifest.
 */
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { basename, dirname, join } from 'node:path';
import { FORMAT, PRESET_DIR, ROOT, plugins, presetFiles, presetsTtl } from './preset-lib.mjs';
import { isMain } from './omx-contract.mjs';
import { baseOf } from './variants.mjs';

/** The date every factory file carries: fixed, so regenerating changes nothing. */
const WHEN = '2026-10-17T00:00:00Z';
/** The keys a plugin's presets file may carry, and a preset in it. */
const FILE_KEYS = new Set(['$comment', 'leftOut', 'leftOutWhy', 'presets']);
const PRESET_KEYS = new Set(['id', 'name', 'values', 'curve', 'why']);

/** The presets file of plugin folder `stem`: its own <stem>.presets.json, or, for a variant's folder (generated files
 * only, tools/variants.mjs), its base's: one set for every band count. */
export function presetsFileOf(stem, root = ROOT) {
  const own = `plugins/${stem}/${stem}.presets.json`;
  if (existsSync(join(root, own))) return own;
  const base = baseOf(join(root, 'plugins', stem));
  const baseStem = base && basename(dirname(base.file));
  return baseStem ? `plugins/${baseStem}/${baseStem}.presets.json` : own;
}

/** A plugin's presets file, read and checked for its shape: `{ leftOut, presets: [{ id, name, values | curve }] }`;
 * undefined when there is none. */
export function readPresetsFile(rel, root = ROOT) {
  const full = join(root, rel);
  if (!existsSync(full)) return undefined;
  let doc;
  try { doc = JSON.parse(readFileSync(full, 'utf8')); } catch (e) { throw new Error(`${rel}: ${e.message}`); }
  for (const k of Object.keys(doc)) if (!FILE_KEYS.has(k)) throw new Error(`${rel}: '${k}' is no key of a presets file (${[...FILE_KEYS].join(', ')})`);
  if (!Array.isArray(doc.presets) || doc.presets.length === 0) throw new Error(`${rel}: "presets" lists no preset`);
  if (doc.leftOut !== undefined && (!Array.isArray(doc.leftOut) || !doc.leftOutWhy)) throw new Error(`${rel}: "leftOut" is a list of symbols, and "leftOutWhy" says why`);
  const seen = new Set();
  for (const [k, p] of doc.presets.entries()) {
    for (const key of Object.keys(p)) if (!PRESET_KEYS.has(key)) throw new Error(`${rel}: presets[${k}]: '${key}' is no key of a preset (${[...PRESET_KEYS].join(', ')})`);
    if (typeof p.id !== 'string' || typeof p.name !== 'string' || !p.name) throw new Error(`${rel}: presets[${k}] has no id and name`);
    if (seen.has(p.id)) throw new Error(`${rel}: preset '${p.id}' is listed twice`);
    seen.add(p.id);
    if ((p.values === undefined) === (p.curve === undefined)) throw new Error(`${rel}: preset '${p.id}' carries "values" or, for a graphic EQ, "curve": one of the two`);
  }
  return doc;
}

/** The values of one preset as the file lists them: every parameter, the plugin's order. */
function paramsOf(plugin, values, skip) {
  const out = [];
  const named = new Set(Object.keys(values));
  for (const s of named) if (!plugin.params.some((p) => p.symbol === s)) throw new Error(`${plugin.id}: '${s}' is not a parameter`);
  for (const d of plugin.params) {
    if (skip.includes(d.symbol) && !named.has(d.symbol)) continue;
    let v = named.has(d.symbol) ? values[d.symbol] : d.def;
    const labels = plugin.labels.get(d.symbol);
    if (typeof v === 'string') {
      const hit = labels && [...labels].find(([, l]) => l === v);
      if (!hit) throw new Error(`${plugin.id}: '${d.symbol}' has no choice '${v}'`);
      v = hit[0];
    }
    const row = { symbol: d.symbol, unit: d.unit, value: v };
    if (labels?.has(v)) row.label = labels.get(v);
    out.push(row);
  }
  return out;
}

/** The values of a graphic EQ preset, its curve `[[Hz, dB], ...]`: the named bands at their dB, the rest flat. */
function geqValues(plugin, curve) {
  const points = Object.fromEntries(curve);
  const hz = (name) => parseFloat(name) * (/kHz/.test(name) ? 1000 : 1);
  const values = {};
  const used = new Set();
  for (const d of plugin.params) {
    const f = hz(d.name);
    const key = Object.keys(points).find((k) => Math.abs(Number(k) - f) < 1e-6);
    if (key !== undefined) { values[d.symbol] = points[key]; used.add(key); }
  }
  for (const k of Object.keys(points)) if (!used.has(k)) throw new Error(`${plugin.id}: no fader at ${k} Hz`);
  return values;
}

/** path -> content, for every preset: each shipped plugin's, from the presets file of its folder. */
export function build(root = ROOT) {
  const files = new Map();
  const missing = [];
  const shipped = plugins(root);
  for (const plugin of shipped) {
    const rel = presetsFileOf(plugin.stem, root);
    const doc = readPresetsFile(rel, root);
    if (!doc) { missing.push(`${plugin.id} (write ${rel})`); continue; }
    const presets = [];
    for (const { id: pid, name, values, curve } of doc.presets) {
      const preset = { format: FORMAT, plugin: { id: plugin.id }, id: pid, name, carries: 'params', params: paramsOf(plugin, curve ? geqValues(plugin, curve) : values, doc.leftOut ?? []), createdAt: WHEN, modifiedAt: WHEN, copyOf: null };
      files.set(`${PRESET_DIR}/${plugin.id}/${pid}.json`, `${JSON.stringify(preset, null, 2)}\n`);
      presets.push(preset);
    }
    presets.sort((a, b) => (`${a.id}.json` < `${b.id}.json` ? -1 : 1));
    files.set(`plugins/${plugin.stem}/generated/${plugin.stem}.lv2/presets.ttl`, presetsTtl(plugin, presets));
  }
  if (missing.length) throw new Error(`no factory presets for ${missing.join(', ')}: docs/presets.md`);
  // a presets file in a folder no shipped plugin reads is a second home, never silently skipped
  const read = new Set(shipped.map((p) => presetsFileOf(p.stem, root)));
  for (const n of readdirSync(join(root, 'plugins')).sort()) {
    const rel = `plugins/${n}/${n}.presets.json`;
    if (existsSync(join(root, rel)) && !read.has(rel)) throw new Error(`${rel}: no shipped plugin reads it (its folder generates no parameter header)`);
  }
  return files;
}

/** Hold the tree at `root` to build(): `{ want, stale, extra }`, each stale file written and each extra one removed unless
 * `check`. tools/gen.mjs calls it too, so a new plugin's presets come with `node tools/gen.mjs`. */
export function writePresets(root = ROOT, check = false) {
  const want = build(root);
  const have = new Set(presetFiles(root).map((f) => f.file));
  const stale = [];
  for (const [path, text] of want) {
    const full = join(root, path);
    have.delete(path);
    if (existsSync(full) && readFileSync(full, 'utf8') === text) continue;
    stale.push(path);
    if (!check) { mkdirSync(join(full, '..'), { recursive: true }); writeFileSync(full, text); }
  }
  const extra = [...have];
  if (!check) for (const e of extra) rmSync(join(root, e));
  return { want, stale, extra };
}

if (isMain(import.meta.url)) {
  const check = process.argv.includes('--check');
  const { want, stale, extra } = writePresets(ROOT, check);
  if (check && (stale.length || extra.length)) {
    for (const s of stale) console.error(`gen-presets: ${s} is stale or missing`);
    for (const e of extra) console.error(`gen-presets: ${e} is not a declared preset`);
    process.exit(1);
  }
  const json = [...want.keys()].filter((p) => p.startsWith(`${PRESET_DIR}/`));
  console.log(`gen-presets: ${json.length} presets for ${new Set(json.map((p) => p.split('/')[1])).size} plugins${check ? ' are fresh' : `, ${stale.length} written, ${extra.length} removed`}`);
}
