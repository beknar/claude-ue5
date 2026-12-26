"""985 improvements32: the user's list of 2026-12-25 (docs/improvements32.txt; the plan docs/improvements32_plan.md).
  biomes   on brokenspire (PR 2): the dinosaur steppes' and the wasteland's rows of SourceArt/wilderness/biomes.json appended last to WildBiomes (made
           by 887's own biome_rows; the other biomes' rows, with what later stages put on them, are left as they are), and the two names added to
           every table keyed by biome as its json names them: the POIs', ruins', lairs' covers', structures', scenery's, tents', wild foes' rows by
           name, the regions' landmarks, collectibles, herbs, hot regions, far storms, potions' terrain, the swarms (SWARMS below; no animals: the
           steppes' are PR 7's). Run it again after 887 data, 912, 924, 926, 936, 938 data, 943 data, 951 tents, 979 potions or 980 monsters (those
           read the same json, so only 887 data and 890 fauna leave something for it to do)
           biomes=foliage: the two's plants from the json too (985 plants does it); then 977 layers,wind,blend and 944 nanite_wild
  ground   on brokenspire: the two biomes' ground alone from biomes.json (colours, layers, ponds, relief), their plants and later stages' marks left
  caves    on the cave level (PR 2): the caves' regions (treasure16.json) name the two; run it after 945 items or 945 level
  villages[=all|=<part>+<part>]  the forge, holy and arcane villages (PR 13, villages32.py): their kits' meshes (those missing, all, or those named), their pieces,
           houses, gates and words on brokenspire; run it again after 916, then 951 windows
  plants   (PR 3) the steppes' Mesozoic plants, plants32_ue.py; then 944 nanite_wild, 927 collide fix
  wastefoes[=again]  (PR 10) the wasteland's mutants, zombies and wild dogs, creatures32_ue.py: their voices, bodies, table rows and groups; then as junkcars
  survivors[=again]  (PR 11) the wasteland's survivors in arms, survivors32_ue.py; then as junkcars
  dinofoes[=again]   (PR 7) the steppes' dinosaurs, the same way
  junkcars[=again]   (PR 12) the wasteland's junk vehicles, junkcars32_ue.py on foes32_ue.py (their crews are the survivors' kinds); then 979 types,resist, 910, 935, 945 level
  things[=<icons dir>]  the two lands' things and the rusty weapons on every map of the game, things32_ue.py; it ends by giving every group its loot
  steppes[=again], waste[=again]  (PR 8, 9) the two lands' places, places32_ue.py; again after 926 scenery
  regions[=nosound]  (PR 17) their music, travellers and beasts for the boards, regions32_ue.py; again after 920 events and 939
  The order from nothing: plants, biomes, ground, caves, villages, survivors, junkcars, dinofoes, wastefoes, things, steppes, waste, regions
Then 869. Nothing is deleted: a row already there is replaced in place."""
import gc, importlib.util, json, os, sys
import unreal

HERE = os.path.dirname(os.path.abspath(__file__)); SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt")); WA = os.path.join(SA, "wilderness")
MAPS = "/Game/RandomDungeon/Maps/"
NEW = ("dinosaur steppes", "wasteland")
SWARMS = {"Butterflies": [], "Dragonflies": ["dinosaur steppes"], "Fireflies": ["dinosaur steppes"], "Flies": ["dinosaur steppes", "wasteland"]}
REPORT = []


def P(*a): REPORT.append(" ".join(str(x) for x in a))


def js(*p): return json.load(open(os.path.join(SA, *p), encoding="utf-8"))


def level(name):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    assert not les.is_in_play_in_editor(), "play runs"
    if ues.get_editor_world().get_path_name().split(".")[0] != MAPS + name: assert les.load_level(MAPS + name), name
    w = ues.get_editor_world(); g = unreal.GameplayStatics.get_actor_of_class(w, unreal.RDDungeonGenerator); assert g, name
    return les, g


