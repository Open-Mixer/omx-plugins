#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * tools/instrument-packs.mjs — the instrument packs (openmixer docs/design/specs/2026-10-19-instrument-packs.md):
 * ten meta packages, omx-instruments-{synths,keys,drums,samplers,all}-{live,studio}, whose members are weak
 * dependencies (Recommends) in the RPM spec and in debian/control.
 *
 * The one declared list, packaging/instrument-packs.json, says which instrument is in which group, the package that
 * carries it on each packaging, the plugins that package installs, and the live ceiling
 * (LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX). Live or studio is never written by hand: it is read from each plugin's
 * qualification record, through the store's one reader (`plugin-qualification-db query --json --records`, the base
 * layer, the declared offer, one host class per architecture). A plugin is LIVE when every record of it, at its host
 * class, says all of (spec section 2):
 *   - the declared host's verdict is in-process and qualified;
 *   - the note sweep ran and saw no allocation, lock or syscall while it played;
 *   - it starts no thread of its own (the record's behaviour.threads): no worker or thread that can read files while it
 *     plays. A record that holds no thread count is not known to stream nothing, and is studio;
 *   - its voiced cost at the reference rate, the p95 in ns per sample divided by the notes it held, is at or below the
 *     live ceiling in every cell measured at that rate.
 * A member is live when all its plugins are. A plugin with no record is studio. The -studio pack holds the whole group.
 *
 *   node tools/instrument-packs.mjs --write [--records <class>=<jsonl> ...]   derive and refill both files' regions
 *   node tools/instrument-packs.mjs --check [--records <class>=<jsonl> ...]   refuse a region that is not the derivation,
 *                                       and a -live pack that recommends a plugin whose record says isolated, over the
 *                                       ceiling, rt-unsafe under notes, possibly streaming, or that has no record
 *   node tools/instrument-packs.mjs --structure                               what holds without the store: each -studio
 *                                       pack is its whole group, each -live pack is inside its -studio pack, the -all
 *                                       packs recommend the four, and both files carry the same packs
 *   node tools/instrument-packs.mjs --self-test                               the checks over fixture records and files:
 *                                       an isolated, an over-ceiling, an unqualified, a rt-unsafe, a threaded and an
 *                                       unrecorded plugin in a -live pack each refuse; a drifted region refuses; the
 *                                       derivation passes
 * Without --records, each host class is read by running the reader ($PLUGIN_QUALIFICATION_DB_READER, else
 * plugin-qualification-db; $PLUGIN_QUALIFICATION_DB_BASE is handed to it as --base).
 * Exit: 0 pass, 1 refused, 2 the check could not run.
 */
import { execFileSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '..');
export const DECL_FILE = 'packaging/instrument-packs.json';
export const SPEC_FILE = 'packaging/omx-plugins.spec';
export const CONTROL_FILE = 'debian/control';
const REGION = 'instrument-packs';
export const FLAVOURS = ['live', 'studio'];
const PACKAGINGS = ['rpm', 'deb'];

class Unrunnable extends Error {}

function require_(cond, what) {
  if (!cond) throw new Unrunnable(`instrument-packs: ${what}`);
}

/** The pack's package name. */
export const packName = (group, flavour) => `omx-instruments-${group}-${flavour}`;

/**
 * The declared list, checked: a positive ceiling and reference rate, a host and an offer, a host class per architecture
 * of each packaging, groups, and members each in a declared group with, per packaging it is in, a package and at least
 * one `clap:` or `lv2:` plugin. Throws Unrunnable naming the first fault.
 */
export function loadDecl(text) {
  const d = JSON.parse(text);
  require_(Number.isFinite(d.LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX) && d.LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX > 0, 'LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX is not a positive number');
  require_(Number.isInteger(d.referenceRate) && d.referenceRate > 0, 'referenceRate is not a positive integer');
  require_(typeof d.host === 'string' && d.host !== '' && typeof d.offer === 'string' && d.offer !== '', 'host and offer must be words');
  for (const p of PACKAGINGS) require_(d.hostClasses?.[p] && Object.keys(d.hostClasses[p]).length > 0, `no host classes for ${p}`);
  require_(Array.isArray(d.groups) && d.groups.length > 0 && !d.groups.includes('all'), 'groups must be a list without "all"');
  require_(Array.isArray(d.members) && d.members.length > 0, 'no members');
  const seen = new Map();
  for (const m of d.members) {
    require_(typeof m.name === 'string' && d.groups.includes(m.group), `member ${m.name}: group ${m.group} is not declared`);
    require_(PACKAGINGS.some((p) => m[p]), `member ${m.name}: in no packaging`);
    for (const p of PACKAGINGS) {
      if (!m[p]) continue;
      require_(/^[a-z0-9][a-zA-Z0-9.+_-]+$/.test(m[p].package ?? ''), `member ${m.name}: ${p} package ${m[p].package} is not a package name`);
      require_(Array.isArray(m[p].plugins) && m[p].plugins.length > 0 && m[p].plugins.every((k) => /^(clap|lv2):\S+$/.test(k)), `member ${m.name}: ${p} plugins must be clap:<id> or lv2:<uri>`);
      const key = `${p}:${m[p].package}`;
      require_(!seen.has(key), `member ${m.name}: ${p} package ${m[p].package} is ${seen.get(key)}'s too`);
      seen.set(key, m.name);
    }
  }
  return d;
}

/** The reader's `--records` lines for one host class and offer: plugin key (`clap:<id>`, `lv2:<uri>`) -> its records. */
export function recordsByPlugin(stdout, hostClass, offer) {
  const out = new Map();
  for (const line of stdout.split('\n')) {
    if (line.trim() === '') continue;
    let row;
    try {
      row = JSON.parse(line);
    } catch {
      throw new Unrunnable(`the reader printed a line that is not JSON: ${line.slice(0, 80)}`);
    }
    if (row.host_class !== hostClass || row.offer !== offer || !row.record) continue;
    if (row.format !== 'clap' && row.format !== 'lv2') continue;
    const key = `${row.format}:${row.uri}`;
    if (!out.has(key)) out.set(key, []);
    out.get(key).push(row.record);
  }
  return out;
}

/** Why one record does not make its plugin live, as words; empty when it does. */
export function recordReasons(record, decl) {
  const why = [];
  const v = (record.verdicts ?? []).find((x) => x.host === decl.host);
  if (!v) why.push('no-verdict');
  else {
    if (v.hosting !== 'in-process') why.push('isolated');
    if (v.qualified !== true) why.push('not-qualified');
  }
  const grid = record.measurements?.grid ?? [];
  const swept = grid.filter((g) => g.noteSweep?.applicable === true);
  if (swept.length === 0) why.push('notes-unswept');
  else if (swept.some((g) => (g.noteSweep.allocations ?? 1) + (g.noteSweep.locks ?? 1) + (g.noteSweep.syscalls ?? 1) > 0)) why.push('rt-unsafe-under-notes');
  const t = record.measurements?.behaviour?.threads;
  if (!t || !Number.isFinite(t.before) || !Number.isFinite(t.afterFirstInstantiate)) why.push('threads-unmeasured');
  else if (t.afterFirstInstantiate > t.before) why.push('own-threads');
  const voiced = grid
    .filter((g) => g.rate === decl.referenceRate)
    .map((g) => g.cost)
    .filter((c) => Number.isFinite(c?.percentile?.value) && c.percentile.p === 95 && Number.isInteger(c?.voices?.held) && c.voices.held > 0);
  if (voiced.length === 0) why.push('voiced-cost-unmeasured');
  else if (voiced.some((c) => c.percentile.value / c.voices.held > decl.LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX)) why.push('over-ceiling');
  return why;
}

/** Why a plugin key is not live at a host class: `no-record`, or the first record's reasons that hold any. */
export function pluginReasons(key, records, decl) {
  const rs = records.get(key) ?? [];
  if (rs.length === 0) return ['no-record'];
  for (const r of rs) {
    const why = recordReasons(r, decl);
    if (why.length) return why;
  }
  return [];
}

/** A member's packages on one packaging: its package, then its content packages. */
const packagesOf = (m, p) => [m[p].package, ...(m[p].content ?? [])];

/**
 * The derivation: packaging -> arch -> group -> { live, studio } package lists, in the declared member order.
 * `recordsOf(hostClass)` answers that class's records by plugin.
 */
export function derive(decl, recordsOf) {
  const out = {};
  const cache = new Map();
  for (const p of PACKAGINGS) {
    out[p] = {};
    for (const [arch, hostClass] of Object.entries(decl.hostClasses[p])) {
      if (!cache.has(hostClass)) cache.set(hostClass, recordsOf(hostClass));
      const records = cache.get(hostClass);
      out[p][arch] = {};
      for (const g of decl.groups) {
        const members = decl.members.filter((m) => m.group === g && m[p]);
        const live = members.filter((m) => m[p].plugins.every((k) => pluginReasons(k, records, decl).length === 0));
        out[p][arch][g] = { live: live.flatMap((m) => packagesOf(m, p)), studio: members.flatMap((m) => packagesOf(m, p)) };
      }
    }
  }
  return out;
}

/** The studio lists alone, which need no record: every member of the group with that packaging. */
export function studioOnly(decl) {
  return derive(decl, () => new Map());
}

const GROUP_TEXT = {
  synths: 'synthesizers',
  keys: 'keyboard instruments (pianos, electric pianos and organs)',
  drums: 'drum instruments',
  samplers: 'samplers and sound-font players',
};

const SUMMARY = (g, f) =>
  g === 'all'
    ? `OpenMixer instrument packs: every group, ${f === 'live' ? 'the instruments that play live' : 'every instrument'}`
    : `OpenMixer instrument pack: ${GROUP_TEXT[g].replace(/ \(.*\)/, '')}${f === 'live' ? ' that play live' : ', live and studio'}`;

/** The description paragraph of one pack, as lines of at most 80 columns. */
function descriptionLines(decl, g, f, packaging) {
  const what = g === 'all' ? `the four instrument packs (${decl.groups.join(', ')})` : `the ${GROUP_TEXT[g]} of OpenMixer's instrument list`;
  const flavour =
    f === 'live'
      ? `only the ones whose qualification record says they play in the console's own process, real-time safe while played, starting no thread of their own, at or under ${decl.LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX} ns per sample per voice at ${decl.referenceRate / 1000} kHz. The list is derived from the records, never written by hand; an instrument with no record yet is in the studio pack only.`
      : 'every one of them, live or not: a studio machine has no reason to leave out the light ones.';
  const repos =
    packaging === 'rpm'
      ? 'Most come from the Audinux COPR (copr:ycollet/audinux): enable it first. '
      : 'It carries only the instruments Debian packages. ';
  const text = `A meta package with no files: it recommends ${what}, ${flavour} ${repos}Each member is a weak dependency, so one that is missing from the repositories never blocks the rest. Its documentation is on openmixer.org.`;
  const words = text.split(/\s+/);
  const lines = [];
  let cur = '';
  for (const w of words) {
    if (cur && (cur + ' ' + w).length > 78) {
      lines.push(cur);
      cur = w;
    } else cur = cur ? `${cur} ${w}` : w;
  }
  if (cur) lines.push(cur);
  return lines;
}

const PACKS = (decl) => [...decl.groups, 'all'].flatMap((g) => FLAVOURS.map((f) => [g, f]));

/** The spec's region: a %package, %description and empty %files section per pack, members under %ifarch. */
export function renderSpec(decl, derived) {
  const L = [];
  for (const [g, f] of PACKS(decl)) {
    const name = packName(g, f);
    L.push(`%package -n ${name}`, `Summary: ${SUMMARY(g, f)}`);
    if (g === 'all') for (const sub of decl.groups) L.push(`Recommends: ${packName(sub, f)} = %{version}-%{release}`);
    else
      for (const [arch, groups] of Object.entries(derived.rpm)) {
        const pkgs = groups[g][f];
        if (!pkgs.length) continue;
        L.push(`%ifarch ${arch}`, ...pkgs.map((p) => `Recommends: ${p}`), '%endif');
      }
    L.push('', `%description -n ${name}`, ...descriptionLines(decl, g, f, 'rpm'), '', `%files -n ${name}`, '');
  }
  if (L[L.length - 1] === '') L.pop();
  return L;
}

/** debian/control's region: one paragraph per pack, members with their architectures. */
export function renderControl(decl, derived) {
  const L = [];
  for (const [g, f] of PACKS(decl)) {
    const name = packName(g, f);
    let rec;
    if (g === 'all') rec = decl.groups.map((sub) => `${packName(sub, f)} (= \${binary:Version})`);
    else {
      const archs = new Map();
      for (const [arch, groups] of Object.entries(derived.deb))
        for (const p of groups[g][f]) {
          if (!archs.has(p)) archs.set(p, []);
          archs.get(p).push(arch);
        }
      const all = Object.keys(derived.deb);
      rec = [...archs].map(([p, as]) => (as.length === all.length ? p : `${p} [${as.join(' ')}]`));
    }
    L.push('', `Package: ${name}`, 'Section: metapackages', 'Architecture: any', 'Depends: ${misc:Depends}');
    if (rec.length) L.push(`Recommends: ${rec.join(',\n ')}`);
    L.push(`Description: ${SUMMARY(g, f)}`, ...descriptionLines(decl, g, f, 'deb').map((l) => ` ${l}`));
  }
  return L.join('\n').split('\n');
}

/** `text` with the instrument-packs region refilled by `lines`. Throws Unrunnable when the region is missing. */
export function fillRegion(file, text, lines) {
  const all = text.split('\n');
  const b = all.findIndex((l) => new RegExp(`^#.*\\bBEGIN GENERATED ${REGION}\\b`).test(l));
  const e = all.findIndex((l, i) => i > b && new RegExp(`^#.*\\bEND GENERATED ${REGION}\\b`).test(l));
  require_(b >= 0 && e > b, `${file}: no '# BEGIN GENERATED ${REGION}' .. '# END GENERATED ${REGION}' region`);
  return [...all.slice(0, b + 1), ...lines, ...all.slice(e)].join('\n');
}

/** The lines inside the region. */
export function regionOf(file, text) {
  const all = text.split('\n');
  const b = all.findIndex((l) => new RegExp(`^#.*\\bBEGIN GENERATED ${REGION}\\b`).test(l));
  const e = all.findIndex((l, i) => i > b && new RegExp(`^#.*\\bEND GENERATED ${REGION}\\b`).test(l));
  require_(b >= 0 && e > b, `${file}: no '# BEGIN GENERATED ${REGION}' .. '# END GENERATED ${REGION}' region`);
  return all.slice(b + 1, e);
}

/** What the spec's region recommends: pack -> arch -> packages (`*` for the -all packs, which take no %ifarch). */
export function specRecommends(lines) {
  const out = {};
  let pack;
  let arch = '*';
  for (const l of lines) {
    let m;
    if ((m = l.match(/^%package -n (\S+)/))) (pack = m[1]), (out[pack] = {}), (arch = '*');
    else if ((m = l.match(/^%ifarch (\S+)/))) arch = m[1];
    else if (/^%endif/.test(l)) arch = '*';
    else if ((m = l.match(/^Recommends:\s*(\S+)/)) && pack) (out[pack][arch] ??= []).push(m[1]);
    else if (/^%(description|files)/.test(l)) pack = undefined;
  }
  return out;
}

/** What the control region recommends: pack -> arch -> packages (an unrestricted member is in every listed arch). */
export function controlRecommends(lines, archs) {
  const out = {};
  const paras = lines.join('\n').split(/\n\s*\n/);
  for (const para of paras) {
    const name = para.match(/^Package:\s*(\S+)/m)?.[1];
    if (!name) continue;
    out[name] = {};
    const rec = para.match(/^Recommends:((?:.*)(?:\n .*)*)/m)?.[1];
    if (!rec) continue;
    for (const rel of rec.split(',').map((s) => s.replace(/\s+/g, ' ').trim()).filter(Boolean)) {
      const m = rel.match(/^(\S+)(?:\s*\([^)]*\))?(?:\s*\[([^\]]+)\])?$/);
      require_(m, `${CONTROL_FILE}: ${name} recommends '${rel}', which this check cannot read`);
      for (const a of m[2] ? m[2].trim().split(/\s+/) : archs) (out[name][a] ??= []).push(m[1]);
    }
  }
  return out;
}

