// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * preset-figures.c — runs a factory preset's parameter values through omx-dsp's instance face (the kernel the
 * plugin's CLAP and LV2 faces call) on a measuring signal and prints what it measured, one `key value` line each.
 * tools/test/preset-figures.mjs builds it once per kernel, passes the preset's values, and holds the figures.
 *
 *   preset-figures name=value ...        (the build picks the kernel: -DFIG_EQ=8, -DFIG_EQ=16, -DFIG_DRIVE, -DFIG_CHORUS,
 *                                         or -DFIG_RELEASE with a plugin's core: -DFIG_CORE_H="omx_<k>_core.h"
 *                                         -DFIG_FACE=OMX_<K>_CORE -DFIG_TABLE=OMX_<K>_PARAMS -DFIG_COUNT=OMX_<K>_PARAM_COUNT)
 *
 * eq     gain_<f>_hz: the level change at tone <f> Hz (dB) for each f in argv `probe=<f>` (EQ on against the same tone through the flat kernel's default)
 * drive  h1_dbfs, h2_dbc, h3_dbc: a 1 kHz sine at -12 dBFS, the fundamental and its 2nd and 3rd harmonics (dBc)
 * chorus lr_null_db, lr_rms_db: a mono sine on both legs; the RMS of L - R against the RMS of L (dB), and L against R (dB)
 * release reduction_db, t50_ms, t1_ms, cf_t50_ms, cf_t1_ms, latency: the RELEASE, through the plugin's own core (its
 *        omx_<k>_core.h, the binding both faces call, through its struct omx_face_core). A 1 kHz tone 20 dB over the
 *        threshold (by RMS, or by peak with argv `peak=1`) for argv `hold=<ms>` (default 200), then the same tone 40 dB
 *        under the threshold for 12 s, the profile of argv `profile=` (a COMP_RELEASE_MODES index). The gain is read on
 *        every 1 ms window (one whole cycle); reduction_db is the reduction at the end of the hold against the settled
 *        quiet gain, t50_ms and t1_ms the time from the step to 50 % and to 1 % of it left. cf_t50_ms and cf_t1_ms
 *        are the same two times of the release word's closed form (omx_env_program_release, omx_envelope.h): the fast
 *        and the slow component at their declared share, the slow time constant slowMin + m (slowMax - slowMin), the
 *        memory m charged through PROGRAM_RELEASE_CHARGE_MS for the hold and discharged through
 *        PROGRAM_RELEASE_DISCHARGE_MS after it, every constant the kernel's declared OMX_PROGRAM_RELEASE_* (0 when
 *        the release mode is fixed, which has no such form). latency is the samples the core reports.
 *
 * Every tone is a whole number of cycles in the window read, so a single DFT bin reads it exactly.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(FIG_EQ) && FIG_EQ == 8
#include "eq8_params.h"
#define TABLE OMX_EQ8_PARAMS
#define COUNT OMX_EQ8_PARAM_COUNT
#include <omx-dsp/fx/eq_instance.h>
#elif defined(FIG_EQ) && FIG_EQ == 16
#include "eq16_params.h"
#define TABLE OMX_EQ16_PARAMS
#define COUNT OMX_EQ16_PARAM_COUNT
#include <omx-dsp/fx/eq_instance.h>
#elif defined(FIG_DRIVE)
#include "drive_params.h"
#define TABLE OMX_DRIVE_PARAMS
#define COUNT OMX_DRIVE_PARAM_COUNT
#include <omx-dsp/fx/drive_instance.h>
#elif defined(FIG_RELEASE)
#include FIG_CORE_H
#define TABLE FIG_TABLE
#define COUNT FIG_COUNT
#elif defined(FIG_CHORUS)
#include "chorus_params.h"
#define TABLE OMX_CHORUS_PARAMS
#define COUNT OMX_CHORUS_PARAM_COUNT
#include <omx-dsp/fx/chorus_instance.h>
#else
#error "build with -DFIG_EQ=8, -DFIG_EQ=16, -DFIG_DRIVE, -DFIG_CHORUS or -DFIG_RELEASE"
#endif

#define SR 48000.0
#define BLOCK 512
#define SETTLE 48000 /* 1 s the processor settles, unread */
#define WINDOW 48000 /* 1 s read: whole cycles of every tone used (1 kHz, 2.5 kHz, 250 Hz) */

