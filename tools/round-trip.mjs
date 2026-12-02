#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * round-trip.mjs — the authored descriptor against what plugin-hostd scans back from our built faces
 * (docs/declaration-as-descriptor.md, "The round trip"; Open-Mixer/omx-plugins#210, decision B). tools/round-trip.sh
 * generates and builds each described plugin and writes `plugin-hostd-probe describe` of both faces; this compares
 * each scanned descriptor with the authored one, word by word, one line each:
 *
 *   equal <format> <where> <word>             the face states what the descriptor says
 *   lost <format> <where> <word> <authored>   the face does not carry the word: no row of plugin-hostd's <format>
 *                                             table reads it back, or the scan states none (`unknown`, or absent)
 *   differs <format> <where> <word> ...       the face states another value
 *
 * A word the format's table has no row for is lost by name, never filled in; so is a value the scan leaves unknown.
 * What the format itself says otherwise is named here, each once: an LV2 plugin's id is its URI and an LV2 control's
 * id its symbol (omx-contract's descriptor schema; plugin-hostd docs/formats.md), an LV2 face's audio ports are one
 * per channel with the generator's own symbols and names (the descriptor's port id and name are CLAP's), a CLAP face
 * reads back the float it stores. The face's own bypass (CLAP_PARAM_IS_BYPASS, lv2:enabled) stands beside the controls.
 * A meter is an output control port on the LV2 face, which a scan reads as a read-only control by the meter's symbol,
 * one per channel (`<symbol>_<channel>` past one); the CLAP face publishes it through clap.meters/1, which plugin-hostd's
 * CLAP table has no row for.
 * The bags (`extensions.<format>`) are equal: every source field the authored bag holds, the scanned one holds with the
 * same value (an LV2 field's values a set, as RDF states them).
 *
 * Pass: no `differs`, every bag equal, and the lost words the ones LOSSES names, by count (a new loss is red until the ledger is regenerated). LOSSES is counted against the versions LOSSES_COUNTED names, in a clean build environment (the
 * channel's BuildRequires only): a run where one of them is another version, or a package absent from the count is
 * installed, and losses moved, says so once, `ledger for <package> <counted>, installed <found>`, and the ledger is
 * counted again there.
 *
 * Usage: node tools/round-trip.mjs <scans dir> [--authored <stem>=<file>]... ; the scans dir holds <stem>.clap.json
 * and <stem>.lv2.json for every described plugin. --authored reads another descriptor in the plugin's place (the
 * sabotage arm's). Exit 1 when it does not pass.
 */
import { execFileSync } from 'node:child_process';
import { existsSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { descriptorFile } from './descriptor.mjs';
import { FACES as LIVE_FACES } from './live-faces.mjs';
import { lookupValues, pairedOnly, tableWords } from './format-tables.mjs';
import { compareVersions, isMain } from './omx-contract.mjs';

/** `cmd args`' trimmed output, or undefined when it fails or says nothing. */
function output(cmd, args) {
  try {
    return execFileSync(cmd, args, { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim() || undefined;
  } catch {
    return undefined;
  }
}

const pkgConfig = (...args) => output(process.env.PKG_CONFIG || 'pkg-config', args);

/** The installed plugin-hostd's version, as pkg-config reads it, or undefined. */
function hostdVersion() {
  return pkgConfig('--modversion', 'plugin-hostd');
}

/** The version of `pkg`'s contract in the first contract directory holding it ($OMX_CONTRACT_PATH, else omx-contract's
 * contractdir), or null when none does. */
function contractVersion(pkg) {
  const dirs = process.env.OMX_CONTRACT_PATH?.split(':').filter(Boolean) ?? [pkgConfig('--variable=contractdir', 'omx-contract')].filter(Boolean);
  const manifest = dirs.map((d) => join(d, pkg, 'MANIFEST.json')).find((f) => existsSync(f));
  return manifest ? JSON.parse(readFileSync(manifest, 'utf8')).version ?? null : null;
}

/** The installed version of each package LOSSES_COUNTED names (null: not installed; undefined: not readable). */
export function installedVersions() {
  return {
    'plugin-hostd': hostdVersion(),
    'omx-contract': pkgConfig('--modversion', 'omx-contract'),
    'omx-clap-host': /version:\s*(\S+)/.exec(output('omx-clap-host', ['--version']) ?? '')?.[1],
    'omx-plugins-contract': contractVersion('omx-plugins'),
  };
}

export const ROOT = resolve(new URL('..', import.meta.url).pathname);
export const FORMATS = ['clap', 'lv2'];

/** The losses of this tree, `<format> <word>` -> how many words (OR2: the meaning has a CLAP word for the bypass only
 * and an LV2 term for some meanings; LV2 has no unit for ""). Each other entry is a word the format's table has no
 * row for, or one its face states otherwise, named in the header above. */
/**
 * The versions LOSSES is counted against, in a clean fedora:45 with the channel's BuildRequires only: plugin-hostd's
 * format tables and probe, omx-contract's parameter contract, the CLAP host the probe loads through, and
 * omx-plugins-contract, whose installed descriptors lend a scan the meanings a face does not carry (null: not installed,
 * as in a build of omx-plugins).
 */
export const LOSSES_COUNTED = Object.freeze({
  'plugin-hostd': '0.22.2',
  'omx-contract': '0.24.0',
  'omx-clap-host': '0.36.0',
  'omx-plugins-contract': null,
});

/** What the ledger's losses are, by word; how many, per plugin, is the run's (LEDGER_FILE), never written here:
 * - a meaning (OR2): CLAP carries one only where plugin-hostd's tables have a row for it, LV2 one only where it has an
 *   lv2:designation; LV2 has no unit for none (a plain number). A unit is keyed by its PARAM_UNITS id, the word the
 *   descriptor states (C2), never its symbol (tools/test/round-trip-loss-units-check.mjs);
 * - CLAP: no row reads the units and steps the parameter contract does not, the session symbol, the LV2 URI, a
 *   side-chain's role or what an LV2 host may lend. A choice whose points are every whole step is CLAP_PARAM_IS_ENUM
 *   with its labels as value texts (omx-plugins#97), so its kind, labels, values and default come back; a scan's point
 *   ids are its labels, so our ids (the values as text) are no CLAP word; the choices with gaps (the HPF/LPF slopes'
 *   12 and 24 dB/oct of omx-eq8, omx-eq16, omx-eq32 and omx-strip) stay stepped travels, their kind, labels, values
 *   and default lost with the toggles' defaults (a scan reads no default of a toggle);
 * - LV2: no row reads a step, automation, the plugin's version or vendor (our .ttl writes no doap:maintainer); a
 *   control's id is its symbol and a point's id its label, so the CLAP id and our point ids are no LV2 word; the audio
 *   ports are one per channel, with the generator's symbols and names;
 * - LV2 port groups are flat: a control in a section's subgroup (an EQ's band, #257) carries the group, not the section
 *   above it;
 * - a filter section's response (an EQ's highpass) is no word of either face;
 * - the toggles UPSTREAM names, scanned as travels, carry no toggle's default;
 * - neither face carries a control's prose (omx-delay's sync), nor states that it reads the tempo: CLAP has no static
 *   word for it, and the LV2 face's control port supports time:Position, which a scan reads as no tempo word;
 * - a modulated delay's sweep (omx-rotary's, omx-contract 3.21.0): neither face states it, and a scan reads the latency
 *   the face reports, never the range its lag lies in;
 * - a meter: plugin-hostd's CLAP table has no row for clap.meters/1; an LV2 output control port carries its symbol,
 *   range, unit and scale, and no word for its CLAP id, kind, channel count or readout doc; a two-channel level is two
 *   ports, each named for its channel.
 */
/** The ledger: how many words each face of each described plugin loses, `{ <stem>: { '<format> <word>': n } }`. GENERATED
 * from the round-trip run into LEDGER_FILE (`tools/round-trip.sh --write-losses`), never raised by hand: a new plugin adds
 * its own entry, and `node tools/round-trip.mjs --check` (make completeness) names a plugin the file lacks or holds
 * beside none in the tree (omx-plugins#77). The losses are the words a format's table has no row for, or one its face
 * states otherwise, named above; what a count means is the run's lost lines. */
const LEDGER_NAME = 'tools/round-trip-losses.generated.json';
export const LEDGER_FILE = join(ROOT, LEDGER_NAME);

/** The ledger's per-plugin counts, read from a ledger file. */
export function readLedger(file = LEDGER_FILE) {
  return JSON.parse(readFileSync(file, 'utf8')).plugins;
}

/** The ledger's counts summed over its plugins, `<format> <word>` -> how many words. */
export function sumLosses(plugins) {
  const total = {};
  for (const counts of Object.values(plugins)) for (const [k, n] of Object.entries(counts)) total[k] = (total[k] ?? 0) + n;
  return Object.fromEntries(Object.entries(total).sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0)));
}

export const LOSSES = sumLosses(readLedger());

/** The ledger file's text for per-plugin counts: plugins and words sorted, one line a count, so two lanes that each add a
 * plugin touch different lines. */
export function ledgerText(plugins) {
  const sort = (o) => Object.fromEntries(Object.entries(o).sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0)));
  const body = Object.entries(sort(plugins))
    .map(([stem, counts]) => `    ${JSON.stringify(stem)}: {\n${Object.entries(sort(counts)).map(([k, n]) => `      ${JSON.stringify(k)}: ${n}`).join(',\n')}\n    }`)
    .join(',\n');
  return `{\n  "generated": "GENERATED by tools/round-trip.sh --write-losses from the round-trip run: do not edit; regenerate and commit (node tools/round-trip.mjs --check names the drift)",\n  "plugins": {\n${body}\n  }\n}\n`;
}

/** The plugins the ledger and the tree disagree on, as lines: a described plugin with no ledger entry, an entry for
 * none. No run is needed: which plugins are in the round trip is the tree's, and the counts are the run's (roundTrip). */
export function ledgerDrift(plugins, inside) {
  const lines = [];
  for (const s of inside) if (!(s in plugins)) lines.push(`ledger lacks ${s}: a described plugin with no entry in ${LEDGER_NAME}`);
  for (const s of Object.keys(plugins)) if (!inside.includes(s)) lines.push(`ledger holds ${s}: no described plugin of that name in the tree`);
  return lines;
}

/**
 * The ledger's lines and failures for the losses a run counted, against the `installed` versions of the packages
 * LOSSES_COUNTED names. Each lost word LOSSES names by its count is named; one it does not is an unnamed loss, a failure
 * each, when every installed version is the counted one (a version that cannot be read is not held against it). Where
 * one differs (a bump moves the tables, an installed omx-plugins-contract lends meanings) the moved counts are ONE
 * failure, said as that, naming each package that differs: the ledger is counted again, not read as unnamed losses.
 */
export function ledgerLines(losses, installed) {
  const lines = [];
  const keys = [...new Set([...Object.keys(LOSSES), ...Object.keys(losses)])].sort();
  const moved = keys.filter((k) => LOSSES[k] !== losses[k]);
  const shown = (v) => v ?? '(not installed)';
  const differ = Object.keys(LOSSES_COUNTED).filter((p) => installed[p] !== undefined && installed[p] !== LOSSES_COUNTED[p]);
  const elsewhere = differ.length > 0;
  if (elsewhere && moved.length > 0) {
    const what = differ.map((p) => `ledger for ${p} ${shown(LOSSES_COUNTED[p])}, installed ${shown(installed[p])}`).join('; ');
    lines.push(`${what}: ${moved.length} count(s) moved; count LOSSES again in a clean build environment and set LOSSES_COUNTED`);
  }
  for (const k of keys) {
    const ok = !moved.includes(k);
    const label = ok ? 'named' : elsewhere ? 'loss against the ledger\'s versions,' : 'unnamed';
    lines.push(`${label} loss ${k}: ${losses[k] ?? 0} word(s)${ok ? '' : `, LOSSES names ${LOSSES[k] ?? 0}`}`);
  }
  return { lines, fails: elsewhere ? (moved.length > 0 ? 1 : 0) : moved.length };
}

/** A break in plugin-hostd's wave tip, reported, each `differs` it causes printed with it
 * and not failing; the run fails when one no longer shows, so the entry leaves with the fix (an entry that names its
 * `at` ports: when a port outside them differs; an entry with a `through` also, when the installed plugin-hostd is past
 * it; an entry with a `through` and no `at` names a class and excuses any number of its differs). */
export const UPSTREAM = {
};

/** An UPSTREAM entry excuses a differ when it names no ports (`at`), or names this plugin's port. */
const excused = (entry, stem, where) => entry !== undefined && (entry.at === undefined || entry.at.includes(`${stem} ${where}`));

/** The described plugins (a descriptor beside the declaration), and the ones outside the round trip. */
export function described(root = ROOT) {
  const stems = readdirSync(join(root, 'plugins'), { withFileTypes: true }).filter((e) => e.isDirectory()).map((e) => e.name).sort();
  // the two worker faces (omx-fbs, omx-hrp: hand-written over omx-dsp's live shells, tools/live-faces.mjs) are outside it:
  // tools/test/live-faces-test.mjs holds their descriptor equal to their TTL and their C enum
  const inside = (s) => existsSync(join(root, 'plugins', s, descriptorFile(s))) && !(s in LIVE_FACES);
  return { inside: stems.filter(inside), outside: stems.filter((s) => !inside(s)) };
}

const f32 = (x) => (typeof x === 'number' ? Math.fround(x) : x);
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const sorted = (v) => (Array.isArray(v) ? [...v].sort() : [v]);
const FACE_OWN = { clap: 'bypass', lv2: 'enabled' };

/** The leaf words of `o`, `[path, value]`, arrays of scalars as one value. */
function leaves(o, path = '', out = []) {
  if (o && typeof o === 'object' && !Array.isArray(o)) for (const [k, v] of Object.entries(o)) leaves(v, path ? `${path}.${k}` : k, out);
  else out.push([path, o]);
  return out;
}

/** Every line of one face's comparison: `[{ verdict, format, where, word, authored, scanned }]`. */
export function compareFace(format, authored, scanned) {
  const out = [];
  const words = tableWords(format);
  // a value no row of the table gives the word is describe's own when no row set it (a CLAP control a `travel`, a CLAP
  // port that is not main `aux`): the face stated nothing
  const defaulted = (word, s) => pairedOnly(format, word) && words.has(word) && !Object.values(lookupValues(format, word)).some((v) => same(v, s));
  const emit = (where, word, a, s, carried = true) => {
    // CLAP states an integer travel's step (CLAP_PARAM_IS_STEPPED, scanned stepped) and has no word for its law: the log
    // of an integer frequency is lost on the CLAP face, as every log and linear scale is there
    const stepOnly = format === 'clap' && word === 'controls[].travel.scale' && a === 'log' && s === 'stepped';
    const verdict = !carried || stepOnly || s === undefined || s === 'unknown' || (!same(a, s) && defaulted(word, s)) ? 'lost' : same(a, s) ? 'equal' : 'differs';
    out.push({ verdict, format, where, word, authored: a, scanned: s });
  };
  const read = (word, base = word) => words.has(base) || words.has(base.replace(/^(controls|ports)\[\]\./, '$1[].'));

  // the plugin: what a face states of it
  const ap = authored.plugin, sp = scanned.plugin;
  for (const [k, a] of Object.entries(ap)) {
    if (k === 'format') continue;
    if (format === 'lv2' && k === 'id') emit('plugin', 'plugin.id', ap.uri, sp.id);
    else if (format === 'lv2' && k === 'uri') emit('plugin', 'plugin.uri', a, sp.uri);
    else emit('plugin', `plugin.${k}`, a, sp[k], read(`plugin.${k}`));
  }

  // the controls, in order, the face's own bypass beside them and, on LV2, the meters' read-only ports after them
  const outs = (authored.meters ?? []).flatMap((m) => (m.channels > 1 ? Array.from({ length: m.channels }, (_, k) => `${m.symbol}_${k}`) : [m.symbol]));
  const isMeterPort = (c) => format === 'lv2' && c.readonly === true && outs.includes(c.id);
  const sc = scanned.controls.filter((c) => c.meaning !== FACE_OWN[format] && !isMeterPort(c));
  if (sc.length !== authored.controls.length) out.push({ verdict: 'differs', format, where: 'controls', word: 'controls', authored: authored.controls.length, scanned: sc.length });
  authored.controls.forEach((c, i) => {
    const s = sc[i] ?? {};
    const where = c.symbol ?? String(c.id);
    for (const [path, a] of leaves(c)) {
      if (path.startsWith('source')) continue;
      const word = `controls[].${path}`;
      if (format === 'lv2' && path === 'id') emit(where, word, a, undefined, false);
      else if (format === 'lv2' && path === 'symbol') emit(where, word, a, s.id);
      // a choice's points carry its values and labels; describe names each point by its label, so the default is
      // the value it designates and our ids are no word a face carries
      else if (c.kind === 'choice' && s.kind === 'choice' && path === 'values') emit(where, word, a, s.values);
      else if (c.kind === 'choice' && s.kind === 'choice' && path === 'default') emit(where, word, c.values[c.ids.indexOf(a)], s.values?.[s.ids?.indexOf(s.default)]);
      else if (path === 'ids') emit(where, word, a, undefined, false);
      // an LV2 port group is one level (pg:group): a path [section, group] is carried as its last element, the LV2
      // group; the panel section above it is no LV2 word (Open-Mixer/omx-plugins#257)
      else if (format === 'lv2' && path === 'group' && Array.isArray(a) && a.length > 1) {
        emit(where, word, a.slice(-1), s.group);
        emit(where, `${word} (panel section)`, a.slice(0, -1), undefined, false);
      }
      else {
        const v = path.split('.').reduce((o, k) => o?.[k], s);
        const fl = format === 'clap' && path.startsWith('travel.') && typeof a === 'number';
        emit(where, word, fl ? f32(a) : a, fl ? f32(v) : v, word === 'controls[].symbol' ? false : read(word) || ['controls[].id', 'controls[].name'].includes(word));
      }
    }
  });

  // the meters: on LV2 each channel's read-only control, by its symbol; the CLAP scan reads no clap.meters/1
  const sm = scanned.controls.filter(isMeterPort);
  for (const m of authored.meters ?? []) {
    const where = `meter ${m.symbol}`;
    if (format === 'clap') {
      emit(where, 'meters[]', m.symbol, undefined, false);
      continue;
    }
    const chans = m.channels > 1 ? Array.from({ length: m.channels }, (_, k) => `${m.symbol}_${k}`) : [m.symbol];
    for (const sym of chans) {
      const s = sm.find((c) => c.id === sym);
      if (!s) {
        out.push({ verdict: 'differs', format, where, word: 'meters[].symbol', authored: sym, scanned: undefined });
        continue;
      }
      emit(where, 'meters[].symbol', sym, s.id);
      for (const k of ['min', 'max', 'unit', 'scale']) emit(where, `meters[].${k}`, m[k], s.travel?.[k]);
      // a meter of more than one channel is one port per channel, each named for its channel
      emit(where, 'meters[].name', m.name, m.channels > 1 ? undefined : s.name, m.channels === 1);
    }
    for (const k of ['id', 'kind', 'channels', 'doc']) if (m[k] !== undefined) emit(where, `meters[].${k}`, m[k], undefined, false);
  }

  // the ports: by direction, in order
  const sports = [...scanned.ports];
  for (const p of authored.ports) {
    const k = sports.findIndex((q) => q.direction === p.direction);
    const s = k < 0 ? {} : sports.splice(k, 1)[0];
    const where = `port ${p.direction} ${p.name}`;
    for (const [path, a] of leaves(p)) {
      const word = `ports[].${path}`;
      const perChannel = format === 'lv2' && p.kind === 'audio' && (path === 'id' || path === 'name');
      emit(where, word, a, s[path], !perChannel);
    }
  }
  for (const s of sports) out.push({ verdict: 'differs', format, where: `port ${s.direction} ${s.name}`, word: 'ports[]', authored: undefined, scanned: s.id });

  // the rest of the descriptor's words: latency, needs, instrument
  for (const k of ['latency', 'needs', 'instrument']) {
    for (const [path, a] of leaves(authored[k] ?? {}, k)) emit('plugin', path, a, path.split('.').reduce((o, x) => o?.[x], scanned), read(path));
    if (scanned[k] && !authored[k]) out.push({ verdict: 'differs', format, where: 'plugin', word: k, authored: undefined, scanned: scanned[k] });
  }

  // the bag
  const ab = authored.extensions?.[format] ?? {}, sb = scanned.extensions?.[format] ?? {};
  for (const [field, a] of Object.entries(ab)) {
    const s = sb[field];
    // the bag holds a field's one value as it is, two or more as a list (plugin-hostd docs/formats.md)
    const eq = format === 'lv2' ? same(sorted(a), sorted(s)) : same(a, s);
    out.push({ verdict: eq ? 'equal' : 'differs', format, where: 'bag', word: `extensions.${format}.${field}`, authored: a, scanned: s });
  }
  return out;
}

/** The lines of a whole run: `{ lines, losses, fails }`. */
export function roundTrip(scansDir, { root = ROOT, authoredFiles = {} } = {}) {
  const { inside, outside } = described(root);
  const lines = [], losses = {}, upstream = {}, perPlugin = {};
  let fails = 0;
  for (const stem of inside) {
    const authored = JSON.parse(readFileSync(authoredFiles[stem] ?? join(root, 'plugins', stem, descriptorFile(stem)), 'utf8'));
    for (const format of FORMATS) {
      const file = join(scansDir, `${stem}.${format}.json`);
      if (!existsSync(file)) {
        lines.push(`differs ${format} ${stem}: no scan (${file})`);
        fails++;
        continue;
      }
      for (const r of compareFace(format, authored, JSON.parse(readFileSync(file, 'utf8')))) {
        const show = (v) => (v === undefined ? '-' : JSON.stringify(v));
        if (r.verdict === 'equal') lines.push(`equal ${format} ${stem} ${r.where} ${r.word}`);
        else if (r.verdict === 'lost') {
          lines.push(`lost ${format} ${stem} ${r.where} ${r.word} ${show(r.authored)}`);
          const k = r.word === 'controls[].travel.unit' && format === 'lv2' ? `${format} ${r.word} ${show(r.authored)}` : `${format} ${r.word}`;
          losses[k] = (losses[k] ?? 0) + 1;
          perPlugin[stem] = perPlugin[stem] ?? {};
          perPlugin[stem][k] = (perPlugin[stem][k] ?? 0) + 1;
        } else if (excused(UPSTREAM[`${format} ${r.word} ${show(r.authored)} ${show(r.scanned)}`], stem, r.where)) {
          const k = `${format} ${r.word} ${show(r.authored)} ${show(r.scanned)}`;
          lines.push(`differs ${format} ${stem} ${r.where} ${r.word}: authored ${show(r.authored)}, scanned ${show(r.scanned)} (upstream: ${UPSTREAM[k].why})`);
          upstream[k] = (upstream[k] ?? 0) + 1;
        } else {
          lines.push(`differs ${format} ${stem} ${r.where} ${r.word}: authored ${show(r.authored)}, scanned ${show(r.scanned)}`);
          fails++;
        }
      }
    }
  }
  for (const stem of outside) lines.push(`outside ${stem}: no descriptor, outside the round trip`);
  for (const stem of inside) perPlugin[stem] = perPlugin[stem] ?? {};
  const ledger = ledgerLines(losses, installedVersions());
  lines.push(...ledger.lines);
  fails += ledger.fails;
  // which plugin moved: the totals above fail once; a count that moved BETWEEN plugins leaves the totals equal
  const had = readLedger();
  const drift = ledgerDrift(had, inside);
  for (const s of inside) for (const k of new Set([...Object.keys(had[s] ?? {}), ...Object.keys(perPlugin[s]), ])) if ((had[s]?.[k] ?? 0) !== (perPlugin[s][k] ?? 0)) drift.push(`ledger for ${s} ${k}: ${had[s]?.[k] ?? 0}, run ${perPlugin[s][k] ?? 0}`);
  lines.push(...drift.map((l) => `drift ${l}`));
  if (ledger.fails === 0 && drift.length > 0) fails++;
  for (const [k, { count: named, at, through }] of Object.entries(UPSTREAM)) {
    const count = at?.length ?? named;
    if (through !== undefined) {
      const v = hostdVersion();
      if (v === undefined || compareVersions(v, through) > 0) {
        lines.push(`unnamed upstream ${k}: plugin-hostd ${v ?? '(no version: pkg-config --modversion plugin-hostd)'} is past ${through}, the release the entry holds through: run without it, retire it if no named port differs, else move it on`);
        fails++;
        continue;
      }
    }
    const ok = through === undefined ? upstream[k] === count : upstream[k] > 0 && (count === undefined || upstream[k] <= count);
    lines.push(`${ok ? 'upstream' : 'unnamed upstream'} ${k}: ${upstream[k] ?? 0} word(s)${ok ? '' : `, UPSTREAM names ${count} (fixed upstream? remove the entry)`}`);
    if (!ok) fails++;
  }
  return { lines, losses, perPlugin, fails, inside, outside };
}

if (isMain(import.meta.url)) {
  const args = process.argv.slice(2);
  // --check: the ledger names exactly the tree's described plugins (no run, no scans); --write-losses <scans>: the
  // ledger written from a run (tools/round-trip.sh --write-losses)
  if (args[0] === '--check') {
    const root = args[1] === '--root' ? resolve(args[2]) : ROOT;
    const drift = ledgerDrift(readLedger(), described(root).inside);
    for (const l of drift) console.log(`drift ${l}`);
    console.log(drift.length ? `FAIL round-trip ledger: ${drift.length} drift(s); regenerate with tools/round-trip.sh --write-losses` : 'round-trip ledger: names every described plugin');
    process.exit(drift.length ? 1 : 0);
  }
  const write = args.includes('--write-losses');
  const rest = args.filter((a) => a !== '--write-losses');
  const authoredFiles = {};
  for (let i = 1; i < rest.length; i += 2) if (rest[i] === '--authored') { const [s, f] = rest[i + 1].split('='); authoredFiles[s] = f; }
  const run = roundTrip(rest[0], { authoredFiles });
  if (write) {
    writeFileSync(LEDGER_FILE, ledgerText(run.perPlugin));
    console.log(`round-trip: wrote ${LEDGER_NAME} for ${run.inside.length} plugins`);
    process.exit(0);
  }
  const { lines, fails, inside, outside } = run;
  for (const l of lines) console.log(l);
  const count = (v) => lines.filter((l) => l.startsWith(`${v} `)).length;
  const up = lines.filter((l) => l.startsWith('differs ') && l.includes(' (upstream: ')).length;
  console.log(`round-trip: ${inside.length} plugins, both faces: ${count('equal')} equal, ${count('lost')} lost, ${count('differs') - up} differs, ${up} upstream; ${outside.length} outside (${outside.join(', ')})`);
  if (fails) console.log(`FAIL round-trip: ${fails} difference(s) or unnamed loss(es)`);
  process.exitCode = fails ? 1 : 0;
}
