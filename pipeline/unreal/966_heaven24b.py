"""966: the user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 5: Heaven's buildings, by part.

    966_heaven24b.py racks   the datacentres' machines (C++ RD/RDList24e.cpp, rd.Racks24): "some lights will blink" and the racks of more than one
        fill. The Data_Center pack's rack (SM_server in MI_server, its emissive a steady texture) is copied four times under
        /Game/RandomDungeon/Heaven/Racks24 as SM_ServerRack24_<n>, each with its MI_server slot in MI_RackBlink24_<n>: a material of our own,
        M_RackBlink24, built from MI_server's own textures (base colour, normal, AORM, emissive) whose emissive is lit unit by unit (rows of
        the emissive texture's coordinates) on and off at a rate and phase each unit and each rack draws from the material's time and the
        instance's random (no tick): Seed, Rate, Dark (the share of units dark), Duty, Low (the off level), Tint, Strength, by variant. The
        copies are written as pieces: on heaven_tower Tower.ServerRack24_<n> (Tower.ServerRack's entry as text, its mesh the copy), on
        brokenspire Heaven.ServerRack24_<n> (959's Heaven.ServerRack23 as text, its mesh the copy); the code picks one by a hash per rack.
        Made again in place, never deleted (the levels' pieces point at them). Prints MI_server's parameters and each slot replaced.
        Then 869 (the copies' materials' usage for a package).
Run on the editor with any level open (it opens heaven_tower, then brokenspire, and saves each)."""
import os, sys, gc
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else ["racks"]
REPORT = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
AR = unreal.AssetRegistryHelpers.get_asset_registry()
MAP = "/Game/RandomDungeon/Maps/brokenspire"
TOWER = "/Game/RandomDungeon/Maps/heaven_tower"
OWN = "/Game/RandomDungeon/Heaven/Racks24"

# (the machines: their units' lights by variant. Tint multiplies the pack's own emissive colour, each of a brightness (Rec. 709 luma) of
# 1.2 or more (PR 5's run: the green and blue variants' tints darkened their lights, and their fronts read no brighter than their backs);
# Dark the share of units unlit; Rate the blinks a second about which each unit's own rate is drawn (0.6 to 2 times); Duty the share of a
# blink lit; Low the level between blinks (0: off, so a blink is seen: the run saw 0.1 to 1.2 % of a rack's pixels change on three of the
# four); Strength times MI_server's own emission)
VARIANTS = [
    {"Seed": 1.0, "Rate": 2.0, "Dark": 0.10, "Duty": 0.50, "Low": 0.0, "Strength": 4.0, "Tint": (0.90, 1.40, 0.95)},
    {"Seed": 2.0, "Rate": 1.6, "Dark": 0.15, "Duty": 0.50, "Low": 0.0, "Strength": 4.0, "Tint": (1.00, 1.25, 1.90)},
    {"Seed": 3.0, "Rate": 2.6, "Dark": 0.15, "Duty": 0.45, "Low": 0.0, "Strength": 4.0, "Tint": (1.50, 1.25, 0.80)},
    {"Seed": 4.0, "Rate": 1.8, "Dark": 0.25, "Duty": 0.55, "Low": 0.0, "Strength": 4.0, "Tint": (1.20, 1.20, 1.20)},
]
for _v in VARIANTS:
    assert 0.2126 * _v["Tint"][0] + 0.7152 * _v["Tint"][1] + 0.0722 * _v["Tint"][2] >= 1.2, _v

# (units: bands of the emissive's coordinates, 16 down and 3 across, large enough to change many pixels at a blink)
BLINK_HLSL = """
float row = floor(UV.y * 16.0) + floor(UV.x * 3.0) * 97.0;
float h = frac(sin(row * 12.9898 + Seed * 78.233 + R * 37.719) * 43758.5453);
float lit = step(Dark, h);
float h2 = frac(h * 7.13 + R * 3.1);
float rate = Rate * (0.6 + 1.4 * h2);
float ph = frac(T * rate + h2);
return lit * (ph < Duty ? 1.0 : Low);
"""


def find_asset(name, under="/Game/Data_Center"):
    hits = [a for a in AR.get_assets_by_path(under, recursive=True) if str(a.asset_name) == name]
    assert hits, f"966: no {name} under {under}"
    return unreal.load_asset(str(hits[0].package_name) + "." + name)


def sampler_for(tex):
    cs = tex.get_editor_property("compression_settings")
    T = unreal.TextureCompressionSettings; S = unreal.MaterialSamplerType
    if cs == T.TC_NORMALMAP: return S.SAMPLERTYPE_NORMAL
    if cs == T.TC_MASKS: return S.SAMPLERTYPE_MASKS
    if cs == T.TC_GRAYSCALE: return S.SAMPLERTYPE_GRAYSCALE if tex.get_editor_property("srgb") else S.SAMPLERTYPE_LINEAR_GRAYSCALE
    return S.SAMPLERTYPE_COLOR if tex.get_editor_property("srgb") else S.SAMPLERTYPE_LINEAR_COLOR


