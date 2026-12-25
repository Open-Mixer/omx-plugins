# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
# The round trip of the PUBLISHED omx-plugins through host-neutral readers: for every descriptor omx-plugins-contract
# installs (<contractdir>/omx-plugins/plugins/<stem>.json), the installed CLAP face read by omx-clap-scan's field dump
# (omx-clap-scan --fields clap:<clapdir>/<stem>.clap#<plugin.id>) and the installed LV2 face read by lilv (python3-lilv,
# the LV2 reference reader), each compared word by word with the published descriptor:
#   equal     the face states the word as published
#   lost      the face does not state it (a format cannot carry every word; counted, never a failure)
#   differs   the face states it otherwise: a FAILURE, named <stem> <format> <word>: published -> scanned
# It checks the plugins' binaries against their descriptors, so it is omx-plugins' test and reads no host of ours
# (owner ruling 2026-12-17: a test lives in the repo of what it CHECKS; Open-Mixer/omx-plugins#13). It read the faces
# through plugin-hostd-probe describe until then, which made omx-plugins' CI install plugin-hostd.
# The words compared are the ones every face carries: plugin id, uri and name, and per control (keyed by symbol) its
# kind, default and travel min, max and default. A descriptor whose face cannot be read fails; no descriptor at all
# fails (omx-plugins is not installed: the round trip never ran, which is no pass). How a face states each word:
#   - CLAP states no kind: a parameter's kind and a toggle's default are read by omx-contract's one rule
#     (docs/descriptors.md, "A scanned CLAP parameter's kind"), held here to every vector of its
#     share/omx-contract/clap-kind-vectors.json by the self-test, as plugin-hostd's describe and the console's reader
#     are held to it; a control's symbol is its org.openmixer.param-contract/1 entry's, a choice's points its value texts;
#   - an LV2 control's kind is its port's own: lv2:toggled a toggle, lv2:enumeration or scale points a choice,
#     pprops:trigger a trigger, else a travel; a toggle's default is true from 0.5 up, as on CLAP;
#   - a face names a choice's points by their labels, so our point ids are no word a face carries: a choice's default
#     is the point it designates, compared by its value (the point's position where a descriptor gives no values);
#   - a choice whose points are not every whole step (the 12 and 24 dB/oct slopes) is a stepped travel on CLAP,
#     which has no enumeration with gaps: its kind and default are lost there, never a difference.
#   round_trip.py               OMX_CLAP_SCAN (default omx-clap-scan), OMX_PLUGINS_CONTRACT_DIR (default
#                               /usr/share/omx-contract/contract.d), OMX_PLUGINS_CLAP_DIR (/usr/lib/clap), LV2_PATH (lilv's)
#   round_trip.py --self-test   the kind rule over every vector of OMX_CONTRACT_KIND_VECTORS (default
#                               /usr/share/omx-contract/clap-kind-vectors.json), then over a stand-in scanner, a stand-in
#                               LV2 reader and one fixture descriptor: equal passes, and eight arms go red (a moved CLAP range,
#                               a CLAP or an LV2 face that cannot be read, nothing installed, a choice's other point, an
#                               LV2 port with a moved range, a CLAP toggle read as a travel, a kind rule that moved its
#                               half-way default)
import json, math, os, subprocess, sys, tempfile

SCAN = os.environ.get("OMX_CLAP_SCAN", "omx-clap-scan")
KIND_VECTORS = os.environ.get("OMX_CONTRACT_KIND_VECTORS", "/usr/share/omx-contract/clap-kind-vectors.json")
CONTRACT = os.environ.get("OMX_PLUGINS_CONTRACT_DIR", "/usr/share/omx-contract/contract.d")
CLAPDIR = os.environ.get("OMX_PLUGINS_CLAP_DIR", "/usr/lib/clap")
PLUGIN_WORDS = ("id", "uri", "name")
CONTROL_WORDS = (("kind",), ("default",), ("travel", "min"), ("travel", "max"), ("travel", "default"))


def word(d, path):
    for k in path:
        if not isinstance(d, dict) or k not in d:
            return None
        d = d[k]
    return d


