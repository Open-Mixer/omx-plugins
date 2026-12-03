// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * live-faces-round-trip.c -- the job of omx-hrp and omx-fbs, measured through the doors a host uses: a source with the
 * fault each one corrects (a resonance ringing on a harmonic note for hrp, a growing ring for fbs) played through the LV2
 * face (lilv, its worker answered between blocks), through the CLAP face (dlopen, its request_callback answered by
 * on_main_thread between blocks), and through a second LV2 bundle when one is named (the console's own, --ref).
 *
*   live-faces-round-trip --kind hrp|fbs --rate <Hz> --seconds <s> --lv2 <bundle dir> [--clap <file.clap>]
 *                   [--ref <bundle dir>] [--set <symbol>=<value>]... [--no-worker clap|lv2]
 *
 * Every face gets the same samples in 256-frame blocks and the same control values, set by LV2 port symbol (a CLAP
 * parameter id is its LV2 index less the two audio ports: tools/live-faces.mjs writes both from one table). Printed:
 *
 *   level   the fault's level at the input and at each face's output over the last stretch (a ring), Goertzel, dBFS
 *   bands   how many report slots are on at the end, and the first band's frequency, depth and Q
 *   same    the samples where two faces' outputs differ (0 is byte-identical) and the largest difference
 *
 * Exit 0, else 1 naming the measure, for --expect-cut <dB> (each face of ours attenuates the fault by at least that,
 * with a band on), --expect-pass (each face's output is its input, bit for bit: report mode) and --expect-same (the LV2
 * and the CLAP face give the same bytes). --no-worker never answers that face's ask: the sabotage arm, which a
 * passing --expect-cut must fail.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <clap/clap.h>
#include <lilv/lilv.h>
#include <lv2/core/lv2.h>
#include <lv2/worker/worker.h>

#define BLOCK 256u
#define MAX_SETS 16
#define MAX_PORTS 512

static double g_rate = 48000.0, g_seconds = 12.0;
static const char *g_kind = "hrp";
static struct { char sym[64]; float v; } g_sets[MAX_SETS];
static int g_nsets = 0;

static void die(const char *what) { fprintf(stderr, "live-faces-round-trip: %s\n", what); exit(2); }

/* ---- the source and its fault ----------------------------------------------------------------- */

static double g_fault_hz;
/* the measured stretch, the last one before the end: a ring of hrp's (0.9 s), the held ring of fbs's (2 s) */
static double g_window = 2.0;

/* hrp: omx-dsp's live-shell ladder (test/analysis/hrp_lv2.test.c): five harmonics of 216.8 Hz, steady for six seconds
 * (the model learns the note), then the fourth rings 10 dB hot for one second in every three (a note that keeps
 * ringing for good is the instrument's timbre, not a resonance): run it to the end of a ring, 19 s.
 * fbs: omx-dsp's ring (test/analysis/live_shells.test.c): noise at -80 dBFS, a 2500 Hz ring from 0.5 s growing 3 dB
 * per 100 ms from -60 dBFS, held at -15 dBFS to the end: what a feedback loop does. Both deterministic. */
static float *make_source(uint32_t n) {
  float *x = calloc(n, sizeof *x);
  if (!x) die("out of memory");
  uint32_t seed = 12345u;
  if (strcmp(g_kind, "hrp") == 0) {
    static const double ladder[5] = {0.315, 0.14, 0.105, 0.07, 0.056};
    const double f0 = 216.796875, hot = pow(10.0, 10.0 / 20.0);
    g_fault_hz = 4.0 * f0;
    g_window = 0.9;
    for (uint32_t i = 0; i < n; ++i) {
      const double t = i / g_rate, ph = fmod(t - 6.0, 3.0);
      double ring = t < 6.0 || ph >= 1.0 ? 0.0 : 1.0;
      if (ring > 0.0 && ph < 0.05) ring = ph / 0.05;
      if (ring > 0.0 && ph > 0.95) ring = (1.0 - ph) / 0.05;
      double s = 0.0;
      for (int k = 1; k <= 5; ++k) s += ladder[k - 1] * (k == 4 ? 1.0 + ring * (hot - 1.0) : 1.0) * sin(2.0 * M_PI * k * f0 * i / g_rate);
      x[i] = (float)s;
    }
  } else {
    g_fault_hz = 2500.0;
    for (uint32_t i = 0; i < n; ++i) {
      const double t = i / g_rate;
      seed = seed * 1664525u + 1013904223u;
      const double noise = ((double)(seed >> 8) / (double)(1u << 24) - 0.5) * 2.0 * pow(10.0, -80.0 / 20.0);
      double db = t < 0.5 ? -300.0 : -60.0 + 30.0 * (t - 0.5);
      if (db > -15.0) db = -15.0;
      x[i] = (float)(pow(10.0, db / 20.0) * sin(2.0 * M_PI * g_fault_hz * t) + noise);
    }
  }
  return x;
}

/* the level at `hz` over the last g_window seconds, dBFS of a full-scale sine */
static double level_db(const float *x, uint32_t n, double hz) {
  uint32_t len = (uint32_t)(g_window * g_rate);
  if (len > n) len = n;
  const float *y = x + (n - len);
  double re = 0.0, im = 0.0;
  for (uint32_t i = 0; i < len; ++i) {
    const double w = 0.5 - 0.5 * cos(2.0 * M_PI * i / (len - 1)); /* Hann */
    re += w * y[i] * cos(2.0 * M_PI * hz * i / g_rate);
    im -= w * y[i] * sin(2.0 * M_PI * hz * i / g_rate);
  }
  const double amp = 2.0 * sqrt(re * re + im * im) / (0.5 * len);
  return amp > 1e-12 ? 20.0 * log10(amp) : -240.0;
}

/* ---- one face's result ------------------------------------------------------------------------ */

struct result {
  const char *name;
  float *out;
  int on;
  float freq, depth, q;
};

/* ---- LV2 through lilv, the worker answered between blocks ------------------------------------- */

static struct {
  uint32_t size;
  unsigned char data[1u << 16];
  int pending;
} g_job, g_resp;

static LV2_Worker_Status schedule_work(LV2_Worker_Schedule_Handle h, uint32_t size, const void *data) {
  (void)h;
  if (size > sizeof g_job.data || g_job.pending) return LV2_WORKER_ERR_NO_SPACE;
  memcpy(g_job.data, data, size);
  g_job.size = size;
  g_job.pending = 1;
  return LV2_WORKER_SUCCESS;
}

static LV2_Worker_Status respond(LV2_Worker_Respond_Handle h, uint32_t size, const void *data) {
  (void)h;
  if (size > sizeof g_resp.data) return LV2_WORKER_ERR_NO_SPACE;
  memcpy(g_resp.data, data, size);
  g_resp.size = size;
  g_resp.pending = 1;
  return LV2_WORKER_SUCCESS;
}

static float set_or(const char *sym, float dflt) {
  for (int i = 0; i < g_nsets; ++i)
    if (strcmp(g_sets[i].sym, sym) == 0) return g_sets[i].v;
  return dflt;
}

/* The LV2 port index of each set symbol in our bundle, for the CLAP ids. */
static int g_set_index[MAX_SETS];
static unsigned g_jobs, g_answers;

static void run_lv2(const char *bundle, const float *src, uint32_t n, struct result *r, bool worker, bool ours) {
  LilvWorld *w = lilv_world_new();
  char *path = realpath(bundle, NULL);
  if (!path) die("no such bundle");
  char uri_s[4096];
  snprintf(uri_s, sizeof uri_s, "file://%s/", path);
  free(path);
  LilvNode *bu = lilv_new_uri(w, uri_s);
  lilv_world_load_specifications(w);
  lilv_world_load_bundle(w, bu);
  const LilvPlugins *all = lilv_world_get_all_plugins(w);
  LilvIter *it = lilv_plugins_begin(all);
  if (lilv_plugins_is_end(all, it)) die("the bundle holds no plugin");
  const LilvPlugin *pl = lilv_plugins_get(all, it);

  LV2_Worker_Schedule sched = {NULL, schedule_work};
  LV2_Feature f_sched = {LV2_WORKER__schedule, &sched};
  const LV2_Feature *features[] = {&f_sched, NULL};
  LilvInstance *inst = lilv_plugin_instantiate(pl, g_rate, features);
  if (!inst) die("lv2: instantiate refused");
  const LV2_Worker_Interface *wi =
      (const LV2_Worker_Interface *)lilv_instance_get_extension_data(inst, LV2_WORKER__interface);

  const uint32_t np = lilv_plugin_get_num_ports(pl);
  if (np > MAX_PORTS) die("too many ports");
  static float ctl[MAX_PORTS];
  float *mins = calloc(np, sizeof *mins), *maxs = calloc(np, sizeof *maxs), *defs = calloc(np, sizeof *defs);
  lilv_plugin_get_port_ranges_float(pl, mins, maxs, defs);
  LilvNode *audio = lilv_new_uri(w, LV2_CORE__AudioPort), *input = lilv_new_uri(w, LV2_CORE__InputPort);
  static float inbuf[BLOCK], outbuf[BLOCK];
  int on_port[64], nslots = 0, f_port = -1, d_port = -1, q_port = -1;
  for (uint32_t i = 0; i < np; ++i) {
    const LilvPort *p = lilv_plugin_get_port_by_index(pl, i);
    const char *sym = lilv_node_as_string(lilv_port_get_symbol(pl, p));
    if (lilv_port_is_a(pl, p, audio)) {
      lilv_instance_connect_port(inst, i, lilv_port_is_a(pl, p, input) ? (void *)inbuf : (void *)outbuf);
      continue;
    }
    ctl[i] = set_or(sym, isnan(defs[i]) ? 0.0f : defs[i]);
    lilv_instance_connect_port(inst, i, &ctl[i]);
    if (ours)
      for (int s = 0; s < g_nsets; ++s)
        if (strcmp(g_sets[s].sym, sym) == 0) g_set_index[s] = (int)i;
    const size_t L = strlen(sym);
    if (L > 3 && strcmp(sym + L - 3, "_on") == 0 && nslots < 64) on_port[nslots++] = (int)i;
    if (strcmp(sym, "band1_freq") == 0) f_port = (int)i;
    if (strcmp(sym, "band1_depth") == 0) d_port = (int)i;
    if (strcmp(sym, "band1_q") == 0) q_port = (int)i;
  }
  lilv_instance_activate(inst);
  for (uint32_t at = 0; at < n; at += BLOCK) {
    const uint32_t m = n - at < BLOCK ? n - at : BLOCK;
    memcpy(inbuf, src + at, m * sizeof(float));
    lilv_instance_run(inst, m);
    memcpy(r->out + at, outbuf, m * sizeof(float));
    if (g_job.pending) {
      g_job.pending = 0;
      ++g_jobs;
      if (worker && wi) {
        ++g_answers;
        wi->work(lilv_instance_get_handle(inst), respond, NULL, g_job.size, g_job.data);
        if (g_resp.pending) {
          g_resp.pending = 0;
          wi->work_response(lilv_instance_get_handle(inst), g_resp.size, g_resp.data);
        }
      }
    }
  }
  r->on = 0;
  for (int s = 0; s < nslots; ++s) r->on += ctl[on_port[s]] > 0.5f;
  r->freq = f_port >= 0 ? ctl[f_port] : NAN;
  r->depth = d_port >= 0 ? ctl[d_port] : NAN;
  r->q = q_port >= 0 ? ctl[q_port] : NAN;
  lilv_instance_deactivate(inst);
  lilv_instance_free(inst);
  free(mins), free(maxs), free(defs);
  lilv_node_free(audio), lilv_node_free(input), lilv_node_free(bu);
  lilv_world_free(w);
}

/* ---- CLAP through dlopen, request_callback answered by on_main_thread between blocks ---------- */

static int g_callback;
static const void *h_ext(const clap_host_t *h, const char *id) { (void)h; (void)id; return NULL; }
static void h_restart(const clap_host_t *h) { (void)h; }
static void h_process(const clap_host_t *h) { (void)h; }
static void h_callback(const clap_host_t *h) { (void)h; g_callback = 1; }

struct evlist {
  clap_event_param_value_t ev[MAX_SETS];
  uint32_t n;
};
static uint32_t ev_size(const clap_input_events_t *l) { return ((const struct evlist *)l->ctx)->n; }
static const clap_event_header_t *ev_get(const clap_input_events_t *l, uint32_t i) {
  return &((const struct evlist *)l->ctx)->ev[i].header;
}
static bool ev_push(const clap_output_events_t *l, const clap_event_header_t *e) { (void)l; (void)e; return true; }

static void run_clap(const char *file, const float *src, uint32_t n, struct result *r, bool worker) {
  void *so = dlopen(file, RTLD_NOW | RTLD_LOCAL);
  if (!so) die(dlerror());
  const clap_plugin_entry_t *e = (const clap_plugin_entry_t *)dlsym(so, "clap_entry");
  if (!e || !e->init(file)) die("clap: no entry");
  const clap_plugin_factory_t *f = (const clap_plugin_factory_t *)e->get_factory(CLAP_PLUGIN_FACTORY_ID);
  const clap_plugin_descriptor_t *d = f->get_plugin_descriptor(f, 0);
  static clap_host_t host = {CLAP_VERSION_INIT, NULL, "live-faces-round-trip", "openmixer", "", "0", h_ext, h_restart, h_process, h_callback};
  const clap_plugin_t *p = f->create_plugin(f, &host, d->id);
  if (!p || !p->init(p) || !p->activate(p, g_rate, 1, BLOCK) || !p->start_processing(p)) die("clap: refused to start");
  const clap_plugin_params_t *params = (const clap_plugin_params_t *)p->get_extension(p, CLAP_EXT_PARAMS);

  static struct evlist evs;
  evs.n = 0;
  for (int s = 0; s < g_nsets; ++s) {
    if (g_set_index[s] < 2) die("clap: a --set symbol is no control of the LV2 face");
    clap_event_param_value_t *v = &evs.ev[evs.n++];
    *v = (clap_event_param_value_t){{sizeof *v, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0},
                                    (clap_id)(g_set_index[s] - 2), NULL, -1, -1, -1, -1, g_sets[s].v};
  }
  const clap_input_events_t in_ev = {&evs, ev_size, ev_get};
  const clap_output_events_t out_ev = {NULL, ev_push};
  static float inbuf[BLOCK], outbuf[BLOCK];
  float *ins[1] = {inbuf}, *outs[1] = {outbuf};
  clap_audio_buffer_t ain = {ins, NULL, 1, 0, 0}, aout = {outs, NULL, 1, 0, 0};
  for (uint32_t at = 0; at < n; at += BLOCK) {
    const uint32_t m = n - at < BLOCK ? n - at : BLOCK;
    memcpy(inbuf, src + at, m * sizeof(float));
    clap_process_t proc = {(int64_t)at, m, NULL, &ain, &aout, 1, 1, &in_ev, &out_ev};
    if (p->process(p, &proc) != CLAP_PROCESS_CONTINUE) die("clap: process failed");
    evs.n = 0; /* the values were sent with the first block */
    memcpy(r->out + at, outbuf, m * sizeof(float));
    if (g_callback) {
      g_callback = 0;
      if (worker) p->on_main_thread(p);
    }
  }
  r->on = 0;
  r->freq = r->depth = r->q = NAN;
  clap_param_info_t info;
  for (uint32_t i = 0; params && i < params->count(p); ++i) {
    double v = 0.0;
    if (!params->get_info(p, i, &info) || !params->get_value(p, info.id, &v)) continue;
    const size_t L = strlen(info.name);
    if (L > 3 && strcmp(info.name + L - 3, " On") == 0) r->on += v > 0.5;
    if (strcmp(info.name, "Band 1 Frequency") == 0) r->freq = (float)v;
    if (strcmp(info.name, "Band 1 Depth") == 0) r->depth = (float)v;
    if (strcmp(info.name, "Band 1 Q") == 0) r->q = (float)v;
  }
  p->stop_processing(p);
  p->deactivate(p);
  p->destroy(p);
  e->deinit();
  dlclose(so);
}

/* ---- the comparisons -------------------------------------------------------------------------- */

static uint32_t differ(const float *a, const float *b, uint32_t n, double *max) {
  uint32_t k = 0;
  *max = 0.0;
  for (uint32_t i = 0; i < n; ++i)
    if (memcmp(&a[i], &b[i], sizeof(float)) != 0) {
      ++k;
      const double d = fabs((double)a[i] - (double)b[i]);
      if (d > *max) *max = d;
    }
  return k;
}

int main(int argc, char **argv) {
  const char *lv2 = NULL, *clap = NULL, *ref = NULL, *no_worker = "";
  double expect_cut = NAN;
  bool expect_pass = false, expect_same = false;
  for (int i = 1; i < argc; ++i) {
    const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
    if (strcmp(a, "--kind") == 0 && v) g_kind = v, ++i;
    else if (strcmp(a, "--rate") == 0 && v) g_rate = atof(v), ++i;
    else if (strcmp(a, "--seconds") == 0 && v) g_seconds = atof(v), ++i;
    else if (strcmp(a, "--lv2") == 0 && v) lv2 = v, ++i;
    else if (strcmp(a, "--clap") == 0 && v) clap = v, ++i;
    else if (strcmp(a, "--ref") == 0 && v) ref = v, ++i;
    else if (strcmp(a, "--no-worker") == 0 && v) no_worker = v, ++i;
    else if (strcmp(a, "--expect-cut") == 0 && v) expect_cut = atof(v), ++i;
    else if (strcmp(a, "--expect-pass") == 0) expect_pass = true;
    else if (strcmp(a, "--expect-same") == 0) expect_same = true;
    else if (strcmp(a, "--set") == 0 && v && g_nsets < MAX_SETS) {
      const char *eq = strchr(v, '=');
      if (!eq || (size_t)(eq - v) >= sizeof g_sets[0].sym) die("--set <symbol>=<value>");
      memcpy(g_sets[g_nsets].sym, v, (size_t)(eq - v));
      g_sets[g_nsets].sym[eq - v] = 0;
      g_sets[g_nsets++].v = (float)atof(eq + 1);
      ++i;
    } else die("usage: --kind hrp|fbs --rate <Hz> --seconds <s> --lv2 <bundle> [--clap <file>] [--ref <bundle>] [--set s=v]...");
  }
  if (!lv2) die("--lv2 is required");
  const uint32_t n = (uint32_t)(g_rate * g_seconds);
  float *src = make_source(n);
  struct result r[3] = {{"lv2", NULL, 0, 0, 0, 0}, {"clap", NULL, 0, 0, 0, 0}, {"ref", NULL, 0, 0, 0, 0}};
  for (int k = 0; k < 3; ++k)
    if (!(r[k].out = calloc(n, sizeof(float)))) die("out of memory");
  run_lv2(lv2, src, n, &r[0], strcmp(no_worker, "lv2") != 0, true);
  if (clap) run_clap(clap, src, n, &r[1], strcmp(no_worker, "clap") != 0);
  if (ref) run_lv2(ref, src, n, &r[2], true, false);

  const double in_db = level_db(src, n, g_fault_hz);
  printf("%s %.0f Hz, %.1f s, fault %.0f Hz: input %.2f dBFS\n", g_kind, g_rate, g_seconds, g_fault_hz, in_db);
  printf("  lv2 worker: %u asks, %u answered\n", g_jobs, g_answers);
  int fail = 0;
  for (int k = 0; k < 3; ++k) {
    if ((k == 1 && !clap) || (k == 2 && !ref)) continue;
    const double out_db = level_db(r[k].out, n, g_fault_hz);
    printf("  %-4s output %.2f dBFS (%+.2f dB), bands on %d, band 1 %.1f Hz %.2f dB Q %.2f\n", r[k].name, out_db,
           out_db - in_db, r[k].on, r[k].freq, r[k].depth, r[k].q);
    if (k == 2) continue;
    if (!isnan(expect_cut) && (out_db - in_db > -expect_cut || r[k].on < 1)) {
      printf("FAIL %s: the fault is down %.2f dB with %d bands on, expected at least %.2f dB and a band\n", r[k].name,
             in_db - out_db, r[k].on, expect_cut);
      fail = 1;
    }
    if (expect_pass) {
      double mx;
      const uint32_t dk = differ(src, r[k].out, n, &mx);
      printf("  %-4s passes the input: %u samples differ (max %.3g)\n", r[k].name, dk, mx);
      if (dk) { printf("FAIL %s: report mode changed the audio\n", r[k].name); fail = 1; }
    }
  }
  if (clap) {
    double mx;
    const uint32_t dk = differ(r[0].out, r[1].out, n, &mx);
    printf("  same lv2/clap: %u of %u samples differ (max %.3g)\n", dk, n, mx);
    if (expect_same && dk) { printf("FAIL the LV2 and the CLAP face differ\n"); fail = 1; }
  }
  if (ref) {
    double mx;
    const uint32_t dk = differ(r[0].out, r[2].out, n, &mx);
    printf("  same lv2/ref: %u of %u samples differ (max %.3g)\n", dk, n, mx);
  }
  printf("%s\n", fail ? "RED" : "GREEN");
  return fail;
}
