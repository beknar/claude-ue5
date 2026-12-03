"""The user's list of 2026-12-03 (docs/improvements22.txt; the plan docs/improvements22_plan.md): its stage, by part.

    957_improvements22.py surfaces   PR 4 (the towns' looks): Heaven's surfaces textured (heaven_kit.py's M_HV_Surface22: a pack's tileable
        base colour, normal and packed occlusion / roughness / metal laid by the world's position, tinted): its concrete, dark concrete
        ("stone"), brick, asphalt and paving instances made textured, and six new walls' (plaster, a facade's plaster, stucco, a wall with
        trim, painted, wall tiles). Every Heaven piece that wears those instances (the buildings, the city wall, the roads, the pavements)
        takes them at once: nothing is laid again.
    957_improvements22.py facings    PR 4 on brokenspire: six more facings of Heaven's buildings, "Modern4" to "Modern9" (plaster, stucco,
        painted, a wall with trim, wall tiles, a facade's plaster), the same shapes as 908's Modern2 and Modern3 (Wall, WallWindow,
        WallWindow2, Doorway, Parapet; Door, Floor, Pillar, Roof, RoofUnit shared), each window piece's see-through copy (<piece>.See21, as
        954 glass) too; the town chooses a building's facing by its kind (RDList22b.cpp). Run after 908 and 954 glass; then 869.
    957_improvements22.py doors      PR 4 on brokenspire: the medieval houses' doors stained dark (item 14): the thatch and timber houses' door
        pieces (Town.Thatch_Door, Town.Timber_Door) and the stone houses' take a material of their own (FRDPiece::Material, which the door's
        leaf now wears): a copy of the door's wood with a dark stain on its base colour (953's dye), its pack's textures kept.
    957_improvements22.py lifts      PR 5 (the lifts) on brokenspire and heaven_tower: the lifts' cars' box (the engine's cube) and materials
        (LiftBox22, LiftCarMats22: walls brushed steel, the ceiling a lit panel, a button dark and lit, the rail and frame steel); the code
        makes each car round its platform (RDList22c.cpp).
    957_improvements22.py bank       PR 6 (Heaven inside) on brokenspire: the bank's reception desk and its computer, Heaven.Reception22,
        Heaven.Monitor22, Heaven.Keyboard22, Heaven.PcTower22: the tower level's Tower.Reception, Tower.Monitor, Tower.Keyboard and Tower.PcTower
        (Office_Environment's, their fronts turned to +X by 948) copied as text from heaven_tower's generator; the code lays them (RDList22d.cpp).
    957_improvements22.py towers     PR 7 (the towers' designs) on heaven_tower: the facades' materials (TowerFacadeMats22: concrete, brick, dark
        metal, a wall with trim, tiles, plaster; heaven_kit's textured surfaces); the designs themselves are the code's (RDList22e.cpp).
Run on the editor with any level open (facings and doors open brokenspire and save it; surfaces saves the instances; lifts, bank and towers
open the maps they need)."""
import os, sys, json, importlib, zlib
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

V = unreal.Vector
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
L22 = "/Game/RandomDungeon/List22"
REPORT = []


def gen():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def set_pieces(g, add):
    pcs = g.get_editor_property("pieces")
    for k, p in add.items(): pcs[unreal.Name(k)] = p
    g.set_editor_property("pieces", pcs)


