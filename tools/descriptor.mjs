// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
/*
 * descriptor.mjs — a plugin of ours in omx-contract's descriptor words (omx-contract docs/descriptors.md;
 * docs/declaration-as-descriptor.md):
 *
 *   - descriptorOf(d): the `authored` descriptor of a declaration as tools/gen.mjs loads it: the plugin's
 *     identity, one control per parameter, its ports, its latency, its meters. A plugin folder holding
 *     <stem>.descriptor.json keeps it equal to this render (gen.mjs writes it, --check refuses it stale),
 *     so the travels it states are always what its links resolve to.
 *   - viewOf(descriptor, extras): the declaration tools/gen.mjs resolves, from the descriptor and the
 *     extras its <stem>.decl.json keeps: what the descriptor has no word for.
 *
 * omx-panel lays a panel out from a descriptor of any origin (tools/omx-panel.mjs); for ours it reads this one.
 */
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { choicesOf, metersOf, scaleOf } from './gen.mjs';
import { clapFeatureField, clapFeatureValue } from './format-tables.mjs';
import { installedDataDir, locateContract, OWNERS, ownersOf } from './omx-contract.mjs';
import { meaningOfRole, panelLayout } from './omx-panel.mjs';

/** The descriptor file of a plugin folder. */
export const descriptorFile = (stem) => `${stem}.descriptor.json`;

/** The schema the descriptor words are in, and the release that added them. */
export const DESCRIPTOR_SCHEMA = '../schema/omx-contract.schema.json';
/** The descriptor's word for each meter kind a declaration names. */
const METER_KIND_WORDS = { gain_reduction: 'gain-reduction', level: 'level' };

/** The schema's file in omx-contract's data directory, where the descriptor words are read from. */
export const DESCRIPTOR_SCHEMA_FILE = 'omx-contract.schema.json';

/** The installed omx-contract's schema: the file $OMX_CONTRACT_SCHEMA names (a moved copy standing in for the install,
 * as the perturbation proofs set it beside OMX_CONTRACT_DIR), else the one in $OMX_CONTRACT_DIR when that copy carries
 * it, else the data directory's (`pkg-config --variable=datadir omx-contract`). */
export function descriptorSchemaFile() {
  const file = [process.env.OMX_CONTRACT_SCHEMA, ...[process.env.OMX_CONTRACT_DIR, installedDataDir()].filter(Boolean).map((d) => join(d, DESCRIPTOR_SCHEMA_FILE))].filter(Boolean).find((f) => existsSync(f));
  if (!file) throw new Error(`${DESCRIPTOR_SCHEMA_FILE}: not in the installed omx-contract's data directory; install omx-contract-devel (BUILDING.md)`);
  return file;
}

/** The plugin features a descriptor names, the enum of the schema's `$defs.plugin` features (omx-contract
 * docs/descriptors.md); a declaration's other CLAP features have no word there. */
export function descriptorFeatures(schema = JSON.parse(readFileSync(descriptorSchemaFile(), 'utf8'))) {
  const list = schema?.$defs?.plugin?.properties?.features?.items?.enum;
  if (!Array.isArray(list) || !list.length || list.some((w) => typeof w !== 'string')) throw new Error(`${DESCRIPTOR_SCHEMA_FILE}: $defs.plugin.properties.features.items.enum is not the descriptor's feature words`);
  return list;
}

/** The descriptor's feature words, the installed schema's: never spelled here (tools/test/descriptor-features-check.mjs
 * refuses a list of them in any tool). */
export const FEATURES = descriptorFeatures();

/** The words a control's `meaning` takes, the installed schema's `$defs.meaning` (omx-contract's PARAM_MEANINGS, docs/
 * descriptors.md "Meanings"): never spelled here. */
export function descriptorMeanings(schema = JSON.parse(readFileSync(descriptorSchemaFile(), 'utf8'))) {
  const list = schema?.$defs?.meaning?.enum;
  if (!Array.isArray(list) || !list.length || list.some((w) => typeof w !== 'string')) throw new Error(`${DESCRIPTOR_SCHEMA_FILE}: $defs.meaning.enum is not the descriptor's meaning words`);
  return list;
}
export const MEANINGS = descriptorMeanings();
/** The meaning of a control that states none: a built or scanned descriptor's word, never an authored one's. */
export const UNKNOWN_MEANING = 'unknown';

