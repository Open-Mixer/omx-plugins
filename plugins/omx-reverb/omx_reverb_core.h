// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_reverb_core.h — omx-reverb's binding to omx-dsp's reverb kernel: the ONE place both faces
 * (omx_reverb_clap.c, omx_reverb_lv2.c) reach the DSP. It holds no DSP of its own: it hands the
 * declared parameter values, by name, to omx-dsp's instance face (<omxdsp/fx/omx_reverb_instance.h>)
 * and runs it. The instance is plain inline state: nothing is allocated, locked or called into the
 * system, in process or at activate.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-reverb/omx-reverb.decl.json and
 * the face's resolve() prototype: each argument takes the parameter whose contract control it names.
 */
#ifndef OMX_REVERB_CORE_H
#define OMX_REVERB_CORE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* The generated table FIRST: its guard is omx-dsp's own, so the instance header reads this table. */
#include "omx_reverb_params.h"
#include "omx_plugin_face.h"

#include <omxdsp/fx/omx_reverb_instance.h>

/** The kernel's state and what a block runs with. */
typedef struct {
  uint32_t rate;
  OmxReverbInstance inst;
} OmxReverbCore;

/** A fresh instance at `rate`: every state word zero. 1 when the kernel takes the rate, 0 when it refuses
 * it (the instance is then the identity: the caller must not run it). */
static inline int omx_reverb_core_init(OmxReverbCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  return omx_reverb_instance_init(&c->inst, (float)rate);
}

/** The block's parameters (declaration order) and the host's bypass, each to its resolve() argument. */
static inline void omx_reverb_core_resolve(OmxReverbCore *c, const float *values, int bypass) {
  omx_reverb_instance_resolve(&c->inst, bypass,
                                  /* plate_mod_depth */ values[OMX_REVERB_PARAM_PLATE_MOD_DEPTH],
                                  /* mix */ values[OMX_REVERB_PARAM_MIX],
                                  /* size */ values[OMX_REVERB_PARAM_SIZE],
                                  /* damping */ values[OMX_REVERB_PARAM_DAMPING],
                                  /* width */ values[OMX_REVERB_PARAM_WIDTH],
                                  /* predelay */ values[OMX_REVERB_PARAM_PREDELAY],
                                  /* lowcut */ values[OMX_REVERB_PARAM_LOWCUT],
                                  /* highcut */ values[OMX_REVERB_PARAM_HIGHCUT],
                                  /* reverse */ values[OMX_REVERB_PARAM_REVERSE],
                                  /* hold */ values[OMX_REVERB_PARAM_HOLD],
                                  /* release */ values[OMX_REVERB_PARAM_RELEASE],
                                  /* gate_threshold */ values[OMX_REVERB_PARAM_GATE_THRESHOLD],
                                  /* algorithm */ (int)lrintf(values[OMX_REVERB_PARAM_ALGORITHM]),
                                  /* early_db */ values[OMX_REVERB_PARAM_EARLY_DB],
                                  /* tail_db */ values[OMX_REVERB_PARAM_TAIL_DB],
                                  /* early_size_pct */ values[OMX_REVERB_PARAM_EARLY_SIZE_PCT],
                                  /* duck_db */ values[OMX_REVERB_PARAM_DUCK_DB],
                                  /* duck_threshold_db */ values[OMX_REVERB_PARAM_DUCK_THRESHOLD_DB],
                                  /* duck_release_ms */ values[OMX_REVERB_PARAM_DUCK_RELEASE_MS],
                                  /* wet_deess */ (int)lrintf(values[OMX_REVERB_PARAM_WET_DEESS]),
                                  /* deess_freq_hz */ values[OMX_REVERB_PARAM_DEESS_FREQ_HZ],
                                  /* deess_threshold_db */ values[OMX_REVERB_PARAM_DEESS_THRESHOLD_DB]);
}

/** The latency the kernel adds, in samples. */
static inline uint32_t omx_reverb_core_latency(const OmxReverbCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(OMX_REVERB_INSTANCE_LATENCY_FRAMES));
}

/** One block, stereo; the outputs may alias the inputs. */
static inline void omx_reverb_core_run(OmxReverbCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  omx_reverb_instance_run(&c->inst, in_l, in_r, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx_plugin_face.h): the same functions, untyped. */
static inline int omx_reverb_core_init_v(void *c, uint32_t rate) { return omx_reverb_core_init((OmxReverbCore *)c, rate); }
static inline void omx_reverb_core_resolve_v(void *c, const float *values, int bypass) {
  omx_reverb_core_resolve((OmxReverbCore *)c, values, bypass);
}
static inline uint32_t omx_reverb_core_latency_v(const void *c) { return omx_reverb_core_latency((const OmxReverbCore *)c); }
static inline void omx_reverb_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_reverb_core_run((OmxReverbCore *)c, in_l, in_r, out_l, out_r, frames);
}

static const struct omx_face_core OMX_REVERB_CORE = {sizeof(OmxReverbCore), omx_reverb_core_init_v, omx_reverb_core_resolve_v,
                                                   omx_reverb_core_latency_v, omx_reverb_core_run_v,
                                                   NULL, 0, NULL, NULL, NULL};

#endif /* OMX_REVERB_CORE_H */
