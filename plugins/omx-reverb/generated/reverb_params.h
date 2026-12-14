// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#ifndef OMX_PLUGINS_REVERB_PARAMS_H
#define OMX_PLUGINS_REVERB_PARAMS_H
/*
 * GENERATED — DO NOT EDIT BY HAND.
 * Produced by tools/gen.mjs from plugins/omx-reverb/omx-reverb.decl.json.
 * Regenerate: `make -C plugins/omx-reverb gen`, then commit the result. Order is append-only.
 * The include guard is its installed path, <omx-plugins/reverb_params.h> (omx-contract docs/naming.md); this
 * table is the one the kernel's instance header reads.
 */
#include <stddef.h>

#include <omx_resource_hints.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>
#include <omx-plugins/param.h>

enum {
  OMX_REVERB_PARAM_PLATE_MOD_DEPTH = 0,
  OMX_REVERB_PARAM_MIX = 1,
  OMX_REVERB_PARAM_SIZE = 2,
  OMX_REVERB_PARAM_DAMPING = 3,
  OMX_REVERB_PARAM_WIDTH = 4,
  OMX_REVERB_PARAM_PREDELAY = 5,
  OMX_REVERB_PARAM_LOWCUT = 6,
  OMX_REVERB_PARAM_HIGHCUT = 7,
  OMX_REVERB_PARAM_REVERSE = 8,
  OMX_REVERB_PARAM_HOLD = 9,
  OMX_REVERB_PARAM_RELEASE = 10,
  OMX_REVERB_PARAM_GATE_THRESHOLD = 11,
  OMX_REVERB_PARAM_ALGORITHM = 12,
  OMX_REVERB_PARAM_EARLY_DB = 13,
  OMX_REVERB_PARAM_TAIL_DB = 14,
  OMX_REVERB_PARAM_EARLY_SIZE_PCT = 15,
  OMX_REVERB_PARAM_DUCK_DB = 16,
  OMX_REVERB_PARAM_DUCK_THRESHOLD_DB = 17,
  OMX_REVERB_PARAM_DUCK_RELEASE_MS = 18,
  OMX_REVERB_PARAM_WET_DEESS = 19,
  OMX_REVERB_PARAM_DEESS_FREQ_HZ = 20,
  OMX_REVERB_PARAM_DEESS_THRESHOLD_DB = 21,
  OMX_REVERB_PARAM_COUNT = 22
};

