"""985 regions: the list of 2026-12-25, PR 17: the dinosaur steppes' and the wasteland's own music (SourceArt/list32/music32.json, converted first by
rdc_sound_prep.py SourceArt/list32/music32.json SourceArt/list32/audio_music32), encounters and contracts' beasts (regions32.json) on brokenspire. Run it after 920 events, 939,
985 things, wastefoes, dinofoes and waste (whose traders are among the travellers). `=nosound` leaves the music as it is."""
import unreal
import foes32_ue as F


def run(P, level, nosound=""):
    J = F.jread("regions32.json"); les, g = level("brokenspire"); names = lambda prop, f="name": {str(x.get_editor_property(f)) for x in g.get_editor_property(prop)}; items, folk, mons = names("items"), names("townsfolk"), names("monsters")
    mine = {e["name"] for e in J["events"]}; kinds = [k for k in g.get_editor_property("wild_poi_kinds") if str(k.get_editor_property("name")) not in mine]
    for e in J["events"]:
        assert e["folk"] in folk, ("no townsfolk", e["folk"]); assert all(x.split("|")[0] in items for x in e["gift"].split(";")), (e["name"], "no item", e["gift"]); k = unreal.RDWildPoiKind()
        for f, v in (("name", unreal.Name(e["name"])), ("title", e["title"]), ("biomes", e["biomes"]), ("weight", float(e["weight"])), ("roaming", True), ("text", e["text"]), ("folk", e["folk"]), ("gift", e["gift"])): k.set_editor_property(f, v)
        kinds.append(k)
    g.set_editor_property("wild_poi_kinds", kinds); own = {b["name"] for b in J["beasts"]}; lines = [str(l) for l in g.get_editor_property("contracts15") if str(l).split("|")[0] not in own]; assert lines, "run 939 first"; old = len(lines)
    for b in J["beasts"]:
        assert b["kind"] in mons, ("no monster", b["kind"]); w = [b["name"], b["kind"], f"{b['hp']:g}", str(int(b["tier_up"])), b["weakness"], b["offer"], "~".join(b["signs"]), "~".join(b["biomes"])]
        assert len(b["signs"]) == 3 and all("|" not in x and "~" not in x for x in [b["weakness"], b["offer"]] + b["signs"]), b["name"]; lines.append("|".join(w))
    g.set_editor_property("contracts15", lines); made = {} if nosound else F.sounds(g, "music32.json", "audio_music32"); g.modify(); assert les.save_current_level()
    P(f"regions: {len(J['events'])} encounters, {len(J['beasts'])} beasts after {old}, {len(made)} sets of music")