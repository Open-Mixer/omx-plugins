<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# Factory presets in every host

A plugin's factory presets are useful only if a host can list and load them. They are files,
`presets/<plugin id>/<preset id>.json` (`org.openmixer.preset/1`), installed read only under
`/usr/share/omx/presets/`. A host reads presets through its plugin format, so each face serves the
same files the way its format asks.

## One source

A plugin's presets are written in its own folder, `plugins/<stem>/<stem>.presets.json`, the one
hand-written file of them; a variant's folder (generated files only) reads its base's, so `omx-eq`'s
file is the set of `omx-eq8`, `omx-eq16` and `omx-eq32`. `tools/gen-presets.mjs` writes the JSON files
from it and, from them, each LV2 bundle's `presets.ttl`; `tools/gen.mjs` lists the same presets in the
bundle's `manifest.ttl`, and the labels domain carries each preset's name. No shared file names a
plugin's presets, and `make presets` fails on a stale or missing file.

The presets file is one object: `presets`, a list of `{ "id", "name", "values" }` (the values a preset
changes, by symbol; a choice by its label), or `"curve": [[Hz, dB], ...]` in place of `values` for the
graphic EQ, each with an optional `why`; `leftOut`, the parameters no preset decides because they
belong to where the plugin sits (a key source, a send's mix), with `leftOutWhy`; and a `$comment`.
`tools/gen-presets.mjs` refuses any other key, a shipped plugin with no presets file (naming the file
to write), and a presets file in a folder no shipped plugin reads.

A preset carries parameters only (`"carries": "params"`): no plugin here needs a state body. The files hold to
the preset schema, omx-clap's domain `omx-clap/preset` (omx-clap-contract 0.42.0,
`<contractdir>/omx-clap/preset/preset.json`, the sheet `OMX_CLAP_PRESET_SCHEMA`; owner ruling 2026-12-18: it was
plugin-hostd's `preset.schema.json`) (`plugin: {id}`, `createdAt`, `modifiedAt`); `make presets` checks each against it.

## CLAP

Every CLAP face exports, beside its plugin factory:

- `clap.preset-discovery-factory/2` (and the `/draft-2` id older hosts ask for), one provider,
  `<clap id>.presets`. Its `init` declares the file type `json` (`OpenMixer preset`), the soundpack
  `<clap id>` (factory content) and the location `/usr/share/omx/presets/<clap id>/`, of kind
  file, factory content, in that soundpack. `get_metadata` reads one file of that location and
  reports one preset: the file's `name`, no load key, the plugin id `clap:<clap id>`, the
  soundpack and the factory flag. A file that names another plugin or is no preset reports none.
- `clap.preset-load` (and `clap.preset-load.draft/2`): `from_location` of kind file reads the
  file and applies each of its `params` as `clap.state`'s load does: a known symbol's value
  clamped to the parameter's declared range, an unknown symbol ignored, a parameter the file does
  not name left as it was. It then asks the host to read the values again (`clap.params`
  rescan) and tells the host's `clap.preset-load` (`loaded`, or `on_error` for a file it cannot
  read). It refuses while processing, as the state load does.

The JSON reader is `include/omx-plugins/preset_file.h`, shared by every face.

A number in a preset, in a saved state or typed by the user means the same in every host: it is written with a decimal
point, and read with a decimal point or a decimal comma, whatever language the host speaks
(`include/omx-plugins/number_text.h`, held by `make number-text`). Only the text a host shows for a value is in the
host's language.

## LV2

Every bundle carries `presets.ttl`: one `pset:Preset` per file, `<lv2 uri>#preset-<preset id>`,
with `rdfs:label` (the name), `lv2:appliesTo` (the plugin) and one `lv2:port [ lv2:symbol;
pset:value ]` per parameter of the file. The manifest types each preset and points to the file,
so lilv lists them without loading the plugin's description.

## Tests

`make test` of every plugin runs `tools/preset-probe` over the built faces and
`tools/test/presets-host-check.mjs` over what it printed, against the presets `tools/gen-presets.mjs`
builds:

- the discovery factory declares the location above, and its provider, crawling that location
  (the probe maps `/usr/share/omx/presets` to the tree's `presets/`), lists exactly the plugin's
  presets, by name and plugin id;
- each preset, loaded through `clap.preset-load` and read back through `clap.params`, gives the
  file's values exactly (as the plugin's float holds them);
- lilv lists the bundle's presets, the same count, each with the file's values.

`--self-test` drops a file from a copy of the directory, changes a value in another copy, drops a
preset from a copy of the bundle's manifest and changes a value in a copy of its `presets.ttl`, and
each goes red.

A new plugin has no presets until its folder has its presets file and they are generated (`node
tools/gen-presets.mjs`, then `node tools/gen.mjs` for the bundle's manifest and the labels); until
then `tools/gen-presets.mjs` refuses the tree and the plugin's `make test` is red, naming the plugin
and the file to write.
