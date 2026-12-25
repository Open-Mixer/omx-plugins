// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_live_clap_face.c -- the CLAP face of a live-shell plugin (omx-hrp, omx-fbs), over its struct omx_live_face
 * (include/omx-plugins/live_face.h). The shell decides everything; this file carries it across CLAP's boundary.
 *
 *   process()        (audio)  the host's values, a set the main thread answered adopted, the mode, the shell's run,
 *                             the report published (get_value, and an output value event per word that moved),
 *                             and an ask when a pass is due: request_callback, which CLAP makes thread-safe
 *   on_main_thread() (main)   the ask answered: one analysis pass, off the audio thread
 *
 * The order per block is the LV2 face's (omx_<k>_lv2.c run(), then work() and work_response() before the next run):
 * a host that answers every ask before the next block gets the same samples from both faces.
 *
 * Extensions: audio-ports (one mono in, one mono out, in place), params (the inputs automatable, the report
 * read-only), state (`symbol=value` lines of the inputs, the generated faces' format), latency (0: the shell's
 * cascade has no delay line); org.openmixer.panel-description/1, the same panel cut down as
 * org.openmixer.control-layout.draft/1, and org.openmixer.param-contract/1, each answered from the face's generated
 * rows by the readers every face shares (include/omx-plugins/clap_rows.h). Nothing is allocated, locked or called into the
 * system in process().
 */
#include <omx-plugins/live_clap_face.h>

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "clap/ext/audio-ports.h"
#include "clap/ext/latency.h"
#include "clap/ext/params.h"
#include "clap/ext/state.h"

#include <omx-contract/check.h>
#include <omx-plugins/clap_rows.h>
#include <omx-plugins/number_text.h>

typedef struct {
  clap_plugin_t plugin;
  const clap_host_t *host;
  /* the host's clap.params, read in init(): a state load asks it to read the values again */
  const clap_host_params_t *host_params;
  const struct omx_live_face *face;
  const struct omx_live_shell *shell;
  void *core, *block;
  uint32_t rate;
  bool active, processing;
  /* every parameter as the main thread reads it: the inputs as last set, the report as last published */
  _Atomic float *shared;
  /* the inputs as the audio thread runs them, and the report words last sent as output events */
  float *values, *sent;
  /* the inputs moved by the main thread (a state load, a flush while inactive), for the audio thread to take */
  atomic_int dirty;
  /* the hand-off: an ask written by the audio thread, a set by the main thread, each published by its flag */
  void *ask, *set;
  atomic_int ask_ready, set_ready;
  /* a reset came while a pass was in flight: the restart it owes, made once the pass is answered (audio thread) */
  bool restart_due;
} L;

#define L_OF(p) ((L *)(p)->plugin_data)

static double l_clamp(const struct omx_live_param *p, double v) {
  if (!(v >= p->min)) v = p->min; /* NaN too */
  if (v > p->max) v = p->max;
  if (p->flags & OMX_LIVE_PARAM_STEPPED) v = floor(v + 0.5);
  return v;
}

/* ---- the audio thread ------------------------------------------------------------------------- */

static void l_take_input(L *l, const clap_event_header_t *h) {
  if (h->space_id != CLAP_CORE_EVENT_SPACE_ID || h->type != CLAP_EVENT_PARAM_VALUE) return;
  const clap_event_param_value_t *e = (const clap_event_param_value_t *)h;
  if (e->param_id >= l->face->inputs) return; /* the report is read-only */
  const float v = (float)l_clamp(&l->face->params[e->param_id], e->value);
  l->values[e->param_id] = v;
  atomic_store(&l->shared[e->param_id], v);
}

static float l_report_word(const L *l, const struct omx_live_param *p) {
  if (p->report.word == OMX_LIVE_REPORT_ANALYSING) return (float)l->shell->analysing(l->core);
  const OmxBandReport r = l->shell->report(l->core, p->report.slot);
  switch (p->report.word) {
    case OMX_LIVE_REPORT_FREQ: return r.freq_hz;
    case OMX_LIVE_REPORT_DEPTH: return r.depth_db;
    case OMX_LIVE_REPORT_Q: return r.q;
    case OMX_LIVE_REPORT_ON: return r.on;
    default: return 0.0f;
  }
}

