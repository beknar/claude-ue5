"""The user's list of 2026-12-28 (docs/improvements34.txt; its plan docs/improvements34_plan.md): its stage, by part.

    987_improvements34.py foundry       PR 4: "in ashenreach, there are sparkles on the dungeon building when you're far away": the materials of
        SourceArt/list34/brick34.json copied under /Game/RandomDungeon/List34/Brick with softer mips, the normal's lost detail in the
        roughness and less shine, and written on brokenspire's generator as BrickFrom34 / BrickTo34 (rd.Brick34: C++ RD/RDList34f.cpp).
        The packs' own assets are never changed. Run it on brokenspire, play stopped, then 869.
    987_improvements34.py foundry_off   the two lists emptied.
    987_improvements34.py cars          PR 6: "the vehicles in heaven are too large ... scale the cars down to their proper size, and scale the riders dynamically to
        fit the cars": the clips made for a car's seat (blender_numpy/town_work_clips.py ... only=DriveCar,RideCar writefbx into SourceArt/list34/car_clips) given to every
        townsfolk body as its DriveCar and RideCar; Heaven's five cars and its bus once more as "Heaven.Car_<k>.T34" at their packs' own size (list 21's base, in cars21.json);
        each one's front seats found on its own triangles (the cushion between the seat's back and the dash), the bodies' scale there from the roof over them; all of it on
        brokenspire's generator as CarBodies34 (rd.CarSize34: C++ RD/RDList34d.cpp) and measured into SourceArt/list34/cars34.json.
        Run it after 908, 954 heaven and 976 cars, play stopped, then 869.
    987_improvements34.py bodies        PR 7: "as many different car bodies ... as possible": SourceArt/list34/bodies34.json's bodies (pipeline/blender_numpy/pack_closure.py brings the
        packs in first, the editor closed), each a pack's blueprint with its parts merged into one mesh of its own or a pack's mesh, as "Heaven.Body34_<id>" at its own size with its row of
        CarBodies34, measured as `cars` does. A body with "off" (a word why) is left out. Run it after `cars`, then 869.
    987_improvements34.py bodies_lineup, then bodies_shoot <dir> (two or three times)   each body pictured from its front quarter and its side (base colour) with an arrow of cubes at its front, to judge "front" and its state
    987_improvements34.py worktop       PR 3: the kitchen unit of Heaven and the fortress with a worktop (its food hung in an open cupboard). Before `starts`.
    987_improvements34.py starts [<map>+<map>]   PR 3: the first set of every dungeon of the game and Brokenspire's town are saved with their levels: built again (BuildStartSection), so that what stands on
        furniture in them lies on it (rd.Rest34), what floated before and after said. After any stage that changes the rule or the furniture.
    987_improvements34.py texsize [<how many>]   PR 5: the townsfolk's skins and coats were loaded 8192 and 4096 pixels wide (85 and 21 MB each: 660 MB of Kethrys Spire's graphics memory);
        every texture of the NPC packs (NPC_*) wider than 2048 is held to 2048, its limit before written into SourceArt/list34/texsize34.json. So many at a time (30), run it again until it says
        none is left; then the cook. `texsize_off` puts them back.
Args: parts, comma separated."""
import os, sys, json
import unreal

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list34"))
DIR = "/Game/RandomDungeon/List34"
REPORT = []


def generator(level):
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); name = w.get_path_name().split(".")[0].rsplit("/", 1)[-1]
    assert name == level, f"987: open {level} first (open: {name})"
    a = [x for x in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator)]; assert len(a) == 1, len(a)
    return a[0]


def soft_tex(src, name, bias, folder, normal=None):
    dst = f"{folder}/{name}"
    if not eal.does_asset_exist(dst): AT.duplicate_asset(name, folder, src)
    t = unreal.load_asset(dst); assert t, ("no copy", dst)
    t.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE); t.set_editor_property("lod_bias", bias)
    if normal:
        t.set_editor_property("composite_texture", normal); t.set_editor_property("composite_texture_mode", unreal.CompositeTextureMode.CTM_NORMAL_ROUGHNESS_TO_RED); t.set_editor_property("composite_power", 1.0)
    eal.save_loaded_asset(t, only_if_is_dirty=False); return t


FLAT34 = """float f = saturate((Depth - FromCm) / (ToCm - FromCm));
float3 w = normalize(mul(N, (float3x3)Parameters.TangentToWorld));
float3 a = normalize(FaceW); a *= dot(a, Parameters.CameraVector) < 0.0 ? -1.0 : 1.0;
float3 r = normalize(lerp(w, a, f));
return normalize(mul((float3x3)Parameters.TangentToWorld, r));"""


