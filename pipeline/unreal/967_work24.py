"""967: the user's list of 2026-12-05 (docs/improvements24.txt, "3. Work you can see"; the plan docs/improvements24_plan.md), PR 9: work in sight
in every city's square, its assets by part (C++ RD/RDList24i.cpp; the data SourceArt/list24/work24.json).

    967_work24.py pieces   on brokenspire: the places' pieces as "Town.Work24.<name>" and Heaven's as "Heaven.Work24.<name>" (work24.json's "pieces":
        the first of its paths that exists, else the first static mesh the asset registry finds whose name matches its "find", said): each turned so
        that its "front" is +X and its "long" side along the axis asked, its box's middle on the origin, its floor on z 0, scaled to its "height"
        when one is given; its size the turned and scaled box; a colliding piece with no simple collision given a box (the pack's own asset, never
        committed). Each piece's mesh, turn, size and how it was found printed. Then 869 (the new meshes' materials' usage for a packaged game).
    967_work24.py pieces_lineup <dir>   every piece pictured alone in its base colour from its front (+X) and from a three-quarter view, six a
        picture (w24_<batch>_front.png, w24_<batch>_q.png), on the scratch level (saved empty after); the report names them left to right.
    967_work24.py clips    the work clips of town_work_clips.py's work24 run (SourceArt/brokenspire/work_clips/work24: Scrub, Chop, CarryBoard,
        Write, Beg, DrawWater, Sweep) imported onto the NPC pack's Manny skeleton as /Game/RandomDungeon/Anims/Town/Work/AS_Town_<Clip> (imported
        into a scratch folder and checked first; an old clip's users moved onto the new import before it is deleted: 914 sleep's way); each played
        at the length Blender built it to, in place; every NPC pack's copy of the Manny skeleton made compatible with it both ways (886's, saved);
        every townsfolk def of brokenspire (every city's) on that skeleton given them in its WorkClips (a def on another skeleton none of them);
        the things held (TownProps Bucket, Cleaver, Board, Box, Quill, Broom, Bowl kept as it is when there, Cup) on the clips' sockets, and how
        far the worker stands from what it works (TownWorkReach: Scrub, Chop, DrawWater, Write, WriteSeat, BegSeat) from town_work_clips.json.
    967_work24.py lines    on brokenspire: work24.json's role lines as RoleLines (each role's entries of the same town replaced), and the
        fishmongers' cries as the role "FishmongerCry" (said by no one: PR 10's voices read them).
Order: pieces, clips, lines (any order works; the C++ lays what it finds and says what it missed), then 869. Run on the editor with any level open
(it opens brokenspire and saves it)."""
import unreal, sys, os, json, math, gc, re

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
PICS = sys.argv[2] if len(sys.argv) > 2 else ""
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
V = unreal.Vector
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt")
J = json.load(open(os.path.join(SA, "list24", "work24.json"), encoding="utf-8"))
WC = os.path.join(SA, "brokenspire", "work_clips", "work24")
DW = "/Game/RandomDungeon/Anims/Town/Work"
NPC_SKEL = "/Game/NPC_Characters_Pack/Demoscene_UE5/Mesh/SKM_Manny_Skeleton"
PACKS = ("NPC_Characters_Pack", "NPC_Kids_Pack", "NPC_Beggars_Pack", "NPC_King_And_Queen", "NPC_Old_gangster", "NPC_Sailor_custom", "NPC_Distopia", "Knights_Pack", "Vikings")
CLIPS = ("Scrub", "Chop", "CarryBoard", "Write", "Beg", "DrawWater", "Sweep")
YAW = {"+x": 0.0, "-x": 180.0, "+y": -90.0, "-y": 90.0}
O = V(0.0, 0.0, 300000.0)


def generator():
    """brokenspire opened (the scratch level's changes dropped, never saved: 958's rule), its generator"""
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MAP + "."):
        # (5.9's load_level takes no unsaved-changes policy: the scratch level, left empty, is saved first so the load is not refused)
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MAP)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(MAP + "."), w.get_path_name()
    return next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator))


# ================================================================================================ the pieces
_REG = None


