// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * omx_live_clap_face.h -- the CLAP face the live-shell plugins share (lib/omx_live_clap_face.c), over one plugin's
 * struct omx_live_face (include/omx-plugins/live_face.h). A plugin's omx_<k>_clap.c holds its struct omx_live_clap and its
 * entry, whose factory getter is omx_live_clap_factory over it:
 *
 *   static const struct omx_live_clap CLAP = OMX_LIVE_CLAP(&FACE, FEATURES, OMX_<K>_FACE_CLAP_ID, ...);
 *   static const void *e_factory(const char *id) { return omx_live_clap_factory(&CLAP, id); }
 *   const clap_plugin_entry_t omx_clap_entry_<k> = {CLAP_VERSION_INIT, omx_live_clap_init, omx_live_clap_deinit, e_factory};
 */
#ifndef OMX_PLUGINS_LIVE_CLAP_FACE_H
#define OMX_PLUGINS_LIVE_CLAP_FACE_H

#include <stdbool.h>

#include "clap/entry.h"
#include "clap/factory/plugin-factory.h"
#include "clap/plugin.h"
#include "clap/version.h"

#include <omx-plugins/live_face.h>

/** One plugin's CLAP factory and descriptor; the factory's callbacks find the plugin from it (the factory is first). */
struct omx_live_clap {
  clap_plugin_factory_t factory;
  clap_plugin_descriptor_t desc;
  const struct omx_live_face *face;
};

uint32_t omx_live_clap_count(const clap_plugin_factory_t *f);
const clap_plugin_descriptor_t *omx_live_clap_desc(const clap_plugin_factory_t *f, uint32_t i);
const clap_plugin_t *omx_live_clap_create(const clap_plugin_factory_t *f, const clap_host_t *host, const char *id);

/** The plugin factory by CLAP id (clap_plugin_entry.get_factory over one plugin). */
const void *omx_live_clap_factory(const struct omx_live_clap *c, const char *id);
bool omx_live_clap_init(const char *path);
void omx_live_clap_deinit(void);

#define OMX_LIVE_CLAP(face_, features_, id_, name_, vendor_, url_, version_, description_)                        \
  {                                                                                                               \
    {omx_live_clap_count, omx_live_clap_desc, omx_live_clap_create},                                              \
        {CLAP_VERSION_INIT, id_, name_, vendor_, url_, "", "", version_, description_, features_}, face_          \
  }

#endif /* OMX_PLUGINS_LIVE_CLAP_FACE_H */
