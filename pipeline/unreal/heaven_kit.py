"""Heaven's kit, shared by 908 (the city) and 909 (the fortress): its two materials (M_HV_Surface: a colour, metal, roughness and
glow; M_HV_Shield: the shield's), every instance of the surface material both scripts use (one table: PR #33's review found
the two scripts writing the same instances with their own values), and the merge of boxes into a mesh (saved: a merge makes
its mesh in memory only). Imported, not run: `import heaven_kit as hk; importlib.reload(hk)` (the editor keeps modules)."""
import os, json
import unreal
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
V = unreal.Vector
HV = "/Game/RandomDungeon/Heaven"; HVM = HV + "/Meshes"

def master():
    path = HV + "/M_HV_Surface"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    m = AT.create_asset("M_HV_Surface", HV, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes", True)
    col = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, -200)
    col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
    met = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 0)
    met.set_editor_property("parameter_name", "Metallic"); met.set_editor_property("default_value", 0.0)
    rou = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 120)
    rou.set_editor_property("parameter_name", "Roughness"); rou.set_editor_property("default_value", 0.6)
    glo = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 260)
    glo.set_editor_property("parameter_name", "Glow"); glo.set_editor_property("default_value", 0.0)
    mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 260)
    MEL.connect_material_expressions(col, "", mul, "A"); MEL.connect_material_expressions(glo, "", mul, "B")
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(rou, "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    print("HV1 compiling M_HV_Surface")
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    return m


def shield_master():
    path = HV + "/M_HV_Shield"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    m = AT.create_asset("M_HV_Shield", HV, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_static_lighting", False)
    fr = MEL.create_material_expression(m, unreal.MaterialExpressionFresnel, -800, 0)
    fr.set_editor_property("exponent", 2.2); fr.set_editor_property("base_reflect_fraction", 0.0)
    col = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, -250)
    col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", unreal.LinearColor(0.35, 0.75, 1.0, 1.0))
    glo = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, -100)
    glo.set_editor_property("parameter_name", "Glow"); glo.set_editor_property("default_value", 2.5)
    # (the shimmer: the glow breathing a little with time)
    tm = MEL.create_material_expression(m, unreal.MaterialExpressionTime, -1000, 250)
    sn = MEL.create_material_expression(m, unreal.MaterialExpressionSine, -800, 250); sn.set_editor_property("period", 6.0)
    MEL.connect_material_expressions(tm, "", sn, "")
    k1 = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -800, 380); k1.set_editor_property("r", 0.2)
    sh = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -600, 300)
    MEL.connect_material_expressions(sn, "", sh, "A"); MEL.connect_material_expressions(k1, "", sh, "B")
    one = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -600, 420); one.set_editor_property("r", 1.0)
    br = MEL.create_material_expression(m, unreal.MaterialExpressionAdd, -450, 320)
    MEL.connect_material_expressions(sh, "", br, "A"); MEL.connect_material_expressions(one, "", br, "B")
    f2 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -600, 0)
    MEL.connect_material_expressions(fr, "", f2, "A"); MEL.connect_material_expressions(glo, "", f2, "B")
    k2 = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -600, 120); k2.set_editor_property("r", 0.12)
    f3 = MEL.create_material_expression(m, unreal.MaterialExpressionAdd, -450, 60)
    MEL.connect_material_expressions(f2, "", f3, "A"); MEL.connect_material_expressions(k2, "", f3, "B")
    em = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, -100)
    MEL.connect_material_expressions(col, "", em, "A"); MEL.connect_material_expressions(f3, "", em, "B")
    em2 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -150, -50)
    MEL.connect_material_expressions(em, "", em2, "A"); MEL.connect_material_expressions(br, "", em2, "B")
    MEL.connect_material_property(em2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    k3 = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -600, 560); k3.set_editor_property("r", 0.5)
    op = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -450, 520)
    MEL.connect_material_expressions(fr, "", op, "A"); MEL.connect_material_expressions(k3, "", op, "B")
    k4 = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -450, 640); k4.set_editor_property("r", 0.03)
    op2 = MEL.create_material_expression(m, unreal.MaterialExpressionAdd, -300, 560)
    MEL.connect_material_expressions(op, "", op2, "A"); MEL.connect_material_expressions(k4, "", op2, "B")
    MEL.connect_material_property(op2, "", unreal.MaterialProperty.MP_OPACITY)
    print("HV1 compiling M_HV_Shield")
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    return m



