"""The list of 2026-12-14's PRs 2 and 3 (docs/improvements28_plan.md; C++ RD/RDList28a.cpp): the scatter's rules of
SourceArt/wilderness/layers28.json put on the generator's WildBiomes, each biome's own copy of a foliage entry
(FRDWildFoliage.Layer28, Python `layer28`). Shared by 887 data (at its end), 977 layers (after 920 meadows and 926 scenery,
which add entries) and 888 layers28 (its test rules, on the play world's generator). Not a stage: imported.

The json: {"rules": {key: rule}, "tests": {name: {key: rule}}}; keys starting with "_" are notes.
  key   "<biome>[,<biome>...]|<mesh>": the biomes by name (as biomes.json), the mesh by its name ("SM_Grass_2") or its package
        path ("/Game/Hive_Sherwood/Meshes/SM_Grass_2"). A key takes every entry of those biomes with that mesh (a mesh twice in a
        biome: both). Keys are applied in the file's order, a later key's fields over an earlier one's.
  rule  any of (each optional):
          "noise":  {"scale_m", "contrast", "threshold", "octave2"}   density by noise: kept by 0.5 + (n - threshold) * contrast
          "height": {"min_m", "max_m", "soft_m", "prefer"}            metres above the sea; prefer 1 only inside, 0 no effect
          "slope":  {"min_deg", "max_deg", "soft_deg", "prefer"}      the ground's slope, as SlopeMax reads it
          "scale":  {"scale_m", "min", "max"}                         its scale times min..max by a noise
          "color":  {"scale_m", "amount"}                             a shift -amount..amount in custom data 0 (PR 14 reads it)
          "cull_m": m                                                 its own cull distance
          "far":    {"cull_m" (40 at most), "share"}                  a far form: share of it culled at cull_m
        PR 3's, which look round the plant (decided with a margin round the chunk, the same in any order the chunks are made):
          "curve":  {"radius_m", "depth_m", "amount", "sign", "rise_scale"}  hollows (sign 1) or rises (-1) favoured by the curvature of
                                                                      the bare ground (BareHeight radius_m each way less its own,
                                                                      full at depth_m); the scale times rise_scale on a full rise
          "water":  {"dist_m", "soft_m", "near", "far"}              kept `near` within dist_m of water, `far` past dist_m + soft_m
          "trees":  {"dist_m", "soft_m", "near", "far"}              the same by the trees round it (every biome's, as laid)
          "paths":  {"dist_m", "soft_m"}                             none within dist_m of a road's or track's bed, all past + soft_m
          "least_m": m (16 at most)                                  none of the entry's plants nearer each other
          "edge":   {"biome", "lo", "hi", "soft", "near", "far"}     kept `near` in the band lo..hi of the field's weight (or the
                                                                      biome's own blend weight with "biome": true), `far` outside
        PR 12's (RDList28j.cpp; savannah28.json's rules use them, on the entries' savannah_layer28):
          "near_trails": {"dist_m", "soft_m", "near", "far"}          the same by PR 5's trails alone (with "trees" too: the nearer
                                                                      of a tree and a trail, the trees' near and far)
          "least_group": name                                        the least distance taken across every entry of that group
        PR 10's (RDList28h.cpp):
          "landmark": {"dist_m", "soft_m", "near", "far"}           kept `near` within dist_m of a landmark's site (the open lands'
                                                                      broken towers, the regions' landmarks), `far` past + soft_m
          "curve": {..., "lean_deg"}                                 on a full rise, leaning down the world's prevailing wind
apply() resets every entry's rule first, so running it twice gives the same table; it writes the whole array back and reads it
from the generator again (890's wind wrote copies and nothing swayed for nine days: wilderness.md).

PR 10 (rd.Grass28, rd.Meadows28): the json's "gated28": {"<switch>": {key: rule}} (switch "Grass28" or "Meadows28"). apply(...,
gated=...) gives each entry a key of a switch names its gated rule (FRDWildFoliage.Layer28Gated, Python `layer28_gated`: the entry's
own rule with the switch's keys over it) and the switch (`gate28`); the jobs take the gated rule while the switch is on. An entry 977
meadows appended for a switch (`gate_only28`) keeps its switch whatever; every other entry's switch is cleared first, so a key taken
out of "gated28" leaves its entries as they were. gated None (888's tests of PRs 2 and 3): no gated rule anywhere.

PR 11: apply_forests() puts SourceArt/wilderness/forests28.json on each entry's Forest28 (`forest28`, read by the game only with
rd.Forests28 on) and appends the forests' debris and clearings' grass (977 forests; 888 forest28 reads it); apply() leaves Forest28 alone.

The list of 2026-12-14's PR 13: load() with no path merges SourceArt/wilderness/jungle28.json's "rules" (the jungle's dressing's,
keyed by its own meshes' paths) after layers28.json's, so every apply keeps them; their keys are listed in "_optional": they name
entries only once 977 jungle has appended the dressing, so a strict apply (977 layers) passes over them while none is there.

The list of 2026-12-28's PR 15: the entries 987 steppes appended to the dinosaur steppes (FRDWildFoliage.Steppes34 1) have rules of their own in
SourceArt/list34/steppes34.json; some are a second entry of a mesh the biome had. apply() passes them over (a key names the biome's own entry of
that mesh) and apply_steppes34() puts theirs."""
import json, os, math
import unreal

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "layers28.json")
JUNGLE_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "jungle28.json")          # (PR 13)

