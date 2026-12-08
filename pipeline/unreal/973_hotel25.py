"""The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 9: Heaven's hotel, roofs, streets and
kiosks (C++ RD/RDList25g.cpp). The plan names it 968 hotel; 968 is PR 12's menu stage on another branch, so this one has a number of its own.

    973_hotel25.py spiral   Heaven.Spiral25: one storey of a spiral stair in a single 3 m tile (the hotel's core, rd.Spiral25), in its own frame:
                            its middle at the origin on the floor (z 0), the way on and off at +X, rising anticlockwise (toward +Y) one turn
                            a storey in 16 treads of 18.75 cm (each a box turned to its angle, so each is stood on), a steel post at its
                            middle, a glass balustrade with a steel rail round its outer edge but over its first two and last two treads,
                            and at its top (z 300, the next floor) a collar of floor round the circle out to the tile's square (the slab
                            over the tile is left out for the stair); the section scales it in z to a storey's rise
    973_hotel25.py doors    Heaven.DoorLeaf25 (a door's leaf, its hinge at y 0, 118 wide along +Y, 220 high, 4 thick, a lever each face) and
                            Heaven.NumberPlate25 (a room number's plate, its face +X: the number itself is the section's text)
    973_hotel25.py stop     Heaven.StopSign25: the stop sign of phase 19 made again: the post ends at the sign's bottom (it ran through the
                            face to its top, and stood 1.5 cm proud of the red), the octagon red both sides, each face STOP in white
                            (stop_face.png on a masked plane, its own material M_HV25_SignMasked)
    973_hotel25.py kiosk    Heaven.KioskSign25_<KEY>: each kiosk trade's board (150 x 36 cm, its words both faces, its foot at z 0, faces +X and
                            -X) and Heaven.KioskPost25 (a 5 cm post 100 cm high, scaled to the board's height)
    973_hotel25.py all      the four

Run `python pipeline/blender_numpy/hotel25_signs.py claude_ue5/SourceArt/heaven/signs25` first (Pillow: the amv-maker venv); then this on the
editor with any level open, play stopped (it opens brokenspire and saves it); then 869 (the new pieces' materials' usage).
Args: parts, comma separated."""
import math, os, sys, importlib
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

V = unreal.Vector
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
OWN = "/Game/RandomDungeon/Heaven/List25"
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "heaven", "signs25"))
# (RDList25g.cpp's spiral: change one, change the other)
SP_TREADS, SP_RISE, SP_RIN, SP_ROUT, SP_RAIL = 16, 300.0 / 16, 10.0, 121.0, 124.0
# (RDList25g.cpp's RDL25gKiosk: the keys in the trades' order)
KIOSK = ["SPORTS", "OUTDOOR", "SAFETY", "JEWELLER", "PHARMACY", "FOOD", "PRINT", "BOOKS", "HERBS", "HARDWARE", "ELECTRONICS", "NOVELTY"]
REPORT = []


def gen():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def set_pieces(g, add):
    pcs = g.get_editor_property("pieces")
    for k, p in add.items(): pcs[unreal.Name(k)] = p
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for k in add: assert got.get(unreal.Name(k)) and got.get(unreal.Name(k)).mesh, f"973: {k} not on brokenspire after writing"


def raw(mesh, collision):
    assert mesh, "973: the merge made nothing"
    p = unreal.RDPiece(); p.mesh = mesh; p.adjust = unreal.Transform(); p.collision = collision
    b = mesh.get_bounding_box()
    p.size = V(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
    return p


def once(name, build):
    """a mesh of our own merged once and kept (the level's pieces point at it: PR #125's rule; a changed shape takes a new name)"""
    path = f"{hk.HVM}/{name}"
    if EAL.does_asset_exist(path): return unreal.load_asset(path), False
    acts = build()
    hk.merge(acts, name)
    m = unreal.load_asset(path)
    if m: EAL.save_loaded_asset(m, False)
    return m, True


def cube(mats, cx, cy, cz, sx, sy, sz, yaw, mk):
    """a box of the engine's cube: its middle, its size along its own axes, turned yaw about z"""
    a = eas.spawn_actor_from_object(unreal.load_asset("/Engine/BasicShapes/Cube"), V(cx, cy, cz))
    a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw), False)
    a.set_actor_scale3d(V(max(sx, 0.2) / 100.0, max(sy, 0.2) / 100.0, max(sz, 0.2) / 100.0))
    a.static_mesh_component.set_material(0, mats[mk])
    return a


