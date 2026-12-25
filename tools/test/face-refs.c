// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * face-refs.c — the shared CLAP face's reference port (docs/reference-inputs.md) through the face a host opens: a
 * face with `refs_symbol` built over a real plugin's generated tables (omx-ducker's, for its parameters and
 * identity) and a stub `run_refs` that writes, per frame, out = in + sum_j (j + 1) * refs[j] (a NULL leg adds
 * nothing), so where every leg went is read off the output. Checked:
 *   - audio-ports: the main mono in and out (CLAP_PORT_MONO, IS_MAIN), the second input the references, 8 legs,
 *     no port type; the main of an unreferenced face is still a stereo pair (omx-ducker itself, linked beside);
 *   - process: every leg handed reaches its slot, a port of fewer legs leaves the rest NULL, no second port at all
 *     hands every leg NULL, and `run_refs`, never the core's `run`, is what runs;
 *   - a mono buffer is enough for the main: a one-channel main is not refused.
 * Exit 0 green, 1 a check failed.
 */
#include <clap/clap.h>
#include <omx-plugins/clap_face.h>

#include "ducker_params.h"
#include "ducker_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 64u
#define K 8u

static int g_checks, g_failed, g_core_runs;
static void ok(int c, const char *what) {
  g_checks++;
  if (!c) g_failed++, printf("FAIL %s\n", what);
}

static void stub_refs(void *core, const float *in, const float *const *refs, uint32_t k, float *out, uint32_t n) {
  (void)core;
  for (uint32_t i = 0; i < n; i++) {
    float y = in[i];
    for (uint32_t j = 0; j < k; j++)
      if (refs[j]) y += (float)(j + 1u) * refs[j][i];
    out[i] = y;
  }
}

static void core_run_spy(void *c, const float *key, const float *il, const float *ir, float *ol, float *orr, uint32_t n) {
  g_core_runs++;
  OMX_DUCKER_CORE.run(c, key, il, ir, ol, orr, n);
}
static struct omx_face_core SPY_CORE;

static const char *G_FEATURES[] = {OMX_DUCKER_CLAP_FEATURES, NULL};
static struct omx_face G_FACE = {OMX_FACE_TABLES(DUCKER), .features = G_FEATURES, .core = &SPY_CORE,
                                 .refs_symbol = "refs", .refs_channels = K, .run_refs = stub_refs};
static const struct omx_face G_STEREO = {OMX_FACE_TABLES(DUCKER), .features = G_FEATURES, .core = &OMX_DUCKER_CORE,
                                         .key_symbol = "key"};
static const struct omx_clap_face G_CLAP = OMX_CLAP_FACE(&G_FACE, G_FEATURES, OMX_DUCKER_CLAP_ID, OMX_DUCKER_NAME,
                                                         OMX_DUCKER_VENDOR, OMX_DUCKER_URL, OMX_DUCKER_VERSION,
                                                         OMX_DUCKER_DESCRIPTION);
static const struct omx_clap_face G_CLAP_ST = OMX_CLAP_FACE(&G_STEREO, G_FEATURES, OMX_DUCKER_CLAP_ID, OMX_DUCKER_NAME,
                                                            OMX_DUCKER_VENDOR, OMX_DUCKER_URL, OMX_DUCKER_VERSION,
                                                            OMX_DUCKER_DESCRIPTION);

static const void *h_ext(const clap_host_t *h, const char *id) { (void)h, (void)id; return NULL; }
static void h_noop(const clap_host_t *h) { (void)h; }
static uint32_t ev_size(const clap_input_events_t *l) { (void)l; return 0; }
static const clap_event_header_t *ev_get(const clap_input_events_t *l, uint32_t i) { (void)l, (void)i; return NULL; }
static bool ev_push(const clap_output_events_t *l, const clap_event_header_t *e) { (void)l, (void)e; return true; }

static const clap_plugin_t *open_face(const struct omx_clap_face *cf) {
  static clap_host_t host = {CLAP_VERSION_INIT, NULL, "face-refs", "openmixer", "", "0.1", h_ext, h_noop, h_noop, h_noop};
  const clap_plugin_factory_t *f = omx_clap_face_factory(cf, CLAP_PLUGIN_FACTORY_ID);
  const clap_plugin_t *p = f->create_plugin(f, &host, OMX_DUCKER_CLAP_ID);
  if (!p || !p->init(p) || !p->activate(p, 48000.0, 1, 4096) || !p->start_processing(p)) return NULL;
  return p;
}

