"""986 improvements33: the user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md).
  places   on brokenspire (PR 3): the marks of the dinosaur steppes' and the wasteland's places on the wilds' maps and how far each reaches
           (SourceArt/list33/places33.json onto WildSceneryKinds' MapMark33 and Reach33); run it after 985 steppes,waste (which write those rows anew)
           and after 887 symbols (wild_symbols.py's pictures in SourceArt/wilderness/symbols: its fort, scrapcamp, petrol, nest...)
Nothing is deleted: a row already there is changed in place."""
import gc, json, os, sys
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt"))
sys.path.insert(0, HERE)
MAPS = "/Game/RandomDungeon/Maps/"
REPORT = []


def P(*a): REPORT.append(" ".join(str(x) for x in a))


def js(*p): return json.load(open(os.path.join(SA, *p), encoding="utf-8"))


def level(name):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    assert not les.is_in_play_in_editor(), "play runs"
    if ues.get_editor_world().get_path_name().split(".")[0] != MAPS + name: assert les.load_level(MAPS + name), name
    g = unreal.GameplayStatics.get_actor_of_class(ues.get_editor_world(), unreal.RDDungeonGenerator); assert g, name
    return les, g


def places():
    les, g = level("brokenspire"); marks = js("list33", "places33.json")["marks"]; a = list(g.get_editor_property("wild_scenery_kinds")); seen = set()
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    for i, r in enumerate(a):
        nm = str(r.get_editor_property("name"))
        if nm not in marks: continue
        mark, reach = marks[nm]; seen.add(nm)
        r.set_editor_property("map_mark33", mark); r.set_editor_property("reach33", float(reach)); a[i] = r
    lost = sorted(set(marks) - seen); assert not lost, ("no such kinds on the level", lost)
    g.set_editor_property("wild_scenery_kinds", a)
    back = {str(r.get_editor_property("name")): str(r.get_editor_property("map_mark33")) for r in g.get_editor_property("wild_scenery_kinds")}
    assert all(back[k] == v[0] for k, v in marks.items()), "not kept"
    no = sorted({"wmap_" + v[0] for v in marks.values()} - art)
    P(f"places: {len(seen)} kinds marked" + (f"; NO PICTURE yet for {no} (887 symbols)" if no else ""))
    assert les.save_current_level(), "save"


PARTS = {"places": places}
if __name__ == "__main__":
    want = [x for a in sys.argv[1:] for x in a.split(",") if x]
    assert want, "986_improvements33.py <part>: " + ", ".join(PARTS)
    for w in want:
        k, _, v = w.partition("="); assert k in PARTS, w
        PARTS[k](v) if v else PARTS[k]()
        gc.collect()
    print("\n".join(REPORT))
