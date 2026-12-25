"""984 cities31: the four cities' look (the user's list of 2026-12-24, docs/improvements31.txt; the plan docs/improvements31_plan.md, PRs 6 to 15).
  textures [ids]   the painted textures of SourceArt/list31/textures31.json (cut by blender_numpy/tex31_paint.py maps into SourceArt/list31/art31/maps,
                   ignored) as /Game/RandomDungeon/List31/Tex/T31_<id>_D, _N, _ORM, _E, and their materials /Game/RandomDungeon/List31/Mat/MI_T31_<id>
                   (parents M_T31 and, for what glows by itself, M_T31_Glow: its glow is no light in Lumen's scene, which had made the cities sparkle)
  <city> [only=a+b]  holy | forge | port | mage: the kit's meshes (blender_numpy/<kit>31.py's FBX in SourceArt/list31/kits/<name>, ignored) under
                   /Game/RandomDungeon/List31/<Kit>, and city_<name>31.json's pieces, facings, dress and sets onto brokenspire's generator (CityFacing31,
                   CityDress31, CitySets31), the city's old ones first taken away; the other cities' entries stay. SourceArt/list31/README.md is the format.
  paving           the four cities' ground materials alone, in place (rest(): the paving's own occlusion and specular); then the package's cook
  goods [icons=<dir>]  a port's goods on every map (goods31.py); with icons= their pictures instead
  clankers | creatures  the walkers (walkers31.py)
  <city>_off       that city's entries taken off the generator (its pieces too)
Then 869 (the materials' usage) and, for a kit with windows, 951 windows. Run after 882 to 966 (the stages that write brokenspire's pieces)."""
import gc, json, os, sys
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list31"))
ROOT = "/Game/RandomDungeon/List31"; MAP = "/Game/RandomDungeon/Maps/brokenspire"
KINDS = ["castle", "smithy", "store", "healer", "temple", "storehouse", "tavern", "home", "chapel", "barracks", "witch", "cathedral", "monastery", "foundry",
         "workshop", "sluice", "warehouse", "spire", "library", "laboratory", "study", "meditation", "research", "skytower", "office", "shop"]
GLOWS = {"orange": (1.0, 0.34, 0.06), "amber": (1.0, 0.62, 0.22), "cyan": (0.12, 0.85, 1.0), "violet": (0.55, 0.22, 1.0), "green": (0.2, 1.0, 0.45)}
CLOTH = ("banner", "cloth", "sail", "net", "awning")          # (thin things seen from both sides)
eal = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); MEL = unreal.MaterialEditingLibrary
TEX = {t["id"]: t for t in json.load(open(os.path.join(ART, "textures31.json"), encoding="utf-8"))["textures"]}


def P(*a): print("984", *a)


# ---------------------------------------------------------------------------------------------------------------- textures and materials
def tex_import(ids):
    maps = os.path.join(ART, "art31", "maps"); n = 0
    for i in ids:
        for k in ("D", "N", "ORM", "E"):
            f = os.path.join(maps, f"T31_{i}_{k}.png")
            if not os.path.exists(f):
                if k != "E": P("NO MAP", i, k)
                continue
            tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = ROOT + "/Tex"; tk.destination_name = f"T31_{i}_{k}"; tk.replace_existing = True; tk.automated = True; tk.save = False
            AT.import_asset_tasks([tk]); t = unreal.load_asset(f"{ROOT}/Tex/T31_{i}_{k}"); assert t, ("not imported", f)
            t.set_editor_property("srgb", k in ("D", "E"))
            t.set_editor_property("compression_settings", {"N": unreal.TextureCompressionSettings.TC_NORMALMAP, "ORM": unreal.TextureCompressionSettings.TC_MASKS}.get(k, unreal.TextureCompressionSettings.TC_DEFAULT))
            if k == "N": t.set_editor_property("flip_green_channel", True)          # (cut with OpenGL's green, as glTF wants it)
            eal.save_loaded_asset(t, False); n += 1
    P("textures", n)


def node(m, cls, x, y, **kw):
    e = MEL.create_material_expression(m, cls, x, y)
    for k, v in kw.items(): e.set_editor_property(k, v)
    return e