/* The report as get_value reads it, and an output value event for each word that moved, at the block's end. */
static void l_publish(L *l, const clap_output_events_t *out, uint32_t at) {
  for (uint32_t i = l->face->inputs; i < l->face->param_count; ++i) {
    const float v = l_report_word(l, &l->face->params[i]);
    atomic_store(&l->shared[i], v);
    if (v == l->sent[i] || !out) continue;
    clap_event_param_value_t e = {{sizeof e, at, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0}, i, NULL, -1, -1, -1, -1, v};
    if (out->try_push(out, &e.header)) l->sent[i] = v;
  }
}

/** Whether a pass is the main thread's, or answered and not yet adopted. `ask_ready` is read first: the main thread
 * sets `set_ready` before it clears `ask_ready`, so one of the two is seen for as long as a pass lasts.
 * PRE: `l` has a shell. POST: none (1 or 0, nothing changed). @thread audio */
static int l_in_flight(L *l) {
  OMXC_RT_PRE(l->core);
  return atomic_load_explicit(&l->ask_ready, memory_order_acquire) || atomic_load(&l->set_ready);
}

/** CLAP's process, one block: the host's values, the answered set adopted, the shell's run, the report, an ask when due.
 * PRE: `p` is active and processing; `proc` is the host's block.
 * POST: CLAP_PROCESS_ERROR when a port has no data, else the block ran and at most one pass is in flight.
 * @thread audio */
static clap_process_status l_process(const clap_plugin_t *p, const clap_process_t *proc) {
  L *l = L_OF(p);
  OMXC_RT_PRE(l->active && proc);
  if (atomic_exchange(&l->dirty, 0))
    for (uint32_t i = 0; i < l->face->inputs; ++i) l->values[i] = atomic_load(&l->shared[i]);
  const uint32_t n_ev = proc->in_events ? proc->in_events->size(proc->in_events) : 0;
  for (uint32_t k = 0; k < n_ev; ++k) {
    const clap_event_header_t *h = proc->in_events->get(proc->in_events, k);
    l_take_input(l, h);
  }

  /* the set the main thread answered since the last block: LV2's work_response() before this run() */
  if (atomic_load_explicit(&l->set_ready, memory_order_acquire)) {
    l->shell->adopt(l->core, l->set);
    atomic_store_explicit(&l->set_ready, 0, memory_order_release);
  }
  /* the pass a reset found in flight is over, its set taken: the rest of that reset */
  if (l->restart_due && !l_in_flight(l)) l->shell->restart(l->core), l->restart_due = false;

  const uint32_t n = proc->frames_count;
  if (proc->audio_inputs_count < 1 || proc->audio_outputs_count < 1 || !proc->audio_inputs[0].data32 ||
      !proc->audio_outputs[0].data32)
    return CLAP_PROCESS_ERROR;
  const float *in = proc->audio_inputs[0].data32[0];
  float *out = proc->audio_outputs[0].data32[0];
  l->shell->set_mode(l->core, l->values[l->face->mode_param]);
  l->shell->run(l->core, in, out, n);
  l_publish(l, proc->out_events, n ? n - 1u : 0u);

  /* one pass in flight at a time: the ask stays the main thread's until it has answered it */
  if (!l_in_flight(l) && l->shell->due(l->core, l->values, l->ask)) {
    l->shell->mark_asked(l->core);
    atomic_store_explicit(&l->ask_ready, 1, memory_order_release);
    if (l->host && l->host->request_callback) l->host->request_callback(l->host);
  }
  OMXC_RT_POST(l->active);
  return CLAP_PROCESS_CONTINUE;
}

/* ---- the main thread -------------------------------------------------------------------------- */

/** CLAP's on_main_thread: the ask in hand answered, one analysis pass.
 * PRE: `p` is an instance this face created.
 * POST: no ask left when active; an ask answered is a set the audio thread adopts at its next block, counted answered
 * before `ask_ready` falls, so the audio thread never reads the pass as over and uncounted. @thread main */
static void l_on_main_thread(const clap_plugin_t *p) {
  OMXC_PRE(p);
  L *l = L_OF(p);
  if (!l->active || !atomic_load_explicit(&l->ask_ready, memory_order_acquire)) return;
  l->shell->answer(l->core, l->ask, l->set);
  atomic_store_explicit(&l->set_ready, 1, memory_order_release);
  l->shell->mark_answered(l->core);
  atomic_store_explicit(&l->ask_ready, 0, memory_order_release);
  OMXC_POST(l->active);
}

static void l_free_shell(L *l) {
  free(l->core);
  free(l->block);
  l->core = l->block = NULL;
}

