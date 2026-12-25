// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
//
// tools/plugin-versions.mjs — a plugin's own version rises when its content changes, and only then (BUILDING.md,
// "A plugin's own version"). The content of a plugin is the SHA-256 of what its shipped files are made from: every
// file its faces compile, as the compiler lists them (each face's compile command as `make -n` prints it, run again
// with -M), the tree's files and the installed headers of omx-dsp, omx-contract and omx-clap, and every file of its
// LV2 bundle's text; each as `<name> <sha256>`, sorted by name, its own version masked. tools/plugin-versions.json
// is the record of the last release: each plugin's version and content then.
//
//   node tools/plugin-versions.mjs [--root <tree>]            the check: exit 1 names each plugin that is red
//                                                              (content-without-version, version-without-content,
//                                                              version-went-down), exit 2 when the content cannot be
//                                                              measured (no compiler, a package not installed)
//   node tools/plugin-versions.mjs --record [--root <tree>]   write the record at the tree's VERSION; refuses a red tree
//   node tools/plugin-versions.mjs --content <stem>           one plugin's content and the inputs it is made of
//   node tools/plugin-versions.mjs --self-test                the check over a sabotaged copy of the tree
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { cpSync, existsSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, relative, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { isMain } from './omx-contract.mjs';
import { declaredVersions, releaseVersion } from './release-version.mjs';

const HERE = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const RECORD = join('tools', 'plugin-versions.json');
// the packages whose installed headers are a plugin's content, by pkg-config name, and the directory of the include
// directory their headers are in: its DSP, its contract and the CLAP ABI's openmixer extensions (BUILDING.md)
const PACKAGES = { 'omx-dsp': 'omx-dsp', 'omx-contract': 'omx-contract', 'omx-clap': 'omx-clap' };

class Unmeasurable extends Error {}

const sha = (bytes) => createHash('sha256').update(bytes).digest('hex');

/** The include directories of the content packages: [{ dir, under }], a header being content when it lies in
 * <dir>/<under>/, and named by its path below <dir> (omx-dsp/fx/comp_instance.h). */
function packageDirs() {
  const dirs = [];
  for (const [p, under] of Object.entries(PACKAGES)) {
    const r = spawnSync('pkg-config', ['--variable=includedir', p], { encoding: 'utf8' });
    if (r.status !== 0 || !r.stdout.trim()) throw new Unmeasurable(`pkg-config ${p}: ${(r.stderr || r.error?.message || 'not installed').trim()}`);
    dirs.push({ dir: resolve(r.stdout.trim()), under });
  }
  return dirs;
}

/** The files the faces of the plugin in `dir` compile, absolute, from the compiler: each face's compile line of
 * `make -n -B all` (the lines that build a shared object), run again with -M in place of its output. */
function compileInputs(dir) {
  const r = spawnSync('make', ['-n', '-B', '-s', '-C', dir, 'all'], { encoding: 'utf8', env: { ...process.env, MAKEFLAGS: '' } });
  if (r.status !== 0) throw new Unmeasurable(`make -n -C ${dir} all: ${r.stderr.trim().split('\n').slice(-3).join(' ')}`);
  const lines = r.stdout.split('\n').filter((l) => / -shared( |$)/.test(l) && / -o \S+/.test(l));
  if (!lines.length) throw new Unmeasurable(`${dir}: make -n all printed no face compile line (-shared -o)`);
  const out = new Set();
  for (const line of lines) {
    // -M on stdout: one rule for every source of the line (an -MF file would keep the last source's alone)
    const c = spawnSync('sh', ['-c', line.replace(/ -o \S+/, ' -M')], { cwd: dir, encoding: 'utf8', maxBuffer: 1 << 26 });
    const rules = (c.stdout ?? '').replace(/\\\n/g, ' ').split('\n').filter((l) => l.includes(':'));
    if (c.status !== 0 || !rules.length) throw new Unmeasurable(`${dir}: the compiler listed no inputs for: ${line.slice(0, 160)}\n${(c.stderr ?? '').trim().split('\n').slice(-3).join('\n')}`);
    for (const l of rules) for (const f of l.slice(l.indexOf(':') + 1).trim().split(/\s+/).filter(Boolean)) out.add(resolve(dir, f));
  }
  return [...out];
}

/** A file's text without the version numbers: the plugin's own (the generated header's <NAME>_VERSION, the LV2 plugin
 * file's two version lines) and omx-dsp's in its all.h, which rise with every release of the library and change no plugin.
 * PRE: `bytes` is the whole file, a Buffer.
 * POST: the file's bytes with those numbers left out and every other byte kept, so a header whose code changed differs. */
function masked(bytes) {
  if (!Buffer.isBuffer(bytes)) throw new TypeError('masked: PRE: the file is a Buffer');
  const out = Buffer.from(bytes.toString('latin1')
    .replace(/^(#define OMX_\w+_VERSION ")[^"]*(")/gm, '$1$2')
    .replace(/^(#define OMXDSP_VERSION_(?:MAJOR|MINOR|PATCH) )\d+/gm, '$1')
    .replace(/(lv2:(?:minor|micro)Version )\d+/g, '$1'), 'latin1');
  if (out.length > bytes.length) throw new Error('masked: POST: only the version numbers are left out');
  return out;
}

const walk = (d) => readdirSync(d, { withFileTypes: true }).flatMap((e) => (e.isDirectory() ? walk(join(d, e.name)) : [join(d, e.name)]));

/** The content of plugin `stem` under `root`: { content, inputs: [{ name, sha256 }] }. */
export function contentOf(root, stem, dirs = packageDirs()) {
  const dir = join(root, 'plugins', stem);
  const inputs = new Map();
  const add = (name, file) => inputs.set(name, sha(masked(readFileSync(file))));
  for (const f of compileInputs(dir)) {
    const inTree = relative(root, f);
    if (!inTree.startsWith('..')) { add(inTree, f); continue; }
    // a system header (libc, CLAP's, LV2's) is no content: only the three packages' headers are
    const pkg = dirs.find(({ dir: d, under }) => f.startsWith(`${d}/${under}/`));
    if (pkg) add(relative(pkg.dir, f), f);
  }
  const ttl = join(dir, 'generated', `${stem}.lv2`);
  if (existsSync(ttl)) for (const f of walk(ttl)) add(relative(root, f), f);
  const list = [...inputs].sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0)).map(([name, sum]) => ({ name, sha256: sum }));
  return { content: sha(list.map((i) => `${i.name} ${i.sha256}\n`).join('')), inputs: list };
}

/** -1, 0, 1: MAJOR.MINOR.PATCH compared as numbers. */
const cmp = (a, b) => { const x = a.split('.').map(Number), y = b.split('.').map(Number); for (let i = 0; i < 3; i++) if (x[i] !== y[i]) return x[i] < y[i] ? -1 : 1; return 0; };

/** Every plugin under `root` against the record: { rows: [{ stem, version, content, recorded, verdict }], red }. */
export function check(root) {
  const record = existsSync(join(root, RECORD)) ? JSON.parse(readFileSync(join(root, RECORD), 'utf8')) : { plugins: {} };
  const dirs = packageDirs();
  const rows = [];
  for (const [stem, { version, file }] of [...declaredVersions(root)].sort(([a], [b]) => (a < b ? -1 : 1))) {
    if (!existsSync(join(root, 'plugins', stem, 'Makefile'))) continue;
    const { content } = contentOf(root, stem, dirs);
    const was = record.plugins[stem];
    let verdict = 'unchanged';
    if (!was) verdict = 'new';
    else if (cmp(version, was.version) < 0) verdict = 'version-went-down';
    else if (content !== was.content && cmp(version, was.version) === 0) verdict = 'content-without-version';
    else if (content === was.content && cmp(version, was.version) > 0) verdict = 'version-without-content';
    else if (content !== was.content) verdict = 'raised';
    rows.push({ stem, version, file, content, recorded: was, verdict });
  }
  const red = rows.filter((r) => ['version-went-down', 'content-without-version', 'version-without-content'].includes(r.verdict));
  return { rows, red, record };
}

function report(rows, red) {
  for (const r of red) {
    const why = { 'content-without-version': `its content changed (${r.recorded.content.slice(0, 12)} -> ${r.content.slice(0, 12)}) and its version is still ${r.version}: raise it in ${r.file}`,
      'version-without-content': `its version rose ${r.recorded.version} -> ${r.version} and its content is the released one: put it back in ${r.file}`,
      'version-went-down': `its version went down ${r.recorded.version} -> ${r.version} (${r.file})` }[r.verdict];
    console.error(`FAIL plugin-versions ${r.verdict} ${r.stem}: ${why}`);
  }
  const by = rows.reduce((m, r) => ({ ...m, [r.verdict]: (m[r.verdict] ?? 0) + 1 }), {});
  console.log(`${red.length ? 'FAIL' : 'ok  '} plugin-versions: ${rows.length} plugins, ${Object.entries(by).map(([k, v]) => `${v} ${k}`).join(', ')}`);
}

function record(root) {
  const { rows, red } = check(root);
  if (red.length) { report(rows, red); throw new Error(`${RECORD}: not written, the tree is red`); }
  const out = { $comment: 'Each plugin\'s version and content at the last release (BUILDING.md, "A plugin\'s own version"): written by `make plugin-versions-record` at a release\'s own commit, read by `make plugin-versions`. The content is tools/plugin-versions.mjs contentOf.', release: releaseVersion(root), plugins: Object.fromEntries(rows.map((r) => [r.stem, { version: r.version, content: r.content }])) };
  writeFileSync(join(root, RECORD), `${JSON.stringify(out, null, 2)}\n`);
  return rows.length;
}

function selfTest() {
  const tmp = mkdtempSync(join(tmpdir(), 'plugin-versions-self-'));
  const root = join(tmp, 'omx-plugins');
  let fail = 0;
  const expect = (name, want) => {
    const { red } = check(root);
    const got = red.map((r) => `${r.verdict} ${r.stem}`).sort().join(', ');
    if (got === want) console.log(`PASS plugin-versions self-test: ${name}${want ? ` is red (${want})` : ' is green'}`);
    else { console.error(`FAIL plugin-versions self-test: ${name}: want [${want}], got [${got}]`); fail = 1; }
  };
  const edit = (f, from, to) => { const p = join(root, f), t = readFileSync(p, 'utf8'); if (!t.includes(from)) throw new Error(`self-test: ${f} has no ${from}`); writeFileSync(p, t.replace(from, to)); return () => writeFileSync(p, t); };
  try {
    cpSync(HERE, root, { recursive: true, filter: (s) => !/\/(\.git|build|node_modules)(\/|$)/.test(relative(HERE, s) ? `/${relative(HERE, s)}` : '') });
    record(root);
    expect('the tree as recorded', '');
    const desc = 'plugins/omx-comp/omx-comp.descriptor.json', v = JSON.parse(readFileSync(join(root, desc), 'utf8')).plugin.version;
    const [ma, mi, pa] = v.split('.').map(Number);
    const up = `${ma}.${mi}.${pa + 1}`, down = pa > 0 ? `${ma}.${mi}.${pa - 1}` : `${ma}.${mi - 1}.0`;
    let undoSrc = edit('plugins/omx-comp/omx_comp_clap.c', '\n', '\n/* a change of omx-comp alone */\n');
    expect('a source of omx-comp changed, its version kept', 'content-without-version omx-comp');
    const undoUp = edit(desc, `"version": "${v}"`, `"version": "${up}"`);
    expect('the same change with its version raised', '');
    undoSrc();
    expect('its version raised and its content the released one', 'version-without-content omx-comp');
    undoUp();
    const undoDown = edit(desc, `"version": "${v}"`, `"version": "${down}"`);
    expect('its version lowered', 'version-went-down omx-comp');
    undoDown();
    const undoMasked = edit('plugins/omx-comp/generated/comp_params.h', `_VERSION "${v}"`, `_VERSION "${up}"`);
    expect('only the version stamped in its generated header', '');
    undoMasked();
    undoSrc = edit('include/omx-plugins/lv2_face.h', '\n', '\n/* a change of the shared LV2 face */\n');
    const { red } = check(root);
    const lv2 = red.filter((r) => r.verdict === 'content-without-version').length;
    if (lv2 > 1 && red.every((r) => r.stem !== 'omx-test-sine-voice')) console.log(`PASS plugin-versions self-test: the shared LV2 face changed is red for the ${lv2} plugins that compile it, and for no CLAP-only test instrument`);
    else { console.error(`FAIL plugin-versions self-test: the shared LV2 face changed made ${lv2} plugins red`); fail = 1; }
    undoSrc();
  } finally { rmSync(tmp, { recursive: true, force: true }); }
  return fail;
}

const main = () => {
  const args = process.argv.slice(2);
  const at = args.indexOf('--root'), root = at >= 0 ? resolve(args[at + 1]) : HERE;
  try {
    if (args.includes('--self-test')) return selfTest();
    if (args.includes('--record')) { console.log(`ok   ${RECORD}: ${record(root)} plugins recorded at ${releaseVersion(root)}`); return 0; }
    const c = args.indexOf('--content');
    if (c >= 0) { const r = contentOf(root, args[c + 1]); for (const i of r.inputs) console.log(`${i.sha256}  ${i.name}`); console.log(`content ${r.content}`); return 0; }
    const { rows, red } = check(root);
    report(rows, red);
    return red.length ? 1 : 0;
  } catch (e) {
    if (e instanceof Unmeasurable) { console.error(`plugin-versions: cannot measure: ${e.message}`); return 2; }
    throw e;
  }
};

if (isMain(import.meta.url)) process.exit(main());