def same(a, b):
    if isinstance(a, (int, float)) and isinstance(b, (int, float)) and not isinstance(a, bool) and not isinstance(b, bool):
        return math.isclose(a, b, rel_tol=1e-6, abs_tol=1e-9)
    return a == b


def compare(stem, fmt, pub, scan, out):
    """appends (verdict, line) for every compared word; returns the count of differs"""
    bad = 0
    for w in PLUGIN_WORDS:
        if fmt == "lv2" and w == "id" or fmt == "clap" and w == "uri":
            continue  # each format names the plugin by its own key
        p, s = word(pub, ("plugin", w)), word(scan, ("plugin", w))
        bad += note(stem, fmt, f"plugin.{w}", p, s, out)
    scanned = {c.get("symbol", c.get("id")): c for c in scan.get("controls", []) if isinstance(c, dict)}
    for c in pub.get("controls", []):
        sym = c.get("symbol")
        sc = scanned.get(sym)
        for path in CONTROL_WORDS:
            p = word(c, path)
            if p is None:
                continue
            s = None if sc is None else word(sc, path)
            if sc is not None and c.get("kind") == "choice":
                gaps = fmt == "clap" and sc.get("kind") == "travel" and not whole_steps(c)
                if gaps and path in (("kind",), ("default",)):
                    s = None  # an enumeration with gaps is a stepped travel on CLAP: lost, never a difference
                elif sc.get("kind") == "choice" and path == ("default",):
                    p, s = designated(c), designated(sc)
            bad += note(stem, fmt, f"controls[{sym}].{'.'.join(path)}", p, s, out)
    return bad


def designated(c):
    """the value of the point a choice's default names: its values entry, or its position where it gives none"""
    ids, values = c.get("ids") or [], c.get("values")
    if c.get("default") not in ids:
        return c.get("default")
    i = ids.index(c["default"])
    return values[i] if isinstance(values, list) and i < len(values) else i


def whole_steps(c):
    """a choice whose points are every whole step from the first (or that gives no values: its positions are)"""
    v = c.get("values")
    return not isinstance(v, list) or all(isinstance(x, (int, float)) and x == v[0] + i for i, x in enumerate(v))


def note(stem, fmt, name, p, s, out):
    if p is None:
        return 0
    if s is None:
        out.append(("lost", f"lost {stem} {fmt} {name}"))
        return 0
    if same(p, s):
        out.append(("equal", f"equal {stem} {fmt} {name}"))
        return 0
    out.append(("differs", f"differs {stem} {fmt} {name}: published {json.dumps(p)} -> scanned {json.dumps(s)}"))
    return 1


def toggle_default(v):
    """a toggle's default, the nearer of its two positions: on from 0.5 up (omx-contract docs/descriptors.md)"""
    return v >= 0.5


def clap_kind(flags, lo, hi, default, contract, points, half=0.5):
    """omx-contract's one rule for a scanned CLAP parameter's kind (docs/descriptors.md, "A scanned CLAP parameter's
    kind"): {kind, default} for a toggle, {kind} for a choice, {kind, scale} for a travel. Held to every vector of
    clap-kind-vectors.json by the self-test; half is the toggle's half-way point, moved only by the self-test's arm."""
    contract = contract or {}
    scale = contract.get("scale") or ("stepped" if "CLAP_PARAM_IS_STEPPED" in flags else "unknown")
    if "CLAP_PARAM_IS_ENUM" in flags or points:
        return {"kind": "choice"}
    step = contract.get("step") or 1  # stepped means whole positions; a contract step of 0 states none
    if scale == "stepped" and lo == 0 and hi == 1 and step == 1:
        return {"kind": "toggle", "default": default >= half}
    return {"kind": "travel", "scale": scale}


def fields(target):
    """omx-clap-scan --fields <target>: ({scope: {field: [values]}} in the dump's order, None) or (None, why)"""
    p = subprocess.run([SCAN, "--fields", target], capture_output=True, text=True, timeout=60)
    if p.returncode:
        return None, (p.stderr or p.stdout).strip().splitlines()[-1:] or ["exit %d" % p.returncode]
    scopes = {}
    for line in p.stdout.splitlines():
        if line.startswith("#") or not line.strip():
            continue
        parts = line.split("\t", 2)
        if len(parts) != 3:
            return None, [f"not a field record: {line!r}"]
        scopes.setdefault(parts[0], {}).setdefault(parts[1], []).append(parts[2])
    return (scopes, None) if scopes else (None, ["an empty field dump"])