def flat_master(mi, name, flat, folder):
    """the master of mi copied and its normal eased to the wall's own flat face from afar (URDBrick34); the instances between it and mi. Made once: delete it to make it again"""
    chain = []; x = mi
    while isinstance(x, unreal.MaterialInstanceConstant): chain.append(x); x = x.get_editor_property("parent")
    dst = f"{folder}/M_{name}_34"; made = eal.does_asset_exist(dst)
    if not made: eal.duplicate_asset(x.get_path_name().split(".")[0], dst)
    m = unreal.load_asset(dst); assert isinstance(m, unreal.Material), dst
    if made: return m, chain          # (its node is in it: a second would flatten the flat)
    n = lambda c, px, py: MEL.create_material_expression(m, c, px, py)
    ga = n(unreal.MaterialExpressionGetMaterialAttributes, 900, 600); sa = n(unreal.MaterialExpressionSetMaterialAttributes, 1500, 500); cu = n(unreal.MaterialExpressionCustom, 1200, 700)
    ins = []
    for k in ("N", "FaceW", "Depth", "FromCm", "ToCm"): i = unreal.CustomInput(); i.set_editor_property("input_name", k); ins.append(i)
    cu.set_editor_property("inputs", ins); cu.set_editor_property("code", FLAT34); cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3); cu.set_editor_property("description", "FlatFar34")
    ax = n(unreal.MaterialExpressionConstant3Vector, 600, 800); ax.set_editor_property("constant", unreal.LinearColor(*flat["axis"], 0))
    tr = n(unreal.MaterialExpressionTransform, 800, 800); tr.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE); tr.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    d = n(unreal.MaterialExpressionPixelDepth, 900, 950); a = n(unreal.MaterialExpressionConstant, 900, 1050); b = n(unreal.MaterialExpressionConstant, 900, 1120); a.set_editor_property("r", flat["from_m"] * 100.0); b.set_editor_property("r", flat["to_m"] * 100.0)
    assert MEL.connect_material_expressions(ax, "", tr, "")
    for e, k in ((tr, "FaceW"), (d, "Depth"), (a, "FromCm"), (b, "ToCm")): assert MEL.connect_material_expressions(e, "", cu, k), k
    assert unreal.RDBrick34.flat_normal34(m, cu, ga, sa), ("the normal not taken", dst)
    MEL.recompile_material(m); eal.save_loaded_asset(m, only_if_is_dirty=False); return m, chain


def foundry():
    d = json.load(open(os.path.join(SRC, "brick34.json"), encoding="utf-8")); g = generator("brokenspire"); fr, to = [], []; folder = DIR + "/Brick"
    if not eal.does_directory_exist(folder): eal.make_directory(folder)
    for m in d["materials"]:
        old = unreal.load_asset(m["from"]); assert old, m["from"]
        tex = {k: MEL.get_material_instance_texture_parameter_value(old, m[k]) for k in ("color", "normal", "rough")}; assert all(tex.values()), tex
        dst = f"{folder}/MI_{m['name']}_34"
        if not eal.does_asset_exist(dst): eal.duplicate_asset(m["from"], dst)
        new = unreal.load_asset(dst); assert new, dst
        for k, t in tex.items():
            c = soft_tex(t, f"T_{m['name']}_{k}_34", m["lod_bias"], folder, tex["normal"] if k == "rough" else None)
            MEL.set_material_instance_texture_parameter_value(new, m[k], c); got = MEL.get_material_instance_texture_parameter_value(new, m[k]); assert got == c, (m[k], got)
        for k, v in m["scalars"].items():
            MEL.set_material_instance_scalar_parameter_value(new, k, v); got = MEL.get_material_instance_scalar_parameter_value(new, k); assert abs(got - v) < 1e-3, (k, got)
        if "flat" in m:
            far, chain = flat_master(old, m["name"], m["flat"], folder); par = chain[1:]          # (each instance between, copied onto the new master in turn: their switches and values stay)
            top = far
            for i, q in reversed(list(enumerate(par))):
                pd = f"{folder}/MI_{m['name']}_34_p{i}"
                if not eal.does_asset_exist(pd): eal.duplicate_asset(q.get_path_name().split(".")[0], pd)
                pi = unreal.load_asset(pd); MEL.set_material_instance_parent(pi, top); MEL.update_material_instance(pi); eal.save_loaded_asset(pi, only_if_is_dirty=False); top = pi
            MEL.set_material_instance_parent(new, top); assert new.get_editor_property("parent") == top
        MEL.update_material_instance(new); eal.save_loaded_asset(new, only_if_is_dirty=False); fr.append(old); to.append(new); REPORT.append(f"{m['name']}: {dst}")
    g.modify(); g.set_editor_property("brick_from34", fr); g.set_editor_property("brick_to34", to); assert LES.save_current_level()


def foundry_off():
    g = generator("brokenspire"); g.modify(); g.set_editor_property("brick_from34", []); g.set_editor_property("brick_to34", []); assert LES.save_current_level(); REPORT.append("foundry_off: the lists emptied")


