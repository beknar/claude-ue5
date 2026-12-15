"""The user's list of 2026-12-14 (docs/improvements28.txt; its plan docs/improvements28_plan.md, a PR a piece; C++ RD/RDList28*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  layers     (PR 2) the scatter's local rules of SourceArt/wilderness/layers28.json on the generator's WildBiomes, each biome's own copy
             of an entry (FRDWildFoliage.Layer28: density by noise, height and slope bands, scale and colour by noise, a cull of its own,
             the tall grasses' far form), through wild_layers28.py, then the level saved. 887 data puts them too; run this after
             887 data, 920 meadows and 926 scenery (the order of the plan: 887 data, 920 meadows, 926 scenery, 977, 944 nanite_wild,
             869), so the entries they add are ruled as well. Every key must name an entry. In play rd.WildLayers28 0 ignores them
             (and the scatter's hash is the entry's index again: the wilds as before the list); its test is 888 layers28 -Light.
             (PR 3) The same json's neighbourhood rules too (hollows and rises, water, trees, paths, a least distance, the edges of
             fields: RDList28a.cpp, decided over a margin round each chunk); their test is 888 layers28b -Light
  trails     (PR 5) the trails' worn earth: /Game/RandomDungeon/Wild/M_RD_WildTrail28 (masked: a dirt texture chosen by name from
             TRAIL_TEX, the first that exists (a path's or a dirt ground's, laid by the world's position every 3 m), its hue drawn toward
             the dirt's own from the ground's vertex colour the ribbon copies, its opacity a screen-door dither of the vertex alpha (the
             trail's ends faded), its edges (UV0's U, -1 to 1 across) ragged by a noise and the whole faded out from 100 to 125 m), put on
             the generator's WildTrailMaterial28 and the level saved. The trails themselves are the world's (RDList28c.cpp); their path
             rules are layers28.json's (run `layers` too). Its test is 888 trails28 -Light
  decals     (PR 7) the wilds' decals of the same json's "decal_looks" and "decals" through wild_decals28.py: each look's material (a
             pack's own deferred decal when it is one and compiles, else ours, M_W28_<look> under /Game/RandomDungeon/Wild28/Decals,
             else list 26's), the kinds (placement, biomes, density, size) on the generator's WildDecals28, then the level saved. Add
             "rebuild" (977 decals rebuild) to make our materials again. Assets only; no 869. In play rd.WildDecals28 0 lays none
             (RDList28e.cpp); its test is 888 decals28 -Light
Args: [parts] [rebuild] e.g.  python ue_exec.py 977_improvements28.py layers,trails,decals"""
import os, sys, gc
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_layers28, wild_decals28
importlib.reload(wild_layers28)          # (ue_exec keeps a module imported between runs)
importlib.reload(wild_decals28)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
D = "/Game/RandomDungeon/Wild"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "layers").split(",") if p.strip()]
REBUILD = len(sys.argv) > 2 and sys.argv[2] == "rebuild"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def layers():
    g = generator()
    n = wild_layers28.apply(g, wild_layers28.load()["rules"], REPORT, strict=True)
    g.modify(); les.save_current_level()
    # (read from the level as saved: the rules per biome)
    by = {}
    for B in g.get_editor_property("wild_biomes"):
        k = sum(1 for F in B.get_editor_property("foliage") if wild_layers28.layer_any(F.get_editor_property("layer28")))
        if k: by[B.get_editor_property("name")] = k
    nb = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if wild_layers28.layer_neigh(F.get_editor_property("layer28")))
    REPORT.append(f"layers: {n} entries ruled ({nb} with a neighbourhood rule), by biome {by}")


