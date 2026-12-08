"""971: the user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 7: the datacentres' racks made in
Blender. (A file of its own: 969 is the same list's animals, made on another branch.)

    971_racks25.py racks [check]
        - imports pipeline/blender_numpy/racks25.py's six designs (claude_ue5/SourceArt/list25/racks25/<Design>.fbx, their measures in
          SourceArt/list25/racks25.json) under /Game/RandomDungeon/Heaven/Racks25 as SM_ServerRack25_<Design>, and the atlas
          T_Rack25_Base (sRGB) and T_Rack25_Mask (linear: R occlusion, G roughness, B metallic);
        - each mesh's slot Rack25_Body in M_Rack25 (the atlas), its slot Rack25_LED in MI_RackLed25 of M_RackLed25: list 24's blink
          (M_RackBlink24's hash of a unit, the material's time and the instance's random: no tick) on the lights' own UV cells: a light's
          colour floor(u * 4) (green, amber, blue, white), its unit floor(u * 256) + 256 floor(v * 256), v < 0.5 lit steady (power, displays),
          v >= 0.5 blinking at its own rate and phase; a simple box for its collision; each mesh's bounds checked against SM_server's (1 cm);
        - the pieces, each one of racks25.json's eight slots: on heaven_tower Tower.ServerRack25_<n> (Tower.ServerRack's entry as text, its mesh
          the design's), on brokenspire Heaven.ServerRack25_<n> (959's Heaven.ServerRack23 as text); the code takes them under rd.Racks25
          (C++ RD/RDList25k.cpp) by a hash of the rack's row stepped along it; rd.Racks25 0 lays list 24's racks (966's) as before.
        Made again in place, never deleted (the levels' pieces point at them). check: import and report, nothing written on the levels.
    Make the racks first:  blender -b -P pipeline/blender_numpy/racks25.py -- claude_ue5/SourceArt/list25/racks25 [--render <dir>]
    Then 869 (the materials' usage for a package).
Run on the editor with any level open (it opens heaven_tower, then brokenspire, and saves each)."""
import os, sys, json, gc
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else ["racks"]
CHECK = "check" in sys.argv[1:]
REPORT = []
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list25"))
SRC = os.path.join(SA, "racks25")
J = json.load(open(os.path.join(SA, "racks25.json"), encoding="utf-8"))
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
MAP = "/Game/RandomDungeon/Maps/brokenspire"
TOWER = "/Game/RandomDungeon/Maps/heaven_tower"
OWN = "/Game/RandomDungeon/Heaven/Racks25"

# (the lights: Strength the emission of a blinking light, Steady's share for the lit-steady ones (the displays are large); Dark the share of
# blinking lights unlit; Rate the blinks a second about which each light's own is drawn (0.4 to 3 times); Duty the share of a blink lit;
# Low the level between blinks)
LED = {"Seed": 5.0, "Rate": 3.0, "Dark": 0.15, "Duty": 0.5, "Low": 0.0, "Strength": 30.0, "Steady": 0.35}
COLOURS = {"Green": (0.10, 1.0, 0.22), "Amber": (1.0, 0.45, 0.03), "Blue": (0.12, 0.40, 1.0), "White": (0.90, 0.95, 1.0)}
LED_HLSL = """
float2 c = floor(UV * 256.0);
float col = floor(UV.x * 4.0);
float unit = c.x + c.y * 256.0;
float blink = UV.y >= 0.5 ? 1.0 : 0.0;
float h = frac(sin(unit * 12.9898 + Seed * 78.233 + R * 37.719) * 43758.5453);
float h2 = frac(h * 7.13 + R * 3.1);
float lit = blink > 0.5 ? step(Dark, h) : Steady;
float rate = Rate * (0.4 + 2.6 * h2);
float ph = frac(T * rate + h2);
float on = blink > 0.5 ? (ph < Duty ? 1.0 : Low) : 1.0;
float3 C = col < 0.5 ? Green.rgb : (col < 1.5 ? Amber.rgb : (col < 2.5 ? Blue.rgb : White.rgb));
return C * (lit * on);
"""


def asset_material(name):
    # (made again in place, never deleted: the meshes' slots point at it (PR #125's rule))
    path = OWN + "/" + name
    if EAL.does_asset_exist(path):
        m = unreal.load_asset(path); MEL.delete_all_material_expressions(m); return m
    return AT.create_asset(name, OWN, unreal.Material, unreal.MaterialFactoryNew())


