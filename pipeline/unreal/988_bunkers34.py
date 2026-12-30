"""The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 11: the wasteland's bunkers are dungeons. The door
of a bunker in the wilds leads down into one level, `bunkers`, a Save As copy of mistward_castle (its heroes, balance, loot, traps and special rooms); which
bunker it is and its land's tier are read from the game instance as play begins (RD/RDBunker34.cpp's ApplyBunker34). The data is
SourceArt/list34/bunker34.json.

    988_bunkers34.py lineup <dir>          every pack mesh the json names, a picture from each of its four sides with its size and the scale it would
                                           take, so that each one's front can be written into the json (after pack_closure.py)
    988_bunkers34.py lineup <dir> theme    after `level`: every Bunker. and BunkerDeep. piece of the open level's generator as it is laid, seen from the room
    988_bunkers34.py saveas                the level made: mistward_castle saved as /Game/RandomDungeon/Maps/bunkers; it quits the editor (start it again)
    988_bunkers34.py level                 the level set up (the default):
        - its monsters: brokenspire's kinds (the castle's, the wasteland's raiders and mutants, the fortress's soldiers, drones, mechs and aliens) as text;
          BunkerKindLines34 names those of a bunker by the game's tier, and each of those is given a weight if it has none
        - the theme Bunker (its first tier) and BunkerDeep (its second): heaven_fortress's Office pieces as text, which cover every name of the castle's,
          and over them the halls' own shell of boxes and pipes (grimy concrete, a green dado, hazard stripes, steel, caged lamps; the second tier's colder and
          darker, strips that glow, tanks, pods and spikes of rock through the floor) and the packs' furniture and machines, each MEASURED and fitted into
          the box of the castle's piece it stands for. What it measured is written to SourceArt/list34/bunker34_measured.json
        - tiers going down (bTierFloors), two of them, the way back to brokenspire, no final boss, the light warm and low; the first hall built again
    988_bunkers34.py wild                  on brokenspire: the bunkers' level, the guards before a door by tier and how many
    988_bunkers34.py loot[=<dir>] [again]  PR 13: the bunkers' treasure and her guns on every map of the game, from SourceArt/list34/bunker_loot34.json (loot34_ue.py says
                                           what and after which stages; rustarms34.py in Blender first; <dir> the pictures' of art34_bunker.json; again: the arms imported anew)
    988_bunkers34.py vehicles              PR 14: the vehicle hall of the second tier and its five vehicles, from bunker_cars34.json (bunkercars34_ue.py; after 985 junkcars and
                                           pack_closure.py)
    988_bunkers34.py foes=<dir> [again]    PR 12: who lives there: the eight kinds bunkerfoes34.py wrote to <dir> (kits, tex), their voices, the kinds of both tiers and the
                                           bosses, from bunker_foes34.json (bunkerfoes34_ue.py). `level` writes the monsters and kind lines anew: vehicles and foes after it,
                                           then 979 types,resist

The packs first (pack_closure.py with SourceArt/list34/bunker_packs34.json); a mesh the project has not got leaves the office's piece in its place and is
named in the log. Run `level` again after any stage that writes brokenspire's monsters, or the castle's heroes, items or pieces (908, 947 building, 985, 986, 910,
905, 935, 945 level, 979 types,resist), then 869. A shape of its own is a mesh under /Game/RandomDungeon/Bunker34/Meshes named by what it is made of: a changed
shape is a new mesh, and the old one, which an open level may use, is left."""
import sys, os, json, gc, math, zlib, importlib
import unreal

SRC, DST = "/Game/RandomDungeon/Maps/mistward_castle", "/Game/RandomDungeon/Maps/bunkers"
WILD, FORT = "/Game/RandomDungeon/Maps/brokenspire", "/Game/RandomDungeon/Maps/heaven_fortress"
B34 = "/Game/RandomDungeon/Bunker34"
HERE = os.path.dirname(os.path.abspath(__file__))
SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list34"))
MEASURED = os.path.join(SA, "bunker34_measured.json")
J = json.load(open(os.path.join(SA, "bunker34.json"), encoding="utf-8"))
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); eal = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
AR = unreal.AssetRegistryHelpers.get_asset_registry()
ML = unreal.MathLibrary
V = unreal.Vector
YAW = {"+x": 0.0, "-x": 180.0, "+y": -90.0, "-y": 90.0}
FACE = 25.0          # (a wall piece's face in the dungeon's frame, as 947's)
H = 151.0            # (half a tile and a centimetre: neighbours overlap)
THEMES = ("Bunker", "BunkerDeep")


def rot(roll=0.0, pitch=0.0, yaw=0.0): return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)
def corners(b): return [V(x, y, z) for x in (b.min.x, b.max.x) for y in (b.min.y, b.max.y) for z in (b.min.z, b.max.z)]
def r1(v): return round(float(v), 1)
def gen_of_open(): return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
def collect(): gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")


def bounds_of(b, t):
    """a box's own bounds through a transform: (x0, x1, y0, y1, z0, z1)"""
    p = [ML.transform_location(t, c) for c in corners(b)]
    return (min(q.x for q in p), max(q.x for q in p), min(q.y for q in p), max(q.y for q in p), min(q.z for q in p), max(q.z for q in p))


def find(spec):
    """a mesh by its path, or by <pack>:<name>; None when the project has none"""
    if spec.startswith("/Game/"): return unreal.load_asset(spec) if eal.does_asset_exist(spec) else None
    pack, name = spec.split(":")
    flt = unreal.ARFilter(package_paths=["/Game/" + pack], recursive_paths=True, class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "StaticMesh")])
    hit = next((a for a in AR.get_assets(flt) if str(a.asset_name) == name), None)
    return unreal.load_asset(str(hit.package_name)) if hit else None


