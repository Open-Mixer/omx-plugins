// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * meter-law.c [plugin id ...] : what a meter must show (docs/meters.md), judged on every plugin of the shipped list that
 * has one. No plugin is named here and no reading is recorded: a plugin is judged from the day it stands in the list.
 *
 * The plugin plays drawn blocks as a host gives them: 1 to 300 frames, two unequal legs whose level steps between
 * silence and +6 dBFS, values drawn over their travel and moved between blocks, bypass on and off, a key there or not,
 * and now and then a sample that is no sound (NaN, infinite, beyond 2^20). Its core, called beside it without a face,
 * plays the same blocks with 0 in the place of such a sample. After every block:
 *   a level is the peak of its leg of that block in dBFS, measured here, never below the meter's minimum;
 *   a reading is the core's; while bypassed it is 0 for a gain reduction and the minimum for a level;
 *   the sound of a block that is not bypassed is the core's, bit for bit: a bad sample is over when it is over, for the
 *   sound and for every meter.
 *
 * Exit 0: every law held, 1: one broke, 2: nothing was judged.
 */
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <clap/clap.h>
#include <omx-clap/meters.h>
#include <omx-dsp/definitions.h>
#include <omx-dsp/denormal.h>
#include <omx-plugins/clap_face.h>
#include <omx-plugins/clap_static.h>

enum { FRAMES = 300, BLOCKS = 320, SETTINGS = 4 }; /* setting 0 is the declared defaults, the others are drawn */
static const float NO_SOUND[] = {NAN, INFINITY, -INFINITY, 3e38f, -1e30f};

/* ---- the laws' count, and where the run is ------------------------------------------------------ */
static struct { const char *id; double rate; uint32_t setting, block; } at;
static uint32_t broke, told; /* told starts again with each plugin: four lines of one say enough */
static uint64_t blocks, planted;

__attribute__((format(printf, 2, 3))) static bool law(bool ok, const char *fmt, ...) {
  if (ok) return true;
  broke++;
  if (told++ < 4u) {
    va_list a;
    va_start(a, fmt);
    printf("FAIL meter-law %s, %g Hz, setting %u, block %u: ", at.id, at.rate, at.setting, at.block);
    vprintf(fmt, a), puts("");
    va_end(a);
  }
  return false;
}

/* ---- drawn numbers: one stream for a plugin, rate and setting, so a break is the same on every run ---- */
static uint64_t stream;
static void stream_begin(void) {
  stream = 14695981039346656037u;
  for (const char *c = at.id; *c; c++) stream = (stream ^ (unsigned char)*c) * 1099511628211u;
  stream = (stream ^ (uint64_t)at.rate) * 1099511628211u + at.setting;
}
static uint64_t bits(void) { /* splitmix64 */
  uint64_t z = (stream += 0x9E3779B97F4A7C15u);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9u;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBu;
  return z ^ (z >> 31);
}
static double unit(void) { return (double)(bits() >> 11) * 0x1p-53; }
static uint32_t below(uint32_t n) { return (uint32_t)(bits() % n); }

static float draw_value(const clap_param_info_t *q) {
  const double u = unit(), v = q->min_value + unit() * (q->max_value - q->min_value);
  if (u < 0.4) return (float)(u < 0.1 ? q->min_value : u < 0.2 ? q->max_value : q->default_value);
  return (float)(q->flags & CLAP_PARAM_IS_STEPPED ? floor(v + 0.5) : v);
}

/* One leg's sound: a tone with noise in it, at a level that is drawn again every few blocks. */
struct voice { double amp, noise, step, phase; };
static void voice_draw(struct voice *q) {
  q->amp = unit() < 0.15 ? 0.0 : pow(10.0, (6.0 - 66.0 * unit() * unit()) / 20.0);
  q->noise = unit();
  q->step = 6.283185307179586 * 40.0 * pow(400.0, unit()) / at.rate;
}
static float voice_next(struct voice *q) {
  q->phase = fmod(q->phase + q->step, 6.283185307179586);
  return (float)(q->amp * (q->noise * (2.0 * unit() - 1.0) + (1.0 - q->noise) * sin(q->phase)));
}

/* ---- the host --------------------------------------------------------------------------------------- */
static const void *h_ext(const clap_host_t *h, const char *id) { return (void)h, (void)id, NULL; }
static void h_noop(const clap_host_t *h) { (void)h; }
static const clap_host_t HOST = {CLAP_VERSION_INIT, NULL, "meter-law", "", "", "", h_ext, h_noop, h_noop, h_noop};