/** The refusals of a -live pack in the files that recommends a package whose member is not live, by record. */
export function liveRefusals(decl, recordsOf, specLines, controlLines) {
  const bad = [];
  const cache = new Map();
  const recs = (c) => (cache.has(c) ? cache.get(c) : cache.set(c, recordsOf(c)).get(c));
  const sources = [
    ['rpm', SPEC_FILE, specRecommends(specLines)],
    ['deb', CONTROL_FILE, controlRecommends(controlLines, Object.keys(decl.hostClasses.deb))],
  ];
  for (const [p, file, recd] of sources)
    for (const g of decl.groups) {
      const name = packName(g, 'live');
      for (const [arch, pkgs] of Object.entries(recd[name] ?? {})) {
        const hostClass = decl.hostClasses[p][arch];
        if (!hostClass) {
          bad.push(`FAIL instrument-packs: ${file}: ${name} recommends for ${arch}, an architecture with no host class`);
          continue;
        }
        for (const pkg of pkgs) {
          const m = decl.members.find((x) => x[p] && packagesOf(x, p).includes(pkg) && x.group === g);
          if (!m) {
            bad.push(`FAIL instrument-packs: ${file}: ${name} recommends ${pkg}, no ${g} member of ${DECL_FILE}`);
            continue;
          }
          for (const k of m[p].plugins) {
            const why = pluginReasons(k, recs(hostClass), decl);
            if (why.length) bad.push(`FAIL instrument-packs: ${file}: ${name} recommends ${pkg} on ${arch}, and ${k} at ${hostClass} is ${why.join(', ')}`);
          }
        }
      }
    }
  return bad;
}