def registry_meshes():
    """every static mesh under /Game as (name, path): read once"""
    global _REG
    if _REG is None:
        ar = unreal.AssetRegistryHelpers.get_asset_registry()
        f = unreal.ARFilter(class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "StaticMesh")], package_paths=["/Game"], recursive_paths=True)
        _REG = sorted((str(a.asset_name), str(a.package_name)) for a in ar.get_assets(f))
    return _REG


def find_mesh(entry):
    """the first of the paths that exists, else the first registry mesh matching 'find' (packs listed first by name); (mesh, how)"""
    for p in entry.get("paths", []):
        if eal.does_asset_exist(p):
            m = unreal.load_asset(p)
            if isinstance(m, unreal.StaticMesh): return m, "path"
    rx = re.compile(entry["find"]) if entry.get("find") else None
    if rx:
        for n, p in registry_meshes():
            if rx.search(n) and not p.startswith("/Game/RandomDungeon"):
                m = unreal.load_asset(p)
                if isinstance(m, unreal.StaticMesh): return m, f"found by '{entry['find']}'"
    return None, "none"


def make_piece(mesh, e):
    """948's piece(): its front turned to +X (and its long side along the axis asked), the turned box's middle on the origin, its floor on
    z 0, scaled to its height; Rotator by name (roll, pitch, yaw: Rotator(0, yaw, 0) pitched every turned piece onto its side, list 23)"""
    b = mesh.get_bounding_box()
    sx, sy, sz = b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z
    yaw = YAW[e.get("front", "+x")]
    turned_long_y = (sx > sy * 1.15) == (yaw % 180 != 0)        # (the long side along Y after the front's turn)
    if e.get("long") == "y" and not turned_long_y and max(sx, sy) > min(sx, sy) * 1.15: yaw += 90.0
    if e.get("long") == "x" and turned_long_y and max(sx, sy) > min(sx, sy) * 1.15: yaw += 90.0
    s = float(e["height"]) / sz if e.get("height") and sz > 1.0 else 1.0
    q = yaw % 180 != 0
    cx, cy = (b.min.x + b.max.x) * 0.5, (b.min.y + b.max.y) * 0.5
    ca, sa = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    mid = V((cx * ca - cy * sa) * s, (cx * sa + cy * ca) * s, 0.0)          # (Rotator has no rotate_vector in Python)
    p = unreal.RDPiece(); p.mesh = mesh
    p.adjust = unreal.Transform(location=V(-mid.x, -mid.y, -b.min.z * s), rotation=unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(yaw)), scale=V(s, s, s))
    p.size = V((sy if q else sx) * s, (sx if q else sy) * s, sz * s)
    p.collision = bool(e.get("collision", True))
    return p, yaw, s


def pieces():
    g = generator()
    pcs = g.get_editor_property("pieces")
    sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    made = []
    for name, e in J["pieces"].items():
        mesh, how = find_mesh(e)
        if not mesh: REPORT.append(f"pieces: {name}: NO MESH (paths {e.get('paths')}, find '{e.get('find')}')"); continue
        p, yaw, s = make_piece(mesh, e)
        if p.collision:
            try:
                if sms.get_simple_collision_count(mesh) == 0:
                    sms.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX); eal.save_loaded_asset(mesh)
                    REPORT.append(f"pieces: {name}: {mesh.get_name()} had no simple collision: a box added")
            except Exception as ex:
                REPORT.append(f"pieces: {name}: collision not read ({ex})")
        pcs[unreal.Name(name)] = p; made.append(name)
        REPORT.append(f"pieces: {name} <- {mesh.get_path_name().split('.')[0]} ({how}) turned {yaw:.0f}, x{s:.2f}, size {round(p.size.x)} x {round(p.size.y)} x {round(p.size.z)}, collision {p.collision}")
    g.set_editor_property("pieces", pcs)
    got = g.get_editor_property("pieces")
    for name in made:
        q = got.get(unreal.Name(name))
        assert q and q.mesh, f"967 pieces: {name} not on brokenspire after writing"
    # (the pieces the places read besides: the well's and the fountain's size)
    for n in ("Town.Well", "Town.Fountain"):
        q = got.get(unreal.Name(n))
        REPORT.append(f"pieces: {n} " + (f"size {round(q.size.x)} x {round(q.size.y)} x {round(q.size.z)}" if q and q.mesh else "none (the C++ takes 110 / 380 cm)"))
    g.modify(); les.save_current_level()
    REPORT.append(f"pieces: {len(made)} of {len(J['pieces'])} written on brokenspire")
    del g, pcs, got


