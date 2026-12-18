"""The list of 2026-12-14's PR 7 (docs/improvements28_plan.md; C++ RD/RDList28e.cpp): the wilds' decals of
SourceArt/wilderness/layers28.json ("decal_looks" and "decals") put on the generator's WildDecals28 (FRDWildDecal28, Python
`wild_decals28`). Used by 977 decals and read by 888 decals28. Not a stage: imported.

A look's material is, in order:
  pack   the first of its "pack" paths that exists, whose base material's domain is the deferred decal and that compiles: its pixel
         instructions above 0 and no "Failed to compile" naming it or its base in the log after its compile (this project has
         Substrate on: a pack material written for the old shading models may draw the default material, pale squares: dungeon.md);
  own    else M_W28_<look> under /Game/RandomDungeon/Wild28/Decals, made from its "own" textures as 975 makes list 26's (the mask's
         channel times a soft disc times "opacity" the opacity, the colour times "tint" the base colour, the normal, "rough" the
         roughness; Substrate's translucent decal blend, BLEND_TRANSLUCENT_GREY_TRANSMITTANCE, which 5.9's Python names only
         BLEND_TRANSLUCENT), made again only with rebuild (never deleted: the level's table points at it);
  d26    else list 26's own decal material.
The log's "RDDECALS28 final compile of <name>" line is written before each compile: a "Failed to compile" after it is real.
write() puts the kinds as one array and reads it back from the generator (wilderness.md: copies written to nothing)."""
import json, os
import unreal

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "layers28.json")
DIR = "/Game/RandomDungeon/Wild28/Decals"
eal = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
FIELDS = {          # json field -> (struct property, kind)
    "at": ("at", str), "per_ha": ("per_ha", float), "per_line": ("per_line", float), "aspect": ("aspect", float),
    "depth": ("depth_m", float), "slope_max": ("slope_max_deg", float), "offset": ("offset_m", float), "yaw_jitter": ("yaw_jitter_deg", float),
    "param": ("param", float), "param2": ("param2", float), "noise_m": ("noise_scale_m", float),
}
PLACES = {"road", "road_edge", "gate", "trees", "water", "hollow", "field_edge", "trail", "marsh", "any"}          # ("marsh": the list of 2026-12-17's PR 11, RDList29j.cpp)


def load():
    with open(JSON, encoding="utf-8") as f: return json.load(f)


def log_path():
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_log_dir()), "claude_ue5.log")


def log_size():
    try: return os.path.getsize(log_path())
    except OSError: return 0


def log_failures(since, names):
    """the log's lines after byte `since` that say a material failed to compile and name one of `names`"""
    try:
        with open(log_path(), "rb") as f:
            f.seek(since); txt = f.read().decode("utf-8", "replace")
    except OSError: return []
    # (the marker line names the material and says "Failed to compile" itself: every look was refused by it (r7a), the pack's and
    # list 26's that compile in the towns among them)
    return [ln.strip()[:240] for ln in txt.splitlines()
            if "Failed to compile" in ln and "RDDECALS28" not in ln and any(n and n in ln for n in names)]


def folder(p):
    if not eal.does_directory_exist(p): eal.make_directory(p)


def mnode(m, cls, x, y, **props):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in props.items(): e.set_editor_property(k, v)
    return e


def link(a, out, b, inp):
    assert MEL.connect_material_expressions(a, out, b, inp), ("connect", a.get_name(), out, b.get_name(), inp)


def sampler_type(t):
    """780's: the sampler a texture needs"""
    comp = t.get_editor_property("compression_settings"); srgb = t.get_editor_property("srgb")
    if t.get_editor_property("virtual_texture_streaming"):
        if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_NORMAL
        return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if comp in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE if not srgb else unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE
    if comp == unreal.TextureCompressionSettings.TC_MASKS: return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR


def tex(path):
    return unreal.load_asset(path) if path and eal.does_asset_exist(path) else None


def base_of(m):
    try: return m.get_base_material() if isinstance(m, unreal.MaterialInstance) else m
    except Exception: return None