# (every instance: name, colour, metal, roughness, glow)
MATS = {"stone": ("MI_HV_Stone", (0.2, 0.21, 0.23), 0.0, 0.7), "brick": ("MI_HV_Brick", (0.36, 0.17, 0.12), 0.0, 0.85),
        "concrete": ("MI_HV_Concrete", (0.5, 0.5, 0.48), 0.0, 0.85), "dark": ("MI_HV_DarkConcrete", (0.16, 0.17, 0.19), 0.0, 0.8),
        # (the list of 2026-12-05, PR 4: "many of the wall textures look like they're moving": the glass facings at 0.15 (0.06 before, GLASS_OLD24))
        "glass": ("MI_HV_Glass", (0.025, 0.05, 0.075), 1.0, 0.15), "steel": ("MI_HV_Steel", (0.13, 0.14, 0.16), 0.85, 0.32),
        "white": ("MI_HV_White", (0.82, 0.84, 0.86), 0.0, 0.45), "asphalt": ("MI_HV_Asphalt", (0.045, 0.045, 0.05), 0.0, 0.92),
        "paving": ("MI_HV_Paving", (0.42, 0.41, 0.39), 0.0, 0.85), "roof": ("MI_HV_Roof", (0.3, 0.3, 0.31), 0.0, 0.9),
        "panel": ("MI_HV_LightPanel", (0.9, 0.95, 1.0), 0.0, 0.5, 6.0), "red": ("MI_HV_RedLight", (1.0, 0.06, 0.04), 0.0, 0.5, 12.0),
        "cyan": ("MI_HV_CyanStrip", (0.2, 0.85, 1.0), 0.0, 0.4, 8.0), "hazard": ("MI_HV_Hazard", (0.75, 0.55, 0.05), 0.2, 0.5),
        "plate": ("MI_HV_FloorPlate", (0.22, 0.23, 0.25), 0.7, 0.45),
        # (the list of 2026-11-22's phase 19: the streets' paint and signs, the modern things that stand where the medieval ones did)
        "paint": ("MI_HV_Paint", (0.8, 0.8, 0.78), 0.0, 0.6), "signgreen": ("MI_HV_SignGreen", (0.01, 0.22, 0.08), 0.0, 0.35),
        "signblue": ("MI_HV_SignBlue", (0.02, 0.08, 0.3), 0.0, 0.35), "stopred": ("MI_HV_StopRed", (0.6, 0.02, 0.02), 0.0, 0.35),
        "dumpster": ("MI_HV_Dumpster", (0.05, 0.18, 0.1), 0.3, 0.6), "pallet": ("MI_HV_Pallet", (0.5, 0.38, 0.22), 0.0, 0.85),
        "carton": ("MI_HV_Carton", (0.45, 0.33, 0.2), 0.0, 0.9), "tyre": ("MI_HV_Tyre", (0.02, 0.02, 0.02), 0.0, 0.9),
        "screen": ("MI_HV_Screen", (0.05, 0.08, 0.12), 0.0, 0.2, 0.8), "art": ("MI_HV_Art", (0.1, 0.42, 0.5), 0.0, 0.7),
        # (the list of 2026-11-22's phase 21: the goods' packaging on the shops' shelves)
        "prod_red": ("MI_HV_ProdRed", (0.7, 0.08, 0.06), 0.0, 0.45), "prod_yellow": ("MI_HV_ProdYellow", (0.85, 0.7, 0.1), 0.0, 0.45),
        "prod_orange": ("MI_HV_ProdOrange", (0.85, 0.35, 0.05), 0.0, 0.45), "prod_green": ("MI_HV_ProdGreen", (0.15, 0.5, 0.15), 0.0, 0.45),
        "prod_blue": ("MI_HV_ProdBlue", (0.1, 0.25, 0.7), 0.0, 0.45), "prod_brown": ("MI_HV_ProdBrown", (0.4, 0.25, 0.12), 0.0, 0.6),
        "prod_mint": ("MI_HV_ProdMint", (0.55, 0.85, 0.75), 0.0, 0.4)}