/** CLAP's activate: a fresh shell at the host's rate, nothing in flight and no restart owed.
 * PRE: `p` is an instance this face created, not active; the rate is whole Hz, else it is refused.
 * POST: false with no shell for a rate or a memory refused, else active. @thread main */
static bool l_activate(const clap_plugin_t *p, double rate, uint32_t min_frames, uint32_t max_frames) {
  (void)min_frames;
  (void)max_frames;
  L *l = L_OF(p);
  OMXC_PRE(!l->active);
  const uint32_t r = (uint32_t)rate;
  if ((double)r != rate || r == 0) return false;
  l_free_shell(l);
  l->core = calloc(1, l->shell->core_size);
  l->block = calloc(1, l->shell->block_bytes(r));
  if (!l->core || !l->block || !l->shell->init(l->core, r, l->block)) {
    l_free_shell(l);
    return false;
  }
  l->rate = r;
  atomic_store(&l->ask_ready, 0);
  atomic_store(&l->set_ready, 0);
  for (uint32_t i = 0; i < l->face->inputs; ++i) l->values[i] = atomic_load(&l->shared[i]);
  for (uint32_t i = l->face->inputs; i < l->face->param_count; ++i) l->sent[i] = (float)l->face->params[i].def;
  l->restart_due = false;
  l->active = true;
  OMXC_POST(l->core && l->block);
  return true;
}

static void l_deactivate(const clap_plugin_t *p) {
  L *l = L_OF(p);
  l->active = false;
  atomic_store(&l->ask_ready, 0);
  atomic_store(&l->set_ready, 0);
}

static bool l_start(const clap_plugin_t *p) { return L_OF(p)->processing = true; }
static void l_stop(const clap_plugin_t *p) { L_OF(p)->processing = false; }

/** CLAP's reset: a new stream. A pass in flight reads and writes what the shell's restart clears, so with one in flight
 * the live cascade alone is cleared here and l_process makes the restart once the pass is answered.
 * PRE: `p` is an instance this face created. POST: the live cascade is clear, and the restart made or owed.
 * @thread audio */
static void l_reset(const clap_plugin_t *p) {
  L *l = L_OF(p);
  OMXC_RT_PRE(l->shell);
  if (!l->core) return;
  l->restart_due = l_in_flight(l);
  if (l->restart_due) l->shell->clear(l->core);
  else l->shell->restart(l->core);
  OMXC_RT_POST(!l->restart_due || l->active);
}

static bool l_init(const clap_plugin_t *p) {
  L *l = L_OF(p);
  if (l->host && l->host->get_extension)
    l->host_params = (const clap_host_params_t *)l->host->get_extension(l->host, CLAP_EXT_PARAMS);
  return true;
}

static void l_destroy(const clap_plugin_t *p) {
  L *l = L_OF(p);
  l_free_shell(l);
  free(l->shared);
  free(l->values);
  free(l->sent);
  free(l->ask);
  free(l->set);
  free(l);
}

/* ---- audio-ports and latency ------------------------------------------------------------------ */

static uint32_t l_ports_count(const clap_plugin_t *p, bool is_input) { (void)p; (void)is_input; return 1; }

static bool l_ports_get(const clap_plugin_t *p, uint32_t index, bool is_input, clap_audio_port_info_t *info) {
  (void)p;
  if (index != 0) return false;
  memset(info, 0, sizeof *info);
  info->id = 0;
  snprintf(info->name, sizeof info->name, "%s", is_input ? "In" : "Out");
  info->flags = CLAP_AUDIO_PORT_IS_MAIN;
  info->channel_count = 1;
  info->port_type = CLAP_PORT_MONO;
  info->in_place_pair = 0;
  return true;
}

static const clap_plugin_audio_ports_t L_PORTS = {l_ports_count, l_ports_get};

static uint32_t l_latency(const clap_plugin_t *p) { (void)p; return 0; }
static const clap_plugin_latency_t L_LATENCY = {l_latency};

/* ---- params ----------------------------------------------------------------------------------- */

static uint32_t l_params_count(const clap_plugin_t *p) { return L_OF(p)->face->param_count; }

