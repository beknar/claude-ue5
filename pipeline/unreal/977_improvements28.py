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
  wind       (PR 8) the wind in the trees and tall grasses of SourceArt/wilderness/wind28.json's biomes (the farms, grasslands, plains,
             meadows, savannahs, the pine, boreal, taiga, autumn and aspen forests, the jungles): every tree, every grass or reed 80 cm
             high or more (the short base grass SM_Grass_2 keeps 890's sway) and the jungles' plants 40 cm or more. A material whose base
             reads a pack's own wind collection (Wildlands' and the scanned foliage's MPC_GlobalFoliage_01 through MF_Wind_01, the
             tropical and jungle MPC_Wind) is left as it is and the collection is driven in play from the sky's wind (RDList28f.cpp);
             any other base is copied under /Game/RandomDungeon/Wild/Wind28 (M28W_<base>_<crc>) with its world position offset ours
             (a Custom node on MPC_RD_Wind's Strength x Sway28 along Dir28: bent by the height over the pivot to the 1.5, gusts that
             travel with the wind, the leaves fluttering; on a material-attributes master through a Set Material Attributes node,
             URDWind28::SetAttributesWpo28), its instances copied level by level onto it (<mi>_W28<t|g|p>_<crc>) with the profile's
             numbers. MPC_RD_Wind gets Sway28 and Dir28 beside 890's Strength. Each biome's entry is written back into its list and the
             list into the generator, with WildWindMats28 (every swaying material of the wilds' plants: the components that carry
             one take the WPO distance and the shadow rule) and the packs' collections; the level saved, loaded again and read back.
             The entries' materials before it are kept in SourceArt/wilderness/wind28_before.json for wind_off. Run it after 890 wind
             (MPC_RD_Wind), 887 data, 920 meadows and 926 scenery, then 944 nanite_wild (the moving materials' Nanite bound) and 869.
             `wind,rebuild` takes the copies off (wind_off), deletes the folder and makes them again (a copy is otherwise kept as made:
             a stage never deletes what the level uses). In play rd.WildWind28 scales the sway (0 still), rd.WildWindDist28 the
             distance past which it stands still, rd.WildWindShadow28 the shadows' rule; its test is 888 wind28 -Light
  wind_off   (PR 8) every entry 977 wind changed given its materials back from wind28_before.json, the generator's WildWindMats28 and
             the packs' collections emptied (the copies are left on disk), the level saved
  jungle     (PR 13) the jungle dressed from SourceArt/wilderness/jungle28.json (every asset it names checked first: the stage stops on
             one missing): its entries (the canopy's trees, palms and bamboo, the understorey, ferns and broadleaf plants, vines, ground
             cover, rocks and logs, chosen by jungle_sheet's pictures) built as 887 data builds a biomes.json row and appended to the
             jungles' foliage (FRDWildFoliage.Jungle28 1, its layer in JungleLayer28; the previous run's taken out first, every other
             entry left where it is), PR 4's forest stand-ins marked (Jungle28 2; its _tropical entries stay on both sides); the rocks',
             logs' and trunks' materials copied under /Game/RandomDungeon/Wild/Jungle28 with MF_RD_JungleMoss28 between their base
             colour and roughness and their inputs (moss on the faces turned up, the foot wet: darker and smoother); the rules (density
             by water, slope, paths and trees: the json's "rules", merged into layers28.json's by wild_layers28.load) put again on every
             biome; the jungle's own swarms (FRDWildSwarm.Jungle28 1); the mist's system, the shafts' mesh and material and their
             numbers (JungleMist28, JungleShaftMesh28, JungleShaftMaterial28, JungleFx28); the level saved, loaded again and read back.
             Run it after 887 data (which writes WildBiomes anew, the dressing with it), 890 (which writes WildSwarms anew), 920
             meadows and 926 scenery, and before 977 layers and 977 wind; then 944 nanite_wild and 869. In play rd.Jungle28 0 lays
             PR 4's jungle (RDList28k.cpp); its test is 888 jungle28 -Light, its offline measure RDWildProbe -Jungle28
  jungle_sheet (PR 13) `977 jungle_sheet <dir>`: each of the dressing's and the stand-ins' meshes pictured alone (a SceneCapture2D 5 km
             over the level's origin) into <dir> as <layer>_<mesh>.png, with index.txt; nothing saved
Args: [parts] [rebuild] e.g.  python ue_exec.py 977_improvements28.py layers,trails,decals   |   977_improvements28.py decals rebuild   |   977_improvements28.py wind   |   977_improvements28.py wind_off   |   977_improvements28.py jungle   |   977_improvements28.py jungle_sheet D:/scratch/j28"""
import os, sys, gc, json, zlib
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_layers28, wild_decals28, rd_nanite
importlib.reload(wild_layers28)          # (ue_exec keeps a module imported between runs)
importlib.reload(wild_decals28)
importlib.reload(rd_nanite)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
D = "/Game/RandomDungeon/Wild"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "layers").split(",") if p.strip()]
# (PR 8: `wind,rebuild` a part; PR 7: `decals rebuild` the second argument)
REBUILD = "rebuild" in PARTS or (len(sys.argv) > 2 and sys.argv[2] == "rebuild")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def layers():
    g = generator()
    d = wild_layers28.load()
    n = wild_layers28.apply(g, d["rules"], REPORT, strict=True, optional=d.get("_optional", []))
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


# ================================================================================================ PR 8: the wind
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
WIND_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "wind28.json")
BEFORE_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "wind28_before.json")
WILD = "/Game/RandomDungeon/Wild"
W28 = WILD + "/Wind28"
PLANTS = ("tree", "bush", "grass", "flower", "reed", "crop")
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
PROF_TAG = {"tree": "t", "grass": "g", "plant": "p"}
# (the sway: P the vertex's world position, W its offset from the instance's pivot in the world's axes, T the time, S the wind
# (Strength x Sway28), D the way it blows; a tree (Kind 0) bent by (h / RefH)^1.5 up to 3 x RefH, a grass or plant (Kind 1) by
# saturate(h / RefH)^1.5; the bend leans along the wind and a little across it, eased down by the square of the bend over twice the
# height (the vertex keeps about its distance from the pivot); gust fronts 24 m apart travel downwind at about 6.5 m/s; the leaves
# flutter by their own place; every offset at most MaxO (the materials' Nanite bound is 200 cm))
SWAY_HLSL = r"""float s = max(S, 0.0);
float2 dd = D.xy;
float dl = length(dd);
dd = dl > 0.01 ? dd / dl : float2(1.0, 0.0);
float2 cr = float2(-dd.y, dd.x);
float3 pv = P - W;
float ph = frac(dot(pv.xy, float2(0.000131, 0.000173))) * 6.2832;
float h = max(W.z, 0.0);
float r = h / max(RefH, 1.0);
float wt = Kind > 0.5 ? pow(saturate(r), 1.5) : pow(min(r, 3.0), 1.5);
float gf = 0.5 + 0.5 * sin(dot(pv.xy, dd) * 0.0026 - T * 1.7 + ph * 0.15);
float amp = (1.0 - 0.5 * Gust) + Gust * gf;
float osc = 0.62 + 0.38 * sin(T * Freq + ph);
float b = Bend * s * amp * osc * wt;
float c = Bend * s * amp * wt * 0.22 * sin(T * Freq * 1.37 + ph * 2.0);
float3 o = float3(dd * b + cr * c, 0.0);
o.z = -(b * b + c * c) / (2.0 * max(h, 10.0));
float a = T * (6.0 + 2.0 * Freq) + dot(W, float3(0.013, 0.017, 0.011)) + ph;
float fl = Flutter * s * saturate(r * 2.0) * (0.5 + 0.5 * amp);
o += fl * float3(sin(a), sin(a * 1.31 + 1.0), 0.6 * sin(a * 0.73 + 2.0));
float L = length(o);
o *= L > MaxO ? MaxO / L : 1.0;
return o;"""
PARAMS = (("W28Bend", 0.0), ("W28RefH", 1000.0), ("W28Freq", 1.0), ("W28Gust", 0.5), ("W28Flutter", 0.0), ("W28Kind", 0.0))


def pkg(o):
    return o.get_path_name().split(".")[0]


def crc(s):
    return f"{zlib.crc32(s.encode('utf-8')) & 0xffff:04x}"


def is_ours(m):
    """a copy of ours (Wind28) or 890's swaying grass (<mi>_Wind in the wilds' folder): never a source"""
    if not m: return False
    p = m.get_path_name()
    return p.startswith(W28 + "/") or (p.startswith(WILD + "/") and m.get_name().endswith("_Wind"))


def mesh_slots(m):
    return [s.get_editor_property("material_interface") for s in m.get_editor_property("static_materials")]


def height_cm(F, m):
    """the plant's height as laid: its mesh's top over its pivot times its mean scale"""
    bb = m.get_bounding_box()
    return max(1.0, bb.max.z) * 0.5 * (F.get_editor_property("scale_min") + F.get_editor_property("scale_max"))


def profile_of(bn, F, m, cfg):
    k = str(F.get_editor_property("kind"))
    if k == "tree": return "tree"
    if m.get_name() in cfg["short_grass"]: return None
    h = height_cm(F, m)
    if bn == "jungles" and k in ("grass", "bush", "reed") and h >= cfg["jungle_plant_cm"]: return "plant"
    if k in ("grass", "reed") and h >= cfg["tall_cm"]: return "grass"
    return None


def load_before():
    if os.path.exists(BEFORE_JSON):
        return json.load(open(BEFORE_JSON, encoding="utf-8"))
    return {"_doc": "977 wind's record (the list of 2026-12-14, PR 8): each changed entry's materials before it ('<biome>|<index>|<mesh>': its Materials, '' an empty slot), for 977 wind_off", "entries": {}}


def save_before(d):
    with open(BEFORE_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(d, f, indent=1, ensure_ascii=False, sort_keys=True); f.write("\n")


AR = None
DEP_OPT = None


def pack_mpcs(base, packs):
    """the packs' wind collections a base material reads (its package's hard dependencies, through its functions and layers, 5 deep):
    {collection path: its asset name}"""
    global AR, DEP_OPT
    if AR is None:
        AR = unreal.AssetRegistryHelpers.get_asset_registry()
        DEP_OPT = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True,
                                                         include_searchable_names=False, include_soft_management_references=False,
                                                         include_hard_management_references=False)
    found, seen, todo = {}, set(), [(pkg(base), 0)]
    while todo:
        p, d = todo.pop()
        if p in seen: continue
        seen.add(p)
        for dep in AR.get_dependencies(p, DEP_OPT) or []:
            ds = str(dep)
            if not ds.startswith("/Game/"): continue
            nm = ds.rsplit("/", 1)[-1]
            cls = ""
            try:
                ads = AR.get_assets_by_package_name(ds) or []
                cls = str(ads[0].asset_class_path.asset_name) if ads else ""
            except Exception:
                pass
            if cls == "MaterialParameterCollection":
                if nm in packs: found[ds] = nm
            elif d < 5 and cls.startswith("Material"):
                todo.append((ds, d + 1))
    return found


def ensure_mpc(g):
    """MPC_RD_Wind (890's) with Sway28 (the switch, 1) and Dir28 (the way, +X) beside its Strength; 890's own kept as they are"""
    mp = f"{WILD}/MPC_RD_Wind"
    if not EAL.does_asset_exist(mp): raise RuntimeError("977 wind: no MPC_RD_Wind (890 wind makes it: run it first)")
    mpc = unreal.load_asset(mp)
    sps = list(mpc.get_editor_property("scalar_parameters")); vps = list(mpc.get_editor_property("vector_parameters"))
    sn = {str(s.get_editor_property("parameter_name")) for s in sps}; vn = {str(v.get_editor_property("parameter_name")) for v in vps}
    if "Strength" not in sn: raise RuntimeError("977 wind: MPC_RD_Wind has no Strength (890 wind makes it)")
    ch = []
    if "Sway28" not in sn:
        sp = unreal.CollectionScalarParameter(); sp.set_editor_property("parameter_name", "Sway28"); sp.set_editor_property("default_value", 1.0)
        mpc.set_editor_property("scalar_parameters", sps + [sp]); ch.append("Sway28")
    if "Dir28" not in vn:
        vp = unreal.CollectionVectorParameter(); vp.set_editor_property("parameter_name", "Dir28"); vp.set_editor_property("default_value", unreal.LinearColor(1.0, 0.0, 0.0, 0.0))
        mpc.set_editor_property("vector_parameters", vps + [vp]); ch.append("Dir28")
    if ch: EAL.save_loaded_asset(mpc, only_if_is_dirty=False)
    if g.get_editor_property("wind_collection") != mpc: g.set_editor_property("wind_collection", mpc)
    REPORT.append("wind: MPC_RD_Wind " + (f"given {', '.join(ch)}" if ch else "had Sway28 and Dir28"))
    return mpc


def sway_graph(m, mpc, cfg):
    """our world position offset in a copy of a base: the Custom node and its inputs (each node's desc 'rdw28'); a material-attributes
    master takes it through a Set Material Attributes node after its own attributes"""
    x0, y0 = -3200, 2600
    def n(cls, dx, dy, **pr):
        e = MEL.create_material_expression(m, cls, x0 + dx, y0 + dy)
        for k, v in pr.items(): e.set_editor_property(k, v)
        try: e.set_editor_property("desc", "rdw28")
        except Exception: pass
        return e
    wp = n(unreal.MaterialExpressionWorldPosition, 0, 0)
    wp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    lp = n(unreal.MaterialExpressionLocalPosition, 0, 120)
    tv = n(unreal.MaterialExpressionTransform, 220, 120)
    tv.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    tv.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    MEL.connect_material_expressions(lp, "", tv, "")
    tm = n(unreal.MaterialExpressionTime, 0, 240)
    st = n(unreal.MaterialExpressionCollectionParameter, 0, 360, collection=mpc, parameter_name="Strength")
    sw = n(unreal.MaterialExpressionCollectionParameter, 0, 480, collection=mpc, parameter_name="Sway28")
    s = n(unreal.MaterialExpressionMultiply, 220, 420)
    MEL.connect_material_expressions(st, "", s, "A"); MEL.connect_material_expressions(sw, "", s, "B")
    dr = n(unreal.MaterialExpressionCollectionParameter, 0, 600, collection=mpc, parameter_name="Dir28")
    cu = n(unreal.MaterialExpressionCustom, 600, 600)
    cu.set_editor_property("code", SWAY_HLSL)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("description", "Wind28")
    names = ["P", "W", "T", "S", "D"] + [nm[3:] for nm, _ in PARAMS] + ["MaxO"]
    ins = []
    for nm in names:
        ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); ins.append(ci)
    cu.set_editor_property("inputs", ins)
    for src, nm in ((wp, "P"), (tv, "W"), (tm, "T"), (s, "S"), (dr, "D")):
        MEL.connect_material_expressions(src, "", cu, nm)
    for i, (nm, dv) in enumerate(PARAMS):
        sp = n(unreal.MaterialExpressionScalarParameter, 0, 720 + 120 * i, parameter_name=nm, default_value=dv)
        try: sp.set_editor_property("group", "Wind28")
        except Exception: pass
        MEL.connect_material_expressions(sp, "", cu, nm[3:])
    mo = n(unreal.MaterialExpressionConstant, 0, 720 + 120 * len(PARAMS), r=float(cfg["max_offset_cm"]))
    MEL.connect_material_expressions(mo, "", cu, "MaxO")
    if m.get_editor_property("use_material_attributes"):
        before = unreal.RDWind28.root_attributes28(m)
        sma = n(unreal.MaterialExpressionSetMaterialAttributes, 1000, 0)
        if not unreal.RDWind28.set_attributes_wpo28(m, sma, cu):
            raise RuntimeError(f"977 wind: {m.get_name()}'s attributes ({before!r}) not given the offset")
    else:
        MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


BASES = {}          # base path -> the copy (or None: not copied)
STATS = {"bases_made": 0, "bases_kept": 0, "instances": 0, "errors": []}


def base_copy(base, mpc, cfg):
    bp = base.get_path_name()
    if bp in BASES: return BASES[bp]
    dst = f"{W28}/M28W_{base.get_name()}_{crc(bp)}"
    c = None
    try:
        if EAL.does_asset_exist(dst):
            c = unreal.load_asset(dst); STATS["bases_kept"] += 1
        else:
            if not bp.startswith("/Game/"): raise RuntimeError("not the project's")
            c = EAL.duplicate_asset(pkg(base), dst)
            sway_graph(c, mpc, cfg)
            STATS["bases_made"] += 1
        c.set_editor_property("used_with_instanced_static_meshes", True)
        # (944's rule on a moving material: Nanite's bounds grown by its largest offset; ours is clamped to max_offset_cm under it)
        c.set_editor_property("max_world_position_offset_displacement", float(cfg["bound_cm"]))
        errs = MEL.recompile_material(c) or []
        if errs: STATS["errors"].append(f"{c.get_name()}: {list(errs)[:3]}")
        EAL.save_loaded_asset(c, only_if_is_dirty=False)
    except Exception as e:
        STATS["errors"].append(f"{base.get_name()}: {e}"); c = None
    BASES[bp] = c
    return c


COPIES = {}


def chain_copy(mi, base_new, tag):
    """a material instance copied onto our base, each parent instance copied too (890 copied only the last one: its parents' values
    were lost); None if the chain is not of constant instances"""
    key = (mi.get_path_name(), tag)
    if key in COPIES: return COPIES[key]
    if not isinstance(mi, unreal.MaterialInstanceConstant): return None
    par = mi.get_editor_property("parent")
    pc = base_new if (par is None or isinstance(par, unreal.Material)) else chain_copy(par, base_new, tag)
    if pc is None: return None
    dst = f"{W28}/{mi.get_name()}_W28{tag}_{crc(mi.get_path_name())}"
    c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(pkg(mi), dst)
    if not c: return None
    if c.get_editor_property("parent") != pc: MEL.set_material_instance_parent(c, pc)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    COPIES[key] = c; STATS["instances"] += 1
    return c


def top_instance(src, base_new, tag):
    """the slot's own instance on our base: its instance chain copied, or an instance of ours over a bare base"""
    if isinstance(src, unreal.MaterialInstance): return chain_copy(src, base_new, tag)
    key = (src.get_path_name(), tag)
    if key in COPIES: return COPIES[key]
    nm = f"MI28W_{src.get_name()}_{tag}_{crc(src.get_path_name())}"
    dst = f"{W28}/{nm}"
    if EAL.does_asset_exist(dst): c = unreal.load_asset(dst)
    else: c = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nm, W28, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if c.get_editor_property("parent") != base_new: MEL.set_material_instance_parent(c, base_new)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    COPIES[key] = c; STATS["instances"] += 1
    return c


def leafy(src):
    """leaves: a masked or two-sided material (the trees' cards, the grasses' blades)"""
    b = src.get_base_material()
    try: two = bool(b.get_editor_property("two_sided"))
    except Exception: two = False
    return rd_nanite.blend_of(src) == unreal.BlendMode.BLEND_MASKED or two


PARAMS_SET = set()


def set_params(c, src, p, cfg):
    if (c.get_path_name(), p) in PARAMS_SET: return
    PARAMS_SET.add((c.get_path_name(), p))
    pr = cfg["profiles"][p]
    fl = pr["flutter_cm"] if (p != "tree" or leafy(src)) else pr.get("bark_flutter_cm", 0.0)
    vals = {"W28Bend": pr["bend_cm"], "W28RefH": pr["ref_h_cm"], "W28Freq": pr["freq"], "W28Gust": pr["gust"], "W28Flutter": fl, "W28Kind": 0.0 if p == "tree" else 1.0}
    for k, v in vals.items(): MEL.set_material_instance_scalar_parameter_value(c, k, float(v))
    EAL.save_loaded_asset(c, only_if_is_dirty=False)


def swaying_set(g):
    """every material of the wilds' plants that moves its vertices, as the entries lay them (an entry's own, else its mesh's)"""
    out = {}
    for B in g.get_editor_property("wild_biomes"):
        for F in B.get_editor_property("foliage"):
            m = F.get_editor_property("mesh")
            if not m or str(F.get_editor_property("kind")) not in PLANTS: continue
            ov = list(F.get_editor_property("materials")); sm = mesh_slots(m)
            for i, s in enumerate(sm):
                x = ov[i] if i < len(ov) and ov[i] else s
                if x and rd_nanite.moves_vertices(x): out[x.get_path_name()] = x
    return list(out.values())


def wind():
    cfg = json.load(open(WIND_JSON, encoding="utf-8"))
    if REBUILD:
        wind_off()
        if EAL.does_directory_exist(W28): EAL.delete_directory(W28)
        REPORT.append("wind: rebuild: the copies taken off and deleted")
    g = generator()
    mpc = ensure_mpc(g)
    before = load_before()
    bios = list(g.get_editor_property("wild_biomes"))
    # (the meshes that sway and their profile: from the listed biomes, the first found)
    prof = {}
    for B in bios:
        bn = str(B.get_editor_property("name"))
        if bn not in cfg["biomes"]: continue
        for F in B.get_editor_property("foliage"):
            m = F.get_editor_property("mesh")
            if not m or str(F.get_editor_property("kind")) not in PLANTS: continue
            p = profile_of(bn, F, m, cfg)
            if p and pkg(m) not in prof: prof[pkg(m)] = p
    # (each entry of those meshes in every biome: its materials as they were before any of ours (recorded when it has none of ours)
    # are its sources, a slot with none its mesh's own)
    plan = []
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name"))
        for fi, F in enumerate(B.get_editor_property("foliage")):
            m = F.get_editor_property("mesh")
            if not m or pkg(m) not in prof: continue
            key = f"{bn}|{fi}|{pkg(m)}"
            cur = [x.get_path_name() if x else "" for x in F.get_editor_property("materials")]
            if not any(c_.startswith(W28 + "/") for c_ in cur): before["entries"][key] = cur
            rec = before["entries"].get(key, cur)
            ov = [unreal.load_asset(p_) if p_ else None for p_ in rec]
            sm = mesh_slots(m)
            srcs = [(ov[i] if i < len(ov) and ov[i] and not is_ours(ov[i]) else s) for i, s in enumerate(sm)]
            plan.append((bi, fi, key, srcs, prof[pkg(m)], m))
    save_before(before)      # (written before anything changes: wind_off can always put it back)
    # (each slot: driven (its base reads a pack's wind: left), copied, or left; a mesh with a driven slot keeps its other slots)
    kinds, driven, new_of = {}, {}, {}
    for bi, fi, key, srcs, p, m in plan:
        cls = []
        for s in srcs:
            b = s.get_base_material() if s else None
            if not b: cls.append("none"); continue
            bp = b.get_path_name()
            if bp not in kinds:
                mp = pack_mpcs(b, cfg["packs"])
                kinds[bp] = ("driven", mp) if (mp and rd_nanite.moves_vertices(b)) else ("copy", None)
            cls.append(kinds[bp][0])
            if kinds[bp][0] == "driven": driven.update(kinds[bp][1])
        new = []
        for s, k in zip(srcs, cls):
            if k != "copy" or "driven" in cls: new.append(s); continue
            bn_ = base_copy(s.get_base_material(), mpc, cfg)
            c = top_instance(s, bn_, PROF_TAG[p]) if bn_ else None
            if c: set_params(c, s, p, cfg)
            new.append(c or s)
        new_of[(bi, fi)] = (new, srcs, key, p, cls)
    # (written back: each entry into its biome's list, each list into the biome, the biomes into the generator (a struct read out of
    # a list is a copy: 890's wind wrote nothing back until the list of 2026-11-11))
    by_prof, n_set = {}, 0
    for bi, B in enumerate(bios):
        fol = list(B.get_editor_property("foliage")); ch = False
        for fi, F in enumerate(fol):
            if (bi, fi) not in new_of: continue
            new, srcs, key, p, cls = new_of[(bi, fi)]
            rec = before["entries"].get(key, [])
            if all(a == b_ for a, b_ in zip(new, srcs)):
                out = [unreal.load_asset(p_) if p_ else None for p_ in rec]
            else:
                out = new
                n_set += 1; by_prof[p] = by_prof.get(p, 0) + 1
            F.set_editor_property("materials", out); fol[fi] = F; ch = True
        if ch: B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    # (the packs' collections and their numbers as made: the intensity's default, the way's if it is one (a unit-ish vector))
    mpcs, lines = [], []
    for path, nm in sorted(driven.items()):
        c = unreal.load_asset(path)
        if not c: continue
        pk = cfg["packs"][nm]
        sv = {str(x.get_editor_property("parameter_name")): x.get_editor_property("default_value") for x in c.get_editor_property("scalar_parameters")}
        vv = {str(x.get_editor_property("parameter_name")): x.get_editor_property("default_value") for x in c.get_editor_property("vector_parameters")}
        if pk["intensity"] not in sv: STATS["errors"].append(f"{path}: no {pk['intensity']!r} (has {sorted(sv)})"); continue
        dname = "-"
        dv = vv.get(pk.get("dir") or "")
        if dv is not None and 0.5 <= (dv.r ** 2 + dv.g ** 2 + dv.b ** 2) ** 0.5 <= 1.5: dname = pk["dir"]
        mpcs.append(c); lines.append(f"{pk['intensity']}|{float(sv[pk['intensity']]):.4f}|{dname}")
    g.set_editor_property("wild_wind_pack_mpcs28", mpcs)
    g.set_editor_property("wild_wind_pack_params28", lines)
    g.set_editor_property("wild_wind_pack_ref28", float(cfg["pack_ref"]))
    g.set_editor_property("wild_wind_pack_max28", float(cfg["pack_max"]))
    sw = swaying_set(g)
    g.set_editor_property("wild_wind_mats28", sw)
    g.modify(); les.save_current_level()
    REPORT.append(f"wind: {len(prof)} meshes sway ({sorted(set(prof.values()))}), {n_set} entries given copies {by_prof}, "
                  f"{STATS['bases_made']} bases made and {STATS['bases_kept']} kept, {STATS['instances']} instances; driven: "
                  + "; ".join(f"{p_.rsplit('/', 1)[-1]} {l_}" for p_, l_ in zip([x.get_path_name() for x in mpcs], lines))
                  + f"; {len(sw)} swaying materials")
    for bp, (k, _x) in sorted(kinds.items()): REPORT.append(f"wind: base {bp.rsplit('/', 1)[-1].split('.')[0]}: {k}")
    if STATS["errors"]: REPORT.append("wind: ERRORS " + " | ".join(STATS["errors"]))
    read_back(cfg)


def read_back(cfg):
    """the level loaded again: what it holds (each listed biome's entries with our copies, the swaying materials, the packs)"""
    try: les.load_level(MAP)
    except Exception as e: REPORT.append(f"wind: the level not loaded again ({e}): read from the open one")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    by = {}
    for B in g.get_editor_property("wild_biomes"):
        bn = str(B.get_editor_property("name"))
        k = sum(1 for F in B.get_editor_property("foliage") if any(x and x.get_path_name().startswith(W28 + "/") for x in F.get_editor_property("materials")))
        if k: by[bn] = k
    REPORT.append(f"wind: read back: entries with our sway by biome {by}; {len(g.get_editor_property('wild_wind_mats28'))} swaying materials; packs "
                  + ", ".join(f"{x.get_name()} {l_}" for x, l_ in zip(g.get_editor_property("wild_wind_pack_mpcs28"), g.get_editor_property("wild_wind_pack_params28")))
                  + f"; listed biomes without: {[b for b in cfg['biomes'] if b not in by]}")


def wind_off():
    g = generator()
    before = load_before()
    bios = list(g.get_editor_property("wild_biomes")); n, lost = 0, 0
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name"))
        fol = list(B.get_editor_property("foliage")); ch = False
        for fi, F in enumerate(fol):
            m = F.get_editor_property("mesh")
            cur = [x.get_path_name() if x else "" for x in F.get_editor_property("materials")]
            if not m or not any(c_.startswith(W28 + "/") for c_ in cur): continue
            rec = before["entries"].get(f"{bn}|{fi}|{pkg(m)}")
            if rec is None: rec = [("" if c_.startswith(W28 + "/") else c_) for c_ in cur]; lost += 1
            F.set_editor_property("materials", [unreal.load_asset(p_) if p_ else None for p_ in rec]); fol[fi] = F; ch = True; n += 1
        if ch: B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    g.set_editor_property("wild_wind_mats28", [])
    g.set_editor_property("wild_wind_pack_mpcs28", [])
    g.set_editor_property("wild_wind_pack_params28", [])
    g.modify(); les.save_current_level()
    REPORT.append(f"wind_off: {n} entries given their materials back ({lost} with no record: the mesh's own), the swaying set and the packs emptied")


# ================================================================================================ PR 13: the jungle dressed
JUNGLE_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "jungle28.json")
BIOMES_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "biomes.json")
J28_CULL = {"tree": 110000, "ice": 110000, "rock": 60000, "bush": 25000, "log": 20000, "grass": 6000, "flower": 5000, "reed": 9000, "crop": 7000}   # (887's)
J28_MAC = "/Engine/EngineMaterials/T_Default_MacroVariation"
# (the moss and the wet foot: N the vertex normal (world), H the height over the pivot (cm), Mac the macro variation's noise; the
# numbers baked in from jungle28.json's "moss"; Moss, Wet and WetH the function's parameters J28Moss, J28Wet, J28WetH)
J28_MOSS_C = """float up = smoothstep(UPS, UPE, N.z);
float m = saturate(up * Moss * saturate(Mac * 1.6 - 0.2));
float w = saturate(Wet) * (1.0 - smoothstep(0.0, max(WetH, 1.0), H));
float3 c = lerp(BC.rgb, MC.rgb * (0.7 + 0.6 * Mac), m);
return c * lerp(1.0, DARK, w);"""
J28_MOSS_R = """float up = smoothstep(UPS, UPE, N.z);
float m = saturate(up * Moss * saturate(Mac * 1.6 - 0.2));
float w = saturate(Wet) * (1.0 - smoothstep(0.0, max(WetH, 1.0), H));
float r = lerp(R, MOSSR, m);
return lerp(r, r * WETR, w);"""


