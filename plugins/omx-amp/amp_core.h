// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * amp_core.h — omx-amp's binding to omx-dsp's amp kernel: the ONE place both faces
 * (omx_amp_clap.c, omx_amp_lv2.c) reach the DSP. It holds no DSP of its own: it hands the
 * declared parameter values, by name, to omx-dsp's instance face (<omx-dsp/fx/amp_instance.h>)
 * and runs it. The instance is plain inline state: nothing is allocated, locked or called into the
 * system, in process or at activate.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-amp/omx-amp.decl.json and
 * the face's resolve() prototype: each argument takes the parameter whose contract control it names.
 */
#ifndef OMX_AMP_CORE_H
#define OMX_AMP_CORE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* The generated table FIRST: its guard is omx-dsp's own, so the instance header reads this table. */
#include "amp_params.h"
#include <omx-plugins/face.h>

#include <omx-dsp/fx/amp_instance.h>

/** The kernel's state and what a block runs with. */
typedef struct {
  uint32_t rate;
  OmxAmpInstance inst;
} OmxAmpCore;

/** A fresh instance at `rate`: every state word zero. 1 when the kernel takes the rate, 0 when it refuses
 * it (the instance is then the identity: the caller must not run it). */
static inline int omx_amp_core_init(OmxAmpCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  return omx_amp_instance_init(&c->inst, (float)rate);
}

/** The block's parameters (declaration order) and the host's bypass, each to its resolve() argument. */
static inline void omx_amp_core_resolve(OmxAmpCore *c, const float *values, int bypass) {
  omx_amp_instance_resolve(&c->inst, bypass,
                                  /* gain_db */ values[OMX_AMP_PARAM_GAIN_DB],
                                  /* bass */ values[OMX_AMP_PARAM_BASS],
                                  /* mid */ values[OMX_AMP_PARAM_MID],
                                  /* treble */ values[OMX_AMP_PARAM_TREBLE],
                                  /* presence */ values[OMX_AMP_PARAM_PRESENCE],
                                  /* sag_pct */ values[OMX_AMP_PARAM_SAG_PCT],
                                  /* master_db */ values[OMX_AMP_PARAM_MASTER_DB],
                                  /* cabinet */ (int)lrintf(values[OMX_AMP_PARAM_CABINET]),
                                  /* mic_pct */ values[OMX_AMP_PARAM_MIC_PCT],
                                  /* output_db */ values[OMX_AMP_PARAM_OUTPUT_DB]);
}

/** The latency the kernel adds, in samples. */
static inline uint32_t omx_amp_core_latency(const OmxAmpCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(omx_amp_instance_latency(&c->inst)));
}

/** One block, stereo; the outputs may alias the inputs. */
static inline void omx_amp_core_run(OmxAmpCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  omx_amp_instance_run(&c->inst, in_l, in_r, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx-plugins/face.h): the same functions, untyped. */
static inline int omx_amp_core_init_v(void *c, uint32_t rate) { return omx_amp_core_init((OmxAmpCore *)c, rate); }
static inline void omx_amp_core_resolve_v(void *c, const float *values, int bypass) {
  omx_amp_core_resolve((OmxAmpCore *)c, values, bypass);
}
static inline uint32_t omx_amp_core_latency_v(const void *c) { return omx_amp_core_latency((const OmxAmpCore *)c); }
static inline void omx_amp_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_amp_core_run((OmxAmpCore *)c, in_l, in_r, out_l, out_r, frames);
}

static const struct omx_face_core OMX_AMP_CORE = {sizeof(OmxAmpCore), omx_amp_core_init_v, omx_amp_core_resolve_v,
                                                   omx_amp_core_latency_v, omx_amp_core_run_v,
                                                   omx_face_no_meter};

#endif /* OMX_AMP_CORE_H */
