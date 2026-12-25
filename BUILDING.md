<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# Building omx-plugins

## Dependencies

| What | Fedora | Debian | Used for |
|---|---|---|---|
| omx-dsp ≥ 0.34.0 (`pkg-config omx-dsp`) | `omx-dsp-devel` (channel) | `libomxdsp-dev` (channel) | the DSP: every kernel lives there, none here (since 0.26.0: the dynamic EQ, the multiband's controls and readouts, the compressor's key) |
| omx-contract ≥ 3.12.0 (`pkg-config omx-contract`) | `omx-contract-devel` (channel) | `libomx-contract-dev` (channel) | the declarations: every parameter's travel, read from its installed `omx-contract.json`, and the EQ default rule (its C render; the generators build a small probe, so they need the C compiler too) |
| omx-dsp-rt-gate | `omx-dsp-rt-gate` (channel) | `omx-dsp-rt-gate` (channel) | tests: `make rt-gate`, the static real-time gate over the faces' audio and worker functions |
| openmixer CLAP extensions | `omx-clap-devel` (channel) | `libomx-clap-dev` (channel) | `<omx-clap/ext.h>` |
| the omx-contract command ≥ 3.12.0 | `omx-contract` (channel) | `omx-contract` (channel) | the generators: the union of the contract directory, read through `omx-contract render --installed` |
| CLAP 1.2 headers | `clap-devel` | `clap-headers` (built from the pinned CLAP, see Open-Mixer/.github) | the CLAP face |
| LV2 headers | `lv2-devel` | `lv2-dev` | the LV2 face |
| C compiler, make, pkg-config | `gcc make pkgconf-pkg-config` | `build-essential pkgconf` | |
| lilv | `lilv lilv-devel` | `lilv-utils liblilv-dev` | tests: the oracles' LV2 host, `lv2ls`, `lv2info` |
| Node.js ≥ 18 | `nodejs` | `nodejs` | tests and `make gen`: the generators |
| omx-panel ≥ 0.13.0 (the `omx-panel` command, `/usr/share/omx-panel`; `$OMX_PANEL_DIR` names another tree, `$OMX_PANEL` another command) | `omx-panel` (channel) | `omx-panel` (channel) | the panels: the layout every face serves and the MOD GUI of each plugin, from its descriptor and its declared panel |
| sord | `sord` | `sordi` | tests: `sord_validate` on the LV2 bundle |
| omx-clap-host | `omx-clap-host` (channel) | `omx-clap-host` (channel) | tests: `omx-clap-scan` (the check says SKIP when it is absent; CI and the package builds install it) |

From omx-contract 2.15.0 on, the kernels' definitions ship with omx-dsp into omx-contract's contract
directory (`pkg-config --variable=contractdir omx-contract`), and the installed `omx-contract.json` holds
only the shared facts. The generators then read the union of that directory through the omx-contract CLI,
`omx-contract render --target json --installed`, rendered into `build/contract-union-<digest>/` (a name only that content has, so parallel make targets never share a half-written render): the CLI is
`$OMX_CONTRACT_CLI` (its `bin/omx-contract.mjs`) or `omx-contract` on `PATH`, which the omx-contract
RPM installs. A descriptor's links name the
package that owns each definition, from the directory's manifests.

A Debian build host gets the omx-contract command from the `omx-contract` package (a Build-Depends), so
`debian/rules` runs `make test` whole, as the RPM build does; `tools/deps-check.sh` holds both.

The channel is the OpenMixer package repository, added by installing the openmixer-release package
(`https://www.openmixer.org/rpm/openmixer-release.noarch.rpm` for dnf,
`https://www.openmixer.org/deb/openmixer-release.deb` for apt). With it installed, `dnf builddep packaging/omx-plugins.spec` or `apt-get build-dep ./` installs
everything above.

