"""986 folk: the people of the wasteland's big camps and its villages (the list of 2026-12-26, PRs 6 and 7; docs/improvements33_plan.md), SourceArt/list33/waste33.json:
townsfolk of the town Wild.Waste33 on brokenspire, each a copy of one of Heaven's kiosk keepers (their body, clothes and hair) with a villager's clips for the kinds of work the
keeper has none of, the three guards with the town guards' blows and a raider's rusted axe in the hand; their lines and those of the three on a village's square. Run it after
985 survivors,waste and 961 vendors, and again after a stage that writes brokenspire's townsfolk anew."""
import json, os
import unreal

J33 = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list33", "waste33.json"))


def run(P, level):
    J = json.load(open(J33, encoding="utf-8")); les, g = level("brokenspire"); tf = list(g.get_editor_property("townsfolk")); by = {str(t.get_editor_property("name")): t for t in tf}; new = []; town = J["town"]
    mon = next((m for m in g.get_editor_property("monsters") if str(m.get_editor_property("name")).startswith(J["guard_weapon"])), None); assert mon and mon.get_editor_property("weapon_mesh"), ("no", J["guard_weapon"], "(985 survivors)")
    skel = lambda t: t.get_editor_property("mesh").get_editor_property("skeleton")
    # (the clips of those the villages have: every kind of work a body on the same skeleton does)
    have = {}
    for t in tf:
        if str(t.get_editor_property("town")) == town or not t.get_editor_property("mesh"): continue
        d = have.setdefault(skel(t).get_path_name(), {})
        for k, v in t.get_editor_property("work_clips").items():
            if v: d.setdefault(str(k), v)
    short = {}
    for e in J["folk"]:
        like = by.get(e["like"]); assert like, ("no townsfolk", e["like"], "(961 vendors)"); d = unreal.RDTownsfolkDef(); d.import_text(like.export_text()); S = d.set_editor_property; guard = e["role"] == "Militia"
        S("name", e["name"]); S("town", town); S("title", e["title"]); S("calling", "of the wasteland"); S("count", 0); S("topics", [])
        S("lines", J["camp_guards"] if guard else J["lines"]["villager" if "Man" in e["name"] else "villagewoman"])
        base = by.get(J["guard_like"]) if guard else None; w = d.get_editor_property("work_clips"); own = {str(k) for k, v in w.items() if v}
        for k, v in have.get(skel(like).get_path_name(), {}).items():
            if k not in own: w[unreal.Name(k)] = v
        if guard:
            assert base, J["guard_like"]; S("role", base.get_editor_property("role"))
            if skel(base) == skel(like):
                for k, v in base.get_editor_property("work_clips").items():
                    if v: w[k] = v
            # (the blows are the generator's, one list for every guard: town_guard_strikes, 918 guards; a body on another Manny plays them by its compatible skeletons)
            S("guard_weapon", mon.get_editor_property("weapon_mesh")); S("guard_grip", mon.get_editor_property("weapon_grip"))
        S("work_clips", w); new.append(d); miss = [k for k in ("Sleep", "Die", "Hit", "Run") if k not in {str(x) for x, v in w.items() if v}]
        if miss: short[e["name"]] = miss
    names = {e["name"] for e in J["folk"]}; g.set_editor_property("townsfolk", [t for t in tf if str(t.get_editor_property("name")) not in names] + new)
    g.set_editor_property("waste_lines33", [f"{r}|{l}" for r, L in J["lines"].items() for l in L]); g.set_editor_property("waste_keeper_lines33", [f"{i}|{l}" for i, L in enumerate(J["keepers"]) for l in L]); g.modify(); assert les.save_current_level(), "save"
    P(f"folk: {len(new)} of the wasteland, clips {sorted({str(k) for d in new for k, v in d.get_editor_property('work_clips').items() if v})}" + (f"; WITHOUT {short}" if short else ""))