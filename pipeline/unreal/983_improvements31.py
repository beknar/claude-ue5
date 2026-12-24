"""The user's list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md): the faults', the volcanoes' and the night's
stage, by part.

    983_improvements31.py scan <dir>     PR 2: every mesh the wilds' pieces lay (the generator's pieces of the places', ruins', lairs', sites',
        tents' and scenery's tables) with its triangles and whether each slot's material is drawn from both sides, one .json a mesh into <dir>,
        for blender_numpy/shell31_scan.py: which of them are seen through from outside (SourceArt/list31/shell31.json).
    983_improvements31.py shell          PR 2 on brokenspire: each mesh shell31.json names a shell ("fix": the mine cave of the shelters, the
        lairs and the catacombs: walls made to be seen from inside only) copied under /Game/RandomDungeon/List31/Shell with its slots'
        materials as instances drawn from both sides, and every piece that lays it pointed at the copy. Run it after any stage that writes
        those tables anew (887 data, 924, 926 scenery, 951 tents), then 944 nanite_wild and 869.
    983_improvements31.py shell_off      the pieces pointed back at the packs' meshes
    983_improvements31.py plants         PR 3 on brokenspire (plants31.py): the volcanoes' bushes that bobbed off the ground and the dead trees that swayed
        together given copies of their materials that stand still or move each its own way. After 978 burned, 977 wind, 977 blend and 981 sway,
        then 944 nanite_wild and 869; plants_off puts the materials back (before 977 wind or blend is run again).
    983_improvements31.py lava           PR 4 on brokenspire (lava31.py): the lava's surface and its basalt bank (from the painted textures of
        SourceArt/list31/art31/maps), the bank's rocks and smoke. After 978 volcanopacks, then 869; lava_off takes it off.
Run on the editor with any level open (the parts open brokenspire and save it)."""
import os, sys, json, re
import unreal

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
L31 = "/Game/RandomDungeon/List31"
ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "list31")
REPORT = []


def gen():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def wild_pieces(g):
    """the wilds' own pieces: every table's names carry the piece's number ("cave#2"); the towns' and dungeons' carry none"""
    return {str(k): p for k, p in g.get_editor_property("pieces").items() if "#" in str(k) and p.mesh}


def two_sided(m):
    """whether a slot's material is drawn from both sides (an instance's own override, else its parent's, else the master's)"""
    while isinstance(m, unreal.MaterialInstanceConstant):
        o = m.get_editor_property("base_property_overrides")
        if o.get_editor_property("override_two_sided"): return bool(o.get_editor_property("two_sided"))
        m = m.get_editor_property("parent")
    return bool(m.get_editor_property("two_sided")) if isinstance(m, unreal.Material) else False


def scan(out):
    g = gen(); os.makedirs(out, exist_ok=True)
    by = {}
    for k, p in wild_pieces(g).items(): by.setdefault(p.mesh.get_path_name().split(".")[0], []).append(k)
    n = 0
    for path, names in sorted(by.items()):
        m = unreal.load_asset(path); secs = []
        if not isinstance(m, unreal.StaticMesh): continue
        slots = len(m.get_editor_property("static_materials"))
        for s in range(m.get_num_sections(0)):
            r = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, s)
            vs, tris = list(r[0]), list(r[1])
            mat = m.get_material(min(s, slots - 1)) if slots else None
            secs.append({"v": [[round(v.x, 1), round(v.y, 1), round(v.z, 1)] for v in vs], "t": tris, "two": two_sided(mat) if mat else False,
                         "mat": mat.get_path_name().split(".")[0] if mat else None})
        json.dump({"mesh": path, "pieces": sorted(names), "secs": secs}, open(os.path.join(out, path.strip("/").replace("/", "~") + ".json"), "w"))
        n += 1
    REPORT.append(f"scan: {n} meshes of {sum(len(v) for v in by.values())} wild pieces -> {out}")


def both_sides(m, tag):
    """a slot's material as an instance of itself drawn from both sides"""
    if m is None or two_sided(m): return m
    d = f"{L31}/Shell"; name = f"MI_Two31_{m.get_name()}"
    path = f"{d}/{name}"
    mi = unreal.load_asset(path) if eal.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, d, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, m)
    o = mi.get_editor_property("base_property_overrides")
    o.set_editor_property("override_two_sided", True); o.set_editor_property("two_sided", True)
    mi.set_editor_property("base_property_overrides", o)
    MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
    assert two_sided(mi), ("not two-sided", path)
    return mi


def shell(off=False):
    g = gen(); fix = json.load(open(os.path.join(ART, "shell31.json"), encoding="utf-8"))["fix"]
    pcs = g.get_editor_property("pieces"); n = 0
    for spath in fix:
        src = unreal.load_asset(spath); assert src, ("no mesh", spath)
        cpath = f"{L31}/Shell/{src.get_name()}_S31"
        if off:
            for k in list(pcs.keys()):
                p = pcs[k]
                if p.mesh and p.mesh.get_path_name().split(".")[0] == cpath: p.set_editor_property("mesh", src); pcs[k] = p; n += 1
            continue
        cm = unreal.load_asset(cpath) if eal.does_asset_exist(cpath) else eal.duplicate_asset(spath, cpath)
        assert cm, ("no copy", spath)
        done = []
        for i in range(len(src.get_editor_property("static_materials"))):
            mi = both_sides(src.get_material(i), src.get_name()); cm.set_material(i, mi); done.append(mi.get_name() if mi else None)
        eal.save_loaded_asset(cm, False); names = []
        for k in list(pcs.keys()):
            p = pcs[k]
            if p.mesh and p.mesh.get_path_name().split(".")[0] in (spath, cpath):
                p.set_editor_property("mesh", cm)
                if p.material: p.set_editor_property("material", both_sides(p.material, src.get_name()))
                pcs[k] = p; names.append(str(k)); n += 1
        REPORT.append(f"shell: {src.get_name()} -> {cm.get_name()} {done}, {len(names)} pieces {names[:12]}")
        assert names, ("no piece lays it", spath)
    g.set_editor_property("pieces", pcs)
    assert les.save_current_level(), "brokenspire not saved"
    REPORT.append(f"shell{'_off' if off else ''}: {n} pieces")


parts = (sys.argv[1] if len(sys.argv) > 1 else "").split(",")
for part in parts:
    if part == "scan": scan(sys.argv[2])
    elif part == "shell": shell()
    elif part == "shell_off": shell(True)
    elif part in ("plants", "plants_off"):
        import importlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); m = importlib.reload(importlib.import_module("plants31")); getattr(m, "part_" + part)(gen(), REPORT); m = None
    elif part in ("lava", "lava_off"):
        import importlib; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); m = importlib.reload(importlib.import_module("lava31")); getattr(m, "part_" + part)(gen(), REPORT); m = None
    else: raise SystemExit(f"983: no part {part!r}")
for l in REPORT: print("983", l)