def masters():
    """M_T31: colour, normal, occlusion / roughness / metal, a glow picture; M_T31_Glow: a colour that glows"""
    U = unreal; MP = U.MaterialProperty; out = {}
    grey = "/Engine/EngineResources/DefaultTexture"; blackt = "/Engine/EngineResources/Black"; nrm = "/Engine/EngineMaterials/DefaultNormal"; white = "/Engine/EngineResources/WhiteSquareTexture"
    path = ROOT + "/Mat/M_T31"
    if not eal.does_asset_exist(path):
        m = AT.create_asset("M_T31", ROOT + "/Mat", U.Material, U.MaterialFactoryNew()); ST = U.MaterialSamplerType
        uv = node(m, U.MaterialExpressionTextureCoordinate, -1300, 0); til = node(m, U.MaterialExpressionScalarParameter, -1300, 120, parameter_name="Tile", default_value=1.0)
        mu = node(m, U.MaterialExpressionMultiply, -1100, 40); MEL.connect_material_expressions(uv, "", mu, "A"); MEL.connect_material_expressions(til, "", mu, "B")
        S = {}
        for k, y, t, st in (("D", -300, grey, ST.SAMPLERTYPE_COLOR), ("N", 0, nrm, ST.SAMPLERTYPE_NORMAL), ("ORM", 300, white, ST.SAMPLERTYPE_MASKS), ("E", 620, blackt, ST.SAMPLERTYPE_COLOR)):
            tx = unreal.load_asset(ROOT + "/Tex/T31_marble_block_" + k) or unreal.load_asset(t)
            S[k] = node(m, U.MaterialExpressionTextureSampleParameter2D, -850, y, parameter_name=k, texture=tx, sampler_type=st if tx.get_name().startswith("T31_") or k in ("N", "E", "D") else ST.SAMPLERTYPE_COLOR)
            MEL.connect_material_expressions(mu, "", S[k], "UVs")
        tint = node(m, U.MaterialExpressionVectorParameter, -850, -520, parameter_name="Tint", default_value=U.LinearColor(1, 1, 1, 1))
        c = node(m, U.MaterialExpressionMultiply, -500, -350); MEL.connect_material_expressions(S["D"], "RGB", c, "A"); MEL.connect_material_expressions(tint, "", c, "B"); MEL.connect_material_property(c, "", MP.MP_BASE_COLOR)
        MEL.connect_material_property(S["N"], "RGB", MP.MP_NORMAL); MEL.connect_material_property(S["ORM"], "R", MP.MP_AMBIENT_OCCLUSION); MEL.connect_material_property(S["ORM"], "B", MP.MP_METALLIC)
        # (the roughness from the normal's own mips: a far wall's fine relief otherwise sparkles, as Heaven's and the thatch's did)
        rs = node(m, U.MaterialExpressionScalarParameter, -650, 460, parameter_name="RoughScale", default_value=1.0); r = node(m, U.MaterialExpressionMultiply, -480, 380)
        MEL.connect_material_expressions(S["ORM"], "G", r, "A"); MEL.connect_material_expressions(rs, "", r, "B"); rm = node(m, U.MaterialExpressionScalarParameter, -480, 520, parameter_name="RoughMin", default_value=0.28)
        mx = node(m, U.MaterialExpressionMax, -300, 420); MEL.connect_material_expressions(r, "", mx, "A"); MEL.connect_material_expressions(rm, "", mx, "B"); MEL.connect_material_property(mx, "", MP.MP_ROUGHNESS)
        g = node(m, U.MaterialExpressionScalarParameter, -650, 760, parameter_name="Glow", default_value=0.0); e = node(m, U.MaterialExpressionMultiply, -480, 660)
        MEL.connect_material_expressions(S["E"], "RGB", e, "A"); MEL.connect_material_expressions(g, "", e, "B"); no_gi(m, e, MP)
        usage(m); MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    out["tile"] = unreal.load_asset(path)
    path = ROOT + "/Mat/M_T31_Glow"
    if not eal.does_asset_exist(path):
        m = AT.create_asset("M_T31_Glow", ROOT + "/Mat", U.Material, U.MaterialFactoryNew())
        c = node(m, U.MaterialExpressionVectorParameter, -800, 0, parameter_name="Color", default_value=U.LinearColor(1, 0.4, 0.1, 1)); g = node(m, U.MaterialExpressionScalarParameter, -800, 200, parameter_name="Glow", default_value=6.0)
        e = node(m, U.MaterialExpressionMultiply, -500, 60); MEL.connect_material_expressions(c, "", e, "A"); MEL.connect_material_expressions(g, "", e, "B"); no_gi(m, e, MP)
        k = node(m, U.MaterialExpressionConstant, -500, -150, r=0.08); b = node(m, U.MaterialExpressionMultiply, -350, -80); MEL.connect_material_expressions(c, "", b, "A"); MEL.connect_material_expressions(k, "", b, "B"); MEL.connect_material_property(b, "", MP.MP_BASE_COLOR)
        rr = node(m, U.MaterialExpressionConstant, -500, 300, r=0.7); MEL.connect_material_property(rr, "", MP.MP_ROUGHNESS); usage(m); MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    out["glow"] = unreal.load_asset(path)
    # (what stands in the sky (PR 14): unlit, added to what is behind it, seen from both sides; "Light" the game's own, by the hour)
    path = ROOT + "/Mat/M_T31_Sky"
    if not eal.does_asset_exist(path):
        m = AT.create_asset("M_T31_Sky", ROOT + "/Mat", U.Material, U.MaterialFactoryNew()); m.set_editor_property("blend_mode", U.BlendMode.BLEND_ADDITIVE); m.set_editor_property("shading_model", U.MaterialShadingModel.MSM_UNLIT); m.set_editor_property("two_sided", True)
        c = node(m, U.MaterialExpressionVectorParameter, -800, 0, parameter_name="Color", default_value=U.LinearColor(0.2, 0.6, 1, 1)); g = node(m, U.MaterialExpressionScalarParameter, -800, 200, parameter_name="Glow", default_value=0.6); l = node(m, U.MaterialExpressionScalarParameter, -800, 300, parameter_name="Light", default_value=1.0)
        a = node(m, U.MaterialExpressionMultiply, -500, 220); MEL.connect_material_expressions(g, "", a, "A"); MEL.connect_material_expressions(l, "", a, "B"); e = node(m, U.MaterialExpressionMultiply, -300, 60); MEL.connect_material_expressions(c, "", e, "A"); MEL.connect_material_expressions(a, "", e, "B")
        MEL.connect_material_property(e, "", MP.MP_EMISSIVE_COLOR); MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    out["sky"] = unreal.load_asset(path); return out


