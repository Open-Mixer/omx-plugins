// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_geq_core.h — omx-geq's binding to omx-dsp's geq kernel: the ONE place both faces
 * (omx_geq_clap.c, omx_geq_lv2.c) reach the DSP. It holds no DSP of its own: it hands the
 * declared parameter values, by name, to omx-dsp's instance face (<omxdsp/fx/omx_geq_instance.h>)
 * and runs it. The instance is plain inline state: nothing is allocated, locked or called into the
 * system, in process or at activate.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-geq/omx-geq.decl.json and
 * the face's resolve() prototype: each argument takes the parameter whose contract control it names.
 */
#ifndef OMX_GEQ_CORE_H
#define OMX_GEQ_CORE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* The generated table FIRST: its guard is omx-dsp's own, so the instance header reads this table. */
#include "omx_geq_params.h"
#include "omx_plugin_face.h"

#include <omxdsp/fx/omx_geq_instance.h>

_Static_assert(31 == OMX_GEQ_BANDS, "the declaration names one band parameter per band of the face");

/** The kernel's state and what a block runs with. */
typedef struct {
  uint32_t rate;
  OmxGeqInstance inst;
  int designed_off; /* a design made off the audio thread is in force (omx_geq_core_adopt) */
} OmxGeqCore;

/** A fresh instance at `rate`: every state word zero. 1 when the kernel takes the rate, 0 when it refuses
 * it (the instance is then the identity: the caller must not run it). */
static inline int omx_geq_core_init(OmxGeqCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  return omx_geq_instance_init(&c->inst, (double)rate);
}

/** 1 when the values ask for a design off the audio thread: a design-only control (`mode`, each
 * away from its default). At the defaults resolve() is the face's whole answer. */
static inline int omx_geq_core_wants_design(const OmxGeqCore *c, const float *values) {
  (void)c;
  return (int)lrintf(values[OMX_GEQ_PARAM_MODE]) != 0;
}

/** The design the values ask for, made OFF the audio thread (CLAP on_main_thread, the LV2 worker): reads the
 * instance's rate only. 1 when designed, 0 when refused. */
static inline int omx_geq_core_design(const OmxGeqCore *c, const float *values, OmxGeqDesign *d) {
  return omx_geq_instance_design(&c->inst,
                                  /* mode */ (int)lrintf(values[OMX_GEQ_PARAM_MODE]),
                                  /* band */ (const float[OMX_GEQ_BANDS]){values[OMX_GEQ_PARAM_BAND01], values[OMX_GEQ_PARAM_BAND02], values[OMX_GEQ_PARAM_BAND03], values[OMX_GEQ_PARAM_BAND04], values[OMX_GEQ_PARAM_BAND05], values[OMX_GEQ_PARAM_BAND06], values[OMX_GEQ_PARAM_BAND07], values[OMX_GEQ_PARAM_BAND08], values[OMX_GEQ_PARAM_BAND09], values[OMX_GEQ_PARAM_BAND10], values[OMX_GEQ_PARAM_BAND11], values[OMX_GEQ_PARAM_BAND12], values[OMX_GEQ_PARAM_BAND13], values[OMX_GEQ_PARAM_BAND14], values[OMX_GEQ_PARAM_BAND15], values[OMX_GEQ_PARAM_BAND16], values[OMX_GEQ_PARAM_BAND17], values[OMX_GEQ_PARAM_BAND18], values[OMX_GEQ_PARAM_BAND19], values[OMX_GEQ_PARAM_BAND20], values[OMX_GEQ_PARAM_BAND21], values[OMX_GEQ_PARAM_BAND22], values[OMX_GEQ_PARAM_BAND23], values[OMX_GEQ_PARAM_BAND24], values[OMX_GEQ_PARAM_BAND25], values[OMX_GEQ_PARAM_BAND26], values[OMX_GEQ_PARAM_BAND27], values[OMX_GEQ_PARAM_BAND28], values[OMX_GEQ_PARAM_BAND29], values[OMX_GEQ_PARAM_BAND30], values[OMX_GEQ_PARAM_BAND31]}, d);
}

/** A finished design, applied on the audio thread: it stays in force until the values stop asking for one. */
static inline void omx_geq_core_adopt(OmxGeqCore *c, const OmxGeqDesign *d, int bypass) {
  omx_geq_instance_apply(&c->inst, bypass, d);
  c->designed_off = 1;
}

