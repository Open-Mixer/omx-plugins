// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * reference-inputs-test.mjs — the generator's half of a face with references (docs/reference-inputs.md), over a
 * fixture face (tools/test/fixtures/reference-inputs/, `refx`, four legs), never a real kernel:
 *   - tools/instance-face.mjs reads the fixture as referenced, its count macro named, and an unreferenced stereo
 *     face as before; a referenced run without its count define is refused, by name;
 *   - refsCount follows the face's define to definitions.h, 4;
 *   - tools/gen.mjs's lv2Ports gives a referenced declaration `in`, `refs1` .. `refs4` (side-chain inputs) and `out`,
 *     and an unreferenced one the stereo pair.
 * Exit 0 green, 1 a check failed.
 */
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const FIX = join(here, 'fixtures', 'reference-inputs');
process.env.OMXDSP_INCLUDE = FIX; // before gen.mjs reads it
const { parseFace, refsCount } = await import('../instance-face.mjs');
const { lv2Ports } = await import('../gen.mjs');

let checks = 0, failed = 0;
const say = (ok, m) => {
  checks++;
  if (!ok) failed++, console.log(`FAIL ${m}`);
};

const text = readFileSync(join(FIX, 'omx-dsp', 'fx', 'refx_instance.h'), 'utf8');
const face = parseFace(text, 'refx');
say(!face.error, `the fixture face parses (${face.error ?? 'ok'})`);
say(face.referenced === true && face.keyed === false, 'the fixture face is referenced and not keyed');
say(face.refsMacro === 'OMX_REFX_INSTANCE_REFS', `its count macro is named (${face.refsMacro})`);

const nodef = parseFace(text.replace(/#define OMX_REFX_INSTANCE_REFS .*\n/, ''), 'refx');
say(/defines no OMX_REFX_INSTANCE_REFS/.test(nodef.error ?? ''), `a referenced run without its count is refused (${nodef.error})`);

const stereo = parseFace(
  text.replace(/const float \*const \*refs, uint32_t k,\s*float \*out/, 'const float *in_r, float *out_l, float *out_r').replace('const float *in,', 'const float *in_l,'),
  'refx',
);
say(!stereo.error && stereo.referenced === false, `a stereo run is unreferenced (${stereo.error ?? 'ok'})`);

say(refsCount(FIX, 'refx') === 4, `refsCount follows the define to definitions.h (${refsCount(FIX, 'refx')})`);

const base = { stem: 'omx-refx', kernel: 'refx', binding: 'instance', params: [] };
const audio = (d) => lv2Ports(d).filter((p) => /AudioPort/.test(p.a));
const ref = audio({ ...base, references: { symbol: 'refs', name: 'References' } });
say(ref.map((p) => p.symbol).join(' ') === 'in refs1 refs2 refs3 refs4 out', `a referenced declaration's audio ports (${ref.map((p) => p.symbol).join(' ')})`);
say(ref.filter((p) => p.sidechain).length === 4, 'its four legs are side-chain inputs');
const st = audio(base);
say(st.map((p) => p.symbol).join(' ') === 'in_l in_r out_l out_r', `an unreferenced declaration keeps the stereo pair (${st.map((p) => p.symbol).join(' ')})`);

console.log(`reference-inputs: ${checks} checks, ${failed} failed`);
process.exit(failed ? 1 : 0);