def named(x, key="name", out=None):
    """every dict of a json that has a name and biomes, by its name"""
    out = {} if out is None else out
    if isinstance(x, dict):
        if key in x and isinstance(x.get("biomes"), list): out[str(x[key])] = x["biomes"]
        for v in x.values(): named(v, key, out)
    elif isinstance(x, list):
        for v in x: named(v, key, out)
    return out


def merge(have, want):
    """the names of NEW that the json has and the level's row has not, after the row's own (which other stages may have changed)"""
    have = [str(b) for b in have]; return have + [b for b in want if b in NEW and b not in have]


def rows(g, prop, table, what, key="name"):
    a = list(g.get_editor_property(prop)); n = 0; seen = set()
    for i, r in enumerate(a):
        nm = str(r.get_editor_property(key)); have = [str(b) for b in r.get_editor_property("biomes")]
        if nm in table:
            seen.add(nm); m = merge(have, table[nm])
            if m != have: r.set_editor_property("biomes", m); a[i] = r; n += 1
    g.set_editor_property(prop, a)
    lost = [k for k, v in table.items() if k not in seen and any(b in NEW for b in v)]
    P(f"{what}: {n} rows given" + (f" (not on the level: {lost})" if lost else ""))


def biomes(foliage=""):
    les, g = level("brokenspire")
    keep = sys.argv; sys.argv = ["887", "none"]          # (887's functions alone: no part of it runs)
    sp = importlib.util.spec_from_file_location("w887", os.path.join(HERE, "887_wilderness.py")); W = importlib.util.module_from_spec(sp); sp.loader.exec_module(W); sys.argv = keep
    J = js("wilderness", "biomes.json"); new, missing = W.biome_rows(J, NEW); assert len(new) == 2 and not missing, missing
    bs = list(g.get_editor_property("wild_biomes")); names = [str(b.get_editor_property("name")) for b in bs]
    for b in new:
        n = str(b.get_editor_property("name"))
        if n in names:
            # (its plants as the level has them, with the scatter's rules, the swaying copies and the grass's colour that 977 put on them)
            if foliage != "foliage": b.set_editor_property("foliage", bs[names.index(n)].get_editor_property("foliage"))
            bs[names.index(n)] = b
        else: bs.append(b); names.append(n)
    assert names[-2:] == list(NEW), names[-4:]
    g.set_editor_property("wild_biomes", bs); P(f"{len(bs)} biomes")
    rows(g, "wild_poi_kinds", named(js("wilderness", "poi.json")), "POIs")
    rows(g, "wild_ruin_kinds", named(js("wilderness", "ruins12.json")), "ruins")
    rows(g, "wild_lair_covers", named(js("wilderness", "lairs12.json")), "lairs")
    rows(g, "wild_site_kinds", named(js("wilderness", "sites12.json")), "structures")
    S = js("wilderness", "scenery13.json"); rows(g, "wild_scenery_kinds", named(S), "scenery"); rows(g, "wild_far_sights", named(S["farsights"]), "far storms")
    rows(g, "tent_designs18", named(js("wilderness", "tents18.json")), "tents")
    rows(g, "wild_foes29", named(js("list29", "wildfoes29.json")), "wild foes", "def")
    rows(g, "wild_decals28", named(js("wilderness", "layers28.json")), "decals")
    rows(g, "wild_swarms", SWARMS, "swarms")
    C = js("wilderness", "climate15.json"); g.set_editor_property("wild_heat_biomes15", merge(g.get_editor_property("wild_heat_biomes15"), C["heat"]["biomes"]))
    # (the string tables: "<name>|<biome>;<biome>...|...")
    for prop, table, what in (("climate_herbs15", {h["item"]: h["biomes"] for h in C["herbs"]}, "herbs"), ("region_landmark_lines15", named(js("wilderness", "landmarks15.json"), "kind"), "landmarks"),
                              ("collectible_kinds15", named(js("wilderness", "rewards15.json")), "collectibles")):
        a = [str(x) for x in g.get_editor_property(prop)]; n = 0
        for i, l in enumerate(a):
            f = l.split("|")
            if f[0] in table:
                m = ";".join(merge(f[1].split(";"), table[f[0]]))
                if m != f[1]: f[1] = m; a[i] = "|".join(f); n += 1
        g.set_editor_property(prop, a); P(f"{what}: {n}")
    tr = g.get_editor_property("potions29_terrain"); T = js("list29", "potions29.json")["terrain"]; n = 0
    for b in NEW:
        ty = [t for t, l in T.items() if b in l]
        if ty: tr[b] = ",".join(ty); n += 1
    g.set_editor_property("potions29_terrain", tr); P(f"potions' terrain: {n}, as {dict(list(tr.items())[:1])}")
    g.modify(); assert les.save_current_level()