def box(mats, x0, x1, y0, y1, z0, z1, mk):
    return cube(mats, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, x1 - x0, y1 - y0, z1 - z0, 0.0, mk)


# (the engine's plane turned to face +X, its width along Y, its height along Z: 972's turn, checked there)
FACE_ROT = unreal.MathLibrary.compose_rotators(unreal.MathLibrary.make_rot_from_zx(V(0, 1, 0), V(1, 0, 0)), unreal.Rotator(roll=0.0, pitch=0.0, yaw=-90.0))


def face(mi, x, zc, w, h, back=False):
    """a plane w x h, its middle at (x, 0, zc), facing +X (or -X: the same plane turned half round, so its picture reads from behind)"""
    a = eas.spawn_actor_from_object(unreal.load_asset("/Engine/BasicShapes/Plane"), V(x, 0, zc))
    r = FACE_ROT if not back else unreal.MathLibrary.compose_rotators(FACE_ROT, unreal.Rotator(roll=0.0, pitch=0.0, yaw=180.0))
    a.set_actor_rotation(r, False)
    a.set_actor_scale3d(V(w / 100.0, h / 100.0, 1.0))
    a.static_mesh_component.set_material(0, mi)
    return a


# ================================================================================================ the spiral
def spiral(g):
    mats = hk.materials()

    def build():
        acts = []
        step = 360.0 / SP_TREADS
        tn = math.tan(math.radians(step / 2))
        # (the tread a wedge: six boxes out from the post, each as wide as the wedge at its own outer end. One box from the post out (the first
        # mesh, SM_HV25_Spiral) was as wide at the post as at the rail: at the walking line it reached 9 degrees into each neighbour's sector
        # and up to two treads higher near the post, and she stood 37 cm over the tread she walked on (884 r25e's stairs25))
        bands = [SP_RIN + (SP_ROUT - SP_RIN) * k / 6.0 for k in range(7)]
        for i in range(SP_TREADS):
            th = (i + 0.5) * step; c, s = math.cos(math.radians(th)), math.sin(math.radians(th))
            top = (i + 1) * SP_RISE; rm = (SP_RIN + SP_ROUT) / 2
            # (the tread, 6 cm thick, turned to its angle; a dark nosing along its leading edge)
            for r0, r1 in zip(bands[:-1], bands[1:]):
                rb = (r0 + r1) / 2
                acts.append(cube(mats, c * rb, s * rb, top - 3.0, r1 - r0 + 0.5, 2 * (r1 * tn + 0.5), 6.0, th, "concrete"))
            # (the nosing: along the tread's lower edge, the one met climbing)
            lead = th - step / 2 + 1.2
            acts.append(cube(mats, math.cos(math.radians(lead)) * rm, math.sin(math.radians(lead)) * rm, top - 0.6, SP_ROUT - SP_RIN, 2.4, 1.4, lead, "dark"))
            # (the balustrade over every tread but the first two and the last two: the way on and off at +X)
            if 2 <= i < SP_TREADS - 2:
                rr = (SP_ROUT + SP_RAIL) / 2; w = 2 * SP_RAIL * math.tan(math.radians(step / 2)) + 4.0
                acts.append(cube(mats, c * rr, s * rr, top + 46.0, SP_RAIL - SP_ROUT, w, 108.0, th, "glass"))
                acts.append(cube(mats, c * (rr + 1.0), s * (rr + 1.0), top + 102.5, SP_RAIL - SP_ROUT + 3.0, w, 5.0, th, "steel"))
        acts.append(box(mats, -12, 12, -12, 12, 0, 300, "steel"))
        # (the collar: strips 5 cm wide across x, each from the circle's edge out to the tile's (150); its top 0.4 cm under the next floor's,
        # so that it never shares the floor slabs' plane where they meet)
        R = SP_RAIL
        for k in range(60):
            x0 = -150.0 + 5.0 * k; x1 = x0 + 5.0
            xn = 0.0 if x0 < 0 < x1 else min(abs(x0), abs(x1))
            if xn >= R:
                acts.append(box(mats, x0, x1, -150, 150, 269.6, 299.6, "concrete")); continue
            yi = math.sqrt(R * R - xn * xn)
            if yi < 150.0:
                acts.append(box(mats, x0, x1, yi, 150, 269.6, 299.6, "concrete"))
                acts.append(box(mats, x0, x1, -150, -yi, 269.6, 299.6, "concrete"))
        return acts
    m, made = once("SM_HV25_Spiral2", build)          # (a new name for the wedge treads: the first mesh stays for the level that uses it)
    p = raw(m, True)
    set_pieces(g, {"Heaven.Spiral25": p})
    REPORT.append(f"spiral: Heaven.Spiral25 {'made' if made else 'kept'}, size {[round(x) for x in (p.size.x, p.size.y, p.size.z)]}")


