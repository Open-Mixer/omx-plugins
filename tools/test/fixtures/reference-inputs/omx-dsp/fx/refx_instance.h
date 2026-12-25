// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/* A test fixture (tools/test/reference-inputs-test.mjs), never compiled: the instance face of a referenced kernel in
 * the shape tools/instance-face.mjs reads (docs/reference-inputs.md), one target leg and OMX_REFX_INSTANCE_REFS
 * reference legs, its count a define of definitions.h one hop away. Not a kernel. */
#define OMX_REFX_INSTANCE_REFS OMX_REFX_REFS

typedef struct {
  float sr;
} OmxRefxInstance;

static inline int omx_refx_instance_init(OmxRefxInstance *s, float sr) {
  s->sr = sr;
  return 1;
}
static inline void omx_refx_instance_resolve(OmxRefxInstance *s, int bypass, float depth_db) {
  (void)s, (void)bypass, (void)depth_db;
}
static inline void omx_refx_instance_run(OmxRefxInstance *s, const float *in, const float *const *refs, uint32_t k,
                                         float *out, uint32_t n) {
  (void)s, (void)in, (void)refs, (void)k, (void)out, (void)n;
}
static inline uint32_t omx_refx_instance_latency(const OmxRefxInstance *s) { return s ? 0u : 0u; }