static bool l_params_info(const clap_plugin_t *p, uint32_t index, clap_param_info_t *info) {
  const L *l = L_OF(p);
  if (index >= l->face->param_count) return false;
  const struct omx_live_param *q = &l->face->params[index];
  memset(info, 0, sizeof *info);
  info->id = index;
  uint32_t f = 0;
  if (q->flags & OMX_LIVE_PARAM_STEPPED) f |= CLAP_PARAM_IS_STEPPED;
  if (q->flags & OMX_LIVE_PARAM_ENUM) f |= CLAP_PARAM_IS_ENUM;
  if (q->flags & OMX_LIVE_PARAM_READONLY) f |= CLAP_PARAM_IS_READONLY;
  if (q->flags & OMX_LIVE_PARAM_AUTOMATABLE) f |= CLAP_PARAM_IS_AUTOMATABLE;
  if (q->flags & OMX_LIVE_PARAM_BYPASS) f |= CLAP_PARAM_IS_BYPASS;
  info->flags = f;
  snprintf(info->name, sizeof info->name, "%s", q->name);
  snprintf(info->module, sizeof info->module, "%s", q->module);
  info->min_value = q->min;
  info->max_value = q->max;
  info->default_value = q->def;
  return true;
}

static bool l_params_value(const clap_plugin_t *p, clap_id id, double *value) {
  const L *l = L_OF(p);
  if (id >= l->face->param_count) return false;
  *value = (double)atomic_load(&l->shared[id]);
  return true;
}

static bool l_params_to_text(const clap_plugin_t *p, clap_id id, double value, char *out, uint32_t size) {
  const L *l = L_OF(p);
  if (id >= l->face->param_count || size == 0) return false;
  const struct omx_live_param *q = &l->face->params[id];
  if (q->labels) {
    const long at = lround(l_clamp(q, value) - q->min);
    snprintf(out, size, "%s", q->labels[at]);
  } else
    snprintf(out, size, "%.6g", value);
  return true;
}

/** A typed value as a number: a choice by its label, else the number at the text's head, with a decimal point or a
 * decimal comma whatever language the host speaks (number_text.h).
 * PRE: `p` is an instance this face created; `value` is writable.
 * POST: false and `*value` as it was for an unknown parameter and for a text that begins with no number, else true. */
static bool l_params_from_text(const clap_plugin_t *p, clap_id id, const char *text, double *value) {
  OMXC_PRE(p && value);
  const L *l = L_OF(p);
  if (id >= l->face->param_count || !text) return false;
  const struct omx_live_param *q = &l->face->params[id];
  if (q->labels) {
    for (uint32_t k = 0; q->labels[k]; ++k)
      if (strcmp(text, q->labels[k]) == 0) return *value = q->min + k, true;
  }
  /* the number as written, never stepped or clamped here: text -> value -> text gives the same text back, and the
   * value is stepped and clamped where it is applied (l_clamp); the generated faces parse text the same way */
  char *end = NULL;
  const double v = omx_number_read(text, &end);
  OMXC_POST(end >= text);
  if (end == text) return false;
  *value = v;
  return true;
}

/* Outside process(): the host's values taken now, the audio thread told to read them on its next block. */
static void l_params_flush(const clap_plugin_t *p, const clap_input_events_t *in, const clap_output_events_t *out) {
  (void)out;
  L *l = L_OF(p);
  const uint32_t n = in ? in->size(in) : 0;
  for (uint32_t k = 0; k < n; ++k) {
    const clap_event_header_t *h = in->get(in, k);
    if (h->space_id != CLAP_CORE_EVENT_SPACE_ID || h->type != CLAP_EVENT_PARAM_VALUE) continue;
    const clap_event_param_value_t *e = (const clap_event_param_value_t *)h;
    if (e->param_id >= l->face->inputs) continue;
    atomic_store(&l->shared[e->param_id], (float)l_clamp(&l->face->params[e->param_id], e->value));
    atomic_store(&l->dirty, 1);
  }
}

static const clap_plugin_params_t L_PARAMS = {l_params_count, l_params_info, l_params_value, l_params_to_text,
                                              l_params_from_text, l_params_flush};

/* ---- state: `symbol=value` lines, the inputs only (the report is the analysis's, never saved) -- */

/** The state written, one `symbol=value` line for each input: a value has a decimal point whatever language the host
 * speaks (number_text.h).
 * PRE: `p` is an instance this face created; `s` is the host's stream.
 * POST: true when the stream took every line whole, false at the first it refused. */
static bool l_state_save(const clap_plugin_t *p, const clap_ostream_t *s) {
  OMXC_PRE(p && s && s->write);
  const L *l = L_OF(p);
  char line[160], value[OMX_NUMBER_TEXT];
  for (uint32_t i = 0; i < l->face->inputs; ++i) {
    omx_number_write(value, atomic_load(&l->shared[i]));
    const int n = snprintf(line, sizeof line, "%s=%s\n", l->face->params[i].symbol, value);
    OMXC_POST(n > 0 && (size_t)n < sizeof line);
    for (int off = 0; off < n;) {
      const int64_t w = s->write(s, line + off, (uint64_t)(n - off));
      if (w <= 0) return false;
      off += (int)w;
    }
  }
  return true;
}