int main(void) {
  SPY_CORE = OMX_DUCKER_CORE;
  SPY_CORE.run = core_run_spy;
  omx_clap_face_init("");
  const clap_plugin_t *p = open_face(&G_CLAP);
  ok(p != NULL, "the referenced face opens and activates");
  if (!p) return 1;
  const clap_plugin_audio_ports_t *ap = (const clap_plugin_audio_ports_t *)p->get_extension(p, CLAP_EXT_AUDIO_PORTS);
  clap_audio_port_info_t pi;
  ok(ap->count(p, true) == 2 && ap->count(p, false) == 1, "two inputs (main, references), one output");
  ok(ap->get(p, 0, true, &pi) && pi.channel_count == 1 && pi.port_type && !strcmp(pi.port_type, CLAP_PORT_MONO) &&
         (pi.flags & CLAP_AUDIO_PORT_IS_MAIN),
     "the main in is mono and main");
  ok(ap->get(p, 1, true, &pi) && pi.channel_count == K && pi.port_type == NULL && !strcmp(pi.name, "refs") &&
         !(pi.flags & CLAP_AUDIO_PORT_IS_MAIN),
     "the references are one port of the kernel's 8 legs, no port type");
  ok(ap->get(p, 0, false, &pi) && pi.channel_count == 1 && !strcmp(pi.port_type, CLAP_PORT_MONO), "the main out is mono");

  float in[N], out[N], legs[K][N];
  for (uint32_t i = 0; i < N; i++) in[i] = 0.001f * (float)i;
  for (uint32_t j = 0; j < K; j++)
    for (uint32_t i = 0; i < N; i++) legs[j][i] = (float)(1u << j) * 1e-3f;
  clap_input_events_t ie = {NULL, ev_size, ev_get};
  clap_output_events_t oe = {NULL, ev_push};
  for (uint32_t handed = 0; handed <= K; handed += 4u) {
    for (int port = 0; port < 2; port++) {
      if (!port && handed) continue;
      float *ib[1] = {in}, *ob[1] = {out}, *rb[K];
      for (uint32_t j = 0; j < K; j++) rb[j] = legs[j];
      clap_audio_buffer_t ai[2] = {{ib, NULL, 1, 0, 0}, {rb, NULL, handed, 0, 0}}, ao = {ob, NULL, 1, 0, 0};
      clap_process_t pr = {.frames_count = N, .audio_inputs = ai, .audio_outputs = &ao, .audio_inputs_count = port ? 2u : 1u,
                           .audio_outputs_count = 1, .in_events = &ie, .out_events = &oe};
      ok(p->process(p, &pr) != CLAP_PROCESS_ERROR, "a mono main is processed");
      int good = 1;
      for (uint32_t i = 0; i < N; i++) {
        float want = in[i];
        for (uint32_t j = 0; port && j < handed; j++) want += (float)(j + 1u) * legs[j][i];
        good &= out[i] == want;
      }
      char what[96];
      snprintf(what, sizeof what, "%s: each leg reaches its slot, the rest are NULL", !port ? "no reference port" : handed == 4 ? "4 legs" : handed ? "8 legs" : "a port of 0 legs");
      ok(good, what);
    }
  }
  ok(g_core_runs == 0, "run_refs runs, never the core's stereo run");
  p->stop_processing(p), p->deactivate(p), p->destroy(p);

  const clap_plugin_t *q = open_face(&G_CLAP_ST);
  const clap_plugin_audio_ports_t *aq = q ? (const clap_plugin_audio_ports_t *)q->get_extension(q, CLAP_EXT_AUDIO_PORTS) : NULL;
  ok(aq && aq->get(q, 0, true, &pi) && pi.channel_count == 2 && !strcmp(pi.port_type, CLAP_PORT_STEREO),
     "an unreferenced face keeps its stereo main");
  ok(aq && aq->get(q, 1, true, &pi) && pi.channel_count == 1 && !strcmp(pi.name, "key"), "and its mono key");
  if (q) q->stop_processing(q), q->deactivate(q), q->destroy(q);
  omx_clap_face_deinit();
  printf("face-refs: %d checks, %d failed\n", g_checks, g_failed);
  return g_failed ? 1 : 0;
}