def smoke():
    """MI_T31_smoke: a plume's skin (forge31.py's Plume): lit cheaply by the town's own light, thin where it turns away from the eye, its billows
    moving up it at two speeds, whole over the stack's mouth and gone at its end"""
    U = unreal; MP = U.MaterialProperty; path = ROOT + "/Mat/M_T31_Smoke"
    if not eal.does_asset_exist(ROOT + "/Tex/T31_smoke_D"): tex_import(["smoke"])
    tx = U.load_asset(ROOT + "/Tex/T31_smoke_D"); assert tx, "run tex31_paint.py smoke first"
    # (its graph made anew in place each run: f31b's was 8 % solid, its thresholds for the picture's greys and not for the light they are read as, and
    #  its foot and end changed about (a mesh's v runs down from Blender's))
    m = U.load_asset(path) if eal.does_asset_exist(path) else AT.create_asset("M_T31_Smoke", ROOT + "/Mat", U.Material, U.MaterialFactoryNew()); MEL.delete_all_material_expressions(m)
    if m:
        m.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("translucency_lighting_mode", U.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
        uv = node(m, U.MaterialExpressionTextureCoordinate, -1600, 0); v0 = node(m, U.MaterialExpressionComponentMask, -1500, 500, r=False, g=True, b=False, a=False); MEL.connect_material_expressions(uv, "", v0, ""); v = node(m, U.MaterialExpressionOneMinus, -1350, 500); MEL.connect_material_expressions(v0, "", v, "")
        def mul(a, b, x, y, kb=None):
            e = node(m, U.MaterialExpressionMultiply, x, y); MEL.connect_material_expressions(a, "", e, "A")
            if b is not None: MEL.connect_material_expressions(b, "", e, "B")
            else: e.set_editor_property("const_b", kb)
            return e
        S = []
        for q, (tu, tv, sp) in enumerate(((2.0, 2.2, 0.055), (3.0, 4.6, 0.10))):
            c = node(m, U.MaterialExpressionTextureCoordinate, -1400, 200 * q, u_tiling=tu, v_tiling=tv); p = node(m, U.MaterialExpressionPanner, -1200, 200 * q, speed_x=0.012 * (1 - 2 * q), speed_y=sp); MEL.connect_material_expressions(c, "", p, "Coordinate")
            t = node(m, U.MaterialExpressionTextureSample, -1000, 200 * q, texture=tx); MEL.connect_material_expressions(p, "", t, "UVs"); S.append(t)
        ad = node(m, U.MaterialExpressionAdd, -750, 100); MEL.connect_material_expressions(S[0], "R", ad, "A"); MEL.connect_material_expressions(S[1], "R", ad, "B"); half = mul(ad, None, -620, 100, 0.5)
        # (its body: the greys of the picture as light: half of it under 0.24)
        b = node(m, U.MaterialExpressionSmoothStep, -480, 100, const_min=0.05, const_max=0.26); MEL.connect_material_expressions(half, "", b, "Value")
        fr = node(m, U.MaterialExpressionFresnel, -900, 420, exponent=2.2, base_reflect_fraction=0.0); inv = node(m, U.MaterialExpressionOneMinus, -750, 420); MEL.connect_material_expressions(fr, "", inv, "")
        foot = node(m, U.MaterialExpressionSmoothStep, -1100, 560, const_min=0.0, const_max=0.05); MEL.connect_material_expressions(v, "", foot, "Value")
        up = node(m, U.MaterialExpressionSmoothStep, -1100, 680, const_min=0.35, const_max=1.0); MEL.connect_material_expressions(v, "", up, "Value"); end = node(m, U.MaterialExpressionOneMinus, -950, 680); MEL.connect_material_expressions(up, "", end, "")
        o = mul(mul(b, inv, -350, 250), mul(foot, end, -750, 600), -220, 350); op = node(m, U.MaterialExpressionScalarParameter, -350, 480, parameter_name="Opacity", default_value=0.95); MEL.connect_material_property(mul(o, op, -90, 350), "", MP.MP_OPACITY)
        c = node(m, U.MaterialExpressionVectorParameter, -600, -250, parameter_name="Color", default_value=U.LinearColor(0.15, 0.125, 0.10, 1)); sh = node(m, U.MaterialExpressionLinearInterpolate, -400, -80, const_a=0.35, const_b=2.2); MEL.connect_material_expressions(half, "", sh, "Alpha")
        MEL.connect_material_property(mul(c, sh, -250, -200), "", MP.MP_BASE_COLOR); r = node(m, U.MaterialExpressionConstant, -250, 0, r=1.0); MEL.connect_material_property(r, "", MP.MP_ROUGHNESS)
        MEL.set_material_usage(m, U.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES); MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    mi = instance("MI_T31_smoke", U.load_asset(path)); MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); P("smoke", mi.get_path_name())


