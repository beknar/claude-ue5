"""969: the user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 5's animals, by part.

    969_animals25.py pigeons,dogs,cats   the squares' animals made in Blender (pipeline/blender_numpy/animals25.py: its FBX and coats in
        claude_ue5/SourceArt/list25/animals25, its measures in SourceArt/list25/animals25.json) onto brokenspire:
        - each shape of the part's family (pigeons: Pigeon; dogs: Hound, Mastiff, Terrier, Sheepdog; cats: Cat) imported under
          /Game/RandomDungeon/Animals25/<Shape>: SK_A25_<Shape> (its own skeleton) and its takes as AnimSequences (Idle, Walk, Run, Flee, Sit,
          and the pigeon's Peck, TakeOff, Fly, the dogs' Sniff), each checked against the length Blender built; imported into a scratch folder
          first and moved over the old ones only once every take came in (915's lesson: an import over a mesh keeps the old clips' keys);
        - each coat's texture T_A25_<Shape>_<Coat> and its instance MI_A25_<Shape>_<Coat> of /Game/RandomDungeon/Animals25/M_A25_Coat (the
          texture as base colour, roughness 0.75, used with skeletal meshes; made once);
        - brokenspire's generator's SquareAnimals25: the family's entries made anew, one a shape and coat ("<Shape>.<Coat>"; kind 1 a pigeon,
          2 the dog, 4 a cat), its clips, coat, the strides' ground speeds from animals25.json (Walk, Run, Flee), TakeOff's length, the feet
          bones and their rest height (the test's feet), its half length. ARDSquareLife24 (RDList24j.cpp, RDList25j.cpp) makes the squares'
          pigeons, dog and cats from them (rd.Animals25 0: list 24's stand-ins).
        Then 869 (the new materials' usage for a packaged game).
Blender first: -b -P pipeline/blender_numpy/animals25.py -- claude_ue5/SourceArt/list25/animals25 [--render <dir>]
Run on the editor with any level open (it opens the scratch level to move clips, then brokenspire)."""
import unreal, sys, os, json, gc

ARGS = [a for a in (sys.argv[1].split(",") if len(sys.argv) > 1 else []) if a]
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "list25")
SRC = os.path.join(SA, "animals25")
J = json.load(open(os.path.join(SA, "animals25.json"), encoding="utf-8"))
DT = "/Game/RandomDungeon/Animals25"
PARENT = DT + "/M_A25_Coat"
FAMILY = {"pigeons": ("Pigeon", 1), "dogs": ("Dog", 2), "cats": ("Cat", 4)}
KEYS = ["Idle", "Walk", "Run", "Flee", "Sit", "Peck", "Sniff", "TakeOff", "Fly"]


def folder(p):
    if not eal.does_directory_exist(p): eal.make_directory(p)


def generator():
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MAP + "."):
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MAP)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(MAP + "."), w.get_path_name()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator))


def clip_key(name):
    k = name.split("_")[-1]
    return k if k in KEYS else None


def assets_of(d):
    a = [unreal.load_asset(p.split(".")[0]) for p in eal.list_assets(d, recursive=False)] if eal.does_directory_exist(d) else []
    mesh = next((x for x in a if isinstance(x, unreal.SkeletalMesh)), None)
    seqs = {clip_key(x.get_name()): x for x in a if isinstance(x, unreal.AnimSequence) and clip_key(x.get_name())}
    return mesh, seqs


def clip_off(R, k, s):
    """how a clip's length differs from Blender's, or None within a frame (Interchange samples at 30 a second)"""
    L = float(R["clips"].get(k, {}).get("length_s", s.get_play_length()))
    return f"{k} {s.get_play_length():.3f} s for {L:.3f}" if L > 0 and abs(s.get_play_length() - L) > 1.0 / 30.0 + 0.005 else None


def fbx_options(mesh_too, skeleton=None):
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", mesh_too); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh_too else unreal.FBXImportType.FBXIT_ANIMATION)
    if skeleton: o.set_editor_property("skeleton", skeleton)
    if mesh_too: o.skeletal_mesh_import_data.set_editor_property("update_skeleton_reference_pose", True)
    # (the mesh alone first; its takes in a call of their own into a scratch folder: import_shape)
    o.set_editor_property("import_animations", not mesh_too); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    return o


