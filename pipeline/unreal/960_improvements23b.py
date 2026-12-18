"""The user's list of 2026-12-03b (docs/improvements23_plan.md): its stage for PR 5 (the shimmer), by part.

    960_improvements23b.py shimmer   "in heaven, the asphalt shines and shimmers" and "many textures on the outside of buildings in heaven
        shimmer or move back and forth": heaven_kit.py's M_HV_Surface22 made again in place (its graph rebuilt in the same asset: every
        instance keeps it as its parent; nothing the level uses is deleted) with
          - the textures laid by the world's position less MPC_HV23's Origin (made here; the game sets it to the town's place rounded to
            156 m, RD/RDList23e.cpp, rd.HvOrigin23: Heaven stands about 110 km out),
          - RoughMin, a floor under the packed map's roughness; Specular; NormalStrength (the texture's normal toward the face's own);
        the asphalt's normal copied as T_HV_AsphaltN23 with plain mips (the pack's is mipped with Sharpen4), MI_HV_Asphalt on it with
        RoughMin 0.75, Specular 0.25 and NormalStrength 0.5 (heaven_kit's NORMAL23, ROUGHMIN22, SPEC23, NSTR23), every instance of heaven_kit set again (as 957 surfaces), and MI_HV_Asphalt23Old,
        the asphalt as it was (the pack's normal, RoughMin 0, Specular 0.5, NormalStrength 1), which the game puts on the asphalt's pieces under rd.HvAsphalt23 0 (a test's
        comparison). Saves the assets only: no level is opened or saved. Run on the editor with any level open (play stopped); then 869
        is not needed (no new mesh on a level).
    960_improvements23b.py surfaces   PR 7 on brokenspire, "in heaven, all of the floors and walls are a single color with no texturing, and they
        are too reflective and somewhat blinding" (C++ RD/RDList23i.cpp, rd.Surfaces23): instances of M_HV_Surface22 (laid by PR 5's coordinate)
        under /Game/RandomDungeon/Heaven/Surfaces23: eleven floors (off-white, grey and beige tiles; grey, beige and taupe carpet; light and
        natural wood; terrazzo; dark tiles; concrete), four wall paints (white, off-white, light grey, greige) and the ceiling's acoustic tiles,
        each from the packs' tileable sets (the first of a surface's candidates whose textures are of the kinds the master's samplers take, or
        differ only by colour / linear colour / masks: then copies of our own under Surfaces23/Tex with the master's compression and sRGB, the
        pack's textures untouched; the mean colour is not read unless RD_TEX_EXPORT23 is set: a mid-grey assumed, the tint 1.2 at most), its
        tint the colour wanted over the base texture's mean colour (read from the texture exported as a TGA to the scratch folder; 0.5 assumed
        where it could not be read, and said so), every base colour 0.7 or less, a roughness floor (RoughMin) of 0.6 to 0.9; MI_HV_LightPanel23,
        the lit face at a glow of 1.5 (MI_HV_LightPanel keeps its 6 for the street lamps); copies of the ceiling panel's, ceiling light's and desk
        lamp's meshes with their lit face in it (SM_..._Dim23). The pieces on brokenspire's generator: Heaven.Floor23.<surface> (Modern.Floor's
        piece copied: its mesh with the surface as its material, scaled 300/302 across so that neighbouring floors of two rooms never overlap),
        Heaven.Lining23.<paint> and Heaven.Ceil23 (the engine's cube stood on z 0, no collision), Heaven.Wall23.<paint> (Heaven.Wall23 copied in
        the paint: 959 pieces first), Heaven.CeilingPanel20.Dim23, Heaven.Chandelier.Dim23, Heaven.Candles.Dim23. Opens brokenspire and saves it
        (run with the editor on any level, play stopped); then 869 (the new meshes' materials' usage).
Args: parts, comma separated."""
import os, sys, importlib
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []


# ================================================================================================ shimmer
def asphalt_normal():
    """T_HV_AsphaltN23: the pack's asphalt normal copied, its mips plain (simple average) instead of sharpened"""
    src = hk.SURF22["asphalt"][1]; dst = hk.NORMAL23["asphalt"]
    s = unreal.load_asset(src); assert s, ("no texture", src)
    REPORT.append(f"shimmer: the pack's asphalt normal {s.get_name()}: mips {s.get_editor_property('mip_gen_settings')}, group {s.get_editor_property('lod_group')}")
    if not eal.does_asset_exist(dst): eal.duplicate_asset(src, dst)
    t = unreal.load_asset(dst); assert t, ("no copy", dst)
    t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    eal.save_loaded_asset(t, only_if_is_dirty=False)
    REPORT.append(f"shimmer: {t.get_name()} mips {t.get_editor_property('mip_gen_settings')}")