/** The refusals that need no record: each -studio pack is its whole group, each -live pack is inside its -studio one, the -all packs recommend the four of their flavour. */
export function structureRefusals(decl, specLines, controlLines) {
  const bad = [];
  const want = studioOnly(decl);
  const sources = [
    ['rpm', SPEC_FILE, specRecommends(specLines)],
    ['deb', CONTROL_FILE, controlRecommends(controlLines, Object.keys(decl.hostClasses.deb))],
  ];
  for (const [p, file, recd] of sources) {
    for (const [g, f] of PACKS(decl)) if (!recd[packName(g, f)]) bad.push(`FAIL instrument-packs: ${file}: no package ${packName(g, f)}`);
    for (const g of decl.groups)
      for (const arch of Object.keys(decl.hostClasses[p])) {
        const studio = recd[packName(g, 'studio')]?.[arch] ?? [];
        const w = want[p][arch][g].studio;
        if (studio.join(' ') !== w.join(' ')) bad.push(`FAIL instrument-packs: ${file}: ${packName(g, 'studio')} on ${arch} recommends [${studio.join(' ')}], its group is [${w.join(' ')}]`);
        for (const pkg of recd[packName(g, 'live')]?.[arch] ?? [])
          if (!w.includes(pkg)) bad.push(`FAIL instrument-packs: ${file}: ${packName(g, 'live')} on ${arch} recommends ${pkg}, which is not in its group`);
      }
    for (const f of FLAVOURS) {
      const w = decl.groups.map((g) => packName(g, f)).sort().join(' ');
      const byArch = Object.entries(recd[packName('all', f)] ?? {});
      if (byArch.length === 0) bad.push(`FAIL instrument-packs: ${file}: ${packName('all', f)} recommends nothing, not [${w}]`);
      for (const [arch, pkgs] of byArch) {
        const got = [...pkgs].sort().join(' ');
        if (got !== w) bad.push(`FAIL instrument-packs: ${file}: ${packName('all', f)} on ${arch} recommends [${got}], not [${w}]`);
      }
    }
  }
  return bad;
}

