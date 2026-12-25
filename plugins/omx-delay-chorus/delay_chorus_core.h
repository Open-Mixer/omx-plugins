// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * delay_chorus_core.h — omx-delay-chorus's binding to its chain of omx-dsp instance faces, Delay > Chorus: the ONE
 * place both faces (omx_delay_chorus_clap.c, omx_delay_chorus_lv2.c) reach the DSP. It holds no DSP of its
 * own: it copies in to out once, then runs each element's face in place on out, in the run order: the
 * reorderable elements sorted by (position, declared index), the others in their declared slots
 * (docs/chain-order-positions.md), sorted again only when a position changes. No table of orders.
 * Each element's parameters go, by name, to its own face's resolve(); its switch off, or the host's
 * bypass, is that face's bypass. The latency is the sum of the elements'. The host's tempo goes to every element whose
 * face reads it. Plain inline state: nothing
 * is allocated, locked or called into the system, in process or at activate.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-delay-chorus/omx-delay-chorus.decl.json and
 * each face's resolve() prototype.
 * delay: `fxDelayTaps` is not a parameter; it is passed at "default".
 * delay: `tap0Gain` is not a parameter; it is passed at "default".
 * delay: `tap0Pan` is not a parameter; it is passed at "default".
 * delay: `tap1Factor` is not a parameter; it is passed at "default".
 * delay: `tap1Gain` is not a parameter; it is passed at "default".
 * delay: `tap1Pan` is not a parameter; it is passed at "default".
 * delay: `tap2Factor` is not a parameter; it is passed at "default".
 * delay: `tap2Gain` is not a parameter; it is passed at "default".
 * delay: `tap2Pan` is not a parameter; it is passed at "default".
 * delay: `tap3Factor` is not a parameter; it is passed at "default".
 * delay: `tap3Gain` is not a parameter; it is passed at "default".
 * delay: `tap3Pan` is not a parameter; it is passed at "default".
 * delay: `duckDb` is not a parameter; it is passed at "default".
 * delay: `duckThresholdDb` is not a parameter; it is passed at "default".
 * delay: `duckReleaseMs` is not a parameter; it is passed at "default".
 */
#ifndef OMX_DELAY_CHORUS_CORE_H
#define OMX_DELAY_CHORUS_CORE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* The generated table FIRST, then the faces. */
#include "delay_chorus_params.h"
#include <omx-plugins/face.h>

#include <omx-dsp/fx/delay_instance.h>
#include <omx-dsp/fx/chorus_instance.h>

/* The elements, in declared order. */
enum { OMX_DELAY_CHORUS_CHAIN_0_delay = 0, OMX_DELAY_CHORUS_CHAIN_1_chorus = 1, OMX_DELAY_CHORUS_CHAIN_LENGTH = 2 };

/** Each element's state. */
typedef struct {
  uint32_t rate;
  OmxDelayInstance delay;
  OmxChorusInstance chorus;
} OmxDelayChorusCore;

/** A fresh chain at `rate`: every state word zero, each face bound to the rate. 1 when every element's
 * kernel takes the rate, 0 when any refuses it (the caller must not run the chain). */
static inline int omx_delay_chorus_core_init(OmxDelayChorusCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  int ok = 1;
  ok &= omx_delay_instance_init(&c->delay, (float)rate) != 0;
  ok &= omx_chorus_instance_init(&c->chorus, (float)rate) != 0;
  return ok;
}