# ---------------------------------------------------------------- the list of 2026-12-03 (item 15): surfaces with texture
# ("in heaven, the building walls are very flat and don't have very good texture. use plaster facades, stucco walls, concrete, walls with
# trim, painted walls and wall tiles. there should also be brick houses as well as concrete buildings. use asphalt for the streets"):
# M_HV_Surface22 lays a pack's tileable base colour, normal and packed occlusion / roughness / metal on a piece by the world's position
# (the merged boxes keep a cube's 0-1 UVs on every face: a texture by UV would stretch with each box), tinted, a tile of TileCm.
# Each key a set of the packs' textures: (base, normal, packed, tile cm, tint, metal from the packed blue (0: its blue is no metal))
SURF22 = {
    "concrete": ("/Game/Mod_Building_01/Textures/Tileable/MT00468-Concrete/T_MT00468-Concrete_basecolor_tga",
                 "/Game/Mod_Building_01/Textures/Tileable/MT00468-Concrete/T_MT00468-Concrete_normal_tga",
                 "/Game/Mod_Building_01/Textures/Tileable/MT00468-Concrete/T_MT00468_Concrete_ORME_png", 240.0, (1.0, 1.0, 1.0), 0.0),
    "brick": ("/Game/Mod_Building_01/Textures/Tileable/MT00388_Brick_Wall/T_MT00388-Brick_Wall_basecolor_png",
              "/Game/Mod_Building_01/Textures/Tileable/MT00388_Brick_Wall/T_MT00388-Brick_Wall_normal_png",
              "/Game/Mod_Building_01/Textures/Tileable/MT00388_Brick_Wall/T_MT00388_Brick_Wall_ORME_png", 200.0, (1.0, 1.0, 1.0), 0.0),
    "stone": ("/Game/Mod_Building_01/Textures/Tileable/MT00468-Concrete/T_MT00468-Concrete_basecolor_tga",
              "/Game/Mod_Building_01/Textures/Tileable/MT00468-Concrete/T_MT00468-Concrete_normal_tga",
              "/Game/Mod_Building_01/Textures/Tileable/MT00468-Concrete/T_MT00468_Concrete_ORME_png", 240.0, (0.4, 0.41, 0.44), 0.0),
    "asphalt": ("/Game/Scene_RoadsideConstruction/Assets/MS/Surfaces/Ground_Asphalt_Fresh_01/T_Ground_Asphalt_Fresh_01_D",
                "/Game/Scene_RoadsideConstruction/Assets/MS/Surfaces/Ground_Asphalt_Fresh_01/T_Ground_Asphalt_Fresh_01_N",
                "/Game/Scene_RoadsideConstruction/Assets/MS/Surfaces/Ground_Asphalt_Fresh_01/T_Ground_Asphalt_Fresh_01_ORDp", 400.0, (0.85, 0.85, 0.85), 0.0),
    "paving": ("/Game/Scene_RoadsideConstruction/Assets/MS/Surfaces/Ground_Tiles_Sidewalk_Dirty_01/T_Ground_Tiles_Sidewalk_Dirty_01_D",
               "/Game/Scene_RoadsideConstruction/Assets/MS/Surfaces/Ground_Tiles_Sidewalk_Dirty_01/T_Ground_Tiles_Sidewalk_Dirty_01_N",
               "/Game/Scene_RoadsideConstruction/Assets/MS/Surfaces/Ground_Tiles_Sidewalk_Dirty_01/T_Ground_Tiles_Sidewalk_Dirty_01_ORDp", 200.0, (1.0, 1.0, 1.0), 0.0),
    "plaster": ("/Game/BalkanStreet/Textures/Tileable/White_plaster/v2/T_Plaster_White_v2_BC", "/Game/BalkanStreet/Textures/Tileable/White_plaster/v2/T_Plaster_White_v2_N",
                "/Game/BalkanStreet/Textures/Tileable/White_plaster/v2/T_Plaster_White_v2_ORM", 260.0, (0.95, 0.9, 0.82), 0.0),
    "facade": ("/Game/BalkanStreet/Textures/Tileable/Pavement/Facade/T_1_Facade_Default_BC", "/Game/BalkanStreet/Textures/Tileable/Pavement/Facade/T_1_Facade_Default_N",
               "/Game/BalkanStreet/Textures/Tileable/Pavement/Facade/T_1_Facade_Default_ORM", 300.0, (1.0, 1.0, 1.0), 0.0),
    "stucco": ("/Game/Checkpoint/Textures/TX_StuccoWall_DIF", "/Game/Checkpoint/Textures/TX_StuccoWall_NRM", "/Game/Checkpoint/Textures/TX_StuccoWall_ORM",
               260.0, (1.0, 0.95, 0.85), 0.0),
    "trim": ("/Game/Checkpoint/Textures/TX_WallWithTrim_DIF", "/Game/Checkpoint/Textures/TX_WallWithTrim_NRM", "/Game/Checkpoint/Textures/TX_WallWithTrim_ORM",
             300.0, (1.0, 1.0, 1.0), 0.0),
    "painted": ("/Game/SilentZonePack/Assets/T/T_Wall_Paint_v1_BaseColor", "/Game/SilentZonePack/Assets/T/T_Wall_Paint_v1_Normal",
                "/Game/SilentZonePack/Assets/T/T_Wall_Paint_v1_OcculusionRoughnessMetallic", 260.0, (0.62, 0.78, 0.86), 0.0),
    "tile": ("/Game/SilentZonePack/Assets/T/T_WallTile_v1_BaseColor", "/Game/SilentZonePack/Assets/T/T_WallTile_v1_Normal",
             "/Game/SilentZonePack/Assets/T/T_WallTile_v1_OcculusionRoughnessMetallic", 150.0, (1.0, 1.0, 1.0), 0.0),
}
# (the new walls' instances: the textured sets that are no key of MATS)
MATS22 = {"plaster": "MI_HV_Plaster22", "facade": "MI_HV_Facade22", "stucco": "MI_HV_Stucco22", "trim": "MI_HV_Trim22", "painted": "MI_HV_Painted22", "tile": "MI_HV_Tile22"}
F_WAT = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture"
F_WAN = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal"
# (the list of 2026-12-03b, PR 5: the textures' origin, set by the game (RDList23e.cpp, rd.HvOrigin23) to the town's place rounded to 156 m:
# Heaven stands about 110 km out, and the position made a float before it was divided by the tile stepped the texture's coordinate)
MPC23 = HV + "/MPC_HV23"
# (a set's floor under the packed map's roughness: the asphalt shone (its packed green to 0.3))
ROUGHMIN22 = {"asphalt": 0.75}
# (a set's normal of its own: the asphalt's pack normal is mipped with Sharpen4 and sparkled; 960 shimmer copies it with plain mips)
NORMAL23 = {"asphalt": HV + "/T_HV_AsphaltN23"}
# (the coordinator's review of the first run: the asphalt "shines": its specular (the engine's 0.5) and its normal's strength (1: the face's
# own normal at 0) lowered on it alone; the other sets keep 0.5 and 1)
SPEC23 = {"asphalt": 0.25}
NSTR23 = {"asphalt": 0.5}
# ---------------------------------------------------------------- the list of 2026-12-05, PR 4 (965_heaven24.py): the sidewalks and the walls
# ("in heaven, the sidewalk textures look like they are moving, reflective, and shiny and do not look like concrete sidewalks. these should be
# grey concrete sidewalks"; "in heaven, many of the wall textures look like they're moving"): the sidewalk a plain grey concrete chosen by
# 965 paving among the packs (written to SourceArt/list24/heaven24.json, read here so 908 / 957 keep it), its normal plain-mipped, RoughMin 0.8,
# Specular 0.25, NormalStrength 0.4, a tile of 150 cm, its colour drawn toward grey (Desat, M_HV_Surface22's desaturation); every wall set's
# normal plain-mipped (965 walls), NormalStrength 0.5, Specular 0.3. Their normals' copies are used once 965 has made them.
WALLS24 = ("concrete", "brick", "stone", "plaster", "facade", "stucco", "trim", "painted", "tile")
TEX24 = HV + "/Tex24"
def normal24(key): return f"{TEX24}/T_HV_{key.capitalize()}N24"
ROUGHMIN22["paving"] = 0.8
SPEC23["paving"] = 0.25; NSTR23["paving"] = 0.4
for _k in WALLS24: SPEC23[_k] = 0.3; NSTR23[_k] = 0.5
for _k in WALLS24 + ("paving",): NORMAL23[_k] = normal24(_k)
DESAT24 = {"paving": 0.85}
GLASS_OLD24 = 0.06
# (the sets as they were before the list of 2026-12-05: the old23 instances (MI_HV_Paving23Old) and 965 old)
SURF22_OLD24 = {"paving": SURF22["paving"]}
HEAVEN24_JSON = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list24", "heaven24.json"))
def _load24():
    try:
        with open(HEAVEN24_JSON, "r", encoding="utf-8") as f_: return json.load(f_)
    except Exception: return {}
