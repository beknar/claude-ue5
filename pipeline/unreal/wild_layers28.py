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
apply() resets every entry's rule first, so running it twice gives the same table; it writes the whole array back and reads it
from the generator again (890's wind wrote copies and nothing swayed for nine days: wilderness.md).
The list of 2026-12-14's PR 13: load() with no path merges SourceArt/wilderness/jungle28.json's "rules" (the jungle's dressing's,
keyed by its own meshes' paths) after layers28.json's, so every apply keeps them; their keys are listed in "_optional": they name
entries only once 977 jungle has appended the dressing, so a strict apply (977 layers) passes over them while none is there."""
import json, os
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
    "curve": ("use_curve", {"radius_m": "curve_radius_m", "depth_m": "curve_depth_m", "amount": "curve_amount", "sign": "curve_sign", "rise_scale": "curve_rise_scale"}),
    "water": ("use_water", {"dist_m": "water_dist_m", "soft_m": "water_soft_m", "near": "water_near", "far": "water_far"}),
    "trees": ("use_trees", {"dist_m": "tree_dist_m", "soft_m": "tree_soft_m", "near": "tree_near", "far": "tree_far"}),
    "paths": ("use_paths", {"dist_m": "path_dist_m", "soft_m": "path_soft_m"}),
    "edge": ("use_edge", {"biome": "edge_biome", "lo": "edge_lo", "hi": "edge_hi", "soft": "edge_soft", "near": "edge_near", "far": "edge_far"}),
}
SCALARS = {"cull_m": "cull_m", "least_m": "least_m"}          # plain numbers (no group)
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
            or (L.get_editor_property("far_cull_m") > 0 and L.get_editor_property("far_share") > 0) or layer_neigh(L))


def layer_neigh(L):
    """PR 3's: a rule that looks round the plant (RDList28a.cpp's RDL28Neigh)"""
    return (L.get_editor_property("use_curve") or L.get_editor_property("use_water") or L.get_editor_property("use_trees")
            or L.get_editor_property("use_paths") or L.get_editor_property("least_m") > 0 or L.get_editor_property("use_edge"))


def apply(g, rules, report=None, strict=True, optional=()):
    """every entry's rule reset, then each key's rule on the entries it names; the array written back whole and read again.
    Returns the number of entries with a rule. strict: a key that names no entry is an error, unless it is one of optional (PR 13:
    load()'s "_optional", the jungle's dressing's keys before 977 jungle appends it)"""
    biomes = list(g.get_editor_property("wild_biomes"))
    keys = [(k, split_key(k), r) for k, r in rules.items() if not k.startswith("_")]
    hits = {k: 0 for k, _, _ in keys}
    want = 0
    for bi, B in enumerate(biomes):
        bn = B.get_editor_property("name").lower()
        fol = list(B.get_editor_property("foliage"))
        for fi, F in enumerate(fol):
            L = unreal.RDWildLayer28()
            for k, (bs, mesh), r in keys:
                if bn in bs and _mesh_is(F.get_editor_property("mesh"), mesh):
                    make_layer(r, L); hits[k] += 1
            if layer_any(L): want += 1
            F.set_editor_property("layer28", L)
            fol[fi] = F
        B.set_editor_property("foliage", fol)
        biomes[bi] = B
    g.set_editor_property("wild_biomes", biomes)
    # (read back from the generator: copies written nowhere would read 0 here)
    got = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if layer_any(F.get_editor_property("layer28")))
    unmatched = [k for k, n in hits.items() if n == 0]
    msg = f"layers28: {got} entries with a rule ({want} set), {len(keys)} keys" + (f"; keys naming no entry: {unmatched}" if unmatched else "")
    if report is not None: report.append(msg)
    unreal.log(msg)
    if got != want: raise RuntimeError(f"layers28: {want} rules set, {got} read back from the generator")
    must = [k for k in unmatched if k not in set(optional)]
    if strict and must: raise RuntimeError(f"layers28: keys naming no entry: {must}")
    return got
