// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#ifndef OMX_ALIGN_PARAMS_H
#define OMX_ALIGN_PARAMS_H
/*
 * GENERATED — DO NOT EDIT BY HAND.
 * Produced by tools/gen.mjs from plugins/omx-align/omx-align.decl.json.
 * Regenerate: `make -C plugins/omx-align gen`, then commit the result. Order is append-only.
 * The include guard is omx-dsp's own <omxdsp/params/omx_align_params.h>: included first, this
 * table is the one the kernel's instance header reads.
 */
#include <stddef.h>

#include <omxcontract/omx_resource_hints.h>

#include "omx_panel_description.h"
#include "omx_param_contract.h"
#include "omx_plugin_param.h"

enum {
  OMX_ALIGN_PARAM_ALIGN_ON = 0,
  OMX_ALIGN_PARAM_ALIGN_INPUT_ALIGN_DELAY = 1,
  OMX_ALIGN_PARAM_IDELAY_ON = 2,
  OMX_ALIGN_PARAM_IDELAY_OUTPUT_DELAY = 3,
  OMX_ALIGN_PARAM_COUNT = 4
};

static const omx_plugin_param OMX_ALIGN_PARAMS[OMX_ALIGN_PARAM_COUNT] = {
  { "alignOn", "Input alignment", "", 0.0f, 1.0f, 1.0f, OMX_PLUGIN_PARAM_TOGGLE },
  { "alignInputAlignDelay", "Input Delay", "ms", 0.0f, 100.0f, 0.0f, 0u },
  { "idelayOn", "Output delay", "", 0.0f, 1.0f, 1.0f, OMX_PLUGIN_PARAM_TOGGLE },
  { "idelayOutputDelay", "Output Delay", "ms", 0.0f, 1000.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER },
};

/* Each parameter's CLAP module (clap_param_info.module): its descriptor control's group as a module path, "" for a
 * plugin with no descriptor. */
static const char *const OMX_ALIGN_PARAM_MODULES[OMX_ALIGN_PARAM_COUNT] = {
  "Input alignment",
  "Input alignment",
  "Output delay",
  "Output delay",
};

/* Each parameter's value texts, one per whole step from its min: a choice's labels (OMX_PLUGIN_PARAM_CHOICE), what the
 * CLAP face answers to value_to_text and the LV2 face lists as scale points; NULL for a travel and a toggle. */

static const char *const *const OMX_ALIGN_PARAM_LABELS[OMX_ALIGN_PARAM_COUNT] = {
  NULL,
  NULL,
  NULL,
  NULL,
};

/* One macro per declared bound: what a C face reads where a constant is needed. */
#define OMX_ALIGN_PARAM_ALIGN_ON_MIN 0.0f
#define OMX_ALIGN_PARAM_ALIGN_ON_MAX 1.0f
#define OMX_ALIGN_PARAM_ALIGN_ON_DEFAULT 1.0f
#define OMX_ALIGN_PARAM_ALIGN_INPUT_ALIGN_DELAY_MIN 0.0f
#define OMX_ALIGN_PARAM_ALIGN_INPUT_ALIGN_DELAY_MAX 100.0f
#define OMX_ALIGN_PARAM_ALIGN_INPUT_ALIGN_DELAY_DEFAULT 0.0f
#define OMX_ALIGN_PARAM_IDELAY_ON_MIN 0.0f
#define OMX_ALIGN_PARAM_IDELAY_ON_MAX 1.0f
#define OMX_ALIGN_PARAM_IDELAY_ON_DEFAULT 1.0f
#define OMX_ALIGN_PARAM_IDELAY_OUTPUT_DELAY_MIN 0.0f
#define OMX_ALIGN_PARAM_IDELAY_OUTPUT_DELAY_MAX 1000.0f
#define OMX_ALIGN_PARAM_IDELAY_OUTPUT_DELAY_DEFAULT 0.0f

/* The identity every face publishes. */
#define OMX_ALIGN_NAME "omx align"
#define OMX_ALIGN_VENDOR "openmixer"
#define OMX_ALIGN_URL "https://github.com/Open-Mixer/omx-plugins"
#define OMX_ALIGN_VERSION "0.1.0"
#define OMX_ALIGN_DESCRIPTION "Time alignment for an insert: an input alignment delay of up to 100 ms in fractions of a millisecond, to bring one microphone back to meet another, and an output delay of up to 1000 ms in whole samples, to line a loudspeaker zone up with the rest. Each is the console's own delay line; at 0 ms a racked instance is a wire."
#define OMX_ALIGN_CLAP_ID "org.openmixer.align"
#define OMX_ALIGN_CLAP_FEATURES "audio-effect", "delay", "stereo"
#define OMX_ALIGN_LV2_URI "urn:openmixer:align"
/* org.openmixer.declaration/1: the declaration's plain description and the digest of its parameters. */
#define OMX_ALIGN_DECL_SOURCE "omx align: Input alignment 0 to 1, Input Delay 0 to 100 ms, Output delay 0 to 1, Output Delay 0 to 1000 ms"
#define OMX_ALIGN_DECL_DIGEST "001228161ac85ae4af54344788b4c935ddbaf98ba2fc7505e8ee612a1f5d7973"

