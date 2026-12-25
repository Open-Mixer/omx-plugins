// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * transient_core.h — omx-transient's binding to omx-dsp's transient kernel: the ONE place both faces
 * (omx_transient_clap.c, omx_transient_lv2.c) reach the DSP. It holds no DSP of its own: it hands the
 * declared parameter values, by name, to omx-dsp's instance face (<omx-dsp/fx/transient_instance.h>)
 * and runs it. The instance is plain inline state: nothing is allocated, locked or called into the
 * system, in process or at activate.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-transient/omx-transient.decl.json and
 * the face's resolve() prototype: each argument takes the parameter whose contract control it names.
 */
#ifndef OMX_TRANSIENT_CORE_H
#define OMX_TRANSIENT_CORE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* The generated table FIRST: its guard is omx-dsp's own, so the instance header reads this table. */
#include "transient_params.h"
#include <omx-plugins/face.h>

#include <omx-dsp/fx/transient_instance.h>

/** The kernel's state and what a block runs with. */
typedef struct {
  uint32_t rate;
  OmxTransientInstance inst;
} OmxTransientCore;

/** A fresh instance at `rate`: every state word zero. 1 when the kernel takes the rate, 0 when it refuses
 * it (the instance is then the identity: the caller must not run it). */
static inline int omx_transient_core_init(OmxTransientCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  return omx_transient_instance_init(&c->inst, (float)rate);
}

/** The block's parameters (declaration order) and the host's bypass, each to its resolve() argument. */
static inline void omx_transient_core_resolve(OmxTransientCore *c, const float *values, int bypass) {
  omx_transient_instance_resolve(&c->inst, bypass,
                                  /* attack_db */ values[OMX_TRANSIENT_PARAM_ATTACK_DB],
                                  /* sustain_db */ values[OMX_TRANSIENT_PARAM_SUSTAIN_DB],
                                  /* attack_time_ms */ values[OMX_TRANSIENT_PARAM_ATTACK_TIME_MS],
                                  /* sustain_time_ms */ values[OMX_TRANSIENT_PARAM_SUSTAIN_TIME_MS],
                                  /* output_db */ values[OMX_TRANSIENT_PARAM_OUTPUT_DB]);
}

/** The latency the kernel adds, in samples. */
static inline uint32_t omx_transient_core_latency(const OmxTransientCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(OMX_TRANSIENT_INSTANCE_LATENCY_FRAMES));
}

/** Gain-reduction meter `i`'s reading (the declaration's `meters`, in order): the kernel's own, after the
 * last block. */
static inline float omx_transient_core_meter(const OmxTransientCore *c, uint32_t i) {
  switch (i) {
  case 0:
    return omx_transient_instance_attack_gain_db(&c->inst);
  case 1:
    return omx_transient_instance_sustain_gain_db(&c->inst);
  default:
    return 0.0f;
  }
}

/** One block, stereo; the outputs may alias the inputs. */
static inline void omx_transient_core_run(OmxTransientCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  omx_transient_instance_run(&c->inst, in_l, in_r, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx-plugins/face.h): the same functions, untyped. */
static inline int omx_transient_core_init_v(void *c, uint32_t rate) { return omx_transient_core_init((OmxTransientCore *)c, rate); }
static inline void omx_transient_core_resolve_v(void *c, const float *values, int bypass) {
  omx_transient_core_resolve((OmxTransientCore *)c, values, bypass);
}
static inline uint32_t omx_transient_core_latency_v(const void *c) { return omx_transient_core_latency((const OmxTransientCore *)c); }
static inline void omx_transient_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_transient_core_run((OmxTransientCore *)c, in_l, in_r, out_l, out_r, frames);
}
static inline float omx_transient_core_meter_v(const void *c, uint32_t i) { return omx_transient_core_meter((const OmxTransientCore *)c, i); }

static const struct omx_face_core OMX_TRANSIENT_CORE = {sizeof(OmxTransientCore), omx_transient_core_init_v, omx_transient_core_resolve_v,
                                                   omx_transient_core_latency_v, omx_transient_core_run_v,
                                                   omx_transient_core_meter_v};

#endif /* OMX_TRANSIENT_CORE_H */
