// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_align_core.h — omx-align's binding to its chain of omx-dsp instance faces, Input alignment > Output delay: the ONE
 * place both faces (omx_align_clap.c, omx_align_lv2.c) reach the DSP. It holds no DSP of its
 * own: it copies in to out once, then runs each element's face in place on out, in the run order: the
 * reorderable elements sorted by (position, declared index), the others in their declared slots
 * (docs/chain-order-positions.md), sorted again only when a position changes. No table of orders.
 * Each element's parameters go, by name, to its own face's resolve(); its switch off, or the host's
 * bypass, is that face's bypass. The latency is the sum of the elements'. Plain inline state: nothing
 * is allocated, locked or called into the system, in process or at activate.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-align/omx-align.decl.json and
 * each face's resolve() prototype.
 */
#ifndef OMX_ALIGN_CORE_H
#define OMX_ALIGN_CORE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* The generated table FIRST, then the faces. */
#include "omx_align_params.h"
#include "omx_plugin_face.h"

#include <omxdsp/fx/omx_align_instance.h>
#include <omxdsp/fx/omx_idelay_instance.h>

/* The elements, in declared order. */
enum { OMX_ALIGN_CHAIN_0_align = 0, OMX_ALIGN_CHAIN_1_idelay = 1, OMX_ALIGN_CHAIN_LENGTH = 2 };

/** Each element's state. */
typedef struct {
  uint32_t rate;
  OmxAlignInstance align;
  OmxIdelayInstance idelay;
} OmxAlignCore;

/** A fresh chain at `rate`: every state word zero, each face bound to the rate. 1 when every element's
 * kernel takes the rate, 0 when any refuses it (the caller must not run the chain). */
static inline int omx_align_core_init(OmxAlignCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  int ok = 1;
  ok &= omx_align_instance_init(&c->align, (float)rate) != 0;
  ok &= omx_idelay_instance_init(&c->idelay, (float)rate) != 0;
  return ok;
}

/** The block's parameters (declaration order) and the host's bypass, each element's to its own face. */
static inline void omx_align_core_resolve(OmxAlignCore *c, const float *values, int bypass) {
  omx_align_instance_resolve(&c->align, bypass || values[OMX_ALIGN_PARAM_ALIGN_ON] < 0.5f,
                                  /* input_align_delay */ values[OMX_ALIGN_PARAM_ALIGN_INPUT_ALIGN_DELAY]);
  omx_idelay_instance_resolve(&c->idelay, bypass || values[OMX_ALIGN_PARAM_IDELAY_ON] < 0.5f,
                                  /* output_delay */ values[OMX_ALIGN_PARAM_IDELAY_OUTPUT_DELAY]);
}

/** The latency the chain adds, in samples: the sum of its elements'. */
static inline uint32_t omx_align_core_latency(const OmxAlignCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(omx_align_instance_latency(&c->align)) + (float)(omx_idelay_instance_latency(&c->idelay)));
}

/** One element over the block, in place on out. */
static inline void omx_align_core_element(OmxAlignCore *c, uint32_t e, const float *key, float *out_l, float *out_r,
                                            uint32_t frames) {
  (void)key;
  switch (e) {
  case OMX_ALIGN_CHAIN_0_align:
    omx_align_instance_run(&c->align, out_l, out_r, out_l, out_r, frames);
    return;
  case OMX_ALIGN_CHAIN_1_idelay:
    omx_idelay_instance_run(&c->idelay, out_l, out_r, out_l, out_r, frames);
    return;
  }
}

/** One block, stereo: in to out once (they may alias), then
 * each element in the chosen order. */
static inline void omx_align_core_run(OmxAlignCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  if (!in_l || !in_r || !out_l || !out_r || frames == 0u) return;
  if (out_l != in_l) memmove(out_l, in_l, (size_t)frames * sizeof(float));
  if (out_r != in_r) memmove(out_r, in_r, (size_t)frames * sizeof(float));
  const float *key = NULL;
  for (uint32_t k = 0; k < OMX_ALIGN_CHAIN_LENGTH; k++) omx_align_core_element(c, k, key, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx_plugin_face.h): the same functions, untyped. */
static inline int omx_align_core_init_v(void *c, uint32_t rate) { return omx_align_core_init((OmxAlignCore *)c, rate); }
static inline void omx_align_core_resolve_v(void *c, const float *values, int bypass) {
  omx_align_core_resolve((OmxAlignCore *)c, values, bypass);
}
static inline uint32_t omx_align_core_latency_v(const void *c) { return omx_align_core_latency((const OmxAlignCore *)c); }
static inline void omx_align_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_align_core_run((OmxAlignCore *)c, in_l, in_r, out_l, out_r, frames);
}

static const struct omx_face_core OMX_ALIGN_CORE = {sizeof(OmxAlignCore), omx_align_core_init_v, omx_align_core_resolve_v,
                                                   omx_align_core_latency_v, omx_align_core_run_v,
                                                   NULL};

#endif /* OMX_ALIGN_CORE_H */
