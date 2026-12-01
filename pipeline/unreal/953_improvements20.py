"""953: the user's list of 2026-11-30 (docs/improvements20.txt, its plan docs/improvements20_plan.md) on brokenspire.

Parts (argv[1], comma-separated):
  lineup <dir>   the candidate peasant bodies of SourceArt/brokenspire/vendors20.json ("candidates"), each pictured alone in its base
                 colour from the front and the side at rest (with its separate head and hair when the body has none), into
                 <dir>/v20_<n>_<front|side>.png; prints each body's height and parts. Pictures before choosing (the packs' names say nothing
                 of their clothes).
  vendors        the twelve stand keepers of Brokenspire's square (vendors20.json's "vendors", one per trade 0-11): townsfolk defs of
                 role Trader with the town "Brokenspire.Stalls" (so no other town's trader or keeper is dealt one; RDTownGame.cpp's
                 SpawnTownPeople gives a stand's keeper the def of its trade), each a copy of the town's own trader (its idle, walk and
                 work clips: the NPC packs' skeletons share them, 886) with its body, separate head and hair, name, occupation and lines.
                 Run 869 after it (the new bodies' materials' usages for the package).
"""
import unreal, sys, os, json, math, gc

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
VENDORS = os.path.join(unreal.Paths.project_dir(), "SourceArt", "brokenspire", "vendors20.json")
STALLS_TOWN = "Brokenspire.Stalls"


def parts_of(mesh):
    """a body without its head (the NPC packs' _Full_02 and a few beggars'): its Separate folder's head, hair, beard and moustache (882's rule,
    for every pack whose Separate folder has them)"""
    out = []
    p = mesh.get_path_name().split(".")[0]
    if "/Full/" not in p: return out
    base_dir = p.rsplit("/Full/", 1)[0] + "/Separate/"
    stem = mesh.get_name().split("_Full_")[0]
    for part in ("_Head", "_Hair", "_Beard", "_Mustache"):
        if eal.does_asset_exist(base_dir + stem + part): out.append(unreal.load_asset(base_dir + stem + part))
    return out


def has_head(mesh):
    """whether the body's own vertices reach its head: the head bone's height against the mesh's box top (a headless body's box stops at
    the neck)"""
    b = mesh.get_bounds(); top = b.origin.z + b.box_extent.z
    return top > 170.0


def lineup():
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    J = json.load(open(VENDORS, encoding="utf-8"))
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    O = unreal.Vector(0.0, 0.0, 300000.0)
    for i, path in enumerate(J["candidates"]):
        m = unreal.load_asset(path)
        if not isinstance(m, unreal.SkeletalMesh): REPORT.append(f"lineup: {path} is no skeletal mesh"); continue
        b = m.get_bounds(); top = b.origin.z + b.box_extent.z
        prts = [] if top > 170.0 else parts_of(m)
        REPORT.append(f"lineup: v20_{i} {m.get_name()} top {top:.0f} cm parts {[p.get_name() for p in prts]}")
        acts = []
        try:
            a = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
            body = a.skeletal_mesh_component; body.set_skinned_asset_and_update(m)
            # (the parts as actors of their own on the same place: in the reference pose they fit the body as it stands)
            for p in prts:
                pa = eas.spawn_actor_from_class(unreal.SkeletalMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(pa)
                pa.skeletal_mesh_component.set_skinned_asset_and_update(p)
            h = max(top, 180.0)
            for view, yaw in (("front", -90.0), ("side", 0.0)):
                # (the NPC packs' bodies face +Y (882's mesh_yaw -90): the front camera stands at +Y looking back)
                d = unreal.Vector(math.cos(math.radians(yaw + 180.0)), math.sin(math.radians(yaw + 180.0)), 0.0)
                cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + unreal.Vector(0, 0, h * 0.5) + d * (h * 1.15), unreal.Rotator(roll=0, pitch=0.0, yaw=yaw))
                try:
                    comp = cam.capture_component2d
                    rt = unreal.RenderingLibrary.create_render_target2d(world, 384, 640, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                    comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                    comp.fov_angle = 50.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                    comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                    for x in acts: comp.show_only_actor_components(x)
                    for _ in range(3): comp.capture_scene()
                    unreal.RenderingLibrary.export_render_target(world, rt, out, f"v20_{i}_{view}.png")
                finally:
                    eas.destroy_actor(cam)
        finally:
            for x in acts: eas.destroy_actor(x)


def vendors():
    J = json.load(open(VENDORS, encoding="utf-8"))
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_name() != "brokenspire":
        les.load_level("/Game/RandomDungeon/Maps/brokenspire"); world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    defs = list(g.get_editor_property("townsfolk"))
    # (the town's own trader, the template: Brokenspire's (no town of its own))
    tpl = next(d for d in defs if d.get_editor_property("role") == unreal.RDTownRole.TRADER and not str(d.get_editor_property("town")))
    kept = [d for d in defs if str(d.get_editor_property("town")) != STALLS_TOWN]
    made, meshes = [], set()
    for v in J["vendors"]:
        m = unreal.load_asset(v["mesh"])
        assert isinstance(m, unreal.SkeletalMesh), v["mesh"]
        assert v["mesh"] not in meshes, "two vendors on one body: " + v["mesh"]
        meshes.add(v["mesh"])
        d = unreal.RDTownsfolkDef()
        d.import_text(tpl.export_text())
        b = m.get_bounds(); top = b.origin.z + b.box_extent.z
        prts = [] if top > 170.0 else parts_of(m)
        for k, x in (("name", f"Stall20_{v['trade']}"), ("town", STALLS_TOWN), ("title", v["name"]), ("calling", v["calling"]), ("mesh", m),
                     ("parts", prts), ("lines", v["lines"]), ("topics", []), ("count", 1), ("scale", float(v.get("scale", 1.0)))):
            d.set_editor_property(k, x)
        made.append(d)
        REPORT.append(f"vendors: trade {v['trade']} {v['name']}, {v['calling']}: {m.get_name()} parts {[p.get_name() for p in prts]}")
    assert len(made) == 12 and sorted(int(v["trade"]) for v in J["vendors"]) == list(range(12)), "twelve trades, one each"
    g.set_editor_property("townsfolk", kept + made)
    g.modify(); les.save_current_level()
    REPORT.append(f"vendors: {len(made)} stand keepers on brokenspire's generator ({len(kept)} other townsfolk kept); run 869 before a package")
    del g


if "lineup" in ARGS:
    lineup()
    # (nothing of the lineup left on the scratch level: a leftover was saved with it once)
    for a in eas.get_all_level_actors():
        if isinstance(a, (unreal.SkeletalMeshActor, unreal.SceneCapture2D)) and a.get_actor_location().z > 250000.0: eas.destroy_actor(a)
if "vendors" in ARGS: vendors()
for r in REPORT: print("V20", r)
gc.collect()