GROUPS = {          # json group -> {json field: (struct property, type)}; "use" the group's switch
    "noise": ("use_noise", {"scale_m": "noise_scale_m", "contrast": "noise_contrast", "threshold": "noise_threshold", "octave2": "noise_octave2"}),
    "height": ("use_height", {"min_m": "height_min_m", "max_m": "height_max_m", "soft_m": "height_soft_m", "prefer": "height_prefer"}),
    "slope": ("use_slope", {"min_deg": "slope_min_deg", "max_deg": "slope_max_deg", "soft_deg": "slope_soft_deg", "prefer": "slope_prefer"}),
    "scale": ("use_scale", {"scale_m": "scale_noise_m", "min": "scale_mul_min", "max": "scale_mul_max"}),
    "color": ("use_color", {"scale_m": "color_noise_m", "amount": "color_amount"}),
    "far": (None, {"cull_m": "far_cull_m", "share": "far_share"}),
    "curve": ("use_curve", {"radius_m": "curve_radius_m", "depth_m": "curve_depth_m", "amount": "curve_amount", "sign": "curve_sign", "rise_scale": "curve_rise_scale",
                            "lean_deg": "curve_lean_deg"}),          # (lean_deg: PR 10)
    "water": ("use_water", {"dist_m": "water_dist_m", "soft_m": "water_soft_m", "near": "water_near", "far": "water_far"}),
    "trees": ("use_trees", {"dist_m": "tree_dist_m", "soft_m": "tree_soft_m", "near": "tree_near", "far": "tree_far"}),
    "paths": ("use_paths", {"dist_m": "path_dist_m", "soft_m": "path_soft_m"}),
    "edge": ("use_edge", {"biome": "edge_biome", "lo": "edge_lo", "hi": "edge_hi", "soft": "edge_soft", "near": "edge_near", "far": "edge_far"}),
    "near_trails": ("use_near_trails", {"dist_m": "near_trail_dist_m", "soft_m": "near_trail_soft_m", "near": "near_trail_near", "far": "near_trail_far"}),
    "landmark": ("use_landmark", {"dist_m": "landmark_dist_m", "soft_m": "landmark_soft_m", "near": "landmark_near", "far": "landmark_far"}),          # (PR 10)
}
GATES = ("Grass28", "Meadows28")          # (PR 10: the switches a gated rule answers to)
SCALARS = {"cull_m": "cull_m", "least_m": "least_m"}          # plain numbers (no group)
STRINGS = {"least_group": "least_group"}          # (PR 12) plain strings
BOOLS = {"edge_biome"}