def no_gi(m, e, MP):
    """the glow seen, but no source of bounced light"""
    try:
        gi = node(m, unreal.MaterialExpressionGIReplace, -250, 640); z = node(m, unreal.MaterialExpressionConstant3Vector, -420, 820, constant=unreal.LinearColor(0, 0, 0, 1))
        MEL.connect_material_expressions(e, "", gi, "Default"); MEL.connect_material_expressions(z, "", gi, "DynamicIndirect"); ok = MEL.connect_material_property(gi, "", MP.MP_EMISSIVE_COLOR); P("GIReplace", m.get_name(), ok)
    except AttributeError as x:
        P("no GIReplace here:", x); MEL.connect_material_property(e, "", MP.MP_EMISSIVE_COLOR)


def usage(m):
    for u in ("MATUSAGE_INSTANCED_STATIC_MESHES", "MATUSAGE_NANITE", "MATUSAGE_SKELETAL_MESH"):
        try: MEL.set_material_usage(m, getattr(unreal.MaterialUsage, u))
        except Exception as x: P("usage", u, x)


def instance(name, parent):
    p = f"{ROOT}/Mat/{name}"; mi = unreal.load_asset(p) if eal.does_asset_exist(p) else AT.create_asset(name, ROOT + "/Mat", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parent); return mi


def materials(ids):
    M = masters(); n = 0
    for i in ids:
        if not eal.does_asset_exist(f"{ROOT}/Tex/T31_{i}_D"): P("NO TEXTURE", i); continue
        mi = instance("MI_T31_" + i, M["tile"]); t = TEX.get(i, {})
        for k in ("D", "N", "ORM", "E"):
            if eal.does_asset_exist(f"{ROOT}/Tex/T31_{i}_{k}"): MEL.set_material_instance_texture_parameter_value(mi, k, unreal.load_asset(f"{ROOT}/Tex/T31_{i}_{k}"))
        g = t.get("glow"); MEL.set_material_instance_scalar_parameter_value(mi, "Glow", float(t.get("glow_strength", 3.0)) if g else 0.0)
        if i.startswith(CLOTH):
            o = mi.get_editor_property("base_property_overrides"); o.set_editor_property("override_two_sided", True); o.set_editor_property("two_sided", True); mi.set_editor_property("base_property_overrides", o)
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); n += 1
    for c, v in GLOWS.items():
        mi = instance("MI_T31_glow_" + c, M["glow"]); MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*v, 1.0)); MEL.set_material_instance_scalar_parameter_value(mi, "Glow", 5.0)
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
        mi = instance("MI_T31_sky_" + c, M["sky"]); MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*v, 1.0)); MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
    P("materials", n, "and", len(GLOWS), "glows")


