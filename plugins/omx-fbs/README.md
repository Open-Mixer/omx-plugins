<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# omx-fbs

The feedback corrector as a CLAP and an LV2 effect, for any host (spec 7.7, 7.13, 7.16). `omx_fbs_lv2.c` is a hand-written LV2 face
over omx-dsp's live-shell header, `omx_fbs_lv2.h`, as omx-hrp's is: the generated faces (`lib/omx_lv2_face.c`) have no
worker. It carries both pools, fixed (a true notch that never lifts) and live (a bell the staged release lifts).

Mono, one in and one out. Report ports are read-only outputs: frequency, depth, Q and on, four per slot, 24 slots, plus
one `analysing` output. `run()` is audio-thread only (the input into the ring, the planted bands on the audio in `cut`);
`work()` and `work_response()` carry one detector pass off it. A host with no worker gets the audio untouched, every slot
free and `analysing` 0.

Everything a host reads is written by `tools/live-faces.mjs` and held by `tools/test/live-faces-test.mjs`: the
descriptor, the declared panel (the eq family, the report words as band roles, `fbs-live` as the origin, one exact
`eq_response`) and the TTLs.

## The CLAP face

`omx_fbs_clap.c` over `lib/omx_live_clap_face.c`, shared with omx-hrp: `process()` asks through `host->request_callback`,
`on_main_thread()` answers one pass. CLAP id `org.openmixer.fbs`, `omx_clap_entry_fbs` in `libomxplugins.a`. `make test`
runs the job (`tools/test/live-faces-round-trip.c`): omx-dsp's growing 2500 Hz ring held at -15 dBFS, through both faces
at 48, 96 and 192 kHz: down 17.99 dB with a band at 2502.0 Hz, -18.00 dB, the two outputs byte-identical, report mode
bit-exact, the no-callback sabotage red.

## Not yet done

- The CLAP face offers no `clap.gui` and neither face serves org.openmixer.panel-description/1 (no omx plugin offers
  `clap.gui` yet).
- The console has no native FBS plugin to compare bytes with: its FBS is omx-dsp's detector behind a Node addon,
  placed in TypeScript into the channel's EQ bands from the RTA tap's frames, so the
  analysis cadence, the spectrum and the applier all differ; only the detector is the same code.
- The report carries four words per slot, so a surface draws every mark as `fbs-live`; telling a fixed-pool notch from a
  live bell needs the shell's `origin` and `shape` words on the wire (the host's `curve_points` reply, a
  plugin-hostd-protocol minor).
- Not gated by `omx-dsp-rt-gate` (omx-plugins#334), and not qualified per class, rate and quantum.