static clap_event_param_value_t *ev; /* the next block's values */
static uint32_t ev_count;
static uint32_t ev_size(const clap_input_events_t *l) { return (void)l, ev_count; }
static const clap_event_header_t *ev_get(const clap_input_events_t *l, uint32_t i) { return (void)l, &ev[i].header; }
static bool ev_push(const clap_output_events_t *l, const clap_event_header_t *e) { return (void)l, (void)e, true; }
static const clap_input_events_t IN = {NULL, ev_size, ev_get};
static const clap_output_events_t OUT = {NULL, ev_push};

/* Parameter `q`'s value for the next block, to the plugin and into `v`, the core's; a value the plugin only tells stays. */
static void send(const clap_param_info_t *q, float *v, float value) {
  if (q->flags & CLAP_PARAM_IS_READONLY) return;
  *v = value;
  ev[ev_count++] = (clap_event_param_value_t){
      {sizeof *ev, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0}, q->id, NULL, -1, -1, -1, -1, value};
}

/* ---- the judge --------------------------------------------------------------------------------------- */
/* The peak of a leg in dBFS: fmax leaves a NaN out, and an infinite sample is an infinite peak. */
static double peak_db(const float *x, uint32_t n, double least) {
  double top = 0.0;
  for (uint32_t i = 0; i < n; i++) top = fmax(top, fabs((double)x[i]));
  return top > 0.0 ? fmax(20.0 * log10(top), least) : least;
}

/* Every meter after a block of `n` frames. `live` counts, per value, the blocks in which it had something to show. */
static void meters_judge(const clap_plugin_t *p, const struct omx_face *f, const void *core, bool off, float (*in)[FRAMES],
                         float (*out)[FRAMES], uint32_t n, uint32_t *live) {
  const clap_plugin_meters_t *meters = p->get_extension(p, CLAP_EXT_METERS);
  for (uint32_t m = 0; m < f->meter_count; m++) {
    const struct omx_face_meter *row = &f->meters[m];
    const double rest = row->kind == OMX_FACE_METER_KIND_GAIN_REDUCTION ? 0.0 : row->min;
    double got[2] = {NAN, NAN};
    law(meters->get_values(p, m, got, row->channels) == row->channels, "%s has no value after a block", row->name);
    for (uint32_t c = 0; c < row->channels; c++) {
      const bool read = row->source == OMX_FACE_METER_READ;
      const double want = read ? (off ? rest : (double)f->core->meter(core, m))
                               : peak_db((row->source == OMX_FACE_METER_IN ? in : out)[c], n, row->min);
      law(got[c] == want || (!read && fabs(got[c] - want) < 1e-6), "%s, channel %u reads %.9g, not %.9g%s", row->name, c,
          got[c], want, off ? " (bypassed)" : "");
      live[row->at + c] += want != rest;
    }
  }
}

