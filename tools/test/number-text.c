// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * number-text.c <work dir> <presets dir> [plugin id ...] : the numbers a plugin writes and reads as text, in a host that
 * writes 0,5 where another writes 0.5.
 *
 * A program that takes over its user's language, as every GTK or Qt program does, changes what printf writes and strtod
 * reads in the plugins it hosts as well, and most of Europe has a decimal comma. Every plugin of the shipped list is
 * played here by a host with a point and by one with a comma, and no value may tell which:
 *   a state is the same bytes from both, and loads in both to the values it was saved from, bit for bit; so does a state
 *   with commas, as a plugin wrote it before this law;
 *   a factory preset loads to the same values in both, and so does a copy of its file with commas;
 *   a value's text reads back to the same value in both, and a typed number is read with either sign;
 *   the host's own language is as it was after every call.
 * The comma's locale is written here as glibc stores one (its LC_NUMERIC file, under $LOCPATH): none need be installed.
 *
 * Exit 0: every law held, 1: one broke, 2: nothing was judged.
 */
#include <ctype.h>
#include <dirent.h>
#include <langinfo.h>
#include <locale.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <clap/clap.h>
#include <omx-plugins/clap_static.h>

enum { ROUNDS = 8, ROOM = 1 << 16 }; /* round 0 has every parameter at its default, the others at drawn values */

/* ---- the laws' count, and where the run is ---------------------------------------------------------------- */
enum place { SAVE, STATE, STATE_FROM_COMMA, STATE_WITH_COMMAS, TEXT, PRESET, PRESET_WITH_COMMAS };
static const char *const PLACE[] = {"a state saved", "the state from a host with a point, loaded", "the state from a host with a comma, loaded",
                                    "a state with commas, loaded", "a text shown or typed", "a preset loaded", "a preset with commas, loaded"};
static struct { const char *id, *file; enum place place; uint32_t comma, told; } at;
static uint32_t broke, presets, commas;

__attribute__((format(printf, 2, 3))) static bool law(bool ok, const char *fmt, ...) {
  if (ok) return true;
  const uint32_t here = 1u << (2u * at.place + at.comma);
  broke++;
  if (!(at.told & here)) { /* the first of each place says enough of a plugin */
    va_list a;
    printf("FAIL number-text %s, %s by a host with a %s%s%s: ", at.id, PLACE[at.place], at.comma ? "comma" : "point", *at.file ? ", " : "", at.file);
    va_start(a, fmt), vprintf(fmt, a), va_end(a);
    puts(""), at.told |= here;
  }
  return false;
}

/* ---- the two languages ------------------------------------------------------------------------------------ */
/* glibc's LC_NUMERIC file: a magic, the count of its six values and where each lies (langinfo.h's order: the point,
 * the thousands' sign, the grouping, the two signs as wide characters, the character set). */
static bool comma_make(const char *dir) {
  struct { uint32_t magic, count, at[6]; char point[2], none[2]; uint32_t wide_point, wide_none; char set[8]; } f = {
      0x20031115u ^ (uint32_t)LC_NUMERIC, 6, {0}, ",", "", ',', 0, "UTF-8"};
  const char *const part[6] = {f.point, f.none, f.none, (char *)&f.wide_point, (char *)&f.wide_none, f.set};
  for (int i = 0; i < 6; i++) f.at[i] = (uint32_t)(part[i] - (const char *)&f);
  char path[4096];
  snprintf(path, sizeof path, "%s/omx_comma", dir), mkdir(path, 0777);
  snprintf(path, sizeof path, "%s/omx_comma/LC_NUMERIC", dir);
  FILE *o = fopen(path, "wb");
  const bool written = o && fwrite(&f, sizeof f, 1, o) == 1;
  return o && fclose(o) == 0 && written && setenv("LOCPATH", dir, 1) == 0;
}
static bool speaks(void) { return nl_langinfo(RADIXCHAR)[0] == (at.comma ? ',' : '.'); }
/* The host goes on in one of its two languages, to `place`. */
static void speak(uint32_t comma, enum place place) {
  at.comma = comma, at.place = place;
  if (setlocale(LC_NUMERIC, comma ? "omx_comma" : "C") && speaks()) return;
  puts("CANNOT-RUN number-text: this C library takes no locale with a decimal comma from $LOCPATH"), exit(2);
}
/* After a call of the plugin the host, and the thread it called in, speak as they did. */
static void spoken(const char *call) {
  if (!law(speaks() && uselocale((locale_t)0) == LC_GLOBAL_LOCALE, "%s left the host in another language", call)) uselocale(LC_GLOBAL_LOCALE);
}

/* ---- the host --------------------------------------------------------------------------------------------- */
static const void *h_ext(const clap_host_t *h, const char *id) { return (void)h, (void)id, NULL; }
static void h_noop(const clap_host_t *h) { (void)h; }
static const clap_host_t HOST = {CLAP_VERSION_INIT, NULL, "number-text", "", "", "", h_ext, h_noop, h_noop, h_noop};