def load(path=None):
    with open(path or JSON, encoding="utf-8") as f:
        d = json.load(f)
    # (PR 13: the jungle's dressing's rules after the table's own; optional to a strict apply)
    if path is None and os.path.exists(JUNGLE_JSON):
        with open(JUNGLE_JSON, encoding="utf-8") as f:
            jr = {k: v for k, v in json.load(f).get("rules", {}).items() if not k.startswith("_")}
        for k in jr:
            if k in d.get("rules", {}): raise ValueError(f"layers28: {k!r} is in both layers28.json and jungle28.json")
        d.setdefault("rules", {}).update(jr)
        d["_optional"] = sorted(jr)
    return d


def _mesh_is(mesh, want):
    if not mesh: return False
    if "/" in want:
        return mesh.get_path_name().split(".")[0].lower() == want.split(".")[0].lower()
    return mesh.get_name().lower() == want.lower()


def split_key(key):
    if "|" not in key: raise ValueError(f"layers28: key {key!r} is not '<biome>|<mesh>'")
    bs, mesh = key.split("|", 1)
    return [b.strip().lower() for b in bs.split(",") if b.strip()], mesh.strip()


def make_layer(rule, L=None):
    """a rule's dict onto an RDWildLayer28 (a fresh one, or L: a later key over an earlier one)"""
    L = L if L is not None else unreal.RDWildLayer28()
    for k, v in rule.items():
        if k.startswith("_"): continue
        if k in SCALARS:
            if k == "least_m" and float(v) > 16.0: raise ValueError("layers28: a least distance is 16 m at most")
            L.set_editor_property(SCALARS[k], float(v)); continue
        if k in STRINGS:
            L.set_editor_property(STRINGS[k], str(v)); continue
        if k not in GROUPS: raise ValueError(f"layers28: unknown rule {k!r}")
        use, fields = GROUPS[k]
        for fk, fv in v.items():
            if fk.startswith("_"): continue
            if fk not in fields: raise ValueError(f"layers28: unknown field {k}.{fk}")
            if k == "far" and fk == "cull_m" and float(fv) > 40.0: raise ValueError("layers28: a far form's cull is 40 m at most")
            L.set_editor_property(fields[fk], bool(fv) if fields[fk] in BOOLS else float(fv))
        if use: L.set_editor_property(use, True)
    return L


def layer_any(L):
    return (L.get_editor_property("use_noise") or L.get_editor_property("use_height") or L.get_editor_property("use_slope")
            or L.get_editor_property("use_scale") or L.get_editor_property("use_color") or L.get_editor_property("cull_m") > 0
            or (L.get_editor_property("far_cull_m") > 0 and L.get_editor_property("far_share") > 0) or layer_neigh(L)
            or L.get_editor_property("use_landmark"))


def layer_neigh(L):
    """PR 3's: a rule that looks round the plant (RDList28a.cpp's RDL28Neigh)"""
    return (L.get_editor_property("use_curve") or L.get_editor_property("use_water") or L.get_editor_property("use_trees")
            or L.get_editor_property("use_paths") or L.get_editor_property("least_m") > 0 or L.get_editor_property("use_edge")
            or L.get_editor_property("use_near_trails"))


