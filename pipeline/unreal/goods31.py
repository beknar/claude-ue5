"""984 goods (the list of 2026-12-24, PRs 12 and 13; docs/improvements31_plan.md): a port's goods, the fog-cough and the ships' logs on every map of
the game, from SourceArt/list31/port_goods31.json (C++ RD/RDList31e.cpp, RDList31f.cpp). A module of 984_cities31.py's, no stage of its own:

    import importlib, goods31; importlib.reload(goods31)
    REPORT += goods31.part_goods()                  # 984 goods: the items, their recipes, the stands, the prices, the cough's sound
    REPORT += goods31.part_goods_icons(folder)      # 984 goods icons=<dir>: the pictures cut from art31_goods.json

part_goods puts on each map of "maps": the items (each a copy of its like, weight 0: no chest, shelf or draw holds one; PortItems31 keeps them out
of the stores and the other stands), their recipes (alchemist's table, oven, anvil), the charms' good and cost (Charms16), the stands' lines
(PortStands31), the prices (PortPrices31), the cough's numbers, the ships' log's, and the cough's sound set Player.Cough31 (converted first by
rdc_sound_prep.py SourceArt/list31/cough31_sounds.json SourceArt/list31/audio_cough31; left out with a line when it is not).
Run it after 910, 905, 945 items (which writes Charms16 anew), 954 sea and 978 placeloot (the ship's rope), and again after any of them.
Idempotent: its own things are taken out by name first. No 869: no material is new."""
import gc, json, os
import unreal

EAL = unreal.EditorAssetLibrary
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
L31 = os.path.join(SA, "list31")
MAPS = "/Game/RandomDungeon/Maps/"
AUDIO = "/Game/RandomDungeon/List31/Audio"
ROPE = "Ship's Rope"          # (list 29's, sold here, never made here)


def goods():
    return json.load(open(os.path.join(L31, "port_goods31.json"), encoding="utf-8"))


def open_map(m):
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAPS + m); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    return next(a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def save_map(g, m):
    g.modify()
    assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level(), ("984 goods: not saved", m)


def let_go():
    gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")


def items_onto(g, J, template):
    """the port's things and their recipes on one map; (words, what the map lacks for them)"""
    X = J["items"]; mine = {x["name"] for x in X}
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine]
    by = {str(i.get_editor_property("name")): i for i in its}
    likes = {x["like"] for x in X if x["like"]}
    for n in likes:
        if n in by: template.setdefault(n, by[n].export_text())
    for i in its: template.setdefault("kind " + str(i.get_editor_property("kind")), i.export_text())
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    added, borrowed, missing = [], 0, []
    for x in X:
        kind = getattr(unreal.RDItemKind, x["kind"])
        txt = template.get(x["like"]) or template.get("kind " + str(kind))
        assert txt, ("984 goods: nothing to copy for", x["name"], "on this map or the ones before it")
        d = unreal.RDItemDef(); d.import_text(txt)
        d.set_editor_property("name", x["name"]); d.set_editor_property("kind", kind); d.set_editor_property("looks", x["looks"])
        d.set_editor_property("amount", float(x.get("amount", 0))); d.set_editor_property("seconds", float(x.get("seconds", 0)))
        d.set_editor_property("weight", 0.0); d.set_editor_property("tiers", []); d.set_editor_property("found_max", 1)
        if x["kind"] == "REPAIR": d.set_editor_property("armour_type", x.get("repairs", ""))
        if x.get("ring_kind"): d.set_editor_property("ring_kind", getattr(unreal.RDRingKind, x["ring_kind"]))
        b = x.get("buff") or ["None", 0, 0]
        d.set_editor_property("buff_kind", unreal.Name(b[0])); d.set_editor_property("buff_amount", float(b[1])); d.set_editor_property("buff_seconds", float(b[2]))
        if x["icon"] in art: d.set_editor_property("icon", unreal.Name(x["icon"]))
        else: borrowed += 1          # (its like's picture until part_goods_icons brings its own)
        added.append(d)
    g.set_editor_property("items", its + added)
    have = set(by) | mine
    recs = [r for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) not in mine]
    made = 0
    for x in X:
        if not x.get("recipe"): continue
        station, parts = x["recipe"]; ps = []; lacks = []
        for label, any_of, n in parts:
            ok = [a for a in any_of if a in have]
            if not ok: lacks.append(label); continue
            p = unreal.RDRecipePart(); p.set_editor_property("label", label); p.set_editor_property("any_of", [unreal.Name(a) for a in ok]); p.set_editor_property("count", int(n)); ps.append(p)
        if lacks: missing.append(f"{x['name']}'s recipe (no {', '.join(lacks)})"); continue
        r = unreal.RDRecipe(); r.set_editor_property("item", unreal.Name(x["name"])); r.set_editor_property("station", unreal.Name(station) if station else unreal.Name("None")); r.set_editor_property("tier", 0)
        r.set_editor_property("parts", ps); recs.append(r); made += 1
    g.set_editor_property("recipes", recs)
    # (the charms' good and cost, beside the caves')
    ch = g.get_editor_property("charms16")
    for x in X:
        c = x.get("charm")
        if not c: continue
        e = unreal.RDCharm16(); e.set_editor_property("good", unreal.Name(c["good"])); e.set_editor_property("good_amount", float(c["good_amount"]))
        e.set_editor_property("cost", unreal.Name(c.get("cost", "None"))); e.set_editor_property("cost_amount", float(c.get("cost_amount", 0))); e.set_editor_property("lift_price", int(c.get("lift", 0)))
        ch[unreal.Name(x["name"])] = e
    g.set_editor_property("charms16", ch)
    g.set_editor_property("port_items31", [unreal.Name(n) for n in sorted(mine)])
    if ROPE not in have: missing.append(f"{ROPE} (978 placeloot)")
    return f"{len(added)} things ({borrowed} with their like's picture), {made} recipes, {sum(1 for x in X if x.get('charm'))} charms", missing


