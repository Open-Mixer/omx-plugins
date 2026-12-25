// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * eq-family-identity.c — the output of one EQ variant's core header (eq<n>_core.h, named by -DCORE_H), written as raw float
 * bits, so two builds of the same variant against two revisions of its core header can be compared BIT FOR
 * BIT (tools/test/eq-family-identity.sh: the per-variant core headers before the family header, Open-Mixer/
 * omx-plugins#298, against the tree's). It runs the
 * core exactly as the faces do (init, resolve per block, run) over a fixed input set: an impulse, a
 * logarithmic sweep and white noise (a fixed-seed generator), at every rate omx-contract declares, under
 * the parameter defaults, every band engaged with each band type in turn, and seeded random values
 * moved between uneven blocks. The core's names are passed in by the build, so the SAME source reads the
 * old header and the new one (the variant's names are its API).
 *
 *   cc -DV=EQ16 -Dv=eq16 -DT=Eq16 -DCORE_H=eq16_core.h -I<variant dir> -I<its generated/> -I<include/> ... eq-family-identity.c && ./a.out > out.f32
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STR_(x) #x
#define STR(x) STR_(x)
#define CAT3_(a, b, c) a##b##c
#define CAT3(a, b, c) CAT3_(a, b, c)
#include STR(CORE_H)

#define PARAMS CAT3(OMX_, V, _PARAMS)
#define COUNT CAT3(OMX_, V, _PARAM_COUNT)
#define CORE_T CAT3(Omx, T, Core)
#define FN(f) CAT3(omx_, v, _core_##f)

/* The longest block; the sweep's span is four times SWEEP_FRAMES. */
enum { MAXF = 3000, SWEEP_FRAMES = 6000 };
static const uint32_t BLOCKS[] = {64, 1, 333, 512, 17, 480, 129, 1024, 7, 2500, 600, 3000};
enum { NBLOCKS = sizeof BLOCKS / sizeof BLOCKS[0] };

static uint32_t lcg_state;
static uint32_t lcg(void) { return lcg_state = lcg_state * 1664525u + 1013904223u; }
static float unit(void) { return (float)(lcg() >> 8) / 16777216.0f; }

static float signal_at(int kind, uint64_t n, double rate, int ch) {
  switch (kind) {
  case 0: return (n == 0) ? (ch ? -1.0f : 1.0f) : 0.0f;                  /* impulse */
  case 1: {                                                               /* log sweep 20 Hz .. 20 kHz over the run */
    double t = (double)n / rate, T = (double)SWEEP_FRAMES * 4 / rate, k = log(1000.0);
    return (float)(0.5 * sin(2.0 * M_PI * 20.0 * T / k * (exp(t / T * k) - 1.0) + ch));
  }
  default: return unit() * 2.0f - 1.0f;                                   /* white noise, fixed seed */
  }
}

static void set_mode(float *values, int mode, int step) {
  for (int i = 0; i < COUNT; i++) {
    const omx_plugin_param *p = &PARAMS[i];
    float x = p->def;
    if (mode == 1) { /* every switch on, every choice/travel at a position that moves with the step */
      float at = (float)((i * 7 + step * 3) % 11) / 10.0f;
      x = p->min + at * (p->max - p->min);
      if (p->flags & OMX_PLUGIN_PARAM_TOGGLE) x = 1.0f;
    } else if (mode == 2) {
      x = p->min + unit() * (p->max - p->min);
    }
    if (p->flags & (OMX_PLUGIN_PARAM_TOGGLE | OMX_PLUGIN_PARAM_INTEGER)) x = rintf(x);
    values[i] = x;
  }
}

int main(void) {
  static float in_l[MAXF], in_r[MAXF], out_l[MAXF], out_r[MAXF];
  float values[COUNT];
  uint64_t frames_out = 0;
  for (uint32_t r = 0; r < OMX_DECLARED_RATE_COUNT; r++) {
    double rate = (double)OMX_DECLARED_RATES[r];
    for (int kind = 0; kind < 3; kind++) {
      for (int mode = 0; mode < 3; mode++) {
        CORE_T *c = calloc(1, sizeof *c);
        lcg_state = 0x5eed0000u + (uint32_t)(r * 9 + kind * 3 + mode);
        int ok = FN(init)(c, (uint32_t)rate);
        fwrite(&ok, sizeof ok, 1, stdout);
        if (!ok) { free(c); continue; }
        uint64_t n = 0;
        for (int round = 0; round < 4; round++) {
          for (uint32_t b = 0; b < NBLOCKS; b++) {
            set_mode(values, mode, (int)(round * NBLOCKS + b));
            FN(resolve)(c, values, b == 4 || b == 5);
            for (uint32_t i = 0; i < BLOCKS[b]; i++) {
              in_l[i] = signal_at(kind, n + i, rate, 0);
              in_r[i] = signal_at(kind, n + i, rate, 1);
            }
            /* the in-place arm on odd blocks: the faces run in place */
            if (b & 1) {
              memcpy(out_l, in_l, BLOCKS[b] * sizeof(float));
              memcpy(out_r, in_r, BLOCKS[b] * sizeof(float));
              FN(run)(c, out_l, out_r, out_l, out_r, BLOCKS[b]);
            } else {
              FN(run)(c, in_l, in_r, out_l, out_r, BLOCKS[b]);
            }
            fwrite(out_l, sizeof(float), BLOCKS[b], stdout);
            fwrite(out_r, sizeof(float), BLOCKS[b], stdout);
            n += BLOCKS[b];
            frames_out += BLOCKS[b];
          }
        }
        uint32_t lat = FN(latency)(c);
        fwrite(&lat, sizeof lat, 1, stdout);
        free(c);
      }
    }
  }
  fprintf(stderr, "eq-family-identity: %s %u rates, %llu frames per channel\n", STR(v), (unsigned)OMX_DECLARED_RATE_COUNT,
          (unsigned long long)frames_out);
  return 0;
}
