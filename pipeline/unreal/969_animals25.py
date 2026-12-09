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
    969_animals25.py wagon   PR 6's covered wagon (pipeline/blender_numpy/wagon25.py: its FBX and textures in
        claude_ue5/SourceArt/list25/wagon25, its measures in SourceArt/list25/wagon25.json) and its driver's clips (town_work_clips.py
        only=Reins,ReinsDrive writefbx into SourceArt/list25/wagon25/driver) onto brokenspire:
        - SK_W25_Wagon (its own skeleton, no takes: the game drives its wheels' and front axle's bones) and SM_W25_Collar under
          /Game/RandomDungeon/Wagon25, their textures T_W25_<kind> and instances MI_W25_<kind> of PR 5's M_A25_Coat on their slots;
        - AS_W25_Reins and AS_W25_ReinsDrive on the NPC pack's skeleton (imported into a scratch folder, then moved), every crowd look on
          that skeleton made compatible and named a driver's look;
        - the pack's horse (brokenspire's HorseDef) measured on its own triangles: its length behind and before its origin, its half
          width and height, the neck's section where the collar goes (the collar's place and scale on the nearest neck bone) and the
          bit's two sides at the mouth (on the nearest head bone); written to SourceArt/list25/wagon25_horse.json;
        - brokenspire's generator's Wagon25 (RDList25e.cpp: the wagon in place of list 24's ox cart, rd.Wagon25 0 the cart again).
        Then 869.
Blender first: -b -P pipeline/blender_numpy/animals25.py -- claude_ue5/SourceArt/list25/animals25 [--render <dir>]
  and for the wagon: -b -P pipeline/blender_numpy/wagon25.py -- claude_ue5/SourceArt/list25/wagon25 [--render <dir>], and
  -b -P pipeline/blender_numpy/town_work_clips.py -- <src>/SKM_Manny.fbx <src>/Body_Character01.fbx <src>/MM_Idle.fbx <src>/MM_Walk_Fwd.fbx
  claude_ue5/SourceArt/list25/wagon25/driver only=Reins,ReinsDrive writefbx (<src>: SourceArt/brokenspire/work_clips/src)
Run on the editor with any level open (it opens the scratch level to move clips, then brokenspire)."""
import unreal, sys, os, json, gc, math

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


# ================================================================================================ PR 6: the covered wagon
WSRC = os.path.join(SA, "wagon25")
WT = "/Game/RandomDungeon/Wagon25"
NPC_SKEL = "/Game/NPC_Characters_Pack/Demoscene_UE5/Mesh/SKM_Manny_Skeleton"
# (5.9's Python names it ProceduralMeshLibrary: r25 stopped on the Kismet name)
KP = unreal.ProceduralMeshLibrary
APE = unreal.AnimPoseExtensions


def wagon_textures(parent, kinds):
    out = {}
    for k in kinds:
        png = os.path.join(WSRC, f"T_W25_{k}.png")
        if not os.path.exists(png): raise RuntimeError(f"969 wagon: {png} is not there: run wagon25.py first")
        t = unreal.AssetImportTask(); t.filename = png; t.destination_path = WT; t.destination_name = f"T_W25_{k}"
        t.automated = True; t.replace_existing = True; t.save = True
        TOOLS.import_asset_tasks([t])
        tex = unreal.load_asset(f"{WT}/T_W25_{k}")
        mi = unreal.load_asset(f"{WT}/MI_W25_{k}") or TOOLS.create_asset(f"MI_W25_{k}", WT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", parent)
        MEL.set_material_instance_texture_parameter_value(mi, "Coat", tex)
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, only_if_is_dirty=False)
        out[k] = mi
    return out


def slot_kind(name):
    n = str(name)
    return next((k for k in ("Wood", "Blue", "Red", "Iron", "Canvas", "Leather") if n.endswith("W25_" + k) or n.endswith("_" + k) or n == k), None)


def import_wagon(mis):
    folder(WT)
    fbx = os.path.join(WSRC, "SK_W25_Wagon.fbx")
    if not os.path.exists(fbx): raise RuntimeError(f"969 wagon: {fbx} is not there: run wagon25.py first")
    o = fbx_options(True); o.set_editor_property("import_animations", False)
    run_task(fbx, WT, o)
    mesh = unreal.load_asset(f"{WT}/SK_W25_Wagon")
    if not mesh: raise RuntimeError("969 wagon: SK_W25_Wagon did not import")
    ms = list(mesh.get_editor_property("materials")); bad = []
    for s in ms:
        k = slot_kind(s.get_editor_property("material_slot_name"))
        if k in mis: s.set_editor_property("material_interface", mis[k])
        else: bad.append(str(s.get_editor_property("material_slot_name")))
    if bad: raise RuntimeError(f"969 wagon: slots with no kind: {bad}")
    mesh.modify(); mesh.set_editor_property("materials", ms); eal.save_loaded_asset(mesh, only_if_is_dirty=False)
    # (the collar: a static mesh, no collision of its own)
    fc = os.path.join(WSRC, "SM_W25_Collar.fbx")
    oc = unreal.FbxImportUI(); oc.set_editor_property("import_mesh", True); oc.set_editor_property("import_as_skeletal", False)
    oc.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    oc.set_editor_property("import_materials", False); oc.set_editor_property("import_textures", False); oc.set_editor_property("import_animations", False)
    oc.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    oc.static_mesh_import_data.set_editor_property("combine_meshes", True)
    run_task(fc, WT, oc)
    col = unreal.load_asset(f"{WT}/SM_W25_Collar")
    if not col: raise RuntimeError("969 wagon: SM_W25_Collar did not import")
    sm = list(col.get_editor_property("static_materials"))
    for i, s in enumerate(sm):
        k = slot_kind(s.get_editor_property("material_slot_name"))
        if k in mis: col.set_material(i, mis[k])
    eal.save_loaded_asset(col, only_if_is_dirty=False)
    return mesh, col


def import_driver_clips():
    """AS_W25_Reins and AS_W25_ReinsDrive on the NPC pack's skeleton: into a scratch folder, checked, then moved over the old ones (915's
    lesson: an import over a clip keeps its old keys)"""
    d = os.path.join(WSRC, "driver"); fbx = os.path.join(d, "SK_Manny_Town_Work_Clips.fbx")
    if not os.path.exists(fbx): raise RuntimeError(f"969 wagon: {fbx} is not there: run town_work_clips.py ... only=Reins,ReinsDrive writefbx first")
    js = json.load(open(os.path.join(d, "town_work_clips.json"), encoding="utf-8"))
    skel = unreal.load_asset(NPC_SKEL)
    if not skel: raise RuntimeError("969 wagon: no NPC skeleton")
    tmp = WT + "/_driver"
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    run_task(fbx, tmp, fbx_options(False, skel))
    new = {}
    for p in eal.list_assets(tmp, recursive=True):
        x = unreal.load_asset(p.split(".")[0])
        if isinstance(x, unreal.AnimSequence):
            n = x.get_name()
            k = "ReinsDrive" if n.endswith("ReinsDrive") else "Reins" if n.endswith("Reins") else None
            if k: new[k] = p.split(".")[0]
    if sorted(new) != ["Reins", "ReinsDrive"]:
        eal.delete_directory(tmp); raise RuntimeError(f"969 wagon: the driver's takes came in as {sorted(new)}")
    out = {}
    for k, p in new.items():
        dst = f"{WT}/AS_W25_{k}"
        if eal.does_asset_exist(dst):
            if not ues.get_editor_world().get_path_name().startswith(SCRATCH + "."): unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
            gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc"); eal.delete_asset(dst)
        eal.rename_asset(p, dst)
        c = unreal.load_asset(dst)
        L = float(js["clips"][k].get("length_s", c.get_play_length()))
        if L > 0 and abs(c.get_play_length() - L) > 0.02: c.set_editor_property("rate_scale", c.get_play_length() / L)
        c.set_editor_property("enable_root_motion", False); c.set_editor_property("force_root_lock", True)
        eal.save_loaded_asset(c, only_if_is_dirty=False)
        out[k] = c
    eal.delete_directory(tmp)
    return out, js, skel


def verts_of_skeletal(sk):
    """a skeletal mesh's reference-pose vertices (its component space), through a static copy read by sections"""
    dm = unreal.DynamicMesh()
    dm, oc = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(sk, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    tmp = WT + "/_SM_W25_HorseProbe"
    if eal.does_asset_exist(tmp): eal.delete_asset(tmp)
    no = unreal.GeometryScriptCreateNewStaticMeshAssetOptions(); no.set_editor_property("enable_nanite", False); no.set_editor_property("enable_collision", False)
    sm, oc2 = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, tmp, no)
    vs = []
    for s in range(sm.get_num_sections(0)):
        vs += [(v.x, v.y, v.z) for v in KP.get_section_from_static_mesh(sm, 0, s)[0]]
    sm = None; gc.collect(); eal.delete_asset(tmp)
    return vs