# ---------------------------------------------------------------- PR 6: Heaven's cars at their true size
V = unreal.Vector
WORK = "/Game/RandomDungeon/Anims/Town/Work"
CLIP_CROWN, CLIP_SEAT, CLIP_BACK = 120.6, 22.0, 24.0          # (the clips' crown and cushion over the root, and how far the root stands before the seat's back: car_clips' fit_cm, seat_z_cm)


def car_clips(g):
    src = os.path.join(SRC, "car_clips"); fbx = os.path.join(src, "SK_Manny_Town_Work_Clips.fbx"); assert os.path.exists(fbx), ("987 cars: make the clips first", fbx)
    skel = unreal.load_asset("/Game/NPC_Characters_Pack/Demoscene_UE5/Mesh/SKM_Manny_Skeleton"); tmp = WORK + "/_import_car34"; made = {}
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    o = unreal.FbxImportUI(); t = unreal.AssetImportTask()
    for k, v in (("import_mesh", False), ("import_as_skeletal", True), ("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION), ("skeleton", skel), ("import_animations", True), ("import_materials", False), ("import_textures", False)): o.set_editor_property(k, v)
    t.filename = fbx; t.destination_path = tmp; t.automated = True; t.replace_existing = True; t.save = True; t.options = o; AT.import_asset_tasks([t])
    seqs = [a for a in (unreal.load_asset(p) for p in eal.list_assets(tmp, recursive=True)) if isinstance(a, unreal.AnimSequence)]
    for clip in ("DriveCar", "RideCar"):
        a = [x for x in seqs if x.get_name().endswith(clip)]; assert len(a) == 1, (clip, [x.get_name() for x in seqs])
        dst = f"{WORK}/AS_Town_{clip}"
        if eal.does_asset_exist(dst):          # (an import over a used clip keeps its old keys: nobody holds it while it is made anew)
            tf = list(g.get_editor_property("townsfolk"))
            for d in tf:
                wc = d.get_editor_property("work_clips")
                if unreal.Name(clip) in wc: wc.pop(unreal.Name(clip)); d.set_editor_property("work_clips", wc)
            g.set_editor_property("townsfolk", tf); assert eal.delete_asset(dst), dst
        assert eal.rename_asset(a[0].get_path_name().split(".")[0], dst), dst
        c = unreal.load_asset(dst); c.set_editor_property("enable_root_motion", False); c.set_editor_property("force_root_lock", True); eal.save_loaded_asset(c, False); made[clip] = c
    for p in eal.list_assets(tmp, recursive=True): eal.delete_asset(p.split(".")[0])
    eal.delete_directory(tmp); n = 0; tf = list(g.get_editor_property("townsfolk"))
    for d in tf:
        wc = d.get_editor_property("work_clips")
        if unreal.Name("Drive") not in wc: continue          # (946 gave Drive to every body whose skeleton takes these clips)
        for k, c in made.items(): wc[unreal.Name(k)] = c
        d.set_editor_property("work_clips", wc); n += 1
    g.set_editor_property("townsfolk", tf); REPORT.append(f"cars: DriveCar and RideCar ({made['DriveCar'].get_play_length():.2f} s) for {n} bodies"); assert n > 0


def car_seats(piece):
    """where the two front seats are in a car's piece (the piece's frame, cm): along each seat's line the first surface under the roof, a profile: the seat's back stands up out of it, the
    cushion lies before it, then the dash. Returns {"driver": {...}, "rider": {...}} or None for a body with nothing inside"""
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); a = eas.spawn_actor_from_object(piece.mesh, V(0, 0, 0)); a.set_actor_transform(unreal.Transform(piece.adjust.translation + V(0, 0, 50000), piece.adjust.rotation.rotator(), piece.adjust.scale3d), False, False)
    c = a.static_mesh_component; c.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY); L, W = piece.size.x, piece.size.y; out = {}
    def hit(p, q):
        h = c.line_trace_component(p + V(0, 0, 50000), q + V(0, 0, 50000), True, False, False)
        return None if not h else h[0] - V(0, 0, 50000)
    try:
        for who, side in (("driver", -1.0), ("rider", 1.0)):
            y = side * W * 0.2; prof = []
            for i in range(-12, 13):
                x = i * L * 0.012 * 1.5; up = hit(V(x, y, 62.0), V(x, y, piece.size.z + 40.0)); roof = up.z if up else None
                dn = hit(V(x, y, (roof or piece.size.z) - 4.0), V(x, y, 5.0)) if roof else None; prof.append((round(x, 1), round(roof, 1) if roof else None, round(dn.z, 1) if dn else None))
            ok = [(x, r_, t_) for x, r_, t_ in prof if r_ and t_ and r_ > 105.0]; best = None
            for x, r_, t_ in ok:
                tall = piece.size.z > 220.0          # (a van's seats are far forward and high)
                if not 34.0 <= t_ <= (112.0 if tall else 88.0) or abs(x) > L * (0.22 if tall else 0.18): continue
                bk = hit(V(x, y, t_ + 32.0), V(x - 75.0, y, t_ + 32.0))          # (the seat's back behind this cushion)
                if bk is None: continue
                fw = hit(V(x, y, t_ + 32.0), V(x + 140.0, y, t_ + 32.0)); room = (fw.x if fw else x + 140.0) - bk.x
                if room < 45.0: continue
                key = (abs(x - L * 0.03), t_)
                if best is None or key < best[0]: best = (key, t_, bk.x)
            if best is None: out[who] = {"profile": prof}; continue
            _, cush, back = best; near = [t_ for x, r_, t_ in ok if back + 8.0 <= x <= back + 45.0 and t_ < cush + 25.0]; cush = min(near + [cush])
            tops = [(x, r_) for x, r_, t_ in ok if r_ > cush + 60.0]          # (lower than that is the seat's own back, met from below)
            roof = min([r_ for x, r_ in tops if back - 14.0 <= x <= back + 30.0] or [r_ for _, r_ in tops] or [r_ for _, r_, _ in ok])
            k = 1.0          # (the root's height falls with the body's scale: cushion - 22 k; the crown at that + 120.6 k, 4 cm under the roof)
            k = min(1.0, (roof - 4.0 - cush) / (CLIP_CROWN - CLIP_SEAT))
            out[who] = {"at": [round(back + CLIP_BACK * k, 1), round(y, 1), round(cush - CLIP_SEAT * k, 1)], "scale": round(k, 3), "cushion": round(cush, 1), "back": round(back, 1), "roof": round(roof, 1), "profile": prof}
    finally: a.destroy_actor()
    return out