def ground():
    """the new biomes' ground alone (its colours, its layers, its ponds) from biomes.json onto the level's rows: their plants and the marks later stages put on them stay"""
    les, g = level("brokenspire")
    keep = sys.argv; sys.argv = ["887", "none"]
    sp = importlib.util.spec_from_file_location("w887", os.path.join(HERE, "887_wilderness.py")); W = importlib.util.module_from_spec(sp); sp.loader.exec_module(W); sys.argv = keep
    new, _ = W.biome_rows(js("wilderness", "biomes.json"), NEW); bs = list(g.get_editor_property("wild_biomes")); n = 0
    for b in new:
        i = next(k for k, r in enumerate(bs) if str(r.get_editor_property("name")) == str(b.get_editor_property("name"))); r = bs[i]
        for p in ("color_a", "color_b", "rock", "layers", "ponds", "base", "amp", "swale", "swale_m", "relief_flat", "local_flat", "drain_m", "drain_len_m", "drain_w"): r.set_editor_property(p, b.get_editor_property(p))
        bs[i] = r; n += 1
    g.set_editor_property("wild_biomes", bs); g.modify(); assert les.save_current_level(); P(f"the ground of {n} biomes")


def caves():
    les, g = level("caves"); rows(g, "cave_regions16", named(js("caves", "treasure16.json")), "cave regions"); g.modify(); assert les.save_current_level()


def villages(only=""):
    sys.path.insert(0, HERE); sys.modules.pop("villages32", None); import villages32; villages32.run(P, level, only); sys.path.remove(HERE)


PARTS = [p for p in (sys.argv[1].split(",") if len(sys.argv) > 1 else []) if p]
def plants(only=""):
    import importlib
    sys.path.insert(0, HERE); import plants32_ue; importlib.reload(plants32_ue); plants32_ue.run(P, level, biomes, only)


def module(name):
    import importlib
    if HERE not in sys.path: sys.path.insert(0, HERE)
    for m in ("foes32_ue", name): x = importlib.reload(importlib.import_module(m))
    return x


FUN = {"biomes": biomes, "ground": ground, "caves": caves, "plants": plants, "villages": villages,
       "things": lambda folder="": module("things32_ue").run(P, folder),
       "wastefoes": lambda again="": module("creatures32_ue").run(P, level, "waste_game.json", again),
       "dinofoes": lambda again="": module("creatures32_ue").run(P, level, "dinos_game.json", again),
       "survivors": lambda again="": module("survivors32_ue").run(P, level, again),
       "junkcars": lambda again="": module("junkcars32_ue").run(P, level, again),
       "regions": lambda nosound="": module("regions32_ue").run(P, level, nosound),
       "steppes": lambda again="": module("places32_ue").run(P, level, "steppes", again),
       "waste": lambda again="": module("places32_ue").run(P, level, "waste", again)}
assert PARTS and all(p.split("=")[0] in FUN for p in PARTS), ("985 <part>:", list(FUN))
for p in PARTS: FUN[p.split("=")[0]](*p.split("=")[1:])
print("985 " + " | ".join(REPORT))
gc.collect()