def measure_horse(hm, col_hw, col_hh):
    """the pack's horse in its own frame (front +Y, its left +X): length behind and before its origin, half width, height; the collar's
    place and scale round the neck's base; the bit's sides at the mouth; each on its nearest neck / head bone (bone-local)"""
    V = verts_of_skeletal(hm)
    if len(V) < 100: raise RuntimeError(f"969 wagon: the horse's mesh gave {len(V)} vertices")
    H = max(v[2] for v in V)
    ref = APE.get_reference_pose(hm.skeleton)
    names = [str(n) for n in APE.get_bone_names(ref)]
    bpos = {n: APE.get_bone_pose(ref, n, unreal.AnimPoseSpaces.WORLD) for n in names}
    def nearest(p, want):
        c = [n for n in names if want in n.lower()] or names
        return min(c, key=lambda n: (bpos[n].translation - p).length())
    rec = {"vertices": len(V), "height": round(H, 1), "back": round(-min(v[1] for v in V), 1), "front": round(max(v[1] for v in V), 1),
           "half_width": round(max(abs(v[0]) for v in V if v[2] > 0.35 * H), 1)}
    # (the neck's base: the first neck bone's place; the section square to the neck there (a slab across the horse's length), the legs and
    # the head left out by height)
    necks = [n for n in names if "neck" in n.lower()]
    if not necks: raise RuntimeError(f"969 wagon: no neck bone among {names[:40]}")
    nb = min(necks, key=lambda n: bpos[n].translation.y)          # (the one furthest back: the neck's root)
    np0 = bpos[nb].translation
    yc = np0.y + 12.0
    sl = [v for v in V if abs(v[1] - yc) < 5.0 and np0.z - 75.0 < v[2] < np0.z + 75.0 and abs(v[0]) < 45.0]
    if len(sl) < 12: raise RuntimeError(f"969 wagon: the neck's section at y {yc:.0f} has {len(sl)} points")
    z0, z1 = min(v[2] for v in sl), max(v[2] for v in sl); xh = max(abs(v[0]) for v in sl)
    tilt = 28.0
    cs = unreal.Transform(unreal.Vector(0.0, yc, (z0 + z1) * 0.5),
                          unreal.MathLibrary.make_rot_from_xz(unreal.Vector(0.0, math.cos(math.radians(tilt)), math.sin(math.radians(tilt))),
                                                              unreal.Vector(0.0, -math.sin(math.radians(tilt)), math.cos(math.radians(tilt)))),
                          unreal.Vector(1.0, max(0.6, min(1.8, (xh + 3.0) / col_hw)), max(0.6, min(1.8, ((z1 - z0) * 0.5 * math.cos(math.radians(tilt)) + 3.0) / col_hh))))
    cb = nearest(cs.translation, "neck")
    rel = unreal.MathLibrary.compose_transforms(cs, bpos[cb].inverse())
    rec["collar"] = {"bone": cb, "centre": [round(x, 1) for x in (cs.translation.x, cs.translation.y, cs.translation.z)], "section_z": [round(z0, 1), round(z1, 1)],
                     "section_half_width": round(xh, 1), "scale": [round(cs.scale3d.y, 3), round(cs.scale3d.z, 3)], "tilt_deg": tilt}
    # (the bit: 11 cm behind the muzzle's tip, a third of the way up the head there, at each side of the mouth)
    head = [v for v in V if v[2] > 0.4 * H]
    tip = max(head, key=lambda v: v[1]); yb = tip[1] - 11.0
    sl2 = [v for v in head if abs(v[1] - yb) < 4.0 and v[2] > tip[2] - 40.0]
    if len(sl2) < 6: raise RuntimeError(f"969 wagon: the mouth's section at y {yb:.0f} has {len(sl2)} points")
    zb0, zb1 = min(v[2] for v in sl2), max(v[2] for v in sl2); xb = max(abs(v[0]) for v in sl2)
    bit = unreal.Vector(0.0, yb, zb0 + 0.35 * (zb1 - zb0))
    hb = nearest(bit, "head")
    inv = bpos[hb]
    rec["bit"] = {"bone": hb, "middle": [round(bit.x, 1), round(bit.y, 1), round(bit.z, 1)], "half_width": round(xb, 1), "muzzle_tip": [round(x, 1) for x in tip]}
    bl = inv.inverse_transform_location(unreal.Vector(xb + 1.0, bit.y, bit.z)); br = inv.inverse_transform_location(unreal.Vector(-xb - 1.0, bit.y, bit.z))
    return rec, rel, bl, br