static const omx_plugin_param OMX_REVERB_PARAMS[OMX_REVERB_PARAM_COUNT] = {
  { "plateModDepth", "Plate Mod Depth", "%", 0.0f, 400.0f, 100.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "mix", "Mix", "", 0.0f, 1.0f, 0.3f, 0u },
  { "size", "Size", "", 0.0f, 1.0f, 0.7f, 0u },
  { "damping", "Damping", "", 0.0f, 1.0f, 0.5f, 0u },
  { "width", "Width", "", 0.0f, 1.0f, 1.0f, 0u },
  { "predelay", "Predelay", "ms", 0.0f, 100.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "lowcut", "Lowcut", "Hz", 0.0f, 20000.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "highcut", "Highcut", "Hz", 0.0f, 20000.0f, 20000.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "reverse", "Reverse", "ms", 50.0f, 500.0f, 300.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "hold", "Hold", "ms", 10.0f, 2000.0f, 120.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "release", "Release", "ms", 1.0f, 500.0f, 20.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "gateThreshold", "Gate Threshold", "dBFS", -80.0f, 0.0f, -40.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "algorithm", "Algorithm", "", 0.0f, 4.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
  { "earlyDb", "Early", "dB", -60.0f, 0.0f, -60.0f, 0u },
  { "tailDb", "Tail", "dB", -60.0f, 0.0f, 0.0f, 0u },
  { "earlySizePct", "Early Size", "%", 0.0f, 100.0f, 50.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "duckDb", "Duck", "dB", -24.0f, 0.0f, 0.0f, 0u },
  { "duckThresholdDb", "Duck Threshold", "dB", -60.0f, 0.0f, -30.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "duckReleaseMs", "Duck Release", "ms", 20.0f, 2000.0f, 250.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "wetDeess", "Wet De-ess", "", 0.0f, 1.0f, 0.0f, OMX_PLUGIN_PARAM_TOGGLE },
  { "deessFreqHz", "De-ess Freq", "Hz", 2000.0f, 16000.0f, 7000.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "deessThresholdDb", "De-ess Threshold", "dB", -60.0f, 0.0f, -30.0f, 0u },
};

/* Each parameter's CLAP module (clap_param_info.module): its descriptor control's group as a module path, "" for a
 * plugin with no descriptor. */
static const char *const OMX_REVERB_PARAM_MODULES[OMX_REVERB_PARAM_COUNT] = {
  "Plate",
  "Reverb",
  "Reverb",
  "Reverb",
  "Reverb",
  "Reverb",
  "Reverb",
  "Reverb",
  "Reverse",
  "Gated",
  "Gated",
  "Gated",
  "Reverb",
  "Early",
  "Early",
  "Early",
  "Duck",
  "Duck",
  "Duck",
  "De-ess",
  "De-ess",
  "De-ess",
};

/* Each parameter's value texts, one per whole step from its min: a choice's labels (OMX_PLUGIN_PARAM_CHOICE), what the
 * CLAP face answers to value_to_text and the LV2 face lists as scale points; NULL for a travel and a toggle. */
static const char *const OMX_REVERB_PARAM_ALGORITHM_LABELS[] = { "Room", "Plate", "Hall", "Reverse", "Gated" };
static const char *const *const OMX_REVERB_PARAM_LABELS[OMX_REVERB_PARAM_COUNT] = {
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  OMX_REVERB_PARAM_ALGORITHM_LABELS,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
};

/* One macro per declared bound: what a C face reads where a constant is needed. */
#define OMX_REVERB_PARAM_PLATE_MOD_DEPTH_MIN 0.0f
#define OMX_REVERB_PARAM_PLATE_MOD_DEPTH_MAX 400.0f
#define OMX_REVERB_PARAM_PLATE_MOD_DEPTH_DEFAULT 100.0f
#define OMX_REVERB_PARAM_MIX_MIN 0.0f
#define OMX_REVERB_PARAM_MIX_MAX 1.0f
#define OMX_REVERB_PARAM_MIX_DEFAULT 0.3f
#define OMX_REVERB_PARAM_SIZE_MIN 0.0f
#define OMX_REVERB_PARAM_SIZE_MAX 1.0f
#define OMX_REVERB_PARAM_SIZE_DEFAULT 0.7f
#define OMX_REVERB_PARAM_DAMPING_MIN 0.0f
#define OMX_REVERB_PARAM_DAMPING_MAX 1.0f
#define OMX_REVERB_PARAM_DAMPING_DEFAULT 0.5f
#define OMX_REVERB_PARAM_WIDTH_MIN 0.0f
#define OMX_REVERB_PARAM_WIDTH_MAX 1.0f
#define OMX_REVERB_PARAM_WIDTH_DEFAULT 1.0f
#define OMX_REVERB_PARAM_PREDELAY_MIN 0.0f
#define OMX_REVERB_PARAM_PREDELAY_MAX 100.0f
#define OMX_REVERB_PARAM_PREDELAY_DEFAULT 0.0f
#define OMX_REVERB_PARAM_LOWCUT_MIN 0.0f
#define OMX_REVERB_PARAM_LOWCUT_MAX 20000.0f
#define OMX_REVERB_PARAM_LOWCUT_DEFAULT 0.0f
#define OMX_REVERB_PARAM_HIGHCUT_MIN 0.0f
#define OMX_REVERB_PARAM_HIGHCUT_MAX 20000.0f
#define OMX_REVERB_PARAM_HIGHCUT_DEFAULT 20000.0f
#define OMX_REVERB_PARAM_REVERSE_MIN 50.0f
#define OMX_REVERB_PARAM_REVERSE_MAX 500.0f
#define OMX_REVERB_PARAM_REVERSE_DEFAULT 300.0f
#define OMX_REVERB_PARAM_HOLD_MIN 10.0f
#define OMX_REVERB_PARAM_HOLD_MAX 2000.0f
#define OMX_REVERB_PARAM_HOLD_DEFAULT 120.0f
#define OMX_REVERB_PARAM_RELEASE_MIN 1.0f
#define OMX_REVERB_PARAM_RELEASE_MAX 500.0f
#define OMX_REVERB_PARAM_RELEASE_DEFAULT 20.0f
#define OMX_REVERB_PARAM_GATE_THRESHOLD_MIN -80.0f
#define OMX_REVERB_PARAM_GATE_THRESHOLD_MAX 0.0f
#define OMX_REVERB_PARAM_GATE_THRESHOLD_DEFAULT -40.0f
#define OMX_REVERB_PARAM_ALGORITHM_MIN 0.0f
#define OMX_REVERB_PARAM_ALGORITHM_MAX 4.0f
#define OMX_REVERB_PARAM_ALGORITHM_DEFAULT 0.0f
#define OMX_REVERB_PARAM_EARLY_DB_MIN -60.0f
#define OMX_REVERB_PARAM_EARLY_DB_MAX 0.0f
#define OMX_REVERB_PARAM_EARLY_DB_DEFAULT -60.0f
#define OMX_REVERB_PARAM_TAIL_DB_MIN -60.0f
#define OMX_REVERB_PARAM_TAIL_DB_MAX 0.0f
#define OMX_REVERB_PARAM_TAIL_DB_DEFAULT 0.0f
#define OMX_REVERB_PARAM_EARLY_SIZE_PCT_MIN 0.0f
#define OMX_REVERB_PARAM_EARLY_SIZE_PCT_MAX 100.0f
#define OMX_REVERB_PARAM_EARLY_SIZE_PCT_DEFAULT 50.0f
#define OMX_REVERB_PARAM_DUCK_DB_MIN -24.0f
#define OMX_REVERB_PARAM_DUCK_DB_MAX 0.0f
#define OMX_REVERB_PARAM_DUCK_DB_DEFAULT 0.0f
#define OMX_REVERB_PARAM_DUCK_THRESHOLD_DB_MIN -60.0f
#define OMX_REVERB_PARAM_DUCK_THRESHOLD_DB_MAX 0.0f
#define OMX_REVERB_PARAM_DUCK_THRESHOLD_DB_DEFAULT -30.0f
#define OMX_REVERB_PARAM_DUCK_RELEASE_MS_MIN 20.0f
#define OMX_REVERB_PARAM_DUCK_RELEASE_MS_MAX 2000.0f
#define OMX_REVERB_PARAM_DUCK_RELEASE_MS_DEFAULT 250.0f
#define OMX_REVERB_PARAM_WET_DEESS_MIN 0.0f
#define OMX_REVERB_PARAM_WET_DEESS_MAX 1.0f
#define OMX_REVERB_PARAM_WET_DEESS_DEFAULT 0.0f
#define OMX_REVERB_PARAM_DEESS_FREQ_HZ_MIN 2000.0f
#define OMX_REVERB_PARAM_DEESS_FREQ_HZ_MAX 16000.0f
#define OMX_REVERB_PARAM_DEESS_FREQ_HZ_DEFAULT 7000.0f
#define OMX_REVERB_PARAM_DEESS_THRESHOLD_DB_MIN -60.0f
#define OMX_REVERB_PARAM_DEESS_THRESHOLD_DB_MAX 0.0f
#define OMX_REVERB_PARAM_DEESS_THRESHOLD_DB_DEFAULT -30.0f

/* The identity every face publishes. */
#define OMX_REVERB_NAME "omx reverb"
#define OMX_REVERB_VENDOR "openmixer"
#define OMX_REVERB_URL "https://github.com/Open-Mixer/omx-plugins"
#define OMX_REVERB_VERSION "0.22.7"
#define OMX_REVERB_DESCRIPTION "The console's reverb: room, plate, hall, reverse and gated algorithms with pre-delay, size, damping, width and low and high cuts, mixed with the dry signal; the early reflections and the tail set apart, the wet ducked under the dry and de-essed in its band."
#define OMX_REVERB_CLAP_ID "org.openmixer.reverb"
#define OMX_REVERB_CLAP_FEATURES "audio-effect", "reverb", "stereo"
#define OMX_REVERB_LV2_URI "urn:openmixer:reverb"
/* org.openmixer.declaration/1: the declaration's plain description and the digest of its parameters. */
#define OMX_REVERB_DECL_SOURCE "omx reverb: Plate Mod Depth 0 to 400 %, Mix 0 to 1, Size 0 to 1, Damping 0 to 1, Width 0 to 1, Predelay 0 to 100 ms, Lowcut 0 to 20000 Hz, Highcut 0 to 20000 Hz, Reverse 50 to 500 ms, Hold 10 to 2000 ms, Release 1 to 500 ms, Gate Threshold -80 to 0 dBFS, Algorithm 0 to 4, Early -60 to 0 dB, Tail -60 to 0 dB, Early Size 0 to 100 %, Duck -24 to 0 dB, Duck Threshold -60 to 0 dB, Duck Release 20 to 2000 ms, Wet De-ess 0 to 1, De-ess Freq 2000 to 16000 Hz, De-ess Threshold -60 to 0 dB"
#define OMX_REVERB_DECL_DIGEST "18c7c2fbff43a42b771c09b03dda58cf73eeadc3207ac480a098089ad79edc36"

/* org.openmixer.param-contract/1 (tools/param-contract.mjs): each parameter's unit, scale and step, in
 * id order; the host's bypass, CLAP id OMX_PLUGIN_FACE_BYPASS_CLAP_ID (contract/plugin-face.json), is the face's. */
#define OMX_REVERB_PARAM_CONTRACT_VERSION 4u
#define OMX_REVERB_PARAM_CONTRACT_FINGERPRINT "d85b13c28ed4208b4ad01794a442b94c22348978d48ce66c18a935f5fb658735"
static const struct omx_param_contract_row OMX_REVERB_PARAM_CONTRACT[OMX_REVERB_PARAM_COUNT] = {
  { 14u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* plateModDepth pc */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* mix none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* size none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* damping none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* width none */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* predelay ms */
  { 16u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* lowcut hz */
  { 16u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* highcut hz */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* reverse ms */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* hold ms */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* release ms */
  { 256u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* gateThreshold dbfs */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* algorithm none */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* earlyDb db */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* tailDb db */
  { 14u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* earlySizePct pc */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* duckDb db */
  { 13u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* duckThresholdDb db */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* duckReleaseMs ms */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* wetDeess none */
  { 16u, OMX_CLAP_SCALE_LOG, 1.0 }, /* deessFreqHz hz */
  { 13u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* deessThresholdDb db */
};

/* org.openmixer.resource-hints.draft/0 (omx-contract RESOURCE_HINTS, tools/resource-hints.mjs): the hints the
 * declaration's "resourceHints" states. A hint it leaves out has its bit of `declared` clear: unknown, never zero. */
static const omx_resource_hints_t OMX_REVERB_RESOURCE_HINTS = {
  .declared = OMX_RESOURCE_HINT_THREADS_SPAWNED | OMX_RESOURCE_HINT_STREAMS_FROM_DISK | OMX_RESOURCE_HINT_OPENS_SOCKETS,
  .threads_spawned = 0u,
  .streams_from_disk = false,
  .opens_sockets = false,
};

/* org.openmixer.panel-description/1 (tools/panel-description.mjs): the declaration's panel as the rows
 * include/omx-plugins/panel_description.h serves, parameter ids the declaration's. Family reverb. */
#define OMX_REVERB_PANEL_FINGERPRINT "a4274963586025125dc2e469eb0805db51bd4eae0572f04f7e2c279a4c4c9b0c"
static const struct omx_panel_section_row OMX_REVERB_PANEL_SECTIONS[] = {
  { "reverb", "fx.reverb.section.reverb", "Reverb" },
  { "reverse", "fx.reverb.section.reverse", "Reverse" },
  { "gated", "fx.reverb.section.gated", "Gated" },
  { "plate", "fx.reverb.section.plate", "Plate" },
  { "early", "fx.reverb.section.early", "Early" },
  { "duck", "fx.reverb.section.duck", "Duck" },
  { "deess", "fx.reverb.section.deess", "De-ess" },
};
static const struct omx_panel_control_row OMX_REVERB_PANEL_CONTROLS[] = {
  { 12u, 0u, OMX_CLAP_WIDGET_AUTO, "fx.reverb.algorithm", "Algorithm", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 2u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.size", "Size", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 3u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.damping", "Damping", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 5u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.predelay", "Predelay", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 4u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.width", "Width", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 1u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.mix", "Mix", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 6u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.lowcut", "Lowcut", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 7u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.highcut", "Highcut", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 8u, 1u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.reverse", "Reverse", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 9u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.hold", "Hold", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 10u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.release", "Release", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 11u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.gate_threshold", "Gate Threshold", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 0u, 3u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.plate_mod_depth", "Plate Mod Depth", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 13u, 4u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.early_db", "Early", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 14u, 4u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.tail_db", "Tail", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 15u, 4u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.early_size_pct", "Early Size", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 16u, 5u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.duck_db", "Duck", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 17u, 5u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.duck_threshold_db", "Duck Threshold", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 18u, 5u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.duck_release_ms", "Duck Release", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 19u, 6u, OMX_CLAP_WIDGET_SWITCH, "fx.reverb.wet_deess", "Wet De-ess", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 20u, 6u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.deess_freq_hz", "De-ess Freq", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 21u, 6u, OMX_CLAP_WIDGET_KNOB, "fx.reverb.deess_threshold_db", "De-ess Threshold", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
};
static const struct omx_panel_role_row OMX_REVERB_PANEL_ROLES[] = {
  { "size", 0u, 2u },
  { "algorithm", 0u, 12u },
  { "predelay", 0u, 5u },
  { "damping", 0u, 3u },
  { "width", 0u, 4u },
  { "low_cut", 0u, 6u },
  { "high_cut", 0u, 7u },
  { "mix", 0u, 1u },
};
static const struct omx_panel_display_row OMX_REVERB_PANEL_DISPLAYS[] = {
  { OMX_CLAP_DISPLAY_TIME_RESPONSE, 0u, OMX_CLAP_DISPLAY_FROM_FAMILY, { OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID }, 0u, OMX_CLAP_PANEL_INVALID_ID, 0.0, "fx.reverb.display.time_response", "Reverb" },
};
static const struct omx_panel_default_row OMX_REVERB_PANEL_DEFAULTS[] = {
  { OMX_CLAP_PLACEMENT_RETURN, 1u, 1 },
};
/* clap.remote-controls/2: the pages of the page rule over the sections, every control's id in its slot; a face blanks the
 * slot of a control its governing values hide (lib/omx_clap_face.c). */
static const struct omx_panel_page_row OMX_REVERB_PANEL_PAGES[] = {
  { "Easy", "Easy", { 2u, 3u, 1u, 12u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Reverb", "Reverb", { 5u, 4u, 6u, 7u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Reverse", "Reverse", { 8u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Gated", "Gated", { 9u, 10u, 11u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Plate", "Plate", { 0u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Early", "Early", { 13u, 14u, 15u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Duck", "Duck", { 16u, 17u, 18u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "De-ess", "De-ess", { 19u, 20u, 21u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
};
#define OMX_REVERB_PANEL_PAGE_COUNT 8u
static const struct omx_panel_rows OMX_REVERB_PANEL = {
  OMX_REVERB_PANEL_FINGERPRINT, OMX_CLAP_FAMILY_REVERB,
  OMX_REVERB_PANEL_SECTIONS, 7u,
  OMX_REVERB_PANEL_CONTROLS, 22u,
  OMX_REVERB_PANEL_ROLES, 8u,
  OMX_REVERB_PANEL_DISPLAYS, 1u,
  OMX_REVERB_PANEL_DEFAULTS, 1u,
};

/* LV2 port indices (tools/gen.mjs lv2Ports): enabled and latency at omx-contract's permanent indices, the tempo's control,
 * the meters' outputs, the audio ports, then parameter i at FIRST_PARAM + i. */
#define OMX_REVERB_LV2_PORT_ENABLED 0u
#define OMX_REVERB_LV2_PORT_LATENCY 1u
#define OMX_REVERB_LV2_PORT_IN_L 2u
#define OMX_REVERB_LV2_PORT_IN_R 3u
#define OMX_REVERB_LV2_PORT_OUT_L 4u
#define OMX_REVERB_LV2_PORT_OUT_R 5u
#define OMX_REVERB_LV2_PORT_FIRST_PARAM 6u
/* The meters' output control ports, one per channel in the order their values are published, from here on. */
#define OMX_REVERB_LV2_PORT_FIRST_METER 28u
#define OMX_REVERB_LV2_PORT_COUNT 28u

#endif /* OMX_PLUGINS_REVERB_PARAMS_H */