def part_textures(ids=None):
    ids = ids or list(TEX); tex_import(ids); materials(ids)


# ---------------------------------------------------------------------------------------------------------------- a city's kit
def mesh_import(src, dest, name, collide, sky=False):
    f = os.path.join(src, name + ".fbx"); assert os.path.exists(f), ("no FBX: run its Blender kit first", f)
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False; d = o.static_mesh_import_data
    d.combine_meshes = True; d.auto_generate_collision = False; d.generate_lightmap_u_vs = False; d.build_nanite = not sky and not name.startswith("Plume")          # (what is seen through is no Nanite mesh)
    if name.startswith("Plume"): smoke()
    tk = unreal.AssetImportTask(); tk.filename = f; tk.destination_path = dest; tk.destination_name = "SM_" + name; tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
    AT.import_asset_tasks([tk]); m = unreal.load_asset(f"{dest}/SM_{name}"); assert m, ("not imported", name)
    for i, sm in enumerate(list(m.get_editor_property("static_materials"))):
        s = str(sm.get_editor_property("material_slot_name")).split(".")[0]; s = s.replace("T31_glow_", "T31_sky_") if sky else s; mi = unreal.load_asset(f"{ROOT}/Mat/MI_{s}"); assert mi, (name, "no material for the slot", s); m.set_material(i, mi)
    b = m.get_editor_property("body_setup")
    if b: b.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_loaded_asset(m, False); return m


def V(a): return unreal.Vector(*[float(x) for x in a])
def color(a): return unreal.LinearColor(float(a[0]), float(a[1]), float(a[2]), 1.0)
def names(a): return [unreal.Name(x) for x in a]


def kinds(a, who):
    for k in a: assert k in KINDS, (who, "no such building kind", k, KINDS)
    return [KINDS.index(k) for k in a]


def fill(o, d, keys):
    for k in keys:
        if k in d: o.set_editor_property(k, d[k])


def part(q):
    p = unreal.RDCityPart31(); p.piece = unreal.Name(q.get("piece", "None")); r = q.get("rot", [0, 0, 0]); s = q.get("scale", 1); s = [s] * 3 if not isinstance(s, list) else s
    p.xf = unreal.Transform(location=V(q.get("at", [0, 0, 0])), rotation=unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2]), scale=V(s)); p.motion = unreal.Name(q.get("motion", "None"))
    fill(p, q, ("speed", "amp", "candelas", "radius", "fx_reach"))
    if "axis" in q: p.axis = V(q["axis"])
    if "color" in q: p.color = color(q["color"])
    if q.get("fx"): fx = unreal.load_asset(q["fx"]); assert fx, ("no effect", q["fx"]); p.fx = fx
    return p


def sky(J):
    if not J.get("sky"): return []
    o = unreal.RDCitySky31(); o.plan = J["plan"]; o.parts = [part(q) for q in J["sky"]]; return [o]


def tables(J):
    F = []; D = []; S = []; plan = J["plan"]
    for d in J.get("facings", []):
        o = unreal.RDCityFacing31(); o.plan = plan; o.kinds = kinds(d["kinds"], "facing"); o.facings = names(d["names"]); F.append(o)
    for d in J.get("dress", []):
        o = unreal.RDCityDress31(); o.plan = plan; o.kinds = kinds(d.get("kinds", []), d["pieces"]); o.pieces = names(d["pieces"]); o.at = unreal.Name(d["at"])
        fill(o, d, ("share", "fill", "z", "from_top", "out", "scale", "fit_width", "fit_share", "collision", "min_storeys", "boarded", "candelas", "radius"))
        if "color" in d: o.color = color(d["color"])
        if "light_at" in d: o.light_at = V(d["light_at"])
        D.append(o)
    for d in J.get("sets", []):
        o = unreal.RDCitySet31(); o.id = unreal.Name(d["id"]); o.plan = plan; o.pieces = names(d.get("pieces", [])); o.where = unreal.Name(d["where"]); o.size = unreal.Vector2D(*[float(x) for x in d["size"]]); fill(o, d, ("count", "apart", "collision")); L = []
        for q in d.get("parts", []):
            L.append(part(q))
        o.parts = L; S.append(o)
    return F, D, S