def run_task(path, dest, opts):
    t = unreal.AssetImportTask(); t.filename = path; t.destination_path = dest
    t.automated = True; t.replace_existing = True; t.save = True; t.options = opts
    TOOLS.import_asset_tasks([t])
    return list(t.imported_object_paths)


def import_shape(shape, R):
    """the mesh (over what is there: the level keeps pointing at it), then every take into a scratch folder, checked, and only then moved
    over the shape's old clips (with the scratch level open: brokenspire holds them)"""
    d = f"{DT}/{shape}"; folder(d)
    fbx = os.path.join(SRC, R["fbx"])
    if not os.path.exists(fbx): raise RuntimeError(f"969: {fbx} is not there: run animals25.py first")
    run_task(fbx, d, fbx_options(True))
    mesh, _s = assets_of(d)
    if not mesh: raise RuntimeError(f"969: {shape}: no skeletal mesh came from {fbx}")
    tmp = f"{d}/_takes"
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    run_task(fbx, tmp, fbx_options(False, mesh.get_editor_property("skeleton")))
    new = {}
    for p in eal.list_assets(tmp, recursive=True):
        x = unreal.load_asset(p.split(".")[0])
        if isinstance(x, unreal.AnimSequence) and clip_key(x.get_name()):
            new[clip_key(x.get_name())] = (p.split(".")[0], x.get_name(), clip_off(R, clip_key(x.get_name()), x))
        x = None
    want = list(R["clips"])
    bad = [k for k in want if k not in new] + [new[k][2] for k in want if k in new and new[k][2]]
    if bad:
        eal.delete_directory(tmp)
        raise RuntimeError(f"969: {shape}'s takes did not import as Blender built them ({bad}): its clips are left as they were")
    mesh = None
    old = [p.split(".")[0] for p in eal.list_assets(d, recursive=False) if eal.find_asset_data(p.split(".")[0]).asset_class_path.asset_name == "AnimSequence"]
    if old:
        if not ues.get_editor_world().get_path_name().startswith(SCRATCH + "."):
            unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
        gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        for p in old: eal.delete_asset(p)
    for k in want: eal.rename_asset(new[k][0], f"{d}/{new[k][1]}")
    eal.delete_directory(tmp)
    mesh, seqs = assets_of(d)
    for k, s in seqs.items():
        L = float(R["clips"].get(k, {}).get("length_s", s.get_play_length()))
        s.set_editor_property("rate_scale", s.get_play_length() / L if L > 0 and abs(s.get_play_length() - L) > 0.002 else 1.0)
        eal.save_loaded_asset(s, only_if_is_dirty=False)
    return mesh, seqs


def parent_material():
    m = unreal.load_asset(PARENT)
    if m: return m
    folder(DT)
    m = TOOLS.create_asset("M_A25_Coat", DT, unreal.Material, unreal.MaterialFactoryNew())
    ts = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -420, 0)
    ts.set_editor_property("parameter_name", "Coat")
    # (a parameter with no texture does not compile: the engine's default until each coat's instance sets its own)
    dt = unreal.load_asset("/Engine/EngineResources/DefaultTexture")
    if dt: ts.set_editor_property("texture", dt)
    MEL.connect_material_property(ts, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    r = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -420, 260); r.set_editor_property("r", 0.75)
    MEL.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    sp = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -420, 360); sp.set_editor_property("r", 0.3)
    MEL.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    m.set_editor_property("used_with_skeletal_mesh", True)
    MEL.recompile_material(m); eal.save_loaded_asset(m, only_if_is_dirty=False)
    REPORT.append("M_A25_Coat made")
    return m