# ================================================================================================ the materials
def materials():
    """the halls' surfaces by theme: {theme: {key: material}}; Heaven's two masters (heaven_kit.py): textured by the world's position, or a flat colour with a
    glow. Every instance is this stage's own (MI_B34_*): Heaven's are only read"""
    sys.path.insert(0, HERE)
    import heaven_kit as hk
    importlib.reload(hk)
    def inst(name):
        path = f"{B34}/{name}"
        if not eal.does_asset_exist(path): AT.create_asset(name, B34, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        return unreal.load_asset(path)
    def textured(name, key, tint, rough=0.55):
        mi = inst(name); hk.surface22(mi, key)
        MEL.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
        MEL.set_material_instance_scalar_parameter_value(mi, "RoughMin", rough)
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); return mi
    def flat(name, rgb, metal, rough, glow=0.0):
        mi = inst(name); MEL.set_material_instance_parent(mi, hk.master())
        MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
        for k, v in (("Metallic", metal), ("Roughness", rough), ("Glow", glow)): MEL.set_material_instance_scalar_parameter_value(mi, k, v)
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False); return mi
    a = {"wall": textured("MI_B34_Wall", "concrete", (0.44, 0.43, 0.38)), "dado": textured("MI_B34_Dado", "painted", (0.20, 0.30, 0.20)),
         "floor": textured("MI_B34_Floor", "concrete", (0.27, 0.26, 0.24)), "floor2": textured("MI_B34_Floor2", "concrete", (0.20, 0.20, 0.19)),
         "tile": textured("MI_B34_Tile", "tile", (0.45, 0.50, 0.44)), "ceil": textured("MI_B34_Ceil", "concrete", (0.33, 0.33, 0.31)),
         "steel": flat("MI_B34_Steel", (0.13, 0.14, 0.13), 0.8, 0.45), "pipe": flat("MI_B34_Pipe", (0.24, 0.11, 0.06), 0.35, 0.75), "pipe2": flat("MI_B34_Pipe2", (0.12, 0.17, 0.13), 0.3, 0.6),
         "hazard": flat("MI_B34_Hazard", (0.62, 0.43, 0.04), 0.0, 0.65), "black": flat("MI_B34_Black", (0.02, 0.02, 0.02), 0.0, 0.8), "red": flat("MI_B34_Red", (0.42, 0.03, 0.02), 0.0, 0.6),
         "lamp": flat("MI_B34_Lamp", (1.0, 0.80, 0.52), 0.0, 0.5, 2.0), "glow": flat("MI_B34_Lamp", (1.0, 0.80, 0.52), 0.0, 0.5, 2.0),
         "rock": textured("MI_B34_Rock", "concrete", (0.12, 0.13, 0.14))}
    b = dict(a)
    b.update({"wall": textured("MI_B34_DeepWall", "concrete", (0.20, 0.23, 0.25)), "dado": flat("MI_B34_DeepDado", (0.05, 0.065, 0.07), 0.8, 0.5),
              "floor": textured("MI_B34_DeepFloor", "concrete", (0.12, 0.13, 0.14)), "floor2": flat("MI_B34_DeepFloor2", (0.07, 0.08, 0.085), 0.75, 0.5),
              "tile": textured("MI_B34_DeepTile", "tile", (0.17, 0.22, 0.23)), "ceil": textured("MI_B34_DeepCeil", "concrete", (0.13, 0.15, 0.16)),
              "pipe": flat("MI_B34_DeepPipe", (0.05, 0.07, 0.07), 0.8, 0.4), "lamp": flat("MI_B34_DeepLamp", (0.62, 0.90, 1.0), 0.0, 0.5, 2.0),
              "glow": flat("MI_B34_DeepGlow", (0.12, 0.95, 0.55), 0.0, 0.4, 2.0), "fluid": flat("MI_B34_Fluid", (0.05, 0.42, 0.25), 0.0, 0.12, 0.7)})
    return {"Bunker": a, "BunkerDeep": b}


