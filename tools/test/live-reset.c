// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * live-reset.c: the live CLAP face (lib/omx_live_clap_face.c) never restarts its shell while an analysis pass is in
 * flight. The pass, on the main thread, reads the ring's cursors and writes the slots and the report, which a restart
 * clears; omx-dsp's restart asks for no pass in flight. A stub shell here counts the calls and says when a restart, or
 * a second ask, meets a pass: between the ask and its answer, inside the answer (where a real audio thread runs beside
 * the main one), and between the answer and the block that adopts it.
 */
#include <stdio.h>
#include <string.h>

#include <omx-plugins/live_clap_face.h>

static int fails;
#define CHECK(c, what) do { if (c) printf("PASS live-reset: %s\n", what); else printf("FAIL live-reset: %s\n", what), fails++; } while (0)

static struct {
  int restarts, clears, adopts, asks;
  int pass;            /* asked for and not yet adopted */
  int restart_in_pass; /* a restart that met one */
  int reset_in_answer; /* reset called from inside the answer */
} S;
static const clap_plugin_t *g_p;

static size_t s_block(uint32_t r) { (void)r; return 1; }
static int s_init(void *c, uint32_t r, void *b) { (void)c, (void)r, (void)b; return 1; }
static void s_restart(void *c) { (void)c; S.restarts++, S.restart_in_pass += S.pass; }
static void s_clear(void *c) { (void)c; S.clears++; }
static void s_mode(void *c, float w) { (void)c, (void)w; }
static void s_run(void *c, const float *in, float *out, uint32_t n) { (void)c; memmove(out, in, n * sizeof *in); }
static int s_due(void *c, const float *v, void *a) { (void)c, (void)v, (void)a; return S.asks == 0; }
static void s_asked(void *c) { (void)c; S.asks++, S.pass = 1; }
static void s_answer(void *c, const void *a, void *s) { (void)c, (void)a, (void)s; if (S.reset_in_answer) g_p->reset(g_p); }
static void s_adopt(void *c, const void *s) { (void)c, (void)s; S.adopts++, S.pass = 0; }
static void s_answered(void *c) { (void)c; }
static OmxBandReport s_report(const void *c, uint32_t k) { (void)c, (void)k; return (OmxBandReport){0}; }
static int s_analysing(const void *c) { (void)c; return 0; }

static const struct omx_live_shell SHELL = {
    .core_size = 1, .ask_size = 1, .set_size = 1, .block_bytes = s_block, .init = s_init, .restart = s_restart,
    .clear = s_clear, .set_mode = s_mode, .run = s_run, .due = s_due, .mark_asked = s_asked, .answer = s_answer,
    .adopt = s_adopt, .mark_answered = s_answered, .report = s_report, .analysing = s_analysing};
static const struct omx_live_param PARAMS[] = {{.symbol = "mode", .name = "Mode", .module = "", .max = 1.0}};
static const struct omx_live_face FACE = {.clap_id = "stub", .param_count = 1, .inputs = 1, .params = PARAMS, .shell = &SHELL};
static const struct omx_live_clap CLAP = OMX_LIVE_CLAP(&FACE, NULL, "stub", "stub", "", "", "0", "");

static const void *h_ext(const clap_host_t *h, const char *id) { (void)h, (void)id; return NULL; }
static void h_noop(const clap_host_t *h) { (void)h; }
static const clap_host_t HOST = {CLAP_VERSION_INIT, NULL, "live-reset", "", "", "", h_ext, h_noop, h_noop, h_noop};

static void block(void) {
  float buf[16] = {0}, *ch[1] = {buf};
  clap_audio_buffer_t b = {.data32 = ch, .channel_count = 1};
  clap_process_t pr = {.frames_count = 16, .audio_inputs = &b, .audio_outputs = &b, .audio_inputs_count = 1, .audio_outputs_count = 1};
  g_p->process(g_p, &pr);
}

/** One instance per case: a pass asked for, `at` says where the reset lands. */
static void one(int at, const char *what) {
  char line[200];
  memset(&S, 0, sizeof S);
  const clap_plugin_factory_t *f = omx_live_clap_factory(&CLAP, CLAP_PLUGIN_FACTORY_ID);
  g_p = f->create_plugin(f, &HOST, "stub");
  g_p->init(g_p), g_p->activate(g_p, 48000.0, 1, 16), g_p->start_processing(g_p);
  if (at == 0) g_p->reset(g_p);
  block();
  if (at == 1) g_p->reset(g_p), block();
  S.reset_in_answer = at == 2;
  g_p->on_main_thread(g_p);
  if (at == 3) g_p->reset(g_p);
  block();
  block();
  snprintf(line, sizeof line, "%s: the pass is adopted once, the restart made once and never beside it", what);
  CHECK(S.asks == 1 && S.adopts == 1 && S.restarts == 1 && S.restart_in_pass == 0, line);
  snprintf(line, sizeof line, "%s: the live cascade is %s", what, at ? "cleared at the reset itself" : "the restart's");
  CHECK(S.clears == (at ? 1 : 0), line);
  g_p->stop_processing(g_p), g_p->deactivate(g_p), g_p->destroy(g_p);
}

int main(void) {
  one(0, "reset with no pass in flight");
  one(1, "reset between the ask and the answer");
  one(2, "reset inside the answer");
  one(3, "reset between the answer and its block");
  return fails != 0;
}