def coat_instance(shape, coat, rec, parent):
    d = f"{DT}/{shape}"
    png = os.path.join(SRC, rec["file"])
    if not os.path.exists(png): raise RuntimeError(f"969: {png} is not there")
    tn = f"T_A25_{shape}_{coat}"
    t = unreal.AssetImportTask(); t.filename = png; t.destination_path = d; t.destination_name = tn
    t.automated = True; t.replace_existing = True; t.save = True
    TOOLS.import_asset_tasks([t])
    tex = unreal.load_asset(f"{d}/{tn}")
    if not tex: raise RuntimeError(f"969: {tn} did not import")
    mn = f"MI_A25_{shape}_{coat}"
    mi = unreal.load_asset(f"{d}/{mn}") or TOOLS.create_asset(mn, d, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    MEL.set_material_instance_texture_parameter_value(mi, "Coat", tex)
    MEL.update_material_instance(mi)
    eal.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


def do_family(part):
    fam, kind = FAMILY[part]
    shapes = [n for n, r in J["shapes"].items() if r.get("family") == fam]
    if not shapes: raise RuntimeError(f"969 {part}: no {fam} in animals25.json")
    parent = parent_material()
    made = []
    for shape in shapes:
        R = J["shapes"][shape]
        mesh, seqs = import_shape(shape, R)
        missing = [k for k in R["clips"] if k not in seqs]
        assert not missing, f"969: {shape} is missing {missing}"
        mis = {coat: coat_instance(shape, coat, rec, parent) for coat, rec in R["coats"].items()}
        first = next(iter(mis.values()))
        ms = list(mesh.get_editor_property("materials"))
        for k in range(len(ms)): ms[k].set_editor_property("material_interface", first)
        mesh.modify(); mesh.set_editor_property("materials", ms); eal.save_loaded_asset(mesh, only_if_is_dirty=False)
        feet = R["feet_bones_rest_z_cm"]
        for coat, mi in mis.items():
            made.append(dict(name=f"{shape}.{coat}", mesh=mesh, mat=mi, seqs=seqs, R=R, feet=feet))
        REPORT.append(f"{part}: {shape}: {mesh.get_name()} ({R['triangles']} triangles), clips {sorted(seqs)}, coats {sorted(mis)}; "
                      f"walk {R.get('walk_speed_cm_s')} / run {R.get('run_speed_cm_s')} / flee {R.get('flee_speed_cm_s')} cm/s")
    g = generator()
    old = list(g.get_editor_property("square_animals25"))
    kept = [a for a in old if int(a.get_editor_property("kind")) != kind]
    new = []
    for m in made:
        R, s = m["R"], m["seqs"]
        a = unreal.RDSquareAnimal25()
        a.set_editor_property("name", m["name"]); a.set_editor_property("kind", kind)
        a.set_editor_property("mesh", m["mesh"]); a.set_editor_property("material", m["mat"])
        a.set_editor_property("idle", s.get("Idle")); a.set_editor_property("eat", s.get("Peck") or s.get("Sniff"))
        a.set_editor_property("walk", s.get("Walk")); a.set_editor_property("run", s.get("Run")); a.set_editor_property("flee", s.get("Flee"))
        a.set_editor_property("sit", s.get("Sit")); a.set_editor_property("take_off", s.get("TakeOff")); a.set_editor_property("fly", s.get("Fly"))
        a.set_editor_property("scale", 1.0); a.set_editor_property("mesh_yaw", 0.0); a.set_editor_property("mesh_z", 0.0)
        a.set_editor_property("walk_clip_speed", float(R.get("walk_speed_cm_s") or 30.0))
        a.set_editor_property("run_clip_speed", float(R.get("run_speed_cm_s") or 100.0))
        a.set_editor_property("flee_clip_speed", float(R.get("flee_speed_cm_s") or 120.0))
        a.set_editor_property("take_off_secs", float(R["clips"].get("TakeOff", {}).get("length_s", 0.5)))
        a.set_editor_property("feet", [unreal.Name(b) for b in m["feet"]])
        a.set_editor_property("foot_z", float(sum(m["feet"].values()) / max(len(m["feet"]), 1)))
        a.set_editor_property("half_length", float(R["size_cm"]["length_x"]) * 0.5)
        new.append(a)
    g.set_editor_property("square_animals25", kept + new)
    g.modify(); les.save_current_level()
    REPORT.append(f"{part}: SquareAnimals25 {[str(a.get_editor_property('name')) for a in kept + new]} (was {len(old)})")


for _p in ARGS:
    if _p not in FAMILY: raise SystemExit(f"969: unknown part {_p} (pigeons, dogs, cats)")
for _p in ARGS:
    do_family(_p)
if ARGS: REPORT.append("now 869 (the new materials' usage for a packaged game)")
print("ANIMALS25 " + " | ".join(REPORT) if REPORT else "ANIMALS25 nothing asked: 969_animals25.py pigeons,dogs,cats")
for _n in ("g", "old", "kept", "new", "made", "m", "a", "mesh", "seqs", "mis", "first", "ms", "parent", "R", "s"):
    globals().pop(_n, None)
gc.collect()