def apply(g, rules, report=None, strict=True, gated=None, optional=()):
    """every entry's rule reset, then each key's rule on the entries it names; the array written back whole and read again.
    Returns the number of entries with a rule. strict: a key that names no entry is an error, unless it is one of optional (PR 13:
    load()'s "_optional", the jungle's dressing's keys before 977 jungle appends it). gated (PR 10): {switch: {key: rule}}"""
    biomes = list(g.get_editor_property("wild_biomes"))
    keys = [(k, split_key(k), r) for k, r in rules.items() if not k.startswith("_")]
    gkeys = []
    for gate, gr in (gated or {}).items():
        if gate.startswith("_"): continue
        if gate not in GATES: raise ValueError(f"layers28: unknown switch {gate!r} in gated28 (one of {GATES})")
        gkeys += [(f"{gate}:{k}", gate, split_key(k), r) for k, r in gr.items() if not k.startswith("_")]
    hits = {k: 0 for k, _, _ in keys}
    hits.update({k: 0 for k, _, _, _ in gkeys})
    want = 0; n_gated = 0
    for bi, B in enumerate(biomes):
        bn = B.get_editor_property("name").lower()
        fol = list(B.get_editor_property("foliage"))
        for fi, F in enumerate(fol):
            if steppes34(F): continue          # (the list of 2026-12-28, PR 15: its own rule, below)
            L = unreal.RDWildLayer28(); Lg = unreal.RDWildLayer28()
            for k, (bs, mesh), r in keys:
                if bn in bs and _mesh_is(F.get_editor_property("mesh"), mesh):
                    make_layer(r, L); make_layer(r, Lg); hits[k] += 1
            if layer_any(L): want += 1
            F.set_editor_property("layer28", L)
            # (PR 10: the switch's keys over the entry's own rule; an appended entry keeps its switch, every other entry's is cleared first)
            gate = str(F.get_editor_property("gate28")) if F.get_editor_property("gate_only28") else ""
            for k, gt, (bs, mesh), r in gkeys:
                if bn in bs and _mesh_is(F.get_editor_property("mesh"), mesh):
                    if gate and gate != gt: raise RuntimeError(f"layers28: {bn}|{mesh} answers to {gate}, and {k} names it for {gt}")
                    gate = gt; make_layer(r, Lg); hits[k] += 1
            F.set_editor_property("gate28", gate)
            F.set_editor_property("layer28_gated", Lg if gate else unreal.RDWildLayer28())
            if gate: n_gated += 1
            fol[fi] = F
        B.set_editor_property("foliage", fol)
        want += apply_steppes34(B)
        biomes[bi] = B
    g.set_editor_property("wild_biomes", biomes)
    # (read back from the generator: copies written nowhere would read 0 here)
    got = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if layer_any(F.get_editor_property("layer28")))
    unmatched = [k for k, n in hits.items() if n == 0]
    got_g = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if str(F.get_editor_property("gate28")))
    msg = (f"layers28: {got} entries with a rule ({want} set), {len(keys)} keys; {got_g} entries answering to a switch ({n_gated} set), {len(gkeys)} gated keys"
           + (f"; keys naming no entry: {unmatched}" if unmatched else ""))
    if report is not None: report.append(msg)
    unreal.log(msg)
    if got != want: raise RuntimeError(f"layers28: {want} rules set, {got} read back from the generator")
    if got_g != n_gated: raise RuntimeError(f"layers28: {n_gated} switches set, {got_g} read back from the generator")
    # (a gated key naming no entry is said, not refused: its entries are 977 meadows' own, appended after 887 data)
    must = [k for k in unmatched if ":" not in k.split("|")[0] and k not in set(optional)]
    if strict and must: raise RuntimeError(f"layers28: keys naming no entry: {must}")
    return got


# ================================================================================================ PR 11: the forests
STEPPES_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "list34", "steppes34.json")          # (the list of 2026-12-28, PR 15)


def steppes34(F):
    return int(F.get_editor_property("steppes34")) == 1


def apply_steppes34(biome, cfg=None):
    """987 steppes' entries of the biome (their order the json's) given their own rules; how many have one"""
    if cfg is None:
        if not os.path.exists(STEPPES_JSON): return 0
        with open(STEPPES_JSON, encoding="utf-8") as f: cfg = json.load(f)
    fol = list(biome.get_editor_property("foliage")); at = [i for i, F in enumerate(fol) if steppes34(F)]
    if not at: return 0
    if len(at) != len(cfg["entries"]): raise RuntimeError(f"steppes34: {len(at)} entries on the generator, {len(cfg['entries'])} in the json: run 987 steppes")
    n = 0
    for i, e in zip(at, cfg["entries"]):
        F = fol[i]
        if not _mesh_is(F.get_editor_property("mesh"), e["path"]): raise RuntimeError(f"steppes34: entry {i} is {F.get_editor_property('mesh').get_name()}, the json has {e['path']}: run 987 steppes")
        F.set_editor_property("layer28", make_layer(e.get("rule", {}))); n += 1 if e.get("rule") else 0; fol[i] = F
    biome.set_editor_property("foliage", fol)
    return n


