// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#ifndef OMX_AMP_PARAMS_H
#define OMX_AMP_PARAMS_H
/*
 * GENERATED — DO NOT EDIT BY HAND.
 * Produced by tools/gen.mjs from plugins/omx-amp/omx-amp.decl.json.
 * Regenerate: `make -C plugins/omx-amp gen`, then commit the result. Order is append-only.
 * The include guard is omx-dsp's own <omx-dsp/params/amp_params.h>: included first, this
 * table is the one the kernel's instance header reads.
 */
#include <stddef.h>

#include <omx-plugins/resource_hints.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>
#include <omx-plugins/param.h>

enum {
  OMX_AMP_PARAM_GAIN_DB = 0,
  OMX_AMP_PARAM_BASS = 1,
  OMX_AMP_PARAM_MID = 2,
  OMX_AMP_PARAM_TREBLE = 3,
  OMX_AMP_PARAM_PRESENCE = 4,
  OMX_AMP_PARAM_SAG_PCT = 5,
  OMX_AMP_PARAM_MASTER_DB = 6,
  OMX_AMP_PARAM_CABINET = 7,
  OMX_AMP_PARAM_MIC_PCT = 8,
  OMX_AMP_PARAM_OUTPUT_DB = 9,
  OMX_AMP_PARAM_COUNT = 10
};