def raw(mesh, collision=True):
    p = unreal.RDPiece(); p.mesh = mesh; p.adjust = unreal.Transform()
    b = mesh.get_bounding_box()
    p.size = V(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
    p.collision = collision
    return p


# ================================================================================================ surfaces
def surfaces():
    mats = hk.materials()
    m22 = unreal.load_asset(hk.HV + "/M_HV_Surface22")
    st = MEL.get_statistics(m22)
    REPORT.append(f"surfaces: M_HV_Surface22 {st.num_pixel_shader_instructions} pixel instructions, {st.num_samplers} samplers")
    for k in hk.SURF22:
        mi = mats[k]
        par = mi.get_editor_property("parent")
        tv = {str(t.parameter_info.name): (t.parameter_value.get_name() if t.parameter_value else None) for t in mi.get_editor_property("texture_parameter_values")}
        REPORT.append(f"surfaces: {k} -> {mi.get_name()} parent {par.get_name() if par else None} {tv}")
        assert par and par.get_name() == "M_HV_Surface22", (k, par)
    return mats


# ================================================================================================ facings
# (each new facing: its wall's material key and its band's (the steel or concrete of the window frames, the parapet's rail))
FACINGS = {"Modern4": ("plaster", "steel"), "Modern5": ("stucco", "dark"), "Modern6": ("painted", "white"), "Modern7": ("trim", "steel"),
           "Modern8": ("tile", "dark"), "Modern9": ("facade", "steel")}
H = 151.0


def facings(g):
    mats = hk.materials()
    mats["glassclear"] = unreal.load_asset("/Game/RandomDungeon/Heaven/List21/M_HV_GlassClear21")
    assert mats["glassclear"], "957 facings: no M_HV_GlassClear21 (954 glass first)"
    B = lambda n, parts: hk.boxes(n, parts, mats, rebuild=True)
    pcs = g.get_editor_property("pieces")
    base = {k: pcs.get(unreal.Name(f"Modern2.{k}")) for k in ("Wall", "WallWindow", "WallWindow2", "Doorway", "Parapet", "Door", "Floor", "Pillar", "Roof", "RoofUnit")}
    for k, v in base.items(): assert v and v.mesh, f"957 facings: no Modern2.{k} (908 first)"
    add = {}
    def piece(mesh, like):
        p = raw(mesh, collision=like.collision); p.adjust = like.adjust; p.size = like.size; return p
    for setn, (wall, band) in FACINGS.items():
        sfx = setn[-1]
        add[f"{setn}.Wall"] = piece(B(f"SM_HV{sfx}_Wall", [(-20, 20, -H, H, 0, 300, wall), (20, 23, -H, H, 96, 104, band)]), base["Wall"])
        win = [(-20, 20, -H, H, 0, 90, wall), (-20, 20, -H, H, 262, 300, wall), (-20, 20, -H, -122, 90, 262, wall), (-20, 20, 122, H, 90, 262, wall),
               (-7, 7, -4, 4, 90, 262, "steel"), (-7, 7, -122, 122, 174, 180, "steel")]
        add[f"{setn}.WallWindow"] = piece(B(f"SM_HV{sfx}_Window", win + [(-4, 4, -122, 122, 90, 262, "glass")]), base["WallWindow"])
        add[f"{setn}.WallWindow.See21"] = piece(B(f"SM_HV{sfx}_Window_See21", win + [(-0.5, 0.5, -122, 122, 90, 262, "glassclear")]), base["WallWindow"])
        gw = [(-20, 20, -H, H, 0, 18, wall), (-20, 20, -H, H, 284, 300, wall), (-10, 10, -H, -146, 18, 284, "steel"), (-10, 10, 146, H, 18, 284, "steel"),
              (-8, 8, -3, 3, 18, 284, "steel")]
        add[f"{setn}.WallWindow2"] = piece(B(f"SM_HV{sfx}_GlassWall", gw + [(-4, 4, -146, 146, 18, 284, "glass")]), base["WallWindow2"])
        add[f"{setn}.WallWindow2.See21"] = piece(B(f"SM_HV{sfx}_GlassWall_See21", gw + [(-0.5, 0.5, -146, 146, 18, 284, "glassclear")]), base["WallWindow2"])
        add[f"{setn}.Doorway"] = piece(B(f"SM_HV{sfx}_Doorway", [(-20, 20, -H, -60, 0, 300, wall), (-20, 20, 60, H, 0, 300, wall), (-20, 20, -60, 60, 224, 300, wall),
                                                              (-22, 22, -64, -58, 0, 228, "steel"), (-22, 22, 58, 64, 0, 228, "steel"), (-22, 22, -64, 64, 222, 230, "steel")]), base["Doorway"])
        add[f"{setn}.Parapet"] = piece(B(f"SM_HV{sfx}_Parapet", [(-22, 8, -H, H, 0, 105, wall), (-24, 10, -H, H, 105, 112, "steel")]), base["Parapet"])
        for part in ("Door", "Floor", "Pillar", "Roof", "RoofUnit"): add[f"{setn}.{part}"] = base[part]
    set_pieces(g, add)
    REPORT.append(f"facings: {len(add)} pieces ({', '.join(sorted(FACINGS))})")


# ================================================================================================ doors
# (each house's door piece, the material it wears now, the stain: a colour and how much of it)
DOORS = {"Town.Thatch_Door": ((0.30, 0.17, 0.08), 0.85), "Town.Timber_Door": ((0.22, 0.11, 0.06), 0.8), "Town.Stone_Door": ((0.28, 0.15, 0.07), 0.6)}


def stained(src, colour, amount, tag):
    """the door's wood: a copy of its material's base with a dye on its base colour (953's), an instance of it with the source's own
    parameters (its textures, scalars, colours) and the stain"""
    base = src
    while isinstance(base, unreal.MaterialInstance): base = base.get_editor_property("parent")
    sp = base.get_path_name().split(".")[0]
    cname = "M_D22_" + base.get_name().replace("M_", "", 1) + "_" + format(zlib.crc32(sp.encode("utf-8")) & 0xffffffff, "08x")
    cpath = f"{L22}/{cname}"
    if eal.does_asset_exist(cpath): cm = unreal.load_asset(cpath)
    else:
        cm = eal.duplicate_asset(sp, cpath); assert cm, ("no copy", sp)
        node = MEL.get_material_property_input_node(cm, unreal.MaterialProperty.MP_BASE_COLOR); assert node, ("nothing into the base colour", cname)
        out = MEL.get_material_property_input_node_output_name(cm, unreal.MaterialProperty.MP_BASE_COLOR)
        de = MEL.create_material_expression(cm, unreal.MaterialExpressionDesaturation, -500, 300)
        tint = MEL.create_material_expression(cm, unreal.MaterialExpressionVectorParameter, -500, 450); tint.set_editor_property("parameter_name", "Stain22"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
        amt = MEL.create_material_expression(cm, unreal.MaterialExpressionScalarParameter, -500, 650); amt.set_editor_property("parameter_name", "StainAmount22"); amt.set_editor_property("default_value", 0.0)
        two = MEL.create_material_expression(cm, unreal.MaterialExpressionConstant, -500, 550); two.set_editor_property("r", 2.0)
        m1 = MEL.create_material_expression(cm, unreal.MaterialExpressionMultiply, -300, 350)
        m2 = MEL.create_material_expression(cm, unreal.MaterialExpressionMultiply, -200, 450)
        lp = MEL.create_material_expression(cm, unreal.MaterialExpressionLinearInterpolate, -100, 300)
        assert MEL.connect_material_expressions(node, out, de, "")
        assert MEL.connect_material_expressions(de, "", m1, "A") and MEL.connect_material_expressions(tint, "", m1, "B")
        assert MEL.connect_material_expressions(m1, "", m2, "A") and MEL.connect_material_expressions(two, "", m2, "B")
        assert MEL.connect_material_expressions(node, out, lp, "A") and MEL.connect_material_expressions(m2, "", lp, "B") and MEL.connect_material_expressions(amt, "", lp, "Alpha")
        assert MEL.connect_material_property(lp, "", unreal.MaterialProperty.MP_BASE_COLOR)
        cm.set_editor_property("used_with_instanced_static_meshes", True)
        MEL.recompile_material(cm); eal.save_loaded_asset(cm, False)
    name = f"MI_D22_{tag}"; path = f"{L22}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, L22, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, cm)
    if isinstance(src, unreal.MaterialInstance):
        for t in src.get_editor_property("texture_parameter_values"): MEL.set_material_instance_texture_parameter_value(mi, t.parameter_info.name, t.parameter_value)
        for t in src.get_editor_property("scalar_parameter_values"): MEL.set_material_instance_scalar_parameter_value(mi, t.parameter_info.name, t.parameter_value)
        for t in src.get_editor_property("vector_parameter_values"): MEL.set_material_instance_vector_parameter_value(mi, t.parameter_info.name, t.parameter_value)
    MEL.set_material_instance_vector_parameter_value(mi, "Stain22", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
    MEL.set_material_instance_scalar_parameter_value(mi, "StainAmount22", float(amount))
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
    return mi


def doors(g):
    pcs = g.get_editor_property("pieces")
    add = {}
    for k, (col, amt) in DOORS.items():
        p = pcs.get(unreal.Name(k))
        if not p or not p.mesh: REPORT.append(f"doors: no {k}"); continue
        # (the leaf's wood: its first slot's material, the mesh's own; a material set before is the stain's, its source kept in its name)
        src = p.mesh.get_material(0)
        mi = stained(src, col, amt, k.split(".")[-1])
        p.set_editor_property("material", mi)
        add[k] = p
        REPORT.append(f"doors: {k} ({p.mesh.get_name()}, its wood {src.get_name()}) -> {mi.get_name()}")
    set_pieces(g, add)


def lifts():
    mats = hk.materials()
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    want = [mats["steel"], mats["panel"], mats["dark"], mats["cyan"], mats["steel"]]
    for mp in (MAP, "/Game/RandomDungeon/Maps/heaven_tower"):
        les.load_level(mp)
        g_ = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
        g_.set_editor_property("lift_box22", cube); g_.set_editor_property("lift_car_mats22", want)
        les.save_current_level()
        REPORT.append(f"lifts: {mp.split('/')[-1]}: box {cube.get_name()}, {[m.get_name() for m in want]}")
        del g_


BANK = {"Heaven.Reception22": "Tower.Reception", "Heaven.Monitor22": "Tower.Monitor", "Heaven.Keyboard22": "Tower.Keyboard", "Heaven.PcTower22": "Tower.PcTower"}


def bank():
    les.load_level("/Game/RandomDungeon/Maps/heaven_tower")
    tg = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    tp = tg.get_editor_property("tower_pieces24")
    texts = {}
    for k, src in BANK.items():
        p = tp.get(unreal.Name(src))
        assert p and p.mesh, f"957 bank: no {src} on heaven_tower (948 first)"
        texts[k] = p.export_text()
    del tg, tp
    import gc; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g_ = gen()
    add = {}
    for k, t in texts.items():
        p = unreal.RDPiece(); p.import_text(t); add[k] = p
        REPORT.append(f"bank: {k} <- {BANK[k]} ({p.mesh.get_name() if p.mesh else None}, size {p.size})")
    set_pieces(g_, add)
    les.save_current_level()          # (saved here: the parts after it open other maps)


def towers():
    mats = hk.materials()
    want = [mats["concrete"], mats["brick"], mats["steel"], mats["trim"], mats["tile"], mats["plaster"]]
    les.load_level("/Game/RandomDungeon/Maps/heaven_tower")
    tg = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    tg.set_editor_property("tower_facade_mats22", want)
    les.save_current_level()
    REPORT.append(f"towers: heaven_tower facades {[m.get_name() for m in want]}")
    del tg


def run(parts):
    g = None
    if "towers" in parts: towers()
    if "bank" in parts: bank()
    if "lifts" in parts: lifts()
    if "surfaces" in parts: surfaces()
    if "facings" in parts: g = g or gen(); facings(g)
    if "doors" in parts: g = g or gen(); doors(g)
    if g:
        les.save_current_level()
    for l in REPORT: print("957", l)
    unreal.log("957 done: " + " | ".join(REPORT)[:3000])


run([p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p])
