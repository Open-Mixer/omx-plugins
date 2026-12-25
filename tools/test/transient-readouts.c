// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * transient-readouts.c — omx-transient's two readouts (attackGainDb, sustainGainDb), read through the plugin's own core
 * (plugins/omx-transient/transient_core.h, the binding both faces call) as the faces read them: meter 0 and 1 of
 * the face table after each block. tools/test/transient-readouts-test.mjs builds it and holds the figures.
 *
 *   transient-readouts name=value ...
 *
 * Every parameter starts at its declared default; argv sets any by its symbol. The signal: 100 ms of silence, then a
 * 1 kHz tone at -12 dBFS switched on at a zero crossing and held 2 s (8 of the default 250 ms sustain times) (an onset, then a steady tone). Blocks of 64
 * frames. Printed: `reads` (1 when the face table reads the kernel's meters), `attack_peak_db` (the deepest-from-zero attack readout over the
 * first 20 ms after the onset, signed), `sustain_steady_db` (the sustain readout on the last block), `attack_steady_db`
 * (the attack readout on the last block), `out_onset_db`, the output peak over those 20 ms against the input's, and
 * `out_steady_db`, the same over the last 20 ms.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "transient_core.h"

#define SR 48000
#define BLOCK 64
#define PRE (SR / 10)
#define ON (SR * 2)
#define TOTAL (PRE + ON)

static float values[OMX_TRANSIENT_PARAM_COUNT];
static float in[TOTAL], out_l[TOTAL], out_r[TOTAL];

static int index_of(const char *symbol) {
  for (int i = 0; i < OMX_TRANSIENT_PARAM_COUNT; i++) if (!strcmp(OMX_TRANSIENT_PARAMS[i].symbol, symbol)) return i;
  fprintf(stderr, "transient-readouts: no parameter '%s'\n", symbol);
  exit(2);
}

int main(int argc, char **argv) {
  for (int i = 0; i < OMX_TRANSIENT_PARAM_COUNT; i++) values[i] = OMX_TRANSIENT_PARAMS[i].def;
  for (int a = 1; a < argc; a++) {
    char *eq = strchr(argv[a], '=');
    if (!eq) return 2;
    *eq = 0;
    values[index_of(argv[a])] = (float)atof(eq + 1);
  }
  const double amp = pow(10.0, -12.0 / 20.0);
  for (int i = 0; i < TOTAL; i++) in[i] = i < PRE ? 0.0f : (float)(amp * sin(2.0 * M_PI * 1000.0 * (i - PRE) / SR));
  static OmxTransientCore core;
  const struct omx_face_core *face = &OMX_TRANSIENT_CORE;
  if (!face->init(&core, SR)) return 2;
  double attack_peak = 0, attack_last = 0, sustain_last = 0, out_peak = 0, in_peak = 0, out_end = 0, in_end = 0;
  for (int at = 0; at < TOTAL; at += BLOCK) {
    face->resolve(&core, values, 0);
    face->run(&core, NULL, in + at, in + at, out_l + at, out_r + at, BLOCK);
    attack_last = face->meter ? face->meter(&core, 0) : 0.0;
    sustain_last = face->meter ? face->meter(&core, 1) : 0.0;
    if (at >= TOTAL - SR / 50)
      for (int k = 0; k < BLOCK; k++) {
        if (fabs(out_l[at + k]) > out_end) out_end = fabs(out_l[at + k]);
        if (fabs(in[at + k]) > in_end) in_end = fabs(in[at + k]);
      }
    if (at >= PRE && at < PRE + SR / 50) {
      if (fabs(attack_last) > fabs(attack_peak)) attack_peak = attack_last;
      for (int k = 0; k < BLOCK; k++) {
        if (fabs(out_l[at + k]) > out_peak) out_peak = fabs(out_l[at + k]);
        if (fabs(in[at + k]) > in_peak) in_peak = fabs(in[at + k]);
      }
    }
  }
  printf("reads %d\nattack_peak_db %.4f\nattack_steady_db %.4f\nsustain_steady_db %.4f\nout_onset_db %.4f\nout_steady_db %.4f\n", face->meter ? 1 : 0,
         attack_peak, attack_last, sustain_last, 20.0 * log10(out_peak / in_peak), 20.0 * log10(out_end / in_end));
  return 0;
}