static float values[COUNT];

static int index_of(const char *symbol) {
  for (int i = 0; i < COUNT; i++) if (!strcmp(TABLE[i].symbol, symbol)) return i;
  fprintf(stderr, "preset-figures: no parameter '%s'\n", symbol);
  exit(2);
}
static float v(const char *symbol) { return values[index_of(symbol)]; }

/* the DFT bin of x[0..WINDOW) at `hz`, as a magnitude */
__attribute__((unused)) static double bin(const float *x, double hz) {
  double re = 0, im = 0;
  for (int n = 0; n < WINDOW; n++) {
    const double ph = 2.0 * M_PI * hz * n / SR;
    re += x[n] * cos(ph);
    im += x[n] * sin(ph);
  }
  return 2.0 * hypot(re, im) / WINDOW;
}
__attribute__((unused)) static double rms(const float *x) {
  double s = 0;
  for (int n = 0; n < WINDOW; n++) s += (double)x[n] * x[n];
  return sqrt(s / WINDOW);
}
/* the energy of one 1 ms window of x */
__attribute__((unused)) static double energy(const float *x) {
  double s = 0;
  for (int n = 0; n < (int)(SR / 1000.0); n++) s += (double)x[n] * x[n];
  return s;
}
static double db(double a) { return 20.0 * log10(a > 1e-30 ? a : 1e-30); }

__attribute__((unused)) static void tone(float *x, int n, double hz, double amp) {
  for (int i = 0; i < n; i++) x[i] = (float)(amp * sin(2.0 * M_PI * hz * i / SR));
}

#if !defined(FIG_RELEASE)
#define TOTAL (SETTLE + WINDOW)
static float in[TOTAL], inr[TOTAL], outl[TOTAL], outr[TOTAL];
#endif

#if defined(FIG_EQ)
static OmxEqInstance inst;
static void resolve(void) {
  int type[OMX_EQ_INSTANCE_BANDS], on[OMX_EQ_INSTANCE_BANDS];
  float freq[OMX_EQ_INSTANCE_BANDS], gain[OMX_EQ_INSTANCE_BANDS], q[OMX_EQ_INSTANCE_BANDS];
  char name[32];
  for (int b = 0; b < OMX_EQ_INSTANCE_BANDS; b++) {
    snprintf(name, sizeof name, "b%d_type", b + 1); type[b] = (int)lrintf(v(name));
    snprintf(name, sizeof name, "b%d_freq", b + 1); freq[b] = v(name);
    snprintf(name, sizeof name, "b%d_gain", b + 1); gain[b] = v(name);
    snprintf(name, sizeof name, "b%d_q", b + 1); q[b] = v(name);
    snprintf(name, sizeof name, "b%d_on", b + 1); on[b] = (int)lrintf(v(name));
  }
  omx_eq_instance_resolve(&inst, 0, (int)lrintf(v("hpf_on")), v("hpf_freq"), (int)lrintf(v("hpf_slope")), (int)lrintf(v("lpf_on")), v("lpf_freq"), (int)lrintf(v("lpf_slope")), type, freq, gain, q, on);
}
static void run(int n) {
  for (int at = 0; at < n; at += BLOCK) {
    const int f = n - at < BLOCK ? n - at : BLOCK;
    omx_eq_instance_run(&inst, in + at, inr + at, outl + at, outr + at, f);
  }
}
static void init(void) { (void)omx_eq_instance_init(&inst, (float)SR); }
#elif defined(FIG_DRIVE)
static OmxDriveInstance inst;
static void resolve(void) {
  omx_drive_instance_resolve(&inst, 0, v("amount"), v("character"), v("bandFreq"), v("mix"), v("trim"), (int)lrintf(v("curve")), (int)lrintf(v("band")), (int)lrintf(v("autoGain")), (int)lrintf(v("stereoLink")), (int)lrintf(v("hfRolloff")), (int)lrintf(v("oversample")));
}
static void run(int n) {
  for (int at = 0; at < n; at += BLOCK) {
    const int f = n - at < BLOCK ? n - at : BLOCK;
    omx_drive_instance_run(&inst, in + at, inr + at, outl + at, outr + at, f);
  }
}
static void init(void) { (void)omx_drive_instance_init(&inst, (float)SR); }
#elif defined(FIG_RELEASE)
/* the release is read off a step, not a settled tone: main() runs the core itself, through its face table */
static _Alignas(64) unsigned char core[1 << 16];
_Static_assert(sizeof core >= 1, "core storage");
#define MS 48 /* frames in 1 ms at SR, one cycle of the 1 kHz tone */
#define QUIET_MS 12000