/**
 * The meaning control `p` (parameter `i` of declaration `d`) declares, or a refusal naming it: the word of the panel role
 * it plays (`role`, read through contract/role-meanings.json), else the word it states itself (a whole declaration's
 * parameter, or a described plugin's descriptor control). Our descriptors are `authored`, so the word is one of the
 * installed schema's and never `unknown` (omx-contract docs/descriptors.md "Meanings": declare, don't infer).
 */
export function meaningOfControl(d, p, i, role, words = MEANINGS) {
  const where = `plugins/${d.stem}: control '${p.symbol}'`;
  if (role !== undefined && p.meaning !== undefined && p.meaning !== role) throw new Error(`${where} plays a panel role whose meaning is '${role}' and states '${p.meaning}'; a control a role binds states no meaning of its own`);
  const m = role ?? p.meaning ?? d.descriptor?.controls?.[i]?.meaning;
  if (m === undefined) throw new Error(`${where} states no meaning; an authored control states its role, a word of omx-contract's PARAM_MEANINGS (the panel role it plays, or "meaning" on its declaration; docs/declaration-as-descriptor.md)`);
  if (m === UNKNOWN_MEANING) throw new Error(`${where} states meaning '${UNKNOWN_MEANING}'; an authored control states a word (contract.descriptor.unknown-authored)`);
  if (!words.includes(m)) throw new Error(`${where} states meaning '${m}', no word of the installed schema's $defs.meaning`);
  return m;
}

/** The omx-contract format a document of this build is written in: MAJOR.MINOR of the installed schema's
 * `x-omx-schema-version` (what a domain document states as `x-omx-contract`); never spelled in a tool. */
export function contractFormat(schema = JSON.parse(readFileSync(descriptorSchemaFile(), 'utf8'))) {
  const m = /^(\d+\.\d+)\.\d+$/.exec(schema?.['x-omx-schema-version'] ?? '');
  if (!m) throw new Error(`${DESCRIPTOR_SCHEMA_FILE}: x-omx-schema-version is not MAJOR.MINOR.PATCH`);
  return m[1];
}

/** The filter responses a control may state: the enum of the schema's `$defs.filterResponse` (omx-contract
 * docs/descriptors.md "Filter responses"), the render of PARAM_FILTER_RESPONSES; never spelled in a tool. */
export function filterResponses(schema = JSON.parse(readFileSync(descriptorSchemaFile(), 'utf8'))) {
  const list = schema?.$defs?.filterResponse?.enum;
  if (!Array.isArray(list) || !list.length || list.some((w) => typeof w !== 'string')) throw new Error(`${DESCRIPTOR_SCHEMA_FILE}: $defs.filterResponse.enum is not the filter responses`);
  return list;
}

/** The installed schema's filter responses, read once, when a control first states one: a tool that meets none needs none. */
let installedResponses;

/** Whether a type choice (a `*_BAND_TYPES` set) picks the shape of the band parameter `p` of `params` is on: the two carry one
 * band number in their symbols (b1_type and b1_freq, eq1Type and eq1Freq, bandType1 and freq1). The band number is the first
 * run of digits: a symbol with another number before its band's (eq2Band1Freq) would be read by that one; no symbol of ours
 * has one, and tools/test/filter-response-check.mjs holds the exact set of controls that state a response. */
export function typedBand(p, params) {
  const band = /\d+/.exec(p.symbol)?.[0];
  return band !== undefined && params.some((q) => /_BAND_TYPES$/.test(q.ref ?? '') && /\d+/.exec(q.symbol)?.[0] === band);
}

/** The response parameter `p` of `where` states, or undefined. A word the schema does not list is refused, and so is one on
 * a band whose shape a type choice picks (`typed`): its response is the choice's value (omx-plugins#218). */
export function responseOfControl(p, where, typed = false) {
  if (p.response === undefined) return undefined;
  installedResponses ??= filterResponses();
  if (!installedResponses.includes(p.response)) throw new Error(`${where}: '${p.symbol}' states the response '${p.response}', no word of the schema's $defs.filterResponse`);
  if (typed) throw new Error(`${where}: '${p.symbol}' states a response, and a type choice picks its band's shape: its response is the choice's value`);
  return p.response;
}

/** The extension bag's source fields our faces write (omx-contract docs/descriptors.md, The extension bag): CLAP's
 * open features, in the face's order, and the LV2 face's types as its .ttl states them. */
