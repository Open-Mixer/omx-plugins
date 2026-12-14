// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#ifndef OMX_PLUGINS_LEVELER_PARAMS_H
#define OMX_PLUGINS_LEVELER_PARAMS_H
/*
 * GENERATED — DO NOT EDIT BY HAND.
 * Produced by tools/gen.mjs from plugins/omx-leveler/omx-leveler.decl.json.
 * Regenerate: `make -C plugins/omx-leveler gen`, then commit the result. Order is append-only.
 * The include guard is its installed path, <omx-plugins/leveler_params.h> (omx-contract docs/naming.md); this
 * table is the one the kernel's instance header reads.
 */
#include <stddef.h>

#include <omx_resource_hints.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>
#include <omx-plugins/param.h>

enum {
  OMX_LEVELER_PARAM_AMOUNT = 0,
  OMX_LEVELER_PARAM_DIRECTION = 1,
  OMX_LEVELER_PARAM_SPEED = 2,
  OMX_LEVELER_PARAM_COUNT = 3
};

static const omx_plugin_param OMX_LEVELER_PARAMS[OMX_LEVELER_PARAM_COUNT] = {
  { "amount", "Amount", "%", 0.0f, 100.0f, 0.0f, OMX_PLUGIN_PARAM_INTEGER },
  { "direction", "Direction", "", 0.0f, 2.0f, 2.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
  { "speed", "Speed", "", 0.0f, 2.0f, 1.0f, OMX_PLUGIN_PARAM_INTEGER | OMX_PLUGIN_PARAM_CHOICE },
};

/* Each parameter's CLAP module (clap_param_info.module): its descriptor control's group as a module path, "" for a
 * plugin with no descriptor. */
static const char *const OMX_LEVELER_PARAM_MODULES[OMX_LEVELER_PARAM_COUNT] = {
  "Leveler",
  "Leveler",
  "Leveler",
};

/* Each parameter's value texts, one per whole step from its min: a choice's labels (OMX_PLUGIN_PARAM_CHOICE), what the
 * CLAP face answers to value_to_text and the LV2 face lists as scale points; NULL for a travel and a toggle. */
static const char *const OMX_LEVELER_PARAM_DIRECTION_LABELS[] = { "Down", "Up", "Both" };
static const char *const OMX_LEVELER_PARAM_SPEED_LABELS[] = { "Slow", "Medium", "Fast" };
static const char *const *const OMX_LEVELER_PARAM_LABELS[OMX_LEVELER_PARAM_COUNT] = {
  NULL,
  OMX_LEVELER_PARAM_DIRECTION_LABELS,
  OMX_LEVELER_PARAM_SPEED_LABELS,
};

/* One macro per declared bound: what a C face reads where a constant is needed. */
#define OMX_LEVELER_PARAM_AMOUNT_MIN 0.0f
#define OMX_LEVELER_PARAM_AMOUNT_MAX 100.0f
#define OMX_LEVELER_PARAM_AMOUNT_DEFAULT 0.0f
#define OMX_LEVELER_PARAM_DIRECTION_MIN 0.0f
#define OMX_LEVELER_PARAM_DIRECTION_MAX 2.0f
#define OMX_LEVELER_PARAM_DIRECTION_DEFAULT 2.0f
#define OMX_LEVELER_PARAM_SPEED_MIN 0.0f
#define OMX_LEVELER_PARAM_SPEED_MAX 2.0f
#define OMX_LEVELER_PARAM_SPEED_DEFAULT 1.0f

/* The identity every face publishes. */
#define OMX_LEVELER_NAME "omx leveler"
#define OMX_LEVELER_VENDOR "openmixer"
#define OMX_LEVELER_URL "https://github.com/Open-Mixer/omx-plugins"
#define OMX_LEVELER_VERSION "0.22.5"
#define OMX_LEVELER_DESCRIPTION "Rides a signal's level up, down or both ways, by how much and how fast you set."
#define OMX_LEVELER_CLAP_ID "org.openmixer.leveler"
#define OMX_LEVELER_CLAP_FEATURES "audio-effect"
#define OMX_LEVELER_LV2_URI "urn:openmixer:leveler"
/* org.openmixer.declaration/1: the declaration's plain description and the digest of its parameters. */
#define OMX_LEVELER_DECL_SOURCE "omx leveler: Amount 0 to 100 %, Direction 0 to 2, Speed 0 to 2"
#define OMX_LEVELER_DECL_DIGEST "73a4a467185ba12952fa6b3e5fb9316f9a780012bc2153eabcf7b1901a63eb34"

/* org.openmixer.param-contract/1 (tools/param-contract.mjs): each parameter's unit, scale and step, in
 * id order; the host's bypass, CLAP id OMX_PLUGIN_FACE_BYPASS_CLAP_ID (contract/plugin-face.json), is the face's. */
#define OMX_LEVELER_PARAM_CONTRACT_VERSION 1u
#define OMX_LEVELER_PARAM_CONTRACT_FINGERPRINT "907cbeb43a0b34fe5dda34350ce93f62d7d0b2212dea7de78d7dcf93972d1df8"
static const struct omx_param_contract_row OMX_LEVELER_PARAM_CONTRACT[OMX_LEVELER_PARAM_COUNT] = {
  { 14u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* amount pc */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* direction none */
  { 0u, OMX_CLAP_SCALE_STEPPED, 1.0 }, /* speed none */
};

/* org.openmixer.resource-hints.draft/0 (omx-contract RESOURCE_HINTS, tools/resource-hints.mjs): the hints the
 * declaration's "resourceHints" states. A hint it leaves out has its bit of `declared` clear: unknown, never zero. */
static const omx_resource_hints_t OMX_LEVELER_RESOURCE_HINTS = {
  .declared = OMX_RESOURCE_HINT_THREADS_SPAWNED | OMX_RESOURCE_HINT_STREAMS_FROM_DISK | OMX_RESOURCE_HINT_OPENS_SOCKETS,
  .threads_spawned = 0u,
  .streams_from_disk = false,
  .opens_sockets = false,
};

/* org.openmixer.panel-description/1 (tools/panel-description.mjs): the declaration's panel as the rows
 * include/omx-plugins/panel_description.h serves, parameter ids the declaration's. Family utility.
 * Declared roles not published:
 *   speed (speed): the speed role takes dB, dBPerS, not no unit */
#define OMX_LEVELER_PANEL_FINGERPRINT "6db076b351fb85f643333da108011a1bd52a3a3f5a40aa9d67dea94b9e4c29bb"
static const struct omx_panel_section_row OMX_LEVELER_PANEL_SECTIONS[] = {
  { "leveler", "fx.leveler.section.leveler", "Leveler" },
};
static const struct omx_panel_control_row OMX_LEVELER_PANEL_CONTROLS[] = {
  { 0u, 0u, OMX_CLAP_WIDGET_KNOB, "fx.leveler.amount", "Amount", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 1u, 0u, OMX_CLAP_WIDGET_AUTO, "fx.leveler.direction", "Direction", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
  { 2u, 0u, OMX_CLAP_WIDGET_AUTO, "fx.leveler.speed", "Speed", OMX_CLAP_PANEL_INVALID_ID, 0x0u },
};
static const struct omx_panel_role_row OMX_LEVELER_PANEL_ROLES[] = {
  { "amount", 0u, 0u },
};
/* clap.remote-controls/2: the pages of the page rule over the sections, every control's id in its slot; a face blanks the
 * slot of a control its governing values hide (lib/omx_clap_face.c). */
static const struct omx_panel_page_row OMX_LEVELER_PANEL_PAGES[] = {
  { "Easy", "Easy", { 0u, 1u, 2u, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID, OMX_CLAP_PANEL_INVALID_ID } },
};
#define OMX_LEVELER_PANEL_PAGE_COUNT 1u
static const struct omx_panel_rows OMX_LEVELER_PANEL = {
  OMX_LEVELER_PANEL_FINGERPRINT, OMX_CLAP_FAMILY_UTILITY,
  OMX_LEVELER_PANEL_SECTIONS, 1u,
  OMX_LEVELER_PANEL_CONTROLS, 3u,
  OMX_LEVELER_PANEL_ROLES, 1u,
  NULL, 0u,
  NULL, 0u,
};

/* LV2 port indices (tools/gen.mjs lv2Ports): enabled and latency at omx-contract's permanent indices, the tempo's control,
 * the meters' outputs, the audio ports, then parameter i at FIRST_PARAM + i. */
#define OMX_LEVELER_LV2_PORT_ENABLED 0u
#define OMX_LEVELER_LV2_PORT_LATENCY 1u
#define OMX_LEVELER_LV2_PORT_IN_L 2u
#define OMX_LEVELER_LV2_PORT_IN_R 3u
#define OMX_LEVELER_LV2_PORT_OUT_L 4u
#define OMX_LEVELER_LV2_PORT_OUT_R 5u
#define OMX_LEVELER_LV2_PORT_FIRST_PARAM 6u
/* The meters' output control ports, one per channel in the order their values are published, from here on. */
#define OMX_LEVELER_LV2_PORT_FIRST_METER 9u
#define OMX_LEVELER_LV2_PORT_COUNT 9u

#endif /* OMX_PLUGINS_LEVELER_PARAMS_H */