def pieces_lineup():
    out = PICS; assert out, "967 pieces_lineup <dir>"
    os.makedirs(out, exist_ok=True)
    g = generator()
    pcs = g.get_editor_property("pieces")
    rows = []
    for name in J["pieces"]:
        q = pcs.get(unreal.Name(name))
        if q and q.mesh: rows.append((name, q.mesh, q.adjust, q.size))
    del g, pcs
    unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
    world = ues.get_editor_world()
    try:
        for b0 in range(0, len(rows), 6):
            batch = rows[b0:b0 + 6]; acts = []
            try:
                # (a row along Y, each piece's front +X toward the camera)
                for i, (name, mesh, adj, size) in enumerate(batch):
                    at = O + V(0.0, (i - (len(batch) - 1) * 0.5) * 220.0, 0.0)
                    t = unreal.MathLibrary.compose_transforms(adj, unreal.Transform(location=at))
                    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, t.translation, t.rotation.rotator())
                    a.set_actor_scale3d(t.scale3d); a.static_mesh_component.set_static_mesh(mesh); acts.append(a)
                for view, loc, rot in (("front", V(700.0, 0.0, 120.0), unreal.Rotator(roll=0, pitch=-8.0, yaw=180.0)),
                                       ("q", V(520.0, 520.0, 260.0), unreal.Rotator(roll=0, pitch=-22.0, yaw=-135.0))):
                    cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + loc, rot)
                    try:
                        comp = cam.capture_component2d
                        rt = unreal.RenderingLibrary.create_render_target2d(world, 1600, 600, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                        comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                        comp.fov_angle = 90.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                        comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                        for x in acts: comp.show_only_actor_components(x)
                        for _ in range(3): comp.capture_scene()
                        unreal.RenderingLibrary.export_render_target(world, rt, out, f"w24_{b0 // 6:02d}_{view}.png")
                    finally:
                        eas.destroy_actor(cam)
                REPORT.append(f"pieces_lineup: w24_{b0 // 6:02d}_front/q.png (left to right as seen from the front): " + ", ".join(
                    f"{n} ({round(s.x)}x{round(s.y)}x{round(s.z)})" for n, _, _, s in reversed(batch)))
            finally:
                for x in acts: eas.destroy_actor(x)
    finally:
        for a in eas.get_all_level_actors():
            if isinstance(a, (unreal.StaticMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
        les.save_current_level()
    REPORT.append(f"pieces_lineup: {len(rows)} pieces pictured into {out}")


# ================================================================================================ the clips
def wj():
    p = os.path.join(WC, "town_work_clips.json")
    assert os.path.exists(p), f"967 clips: no {p} (town_work_clips.py's work24 run first)"
    return json.load(open(p, encoding="utf-8"))


def import_clips(js):
    """the FBX into a scratch folder, checked: every clip of CLIPS a take; returns {clip: asset} there"""
    fbx = os.path.join(WC, js.get("fbx", "SK_Manny_Town_Work_Clips.fbx"))
    assert os.path.exists(fbx), f"967 clips: no {fbx}"
    skel = unreal.load_asset(NPC_SKEL); assert skel, NPC_SKEL
    o = unreal.FbxImportUI(); o.set_editor_property("import_mesh", False); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION); o.set_editor_property("skeleton", skel)
    o.set_editor_property("import_animations", True); o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    tmp = DW + "/_import24"
    if eal.does_directory_exist(tmp):
        for p in eal.list_assets(tmp, recursive=True): eal.delete_asset(p.split(".")[0])
    t = unreal.AssetImportTask(); t.filename = fbx; t.destination_path = tmp; t.automated = True; t.replace_existing = True; t.save = True; t.options = o
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    got = {}
    for p in t.imported_object_paths:
        a = unreal.load_asset(p)
        if isinstance(a, unreal.AnimSequence): got[a.get_name().split("_")[-1]] = a
    missing = [c for c in CLIPS if c not in got and c in js["clips"]]
    assert not missing, f"967 clips: takes missing from the import: {missing} (got {sorted(got)})"
    return got, tmp


def give_defs(g, clips):
    """every def on the NPC pack's Manny (by the skeleton's name: each pack has its own copy) given the clips; others none of them"""
    skel = unreal.load_asset(NPC_SKEL)
    # (the workers talk at their places too: a def added after 886 (a city's own) given 886's Talk where it has none)
    talk = unreal.load_asset(f"{DW}/AS_Town_Talk")
    if talk and "Talk" not in clips: clips = dict(clips); clips["_Talk"] = talk
    tf = list(g.get_editor_property("townsfolk")); n = 0
    for d in tf:
        m = d.get_editor_property("mesh")
        ms = m.get_editor_property("skeleton") if m else None
        on = ms is not None and ms.get_name() == skel.get_name()
        if on and ms != skel and not any(x == skel for x in ms.get_editor_property("compatible_skeletons")):
            ms.add_compatible_skeleton(skel); eal.save_loaded_asset(ms, only_if_is_dirty=False)
        wc = d.get_editor_property("work_clips")
        for k, a in clips.items():
            if k == "_Talk":
                if on and unreal.Name("Talk") not in wc: wc[unreal.Name("Talk")] = a
                continue
            if on: wc[unreal.Name(k)] = a
            elif unreal.Name(k) in wc: wc.pop(unreal.Name(k))
        d.set_editor_property("work_clips", wc)
        n += 1 if on else 0
    g.set_editor_property("townsfolk", tf)
    return n, len(tf)


def socket_prop(mesh_path, sock, size=None, long_axis=False, along=0.0, top=False, cyl=None):
    """a prop on a clip's socket (its bone, origin and X and Z axes in the bone's frame, Z the prop's axis): the mesh scaled to `size` (its
    largest side, cm), turned so its long side (long_axis) or its up (else) lies along the socket's Z, its middle `along` x its length along Z
    (long), or its bottom's middle on the socket (flat), or its top's (top: hung under it); cyl (length, thick): the engine's cylinder"""
    mesh = unreal.load_asset(mesh_path)
    if not mesh or not sock: return None
    b = mesh.get_bounding_box()
    d = [b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z]
    c = [(b.max.x + b.min.x) * 0.5, (b.max.y + b.min.y) * 0.5, (b.max.z + b.min.z) * 0.5]
    if cyl:
        sc = V(cyl[1] / 100.0, cyl[1] / 100.0, cyl[0] / 100.0); rot = unreal.Rotator(0, 0, 0); off = V(0, 0, cyl[0] * along)
    else:
        s = float(size) / max(d) if size else 1.0
        sc = V(s, s, s)
        if long_axis:
            ax = d.index(max(d))
            # (the mesh's long axis turned onto Z: X by a pitch of -90, Y by a roll of 90)
            rot = unreal.Rotator(roll=0.0, pitch=-90.0, yaw=0.0) if ax == 0 else unreal.Rotator(roll=90.0, pitch=0.0, yaw=0.0) if ax == 1 else unreal.Rotator(0, 0, 0)
            L = max(d) * s
            # (the middle about the origin, then along Z)
            ctr = unreal.MathLibrary.transform_location(unreal.Transform(rotation=rot, scale=sc), V(*c))
            off = V(-ctr.x, -ctr.y, -ctr.z + L * along)
        else:
            rot = unreal.Rotator(0, 0, 0)
            off = V(-c[0] * s, -c[1] * s, -(b.max.z if top else b.min.z) * s)
    local = unreal.Transform(location=off, rotation=rot, scale=sc)
    x = V(*sock["x_axis_ue"]); z = V(*sock["z_axis_ue"])
    st = unreal.Transform(location=V(*sock["location_ue"]), rotation=unreal.MathLibrary.make_rot_from_zx(z, x), scale=V(1, 1, 1))
    grip = unreal.MathLibrary.compose_transforms(local, st)
    p = unreal.RDTownProp(); p.set_editor_property("mesh", mesh if not cyl else unreal.load_asset("/Engine/BasicShapes/Cylinder"))
    p.set_editor_property("bone", sock["bone"]); p.set_editor_property("grip", grip)
    return p


def first_path(e):
    for p in e["paths"]:
        if eal.does_asset_exist(p): return p
    return None


def clips():
    js = wj()
    got, tmp = import_clips(js)
    # (an old clip's users moved onto the new import before it is deleted: 914 sleep's way)
    old = [c for c in got if eal.does_asset_exist(f"{DW}/AS_Town_{c}")]
    if old:
        g = generator(); n, _ = give_defs(g, {c: got[c] for c in got}); g.modify(); les.save_current_level(); del g
        REPORT.append(f"clips: {len(old)} old clips' users ({n} defs) moved onto the new imports")
        for c in old: eal.delete_asset(f"{DW}/AS_Town_{c}")
    final = {}
    for c, a in got.items():
        dst = f"{DW}/AS_Town_{c}"
        eal.rename_asset(a.get_path_name().split(".")[0], dst)
        a = unreal.load_asset(dst)
        L = float(js["clips"].get(c, {}).get("length_s", a.get_play_length()))
        if L > 0 and abs(a.get_play_length() - L) > 0.02: a.set_editor_property("rate_scale", a.get_play_length() / L)
        a.set_editor_property("enable_root_motion", False); a.set_editor_property("force_root_lock", True)
        eal.save_loaded_asset(a, only_if_is_dirty=False)
        final[c] = a
        REPORT.append(f"clips: {c} -> {dst} ({a.get_play_length():.2f} s, built {L:.2f})")
    for p in eal.list_assets(tmp, recursive=True):
        if eal.does_asset_exist(p.split(".")[0]): eal.delete_asset(p.split(".")[0])
    if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
    # (every NPC pack's mannequin and the NPC pack's compatible both ways: 886's)
    npc = unreal.load_asset(NPC_SKEL)
    for pk in PACKS:
        for sp in (f"/Game/{pk}/Demoscene_UE5/Mesh/SKM_Manny_Skeleton",):
            s = unreal.load_asset(sp)
            if not s or s == npc: continue
            if npc.get_path_name() not in [x.get_path_name() for x in s.get_editor_property("compatible_skeletons")]:
                s.add_compatible_skeleton(npc); eal.save_loaded_asset(s, only_if_is_dirty=False)
            if s.get_path_name() not in [x.get_path_name() for x in npc.get_editor_property("compatible_skeletons")]:
                npc.add_compatible_skeleton(s); eal.save_loaded_asset(npc, only_if_is_dirty=False)
    g = generator()
    n, nall = give_defs(g, final)
    REPORT.append(f"clips: {sorted(final)} given to {n} of {nall} townsfolk defs (every city's, on the NPC Manny)")
    # (Run: 930's, needed by the apprentices)
    runs = sum(1 for d in g.get_editor_property("townsfolk") if unreal.Name("Run") in d.get_editor_property("work_clips"))
    REPORT.append(f"clips: {runs} defs have Run (930 clips){'' if runs else ' -- NONE: run 930 clips, or the apprentices are not posted'}")
    # ---- the things held, on the clips' sockets
    C = js["clips"]; P = J["props"]
    props = g.get_editor_property("town_props")
    def sock(clip, key):
        s = (C.get(clip) or {}).get(key)
        if not s: REPORT.append(f"clips: no socket {key} in {clip}")
        return s
    want = {
        "Bucket": lambda pth: socket_prop(pth, sock("DrawWater", "socket_bucket_hand_r"), P["Bucket"]["size"], top=True),
        "Cleaver": lambda pth: socket_prop(pth, sock("Chop", "socket_cleaver_hand_r"), P["Cleaver"]["size"], long_axis=True, along=0.25),
        "Board": lambda pth: socket_prop(pth, sock("CarryBoard", "socket_board_hand_r"), P["Board"]["size"]),
        "Box": lambda pth: socket_prop(pth, sock("CarryBoard", "socket_board_hand_r"), P["Box"]["size"]),
        "Quill": lambda pth: socket_prop(pth, sock("Write", "socket_quill_hand_r"), cyl=(P["Quill"]["length"], P["Quill"]["thick"]), along=0.2),
        "Broom": lambda pth: socket_prop(pth, sock("Sweep", "socket_broom_hand_r"), P["Broom"]["size"], long_axis=True, along=0.3),
        "Cup": lambda pth: socket_prop(pth, sock("Beg", "socket_bowl_hand_r"), P["Cup"]["size"]),
    }
    # (the Bowl is 886's (Scatter's left hand): a beggar's bowl on the Beg socket would replace it for the feeders; a beggar's own: BegBowl)
    want["BegBowl"] = lambda pth: socket_prop(pth, sock("Beg", "socket_bowl_hand_r"), P["Bowl"]["size"])
    for k, fn in want.items():
        pth = first_path(P["Bowl" if k == "BegBowl" else k])
        pr = fn(pth) if pth else None
        if pr: props[unreal.Name(k)] = pr; REPORT.append(f"clips: prop {k} <- {pth} on {pr.get_editor_property('bone')}")
        else: REPORT.append(f"clips: prop {k} NOT made (mesh {pth})")
    g.set_editor_property("town_props", props)
    # ---- how far from the thing worked
    reach = g.get_editor_property("town_work_reach")
    def fwd(clip, key, default):
        v = (C.get(clip) or {}).get(key)
        return float(v["her"][1]) if v else default
    for k, v in (("Scrub", fwd("Scrub", "trough_point_root", 45.0)), ("Chop", fwd("Chop", "block_point_root", 45.0)), ("DrawWater", fwd("DrawWater", "rope_point_root", 35.0)),
                 ("Write", fwd("Write", "paper_point_root", 40.0)), ("WriteSeat", fwd("Write", "seat_point_root", -3.0)), ("BegSeat", fwd("Beg", "seat_point_root", -3.0))):
        reach[unreal.Name(k)] = v
        REPORT.append(f"clips: reach {k} {v:.1f} cm")
    g.set_editor_property("town_work_reach", reach)
    g.modify(); les.save_current_level()
    del g, props, reach


# ================================================================================================ the lines
def lines():
    g = generator()
    rl = list(g.get_editor_property("role_lines"))
    mine = {(e["role"], e.get("town", "")) for e in J["lines"]} | {("FishmongerCry", t) for t in J["cries"]}
    rl = [r for r in rl if (str(r.get_editor_property("role")), str(r.get_editor_property("town"))) not in mine]
    n = 0
    for e in J["lines"]:
        r = unreal.RDRoleLines(); r.set_editor_property("role", e["role"]); r.set_editor_property("town", e.get("town", ""))
        r.set_editor_property("only", bool(e.get("only", False))); r.set_editor_property("lines", e["lines"]); rl.append(r); n += len(e["lines"])
    for t, ls in J["cries"].items():
        r = unreal.RDRoleLines(); r.set_editor_property("role", "FishmongerCry"); r.set_editor_property("town", t); r.set_editor_property("lines", ls); rl.append(r)
    g.set_editor_property("role_lines", rl)
    # (every role named is one of the game's: a misspelt role's lines would never be said)
    roles = {str(x).split(".")[-1].upper() for x in dir(unreal.RDTownRole) if x.isupper()}
    bad = [e["role"] for e in J["lines"] if re.sub(r"(?<!^)(?=[A-Z])", "_", e["role"]).upper() not in roles]
    assert not bad, f"967 lines: roles not in RDTownRole: {bad} (C++ first)"
    g.modify(); les.save_current_level()
    REPORT.append(f"lines: {len(J['lines'])} role sets ({n} lines) and the cries of {len(J['cries'])} towns on brokenspire ({len(rl)} sets in all)")
    del g, rl


try:
    for part in ARGS:
        if part == "pieces": pieces()
        elif part == "pieces_lineup": pieces_lineup()
        elif part == "clips": clips()
        elif part == "lines": lines()
        else: REPORT.append(f"967: no part {part}")
finally:
    for line in REPORT: print("RD967", line); unreal.log("RD967 " + line)
    gc.collect()