# (PR 5: the trails' dirt, the first of these that exists: a path's own texture first, then the packs' dirt grounds; base colour, normal)
TRAIL_TEX = [
    ("/Game/Medieval_Lake_Village/Textures/T_SidePath01_BC", "/Game/Medieval_Lake_Village/Textures/T_SidePath01_N"),
    ("/Game/BefourStudios/RiversideEuropeanVillage/Textures/Tile/GroundDirt/T_GroundDirt_BC", "/Game/BefourStudios/RiversideEuropeanVillage/Textures/Tile/GroundDirt/T_GroundDirt_N"),
    ("/Game/CastleofEternalMist/Textures/Tile/Land/T_Ground_Soil_BaseColor", "/Game/CastleofEternalMist/Textures/Tile/Land/T_Ground_Soil_Normal"),
    ("/Game/PureNature_Meadows/Textures/Surfaces/T_Mud01_a", "/Game/PureNature_Meadows/Textures/Surfaces/T_Mud01_n"),
    ("/Game/Hive_Sherwood/Textures/T_Mud_BC", "/Game/Hive_Sherwood/Textures/T_Mud_N"),
]
# (the opacity: the vertex alpha (the trail's ends) times its edges (U across, ragged by N) times the distance's fade, as a screen-door
# dither moved each frame so the temporal upscaler blends it; 962's dither, which DitherTemporalAA could not replace)
TRAIL_HLSL = """float e = 1.0 - smoothstep(0.30 + 0.35 * N, 1.0, abs(U));
float f = saturate(A) * e * (1.0 - smoothstep(10000.0, 12500.0, Dp));
float2 p = floor(Parameters.SvPosition.xy) + TEMPORAL;
float n = frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453);
return f > n ? 1.0 : -1.0;"""


def sampler_type(t):
    comp = t.get_editor_property("compression_settings"); srgb = t.get_editor_property("srgb")
    if t.get_editor_property("virtual_texture_streaming"):
        if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_NORMAL
        return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if comp in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE if not srgb else unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE
    if comp == unreal.TextureCompressionSettings.TC_MASKS: return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if not srgb else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR


def trail_material(temporal=True):
    """M_RD_WildTrail28 built node by node (cleared and built again in place: a deleted material leaves the slots naming it empty)"""
    if not eal.does_directory_exist(D): eal.make_directory(D)
    name = "M_RD_WildTrail28"; path = f"{D}/{name}"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = at.create_asset(name, D, unreal.Material, unreal.MaterialFactoryNew())
    y = [0]
    def n(cls, x=-600, **props):
        y[0] += 110
        e = MEL.create_material_expression(m, cls, x, y[0])
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    def c(a, ap, b, bp): MEL.connect_material_expressions(a, ap, b, bp)
    def tex(p_, uv, x=-1000, mip=None):
        t_ = unreal.load_asset(p_)
        s = n(unreal.MaterialExpressionTextureSample, x, texture=t_, sampler_type=sampler_type(t_), sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if mip is not None:
            s.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL); s.set_editor_property("const_mip_value", mip)
        c(uv, "", s, "UVs"); return s
    bc, nm = next(((b_, n_) for b_, n_ in TRAIL_TEX if eal.does_asset_exist(b_) and eal.does_asset_exist(n_)), (None, None))
    if not bc: raise RuntimeError("977 trails: none of TRAIL_TEX's textures exists")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", False)
    # (the coordinates from the world's position, a repeat every 3 m: the procedural mesh keeps its UVs at half precision (887's ground))
    wpos = n(unreal.MaterialExpressionWorldPosition, -1700)
    wxy = n(unreal.MaterialExpressionComponentMask, -1600, r=True, g=True, b=False, a=False); c(wpos, "", wxy, "")
    uv = n(unreal.MaterialExpressionDivide, -1500); c(wxy, "", uv, "A"); uv.set_editor_property("const_b", 300.0)
    det = tex(bc, uv); avg = tex(bc, uv, mip=12); nrm = tex(nm, uv)
    # (the detail as brightness against the texture's own average, as the ground's; the hue the dirt's own, drawn a third toward the
    # ground's tint the ribbon copied from the drawn ground's vertices, so a trail is earth of its region)
    w3 = n(unreal.MaterialExpressionConstant3Vector, -900, constant=unreal.LinearColor(0.30, 0.59, 0.11, 1.0))
    lum = n(unreal.MaterialExpressionDotProduct, -800); c(det, "", lum, "A"); c(w3, "", lum, "B")
    lua = n(unreal.MaterialExpressionDotProduct, -800); c(avg, "", lua, "A"); c(w3, "", lua, "B")
    lmx = n(unreal.MaterialExpressionMax, -700); c(lua, "", lmx, "A"); lmx.set_editor_property("const_b", 0.01)
    ratio = n(unreal.MaterialExpressionDivide, -600); c(lum, "", ratio, "A"); c(lmx, "", ratio, "B")
    rcl = n(unreal.MaterialExpressionClamp, -500, min_default=0.4, max_default=1.8); c(ratio, "", rcl, "")
    vc = n(unreal.MaterialExpressionVertexColor, -900)
    tint = n(unreal.MaterialExpressionComponentMask, -800, r=True, g=True, b=True, a=False); c(vc, "", tint, "")
    hue = n(unreal.MaterialExpressionLinearInterpolate, -500, const_alpha=0.7); c(tint, "", hue, "A"); c(avg, "RGB", hue, "B")
    dark = n(unreal.MaterialExpressionMultiply, -400); c(hue, "", dark, "A"); dark.set_editor_property("const_b", 0.82)
    base = n(unreal.MaterialExpressionMultiply, -300); c(dark, "", base, "A"); c(rcl, "", base, "B")
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    flat = n(unreal.MaterialExpressionConstant3Vector, -500, constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    nl_ = n(unreal.MaterialExpressionLinearInterpolate, -300, const_alpha=0.6); c(flat, "", nl_, "A"); c(nrm, "RGB", nl_, "B")
    MEL.connect_material_property(nl_, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(n(unreal.MaterialExpressionConstant, -300, r=0.95), "", unreal.MaterialProperty.MP_ROUGHNESS)
    # (the opacity mask)
    mu = n(unreal.MaterialExpressionMultiply, -1300); c(wxy, "", mu, "A"); mu.set_editor_property("const_b", 1.0 / 450.0)
    mac = tex("/Engine/EngineMaterials/T_Default_MacroVariation", mu, x=-1100)
    uv0 = n(unreal.MaterialExpressionTextureCoordinate, -1100, coordinate_index=0)
    u = n(unreal.MaterialExpressionComponentMask, -1000, r=True, g=False, b=False, a=False); c(uv0, "", u, "")
    # (the vertex colour's first output is its RGB in 5.9: the alpha is its own output "A", a mask of the first fails to compile)
    dp = n(unreal.MaterialExpressionPixelDepth, -800)
    cu = n(unreal.MaterialExpressionCustom, -300)
    cu.set_editor_property("code", TRAIL_HLSL.replace("TEMPORAL", "float2(View.StateFrameIndexMod8 * 7.0, View.StateFrameIndexMod8 * 13.0)" if temporal else "float2(0.0, 0.0)"))
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    ins = []
    for nm_ in ("A", "U", "N", "Dp"):
        ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm_); ins.append(ci)
    cu.set_editor_property("inputs", ins)
    c(vc, "A", cu, "A"); c(u, "", cu, "U"); c(mac, "R", cu, "N"); c(dp, "", cu, "Dp")
    MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    m.set_editor_property("opacity_mask_clip_value", 0.0)
    MEL.recompile_material(m); eal.save_loaded_asset(m)
    st = MEL.get_statistics(m)
    REPORT.append(f"{name}: {bc.split('/')[-1]}, {st.num_pixel_shader_instructions} pixel instructions, {st.num_samplers} samplers, temporal dither {temporal}")
    return m, st.num_pixel_shader_instructions


def trails():
    g = generator()
    m, ni = trail_material(True)
    if ni <= 0:
        # (the frame's index not taken in a custom node: the same dither still each frame)
        REPORT.append("trails: the temporal dither gave 0 instructions; built again without it")
        m, ni = trail_material(False)
    if ni <= 0: raise RuntimeError("977 trails: M_RD_WildTrail28 compiled to 0 instructions (see the log)")
    g.set_editor_property("wild_trail_material28", m)
    g.modify(); les.save_current_level()
    got = g.get_editor_property("wild_trail_material28")
    if not got or got.get_path_name() != m.get_path_name(): raise RuntimeError("977 trails: WildTrailMaterial28 read back other than set")
    REPORT.append(f"trails: WildTrailMaterial28 {got.get_path_name()}")


def decals():
    g = generator()
    n = wild_decals28.apply(g, REPORT, rebuild=REBUILD)
    g.modify(); les.save_current_level()
    # (read from the level as saved: each kind's material and placement)
    REPORT.append("decals: saved: " + ", ".join(f"{d.get_editor_property('name')}={d.get_editor_property('at')}:{'yes' if d.get_editor_property('material') else 'NO MATERIAL'}"
                                         for d in g.get_editor_property("wild_decals28")) + f" ({n})")


for part in PARTS:
    if part == "layers": layers()
    elif part == "trails": trails()
    elif part == "decals": decals()
    else: raise RuntimeError(f"977: unknown part {part!r}")

print("977 " + " | ".join(REPORT))
del les, ues, eas, eal, MEL, at
gc.collect()