/** A state read back, a value with a decimal point or a decimal comma (number_text.h).
 * PRE: `p` is an instance this face created; `s` is the host's stream.
 * POST: true, with each input the state names set and inside its range, and its default for each other; false and nothing
 * changed for a stream that fails or is far too long, and for a state that names no input of this plugin. */
static bool l_state_load(const clap_plugin_t *p, const clap_istream_t *s) {
  OMXC_PRE(p && s && s->read);
  L *l = L_OF(p);
  const size_t max = (size_t)l->face->param_count * 256u;
  char *buf = malloc(max + 1u);
  if (!buf) return false;
  size_t len = 0;
  for (;;) {
    if (len == max) return free(buf), false;
    const int64_t r = s->read(s, buf + len, max - len);
    if (r < 0) return free(buf), false;
    if (r == 0) break;
    len += (size_t)r;
  }
  buf[len] = 0;
  /* parsed whole first, applied only when a line names an input: a foreign state leaves the instance as it was */
  const uint32_t n = l->face->inputs;
  float v[n];
  unsigned char got[n];
  memset(got, 0, sizeof got);
  bool any = false;
  char *save = NULL;
  for (char *line = strtok_r(buf, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
    char *eq = strchr(line, '=');
    if (!eq) continue;
    *eq = 0;
    for (uint32_t i = 0; i < n; ++i)
      if (strcmp(line, l->face->params[i].symbol) == 0) {
        v[i] = (float)l_clamp(&l->face->params[i], omx_number_read(eq + 1, NULL));
        OMXC_POST(v[i] >= (float)l->face->params[i].min && v[i] <= (float)l->face->params[i].max);
        got[i] = 1;
        any = true;
      }
  }
  free(buf);
  if (!any) return false;
  for (uint32_t i = 0; i < n; ++i)
    atomic_store(&l->shared[i], got[i] ? v[i] : (float)l->face->params[i].def);
  atomic_store(&l->dirty, 1);
  /* the values a state set are new to the host: it reads them again (clap.params rescan), as the generated faces ask */
  if (l->host_params && l->host_params->rescan) l->host_params->rescan(l->host, CLAP_PARAM_RESCAN_VALUES);
  return true;
}

static const clap_plugin_state_t L_STATE = {l_state_save, l_state_load};

/* ---- org.openmixer.panel-description/1 and control-layout.draft/1: the face's panel rows ---------------- */

static const struct omx_panel_rows *l_panel(const clap_plugin_t *p) { return L_OF(p)->face->panel; }

static const char *l_panel_fingerprint(const clap_plugin_t *p) { return l_panel(p)->fingerprint; }
static uint32_t l_panel_family(const clap_plugin_t *p) { return l_panel(p)->family; }
static uint32_t l_panel_count(const clap_plugin_t *p, uint32_t table) { return omx_panel_count(l_panel(p), table); }
static bool l_panel_get(const clap_plugin_t *p, uint32_t table, uint32_t index, void *out) {
  return omx_panel_get(l_panel(p), table, index, out, 0);
}

static const omx_clap_plugin_panel_description_t L_PANEL = {l_panel_fingerprint, l_panel_family, l_panel_count, l_panel_get};

static uint32_t l_layout_section_count(const clap_plugin_t *p) { return l_panel(p)->section_count; }
static uint32_t l_layout_control_count(const clap_plugin_t *p) { return l_panel(p)->control_count; }
static uint32_t l_layout_display_count(const clap_plugin_t *p) { return omx_layout_display_count(l_panel(p)); }
static bool l_layout_get_section(const clap_plugin_t *p, uint32_t index, omx_clap_control_layout_section_t *out) {
  return omx_layout_get_section(l_panel(p), index, out);
}
static bool l_layout_get_control(const clap_plugin_t *p, uint32_t index, omx_clap_control_layout_control_t *out) {
  return omx_layout_get_control(l_panel(p), index, out);
}
static bool l_layout_get_display(const clap_plugin_t *p, uint32_t index, omx_clap_control_layout_display_t *out) {
  return omx_layout_get_display(l_panel(p), index, out);
}

static const omx_clap_plugin_control_layout_t L_LAYOUT = {l_layout_section_count, l_layout_control_count,
                                                          l_layout_display_count, l_layout_get_section,
                                                          l_layout_get_control, l_layout_get_display};

/* ---- org.openmixer.param-contract/1: one row per parameter, the face's own bypass among them ------------- */

static uint32_t l_contract_version(const clap_plugin_t *p) { return L_OF(p)->face->contract_version; }
static const char *l_contract_fingerprint(const clap_plugin_t *p) { return L_OF(p)->face->contract_fingerprint; }
static bool l_contract_get(const clap_plugin_t *p, clap_id id, omx_clap_param_contract_entry_t *entry) {
  const struct omx_live_face *f = L_OF(p)->face;
  if (!entry || id >= f->param_count) return false;
  omx_contract_entry(entry, id, f->params[id].symbol, &f->contract[id]);
  return true;
}

static const omx_clap_plugin_param_contract_ext_t L_CONTRACT = {l_contract_version, l_contract_fingerprint, l_contract_get};

static const void *l_extension(const clap_plugin_t *p, const char *id) {
  (void)p;
  if (strcmp(id, CLAP_EXT_AUDIO_PORTS) == 0) return &L_PORTS;
  if (strcmp(id, OMX_PANEL_DESCRIPTION_ID) == 0) return &L_PANEL;
  if (strcmp(id, OMX_CLAP_EXT_CONTROL_LAYOUT) == 0) return &L_LAYOUT;
  if (strcmp(id, OMX_CLAP_EXT_PARAM_CONTRACT) == 0) return &L_CONTRACT;
  if (strcmp(id, CLAP_EXT_PARAMS) == 0) return &L_PARAMS;
  if (strcmp(id, CLAP_EXT_STATE) == 0) return &L_STATE;
  if (strcmp(id, CLAP_EXT_LATENCY) == 0) return &L_LATENCY;
  return NULL;
}

/* ---- the factory ------------------------------------------------------------------------------ */

uint32_t omx_live_clap_count(const clap_plugin_factory_t *f) { (void)f; return 1; }

const clap_plugin_descriptor_t *omx_live_clap_desc(const clap_plugin_factory_t *f, uint32_t i) {
  return i == 0 ? &((const struct omx_live_clap *)f)->desc : NULL;
}

const clap_plugin_t *omx_live_clap_create(const clap_plugin_factory_t *f, const clap_host_t *host, const char *id) {
  const struct omx_live_clap *c = (const struct omx_live_clap *)f;
  if (!id || strcmp(id, c->desc.id) != 0 || !clap_version_is_compatible(host->clap_version)) return NULL;
  L *l = calloc(1, sizeof *l);
  if (!l) return NULL;
  const struct omx_live_face *face = c->face;
  l->host = host;
  l->face = face;
  l->shell = face->shell;
  l->shared = calloc(face->param_count, sizeof *l->shared);
  l->values = calloc(face->param_count, sizeof *l->values);
  l->sent = calloc(face->param_count, sizeof *l->sent);
  l->ask = calloc(1, face->shell->ask_size);
  l->set = calloc(1, face->shell->set_size);
  if (!l->shared || !l->values || !l->sent || !l->ask || !l->set) {
    free(l->shared), free(l->values), free(l->sent), free(l->ask), free(l->set), free(l);
    return NULL;
  }
  for (uint32_t i = 0; i < face->param_count; ++i) {
    atomic_init(&l->shared[i], (float)face->params[i].def);
    l->values[i] = l->sent[i] = (float)face->params[i].def;
  }
  l->plugin.desc = &c->desc;
  l->plugin.plugin_data = l;
  l->plugin.init = l_init;
  l->plugin.destroy = l_destroy;
  l->plugin.activate = l_activate;
  l->plugin.deactivate = l_deactivate;
  l->plugin.start_processing = l_start;
  l->plugin.stop_processing = l_stop;
  l->plugin.reset = l_reset;
  l->plugin.process = l_process;
  l->plugin.get_extension = l_extension;
  l->plugin.on_main_thread = l_on_main_thread;
  return &l->plugin;
}

const void *omx_live_clap_factory(const struct omx_live_clap *c, const char *id) {
  return strcmp(id, CLAP_PLUGIN_FACTORY_ID) == 0 ? &c->factory : NULL;
}

bool omx_live_clap_init(const char *path) { (void)path; return true; }
void omx_live_clap_deinit(void) {}
