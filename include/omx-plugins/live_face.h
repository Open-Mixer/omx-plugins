// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_live_face.h -- what a live-shell plugin (omx-hrp, omx-fbs: an analysis that plants bands, spec 7.7, 7.13)
 * hands the CLAP face the two share (lib/omx_live_clap_face.c): its parameter table (generated/omx_<k>_face.h,
 * written by tools/live-faces.mjs) and its shell behind function pointers (omx-dsp's omx_<k>_lv2.h, which knows
 * nothing about a host).
 *
 * The generated faces (lib/omx_clap_face.c, struct omx_face) have no worker and no read-only report, so these two keep
 * a face of their own shape, as tools/instance-face.mjs says a face of another shape does. The split is the shell's:
 *
 *   process()        (audio)  adopt a set the main thread answered, the mode, run, publish the report, ask
 *   on_main_thread() (main)   answer the ask: one analysis pass, off the audio thread (host->request_callback)
 *
 * CLAP gives a plugin no worker thread, and the shell starts none (spec 7.13: no thread of the plugin's own); the
 * host's main thread is the worker, reached by the thread-safe request_callback. A host that never calls back gets
 * the audio passed through the bands in force and nothing analysed: the LV2 face's honest absence with no worker.
 */
#ifndef OMX_PLUGINS_LIVE_FACE_H
#define OMX_PLUGINS_LIVE_FACE_H

#include <stddef.h>
#include <stdint.h>

#include <omx-dsp/analysis/band_report.h>

#include <omx-plugins/panel_description.h>
#include <omx-plugins/param_contract.h>

/** A parameter's flags. */
enum {
  OMX_LIVE_PARAM_STEPPED = 1u << 0,
  OMX_LIVE_PARAM_ENUM = 1u << 1,
  OMX_LIVE_PARAM_READONLY = 1u << 2,
  OMX_LIVE_PARAM_AUTOMATABLE = 1u << 3,
  OMX_LIVE_PARAM_BYPASS = 1u << 4,
};

/** Which report word a read-only parameter carries: a slot's band (OmxBandReport) or the analysing flag. */
enum { OMX_LIVE_REPORT_NONE, OMX_LIVE_REPORT_FREQ, OMX_LIVE_REPORT_DEPTH, OMX_LIVE_REPORT_Q, OMX_LIVE_REPORT_ON, OMX_LIVE_REPORT_ANALYSING };

struct omx_live_report_ref {
  uint32_t slot, word;
};

/** One parameter: its symbol (the state's key and the LV2 port symbol), name, module (the descriptor's group), travel,
 * flags, a choice's labels (NULL-terminated, one per whole step from 0) and, for a report word, where it reads. */
struct omx_live_param {
  const char *symbol, *name, *module;
  double min, max, def;
  uint32_t flags;
  const char *const *labels;
  struct omx_live_report_ref report;
};

/** A live shell behind function pointers: `core` is `core_size` bytes the face allocates, `block` the shell's buffers
 * (`block_bytes(rate)`), an ask and a set are fixed-size values copied between the threads. `values` are the inputs,
 * in the table's order. */
struct omx_live_shell {
  size_t core_size, ask_size, set_size;
  size_t (*block_bytes)(uint32_t rate);
  int (*init)(void *core, uint32_t rate, void *block);
  /** A new stream (the kernel's restart). PRE: no pass in flight. */
  void (*restart)(void *core);
  /** The live cascade's part of `restart`, which no pass touches: allowed while one is in flight. */
  void (*clear)(void *core);
  void (*set_mode)(void *core, float word);
  void (*run)(void *core, const float *in, float *out, uint32_t n);
  /** 1 when a pass is due under these values and none is in flight; the ask written. */
  int (*due)(void *core, const float *values, void *ask);
  void (*mark_asked)(void *core);
  void (*answer)(void *core, const void *ask, void *set);
  void (*adopt)(void *core, const void *set);
  void (*mark_answered)(void *core);
  OmxBandReport (*report)(const void *core, uint32_t slot);
  int (*analysing)(const void *core);
};

/** One plugin's CLAP face: identity, its table, its panel and parameter contract, and its shell. */
struct omx_live_face {
  const char *clap_id, *name, *vendor, *url, *version, *description;
  const char *const *features; /* NULL-terminated */
  uint32_t param_count, inputs, slots, mode_param;
  const struct omx_live_param *params;
  /* org.openmixer.panel-description/1 and control-layout.draft/1 (include/omx-plugins/clap_rows.h) */
  const struct omx_panel_rows *panel;
  /* org.openmixer.param-contract/1: one row per parameter, in id order */
  uint32_t contract_version;
  const char *contract_fingerprint;
  const struct omx_param_contract_row *contract;
  const struct omx_live_shell *shell;
};

/** The face's identity and table from generated/omx_<k>_face.h, by its OMX_<K>_FACE_ prefix. */
#define OMX_LIVE_FACE_TABLES(K)                                                                                      \
  .clap_id = OMX_##K##_FACE_CLAP_ID, .name = OMX_##K##_FACE_NAME, .vendor = OMX_##K##_FACE_VENDOR,                  \
  .url = OMX_##K##_FACE_URL, .version = OMX_##K##_FACE_VERSION, .description = OMX_##K##_FACE_DESCRIPTION,         \
  .param_count = OMX_##K##_FACE_PARAM_COUNT, .inputs = OMX_##K##_FACE_INPUTS, .slots = OMX_##K##_FACE_SLOTS,         \
  .mode_param = OMX_##K##_FACE_MODE_PARAM, .params = OMX_##K##_FACE_PARAMS, .panel = &OMX_##K##_PANEL,               \
  .contract_version = OMX_##K##_FACE_CONTRACT_VERSION, .contract_fingerprint = OMX_##K##_FACE_CONTRACT_FINGERPRINT,   \
  .contract = OMX_##K##_FACE_CONTRACT

#endif /* OMX_PLUGINS_LIVE_FACE_H */