/* One run of the plugin `at` names, at its rate and setting, and of the core `f` names beside it. */
static void play(const clap_plugin_factory_t *factory, const struct omx_face *f, uint32_t *live) {
  static float raw[3][FRAMES], clean[3][FRAMES], out[2][FRAMES], want[2][FRAMES]; /* left, right, key */
  float *legs[] = {raw[0], raw[1]}, *key[] = {raw[2]}, *to[] = {out[0], out[1]};
  const clap_audio_buffer_t ib[] = {{legs, NULL, 2, 0, 0}, {key, NULL, 1, 0, 0}};
  clap_audio_buffer_t ob = {to, NULL, 2, 0, 0};
  struct voice voice[3] = {{0}};
  const uint32_t count = f->param_count + 1u; /* the bypass is the last */
  clap_param_info_t *info = calloc(count, sizeof *info);
  float *v = calloc(count, sizeof *v);
  void *core = memset(malloc(f->core->size), 0xA5, f->core->size); /* a core clears its own memory */
  ev = calloc(count, sizeof *ev), ev_count = 0;
  stream_begin();
  const clap_plugin_t *p = factory->create_plugin(factory, &HOST, at.id);
  const bool on = p && p->init(p) && p->activate(p, at.rate, 1, FRAMES) && p->start_processing(p) && f->core->init(core, (uint32_t)at.rate);
  if (!law(on, "does not start")) exit(1);
  const clap_plugin_params_t *params = p->get_extension(p, CLAP_EXT_PARAMS);
  for (uint32_t i = 0; i < count; i++)
    if (law(params->get_info(p, i, &info[i]), "parameter %u of %u is not there", i, count)) v[i] = (float)info[i].default_value;

  for (at.block = 0; at.block < BLOCKS; at.block++, blocks++) {
    const uint32_t n = 1u + below(FRAMES);
    const bool off = at.block / 16u % 5u == 2u, keyed = f->key_symbol && at.block / 32u % 2u;
    if (at.setting && !at.block)
      for (uint32_t i = 0; i < f->param_count; i++) send(&info[i], &v[i], draw_value(&info[i]));
    if (at.setting && at.block && !below(8u)) {
      const uint32_t i = below(f->param_count);
      send(&info[i], &v[i], draw_value(&info[i]));
    }
    if ((v[f->param_count] > 0.5f) != off) send(&info[f->param_count], &v[f->param_count], off);
    for (uint32_t c = 0; c < 3u; c++) {
      if (at.block % 8u == 0) voice_draw(&voice[c]);
      for (uint32_t i = 0; i < n; i++) raw[c][i] = clean[c][i] = voice_next(&voice[c]);
    }
    for (uint32_t k = below(12u) ? 0 : 1u + below(3u); k; k--, planted++) {
      const uint32_t c = below(keyed ? 3u : 2u), i = below(n);
      raw[c][i] = NO_SOUND[below(sizeof NO_SOUND / sizeof *NO_SOUND)], clean[c][i] = 0.0f;
    }

    const clap_process_t pr = {-1, n, NULL, ib, &ob, keyed ? 2u : 1u, 1u, &IN, &OUT};
    law(p->process(p, &pr) != CLAP_PROCESS_ERROR, "process answers an error");
    ev_count = 0;
    if (omx_face_reads_tempo(f)) f->tempo(core, 0.0); /* the host gives no transport */
    f->core->resolve(core, v, off);
    f->core->run(core, keyed ? clean[2] : NULL, clean[0], clean[1], want[0], want[1], n);
    for (uint32_t c = 0; c < 2u && !off; c++)
      law(memcmp(out[c], want[c], n * sizeof **out) == 0, "the sound of leg %u is not its core's", c);
    meters_judge(p, f, core, off, raw, out, n, live);
  }
  p->stop_processing(p), p->deactivate(p), p->destroy(p);
  free(info), free(v), free(core), free(ev);
}

/* Every declared rate and every setting of one plugin; whether it has a meter. */
static bool judge(const struct omx_clap_static_plugin *row) {
  uint32_t live[64] = {0}; /* omx_meter_ring's own bound is lower */
  at.id = row->id, at.rate = 0, at.setting = at.block = told = 0;
  row->entry->init("");
  const clap_plugin_factory_t *factory = row->entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
  const clap_plugin_t *p = factory->create_plugin(factory, &HOST, row->id);
  if (!law(p && p->init(p), "cannot be made")) exit(1);
  const clap_plugin_meters_t *meters = p->get_extension(p, CLAP_EXT_METERS);
  const uint32_t offered = meters ? meters->count(p) : 0;
  p->destroy(p);
  const struct omx_face *f = factory->create_plugin == omx_clap_face_create ? ((const struct omx_clap_face *)factory)->face : NULL;
  const bool mine = f && !f->refs_symbol; /* the shared face with two legs; nothing else has a meter */
  law(mine || !offered, "its %u meters are not judged: teach this file its face", offered);
  law(!f || f->meter_count == offered, "%u meters declared, %u offered", f ? f->meter_count : 0, offered);
  if (mine && offered) {
    for (uint32_t r = 0; r < OMX_DECLARED_RATE_COUNT; r++)
      for (at.rate = OMX_DECLARED_RATES[r], at.setting = 0; at.setting < SETTINGS; at.setting++) play(factory, f, live);
    for (uint32_t m = 0; m < offered; m++)
      for (uint32_t c = 0; c < f->meters[m].channels; c++)
        law(live[f->meters[m].at + c], "%s, channel %u never had anything to show", f->meters[m].name, c);
  }
  row->entry->deinit();
  return offered != 0;
}

int main(int argc, char **argv) {
  uint32_t judged = 0;
  omx_denormals_off(); /* the core beside the plugin runs in the mode the face sets */
  for (uint32_t i = 0; i < OMX_CLAP_STATIC_COUNT; i++) {
    bool named = argc < 2;
    for (int a = 1; a < argc; a++) named |= !strcmp(argv[a], OMX_CLAP_STATIC_PLUGINS[i].id);
    judged += named && judge(&OMX_CLAP_STATIC_PLUGINS[i]);
  }
  printf("%s meter-law: %u plugins with a meter, of %u shipped; %llu blocks with %llu samples that are no sound; %u laws broke\n",
         broke || !judged ? "FAIL" : "PASS", judged, OMX_CLAP_STATIC_COUNT, (unsigned long long)blocks, (unsigned long long)planted, broke);
  return broke ? 1 : judged ? 0 : 2;
}