def ground(J):
    """a city's paving: a copy of the town ground's material whose cobbles (the vertex colour's G) are the kit's paving"""
    d = J.get("ground"); g = generator(); src = g.get_editor_property("town_ground_mat26") or g.get_editor_property("town_ground_material"); assert src, "no town ground material"
    U = unreal; MP = U.MaterialProperty; name = f"M_T31_Ground_{J['kit']}_{src.get_name()}"; path = f"{ROOT}/Mat/{name}"; t = d["texture"]
    if not eal.does_asset_exist(path):
        m = eal.duplicate_asset(src.get_path_name().split(".")[0], path); assert m, ("not copied", src)
        wp = node(m, U.MaterialExpressionWorldPosition, -1500, 1700); xy = node(m, U.MaterialExpressionComponentMask, -1350, 1700, r=True, g=True, b=False); MEL.connect_material_expressions(wp, "", xy, "")
        ts = node(m, U.MaterialExpressionScalarParameter, -1350, 1850, parameter_name="PavingTile", default_value=float(d.get("tile", 300.0))); uv = node(m, U.MaterialExpressionDivide, -1200, 1700); MEL.connect_material_expressions(xy, "", uv, "A"); MEL.connect_material_expressions(ts, "", uv, "B")
        vc = node(m, U.MaterialExpressionVertexColor, -900, 2300); ST = U.MaterialSamplerType
        def tx(k, y, st):
            q = node(m, U.MaterialExpressionTextureSampleParameter2D, -1000, y, parameter_name="Paving" + k, texture=unreal.load_asset(f"{ROOT}/Tex/T31_{t}_{k}"), sampler_type=st, sampler_source=U.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS); MEL.connect_material_expressions(uv, "", q, "UVs"); return q
        T = {"D": tx("D", 1600, ST.SAMPLERTYPE_COLOR), "N": tx("N", 1850, ST.SAMPLERTYPE_NORMAL), "ORM": tx("ORM", 2100, ST.SAMPLERTYPE_MASKS)}
        for prop, k, pin in ((MP.MP_BASE_COLOR, "D", "RGB"), (MP.MP_NORMAL, "N", "RGB"), (MP.MP_ROUGHNESS, "ORM", "G")):
            was, out = MEL.get_material_property_input_node(m, prop), MEL.get_material_property_input_node_output_name(m, prop); assert was, ("the ground has no", prop)
            l = node(m, U.MaterialExpressionLinearInterpolate, -150, {"D": 1600, "N": 1850, "ORM": 2100}[k]); a = MEL.connect_material_expressions(was, out, l, "A"); b = MEL.connect_material_expressions(T[k], pin, l, "B"); c = MEL.connect_material_expressions(vc, "G", l, "Alpha")
            assert a and b and c and MEL.connect_material_property(l, "", prop), ("not joined", prop)
        MEL.recompile_material(m); eal.save_loaded_asset(m, False); P(name, "made from", src.get_name(), MEL.get_statistics(m).num_pixel_shader_instructions, "instructions")
    rest(path, t)
    if d.get("soil"): soil(path, d["soil"])
    o = unreal.RDCityGround31(); o.plan = J["plan"]; o.material = unreal.load_asset(path); o.grass = float(d.get("grass", 1.0)); o.wide = bool(d.get("wide", False)); o.quay = int(d.get("quay", 0)); return [o]