The floors are written once, in the packaging: `packaging/omx-plugins.spec` (`BuildRequires`, a floor and no ceiling:
`BuildRequires: omx-dsp-devel >= 0.34.1`) and `debian/control` (the same floor: `(>= 0.34.1~)`); `tools/deps-check.sh`
holds the two equal and fails on any ceiling. Nothing else names a version: the Makefile reads the floors from the spec,
and building the archive stops, naming the dependency, the floor and what `pkg-config` finds installed, when an installed
release is below it.

## Build, test, install

```sh
make                      # every plugin: plugins/<name>/build/
make test                 # the fast set the package builds run: declaration checks, in-process probes, lib-test
make test-heavy           # the built faces through a host: oracles, host-check, curve proof (CI, every PR)
make rt-gate              # no audio-thread function of an LV2 face can allocate, lock, block, do I/O or log (part of make test)
make install DESTDIR=/tmp/stage LIBDIR=/usr/lib64   # <CLAPDIR>/*.clap (default /usr/lib/clap, any LIBDIR), <LIBDIR>/lv2/*.lv2/
make install-devel DESTDIR=/tmp/stage LIBDIR=/usr/lib64   # headers, <LIBDIR>/libomxplugins.a, <LIBDIR>/pkgconfig/omx-plugins.pc, and each plugin's descriptor
                                                         # in <DATADIR>/omx-contract/contract.d/omx-plugins/ (make install-contract, CONTRACTDIR=)
make version              # the release version
```

`make` also builds `build/lib/libomxplugins.a`: every shipped plugin's CLAP face, compiled with
`-DOMX_CLAP_STATIC` (the face then defines only its `omx_clap_entry_<kernel>`, not CLAP's
`clap_entry`, so all of them link into one program), and `lib/omx_clap_static.c`, the table of those
entries by CLAP id that `include/omx-plugins/clap_static.h` declares. A host links it through
`pkg-config omx-plugins` and opens any plugin in-process, with no `.clap` file and no `dlopen`.
`make lib-test` installs the devel files into `build/lib/stage`, builds
`tools/test/static-table-host.c` from the staged `omx-plugins.pc` alone and runs it: every plugin's
CLAP id is in the table once, and each one is created through its factory, activated and run.

