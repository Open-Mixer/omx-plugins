// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * face-reset.c [--no-reset] <plugin.clap>... : the CLAP reset of a generated face is a fresh activation, sample for
 * sample. A minimal host plays noise into one instance, resets it and plays a second noise; a new instance plays that
 * second noise alone; the two outputs are the same bytes, at 48 and 96 kHz, at the declared defaults and with every
 * value moved three quarters up its travel. One line a plugin: its digest over the four runs, which two builds of one
 * plugin can be compared by.
 *
 * --no-reset leaves the reset out: a plugin that remembers anything then differs, so the run is red (make face-reset's
 * sabotage arm).
 */
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "clap/clap.h"

enum { FRAMES = 256, WARM = 400, PLAY = 200 };

static const void *h_ext(const clap_host_t *h, const char *id) { (void)h, (void)id; return NULL; }
static void h_noop(const clap_host_t *h) { (void)h; }
static const clap_host_t HOST = {CLAP_VERSION_INIT, NULL, "omx face-reset", "openmixer", "", "0.1",
                                 h_ext, h_noop, h_noop, h_noop};

static clap_event_param_value_t g_ev[512];
static uint32_t g_ev_count;
static uint32_t ev_size(const clap_input_events_t *l) { (void)l; return g_ev_count; }
static const clap_event_header_t *ev_get(const clap_input_events_t *l, uint32_t i) { (void)l; return &g_ev[i].header; }
static bool ev_push(const clap_output_events_t *l, const clap_event_header_t *e) { (void)l, (void)e; return true; }
static const clap_input_events_t IN = {NULL, ev_size, ev_get};
static const clap_output_events_t OUT = {NULL, ev_push};

static float noise(uint32_t *seed) {
  *seed = *seed * 1664525u + 1013904223u;
  return (float)(*seed >> 8) / 16777216.0f - 0.5f;
}

/** Every writable value three quarters up its travel, as the first block's events. The bypass stays off. */
static void moved_values(const clap_plugin_t *p) {
  const clap_plugin_params_t *q = p->get_extension(p, CLAP_EXT_PARAMS);
  g_ev_count = 0;
  for (uint32_t i = 0; q && i < q->count(p) && g_ev_count < 512; i++) {
    clap_param_info_t info;
    if (!q->get_info(p, i, &info) || (info.flags & (CLAP_PARAM_IS_READONLY | CLAP_PARAM_IS_BYPASS))) continue;
    double v = info.min_value + 0.75 * (info.max_value - info.min_value);
    if (info.flags & CLAP_PARAM_IS_STEPPED) v = floor(v + 0.5);
    g_ev[g_ev_count++] = (clap_event_param_value_t){
        {sizeof(clap_event_param_value_t), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0},
        info.id, info.cookie, -1, -1, -1, -1, v};
  }
}

/** `blocks` blocks of noise through every port the plugin has, its outputs folded into the digest. */
static uint64_t play(const clap_plugin_t *p, uint32_t blocks, uint32_t seed, uint64_t digest) {
  static float in[2][8][FRAMES], out[2][FRAMES];
  const clap_plugin_audio_ports_t *ports = p->get_extension(p, CLAP_EXT_AUDIO_PORTS);
  const uint32_t n_in = ports->count(p, true) < 2 ? 1 : 2;
  clap_audio_buffer_t ib[2] = {{0}}, ob = {0};
  float *ip[2][8], *op[2] = {out[0], out[1]};
  for (uint32_t k = 0; k < n_in; k++) {
    clap_audio_port_info_t info;
    ports->get(p, k, true, &info);
    for (uint32_t c = 0; c < 8; c++) ip[k][c] = in[k][c];
    ib[k] = (clap_audio_buffer_t){.data32 = ip[k], .channel_count = info.channel_count < 8 ? info.channel_count : 8};
  }
  clap_audio_port_info_t oi;
  ports->get(p, 0, false, &oi);
  ob = (clap_audio_buffer_t){.data32 = op, .channel_count = oi.channel_count};
  const clap_event_transport_t t = {.header = {sizeof t, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0},
                                    .flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_IS_PLAYING, .tempo = 97.0};
  const uint32_t events = g_ev_count;
  for (uint32_t b = 0; b < blocks; b++) {
    for (uint32_t k = 0; k < n_in; k++)
      for (uint32_t c = 0; c < 8; c++)
        for (uint32_t i = 0; i < FRAMES; i++) in[k][c][i] = noise(&seed) * (b % 40 < 20 ? 1.0f : 0.05f);
    clap_process_t pr = {.steady_time = -1, .frames_count = FRAMES, .transport = &t, .audio_inputs = ib,
                         .audio_outputs = &ob, .audio_inputs_count = n_in, .audio_outputs_count = 1,
                         .in_events = &IN, .out_events = &OUT};
    p->process(p, &pr);
    g_ev_count = 0;
    const unsigned char *bytes = (const unsigned char *)out;
    for (size_t i = 0; i < oi.channel_count * sizeof out[0]; i++) digest = (digest ^ bytes[i]) * 1099511628211u;
  }
  g_ev_count = events;
  return digest;
}

static const clap_plugin_t *open_at(const clap_plugin_factory_t *f, double rate) {
  const clap_plugin_t *p = f->create_plugin(f, &HOST, f->get_plugin_descriptor(f, 0)->id);
  return p && p->init(p) && p->activate(p, rate, 1, FRAMES) && p->start_processing(p) ? p : NULL;
}

static void shut(const clap_plugin_t *p) { p->stop_processing(p), p->deactivate(p), p->destroy(p); }

int main(int argc, char **argv) {
  static const double rates[] = {48000.0, 96000.0};
  int bad = 0, seen = 0, no_reset = 0;
  for (int a = 1; a < argc; a++) {
    if (!strcmp(argv[a], "--no-reset")) { no_reset = 1; continue; }
    void *so = dlopen(argv[a], RTLD_NOW | RTLD_LOCAL);
    const clap_plugin_entry_t *e = so ? dlsym(so, "clap_entry") : NULL;
    if (!e || !e->init(argv[a])) { printf("FAIL face-reset: %s does not load\n", argv[a]); return 2; }
    const clap_plugin_factory_t *f = e->get_factory(CLAP_PLUGIN_FACTORY_ID);
    uint64_t all = 14695981039346656037u;
    int differ = 0;
    for (int run = 0; run < 4; run++) {
      const clap_plugin_t *used = open_at(f, rates[run & 1]), *fresh = open_at(f, rates[run & 1]);
      if (!used || !fresh) { printf("FAIL face-reset: %s does not activate at %g\n", argv[a], rates[run & 1]); return 2; }
      g_ev_count = 0;
      if (run & 2) moved_values(used);
      play(used, WARM, 1u, 0);
      if (!no_reset) used->reset(used);
      const uint64_t x = play(used, PLAY, 2u, 14695981039346656037u), y = play(fresh, PLAY, 2u, 14695981039346656037u);
      differ += x != y;
      all = (all ^ x) * 1099511628211u;
      shut(used), shut(fresh);
    }
    printf("%s face-reset %016llx %s: %d of 4 runs differ from a fresh activation\n", differ ? "FAIL" : "PASS",
           (unsigned long long)all, f->get_plugin_descriptor(f, 0)->id, differ);
    bad += differ != 0, seen++;
  }
  if (!seen) { printf("FAIL face-reset: no plugin named\n"); return 2; }
  return bad != 0;
}