def body_row(g, name, cls, weight, piece, meas):
    """a car's row of CarBodies34 from its piece"""
    st = car_seats(piece); d, r_ = st["driver"], st["rider"]; row = unreal.RDCar34(); row.set_editor_property("piece", unreal.Name(name)); row.set_editor_property("class", unreal.Name(cls)); row.set_editor_property("weight", weight)
    fits = "at" in d and d["scale"] >= 0.7
    if fits: row.set_editor_property("driver", V(*d["at"])); row.set_editor_property("driver_scale", d["scale"]); row.set_editor_property("roof", d["roof"])
    else: row.set_editor_property("driver_scale", 0.0)
    if fits and "at" in r_ and r_["scale"] >= 0.7: row.set_editor_property("rider", V(*r_["at"])); row.set_editor_property("rider_scale", r_["scale"])
    meas[name] = {"class": cls, "weight": weight, "size_cm": [round(piece.size.x, 1), round(piece.size.y, 1), round(piece.size.z, 1)], "seats": st}
    REPORT.append(f"cars: {name} ({cls}) {piece.size.x:.0f} x {piece.size.y:.0f} x {piece.size.z:.0f} cm: " + (f"driver x{d['scale']} on a cushion {d['cushion']} up, roof {d['roof']}" if fits else f"no driver ({'x' + str(d['scale']) if 'at' in d else 'no seat found'})"))
    return row


CLASS = {"Heaven.Car_1": ("car", 3.0), "Heaven.Car_2": ("car", 3.0), "Heaven.Car_3": ("car", 3.0), "Heaven.Car_4": ("taxi", 2.0), "Heaven.Car_5": ("police", 1.0), "Heaven.Car_6": ("bus", 1.0)}


def cars():
    g = generator("brokenspire"); g.modify(); car_clips(g); c21 = json.load(open(os.path.join(SRC, "..", "heaven", "cars21.json"), encoding="utf-8"))["cars"]
    pcs = g.get_editor_property("pieces"); rows, meas = [], {}
    for nm, (cls, w) in CLASS.items():
        p = pcs.get(unreal.Name(nm)); assert p and p.mesh, ("987 cars: not on brokenspire (908 first)", nm)
        c = c21[nm]; q = unreal.RDPiece(); q.import_text(p.export_text()); s = float(c["scale"]); q.size = V(p.size.x / s, p.size.y / s, p.size.z / s)
        q.adjust = unreal.Transform(V(*c["base_translation"]), p.adjust.rotation.rotator(), V(*c["base_scale"])); assert abs(q.size.x - c["length_cm"]) < 3.0, (nm, q.size.x, c["length_cm"])
        pcs[unreal.Name(nm + ".T34")] = q
        if cls == "bus":
            r = unreal.RDCar34(); r.set_editor_property("piece", unreal.Name(nm + ".T34")); r.set_editor_property("class", unreal.Name(cls)); r.set_editor_property("weight", w); rows.append(r); meas[nm + ".T34"] = {"class": cls, "size_cm": [round(q.size.x, 1), round(q.size.y, 1), round(q.size.z, 1)]}
        else: rows.append(body_row(g, nm + ".T34", cls, w, q, meas))
    keep = [r for r in g.get_editor_property("car_bodies34") if not str(r.get_editor_property("piece")).endswith(".T34")]          # (PR 7's bodies stay)
    g.set_editor_property("pieces", pcs); g.set_editor_property("car_bodies34", rows + keep); assert LES.save_current_level()
    path = os.path.join(SRC, "cars34.json"); old = json.load(open(path, encoding="utf-8")) if os.path.exists(path) else {}; old = {k: v for k, v in old.items() if not k.endswith(".T34")}; old.update(meas)
    with open(path, "w", encoding="utf-8", newline="\n") as f: json.dump(old, f, indent=None, separators=(", ", ": ")); f.write("\n")


