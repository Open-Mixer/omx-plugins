// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * gate-key-listen.c — omx-keyed-gate's key listen and key tilt, measured through the plugin's own core
 * (plugins/omx-keyed-gate/gate_core.h, the binding both faces call), and the closed forms they are held to.
 * tools/test/gate-key-listen-test.mjs builds it and holds the figures.
 *
 *   gate-key-listen name=value ... probe=<Hz> ...
 *
 * Every parameter starts at its declared default; argv sets any by its symbol. For each probe: a sine at -20 dBFS on
 * both legs, self-keyed (no sidechain), through a fresh core; the level change at the tone (dB, one DFT bin over the
 * last second, whole cycles) is printed as `gain_<f>_hz`, and beside it the closed forms at that frequency:
 * `hp_<f>_hz`, the key high-pass's (a Butterworth section, bilinear at the corner: 1 / sqrt(1 + (W_c / W)^4), W =
 * tan(pi f / rate)), and `tilt_<f>_hz`, the key tilt's (omx_tilt_magnitude() at the slope's omx_tilt_a_of_slope() about
 * KEY_TILT_PIVOT_HZ), both in dB and 0 where the control is out.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gate_core.h"
#include <omx-dsp/tilt.h>

#define SR 48000
#define BLOCK 512
#define TOTAL (2 * SR)
#define WINDOW SR

static float values[OMX_GATE_PARAM_COUNT];
static float in[TOTAL], out_l[TOTAL], out_r[TOTAL];

static int index_of(const char *symbol) {
  for (int i = 0; i < OMX_GATE_PARAM_COUNT; i++) if (!strcmp(OMX_GATE_PARAMS[i].symbol, symbol)) return i;
  fprintf(stderr, "gate-key-listen: no parameter '%s'\n", symbol);
  exit(2);
}

static double bin(const float *x, double hz) {
  double re = 0, im = 0;
  for (int n = 0; n < WINDOW; n++) {
    re += x[n] * cos(2.0 * M_PI * hz * n / SR);
    im += x[n] * sin(2.0 * M_PI * hz * n / SR);
  }
  return 2.0 * hypot(re, im) / WINDOW;
}

int main(int argc, char **argv) {
  for (int i = 0; i < OMX_GATE_PARAM_COUNT; i++) values[i] = OMX_GATE_PARAMS[i].def;
  double probes[8];
  int np = 0;
  for (int a = 1; a < argc; a++) {
    char *eq = strchr(argv[a], '=');
    if (!eq) return 2;
    *eq = 0;
    if (!strcmp(argv[a], "probe")) { if (np < 8) probes[np++] = atof(eq + 1); }
    else values[index_of(argv[a])] = (float)atof(eq + 1);
  }
  static OmxGateCore core;
  for (int p = 0; p < np; p++) {
    const double hz = probes[p], amp = 0.1;
    for (int i = 0; i < TOTAL; i++) in[i] = (float)(amp * sin(2.0 * M_PI * hz * i / SR));
    if (!omx_gate_core_init(&core, SR)) return 2;
    for (int at = 0; at < TOTAL; at += BLOCK) {
      const int f = TOTAL - at < BLOCK ? TOTAL - at : BLOCK;
      omx_gate_core_resolve(&core, values, 0);
      omx_gate_core_run(&core, NULL, in + at, in + at, out_l + at, out_r + at, (uint32_t)f);
    }
    const double g = 20.0 * log10(bin(out_l + TOTAL - WINDOW, hz) / amp);
    const double gr = 20.0 * log10(bin(out_r + TOTAL - WINDOW, hz) / amp);
    const double fc = values[index_of("key_hp")];
    const double w = tan(M_PI * hz / SR), wc = tan(M_PI * fc / SR);
    const double hp = fc > 0 ? -10.0 * log10(1.0 + pow(wc / w, 4.0)) : 0.0;
    const double slope = values[index_of("key_tilt")];
    const double tilt = 20.0 * log10(omx_tilt_magnitude(omx_tilt_a_of_slope(slope), (double)OMX_KEY_TILT_PIVOT_HZ, hz, SR));
    printf("gain_%g_hz %.4f\ngain_r_%g_hz %.4f\nhp_%g_hz %.4f\ntilt_%g_hz %.4f\n", hz, g, hz, gr, hz, hp, hz, tilt);
  }
  return 0;
}