# ================================================================================================ the shapes
def build(name, parts, M):
    """a mesh merged from parts, its pivot the world's origin: ("box", x0, x1, y0, y1, z0, z1, key), ("cyl", axis, x, y, z, length, radius, key) from its middle, or
    ("cone", x, y, z, height, radius, roll, pitch, key) from its foot. Named by a sum of its parts: a changed shape is a new mesh (the open level may use the old one)"""
    key = zlib.crc32(json.dumps([[p if isinstance(p, str) else round(float(p), 2) for p in q] for q in parts]).encode()) & 0xffffff
    name = f"SM_B34_{name}_{key:06x}"; path = f"{B34}/Meshes/{name}"
    if eal.does_asset_exist(path): return unreal.load_asset(path)          # (its materials are instances of this stage's, set anew each run)
    cube, cyl, cone = (unreal.load_asset("/Engine/BasicShapes/" + n) for n in ("Cube", "Cylinder", "Cone"))
    acts = []
    for q in parts:
        if q[0] == "box":
            _, x0, x1, y0, y1, z0, z1, mk = q
            a = eas.spawn_actor_from_object(cube, V((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
            a.set_actor_scale3d(V(max(x1 - x0, 0.2) / 100.0, max(y1 - y0, 0.2) / 100.0, max(z1 - z0, 0.2) / 100.0))
        elif q[0] == "cyl":
            _, ax, x, y, z, ln, rd, mk = q
            a = eas.spawn_actor_from_object(cyl, V(x, y, z), {"x": rot(pitch=90.0), "y": rot(roll=90.0), "z": rot()}[ax]); a.set_actor_scale3d(V(rd / 50.0, rd / 50.0, ln / 100.0))
        else:
            _, x, y, z, ht, rd, rl, pt, mk = q
            t = rot(roll=rl, pitch=pt); up = ML.transform_direction(unreal.Transform(V(0, 0, 0), t, V(1, 1, 1)), V(0, 0, ht / 2.0))
            a = eas.spawn_actor_from_object(cone, V(x + up.x, y + up.y, z + up.z), t); a.set_actor_scale3d(V(rd / 50.0, rd / 50.0, ht / 100.0))
        a.static_mesh_component.set_material(0, M[mk]); acts.append(a)
    merge(acts, name)
    m = unreal.load_asset(path); assert m, ("the merge made nothing", path)
    eal.save_loaded_asset(m, False); return m


def merge(acts, name):
    """heaven_kit's merge into this stage's own folder (it puts "SM_" before the name; the physics merged; the actors destroyed)"""
    o = unreal.MergeStaticMeshActorsOptions()
    o.set_editor_property("base_package_name", f"{B34}/Meshes/{name[3:]}"); o.set_editor_property("destroy_source_actors", True); o.set_editor_property("spawn_merged_actor", False)
    ms = o.get_editor_property("mesh_merging_settings")
    ms.set_editor_property("pivot_type", unreal.MeshMergePivotType.WORLD_ORIGIN); ms.set_editor_property("merge_physics_data", True)
    ms.set_editor_property("merge_materials", False); ms.set_editor_property("generate_light_map_uv", False)
    o.set_editor_property("mesh_merging_settings", ms)
    unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).merge_static_mesh_actors(acts, o)
    for a in acts:
        try: a.destroy_actor()
        except Exception: pass


def shifted(mesh, by, name):
    """a pack's part (a lid, a door) copied with its origin at its hinge: the game turns a moving part about its own origin (ARDSection::AddContainer)"""
    key = zlib.crc32(f"{mesh.get_path_name()} {by.x:.1f} {by.y:.1f} {by.z:.1f}".encode()) & 0xffffff
    name = f"SM_B34_{name}_{key:06x}"; path = f"{B34}/Meshes/{name}"
    if not eal.does_asset_exist(path):
        merge([eas.spawn_actor_from_object(mesh, by)], name)
        m = unreal.load_asset(path); assert m, ("the merge made nothing", path); eal.save_loaded_asset(m, False)
    return unreal.load_asset(path)


def rd_piece(mesh, adjust, size, collision=True, hinge=None):
    p = unreal.RDPiece(); p.mesh = mesh; p.adjust = adjust; p.size = size; p.collision = collision
    if hinge is not None: p.hinge = hinge
    return p


def own(mesh, size, collision=True, at=V(0, 0, 0), roll=0.0, hinge=None): return rd_piece(mesh, unreal.Transform(at, rot(roll=roll), V(1, 1, 1)), size, collision, hinge)


def shape(kind, b, M, name):
    """the stage's own things in a box (x0, x1, y0, y1, z0, z1) of the piece's frame"""
    x0, x1, y0, y1, z0, z1 = b; cx, cy = (x0 + x1) / 2, (y0 + y1) / 2; dx, dy, dz = x1 - x0, y1 - y0, z1 - z0; r = min(dx, dy) / 2
    if kind == "plinth":
        parts = [("box", x0, x1, y0, y1, z0, z0 + dz * 0.12, "steel"), ("box", x0 + dx * .1, x1 - dx * .1, y0 + dy * .1, y1 - dy * .1, z0 + dz * 0.12, z1 - dz * 0.1, "wall"), ("box", x0, x1, y0, y1, z1 - dz * 0.1, z1, "steel")]
    elif kind == "lamp":          # (a work lamp on a drum: the brazier's place)
        parts = [("cyl", "z", cx, cy, z0 + dz * .4, dz * .8, r * .8, "pipe2"), ("cyl", "z", cx, cy, z0 + dz * .84, dz * .08, r * .95, "steel"), ("cyl", "z", cx, cy, z0 + dz * .94, dz * .12, r * .6, "lamp")]
    elif kind == "sign":          # (a painted warning on the wall, its back on x0, in the middle of the piece's box)
        w, h = min(dy, 90.0) / 2, min(dz, 70.0) / 2; cz = (z0 + z1) / 2
        parts = [("box", x0, x0 + 1.5, cy - w, cy + w, cz - h, cz + h, "steel"), ("box", x0, x0 + 2.2, cy - w + 4, cy + w - 4, cz + h * .35, cz + h - 4, "red"), ("box", x0, x0 + 2.2, cy - w + 4, cy + w - 4, cz - h + 4, cz + h * .25, "hazard"),
                 ("box", x0, x0 + 2.8, cy - w + 12, cy + w - 12, cz - h * .25, cz - h * .12, "black"), ("box", x0, x0 + 2.8, cy - w + 12, cy + w - 24, cz - h * .55, cz - h * .42, "black")]
    elif kind == "tank":          # (a specimen tank: something dark hangs in the fluid)
        parts = [("cyl", "z", cx, cy, z0 + dz * .08, dz * .16, r, "steel"), ("cyl", "z", cx, cy, z0 + dz * .5, dz * .70, r * .84, "fluid"), ("cyl", "z", cx, cy, z1 - dz * .08, dz * .16, r, "steel"),
                 ("cyl", "z", cx, cy, z0 + dz * .17, dz * .02, r * .9, "glow"), ("cyl", "z", cx, cy, z1 - dz * .17, dz * .02, r * .9, "glow")]
        parts += [("box", cx + r * .88 * math.cos(a) - 2.5, cx + r * .88 * math.cos(a) + 2.5, cy + r * .88 * math.sin(a) - 2.5, cy + r * .88 * math.sin(a) + 2.5, z0 + dz * .15, z1 - dz * .15, "steel") for a in (0.8, 2.36, 3.93, 5.5)]
    elif kind == "pod":           # (a sleeper's pod lying where the tomb lay)
        long_y = dy >= dx; e = 0.12
        lid = ("box", x0 + dx * .18, x1 - dx * .18, y0 + dy * (e if long_y else .18), y1 - dy * (.18 if not long_y else .35), z0 + dz * .72, z0 + dz * .90, "fluid")
        parts = [("box", x0, x1, y0, y1, z0, z0 + dz * .18, "steel"), ("box", x0 + dx * .06, x1 - dx * .06, y0 + dy * .06, y1 - dy * .06, z0 + dz * .18, z0 + dz * .72, "dado"), lid,
                 ("box", x0 + dx * .04, x1 - dx * .04, y0 + dy * .04, y1 - dy * .04, z0 + dz * .30, z0 + dz * .34, "glow"),
                 ("box", x0 + dx * .10, x1 - dx * .10, y1 - dy * .30, y1 - dy * .06, z0 + dz * .72, z1, "steel")]
    else:                         # (spikes of a black rock through the floor)
        parts = []; n = 7
        for i in range(n):
            u = (i * 0.618) % 1.0; w = (i * 0.382 + 0.21) % 1.0; ht = dz * (1.0 - 0.09 * i); rd = max(6.0, r * (0.42 - 0.03 * i))
            parts.append(("cone", x0 + rd + (dx - 2 * rd) * u, y0 + rd + (dy - 2 * rd) * w, z0 - 4.0, ht, rd, (u - .5) * 34.0, (w - .5) * 34.0, "rock"))
        parts.append(("cyl", "z", cx, cy, z0 + 1.0, 3.0, r * .9, "glow"))
    return build(name, parts, M)


def shell(T, M, cp):
    """the halls: walls, floors, ceilings, the doorway and its leaf, the columns, the gratings, the lamps, each in the frame and the box of the castle's own"""
    P = {}
    deep = T == "BunkerDeep"
    def pipes(xs, y0, y1, sg=1.0):
        # (along the wall, high up, the same on every panel so they run on; flanges at the joints)
        out = []
        for z, rd, k in ((468.0, 9.0, "pipe"), (496.0, 6.0, "pipe2"), (516.0, 4.0, "pipe")):
            x = xs + sg * (rd + 3.0); out.append(("cyl", "y", x, (y0 + y1) / 2, z, y1 - y0, rd, k)); out.append(("cyl", "y", x, y0 + 4.0, z, 6.0, rd + 2.5, "steel"))
        return out
    def wall(name, dado, extra):
        base = [("box", -40, 0, -H, H, 0, 600, "wall"), ("box", -40, 2.5, -H, H, 0, 16, "steel"), ("box", -40, 1.2, -H, H, 16, 118, dado), ("box", -40, 1.8, -H, H, 118, 124, "glow" if deep else "hazard")]
        return own(build(f"{T}_{name}", base + pipes(0.0, -H, H) + extra, M), V(42.0, 2 * H, 600.0), at=V(FACE - 2.0, 0, 0))
    ribs = [("box", -40, 9, -H, -138, 0, 600, "steel" if deep else "wall"), ("box", -40, 9, 138, H, 0, 600, "steel" if deep else "wall")]
    seams = [("box", -40, 0.6, -H, H, z, z + 1.2, "black") for z in (200.0, 300.0, 400.0)] + [("box", -40, 0.6, -0.6, 0.6, 124, 440, "black")]
    tray = [("box", 0, 14, -H, H, 420, 424, "steel"), ("cyl", "y", 5, 0, 427, 2 * H, 2.5, "black"), ("cyl", "y", 10, 0, 427, 2 * H, 2.0, "red")]
    w = [wall("WallRib", "dado", ribs + seams), wall("WallPlain", "dado", seams), wall("WallTray", "dado", seams + tray), wall("WallBare", "wall", ribs)]
    for n, i in (("Wall_Block", 0), ("Wall_Stone", 1), ("Wall_Corr", 2), ("Wall_Rough", 0), ("Wall_Rough_2", 1), ("Wall_Rough_3", 2), ("Wall_Rough_4", 1), ("Wall_Rough_5", 3)):
        if unreal.Name(n) in cp: P[n] = w[i]
    # ---- the floors (their tops at 0: a plate or a drain 4 mm proud)
    def floor(name, mk, extra=()): return own(build(f"{T}_{name}", [("box", -H, H, -H, H, -20, 0, mk)] + list(extra), M), V(2 * H, 2 * H, 20.0))
    f1 = floor("Floor", "floor", [("box", -H, H, -0.6, 0.6, -1, 0.3, "black"), ("box", -0.6, 0.6, -H, H, -1, 0.3, "black")]); f2 = floor("FloorPlain", "floor2")
    drain = [("box", -30, 30, -30, 30, -1, 0.4, "steel")] + [("box", -26, 26, y - 1.6, y + 1.6, -1, 0.7, "black") for y in (-20, -10, 0, 10, 20)]
    f3 = floor("FloorDrain", "floor", drain); f4 = floor("FloorTile", "tile")
    line = [("box", a * 128 - 6, a * 128 + 6, b * 128 - 6, b * 128 + 6, -1, 0.4, "glow") for a in (-1, 1) for b in (-1, 1)] if deep else []
    f5 = floor("FloorCorr", "floor2", line)
    for n, a, b in (("Floor_Stone", f1, f2), ("Floor_Brick", f1, f3), ("Floor_Brick2", f2, f1), ("Floor_Random", f1, f2), ("Floor_Tiles", f4, f4), ("Floor_Corr", f5, f5), ("Floor_Wood", f2, f2)): P[n] = a; P[n + "_Alt"] = b
    # ---- the ceilings: built face up and turned over, the slab's face on the piece's origin; what hangs under it hangs below
    def ceil(name, extra): return own(build(f"{T}_{name}", [("box", -H, H, -H, H, 0, 15, "ceil")] + extra, M), V(2 * H, 2 * H, 15.0), at=V(0, 0, 15.0), roll=180.0)
    beam = [("box", -H, H, -9, 9, 15, 27, "ceil"), ("box", -9, 9, -H, H, 15, 24, "ceil")]
    light = [("box", 40, 110, -8, 8, 15, 21, "steel"), ("box", 44, 106, -5, 5, 21, 23, "lamp")]
    P["Ceil_Room"] = ceil("Ceil", beam + light); P["Ceil_Corr"] = ceil("CeilCorr", [("cyl", "x", 0, 70, 28, 2 * H, 10, "pipe"), ("cyl", "x", 0, 94, 25, 2 * H, 6, "pipe2")] + light)
    # ---- the doorway (its opening the leaves' own), its leaf of steel, in the castle pieces' boxes
    (x0, x1, y0, y1, z0, z1), dw = box_of(cp, "Doorway"); b, dl = box_of(cp, "DoorLeaf"); ow = float(dl.hinge.y) + 5.0
    P["Doorway"] = own(build(f"{T}_Doorway", [("box", x0, x1, y0, -ow, z0, z1, "wall"), ("box", x0, x1, ow, y1, z0, z1, "wall"), ("box", x0, x1, -ow, ow, 230, z1, "wall"),
                                              ("box", x0 - 3, x1 + 3, -ow - 12, -ow, z0, 242, "steel"), ("box", x0 - 3, x1 + 3, ow, ow + 12, z0, 242, "steel"), ("box", x0 - 3, x1 + 3, -ow, ow, 230, 242, "steel"),
                                              ("box", x0 - 3.6, x1 + 3.6, -ow, ow, 233, 239, "glow" if deep else "hazard")] + pipes(x1, y0, y1) + pipes(x0, y0, y1, -1.0), M), dw.size, hinge=dw.hinge)
    lx0, lx1, ly0, ly1, lz0, lz1 = b; my = (ly0 + ly1) / 2; mz = (lz0 + lz1) / 2
    P["DoorLeaf"] = own(build(f"{T}_DoorLeaf", [("box", lx0, lx1, ly0, ly1, lz0, lz1, "dado"), ("box", lx0 - 1, lx1 + 1, ly0, ly0 + 6, lz0, lz1, "steel"), ("box", lx0 - 1, lx1 + 1, ly1 - 6, ly1, lz0, lz1, "steel"),
                                                ("box", lx0 - 1, lx1 + 1, ly0, ly1, lz0, lz0 + 10, "steel"), ("box", lx0 - 1, lx1 + 1, ly0, ly1, lz1 - 8, lz1, "steel"), ("box", lx0 - 1, lx1 + 1, ly0, ly1, mz - 5, mz + 5, "steel"),
                                                ("box", lx0 - 1.4, lx1 + 1.4, ly0 + 8, ly1 - 8, lz0 + 14, lz0 + 24, "glow" if deep else "hazard"), ("cyl", "x", (lx0 + lx1) / 2, my, mz + 38, lx1 - lx0 + 8, 11, "steel")], M), dl.size, hinge=dl.hinge)
    # ---- the columns, the steps, the mats, the gratings
    for n in ("Column", "CornerColumn", "Dais", "Carpet", "CarpetLong", "Wall_Rough_Back"):
        if unreal.Name(n) not in cp or not cp[unreal.Name(n)].mesh: continue
        (x0, x1, y0, y1, z0, z1), like = box_of(cp, n); top = z0 + 124
        if n in ("Column", "CornerColumn"):
            parts = [("box", x0, x1, y0, y1, z0, z1, "wall")]
            if n == "Column": parts += [("box", x0 - 2, x1 + 2, y0 - 2, y1 + 2, z0, z0 + 16, "steel"), ("box", x0 - 1, x1 + 1, y0 - 1, y1 + 1, top - 20, top, "glow" if deep else "hazard")]
        elif n == "Dais": parts = [("box", x0, x1, y0, y1, z0, z1 - 3, "wall"), ("box", x0, x1, y0, y1, z1 - 3, z1, "steel")]
        elif n == "Wall_Rough_Back": parts = [("box", x0, x1, y0, y1, z0, z1, "wall")]
        else: parts = [("box", x0, x1, y0, y1, 0, 1.0, "black")]
        P[n] = own(build(f"{T}_{n}", parts, M), like.size, not n.startswith("Carpet"), hinge=like.hinge)
    for n in ("CellFrame", "CellBlock", "CellBlockHalf", "Grating", "CellDoor"):
        if unreal.Name(n) not in cp or not cp[unreal.Name(n)].mesh: continue
        (x0, x1, y0, y1, z0, z1), like = box_of(cp, n)
        parts = [("box", x0, x1, y0, y0 + 6, z0, z1, "steel"), ("box", x0, x1, y1 - 6, y1, z0, z1, "steel"), ("box", x0, x1, y0, y1, z0, z0 + 8, "steel"), ("box", x0, x1, y0, y1, z1 - 8, z1, "steel")]
        y = y0 + 16.0
        while y < y1 - 8.0: parts.append(("cyl", "z", (x0 + x1) / 2, y, (z0 + z1) / 2, z1 - z0, 2.2, "steel")); y += 13.0
        for f in (0.33, 0.66): parts.append(("box", x0, x1, y0, y1, z0 + (z1 - z0) * f - 2, z0 + (z1 - z0) * f + 2, "steel"))
        q = own(build(f"{T}_{n}", parts, M), like.size, hinge=like.hinge)
        if like.moving: q.moving = like.moving
        P[n] = q
    # ---- the wall lamp in its cage (as 946's: its back on x 0, its light at the hinge)
    cage = [("box", 0, 3, -9, 9, 38, 74, "steel"), ("cyl", "z", 9, 0, 56, 24, 5.5, "lamp"), ("box", 3, 16, -8, 8, 42, 44, "steel"), ("box", 3, 16, -8, 8, 68, 70, "steel")]
    cage += [("box", 14.6, 16, y - 0.6, y + 0.6, 44, 68, "steel") for y in (-7.4, 0, 7.4)]
    P["Torch"] = own(build(f"{T}_Lamp", cage, M), V(16, 18, 74), False, hinge=V(16, 0, 56))
    return P


def box_of(cp, n):
    q = cp[unreal.Name(n)]
    return bounds_of(q.mesh.get_bounding_box(), q.adjust), q


# ================================================================================================ the packs' meshes, measured and fitted
def fit(n, e, cp, M, T, log):
    """a json entry as a piece, and what was measured; None (said in the log) when the mesh is not in the project or does not fit"""
    like = cp.get(unreal.Name(e.get("like", n)))
    if e.get("box"): bx, by, bz = e["box"]; lb = (-bx / 2.0, bx / 2.0, -by / 2.0, by / 2.0, 0.0, float(bz))
    elif like is not None and like.mesh: lb = bounds_of(like.mesh.get_bounding_box(), like.adjust)
    elif like is not None: lb = (-like.size.x / 2, like.size.x / 2, -like.size.y / 2, like.size.y / 2, 0.0, like.size.z)
    else: log.append(f"{T}.{n}: the castle has no such piece and the json no box: left out"); return None, None
    D = (lb[1] - lb[0], lb[3] - lb[2], lb[5] - lb[4]); size = V(*D)
    if e.get("own"):
        return own(shape(e["own"], lb, M, f"{T}_{n.replace('.', '')}"), like.size if like is not None and not e.get("box") else size, bool(e.get("collision", e["own"] != "sign"))), {"own": e["own"], "box": [r1(x) for x in D]}
    m = find(e["mesh"])
    if not m: log.append(f"{T}.{n}: {e['mesh']} is not in the project: the office's piece stays"); return None, None
    b = m.get_bounding_box(); ext = (b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
    front = e.get("front", "auto"); guessed = front == "auto"
    if guessed: front = "+x" if (ext[0] >= ext[1]) == (D[0] >= D[1]) else "+y"
    yaw = YAW[front]; ex, ey = (ext[1], ext[0]) if front.endswith("y") else (ext[0], ext[1])
    # (one scale on every axis, the most that keeps it in the box; grown a little at most: a real locker is a real locker's size)
    room = [d / max(x, 1.0) for d, x in zip(D, (ex, ey, ext[2]))]
    if e.get("wall"): room = room[1:]          # (a thing on the wall may stand out more than the castle's)
    sc = min(min(room), float(J["grow"]))
    rec = {"mesh": m.get_path_name().split(".")[0], "size": [r1(x) for x in ext], "box": [r1(x) for x in D], "front": front, "front_guessed": guessed, "scale": round(sc, 3)}
    if sc < float(J["shrink"]): log.append(f"{T}.{n}: {m.get_name()} {rec['size']} is too big for {rec['box']}: the office's piece stays"); rec["left_out"] = True; return None, rec
    r = unreal.Transform(V(0, 0, 0), rot(yaw=yaw), V(sc, sc, sc)); q = bounds_of(b, r)
    at = V(-(q[0] + q[1]) / 2, -(q[2] + q[3]) / 2, -q[4])
    if e.get("wall"):          # (its back where the castle piece's is; a prop's 5 cm nearer the wall than FurnishWalls stands it; at the piece's height, or lift cm up)
        at = V(at.x - 5.0 if e.get("box") else lb[0] - q[0], at.y, float(e["lift"]) - q[4] if "lift" in e else (lb[4] + lb[5]) / 2 - (q[4] + q[5]) / 2)
    p = rd_piece(m, unreal.Transform(at, rot(yaw=yaw), V(sc, sc, sc)), V(q[1] - q[0], q[3] - q[2], q[5] - q[4]), bool(e.get("collision", True)))
    if e.get("hinge"): part(n, e, p, m, M, T, log, rec)
    rec["laid"] = [r1(p.size.x), r1(p.size.y), r1(p.size.z)]
    return p, rec


def part(n, e, p, m, M, T, log, rec):
    """a container's lid or door: the pack's own part, or a plain steel lid; its hinge in the piece's frame, its mesh's origin moved onto it. A part modelled where it
    sits is left there; one modelled about an origin of its own is set on the body (which of the two it was is measured and written down)"""
    t = p.adjust; b = m.get_bounding_box(); body = bounds_of(b, t); back = e["hinge"] == "back"
    if e.get("lid"):
        r = min(body[1] - body[0], body[3] - body[2]) / 2 + 1.0
        sc = t.scale3d.x
        # (made in the body mesh's own axes and size: the game gives a part the piece's turn and scale. A disc is the same turned)
        f = ML.inverse_transform_location(unreal.Transform(V(0, 0, 0), t.rotation.rotator(), V(sc, sc, sc)), V(r, 0.0, 1.5))
        lid = build(f"{T}_Lid{n}", [("cyl", "z", f.x, f.y, f.z, 3.0 / sc, r / sc, "steel")], M)
        p.moving = lid; p.hinge = V((body[0] + body[1]) / 2 - r, (body[2] + body[3]) / 2, body[5]); rec["part"] = "a lid of its own"; p.size = V(p.size.x, p.size.y, p.size.z + 3.0); return
    top = find(e["top"])
    if not top: log.append(f"{T}.{n}: {e['top']} is not in the project: no part to open"); return
    tb = top.get_bounding_box(); q = bounds_of(tb, t)
    over = lambda a0, a1, c0, c1: max(0.0, min(a1, c1) - max(a0, c0)) / max(min(a1 - a0, c1 - c0), 1.0)
    sits = over(q[0], q[1], body[0], body[1]) > 0.8 and over(q[2], q[3], body[2], body[3]) > 0.8 and (abs(q[4] - body[5]) < 0.3 * (body[5] - body[4]) if back else over(q[4], q[5], body[4], body[5]) > 0.8)
    if not back and not sits: sits = over(q[2], q[3], body[2], body[3]) > 0.8 and over(q[4], q[5], body[4], body[5]) > 0.8 and abs(q[1] - body[1]) < 12.0
    mv = V(0, 0, 0)
    if not sits:          # (set on the body: a lid on its top, a door on its front face)
        mv = V((body[0] + body[1] - q[0] - q[1]) / 2 if back else body[1] - q[0], (body[2] + body[3] - q[2] - q[3]) / 2, body[5] - q[4] if back else (body[4] + body[5] - q[4] - q[5]) / 2)
    q = (q[0] + mv.x, q[1] + mv.x, q[2] + mv.y, q[3] + mv.y, q[4] + mv.z, q[5] + mv.z)
    hinge = V(q[0], (q[2] + q[3]) / 2, q[4]) if back else V(q[1], q[2] if e["hinge"] == "left" else q[3], q[4])
    # (the part's shift in its own axes: the point of the mesh that lies on the hinge becomes its origin)
    on = ML.inverse_transform_location(t, V(hinge.x - mv.x, hinge.y - mv.y, hinge.z - mv.z))
    p.moving = shifted(top, V(-on.x, -on.y, -on.z), f"Part{n}"); p.hinge = hinge
    p.size = V(max(body[1], q[1]) - min(body[0], q[0]), max(body[3], q[3]) - min(body[2], q[2]), max(body[5], q[5]) - min(body[4], 0.0))
    rec["part"] = {"mesh": top.get_name(), "sat": bool(sits), "moved": [r1(mv.x), r1(mv.y), r1(mv.z)], "hinge": [r1(hinge.x), r1(hinge.y), r1(hinge.z)]}


# ================================================================================================ the level
def level():
    # ---- brokenspire's kinds, and the fortress's office pieces and containers' words, as text
    les.load_level(WILD); g = gen_of_open(); mtexts = [m.export_text() for m in g.get_editor_property("monsters")]; del g; collect()
    les.load_level(FORT); g = gen_of_open(); fp = g.get_editor_property("pieces")
    office = {str(k)[7:]: fp[k].export_text() for k in fp.keys() if str(k).startswith("Office.") and not str(k).startswith("Office.Fortress.")}
    words = {str(k)[7:]: str(v) for k, v in g.get_editor_property("container_words21").items() if str(k).startswith("Office.")}
    del g, fp; collect()
    assert len(office) > 60, ("heaven_fortress has no office pieces: run 947 building", len(office))
    les.load_level(DST)
    w = ues.get_editor_world(); assert w.get_path_name().startswith(DST + "."), w.get_path_name()
    gen = gen_of_open(); pieces = dict(gen.get_editor_property("pieces"))
    # (what an earlier run laid is taken away first: the castle's own pieces are what is measured)
    for k in [k for k in pieces if str(k).startswith(("Bunker.", "BunkerDeep.", "Bunk."))]: del pieces[k]
    plain = sorted(str(k) for k in pieces if "." not in str(k))
    MATS = materials(); log = []; rec = {}; new = {}
    for T in THEMES:
        for n, txt in office.items(): p = unreal.RDPiece(); p.import_text(txt); new[f"{T}.{n}"] = p
        for n, p in shell(T, MATS[T], pieces).items(): new[f"{T}.{n}"] = p
        table = dict(J["pieces"])
        if T == "BunkerDeep": table.update(J["deep"])
        for n, e in table.items():
            p, r = fit(n, e, pieces, MATS[T], T, log)
            if r: rec[f"{T}.{n}"] = r
            if not p: continue
            had = new.get(f"{T}.{n}")
            if had is not None and had.moving and not p.moving: log.append(f"{T}.{n}: a container in the office and no part to open here: the office's stays"); r["left_out"] = True; continue
            new[f"{T}.{n}"] = p
        # (a prop by the walls must have a plain name too: the theme's own is asked for first)
        for n in J["props"]:
            if f"{T}.{n}" in new: new.setdefault(n, new[f"{T}.{n}"])
    props = [n for n in J["props"] if n in new and all(f"{T}.{n}" in new for T in THEMES)]
    for n in J["props"]:
        if n not in props: log.append(f"the prop {n} is left out")
    bare = [n for n in plain if f"Bunker.{n}" not in new]
    for k, p in new.items(): pieces[unreal.Name(k)] = p
    gen.set_editor_property("pieces", pieces)
    cw = dict(gen.get_editor_property("container_words21"))
    for k in [k for k in cw if str(k).startswith("Bunker")]: del cw[k]
    for T in THEMES:
        for n, wd in {**words, **J["words"]}.items(): cw[unreal.Name(f"{T}.{n}")] = wd
    gen.set_editor_property("container_words21", cw)
    # ---- the monsters: every kind the bunkers' lines name must be there, with a weight (a wild kind has none in a dungeon's draw)
    mons = []
    for t in mtexts: d = unreal.RDMonsterDef(); d.import_text(t); mons.append(d)
    lines = [str(x) for x in J["kinds"]]; asked = sorted({n for x in lines for n in x.split("|")[2].split(",")}); lost = []; weighed = 0
    hit = lambda name, n: name.startswith(n[:-1]) if n.endswith("*") else name == n
    for n in asked:
        if not any(hit(str(d.name), n) for d in mons): lost.append(n)
    for d in mons:
        if d.weight <= 0.0 and any(hit(str(d.name), n) for n in asked): d.weight = 1.0; weighed += 1
    gen.set_editor_property("monsters", mons)
    bands = [tuple(int(v) for v in x.split("|")[:2]) for x in lines]
    assert all(any(a <= t <= b for a, b in bands) for t in range(1, 31)), ("a tier without a line of kinds", bands)
    # ---- the level's own
    gen.set_editor_property("tier_themes", [unreal.Name(t) for t in THEMES]); gen.set_editor_property("mixed_themes", [unreal.Name(t) for t in THEMES])
    gen.set_editor_property("theme_props", [unreal.Name(n) for n in props])
    gen.set_editor_property("theme_prop_spacing", float(J["prop_spacing"])); gen.set_editor_property("theme_prop_chance", float(J["prop_chance"]))
    gen.set_editor_property("dungeon_light_tint", unreal.LinearColor(*J["light"], 1.0)); gen.set_editor_property("dungeon_light_tint_share", float(J["light_share"]))
    for k, v in (("tier_floors", True), ("tier_floor_depth", 450.0), ("stair_tiles", 4), ("max_tier", 2), ("dungeon_key", "bunker:test"), ("dungeon_title", J["title"]),
                 ("town_level", WILD), ("catacombs_level", ""), ("final_boss_on", False), ("menu_level", ""), ("dungeon_tier_base", 0), ("dungeon_tier_cap", 2),
                 ("bunker34", True), ("bunker_kind_lines34", lines), ("bunker_default_tier34", 1)):
        gen.set_editor_property(k, v)
    gen.modify(); gen.build_start_section(); les.save_current_level()
    json.dump({"_doc": "Written by 988 level: each mesh's own size, the box of the castle's piece it stands for, the scale and the front it was given (cm).", "pieces": rec, "left_out": log,
               "castle_names_without_a_bunker_piece": bare, "kinds_not_found": lost}, open(MEASURED, "w", encoding="utf-8", newline="\n"), indent=1)
    print("988 level", DST, "| pieces", len(new), "| from the packs", sum(1 for r in rec.values() if "mesh" in r and not r.get("left_out")), "| fronts guessed", sum(1 for r in rec.values() if r.get("front_guessed")),
          "| kinds", len(mons), "given a weight", weighed, "| KINDS NOT FOUND", lost, "| props", props)
    print("988 castle names with no bunker piece (the castle's own would be laid)", bare)
    for x in log: print("988 LEFT OUT", x)


def wild():
    les.load_level(WILD); gen = gen_of_open()
    assert eal.does_asset_exist(DST), "no bunkers level: 988 saveas, then 988 level"
    names = [str(d.name) for d in gen.get_editor_property("monsters")]; lines = [str(x) for x in J["guards"]]
    lost = [n for x in lines for n in x.split("|")[2].split(",") if not any(m.startswith(n[:-1]) if n.endswith("*") else m == n for m in names)]
    gen.set_editor_property("bunker_level34", DST); gen.set_editor_property("bunker_guard_lines34", lines)
    gen.set_editor_property("bunker_guard_count34", unreal.IntPoint(int(J["guard_count"][0]), int(J["guard_count"][1])))
    gen.modify(); les.save_current_level()
    kinds = [str(k.name) for k in gen.get_editor_property("wild_scenery_kinds")]
    print("988 wild: level", gen.get_editor_property("bunker_level34"), "| guard lines", len(lines), "| KINDS NOT FOUND", lost, "| the place's kind there", "w32_bunker" in kinds)


# ================================================================================================ the pictures
def shoot(world, comps, name, out, look, dist):
    """one picture in the base colour of components near `look`, from its four sides (x +X, y +Y, mx -X, my -Y); run it twice when the pack is new: a mesh or a material still compiling is drawn black or as a grid"""
    for view, yaw in (("x", 180.0), ("y", -90.0), ("mx", 0.0), ("my", 90.0)):
        d = V(math.cos(math.radians(yaw + 180.0)), math.sin(math.radians(yaw + 180.0)), 0.0)
        cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, look + d * dist, rot(yaw=yaw))
        try:
            c = cam.capture_component2d; rt = unreal.RenderingLibrary.create_render_target2d(world, 512, 512, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            c.texture_target = rt; c.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR; c.fov_angle = 40.0; c.capture_every_frame = False; c.capture_on_movement = False
            c.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
            for a in comps: c.show_only_actor_components(a)
            for _ in range(3): c.capture_scene()
            unreal.RenderingLibrary.export_render_target(world, rt, out, f"{name}_{view}.png")
        finally: eas.destroy_actor(cam)


def lineup(out, what):
    os.makedirs(out, exist_ok=True); world = ues.get_editor_world(); O = V(0.0, 0.0, 300000.0); todo = []; lost = []
    if what == "theme":
        cp = gen_of_open().get_editor_property("pieces")
        for k in cp.keys():
            if str(k).startswith(("Bunker.", "BunkerDeep.")) and cp[k].mesh and not cp[k].hidden: todo.append((str(k), cp[k].mesh, cp[k].adjust, cp[k].moving, cp[k].hinge))
    else:
        for s in dict.fromkeys([e[k] for t in ("pieces", "deep") for e in J[t].values() for k in ("mesh", "top") if k in e] + J["candidates"]):
            m = find(s)
            if m: todo.append((m.get_name(), m, unreal.Transform(), None, None))
            else: lost.append(s)
    for name, m, t, mov, hinge in todo:
        q = bounds_of(m.get_bounding_box(), t); acts = []
        try:
            a = eas.spawn_actor_from_object(m, O); a.set_actor_transform(ML.compose_transforms(t, unreal.Transform(O, rot(), V(1, 1, 1))), False, False); acts.append(a)
            if mov:
                a = eas.spawn_actor_from_object(mov, O); a.set_actor_transform(unreal.Transform(O + hinge, t.rotation.rotator(), t.scale3d), False, False); acts.append(a)
            half = max(q[1] - q[0], q[3] - q[2], q[5] - q[4]) / 2.0
            shoot(world, acts, name.replace(".", "_"), out, O + V((q[0] + q[1]) / 2, (q[2] + q[3]) / 2, (q[4] + q[5]) / 2), half * 4.2 + 20.0)
            print(f"988 lineup {name}: {q[1] - q[0]:.0f} x {q[3] - q[2]:.0f} x {q[5] - q[4]:.0f} cm, from x {q[0]:.0f} y {q[2]:.0f} z {q[4]:.0f}")
        finally:
            for a in acts: eas.destroy_actor(a)
    print("988 lineup", len(todo), "pictured in", out, "| NOT IN THE PROJECT", lost)


arg = sys.argv[1] if len(sys.argv) > 1 else "level"
if arg == "saveas":
    assert not eal.does_asset_exist(DST), "bunkers exists: set it up with 988 level"
    if not ues.get_editor_world().get_path_name().startswith(SRC + "."): les.load_level(SRC)
    ok = unreal.EditorLoadingAndSavingUtils.save_map(ues.get_editor_world(), DST)
    print("988 saved as", DST, ok, "| quitting: start the editor again and run 988 level"); unreal.SystemLibrary.quit_editor()
elif arg == "level": level()
elif arg == "wild": wild()
elif arg.split("=")[0] == "loot":
    sys.path.insert(0, HERE)
    import foes32_ue, things32_ue, loot34_ue
    for m_ in (foes32_ue, things32_ue, loot34_ue): importlib.reload(m_)
    rest = [arg.split("=", 1)[1]] if "=" in arg else []; rest += sys.argv[2:]
    loot34_ue.run(lambda t: print("988", t), next((r for r in rest if r != "again"), ""), "again" in rest)
elif arg == "vehicles" or arg.split("=")[0] == "foes":
    # (each in a file of its own, given this one's helpers)
    import types
    sys.path.insert(0, HERE); import foes32_ue; importlib.reload(foes32_ue); K_ = types.SimpleNamespace(**{k: v for k, v in globals().items() if not k.startswith("__")}); say = lambda t: print("988", t)
    if arg == "vehicles": import junkcars32_ue, bunkercars34_ue as m_; importlib.reload(junkcars32_ue); importlib.reload(m_); m_.run(say, K_)
    else: import bunkerfoes34_ue as m_; importlib.reload(m_); m_.run(say, K_, arg.split("=", 1)[1] if "=" in arg else "", "again" in sys.argv[2:])
elif arg == "lineup": lineup(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else "candidates")
else: raise SystemExit("988: saveas | level | wild | loot[=<pictures>] [again] | vehicles | foes=<bunkerfoes34.py's folder> [again] | lineup <dir> [theme]")
collect()