def clap_face(path, pid, half=0.5):
    """the CLAP face, as the words compare() reads, from omx-clap-scan's field dump of <path>#<pid>"""
    scopes, why = fields(f"clap:{path}#{pid}")
    if scopes is None:
        return None, why
    one = lambda rec, f: (rec.get(f) or [None])[0]
    plugin = scopes.get("plugin", {})
    controls = []
    for scope, rec in scopes.items():
        if not scope.startswith("param:"):
            continue
        num = lambda f: float(one(rec, f)) if one(rec, f) is not None else None
        lo, hi, dflt = num("clap_param_info.min_value"), num("clap_param_info.max_value"), num("clap_param_info.default_value")
        entry = {}
        if one(rec, "omx_clap_param_contract_entry.scale") is not None:
            entry["scale"] = one(rec, "omx_clap_param_contract_entry.scale")
        if one(rec, "omx_clap_param_contract_entry.step") is not None:
            entry["step"] = float(one(rec, "omx_clap_param_contract_entry.step"))
        texts = [t.split(" ", 1) for t in rec.get("clap_plugin_params.value_to_text", [])]
        rule = clap_kind(rec.get("clap_param_info.flags", []), lo, hi, dflt, entry or None, bool(texts), half)
        c = {"id": one(rec, "clap_param_info.id"), "name": one(rec, "clap_param_info.name"),
             "symbol": one(rec, "omx_clap_param_contract_entry.symbol") or one(rec, "clap_param_info.id"),
             "kind": rule["kind"]}
        if rule["kind"] == "toggle":
            c["default"] = rule["default"]
        elif rule["kind"] == "choice":
            pts = sorted((float(x[0]), x[-1]) for x in texts)  # "<value> <text>", the text its label
            c["ids"] = [label for _, label in pts]
            c["values"] = [v for v, _ in pts]
            c["default"] = next((label for v, label in pts if same(v, dflt)), dflt)
        else:
            c["travel"] = {"min": lo, "max": hi, "default": dflt}
        controls.append(c)
    return {"plugin": {"id": one(plugin, "clap_plugin_descriptor.id"), "name": one(plugin, "clap_plugin_descriptor.name")},
            "controls": controls}, None


LV2 = "http://lv2plug.in/ns/lv2core#"
TRIGGER = "http://lv2plug.in/ns/ext/port-props#trigger"


def lv2_face(uri):
    """the LV2 face, as the words compare() reads, from lilv (the LV2 reference reader) over LV2_PATH"""
    try:
        import lilv
    except (ImportError, OSError) as e:  # python3-lilv loads liblilv-0.so by its unversioned name (lilv-devel)
        return None, [f"lilv cannot be loaded: {e}"]
    world = lilv_world(lilv)
    plugin = world.get_all_plugins().get_by_uri(world.new_uri(uri))
    if plugin is None:
        return None, [f"lilv finds no plugin {uri}"]
    controls = []
    for i in range(plugin.get_num_ports()):
        port = plugin.get_port_by_index(i)
        classes = {str(c) for c in port.get_classes()}
        if LV2 + "ControlPort" not in classes:
            continue  # an output control is a read-only control, read the same way
        props = {str(x) for x in port.get_properties()}
        dflt, lo, hi = (None if n is None else float(str(n)) for n in port.get_range())  # an xsd:integer node is no float to lilv
        pts = sorted((float(str(sp.get_value())), str(sp.get_label())) for sp in (port.get_scale_points() or []))
        c = {"symbol": str(port.get_symbol()), "name": str(port.get_name())}
        if LV2 + "toggled" in props:
            c.update(kind="toggle", default=None if dflt is None else toggle_default(dflt))
        elif TRIGGER in props:
            c.update(kind="trigger")
        elif LV2 + "enumeration" in props or pts:
            c.update(kind="choice", ids=[label for _, label in pts], values=[v for v, _ in pts],
                     default=next((label for v, label in pts if dflt is not None and same(v, dflt)), dflt))
        else:
            c.update(kind="travel", travel={"min": lo, "max": hi, "default": dflt})
        controls.append(c)
    return {"plugin": {"uri": str(plugin.get_uri()), "name": str(plugin.get_name())}, "controls": controls}, None