def server_textures(mi):
    """MI_server's own textures by their role (its parameters' values, else the pack's T_server_* by name), and its emissive strength"""
    tx = {}
    for v in mi.get_editor_property("texture_parameter_values"):
        t = v.get_editor_property("parameter_value"); n = str(v.get_editor_property("parameter_info").get_editor_property("name"))
        REPORT.append(f"racks: MI_server texture {n} = {t.get_name() if t else None}")
        if not t: continue
        tn = t.get_name().lower()
        if tn.endswith("_aorm"): tx.setdefault("aorm", t)
        elif tn.endswith("_n"): tx.setdefault("n", t)
        elif tn.endswith("_e"): tx.setdefault("e", t)
        elif tn.endswith("_d"): tx.setdefault("d", t)
    for k, nm in (("d", "T_server_D"), ("n", "T_server_N"), ("aorm", "T_server_AORM"), ("e", "T_server_E")):
        if k not in tx: tx[k] = find_asset(nm); REPORT.append(f"racks: {k} taken by name: {nm}")
    strength = 1.0
    for v in mi.get_editor_property("scalar_parameter_values"):
        n = str(v.get_editor_property("parameter_info").get_editor_property("name")); x = float(v.get_editor_property("parameter_value"))
        REPORT.append(f"racks: MI_server scalar {n} = {x}")
        if "emiss" in n.lower(): strength = max(strength, x)
    for v in mi.get_editor_property("vector_parameter_values"):
        REPORT.append(f"racks: MI_server vector {v.get_editor_property('parameter_info').get_editor_property('name')} = {v.get_editor_property('parameter_value')}")
    return tx, strength


def mat_asset(name):
    # (made again in place, never deleted: the copies' slots point at it (PR #125's rule))
    path = OWN + "/" + name
    if EAL.does_asset_exist(path):
        m = unreal.load_asset(path); MEL.delete_all_material_expressions(m); return m
    return AT.create_asset(name, OWN, unreal.Material, unreal.MaterialFactoryNew())


def scalar(m, name, v, x, y):
    s = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    s.set_editor_property("parameter_name", name); s.set_editor_property("default_value", float(v)); return s


def tex_param(m, name, tex, x, y):
    t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    t.set_editor_property("parameter_name", name); t.set_editor_property("texture", tex); t.set_editor_property("sampler_type", sampler_for(tex))
    return t