/** The block's parameters (declaration order) and the host's bypass, each element's to its own face. */
static inline void omx_delay_chorus_core_resolve(OmxDelayChorusCore *c, const float *values, int bypass) {
  omx_delay_instance_resolve(&c->delay, bypass || values[OMX_DELAY_CHORUS_PARAM_DELAY_ON] < 0.5f,
                                  /* fx_delay_time */ values[OMX_DELAY_CHORUS_PARAM_DELAY_TIME],
                                  /* fx_delay_feedback */ values[OMX_DELAY_CHORUS_PARAM_DELAY_FEEDBACK],
                                  /* tone */ values[OMX_DELAY_CHORUS_PARAM_DELAY_TONE],
                                  /* mix */ values[OMX_DELAY_CHORUS_PARAM_DELAY_MIX],
                                  /* pingpong */ (int)lrintf(values[OMX_DELAY_CHORUS_PARAM_DELAY_PINGPONG]),
                                  /* fx_delay_taps */ 1.0f,
                                  /* tap0_gain */ 1.0f,
                                  /* tap0_pan */ 0.0f,
                                  /* tap1_factor */ 3,
                                  /* tap1_gain */ 0.7f,
                                  /* tap1_pan */ -0.5f,
                                  /* tap2_factor */ 5,
                                  /* tap2_gain */ 0.5f,
                                  /* tap2_pan */ 0.5f,
                                  /* tap3_factor */ 8,
                                  /* tap3_gain */ 0.35f,
                                  /* tap3_pan */ 0.0f,
                                  /* sync */ (int)lrintf(values[OMX_DELAY_CHORUS_PARAM_DELAY_SYNC]),
                                  /* division */ (int)lrintf(values[OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION]),
                                  /* mode */ (int)lrintf(values[OMX_DELAY_CHORUS_PARAM_DELAY_MODE]),
                                  /* duck_db */ 0.0f,
                                  /* duck_threshold_db */ -30.0f,
                                  /* duck_release_ms */ 250.0f);
  omx_chorus_instance_resolve(&c->chorus, bypass || values[OMX_DELAY_CHORUS_PARAM_CHORUS_ON] < 0.5f,
                                  /* spread */ values[OMX_DELAY_CHORUS_PARAM_CHORUS_SPREAD],
                                  /* rate */ values[OMX_DELAY_CHORUS_PARAM_CHORUS_RATE],
                                  /* depth */ values[OMX_DELAY_CHORUS_PARAM_CHORUS_DEPTH],
                                  /* voices */ values[OMX_DELAY_CHORUS_PARAM_CHORUS_VOICES],
                                  /* mix */ values[OMX_DELAY_CHORUS_PARAM_CHORUS_MIX]);
}

/** The latency the chain adds, in samples: the sum of its elements'. */
static inline uint32_t omx_delay_chorus_core_latency(const OmxDelayChorusCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(omx_delay_instance_latency(&c->delay)) + (float)(OMX_CHORUS_INSTANCE_LATENCY_FRAMES));
}

/** The host's tempo for the next resolve, BPM, handed to every element whose face reads it (omx_<face>_instance_set_tempo,
 * found in the face, never declared); 0 (or any non-positive value) is none: each such element keeps its own time. */
static inline void omx_delay_chorus_core_tempo(OmxDelayChorusCore *c, double bpm) {
  omx_delay_instance_set_tempo(&c->delay, (float)bpm);
}

/** One element over the block, in place on out. */
static inline void omx_delay_chorus_core_element(OmxDelayChorusCore *c, uint32_t e, const float *key, float *out_l, float *out_r,
                                            uint32_t frames) {
  (void)key;
  switch (e) {
  case OMX_DELAY_CHORUS_CHAIN_0_delay:
    omx_delay_instance_run(&c->delay, out_l, out_r, out_l, out_r, frames);
    return;
  case OMX_DELAY_CHORUS_CHAIN_1_chorus:
    omx_chorus_instance_run(&c->chorus, out_l, out_r, out_l, out_r, frames);
    return;
  }
}

/** One block, stereo: in to out once (they may alias), then
 * each element in the chosen order. */
static inline void omx_delay_chorus_core_run(OmxDelayChorusCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  if (!in_l || !in_r || !out_l || !out_r || frames == 0u) return;
  if (out_l != in_l) memmove(out_l, in_l, (size_t)frames * sizeof(float));
  if (out_r != in_r) memmove(out_r, in_r, (size_t)frames * sizeof(float));
  const float *key = NULL;
  for (uint32_t k = 0; k < OMX_DELAY_CHORUS_CHAIN_LENGTH; k++) omx_delay_chorus_core_element(c, k, key, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx-plugins/face.h): the same functions, untyped. */
static inline int omx_delay_chorus_core_init_v(void *c, uint32_t rate) { return omx_delay_chorus_core_init((OmxDelayChorusCore *)c, rate); }
static inline void omx_delay_chorus_core_resolve_v(void *c, const float *values, int bypass) {
  omx_delay_chorus_core_resolve((OmxDelayChorusCore *)c, values, bypass);
}
static inline uint32_t omx_delay_chorus_core_latency_v(const void *c) { return omx_delay_chorus_core_latency((const OmxDelayChorusCore *)c); }
static inline void omx_delay_chorus_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_delay_chorus_core_run((OmxDelayChorusCore *)c, in_l, in_r, out_l, out_r, frames);
}
static inline void omx_delay_chorus_core_tempo_v(void *c, double bpm) { omx_delay_chorus_core_tempo((OmxDelayChorusCore *)c, bpm); }

static const struct omx_face_core OMX_DELAY_CHORUS_CORE = {sizeof(OmxDelayChorusCore), omx_delay_chorus_core_init_v, omx_delay_chorus_core_resolve_v,
                                                   omx_delay_chorus_core_latency_v, omx_delay_chorus_core_run_v,
                                                   omx_face_no_meter};

#endif /* OMX_DELAY_CHORUS_CORE_H */