Before the plugins, `make test` runs `make units` (the param-contract units are the header's), `make panel-words`
(`tools/test/panel-words-check.mjs`: the five panel enums of `include/omx-plugins/panel_description.h` are omx-panel's panel
domain, expanded from its render `omx-panel/codes.h` with no code spelled, and the table enum is omx-clap's list) and
`make panel-layout` (`tools/test/panel-layout-test.mjs`: our plugins' descriptors state no unknown word, and
omx-panel's layout of each finds the declared family and roles; the layout's own rules are omx-panel's
[docs/panel-layout.md](https://github.com/Open-Mixer/omx-panel/blob/main/docs/panel-layout.md)) and `make descriptor-view`
(`tools/test/descriptor-view-test.mjs`: each described plugin's descriptor fresh and in omx-contract's
words, and the declaration its view) and `make descriptor-features` (`tools/test/descriptor-features-check.mjs`: the
descriptor's feature words are read from the installed schema, and no tool lists them) and `make placement-strips`
(`tools/test/placement-strips-check.mjs`: a declaration's `console.placement.strips` is a restriction to fewer than the
rack kinds the schema enumerates, never the whole set, never a kind without a rack).

After the plugins, `make round-trip` runs the round trip: for every plugin with a descriptor it generates
(`node tools/gen.mjs`), builds both faces, scans each built face back with `plugin-hostd-probe describe` (plugin-hostd
>= 0.7.0 on `PATH`, its format tables installed) and compares the scanned descriptor with the authored one word by
word (`tools/round-trip.{sh,mjs}`): `equal`, `lost <format> <word>` or `differs`. It fails on a `differs`, a bag
that is not equal or a loss it does not name, and its self-test breaks a copy of a descriptor and of a built `.ttl`
and wants both red ([docs/declaration-as-descriptor.md](docs/declaration-as-descriptor.md)).

A plugin's checks are split between its `make test` (the fast set a package build runs) and its
`make test-heavy` (the steps that run the built faces through a host: 3 to 6 below and the declared
oracles), which CI runs on every pull request in four parallel slices (`OMX_HEAVY_SHARD=i/4`).
`tools/test/test-split.json` lists every step under its target and `make test-split` holds the
Makefiles and CI to it, so a step cannot fall out of both. Together they run, in order:

1. **freshness**: every generated file matches what its declaration generates today;
2. **parameters**: the built CLAP plugin's parameters, read through `clap_plugin_params`, are the
   declaration's, in order, with the host's bypass last;
3. **plugin probe** (`test/plugin-probe.c`): the CLAP and LV2 builds, run over a deterministic
   signal in uneven blocks with parameter changes, are bit-identical to the omx-dsp kernel called
   directly, at every declared rate, engaged, bypassed and re-activated;
4. **delay oracle** (`test/delay-oracle.c`): at 44.1, 48, 96 and 192 kHz, on both builds, the
   echoes, ping-pong, mix and bypass computed from the definition of a delay, not from omx-dsp;
5. **No MOD GUI is shipped**: omx-plugins carries no generated MOD GUI file (`make no-modgui`); a host generates it from the
   plugin's description with omx-modgui-sync;
6. **host check**: `omx-clap-scan` loads the CLAP file, `lv2ls`/`lv2info` read the LV2 bundle;
7. **port groups** (`tools/port-groups-probe.c`, `tools/port-groups-check.mjs`): the LV2 bundle,
   read through lilv, holds one `pg:Group` per panel section (its `lv2:symbol` the section's key, its
   `lv2:name` and `rdfs:label` the section's label), and each parameter a section lists carries
   `pg:group` naming it; no other port is grouped. A section a declaration with variants marks
   `"subgroups": "band"` is a group per band instead (`band<n>`, `Band <n>`: omx-eq8's Band 1 ... Band 8),
   the panel section drawn as declared; a chain's section so marked is a group per band of the element it
   lists (`<element id><n>`, `<element name> <n>`: omx-strip's EQ 1 ... EQ 32), and what it lists beside the
   bands (the element's switch, its band count) stays in the section's group. `make band-groups`
   (`tools/test/band-port-groups-check.mjs`) holds every plugin's generated TTL, read by `serdi`, to its model:
   a band of several controls has a group of its own, shared with no other band and holding nothing else.
   A control repeated alone (omx-geq's faders, omx-multiband's crossovers) stays in its section's group. Every group states an `lv2:displayPriority`, counted down section
   by section in the order each section's first port comes, and within a section in the order each group's
   first port comes, so a host showing the higher first (Zynthian) shows a section's groups together
   (omx-strip's EQ 1 ... EQ 32 before Comp, though the ports of bands 5 to 32 come after it);
8. **panel description** (`tools/panel-probe.c`, `tools/panel-check.mjs`): each built face is opened
   as a host opens it (the `.clap` through `clap_entry`, the LV2 bundle through lilv) and its
   `org.openmixer.panel-description/1` read back: the family, the sections, every listed parameter as
   a control in its section and order, the roles and displays equal the declaration's panel, the
   fingerprint is the SHA-256 of what it serves, and every meter a display reads is one the face
   serves (a `clap.meters/1` meter of that id on CLAP, the meter's output port on LV2).
   The CLAP face also serves the same panel cut down, `org.openmixer.control-layout.draft/1` (the shape OpenMixer
   would propose to CLAP: sections, controls and the displays that read `clap.meters/1`; no family, roles,
   placement defaults or fingerprint). `make control-layout` (`tools/test/control-layout-check.mjs`, part of
   `make test`) reads every shipped face with `omx-clap-scan --json`, whose host rules leave none of it out, and
   holds it equal to the panel description cut down.
8. **CLAP extensions** (`tools/clap-ext-probe.c`, `tools/clap-ext-check.mjs`): the CLAP face's
   `org.openmixer.param-contract/1` (each parameter's symbol, unit, scale and step, version 1, the
   fingerprint of what it serves), its `clap.remote-controls` pages (each section's controls, eight
   a page) and its `clap.track-info`: under each placement, before and after activation, every
   parameter comes up at the contract's default for that kind of channel (a delay's or reverb's mix
   fully wet on a return), else its own, and a value the host set stays.

A plugin whose declaration lists `oracles` also runs each `test/<name>.c` on both builds: an oracle
moved from the console engine with its effect, at the nine oracle rates, reading only the faces' audio
(omx-transient's `test/transient-arms.c`, the engine's transient arms).

For omx-strip, steps 3 and 4 are one **strip oracle** (`test/strip-oracle.c`): at 44.1, 48, 96
and 192 kHz, on both builds, in each of the 24 stage orders and at the defaults, the output equals
omx-dsp's strip modules called in sequence by the oracle itself; bypass is the identity. omx-strip
carries no MOD GUI (none is shipped; a host generates it).

## Layout

```
plugins/<name>/
  <name>.decl.json        THE declaration: parameters, identity, panel
  omx_<kernel>_core.h     the binding: each parameter to the kernel's resolve(), and the core's vtable
                          (struct omx_face_core) the shared faces call; for a variant of a band-count family
                          (tools/variants.mjs: omx-eq8, omx-eq16, omx-eq32) only its names and its band count over
                          the family's ONE generated core, include/omx-plugins/<face>_family_core.h (#298)
  omx_<kernel>_clap.c     the CLAP face's descriptor: the plugin's struct omx_face (its tables, its
                          meters, its key, its core vtable) and its entry, omx_clap_entry_<kernel>
                          (clap_entry in a standalone .clap); the face itself is lib/omx_clap_face.c
  omx_<kernel>_lv2.c      the LV2 face's descriptor and lv2_descriptor(); the face is lib/omx_lv2_face.c
  generated/              written by `make gen`, committed: the parameter header and the LV2 bundle
  test/                   the probe and the oracle
include/omx-plugins/      shared C shapes (no DSP): panel_description.h and param_contract.h, the openmixer
                          extensions and their rows; clap_static.h, libomxplugins' table; face.h, what a plugin
                          hands the shared faces (struct omx_face), and clap_face.h and lv2_face.h, the faces' entry
                          points; preset_file.h, the reader of a factory preset, and number_text.h, a number as text
                          in every host's language
contract/                 the definitions installed beside the descriptors in omx-contract's contract
                          directory
lib/                      omx_clap_static.c (the table's rows are generated), omx-plugins.pc.in, and the
                          two faces every plugin shares: omx_clap_face.c (one object in libomxplugins.a)
                          and omx_lv2_face.c, each built beside the plugin's descriptor file
tools/                    gen.mjs (header + TTL), descriptor.mjs (a declaration as its plugin
                          descriptor), omx-panel.mjs (where the installed omx-panel is found: its layout of a
                          descriptor, its lists) and param-contract.mjs (the extensions' rows),
                          panel-file.mjs (a declaration's panel as the file `omx-panel modgui` reads; the wizard's check, nothing is shipped),
                          the test helpers,
                          omx-new-plugin.mjs (the wizard), plugin-recipe.mjs (completeness)
recipes/                  plugin.recipe.json, the templates tools/gen.mjs writes from
schema/                   plugin.decl.schema.json, the shape of a declaration
```

## The same sources, the same bytes

A plugin's qualification pin is the SHA-256 of the files a host loads, and a qualification record applies while they
are unchanged, so a plugin nobody changed must keep its bytes. No build directory reaches a binary: every face and
the library are compiled with `-ffile-prefix-map=<tree>=/usr/src/debug/omx-plugins` (`DEBUG_SRC`, in the Makefiles'
own flags, which come after the distribution's `CFLAGS` and so win over a map of theirs, Debian's `fixfilepath` too). `make reproducible` builds every plugin twice, at two directories of different names and
depths, and fails on any `.clap` or LV2 bundle file that differs (`tools/test/reproducible-check.sh`, with its
`--self-test`: a random build id and the build path put back each go red); CI runs it with the RPM's flags. The RPM
spec seeds no build id with the package's version-release, names no debuginfo file with it, writes no package note
(`.note.package`, the NVR in every ELF) and runs no dwz multifile,
which would tie every plugin's `.gnu_debuglink` CRC to every other plugin's debug info; `debian/rules` skips `dh_dwz`
for the same reason.

What still changes a plugin's bytes is its own version (below, never the package's), and a dependency header whose
types change the debug info and so the build id and the `.gnu_debuglink` CRC even when the code is the same.
**The debug sources.** The path every binary's debug info names its sources by is `/usr/src/debug/omx-plugins/`
followed by the source's path in the tree: the distribution's place for debug sources, with the package's name and
no version (owner, 2026-11-28), so two releases of an unchanged plugin name the same paths and are the same bytes.
rpm's `find-debuginfo` rewrites and collects only sources under the build directory, and none is there, so the spec
installs them itself: `make install-debug-sources DESTDIR=<root>` (`tools/install-debug-sources.sh`) reads, from every
built plugin's and the test instruments' debug info, each source it names under `/usr/src/debug/omx-plugins/`, copies
that file of the tree there, and fails, naming it, when a named source is not a file of the tree or no binary names
one; `find-debuginfo` puts every file under `/usr/src/debug` into `omx-plugins-debugsource`. The Debian packages
carry no debug sources (`dh_strip` makes the `-dbgsym` packages of the debug info alone), and their binaries name the
same paths, from the same Makefiles.

## A plugin's own version

Each plugin has a version of its own, declared once, and an omx-plugins release leaves every plugin it did not change
byte-identical: the same `.clap`, the same LV2 bundle, so the same pin and the same qualification records (owner,
2026-11-28). The package's `VERSION` names the package and its archive only and reaches no plugin's bytes.

**Where it is declared.** In the plugin's own contract, the word omx-contract's descriptor has for it: `plugin.version`
of `plugins/<stem>/<stem>.descriptor.json`. A plugin whose descriptor is rendered from a whole declaration states it
in that declaration: `version` of `plugins/<stem>/<stem>.decl.json` for a chain (omx-strip) and a test instrument, and
the variant's own entry of the base's `variants.of[]` (`{ "stem": "omx-eq8", "count": "eq8", "version": ... }`) for a
variant. `tools/gen.mjs` reads it there and writes it into both faces: the generated header's `<NAME>_VERSION` (the
CLAP descriptor's `version`) and the LV2 plugin file's `lv2:minorVersion` and `lv2:microVersion`; every generated file
that states a version states the plugin's (`make release-version`). The first version of every plugin is 0.22.4, the
release they all shipped in when each got its own; a new plugin starts at 0.1.0 (the wizard drafts it).

**When it rises.** When the plugin's CONTENT changes, and only then. The content is the SHA-256 of what the plugin's
shipped files are made from:

- every file its faces compile: each face's source and every header the compiler reads for it (each face's compile
  line as `make -n -C plugins/<stem>` prints it, run again with `-M`: the compiler's own dependency list), the tree's
  files (its own and the shared `lib/` and `include/`) and the installed headers of omx-dsp, omx-contract and omx-clap
  (those under `omx-dsp/`, `omx-contract/` and `omx-clap-host/` of the include directory); these carry its sources,
  its contract (the generated header, from the descriptor and the kernel's linked values) and its DSP inputs;
- every file of its LV2 bundle's text (`generated/<stem>.lv2/`);

each file as one line `<name> <sha256 of its bytes>`, sorted by name (bytewise), the name of a tree file its path from
the tree's root and of an installed header its path under the package's include directory (`omx-dsp/fx/...`), so the
same headers installed anywhere give the same content; and in each file the plugin's own version masked (the
`<NAME>_VERSION` define, the two LV2 version lines), so the version is not its own content; omx-dsp's version numbers in
its `all.h` are masked too, so a new release of the library alone changes no plugin. A system header (libc, CLAP's,
LV2's) is no content. Its tests, its declaration's prose that reaches no generated file, and the Makefile are
not content either. What this content does not see is named: a compiler flag (the Makefile, `CFLAGS`), the compiler,
and the code omx-dsp's static archive links in behind an unchanged header; `make reproducible` holds the first two to
one tree and one toolchain, and the pin of the release's built plugins (plugin-hostd's, over the loaded segments) is
where the third shows.

**The record and the check.** `tools/plugin-versions.json` holds, for every plugin, the version and the content it had
at the last release (`release`: the package version it was recorded at). `make plugin-versions`, one of `make test`'s
checks, reads each plugin's declared version and its content now and is red, naming the plugin, for:

- `content-without-version`: the content differs from the record and the version is the recorded one;
- `version-without-content`: the version is above the record and the content is the recorded one;
- `version-went-down`: the version is below the record;

a plugin not in the record (a new one) has no rule until it is recorded. Its `--self-test` sabotages a copy of the tree
(one plugin's source changed, its version raised alone, lowered) and expects each red. It cannot measure without the
compiler and the three packages installed, and then exits 2, which is never a pass. A release writes the record at
the release's own commit (`make plugin-versions-record`, which refuses a tree `make plugin-versions` is red on), so
the next development compares with what that release shipped. Several commits may change a plugin between two
releases under one raised version: the record is the release's, not the commit's.

## Changing a plugin

Edit the declaration, run `make -C plugins/<name> gen`, commit the declaration and `generated/`
together. A change that moves the plugin's content raises its own version, once per release (`make plugin-versions`
says so). Parameter order is append-only: hosts save sessions by parameter id. DSP changes go to
omx-dsp, never here.

## Adding a plugin

A plugin over an omx-dsp effect kernel starts with the wizard, never by hand
([docs/new-plugin-from-contract.md](docs/new-plugin-from-contract.md)):

```sh
node tools/omx-new-plugin.mjs --from-contract <kernel>   # drafts plugins/omx-<kernel>/omx-<kernel>.decl.json
$EDITOR plugins/omx-<kernel>/omx-<kernel>.decl.json      # settle every REVIEW mark
node tools/omx-new-plugin.mjs --from-contract <kernel>   # validates, generates everything, runs make test
```

The declaration is the folder's one hand-written file. Every parameter names its travel BY
REFERENCE into the kernel's file in omx-contract (`"ref"`, `"field"`); no number is typed in a
declaration. The release read is the installed one, through its JSON render (`omx-contract.json` in
`pkg-config --variable=datadir omx-contract`), and its version must lie in the spec's range;
`$OMX_CONTRACT_DIR`, a directory holding an `omx-contract.json`, stands in for it (the perturbation
proofs point it at a moved copy); `$OMX_CONTRACT_KIND_VECTORS` names a checkout's `clap-kind-vectors.json` (the rule a
describing host reads a CLAP parameter's kind by, shipped from omx-contract 3.19.0) for `tools/clap-params-check.mjs`
when the installed one lacks it. The kernel must
have its instance face in omx-dsp (`<omx-dsp/fx/<kernel>_instance.h>`): each parameter binds to
the `resolve()` argument named after its contract control, and `"binding": "instance"` makes
`tools/gen.mjs` write the binding, the kernel-identity test, both faces and the Makefile. A kernel
missing from omx-contract, or without a face of that shape, is refused with the work named.

`node tools/gen.mjs` also refills the shared files' generated regions from every plugin folder: the
README's catalogue and sections (a declaration's `summary` and `manual`, else its description and
parameters), the RPM `%files` lists, CI's installed-file lists and libomxplugins' table of CLAP
entries; and the labels domain, `contract.d/omx-plugin-labels/omx-plugin-labels.json`
(`tools/plugin-labels.mjs`): every shipped plugin's section titles, choice labels and preset names,
each a key `<ITEM>.<word>` with its English source sentence, which the catalogs,
`catalogs/<lang>.json`, translate (installed with the domain, as its `catalogs/`, and to
`/usr/share/omx-plugins/catalogs/`, one language pack each). CI's `fill` job (Open-Mixer/.github's
langpacks-fill.yml) makes their missing entries when ci.yml is dispatched on a branch that heads an open pull request. A parameter's name stays English and
has no key. `make plugin-labels` holds the domain to the declarations; `make catalogs-gate` is
omx-contract's release gate over the catalogs (`omx-contract translate --check`), and
`tools/catalogs-gate.sh --lang <xx> --model <alias>` makes a language's missing entries; `make catalogs-draft` makes
every language's at once, as machine drafts (`by: machine`), through the operator's endpoint (`OMX_TRANSLATE_URL`,
`OMX_TRANSLATE_MODEL`), so a new plugin's keys need no hand edit of the six catalogs; a person's entry is never
touched, and a person reviews the drafts. The package descriptions' list of effects is generated
(`tools/gen.mjs`, from the declarations' nouns); the completeness test checks it names every shipped plugin. The older plugins (delay,
drive, the EQs, strip, keyed gate) keep their hand-written faces and bindings.

`make completeness` holds every plugin to the same recipe and names the wizard step for each gap;
`node tools/commit-plan-check.mjs <base>..<head>` holds a plugin's commits to the plan's order.

A directory with a declaration and no Makefile is not built or packaged. `plugins/omx-eq` is one by design: it is the
one declaration of `omx-eq8`, `omx-eq16` and `omx-eq32`, whose directories hold what `tools/gen.mjs` writes from it.

## Packages

`packaging/omx-plugins.spec` builds `omx-plugins-clap`, `omx-plugins-lv2`, the `omx-plugins`
metapackage that requires both, `omx-plugins-devel` (the headers, `libomxplugins.a` and
`omx-plugins.pc`), `omx-plugins-contract` (noarch; each plugin's descriptor, the param-contract units
and the manifest in omx-contract's contract directory, which a host and the console read at run time; `omx-plugins` and
`omx-plugins-devel` require it at their own version) and `omx-plugins-test` (the test instruments, in `/usr/libexec/omx-plugins/test`,
outside every CLAP search path, for host tests and for measuring them on a console), and runs `make test` in `%check`; `debian/` builds the same packages for Debian
trixie (`omx-plugins-dev`, with the archive in the multiarch directory, and `omx-plugins-contract`,
`Architecture: all`) and runs `make test`
unless `nocheck` is set. The version is declared once, the spec's `Version:` (the top-level `Makefile` reads it,
`make version`); the top of `debian/changelog` is the one other site, listed in `version-sites.txt` and kept equal by CI.

A `v<version>` tag runs `.github/workflows/release.yml`: RPMs for Fedora 45 (x86_64, aarch64)
and DEBs for Debian trixie (amd64, arm64), signed and published into the OpenMixer package
channel and attached to the GitHub release. Beside them goes
`omx-plugins-zynthian-<version>-arm64.tar.gz`: the files of the trixie arm64 `omx-plugins-lv2` and
`omx-plugins-clap` packages, repacked by `tools/zynthian-bundle.sh` as `lv2/` and `clap/` directories for
a Zynthian's plugin directories, after checking every ELF (architecture, glibc no newer than trixie's
2.41, no library a bare trixie lacks, `clap_entry` in every CLAP) and running every LV2 plugin
through `lv2bench` on arm64. Publishing is by tagging only: pull requests and a `workflow_dispatch` run the same
workflow as a dry run that signs and publishes nothing, the Zynthian artifact included; there the
tarball is packed and checked from the amd64 build.

`make install-contract` stamps each descriptor it installs with `integrity { version, commit }`: the plugin's own
version (its `plugin.version`, never the package's) and the source commit of the build (`SOURCE_COMMIT`, the commit the RPM's tarball or the deb's checkout was made from,
else the tree's HEAD; none refuses the install, `tools/stamp-integrity.mjs`). `tools/integrity-check.sh` reads the
installed `<contractdir>/omx-plugins/plugins/` and refuses a descriptor that is unstamped, whose version is not its
plugin's, or that carries another commit; the package build runs it on every shipped descriptor.