FOREST_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "forests28.json")


def load_forests(path=None):
    with open(path or FOREST_JSON, encoding="utf-8") as f:
        return json.load(f)


def forest_on(F):
    Fo = F.get_editor_property("forest28")
    return bool(Fo.get_editor_property("on"))


def forest_added(F):
    return bool(F.get_editor_property("forest28").get_editor_property("added"))


def _extent(mesh):
    bb = mesh.get_bounding_box()
    return bb.min, (bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z)


def _forest_of(rec, mesh, own_density):
    """a forest rule (an RDWildForest28, on) from a record: its density, its clearings' shares, its rule's groups, its debris (the sink
    and the long axis measured on the mesh: its box's lowest z plus embed_cm (or embed_frac of its height), +X along the contour when
    the box is longer in X)"""
    Fo = unreal.RDWildForest28()
    Fo.set_editor_property("on", True)
    if "density" in rec: Fo.set_editor_property("density", float(rec["density"]))
    elif "density_mul" in rec: Fo.set_editor_property("density", float(own_density) * float(rec["density_mul"]))
    Fo.set_editor_property("open_in", float(rec.get("open_in", 1.0)))
    Fo.set_editor_property("open_out", float(rec.get("open_out", 1.0)))
    if rec.get("rule"): Fo.set_editor_property("layer", make_layer(rec["rule"]))
    if rec.get("debris"):
        mn, (ex, ey, ez) = _extent(mesh)
        embed = float(rec["embed_cm"]) if "embed_cm" in rec else float(rec.get("embed_frac", 0.0)) * ez
        Fo.set_editor_property("debris", True)
        Fo.set_editor_property("debris_sink", round(float(mn.z) + embed, 2))
        Fo.set_editor_property("debris_yaw_deg", float(rec["debris_yaw_deg"]) if "debris_yaw_deg" in rec else (0.0 if ex >= ey else 90.0))
        Fo.set_editor_property("debris_jitter_deg", float(rec.get("debris_jitter_deg", 25.0)))
        bb = mesh.get_bounding_box()
        Fo.set_editor_property("debris_reach", round(max(math.hypot(x, y) for x in (bb.min.x, bb.max.x) for y in (bb.min.y, bb.max.y)), 1))
    return Fo


def _forest_key(key):
    bs, mesh = split_key(key)
    return bs, (mesh[1:].lower() if mesh.startswith("*") else None), (None if mesh.startswith("*") else mesh)


