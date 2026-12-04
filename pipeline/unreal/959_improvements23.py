"""959: the user's list of 2026-12-03, the second (docs/improvements23.txt; the plan docs/improvements23_plan.md), by part.

    959_improvements23.py guards   PR 4 on brokenspire: the guards at every dungeon's way in (C++ RD/RDList23d.cpp). SourceArt/list23/guards23.json's
        cities written as the generator's TownGuards23 ("<town>|<least>|<most>|<tier>|<kind>,<kind>,...|<title>"), every kind asserted to be
        one of its monsters with a mesh (each dungeon's kinds come to every map by 910: run this after 910, and again after any stage that
        writes brokenspire's monsters anew), every town asserted to be a town with a dungeon of its own (TownDungeons, or Vel Morrath's
        CatacombsLevel); the cave mouths' number (CaveGuards23Count) and SourceArt/caves/cave15.json's "exclude" as brokenspire's CaveExclude15
        (the mouth's guards are the kinds the cave below it holds). Prints each city's kinds with their tiers and wild bands.
Run on the editor with any level open (it opens brokenspire and saves it)."""
import os, sys, json, gc
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SA = os.path.join(unreal.Paths.project_dir(), "SourceArt")
GUARDS = os.path.join(SA, "list23", "guards23.json")
CAVES = os.path.join(SA, "caves", "cave15.json")


def open_map():
    """brokenspire opened; the scratch level's changes dropped, never saved (958's rule)"""
    w = ues.get_editor_world()
    if w.get_path_name().startswith(MAP + "."): return
    if "/RandomLevel/Test/rl_scratch" in w.get_path_name():
        try:
            les.load_level(MAP, unsaved_changes_policy=unreal.UnsavedChangesPolicy.DISCARD)
            return
        except Exception:
            unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    les.load_level(MAP)


def guards():
    J = json.load(open(GUARDS, encoding="utf-8"))
    C = json.load(open(CAVES, encoding="utf-8"))
    open_map()
    world = ues.get_editor_world()
    g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.RDDungeonGenerator))
    mons = {str(d.get_editor_property("name")): d for d in g.get_editor_property("monsters")}
    dungeons = {str(k): str(v) for k, v in dict(g.get_editor_property("town_dungeons")).items()}
    cata = str(g.get_editor_property("catacombs_level"))
    chain = [str(s).split("|") for s in g.get_editor_property("dungeon_chain")]
    lines = []
    for c in J["cities"]:
        town = c["town"]
        # (a town with a dungeon of its own: TownDungeons names it, or it is Vel Morrath, whose catacombs are CatacombsLevel)
        has = town in dungeons or (town == "Vel Morrath" and cata)
        assert has, f"959 guards: {town} has no dungeon on brokenspire (TownDungeons {sorted(dungeons)}, CatacombsLevel '{cata}')"
        assert 1 <= c["least"] <= c["most"] <= 12, f"959 guards: {town}'s count {c['least']}-{c['most']}"
        assert c["kinds"], f"959 guards: {town} has no kinds"
        for k in c["kinds"]:
            assert "|" not in k and "," not in k, k
            d = mons.get(k)
            assert d is not None, f"959 guards: {town}'s {k} is not one of brokenspire's monsters (run 910 first)"
            assert d.get_editor_property("mesh"), f"959 guards: {town}'s {k} has no mesh on brokenspire"
        assert "|" not in c.get("title", ""), c["title"]
        tier = int(c["tier"])
        ch = next((p for p in chain if len(p) > 2 and p[2] == town), None)
        if ch is not None and len(ch) >= 8 and int(ch[6]) > 0: tier_chain = int(ch[6]) + 1
        else: tier_chain = None
        if tier_chain is not None and tier_chain != tier:
            REPORT.append(f"guards: {town}'s tier {tier} in the json, the chain's first {tier_chain}: the game takes the chain's")
        lines.append(f"{town}|{c['least']}|{c['most']}|{tier}|{','.join(c['kinds'])}|{c.get('title', '')}")
        REPORT.append(f"guards: {town} {c['least']}-{c['most']} at tier {tier_chain or tier}: " + ", ".join(
            f"{k} (t{mons[k].get_editor_property('tier')}, wild {mons[k].get_editor_property('wild_tier_min')}-{mons[k].get_editor_property('wild_tier_max')}, "
            f"health x{mons[k].get_editor_property('health_factor'):.2f})" for k in c["kinds"]))
    g.set_editor_property("town_guards23", lines)
    cm = J.get("cave_mouth", [2, 3])
    g.set_editor_property("cave_guards23_count", unreal.IntPoint(int(cm[0]), int(cm[1])))
    g.set_editor_property("cave_exclude15", list(C.get("exclude", [])))
    # (read back)
    got = [str(s) for s in g.get_editor_property("town_guards23")]
    assert got == lines, f"959 guards: TownGuards23 read back {got}"
    g.modify(); les.save_current_level()
    REPORT.append(f"guards: {len(lines)} cities' lines on brokenspire; the cave mouths {cm[0]}-{cm[1]}, CaveExclude15 {list(C.get('exclude', []))}")
    del g


if "guards" in ARGS: guards()
for r in REPORT: print("959", r)
unreal.log("959 done: " + " | ".join(REPORT)[:3000])
gc.collect()
