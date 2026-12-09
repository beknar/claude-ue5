"""The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 8: Heaven's towers (C++ RD/RDList25f.cpp).
(The plan names this stage 968_improvements25.py tower; PR 12 makes 968_improvements25.py for its menu on another branch, so this one has a number
of its own.)

    972_towers25.py tower   heaven_tower's generator (it opens brokenspire to read, then heaven_tower, and saves heaven_tower):
        - TowerSurfaces25: list 23's surfaces (960 surfaces' MI_HV23_Floor_<surface>, MI_HV23_Paint_<paint>, MI_HV23_Ceiling under
          /Game/RandomDungeon/Heaven/Surfaces23) by key "Floor23.<surface>", "Paint.<paint>", "Ceil23": the tower's floors, walls and ceilings
          (rd.TowerSurf25);
        - Tower.CeilingLight25: the tower's ceiling light with its lit face at 1.5 (M_HT25_Light: 948's M_HT24_Light glowed at 6);
        - the signs: Tower.Sign25_<KEY> (MEN, WOMEN, ALLGENDER, CONF_A..D, CONF_1..3, BOARDROOM, EXIT, NAME_<tower>), a plane facing +X on z 0 in
          M_HT25_SignFace (the picture its base colour, a glow), from blender_numpy/tower25_signs.py's pictures in SourceArt/heaven_tower/signs25;
        - TowerFolk25: brokenspire's townsfolk of Heaven (their bodies, parts, dyes, idle, walk and work clips), TowerReach25 its TownWorkReach;
        - the instanced-mesh usage of the materials laid.
    972_towers25.py town    brokenspire's generator: Heaven.TowerName25_NAME_<tower> (each tower's name over its door in the street), saved.

Run `python pipeline/blender_numpy/tower25_signs.py claude_ue5/SourceArt/heaven_tower/signs25` first (Pillow: the amv-maker venv), and 960
surfaces before `tower`; then 869 (the new pieces' materials' usage). Run on the editor with any level open, play stopped.
Args: parts, comma separated."""
import os, sys
import unreal

V = unreal.Vector
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
WILD = "/Game/RandomDungeon/Maps/brokenspire"
TOWER = "/Game/RandomDungeon/Maps/heaven_tower"
OWN = "/Game/RandomDungeon/HeavenTower"
SIGNS = OWN + "/Signs25"
S23 = "/Game/RandomDungeon/Heaven/Surfaces23"
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "heaven_tower", "signs25"))
# (RDList23i.cpp's and 960's names: change one, change the others)
FLOORS = ["TileWhite", "TileGrey", "TileBeige", "CarpetGrey", "CarpetBeige", "CarpetTaupe", "WoodLight", "WoodNatural", "Terrazzo", "TileDark", "Concrete"]
PAINTS = ["White", "OffWhite", "LightGrey", "Greige"]
# (each sign's plate in cm (wide, high) and its glow; the pictures are 512 x 192 and 1024 x 224)
def plate_of(key):
    if key.startswith("NAME_"): return 240.0, 52.5, 0.6
    if key == "EXIT": return 60.0, 22.5, 2.0
    return 50.0, 18.75, 0.35
REPORT = []


def open_map(path):
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(path + "."): les.load_level(path)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def mat_once(name, build):
    """a material of our own made once and kept (the level's pieces point at it: PR #125's rule)"""
    path = OWN + "/" + name
    if EAL.does_asset_exist(path): return unreal.load_asset(path)
    m = AT.create_asset(name, OWN, unreal.Material, unreal.MaterialFactoryNew())
    build(m)
    print(f"972 the material {name}: its last compile follows")
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    return m


def build_face(m):
    m.set_editor_property("used_with_instanced_static_meshes", True)
    t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0); t.set_editor_property("parameter_name", "Face")
    g = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 250); g.set_editor_property("parameter_name", "Glow"); g.set_editor_property("default_value", 0.5)
    mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 150)
    assert MEL.connect_material_expressions(t, "RGB", mul, "A") and MEL.connect_material_expressions(g, "", mul, "B")
    r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 300); r.set_editor_property("r", 0.45)
    assert MEL.connect_material_property(t, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    assert MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)


