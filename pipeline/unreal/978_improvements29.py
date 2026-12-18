"""The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md): its stage, by part (the fixes and the
biomes; the damage types are 979). Each part is a function of its own and one line of PARTS, so the parts of other PRs join by a line.

    978_improvements29.py placeloot   PR 19 (loot tied to each place) on every map of the game (place_loot29.json's "maps"):
        - the 26 new things of SourceArt/list29/place_loot29.json's "items" (ores, coal, sea salt, ship's rope, holy water, grave goods,
          smuggled goods, a rift's shard...), each a copy of its "like" made a COMPONENT: weight 0 (never drawn by a dungeon's or a cave's
          chest), its tiers its band, its words; its worth when sold a trade good's line (TradeGoods16 "Item|worth"); "joins" puts it beside
          an older thing in every recipe part that asks for that one (Ship's Rope by Straw Rope, Fur Pelt by Coarse Hide). Its picture is
          its own (place29_<name>) once `placeloot_icons` has brought it, else its like's. The ones of an earlier run are taken out first,
          by name, from the items, the trade goods and the recipes' parts.
        - on brokenspire the places' own lists into the generator's PlaceLoot29 ("site:<kind>|<loot>", "ruin:<kind>|<loot>"): every one of
          the 34 structures' and 20 ruins' kinds (WildSiteKinds, WildRuinKinds) must have one, every item a list names must be on the map
          (asserted), then the level saved and read back.
        Run it after 910, 905, 911, 918, 925, 928 (items and wild), 929, 937, 938, 943, 945 items and 954 sea (they write the maps' items,
        recipes and trade goods anew: 945 items sets TradeGoods16 whole, so run 978 placeloot again after it).
    978_improvements29.py placeloot_icons <dir>   PR 19's pictures: <dir> holds rdm4_ui_cut.py --export's place29_<name>.png (art29.json);
        each one there imported as /Game/RandomDungeon/UI/T_RDM4_place29_<name> into every map's UI art and set on its item. A picture not
        there is said in the report (NOT DONE): its item keeps its like's picture.
Run on the editor with any level open (each part opens the maps it changes and saves each); afterwards `869` is not needed (no meshes)."""
import os, sys, json, gc
import unreal

EAL = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
L29 = os.path.join(SA, "list29")
MAPS = "/Game/RandomDungeon/Maps/"
REPORT = []


def gen_of_open_map():
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def open_map(m):
    les.load_level(MAPS + m); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return gen_of_open_map()


def save_map(g):
    g.modify(); les.save_current_level()


# ================================================================================================ PR 19: loot tied to each place
PL = json.load(open(os.path.join(L29, "place_loot29.json"), encoding="utf-8"))
PL_TEMPLATE = {}          # (each like's item as text, from the first map that has it: copied onto the maps that lack it)


def pl_names():
    return {x["name"] for x in PL["items"]}


def pl_line_items(loot):
    """the item names of a loot line ('@recipe' left out)"""
    return [e.split("|")[0] for e in loot.split(";") if e and not e.startswith("@")]


def placeloot_items(g):
    """the new things on one map, their trade goods' worth and their recipes' joins; what the map lacks for them"""
    mine = pl_names()
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine]
    for i in its:
        n = str(i.get_editor_property("name"))
        if n in {x["like"] for x in PL["items"]}: PL_TEMPLATE.setdefault(n, i.export_text())
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    comp = next((i for i in its if i.get_editor_property("kind") == unreal.RDItemKind.COMPONENT), None)
    added, borrowed, fallback = [], 0, []
    for X in PL["items"]:
        d = unreal.RDItemDef()
        if X["like"] in PL_TEMPLATE: d.import_text(PL_TEMPLATE[X["like"]])
        elif comp is not None: d.import_text(comp.export_text()); fallback.append(X["name"])
        else: raise AssertionError(("978 placeloot: no item like", X["like"], "nor any component on this map or the ones before it"))
        d.set_editor_property("name", X["name"]); d.set_editor_property("kind", getattr(unreal.RDItemKind, X["kind"]))
        d.set_editor_property("amount", 0.0); d.set_editor_property("seconds", 0.0); d.set_editor_property("weight", 0.0)
        lo, hi = X["band"]; d.set_editor_property("tiers", list(range(int(lo), int(hi) + 1)))
        d.set_editor_property("looks", X["looks"])
        d.set_editor_property("buff_kind", unreal.Name("None")); d.set_editor_property("buff_amount", 0.0); d.set_editor_property("buff_seconds", 0.0)
        if X["icon"] in art: d.set_editor_property("icon", unreal.Name(X["icon"]))
        else: borrowed += 1          # (its like's picture until placeloot_icons brings its own)
        added.append(d)
    g.set_editor_property("items", its + added)
    have = {str(i.get_editor_property("name")) for i in its} | mine
    # (the trade goods: a line each, the ones of before taken out)
    tg = [str(l) for l in g.get_editor_property("trade_goods16") if str(l).split("|")[0] not in mine]
    tg += [f"{X['name']}|{int(X['value'])}" for X in PL["items"]]
    g.set_editor_property("trade_goods16", tg)
    # (the joins: beside the thing they stand in for, in every recipe part that asks for it)
    joins = {X["joins"]: X["name"] for X in PL["items"] if X.get("joins")}
    recs = list(g.get_editor_property("recipes")); n_join = 0
    for r in recs:
        parts = list(r.get_editor_property("parts"))
        for p in parts:
            any_of = [a for a in p.get_editor_property("any_of") if str(a) not in mine]
            for old, new in joins.items():
                if any(str(a) == old for a in any_of): any_of.append(unreal.Name(new)); n_join += 1
            p.set_editor_property("any_of", any_of)
        r.set_editor_property("parts", parts)
    g.set_editor_property("recipes", recs)
    missing = sorted({n for pl in PL["places"].values() for n in pl_line_items(pl["loot"]) if n not in have})
    txt = f"{len(added)} things ({borrowed} with their like's picture), {len(tg)} trade goods, {n_join} recipe parts joined"
    if fallback: txt += f", copied from a component (no like): {', '.join(fallback)}"
    if missing: txt += f", the lists' things not on this map: {', '.join(missing)}"
    return txt, missing