static uint32_t one(const clap_input_events_t *l) { return (void)l, 1; }
static const clap_event_header_t *one_get(const clap_input_events_t *l, uint32_t i) { return (void)i, l->ctx; }
static bool ev_push(const clap_output_events_t *l, const clap_event_header_t *e) { return (void)l, (void)e, true; }
static const clap_output_events_t OUT = {NULL, ev_push};

struct text { char at[ROOM]; size_t len, read; };
static int64_t text_write(const clap_ostream_t *s, const void *b, uint64_t n) {
  struct text *t = s->ctx;
  if (n > ROOM - t->len) return -1;
  memcpy(t->at + t->len, b, n), t->len += n;
  return (int64_t)n;
}
static int64_t text_read(const clap_istream_t *s, void *b, uint64_t n) {
  struct text *t = s->ctx;
  if (n > t->len - t->read) n = t->len - t->read;
  memcpy(b, t->at + t->read, n), t->read += n;
  return (int64_t)n;
}
/* Each number of a state or of a JSON file as a program with a decimal comma writes it; what stands in quotes is no number. */
static void text_commas(struct text *t) {
  bool quoted = false;
  for (size_t i = 1; i + 1u < t->len; i++) {
    quoted ^= t->at[i] == '"';
    if (!quoted && t->at[i] == '.' && isdigit((unsigned char)t->at[i - 1u]) && isdigit((unsigned char)t->at[i + 1u])) t->at[i] = ',', commas++;
  }
}

/* The plugin under test: its factory, its parameters, and the values an instance of it holds. */
static const clap_plugin_factory_t *factory;
static clap_param_info_t *info;
static uint32_t count;
struct values { double at[512]; };

static const clap_plugin_t *make(void) {
  const clap_plugin_t *p = factory->create_plugin(factory, &HOST, at.id);
  if (!law(p && p->init(p), "cannot be made")) exit(1);
  return p;
}
static const clap_plugin_params_t *params(const clap_plugin_t *p) { return p->get_extension(p, CLAP_EXT_PARAMS); }
static const clap_plugin_state_t *state(const clap_plugin_t *p) { return p->get_extension(p, CLAP_EXT_STATE); }
static void values_of(const clap_plugin_t *p, struct values *v) {
  for (uint32_t i = 0; i < count; i++) law(params(p)->get_value(p, info[i].id, &v->at[i]), "%s has no value", info[i].name);
}
static void same(const struct values *a, const struct values *b) {
  for (uint32_t i = 0; i < count; i++)
    law(a->at[i] == b->at[i] || (info[i].flags & CLAP_PARAM_IS_READONLY), "%s is %.9g, not %.9g", info[i].name, b->at[i], a->at[i]);
}

/* ---- the laws --------------------------------------------------------------------------------------------- */
static void state_judge(const clap_plugin_t *p, const struct values *v) {
  static struct text saved[3]; /* by a host with a point, by one with a comma, and with commas */
  for (uint32_t h = 0; h < 2u; h++) {
    const clap_ostream_t out = {&saved[h], text_write};
    saved[h].len = 0;
    speak(h, SAVE);
    law(state(p)->save(p, &out), "refused");
    spoken("state.save");
  }
  law(saved[0].len == saved[1].len && !memcmp(saved[0].at, saved[1].at, saved[0].len), "not the bytes a host with a point saves");
  saved[2] = saved[0], text_commas(&saved[2]);
  for (uint32_t k = 0; k < 6u; k++) { /* each state (k % 3) by each host */
    const clap_plugin_t *q = make();
    const clap_istream_t in = {&saved[k % 3u], text_read};
    struct values got;
    saved[k % 3u].read = 0;
    speak(k / 3u, STATE + k % 3u);
    law(state(q)->load(q, &in), "refused");
    spoken("state.load");
    values_of(q, &got), same(v, &got);
    q->destroy(q);
  }
}

static void text_judge(const clap_plugin_t *p, const struct values *v) {
  static const struct { const char *text; double is; } TYPED[] = {{"0.5", 0.5}, {"0,5", 0.5}, {"-18.25", -18.25}, {"-18,25 dB", -18.25}, {",5", 0.5}, {"7", 7.0}};
  for (uint32_t h = 0; h < 2u; h++) {
    speak(h, TEXT);
    for (uint32_t i = 0; i < count; i++) {
      char text[256], again[256];
      double back = 0.0;
      if (!law(params(p)->value_to_text(p, info[i].id, v->at[i], text, sizeof text), "%s has no text", info[i].name)) continue;
      law(params(p)->text_to_value(p, info[i].id, text, &back), "%s does not read its own text \"%s\"", info[i].name, text);
      params(p)->value_to_text(p, info[i].id, back, again, sizeof again);
      law(!strcmp(text, again), "%s reads its own text \"%s\" as \"%s\"", info[i].name, text, again);
      for (uint32_t k = 0; !(info[i].flags & CLAP_PARAM_IS_ENUM) && k < sizeof TYPED / sizeof *TYPED; k++) {
        back = 0.0;
        law(params(p)->text_to_value(p, info[i].id, TYPED[k].text, &back) && back == TYPED[k].is, "%s reads \"%s\" as %.9g", info[i].name, TYPED[k].text, back);
      }
    }
    spoken("a value's text");
  }
}