def j28_data():
    return json.load(open(JUNGLE_JSON, encoding="utf-8"))


def j28_check(J):
    """every asset the json names, loaded (the stage stops on a missing one: its name says what to fix)"""
    miss = []
    def need(p_, cls):
        a = unreal.load_asset(p_) if EAL.does_asset_exist(p_) else None
        if not a or not isinstance(a, cls): miss.append(p_); return None
        return a
    for e in J["entries"]: need(e["path"], unreal.StaticMesh)
    for p_ in J["standins"]: need(p_, unreal.StaticMesh)
    for s_ in J["swarms"]: need(s_["system"], unreal.NiagaraSystem)
    need(J["shaft"]["mesh"], unreal.StaticMesh)
    need(J28_MAC, unreal.Texture)
    mist = next((p_ for p_ in J["mist"]["systems"] if EAL.does_asset_exist(p_) and isinstance(unreal.load_asset(p_), unreal.NiagaraSystem)), None)
    if not mist: miss.append(" or ".join(J["mist"]["systems"]))
    mat = next((p_ for p_ in J["shaft"]["materials"] if EAL.does_asset_exist(p_) and isinstance(unreal.load_asset(p_), unreal.MaterialInterface)), None)
    if not mat: miss.append(" or ".join(J["shaft"]["materials"]))
    if miss: raise RuntimeError("977 jungle: missing assets: " + "; ".join(miss))
    REPORT.append(f"jungle: {len(J['entries'])} entries, {len(J['standins'])} stand-ins, {len(J['swarms'])} swarms, the mist {mist}, "
                  f"the shaft {J['shaft']['mesh'].rsplit('/', 1)[-1]} in {mat.rsplit('/', 1)[-1]}: every asset found")
    return mist, mat