def placeloot_table(g):
    """brokenspire's PlaceLoot29: every structure's and ruin's kind a line, every line's group and kind the map's"""
    sites = {str(k.get_editor_property("name")) for k in g.get_editor_property("wild_site_kinds")}
    ruins = {str(k.get_editor_property("name")) for k in g.get_editor_property("wild_ruin_kinds")}
    known = {"site": sites, "ruin": ruins}
    lines, bad = [], []
    for head, pl in PL["places"].items():
        grp, _, kind = head.partition(":")
        if grp in known and kind not in known[grp]: bad.append(head); continue
        lines.append(f"{head}|{pl['loot']}")
    assert not bad, ("978 placeloot: places the map has no kind of", bad)
    uncovered = sorted([f"site:{k}" for k in sites if f"site:{k}" not in PL["places"]] + [f"ruin:{k}" for k in ruins if f"ruin:{k}" not in PL["places"]])
    assert not uncovered, ("978 placeloot: kinds with no list of their own", uncovered)
    g.set_editor_property("place_loot29", lines)
    return f"PlaceLoot29: {len(lines)} places ({len(sites)} structures, {len(ruins)} ruins)", len(lines)


def placeloot(args):
    want = None
    for m in PL["maps"]:
        if not EAL.does_asset_exist(MAPS + m): REPORT.append(f"placeloot: no map {m}"); continue
        g = open_map(m)
        txt, missing = placeloot_items(g)
        if m == "brokenspire":
            assert not missing, ("978 placeloot: the places' lists name things brokenspire lacks", missing)
            t2, want = placeloot_table(g); txt += "; " + t2
        save_map(g)
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"placeloot {m}: {txt}")
    # (read back from the saved level)
    if want is not None:
        g = open_map("brokenspire")
        got = [str(l) for l in g.get_editor_property("place_loot29")]
        its = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}
        ok = len(got) == want and all(n in its for n in pl_names())
        REPORT.append(f"placeloot read back on brokenspire: {len(got)} lines of {want}, the new things {'all there' if ok else 'NOT all there'}")
        assert ok, ("978 placeloot: read back", len(got), want)
        g = None; gc.collect()


def import_icons(folder, names):
    """each picture as T_RDM4_<name> under /Game/RandomDungeon/UI (954's way), the textures by name; those not in the folder left out"""
    at = unreal.AssetToolsHelpers.get_asset_tools(); tex = {}
    for n in names:
        f = os.path.join(folder, f"{n}.png")
        if not os.path.exists(f): continue
        tk = unreal.AssetImportTask(); tk.set_editor_property("filename", f); tk.set_editor_property("destination_path", "/Game/RandomDungeon/UI")
        tk.set_editor_property("destination_name", f"T_RDM4_{n}"); tk.set_editor_property("replace_existing", True); tk.set_editor_property("automated", True); tk.set_editor_property("save", False)
        at.import_asset_tasks([tk])
        t = unreal.load_asset(f"/Game/RandomDungeon/UI/T_RDM4_{n}")
        t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON); t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        t.set_editor_property("never_stream", True); t.set_editor_property("srgb", True)
        EAL.save_loaded_asset(t, False); tex[n] = t
    return tex


def put_art(g, tex):
    ua = g.get_editor_property("ui_art")
    for n, t in tex.items():
        a = unreal.RDUIArt(); a.set_editor_property("texture", t)
        a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1))
        ua[unreal.Name(n)] = a
    g.set_editor_property("ui_art", ua)


def placeloot_icons(args):
    assert args, "978 placeloot_icons <dir>: the folder of rdm4_ui_cut.py --export's pictures"
    folder = args[0]
    assert os.path.isdir(folder), ("978 placeloot_icons: no folder", folder)
    keys = {X["name"]: X["icon"] for X in PL["items"]}
    tex = import_icons(folder, sorted(set(keys.values())))
    not_done = sorted(n for n, k in keys.items() if k not in tex)
    for m in PL["maps"]:
        if not EAL.does_asset_exist(MAPS + m): continue
        g = open_map(m)
        put_art(g, tex)
        its = list(g.get_editor_property("items")); n = 0
        for i in its:
            k = keys.get(str(i.get_editor_property("name")))
            if k and k in tex: i.set_editor_property("icon", unreal.Name(k)); n += 1
        g.set_editor_property("items", its)
        save_map(g)
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"placeloot_icons {m}: {len(tex)} pictures, {n} things given theirs")
    REPORT.append("placeloot_icons: " + (f"NOT DONE for {len(not_done)}: {', '.join(not_done)}" if not_done else f"all {len(keys)} pictures"))


# ================================================================================================ the parts (one line each)
PARTS = {}
PARTS["placeloot"] = placeloot          # PR 19
PARTS["placeloot_icons"] = placeloot_icons          # PR 19

ARGS = sys.argv[1:] or ["placeloot"]
WANT = [t for t in ARGS[0].split(",") if t]
BAD = [t for t in WANT if t not in PARTS]
assert not BAD, ("no such part", BAD, sorted(PARTS))          # (a misspelt part did nothing, silently: PR #176's review)
for t in WANT: PARTS[t](ARGS[1:])
for l in REPORT: print("978", l)
del PL_TEMPLATE
gc.collect()