/* The copy of a preset's file with commas. */
static void preset_commas(const char *from, const char *to) {
  static struct text t;
  FILE *f = fopen(from, "rb");
  t.len = f ? fread(t.at, 1, ROOM, f) : 0;
  if (f) fclose(f);
  text_commas(&t);
  f = fopen(to, "wb");
  const bool written = f && fwrite(t.at, 1, t.len, f) == t.len;
  if (!(f && fclose(f) == 0 && written && t.len && t.len < ROOM)) printf("CANNOT-RUN number-text: %s as %s\n", from, to), exit(2);
}
static void presets_judge(const char *root, const char *work) {
  char dir[2048], path[2][4096];
  snprintf(dir, sizeof dir, "%s/%s", root, at.id), snprintf(path[1], sizeof path[1], "%s/commas.json", work);
  DIR *d = opendir(dir);
  for (struct dirent *e = d ? readdir(d) : NULL; e; e = readdir(d)) {
    struct values first, got;
    if (e->d_name[0] == '.') continue;
    snprintf(path[0], sizeof path[0], "%s/%s", dir, e->d_name), preset_commas(path[0], path[1]);
    at.file = e->d_name, presets++;
    for (uint32_t k = 0; k < 4u; k++) { /* the file and its copy (k % 2) by each host */
      const clap_plugin_t *q = make();
      const clap_plugin_preset_load_t *load = q->get_extension(q, CLAP_EXT_PRESET_LOAD);
      speak(k / 2u, PRESET + k % 2u);
      law(load && load->from_location(q, CLAP_PRESET_DISCOVERY_LOCATION_FILE, path[k % 2u], NULL), "refused");
      spoken("preset_load.from_location");
      values_of(q, k ? &got : &first), same(&first, k ? &got : &first);
      q->destroy(q);
    }
  }
  if (d) closedir(d);
  at.file = "";
}

/* ---- the run ---------------------------------------------------------------------------------------------- */
static uint64_t stream;
static double unit(void) { /* splitmix64 */
  uint64_t z = (stream += 0x9E3779B97F4A7C15u);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9u;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBu;
  return (double)((z ^ (z >> 31)) >> 11) * 0x1p-53;
}

static void judge(const struct omx_clap_static_plugin *row, const char *root, const char *work) {
  at.id = row->id, at.file = "", at.told = 0;
  speak(0, SAVE);
  row->entry->init("");
  factory = row->entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
  const clap_plugin_t *p = make();
  count = params(p)->count(p);
  if (!law(count <= sizeof(struct values) / sizeof(double), "%u parameters, more than this file takes", count)) exit(1);
  info = calloc(count, sizeof *info);
  for (uint32_t i = 0; i < count; i++) law(params(p)->get_info(p, i, &info[i]), "parameter %u is not there", i);
  for (uint32_t r = 0; r < ROUNDS; r++) {
    struct values v;
    speak(0, SAVE);
    for (uint32_t i = 0; r && i < count; i++) {
      const double u = info[i].min_value + unit() * (info[i].max_value - info[i].min_value);
      const clap_event_param_value_t e = {{sizeof e, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0}, info[i].id, NULL, -1, -1, -1, -1,
                                          info[i].flags & CLAP_PARAM_IS_STEPPED ? (double)(int64_t)u : u};
      const clap_input_events_t in = {(void *)&e, one, one_get};
      if (!(info[i].flags & CLAP_PARAM_IS_READONLY)) params(p)->flush(p, &in, &OUT);
    }
    values_of(p, &v);
    state_judge(p, &v), text_judge(p, &v);
  }
  presets_judge(root, work);
  speak(0, SAVE);
  p->destroy(p), free(info);
  row->entry->deinit();
}

int main(int argc, char **argv) {
  uint32_t judged = 0;
  if (argc < 3) return fputs("number-text <work dir> <presets dir> [plugin id ...]\n", stderr), 2;
  if (!comma_make(argv[1])) return perror(argv[1]), 2;
  for (uint32_t i = 0; i < OMX_CLAP_STATIC_COUNT; i++) {
    bool named = argc < 4;
    for (int a = 3; a < argc; a++) named |= !strcmp(argv[a], OMX_CLAP_STATIC_PLUGINS[i].id);
    if (named) judge(&OMX_CLAP_STATIC_PLUGINS[i], argv[2], argv[1]), judged++;
  }
  printf("%s number-text: %u plugins and %u presets, by a host with a decimal point and by one with a comma; %u numbers with a comma read; %u laws broke\n",
         broke || !commas ? "FAIL" : "PASS", judged, presets, commas, broke);
  return broke ? 1 : commas ? 0 : 2;
}
