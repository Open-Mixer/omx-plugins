// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#ifndef OMX_DELAY_CHORUS_PARAMS_H
#define OMX_DELAY_CHORUS_PARAMS_H
/*
 * GENERATED — DO NOT EDIT BY HAND.
 * Produced by tools/gen.mjs from plugins/omx-delay-chorus/omx-delay-chorus.decl.json.
 * Regenerate: `make -C plugins/omx-delay-chorus gen`, then commit the result. Order is append-only.
 * The include guard is omx-dsp's own <omx-dsp/params/delay_chorus_params.h>: included first, this
 * table is the one the kernel's instance header reads.
 */
#include <stddef.h>

#include <omx-plugins/resource_hints.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>
#include <omx-plugins/param.h>

enum {
  OMX_DELAY_CHORUS_PARAM_DELAY_ON = 0,
  OMX_DELAY_CHORUS_PARAM_DELAY_TIME = 1,
  OMX_DELAY_CHORUS_PARAM_DELAY_FEEDBACK = 2,
  OMX_DELAY_CHORUS_PARAM_DELAY_TONE = 3,
  OMX_DELAY_CHORUS_PARAM_DELAY_MIX = 4,
  OMX_DELAY_CHORUS_PARAM_DELAY_PINGPONG = 5,
  OMX_DELAY_CHORUS_PARAM_DELAY_SYNC = 6,
  OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION = 7,
  OMX_DELAY_CHORUS_PARAM_DELAY_MODE = 8,
  OMX_DELAY_CHORUS_PARAM_CHORUS_ON = 9,
  OMX_DELAY_CHORUS_PARAM_CHORUS_RATE = 10,
  OMX_DELAY_CHORUS_PARAM_CHORUS_DEPTH = 11,
  OMX_DELAY_CHORUS_PARAM_CHORUS_VOICES = 12,
  OMX_DELAY_CHORUS_PARAM_CHORUS_SPREAD = 13,
  OMX_DELAY_CHORUS_PARAM_CHORUS_MIX = 14,
  OMX_DELAY_CHORUS_PARAM_COUNT = 15
};

