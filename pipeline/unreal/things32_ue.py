"""985 things[=<pictures' folder>]: the list of 2026-12-25, PRs 7, 9 and 11: the things of the dinosaur steppes and the wasteland and the rusty weapons she can take
up, on every map of the game, from SourceArt/list32/things32.json (docs/improvements32_plan.md).
- `items`: each a copy of its like (weight 0, no tier: in no draw, store or stand: the generator's Things32), its worth a trade good's line (TradeGoods16), its place
  beside an older thing in the recipes (`joins`), the meals' recipes at the oven, a meal's buff
- `weapons`: each a copy of its like for every quality the map has (945's rule), the rusty mesh of `985 survivors` (run that first) held where the like's grip is
  (rustarms32.json's frame), `RustyWeapons32` their names ("@rusty" in a wild list: RollWildThings)
- the pictures of the folder (rdm4_ui_cut.py --export of art32_things.json), else the like's
Run it after any stage that writes a map's items anew (910, 905, 945 items, 978 placeloot, 979 potions and wards, 954 sea, 984 goods, 979 blunt), then 979 types.
Safe to run again."""
import gc, json, os, unreal
EAL = unreal.EditorAssetLibrary; MAPS = "/Game/RandomDungeon/Maps/"; ML = unreal.MathLibrary
SA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt")
BANDS = ["", "Fine ", "Masterwork ", "Exalted ", "Celestial ", "Divine "]


def pictures(names, folder):
    out = {}; tools = unreal.AssetToolsHelpers.get_asset_tools()
    for n in sorted(names):
        p = f"/Game/RandomDungeon/UI/T_RDM4_{n}"; f = os.path.join(folder or "", f"{n}.png")
        if folder and os.path.exists(f):
            t = unreal.AssetImportTask(); t.filename = f; t.destination_path = "/Game/RandomDungeon/UI"; t.destination_name = f"T_RDM4_{n}"; t.replace_existing = True; t.automated = True; t.save = False
            tools.import_asset_tasks([t]); x = unreal.load_asset(p)
            x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON); x.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            x.set_editor_property("never_stream", True); x.set_editor_property("srgb", True); EAL.save_loaded_asset(x, False)
        if EAL.does_asset_exist(p): out[n] = unreal.load_asset(p)
    return out


def frame(o, x, y): return unreal.Transform(unreal.Vector(*o), ML.make_rot_from_xy(unreal.Vector(*x), unreal.Vector(*y)), unreal.Vector(1, 1, 1))