def tables_onto(g, J):
    """the stands, the prices, the cough's and the logs' numbers"""
    lines = [f"{s['town']}|{int(s['trade'])}|{s['how']}|{int(s['a_day'])}|{';'.join(s['sells'])}" for s in J["stands"]]
    g.set_editor_property("port_stands31", lines)
    g.set_editor_property("port_prices31", [f"{n}|{int(p)}" for n, p in J["prices"].items()])
    c = J["cough"]
    g.set_editor_property("cough_stay_seconds31", float(c["stay_seconds"])); g.set_editor_property("cough_clear_seconds31", float(c["clear_seconds"]))
    g.set_editor_property("cough_every31", unreal.Vector2D(float(c["every"][0]), float(c["every"][1]))); g.set_editor_property("cough_hear_m31", float(c["hear_m"]))
    g.set_editor_property("cough_slow31", float(c["slower"])); g.set_editor_property("cough_fog_min31", float(c["fog_min"]))
    l = J["log"]
    g.set_editor_property("ship_log_item31", unreal.Name(l["item"])); g.set_editor_property("ship_log_kind31", unreal.Name(l["kind"])); g.set_editor_property("ship_log_town31", l["town"])
    g.set_editor_property("ship_log_km31", float(l["km"])); g.set_editor_property("ship_log_ships31", list(l["ships"]))
    return f"{len(lines)} stands, {len(J['prices'])} prices", lines


def cough_sounds(out):
    """the cough's sound sets, imported once: {key: set}; {} when it is not converted (978 peaks_gust_import's way)"""
    S = json.load(open(os.path.join(L31, "cough31_sounds.json"), encoding="utf-8")); aud = os.path.join(L31, "audio_cough31"); idx = os.path.join(aud, "index.json")
    if not os.path.exists(idx):
        out.append("goods: the cough NOT CONVERTED (rdc_sound_prep.py SourceArt/list31/cough31_sounds.json SourceArt/list31/audio_cough31 first): the cough is silent")
        return {}
    I = json.load(open(idx, encoding="utf-8")); tools = unreal.AssetToolsHelpers.get_asset_tools(); made = {}
    if not EAL.does_directory_exist(AUDIO): EAL.make_directory(AUDIO)
    for key, spec in S["sets"].items():
        waves = []
        for f in I.get(key, {}).get("files", []):
            t = unreal.AssetImportTask(); t.set_editor_property("filename", os.path.join(aud, f)); t.set_editor_property("destination_path", AUDIO)
            t.set_editor_property("destination_name", "SW_" + f[:-4]); t.set_editor_property("replace_existing", True); t.set_editor_property("automated", True)
            tools.import_asset_tasks([t])
            w = unreal.load_asset(f"{AUDIO}/SW_{f[:-4]}")
            if w: w.set_editor_property("looping", False); EAL.save_loaded_asset(w, False); waves.append(w)
        if not waves: out.append(f"goods: the set {key}: no file imported from {aud}"); continue
        s = unreal.RDSoundSet(); s.set_editor_property("sounds", waves); s.set_editor_property("volume", float(spec.get("volume", 1))); s.set_editor_property("pitch", float(spec.get("pitch", 1)))
        s.set_editor_property("pitch_variation", float(spec.get("pitch_var", 0))); s.set_editor_property("inner_radius", float(spec["inner"])); s.set_editor_property("falloff_distance", float(spec["falloff"]))
        s.set_editor_property("b2d", bool(spec.get("flat", False)))
        made[key] = s
    return made