export const CLAP_FEATURES_FIELD = 'clap_plugin_descriptor.features';
export const LV2_TYPE_FIELD = 'rdf:type';
const LV2_PLUGIN = 'lv2:Plugin';

/** What every LV2 face states it can use (tools/gen.mjs writes lv2:optionalFeature lv2:hardRTCapable), the
 * descriptor's needs.extensions.optional. */
export const LV2_HARD_RT = 'lv2:hardRTCapable';

/** The bag of a declaration: `{ clap?, lv2 }`. */
export function extensionsOf(d) {
  const open = d.clap.features.filter((f) => !FEATURES.includes(f));
  return {
    ...(open.length ? { clap: { [CLAP_FEATURES_FIELD]: open.length === 1 ? clapFeatureField(open[0]) : open.map(clapFeatureField) } } : {}),
    lv2: { [LV2_TYPE_FIELD]: d.lv2.class === LV2_PLUGIN ? LV2_PLUGIN : [LV2_PLUGIN, d.lv2.class] },
  };
}

/** The declaration's CLAP features and LV2 class, read back from a descriptor's words and bag. */
function bagOf(descriptor, file) {
  const ext = descriptor.extensions ?? {};
  const open = [ext.clap?.[CLAP_FEATURES_FIELD] ?? []].flat();
  const types = [ext.lv2?.[LV2_TYPE_FIELD] ?? []].flat();
  if (!Array.isArray(open) || open.some((f) => FEATURES.includes(clapFeatureValue(f)))) throw new Error(`${file}: extensions.clap["${CLAP_FEATURES_FIELD}"] holds CLAP's open features, a list without the ones plugin.features names`);
  if (!types.includes(LV2_PLUGIN) || types.length > 2) throw new Error(`${file}: extensions.lv2["${LV2_TYPE_FIELD}"] is the LV2 face's types, "${LV2_PLUGIN}" and at most its class`);
  return { features: [...descriptor.plugin.features, ...open.map(clapFeatureValue)], class: types.find((t) => t !== LV2_PLUGIN) ?? LV2_PLUGIN };
}

/** A descriptor's unit for a travel whose link resolves to `unit`: the item list's "" is a ratio or a fraction,
 * and a ratio (n:1) states `ratio`, the one word the descriptor says beyond its link (gap 4). */
const RATIO = 'ratio';

/** An integer travel's scale (PARAM_SCALES): stepped, what CLAP_PARAM_IS_STEPPED, lv2:integer and the parameter contract
 * say; log when its law is logarithmic (an integer frequency), which its LV2 face states with pprops:logarithmic beside
 * lv2:integer and plugin-hostd's describe reads as log (plugin-hostd#142). */
const STEPPED = 'stepped';
const integerScale = (p) => (scaleOf(p) === 'log' ? 'log' : STEPPED);
export const travelUnit = (unit, authored) => (unit === 'none' && authored === RATIO ? RATIO : unit);

/** A reference link, `<file>#<NAME>[.<field>]`, as its parts. */
const LINK = /^(data\/[A-Za-z0-9_./-]+\.json)#([A-Za-z0-9_]+)(?:\.([A-Za-z0-9_]+))?$/;
export function parseLink(link) {
  const m = LINK.exec(link ?? '');
  if (!m) return undefined;
  const kernel = /^data\/kernels\/([a-z0-9_]+)\.json$/.exec(m[1])?.[1];
  return { file: m[1], ref: m[2], field: m[3], kernel };
}

/** The per-control extras a declaration keeps: how a value is read, not the value. */
export const CONTROL_EXTRAS = ['forKind', 'defaultRef', 'defaultId', 'defaultBand', 'perBand', 'unit', 'values', 'own', 'control'];

/**
 * The LV2 port groups of declaration `d` (as tools/gen.mjs loads it), in panel section order: one per section, or,
 * for a section the declaration splits (`subgroups`: tools/variants.mjs for a variant, tools/gen.mjs chainSubgroups
 * for a chain), one per subgroup and one for the section's
 * controls no subgroup holds, if any. Each is `{ key, label, path, controls, priority }`: `key` its lv2:symbol, `label`
 * its lv2:name and rdfs:label, `path` its controls' descriptor `group` (the panel section's label first, the group's
 * last; a section's own group has a one-element path), `priority` its lv2:displayPriority, counted down section by
 * section in the order each section's first port comes, a section's groups together and, within it, in the order
 * their first port comes (a host that shows the higher first, as Zynthian does, shows a section's bands together,
 * never split by a later section whose ports come before a band's). A section with no controls left makes no group.
 */