static const omx_plugin_param OMX_DELAY_CHORUS_PARAMS[OMX_DELAY_CHORUS_PARAM_COUNT] = {
  { "delayOn", "Delay", "", 0.0f, 1.0f, 1.0f, OMX_PLUGIN_PARAM_TOGGLE },
  { "delayTime", "Delay Time", "ms", 0.0f, 2000.0f, 300.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "delayFeedback", "Delay Feedback", "", 0.0f, 0.99f, 0.3f, 0u },
  { "delayTone", "Delay Tone", "", 0.0f, 1.0f, 0.3f, 0u },
  { "delayMix", "Delay Mix", "", 0.0f, 1.0f, 0.3f, 0u },
  { "delayPingpong", "Ping-pong", "", 0.0f, 1.0f, 0.0f, OMX_PLUGIN_PARAM_TOGGLE },
  { "delaySync", "Sync", "", 0.0f, 1.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
  { "delayDivision", "Division", "", 0.0f, 17.0f, 6.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
  { "delayMode", "Mode", "", 0.0f, 2.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
  { "chorusOn", "Chorus", "", 0.0f, 1.0f, 1.0f, OMX_PLUGIN_PARAM_TOGGLE },
  { "chorusRate", "Chorus Rate", "Hz", 0.05f, 8.0f, 0.6f, 0u },
  { "chorusDepth", "Chorus Depth", "ms", 0.0f, 12.0f, 4.0f, 0u },
  { "chorusVoices", "Voices", "", 1.0f, 4.0f, 3.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "chorusSpread", "Spread", "", 0.0f, 0.5f, 0.0f, 0u },
  { "chorusMix", "Chorus Mix", "%", 0.0f, 100.0f, 35.0f, 0u },
};

/* Each parameter's CLAP module (clap_param_info.module): its descriptor control's group as a module path, "" for a
 * plugin with no descriptor. */
static const char *const OMX_DELAY_CHORUS_PARAM_MODULES[OMX_DELAY_CHORUS_PARAM_COUNT] = {
  "Delay",
  "Delay",
  "Delay",
  "Delay",
  "Delay",
  "Delay",
  "Tempo",
  "Tempo",
  "Delay",
  "Chorus",
  "Chorus",
  "Chorus",
  "Chorus",
  "Chorus",
  "Chorus",
};

/* Each parameter's value texts, one per whole step from its min: a choice's labels (OMX_PLUGIN_PARAM_CHOICE), what the
 * CLAP face answers to value_to_text and the LV2 face lists as scale points; NULL for a travel and a toggle. */
static const char *const OMX_DELAY_CHORUS_PARAM_DELAY_SYNC_LABELS[] = { "Free", "Tempo" };
static const char *const OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION_LABELS[] = { "1/1", "1/1 dotted", "1/1 triplet", "1/2", "1/2 dotted", "1/2 triplet", "1/4", "1/4 dotted", "1/4 triplet", "1/8", "1/8 dotted", "1/8 triplet", "1/16", "1/16 dotted", "1/16 triplet", "1/32", "1/32 dotted", "1/32 triplet" };
static const char *const OMX_DELAY_CHORUS_PARAM_DELAY_MODE_LABELS[] = { "Digital", "Tape", "Analog" };
static const char *const *const OMX_DELAY_CHORUS_PARAM_LABELS[OMX_DELAY_CHORUS_PARAM_COUNT] = {
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  OMX_DELAY_CHORUS_PARAM_DELAY_SYNC_LABELS,
  OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION_LABELS,
  OMX_DELAY_CHORUS_PARAM_DELAY_MODE_LABELS,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
};

/* One macro per declared bound: what a C face reads where a constant is needed. */
#define OMX_DELAY_CHORUS_PARAM_DELAY_ON_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_ON_MAX 1.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_ON_DEFAULT 1.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_TIME_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_TIME_MAX 2000.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_TIME_DEFAULT 300.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_FEEDBACK_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_FEEDBACK_MAX 0.99f
#define OMX_DELAY_CHORUS_PARAM_DELAY_FEEDBACK_DEFAULT 0.3f
#define OMX_DELAY_CHORUS_PARAM_DELAY_TONE_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_TONE_MAX 1.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_TONE_DEFAULT 0.3f
#define OMX_DELAY_CHORUS_PARAM_DELAY_MIX_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_MIX_MAX 1.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_MIX_DEFAULT 0.3f
#define OMX_DELAY_CHORUS_PARAM_DELAY_PINGPONG_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_PINGPONG_MAX 1.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_PINGPONG_DEFAULT 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_SYNC_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_SYNC_MAX 1.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_SYNC_DEFAULT 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION_MAX 17.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_DIVISION_DEFAULT 6.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_MODE_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_MODE_MAX 2.0f
#define OMX_DELAY_CHORUS_PARAM_DELAY_MODE_DEFAULT 0.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_ON_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_ON_MAX 1.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_ON_DEFAULT 1.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_RATE_MIN 0.05f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_RATE_MAX 8.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_RATE_DEFAULT 0.6f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_DEPTH_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_DEPTH_MAX 12.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_DEPTH_DEFAULT 4.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_VOICES_MIN 1.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_VOICES_MAX 4.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_VOICES_DEFAULT 3.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_SPREAD_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_SPREAD_MAX 0.5f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_SPREAD_DEFAULT 0.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_MIX_MIN 0.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_MIX_MAX 100.0f
#define OMX_DELAY_CHORUS_PARAM_CHORUS_MIX_DEFAULT 35.0f

/* The identity every face publishes. */
#define OMX_DELAY_CHORUS_NAME "omx delay-chorus"
#define OMX_DELAY_CHORUS_VENDOR "openmixer"
#define OMX_DELAY_CHORUS_URL "https://github.com/Open-Mixer/omx-plugins"
#define OMX_DELAY_CHORUS_VERSION "0.1.1"
#define OMX_DELAY_CHORUS_DESCRIPTION "A stereo delay into a stereo chorus in one slot, the X32/M32 Delay + Chorus: the repeats free or in time with the host's tempo, then the chorus over the whole, each with its own mix and switch."
#define OMX_DELAY_CHORUS_CLAP_ID "org.openmixer.delay-chorus"
#define OMX_DELAY_CHORUS_CLAP_FEATURES "audio-effect", "stereo"
#define OMX_DELAY_CHORUS_LV2_URI "urn:openmixer:delay-chorus"
/* org.openmixer.declaration/1: the declaration's plain description and the digest of its parameters. */
#define OMX_DELAY_CHORUS_DECL_SOURCE "omx delay-chorus: Delay 0 to 1, Delay Time 0 to 2000 ms, Delay Feedback 0 to 0.99, Delay Tone 0 to 1, Delay Mix 0 to 1, Ping-pong 0 to 1, Sync 0 to 1, Division 0 to 17, Mode 0 to 2, Chorus 0 to 1, Chorus Rate 0.05 to 8 Hz, Chorus Depth 0 to 12 ms, Voices 1 to 4, Spread 0 to 0.5, Chorus Mix 0 to 100 %"
#define OMX_DELAY_CHORUS_DECL_DIGEST "3d82466e15cab5ed5802d5b3d9391b9f321f5e1ad9f7b6efc5582b42a5d1bdbf"

/* org.openmixer.param-contract/1 (tools/param-contract.mjs): each parameter's unit, scale and step, in
 * id order; the host's bypass, CLAP id OMX_PLUGIN_FACE_BYPASS_CLAP_ID (contract/plugin-face.json), is the face's. */
#define OMX_DELAY_CHORUS_PARAM_CONTRACT_VERSION 1u
#define OMX_DELAY_CHORUS_PARAM_CONTRACT_FINGERPRINT "4f47ce5932ff7f31232144cb6ca1c92cb9e399b39688696e925cd9bdf0db351c"
static const struct omx_param_contract_row OMX_DELAY_CHORUS_PARAM_CONTRACT[OMX_DELAY_CHORUS_PARAM_COUNT] = {
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* delayOn none */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* delayTime ms */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* delayFeedback none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* delayTone none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* delayMix none */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* delayPingpong none */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* delaySync none */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* delayDivision none */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* delayMode none */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* chorusOn none */
  { 16u, OMX_CLAP_SCALE_LOG, 0.0 }, /* chorusRate hz */
  { 2u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* chorusDepth ms */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* chorusVoices none */
  { 0u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* chorusSpread none */
  { 14u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* chorusMix pc */
};

/* org.openmixer.resource-hints.draft/0 (RESOURCE_HINTS, tools/resource-hints.mjs): the hints the
 * declaration's "resourceHints" states. A hint it leaves out has its bit of `declared` clear: unknown, never zero. */
static const omx_resource_hints_t OMX_DELAY_CHORUS_RESOURCE_HINTS = {
  .declared = OMX_RESOURCE_HINT_THREADS_SPAWNED | OMX_RESOURCE_HINT_STREAMS_FROM_DISK | OMX_RESOURCE_HINT_OPENS_SOCKETS,
  .threads_spawned = 0u,
  .streams_from_disk = false,
  .opens_sockets = false,
};

/* org.openmixer.panel-description/1 (tools/panel-description.mjs): the declaration's panel as the rows
 * include/omx-plugins/panel_description.h serves, parameter ids the declaration's. Family delay. */
#define OMX_DELAY_CHORUS_PANEL_FINGERPRINT "6cd7930c384d5a48e4cecba9416678cf4c787a10790e0d6f0f56a3f2684c7590"
static const struct omx_panel_section_row OMX_DELAY_CHORUS_PANEL_SECTIONS[] = {
  { "delay", "fx.delay_chorus.section.delay", "Delay" },
  { "tempo", "fx.delay_chorus.section.tempo", "Tempo" },
  { "chorus", "fx.delay_chorus.section.chorus", "Chorus" },
};
static const struct omx_panel_control_row OMX_DELAY_CHORUS_PANEL_CONTROLS[] = {
  { 0u, 0u, OMX_CLAP_WIDGET_SWITCH, "fx.delay_chorus.delay_on", "Delay", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 1u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.delay_time", "Delay Time", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 2u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.delay_feedback", "Delay Feedback", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 3u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.delay_tone", "Delay Tone", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 4u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.delay_mix", "Delay Mix", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 5u, 0u, OMX_CLAP_WIDGET_SWITCH, "fx.delay_chorus.delay_pingpong", "Ping-pong", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 8u, 0u, OMX_CLAP_WIDGET_AUTO, "fx.delay_chorus.delay_mode", "Mode", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 6u, 1u, OMX_CLAP_WIDGET_AUTO, "fx.delay_chorus.delay_sync", "Sync", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 7u, 1u, OMX_CLAP_WIDGET_AUTO, "fx.delay_chorus.delay_division", "Division", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 9u, 2u, OMX_CLAP_WIDGET_SWITCH, "fx.delay_chorus.chorus_on", "Chorus", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 10u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.chorus_rate", "Chorus Rate", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 11u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.chorus_depth", "Chorus Depth", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 12u, 2u, OMX_CLAP_WIDGET_AUTO, "fx.delay_chorus.chorus_voices", "Voices", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 13u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.chorus_spread", "Spread", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 14u, 2u, OMX_CLAP_WIDGET_KNOB, "fx.delay_chorus.chorus_mix", "Chorus Mix", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
};
static const struct omx_panel_role_row OMX_DELAY_CHORUS_PANEL_ROLES[] = {
  { "time", 0u, 1u },
  { "feedback", 0u, 2u },
  { "tone", 0u, 3u },
  { "pingpong", 0u, 5u },
  { "mix", 0u, 4u },
};
static const struct omx_panel_default_row OMX_DELAY_CHORUS_PANEL_DEFAULTS[] = {
  { OMX_CLAP_PLACEMENT_RETURN, 4u, 1 },
};
/* clap.remote-controls/2: the pages of the page rule over the sections, every control's id in its slot; a face blanks the
 * slot of a control its governing values hide (lib/omx_clap_face.c). */
static const struct omx_panel_page_row OMX_DELAY_CHORUS_PANEL_PAGES[] = {
  { "Easy", "Easy", { 1u, 2u, 3u, 4u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Delay", "Delay", { 0u, 5u, 8u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Tempo", "Tempo", { 6u, 7u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Chorus", "Chorus", { 9u, 10u, 11u, 12u, 13u, 14u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
};
#define OMX_DELAY_CHORUS_PANEL_PAGE_COUNT 4u
static const struct omx_panel_rows OMX_DELAY_CHORUS_PANEL = {
  OMX_DELAY_CHORUS_PANEL_FINGERPRINT, OMX_CLAP_FAMILY_DELAY,
  OMX_DELAY_CHORUS_PANEL_SECTIONS, 3u,
  OMX_DELAY_CHORUS_PANEL_CONTROLS, 15u,
  OMX_DELAY_CHORUS_PANEL_ROLES, 5u,
  NULL, 0u,
  OMX_DELAY_CHORUS_PANEL_DEFAULTS, 1u,
};

/* LV2 port indices (tools/gen.mjs lv2Ports): enabled and latency at omx-contract's permanent indices, the tempo's control,
 * the meters' outputs, the audio ports, then parameter i at FIRST_PARAM + i. */
#define OMX_DELAY_CHORUS_LV2_PORT_ENABLED 0u
#define OMX_DELAY_CHORUS_LV2_PORT_LATENCY 1u
#define OMX_DELAY_CHORUS_LV2_PORT_CONTROL 2u
#define OMX_DELAY_CHORUS_LV2_PORT_IN_L 3u
#define OMX_DELAY_CHORUS_LV2_PORT_IN_R 4u
#define OMX_DELAY_CHORUS_LV2_PORT_OUT_L 5u
#define OMX_DELAY_CHORUS_LV2_PORT_OUT_R 6u
#define OMX_DELAY_CHORUS_LV2_PORT_FIRST_PARAM 7u
/* The meters' output control ports, one per channel in the order their values are published, from here on. */
#define OMX_DELAY_CHORUS_LV2_PORT_FIRST_METER 22u
#define OMX_DELAY_CHORUS_LV2_PORT_COUNT 22u

#endif /* OMX_DELAY_CHORUS_PARAMS_H */
