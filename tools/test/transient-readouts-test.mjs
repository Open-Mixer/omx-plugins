#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * transient-readouts-test.mjs — omx-transient publishes the transient kernel's two readouts (the remaining-FX wave's
 * FX-16): attackGainDb and sustainGainDb, as meters 0 and 1 the faces read from the kernel (the declaration's `meters`,
 * `read` attack_gain_db and sustain_gain_db, each bound to its kernel readout). Through the plugin's own core
 * (tools/test/transient-readouts.c), at 48 kHz, a -12 dBFS 1 kHz tone switched on after silence:
 *
 *   1. the face reads meters;
 *   2. ONSET: attackDb +8 lifts the onset: the attack readout over the first 20 ms peaks above +4 dB and never past
 *      +8 dB (attackDb times a ramp in [0, 1]), and the output's onset peak stands above the input's by more than 1 dB:
 *      the readout says what the audio did;
 *   3. STEADY: on the held tone (2 s, 8 sustain times) the two readouts sum to the gain the output shows (outputDb 0),
 *      within 0.05 dB: the readout is the stage's gain, not a level beside it. (On a steady 1 kHz sine the kernel's
 *      fast and slow envelopes keep a contrast: attackDb +8 reads and applies +3.20 dB there.)
 *   4. the CONTROL: attackDb 0 reads 0 over the onset (within 0.05 dB) and the onset passes at 0 dB (within 0.05).
 *
 * `--self-test` runs (2) with attackDb forced to 0 and wants it red. `make transient-readouts`, part of `make test`.
 * Needs omx-dsp (pkg-config omx-dsp) and a C compiler.
 */
import { execFileSync } from 'node:child_process';
import { mkdirSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const dir = join(ROOT, 'plugins', 'omx-transient');
const OUT = join(ROOT, 'build', 'transient-readouts');
const CC = process.env.CC || 'cc';
const pkg = (...a) => execFileSync(process.env.PKG_CONFIG || 'pkg-config', a, { encoding: 'utf8' }).trim().split(/\s+/).filter(Boolean);
mkdirSync(OUT, { recursive: true });
const bin = join(OUT, 'transient-readouts');
execFileSync(CC, ['-std=gnu11', '-Wall', '-Wextra', '-Werror', '-O2', ...pkg('--cflags', 'omx-dsp'), '-I' + join(ROOT, 'include'), '-I' + dir,
  '-I' + join(dir, 'generated'), join(ROOT, 'tools/test/transient-readouts.c'), '-o', bin, ...pkg('--libs', 'omx-dsp'), '-lm'], { stdio: 'inherit' });
const run = (set) => Object.fromEntries(execFileSync(bin, Object.entries(set).map(([k, v]) => `${k}=${v}`), { encoding: 'utf8' })
  .trim().split('\n').map((l) => { const [k, v] = l.split(' '); return [k, Number(v)]; }));

function onset(force = {}) {
  const errs = [];
  const m = run({ attackDb: 8, sustainDb: 0, ...force });
  if (m.reads !== 1) errs.push('the face reads no meters');
  if (!(Math.abs(m.attack_peak_db - m.out_onset_db) <= 0.05)) errs.push(`attackDb +8: the onset readout ${m.attack_peak_db} dB is not the onset's gain ${m.out_onset_db} dB within 0.05`);
  if (!(m.attack_peak_db > 4 && m.attack_peak_db <= 8)) errs.push(`attackDb +8: the attack readout peaks at ${m.attack_peak_db} dB over the onset, want above 4 and at most 8`);
  if (!(m.out_onset_db > 1)) errs.push(`attackDb +8: the onset comes out ${m.out_onset_db} dB over the input, want more than 1`);
  if (!(Math.abs(m.attack_steady_db + m.sustain_steady_db - m.out_steady_db) <= 0.05)) errs.push(`steady tone: readouts ${m.attack_steady_db} + ${m.sustain_steady_db} dB, the output ${m.out_steady_db} dB, want equal within 0.05`);
  return { errs, m };
}
const fails = [];
const { errs, m } = onset();
fails.push(...errs);
const c = run({ attackDb: 0, sustainDb: 0 });
if (!(Math.abs(c.attack_peak_db) <= 0.05 && Math.abs(c.out_onset_db) <= 0.05)) fails.push(`control attackDb 0: readout ${c.attack_peak_db} dB, onset ${c.out_onset_db} dB, want 0 within 0.05`);
if (process.argv.includes('--self-test') && onset({ attackDb: 0 }).errs.length === 0) fails.push('self-test: attackDb forced to 0 stays green');
if (fails.length) {
  for (const f of fails) console.log(`FAIL transient-readouts ${f}`);
  process.exit(1);
}
console.log(`transient-readouts: attackDb +8 reads ${m.attack_peak_db} dB over the onset (output +${m.out_onset_db} dB), ${m.attack_steady_db} dB on the steady tone (output +${m.out_steady_db} dB); the control reads 0`);
