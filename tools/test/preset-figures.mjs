#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * preset-figures.mjs — the figures the console measured for its two catalogue presets, held on the factory preset
 * files through the DSP: each file's values are applied to omx-dsp's instance face (the kernel the plugin's
 * CLAP and LV2 faces call) and a measuring signal is run through it (tools/test/preset-figures.c).
 *
 *   amp-input (eq8, eq16)   a bell: +4.00 dB at its 2.5 kHz centre, and a decade below it (250 Hz) under 0.5 dB
 *   amp-tube  (drive)       a 1 kHz tone at -12 dBFS: H2 and H3 within 1 dB of the tube shaper's closed form
 *                           (-15.36 and -19.20 dBc), and 20 dB above the same stage at mix 0 (the dry control)
 *   dimension (chorus)      two voices at spread 0.5: L - R is a null (below -100 dB of L); the same chorus at
 *                           spread 0.25 is the control, L - R above -20 dB of L
 *   opto, opto-limit, fair  the compressor-models design's model rows (§3c), through omx-comp's own core: a tone 20 dB
 *   (comp)                  over the threshold held 200 ms (short) and 10 s (long), then 40 dB under it. The reduction
 *                           at the step is the static law's 20 (1 - 1/ratio) dB within 0.05 dB (13.33, 19.00, 10.00:
 *                           the release has something to release), and its recovery follows the program-dependent
 *                           release's closed form over the declared PROGRAM_RELEASE_* profile (opto, or auto for
 *                           fair): 50 % no earlier than the closed form and at most three attack times later (the
 *                           detector's own smoothing sits in series, design O4), 1 % within 10 %. The closed
 *                           form carries the memory the hold charged: after 200 ms it is 0.18, so the short figures
 *                           are not the design's 60.3 ms and 441 ms, which assume a memory of 0 (a finding for O4).
 *
 * `make presets-figures`, part of `make test`. `--self-test` breaks a copy of each preset (a bell of 3 dB, a
 * drive of 6 dB, a spread of 0.25, a release mode of fixed) and wants each figure red.
 * Needs omx-dsp (pkg-config omx-dsp), a C compiler and the plugins' generated parameter headers.
 */
import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { ROOT } from '../preset-lib.mjs';

const OUT = join(ROOT, 'build', 'figs');
const CC = process.env.CC || 'cc';
const pkg = (...a) => execFileSync(process.env.PKG_CONFIG || 'pkg-config', a, { encoding: 'utf8' }).trim().split(/\s+/).filter(Boolean);

const KERNELS = {
  eq8: ['-DFIG_EQ=8', 'omx-eq8'],
  eq16: ['-DFIG_EQ=16', 'omx-eq16'],
  drive: ['-DFIG_DRIVE', 'omx-drive'],
  chorus: ['-DFIG_CHORUS', 'omx-chorus'],
};
/** The plugins whose release is read through their own core (omx_<k>_core.h's face table): stem -> kernel. */
const CORES = { comp: 'omx-comp' };

function build() {
  mkdirSync(OUT, { recursive: true });
  for (const [k, stem] of Object.entries(CORES)) {
    const K = k.toUpperCase();
    KERNELS[`release-${k}`] = [['-DFIG_RELEASE', `-DFIG_CORE_H="${k}_core.h"`, `-DFIG_FACE=OMX_${K}_CORE`, `-DFIG_TABLE=OMX_${K}_PARAMS`, `-DFIG_COUNT=OMX_${K}_PARAM_COUNT`], stem];
  }
  for (const [name, [flag, stem]] of Object.entries(KERNELS)) {
    execFileSync(CC, ['-std=gnu11', '-Wall', '-Wextra', '-Werror', '-O2', ...pkg('--cflags', 'omx-dsp'), '-I' + join(ROOT, 'include'),
      ...[flag].flat(), '-I' + join(ROOT, 'plugins', stem), '-I' + join(ROOT, 'plugins', stem, 'generated'), join(ROOT, 'tools/test/preset-figures.c'), '-o', join(OUT, name), ...pkg('--libs', 'omx-dsp'), '-lm'], { stdio: 'inherit' });
  }
}

const load = (plugin, id) => JSON.parse(readFileSync(join(ROOT, 'presets', plugin, `${id}.json`), 'utf8'));
const args = (preset, edit = {}) => preset.params.map((p) => `${p.symbol}=${edit[p.symbol] ?? p.value}`);
function measure(kernel, preset, edit, extra = []) {
  const out = execFileSync(join(OUT, kernel), [...args(preset, edit), ...extra], { encoding: 'utf8' });
  return Object.fromEntries(out.trim().split('\n').map((l) => { const [k, v] = l.split(' '); return [k, Number(v)]; }));
}

// the closed form of the tube shaper at 18 dB of drive and character 0.6 (the console's drive-shaper, one cycle's DFT)
const TUBE_H2 = -15.36;
const TUBE_H3 = -19.2;

/** The release figures measured on the untouched presets, measured/closed form, for the summary line. */
const figuresSeen = [];

/** Every figure for the preset files, or with `mutate` applied to a copy of each: the failures, one string each. */
function figures(mutate = {}) {
  const fails = [];
  const expect = (ok, what, got) => { if (!ok) fails.push(`${what}: ${typeof got === 'number' ? got.toFixed(4) : got}`); };
  for (const [kernel, plugin] of [['eq8', 'org.openmixer.eq8'], ['eq16', 'org.openmixer.eq16']]) {
    const m = measure(kernel, load(plugin, 'amp-input'), mutate.bell, ['probe=2500', 'probe=250']);
    expect(Math.abs(m.gain_2500_hz - 4) <= 0.05, `${plugin} amp-input: the bell lifts 2.5 kHz by 4.00 dB`, m.gain_2500_hz);
    expect(Math.abs(m.gain_250_hz) < 0.5, `${plugin} amp-input: 250 Hz, a decade below the bell, moves under 0.5 dB`, m.gain_250_hz);
  }
  const tube = load('org.openmixer.drive', 'amp-tube');
  const t = measure('drive', tube, mutate.tube);
  const off = measure('drive', tube, { ...mutate.tube, mix: 0 });
  expect(Math.abs(t.h2_dbc - TUBE_H2) <= 1, `amp-tube: H2 is ${TUBE_H2} dBc (closed form) within 1 dB`, t.h2_dbc);
  expect(Math.abs(t.h3_dbc - TUBE_H3) <= 1, `amp-tube: H3 is ${TUBE_H3} dBc (closed form) within 1 dB`, t.h3_dbc);
  expect(t.h2_dbc - off.h2_dbc >= 20, 'amp-tube: H2 stands 20 dB above the dry control (mix 0, the stage out of the path)', t.h2_dbc - off.h2_dbc);
  expect(t.h3_dbc - off.h3_dbc >= 20, 'amp-tube: H3 stands 20 dB above the dry control (mix 0, the stage out of the path)', t.h3_dbc - off.h3_dbc);
  const dim = load('org.openmixer.chorus', 'dimension');
  const d = measure('chorus', dim, mutate.dim);
  const ctl = measure('chorus', dim, { ...mutate.dim, spread: 0.25 });
  expect(d.lr_null_db < -100, 'dimension: L - R is a null at two voices, spread 0.5', d.lr_null_db);
  expect(ctl.lr_null_db > -20, 'dimension: at spread 0.25 the legs part (the control)', ctl.lr_null_db);
  for (const id of ['opto', 'opto-limit', 'fair']) {
    for (const [hold, name] of [[200, 'short'], [10000, 'long']]) {
      const preset = load('org.openmixer.comp', id);
      const at = (sym) => preset.params.find((q) => q.symbol === sym).value;
      // the closed form is the PRESET's profile; a self-test arm changes what runs, never what it is held to
      const c = measure('release-comp', preset, mutate.comp, [`hold=${hold}`, `profile=${at('releaseMode')}`, `peak=${at('kind')}`]);
      // the static law 20 dB over the threshold, far above the knee: 20 (1 - 1/ratio) dB of reduction
      const law = 20 * (1 - 1 / at('ratio'));
      expect(Math.abs(c.reduction_db - law) <= 0.05, `${id} (${name} hold): the reduction at the step is the static law's ${law.toFixed(2)} dB within 0.05 dB`, c.reduction_db);
      // the detector in series only delays the release, and by at most three attack times: by then its Erlang-4
      // cascade has fallen more than 26 dB, under the knee's foot, so the target is 0 and the follower alone is left
      const lag = c.t50_ms - c.cf_t50_ms;
      expect(c.cf_t50_ms > 0 && lag >= 0 && lag <= 3 * at('attackMs'), `${id} (${name} hold): 50 % recovery at the release's closed form ${c.cf_t50_ms} ms, delayed by the detector 0 to ${3 * at('attackMs')} ms`, c.t50_ms);
      expect(c.cf_t1_ms > 0 && Math.abs(c.t1_ms / c.cf_t1_ms - 1) <= 0.1, `${id} (${name} hold): 1 % recovery at the release's closed form ${c.cf_t1_ms} ms within 10 %`, c.t1_ms);
      if (Object.keys(mutate).length === 0) figuresSeen.push(`${id} ${name} ${c.t50_ms}/${c.cf_t50_ms} ms, ${c.t1_ms}/${c.cf_t1_ms} ms`);
    }
  }
  return fails;
}

build();
const errors = figures();
if (process.argv.includes('--self-test')) {
  const arms = { 'a bell of 3 dB': { bell: { b1_gain: 3 } }, 'a drive of 6 dB': { tube: { amount: 6 } }, 'a spread of 0.25': { dim: { spread: 0.25 } }, 'a release mode of fixed': { comp: { releaseMode: 0 } } };
  if (errors.length) errors.push('self-test: the untouched presets are red');
  for (const [name, mutate] of Object.entries(arms)) if (figures(mutate).length === 0) errors.push(`self-test: ${name} stays green`);
}
if (errors.length) {
  for (const e of errors) console.error(`preset-figures: ${e}`);
  process.exit(1);
}
console.log('preset-figures: amp-input bell +4.00 dB at 2.5 kHz, amp-tube H2/H3 on the closed form, dimension L - R null');
console.log(`preset-figures: release 50 %/1 %, measured/closed form: ${figuresSeen.join('; ')}`);
