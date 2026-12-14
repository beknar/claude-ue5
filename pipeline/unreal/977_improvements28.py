"""The user's list of 2026-12-14 (docs/improvements28.txt; its plan docs/improvements28_plan.md, a PR a piece; C++ RD/RDList28*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  layers     (PR 2) the scatter's local rules of SourceArt/wilderness/layers28.json on the generator's WildBiomes, each biome's own copy
             of an entry (FRDWildFoliage.Layer28: density by noise, height and slope bands, scale and colour by noise, a cull of its own,
             the tall grasses' far form), through wild_layers28.py, then the level saved. 887 data puts them too; run this after
             887 data, 920 meadows and 926 scenery (the order of the plan: 887 data, 920 meadows, 926 scenery, 977, 944 nanite_wild,
             869), so the entries they add are ruled as well. Every key must name an entry. In play rd.WildLayers28 0 ignores them
             (and the scatter's hash is the entry's index again: the wilds as before the list); its test is 888 layers28 -Light.
             (PR 3) The same json's neighbourhood rules too (hollows and rises, water, trees, paths, a least distance, the edges of
             fields: RDList28a.cpp, decided over a margin round each chunk); their test is 888 layers28b -Light
  decals     (PR 7) the wilds' decals of the same json's "decal_looks" and "decals" through wild_decals28.py: each look's material (a
             pack's own deferred decal when it is one and compiles, else ours, M_W28_<look> under /Game/RandomDungeon/Wild28/Decals,
             else list 26's), the kinds (placement, biomes, density, size) on the generator's WildDecals28, then the level saved. Add
             "rebuild" (977 decals rebuild) to make our materials again. Assets only; no 869. In play rd.WildDecals28 0 lays none
             (RDList28e.cpp); its test is 888 decals28 -Light
Args: [parts] [rebuild] e.g.  python ue_exec.py 977_improvements28.py decals"""
import os, sys, gc
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_layers28, wild_decals28
importlib.reload(wild_layers28)          # (ue_exec keeps a module imported between runs)
importlib.reload(wild_decals28)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "layers").split(",") if p.strip()]
REBUILD = len(sys.argv) > 2 and sys.argv[2] == "rebuild"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
REPORT = []


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def layers():
    g = generator()
    n = wild_layers28.apply(g, wild_layers28.load()["rules"], REPORT, strict=True)
    g.modify(); les.save_current_level()
    # (read from the level as saved: the rules per biome)
    by = {}
    for B in g.get_editor_property("wild_biomes"):
        k = sum(1 for F in B.get_editor_property("foliage") if wild_layers28.layer_any(F.get_editor_property("layer28")))
        if k: by[B.get_editor_property("name")] = k
    nb = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if wild_layers28.layer_neigh(F.get_editor_property("layer28")))
    REPORT.append(f"layers: {n} entries ruled ({nb} with a neighbourhood rule), by biome {by}")


def decals():
    g = generator()
    n = wild_decals28.apply(g, REPORT, rebuild=REBUILD)
    g.modify(); les.save_current_level()
    # (read from the level as saved: each kind's material and placement)
    REPORT.append("decals: saved: " + ", ".join(f"{d.get_editor_property('name')}={d.get_editor_property('at')}:{'yes' if d.get_editor_property('material') else 'NO MATERIAL'}"
                                         for d in g.get_editor_property("wild_decals28")) + f" ({n})")


for part in PARTS:
    if part == "layers": layers()
    elif part == "decals": decals()
    else: raise RuntimeError(f"977: unknown part {part!r}")

print("977 " + " | ".join(REPORT))
del les, ues, eas
gc.collect()