/* The release word's closed form (see the header) at its declared profile: the two times, ms, from the step. */
static void closed_form(int mode, double hold_ms, double *t50, double *t1) {
  double fast, smin, smax, share;
  if (mode == OMX_COMP_RELEASE_MODES_OPTO) {
    fast = OMX_PROGRAM_RELEASE_PROFILES_OPTO_FAST_MS; smin = OMX_PROGRAM_RELEASE_PROFILES_OPTO_SLOW_MIN_MS;
    smax = OMX_PROGRAM_RELEASE_PROFILES_OPTO_SLOW_MAX_MS; share = OMX_PROGRAM_RELEASE_PROFILES_OPTO_SHARE_DOUBLE;
  } else if (mode == OMX_COMP_RELEASE_MODES_AUTO) {
    fast = OMX_PROGRAM_RELEASE_PROFILES_AUTO_FAST_MS; smin = OMX_PROGRAM_RELEASE_PROFILES_AUTO_SLOW_MIN_MS;
    smax = OMX_PROGRAM_RELEASE_PROFILES_AUTO_SLOW_MAX_MS; share = OMX_PROGRAM_RELEASE_PROFILES_AUTO_SHARE_DOUBLE;
  } else {
    *t50 = *t1 = 0;
    return;
  }
  const double dt = 1000.0 / SR;
  double m = 1.0 - exp(-hold_ms / OMX_PROGRAM_RELEASE_CHARGE_MS), f = 1.0, sl = 1.0;
  *t50 = *t1 = 0;
  for (double t = dt; t < QUIET_MS; t += dt) {
    f *= exp(-dt / fast);
    sl *= exp(-dt / (smin + m * (smax - smin)));
    m *= exp(-dt / OMX_PROGRAM_RELEASE_DISCHARGE_MS);
    const double left = (1.0 - share) * f + share * sl;
    if (*t50 == 0 && left <= 0.5) *t50 = t;
    if (left <= 0.01) { *t1 = t; return; }
  }
}
#else
static OmxChorusInstance inst;
static void resolve(void) {
  omx_chorus_instance_resolve(&inst, 0, v("spread"), v("rate"), v("depth"), v("voices"), v("mix"));
}
static void run(int n) {
  for (int at = 0; at < n; at += BLOCK) {
    const int f = n - at < BLOCK ? n - at : BLOCK;
    omx_chorus_instance_run(&inst, in + at, inr + at, outl + at, outr + at, f);
  }
}
static void init(void) { (void)omx_chorus_instance_init(&inst, (float)SR); }
#endif

#if !defined(FIG_RELEASE)
/* One tone through a fresh instance at the given values; the window read is the last second. */
static void through(double hz, double amp) {
  init();
  resolve();
  tone(in, TOTAL, hz, amp);
  memcpy(inr, in, sizeof in);
  run(TOTAL);
}
#endif