def j28_node(f, cls, x, y, **props):
    e = MEL.create_material_expression_in_function(f, cls, x, y)
    for k, v in props.items(): e.set_editor_property(k, v)
    return e


def j28_link(a, out, b, inp):
    assert MEL.connect_material_expressions(a, out, b, inp), ("connect", a.get_name(), out, b.get_name(), inp)


def j28_moss_function(J):
    """MF_RD_JungleMoss28: BaseColor and Roughness in and out, moss on the faces turned up and the foot wet (made once, its graph made
    again in place: the copies call it)"""
    M = J["moss"]; folder = J["folder"]; name = M["function"]; path = f"{folder}/{name}"
    if not EAL.does_directory_exist(folder): EAL.make_directory(folder)
    if EAL.does_asset_exist(path):
        f = unreal.load_asset(path); MEL.delete_all_material_expressions_in_function(f)
    else: f = at.create_asset(name, folder, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    FI = unreal.FunctionInputType
    def fin(nm, kind, y, pv):
        i = j28_node(f, unreal.MaterialExpressionFunctionInput, -1600, y, input_name=nm, input_type=kind)
        i.set_editor_property("use_preview_value_as_default", True)
        i.set_editor_property("preview_value", unreal.Vector4f(pv, pv, pv, 1.0))
        return i
    bc = fin("BaseColor", FI.FUNCTION_INPUT_VECTOR3, -300, 0.5)
    ro = fin("Roughness", FI.FUNCTION_INPUT_SCALAR, 500, 0.5)
    nrm = j28_node(f, unreal.MaterialExpressionVertexNormalWS, -1600, -150)
    wp = j28_node(f, unreal.MaterialExpressionWorldPosition, -1600, 0)
    op = j28_node(f, unreal.MaterialExpressionObjectPositionWS, -1600, 100)
    sub = j28_node(f, unreal.MaterialExpressionSubtract, -1400, 50); j28_link(wp, "", sub, "A"); j28_link(op, "", sub, "B")
    hz = j28_node(f, unreal.MaterialExpressionComponentMask, -1250, 50, r=False, g=False, b=True, a=False); j28_link(sub, "", hz, "")
    wxy = j28_node(f, unreal.MaterialExpressionComponentMask, -1400, 200, r=True, g=True, b=False, a=False); j28_link(wp, "", wxy, "")
    uv = j28_node(f, unreal.MaterialExpressionDivide, -1250, 200, const_b=float(M["noise_cm"])); j28_link(wxy, "", uv, "A")
    tex = unreal.load_asset(J28_MAC)
    mac = j28_node(f, unreal.MaterialExpressionTextureSample, -1100, 200, texture=tex, sampler_type=sampler_type(tex))
    j28_link(uv, "", mac, "UVs")
    pm = j28_node(f, unreal.MaterialExpressionScalarParameter, -1100, 350, parameter_name="J28Moss", default_value=float(M["amount"]))
    pw = j28_node(f, unreal.MaterialExpressionScalarParameter, -1100, 420, parameter_name="J28Wet", default_value=float(M["wet"]))
    ph = j28_node(f, unreal.MaterialExpressionScalarParameter, -1100, 490, parameter_name="J28WetH", default_value=float(M["wet_height_cm"]))
    c = M["color"]
    pc = j28_node(f, unreal.MaterialExpressionVectorParameter, -1100, 560, parameter_name="J28MossColor", default_value=unreal.LinearColor(c[0], c[1], c[2], 1.0))
    for e_ in (pm, pw, ph, pc):
        try: e_.set_editor_property("group", "Jungle28")
        except Exception: pass
    def custom(code, ins, x, y, kind):
        cu = j28_node(f, unreal.MaterialExpressionCustom, x, y)
        cu.set_editor_property("code", code.replace("UPS", f"{float(M['up_start']):.4f}").replace("UPE", f"{float(M['up_end']):.4f}")
                               .replace("DARK", f"{float(M['wet_darken']):.4f}").replace("MOSSR", f"{float(M['moss_rough']):.4f}").replace("WETR", f"{float(M['wet_rough']):.4f}"))
        cu.set_editor_property("output_type", kind)
        cu.set_editor_property("description", "JungleMoss28")
        lst = []
        for nm, _src, _o in ins:
            ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); lst.append(ci)
        cu.set_editor_property("inputs", lst)
        for nm, src, o in ins: j28_link(src, o, cu, nm)
        return cu
    common = [("N", nrm, ""), ("H", hz, ""), ("Mac", mac, "R"), ("Moss", pm, ""), ("Wet", pw, ""), ("WetH", ph, "")]
    cc = custom(J28_MOSS_C, [("BC", bc, ""), ("MC", pc, "")] + common, -700, -200, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cr = custom(J28_MOSS_R, [("R", ro, "")] + common, -700, 400, unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    o1 = j28_node(f, unreal.MaterialExpressionFunctionOutput, -300, -200, output_name="BaseColor"); j28_link(cc, "", o1, "")
    o2 = j28_node(f, unreal.MaterialExpressionFunctionOutput, -300, 400, output_name="Roughness"); j28_link(cr, "", o2, "")
    MEL.update_material_function(f, None)
    EAL.save_loaded_asset(f, False)
    REPORT.append(f"jungle: {name} made")
    return f


J28_MEMO = {}


def j28_copy(mi, mf, folder):
    """a material and its parents copied onto a copy of its base with MF_RD_JungleMoss28 between its base colour and roughness and their
    inputs; made once, never deleted (the level's entries point at them); (copy, how)"""
    key = mi.get_path_name()
    if key in J28_MEMO: return J28_MEMO[key]
    out = (None, "not a constant instance chain")
    if isinstance(mi, unreal.Material):
        dst = f"{folder}/M28J_{mi.get_name()[:48]}_{crc(mi.get_path_name())}"
        if EAL.does_asset_exist(dst): out = (unreal.load_asset(dst), "kept")
        elif mi.get_editor_property("use_material_attributes"): out = (None, "a material-attributes master: not mossed")
        elif not mi.get_path_name().startswith("/Game/"): out = (None, "not the project's")
        else:
            m = EAL.duplicate_asset(pkg(mi), dst)
            MP = unreal.MaterialProperty
            bcn = MEL.get_material_property_input_node(m, MP.MP_BASE_COLOR)
            if not bcn:
                out = (None, "no base colour input (a Substrate material?)")
                EAL.delete_asset(dst)
            else:
                bco = MEL.get_material_property_input_node_output_name(m, MP.MP_BASE_COLOR)
                call = MEL.create_material_expression(m, unreal.MaterialExpressionMaterialFunctionCall, -300, -200)
                call.set_material_function(mf)
                j28_link(bcn, bco, call, "BaseColor")
                rn = MEL.get_material_property_input_node(m, MP.MP_ROUGHNESS)
                if rn: j28_link(rn, MEL.get_material_property_input_node_output_name(m, MP.MP_ROUGHNESS), call, "Roughness")
                assert MEL.connect_material_property(call, "BaseColor", MP.MP_BASE_COLOR), ("base colour", dst)
                assert MEL.connect_material_property(call, "Roughness", MP.MP_ROUGHNESS), ("roughness", dst)
                m.set_editor_property("used_with_instanced_static_meshes", True)
                errs = MEL.recompile_material(m) or []
                EAL.save_loaded_asset(m, False)
                out = (m, "made" + (f" (errors {list(errs)[:2]})" if errs else ""))
    elif isinstance(mi, unreal.MaterialInstanceConstant):
        par = mi.get_editor_property("parent")
        pc, how = j28_copy(par, mf, folder) if par else (None, "no parent")
        if pc:
            dst = f"{folder}/{mi.get_name()[:48]}_J28_{crc(mi.get_path_name())}"
            c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(pkg(mi), dst)
            if c.get_editor_property("parent") != pc: MEL.set_material_instance_parent(c, pc)
            MEL.update_material_instance(c); EAL.save_loaded_asset(c, False)
            out = (c, how)
        else: out = (None, how)
    J28_MEMO[key] = out
    return out


def j28_entry(e, dens, scale, mats):
    """an entry as 887 data builds a biomes.json row ([path, kind, per_ha, height_m, flags]), marked the dressing's"""
    m = unreal.load_asset(e["path"]); kind = e["kind"]; hm = float(e["height_m"]); flags = e["flags"]
    bb = m.get_bounding_box(); sc = hm * 100.0 / max(1.0, bb.max.z - bb.min.z)
    F = unreal.RDWildFoliage()
    F.set_editor_property("mesh", m); F.set_editor_property("kind", kind)
    F.set_editor_property("density", float(e["per_ha"]) * float(dens.get(kind, 1.0)))
    lo, hi = scale.get(kind, [0.8, 1.2])
    F.set_editor_property("scale_min", sc * lo); F.set_editor_property("scale_max", sc * hi)
    s_ = 30.0
    if "s" in flags:
        i = flags.index("s"); s_ = float("".join(ch for ch in flags[i + 1:] if ch.isdigit()) or 30)
    elif kind in ("grass", "flower", "reed", "crop"): s_ = 38.0
    elif kind == "tree": s_ = 32.0
    elif kind in ("rock", "ice"): s_ = 55.0
    F.set_editor_property("slope_max", s_)
    F.set_editor_property("sink", {"tree": 20.0, "rock": hm * 100 * 0.2, "ice": hm * 100 * 0.25, "log": 8.0}.get(kind, 3.0) / sc)
    cull = float(J28_CULL.get(kind, 30000) if not (kind == "rock" and hm < 1.5) else 20000)
    if "cull_m" in e: cull = float(e["cull_m"]) * 100.0
    F.set_editor_property("cull_distance", cull)
    F.set_editor_property("collision", "c" in flags); F.set_editor_property("align", "a" in flags)
    F.set_editor_property("near_only", "n" in flags); F.set_editor_property("clump", 0.8 if "k" in flags else 0.0)
    F.set_editor_property("near_water", -1.0 if "W" in flags else (1.0 if "w" in flags else 0.0))
    if mats: F.set_editor_property("materials", mats)
    F.set_editor_property("jungle28", 1); F.set_editor_property("jungle_layer28", e["layer"])
    return F


def jungle():
    J = j28_data()
    mist, shaft_mat = j28_check(J)
    g = generator()
    B7 = json.load(open(BIOMES_JSON, encoding="utf-8"))
    L7 = B7.get("list7", {}); dens = L7.get("density", {}); scale = L7.get("scale", {})
    # (PR 4's jungles: every row a stand-in or one of its _tropical, which stay on both sides)
    jrow = next((b for b in B7["biomes"] if b["name"] == "jungles"), None)
    if not jrow: raise RuntimeError("977 jungle: biomes.json has no jungles (PR 4)")
    pr4 = [f_[0] for f_ in jrow.get("foliage", [])]; trop = set(jrow.get("_tropical", [])); stand = set(J["standins"])
    odd = [p_ for p_ in pr4 if p_ not in trop and p_ not in stand]
    if odd: REPORT.append(f"jungle: PR 4's rows neither stand-in nor tropical (kept on both sides): {odd}")
    clash = [e["path"] for e in J["entries"] if e["path"] in set(pr4)]
    if clash: raise RuntimeError(f"977 jungle: the dressing reuses PR 4's meshes (their rules would reach PR 4's entries): {clash}")
    # (the moss: the rocks', logs' and trunks' materials copied with MF_RD_JungleMoss28; a tree's leaves left as they are)
    mf = j28_moss_function(J)
    mats_of, how_all = {}, {}
    for e in J["entries"]:
        if not e.get("moss"): continue
        m = unreal.load_asset(e["path"]); out = []
        for s_ in mesh_slots(m):
            if not s_ or (e["kind"] == "tree" and leafy(s_)): out.append(None); continue
            c, how = j28_copy(s_, mf, J["folder"]); out.append(c)
            how_all[s_.get_path_name().rsplit("/", 1)[-1]] = how
        if any(out): mats_of[e["path"]] = out
    REPORT.append(f"jungle: moss on {len(mats_of)} meshes: " + ", ".join(f"{k} {v}" for k, v in sorted(how_all.items())))
    # (the jungles' list: the dressing made again and appended; the stand-ins marked; every other entry as it was)
    bios = list(g.get_editor_property("wild_biomes"))
    bi = next((i for i, B in enumerate(bios) if str(B.get_editor_property("name")) == "jungles"), None)
    if bi is None: raise RuntimeError("977 jungle: the generator has no jungles (887 data first)")
    B = bios[bi]
    fol = [F for F in B.get_editor_property("foliage") if F.get_editor_property("jungle28") != 1]
    n_stand, n_trop = 0, 0
    for i, F in enumerate(fol):
        m = F.get_editor_property("mesh"); mp = pkg(m) if m else ""
        side = 2 if mp in stand else 0
        n_stand += side == 2; n_trop += mp in trop
        F.set_editor_property("jungle28", side); fol[i] = F
    if n_stand != len(stand): REPORT.append(f"jungle: {n_stand} stand-in entries found of {len(stand)} listed")
    first = len(fol)
    for e in J["entries"]:
        fol.append(j28_entry(e, dens, scale, mats_of.get(e["path"], [])))
    B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    # (the rules: layers28.json's and the dressing's, the dressing's keys naming only its own entries)
    d = wild_layers28.load()
    wild_layers28.apply(g, d["rules"], REPORT, strict=True)
    jkeys = list(d.get("_optional", []))
    for F in g.get_editor_property("wild_biomes")[bi].get_editor_property("foliage"):
        if F.get_editor_property("jungle28") != 1 and wild_layers28.layer_any(F.get_editor_property("layer28")):
            m = F.get_editor_property("mesh")
            if any(wild_layers28._mesh_is(m, wild_layers28.split_key(k)[1]) for k in jkeys):
                raise RuntimeError(f"977 jungle: a dressing rule reached {pkg(m)}, not the dressing's")
    # (the jungle's own swarms, its earlier rows taken out first)
    rows = [S for S in g.get_editor_property("wild_swarms") if S.get_editor_property("jungle28") != 1]
    for s_ in J["swarms"]:
        S = unreal.RDWildSwarm(); S.name = s_["name"]; S.system = unreal.load_asset(s_["system"]); S.biomes = ["jungles"]
        S.day = bool(s_["day"]); S.night = bool(s_["night"]); S.layer = int(s_["layer"]); S.height = float(s_["height"])
        S.scale = float(s_["scale"]); S.count = int(s_["count"]); S.coast = 2
        S.set_editor_property("jungle28", 1); rows.append(S)
    g.set_editor_property("wild_swarms", rows)
    # (the mist, the shafts and their numbers)
    g.set_editor_property("jungle_mist28", unreal.load_asset(mist))
    g.set_editor_property("jungle_shaft_mesh28", unreal.load_asset(J["shaft"]["mesh"]))
    g.set_editor_property("jungle_shaft_material28", unreal.load_asset(shaft_mat))
    g.set_editor_property("jungle_fx28", [f"{k}={v}" for k, v in J["effects"].items() if not k.startswith("_")])
    g.modify(); les.save_current_level()
    REPORT.append(f"jungle: {len(J['entries'])} entries appended at {first}, {n_stand} stand-ins, {n_trop} tropical kept; {len(J['swarms'])} swarms")
    # (read back from the level as saved)
    try: les.load_level(MAP)
    except Exception as e: REPORT.append(f"jungle: the level not loaded again ({e}): read from the open one")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    Bj = next(B_ for B_ in g.get_editor_property("wild_biomes") if str(B_.get_editor_property("name")) == "jungles")
    side = {0: 0, 1: 0, 2: 0}; lay = {}; ruled = 0; mossed = 0
    for F in Bj.get_editor_property("foliage"):
        j = F.get_editor_property("jungle28"); side[j] = side.get(j, 0) + 1
        if j == 1:
            ly = str(F.get_editor_property("jungle_layer28")); lay[ly] = lay.get(ly, 0) + 1
            ruled += bool(wild_layers28.layer_any(F.get_editor_property("layer28")))
            mossed += any(x and x.get_path_name().startswith(J["folder"] + "/") for x in F.get_editor_property("materials"))
    sw = sum(1 for S in g.get_editor_property("wild_swarms") if S.get_editor_property("jungle28") == 1)
    REPORT.append(f"jungle: read back: sides {side} (0 both, 1 the dressing, 2 the stand-ins), layers {lay}, {ruled} ruled, {mossed} mossed; "
                  f"{sw} jungle swarms; mist {g.get_editor_property('jungle_mist28')}, shaft {g.get_editor_property('jungle_shaft_mesh28')}, "
                  f"{len(g.get_editor_property('jungle_fx28'))} numbers")
    if side.get(1, 0) != len(J["entries"]) or sw != len(J["swarms"]) or not g.get_editor_property("jungle_mist28"):
        raise RuntimeError("977 jungle: the level read back other than written")


def jungle_sheet(out_dir):
    """each of the dressing's and the stand-ins' meshes pictured alone (a SceneCapture2D, as capture.py), 5 km over the level's origin,
    into out_dir as <layer>_<mesh>.png: the contact sheet the plan chooses by"""
    J = j28_data()
    os.makedirs(out_dir, exist_ok=True)
    world = ues.get_editor_world()
    rt = unreal.RenderingLibrary.create_render_target2d(world, 768, 768, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    made = []
    for e in J["entries"] + [{"layer": "standin", "path": p_} for p_ in J["standins"]]:
        m = unreal.load_asset(e["path"])
        if not m: REPORT.append(f"jungle_sheet: MISSING {e['path']}"); continue
        at0 = unreal.Vector(0.0, 0.0, 500000.0)
        a = eas.spawn_actor_from_class(unreal.StaticMeshActor, at0)
        cap = None
        try:
            a.static_mesh_component.set_static_mesh(m)
            b = m.get_bounds(); r = max(50.0, b.sphere_radius)
            c = unreal.Vector(at0.x + b.origin.x, at0.y + b.origin.y, at0.z + b.origin.z)
            d_ = r * 2.4
            cp = unreal.Vector(c.x - d_ * 0.7, c.y - d_ * 0.7, c.z + d_ * 0.35)
            cap = eas.spawn_actor_from_class(unreal.SceneCapture2D, cp, unreal.Rotator(roll=0, pitch=-15, yaw=45))
            comp = cap.capture_component2d
            comp.texture_target = rt
            comp.capture_source = unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR
            comp.fov_angle = 50.0
            comp.capture_every_frame = False; comp.capture_on_movement = False
            for _ in range(3): comp.capture_scene()
            fn = f"{e['layer']}_{m.get_name()}.png"
            unreal.RenderingLibrary.export_render_target(world, rt, out_dir, fn)
            made.append(fn)
        finally:
            if cap: eas.destroy_actor(cap)
            eas.destroy_actor(a)
    with open(os.path.join(out_dir, "index.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(made) + "\n")
    REPORT.append(f"jungle_sheet: {len(made)} pictures in {out_dir}")


for part in PARTS:
    if part == "layers": layers()
    elif part == "trails": trails()
    elif part == "decals": decals()
    elif part == "wind": wind()
    elif part == "wind_off": wind_off()
    elif part == "jungle": jungle()
    elif part == "jungle_sheet": jungle_sheet(sys.argv[2] if len(sys.argv) > 2 else os.path.join(REPO, "renders", "jungle28_sheet"))
    elif part == "rebuild": continue
    else: raise RuntimeError(f"977: unknown part {part!r}")

print("977 " + " | ".join(REPORT))
del les, ues, eas, eal, MEL, at, AR, DEP_OPT
BASES.clear(); COPIES.clear()
gc.collect()