def onto(g, J, template, frames, tex):
    X = J["items"]; mine = {x["name"] for x in X}; wn = {b + w["name"] for w in J["weapons"] for b in BANDS}
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine | wn]; by = {str(i.get_editor_property("name")): i for i in its}
    for n in {x["like"] for x in X}:
        if n in by: template.setdefault(n, by[n].export_text())
    ua = g.get_editor_property("ui_art")
    for n, t in tex.items():
        a = unreal.RDUIArt(); a.set_editor_property("texture", t); a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1)); ua[unreal.Name(n)] = a
    g.set_editor_property("ui_art", ua); added = []; lacks = []
    for x in X:
        assert x["like"] in template, ("nothing to copy for", x["name"], x["like"]); d = unreal.RDItemDef(); d.import_text(template[x["like"]]); S = d.set_editor_property
        S("name", x["name"]); S("looks", x["looks"]); S("weight", 0.0); S("tiers", []); S("found_max", 1)
        for k in ("amount", "seconds"):
            if k in x: S(k, float(x[k]))
        b = x.get("buff") or ["None", 0, 0]; S("buff_kind", unreal.Name(b[0])); S("buff_amount", float(b[1])); S("buff_seconds", float(b[2]))
        if x["icon"] in tex: S("icon", unreal.Name(x["icon"]))
        added.append(d)
    # ---- the rusty weapons
    made = []; fits_n = 0
    for w in J["weapons"]:
        mp = f"/Game/RandomDungeon/List32/Foes/RustArms/SM_Rust_{w['mesh']}"; m = unreal.load_asset(mp) if EAL.does_asset_exist(mp) else None; assert m, ("run 985 survivors first: no", mp)
        key = "".join(c for c in w["like"].replace("'", " ").title() if c.isalnum()); assert key in frames, ("no frame of", w["like"], key); f0 = frames[key]
        F = frame(f0["origin"], f0["x"], f0["y"]); Fn = frame((0, 0, 0), (1, 0, 0), (0, 0, 1)); like0 = f"{w['like']}"
        for b in BANDS:
            l = by.get(b + like0)
            if not l:
                if not b: lacks.append(f"{w['name']} (no {like0})")
                continue
            it = unreal.RDItemDef(); it.import_text(l.export_text()); nm = b + w["name"]; it.set_editor_property("name", nm); it.set_editor_property("looks", w["looks"]); it.set_editor_property("weight", 0.0)
            ic = unreal.Name(w["icon"]) if w["icon"] in tex else it.get_editor_property("icon"); it.set_editor_property("icon", ic); fits = []
            if it.get_editor_property("durability") > 0: it.set_editor_property("durability", it.get_editor_property("durability") * w["durability"])
            for f in it.get_editor_property("weapon_fits"):
                d = f.get_editor_property("weapon"); d.set_editor_property("name", nm); d.set_editor_property("item", nm); d.set_editor_property("icon", ic); d.set_editor_property("damage", d.get_editor_property("damage") * w["damage"])
                if d.get_editor_property("durability") > 0: d.set_editor_property("durability", d.get_editor_property("durability") * w["durability"])
                # (the new mesh's frame where the like's was in her hand: grip' = inverse(F') x F x grip, 945's)
                d.set_editor_property("grip", ML.compose_transforms(ML.compose_transforms(ML.invert_transform(Fn), F), d.get_editor_property("grip"))); d.set_editor_property("mesh", m)
                f.set_editor_property("weapon", d); fits.append(f); fits_n += 1
            it.set_editor_property("weapon_fits", fits); added.append(it); made.append(nm)
    g.set_editor_property("items", its + added); have = set(by) | mine | set(made)
    g.set_editor_property("things32", [unreal.Name(n) for n in sorted(mine | set(made))]); g.set_editor_property("rusty_weapons32", [unreal.Name(w["name"]) for w in J["weapons"]])
    tg = [str(l) for l in g.get_editor_property("trade_goods16") if str(l).split("|")[0] not in mine]; g.set_editor_property("trade_goods16", tg + [f"{x['name']}|{int(x['value'])}" for x in X])
    # ---- the recipes: beside the older things, and the meals at the oven
    joins = {}; [joins.setdefault(x["joins"], []).append(x["name"]) for x in X if x.get("joins")]; recs = [r for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) not in mine]; nj = nr = 0
    for r in recs:
        ps = list(r.get_editor_property("parts"))
        for p in ps:
            a = [x for x in p.get_editor_property("any_of") if str(x) not in mine]
            for o, ns in joins.items():
                if any(str(x) == o for x in a): a += [unreal.Name(n) for n in ns]; nj += len(ns)
            p.set_editor_property("any_of", a)
        r.set_editor_property("parts", ps)
    for x in X:
        if not x.get("parts"): continue
        r = unreal.RDRecipe(); r.set_editor_property("item", unreal.Name(x["name"])); r.set_editor_property("station", unreal.Name("Oven")); r.set_editor_property("tier", 0); ps = []
        for lab, any_of, n in x["parts"]:
            ok = [a for a in any_of if a in have]; assert ok, (x["name"], lab)
            p = unreal.RDRecipePart(); p.set_editor_property("label", lab); p.set_editor_property("any_of", [unreal.Name(a) for a in ok]); p.set_editor_property("count", int(n)); ps.append(p)
        r.set_editor_property("parts", ps); recs.append(r); nr += 1
    g.set_editor_property("recipes", recs)
    return f"{len(X)} things, {len(made)} rusty weapons ({fits_n} fits), {nr} recipes, {nj} parts joined, {len(tex)} pictures", lacks


def run(P, folder=""):
    J = json.load(open(os.path.join(SA, "list32", "things32.json"), encoding="utf-8")); frames = json.load(open(os.path.join(SA, "random_dungeon_magic5", "weapon_frames.json"), encoding="utf-8"))["weapons"]
    assert not folder or os.path.isdir(folder), ("no folder", folder); names = {x["icon"] for x in J["items"] + J["weapons"]}; tex = pictures(names, folder); template = {}
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for m in J["maps"]:
        if not EAL.does_asset_exist(MAPS + m): P(f"no map {m}"); continue
        gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc"); assert les.load_level(MAPS + m), m
        g = unreal.GameplayStatics.get_actor_of_class(ues.get_editor_world(), unreal.RDDungeonGenerator); txt, lacks = onto(g, J, template, frames, tex)
        if m == "brokenspire":
            assert not lacks, lacks
            import foes32_ue; foes32_ue.put_loot(g, P)
        by = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; assert {x["name"] for x in J["items"]} <= by, m
        g.modify(); assert les.save_current_level(), m; g = None; P(f"things {m}: {txt}" + (f"; NOT there: {', '.join(lacks)}" if lacks else ""))
    left = sorted(names - set(tex)); P("pictures: " + (f"NOT DONE for {', '.join(left)}" if left else f"all {len(names)}"))