/* org.openmixer.param-contract/1 (tools/param-contract.mjs): each parameter's unit, scale and step, in
 * id order; the host's bypass, CLAP id OMX_PLUGIN_FACE_BYPASS_CLAP_ID (contract/plugin-face.json), is the face's. */
#define OMX_ALIGN_PARAM_CONTRACT_VERSION 1u
#define OMX_ALIGN_PARAM_CONTRACT_FINGERPRINT "5394b3a26018924dfa4a8c05c0f1b1d293663172395207ad2142d2c128c7b3db"
static const struct omx_param_contract_row OMX_ALIGN_PARAM_CONTRACT[OMX_ALIGN_PARAM_COUNT] = {
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* alignOn none */
  { 2u, OMX_CLAP_SCALE_LINEAR, 0.0 }, /* alignInputAlignDelay ms */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* idelayOn none */
  { 2u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* idelayOutputDelay ms */
};

/* org.openmixer.resource-hints.draft/0 (omx-contract RESOURCE_HINTS, tools/resource-hints.mjs): the hints the
 * declaration's "resourceHints" states. A hint it leaves out has its bit of `declared` clear: unknown, never zero. */
static const omx_resource_hints_t OMX_ALIGN_RESOURCE_HINTS = {
  .declared = 0u,
};

/* org.openmixer.panel-description/1 (tools/panel-description.mjs): the declaration's panel as the rows
 * include/omx_panel_description.h serves, parameter ids the declaration's. Family none. */
#define OMX_ALIGN_PANEL_FINGERPRINT "9c7ce746ffaf5cfcc676e07e89ac7f6688558323a2e564645fd37e4e8e5de367"
static const struct omx_panel_section_row OMX_ALIGN_PANEL_SECTIONS[] = {
  { "align", "fx.align.section.align", "Input alignment" },
  { "idelay", "fx.align.section.idelay", "Output delay" },
};
static const struct omx_panel_control_row OMX_ALIGN_PANEL_CONTROLS[] = {
  { 0u, 0u, OMX_CLAP_WIDGET_SWITCH, "fx.align.align_on", "Input alignment", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 1u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.align.align_input_align_delay", "Input Delay", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 2u, 1u, OMX_CLAP_WIDGET_SWITCH, "fx.align.idelay_on", "Output delay", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 3u, 1u, OMX_CLAP_WIDGET_KNOB, "fx.align.idelay_output_delay", "Output Delay", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
};
/* clap.remote-controls/2: the pages of the page rule over the sections, every control's id in its slot; a face blanks the
 * slot of a control its governing values hide (lib/omx_clap_face.c). */
static const struct omx_panel_page_row OMX_ALIGN_PANEL_PAGES[] = {
  { "Easy", "Easy", { 1u, 3u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Input alignment", "Input alignment", { 0u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
  { "Output delay", "Output delay", { 2u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
};
#define OMX_ALIGN_PANEL_PAGE_COUNT 3u
static const struct omx_panel_rows OMX_ALIGN_PANEL = {
  OMX_ALIGN_PANEL_FINGERPRINT, OMX_CLAP_FAMILY_NONE,
  OMX_ALIGN_PANEL_SECTIONS, 2u,
  OMX_ALIGN_PANEL_CONTROLS, 4u,
  NULL, 0u,
  NULL, 0u,
  NULL, 0u,
};

/* LV2 port indices (tools/gen.mjs lv2Ports): enabled and latency at omx-contract's permanent indices, the tempo's control,
 * the meters' outputs, the audio ports, then parameter i at FIRST_PARAM + i. */
#define OMX_ALIGN_LV2_PORT_ENABLED 0u
#define OMX_ALIGN_LV2_PORT_LATENCY 1u
#define OMX_ALIGN_LV2_PORT_IN_L 2u
#define OMX_ALIGN_LV2_PORT_IN_R 3u
#define OMX_ALIGN_LV2_PORT_OUT_L 4u
#define OMX_ALIGN_LV2_PORT_OUT_R 5u
#define OMX_ALIGN_LV2_PORT_FIRST_PARAM 6u
/* The meters' output control ports, one per channel in the order their values are published, from here on. */
#define OMX_ALIGN_LV2_PORT_FIRST_METER 10u
#define OMX_ALIGN_LV2_PORT_COUNT 10u

#endif /* OMX_ALIGN_PARAMS_H */