# ================================================================================================ the doors and the room numbers
def doors(g):
    mats = hk.materials()

    def leaf():
        acts = [box(mats, -2, 2, 0, 118, 0, 220, "pallet")]
        # (a lever each face: its rose on the leaf near the latch's side, 100 cm up, the lever toward the hinge)
        acts += [box(mats, 2, 3, 103, 110, 96, 104, "steel"), box(mats, 3, 5, 92, 110, 98.5, 101.5, "steel")]
        acts += [box(mats, -3, -2, 103, 110, 96, 104, "steel"), box(mats, -5, -3, 92, 110, 98.5, 101.5, "steel")]
        return acts
    lm, lmade = once("SM_HV25_DoorLeaf", leaf)
    pm, pmade = once("SM_HV25_NumberPlate", lambda: [box(mats, 0, 1.2, -11, 11, -7, 7, "dark"), box(mats, -0.2, 0.8, -12, 12, -8, 8, "steel")])
    set_pieces(g, {"Heaven.DoorLeaf25": raw(lm, False), "Heaven.NumberPlate25": raw(pm, False)})
    REPORT.append(f"doors: Heaven.DoorLeaf25 {'made' if lmade else 'kept'}, Heaven.NumberPlate25 {'made' if pmade else 'kept'}")


# ================================================================================================ the signs' faces
def face_material():
    path = OWN + "/M_HV25_SignMasked"
    if EAL.does_asset_exist(path): return unreal.load_asset(path)
    if not EAL.does_directory_exist(OWN): EAL.make_directory(OWN)
    m = AT.create_asset("M_HV25_SignMasked", OWN, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes", True)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0); t.set_editor_property("parameter_name", "Face")
    gl = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 250); gl.set_editor_property("parameter_name", "Glow"); gl.set_editor_property("default_value", 0.2)
    mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 150)
    assert MEL.connect_material_expressions(t, "RGB", mul, "A") and MEL.connect_material_expressions(gl, "", mul, "B")
    r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 300); r.set_editor_property("r", 0.5)
    assert MEL.connect_material_property(t, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    assert MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    assert MEL.connect_material_property(t, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    print("973 the face material: its last compile follows")
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    return m


def face_instance(key, png, glow):
    """the picture imported (T_HV25_<key>) and its instance of M_HV25_SignMasked (MI_HV25_<key>)"""
    assert os.path.isfile(os.path.join(SA, png)), f"973: no {png} in {SA} (run blender_numpy/hotel25_signs.py there first)"
    if not EAL.does_directory_exist(OWN): EAL.make_directory(OWN)
    t = unreal.AssetImportTask()
    t.set_editor_property("filename", os.path.join(SA, png)); t.set_editor_property("destination_path", OWN)
    t.set_editor_property("destination_name", "T_HV25_" + key); t.set_editor_property("replace_existing", True)
    t.set_editor_property("automated", True); t.set_editor_property("save", True)
    AT.import_asset_tasks([t])
    tex = unreal.load_asset(f"{OWN}/T_HV25_{key}"); assert tex, f"973: {png} was not imported"
    mp = f"{OWN}/MI_HV25_{key}"
    mi = unreal.load_asset(mp) if EAL.does_asset_exist(mp) else AT.create_asset(f"MI_HV25_{key}", OWN, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, face_material())
    MEL.set_material_instance_texture_parameter_value(mi, "Face", tex)
    MEL.set_material_instance_scalar_parameter_value(mi, "Glow", glow)
    MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    tv = {str(x.parameter_info.name): (x.parameter_value.get_name() if x.parameter_value else None) for x in mi.get_editor_property("texture_parameter_values")}
    assert tv.get("Face") == tex.get_name(), (key, tv)
    return mi


def stop(g):
    mats = hk.materials()
    mi = face_instance("StopFace", "stop_face.png", 0.15)
    # (phase 19's frame: the face +X, its middle 225 cm up (StopSignFace19), 76 cm across its flats; the post 6 cm square up to 1 cm into the
    # octagon's bottom (187), behind nothing: the red body is 2.4 cm thick about x 0 and each face's plane 1.3 cm off it)
    zc, w = 225.0, 76.0

    def build():
        acts = [box(mats, -3, 3, -3, 3, 0, zc - w / 2 + 0.5, "steel"), box(mats, -3.5, 3.5, -3.5, 3.5, 0, 4, "steel")]
        s_ = w / (1 + 2 ** 0.5); cc = (w - s_) / 2
        for (y0, y1, z0, z1) in ((-w / 2, w / 2, zc - s_ / 2, zc + s_ / 2), (-s_ / 2, s_ / 2, zc - w / 2, zc + w / 2), (-(w - cc) / 2, (w - cc) / 2, zc - (w - cc) / 2, zc + (w - cc) / 2)):
            acts.append(box(mats, -1.2, 1.2, y0, y1, z0, z1, "stopred"))
        acts.append(face(mi, 1.3, zc, w, w)); acts.append(face(mi, -1.3, zc, w, w, back=True))
        return acts
    m, made = once("SM_HV25_StopSign", build)
    set_pieces(g, {"Heaven.StopSign25": raw(m, True)})
    REPORT.append(f"stop: Heaven.StopSign25 {'made' if made else 'kept'} (the post to {zc - w / 2 + 0.5:.1f} cm, the face both sides)")


def kiosk(g):
    mats = hk.materials()
    add = {}
    pm, _ = once("SM_HV25_KioskPost", lambda: [box(mats, -2.5, 2.5, -2.5, 2.5, 0, 100, "steel")])
    add["Heaven.KioskPost25"] = raw(pm, False)
    for key in KIOSK:
        mi = face_instance("Kiosk_" + key, f"kiosk_{key}.png", 0.45)
        m, _ = once(f"SM_HV25_Kiosk_{key}", lambda mi=mi: [box(mats, -2.0, 2.0, -77, 77, -2, 38, "steel"), face(mi, 2.1, 18.0, 150, 36), face(mi, -2.1, 18.0, 150, 36, back=True)])
        add[f"Heaven.KioskSign25_{key}"] = raw(m, False)
    set_pieces(g, add)
    REPORT.append(f"kiosk: {len(KIOSK)} boards Heaven.KioskSign25_<KEY> and Heaven.KioskPost25")


def run(parts):
    if "all" in parts: parts = ["spiral", "doors", "stop", "kiosk"]
    g = gen()
    for nm, fn in (("spiral", spiral), ("doors", doors), ("stop", stop), ("kiosk", kiosk)):
        if nm in parts: fn(g)
    # (the materials laid by instances: the new face material's usage (a package draws without it in the default))
    b = unreal.load_asset(OWN + "/M_HV25_SignMasked") if EAL.does_asset_exist(OWN + "/M_HV25_SignMasked") else None
    if b and not b.get_editor_property("used_with_instanced_static_meshes"):
        b.set_editor_property("used_with_instanced_static_meshes", True); MEL.recompile_material(b); EAL.save_loaded_asset(b, False)
    g.modify(); les.save_current_level()
    for l in REPORT: print("973", l)
    unreal.log("973 done: " + " | ".join(REPORT)[:3000])


run([p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p])
for _n in [n for n in list(globals()) if not n.startswith("__") and n not in ("unreal", "gc")]: del globals()[_n]
import gc; gc.collect()