def rest(path, t):
    """what else of the cobbles the paving lets through (their gaps' occlusion, their specular: by day the sun hides it, under the night sky every square was
    cobbles again, the package's pictures of 2026-12-25): the paving's own occlusion and a stone's specular where the paving is, once in the graph"""
    U = unreal; MP = U.MaterialProperty; m = U.load_asset(path); done = []
    for prop, pin in ((MP.MP_AMBIENT_OCCLUSION, "R"), (MP.MP_SPECULAR, None)):
        was = MEL.get_material_property_input_node(m, prop)
        if was is None or str(was.get_editor_property("desc")).startswith("Paving31"): continue
        out = MEL.get_material_property_input_node_output_name(m, prop); y = 2500 if pin else 2700
        l = node(m, U.MaterialExpressionLinearInterpolate, -150, y, desc="Paving31 " + ("occlusion" if pin else "specular")); vc = node(m, U.MaterialExpressionVertexColor, -900, y + 100)
        if pin:
            q = node(m, U.MaterialExpressionTextureSampleParameter2D, -1000, y, parameter_name="PavingORM", texture=U.load_asset(f"{ROOT}/Tex/T31_{t}_ORM"), sampler_type=U.MaterialSamplerType.SAMPLERTYPE_MASKS, sampler_source=U.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
            wp = node(m, U.MaterialExpressionWorldPosition, -1500, y); xy = node(m, U.MaterialExpressionComponentMask, -1350, y, r=True, g=True, b=False); ts = node(m, U.MaterialExpressionScalarParameter, -1350, y + 100, parameter_name="PavingTile", default_value=tile_of(m)); uv = node(m, U.MaterialExpressionDivide, -1200, y)
            ok = [MEL.connect_material_expressions(wp, "", xy, ""), MEL.connect_material_expressions(xy, "", uv, "A"), MEL.connect_material_expressions(ts, "", uv, "B"), MEL.connect_material_expressions(uv, "", q, "UVs"), MEL.connect_material_expressions(q, pin, l, "B")]
        else: ok = [MEL.connect_material_expressions(node(m, U.MaterialExpressionConstant, -350, y, r=0.4), "", l, "B")]
        ok += [MEL.connect_material_expressions(was, out, l, "A"), MEL.connect_material_expressions(vc, "G", l, "Alpha"), MEL.connect_material_property(l, "", prop)]
        assert all(ok), ("not joined", prop, ok); done.append(str(prop))
    if done: MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    left = [str(p).split(".")[-1] for p in (MP.MP_METALLIC, MP.MP_EMISSIVE_COLOR, MP.MP_WORLD_POSITION_OFFSET, MP.MP_PIXEL_DEPTH_OFFSET, MP.MP_DISPLACEMENT, MP.MP_OPACITY_MASK) if hasattr(MP, "MP_DISPLACEMENT") and MEL.get_material_property_input_node(m, p) is not None]
    P(m.get_name(), "the paving's own", done or "already", "; other inputs of the ground's", left)


def tile_of(m):
    return float(MEL.get_material_default_scalar_parameter_value(m, "PavingTile"))


def soil(path, d):
    """the ground under the paving turned toward its own grey and tinted (a forge city's ash in place of the grass's green): once in the graph, its
    numbers set each run"""
    U = unreal; MP = U.MaterialProperty; m = U.load_asset(path); names_ = {str(x) for x in MEL.get_vector_parameter_names(m)}
    if "SoilTint" not in names_:
        l = MEL.get_material_property_input_node(m, MP.MP_BASE_COLOR); was = next(iter(MEL.get_inputs_for_material_expression(m, l))); assert isinstance(l, U.MaterialExpressionLinearInterpolate) and was, ("not the paving's lerp", l)
        out = MEL.get_input_node_output_name_for_material_expression(l, was); s = node(m, U.MaterialExpressionDesaturation, -480, 1400); k = node(m, U.MaterialExpressionScalarParameter, -650, 1450, parameter_name="SoilGrey", default_value=float(d["grey"]))
        mu = node(m, U.MaterialExpressionMultiply, -320, 1400); v = node(m, U.MaterialExpressionVectorParameter, -650, 1520, parameter_name="SoilTint", default_value=U.LinearColor(*d["tint"], 1.0))
        a = [MEL.connect_material_expressions(was, out, s, ""), MEL.connect_material_expressions(k, "", s, "Fraction"), MEL.connect_material_expressions(s, "", mu, "A"), MEL.connect_material_expressions(v, "", mu, "B"), MEL.connect_material_expressions(mu, "", l, "A")]
        assert all(a), ("the soil not joined", a)
    else:
        for e in MEL.get_material_expressions(m) if hasattr(MEL, "get_material_expressions") else []:
            if isinstance(e, U.MaterialExpressionVectorParameter) and str(e.get_editor_property("parameter_name")) == "SoilTint": e.set_editor_property("default_value", U.LinearColor(*d["tint"], 1.0))
            if isinstance(e, U.MaterialExpressionScalarParameter) and str(e.get_editor_property("parameter_name")) == "SoilGrey": e.set_editor_property("default_value", float(d["grey"]))
    MEL.recompile_material(m); eal.save_loaded_asset(m, False); P("soil", m.get_name(), d)


def generator():
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not w or not w.get_path_name().startswith(MAP + "."): unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP)
    return next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def write(J, pcs, F, D, S, G=(), K=()):
    g = generator(); allp = g.get_editor_property("pieces"); pre = J["prefix"]
    if pcs is not None:
        gone = [k for k in allp.keys() if str(k).startswith(pre) and str(k) not in pcs]
        for k in gone: allp.pop(k)
        for k, v in pcs.items(): allp[unreal.Name(k)] = v
        g.set_editor_property("pieces", allp)
        have = {str(k) for k in allp.keys()}
        for o in D + S:
            for n in o.pieces: assert str(n) in have, ("a piece that is not there", str(n))
        for o in S:
            for p in o.parts: assert str(p.piece) == "None" or str(p.piece) in have, ("a part that is not there", str(p.piece))
    for prop, mine in (("city_facing31", F), ("city_dress31", D), ("city_sets31", S), ("city_ground31", list(G)), ("city_sky31", list(K))): g.set_editor_property(prop, [o for o in g.get_editor_property(prop) if o.plan != J["plan"]] + mine)
    g.modify(); ok = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level(); P(J["kit"], "pieces", len(pcs or {}), "facings", len(F), "dress", len(D), "sets", len(S), "saved", ok); g = None


