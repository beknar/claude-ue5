"""The user's list of 2026-12-05 (docs/improvements24.txt; its plan docs/improvements24_plan.md): its stage for PR 4, Heaven's surfaces, by part.

    965_heaven24.py paving   "in heaven, the sidewalk textures look like they are moving, reflective, and shiny and do not look like concrete
        sidewalks. these should be grey concrete sidewalks": a grey concrete set for MI_HV_Paving (Heaven.Paving's material) found among the
        packs' textures by the asset registry (names with Concrete, Pavement, Sidewalk or Slab under /Game; a set needs a base colour, a normal
        and a packed occlusion / roughness map whose red is occlusion and green roughness; ranked: sidewalk / pavement / slab and concrete
        first, dirty, damaged, mossy, snowy, cracked, stamped, a barrier's or a wall's last; the first whose textures are of the kinds the
        master's samplers take, or a copy of our own with the master's compression and sRGB where it differs only by colour / linear colour /
        masks), its normal copied with plain mips (T_<name>_N24 under Heaven/Tex24, as 960 made T_HV_AsphaltN23), RoughMin 0.8, Specular
        0.25, NormalStrength 0.4, a tile of 150 cm, a neutral grey tint and Desat 0.85 (M_HV_Surface22's new desaturation: the master is made
        again in place first when it has none). The choice is written to SourceArt/list24/heaven24.json, which heaven_kit.py reads, so 908 and
        957 keep it. MI_HV_Paving23Old: the sidewalk as it was. The texture's mean colour is not read (TextureExporterTGA takes the editor down
        on some formats): the test reads the sidewalk's colour in a picture.
    965_heaven24.py walls    "in heaven, many of the wall textures look like they're moving": every wall set's normal (heaven_kit's WALLS24:
        concrete, brick, stone, plaster, facade, stucco, trim, painted, tile) copied with plain mips (T_HV_<Key>N24), the walls' instances at
        NormalStrength 0.5 and Specular 0.3, MI_HV_Glass at roughness 0.15 (every instance of heaven_kit set again, as 957 surfaces).
    965_heaven24.py old      the walls', the sidewalk's and the glass's instances put back as heaven24.json's "before" recorded them (a safety and
        the tests' comparison; a later 908 / 957 / 965 lays the new values again).
    965_heaven24.py new      every instance of heaven_kit set again (the new values).
Each part records the instances' values before it changes them (once: "before" is never overwritten) and after ("after") in heaven24.json
(the tests swap them in play: 884 paving24, walls24). Saves the assets only: no level is opened or saved, nothing is deleted. Run on the
editor with any level open (play stopped); then 869 is not needed (no new mesh on a level).
Args: parts, comma separated."""
import os, sys, re, json, importlib
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []
JSON = hk.HEAVEN24_JSON


def jload():
    try:
        with open(JSON, "r", encoding="utf-8") as f: return json.load(f)
    except Exception: return {}


def jsave(d):
    os.makedirs(os.path.dirname(JSON), exist_ok=True)
    with open(JSON, "w", encoding="utf-8", newline="\n") as f: json.dump(d, f, indent=1, sort_keys=True); f.write("\n")


def mi_state(mi):
    """an instance's parent, texture and scalar parameters as written on it"""
    par = mi.get_editor_property("parent")
    return {"parent": par.get_path_name() if par else None,
            "tex": {str(t.parameter_info.name): (t.parameter_value.get_path_name() if t.parameter_value else None) for t in mi.get_editor_property("texture_parameter_values")},
            "scalar": {str(t.parameter_info.name): round(float(t.parameter_value), 4) for t in mi.get_editor_property("scalar_parameter_values")}}


def names24():
    """the instances this stage changes: the walls', the sidewalk's and the glass's (asset names under Heaven)"""
    out = {}
    for k in hk.WALLS24 + ("paving",):
        out[k] = hk.MATS22.get(k) or hk.MATS[k][0]
    out["glass"] = hk.MATS["glass"][0]
    return out


def record(which):
    """heaven24.json's "before" (only the instances not yet recorded) or "after" (every one, again)"""
    d = jload(); rec = d.setdefault(which, {})
    for k, nm in names24().items():
        p = f"{hk.HV}/{nm}"
        if not eal.does_asset_exist(p): continue
        if which == "before" and nm in rec: continue
        rec[nm] = mi_state(unreal.load_asset(p))
    jsave(d)
    REPORT.append(f"{which}: {len(rec)} instances recorded in {os.path.basename(JSON)}")