def part_goods():
    """984 goods: every map of the game; the report's lines"""
    J = goods(); out = []; template = {}
    sets = cough_sounds(out); want = None
    for m in J["maps"]:
        if not EAL.does_asset_exist(MAPS + m): out.append(f"goods: no map {m}"); continue
        g = open_map(m)
        txt, missing = items_onto(g, J, template)
        t2, want = tables_onto(g, J)
        if sets:
            sm = g.get_editor_property("sounds")
            for k, s in sets.items(): sm[unreal.Name(k)] = s
            g.set_editor_property("sounds", sm)
        if m == "brokenspire": assert not missing, ("984 goods: brokenspire lacks", missing)
        save_map(g, m); g = None; let_go()
        out.append(f"goods {m}: {txt}; {t2}" + ("; the cough's sound" if sets else "") + (f"; NOT there: {', '.join(missing)}" if missing else ""))
    # (read back from the saved level)
    g = open_map("brokenspire"); names = {x["name"] for x in J["items"]}
    by = {str(i.get_editor_property("name")): i for i in g.get_editor_property("items")}
    bad = [n for n in names | {ROPE} if n not in by]
    bad += [f"{x['name']}: weight or amount" for x in J["items"] if x["name"] in by and (by[x["name"]].get_editor_property("weight") != 0.0 or abs(by[x["name"]].get_editor_property("amount") - float(x.get("amount", 0))) > 1e-4)]
    bad += [f"{x['name']}: no charm" for x in J["items"] if x.get("charm") and x["name"] not in {str(k) for k in g.get_editor_property("charms16").keys()}]
    if [str(l) for l in g.get_editor_property("port_stands31")] != want: bad.append("the stands' lines")
    if {str(n) for n in g.get_editor_property("port_items31")} != names: bad.append("PortItems31")
    by = None; g = None; let_go()
    assert not bad, ("984 goods: read back other than written", bad)
    out.append(f"goods read back on brokenspire: {len(names)} things, {len(want)} stands, all there")
    return out


def part_goods_icons(folder):
    """984 goods icons=<dir>: the pictures rdm4_ui_cut.py --export wrote there, on every map; those not in the folder NOT DONE"""
    assert os.path.isdir(folder), ("984 goods icons=: no folder", folder)
    J = goods(); keys = {x["name"]: x["icon"] for x in J["items"]}; out = []; tex = {}
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for n in sorted(set(keys.values())):
        f = os.path.join(folder, f"{n}.png")
        if not os.path.exists(f): continue
        t = unreal.AssetImportTask(); t.set_editor_property("filename", f); t.set_editor_property("destination_path", "/Game/RandomDungeon/UI")
        t.set_editor_property("destination_name", f"T_RDM4_{n}"); t.set_editor_property("replace_existing", True); t.set_editor_property("automated", True); t.set_editor_property("save", False)
        tools.import_asset_tasks([t])
        x = unreal.load_asset(f"/Game/RandomDungeon/UI/T_RDM4_{n}")
        x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON); x.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        x.set_editor_property("never_stream", True); x.set_editor_property("srgb", True)
        EAL.save_loaded_asset(x, False); tex[n] = x
    for m in J["maps"]:
        if not EAL.does_asset_exist(MAPS + m): continue
        g = open_map(m); ua = g.get_editor_property("ui_art")
        for n, t in tex.items():
            a = unreal.RDUIArt(); a.set_editor_property("texture", t); a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1))
            ua[unreal.Name(n)] = a
        g.set_editor_property("ui_art", ua)
        its = list(g.get_editor_property("items")); k_ = 0
        for i in its:
            k = keys.get(str(i.get_editor_property("name")))
            if k in tex: i.set_editor_property("icon", unreal.Name(k)); k_ += 1
        g.set_editor_property("items", its); save_map(g, m)
        g = None; ua = None; its = None; let_go()
        out.append(f"goods_icons {m}: {len(tex)} pictures, {k_} things given theirs")
    left = sorted(n for n, k in keys.items() if k not in tex)
    out.append("goods_icons: " + (f"NOT DONE for {len(left)}: {', '.join(left)}" if left else f"all {len(keys)} pictures"))
    return out
