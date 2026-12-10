// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_face_design.h -- the design a core makes OFF the audio thread, shared by both generated faces
 * (lib/omx_clap_face.c, lib/omx_lv2_face.c). A core that declares one (struct omx_face_core's design_size, the
 * graphic EQ's true mode: two 31 x 31 solves, ~60 us a call, a CONTROL-thread step in omx-dsp) is designed here:
 *
 *   audio  omx_face_design_audio()  after the resolve: adopt a finished design, then ask for one when the values
 *                                    want one and differ from the values last asked; 1 = wake the designer
 *   other  omx_face_design_work()   the designer (CLAP: on_main_thread after host->request_callback; LV2: the
 *                                    worker's work()): one design from the asked values, then READY
 *
 * One request is in flight at a time; the hand-over is a single atomic state word, so neither thread waits or
 * allocates. A host that never runs the designer leaves the request ASKED and the core keeps resolving: the
 * values' resolve() answer (the graphic EQ: standard), the honest absence. A design is adopted only while the
 * values still want one, and a value that moved while one was in flight asks again once it is adopted.
 */
#ifndef OMX_FACE_DESIGN_H
#define OMX_FACE_DESIGN_H

#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#include "omx_plugin_face.h"

/** Where the one request stands. */
enum { OMX_FACE_DESIGN_IDLE, OMX_FACE_DESIGN_ASKED, OMX_FACE_DESIGN_DESIGNING, OMX_FACE_DESIGN_READY };

/** One instance's request: `asked` and `values` are `count` floats each, `design` the core's design_size bytes,
 * all owned by the face's allocation. */
struct omx_face_design {
  _Atomic int state;
  int ok;           /* the designer's answer: 1 designed, 0 refused (written before READY) */
  int asked_valid;  /* `asked` holds the values of the last request (audio thread) */
  uint32_t count;   /* the declared parameters a design reads */
  float *asked;     /* the values of the last request (audio thread) */
  float *values;    /* the request: written by the audio thread before ASKED, read by the designer */
  void *design;     /* the answer: written by the designer before READY, read by the audio thread */
};

/**
 * Forget every request: a fresh core holds no design, so the next block asks again.
 * @pre No designer runs (activate, instantiate: the designer's own thread, or none started).
 * @thread main
 */
static inline void omx_face_design_clear(struct omx_face_design *d) {
  atomic_store_explicit(&d->state, OMX_FACE_DESIGN_IDLE, memory_order_release);
  d->asked_valid = 0;
}

/**
 * The audio thread's share, after the block's resolve: adopt a finished design the values still want, then ask
 * for one when they want one and it is not the one last asked.
 * @param d The request.
 * @param c The core's vtable; a core with no design is never asked.
 * @param core The core.
 * @param values The block's values, the declared ones first.
 * @param bypass The block's bypass, handed to adopt().
 * @return 1 when a request was just made: the caller wakes the designer (request_callback, schedule_work).
 * @post A design is adopted only when ok and still wanted; a request is ASKED only from IDLE.
 * @thread audio
 */
static inline int omx_face_design_audio(struct omx_face_design *d, const struct omx_face_core *c, void *core,
                                        const float *values, int bypass) {
  if (!c->design_size) return 0;
  const int wants = c->wants_design(core, values);
  int st = atomic_load_explicit(&d->state, memory_order_acquire);
  if (st == OMX_FACE_DESIGN_READY) {
    if (wants && d->ok) c->adopt(core, d->design, bypass);
    atomic_store_explicit(&d->state, OMX_FACE_DESIGN_IDLE, memory_order_relaxed);
    st = OMX_FACE_DESIGN_IDLE;
  }
  if (!wants) {
    d->asked_valid = 0; /* the values left the design: coming back asks afresh */
    return 0;
  }
  if (st != OMX_FACE_DESIGN_IDLE) return 0;
  if (d->asked_valid && memcmp(d->asked, values, d->count * sizeof(float)) == 0) return 0;
  memcpy(d->asked, values, d->count * sizeof(float));
  memcpy(d->values, values, d->count * sizeof(float));
  d->asked_valid = 1;
  atomic_store_explicit(&d->state, OMX_FACE_DESIGN_ASKED, memory_order_release);
  return 1;
}

/**
 * The designer's share: answer the request in flight, if any. Reads the core's rate only, so it runs beside the
 * audio thread's blocks.
 * @param d The request.
 * @param c The core's vtable.
 * @param core The core (const: the design reads, never writes, it).
 * @return 1 when a design was made (READY), 0 when nothing was asked.
 * @thread main (CLAP on_main_thread) or the LV2 worker
 */
static inline int omx_face_design_work(struct omx_face_design *d, const struct omx_face_core *c, const void *core) {
  if (!c->design_size) return 0;
  int asked = OMX_FACE_DESIGN_ASKED;
  if (!atomic_compare_exchange_strong_explicit(&d->state, &asked, OMX_FACE_DESIGN_DESIGNING, memory_order_acquire,
                                               memory_order_relaxed))
    return 0;
  d->ok = c->design(core, d->values, d->design);
  atomic_store_explicit(&d->state, OMX_FACE_DESIGN_READY, memory_order_release);
  return 1;
}

#endif /* OMX_FACE_DESIGN_H */
