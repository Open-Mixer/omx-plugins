#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * gate-key-listen-test.mjs — omx-keyed-gate carries the gate kernel's key listen and key tilt (the remaining-FX
 * wave's FX-5) as parameters, read from the kernel's declaration and never restated, and they reach the audio.
 *
 *   1. PORTS. The descriptor has `key_listen` (a toggle linked to omx-dsp's GATE_KEY_LISTENS, off) and `key_tilt`
 *      (a travel linked to GATE_KEY_TILT_DB_RANGE, -6 to +6 dB per octave, 0), appended after the last control (ids 12
 *      and 13), so no earlier id moves; the declaration holds neither; the core passes both to the instance face.
 *   2. LISTEN, MEASURED. Through the plugin's own core (tools/test/gate-key-listen.c), the gate wide open (threshold
 *      at its floor), self-keyed, the key high-pass at 1 kHz: with key_listen on, the output is what the detector
 *      hears, so a 100 Hz tone comes out at the high-pass's closed form (-40.00 dB) and a 4 kHz tone at its (-0.02
 *      dB), each within 0.05 dB, on both legs; with key_listen off the same two tones pass at 0 dB within 0.05 dB (the
 *      control: the gate itself is open and the filter is only the detector's).
 *   3. TILT, MEASURED. key_listen on, no key filter, key_tilt +6 dB per octave: 250 Hz and 4 kHz come out at the
 *      tilt's closed form (omx_tilt_magnitude about KEY_TILT_PIVOT_HZ) within 0.05 dB, and the two stand more than 12 dB
 *      apart; at key_tilt 0 they are equal within 0.05 dB (flat, the come-up value).
 *
 * `--self-test` runs the measured arms with each control forced back to its default (listen off where it should be
 * on, tilt 0 where it should be +6) and wants each arm red. `make gate-key-listen`, part of `make test`.
 * Needs omx-dsp (pkg-config omx-dsp) and a C compiler.
 */
import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const dir = join(ROOT, 'plugins', 'omx-keyed-gate');
const OUT = join(ROOT, 'build', 'gate-key-listen');
const CC = process.env.CC || 'cc';
const pkg = (...a) => execFileSync(process.env.PKG_CONFIG || 'pkg-config', a, { encoding: 'utf8' }).trim().split(/\s+/).filter(Boolean);
const fails = [];
const ok = (c, what, got) => { if (!c) fails.push(`${what}${got === undefined ? '' : `: ${typeof got === 'number' ? got.toFixed(4) : got}`}`); };

// 1. the ports
const desc = JSON.parse(readFileSync(join(dir, 'omx-keyed-gate.descriptor.json'), 'utf8'));
const decl = JSON.parse(readFileSync(join(dir, 'omx-keyed-gate.decl.json'), 'utf8'));
const core = readFileSync(join(dir, 'gate_core.h'), 'utf8');
const byId = (s) => desc.controls.find((c) => c.symbol === s);
const listen = byId('key_listen'), tilt = byId('key_tilt');
ok(!!listen && listen.kind === 'toggle' && listen.default === false && listen.source?.from?.link === 'data/kernels/gate.json#GATE_KEY_LISTENS', 'key_listen: a toggle, off, linked to GATE_KEY_LISTENS');
ok(!!tilt && tilt.kind === 'travel' && tilt.travel?.min === -6 && tilt.travel?.max === 6 && tilt.travel?.default === 0 && tilt.source?.from?.link === 'data/kernels/gate.json#GATE_KEY_TILT_DB_RANGE', 'key_tilt: a travel -6 to +6, 0, linked to GATE_KEY_TILT_DB_RANGE');
const before = desc.controls.filter((c) => !['key_listen', 'key_tilt'].includes(c.symbol)).map((c) => c.id);
ok(listen?.id === Math.max(...before) + 1 && tilt?.id === Math.max(...before) + 2, 'key_listen and key_tilt are appended after the last control');
ok(!(decl.held || []).some((h) => ['keyListen', 'keyTiltDb'].includes(h)), 'the declaration holds neither keyListen nor keyTiltDb');
ok(/key_listen \*\/ \(int\)lrintf\(values\[OMX_GATE_PARAM_KEY_LISTEN\]\)/.test(core) && /key_tilt_db \*\/ values\[OMX_GATE_PARAM_KEY_TILT\]/.test(core), 'the core passes both parameters to the instance face');

// 2 and 3, measured
mkdirSync(OUT, { recursive: true });
const bin = join(OUT, 'gate-key-listen');
execFileSync(CC, ['-std=gnu11', '-Wall', '-Wextra', '-Werror', '-O2', ...pkg('--cflags', 'omx-dsp'), '-I' + join(ROOT, 'include'), '-I' + dir,
  '-I' + join(dir, 'generated'), join(ROOT, 'tools/test/gate-key-listen.c'), '-o', bin, ...pkg('--libs', 'omx-dsp'), '-lm'], { stdio: 'inherit' });
const run = (set, probes) => {
  const args = [...Object.entries(set).map(([k, v]) => `${k}=${v}`), ...probes.map((p) => `probe=${p}`)];
  return Object.fromEntries(execFileSync(bin, args, { encoding: 'utf8' }).trim().split('\n').map((l) => { const [k, v] = l.split(' '); return [k, Number(v)]; }));
};
const OPEN = { threshold: -80, range: -90 };
function measured(force = {}) {
  const errs = [];
  const near = (got, want, what) => { if (!(Math.abs(got - want) <= 0.05)) errs.push(`${what}: ${got.toFixed(4)} dB, want ${want.toFixed(4)}`); };
  const on = run({ ...OPEN, key_hp: 1000, key_listen: 1, ...force }, [100, 4000]);
  for (const f of [100, 4000]) {
    near(on[`gain_${f}_hz`], on[`hp_${f}_hz`], `listen on, key high-pass 1 kHz: ${f} Hz at the high-pass's closed form (left)`);
    near(on[`gain_r_${f}_hz`], on[`hp_${f}_hz`], `listen on, key high-pass 1 kHz: ${f} Hz at the high-pass's closed form (right)`);
  }
  const off = run({ ...OPEN, key_hp: 1000, key_listen: 0 }, [100, 4000]);
  for (const f of [100, 4000]) near(off[`gain_${f}_hz`], 0, `listen off (the control): ${f} Hz passes the open gate`);
  // the closed form is the asked tilt's (+6), whatever a self-test arm forced into what runs
  const want = run({ key_tilt: 6 }, [250, 4000]);
  const t = run({ ...OPEN, key_listen: 1, key_tilt: 6, ...force }, [250, 4000]);
  for (const f of [250, 4000]) near(t[`gain_${f}_hz`], want[`tilt_${f}_hz`], `listen on, tilt +6 dB/oct: ${f} Hz at the tilt's closed form`);
  if (!(t.gain_4000_hz - t.gain_250_hz > 12)) errs.push(`tilt +6 dB/oct: 4 kHz stands ${(t.gain_4000_hz - t.gain_250_hz).toFixed(4)} dB over 250 Hz, want more than 12`);
  const flat = run({ ...OPEN, key_listen: 1, key_tilt: 0 }, [250, 4000]);
  near(flat.gain_4000_hz - flat.gain_250_hz, 0, 'listen on, tilt 0: 250 Hz and 4 kHz level');
  return errs;
}
fails.push(...measured());
if (process.argv.includes('--self-test')) {
  for (const [name, force] of [['key_listen forced off', { key_listen: 0 }], ['key_tilt forced flat', { key_tilt: 0 }]]) {
    if (measured(force).length === 0) fails.push(`self-test: ${name} stays green`);
  }
}
if (fails.length) {
  for (const f of fails) console.log(`FAIL ${f}`);
  process.exit(1);
}
console.log('gate-key-listen: key_listen and key_tilt are omx-keyed-gate parameters; listen puts the high-passed key on both outputs and the tilt its closed form, each within 0.05 dB');
