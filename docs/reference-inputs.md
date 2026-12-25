<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# A face with references: a mono main and one auxiliary port of K channels

Status: ruled (owner, 2026-12-19: points 1 and 2 the coordinator's defaults; point 3 the house rule, no exception); built
(owner, 2026-12-21: the generic face shape alone, no plugin in it; a plugin over a referenced kernel is then only its
declaration and what the wizard writes from it). A referenced kernel is one whose instance reads other channels as
references to its one target leg, one instance per input channel (the first is omx-dsp's bleed suppressor). The
console side, which channel feeds which reference, is the console's own design (its plugin auxiliary inputs as patch
points); nothing here routes anything.

## 1. What the faces know today

Every plugin's CLAP face is `lib/omx_clap_face.c` and its LV2 face `lib/omx_lv2_face.c`, both over a generated
`struct omx_face`. They know one shape: a stereo main pair in and out, plus, for a keyed plugin, one mono key
(`sidechain` in the declaration, `key_symbol` in the face, `g_ports_count` answering 2 inputs). The vtable's `run`
is `run(core, key, in_l, in_r, out_l, out_r, n)`; `tools/gen.mjs` refuses an instance face whose `run` has another
shape (docs/new-plugin-from-contract.md, step 1).

A referenced face is `run(s, in, refs, k, out, n)`: ONE target leg, `k` reference legs (at most the face's
`OMX_<KERNEL>_INSTANCE_REFS`), one output leg. It fits none of the generated shapes, and a hand-written face for it
would be the one-off the house forbids: the need extends the faces' vocabulary.

## 2. The word

A declaration names its reference port:

```json
"references": { "symbol": "refs", "name": "References" }
```

- The channel count is the kernel's, read from the face (`OMX_<KERNEL>_INSTANCE_REFS`), never typed in the
  declaration; gen refuses a `references` on a face whose `run` takes no `refs`, and a face that takes them without
  the word.
- The main is mono when the face's `run` takes one leg in and one out (`in`, `out`); gen derives it from the face,
  as it derives `keyed` today. A face is either keyed or referenced, never both (refused).

## 3. What each face does with it

- CLAP (`lib/omx_clap_face.c`): inputs are the main (`CLAP_AUDIO_PORT_IS_MAIN`, 1 channel, `CLAP_PORT_MONO`,
  in-place pair 0) and the references (id 1, K channels, `port_type` NULL: CLAP has no type for K mono legs);
  the output is the main, mono. A channel the host leaves without data, or a port it does not connect, is passed
  as NULL, which the kernel reads as silence (no prediction, no cut). `struct omx_face` gains `refs_symbol` and
  `refs_channels`; the vtable gains `run_refs(core, in, refs, k, out, n)`.
- LV2 (`lib/omx_lv2_face.c`, `lv2Ports`): `in`, then `ref1` .. `refK`, each `lv2:isSideChain` and
  `lv2:connectionOptional`, then `out`, then the parameters, after the permanent `enabled` and `latency`.
- The identity test (`recipes/templates/plugin/oracle-refs.c.tmpl`): the keyed plan generalised: the references fed K
  independent stimuli, then none; both faces equal the kernel called directly, bit for bit; the references must
  change the output; the latency published is the kernel's.

## 4. The rulings

Set by the coordinator on the owner's instruction (2026-12-19, *"propose defaults and do it"*); the owner ruled point 3
the same day: no exception to the house rule.

1. **K is fixed at the kernel's maximum** (`OMX_<KERNEL>_INSTANCE_REFS`, at most `OMX_FACE_REFS_MAX`), on every instance; the host connects fewer, and an unused leg is
   silence. One descriptor, one state, no `audio-ports-config`.
2. **The main is mono**, derived from the face. A stereo source is two channels, two instances.
3. **The latency follows the house rule: the kernel's engaged, 0 bypassed** (owner, 2026-12-19: no exception). A
   steady bypass is the input bit for bit, as every house face's is; every change between the two bodies is the
   house's one-block constant-gain crossfade (`omx_wetdry_xfade_block`'s law), from the delayed processed output to the
   undelayed input or back, so a toggle has no step. The faces publish what the kernel answers: LV2 at once, CLAP at
   the activation after the restart the face asks for, as for every house plugin whose latency moves (the pitch
   shifter's mix, the limiter's look-ahead).

## 5. The proof

- `make face-refs` (`tools/test/face-refs.c`): the shared CLAP face over a fixture's tables and a marking core: a mono
  main, one input port of K legs, each leg reaching its slot of `run_refs`, a leg without data NULL.
- `make reference-inputs` (`tools/test/reference-inputs-test.mjs`): `tools/instance-face.mjs` and `tools/gen.mjs` over
  a fixture referenced face (`tools/test/fixtures/reference-inputs/`, no real kernel): the face read as referenced with
  its count, the LV2 ports `in`, the K legs and `out`, and the refusals held; its sabotage arm must go red.