def blink_material(tx, strength):
    m = mat_asset("M_RackBlink24")
    m.set_editor_property("used_with_instanced_static_meshes", True)
    try: m.set_editor_property("used_with_nanite", True)
    except Exception as e_: REPORT.append(f"racks: used_with_nanite not set ({e_})")
    d = tex_param(m, "Base", tx["d"], -900, -300); n = tex_param(m, "Normal", tx["n"], -900, 0)
    a = tex_param(m, "AORM", tx["aorm"], -900, 300); e = tex_param(m, "Emissive", tx["e"], -900, 600)
    assert MEL.connect_material_property(d, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    assert MEL.connect_material_property(n, "RGB", unreal.MaterialProperty.MP_NORMAL)
    assert MEL.connect_material_property(a, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    assert MEL.connect_material_property(a, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    assert MEL.connect_material_property(a, "B", unreal.MaterialProperty.MP_METALLIC)
    # (the blink: per unit of the emissive's rows, per instance, by time)
    uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1300, 900)
    tm = MEL.create_material_expression(m, unreal.MaterialExpressionTime, -1300, 1000)
    pr = MEL.create_material_expression(m, unreal.MaterialExpressionPerInstanceRandom, -1300, 1100)
    cu = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -800, 1000)
    names = ("UV", "T", "R", "Seed", "Rate", "Dark", "Duty", "Low")
    ci = []
    for nm in names:
        x = unreal.CustomInput(); x.set_editor_property("input_name", nm); ci.append(x)
    cu.set_editor_property("inputs", ci)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    cu.set_editor_property("code", BLINK_HLSL)
    v0 = VARIANTS[0]
    srcs = {"UV": uv, "T": tm, "R": pr, "Seed": scalar(m, "Seed", v0["Seed"], -1300, 1200), "Rate": scalar(m, "Rate", v0["Rate"], -1300, 1300),
            "Dark": scalar(m, "Dark", v0["Dark"], -1300, 1400), "Duty": scalar(m, "Duty", v0["Duty"], -1300, 1500), "Low": scalar(m, "Low", v0["Low"], -1300, 1600)}
    for nm in names: assert MEL.connect_material_expressions(srcs[nm], "", cu, nm), f"966: the blink's input {nm}"
    tint = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -800, 750)
    tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    st = scalar(m, "Strength", strength, -800, 850)
    m1 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -550, 650)
    assert MEL.connect_material_expressions(e, "RGB", m1, "A") and MEL.connect_material_expressions(tint, "", m1, "B")
    m2 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -400, 700)
    assert MEL.connect_material_expressions(m1, "", m2, "A") and MEL.connect_material_expressions(st, "", m2, "B")
    m3 = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 750)
    assert MEL.connect_material_expressions(m2, "", m3, "A") and MEL.connect_material_expressions(cu, "", m3, "B")
    assert MEL.connect_material_property(m3, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    print("966 the material M_RackBlink24: its last compile follows")
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    return m


def variant_mi(parent, i, v, strength):
    name = f"MI_RackBlink24_{i}"; path = OWN + "/" + name
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(name, OWN, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    for k in ("Seed", "Rate", "Dark", "Duty", "Low"): MEL.set_material_instance_scalar_parameter_value(mi, k, float(v[k]))
    MEL.set_material_instance_scalar_parameter_value(mi, "Strength", float(strength * v["Strength"]))
    MEL.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(*v["Tint"], 1.0))
    MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    # (read back: set_material_instance_scalar_parameter_value says False when the value is there already (907's lesson))
    got = {str(x.get_editor_property("parameter_info").get_editor_property("name")): float(x.get_editor_property("parameter_value")) for x in mi.get_editor_property("scalar_parameter_values")}
    for k in ("Seed", "Rate", "Dark", "Duty", "Low"): assert abs(got.get(k, -99) - float(v[k])) < 1e-3, f"966: {name}'s {k} read back {got.get(k)}"
    return mi


def mesh_copy(src, i, mi_server, mi):
    name = f"SM_ServerRack24_{i}"; path = OWN + "/" + name
    if not EAL.does_asset_exist(path):
        assert EAL.duplicate_asset(src.get_path_name().split(".")[0], path), f"966: {name} not copied"
    sm = unreal.load_asset(path)
    mats = list(sm.get_editor_property("static_materials"))
    n = 0
    for k, s in enumerate(mats):
        cur = s.get_editor_property("material_interface")
        # (the server's own slot: MI_server, or this copy's own blink from an earlier run)
        if cur == mi_server or (cur and cur.get_name().startswith("MI_RackBlink24_")):
            s.set_editor_property("material_interface", mi); mats[k] = s; n += 1
    assert n >= 1, f"966: {name} has no MI_server slot ({[s.get_editor_property('material_interface').get_name() if s.get_editor_property('material_interface') else None for s in mats]})"
    sm.set_editor_property("static_materials", mats)
    EAL.save_loaded_asset(sm, False)
    REPORT.append(f"racks: {name}: {n} of {len(mats)} slots in {mi.get_name()}")
    return sm


def racks():
    mi_server = find_asset("MI_server")
    src = find_asset("SM_server")
    tx, strength = server_textures(mi_server)
    M = blink_material(tx, strength)
    meshes = []
    for i, v in enumerate(VARIANTS):
        mi = variant_mi(M, i, v, strength)
        meshes.append(mesh_copy(src, i, mi_server, mi))
    # ---- the tower level's pieces
    les.load_level(TOWER)
    world = ues.get_editor_world()
    tg = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    tp = tg.get_editor_property("tower_pieces24")
    base = tp.get(unreal.Name("Tower.ServerRack"))
    assert base and base.mesh, "966: no Tower.ServerRack on heaven_tower (948 first)"
    txt = base.export_text()
    for i, sm in enumerate(meshes):
        p = unreal.RDPiece(); p.import_text(txt); p.mesh = sm
        tp[unreal.Name(f"Tower.ServerRack24_{i}")] = p
    tg.set_editor_property("tower_pieces24", tp)
    got = tg.get_editor_property("tower_pieces24")
    for i, sm in enumerate(meshes):
        q = got.get(unreal.Name(f"Tower.ServerRack24_{i}"))
        assert q and q.mesh == sm, f"966: Tower.ServerRack24_{i} read back other than written"
    REPORT.append(f"racks: heaven_tower: Tower.ServerRack24_0..{len(meshes) - 1} (size {round(base.size.x)} x {round(base.size.y)} x {round(base.size.z)})")
    tg.modify(); les.save_current_level()
    del tg, tp, got, base
    gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    # ---- brokenspire's pieces
    les.load_level(MAP)
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    pcs = g.get_editor_property("pieces")
    base = pcs.get(unreal.Name("Heaven.ServerRack23"))
    assert base and base.mesh, "966: no Heaven.ServerRack23 on brokenspire (959 pieces first)"
    txt = base.export_text()
    for i, sm in enumerate(meshes):
        p = unreal.RDPiece(); p.import_text(txt); p.mesh = sm
        pcs[unreal.Name(f"Heaven.ServerRack24_{i}")] = p
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for i, sm in enumerate(meshes):
        q = got.get(unreal.Name(f"Heaven.ServerRack24_{i}"))
        assert q and q.mesh == sm, f"966: Heaven.ServerRack24_{i} read back other than written"
    REPORT.append(f"racks: brokenspire: Heaven.ServerRack24_0..{len(meshes) - 1} (size {round(base.size.x)} x {round(base.size.y)} x {round(base.size.z)})")
    g.modify(); les.save_current_level()
    del g, pcs, got, base


try:
    for part in ARGS:
        if part == "racks": racks()
        else: raise ValueError(f"966: no part {part}")
finally:
    print("966 report:\n" + "\n".join(REPORT))
    gc.collect()