static const omx_plugin_param OMX_AMP_PARAMS[OMX_AMP_PARAM_COUNT] = {
  { "gainDb", "Gain", "dB", 0.0f, 48.0f, 18.0f, 0u },
  { "bass", "Bass", "", 0.0f, 10.0f, 5.0f, 0u },
  { "mid", "Mid", "", 0.0f, 10.0f, 5.0f, 0u },
  { "treble", "Treble", "", 0.0f, 10.0f, 5.0f, 0u },
  { "presence", "Presence", "", 0.0f, 10.0f, 5.0f, 0u },
  { "sagPct", "Sag", "%", 0.0f, 100.0f, 30.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "masterDb", "Master", "dB", 0.0f, 24.0f, 6.0f, 0u },
  { "cabinet", "Cabinet", "", 0.0f, 4.0f, 2.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
  { "micPct", "Mic", "%", 0.0f, 100.0f, 25.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "outputDb", "Output", "dB", -24.0f, 12.0f, 0.0f, 0u },
};

/* Each parameter's CLAP module (clap_param_info.module): its descriptor control's group as a module path, "" for a
 * plugin with no descriptor. */
static const char *const OMX_AMP_PARAM_MODULES[OMX_AMP_PARAM_COUNT] = {
  "Preamp",
  "Tone",
  "Tone",
  "Tone",
  "Tone",
  "Power amp",
  "Power amp",
  "Cabinet",
  "Cabinet",
  "Power amp",
};

/* Each parameter's value texts, one per whole step from its min: a choice's labels (OMX_PLUGIN_PARAM_CHOICE), what the
 * CLAP face answers to value_to_text and the LV2 face lists as scale points; NULL for a travel and a toggle. */
static const char *const OMX_AMP_PARAM_CABINET_LABELS[] = { "Off", "1x12 open", "2x12 closed", "4x12 closed", "1x15 bass" };
static const char *const *const OMX_AMP_PARAM_LABELS[OMX_AMP_PARAM_COUNT] = {
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  OMX_AMP_PARAM_CABINET_LABELS,
  NULL,
  NULL,
};

/* One macro per declared bound: what a C face reads where a constant is needed. */
#define OMX_AMP_PARAM_GAIN_DB_MIN 0.0f
#define OMX_AMP_PARAM_GAIN_DB_MAX 48.0f
#define OMX_AMP_PARAM_GAIN_DB_DEFAULT 18.0f
#define OMX_AMP_PARAM_BASS_MIN 0.0f
#define OMX_AMP_PARAM_BASS_MAX 10.0f
#define OMX_AMP_PARAM_BASS_DEFAULT 5.0f
#define OMX_AMP_PARAM_MID_MIN 0.0f
#define OMX_AMP_PARAM_MID_MAX 10.0f
#define OMX_AMP_PARAM_MID_DEFAULT 5.0f
#define OMX_AMP_PARAM_TREBLE_MIN 0.0f
#define OMX_AMP_PARAM_TREBLE_MAX 10.0f
#define OMX_AMP_PARAM_TREBLE_DEFAULT 5.0f
#define OMX_AMP_PARAM_PRESENCE_MIN 0.0f
#define OMX_AMP_PARAM_PRESENCE_MAX 10.0f
#define OMX_AMP_PARAM_PRESENCE_DEFAULT 5.0f
#define OMX_AMP_PARAM_SAG_PCT_MIN 0.0f
#define OMX_AMP_PARAM_SAG_PCT_MAX 100.0f
#define OMX_AMP_PARAM_SAG_PCT_DEFAULT 30.0f
#define OMX_AMP_PARAM_MASTER_DB_MIN 0.0f
#define OMX_AMP_PARAM_MASTER_DB_MAX 24.0f
#define OMX_AMP_PARAM_MASTER_DB_DEFAULT 6.0f
#define OMX_AMP_PARAM_CABINET_MIN 0.0f
#define OMX_AMP_PARAM_CABINET_MAX 4.0f
#define OMX_AMP_PARAM_CABINET_DEFAULT 2.0f
#define OMX_AMP_PARAM_MIC_PCT_MIN 0.0f
#define OMX_AMP_PARAM_MIC_PCT_MAX 100.0f
#define OMX_AMP_PARAM_MIC_PCT_DEFAULT 25.0f
#define OMX_AMP_PARAM_OUTPUT_DB_MIN -24.0f
#define OMX_AMP_PARAM_OUTPUT_DB_MAX 12.0f
#define OMX_AMP_PARAM_OUTPUT_DB_DEFAULT 0.0f

/* The identity every face publishes. */
#define OMX_AMP_NAME "omx amp"
#define OMX_AMP_VENDOR "openmixer"
#define OMX_AMP_URL "https://github.com/Open-Mixer/omx-plugins"
#define OMX_AMP_VERSION "0.1.0"
#define OMX_AMP_DESCRIPTION "A guitar amp and its cabinet: two preamp stages, a three-knob tone stack, presence, a power amp that sags under a hard note, and a built-in speaker cabinet with a movable mic."
#define OMX_AMP_CLAP_ID "org.openmixer.amp"
#define OMX_AMP_CLAP_FEATURES "audio-effect", "distortion", "stereo"
#define OMX_AMP_LV2_URI "urn:openmixer:amp"
/* org.openmixer.declaration/1: the declaration's plain description and the digest of its parameters. */
#define OMX_AMP_DECL_SOURCE "omx amp: Gain 0 to 48 dB, Bass 0 to 10, Mid 0 to 10, Treble 0 to 10, Presence 0 to 10, Sag 0 to 100 %, Master 0 to 24 dB, Cabinet 0 to 4, Mic 0 to 100 %, Output -24 to 12 dB"
#define OMX_AMP_DECL_DIGEST "afd1938ef4aabacd721553edcaa82ade8d760f54b6dab8754feb3e668016a130"

/* org.openmixer.param-contract/1 (tools/param-contract.mjs): each parameter's unit, scale and step, in
 * id order; the host's bypass, CLAP id OMX_PLUGIN_FACE_BYPASS_CLAP_ID (contract/plugin-face.json), is the face's. */
#define OMX_AMP_PARAM_CONTRACT_VERSION 1u
#define OMX_AMP_PARAM_CONTRACT_FINGERPRINT "c04312205fdcb319b22e4c12774fcc94fda2c1230112c10c45fde107212090c9"
static const struct omx_param_contract_row OMX_AMP_PARAM_CONTRACT[OMX_AMP_PARAM_COUNT] = {
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* gainDb db */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* bass none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* mid none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* treble none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* presence none */
  { 14u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* sagPct pc */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* masterDb db */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* cabinet none */
  { 14u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* micPct pc */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* outputDb db */
};

/* org.openmixer.resource-hints.draft/0 (RESOURCE_HINTS, tools/resource-hints.mjs): the hints the
 * declaration's "resourceHints" states. A hint it leaves out has its bit of `declared` clear: unknown, never zero. */
static const omx_resource_hints_t OMX_AMP_RESOURCE_HINTS = {
  .declared = OMX_RESOURCE_HINT_THREADS_SPAWNED | OMX_RESOURCE_HINT_STREAMS_FROM_DISK | OMX_RESOURCE_HINT_OPENS_SOCKETS,
  .threads_spawned = 0u,
  .streams_from_disk = false,
  .opens_sockets = false,
};

/* org.openmixer.panel-description/1 (tools/panel-description.mjs): the declaration's panel as the rows
 * include/omx-plugins/panel_description.h serves, parameter ids the declaration's. Family drive. */
#define OMX_AMP_PANEL_FINGERPRINT "c916cae191cab5ff103dfd2fb03b678c0b2864edcf7c65f1b460093e20b0bb09"
static const struct omx_panel_section_row OMX_AMP_PANEL_SECTIONS[] = {
  { "preamp", "fx.amp.section.preamp", "Preamp" },
  { "tone", "fx.amp.section.tone", "Tone" },
  { "power", "fx.amp.section.power", "Power amp" },
  { "cabinet", "fx.amp.section.cabinet", "Cabinet" },
};
static const struct omx_panel_control_row OMX_AMP_PANEL_CONTROLS[] = {
  { 0u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.amp.gain_db", "Gain", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 1u, 1u, OMX_CLAP_WIDGET_KNOB, "fx.amp.bass", "Bass", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 2u, 1u, OMX_CLAP_WIDGET_KNOB, "fx.amp.mid", "Mid", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 3u, 1u, OMX_CLAP_WIDGET_KNOB, "fx.amp.treble", "Treble", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 4u, 1u, OMX_CLAP_WIDGET_KNOB, "fx.amp.presence", "Presence", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 6u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.amp.master_db", "Master", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 5u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.amp.sag_pct", "Sag", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 9u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.amp.output_db", "Output", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 7u, 3u, OMX_CLAP_WIDGET_AUTO, "fx.amp.cabinet", "Cabinet", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 8u, 3u, OMX_CLAP_WIDGET_KNOB, "fx.amp.mic_pct", "Mic", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
};
static const struct omx_panel_role_row OMX_AMP_PANEL_ROLES[] = {
  { "drive", 0u, 0u },
  { "tone", 0u, 3u },
  { "model", 0u, 7u },
  { "output", 0u, 9u },
};
/* clap.remote-controls/2: the pages of the page rule over the sections, every control's id in its slot; a face blanks the
 * slot of a control its governing values hide (lib/omx_clap_face.c). */
static const struct omx_panel_page_row OMX_AMP_PANEL_PAGES[] = {
  { "Easy", "Easy", { 0u, 3u, 7u, 1u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Tone", "Tone", { 2u, 4u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Power amp", "Power amp", { 6u, 5u, 9u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Cabinet", "Cabinet", { 8u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
};
#define OMX_AMP_PANEL_PAGE_COUNT 4u
static const struct omx_panel_rows OMX_AMP_PANEL = {
  OMX_AMP_PANEL_FINGERPRINT, OMX_CLAP_FAMILY_DRIVE,
  OMX_AMP_PANEL_SECTIONS, 4u,
  OMX_AMP_PANEL_CONTROLS, 10u,
  OMX_AMP_PANEL_ROLES, 4u,
  NULL, 0u,
  NULL, 0u,
};

/* LV2 port indices (tools/gen.mjs lv2Ports): enabled and latency at omx-contract's permanent indices, the tempo's control,
 * the meters' outputs, the audio ports, then parameter i at FIRST_PARAM + i. */
#define OMX_AMP_LV2_PORT_ENABLED 0u
#define OMX_AMP_LV2_PORT_LATENCY 1u
#define OMX_AMP_LV2_PORT_IN_L 2u
#define OMX_AMP_LV2_PORT_IN_R 3u
#define OMX_AMP_LV2_PORT_OUT_L 4u
#define OMX_AMP_LV2_PORT_OUT_R 5u
#define OMX_AMP_LV2_PORT_FIRST_PARAM 6u
/* The meters' output control ports, one per channel in the order their values are published, from here on. */
#define OMX_AMP_LV2_PORT_FIRST_METER 16u
#define OMX_AMP_LV2_PORT_COUNT 16u

#endif /* OMX_AMP_PARAMS_H */