_WORLD = []


def lilv_world(lilv):
    if not _WORLD:
        w = lilv.World()
        w.load_all()
        _WORLD.append(w)
    return _WORLD[0]


def run(contract=None, clapdir=None, read_lv2=None, half=0.5):
    contract, clapdir, read_lv2 = contract or CONTRACT, clapdir or CLAPDIR, read_lv2 or lv2_face
    d = os.path.join(contract, "omx-plugins", "plugins")
    stems = sorted(f[:-5] for f in os.listdir(d) if f.endswith(".json")) if os.path.isdir(d) else []
    if not stems:
        print(f"FAIL omx-plugins round trip: no published descriptor under {d} (omx-plugins-contract not installed): it never ran")
        return 1
    fails, out = 0, []
    for stem in stems:
        pub = json.load(open(os.path.join(d, stem + ".json")))
        clap, uri = os.path.join(clapdir, stem + ".clap"), word(pub, ("plugin", "uri"))
        for fmt, target, read in (("clap", f"clap:{clap}#{word(pub, ('plugin', 'id'))}",
                                   lambda: clap_face(clap, word(pub, ("plugin", "id")), half)),
                                  ("lv2", f"lv2:{uri}", lambda: read_lv2(uri))):
            scan, why = read()
            if scan is None:
                print(f"FAIL omx-plugins round trip {stem} {fmt}: read {target}: {why[0] if why else '?'}")
                fails += 1
                continue
            fails += compare(stem, fmt, pub, scan, out)
    for v, line in out:
        if v == "differs" or os.environ.get("OMX_ROUND_TRIP_ALL"):
            print(line)
    counts = {v: sum(1 for x, _ in out if x == v) for v in ("equal", "lost", "differs")}
    print(f"{'FAIL' if fails else 'PASS'} omx-plugins round trip: {len(stems)} plugin(s), both faces: "
          f"{counts['equal']} equal, {counts['lost']} lost, {counts['differs']} differs")
    return 1 if fails else 0


def kind_vectors(half=0.5):
    """every vector of omx-contract's clap-kind-vectors.json through clap_kind: the count of vectors read otherwise"""
    try:
        vectors = json.load(open(KIND_VECTORS))["vectors"]
    except (OSError, ValueError, KeyError) as e:
        print(f"FAIL self-test: the kind vectors {KIND_VECTORS} cannot be read ({e}): omx-contract-data is not installed")
        return 1
    bad = 0
    for v in vectors:
        i = v["input"]
        got = clap_kind(i["flags"], i["min"], i["max"], i["default"], i["contract"], i["points"], half)
        if any(got.get(k) != want for k, want in v["expect"].items()):
            bad += 1
            if half == 0.5:
                print(f"FAIL kind vector {v['name']}: {json.dumps(got)}, the vector says {json.dumps(v['expect'])}")
    if not vectors:
        print(f"FAIL self-test: {KIND_VECTORS} holds no vector")
        return 1
    if half == 0.5:
        print(f"{'FAIL' if bad else 'ok  '} the CLAP kind rule over {len(vectors)} vectors of {KIND_VECTORS}: {bad} read otherwise")
    return bad


