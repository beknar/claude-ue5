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
    957_improvements22.py doors      PR 4 on brokenspire: the medieval houses' doors painted (item 14): the thatch and timber houses' door
        pieces (Town.Thatch_Door, Town.Timber_Door) and the stone houses' (Town.Stone_Door) each get "<piece>.D22", a copy of its mesh (SM_<name>_D22)
        whose wood slots are instances of the door's own materials with their "Base Color -Tint" turned to a paint (thatch red, timber
        green, stone blue: HouseForge's materials go through material attributes, nothing feeds their base colour pin to dye); the iron
        keeps its own. The thatch house's door (a thatch curtain on a frame) is the timber door's planks in its own box (the piece's Adjust).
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
    B = lambda n, parts: hk.boxes(n, parts, mats, rebuild=False)          # (PR #185's review: made once; a changed shape takes a new name)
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
# (PR 4's run: the houses' street faces stand in shade and their walls are dark wood: a door stained darker was no easier to tell from them
# (the pictures stained and plain alike). The doors are painted instead, as medieval doors were: a colour reads in shade where brightness
# does not. Each the tint its wood's "Base Color -Tint" is multiplied by (above 1 brightens that channel))
# (the thatch house's door is a curtain of thatch on a thin frame (a capture of the three doors side by side): painting its frame changed
# nothing seen. It gets the timber door's planks instead, painted, fitted to its own doorway's box (the piece's Adjust))
DOORS = {"Town.Thatch_Door": (1.85, 0.55, 0.38), "Town.Timber_Door": (0.55, 1.35, 0.7), "Town.Stone_Door": (0.6, 0.85, 1.7)}
DOOR_MESH = {"Town.Thatch_Door": "Town.Timber_Door"}


def stained_mesh(mesh, tint, tag):
    """PR 4's run: the town's door meshes (HouseForge's) are drawn through material attributes (nothing into the base colour pin) and their
    slots are several (the thatch door's first slot is its rope): the door's own mesh copied (SM_<name>_D22, the source's path kept in the
    copy's metadata, so a second run starts from the source) with each slot an instance of its own material whose "Base Color -Tint" is
    darkened toward the stain (amount 0: the source's tint); a slot with no such parameter keeps its material"""
    src = mesh
    if mesh.get_name().endswith("_D22"):
        sp = eal.get_metadata_tag(mesh, "Source22")
        if sp: src = unreal.load_asset(sp) or mesh
    spath = src.get_path_name().split(".")[0]
    cpath = f"{L22}/{src.get_name()}_{tag}_D22"
    cm = unreal.load_asset(cpath) if eal.does_asset_exist(cpath) else eal.duplicate_asset(spath, cpath)
    assert cm, ("no copy", spath)
    eal.set_metadata_tag(cm, "Source22", spath)
    n = len(src.get_editor_property("static_materials")); done = []
    for i in range(n):
        m = src.get_material(i)
        if not isinstance(m, unreal.MaterialInstance): cm.set_material(i, m); continue
        vv = {str(v.parameter_info.name): v.parameter_value for v in m.get_editor_property("vector_parameter_values")}
        # (the wood only: the thatch door's rope and thatch, the stone door's iron keep their own)
        if "Base Color -Tint" not in vv or "wood" not in m.get_name().lower(): cm.set_material(i, m); continue
        name = f"MI_D22_{tag}_{i}"; path = f"{L22}/{name}"
        mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, L22, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m)
        t = vv["Base Color -Tint"]
        MEL.set_material_instance_vector_parameter_value(mi, "Base Color -Tint", unreal.LinearColor(t.r * tint[0], t.g * tint[1], t.b * tint[2], t.a))
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
        cm.set_material(i, mi); done.append(f"{i}:{m.get_name()}")
    eal.save_loaded_asset(cm, False)
    return cm, done


def doors(g):
    pcs = g.get_editor_property("pieces")
    add = {}
    for k, tint in DOORS.items():
        p = pcs.get(unreal.Name(k))
        if not p or not p.mesh: REPORT.append(f"doors: no {k}"); continue
        # (the piece keeps its own mesh (a first run of this part had pointed it at the copy: put back); the stained copy is "<piece>.D22",
        # which the door's leaf takes while rd.DoorMat22 is on)
        if p.mesh.get_name().endswith("_D22"):
            sp = eal.get_metadata_tag(p.mesh, "Source22"); src = unreal.load_asset(sp) if sp else None
            assert src, ("no source for", p.mesh.get_name()); p.set_editor_property("mesh", src)
        p.set_editor_property("material", None)
        pd = unreal.RDPiece(); pd.import_text(p.export_text())
        if k in DOOR_MESH:
            # (another door's mesh in this piece's box: scaled per axis and moved so its box is this mesh's, then this piece's Adjust)
            other = pcs.get(unreal.Name(DOOR_MESH[k])); om = other.mesh
            if om.get_name().endswith("_D22"):
                sp = eal.get_metadata_tag(om, "Source22"); om = unreal.load_asset(sp) if sp else om
            bt, bo = p.mesh.get_bounding_box(), om.get_bounding_box()
            st, so = bt.max - bt.min, bo.max - bo.min
            sc = V(st.x / max(so.x, 0.1), st.y / max(so.y, 0.1), st.z / max(so.z, 0.1))
            inner = unreal.Transform(V(bt.min.x - bo.min.x * sc.x, bt.min.y - bo.min.y * sc.y, bt.min.z - bo.min.z * sc.z), unreal.Rotator(0, 0, 0), sc)
            pd.set_editor_property("adjust", unreal.MathLibrary.compose_transforms(inner, p.adjust))
            cm, done = stained_mesh(om, tint, k.split(".")[-1])
            done = [f"{om.get_name()} in its box x{round(sc.x, 2)},{round(sc.y, 2)},{round(sc.z, 2)}"] + done
        else:
            cm, done = stained_mesh(p.mesh, tint, k.split(".")[-1])
        pd.set_editor_property("mesh", cm)
        add[k] = p; add[k + ".D22"] = pd
        assert done, ("957 doors: nothing painted on", k)          # (PR #185's review: a door that came out unpainted is an error)
        REPORT.append(f"doors: {k} ({p.mesh.get_name()}) + {k}.D22 -> {cm.get_name()} (slots stained {done})")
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