def build_light(m):
    # (948's M_HT24_Light (unlit, its colour times 6) at list 23's panel glow, 1.5)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(1.0 * 1.5, 0.97 * 1.5, 0.9 * 1.5, 1.0))
    assert MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)


def sign_pieces(prefix):
    """the signs' pictures imported (T_HT25_Sign_<KEY>), their instances of M_HT25_SignFace, and a piece each named prefix + KEY: the engine's
    plane turned to face +X (as 946's faces, turned a quarter), its width along Y, its foot on z 0, 1 cm before its origin"""
    files = sorted(f for f in os.listdir(SA) if f.startswith("sign_") and f.endswith(".png")) if os.path.isdir(SA) else []
    assert len(files) >= 24, f"972: {len(files)} pictures in {SA} (run blender_numpy/tower25_signs.py there first)"
    if not EAL.does_directory_exist(SIGNS): EAL.make_directory(SIGNS)
    base = mat_once("M_HT25_SignFace", build_face)
    plane = unreal.load_asset("/Engine/BasicShapes/Plane")
    r = unreal.MathLibrary.compose_rotators(unreal.MathLibrary.make_rot_from_zx(V(0, 1, 0), V(1, 0, 0)), unreal.Rotator(roll=0.0, pitch=0.0, yaw=-90.0))
    out = {}
    for f in files:
        key = f[5:-4]
        tp = f"{SIGNS}/T_HT25_Sign_{key}"
        # (imported each run: a picture painted again replaces its texture)
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(SA, f)); t.set_editor_property("destination_path", SIGNS)
        t.set_editor_property("destination_name", "T_HT25_Sign_" + key); t.set_editor_property("replace_existing", True)
        t.set_editor_property("automated", True); t.set_editor_property("save", True)
        AT.import_asset_tasks([t])
        tex = unreal.load_asset(tp); assert tex, f"972: {f} was not imported"
        mp = f"{SIGNS}/MI_HT25_Sign_{key}"
        mi = unreal.load_asset(mp) if EAL.does_asset_exist(mp) else AT.create_asset(f"MI_HT25_Sign_{key}", SIGNS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        w, h, glow = plate_of(key)
        MEL.set_material_instance_parent(mi, base)
        MEL.set_material_instance_texture_parameter_value(mi, "Face", tex)
        MEL.set_material_instance_scalar_parameter_value(mi, "Glow", glow)
        MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
        tv = {str(x.parameter_info.name): (x.parameter_value.get_name() if x.parameter_value else None) for x in mi.get_editor_property("texture_parameter_values")}
        assert tv.get("Face") == tex.get_name(), (key, tv)
        p = unreal.RDPiece(); p.mesh = plane; p.collision = False; p.material = mi
        p.adjust = unreal.Transform(V(1.0, 0.0, h * 0.5), r, V(w / 100.0, h / 100.0, 1.0)); p.size = V(2.0, w, h)
        out[prefix + key] = p
    # (the turn checked: the plane's face (+Z) must look along +X, its width (local X) along Y, its height (local Y) along Z)
    nz = unreal.MathLibrary.get_up_vector(r)          # (the plane's +Z, its face)
    ny = unreal.MathLibrary.get_right_vector(r)       # (the plane's +Y, its picture's height)
    assert nz.x > 0.99 and abs(ny.z) > 0.99, ("972: the sign's turn", nz, ny)
    REPORT.append(f"signs: {len(out)} pieces {prefix}<KEY>; face {nz}, height axis {ny}")
    return out


def tower(folk, reach):
    g = open_map(TOWER)
    pcs = g.get_editor_property("tower_pieces24")
    # ---- the surfaces
    surf = {}; miss = []
    for k in FLOORS:
        a = f"{S23}/MI_HV23_Floor_{k}"
        if EAL.does_asset_exist(a): surf[unreal.Name("Floor23." + k)] = unreal.load_asset(a)
        else: miss.append(a)
    for k in PAINTS:
        a = f"{S23}/MI_HV23_Paint_{k}"
        if EAL.does_asset_exist(a): surf[unreal.Name("Paint." + k)] = unreal.load_asset(a)
        else: miss.append(a)
    a = f"{S23}/MI_HV23_Ceiling"
    if EAL.does_asset_exist(a): surf[unreal.Name("Ceil23")] = unreal.load_asset(a)
    else: miss.append(a)
    assert not miss, f"972 tower: no {miss} (960 surfaces first)"
    g.set_editor_property("tower_surfaces25", surf)
    REPORT.append(f"tower: {len(surf)} surfaces")
    # ---- the dimmed ceiling light
    src = pcs.get(unreal.Name("Tower.CeilingLight"))
    assert src and src.mesh, "972 tower: no Tower.CeilingLight (948 level first)"
    q = unreal.RDPiece(); q.import_text(src.export_text()); q.material = mat_once("M_HT25_Light", build_light)
    pcs[unreal.Name("Tower.CeilingLight25")] = q
    REPORT.append(f"tower: Tower.CeilingLight25 = {src.mesh.get_name()} in M_HT25_Light, size {[round(x, 1) for x in (q.size.x, q.size.y, q.size.z)]}")
    # ---- the signs
    for k, p in sign_pieces("Tower.Sign25_").items(): pcs[unreal.Name(k)] = p
    g.set_editor_property("tower_pieces24", pcs)
    # ---- the people
    g.set_editor_property("tower_folk25", folk)
    g.set_editor_property("tower_reach25", reach)
    got = g.get_editor_property("tower_pieces24")
    for k in ("Tower.CeilingLight25", "Tower.Sign25_EXIT", "Tower.Sign25_MEN", "Tower.Sign25_NAME_MERIDIAN"):
        assert got.get(unreal.Name(k)) and got.get(unreal.Name(k)).mesh, f"972 tower: {k} not on heaven_tower after writing"
    assert len(g.get_editor_property("tower_folk25")) == len(folk), "972 tower: the people not written"
    # ---- the materials' instanced-mesh usage (a package draws without it in the default)
    n = 0
    for m in list(surf.values()) + [q.material, unreal.load_asset(OWN + "/M_HT25_SignFace")]:
        b = m.get_base_material() if m else None
        if b and b.get_path_name().startswith("/Game/") and not b.get_editor_property("used_with_instanced_static_meshes"):
            b.set_editor_property("used_with_instanced_static_meshes", True); MEL.recompile_material(b); EAL.save_loaded_asset(b, False); n += 1
    REPORT.append(f"tower: {len(folk)} people (TowerFolk25), reach {dict((str(k), round(v, 1)) for k, v in reach.items())}; usage set on {n} base materials")
    g.modify(); les.save_current_level()


def town(g):
    pcs = g.get_editor_property("pieces")
    names = {k: p for k, p in sign_pieces("Heaven.TowerName25_").items() if k.startswith("Heaven.TowerName25_NAME_")}
    for k, p in names.items(): pcs[unreal.Name(k)] = p
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    assert all(got.get(unreal.Name(k)) for k in names), "972 town: the names not on brokenspire after writing"
    REPORT.append(f"town: {len(names)} names: {', '.join(sorted(names))}")
    g.modify(); les.save_current_level()


def heaven_folk(g):
    """brokenspire's townsfolk of Heaven copied (their structs whole), and its TownWorkReach"""
    out = []; clips = {}
    for d in g.get_editor_property("townsfolk"):
        if str(d.get_editor_property("town")) != "Heaven" or not d.get_editor_property("mesh"): continue
        c = unreal.RDTownsfolkDef(); c.import_text(d.export_text())
        out.append(c)
        for k in c.get_editor_property("work_clips").keys(): clips[str(k)] = clips.get(str(k), 0) + 1
    reach = {}
    for k, v in g.get_editor_property("town_work_reach").items(): reach[k] = float(v)
    REPORT.append(f"folk: {len(out)} of Heaven; their work clips {clips}")
    assert out, "972: brokenspire has no townsfolk of Heaven (908 / 946 first)"
    return out, reach


def run(parts):
    folk = reach = None
    if "town" in parts or "tower" in parts:
        g = open_map(WILD)
        folk, reach = heaven_folk(g)
        if "town" in parts: town(g)
        del g
    if "tower" in parts: tower(folk, reach)
    for l in REPORT: print("972", l)
    unreal.log("972 done: " + " | ".join(REPORT)[:3000])


run([p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p])
for _n in [n for n in list(globals()) if not n.startswith("__") and n not in ("unreal", "gc")]: del globals()[_n]
import gc; gc.collect()