def self_test():
    global SCAN
    fails = 1 if kind_vectors() else 0
    if kind_vectors(half=0.6) == 0:
        print("FAIL self-test: a kind rule whose toggle is on from 0.6 up passes every vector")
        fails += 1
    else:
        print("SABOTAGE a kind rule whose toggle is on from 0.6 up: red")
    with tempfile.TemporaryDirectory() as t:
        d = os.path.join(t, "contract", "omx-plugins", "plugins")
        os.makedirs(d)
        pub = {"plugin": {"id": "org.openmixer.fixture", "uri": "urn:openmixer:fixture", "name": "omx fixture"},
               "controls": [{"symbol": "gain", "kind": "travel", "default": 0.0, "travel": {"min": -24.0, "max": 24.0}},
                            {"symbol": "on", "kind": "toggle", "default": False},
                            {"symbol": "shape", "kind": "choice", "ids": ["0", "1"], "labels": ["Soft", "Hard"],
                             "values": [0, 1], "default": "1"}]}
        json.dump(pub, open(os.path.join(d, "omx-fixture.json"), "w"))
        # the stand-in scanner prints a CLAP field dump; the stand-in LV2 reader answers a face as lv2_face does
        stub, dump = os.path.join(t, "omx-clap-scan"), os.path.join(t, "fields.txt")
        open(stub, "w").write('#!/bin/sh\n[ -e "%s.fail" ] && { echo "omx-clap-scan: no such plugin" >&2; exit 2; }\n'
                              'cat "%s"\n' % (dump, dump))
        os.chmod(stub, 0o755)
        SCAN = stub

        def clap_dump(gain_max=24, on=("CLAP_PARAM_IS_STEPPED",), shape_default=1):
            rec = [("plugin", "clap_plugin_descriptor.id", "org.openmixer.fixture"),
                   ("plugin", "clap_plugin_descriptor.name", "omx fixture")]
            for n, (sym, lo, hi, dflt, flags, texts) in enumerate((
                    ("gain", -24, gain_max, 0, (), ()), ("on", 0, 1, 0, on, ()),
                    ("shape", 0, 1, shape_default, ("CLAP_PARAM_IS_STEPPED", "CLAP_PARAM_IS_ENUM"), ("0 Soft", "1 Hard")))):
                rec += [(f"param:{n}", "clap_param_info.id", str(n)), (f"param:{n}", "clap_param_info.min_value", str(lo)),
                        (f"param:{n}", "clap_param_info.max_value", str(hi)),
                        (f"param:{n}", "clap_param_info.default_value", str(dflt)),
                        (f"param:{n}", "omx_clap_param_contract_entry.symbol", sym)]
                rec += [(f"param:{n}", "clap_param_info.flags", f) for f in flags]
                rec += [(f"param:{n}", "clap_plugin_params.value_to_text", x) for x in texts]
            open(dump, "w").write("# omx-clap-scan --fields 1\n" + "".join("\t".join(r) + "\n" for r in rec))

        lv2 = {"plugin": {"uri": "urn:openmixer:fixture", "name": "omx fixture"},
               "controls": [{"symbol": "gain", "kind": "travel", "travel": {"min": -24.0, "max": 24.0, "default": 0.0}},
                            {"symbol": "on", "kind": "toggle", "default": False},
                            {"symbol": "shape", "kind": "choice", "ids": ["Soft", "Hard"], "values": [0.0, 1.0],
                             "default": "Hard"}]}

        def arm(name, want_red, lv2_scan=lv2, contract=os.path.join(t, "contract"), **clap):
            nonlocal fails
            clap_dump(**clap)
            rc = run(contract, t, read_lv2=lambda uri: (json.loads(json.dumps(lv2_scan)), None) if lv2_scan
                     else (None, ["stand-in: lilv finds no plugin %s" % uri]))
            ok = (rc != 0) == want_red
            print(("SABOTAGE %s: %s" if want_red else "%s: %s") % (name, "red" if rc else "green") if ok else
                  f"FAIL self-test: {name} {'stays green' if want_red else 'is red'}")
            fails += 0 if ok else 1

        arm("the published descriptor read back from both faces as published", False)
        arm("a CLAP range the scanner reads otherwise", True, gain_max=25)
        open(dump + ".fail", "w").close()
        arm("a CLAP face the scanner cannot read", True)
        os.remove(dump + ".fail")
        arm("omx-plugins not installed", True, contract=os.path.join(t, "none"))
        arm("a choice whose CLAP default is another point", True, shape_default=0)
        arm("a CLAP toggle that is not stepped (a travel by the kind rule)", True, on=())
        moved = json.loads(json.dumps(lv2))
        moved["controls"][0]["travel"]["max"] = 25.0
        arm("an LV2 port with a moved range", True, lv2_scan=moved)
        arm("an LV2 face that cannot be read", True, lv2_scan=None)
    print("omx-plugins round trip self-test: " + ("ok" if not fails else f"{fails} arm(s) wrong"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(self_test() if sys.argv[1:] == ["--self-test"] else run())
