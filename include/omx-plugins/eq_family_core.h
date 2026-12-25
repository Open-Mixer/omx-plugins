// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx-plugins/eq_family_core.h — the binding of every variant of plugins/omx-eq to omx-dsp's eq
 * instance face, ONE header for every band count: the ONE place both faces of each variant reach the DSP. It
 * holds no DSP of its own: it hands the declared parameter values, by name, to omx-dsp's instance face
 * (<omx-dsp/fx/eq_instance.h>) and runs it. The instance is plain inline state: nothing is allocated,
 * locked or called into the system, in process or at activate.
 *
 * The variants differ in their band count only (tools/variants.mjs), so this header is written once over
 * OMX_EQ_INSTANCE_BANDS, the count each variant's generated parameter header defines from omx-contract.
 * A variant's own core header (plugins/<variant>/omx_<variant>_core.h) includes it, never a face directly.
 *
 * Contract:
 *   PRE  the including variant header has included its generated parameter header (which defines
 *        OMX_EQ_INSTANCE_BANDS) and defined OMX_EQ_FAMILY_PARAM(sym), its parameter id of `sym`;
 *        refused by #error otherwise.
 *   PRE  one variant per translation unit: the band count is a compile-time constant of the instance face
 *        (the variant header refuses a second one by #error).
 *   PRE  the per-band parameters lie band by band, each band's together in declaration order (tools/variants.mjs):
 *        checked below for band 1's order and the stride, and by the variant header for its last band.
 *   init     PRE `c` points to an OmxEqFamilyCore's storage. POST every state word zero but `rate`; answers the
 *            instance face's own answer (1: the rate is taken; 0: refused, the caller must not run it).
 *   resolve  PRE `values` holds the variant's every parameter, in declaration order. POST the instance face was
 *            resolved with each argument from the parameter its contract control names, per band in band order,
 *            with the same conversions a per-variant binding makes (lrintf to int for a choice or switch).
 *   latency  POST the samples the instance adds, as the face reports them.
 *   run      PRE `frames` frames in each buffer; the outputs may alias the inputs. POST the face ran them.
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-eq/omx-eq.decl.json and
 * the face's resolve() prototype: each argument takes the parameter whose contract control it names.
 */
#ifndef OMX_EQ_FAMILY_CORE_H
#define OMX_EQ_FAMILY_CORE_H

#ifndef OMX_EQ_FAMILY_PARAM
#error "omx-plugins/eq_family_core.h: include a variant's core header (<variant>_core.h), which names its parameters"
#endif
#ifndef OMX_EQ_INSTANCE_BANDS
#error "omx-plugins/eq_family_core.h: the variant's generated parameter header comes first (it defines OMX_EQ_INSTANCE_BANDS)"
#endif

#include <math.h>
#include <stdint.h>
#include <string.h>

#include <omx-plugins/face.h>

#include <omx-dsp/fx/eq_instance.h>

/** The distance between two bands' parameters, and band `b`'s (from 0) parameter id of the per-band `sym`. */
#define OMX_EQ_FAMILY_BAND_STRIDE (OMX_EQ_FAMILY_PARAM(B2_TYPE) - OMX_EQ_FAMILY_PARAM(B1_TYPE))
#define OMX_EQ_FAMILY_BAND(b, sym) (OMX_EQ_FAMILY_PARAM(B1_##sym) + (b) * OMX_EQ_FAMILY_BAND_STRIDE)

_Static_assert(OMX_EQ_FAMILY_BAND_STRIDE == 5, "a band's parameters lie together, band by band (tools/variants.mjs)");
_Static_assert(OMX_EQ_FAMILY_PARAM(B1_FREQ) == OMX_EQ_FAMILY_PARAM(B1_TYPE) + 1, "band 1's freq parameter is where the declaration orders it");
_Static_assert(OMX_EQ_FAMILY_PARAM(B1_GAIN) == OMX_EQ_FAMILY_PARAM(B1_TYPE) + 2, "band 1's gain parameter is where the declaration orders it");
_Static_assert(OMX_EQ_FAMILY_PARAM(B1_Q) == OMX_EQ_FAMILY_PARAM(B1_TYPE) + 3, "band 1's q parameter is where the declaration orders it");
_Static_assert(OMX_EQ_FAMILY_PARAM(B1_ON) == OMX_EQ_FAMILY_PARAM(B1_TYPE) + 4, "band 1's band_on parameter is where the declaration orders it");

/** The kernel's state and what a block runs with. */
typedef struct {
  uint32_t rate;
  OmxEqInstance inst;
} OmxEqFamilyCore;

/** A fresh instance at `rate`: every state word zero. 1 when the kernel takes the rate, 0 when it refuses
 * it (the instance is then the identity: the caller must not run it). */
static inline int omx_eq_family_core_init(OmxEqFamilyCore *c, uint32_t rate) {
  memset(c, 0, sizeof *c);
  c->rate = rate;
  return omx_eq_instance_init(&c->inst, (float)rate);
}

/** The block's parameters (declaration order) and the host's bypass, each to its resolve() argument; a per-band
 * argument gathers its parameter of every band, in band order. */
static inline void omx_eq_family_core_resolve(OmxEqFamilyCore *c, const float *values, int bypass) {
  int a_band_type[OMX_EQ_INSTANCE_BANDS];
  float a_freq[OMX_EQ_INSTANCE_BANDS];
  float a_gain[OMX_EQ_INSTANCE_BANDS];
  float a_q[OMX_EQ_INSTANCE_BANDS];
  int a_band_on[OMX_EQ_INSTANCE_BANDS];
  for (uint32_t b = 0; b < OMX_EQ_INSTANCE_BANDS; b++) {
    a_band_type[b] = (int)lrintf(values[OMX_EQ_FAMILY_BAND(b, TYPE)]);
    a_freq[b] = values[OMX_EQ_FAMILY_BAND(b, FREQ)];
    a_gain[b] = values[OMX_EQ_FAMILY_BAND(b, GAIN)];
    a_q[b] = values[OMX_EQ_FAMILY_BAND(b, Q)];
    a_band_on[b] = (int)lrintf(values[OMX_EQ_FAMILY_BAND(b, ON)]);
  }
  omx_eq_instance_resolve(&c->inst, bypass,
                                  /* hpf_on */ (int)lrintf(values[OMX_EQ_FAMILY_PARAM(HPF_ON)]),
                                  /* hpf_freq */ values[OMX_EQ_FAMILY_PARAM(HPF_FREQ)],
                                  /* hpf_slope */ (int)lrintf(values[OMX_EQ_FAMILY_PARAM(HPF_SLOPE)]),
                                  /* lpf_on */ (int)lrintf(values[OMX_EQ_FAMILY_PARAM(LPF_ON)]),
                                  /* lpf_freq */ values[OMX_EQ_FAMILY_PARAM(LPF_FREQ)],
                                  /* lpf_slope */ (int)lrintf(values[OMX_EQ_FAMILY_PARAM(LPF_SLOPE)]),
                                  /* band_type */ a_band_type,
                                  /* freq */ a_freq,
                                  /* gain */ a_gain,
                                  /* q */ a_q,
                                  /* band_on */ a_band_on);
}

/** The latency the kernel adds, in samples. */
static inline uint32_t omx_eq_family_core_latency(const OmxEqFamilyCore *c) {
  (void)c;
  return (uint32_t)lrintf((float)(omx_eq_instance_latency(&c->inst)));
}

/** One block, stereo; the outputs may alias the inputs. */
static inline void omx_eq_family_core_run(OmxEqFamilyCore *c, const float *in_l, const float *in_r, float *out_l,
                                         float *out_r, uint32_t frames) {
  omx_eq_instance_run(&c->inst, in_l, in_r, out_l, out_r, frames);
}

/* The core behind the vtable the shared faces call (include/omx-plugins/face.h): the same functions, untyped. */
static inline int omx_eq_family_core_init_v(void *c, uint32_t rate) { return omx_eq_family_core_init((OmxEqFamilyCore *)c, rate); }
static inline void omx_eq_family_core_resolve_v(void *c, const float *values, int bypass) {
  omx_eq_family_core_resolve((OmxEqFamilyCore *)c, values, bypass);
}
static inline uint32_t omx_eq_family_core_latency_v(const void *c) { return omx_eq_family_core_latency((const OmxEqFamilyCore *)c); }
static inline void omx_eq_family_core_run_v(void *c, const float *key, const float *in_l, const float *in_r, float *out_l,
                                           float *out_r, uint32_t frames) {
  (void)key;
  omx_eq_family_core_run((OmxEqFamilyCore *)c, in_l, in_r, out_l, out_r, frames);
}

static const struct omx_face_core OMX_EQ_FAMILY_CORE = {sizeof(OmxEqFamilyCore), omx_eq_family_core_init_v, omx_eq_family_core_resolve_v,
                                                   omx_eq_family_core_latency_v, omx_eq_family_core_run_v,
                                                   omx_face_no_meter};

#endif /* OMX_EQ_FAMILY_CORE_H */