_J24 = _load24()
if isinstance(_J24.get("paving"), dict) and _J24["paving"].get("set"):
    _p24 = _J24["paving"]
    SURF22["paving"] = (_p24["set"][0], _p24["set"][1], _p24["set"][2], float(_p24.get("tile", 150.0)), tuple(_p24.get("tint", (0.85, 0.85, 0.85))), 0.0)
    # (its plain-mipped normal is named after its source: a new choice makes a new copy, the old one left for what still uses it)
    if _p24.get("normal"): NORMAL23["paving"] = _p24["normal"]


def origin_mpc():
    """MPC_HV23 with its vector Origin (x, y, z cm; 0 by default): made once, its parameter added if missing (a parameter made again
    takes a new id and every material that reads it reads nothing)"""
    if not eal.does_asset_exist(MPC23):
        AT.create_asset("MPC_HV23", HV, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    mpc = unreal.load_asset(MPC23)
    vs = list(mpc.get_editor_property("vector_parameters"))
    if not any(str(v.get_editor_property("parameter_name")) == "Origin" for v in vs):
        v = unreal.CollectionVectorParameter(); v.set_editor_property("parameter_name", "Origin"); v.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
        vs.append(v); mpc.set_editor_property("vector_parameters", vs)
        eal.save_loaded_asset(mpc, only_if_is_dirty=False)
    return mpc


def master22(rebuild=False):
    """M_HV_Surface22: Base, Normal, Packed (texture objects), TileCm, Tint, MetalB (a share of the packed blue as metal), RoughMin (a floor
    under the packed roughness), Specular, NormalStrength (the texture's normal against the face's), Glow; the pack's textures laid by the world's position less MPC_HV23's Origin (WorldAlignedTexture /
    WorldAlignedNormal: three projections blended by the face's normal), the normal in world space. rebuild: its graph made again in the
    same asset (its instances keep it as their parent)"""
    path = HV + "/M_HV_Surface22"
    if eal.does_asset_exist(path) and not rebuild: return unreal.load_asset(path)
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path); MEL.delete_all_material_expressions(m)
    else:
        m = AT.create_asset("M_HV_Surface22", HV, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("tangent_space_normal", False)
    # (the position less the town's origin: the large-world position (a double) less a float that holds the origin exactly, then made a
    # float by the function's input, a few hundred metres at most)
    mpc = origin_mpc()
    wp = MEL.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1900, 1100)
    org = MEL.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, -1900, 1250)
    org.set_editor_property("collection", mpc); org.set_editor_property("parameter_name", "Origin")
    org3 = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -1700, 1250)
    for c_, on_ in (("r", True), ("g", True), ("b", True), ("a", False)): org3.set_editor_property(c_, on_)
    assert MEL.connect_material_expressions(org, "", org3, "")
    rel = MEL.create_material_expression(m, unreal.MaterialExpressionSubtract, -1550, 1150)
    assert MEL.connect_material_expressions(wp, "", rel, "A"); assert MEL.connect_material_expressions(org3, "", rel, "B")
    def tex(name, y, default):
        t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -1300, y)
        t.set_editor_property("parameter_name", name); t.set_editor_property("texture", unreal.load_asset(default))
        return t
    base = tex("Base", -300, SURF22["concrete"][0]); nrm = tex("Normal", 100, SURF22["concrete"][1]); pak = tex("Packed", 500, SURF22["concrete"][2])
    # (the normal and packed maps are linear: their samplers' types follow the defaults given)
    tile = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -1300, 850)
    tile.set_editor_property("parameter_name", "TileCm"); tile.set_editor_property("default_value", 250.0)
    size = MEL.create_material_expression(m, unreal.MaterialExpressionAppendVector, -1100, 850)
    ap0 = MEL.create_material_expression(m, unreal.MaterialExpressionAppendVector, -1150, 950)
    MEL.connect_material_expressions(tile, "", ap0, "A"); MEL.connect_material_expressions(tile, "", ap0, "B")
    MEL.connect_material_expressions(ap0, "", size, "A"); MEL.connect_material_expressions(tile, "", size, "B")
    def call(fn, x, y, texobj):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionMaterialFunctionCall, x, y)
        c.set_editor_property("material_function", unreal.load_asset(fn))
        assert MEL.connect_material_expressions(texobj, "", c, "TextureObject"), ("TextureObject", fn)
        assert MEL.connect_material_expressions(size, "", c, "TextureSize"), ("TextureSize", fn)
        assert MEL.connect_material_expressions(rel, "", c, "WorldPosition") or MEL.connect_material_expressions(rel, "", c, "World Position"), ("WorldPosition", fn)
        return c
    cb = call(F_WAT, -800, -300, base); cn = call(F_WAN, -800, 100, nrm); cp = call(F_WAT, -800, 500, pak)
    tint = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, -500)
    tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    col = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -450, -350)
    assert MEL.connect_material_expressions(cb, "XYZ Texture", col, "A"); MEL.connect_material_expressions(tint, "", col, "B")
    # (the list of 2026-12-05, PR 4: Desat, the base colour drawn toward its own grey (0: as it is; the sidewalk's 0.85, DESAT24))
    dsp = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -450, -480)
    dsp.set_editor_property("parameter_name", "Desat"); dsp.set_editor_property("default_value", 0.0)
    ds = MEL.create_material_expression(m, unreal.MaterialExpressionDesaturation, -300, -380)
    assert MEL.connect_material_expressions(col, "", ds, "") or MEL.connect_material_expressions(col, "", ds, "Input"), "Desaturation's input"
    assert MEL.connect_material_expressions(dsp, "", ds, "Fraction"), "Desaturation's fraction"
    MEL.connect_material_property(ds, "", unreal.MaterialProperty.MP_BASE_COLOR)
    # (the normal: the face's own (the vertex normal, world space) toward the texture's by NormalStrength, normalised)
    nst = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -650, 260)
    nst.set_editor_property("parameter_name", "NormalStrength"); nst.set_editor_property("default_value", 1.0)
    vn = MEL.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -650, 180)
    nl = MEL.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -450, 150)
    assert MEL.connect_material_expressions(vn, "", nl, "A"); assert MEL.connect_material_expressions(cn, "XYZ Texture", nl, "B")
    assert MEL.connect_material_expressions(nst, "", nl, "Alpha")
    nn = MEL.create_material_expression(m, unreal.MaterialExpressionNormalize, -300, 150)
    assert MEL.connect_material_expressions(nl, "", nn, "")
    MEL.connect_material_property(nn, "", unreal.MaterialProperty.MP_NORMAL)
    spc = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -450, 380)
    spc.set_editor_property("parameter_name", "Specular"); spc.set_editor_property("default_value", 0.5)
    MEL.connect_material_property(spc, "", unreal.MaterialProperty.MP_SPECULAR)
    # (the packed map: red occlusion, green roughness, blue metal by MetalB)
    def mask(ch, y):
        k = MEL.create_material_expression(m, unreal.MaterialExpressionComponentMask, -450, y)
        k.set_editor_property("r", ch == "r"); k.set_editor_property("g", ch == "g"); k.set_editor_property("b", ch == "b"); k.set_editor_property("a", False)
        assert MEL.connect_material_expressions(cp, "XYZ Texture", k, ""); return k
    mr, mg, mb = mask("r", 450), mask("g", 550), mask("b", 650)
    MEL.connect_material_property(mr, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    rmin = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -450, 600)
    rmin.set_editor_property("parameter_name", "RoughMin"); rmin.set_editor_property("default_value", 0.0)
    rmx = MEL.create_material_expression(m, unreal.MaterialExpressionMax, -300, 560)
    assert MEL.connect_material_expressions(mg, "", rmx, "A"); assert MEL.connect_material_expressions(rmin, "", rmx, "B")
    MEL.connect_material_property(rmx, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mtl = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -450, 760)
    mtl.set_editor_property("parameter_name", "MetalB"); mtl.set_editor_property("default_value", 0.0)
    mm = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 700)
    MEL.connect_material_expressions(mb, "", mm, "A"); MEL.connect_material_expressions(mtl, "", mm, "B")
    MEL.connect_material_property(mm, "", unreal.MaterialProperty.MP_METALLIC)
    glo = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -450, -150)
    glo.set_editor_property("parameter_name", "Glow"); glo.set_editor_property("default_value", 0.0)
    em = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, -150)
    MEL.connect_material_expressions(col, "", em, "A"); MEL.connect_material_expressions(glo, "", em, "B")
    MEL.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    print("HV1 compiling M_HV_Surface22")
    MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    return m


