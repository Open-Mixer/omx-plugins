<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# omx-hrp

The harmonic resonance processor as a CLAP and an LV2 effect, for any host (spec 7.7, 7.13, 7.16;
Open-Mixer/omx-plugins#330). `omx_hrp_lv2.c` is a hand-written LV2 face over omx-dsp's live-shell
header, `omx_hrp_lv2.h` -- the first worker-threaded face in this tree, so it does not go through
the generated `lib/omx_lv2_face.c` path the other plugins share (that path has no worker support
yet).

Mono, one in and one out: the per-channel refusal spec 7.7/7.17 ask for. Report ports are
read-only: frequency, depth, Q and on, four per slot, `OMX_HRP_LV2_MAX_BANDS` slots, plus one
`analysing` output. `run()` is audio-thread only (feed the ring, apply the cascade); `work()` and
`work_response()` carry one analysis pass off it, per spec 7.13's audio/worker split.

## Building

The live-shell API (`omx_band_report.h`, `omx_live_shell.h`, `omx_hrp_lv2.h`) is in omx-dsp 0.32, the floor
`packaging/omx-plugins.spec` declares. `make test` builds against the installed omx-dsp (`pkg-config omx-dsp`).

Everything a host reads is written by `tools/live-faces.mjs` and held by `tools/test/live-faces-test.mjs`: the
descriptor, the declared panel (the eq family, the report words as band roles, `hrp` as the origin, one exact
`eq_response`) and the TTLs. The LV2 URI is `urn:openmixer:hrp`.

## The CLAP face

`omx_hrp_clap.c` puts the same shell behind `lib/omx_live_clap_face.c`, the CLAP face omx-hrp and omx-fbs share
(`include/omx-plugins/live_face.h`); its parameter table is `generated/hrp_face.h`, written by `tools/live-faces.mjs` from the
table the descriptor and the TTL come from. CLAP gives a plugin no worker thread and the shell starts none (spec 7.13):
`process()` asks through the thread-safe `host->request_callback`, and `on_main_thread()` answers one pass, the host's main
thread as the worker. The CLAP id is `org.openmixer.hrp`; the face is in `libomxplugins.a` as `omx_clap_entry_hrp`.

`make test` runs the job (`tools/test/live-faces-round-trip.c`): omx-dsp's live-shell ladder, its fourth harmonic ringing
10 dB hot after six steady seconds, through both built faces at 48, 96 and 192 kHz. The ring is down 2.61 dB at 867.2 Hz
with one band on (amount 1), the LV2 and CLAP outputs byte-identical, report mode bit-exact, and a host that never calls
`on_main_thread` plants nothing (the sabotage arm, red). The console's own omx-hrp.lv2 (its native LV2 face over the
same shell) over the same input gives the same bytes once its `bypass` is 0 (its default
is 1); it has no `mode` and no report ports, and publishes a `latency` port this face does not.

## Not yet done

- The CLAP face offers no `clap.gui` and neither face serves org.openmixer.panel-description/1: the panel is in
  `omx-hrp.panel.json` only (no omx plugin offers `clap.gui` yet).
- Neither face has been run in Ardour, plugin-hostd or the console; clap-validator was not installed where this was built.
- Not gated by `omx-dsp-rt-gate` (omx-plugins#334), not qualified per class, rate and quantum, and no TSAN arm for the
  run()/work()/work_response() handoff.
- The marks of a plugin's own notches reach a surface through the host's `curve_points` reply, which carries no marks
  today: a plugin-hostd-protocol minor and a plugin-hostd change.
