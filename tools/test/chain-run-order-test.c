/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
 *
 * chain-run-order-test.c — omx-strip's generated core runs its elements sorted by (position, declared index)
 * (docs/chain-order-positions.md section 2): the vectors of that section's table, read back from the core's run
 * array after resolve. The five elements are trim, filter, gate, eq, comp (declared index 0..4). Every vector is a
 * valid order: out-of-range values clamp, a NaN or an infinity reads as the element's declared rank. The order is
 * recomputed when a position changes and only then: a resolve with the same positions keeps the run array as it was,
 * and a changed `order` (unused) changes nothing.
 *
 * Built and run by tools/test/chain-positions-test.mjs (`make chain-positions`).
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "omx_strip_core.h"

static int bad = 0, n = 0;

static void check(const char *what, const uint8_t *got, const uint8_t *want) {
  n++;
  const int ok = memcmp(got, want, OMX_STRIP_CHAIN_LENGTH) == 0;
  if (!ok) bad++;
  printf("%s chain-run-order %s: got", ok ? "PASS" : "FAIL", what);
  for (unsigned k = 0; k < OMX_STRIP_CHAIN_LENGTH; k++) printf(" %u", (unsigned)got[k]);
  printf("\n");
}

static float values[OMX_STRIP_PARAM_COUNT];

static void defaults(void) {
  for (unsigned i = 0; i < OMX_STRIP_PARAM_COUNT; i++) values[i] = OMX_STRIP_PARAMS[i].def;
}

static void positions(float trim, float filter, float gate, float eq, float comp) {
  values[OMX_STRIP_PARAM_TRIM_POSITION] = trim;
  values[OMX_STRIP_PARAM_FILTER_POSITION] = filter;
  values[OMX_STRIP_PARAM_GATE_POSITION] = gate;
  values[OMX_STRIP_PARAM_EQ_POSITION] = eq;
  values[OMX_STRIP_PARAM_COMP_POSITION] = comp;
}

int main(void) {
  static OmxStripCore c;
  if (!omx_strip_core_init(&c, 48000u)) return fprintf(stderr, "chain-run-order: the core refused 48 kHz\n"), 2;
  enum { T = 0, F = 1, G = 2, E = 3, C = 4 };

  defaults();
  omx_strip_core_resolve(&c, values, 0);
  check("the defaults run the declared order", c.run, (const uint8_t[]){T, F, G, E, C});

  positions(1, 2, 3, 4, 0);
  omx_strip_core_resolve(&c, values, 0);
  check("comp first", c.run, (const uint8_t[]){C, T, F, G, E});

  positions(2, 0, 0, 3, 4);
  omx_strip_core_resolve(&c, values, 0);
  check("a tie goes by declared index", c.run, (const uint8_t[]){F, G, T, E, C});

  positions(1, 1, 1, 1, 1);
  omx_strip_core_resolve(&c, values, 0);
  check("all equal is the declared order", c.run, (const uint8_t[]){T, F, G, E, C});

  positions(9, NAN, 0, -4, INFINITY);
  omx_strip_core_resolve(&c, values, 0);
  /* trim 9 reads 4, filter NaN reads 1, gate 0, eq -4 reads 0, comp inf reads 4 */
  check("out of range, NaN and infinity", c.run, (const uint8_t[]){G, E, F, T, C});

  positions(0.4f, 3.6f, 2, 1, 4);
  omx_strip_core_resolve(&c, values, 0);
  check("fractions round to the nearest place", c.run, (const uint8_t[]){T, E, G, F, C});

  /* the run array is the order's only state: overwrite it, resolve with the same positions, and it stays overwritten */
  memset(c.run, 0, sizeof c.run);
  omx_strip_core_resolve(&c, values, 0);
  check("the same positions are not sorted again", c.run, (const uint8_t[]){0, 0, 0, 0, 0});
  values[OMX_STRIP_PARAM_ORDER] = 73.0f;
  omx_strip_core_resolve(&c, values, 0);
  check("the unused order changes nothing", c.run, (const uint8_t[]){0, 0, 0, 0, 0});
  values[OMX_STRIP_PARAM_COMP_POSITION] = 0;
  omx_strip_core_resolve(&c, values, 0);
  check("a changed position sorts again", c.run, (const uint8_t[]){T, C, E, G, F});

  printf("%s chain-run-order: %d of %d\n", bad ? "RED" : "GREEN", n - bad, n);
  return bad ? 1 : 0;
}
