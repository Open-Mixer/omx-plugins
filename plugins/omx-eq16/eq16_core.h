// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * eq16_core.h — omx-eq16's binding to omx-dsp's eq instance face: plugins/omx-eq's ONE family core
 * (include/omx-plugins/eq_family_core.h) at this variant's band count, OMX_EQ_INSTANCE_BANDS, which its generated
 * parameter header takes from omx-contract. The names below are this variant's API (its faces', and the installed
 * header's): each is the family's.
 *
 * Contract: PRE no other variant of plugins/omx-eq in this translation unit (refused by #error). POST the family
 * core reads this variant's parameters, and its last band is where the family's layout puts it (checked below).
 *
 * GENERATED — DO NOT EDIT BY HAND. Produced by tools/gen.mjs from plugins/omx-eq/omx-eq.decl.json.
 */
#ifndef OMX_PLUGINS_EQ16_CORE_H
#define OMX_PLUGINS_EQ16_CORE_H

#ifdef OMX_PLUGINS_EQ_FAMILY_CORE_H
#error "eq16_core.h: one variant of plugins/omx-eq per translation unit (the band count is the face's compile-time constant)"
#endif

/* The generated table FIRST: its guard is omx-dsp's own, so the instance header reads this table. */
#include "eq16_params.h"

#define OMX_EQ_FAMILY_PARAM(sym) OMX_EQ16_PARAM_##sym
#include <omx-plugins/eq_family_core.h>

_Static_assert(16 == OMX_EQ_INSTANCE_BANDS, "the declaration names one parameter of each per-band control per band of the face");
_Static_assert(OMX_EQ16_PARAM_B16_TYPE == OMX_EQ_FAMILY_BAND(OMX_EQ_INSTANCE_BANDS - 1, TYPE), "the last band's band_type parameter is where the family's layout puts it");
_Static_assert(OMX_EQ16_PARAM_B16_FREQ == OMX_EQ_FAMILY_BAND(OMX_EQ_INSTANCE_BANDS - 1, FREQ), "the last band's freq parameter is where the family's layout puts it");
_Static_assert(OMX_EQ16_PARAM_B16_GAIN == OMX_EQ_FAMILY_BAND(OMX_EQ_INSTANCE_BANDS - 1, GAIN), "the last band's gain parameter is where the family's layout puts it");
_Static_assert(OMX_EQ16_PARAM_B16_Q == OMX_EQ_FAMILY_BAND(OMX_EQ_INSTANCE_BANDS - 1, Q), "the last band's q parameter is where the family's layout puts it");
_Static_assert(OMX_EQ16_PARAM_B16_ON == OMX_EQ_FAMILY_BAND(OMX_EQ_INSTANCE_BANDS - 1, ON), "the last band's band_on parameter is where the family's layout puts it");

typedef OmxEqFamilyCore OmxEq16Core;
#define omx_eq16_core_init omx_eq_family_core_init
#define omx_eq16_core_resolve omx_eq_family_core_resolve
#define omx_eq16_core_latency omx_eq_family_core_latency
#define omx_eq16_core_run omx_eq_family_core_run
#define omx_eq16_core_init_v omx_eq_family_core_init_v
#define omx_eq16_core_resolve_v omx_eq_family_core_resolve_v
#define omx_eq16_core_latency_v omx_eq_family_core_latency_v
#define omx_eq16_core_run_v omx_eq_family_core_run_v
#define OMX_EQ16_CORE OMX_EQ_FAMILY_CORE

#endif /* OMX_PLUGINS_EQ16_CORE_H */