export function portGroupsOf(d) {
  const groups = [], sectionOf = new Map();
  for (const s of d.panel?.sections ?? []) {
    const subs = d.subgroups?.[s.key] ?? [];
    const held = new Set(subs.flatMap((g) => g.controls));
    const own = s.controls.filter((sym) => !held.has(sym));
    const mine = [...(own.length ? [{ key: s.key, label: s.label, path: [s.label], controls: own }] : []),
      ...subs.map((g) => ({ key: g.key, label: g.label, path: [s.label, g.label], controls: g.controls }))];
    for (const g of mine) sectionOf.set(g, s);
    groups.push(...mine);
  }
  const indexOf = new Map(d.params.map((p, i) => [p.symbol, i]));
  const first = (controls) => Math.min(...controls.map((sym) => indexOf.get(sym) ?? Infinity));
  // a section's groups stay together, placed where the section's first port comes (omx-strip's EQ bands 5 to 32 are
  // ports appended after Comp and Order, and still come with the EQ); within a section, by each group's first port
  const order = [...groups].sort((a, b) => first(sectionOf.get(a).controls) - first(sectionOf.get(b).controls) || first(a.controls) - first(b.controls));
  for (const g of groups) g.priority = groups.length - order.indexOf(g);
  return groups;
}

/**
 * `{ descriptor, extras }` of declaration `d`, every parameter resolved. Each control's id is the
 * parameter's index; its symbol and name the parameter's; a toggle is a toggle, an integer with labelled
 * values a choice (ids the values, as text), any other parameter a travel with the declared unit and
 * scale; its group the label of the panel section listing it (and of its port group within it, where the
 * declaration splits the section: portGroupsOf), its meaning the one its declared role
 * plays, else the one it states (meaningOfControl, which refuses a control with none); its source the link its travel is read from, or the face for a parameter of the face's own.
 * `extras` carries what the descriptor has no word for: the per-kind come-up values.
 */