def shimmer():
    mpc = hk.origin_mpc()
    REPORT.append(f"shimmer: MPC_HV23 {[str(v.get_editor_property('parameter_name')) for v in mpc.get_editor_property('vector_parameters')]}")
    asphalt_normal()
    m22 = hk.master22(rebuild=True)
    st = MEL.get_statistics(m22)
    sc = [str(n) for n in MEL.get_scalar_parameter_names(m22)]
    REPORT.append(f"shimmer: M_HV_Surface22 rebuilt: {st.num_pixel_shader_instructions} pixel instructions, {st.num_samplers} samplers, scalars {sc}")
    # (a material that fails to compile reports no instructions: editor-pitfalls.md)
    assert st.num_pixel_shader_instructions > 0, "M_HV_Surface22 did not compile"
    assert all(k in sc for k in ("RoughMin", "TileCm", "Specular", "NormalStrength")), sc
    mats = hk.materials()
    a = mats["asphalt"]
    tv = {str(t.parameter_info.name): (t.parameter_value.get_name() if t.parameter_value else None) for t in a.get_editor_property("texture_parameter_values")}
    sv = {str(t.parameter_info.name): round(t.parameter_value, 3) for t in a.get_editor_property("scalar_parameter_values")}
    REPORT.append(f"shimmer: {a.get_name()} {tv} {sv}")
    assert tv.get("Normal") == "T_HV_AsphaltN23" and abs(sv.get("RoughMin", 0) - 0.75) < 1e-3, (tv, sv)
    assert abs(sv.get("Specular", 0.5) - hk.SPEC23["asphalt"]) < 1e-3 and abs(sv.get("NormalStrength", 1.0) - hk.NSTR23["asphalt"]) < 1e-3, sv
    # (the asphalt as it was, for rd.HvAsphalt23 0)
    old = hk.HV + "/MI_HV_Asphalt23Old"
    if not eal.does_asset_exist(old): AT.create_asset("MI_HV_Asphalt23Old", hk.HV, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    o = unreal.load_asset(old)
    hk.surface22(o, "asphalt", old23=True)
    MEL.set_material_instance_scalar_parameter_value(o, "Glow", 0.0)
    MEL.update_material_instance(o); eal.save_loaded_asset(o, only_if_is_dirty=False)
    tv = {str(t.parameter_info.name): (t.parameter_value.get_name() if t.parameter_value else None) for t in o.get_editor_property("texture_parameter_values")}
    REPORT.append(f"shimmer: {o.get_name()} {tv}")
    del mats, a, o, m22, mpc


# ================================================================================================ PR 7: surfaces
MAP = "/Game/RandomDungeon/Maps/brokenspire"
S23 = hk.HV + "/Surfaces23"
SZ = "/Game/SilentZonePack/Assets/T/"
OE = "/Game/Office_Environment/Textures/Tileable/"
def _sz_floor(v): return (SZ + f"T_FloorTile_v{v}_BaseColor", SZ + f"T_FloorTile_v{v}_Normal", SZ + f"T_FloorTile_v{v}_OcculusionRoughnessMetallic")
CARPET = ("/Game/UndergroundBunker/Textures/T_Carpet_BC", "/Game/UndergroundBunker/Textures/T_Carpet_N", "/Game/UndergroundBunker/Textures/T_Carpet_ORM")
AH = "/Game/AmericanSuburbanHouseEnvironment/Content/AmericanHouse/Textures/"
VARNISHED = (AH + "Wood_Planks/T_varnished_wood_BC", AH + "Wood_Planks/T_varnished_wood_N", AH + "Wood_Planks/T_varnished_wood_f_ORM")
HERRINGBONE = (AH + "Wood/T_double_herringbone_wood_parquet_BC", AH + "Wood/T_double_herringbone_wood_parquet_N", AH + "Wood/T_double_herringbone_wood_parquet_ORM")
PLANKS = (OE + "MT00603-Wood/T_MT00603-Wood_Planks_basecolor", OE + "MT00603-Wood/T_MT00603-Wood_Planks_normal", OE + "MT00603-Wood/T_MT00603_Wood_Planks_ORME")
BROWN = (OE + "MT00026-Clean_Brown_Wood/T_MT00026-Clean_Brown_Wood_BaseColor", OE + "MT00026-Clean_Brown_Wood/T_MT00026-Clean_Brown_Wood_Normal",
         OE + "MT00026-Clean_Brown_Wood/T_MT00026-Clean_Brown_Wood_ORME")
TERRAZZO = (OE + "Terrazo/T_Terazzo_Floor_V3_basecolor", OE + "Terrazo/T_Terazzo_Floor_V3_normal", OE + "Terrazo/T_Terrazzo_Floor_ORM")
def _conc(v): return (SZ + f"T_Concreate_floor_variation{v}_BaseColor", SZ + f"T_Concreate_floor_variation{v}_Normal", SZ + f"T_Concreate_floor_variation{v}_OcclusionRoughnessMetallic")
PLASTER = (OE + "MT00345-Plaster/T_MT00221-Plaster_Clean_Albedo", OE + "MT00345-Plaster/T_MT00221-Plaster_Clean_Normal", OE + "MT00345-Plaster/T_MT00221-Plaster_Clean_ORME")
def _paint(v): return (SZ + f"T_Wall_Paint_v{v}_BaseColor", SZ + f"T_Wall_Paint_v{v}_Normal", SZ + f"T_Wall_Paint_v{v}_OcculusionRoughnessMetallic")
CEILT = (OE + "MT00025-Office_Ceiling_Tiles/Variation_02/T_MT00025-Office_Ceiling_Tiles_V2_basecolor", OE + "MT00025-Office_Ceiling_Tiles/Variation_02/T_MT00025-Office_Ceiling_Tiles_V2_normal",
         OE + "MT00025-Office_Ceiling_Tiles/Variation_02/T_MT00025-Office_Ceiling_Tiles_V2_ORME")
# (each surface: its candidate texture sets (base, normal, packed), its tile in cm, the mean linear base colour wanted (0.7 or less), its roughness
# floor. The names are RD/RDList23i.cpp's: change one, change the other)
FLOORS23 = {"TileWhite": ([_sz_floor(1), _sz_floor(2), _sz_floor(3), _sz_floor(4)], 160.0, (0.60, 0.58, 0.54), 0.6),
            "TileGrey": ([_sz_floor(2), _sz_floor(1), _sz_floor(3), _sz_floor(4)], 160.0, (0.34, 0.34, 0.35), 0.6),
            "TileBeige": ([_sz_floor(3), _sz_floor(1), _sz_floor(2), _sz_floor(4)], 160.0, (0.50, 0.42, 0.32), 0.6),
            "CarpetGrey": ([CARPET], 150.0, (0.22, 0.22, 0.23), 0.9),
            "CarpetBeige": ([CARPET], 150.0, (0.40, 0.34, 0.26), 0.9),
            "CarpetTaupe": ([CARPET], 150.0, (0.30, 0.26, 0.23), 0.9),
            # (round f23: the light planks read 214 of 255 under the fixed exposure, 15 under the old white floor, washed out (grain 0.004, the
            # tiles 0.037 at 197): both woods a step darker, toward oak and walnut)
            # (round g23: Office_Environment's planks (MT00603) read a grain of 0.006 to 0.009 in the home, the shop's tiles 0.040 and the office's
            # carpet 0.037 in the same round and light: a pale, low-contrast texture. The suburban house pack's varnished floor planks and its
            # herringbone parquet first)
            "WoodLight": ([VARNISHED, PLANKS, BROWN], 200.0, (0.38, 0.27, 0.16), 0.65),
            "WoodNatural": ([HERRINGBONE, BROWN, PLANKS], 160.0, (0.24, 0.15, 0.08), 0.65),
            "Terrazzo": ([TERRAZZO, _sz_floor(1)], 200.0, (0.55, 0.53, 0.50), 0.6),
            "TileDark": ([_sz_floor(4), _sz_floor(2), _sz_floor(1)], 120.0, (0.10, 0.10, 0.11), 0.6),
            "Concrete": ([_conc("A"), _conc("B")], 300.0, (0.33, 0.33, 0.32), 0.8)}
PAINTS23 = {"White": ([PLASTER, _paint(2), _paint(1)], 250.0, (0.68, 0.68, 0.66), 0.85),
            "OffWhite": ([PLASTER, _paint(2), _paint(1)], 250.0, (0.65, 0.62, 0.55), 0.85),
            "LightGrey": ([PLASTER, _paint(2), _paint(1)], 250.0, (0.52, 0.53, 0.54), 0.85),
            "Greige": ([PLASTER, _paint(2), _paint(1)], 250.0, (0.55, 0.51, 0.44), 0.85)}
CEIL23 = ([CEILT, _paint(2)], 120.0, (0.62, 0.62, 0.60), 0.9)
DIM23 = {"Heaven.CeilingPanel20": 1.5, "Heaven.Chandelier": 1.5, "Heaven.Candles": 1.5}
LIN = [((c / 255.0) / 12.92) if c <= 10 else (((c / 255.0) + 0.055) / 1.055) ** 2.4 for c in range(256)]
TEXDIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "960_tex23")