# ---------------------------------------------------------------- PR 7: more bodies
FRONT = {"+x": 0.0, "-x": 180.0, "+y": -90.0, "-y": 90.0}
BODY_DIR = "/Game/RandomDungeon/List34/Bodies"


def body_mesh(b):
    """the body's one mesh: the pack's own, or its blueprint's visible parts merged (made once)"""
    if "mesh" in b: m = unreal.load_asset(b["mesh"]); assert m, b["mesh"]; return m
    path = f"{BODY_DIR}/SM_Body34_{b['id']}"
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    if "skel" in b: return skel_mesh(b, path)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); cls = eal.load_blueprint_class(b["bp"]); assert cls, b["bp"]; acts = []
    try: bp = eas.spawn_actor_from_class(cls, V(0, 0, 0), unreal.Rotator(0, 0, 0))
    except RuntimeError as e:          # (a pack's own construction script reads something it never set: the car stands there all the same)
        got = [a for a in eas.get_all_level_actors() if a.get_class() == cls]; assert got, e; bp = got[-1]; REPORT.append(f"bodies: {b['id']}'s blueprint complains, its parts taken all the same")
    try:
        for c in bp.get_components_by_class(unreal.StaticMeshComponent):
            m = c.get_editor_property("static_mesh")
            if not m or not c.is_visible() or c.get_editor_property("hidden_in_game"): continue
            a = eas.spawn_actor_from_object(m, c.get_world_location(), c.get_world_rotation()); a.set_actor_scale3d(c.get_world_scale())
            for k, mat in enumerate(c.get_materials()): a.static_mesh_component.set_material(k, kept_mat(mat, b["id"]))
            acts.append(a)
    finally: bp.destroy_actor()
    assert acts, ("no static parts", b["bp"])
    o = unreal.MergeStaticMeshActorsOptions(); o.set_editor_property("base_package_name", f"{BODY_DIR}/Body34_{b['id']}"); o.set_editor_property("destroy_source_actors", True); o.set_editor_property("spawn_merged_actor", False)
    ms = o.get_editor_property("mesh_merging_settings"); ms.set_editor_property("pivot_type", unreal.MeshMergePivotType.WORLD_ORIGIN); ms.set_editor_property("merge_physics_data", True); ms.set_editor_property("merge_materials", False); ms.set_editor_property("generate_light_map_uv", False)
    o.set_editor_property("mesh_merging_settings", ms); unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).merge_static_mesh_actors(acts, o)
    for a in acts:
        try: a.destroy_actor()
        except Exception: pass
    m = unreal.load_asset(path); assert m, ("the merge made nothing", path); eal.save_loaded_asset(m, False); REPORT.append(f"bodies: {b['id']} merged of {len(acts)} parts"); return m


def kept_mat(mat, bid):
    """a blueprint's own dynamic instance lives in the open editor alone: an instance of ours with its numbers, colours and pictures in its place"""
    if not isinstance(mat, unreal.MaterialInstanceDynamic): return mat
    par = mat.get_editor_property("parent"); name = f"MI_Body34_{bid}_" + str(mat.get_name()).replace("MID_", ""); path = f"{BODY_DIR}/{name}"; ML = unreal.MaterialEditingLibrary
    if eal.does_asset_exist(path): return unreal.load_asset(path)
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, BODY_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(mi, par)
    for x in ML.get_scalar_parameter_names(par): ML.set_material_instance_scalar_parameter_value(mi, x, mat.get_scalar_parameter_value(x))
    for x in ML.get_vector_parameter_names(par): ML.set_material_instance_vector_parameter_value(mi, x, mat.get_vector_parameter_value(x))
    for x in ML.get_texture_parameter_names(par):
        t = mat.get_texture_parameter_value(x)
        if t: ML.set_material_instance_texture_parameter_value(mi, x, t)
    ML.update_material_instance(mi); eal.save_loaded_asset(mi, False); return mi