def surface22(m, key, old23=False):
    """an instance made textured: its parent M_HV_Surface22 and its set's textures, tile and tint; its own normal (NORMAL23, once 960 shimmer
    or 965 made it) and roughness floor (ROUGHMIN22), specular, normal strength and desaturation; old23: the set as it was before lists 23 and
    24 (MI_HV_Asphalt23Old, rd.HvAsphalt23 0; MI_HV_Paving23Old, 965 old)"""
    b, n, p, tile, tint, metal = SURF22_OLD24.get(key, SURF22[key]) if old23 else SURF22[key]
    if not old23 and key in NORMAL23 and eal.does_asset_exist(NORMAL23[key]): n = NORMAL23[key]
    MEL.set_material_instance_parent(m, master22())
    for nm, path in (("Base", b), ("Normal", n), ("Packed", p)):
        t = unreal.load_asset(path); assert t, ("no texture", path)
        MEL.set_material_instance_texture_parameter_value(m, nm, t)
    MEL.set_material_instance_scalar_parameter_value(m, "TileCm", tile)
    MEL.set_material_instance_vector_parameter_value(m, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(m, "MetalB", metal)
    MEL.set_material_instance_scalar_parameter_value(m, "RoughMin", 0.0 if old23 else ROUGHMIN22.get(key, 0.0))
    MEL.set_material_instance_scalar_parameter_value(m, "Specular", 0.5 if old23 else SPEC23.get(key, 0.5))
    MEL.set_material_instance_scalar_parameter_value(m, "NormalStrength", 1.0 if old23 else NSTR23.get(key, 1.0))
    MEL.set_material_instance_scalar_parameter_value(m, "Desat", 0.0 if old23 else DESAT24.get(key, 0.0))


def materials():
    """the surface material, the shield's, and every instance (saved), as {key: instance}, the shield under 'shield'; the keys of SURF22
    textured (the list of 2026-12-03), the others flat colours"""
    surf = master(); shield = shield_master()
    out = {"shield": shield}
    for k, spec in MATS.items():
        name, rgb, metal, rough = spec[:4]; glow = spec[4] if len(spec) > 4 else 0.0
        path = HV + "/" + name
        if not eal.does_asset_exist(path): AT.create_asset(name, HV, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        m = unreal.load_asset(path)
        if k in SURF22: surface22(m, k)
        else:
            MEL.set_material_instance_parent(m, surf)
            MEL.set_material_instance_vector_parameter_value(m, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
            MEL.set_material_instance_scalar_parameter_value(m, "Metallic", metal)
            MEL.set_material_instance_scalar_parameter_value(m, "Roughness", rough)
        MEL.set_material_instance_scalar_parameter_value(m, "Glow", glow)
        MEL.update_material_instance(m); eal.save_loaded_asset(m, False)
        out[k] = m
    for k, name in MATS22.items():
        path = HV + "/" + name
        if not eal.does_asset_exist(path): AT.create_asset(name, HV, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        m = unreal.load_asset(path); surface22(m, k)
        MEL.update_material_instance(m); eal.save_loaded_asset(m, False)
        out[k] = m
    return out


def boxes(name, parts, mat, rebuild=False):
    """a mesh merged from boxes (x0, x1, y0, y1, z0, z1, material key), its pivot the world's origin, saved under HVM; made
    again with rebuild. Returns None when the merge made nothing"""
    path = f"{HVM}/{name}"
    if eal.does_asset_exist(path) and not rebuild: return unreal.load_asset(path)
    if eal.does_asset_exist(path): eal.delete_asset(path)
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    acts = []
    for (x0, x1, y0, y1, z0, z1, mk) in parts:
        a = eas.spawn_actor_from_object(cube, V((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
        a.set_actor_scale3d(V(max(x1 - x0, 0.2) / 100.0, max(y1 - y0, 0.2) / 100.0, max(z1 - z0, 0.2) / 100.0))
        a.static_mesh_component.set_material(0, mat[mk])
        acts.append(a)
    merge(acts, name)
    m = unreal.load_asset(path)
    if m: eal.save_loaded_asset(m, False)
    return m


def merge(acts, name):
    """the actors' static meshes merged into HVM/name (the merge puts "SM_" before the name it is given), the actors destroyed"""
    o = unreal.MergeStaticMeshActorsOptions()
    o.set_editor_property("base_package_name", f"{HVM}/{name[3:]}"); o.set_editor_property("destroy_source_actors", True); o.set_editor_property("spawn_merged_actor", False)
    ms = o.get_editor_property("mesh_merging_settings")
    ms.set_editor_property("pivot_type", unreal.MeshMergePivotType.WORLD_ORIGIN); ms.set_editor_property("merge_physics_data", True)
    ms.set_editor_property("merge_materials", False); ms.set_editor_property("generate_light_map_uv", False)
    o.set_editor_property("mesh_merging_settings", ms)
    unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).merge_static_mesh_actors(acts, o)
    for a in acts:
        try: a.destroy_actor()
        except Exception: pass
