<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# The order of a chain: one position per element

Status: draft. Design spec, not built (owner, 2026-11-29: *"we need a way to reorder not depending on tables"*; the
owner chose per-element positions and asked for the spec first). It replaces `"order": "permutable"` for every
`binding: chain` plugin; its ruling point is RULED (section 10, owner 2026-11-29: B). Issue: omx-plugins#262.
Cross-reference: omx-panel `docs/panel-layout.md` "Order displays" (omx-panel#317).

## 1. What is wrong with `order` today

A chain that says `"order": "permutable"` gets one integer parameter `order`, `0 .. n!-1`, indexing a table
`tools/gen.mjs` writes into the core header: `OMX_STRIP_CHAIN_ORDER[120][5]` for omx-strip's five elements,
lexicographic, row 0 the declared order (`recipes/templates/plugin/chain-core.h.tmpl`, `permutations()` in
`tools/gen.mjs`). It works for five elements and does not scale:

- **The range is factorial.** 5 elements: 120 rows. 8: 40 320. 10: 3 628 800 rows of 10 bytes, 36 MB in a
  header. Computing the row instead of storing it (unranking) removes the table but none of the points below.
- **The value is unreadable.** `order = 73` says nothing to a person, a generic host slider or a log line.
  Neighbouring values are not neighbouring orders, so an automation ramp or a MIDI knob sweep scrambles the
  chain through unrelated orders on the way.
- **It does not fit the carriers.** A MIDI CC has 128 steps: 5! = 120 fits, 6! = 720 does not. A float is exact on
  integers up to 2^24, so a single index stops being exact past 10 elements (11! = 39 916 800).

## 2. The rule

Each reorderable element `e` of a chain has its own parameter, its **position**: an integer `0 .. m-1`, where `m` is
the number of reorderable elements, its default the element's rank among them in declared order.

**The run order is the reorderable elements sorted by (position, declared index).** Ties are broken by the
declared index, so every combination of values is a valid order: no host, automation lane, MIDI mapping, preset or
plain slider can write an order the plugin cannot run. All positions 0 is the declared order; so are the defaults.

| Declared | A | B | C | D | Run order |
|---|---|---|---|---|---|
| defaults | 0 | 1 | 2 | 3 | A B C D |
| D first | 1 | 2 | 3 | 0 | D A B C |
| a tie | 2 | 0 | 0 | 3 | B C A D |
| all equal | 1 | 1 | 1 | 1 | A B C D |
| out of range / NaN | 9 | NaN | 0 | -4 | C D B A (9 reads 3, NaN reads its declared index 1, -4 reads 0) |

A value is read as `lrintf` of the value clamped to `0 .. m-1`; a NaN or infinity reads as the element's declared
rank (the face clamps on the way in already; the rule says what the core does if it ever sees one).

**Elements that do not move.** An element may be declared not reorderable (section 5). It keeps its declared slot;
the reorderable elements, sorted, fill the remaining slots in slot order. omx-strip declares all five reorderable,
which is what `order` gives it today.

**Recomputed only when a position changes.** The core keeps the last positions it resolved and the run order they
gave (`uint8_t run[n]`). `resolve` compares the incoming positions with the kept ones and sorts only when one
differs: an insertion sort over `m` keys, no allocation, no lock, bounded by `m^2` comparisons, on a parameter
change and never per block. The size grows with `n`, not `n!`: `n` bytes of order and `m` kept values, no table at
any `n`.

## 3. What the order does not change

- **Latency.** The chain's latency is the sum of its elements' (`omx_<kernel>_core_latency`), and a sum does not
  depend on the order: a reorder never changes the reported latency and never asks the host for a latency
  restart.
- **Bypass.** An element's switch `<id>On` and its position are independent: a bypassed element keeps its place,
  and switching it back on puts it where it was. The host's bypass bypasses every element, as today.
- **Each element's own state.** A reorder moves no state: each face keeps its envelopes, delay lines and filter
  memories, and the next block runs them in the new order. The switch is at a block boundary, abrupt, as `order`
  switches today; a crossfade between the two orders is out of this spec (it would double the chain's cost for
  the fade) and is named as later work.

## 4. Hosts: gestures, undo, presets, automation

**What a move writes.** A move takes one element from run place `a` to run place `b`. The writer (the panel, a
console, Zynthian) computes the new run order and writes the **canonical** positions: each reorderable element's
position becomes its run place, `0 .. m-1`. Only the positions that changed are written. Moving C to the front of
A B C D writes C=0, A=1, B=2 and leaves D=3.

**One move is one gesture and one undo step.** The writes of one move go out together:

- CLAP: a `CLAP_EVENT_PARAM_GESTURE_BEGIN` for every changed position, then every value, then every
  `CLAP_EVENT_PARAM_GESTURE_END`, in one `flush` or one process call, so the values land in the same block and a
  host that groups overlapping gestures records one undo step.
- LV2: the UI writes the changed ports one after another inside `ui:touch` grabs that overlap, begun for all before
  the first write and ended after the last, for the same reason.
- The console: one PATCH carrying every changed position (one request, one undo entry).
- Zynthian: every changed controller set in one call before one graph or snapshot update.

Should a host split the writes across blocks anyway, every intermediate set is still a valid order (section 2),
so the worst case is one block in an order between the old and the new one; nothing can be invalid.

**Canonical form: the plugin tolerates any values, hosts should write canonical.** The plugin must accept every
vector, canonical or not, because automation, MIDI and old presets can write anything. A writer of a move should
write the canonical vector so that saved values read as the run places a person sees. A reader must never require
canonical values and must compare two orders by the run order they give, not by the raw positions (`1 1 1 1` and
`0 1 2 3` are the same order).

**Presets and snapshots.** A preset or snapshot stores every position, as it stores every parameter; the generator
writes factory presets in canonical form. A preset written before the positions existed restores without them, and
each element falls back to its default: the declared order.

**Automation and MIDI.** Each position is a stepped, automatable integer. A lane on one element's position moves
that element relative to the rest, ties going by declared index: sweeping C from 0 to 3 in A B C D walks it from
first to last one place at a time, which is readable. A MIDI CC learned on a position spans `0 .. m-1` in steps,
which a 128-step CC carries for any `m <= 128`.

## 5. The declaration and the generator

**The declaration.** A chain declares `"order": "positions"` in place of `"order": "permutable"`. Left out, the chain
runs in declared order and gets no position parameter, as today. An element that must not move says
`"reorderable": false` (default true when the chain says `positions`).

```json
"chain": [ { "id": "trim", "kernel": "trim", "reorderable": false }, { "id": "gate", "kernel": "gate" }, ... ],
"order": "positions"
```

`schema/plugin.decl.schema.json` gains the enum value and the element field; `tools/gen.mjs` refuses `positions` on
a chain with fewer than two reorderable elements and refuses `reorderable` on a chain that does not say `positions`.

**The generated parameters.** One per reorderable element, in declared order, each:

| Field | Value |
|---|---|
| symbol | `<id>Position` (`gatePosition`) |
| name | `<element name> Position` (`Gate Position`) |
| unit | `none` |
| kind, range | integer, `0 .. m-1`, stepped |
| default | the element's rank among the reorderable elements |
| flags | automatable |
| own | `stage-position` (beside `switch`, `stage-order`, `band-count` in `OWN_MEANINGS`) |
| meaning | `position`, a new word of omx-contract's `PARAM_MEANINGS` (section 9, step 1) |
| page | `Order`, the page `order` has today |

They are **appended**: they take the ids after every parameter the plugin has shipped, by the append-only rule (the
CLAP id is the parameter index, and the LV2 port index follows it), and `shippedDiff` names them.

**A parameter declared but unused is hidden everywhere and drawn nowhere.** A parameter a plugin no longer reads
keeps its id and its LV2 port (the append-only rule), and nothing may offer it to a person or an automation lane:
its descriptor entry says `hidden: true` and `automatable: false` (omx-contract's control words, `docs/descriptors.md`),
the CLAP face flags it `CLAP_PARAM_IS_HIDDEN` without `CLAP_PARAM_IS_AUTOMATABLE`, the LV2 port carries
`lv2:portProperty pprops:notOnGUI , pprops:notAutomatic`, and no panel section, page, display, bar, MOD GUI or doc
control table names it (omx-panel's readers already skip a `hidden` control). The parameters table of
`docs/plugins/<stem>.md` lists it once, by id, as unused. omx-strip's `order` (id 50) is the first such parameter.

The declaration names such a parameter in `unused`, a list of symbols at its top level. For a chain the one the
generator can keep is `order`: a chain that says `"order": "positions"` and lists `"unused": ["order"]` keeps the
packed parameter's slot where it was (after every element's parameters, before the band counts and the appended
parameters), its shape as shipped (`0 .. n!-1`, default 0, integer), read by nothing. `permutable` itself is gone from
the vocabulary: no table is generated at any `n`. The faces read the flag from the parameter table
(`OMX_PLUGIN_PARAM_UNUSED` in `include/omx-plugins/param.h`); the oracle holds an unused parameter to the opposite of
every other's sabotage arm: a reference with it one step off is the same, sample for sample.

**Where the positions are drawn.** The positions are the controls of the `Order` section, and a panel draws that
section as the `order` display (section 6), the blocks in place of the old `Order` control; they are not drawn again
as separate knobs. A surface that draws no display (a host's generic controls, Zynthian's controller pages of four)
shows them as stepped controls, every value a valid order.

**The generator's job.** `tools/gen.mjs` (a) flattens the position parameters as above; (b) drops `permutations()`,
`orderRows` and `OMX_<K>_CHAIN_ORDER` from the core template and writes in their place the kept positions, the run
array and the sort in `resolve`; (c) writes the oracle's reference order by its own computation of the same rule in
the test, never by reading the core's run array, and adds the vector table of section 2 to the oracle; (d) writes the
panel description's `order` display over the position parameters (section 6); (e) writes the parameters table and the
Order page in `docs/plugins/<stem>.md` and the descriptor's entries; (f) writes factory presets with the canonical
defaults.

## 6. The panel: an `order` display

omx-panel owns the display vocabulary (`PANEL_DISPLAY_KINDS` in its `contract.d/panel/panel.json`, today
`gain_reduction_bar` 0 .. `time_response` 4). The display this spec needs is a new word there, `order`, appended
(code 5); omx-panel `docs/panel-layout.md` "Order displays" carries the cross-reference.

- **What it binds.** The position parameters of one chain, found by meaning `position` (never by symbol), each
  with its element's section label as the block's name and, when the element has one, its switch `<id>On`, to draw
  a bypassed element's block dimmed.
- **What it draws.** One block per element in run order, left to right (top to bottom where the panel is narrow),
  the non-reorderable elements drawn in their slots and not draggable.
- **What it writes.** Dragging a block and dropping it in a new place is a move (section 4): the canonical positions
  that changed, one gesture. A tap selects the element (opens its section); it writes nothing.
- **Touch.** A press on a block that moves past the gesture vocabulary's drag threshold lifts it; release drops it;
  a press that does not move is a tap. omx-panel's `gestures` domain gains the reorder word beside the ones it has,
  held by the same parity fixtures.
- **Encoders.** With a block selected, each detent moves it one place, one move each, so a Zynthian or a control
  surface reorders without a touch screen.
- **Every renderer.** The console draws it with omx-panel's renderer (its WebAssembly build in the browser), and
  Zynthian draws it with Tk and PIL from the same panel description, as it draws the other displays.
- **Its axis. RULED 2026-11-29 (owner, omx-panel#319):** every display carries a `PANEL_DISPLAY_AXES` word, one rule
  with no exception, and the order display's is a new word, `slots`: the elements' places, first to last. Future chain
  views (section 7) reuse it.
- **A host without the display** shows the positions as plain stepped sliders, and every value it can set is still
  a valid order: the display is a convenience, never the only way in.

## 7. Chains of plugins: the same rule

The rule is not specific to a plugin's inside. A host chain of processors is a list of slots, and it can be ordered
the same way: one position per slot, the run order the slots sorted by (position, slot index), a drag writing the
canonical positions as one gesture. What differs is where the re-linking lives and what it costs:

| Chain | Where the order is kept | Where it is re-linked | Scope |
|---|---|---|---|
| A plugin's own elements (`binding: chain`) | the plugin's position parameters | the generated core's `resolve`, in-process, at a block boundary | **now**: this spec |
| The console's processing chain | the strip's stage order (openmixer `/channel/{kind}/{index}/order`, moved by the processing view's CHAIN block) | openmixer's server and engine, where the stage order becomes the lane's processing order | **later**: openmixer's own spec, amending its processing-view spec |
| Zynthian chains | the chain's slots (`zyngine/zynthian_chain.py`, today moved one place at a time by `nudge_processor`) | `zynthian_chain.rebuild_audio_graph`, re-linking the audio graph | **later**: prepared as an upstream proposal, not posted |

In a host chain a re-link costs a graph change (links torn down and made, a latency recompute, a possible dropout),
so a host chain applies a new order at the end of a gesture, never at automation rate; a plugin's own elements
reorder in-process and can follow automation.

## 8. Ruled out

- **A single packed permutation index** (today's `order`, with or without a table: a Lehmer code, or any other
  numbering of permutations). Its range is `n!`; its value is unreadable; adjacent values are unrelated orders, so
  ramps and sweeps scramble the chain; a 128-step MIDI CC reaches only 5 elements; a float holds it exactly only to
  about 10 elements. Positions grow linearly and each value says where one element goes.
- **Order kept only in the plugin's state** (a state chunk, not a parameter). Not automatable, not MIDI-learnable,
  invisible to a host's generic controls and to its parameter snapshots, and not seen by a host's undo. Positions are
  parameters, so every host carrier works on them unchanged.

## 9. Order of work

Each step is one PR in its owner repository, red first.

1. omx-contract: the meaning word `position` in `PARAM_MEANINGS` ("An element's place in its chain's run order,
   sorted with its siblings'"), appended.
2. omx-panel: the display kind `order` in `PANEL_DISPLAY_KINDS` and the reorder gesture word, appended; the
   renderer's display; the parity fixtures.
3. omx-plugins: the schema, the generator (section 5), the oracle's vector table, omx-strip's declaration, the
   presets and the docs, in the way the ruling of section 10 says.
4. Later: openmixer's processing chain and Zynthian chains (section 7), each its own spec.

## 10. RULED 2026-11-29: `order` is replaced in the same coordinated change

The question put to the owner: does omx-strip's existing `order` parameter (id 50, `0 .. 119`) stay alongside the
positions for one release (A), or is it replaced in the same coordinated change (B)?

**Ruling (owner, 2026-11-29): B, with no automatic conversion.**

- `order` is replaced in one coordinated devel wave. By the append-only rule id 50 stays declared but unused (no id
  moves), and the position parameters are appended after every shipped parameter.
- Nothing converts a saved `order`: no CLAP state-load translation, no migration in a console, LV2 or Zynthian
  store; the owner migrates their own shows by hand should any need it. An automation lane on `order` is lost.
- No conversion is needed: the owner's shows leave omx-strip at the standard order (`order = 0`), and the positions
  default to the declared order, which is `order = 0`. A show that set another value would come back in the declared
  order; there is none to convert.
- The factory presets all hold `order = 0`, the declared order, so they are unaffected.
- `order` is hidden everywhere and drawn nowhere (section 5, "A parameter declared but unused").

Option A (both parameters for one release, with a combining rule and a second list change later) is not taken.