def is_decal(m):
    b = base_of(m)
    return bool(b) and b.get_editor_property("material_domain") == unreal.MaterialDomain.MD_DEFERRED_DECAL


def checked(m, why):
    """(ok, note): a deferred decal that compiled (pixel instructions, the log after its compile)"""
    if not is_decal(m): return False, f"{why}: not a deferred decal"
    names = {m.get_name()}; b = base_of(m)
    if b: names.add(b.get_name())
    at = log_size()
    unreal.log(f"RDDECALS28 final compile of {m.get_name()} (a 'Failed to compile' after this line is real)")
    # (an instance compiles nothing of its own: its base is compiled again after the marker, so a base that fails is read in the log
    # (PR #268's review: a pack's broken base, failed when it loaded before the marker, passed))
    if isinstance(m, unreal.Material): MEL.recompile_material(m)
    elif isinstance(b, unreal.Material): MEL.recompile_material(b)
    n = MEL.get_statistics(m).num_pixel_shader_instructions
    fails = log_failures(at, names)
    if n <= 0 or fails: return False, f"{why}: did not compile ({n} pixel instructions, {len(fails)} failures in the log)"
    return True, f"{why} ({n} pixel instructions)"


def own_material(look, spec, rebuild):
    """M_W28_<look>: 975's decal material made from the look's own textures; (material, note)"""
    name = f"M_W28_{look}"; path = f"{DIR}/{name}"
    folder(DIR)
    mask = tex(spec.get("mask"))
    if not mask: return None, f"own: no mask texture {spec.get('mask')}"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        if not rebuild: return m, "own (kept)"
        MEL.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
    # (the blend mode first: set after the domain, the material compiled once as an opaque decal and logged a failure (r7a), though its
    # final compile passed)
    m.set_editor_property("blend_mode", getattr(unreal.BlendMode, "BLEND_TRANSLUCENT_GREY_TRANSMITTANCE", unreal.BlendMode.BLEND_TRANSLUCENT))
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    try: m.set_editor_property("material_decal_response", unreal.MaterialDecalResponse.MDR_COLOR_NORMAL_ROUGHNESS)
    except Exception as e_: unreal.log_warning(f"RDDECALS28 {name}: response not set ({str(e_)[:60]})")
    ms = mnode(m, unreal.MaterialExpressionTextureSample, -900, 200, texture=mask, sampler_type=sampler_type(mask))
    ch = {"r": "R", "g": "G", "b": "B", "a": "A"}[spec.get("mask_channel", "r")]
    uv = mnode(m, unreal.MaterialExpressionTextureCoordinate, -900, 500)
    mid = mnode(m, unreal.MaterialExpressionConstant2Vector, -900, 600, r=0.5, g=0.5)
    sph = mnode(m, unreal.MaterialExpressionSphereMask, -650, 500, attenuation_radius=0.5, hardness_percent=60.0); link(uv, "", sph, "A"); link(mid, "", sph, "B")
    o1 = mnode(m, unreal.MaterialExpressionMultiply, -450, 300); link(ms, ch, o1, "A"); link(sph, "", o1, "B")
    o2 = mnode(m, unreal.MaterialExpressionMultiply, -300, 300, const_b=float(spec.get("opacity", 0.85))); link(o1, "", o2, "A")
    MEL.connect_material_property(o2, "", MP.MP_OPACITY)
    col = tex(spec.get("color")); tint = spec.get("tint")
    if col:
        cs = mnode(m, unreal.MaterialExpressionTextureSample, -900, -300, texture=col, sampler_type=sampler_type(col))
        if tint:
            tc = mnode(m, unreal.MaterialExpressionConstant3Vector, -900, -100, constant=unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
            cm = mnode(m, unreal.MaterialExpressionMultiply, -500, -250); link(cs, "RGB", cm, "A"); link(tc, "", cm, "B")
            MEL.connect_material_property(cm, "", MP.MP_BASE_COLOR)
        else: MEL.connect_material_property(cs, "RGB", MP.MP_BASE_COLOR)
    else:
        t3 = tint or [0.2, 0.17, 0.13]
        tc = mnode(m, unreal.MaterialExpressionConstant3Vector, -500, -250, constant=unreal.LinearColor(t3[0], t3[1], t3[2], 1.0))
        MEL.connect_material_property(tc, "", MP.MP_BASE_COLOR)
    nrm = tex(spec.get("normal"))
    if nrm:
        ns = mnode(m, unreal.MaterialExpressionTextureSample, -900, 900, texture=nrm, sampler_type=sampler_type(nrm))
        MEL.connect_material_property(ns, "RGB", MP.MP_NORMAL)
    rc = mnode(m, unreal.MaterialExpressionConstant, -300, 700, r=float(spec.get("rough", 0.7)))
    MEL.connect_material_property(rc, "", MP.MP_ROUGHNESS)
    eal.save_loaded_asset(m, False)
    return m, "own (made)"


def resolve(look, spec, rebuild, report):
    """a look's material by the order above; (material or None, how)"""
    tried = []
    for p in spec.get("pack", []):
        if not eal.does_asset_exist(p): tried.append(f"{p.rsplit('/', 1)[-1]}: missing"); continue
        m = unreal.load_asset(p)
        if not isinstance(m, unreal.MaterialInterface): tried.append(f"{p.rsplit('/', 1)[-1]}: not a material"); continue
        ok, note = checked(m, f"pack {m.get_name()}")
        if ok: return m, note + (f" [{'; '.join(tried)}]" if tried else "")
        tried.append(note)
    if spec.get("own"):
        m, how = own_material(look, spec["own"], rebuild)
        if m:
            ok, note = checked(m, how)
            if ok: return m, note + (f" [{'; '.join(tried)}]" if tried else "")
            tried.append(note)
        else: tried.append(how)
    d = spec.get("d26")
    if d and eal.does_asset_exist(d):
        m = unreal.load_asset(d)
        ok, note = checked(m, f"d26 {m.get_name()}")
        if ok: return m, note + f" [{'; '.join(tried)}]"
        tried.append(note)
    return None, "; ".join(tried) or "nothing to try"


def make_kinds(J, mats, report):
    """the kinds as FRDWildDecal28 structs (a kind whose look has no material is kept without one: laid by nothing, said so)"""
    out = []
    for k in J.get("decals", []):
        if not isinstance(k, dict): continue
        assert k.get("at", "any") in PLACES, f"decals: {k.get('name')}: no placement '{k.get('at')}'"
        d = unreal.RDWildDecal28()
        d.set_editor_property("name", k["name"])
        m = mats.get(k.get("look"))
        if m: d.set_editor_property("material", m)
        else: report.append(f"decals: {k['name']}: its look {k.get('look')} has no material")
        d.set_editor_property("biomes", [str(b) for b in k.get("biomes", [])])
        for jf, (prop, typ) in FIELDS.items():
            if jf in k: d.set_editor_property(prop, typ(k[jf]))
        sz = k.get("size")
        if sz: d.set_editor_property("size_min_m", float(sz[0])); d.set_editor_property("size_max_m", float(sz[1]))
        out.append(d)
    return out


def apply(g, report, rebuild=False):
    """every look's material made or taken, the kinds written to the generator (the whole array) and read back; the kinds"""
    J = load(); mats = {}
    for look, spec in J.get("decal_looks", {}).items():
        if look.startswith("_"): continue
        m, how = resolve(look, spec, rebuild, report)
        mats[look] = m
        report.append(f"decals: look {look}: {m.get_path_name().split('.')[0] if m else 'NONE'} ({how})")
    kinds = make_kinds(J, mats, report)
    g.set_editor_property("wild_decals28", kinds)
    back = g.get_editor_property("wild_decals28")
    assert len(back) == len(kinds), ("written", len(kinds), "read back", len(back))
    report.append(f"decals: {len(back)} kinds on the generator, {sum(1 for d in back if d.get_editor_property('material'))} with a material")
    return len(back)
