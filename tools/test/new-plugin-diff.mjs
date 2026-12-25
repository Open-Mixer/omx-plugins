#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * new-plugin-diff.mjs — a range that adds a plugin adds its folder and nothing else by hand (`make new-plugin-diff`,
 * omx-plugins#308). A new plugin is plugins/<stem>/: its hand-written files (<stem>.decl.json, <stem>.descriptor.json,
 * <stem>.presets.json) and any other file of its own there (its own test, its kernel's core); `node tools/gen.mjs`
 * writes every other file from the folders, the shared lists and the factory presets included, and
 * `make catalogs-draft` the catalogs' machine drafts. So, for a range <base>..<head> whose head has a plugin folder the
 * base has not:
 *
 *   1. every changed file outside the new folders, but the catalogs, is restored to the base (deleted when the range
 *      added it), and `node tools/gen.mjs` runs on that copy of the head tree, which writes over each file of the new
 *      folders it generates and leaves the plugin's own; each changed file must come back as the head has it (gen's own reading: a link's provenance release
 *      aside, tools/descriptor.mjs sameContent). One that does not is a HAND EDIT, named;
 *   2. every catalog entry the range adds or changes is a person's (any `by` but machine: a translation is content) or a
 *      machine draft of the key's English source sentence as the head's labels domain has it (its `source` that
 *      sentence's hash, as omx-contract translate writes it). Anything else is a HAND EDIT, named.
 *
 * A range that adds no plugin folder is not this gate's: it says so and passes.
 *
 *   node tools/test/new-plugin-diff.mjs [--base <ref>] [--head <ref>]
 *       base: $NEW_PLUGIN_BASE, else the merge-base of head and origin/devel (origin/main when there is no devel)
 *   node tools/test/new-plugin-diff.mjs --self-test
 *       on a copy of the tree: omx-trim's three hand files copied under a new stem and generated is green; the same
 *       with a hand edit of a shared file, a generated file of the folder edited, and a catalog entry made by machine
 *       from another sentence, each red and named
 *
 * Exit 0 green, 1 a hand edit, 2 the range or the generator cannot be read.
 */
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { cpSync, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { sameContent } from '../descriptor.mjs';
import { isMain } from '../omx-contract.mjs';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..');
const LABELS = 'contract.d/omx-plugin-labels/omx-plugin-labels.json';
/** The hand-written files of a plugin folder, by its stem: what the wizard leaves a person (docs/new-plugin-from-contract.md). */
export const handFiles = (stem) => [`${stem}.decl.json`, `${stem}.descriptor.json`, `${stem}.presets.json`].map((f) => `plugins/${stem}/${f}`);

const git = (root, ...args) => execFileSync('git', ['-C', root, ...args], { encoding: 'utf8', maxBuffer: 1 << 28 });
const show = (root, ref, path) => {
  const r = spawnSync('git', ['-C', root, 'show', `${ref}:${path}`], { maxBuffer: 1 << 28 });
  return r.status === 0 ? r.stdout : null;
};
const sha = (s) => createHash('sha256').update(s, 'utf8').digest('hex');

/** The plugin folders `ref` has: each plugins/<stem>/ holding its <stem>.decl.json or <stem>.descriptor.json. */
function folders(root, ref) {
  const out = new Set();
  for (const f of git(root, 'ls-tree', '-r', '--name-only', ref, 'plugins').split('\n')) {
    const m = f.match(/^plugins\/([^/]+)\/\1\.(?:decl|descriptor)\.json$/);
    if (m) out.add(m[1]);
  }
  return out;
}

/** The base of the range: the merge-base of `head` with origin/devel, else origin/main. */
function defaultBase(root, head) {
  for (const b of ['origin/devel', 'origin/main']) {
    const r = spawnSync('git', ['-C', root, 'merge-base', head, b], { encoding: 'utf8' });
    if (r.status === 0) return r.stdout.trim();
  }
  return undefined;
}

/** The English source sentences of the head's labels domain, by catalog key (<ITEM>.<word>). */
function sourcesOf(text) {
  const out = new Map();
  const doc = JSON.parse(text);
  for (const [item, s] of Object.entries(doc.components?.schemas ?? {})) for (const w of s.oneOf ?? []) if (typeof w['x-text'] === 'string') out.set(`${item}.${w.const}`, w["x-text"]);
  return out;
}

/** The hand edits of the catalogs: each entry the range adds or changes that is neither a person's nor a machine draft
 * of its key's current English sentence. */
function catalogEdits(root, base, head, files) {
  const labels = show(root, head, LABELS);
  const sources = labels ? sourcesOf(labels.toString('utf8')) : new Map();
  const bad = [];
  for (const f of files.filter((x) => /^catalogs\/[^/]+\.json$/.test(x))) {
    const now = JSON.parse(show(root, head, f)?.toString('utf8') ?? '{"messages":{}}').messages;
    const was = JSON.parse(show(root, base, f)?.toString('utf8') ?? '{"messages":{}}').messages;
    for (const [key, e] of Object.entries(now)) {
      if (JSON.stringify(was[key]) === JSON.stringify(e)) continue;
      if (e.by !== 'machine') continue; // a person's translation: content
      const en = sources.get(key);
      if (en === undefined) bad.push(`${f}: ${key}: a machine entry of no key of ${LABELS}`);
      else if (e.source !== sha(en)) bad.push(`${f}: ${key}: a machine entry not drafted from the key's English sentence (make catalogs-draft writes its source)`);
    }
  }
  return bad;
}

/** The verdict of the range `base`..`head` of the repository `root`: `{ added, edits, checked }`, or throws. */
export async function judge(root, base, head) {
  const added = [...folders(root, head)].filter((s) => !folders(root, base).has(s)).sort();
  if (!added.length) return { added, edits: [], checked: 0 };
  const changed = git(root, 'diff', '--name-only', '--no-renames', base, head).split('\n').filter(Boolean);
  const inNew = (f) => added.some((s) => f.startsWith(`plugins/${s}/`));
  const hand = new Set(added.flatMap(handFiles));
  const catalogs = changed.filter((f) => /^catalogs\/[^/]+\.json$/.test(f));
  // the copy of the head tree gen runs on
  const work = mkdtempSync(join(tmpdir(), 'new-plugin-diff-'));
  try {
    // a worktree of the head: gen reads the tree's commit (the contract union's stamp) and its release tags
    git(root, 'worktree', 'add', '-q', '--detach', work, head);
    // what gen writes at all, by the head's own generator: its shared files, the labels domain, the contract versions,
    // the factory presets and the plugin folders' files; any other file the range changes is a hand edit as it stands
    const { SHARED } = await import(pathToFileURL(join(work, 'tools', 'gen.mjs')).href);
    const writable = (f) => f in SHARED || f === LABELS || f === 'tools/param-contract-versions.json' || f.startsWith('presets/') || /^plugins\/[^/]+\//.test(f);
    const generated = [];
    const edits = [];
    for (const f of changed) {
      if (catalogs.includes(f) || hand.has(f)) continue;
      if (!writable(f)) { edits.push(`${f}: written by hand: gen writes no such file`); continue; }
      if (inNew(f)) {
        // a file of the new folder stays as the head has it: gen writes over each file it generates (a hand edit of one
        // comes back changed), and leaves the plugin's own (its test, its core), which gen may read, as they are
        generated.push(f);
        continue;
      }
      const was = show(root, base, f);
      if (was === null) rmSync(join(work, f), { force: true });
      else { mkdirSync(dirname(join(work, f)), { recursive: true }); writeFileSync(join(work, f), was); }
      generated.push(f);
    }
    const gen = spawnSync('node', ['tools/gen.mjs'], { cwd: work, encoding: 'utf8', maxBuffer: 1 << 28 });
    const why = `${gen.stderr}${gen.stdout}`.trim().split('\n').filter((l) => /Error/.test(l) && !/^\s+at /.test(l)).slice(-1)[0];
    // a tree whose generator cannot write it from the folders keeps a hand row somewhere: named, with each changed file
    // gen would have to write, unproven
    if (gen.status !== 0) {
      edits.push(`node tools/gen.mjs cannot write the range's tree from its folders (${why ?? `exit ${gen.status}`})`);
      edits.push(...generated.filter((f) => !inNew(f)).map((f) => `${f}: not proven gen's: gen did not run`));
      edits.push(...catalogEdits(root, base, head, catalogs));
      return { added, edits, checked: generated.length + catalogs.length };
    }
    for (const f of generated) {
      const want = show(root, head, f);
      const got = existsSync(join(work, f)) ? readFileSync(join(work, f)) : null;
      if (want === null && got === null) continue;
      if (want !== null && got !== null && sameContent(want.toString('utf8'), got.toString('utf8'))) continue;
      edits.push(`${f}: ${want === null ? 'deleted by hand: gen writes it' : got === null ? 'written by hand: gen writes no such file' : 'not what gen writes from the folders'}`);
    }
    edits.push(...catalogEdits(root, base, head, catalogs));
    return { added, edits, checked: generated.length + catalogs.length };
  } finally {
    spawnSync('git', ['-C', root, 'worktree', 'remove', '--force', work]);
    rmSync(work, { recursive: true, force: true });
  }
}

function report(base, head, v) {
  if (!v.added.length) {
    console.log(`new-plugin-diff: ${base.slice(0, 12)}..${head} adds no plugin folder: nothing to hold`);
    return 0;
  }
  for (const e of v.edits) console.error(`new-plugin-diff: HAND EDIT ${e}`);
  if (v.edits.length) {
    console.error(`new-plugin-diff: ${base.slice(0, 12)}..${head} adds ${v.added.join(', ')} with ${v.edits.length} hand edit(s) outside the folder's own files (docs/new-plugin-from-contract.md)`);
    return 1;
  }
  console.log(`new-plugin-diff: ${base.slice(0, 12)}..${head} adds ${v.added.join(', ')}: ${v.checked} changed files outside their hand files, each what node tools/gen.mjs writes or a catalog entry a person or the draft tool made`);
  return 0;
}

/** The self-test: a throwaway repository made of the tree, a plugin added in a commit, broken arm by arm. */
async function selfTest() {
  let fails = 0;
  const expect = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'} new-plugin-diff ${what}`); if (!ok) fails++; };
  const work = mkdtempSync(join(tmpdir(), 'new-plugin-diff-self-'));
  try {
    execFileSync('sh', ['-c', 'git -C "$0" ls-files -z | (cd "$0" && xargs -0 cp --parents -t "$1")', ROOT, work]);
    const g = (...a) => execFileSync('git', ['-C', work, '-c', 'user.email=t@t', '-c', 'user.name=t', '-c', 'commit.gpgsign=false', ...a], { encoding: 'utf8' });
    g('init', '-q'); g('add', '-A'); g('commit', '-qm', 'base', '--no-verify');
    const base = g('rev-parse', 'HEAD').trim();
    // the new plugin: omx-trim's three hand files under a new identity, then gen, as a person adds one
    const stem = 'omx-diffproof';
    mkdirSync(join(work, 'plugins', stem));
    for (const kind of ['decl', 'descriptor', 'presets']) {
      const text = readFileSync(join(work, 'plugins/omx-trim', `omx-trim.${kind}.json`), 'utf8')
        .replaceAll('omx-trim', stem).replaceAll('org.openmixer.trim', 'org.openmixer.diffproof').replaceAll('urn:openmixer:trim', 'urn:openmixer:diffproof').replace('"omx trim"', '"omx diffproof"').replace('"input trim"', '"diff proof"');
      writeFileSync(join(work, 'plugins', stem, `${stem}.${kind}.json`), text);
    }
    const gen = spawnSync('node', ['tools/gen.mjs'], { cwd: work, encoding: 'utf8' });
    expect(gen.status === 0, `the folder alone generates (${gen.status === 0 ? 'gen exit 0' : gen.stderr.trim().split('\n').at(-1)})`);
    // a person's translation of one key and a machine draft of another, as the draft tool writes it
    const labels = sourcesOf(readFileSync(join(work, LABELS), 'utf8'));
    const keys = [...labels.keys()].filter((k) => k.startsWith('OMX_PLUGIN_LABELS_DIFFPROOF.'));
    const cat = (lang, edit) => {
      const f = join(work, 'catalogs', `${lang}.json`), c = JSON.parse(readFileSync(f, 'utf8'));
      edit(c.messages);
      writeFileSync(f, `${JSON.stringify(c, null, 2)}\n`);
    };
    cat('es', (m) => {
      m[keys[0]] = { text: 'Persona', by: 'human' };
      m[keys[1]] = { text: 'Borrador', by: 'machine', model: 'stand-in', source: sha(labels.get(keys[1])) };
    });
    g('add', '-A'); g('commit', '-qm', 'add', '--no-verify');
    const green = await judge(work, base, 'HEAD');
    expect(green.added.join() === stem && green.edits.length === 0, `a folder, gen and the catalog drafts is green (${green.edits[0] ?? `${green.checked} files checked`})`);
    const arm = async (what, change, want) => {
      change();
      g('add', '-A'); g('commit', '-qm', what, '--no-verify');
      const v = await judge(work, base, 'HEAD');
      expect(v.edits.some((e) => want.test(e)), `sabotage ${what}: red (${v.edits[0] ?? 'STAYED GREEN'})`);
      g('reset', '-q', '--hard', 'HEAD~1');
    };
    await arm('a hand edit of a shared file', () => writeFileSync(join(work, 'docs/catalogue.md'), `${readFileSync(join(work, 'docs/catalogue.md'), 'utf8')}\nhand\n`), /^docs\/catalogue\.md: not what gen writes/);
    await arm('a hand edit of a tool', () => writeFileSync(join(work, 'tools/test/plugin-category-check.mjs'), `${readFileSync(join(work, 'tools/test/plugin-category-check.mjs'), 'utf8')}// hand\n`), /^tools\/test\/plugin-category-check\.mjs: written by hand: gen writes no such file/);
    await arm('a generated file of the folder edited', () => {
      const f = join(work, 'plugins', stem, 'generated', 'trim_params.h');
      writeFileSync(f, `${readFileSync(f, 'utf8')}/* hand */\n`);
    }, new RegExp(`^plugins/${stem}/generated/trim_params\\.h: not what gen writes`));
    await arm('a machine entry of another sentence', () => cat('de', (m) => { m[keys[0]] = { text: 'X', by: 'machine', model: 'stand-in', source: sha('another sentence') }; }), /^catalogs\/de\.json: OMX_PLUGIN_LABELS_DIFFPROOF\.\S+: a machine entry not drafted/);
    const none = await judge(work, base, base);
    expect(none.added.length === 0, 'a range that adds no plugin is not held');
  } finally {
    rmSync(work, { recursive: true, force: true });
  }
  if (fails) process.exit(1);
  console.log('new-plugin-diff self-test: green over a folder alone, every hand edit red');
}

if (isMain(import.meta.url)) {
  const argv = process.argv.slice(2);
  if (argv.includes('--self-test')) await selfTest();
  else {
    const opt = (n) => (argv.includes(n) ? argv[argv.indexOf(n) + 1] : undefined);
    const head = opt('--head') ?? 'HEAD';
    const base = opt('--base') ?? process.env.NEW_PLUGIN_BASE ?? defaultBase(ROOT, head);
    if (!base) { console.error('new-plugin-diff: no base: name one (--base, NEW_PLUGIN_BASE) or fetch origin/devel'); process.exit(2); }
    try {
      process.exit(report(base, head, await judge(ROOT, base, head)));
    } catch (e) {
      console.error(`new-plugin-diff: ${e.message}`);
      process.exit(2);
    }
  }
}