def do_wagon():
    W = json.load(open(os.path.join(SA, "wagon25.json"), encoding="utf-8"))
    parent = parent_material()
    mis = wagon_textures(parent, ["Wood", "Blue", "Red", "Iron", "Canvas", "Leather"])
    mesh, col = import_wagon(mis)
    clips, cj, skel = import_driver_clips()
    g = generator()
    hd = g.get_editor_property("horse_def")
    hm = hd.get_editor_property("mesh")
    if not hm or not hd.get_editor_property("walk"): raise RuntimeError("969 wagon: brokenspire's HorseDef has no horse (933 level first)")
    hrec, crel, bit_l, bit_r = measure_horse(hm, float(W["collar"]["opening_half_width"]), float(W["collar"]["opening_half_height"]))
    json.dump(hrec, open(os.path.join(SA, "wagon25_horse.json"), "w", encoding="utf-8"), indent=1)
    # (the driver's looks: the crowd's on the NPC pack's skeleton (made compatible with it), grown-ups at their own size)
    looks = []
    for L in g.get_editor_property("crowd_looks24"):
        m = L.get_editor_property("mesh"); ms = m.get_editor_property("skeleton") if m else None
        if ms is None or ms.get_name() != skel.get_name() or abs(L.get_editor_property("scale") - 1.0) > 0.06: continue
        if ms != skel and not any(x == skel for x in ms.get_editor_property("compatible_skeletons")):
            ms.add_compatible_skeleton(skel); eal.save_loaded_asset(ms, only_if_is_dirty=False)
        looks.append(L.get_editor_property("name"))
    if not looks: raise RuntimeError("969 wagon: no crowd look on the NPC skeleton for the driver")
    V3 = lambda a: unreal.Vector(float(a[0]), float(a[1]), float(a[2]))
    def sock(s):
        k = cj["clips"]["Reins"][f"socket_rein_hand_{s}"]
        z = V3(k["z_axis_ue"]); x = V3(k["x_axis_ue"])
        return unreal.Transform(V3(k["location_ue"]), unreal.MathLibrary.make_rot_from_zx(z, x), unreal.Vector(1, 1, 1))
    R = cj["clips"]["Reins"]
    w = unreal.RDWagon25()
    sets = {"mesh": mesh, "collar": col, "driver_idle": clips["Reins"], "driver_drive": clips["ReinsDrive"], "line_material": mis["Leather"],
            "driver_looks": [unreal.Name(str(n)) for n in looks], "axle_bone": unreal.Name(W["axle_front"]["bone"]), "axle_pivot": V3(W["axle_front"]["pivot"]),
            "wheel_bones": [unreal.Name(W["wheels"][k]["bone"]) for k in ("fl", "fr", "rl", "rr")], "wheel_marks": [unreal.Name(W["wheels"][k]["mark"]) for k in ("fl", "fr", "rl", "rr")],
            "wheel_radius": [float(W["wheels"][k]["radius_cm"]) for k in ("fl", "fr", "rl", "rr")],
            "rear_axle_x": float(W["axle_rear"]["x"]), "front_axle_x": float(W["axle_front"]["pivot"][0]),
            "singletrees": [V3(e) for s in ("left", "right") for e in W["singletrees"][s]["ends"]],
            "seat_point": V3(W["seat"]["point"]), "foot_z": float(W["footboard"]["z"]),
            "driver_seat_fwd": float(R["seat_point_root"]["her"][1]), "driver_seat_up": float(R["seat_point_root"]["her"][2]), "driver_pelvis_up": float(R["pelvis_height_cm"]),
            "fist_r": V3(R["fists_root"]["r"]["her"]), "fist_l": V3(R["fists_root"]["l"]["her"]), "rein_socket_l": sock("l"), "rein_socket_r": sock("r"),
            "body_box_centre": V3(W["boxes"]["body"]["centre"]), "body_box_half": V3(W["boxes"]["body"]["half"]),
            "tongue_from_x": float(W["boxes"]["tongue"]["from_x"]), "tongue_to_x": float(W["boxes"]["tongue"]["to_x"]),
            "tongue_half_y": float(W["boxes"]["tongue"]["half_y"]), "tongue_top_z": float(W["boxes"]["tongue"]["top_z"]),
            "pair_half": float(W["pair_half_apart_cm"]), "collar_bone": unreal.Name(hrec["collar"]["bone"]), "collar_xf": crel,
            "collar_hook_l": V3(W["collar"]["hooks"]["l"]), "collar_hook_r": V3(W["collar"]["hooks"]["r"]),
            "bit_bone": unreal.Name(hrec["bit"]["bone"]), "bit_l": bit_l, "bit_r": bit_r,
            "horse_back": float(hrec["back"]), "horse_front": float(hrec["front"]), "horse_half_w": float(hrec["half_width"]), "horse_height": float(hrec["height"])}
    for k, v in sets.items(): w.set_editor_property(k, v)
    g.set_editor_property("wagon25", w)
    g.modify(); les.save_current_level()
    REPORT.append(f"wagon: {mesh.get_name()} ({W['triangles']} triangles, {len(W['bones'])} bones), {col.get_name()} ({W['collar_triangles']}); "
                  f"clips {sorted(clips)}; driver looks {len(looks)}; horse {hrec['back']} back / {hrec['front']} front / {hrec['half_width']} half wide / {hrec['height']} high; "
                  f"collar on {hrec['collar']['bone']} scale {hrec['collar']['scale']}; bit on {hrec['bit']['bone']} at {hrec['bit']['middle']}")


for _p in ARGS:
    if _p not in FAMILY and _p != "wagon": raise SystemExit(f"969: unknown part {_p} (pigeons, dogs, cats, wagon)")
for _p in ARGS:
    if _p == "wagon": do_wagon()
    else: do_family(_p)
if ARGS: REPORT.append("now 869 (the new materials' usage for a packaged game)")
print("ANIMALS25 " + " | ".join(REPORT) if REPORT else "ANIMALS25 nothing asked: 969_animals25.py pigeons,dogs,cats")
for _n in ("g", "old", "kept", "new", "made", "m", "a", "mesh", "seqs", "mis", "first", "ms", "parent", "R", "s"):
    globals().pop(_n, None)
gc.collect()
