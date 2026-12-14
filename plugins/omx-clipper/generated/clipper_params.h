// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#ifndef OMX_PLUGINS_CLIPPER_PARAMS_H
#define OMX_PLUGINS_CLIPPER_PARAMS_H
/*
 * GENERATED — DO NOT EDIT BY HAND.
 * Produced by tools/gen.mjs from plugins/omx-clipper/omx-clipper.decl.json.
 * Regenerate: `make -C plugins/omx-clipper gen`, then commit the result. Order is append-only.
 * The include guard is its installed path, <omx-plugins/clipper_params.h> (omx-contract docs/naming.md); this
 * table is the one the kernel's instance header reads.
 */
#include <stddef.h>

#include <omx_resource_hints.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>
#include <omx-plugins/param.h>

enum {
  OMX_CLIPPER_PARAM_DRIVE_DB = 0,
  OMX_CLIPPER_PARAM_CEILING_DB = 1,
  OMX_CLIPPER_PARAM_SOFTNESS_PCT = 2,
  OMX_CLIPPER_PARAM_COUNT = 3
};

static const omx_plugin_param OMX_CLIPPER_PARAMS[OMX_CLIPPER_PARAM_COUNT] = {
  { "driveDb", "Drive", "dB", 0.0f, 24.0f, 0.0f, 0u },
  { "ceilingDb", "Ceiling", "dB", -24.0f, 0.0f, 0.0f, 0u },
  { "softnessPct", "Softness", "%", 0.0f, 100.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER },
};

/* Each parameter's CLAP module (clap_param_info.module): its descriptor control's group as a module path, "" for a
 * plugin with no descriptor. */
static const char *const OMX_CLIPPER_PARAM_MODULES[OMX_CLIPPER_PARAM_COUNT] = {
  "Clipper",
  "Clipper",
  "Clipper",
};

/* Each parameter's value texts, one per whole step from its min: a choice's labels (OMX_PLUGIN_PARAM_CHOICE), what the
 * CLAP face answers to value_to_text and the LV2 face lists as scale points; NULL for a travel and a toggle. */

static const char *const *const OMX_CLIPPER_PARAM_LABELS[OMX_CLIPPER_PARAM_COUNT] = {
  NULL,
  NULL,
  NULL,
};

/* One macro per declared bound: what a C face reads where a constant is needed. */
#define OMX_CLIPPER_PARAM_DRIVE_DB_MIN 0.0f
#define OMX_CLIPPER_PARAM_DRIVE_DB_MAX 24.0f
#define OMX_CLIPPER_PARAM_DRIVE_DB_DEFAULT 0.0f
#define OMX_CLIPPER_PARAM_CEILING_DB_MIN -24.0f
#define OMX_CLIPPER_PARAM_CEILING_DB_MAX 0.0f
#define OMX_CLIPPER_PARAM_CEILING_DB_DEFAULT 0.0f
#define OMX_CLIPPER_PARAM_SOFTNESS_PCT_MIN 0.0f
#define OMX_CLIPPER_PARAM_SOFTNESS_PCT_MAX 100.0f
#define OMX_CLIPPER_PARAM_SOFTNESS_PCT_DEFAULT 0.0f

/* The identity every face publishes. */
#define OMX_CLIPPER_NAME "omx clipper"
#define OMX_CLIPPER_VENDOR "openmixer"
#define OMX_CLIPPER_URL "https://github.com/Open-Mixer/omx-plugins"
#define OMX_CLIPPER_VERSION "0.22.7"
#define OMX_CLIPPER_DESCRIPTION "Clips the peaks at a ceiling, with drive in front and an adjustable softness of the bend."
#define OMX_CLIPPER_CLAP_ID "org.openmixer.clipper"
#define OMX_CLIPPER_CLAP_FEATURES "audio-effect", "distortion", "stereo"
#define OMX_CLIPPER_LV2_URI "urn:openmixer:clipper"
/* org.openmixer.declaration/1: the declaration's plain description and the digest of its parameters. */
#define OMX_CLIPPER_DECL_SOURCE "omx clipper: Drive 0 to 24 dB, Ceiling -24 to 0 dB, Softness 0 to 100 %"
#define OMX_CLIPPER_DECL_DIGEST "a7792eb2482edd2816673afda2cd496625f1d3a401424bdcd7d46ba2886e68de"

