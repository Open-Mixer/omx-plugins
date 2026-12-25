/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
 *
 * omx_clap_rows.h — the openmixer CLAP extensions a face serves from its generated rows, read once for every face: the
 * declared faces' (lib/omx_clap_face.c, struct omx_face) and the live faces' (lib/omx_live_clap_face.c, omx-fbs and
 * omx-hrp, struct omx_live_face). Each face keeps only the callback that finds its rows from the plugin; what a host is
 * answered is here.
 *
 *   org.openmixer.control-layout.draft/1   the panel (struct omx_panel_rows) cut down: a section's id is its index and
 *                                          its name the section's label; a control is the panel's control without its
 *                                          label key; a display is served only when the face offers what it reads,
 *                                          which today is clap.meters/1 (a display the family's house view draws, or
 *                                          one that reads a clap.mini-curve-display/3 curve or
 *                                          clap.gain-adjustment-metering, which no face answers yet, would be left
 *                                          out by the host, so it is not served). No family, roles, placement
 *                                          defaults or fingerprint.
 *   org.openmixer.param-contract/1         one parameter's entry: its id, symbol and its row's unit, scale and step.
 *
 * The extensions' structures are omx-clap's (<omx-clap/ext.h>); the rows this tree's
 * (include/omx-plugins/panel_description.h, include/omx-plugins/param_contract.h).
 */
#ifndef OMX_PLUGINS_CLAP_ROWS_H
#define OMX_PLUGINS_CLAP_ROWS_H

#include <stdbool.h>
#include <stdint.h>

#include <omx-clap/ext.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>

/** The layout's source for a panel display source the face can serve; UINT32_MAX for one it cannot. */
static inline uint32_t omx_layout_source(uint32_t panel_source) {
  return panel_source == OMX_CLAP_DISPLAY_FROM_METERS ? OMX_CLAP_LAYOUT_DISPLAY_METER : UINT32_MAX;
}

/** The displays of `r` the layout carries: those whose source the face serves. */
static inline uint32_t omx_layout_display_count(const struct omx_panel_rows *r) {
  uint32_t n = 0;
  for (uint32_t i = 0; i < r->display_count; ++i) n += omx_layout_source(r->displays[i].source) != UINT32_MAX;
  return n;
}

/** Section `index` of `r` into `out`; false for none. */
static inline bool omx_layout_get_section(const struct omx_panel_rows *r, uint32_t index,
                                          omx_clap_control_layout_section_t *out) {
  if (!out || index >= r->section_count) return false;
  out->id = index;
  omx_panel_copy(out->name, sizeof out->name, r->sections[index].label);
  return true;
}

/** Control `index` of `r` into `out`; false for none. */
static inline bool omx_layout_get_control(const struct omx_panel_rows *r, uint32_t index,
                                          omx_clap_control_layout_control_t *out) {
  if (!out || index >= r->control_count) return false;
  const struct omx_panel_control_row *c = &r->controls[index];
  out->param_id = c->param;
  out->section_id = c->section;
  out->widget = c->widget;
  omx_panel_copy(out->label, sizeof out->label, c->label);
  out->visible_if_param_id = c->visible_param;
  out->visible_mask = c->visible_mask;
  return true;
}

/** The index-th display the layout carries into `out`, the ones the face cannot serve skipped; false for none. */
static inline bool omx_layout_get_display(const struct omx_panel_rows *r, uint32_t index,
                                          omx_clap_control_layout_display_t *out) {
  if (!out) return false;
  for (uint32_t i = 0; i < r->display_count; ++i) {
    const struct omx_panel_display_row *d = &r->displays[i];
    const uint32_t source = omx_layout_source(d->source);
    if (source == UINT32_MAX || index-- != 0) continue;
    out->section_id = d->section;
    out->source = source;
    out->ids[0] = d->meter_ids[0];
    out->ids[1] = d->meter_ids[1];
    omx_panel_copy(out->label, sizeof out->label, d->label);
    return true;
  }
  return false;
}

/** Parameter `id`'s contract entry into `entry`: `symbol` cut to the entry's size, the unit, scale and step of `row`. */
static inline void omx_contract_entry(omx_clap_param_contract_entry_t *entry, uint32_t id, const char *symbol,
                                      const struct omx_param_contract_row *row) {
  uint32_t i = 0;
  for (; symbol && symbol[i] && i + 1 < OMX_CLAP_PARAM_CONTRACT_SYMBOL_SIZE; ++i) entry->symbol[i] = symbol[i];
  entry->symbol[i] = 0;
  entry->param_id = id;
  entry->unit = row->unit;
  entry->scale = row->scale;
  entry->step = row->step;
}

#endif /* OMX_PLUGINS_CLAP_ROWS_H */