export function descriptorOf(d) {
  const groupOf = new Map();
  for (const g of portGroupsOf(d)) for (const sym of g.controls) groupOf.set(sym, g.path);
  const meaningOf = new Map();
  for (const [role, syms] of Object.entries(d.panel?.roles ?? {})) {
    const m = meaningOfRole(role);
    if (m && m !== UNKNOWN_MEANING) for (const sym of [syms].flat()) if (!meaningOf.has(sym)) meaningOf.set(sym, m);
  }
  // the release a link is read from: its owner (the contract directory's manifests, from omx-contract 2.15.0
  // on; omx-contract itself before) at the version the render read was installed at
  let owners;
  const atOf = (rel) => {
    if (owners === undefined) {
      // the owners beside the render read (owners.json: a union render and every copy of it carry
      // one, OMX_CONTRACT_DIR's included); never the installed contract directory's manifests, which
      // hold the installed omx-plugins, not this tree's
      const where = locateContract(d.tree);
      owners = ownersOf(where.contractdir ?? where.dir);
      if (!owners.size) throw new Error(`${where.at ?? where.dir}: the render read carries no ${OWNERS}, so a link's owner is unknown; a build reads the owners of the render it is handed, never the installed contract directory's`);
    }
    const owner = owners.get(rel.split('#')[0]) ?? { package: 'omx-contract' };
    return owner.version ? `${owner.package}@${owner.version}` : null;
  };
  const face = `plugins/${d.stem}/omx_${d.kernel}_clap.c#clap_entry`;
  const choiceUnits = {}, byKind = {};
  const controls = d.params.map((p, i) => {
    const c = { id: i, symbol: p.symbol, name: p.name };
    // a described control's prose is the descriptor's own word, kept as written
    const doc = d.descriptor?.controls[i]?.doc;
    if (doc !== undefined) c.doc = doc;
    const choices = choicesOf(p);
    if (p.kind === 'toggle') Object.assign(c, { kind: 'toggle', default: p.def !== 0 });
    else if (choices) {
      Object.assign(c, { kind: 'choice', ids: choices.map((x) => String(x.value)), labels: choices.map((x) => x.label), values: choices.map((x) => x.value), default: String(p.def) });
      // a choice that states no unit, `none` since C2, has no entry
      if (p.unit && p.unit !== 'none') choiceUnits[p.name] = p.unit;
    } else {
      c.kind = 'travel';
      c.travel = { min: p.min, max: p.max, step: p.kind === 'integer' ? 1 : 0, unit: travelUnit(p.unit, d.descriptor?.controls[i]?.travel?.unit), default: p.def, scale: p.kind === 'integer' ? integerScale(p) : scaleOf(p) };
    }
    if (groupOf.has(p.symbol)) c.group = groupOf.get(p.symbol);
    c.meaning = meaningOfControl(d, p, i, meaningOf.get(p.symbol));
    // a fixed filter's response: the parameter's own word, or (a described control) the descriptor's
    const response = responseOfControl({ symbol: p.symbol, response: p.response ?? d.descriptor?.controls[i]?.response }, `plugins/${d.stem}`, typedBand(p, d.params));
    if (response !== undefined) c.response = response;
    // a parameter declared but unused is hidden everywhere and drawn nowhere (docs/chain-order-positions.md)
    if (p.unused) Object.assign(c, { hidden: true, automatable: false });
    else c.automatable = true;
    c.source = p.from ? { from: atOf(p.from) ? { link: p.from, at: atOf(p.from) } : p.from } : { impl: face };
    if (p.byKind) byKind[p.symbol] = p.byKind;
    return c;
  });
  const ports = [
    { id: 0, name: 'in', kind: 'audio', direction: 'in', role: 'main', channels: 2, layout: 'stereo' },
    ...(d.sidechain ? [{ id: 1, name: d.sidechain.symbol, kind: 'audio', direction: 'in', role: 'sidechain', channels: 1, layout: 'mono' }] : []),
    { id: 0, name: 'out', kind: 'audio', direction: 'out', role: 'main', channels: 2, layout: 'stereo' },
  ];
  // each meter as the faces publish it: its CLAP id (its index), the symbol a host reads it by, its range, and
  // the kernel readout it publishes, linked where its travel would be; a level the face measures is the face's own;
  // and the meter words (gen.mjs meterWords): what it measures where the plugin knows it, whether the plugin holds it
  // until read, and on a level whether it carries a clip word (omx-contract refuses the word on a gain reduction)
  const meters = metersOf(d).map((m, k) => {
    const link = m.readout ? `data/kernels/${d.kernel}.json#readouts[${m.readout.name}]` : undefined;
    return {
      id: k, symbol: m.id, name: m.label, ...(m.readout ? { doc: m.readout.doc } : {}), kind: METER_KIND_WORDS[m.kind], channels: m.channels,
      unit: m.unit, min: m.min, max: m.max, scale: m.scale,
      ...(m.measurement ? { measurement: m.measurement } : {}), held: m.held, ...(m.kind === 'level' ? { clip: m.clip } : {}),
      source: link ? { from: atOf(link) ? { link, at: atOf(link) } : link } : { impl: face },
    };
  });
  // a modulated delay's sweep (the rotary's), as its descriptor states it: each end a frame count or a ref to a kernel
  // scalar in frames or ms; a ref names the kernel's package
  const sweep = d.descriptor?.latency?.sweep;
  const sweepRefs = sweep ? [sweep.min, sweep.max].some((e) => typeof e === 'object' && e !== null) : false;
  const descriptor = {
    $schema: DESCRIPTOR_SCHEMA,
    // the packages whose items the file refers to by name, in order; a file that refers to none has no requires
    ...(sweepRefs ? { requires: ['omx-dsp'] } : {}),
    origin: 'authored',
    plugin: { id: d.clap.id, format: 'clap', uri: d.lv2.uri, name: d.name, vendor: d.vendor, version: d.version, doc: d.description, features: d.clap.features.filter((f) => FEATURES.includes(f)) },
    controls,
    ports,
    // what the host must hand: the tempo (a plugin that syncs to it), as its descriptor says; the RT capability always
    // a plugin that reads the tempo maps the time:Position's URIs when its LV2 host lends urid:map
    needs: d.descriptor?.needs?.tempo ? { tempo: true, extensions: { optional: ['urid:map', LV2_HARD_RT] } } : { extensions: { optional: [LV2_HARD_RT] } },
    latency: { reports: true, ...(sweep ? { sweep } : {}) },
    ...(meters.length ? { meters } : {}),
    ...(Object.keys(choiceUnits).length ? { choiceUnits } : {}),
    extensions: extensionsOf(d),
    source: { impl: face },
  };
  return { descriptor, extras: { byKind } };
}