def skel_mesh(b, path):
    """a plain copy of a body that is a skeletal mesh only (as 865 made the shields'), its materials slot by slot"""
    sk = unreal.load_asset(b["skel"]); assert sk, b["skel"]; no = unreal.GeometryScriptCreateNewStaticMeshAssetOptions(); no.set_editor_property("enable_nanite", False); no.set_editor_property("enable_collision", True)
    dm, _ = unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(sk, unreal.DynamicMesh(), unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD()); m, _ = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, path, no); assert m, path
    for i, x in enumerate(sk.materials):
        if i < len(m.static_materials): m.set_material(i, x.material_interface)
    eal.save_loaded_asset(m, False); REPORT.append(f"bodies: {b['id']} copied from its skeletal mesh"); return m


def body_piece(b):
    """its piece: its front to +X, centred on its footprint, its wheels on the ground, at its own size (times the json's "scale" where a pack's is not a real car's)"""
    m = body_mesh(b); q = float(b.get("scale", 1.0)); rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=FRONT[b["front"]]); bx = m.get_bounding_box(); t0 = unreal.Transform(V(0, 0, 0), rot, V(q, q, q))
    c = [unreal.MathLibrary.transform_location(t0, V(x, y, z)) for x in (bx.min.x, bx.max.x) for y in (bx.min.y, bx.max.y) for z in (bx.min.z, bx.max.z)]
    lo = V(min(i.x for i in c), min(i.y for i in c), min(i.z for i in c)); hi = V(max(i.x for i in c), max(i.y for i in c), max(i.z for i in c)); p = unreal.RDPiece(); p.mesh = m; p.collision = True
    p.adjust = unreal.Transform(V(-(lo.x + hi.x) / 2, -(lo.y + hi.y) / 2, -lo.z), rot, V(q, q, q)); p.size = V(hi.x - lo.x, hi.y - lo.y, hi.z - lo.z); return p


def bodies():
    d = json.load(open(os.path.join(SRC, "bodies34.json"), encoding="utf-8")); g = generator("brokenspire"); g.modify(); pcs = g.get_editor_property("pieces"); rows, meas = [], {}
    if not eal.does_directory_exist(BODY_DIR): eal.make_directory(BODY_DIR)
    for k in [k for k in pcs.keys() if str(k).startswith("Heaven.Body34_")]: pcs.pop(k)
    wrecks = []
    for b in d["bodies"]:
        if b.get("off"): continue
        n = "Heaven.Body34_" + b["id"]; p = body_piece(b); pcs[unreal.Name(n)] = p
        if b["class"] == "junk": wrecks.append(unreal.Name(n)); REPORT.append(f"bodies: {n} (junk) {p.size.x:.0f} x {p.size.y:.0f} x {p.size.z:.0f} cm"); continue          # (behind the buildings with 976's junked vehicles)
        rows.append(body_row(g, n, b["class"], float(b["weight"]), p, meas))
    keep = [r for r in g.get_editor_property("car_bodies34") if not str(r.get_editor_property("piece")).startswith("Heaven.Body34_")]; assert keep, "987 bodies: run cars first"
    g.set_editor_property("pieces", pcs); g.set_editor_property("car_bodies34", keep + rows); g.set_editor_property("junk_pieces27", [x for x in g.get_editor_property("junk_pieces27") if not str(x).startswith("Heaven.Body34_")] + wrecks); assert LES.save_current_level(); path = os.path.join(SRC, "cars34.json"); old = json.load(open(path, encoding="utf-8")); old = {k: v for k, v in old.items() if not k.startswith("Heaven.Body34_")}; old.update(meas)
    with open(path, "w", encoding="utf-8", newline="\n") as f: json.dump(old, f, indent=None, separators=(", ", ": ")); f.write("\n")
    REPORT.append(f"bodies: {len(rows)} to drive or park, {len(wrecks)} wrecks, of {len(d['bodies'])}")