# ================================================================================================ the textures' kinds (960's rule)
def tex_kinds(paths):
    out = []
    for p in paths:
        t = unreal.load_asset(p) if eal.does_asset_exist(p) else None
        if not t: return None
        c = str(t.get_editor_property("compression_settings")).upper(); s = bool(t.get_editor_property("srgb"))
        if "NORMALMAP" in c: k = "normal"
        elif "MASKS" in c: k = "masks"
        elif "GRAYSCALE" in c or "ALPHA" in c or "DISPLACEMENT" in c or "DISTANCE" in c: k = "gray" if s else "lineargray"
        else: k = "color" if s else "linearcolor"
        out.append(k)
    return out


KIND_FIX = {"color": ("TC_DEFAULT", True), "linearcolor": ("TC_DEFAULT", False), "masks": ("TC_MASKS", False)}


def kind_copy(path, have, want):
    """a pack texture copied under Heaven/Tex24 as <name>_<kind>24 with the kind the master's sampler takes (the pack's own untouched)"""
    src = unreal.load_asset(path); assert src, ("no texture", path)
    nm = f"{src.get_name()}_{want}24"; cp = f"{hk.TEX24}/{nm}"
    if not eal.does_asset_exist(cp): AT.duplicate_asset(nm, hk.TEX24, src)
    t = unreal.load_asset(cp); assert t, ("no copy", cp)
    comp, srgb = KIND_FIX[want]
    t.set_editor_property("compression_settings", getattr(unreal.TextureCompressionSettings, comp)); t.set_editor_property("srgb", srgb)
    eal.save_loaded_asset(t, only_if_is_dirty=False)
    assert tex_kinds((cp,)) == [want], (cp, want)
    REPORT.append(f"paving: {src.get_name()} ({have}) copied as {nm} ({want})")
    return cp


def plain_normal(src_path, dst_path):
    """a normal map copied with plain (simple average) mips instead of the pack's sharpened ones (960's T_HV_AsphaltN23); made once, its
    settings set again"""
    s = unreal.load_asset(src_path); assert s, ("no texture", src_path)
    was = str(s.get_editor_property("mip_gen_settings"))
    if not eal.does_asset_exist(dst_path): eal.duplicate_asset(src_path, dst_path)
    t = unreal.load_asset(dst_path); assert t, ("no copy", dst_path)
    t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    eal.save_loaded_asset(t, only_if_is_dirty=False)
    return was, str(t.get_editor_property("mip_gen_settings"))


# ================================================================================================ paving
BASE_RE = re.compile(r"_(D|BC|B|BaseColor|Base_Color|Albedo|DIF|Diffuse|Color|basecolor)$", re.I)
NORM_RE = re.compile(r"_(N|Normal|NRM|Norm|Nrm)$", re.I)
# (a packed map whose red is occlusion and green roughness: RMA, HRM, RAD and the like are other orders, left out)
PACK_RE = re.compile(r"_(ORM|AORM|ARM|ORDp|ORD|ORME|OcclusionRoughnessMetallic|OcculusionRoughnessMetallic)$", re.I)
WORDS_RE = re.compile(r"concret|pavement|sidewalk|slab", re.I)
GOOD = (("sidewalk", 4), ("pavement", 4), ("slab", 3), ("concrete", 2), ("concreate", 1), ("floor", 1), ("ground", 1), ("poured", 1), ("smooth", 1))
BAD = ("dirty", "damage", "moss", "snow", "crack", "grime", "barrier", "chip", "wet", "graffiti", "rubble", "black", "trim", "building", "wall",
       "stamped", "roman", "dwarwen", "broken", "medieval", "cobble", "booth", "pieces", "spline", "detail", "old", "mansion", "decal", "tile")
# (named first: a plain sidewalk's slabs, then the modern building pack's second pavement. Its MT00406 is tactile paving, rows of raised
# dots (a24a's picture): left to the score)
PREFER = ("/Game/LostAndFound/Textures/Sidewalk/", "/Game/Mod_Building_01/Textures/Tileable/MT00227-Pavement_02/")


def candidates():
    """the registry's texture sets whose names have concrete, pavement, sidewalk or slab: [(score, folder, stem, base, normal, packed)]"""
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    f = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "Texture2D")], package_paths=["/Game"], recursive_paths=True)
    sets = {}
    for a in ar.get_assets(f):
        nm = str(a.asset_name); pkg = str(a.package_name)
        if not WORDS_RE.search(pkg): continue
        if pkg.startswith(hk.HV): continue          # (our own copies)
        folder = pkg.rsplit("/", 1)[0]
        for kind, rx in (("b", BASE_RE), ("n", NORM_RE), ("p", PACK_RE)):
            m = rx.search(nm)
            if m:
                stem = nm[:m.start()].lower().replace("-", "_")
                # (MT00406's base is "_basecolor" and its packed "_ORME" on the same stem; Megascans' "_D" / "_N" / "_ORDp")
                sets.setdefault((folder, stem), {})[kind] = pkg
                break
    out = []
    for (folder, stem), d in sets.items():
        if not all(k in d for k in "bnp"): continue
        key = (folder + "/" + stem).lower()
        sc = sum(w for word, w in GOOD if word in key) - sum(4 for word in BAD if word in stem)
        sc += sum(10 - i for i, pf in enumerate(PREFER) if (folder + "/").lower().startswith(pf.lower()))
        out.append((sc, folder, stem, d["b"], d["n"], d["p"]))
    out.sort(key=lambda x: (-x[0], x[1], x[2]))
    return out


