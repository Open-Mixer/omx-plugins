// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_hrp_clap.c -- the CLAP face of omx-hrp: lib/omx_live_clap_face.c over omx-dsp's live shell (omx_hrp_lv2.h),
 * the same shell and the same per-block order as the LV2 face (omx_hrp_lv2.c). The parameter table is
 * generated/hrp_face.h (tools/live-faces.mjs); this file only puts the shell behind the face's function pointers.
 */
#include <omx-plugins/live_clap_face.h>

#include <omx-dsp/analysis/hrp_lv2.h>

#include "hrp_face.h"

/* the inputs by id, in the table's order: the C names the generated symbols, so a reordered table is a compile error */
enum { HRP_BYPASS, HRP_FAMILY, HRP_AMOUNT, HRP_BANDS, HRP_MODE, HRP_INPUTS };
_Static_assert(HRP_INPUTS == OMX_HRP_FACE_INPUTS, "the CLAP face reads the generated inputs");
_Static_assert(HRP_MODE == OMX_HRP_FACE_MODE_PARAM, "mode is the generated mode parameter");
_Static_assert(OMX_HRP_FACE_SLOTS == OMX_HRP_LV2_MAX_BANDS, "the report has the shell's slots");

static size_t s_block_bytes(uint32_t rate) { return (size_t)omx_hrp_lv2_block_floats(rate) * sizeof(float); }
static int s_init(void *c, uint32_t rate, void *block) { return omx_hrp_lv2_init_block((OmxHrpLv2 *)c, rate, (float *)block); }
static void s_restart(void *c) { omx_hrp_lv2_restart((OmxHrpLv2 *)c); }
/** The face's `clear`. PRE: none (`c` is the face's core). POST: none (the shell's own). @thread audio */
static void s_clear(void *c) { omx_hrp_lv2_clear((OmxHrpLv2 *)c); }
static void s_set_mode(void *c, float word) { omx_hrp_lv2_set_mode((OmxHrpLv2 *)c, word); }
static void s_run(void *c, const float *in, float *out, uint32_t n) { omx_hrp_lv2_run((OmxHrpLv2 *)c, in, out, n); }

/* the LV2 face's test, word for word: a pass is due when the shell wants this ask and none is in flight */
static int s_due(void *c, const float *v, void *ask) {
  const OmxHrpLv2Ask a = omx_hrp_lv2_ask_of(v[HRP_BYPASS], v[HRP_FAMILY], v[HRP_AMOUNT], v[HRP_BANDS]);
  if (!omx_hrp_lv2_wants((OmxHrpLv2 *)c, &a) || omx_hrp_lv2_in_flight((OmxHrpLv2 *)c)) return 0;
  *(OmxHrpLv2Ask *)ask = a;
  return 1;
}

static void s_mark_asked(void *c) { omx_hrp_lv2_mark_asked((OmxHrpLv2 *)c); }
static void s_answer(void *c, const void *ask, void *set) {
  omx_hrp_lv2_answer((OmxHrpLv2 *)c, (const OmxHrpLv2Ask *)ask, (OmxHrpLv2Set *)set);
}
static void s_adopt(void *c, const void *set) { omx_hrp_lv2_adopt((OmxHrpLv2 *)c, (const OmxHrpLv2Set *)set); }
static void s_mark_answered(void *c) { omx_hrp_lv2_mark_answered((OmxHrpLv2 *)c); }
static OmxBandReport s_report(const void *c, uint32_t k) { return omx_hrp_lv2_report((const OmxHrpLv2 *)c, k); }
static int s_analysing(const void *c) { return omx_hrp_lv2_analysing((const OmxHrpLv2 *)c); }

static const struct omx_live_shell G_SHELL = {
    .core_size = sizeof(OmxHrpLv2), .ask_size = sizeof(OmxHrpLv2Ask), .set_size = sizeof(OmxHrpLv2Set),
    .block_bytes = s_block_bytes, .init = s_init, .restart = s_restart, .clear = s_clear, .set_mode = s_set_mode,
    .run = s_run, .due = s_due, .mark_asked = s_mark_asked, .answer = s_answer, .adopt = s_adopt,
    .mark_answered = s_mark_answered, .report = s_report, .analysing = s_analysing,
};

static const char *G_FEATURES[] = {OMX_HRP_FACE_CLAP_FEATURES, NULL};

static const struct omx_live_face G_FACE = {OMX_LIVE_FACE_TABLES(HRP), .features = G_FEATURES, .shell = &G_SHELL};

static const struct omx_live_clap G_CLAP = OMX_LIVE_CLAP(&G_FACE, G_FEATURES, OMX_HRP_FACE_CLAP_ID, OMX_HRP_FACE_NAME,
                                                         OMX_HRP_FACE_VENDOR, OMX_HRP_FACE_URL, OMX_HRP_FACE_VERSION,
                                                         OMX_HRP_FACE_DESCRIPTION);

static const void *e_factory(const char *id) { return omx_live_clap_factory(&G_CLAP, id); }

/* The entry by name, for a host that links the plugin statically and opens it by id without dlopen. */
const clap_plugin_entry_t omx_clap_entry_hrp = {CLAP_VERSION_INIT, omx_live_clap_init, omx_live_clap_deinit, e_factory};

#ifndef OMX_CLAP_STATIC
/* A standalone .clap for a foreign host: the same entry under CLAP's exported name. */
CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, omx_live_clap_init, omx_live_clap_deinit, e_factory};
#endif