/** The descriptor file's text: what `node tools/gen.mjs` writes and `--check` holds equal. */
export const descriptorText = (d) => `${JSON.stringify(descriptorOf(d).descriptor, null, 2)}\n`;

/** A link's provenance stamp, `"at": "<package>@<version>"`, its package kept and its version taken (contentOf). */
const AT_VERSION = /("at": "[a-z][a-z0-9]*(?:-[a-z0-9]+)*)@[A-Za-z0-9._+-]+"/g;

/**
 * A generated file's content: its text with every link's provenance version left out, `"at": "<package>@<version>"`
 * read as `"at": "<package>@"`. The version is only the release of the link's owner the value was read at (atOf
 * above); a release of omx-dsp (or of any owner) that leaves every linked value as it was changes nothing a plugin is
 * made of, so the generator keeps the file as committed, stamped with the release it was last really generated at,
 * and `--check` holds it fresh. The package is kept: a link that moves to another owner is a change of content, and so
 * is every other byte.
 */
export const contentOf = (text) => text.replace(AT_VERSION, '$1@"');

/** Whether two texts of a generated file say the same (contentOf); null, a missing file, is never the same. */
export const sameContent = (a, b) => a === b || (a !== null && b !== null && contentOf(a) === contentOf(b));

/**
 * The description of declaration `d` (as tools/gen.mjs loads it): its descriptor laid out by omx-panel under its
 * declared panel. Every table in published order, each parameter by its symbol and its declared id.
 * Throws on what a host would refuse whole.
 */
export function panelDescription(d) {
  // the units the faces serve beside it (the parameter contract, the declaration's): a ratio travel with no unit of
  // its own is served as ratio (omx-contract's param-contract unit 258, travelUnit), by the LV2 face and the contract
  // alike, so its role is judged on that unit
  // the meanings a described plugin's controls state stay (descriptorOf refuses a control with none), nothing else of it
  const stated = d.descriptor && { controls: d.descriptor.controls.map((c) => (c.meaning === undefined ? {} : { meaning: c.meaning })) };
  const { descriptor, extras } = descriptorOf({ ...d, descriptor: stated });
  descriptor.controls.forEach((c, i) => {
    if (c.travel) c.travel.unit = travelUnit(c.travel.unit, d.descriptor?.controls[i]?.travel?.unit);
  });
  return panelLayout(descriptor, { panel: d.panel, ns: `fx.${d.face ?? d.kernel}`, where: `plugins/${d.stem}`, ...extras });
}

/**
 * Whether declaration `decl` is whole: a base of variants (omx-eq) or a chain (omx-strip) keeps its own
 * parameters, identity and prose, and its descriptor is a render of it (gen.mjs writes it, --check holds it),
 * never an input. A single-kernel plugin's <stem>.decl.json is the extras of its descriptor, and carries none
 * of these.
 */
export const isWhole = (decl) => decl.variants !== undefined || decl.binding === 'chain';

/** The declaration fields the descriptor says: an extras file beside a descriptor carries none of them. */
const SAID = ['name', 'vendor', 'version', 'params', 'description'];

/**
 * A whole single-kernel declaration as its two files, the inverse of viewOf: `{ descriptor, extras }`,
 * `descriptor` rendered from `prepared` (the declaration tools/gen.mjs resolved from `raw`), `extras`
 * `raw` without what the descriptor says, each parameter's own words (CONTROL_EXTRAS) under `controls`
 * by symbol. A travel the contract's control `ratio` reads with no unit states `ratio` (n:1), as every
 * described ratio of ours does.
 */
export function describedOf(raw, prepared) {
  const descriptor = descriptorOf(prepared).descriptor;
  descriptor.controls.forEach((c, i) => {
    if (c.travel && c.travel.unit === 'none' && prepared.controls?.[i]?.name === 'ratio') c.travel.unit = RATIO;
  });
  const extras = {};
  for (const [k, v] of Object.entries(raw)) {
    if (SAID.includes(k) || k === 'clap') continue;
    if (k === 'lv2') {
      const { uri, class: cls, ...rest } = v;
      if (Object.keys(rest).length) extras.lv2 = rest;
      continue;
    }
    extras[k] = v;
  }
  const controls = Object.fromEntries(raw.params.flatMap((p) => {
    const x = Object.fromEntries(CONTROL_EXTRAS.filter((k) => k in p).map((k) => [k, p[k]]));
    return Object.keys(x).length ? [[p.symbol, x]] : [];
  }));
  if (Object.keys(controls).length) extras.controls = controls;
  return { descriptor, extras };
}

/**
 * The declaration `extras` (a <stem>.decl.json beside a descriptor) and `descriptor` make together, as
 * tools/gen.mjs resolves it: identity from the descriptor's plugin block, one parameter per control (its
 * reference read from the control's source link, or its travel typed for a control of the face's own),
 * and each control's extras (`controls`, by symbol) folded in. Throws, naming `file`, on what the two
 * would both say or what neither does.
 */
export function viewOf(descriptor, extras, file) {
  for (const k of SAID) if (k in extras) throw new Error(`${file}: "${k}" is the descriptor's to say (${descriptorFile(extras.stem)})`);
  if (extras.clap !== undefined || extras.lv2?.uri !== undefined || extras.lv2?.class !== undefined) throw new Error(`${file}: the plugin's CLAP id and features, its LV2 URI and class are the descriptor's to say (${descriptorFile(extras.stem)}: plugin and extensions)`);
  if (descriptor.origin !== 'authored') throw new Error(`${file}: ${descriptorFile(extras.stem)} is ${descriptor.origin}; ours is authored`);
  const known = new Set(descriptor.controls.map((c) => c.symbol));
  for (const sym of Object.keys(extras.controls ?? {})) if (!known.has(sym)) throw new Error(`${file}: "controls" names '${sym}', no control of the descriptor`);
  const { controls: perControl = {}, ...rest } = extras;
  const pl = descriptor.plugin;
  const bag = bagOf(descriptor, file);
  const params = descriptor.controls.map((c, i) => {
    if (c.id !== i) throw new Error(`${file}: the descriptor's control ${i} has id ${JSON.stringify(c.id)}; our ids are the parameter order`);
    const x = perControl[c.symbol] ?? {};
    for (const k of Object.keys(x)) if (!CONTROL_EXTRAS.includes(k)) throw new Error(`${file}: '${c.symbol}' keeps "${k}", which is not an extra (${CONTROL_EXTRAS.join(', ')})`);
    const p = { symbol: c.symbol, name: c.name };
    const from = c.source?.from;
    if (from !== undefined) {
      const link = parseLink(typeof from === 'string' ? from : from.link);
      if (!link) throw new Error(`${file}: '${c.symbol}' reads its travel from ${JSON.stringify(from)}, not a link <file>#<NAME>[.<field>]`);
      p.ref = link.ref;
      if (link.field) p.field = link.field;
      if (link.kernel && (rest.kernels ?? [rest.kernel]).length > 1) p.kernel = link.kernel;
      // an integer travel is stepped, as both faces and the parameter contract state it; its faces' log hint is its unit's
      if (c.travel && c.travel.scale !== (c.travel.step === 1 ? integerScale({ unit: c.travel.unit, min: c.travel.min }) : scaleOf({ unit: c.travel.unit }))) p.scale = c.travel.scale;
    } else {
      // a control of the face's own: its travel is typed, the reason kept with it
      if (!x.own) throw new Error(`${file}: '${c.symbol}' has no source link and no "own" reason`);
      if (c.kind === 'toggle') Object.assign(p, { unit: 'none', min: 0, max: 1, def: c.default ? 1 : 0, kind: 'toggle' });
      else if (c.kind === 'travel') Object.assign(p, { unit: c.travel.unit, min: c.travel.min, max: c.travel.max, def: c.travel.default, ...(c.travel.step === 1 ? { kind: 'integer' } : {}) });
      else throw new Error(`${file}: '${c.symbol}', a ${c.kind} of the face's own, is not a toggle or a travel`);
    }
    return { ...p, ...x };
  });
  return { ...rest, name: pl.name, vendor: pl.vendor, version: pl.version, description: pl.doc, clap: { id: pl.id, features: bag.features }, lv2: { uri: pl.uri, class: bag.class, ...rest.lv2 }, params };
}