def tga_mean(path, srgb=True):
    """the mean linear colour of an uncompressed 24 / 32-bit TGA (about 20000 pixels on a grid), None for any other"""
    d = open(path, "rb").read()
    if len(d) < 18: return None
    idl, cmt, itype = d[0], d[1], d[2]
    w = d[12] | (d[13] << 8); h = d[14] | (d[15] << 8); bpp = d[16]
    if itype != 2 or bpp not in (24, 32) or w == 0 or h == 0: return None
    off = 18 + idl + ((d[5] | (d[6] << 8)) * ((d[7] + 7) // 8) if cmt else 0)
    bp = bpp // 8
    if len(d) < off + w * h * bp: return None
    step = max(1, int((w * h / 20000.0) ** 0.5))
    lut = LIN if srgb else [c / 255.0 for c in range(256)]
    s = [0.0, 0.0, 0.0]; n = 0
    for y in range(0, h, step):
        row = off + y * w * bp
        for x in range(0, w, step):
            i = row + x * bp
            s[0] += lut[d[i + 2]]; s[1] += lut[d[i + 1]]; s[2] += lut[d[i]]; n += 1
    return tuple(v / n for v in s)


def tex_mean(tex):
    """a texture's mean linear colour, read from it exported as a TGA (TextureExporterTGA) to Saved/960_tex23; None where it could not be"""
    # (no export: TextureExporterTGA asserts on a texture whose source format it does not take (SupportsTexture) and takes the editor down,
    # as it did on T_FloorTile_v1_BaseColor: the mean is assumed, and the tints are judged in interior23's pictures)
    if not os.environ.get('RD_TEX_EXPORT23'): return None
    os.makedirs(TEXDIR, exist_ok=True)
    out = os.path.join(TEXDIR, tex.get_name() + ".tga")
    try:
        if os.path.exists(out): os.remove(out)
        t = unreal.AssetExportTask()
        t.set_editor_property("object", tex); t.set_editor_property("filename", out); t.set_editor_property("automated", True)
        t.set_editor_property("prompt", False); t.set_editor_property("replace_identical", True)
        try: t.set_editor_property("exporter", unreal.TextureExporterTGA())
        except Exception: pass
        if not unreal.Exporter.run_asset_export_task(t) or not os.path.exists(out): return None
        return tga_mean(out, bool(tex.get_editor_property("srgb")))
    except Exception as e:
        REPORT.append(f"surfaces: {tex.get_name()} not read ({e})")
        return None


def tex_kinds(paths):
    """the sampler kind each of a texture set's three textures needs (from its compression and sRGB: a texture parameter's sampler is fixed by
    the master's default, and a texture of another kind fails the instance's shader), None where one is missing"""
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


# (the kinds a copy of our own can be made into: compression and sRGB)
KIND_FIX23 = {"color": ("TC_DEFAULT", True), "linearcolor": ("TC_DEFAULT", False), "masks": ("TC_MASKS", False)}


def kind_copy23(path, have, want):
    """a pack texture copied under Surfaces23/Tex as <name>_<kind>23 with the compression and sRGB of the kind the master's sampler takes (never
    the pack's own asset), its kind asserted"""
    src = unreal.load_asset(path); assert src, ("no texture", path)
    nm = f"{src.get_name()}_{want}23"; cp = f"{S23}/Tex/{nm}"
    if not eal.does_asset_exist(cp): AT.duplicate_asset(nm, f"{S23}/Tex", src)
    t_ = unreal.load_asset(cp); assert t_, ("no copy", cp)
    comp, srgb = KIND_FIX23[want]
    t_.set_editor_property("compression_settings", getattr(unreal.TextureCompressionSettings, comp))
    t_.set_editor_property("srgb", srgb)
    eal.save_loaded_asset(t_, only_if_is_dirty=False)
    got = tex_kinds((cp,))
    assert got == [want], (cp, got, want)
    REPORT.append(f"surfaces: {src.get_name()} ({have}) copied as {nm} ({want})")
    return cp


def surface23(name, spec, ref):
    """an instance of M_HV_Surface22 under Surfaces23: the first candidate set whose textures are of the reference's kinds, its tint the colour
    wanted over the base's mean, its tile and roughness floor; (instance, report line)"""
    cands, tile, want, rmin = spec
    pick = None; why = []
    for c in cands:
        k = tex_kinds(c)
        if k is None: why.append(f"{c[0].split('/')[-1]} missing"); continue
        # (a texture whose sampler kind differs from the master's only by colour / linear colour / masks: a copy of our own under
        # Surfaces23/Tex with the master's compression and sRGB (the pack's texture untouched); a normal map must be one already)
        if any(a != b and not (a in KIND_FIX23 and b in KIND_FIX23) for a, b in zip(k, ref)):
            why.append(f"{c[0].split('/')[-1]} kinds {k} (the master's {ref})"); continue
        c = tuple(kind_copy23(p_, a, b) if a != b else p_ for p_, a, b in zip(c, k, ref))
        k2 = tex_kinds(c)
        assert k2 == ref, (name, c, k2, ref)
        pick = c; break
    assert pick, f"960 surfaces: no texture set for {name}: {why}"
    base = unreal.load_asset(pick[0])
    mean = tex_mean(base)
    measured = mean is not None
    if not measured: mean = (0.5, 0.5, 0.5)
    tint = tuple(min(4.0, w / max(m, 0.02)) for w, m in zip(want, mean))
    if not measured:
        # (the mean not read (no export: it took the editor down): a mid-grey texture assumed; the tint held to 1.2 at most, scaled as a whole so its
        # hue stays, so that a texture lighter than mid-grey is not made glaring by it. interior23 judges the pictures)
        k_ = 1.2 / max(max(tint), 1.2)
        tint = tuple(x * k_ for x in tint)
    path = f"{S23}/MI_HV23_{name}"
    if not eal.does_asset_exist(path): AT.create_asset(f"MI_HV23_{name}", S23, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    m = unreal.load_asset(path)
    MEL.set_material_instance_parent(m, hk.master22())
    for nm, p in (("Base", pick[0]), ("Normal", pick[1]), ("Packed", pick[2])):
        MEL.set_material_instance_texture_parameter_value(m, nm, unreal.load_asset(p))
    MEL.set_material_instance_scalar_parameter_value(m, "TileCm", tile)
    MEL.set_material_instance_vector_parameter_value(m, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(m, "MetalB", 0.0)
    MEL.set_material_instance_scalar_parameter_value(m, "RoughMin", rmin)
    MEL.set_material_instance_scalar_parameter_value(m, "Glow", 0.0)
    MEL.update_material_instance(m); eal.save_loaded_asset(m, only_if_is_dirty=False)
    # (read back: set_..._value returns False when the value is there already (kethrys.md): read the instance's own values)
    sv = {str(t.parameter_info.name): round(t.parameter_value, 3) for t in m.get_editor_property("scalar_parameter_values")}
    tv = {str(t.parameter_info.name): (t.parameter_value.get_name() if t.parameter_value else None) for t in m.get_editor_property("texture_parameter_values")}
    assert abs(sv.get("RoughMin", -1) - rmin) < 1e-3 and abs(sv.get("TileCm", -1) - tile) < 1e-3 and tv.get("Base") == base.get_name(), (name, sv, tv)
    out = tuple(round(mm * tt, 3) for mm, tt in zip(mean, tint))
    assert max(out) <= 0.7 + 1e-3, (name, out)
    line = (f"{name}: {base.get_name()} (mean {tuple(round(x, 3) for x in mean)}{'' if measured else ' ASSUMED: not read'}) tint {tuple(round(x, 3) for x in tint)} -> "
            f"base {out}, tile {tile:.0f} cm, roughness >= {rmin}" + (f"; passed over: {why}" if why else ""))
    return m, line


def ceiling_master23():
    """M_HV_Surface23Ceil: M_HV_Surface22 copied (its parameters the same), its normal the face's world normal (VertexNormalWS) instead of the
    world-aligned normal map, compiled; made again each run (no level uses it but through the ceiling's instance)"""
    path = f"{S23}/M_HV_Surface23Ceil"
    if not eal.does_asset_exist(path): eal.duplicate_asset(hk.HV + "/M_HV_Surface22", path)
    m = unreal.load_asset(path); assert m, ("no copy", path)
    vn = MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -450, 150)
    assert MEL.connect_material_property(vn, "", unreal.MaterialProperty.MP_NORMAL), "960 surfaces: the ceiling master's normal not connected"
    MEL.recompile_material(m); eal.save_loaded_asset(m, only_if_is_dirty=False)
    st = MEL.get_statistics(m)
    assert st.num_pixel_shader_instructions > 0, "M_HV_Surface23Ceil did not compile"
    return m


def open_map23():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MAP + "."):
        if "/RandomLevel/Test/rl_scratch" in w.get_path_name():
            try: les.load_level(MAP, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
            except Exception:
                unreal.EditorLoadingAndSavingUtils.new_blank_map(False); les.load_level(MAP)
        else: les.load_level(MAP)
    return les, ues.get_editor_world()


def surfaces():
    if not eal.does_directory_exist(S23): eal.make_directory(S23)
    # (the kinds the master's samplers were made for: the textures of a set that compiles in it (957's painted wall))
    ref = tex_kinds(hk.SURF22["painted"][:3])
    assert ref, "960 surfaces: the painted wall's textures are missing"
    REPORT.append(f"surfaces: the master's texture kinds {ref}")
    mats = {}
    for k, spec in FLOORS23.items():
        mats["Floor23." + k], line = surface23("Floor_" + k, spec, ref); REPORT.append("surfaces: floor " + line)
    for k, spec in PAINTS23.items():
        mats["Paint." + k], line = surface23("Paint_" + k, spec, ref); REPORT.append("surfaces: paint " + line)
    mats["Ceil23"], line = surface23("Ceiling", CEIL23, ref); REPORT.append("surfaces: ceiling " + line)
    # (round g23: the ceiling boards drew black where the old slab's underside was lit white (bs_g23c_interior23_on_home_*: the walls and floors
    # lit, every downward face of M_HV_Surface22 dark): the world-aligned normal of a face looking down points up. The ceiling's instance takes a
    # copy of the master whose normal is the face's own (its texture's colour and roughness kept))
    cm = ceiling_master23()
    MEL.set_material_instance_parent(mats["Ceil23"], cm); MEL.update_material_instance(mats["Ceil23"]); eal.save_loaded_asset(mats["Ceil23"], only_if_is_dirty=False)
    assert mats["Ceil23"].get_editor_property("parent") == cm, "960 surfaces: the ceiling's instance not on M_HV_Surface23Ceil"
    REPORT.append(f"surfaces: the ceiling on {cm.get_name()} (its normal the face's own)")
    # ---- the dimmed lit face, and the lamps' meshes copied with it
    pn = f"{S23}/MI_HV_LightPanel23"
    if not eal.does_asset_exist(pn): AT.create_asset("MI_HV_LightPanel23", S23, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    panel = unreal.load_asset(pn)
    name_, rgb, metal, rough, glow6 = hk.MATS["panel"]
    MEL.set_material_instance_parent(panel, hk.master())
    MEL.set_material_instance_vector_parameter_value(panel, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(panel, "Metallic", metal)
    MEL.set_material_instance_scalar_parameter_value(panel, "Roughness", rough)
    MEL.set_material_instance_scalar_parameter_value(panel, "Glow", 1.5)
    MEL.update_material_instance(panel); eal.save_loaded_asset(panel, only_if_is_dirty=False)
    gv = {str(t.parameter_info.name): round(t.parameter_value, 3) for t in panel.get_editor_property("scalar_parameter_values")}
    assert abs(gv.get("Glow", 0) - 1.5) < 1e-3, gv
    REPORT.append(f"surfaces: MI_HV_LightPanel23 glow {gv.get('Glow')} (MI_HV_LightPanel {glow6})")
    # ---- the pieces
    les, world = open_map23()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    pcs = g.get_editor_property("pieces")
    fl = pcs.get(unreal.Name("Modern.Floor"))
    assert fl and fl.mesh, "960 surfaces: no Modern.Floor on brokenspire (908 first)"
    wall = pcs.get(unreal.Name("Heaven.Wall23"))
    assert wall and wall.mesh, "960 surfaces: no Heaven.Wall23 on brokenspire (959 pieces first)"
    ftext, wtext = fl.export_text(), wall.export_text()
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    made = []
    for k in FLOORS23:
        p = unreal.RDPiece(); p.import_text(ftext)
        p.material = mats["Floor23." + k]
        a = p.adjust
        p.adjust = unreal.Transform(location=a.translation, rotation=a.rotation.rotator(), scale=unreal.Vector(300.0 / 302.0, 300.0 / 302.0, 1.0))
        pcs[unreal.Name(f"Heaven.Floor23.{k}")] = p; made.append(f"Heaven.Floor23.{k}")
    for k in PAINTS23:
        w = unreal.RDPiece(); w.import_text(wtext); w.material = mats["Paint." + k]
        pcs[unreal.Name(f"Heaven.Wall23.{k}")] = w; made.append(f"Heaven.Wall23.{k}")
        l = unreal.RDPiece(); l.mesh = cube; l.material = mats["Paint." + k]
        l.adjust = unreal.Transform(location=unreal.Vector(0, 0, 50), rotation=unreal.Rotator(0, 0, 0), scale=unreal.Vector(1, 1, 1))
        l.size = unreal.Vector(100, 100, 100); l.collision = False
        pcs[unreal.Name(f"Heaven.Lining23.{k}")] = l; made.append(f"Heaven.Lining23.{k}")
    c = unreal.RDPiece(); c.mesh = cube; c.material = mats["Ceil23"]
    c.adjust = unreal.Transform(location=unreal.Vector(0, 0, 50), rotation=unreal.Rotator(0, 0, 0), scale=unreal.Vector(1, 1, 1))
    c.size = unreal.Vector(100, 100, 100); c.collision = False
    pcs[unreal.Name("Heaven.Ceil23")] = c; made.append("Heaven.Ceil23")
    lit = unreal.load_asset(hk.HV + "/" + hk.MATS["panel"][0])
    for k in DIM23:
        src = pcs.get(unreal.Name(k))
        assert src and src.mesh, f"960 surfaces: no {k} on brokenspire (946 first)"
        mp = src.mesh.get_path_name().split(".")[0]
        dp = mp + "_Dim23"
        if not eal.does_asset_exist(dp): eal.duplicate_asset(mp, dp)
        dm = unreal.load_asset(dp); assert dm, ("no copy", dp)
        slots = [i for i in range(len(dm.get_editor_property("static_materials"))) if dm.get_material(i) and dm.get_material(i).get_name() in (lit.get_name(), panel.get_name())]
        assert slots, f"960 surfaces: {dm.get_name()} has no slot in {lit.get_name()}"
        for i in slots: dm.set_material(i, panel)
        eal.save_loaded_asset(dm, only_if_is_dirty=False)
        q = unreal.RDPiece(); q.import_text(src.export_text()); q.mesh = dm
        pcs[unreal.Name(k + ".Dim23")] = q; made.append(k + ".Dim23")
        REPORT.append(f"surfaces: {k}.Dim23 = {dm.get_name()} (slots {slots} in MI_HV_LightPanel23)")
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for k in made:
        q = got.get(unreal.Name(k))
        assert q and q.mesh, f"960 surfaces: {k} not on brokenspire after writing"
    q = got.get(unreal.Name("Heaven.Floor23.TileWhite"))
    assert q.material and abs(q.adjust.scale3d.x - 300.0 / 302.0) < 1e-4 and q.collision == fl.collision, "960 surfaces: Heaven.Floor23.TileWhite read back other than written"
    REPORT.append(f"surfaces: {len(made)} pieces on brokenspire: {', '.join(made)}")
    g.modify(); les.save_current_level()
    del g, pcs, got, mats, panel, lit, cube


def run(parts):
    if "shimmer" in parts: shimmer()
    if "surfaces" in parts: surfaces()
    for l in REPORT: print("960", l)
    unreal.log("960 done: " + " | ".join(REPORT)[:3000])


run([p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p])
import gc; gc.collect()