def usage(m):
    m.set_editor_property("used_with_instanced_static_meshes", True)
    try: m.set_editor_property("used_with_nanite", True)
    except Exception as e_: REPORT.append(f"used_with_nanite not set on {m.get_name()} ({e_})")


def scalar(m, name, v, x, y):
    s = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    s.set_editor_property("parameter_name", name); s.set_editor_property("default_value", float(v)); return s


def import_texture(fname, name, linear):
    tk = unreal.AssetImportTask(); tk.filename = os.path.join(SRC, fname); tk.destination_path = OWN; tk.destination_name = name
    tk.replace_existing = True; tk.automated = True; tk.save = False
    AT.import_asset_tasks([tk])
    t = unreal.load_asset(f"{OWN}/{name}")
    assert t, f"971: {fname} not imported"
    if linear:
        t.set_editor_property("srgb", False); t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    EAL.save_loaded_asset(t, False)
    REPORT.append(f"texture {name}: {t.blueprint_get_size_x()} x {t.blueprint_get_size_y()}, sRGB {t.get_editor_property('srgb')}")
    return t


def body_material(base, mask):
    m = asset_material("M_Rack25"); usage(m)
    b = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, -200)
    b.set_editor_property("parameter_name", "Base"); b.set_editor_property("texture", base); b.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    k = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 150)
    k.set_editor_property("parameter_name", "Mask"); k.set_editor_property("texture", mask); k.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    assert MEL.connect_material_property(b, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    assert MEL.connect_material_property(k, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    assert MEL.connect_material_property(k, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    assert MEL.connect_material_property(k, "B", unreal.MaterialProperty.MP_METALLIC)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    return m


def led_material():
    m = asset_material("M_RackLed25"); usage(m)
    bc = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -500, -300)
    bc.set_editor_property("constant", unreal.LinearColor(0.02, 0.02, 0.02, 1))
    assert MEL.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    ro = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -500, -200); ro.set_editor_property("r", 0.25)
    assert MEL.connect_material_property(ro, "", unreal.MaterialProperty.MP_ROUGHNESS)
    uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1300, 0)
    tm = MEL.create_material_expression(m, unreal.MaterialExpressionTime, -1300, 100)
    pr = MEL.create_material_expression(m, unreal.MaterialExpressionPerInstanceRandom, -1300, 200)
    cu = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -700, 300)
    names = ("UV", "T", "R", "Seed", "Rate", "Dark", "Duty", "Low", "Steady", "Green", "Amber", "Blue", "White")
    ci = []
    for nm in names:
        x = unreal.CustomInput(); x.set_editor_property("input_name", nm); ci.append(x)
    cu.set_editor_property("inputs", ci)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("code", LED_HLSL)
    srcs = {"UV": uv, "T": tm, "R": pr}
    y = 300
    for nm in ("Seed", "Rate", "Dark", "Duty", "Low", "Steady"):
        srcs[nm] = scalar(m, nm, LED[nm], -1300, y); y += 100
    for nm, c in COLOURS.items():
        v = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -1300, y); y += 120
        v.set_editor_property("parameter_name", nm); v.set_editor_property("default_value", unreal.LinearColor(*c, 1.0)); srcs[nm] = v
    for nm in names: assert MEL.connect_material_expressions(srcs[nm], "", cu, nm), f"971: the lights' input {nm}"
    st = scalar(m, "Strength", LED["Strength"], -700, 600)
    mu = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 400)
    assert MEL.connect_material_expressions(cu, "", mu, "A") and MEL.connect_material_expressions(st, "", mu, "B")
    assert MEL.connect_material_property(mu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    print("971 the material M_RackLed25: its last compile follows")
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    path = OWN + "/MI_RackLed25"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset("MI_RackLed25", OWN, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", m)
    MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    return mi


def import_mesh(fbx, name, body, led, ref_box):
    o = unreal.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False
    o.static_mesh_import_data.generate_lightmap_u_vs = False
    tk = unreal.AssetImportTask(); tk.filename = os.path.join(SRC, fbx); tk.destination_path = OWN; tk.destination_name = name
    tk.replace_existing = True; tk.automated = True; tk.save = False; tk.options = o
    AT.import_asset_tasks([tk])
    m = unreal.load_asset(f"{OWN}/{name}")
    assert m, f"971: {fbx} not imported"
    mats = list(m.get_editor_property("static_materials")); seen = []
    for i, sm in enumerate(mats):
        slot = str(sm.get_editor_property("material_slot_name")); seen.append(slot)
        if slot.startswith("Rack25_Body"): m.set_material(i, body)
        elif slot.startswith("Rack25_LED"): m.set_material(i, led)
        else: raise AssertionError(f"971: {name}'s slot {slot} is neither Rack25_Body nor Rack25_LED")
    assert any(s.startswith("Rack25_LED") for s in seen) and any(s.startswith("Rack25_Body") for s in seen), f"971: {name}'s slots {seen}"
    # (a box round it for its collision: the rack is a box; its own triangles would be thousands of tiny faces)
    unreal.EditorStaticMeshLibrary.remove_collisions(m)
    unreal.EditorStaticMeshLibrary.add_simple_collisions(m, unreal.ScriptingCollisionShapeType.BOX)
    bs = m.get_editor_property("body_setup")
    if bs: bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    EAL.save_loaded_asset(m, False)
    b = m.get_bounding_box()
    d = max(abs(b.min.x - ref_box.min.x), abs(b.min.y - ref_box.min.y), abs(b.min.z - ref_box.min.z),
            abs(b.max.x - ref_box.max.x), abs(b.max.y - ref_box.max.y), abs(b.max.z - ref_box.max.z))
    assert d < 1.0, f"971: {name}'s bounds {b.min} .. {b.max} are {d:.2f} cm off SM_server's {ref_box.min} .. {ref_box.max}"
    REPORT.append(f"{name}: {seen}, bounds {round(b.max.x - b.min.x, 1)} x {round(b.max.y - b.min.y, 1)} x {round(b.max.z - b.min.z, 1)} "
                  f"({d:.2f} cm off SM_server's), triangles {J['designs'][name.replace('SM_ServerRack25_', '')]['triangles']}")
    return m


def write_pieces(table_get, table_set, base_name, prefix, meshes):
    tp = table_get()
    base = tp.get(unreal.Name(base_name))
    assert base and base.mesh, f"971: no {base_name} (948 / 959 pieces first)"
    txt = base.export_text()
    for k in [k for k in tp.keys() if str(k).startswith(prefix)]: tp.pop(k)
    for i, design in enumerate(J["slots"]):
        p = unreal.RDPiece(); p.import_text(txt); p.mesh = meshes[design]; p.material = None
        tp[unreal.Name(f"{prefix}{i}")] = p
    table_set(tp)
    got = table_get()
    for i, design in enumerate(J["slots"]):
        q = got.get(unreal.Name(f"{prefix}{i}"))
        assert q and q.mesh == meshes[design], f"971: {prefix}{i} read back other than written"
    REPORT.append(f"{prefix}0..{len(J['slots']) - 1} = {J['slots']} (from {base_name}: size {round(base.size.x)} x {round(base.size.y)} x {round(base.size.z)})")


def racks():
    src = unreal.load_asset("/Game/Data_Center/Meshes/Server/SM_server")
    assert src, "971: no /Game/Data_Center/Meshes/Server/SM_server"
    ref = src.get_bounding_box()
    base = import_texture("T_Rack25_Base.png", "T_Rack25_Base", False)
    mask = import_texture("T_Rack25_Mask.png", "T_Rack25_Mask", True)
    body = body_material(base, mask); led = led_material()
    meshes = {}
    for design, D in J["designs"].items():
        meshes[design] = import_mesh(D["fbx"], "SM_ServerRack25_" + design, body, led, ref)
    missing = [d for d in J["slots"] if d not in meshes]
    assert not missing, f"971: slots name designs not made: {missing}"
    if CHECK: REPORT.append("check: nothing written on the levels"); return
    # ---- the tower level's pieces
    les.load_level(TOWER)
    world = ues.get_editor_world()
    tg = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    write_pieces(lambda: tg.get_editor_property("tower_pieces24"), lambda t: tg.set_editor_property("tower_pieces24", t), "Tower.ServerRack", "Tower.ServerRack25_", meshes)
    tg.modify(); les.save_current_level()
    del tg
    gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    # ---- brokenspire's pieces
    les.load_level(MAP)
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    write_pieces(lambda: g.get_editor_property("pieces"), lambda t: g.set_editor_property("pieces", t), "Heaven.ServerRack23", "Heaven.ServerRack25_", meshes)
    g.modify(); les.save_current_level()
    del g


try:
    for part in ARGS:
        if part == "racks": racks()
        elif part == "check": pass
        else: raise ValueError(f"971: no part {part}")
finally:
    print("971 report:\n" + "\n".join(REPORT))
    del J
    gc.collect()
