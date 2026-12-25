/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
 *
 * number_text.h: a number as the text of a state, of a preset file or of a typed value, the same in every host.
 *
 * printf and strtod take the decimal sign from the language the process speaks. A host that takes over its user's
 * language, as every GTK and Qt program does, has a decimal comma in most of Europe: strtod then reads 0.5 as 0 and
 * printf writes 0,5, so presets and states lose their decimals without a word. A plugin may not call setlocale, which
 * changes the language of its host. Here the calling thread, and no other, speaks C for the length of one conversion.
 *
 * Written: with a decimal point, in as many digits as read back to the same float.
 * Read: with a decimal point or a decimal comma, for the comma is what a host in such a language wrote and types.
 * The text a player is shown (clap.params value_to_text) stays in the host's language and does not come through here.
 */
#ifndef OMX_PLUGINS_NUMBER_TEXT_H
#define OMX_PLUGINS_NUMBER_TEXT_H

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <omx-contract/check.h>

/* Room for a number's text: the longest a float has, "-1.17549435e-38", is 15 characters. */
#define OMX_NUMBER_TEXT 32

/** The calling thread speaks C until omx_number_end(), for one conversion and nothing else. The object is the C
 * library's own and costs no memory in glibc; where a library refuses it, the thread speaks as before.
 * PRE: none. POST: the language the thread spoke, for omx_number_end(). @thread main */
static inline locale_t omx_number_begin(void) {
  const locale_t host = uselocale(newlocale(LC_NUMERIC_MASK, "C", (locale_t)0));
  OMXC_POST(host != (locale_t)0);
  return host;
}

/** The thread's own language given back.
 * PRE: `host` is what omx_number_begin() answered in this thread. POST: the thread speaks it. @thread main */
static inline void omx_number_end(locale_t host) {
  OMXC_PRE(host != (locale_t)0);
  const locale_t mine = uselocale(host);
  if (mine != host) freelocale(mine); /* the same: the library refused, and there is nothing of ours to free */
  OMXC_POST(uselocale((locale_t)0) == host);
}

/** `v` as text, with a decimal point and the digits that read back to `v`.
 * PRE: `out` holds OMX_NUMBER_TEXT characters. POST: `out` is the whole text, ended by a NUL. @thread main */
static inline void omx_number_write(char *out, float v) {
  OMXC_PRE(out);
  const locale_t host = omx_number_begin();
  const int n = snprintf(out, OMX_NUMBER_TEXT, "%.9g", (double)v);
  omx_number_end(host);
  OMXC_POST(n > 0 && n < OMX_NUMBER_TEXT);
}

/** The number at the head of `text`, as strtod reads it in C. A comma that a digit follows, where the number would go
 * on or begin, is its decimal sign.
 * PRE: `text` is a text. POST: `*end`, unless `end` is NULL, is the place behind the number, `text` itself where there
 * is none (and the value 0). @thread main */
static inline double omx_number_read(const char *text, char **end) {
  OMXC_PRE(text);
  const locale_t host = omx_number_begin();
  char *stop = NULL;
  double v = strtod(text, &stop);
  const char *comma = stop != text ? stop : text + strspn(text, " \t\n\v\f\r+-");
  char point[2 * OMX_NUMBER_TEXT]; /* the same number with a point: far more digits than a double has */
  if (comma[0] == ',' && comma[1] >= '0' && comma[1] <= '9' && (size_t)(comma - text) + 2u < sizeof point) {
    size_t n = 0;
    for (; n + 1u < sizeof point && text[n]; ++n) point[n] = text + n == comma ? '.' : text[n];
    point[n] = 0;
    char *past = NULL;
    v = strtod(point, &past);
    stop = (char *)text + (past - point);
  }
  omx_number_end(host);
  OMXC_POST(stop >= text);
  if (end) *end = stop;
  return v;
}

#endif