int main(int argc, char **argv) {
  for (int i = 0; i < COUNT; i++) values[i] = TABLE[i].def;
  double probes[8];
  int nprobes = 0, profile = 0, peak = 0;
  (void)profile; (void)peak;
  for (int a = 1; a < argc; a++) {
    char *eq = strchr(argv[a], '=');
    if (!eq) { fprintf(stderr, "preset-figures: '%s' is not name=value\n", argv[a]); return 2; }
    *eq = 0;
    if ((!strcmp(argv[a], "probe") || !strcmp(argv[a], "hold")) && nprobes < 8) probes[nprobes++] = atof(eq + 1);
    else if (!strcmp(argv[a], "profile")) profile = atoi(eq + 1);
    else if (!strcmp(argv[a], "peak")) peak = atoi(eq + 1);
    else values[index_of(argv[a])] = (float)atof(eq + 1);
  }
#if defined(FIG_EQ)
  /* the same tone with every band off is the flat reference: the kernel's own pass-through level */
  float saved[COUNT];
  memcpy(saved, values, sizeof values);
  for (int p = 0; p < nprobes; p++) {
    char name[32];
    memcpy(values, saved, sizeof values);
    through(probes[p], 0.1);
    const double with = rms(outl + SETTLE);
    for (int b = 1; b <= OMX_EQ_INSTANCE_BANDS; b++) { snprintf(name, sizeof name, "b%d_on", b); values[index_of(name)] = 0; }
    values[index_of("hpf_on")] = 0;
    values[index_of("lpf_on")] = 0;
    through(probes[p], 0.1);
    const double flat = rms(outl + SETTLE);
    printf("gain_%g_hz %.4f\n", probes[p], db(with) - db(flat));
  }
#elif defined(FIG_DRIVE)
  (void)probes; (void)nprobes;
  through(1000.0, pow(10.0, -12.0 / 20.0));
  const double h1 = bin(outl + SETTLE, 1000.0);
  printf("h1_dbfs %.4f\nh2_dbc %.4f\nh3_dbc %.4f\n", db(h1), db(bin(outl + SETTLE, 2000.0) / h1), db(bin(outl + SETTLE, 3000.0) / h1));
#elif defined(FIG_RELEASE)
  double hold_ms = 200;
  for (int p = 0; p < nprobes; p++) hold_ms = probes[p];
  if (FIG_FACE.size > sizeof core) { fprintf(stderr, "preset-figures: the core needs %zu bytes\n", FIG_FACE.size); return 2; }
  const int hold = (int)lrint(hold_ms) * MS, quiet = QUIET_MS * MS, n = hold + quiet;
  float *x = calloc((size_t)n, sizeof *x), *y = calloc((size_t)n, sizeof *y), *yr = calloc((size_t)n, sizeof *yr);
  if (!x || !y || !yr) return 2;
  /* 20 dB over the threshold as the detector reads it: the RMS of a sine is its peak less 3.01 dB */
  const double crest = peak ? 1.0 : sqrt(2.0);
  const double loud = crest * pow(10.0, (v("thresholdDb") + 20.0) / 20.0), soft = crest * pow(10.0, (v("thresholdDb") - 40.0) / 20.0);
  for (int i = 0; i < n; i++) x[i] = (float)((i < hold ? loud : soft) * sin(2.0 * M_PI * 1000.0 * i / SR));
  if (!FIG_FACE.init(core, (uint32_t)SR)) return 2;
  for (int at = 0; at < n; at += BLOCK) {
    const int f = n - at < BLOCK ? n - at : BLOCK;
    FIG_FACE.resolve(core, values, 0);
    FIG_FACE.run(core, NULL, x + at, x + at, y + at, yr + at, (uint32_t)f);
  }
  /* the gain of window w (1 ms, one whole cycle), dB */
#define GAIN(w) (db(sqrt(energy(y + (w) * MS) / energy(x + (w) * MS))))
  double end = 0, before = 0;
  for (int w = n / MS - 100; w < n / MS; w++) end += GAIN(w) / 100.0;   /* the settled quiet gain: the last 100 ms */
  for (int w = hold / MS - 10; w < hold / MS; w++) before += GAIN(w) / 10.0; /* the last 10 ms of the hold */
  const double red = end - before;
  double t50 = 0, t1 = 0;
  for (int w = hold / MS; w < n / MS; w++) {
    const double left = end - GAIN(w), t = (w - hold / MS + 0.5);
    if (t50 == 0 && left <= 0.5 * red) t50 = t;
    if (left <= 0.01 * red) { t1 = t; break; }
  }
  double c50, c1;
  closed_form(profile, hold_ms, &c50, &c1);
  printf("reduction_db %.4f\nt50_ms %.1f\nt1_ms %.1f\ncf_t50_ms %.1f\ncf_t1_ms %.1f\nlatency %u\n", red, t50, t1, c50, c1,
         FIG_FACE.latency(core));
  free(x); free(y); free(yr);
#else
  (void)probes; (void)nprobes;
  through(1000.0, 0.25);
  static float diff[WINDOW];
  for (int n = 0; n < WINDOW; n++) diff[n] = outl[SETTLE + n] - outr[SETTLE + n];
  printf("lr_null_db %.4f\nlr_rms_db %.4f\n", db(rms(diff) / rms(outl + SETTLE)), db(rms(outl + SETTLE)) - db(rms(outr + SETTLE)));
#endif
  return 0;
}
