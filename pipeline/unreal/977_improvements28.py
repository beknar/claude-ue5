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
Args: [parts] e.g.  python ue_exec.py 977_improvements28.py layers"""
import os, sys, gc
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_layers28
importlib.reload(wild_layers28)          # (ue_exec keeps a module imported between runs)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "layers").split(",") if p.strip()]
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


for part in PARTS:
    if part == "layers": layers()
    else: raise RuntimeError(f"977: unknown part {part!r}")

print("977 " + " | ".join(REPORT))
del les, ues, eas
gc.collect()