def city(name, only=None):
    J = json.load(open(os.path.join(ART, f"city_{name}31.json"), encoding="utf-8")); src = os.path.join(ART, *J["dir"].split("/")); dest = f"{ROOT}/{J['kit'].capitalize()}"; done = {}; pcs = {}
    for k, d in J["pieces"].items():
        assert k.startswith(J["prefix"]), ("a piece out of the city's prefix", k); n = d["mesh"]
        if n not in done: done[n] = unreal.load_asset(f"{dest}/SM_{n}") if only and n not in only and eal.does_asset_exist(f"{dest}/SM_{n}") else mesh_import(src, dest, n, d.get("collision", True), k in {q["piece"] for q in J.get("sky", [])})
        m = done[n]; b = m.get_bounding_box(); p = unreal.RDPiece(); p.mesh = m; p.collision = bool(d.get("collision", True)); s = d.get("scale", 1.0); r = d.get("rot", [0, 0, 0])
        p.adjust = unreal.Transform(location=V(d.get("at", [0, 0, 0])), rotation=unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2]), scale=unreal.Vector(s, s, s)); p.size = (b.max - b.min) * s
        if d.get("cull"): p.cull_distance = float(d["cull"])
        pcs[k] = p
    F, D, S = tables(J); write(J, pcs, F, D, S, ground(J) if J.get("ground") else (), sky(J))


def city_off(name):
    J = json.load(open(os.path.join(ART, f"city_{name}31.json"), encoding="utf-8")); write(J, {}, [], [], [])


def module(n):
    """a module beside this file, read anew (the editor's Python keeps the first)"""
    import importlib
    if HERE not in sys.path: sys.path.insert(0, HERE)
    return importlib.reload(importlib.import_module(n))


args = sys.argv[1:]; opts = dict(a.split("=", 1) for a in args if "=" in a); parts = [q for a in args if "=" not in a for q in a.split(",") if q]
if not parts: raise SystemExit(__doc__)
i = 0
while i < len(parts):
    q = parts[i]; i += 1
    if q == "textures": ids = [x for x in parts[i:] if x in TEX]; i += len(ids); part_textures(ids or None)
    elif q in ("holy", "forge", "port", "mage"): city(q, set(opts["only"].split("+")) if opts.get("only") else None)
    elif q.endswith("_off") and q[:-4] in ("holy", "forge", "port", "mage"): city_off(q[:-4])
    elif q == "paving":
        for c in ("holy", "forge", "port", "mage"):
            J = json.load(open(os.path.join(ART, f"city_{c}31.json"), encoding="utf-8")); o = ground(J) if J.get("ground") else None; P(c, "paving", o and o[0].material.get_name())
    elif q == "goods": m = module("goods31"); print("\n".join(str(x) for x in (m.part_goods_icons(opts["icons"]) if opts.get("icons") else m.part_goods()) or [])); m = None
    elif q in ("clankers", "creatures"): m = module("walkers31"); getattr(m, "part_" + q)(); m = None
    else: raise SystemExit(("no such part", q))
del TEX
gc.collect()