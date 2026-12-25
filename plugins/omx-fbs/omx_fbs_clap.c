// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_fbs_clap.c -- the CLAP face of omx-fbs: lib/omx_live_clap_face.c over omx-dsp's live shell (omx_fbs_lv2.h),
 * the same shell and the same per-block order as the LV2 face (omx_fbs_lv2.c). The parameter table is
 * generated/fbs_face.h (tools/live-faces.mjs); this file only puts the shell behind the face's function pointers.
 */
#include <omx-plugins/live_clap_face.h>

#include <string.h>

#include <omx-contract/check.h>
#include <omx-dsp/analysis/fbs_lv2.h>

#include "fbs_face.h"

/* the inputs by id, in the table's order: the C names the generated symbols, so a reordered table is a compile error */
enum { FBS_MODE, FBS_POOL, FBS_HOLD, FBS_BANDS, FBS_MERGE, FBS_COOLDOWN, FBS_INPUTS };
_Static_assert(FBS_INPUTS == OMX_FBS_FACE_INPUTS, "the CLAP face reads the generated inputs");
_Static_assert(FBS_MODE == OMX_FBS_FACE_MODE_PARAM, "mode is the generated mode parameter");
_Static_assert(OMX_FBS_FACE_SLOTS == OMX_FBS_LV2_SLOTS, "the report has the shell's slots");

static size_t s_block_bytes(uint32_t rate) { return omx_fbs_lv2_block_bytes(rate); }
static int s_init(void *c, uint32_t rate, void *block) { return omx_fbs_lv2_init_block((OmxFbsLv2 *)c, rate, block); }
static void s_restart(void *c) { omx_fbs_lv2_restart((OmxFbsLv2 *)c); }
/** The live cascade's history alone, as omx_fbs_lv2_restart clears it; the bands stay in place.
 * PRE: `c` is this shell's core. POST: every section's state is zero. @thread audio */
static void s_clear(void *c) {
  OmxFbsLv2 *s = (OmxFbsLv2 *)c;
  OMXC_RT_PRE(s);
  memset(s->live.state, 0, sizeof s->live.state);
  OMXC_RT_POST(s->live.state[0][0] == 0.0f);
}
static void s_set_mode(void *c, float word) { omx_fbs_lv2_set_mode((OmxFbsLv2 *)c, word); }
static void s_run(void *c, const float *in, float *out, uint32_t n) { omx_fbs_lv2_run((OmxFbsLv2 *)c, in, out, n); }

/* the LV2 face's test, word for word: a pass is due on the shell's hop and none is in flight; the notch Q is the
 * detector's own (OMX_FBS_DEFAULT_NOTCH_Q), no control */
static int s_due(void *c, const float *v, void *ask) {
  if (!omx_fbs_lv2_due((OmxFbsLv2 *)c) || omx_fbs_lv2_in_flight((OmxFbsLv2 *)c)) return 0;
  *(OmxFbsLv2Ask *)ask = omx_fbs_lv2_ask_of(v[FBS_POOL], v[FBS_HOLD], v[FBS_BANDS], (float)OMX_FBS_DEFAULT_NOTCH_Q,
                                            v[FBS_MERGE], v[FBS_COOLDOWN]);
  return 1;
}

static void s_mark_asked(void *c) { omx_fbs_lv2_mark_asked((OmxFbsLv2 *)c); }
static void s_answer(void *c, const void *ask, void *set) {
  omx_fbs_lv2_answer((OmxFbsLv2 *)c, (const OmxFbsLv2Ask *)ask, (OmxFbsLv2Set *)set);
}
static void s_adopt(void *c, const void *set) { omx_fbs_lv2_adopt((OmxFbsLv2 *)c, (const OmxFbsLv2Set *)set); }
static void s_mark_answered(void *c) { omx_fbs_lv2_mark_answered((OmxFbsLv2 *)c); }
static OmxBandReport s_report(const void *c, uint32_t k) { return omx_fbs_lv2_report((const OmxFbsLv2 *)c, k); }
static int s_analysing(const void *c) { return omx_fbs_lv2_analysing((const OmxFbsLv2 *)c); }

static const struct omx_live_shell G_SHELL = {
    .core_size = sizeof(OmxFbsLv2), .ask_size = sizeof(OmxFbsLv2Ask), .set_size = sizeof(OmxFbsLv2Set),
    .block_bytes = s_block_bytes, .init = s_init, .restart = s_restart, .clear = s_clear, .set_mode = s_set_mode,
    .run = s_run, .due = s_due, .mark_asked = s_mark_asked, .answer = s_answer, .adopt = s_adopt,
    .mark_answered = s_mark_answered, .report = s_report, .analysing = s_analysing,
};

static const char *G_FEATURES[] = {OMX_FBS_FACE_CLAP_FEATURES, NULL};

static const struct omx_live_face G_FACE = {OMX_LIVE_FACE_TABLES(FBS), .features = G_FEATURES, .shell = &G_SHELL};

static const struct omx_live_clap G_CLAP = OMX_LIVE_CLAP(&G_FACE, G_FEATURES, OMX_FBS_FACE_CLAP_ID, OMX_FBS_FACE_NAME,
                                                         OMX_FBS_FACE_VENDOR, OMX_FBS_FACE_URL, OMX_FBS_FACE_VERSION,
                                                         OMX_FBS_FACE_DESCRIPTION);

static const void *e_factory(const char *id) { return omx_live_clap_factory(&G_CLAP, id); }

/* The entry by name, for a host that links the plugin statically and opens it by id without dlopen. */
const clap_plugin_entry_t omx_clap_entry_fbs = {CLAP_VERSION_INIT, omx_live_clap_init, omx_live_clap_deinit, e_factory};

#ifndef OMX_CLAP_STATIC
/* A standalone .clap for a foreign host: the same entry under CLAP's exported name. */
CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, omx_live_clap_init, omx_live_clap_deinit, e_factory};
#endif