/* org.openmixer.param-contract/1 (tools/param-contract.mjs): each parameter's unit, scale and step, in
 * id order; the host's bypass, CLAP id OMX_PLUGIN_FACE_BYPASS_CLAP_ID (contract/plugin-face.json), is the face's. */
#define OMX_CLIPPER_PARAM_CONTRACT_VERSION 2u
#define OMX_CLIPPER_PARAM_CONTRACT_FINGERPRINT "2ca379ddafa020c0e207a19f14c068e2fc66d63ca27faad5da176cbd84ccf43a"
static const struct omx_param_contract_row OMX_CLIPPER_PARAM_CONTRACT[OMX_CLIPPER_PARAM_COUNT] = {
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* driveDb db */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* ceilingDb db */
  { 14u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* softnessPct pc */
};

/* org.openmixer.resource-hints.draft/0 (omx-contract RESOURCE_HINTS, tools/resource-hints.mjs): the hints the
 * declaration's "resourceHints" states. A hint it leaves out has its bit of `declared` clear: unknown, never zero. */
static const omx_resource_hints_t OMX_CLIPPER_RESOURCE_HINTS = {
  .declared = OMX_RESOURCE_HINT_THREADS_SPAWNED | OMX_RESOURCE_HINT_STREAMS_FROM_DISK | OMX_RESOURCE_HINT_OPENS_SOCKETS,
  .threads_spawned = 0u,
  .streams_from_disk = false,
  .opens_sockets = false,
};

/* org.openmixer.panel-description/1 (tools/panel-description.mjs): the declaration's panel as the rows
 * include/omx-plugins/panel_description.h serves, parameter ids the declaration's. Family limiter. */
#define OMX_CLIPPER_PANEL_FINGERPRINT "b5b6699cf1f99c73f184f5120d051a365ebddafc1d008c6109c4231443035057"
static const struct omx_panel_section_row OMX_CLIPPER_PANEL_SECTIONS[] = {
  { "clipper", "fx.clipper.section.clipper", "Clipper" },
};
static const struct omx_panel_control_row OMX_CLIPPER_PANEL_CONTROLS[] = {
  { 0u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.clipper.drive_db", "Drive", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 1u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.clipper.ceiling_db", "Ceiling", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 2u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.clipper.softness_pct", "Softness", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
};
static const struct omx_panel_role_row OMX_CLIPPER_PANEL_ROLES[] = {
  { "ceiling", 0u, 1u },
};
/* clap.remote-controls/2: the pages of the page rule over the sections, every control's id in its slot; a face blanks the
 * slot of a control its governing values hide (lib/omx_clap_face.c). */
static const struct omx_panel_page_row OMX_CLIPPER_PANEL_PAGES[] = {
  { "Easy", "Easy", { 1u, 0u, 2u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
};
#define OMX_CLIPPER_PANEL_PAGE_COUNT 1u
static const struct omx_panel_rows OMX_CLIPPER_PANEL = {
  OMX_CLIPPER_PANEL_FINGERPRINT, OMX_CLAP_FAMILY_LIMITER,
  OMX_CLIPPER_PANEL_SECTIONS, 1u,
  OMX_CLIPPER_PANEL_CONTROLS, 3u,
  OMX_CLIPPER_PANEL_ROLES, 1u,
  NULL, 0u,
  NULL, 0u,
};

/* LV2 port indices (tools/gen.mjs lv2Ports): enabled and latency at omx-contract's permanent indices, the tempo's control,
 * the meters' outputs, the audio ports, then parameter i at FIRST_PARAM + i. */
#define OMX_CLIPPER_LV2_PORT_ENABLED 0u
#define OMX_CLIPPER_LV2_PORT_LATENCY 1u
#define OMX_CLIPPER_LV2_PORT_IN_L 2u
#define OMX_CLIPPER_LV2_PORT_IN_R 3u
#define OMX_CLIPPER_LV2_PORT_OUT_L 4u
#define OMX_CLIPPER_LV2_PORT_OUT_R 5u
#define OMX_CLIPPER_LV2_PORT_FIRST_PARAM 6u
/* The meters' output control ports, one per channel in the order their values are published, from here on. */
#define OMX_CLIPPER_LV2_PORT_FIRST_METER 9u
#define OMX_CLIPPER_LV2_PORT_COUNT 9u

#endif /* OMX_PLUGINS_CLIPPER_PARAMS_H */