def ensure_desat():
    """M_HV_Surface22 with its Desat (made again in place when it has none: its instances keep it as their parent)"""
    m22 = hk.master22()
    sc = [str(n) for n in MEL.get_scalar_parameter_names(m22)]
    if "Desat" not in sc:
        m22 = hk.master22(rebuild=True)
        sc = [str(n) for n in MEL.get_scalar_parameter_names(m22)]
        REPORT.append("paving: M_HV_Surface22 made again with Desat")
    st = MEL.get_statistics(m22)
    assert st.num_pixel_shader_instructions > 0, "M_HV_Surface22 did not compile"
    assert all(k in sc for k in ("Desat", "RoughMin", "TileCm", "Specular", "NormalStrength")), sc
    REPORT.append(f"paving: M_HV_Surface22 {st.num_pixel_shader_instructions} pixel instructions, scalars {sc}")


def paving():
    if not eal.does_directory_exist(hk.TEX24): eal.make_directory(hk.TEX24)
    record("before")
    ensure_desat()
    ref = tex_kinds(hk.SURF22["painted"][:3])
    assert ref, "965 paving: the painted wall's textures are missing (the master's kinds)"
    cands = candidates()
    REPORT.append(f"paving: {len(cands)} candidate sets; the first ten: " + "; ".join(f"{c[0]} {c[1].split('/')[2] if c[1].count('/') > 1 else c[1]}/{c[2]}" for c in cands[:10]))
    pick = None; passed = []
    for sc, folder, stem, b, n, p in cands:
        k = tex_kinds((b, n, p))
        if k is None: passed.append(f"{stem} missing"); continue
        if k[1] != "normal" or any(a != r and not (a in KIND_FIX and r in KIND_FIX) for a, r in zip(k, ref)):
            passed.append(f"{stem} kinds {k}"); continue
        pick = (sc, folder, stem, b, n, p, k); break
    assert pick, f"965 paving: no concrete set fits the master's samplers: {passed[:12]}"
    sc, folder, stem, b, n, p, k = pick
    b2 = kind_copy(b, k[0], ref[0]) if k[0] != ref[0] else b
    p2 = kind_copy(p, k[2], ref[2]) if k[2] != ref[2] else p
    src_n = unreal.load_asset(n)
    ncopy = f"{hk.TEX24}/{src_n.get_name()}_N24"
    was, now = plain_normal(n, ncopy)
    why = (f"the first of {len(cands)} sets by its name's score {sc} (sidewalk / pavement / slab / concrete for, dirty / damaged / mossy / stamped / "
           f"a wall's against; {', '.join(PREFER)} named first) whose base, normal and packed map fit the master's samplers")
    d = jload()
    d["paving"] = {"set": [b2, n, p2], "normal": ncopy, "source": [b, n, p], "folder": folder, "score": sc, "tile": 150.0, "tint": [0.85, 0.85, 0.85],
                   "desat": hk.DESAT24["paving"], "why": why, "passed_over": passed[:20], "normal_mips": [was, now],
                   "mean_colour": "not read (TextureExporterTGA takes the editor down on some formats): 884 paving24 reads the sidewalk's colour in a picture"}
    jsave(d)
    importlib.reload(hk)          # (heaven_kit reads the choice: SURF22["paving"], NORMAL23["paving"])
    assert hk.SURF22["paving"][0] == b2 and hk.NORMAL23["paving"] == ncopy, (hk.SURF22["paving"], hk.NORMAL23["paving"])
    mi = unreal.load_asset(f"{hk.HV}/{hk.MATS['paving'][0]}")
    hk.surface22(mi, "paving"); MEL.set_material_instance_scalar_parameter_value(mi, "Glow", 0.0)
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, only_if_is_dirty=False)
    s = mi_state(mi)
    REPORT.append(f"paving: {mi.get_name()} on {b2.split('/')[-1]}, {ncopy.split('/')[-1]} ({was} -> {now}), {p2.split('/')[-1]}: {s['scalar']}")
    REPORT.append(f"paving: why: {why}")
    sv = s["scalar"]; tv = {kk: (v or "").split(".")[-1] for kk, v in s["tex"].items()}
    assert abs(sv.get("RoughMin", -1) - 0.8) < 1e-3 and abs(sv.get("Specular", -1) - 0.25) < 1e-3 and abs(sv.get("NormalStrength", -1) - 0.4) < 1e-3, sv
    assert abs(sv.get("TileCm", -1) - 150.0) < 1e-3 and abs(sv.get("Desat", -1) - hk.DESAT24["paving"]) < 1e-3, sv
    assert tv.get("Normal") == ncopy.split("/")[-1], tv
    # (the sidewalk as it was, for a test's comparison)
    old = f"{hk.HV}/MI_HV_Paving23Old"
    if not eal.does_asset_exist(old): AT.create_asset("MI_HV_Paving23Old", hk.HV, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    o = unreal.load_asset(old)
    hk.surface22(o, "paving", old23=True); MEL.set_material_instance_scalar_parameter_value(o, "Glow", 0.0)
    MEL.update_material_instance(o); eal.save_loaded_asset(o, only_if_is_dirty=False)
    REPORT.append(f"paving: MI_HV_Paving23Old {mi_state(o)['tex'].get('Base', '').split('.')[-1]} {mi_state(o)['scalar']}")
    record("after")
    del mi, o, src_n


# ================================================================================================ walls
def walls():
    if not eal.does_directory_exist(hk.TEX24): eal.make_directory(hk.TEX24)
    record("before")
    ensure_desat()
    for k in hk.WALLS24:
        src = hk.SURF22[k][1]; dst = hk.normal24(k)
        was, now = plain_normal(src, dst)
        REPORT.append(f"walls: {k}: {src.split('/')[-1]} ({was}) -> {dst.split('/')[-1]} ({now})")
    importlib.reload(hk)
    mats = hk.materials()
    for k in hk.WALLS24:
        s = mi_state(mats[k]); sv = s["scalar"]; nt = (s["tex"].get("Normal") or "").split(".")[-1]
        assert nt == hk.normal24(k).split("/")[-1], (k, s["tex"])
        assert abs(sv.get("Specular", -1) - 0.3) < 1e-3 and abs(sv.get("NormalStrength", -1) - 0.5) < 1e-3, (k, sv)
        REPORT.append(f"walls: {mats[k].get_name()} normal {nt}, specular {sv.get('Specular')}, normal strength {sv.get('NormalStrength')}")
    g = mi_state(mats["glass"])["scalar"]
    assert abs(g.get("Roughness", -1) - 0.15) < 1e-3, g
    REPORT.append(f"walls: {mats['glass'].get_name()} roughness {g.get('Roughness')} (was {hk.GLASS_OLD24})")
    record("after")
    del mats


# ================================================================================================ old / new
def apply_state(mi, st):
    """an instance's textures and scalars set as st recorded them; a parameter st does not hold (Desat, new since) at the master's default"""
    for nm, path in (st.get("tex") or {}).items():
        if path: MEL.set_material_instance_texture_parameter_value(mi, unreal.Name(nm), unreal.load_asset(path))
    sc = dict(st.get("scalar") or {})
    for nm, dv in (("Desat", 0.0), ("RoughMin", 0.0), ("Specular", 0.5), ("NormalStrength", 1.0)):
        if nm not in sc and mi.get_editor_property("parent") and mi.get_editor_property("parent").get_name() == "M_HV_Surface22": sc[nm] = dv
    for nm, v in sc.items(): MEL.set_material_instance_scalar_parameter_value(mi, unreal.Name(nm), float(v))
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, only_if_is_dirty=False)


def old():
    before = jload().get("before") or {}
    for k, nm in names24().items():
        p = f"{hk.HV}/{nm}"
        if not eal.does_asset_exist(p): continue
        mi = unreal.load_asset(p)
        if nm in before: apply_state(mi, before[nm]); how = "as recorded"
        elif k == "glass": MEL.set_material_instance_scalar_parameter_value(mi, "Roughness", hk.GLASS_OLD24); MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); how = "0.06"
        else: hk.surface22(mi, k, old23=True); MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); how = "heaven_kit's old23"
        REPORT.append(f"old: {nm} put back ({how}): {mi_state(mi)['scalar']}")


def new():
    hk.materials()
    REPORT.append("new: every instance of heaven_kit set again")
    record("after")


def run(parts):
    if "paving" in parts: paving()
    if "walls" in parts: walls()
    if "old" in parts: old()
    if "new" in parts: new()
    for l in REPORT: print("965", l)
    unreal.log("965 done: " + " | ".join(REPORT)[:3000])


run([p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p])
import gc; gc.collect()