/** The block's parameters (declaration order) and the host's bypass, each to its resolve() argument. */
static inline void omx_geq_core_resolve(OmxGeqCore *c, const float *values, int bypass) {
  /* a design applied and still asked for: resolve would redesign it away, so the bypass is all that moves (an apply
   * of a refused design only engages) */
  if (c->designed_off && omx_geq_core_wants_design(c, values)) {
    static const OmxGeqDesign none;
    omx_geq_instance_apply(&c->inst, bypass, &none);
    return;
  }
  c->designed_off = 0;
  omx_geq_instance_resolve(&c->inst, bypass,
                                  /* band */ (const float[OMX_GEQ_BANDS]){values[OMX_GEQ_PARAM_BAND01], values[OMX_GEQ_PARAM_BAND02], values[OMX_GEQ_PARAM_BAND03], values[OMX_GEQ_PARAM_BAND04], values[OMX_GEQ_PARAM_BAND05], values[OMX_GEQ_PARAM_BAND06], values[OMX_GEQ_PARAM_BAND07], values[OMX_GEQ_PARAM_BAND08], values[OMX_GEQ_PARAM_BAND09], values[OMX_GEQ_PARAM_BAND10], values[OMX_GEQ_PARAM_BAND11], values[OMX_GEQ_PARAM_BAND12], values[OMX_GEQ_PARAM_BAND13], values[OMX_GEQ_PARAM_BAND14], values[OMX_GEQ_PARAM_BAND15], values[OMX_GEQ_PARAM_BAND16], values[OMX_GEQ_PARAM_BAND17], values[OMX_GEQ_PARAM_BAND18], values[OMX_GEQ_PARAM_BAND19], values[OMX_GEQ_PARAM_BAND20], values[OMX_GEQ_PARAM_BAND21], values[OMX_GEQ_PARAM_BAND22], values[OMX_GEQ_PARAM_BAND23], values[OMX_GEQ_PARAM_BAND24], values[OMX_GEQ_PARAM_BAND25], values[OMX_GEQ_PARAM_BAND26], values[OMX_GEQ_PARAM_BAND27], values[OMX_GEQ_PARAM_BAND28], values[OMX_GEQ_PARAM_BAND29], values[OMX_GEQ_PARAM_BAND30], values[OMX_GEQ_PARAM_BAND31]});
}

/** The latency the kernel adds, in samples. */
static inline uint32_t omx_geq_core_latency(const OmxGeqCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(OMX_GEQ_INSTANCE_LATENCY_FRAMES));
}

/** One block, stereo; the outputs may alias the inputs. */
static inline void omx_geq_core_run(OmxGeqCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  omx_geq_instance_run(&c->inst, in_l, in_r, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx_plugin_face.h): the same functions, untyped. */
static inline int omx_geq_core_init_v(void *c, uint32_t rate) { return omx_geq_core_init((OmxGeqCore *)c, rate); }
static inline void omx_geq_core_resolve_v(void *c, const float *values, int bypass) {
  omx_geq_core_resolve((OmxGeqCore *)c, values, bypass);
}
static inline uint32_t omx_geq_core_latency_v(const void *c) { return omx_geq_core_latency((const OmxGeqCore *)c); }
static inline void omx_geq_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_geq_core_run((OmxGeqCore *)c, in_l, in_r, out_l, out_r, frames);
}
static inline int omx_geq_core_wants_design_v(const void *c, const float *values) {
  return omx_geq_core_wants_design((const OmxGeqCore *)c, values);
}
static inline int omx_geq_core_design_v(const void *c, const float *values, void *d) {
  return omx_geq_core_design((const OmxGeqCore *)c, values, (OmxGeqDesign *)d);
}
static inline void omx_geq_core_adopt_v(void *c, const void *d, int bypass) {
  omx_geq_core_adopt((OmxGeqCore *)c, (const OmxGeqDesign *)d, bypass);
}

static const struct omx_face_core OMX_GEQ_CORE = {sizeof(OmxGeqCore), omx_geq_core_init_v, omx_geq_core_resolve_v,
                                                   omx_geq_core_latency_v, omx_geq_core_run_v,
                                                   NULL,
                                                   sizeof(OmxGeqDesign), omx_geq_core_wants_design_v,
                                                   omx_geq_core_design_v, omx_geq_core_adopt_v};

#endif /* OMX_GEQ_CORE_H */
