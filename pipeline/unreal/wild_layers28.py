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
out of "gated28" leaves its entries as they were. gated None (888's tests of PRs 2 and 3): no gated rule anywhere."""
import json, os
import unreal

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "layers28.json")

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
    "landmark": ("use_landmark", {"dist_m": "landmark_dist_m", "soft_m": "landmark_soft_m", "near": "landmark_near", "far": "landmark_far"}),          # (PR 10)
}
GATES = ("Grass28", "Meadows28")          # (PR 10: the switches a gated rule answers to)
SCALARS = {"cull_m": "cull_m", "least_m": "least_m"}          # plain numbers (no group)
BOOLS = {"edge_biome"}


def load(path=None):
    with open(path or JSON, encoding="utf-8") as f:
        return json.load(f)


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
            or L.get_editor_property("use_paths") or L.get_editor_property("least_m") > 0 or L.get_editor_property("use_edge"))


def apply(g, rules, report=None, strict=True, gated=None):
    """every entry's rule reset, then each key's rule on the entries it names; the array written back whole and read again.
    Returns the number of entries with a rule. strict: a key that names no entry is an error. gated (PR 10): {switch: {key: rule}}"""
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
    if strict and [k for k in unmatched if ":" not in k.split("|")[0]]: raise RuntimeError(f"layers28: keys naming no entry: {unmatched}")
    return got