def lineup_stand():
    """the pictures' place: the empty scratch map, never saved (the bodies in a row 30 m apart, tagged)"""
    if not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name().startswith("/Game/RandomLevel/Test/rl_scratch."): LES.load_level("/Game/RandomLevel/Test/rl_scratch", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
    d = json.load(open(os.path.join(SRC, "bodies34.json"), encoding="utf-8")); only = set(sys.argv[3].split("+")) if len(sys.argv) > 3 else None
    return [(b, V(0, 3000.0 * k, 60000)) for k, b in enumerate(d["bodies"]) if not only or b["id"] in only], unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def bodies_lineup():
    """each body and a bar of a cube before its front, on the scratch map: bodies_shoot pictures them once their materials are compiled and their detail is in"""
    rows, eas = lineup_stand()
    if not eal.does_directory_exist(BODY_DIR): eal.make_directory(BODY_DIR)
    for a in [a for a in eas.get_all_level_actors() if a.actor_has_tag("l34_lineup")]: a.destroy_actor()
    for b, base in rows:
        try: p = body_piece(b)
        except Exception as e: REPORT.append(f"lineup: {b['id']} FAILED {type(e).__name__} {str(e)[:160]}"); continue
        a = eas.spawn_actor_from_object(p.mesh, base); a.set_actor_transform(unreal.Transform(base + p.adjust.translation, p.adjust.rotation.rotator(), p.adjust.scale3d), False, False); cube = eas.spawn_actor_from_object(unreal.load_asset("/Engine/BasicShapes/Cube"), base + V(p.size.x / 2 + 45.0, 0, 20.0)); cube.set_actor_scale3d(V(0.6, 0.1, 0.1))
        for x in (a, cube): x.tags = ["l34_lineup", b["id"]]
        REPORT.append(f"lineup: {b['id']} {p.size.x:.0f} x {p.size.y:.0f} x {p.size.z:.0f} cm, {p.mesh.get_num_triangles(0)} triangles, slots {[str(m.material_interface.get_name()) if m.material_interface else '-' for m in p.mesh.get_editor_property('static_materials')]}")


def bodies_shoot():
    """bodies_shoot <dir> [id+id]: the row's pictures (base colour), a front quarter and a side each; run it two or three times (Nanite and the textures stream in for what a picture asked)"""
    out = sys.argv[2]; os.makedirs(out, exist_ok=True); rows, eas = lineup_stand(); w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(); RL = unreal.RenderingLibrary; rt = RL.create_render_target2d(w, 640, 400, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB); n = 0
    cap = eas.spawn_actor_from_class(unreal.SceneCapture2D, V(0, 0, 60000)); cc = cap.capture_component2d; cc.texture_target = rt; cc.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR; cc.fov_angle = 40.0; cc.capture_every_frame = False; cc.capture_on_movement = False; cc.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
    try:
        for b, base in rows:
            here = [a for a in eas.get_all_level_actors() if a.actor_has_tag("l34_lineup") and a.actor_has_tag(b["id"])]
            if not here: continue
            cc.clear_show_only_components(); size = max((a.get_actor_bounds(False)[1] for a in here), key=lambda e: e.x); R = max(size.x * 2, size.y * 2, 200.0); n += 1
            for a in here: cc.show_only_actor_components(a, False)
            for nm, off in (("q", V(R * 1.05, -R * 0.95, R * 0.42)), ("s", V(0, -R * 1.6, 90.0))):
                at = base + off; cap.set_actor_location_and_rotation(at, unreal.MathLibrary.find_look_at_rotation(at, base + V(0, 0, size.z * 0.9)), False, False)
                for _ in range(3): cc.capture_scene()
                RL.export_render_target(w, rt, out, f"{b['id']}_{nm}.png")
    finally: cap.destroy_actor()
    REPORT.append(f"shoot: {n} bodies, compiles left {unreal.RDEditorPlay.asset_compiles_left()}")


def worktop():
    """PR 3: Heaven's kitchen unit (a pack's bottom cupboard) is open at the top and its food hung in it: the same unit with a worktop in its top 4 cm, on brokenspire and the fortress"""
    sys.path.insert(0, HERE); import importlib, heaven_kit as hk; importlib.reload(hk)
    src = unreal.load_asset("/Game/Office_Environment/Assets/MM00480_Kitchen_F/SM_MM00480_BottomShelf_Big_02"); assert src; name = "SM_HV_KitchenUnit34"; path = f"{hk.HVM}/{name}"
    if not eal.does_asset_exist(path):
        b = src.get_bounding_box(); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); top = unreal.load_asset(hk.HV + "/MI_HV_DarkConcrete"); assert top
        a = eas.spawn_actor_from_object(src, unreal.Vector(0, 0, 0)); c = eas.spawn_actor_from_object(unreal.load_asset("/Engine/BasicShapes/Cube"), unreal.Vector((b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2, b.max.z - 2.0))
        c.set_actor_scale3d(unreal.Vector((b.max.x - b.min.x) / 100.0, (b.max.y - b.min.y) / 100.0, 0.04)); c.static_mesh_component.set_material(0, top)
        hk.merge([a, c], name); assert eal.does_asset_exist(path), path
        eal.save_asset(path, False)
    m = unreal.load_asset(path); b0, b1 = src.get_bounding_box(), m.get_bounding_box(); assert (b0.min - b1.min).length() < 0.5 and (b0.max - b1.max).length() < 0.5, (b0, b1)
    for lv in ("brokenspire", "heaven_fortress"):
        assert LES.load_level("/Game/RandomDungeon/Maps/" + lv), lv
        unreal.SystemLibrary.execute_console_command(None, "obj gc"); g = generator(lv); pcs = g.get_editor_property("pieces"); n = []
        for k, p in pcs.items():
            q = p.get_editor_property("mesh")
            if q and q.get_path_name() == src.get_path_name(): n.append(str(k))
        for k in n: p = pcs[unreal.Name(k)]; p.set_editor_property("mesh", m); pcs[unreal.Name(k)] = p
        g.modify(); g.set_editor_property("pieces", pcs); assert LES.save_current_level(); REPORT.append(f"worktop: {lv}: {n}"); del g


def starts():
    maps = [a for a in sys.argv[2:] if not a.startswith("-")]; maps = maps[0].split("+") if maps else ["mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "brokenspire"]
    def rests(g):
        l = [str(x) for x in g.get_rests34(3.0, 0)]; q = l[0].split("|") if l else []
        return q[1:7]
    for m in maps:
        assert LES.load_level("/Game/RandomDungeon/Maps/" + m), m
        unreal.SystemLibrary.execute_console_command(None, "obj gc"); g = generator(m); a = rests(g); g.modify(); g.build_start_section(); b = rests(g)
        assert LES.save_current_level(), m
        REPORT.append(f"starts: {m}: nodes, things on furniture, floating, sunk ... {a} -> {b}"); del g


def walls():
    """the deep halls' great wall (Dwarven Citadel's SM_ST_MainHall_LargeWall_02, <Theme>.Wall_Block on every dungeon map) came with another wall's
    collision: it ran 5 m past the stone on one side and stood across the doorways there. A box of the drawn wall in its place"""
    m = unreal.load_asset("/Game/DwarvenCitadel/Meshes/SM_ST_MainHall_LargeWall_02"); assert m
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem); a = sme.get_convex_collision_count(m), sme.get_simple_collision_count(m)
    sme.remove_collisions(m); sme.add_simple_collisions(m, unreal.ScriptCollisionShapeType.BOX); assert eal.save_loaded_asset(m, False)
    REPORT.append(f"walls: {m.get_name()}: convex, simple {a} -> {sme.get_convex_collision_count(m), sme.get_simple_collision_count(m)}")


def dinos():
    """PR 16: the steppes' 138 kinds more (dinos34_ue.py says what follows the word)"""
    if HERE not in sys.path: sys.path.insert(0, HERE)
    import importlib, dinos34_ue; importlib.reload(dinos34_ue); dinos34_ue.run(REPORT.append, [a for a in sys.argv[1:] if not a.startswith("-")][1:])


def steppes34(what):
    """PR 15: the lush steppes (steppes34_ue.py)"""
    if HERE not in sys.path: sys.path.insert(0, HERE)
    import importlib, steppes34_ue as m; importlib.reload(m); getattr(m, what)(REPORT.append, generator, sys.argv[2:])


TEX = os.path.join(SRC, "texsize34.json")


def texsize():
    reg = unreal.AssetRegistryHelpers.get_asset_registry(); rec = json.load(open(TEX, encoding="utf-8")) if os.path.exists(TEX) else {}
    most = int(sys.argv[2]) if len(sys.argv) > 2 else 30; todo = []
    packs = sorted({str(x).strip("/").split("/")[1] for x in reg.get_sub_paths("/Game", False) if str(x).strip("/").split("/")[-1].startswith("NPC_")}); assert packs
    for k in packs:
        for d in reg.get_assets_by_path("/Game/" + k, True):
            if str(d.asset_class_path.asset_name) != "Texture2D": continue
            t = str(d.get_tag_value("Dimensions") or "0x0").split("x")
            if max(int(t[0]), int(t[1])) > 2048 and (str(d.package_name) not in rec or 'again' in sys.argv): todo.append(str(d.package_name))          # (the registry goes on giving the old size)
    done = 0
    for n in todo[:most]:
        t = unreal.load_asset(n); was = t.get_editor_property("max_texture_size")
        if n not in rec: rec[n] = was
        t.set_editor_property("max_texture_size", 2048); assert eal.save_loaded_asset(t, only_if_is_dirty=False), n
        done += 1; del t
        if done % 6 == 0: unreal.SystemLibrary.execute_console_command(None, "obj gc")
    json.dump(dict(sorted(rec.items())), open(TEX, "w", encoding="utf-8", newline="\n"), indent=0)
    REPORT.append(f"texsize: {len(packs)} packs, {done} held to 2048, {len(todo) - done} left")


def texsize_off():
    rec = json.load(open(TEX, encoding="utf-8"))
    for n, was in rec.items():
        t = unreal.load_asset(n); t.set_editor_property("max_texture_size", was); assert eal.save_loaded_asset(t, only_if_is_dirty=False), n
    REPORT.append(f"texsize_off: {len(rec)} put back")


PARTS = {"texsize": texsize, "texsize_off": texsize_off, "steppes": lambda: steppes34("run"), "steppes_off": lambda: steppes34("off"), "dinos": dinos, "walls": walls, "worktop": worktop, "starts": starts, "bodies": bodies, "bodies_lineup": bodies_lineup, "bodies_shoot": bodies_shoot, "foundry": foundry, "foundry_off": foundry_off, "cars": cars}
for p in ([a for a in sys.argv[1:] if not a.startswith("-")] or [""])[0].split(","):
    assert p in PARTS, f"987: no part {p!r} (of {', '.join(PARTS)})"
    PARTS[p]()
for l in REPORT: print("987", l)
print("987 done")
