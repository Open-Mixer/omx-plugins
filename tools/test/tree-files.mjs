// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * tree-files.mjs: the released files of a source tree. git's list when the tree is a checkout; else every file of it,
 * because a package build unpacks the sources with no .git.
 */
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { existsSync, mkdtempSync, readdirSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const LEFT_OUT = ['.git', 'node_modules', 'build'];

/**
 * The files under `dir`, relative, without .git, node_modules and build.
 * PRE: `dir` is a directory.
 * POST: no path names a directory of LEFT_OUT.
 */
export function walk(dir, rel = '') {
  assert.ok(existsSync(join(dir, rel)), `walk: PRE: ${join(dir, rel)} is a directory`);
  const out = [];
  for (const e of readdirSync(join(dir, rel), { withFileTypes: true })) {
    if (LEFT_OUT.includes(e.name)) continue;
    const r = rel ? `${rel}/${e.name}` : e.name;
    if (e.isDirectory()) out.push(...walk(dir, r)); else out.push(r);
  }
  assert.ok(out.every((f) => !f.split('/').some((p) => LEFT_OUT.includes(p))), 'walk: POST: no path names a directory left out');
  return out;
}

/**
 * The tree's files: git's list when `root` is a checkout, else every file of it.
 * PRE: `root` is a directory.
 * POST: each path is relative to `root`.
 */
export function tracked(root) {
  assert.ok(existsSync(root), `tracked: PRE: ${root} is a directory`);
  const files = existsSync(join(root, '.git'))
    ? execFileSync('git', ['-C', root, 'ls-files', '-z'], { encoding: 'utf8', maxBuffer: 1 << 26 }).split('\0').filter(Boolean)
    : walk(root);
  assert.ok(files.every((f) => !f.startsWith('/')), 'tracked: POST: each path is relative');
  return files;
}

/**
 * `fn(env)` with an environment in which git reads `root` as a checkout: the caller's own when it is one, else one naming
 * an index beside the tree that holds every file .gitignore does not name. For a tool that lists a tree with git itself.
 * PRE: `root` is a directory.
 * POST: the index made here is gone.
 */
export function withGit(root, fn) {
  assert.ok(existsSync(root), `withGit: PRE: ${root} is a directory`);
  if (existsSync(join(root, '.git'))) return fn(process.env);
  const index = mkdtempSync(join(tmpdir(), 'tree-index-'));
  const env = { ...process.env, GIT_DIR: join(index, '.git'), GIT_WORK_TREE: root };
  try {
    execFileSync('git', ['init', '-q', index]);
    execFileSync('git', ['add', '-A'], { cwd: root, env, stdio: ['ignore', 'ignore', 'inherit'] });
    return fn(env);
  } finally {
    rmSync(index, { recursive: true, force: true });
    assert.ok(!existsSync(index), 'withGit: POST: the index is gone');
  }
}