def apply_forests(g, cfg, report=None, strict=True):
    """PR 11 (forests28.json): every entry's Forest28 reset and the entries a run before appended (Forest28.added) taken away; then
    the rules on the biomes' own entries (keys in the file's order, a later key's fields over an earlier one's, its 'rule' merged group
    by group) and the entries appended to the biomes they name, their own density 0 and their forest rule on, each mesh by its path:
    a mesh that is missing is an error (strict), one too small or standing when it should lie is refused and said so. The whole array
    written back and read again. Returns (entries with a forest rule, appended)"""
    checks = cfg.get("checks", {})
    min_cm = float(checks.get("min_extent_cm", 15.0)); lie_k = float(checks.get("lying_max_h_ratio", 0.6))
    keys = [(k, _forest_key(k), r) for k, r in cfg.get("rules", {}).items() if not k.startswith("_")]
    hits = {k: 0 for k, _, _ in keys}
    # (the appended entries' meshes, each loaded and measured once)
    meshes, missing, refused, sizes = {}, [], [], {}
    for rec in cfg.get("entries", []):
        p = rec["mesh"]
        if p in meshes or p in missing: continue
        m = unreal.load_asset(p)
        if not m or not isinstance(m, unreal.StaticMesh): missing.append(p); continue
        _, (ex, ey, ez) = _extent(m)
        sizes[m.get_name()] = f"{round(ex)}x{round(ey)}x{round(ez)} cm"
        if max(ex, ey, ez) < min_cm: refused.append(f"{m.get_name()} {sizes[m.get_name()]}: under {min_cm} cm"); continue
        if rec.get("lying") and ez > lie_k * max(ex, ey): refused.append(f"{m.get_name()} {sizes[m.get_name()]}: stands (lying asked)"); continue
        meshes[p] = m
    biomes = list(g.get_editor_property("wild_biomes"))
    want_on, want_added, removed = 0, 0, 0
    for bi, B in enumerate(biomes):
        bn = str(B.get_editor_property("name")).lower()
        old = list(B.get_editor_property("foliage"))
        fol = [F for F in old if not forest_added(F)]
        removed += len(old) - len(fol)
        for fi, F in enumerate(fol):
            m = F.get_editor_property("mesh"); kind = str(F.get_editor_property("kind")).lower()
            rec = {}
            for k, (bs, want_kind, want_mesh), r in keys:
                if bn not in bs: continue
                if want_kind is not None and kind != want_kind: continue
                if want_mesh is not None and not _mesh_is(m, want_mesh): continue
                hits[k] += 1
                rule = dict(rec.get("rule", {})); rule.update(r.get("rule", {}))
                rec.update(r)
                if rule: rec["rule"] = rule
            if rec and m:
                F.set_editor_property("forest28", _forest_of(rec, m, F.get_editor_property("density"))); want_on += 1
            else:
                F.set_editor_property("forest28", unreal.RDWildForest28())
            fol[fi] = F
        for rec in cfg.get("entries", []):
            m = meshes.get(rec["mesh"])
            if m is None or bn not in [b.lower() for b in rec["biomes"]]: continue
            F = unreal.RDWildFoliage()
            F.set_editor_property("mesh", m); F.set_editor_property("kind", rec["kind"]); F.set_editor_property("density", 0.0)
            lo, hi = rec.get("scale", [0.8, 1.2])
            F.set_editor_property("scale_min", float(lo)); F.set_editor_property("scale_max", float(hi))
            F.set_editor_property("slope_max", float(rec.get("slope_max", 30.0)))
            F.set_editor_property("sink", float(rec.get("sink_cm", 2.0)))
            F.set_editor_property("cull_distance", float(rec.get("cull_m", 60.0)) * 100.0)
            F.set_editor_property("collision", bool(rec.get("collision", False)))
            F.set_editor_property("align", bool(rec.get("align", False)))
            F.set_editor_property("near_only", bool(rec.get("near_only", False)))
            Fo = _forest_of(rec, m, 0.0); Fo.set_editor_property("added", True)
            F.set_editor_property("forest28", Fo)
            fol.append(F); want_on += 1; want_added += 1
        B.set_editor_property("foliage", fol)
        biomes[bi] = B
    g.set_editor_property("wild_biomes", biomes)
    # (read back from the generator)
    got_on = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if forest_on(F))
    got_added = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if forest_added(F))
    unmatched = [k for k, n in hits.items() if n == 0]
    msg = (f"forests28: {got_on} entries with a forest rule ({want_on} set), {got_added} appended ({want_added}), {removed} earlier ones taken away; "
           f"sizes {sizes}" + (f"; REFUSED {refused}" if refused else "") + (f"; MISSING {missing}" if missing else "")
           + (f"; keys naming no entry: {unmatched}" if unmatched else ""))
    if report is not None: report.append(msg)
    unreal.log(msg)
    if got_on != want_on or got_added != want_added: raise RuntimeError(f"forests28: {want_on} / {want_added} set, {got_on} / {got_added} read back from the generator")
    if strict and (missing or unmatched): raise RuntimeError(f"forests28: missing meshes {missing}, keys naming no entry {unmatched}")
    return got_on, got_added
