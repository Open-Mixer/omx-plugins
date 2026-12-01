#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * chain-positions-test.mjs — a chain's order is one position parameter per element, and omx-strip's packed
 * `order` is declared but unused (docs/chain-order-positions.md; owner ruling 2026-11-29). Read by value:
 *
 *   1. omx-strip's last parameters are one `<id>Position` per element, in declared order: integer, 0..4, the
 *      element's rank its default, automatable, meaning `position`;
 *   2. `order` keeps id 50 and its shape as shipped, and is unused: flagged OMX_PLUGIN_PARAM_UNUSED in the generated
 *      table, hidden and not automatable in the descriptor, `pprops:notOnGUI` and `pprops:notAutomatic` on its LV2
 *      port, in no panel section and no panel description control;
 *   3. the Order section holds the positions; the generated core holds no table of orders;
 *   4. the core runs the vectors of the spec's section 2 (tools/test/chain-run-order-test.c, compiled here);
 *   5. the plugin's page lists the positions in the Order section and `order` as unused.
 *
 * `make chain-positions`, part of `make test`. It loads the declaration and builds against the core, so it needs
 * omx-contract (with the meaning `position`), omx-dsp and omx-panel.
 */
import { spawnSync } from 'node:child_process';
import { mkdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { panelDescription } from '../descriptor.mjs';
import { loadDecl } from '../gen.mjs';

const ROOT = join(fileURLToPath(new URL('.', import.meta.url)), '..', '..');
const STRIP = join(ROOT, 'plugins', 'omx-strip');
const ELEMENTS = ['trim', 'filter', 'gate', 'eq', 'comp'];

let bad = 0, n = 0;
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
function check(what, got, want) {
  n++;
  const ok = same(got, want);
  if (!ok) bad++;
  console.log(`${ok ? 'PASS' : 'FAIL'} chain-positions ${what}${ok ? '' : `: got ${JSON.stringify(got)}, want ${JSON.stringify(want)}`}`);
}

const d = loadDecl(STRIP);
const symbols = d.params.map((p) => p.symbol);

// 1. the positions
const want = ELEMENTS.map((id) => `${id}Position`);
check('the last parameters are one position per element, in declared order', symbols.slice(-ELEMENTS.length), want);
want.forEach((sym, rank) => {
  const p = d.params.find((q) => q.symbol === sym);
  check(`${sym}: integer 0..4, default ${rank}, meaning position`, p && { kind: p.kind, min: p.min, max: p.max, def: p.def, meaning: p.meaning },
    { kind: 'integer', min: 0, max: ELEMENTS.length - 1, def: rank, meaning: 'position' });
});

// 2. order: declared but unused
check('order keeps id 50', symbols.indexOf('order'), 50);
const order = d.params[50];
check('order keeps its shape as shipped and is unused', order && { min: order.min, max: order.max, def: order.def, unused: order.unused },
  { min: 0, max: 119, def: 0, unused: true });
const control = (sym) => (d.descriptor.controls ?? d.descriptor.parameters ?? []).find((c) => c.symbol === sym);
check('the descriptor says order is hidden and not automatable', control('order') && { hidden: control('order').hidden, automatable: control('order').automatable },
  { hidden: true, automatable: false });
check('the descriptor says every position is automatable and shown', want.map((s) => control(s) && Boolean(control(s).automatable) && !control(s).hidden), want.map(() => true));
const header = readFileSync(join(STRIP, 'generated', 'omx_strip_params.h'), 'utf8');
check('the generated table flags order unused', /\{ "order", "Order", "", 0\.0f, 119\.0f, 0\.0f, [^}]*OMX_PLUGIN_PARAM_UNUSED[^}]*\}/.test(header), true);
check('the generated table flags no position unused', want.filter((s) => new RegExp(`\\{ "${s}",[^}]*OMX_PLUGIN_PARAM_UNUSED`).test(header)), []);
const ttl = readFileSync(join(STRIP, 'generated', 'omx-strip.lv2', 'omx-strip.ttl'), 'utf8');
const port = (sym) => ttl.split(/\]\s*[,.]/).find((block) => block.includes(`lv2:symbol "${sym}"`)) ?? '';
check('the LV2 port of order is pprops:notOnGUI and pprops:notAutomatic', ['pprops:notOnGUI', 'pprops:notAutomatic'].filter((w) => !port('order').includes(w)), []);
check('no position port is pprops:notOnGUI', want.filter((s) => port(s).includes('pprops:notOnGUI')), []);
const sections = d.panel.sections;
check('no panel section names order', sections.filter((s) => s.controls.includes('order')).map((s) => s.key), []);
check('the panel description draws no order control', panelDescription(d).controls.filter((c) => c.symbol === 'order').length, 0);

// 3. the Order section, and no table
check('the Order section holds the positions', sections.find((s) => s.key === 'order')?.controls, want);
const core = readFileSync(join(STRIP, 'omx_strip_core.h'), 'utf8');
check('the core holds no table of orders', /CHAIN_ORDER\s*\[|CHAIN_ORDERS/.test(core), false);

// 4. the run order, in C
mkdirSync(join(ROOT, 'build'), { recursive: true });
const pc = spawnSync('pkg-config', ['--cflags', 'omxdsp', 'omx-contract'], { encoding: 'utf8' });
const exe = join(ROOT, 'build', 'chain-run-order-test');
const cc = spawnSync(process.env.CC || 'cc', ['-std=gnu11', '-Wall', '-Wextra', '-Werror', `-I${STRIP}`, `-I${join(STRIP, 'generated')}`, `-I${join(ROOT, 'include')}`,
  ...pc.stdout.trim().split(/\s+/).filter(Boolean), '-o', exe, join(ROOT, 'tools', 'test', 'chain-run-order-test.c'), ...spawnSync('pkg-config', ['--libs', 'omxdsp'], { encoding: 'utf8' }).stdout.trim().split(/\s+/).filter(Boolean), '-lm'], { encoding: 'utf8' });
check('the run-order test builds against the core', cc.status === 0 ? 'built' : cc.stderr.split('\n').slice(0, 3).join(' | '), 'built');
if (cc.status === 0) {
  const run = spawnSync(exe, [], { encoding: 'utf8' });
  process.stdout.write(run.stdout);
  check('the core runs the vectors of section 2', run.status, 0);
}

// 5. the plugin's page
const page = readFileSync(join(ROOT, 'docs', 'plugins', 'omx-strip.md'), 'utf8');
check('the page lists the positions in the Order section', /\| Order \| Input Position, Filters Position, Gate Position, EQ Position, Comp Position \|/.test(page), true);
check('the page names order as unused', /\| 50 \| `order` \|[^\n]*unused/.test(page), true);

console.log(`${bad ? 'RED' : 'GREEN'} chain-positions: ${n - bad} of ${n}`);
process.exit(bad ? 1 : 0);