/** A host class's records by running the reader, or from a `--records <class>=<file>` file. */
function recordsSource(decl, files) {
  return (hostClass) => {
    if (files.has(hostClass)) return recordsByPlugin(readFileSync(files.get(hostClass), 'utf8'), hostClass, decl.offer);
    const cmd = process.env.PLUGIN_QUALIFICATION_DB_READER || 'plugin-qualification-db';
    const args = ['query', '--json', '--records', '--layer', 'base', '--offer', decl.offer, '--host-class', hostClass];
    if (process.env.PLUGIN_QUALIFICATION_DB_BASE) args.push('--base', process.env.PLUGIN_QUALIFICATION_DB_BASE);
    let stdout;
    try {
      stdout = execFileSync(cmd, args, { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'], maxBuffer: 1024 * 1024 * 1024 });
    } catch (e) {
      throw new Unrunnable(`the store reader '${cmd} ${args.join(' ')}' failed: ${(e.stderr || e.message || '').toString().trim().split('\n')[0]}`);
    }
    return recordsByPlugin(stdout, hostClass, decl.offer);
  };
}

/** Write, check or structure-check the tree at `root`; answers the refusal lines (write answers none). */
export function run(mode, root, recordsOf) {
  const decl = loadDecl(readFileSync(join(root, DECL_FILE), 'utf8'));
  const specText = readFileSync(join(root, SPEC_FILE), 'utf8');
  const controlText = readFileSync(join(root, CONTROL_FILE), 'utf8');
  if (mode === 'structure') return structureRefusals(decl, regionOf(SPEC_FILE, specText), regionOf(CONTROL_FILE, controlText));
  const derived = derive(decl, recordsOf);
  const spec = fillRegion(SPEC_FILE, specText, renderSpec(decl, derived));
  const control = fillRegion(CONTROL_FILE, controlText, renderControl(decl, derived));
  if (mode === 'write') {
    writeFileSync(join(root, SPEC_FILE), spec);
    writeFileSync(join(root, CONTROL_FILE), control);
    return [];
  }
  const bad = [];
  if (spec !== specText) bad.push(`FAIL instrument-packs: ${SPEC_FILE}: the ${REGION} region is not the derivation (node tools/instrument-packs.mjs --write)`);
  if (control !== controlText) bad.push(`FAIL instrument-packs: ${CONTROL_FILE}: the ${REGION} region is not the derivation (node tools/instrument-packs.mjs --write)`);
  bad.push(...structureRefusals(decl, regionOf(SPEC_FILE, specText), regionOf(CONTROL_FILE, controlText)));
  bad.push(...liveRefusals(decl, recordsOf, regionOf(SPEC_FILE, specText), regionOf(CONTROL_FILE, controlText)));
  return bad;
}

// ---- self-test ---------------------------------------------------------------------------------------------------

/** A fixture record: live unless `faults` names what to break. */
function fixtureRecord(decl, faults = []) {
  const f = new Set(faults);
  const held = 16;
  return {
    schema: 'plugin-qualify.qualification-record/1',
    verdicts: [{ host: decl.host, measured: true, rating: 'suitable', qualified: !f.has('unqualified'), hosting: f.has('isolated') ? 'isolated' : 'in-process' }],
    measurements: {
      grid: [
        {
          rate: decl.referenceRate,
          quantum: 256,
          outcome: 'probe.ok',
          noteSweep: { applicable: true, dialect: 'midi', allocations: f.has('rt-unsafe') ? 3 : 0, locks: 0, syscalls: 0 },
          cost: { median: 1, percentile: { p: 95, value: (f.has('over-ceiling') ? decl.LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX + 1 : decl.LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX) * held }, voices: { held, basis: 'probe' } },
        },
      ],
      behaviour: { threads: { before: 1, afterFirstInstantiate: f.has('threaded') ? 2 : 1, afterAllFreed: 1 } },
    },
  };
}

const FIXTURE_DECL = {
  LIVE_PACK_NS_PER_SAMPLE_PER_VOICE_MAX: 50,
  referenceRate: 96000,
  host: 'openmixer-console',
  offer: 'default',
  hostClasses: { rpm: { x86_64: 'x86-64', aarch64: 'rpi5' }, deb: { amd64: 'x86-64', arm64: 'rpi5' } },
  groups: ['synths', 'keys', 'drums', 'samplers'],
  members: [
    { name: 'Light', group: 'synths', rpm: { package: 'clap-light', plugins: ['clap:org.example.light'] }, deb: { package: 'light-lv2', plugins: ['lv2:http://example.org/light'] } },
    { name: 'Heavy', group: 'synths', rpm: { package: 'clap-heavy', plugins: ['clap:org.example.heavy'] } },
    { name: 'Organ', group: 'keys', rpm: { package: 'lv2-organ', plugins: ['lv2:http://example.org/organ'] }, deb: { package: 'organ', plugins: ['lv2:http://example.org/organ'] } },
    { name: 'Kit', group: 'drums', deb: { package: 'kit-lv2', plugins: ['lv2:http://example.org/kit'] } },
    { name: 'Fonts', group: 'samplers', rpm: { package: 'lv2-fonts', plugins: ['lv2:http://example.org/fonts'], content: ['fonts-gm'] }, deb: { package: 'fonts', plugins: ['lv2:http://example.org/fonts'], content: ['fonts-gm'] } },
  ],
};

const FIXTURE_SPEC = '# head\n%files lv2\n# BEGIN GENERATED instrument-packs: tools/instrument-packs.mjs\n# END GENERATED instrument-packs\n\n%changelog\n';
const FIXTURE_CONTROL = 'Source: x\n\nPackage: x\nArchitecture: any\nDescription: x\n x\n# BEGIN GENERATED instrument-packs: tools/instrument-packs.mjs\n# END GENERATED instrument-packs\n';

/** Writes the fixture tree into `dir`; answers the reader-line files per class. */
function fixtureTree(dir, recordFaults) {
  mkdirSync(join(dir, 'packaging'), { recursive: true });
  mkdirSync(join(dir, 'debian'), { recursive: true });
  writeFileSync(join(dir, DECL_FILE), JSON.stringify(FIXTURE_DECL));
  writeFileSync(join(dir, SPEC_FILE), FIXTURE_SPEC);
  writeFileSync(join(dir, CONTROL_FILE), FIXTURE_CONTROL);
  const files = new Map();
  for (const hostClass of ['x86-64', 'rpi5']) {
    const lines = [];
    const plugins = { 'clap:org.example.light': [], 'lv2:http://example.org/light': [], 'lv2:http://example.org/organ': ['threaded'], 'clap:org.example.heavy': ['over-ceiling'], 'lv2:http://example.org/kit': [], 'lv2:http://example.org/fonts': ['isolated'] };
    for (const [key, faults] of Object.entries(plugins)) {
      const [format, ...rest] = key.split(':');
      const extra = recordFaults[hostClass]?.[key];
      if (extra === 'absent') continue;
      lines.push(JSON.stringify({ layer: 'base', format, uri: rest.join(':'), offer: 'default', host_class: hostClass, set: 'fixture', record: fixtureRecord(FIXTURE_DECL, [...faults, ...(extra ? [extra] : [])]) }));
    }
    const f = join(dir, `${hostClass}.jsonl`);
    writeFileSync(f, lines.join('\n') + '\n');
    files.set(hostClass, f);
  }
  return files;
}

function selfTest() {
  let fails = 0;
  const expect = (what, ok) => {
    console.log(`${ok ? 'ok  ' : 'FAIL'} self-test: ${what}`);
    if (!ok) fails++;
  };
  const scratch = mkdtempSync(join(tmpdir(), 'instrument-packs-'));
  try {
    const at = (name, faults = {}) => {
      const dir = join(scratch, name);
      const files = fixtureTree(dir, faults);
      return { dir, files, recordsOf: recordsSource(FIXTURE_DECL, files) };
    };
    // the derivation: Light live, Heavy over the ceiling, Organ threaded, Kit live, Fonts isolated
    const good = at('good');
    run('write', good.dir, good.recordsOf);
    const spec = readFileSync(join(good.dir, SPEC_FILE), 'utf8');
    const control = readFileSync(join(good.dir, CONTROL_FILE), 'utf8');
    const live = specRecommends(regionOf(SPEC_FILE, spec));
    expect('the live synths pack recommends the light synth only', JSON.stringify(live['omx-instruments-synths-live']) === JSON.stringify({ x86_64: ['clap-light'], aarch64: ['clap-light'] }));
    expect('the studio synths pack recommends the whole group', JSON.stringify(live['omx-instruments-synths-studio'].x86_64) === JSON.stringify(['clap-light', 'clap-heavy']));
    expect('a threaded organ is studio only', JSON.stringify(live['omx-instruments-keys-live']) === '{}');
    expect('a content package follows its member', JSON.stringify(live['omx-instruments-samplers-studio'].x86_64) === JSON.stringify(['lv2-fonts', 'fonts-gm']));
    const deb = controlRecommends(regionOf(CONTROL_FILE, control), ['amd64', 'arm64']);
    expect('the Debian live drums pack recommends the kit on both architectures', JSON.stringify(deb['omx-instruments-drums-live']) === JSON.stringify({ amd64: ['kit-lv2'], arm64: ['kit-lv2'] }));
    expect('the -all packs recommend the four of their flavour', (deb['omx-instruments-all-live'].amd64 ?? []).length === 4 && (live['omx-instruments-all-studio']['*'] ?? []).length === 4);
    const goodBad = run("check", good.dir, good.recordsOf); goodBad.forEach((l) => console.log("  " + l));
    expect("the derivation passes its own check", goodBad.length === 0);
    expect('the derivation passes the structure check', run('structure', good.dir).length === 0);
    // a record that changes under a written list: the drifted region and the live check both refuse
    for (const [what, fault] of [
      ['isolated', 'isolated'],
      ['over the ceiling', 'over-ceiling'],
      ['not qualified', 'unqualified'],
      ['rt-unsafe under notes', 'rt-unsafe'],
      ['starting a thread of its own', 'threaded'],
      ['with no record', 'absent'],
    ]) {
      const t = at(`sab-${fault}`);
      run('write', t.dir, t.recordsOf);
      const broken = at(`sab-${fault}-rec`, { rpi5: { 'clap:org.example.light': fault } });
      const bad = run('check', t.dir, broken.recordsOf);
      expect(`a -live pack recommending a plugin ${what} refuses`, bad.some((l) => /omx-instruments-synths-live recommends clap-light on aarch64/.test(l)) && bad.some((l) => /not the derivation/.test(l)));
    }
    // a hand edit that puts a studio plugin in a -live pack refuses, by the live check alone
    const hand = at('hand');
    run('write', hand.dir, hand.recordsOf);
    const sp = readFileSync(join(hand.dir, SPEC_FILE), 'utf8').replace('%ifarch x86_64\nRecommends: clap-light\n', '%ifarch x86_64\nRecommends: clap-light\nRecommends: clap-heavy\n');
    writeFileSync(join(hand.dir, SPEC_FILE), sp);
    const handBad = run('check', hand.dir, hand.recordsOf);
    expect('a hand-added over-ceiling plugin in a -live pack refuses by its record', handBad.some((l) => /recommends clap-heavy on x86_64, and clap:org.example.heavy at x86-64 is over-ceiling/.test(l)));
    const ct = readFileSync(join(hand.dir, CONTROL_FILE), 'utf8').replace(/(Package: omx-instruments-keys-studio[\s\S]*?Recommends: )organ/, '$1kit-lv2');
    writeFileSync(join(hand.dir, CONTROL_FILE), ct);
    expect('a -studio pack that is not its whole group refuses without records', run('structure', hand.dir).some((l) => /omx-instruments-keys-studio on amd64/.test(l)));
    // a region missing is a check that cannot run
    const gone = at('gone');
    writeFileSync(join(gone.dir, SPEC_FILE), '%changelog\n');
    let unrunnable = false;
    try {
      run('check', gone.dir, gone.recordsOf);
    } catch (e) {
      unrunnable = e instanceof Unrunnable;
    }
    expect('a spec with no region cannot be checked', unrunnable);
  } finally {
    rmSync(scratch, { recursive: true, force: true });
  }
  return fails;
}

function main(argv) {
  const mode = { '--write': 'write', '--check': 'check', '--structure': 'structure', '--self-test': 'self-test' }[argv[0]];
  if (!mode) {
    console.error('usage: tools/instrument-packs.mjs --write|--check|--structure|--self-test [--records <class>=<jsonl> ...]');
    return 2;
  }
  if (mode === 'self-test') {
    const fails = selfTest();
    console.log(fails ? `FAIL instrument-packs self-test: ${fails} case(s)` : 'ok   instrument-packs self-test');
    return fails ? 1 : 0;
  }
  const files = new Map();
  for (let i = 1; i < argv.length; i++) {
    if (argv[i] === '--records' && argv[i + 1]?.includes('=')) {
      const [c, f] = argv[++i].split('=');
      files.set(c, f);
    } else {
      console.error(`instrument-packs: unknown argument ${argv[i]}`);
      return 2;
    }
  }
  const decl = loadDecl(readFileSync(join(ROOT, DECL_FILE), 'utf8'));
  const bad = run(mode, ROOT, recordsSource(decl, files));
  for (const l of bad) console.log(l);
  if (mode !== 'write') console.log(bad.length ? `FAIL instrument-packs: ${bad.length} refusal(s)` : `ok   instrument-packs ${mode}`);
  return bad.length ? 1 : 0;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  try {
    process.exitCode = main(process.argv.slice(2));
  } catch (e) {
    if (!(e instanceof Unrunnable) && !(e instanceof SyntaxError)) throw e;
    console.error(e.message);
    process.exitCode = 2;
  }
}
