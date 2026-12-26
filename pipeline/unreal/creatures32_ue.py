"""creatures32_ue: 985 wastefoes and dinofoes[=again] (the list of 2026-12-25, PRs 7 and 10): the kinds of SourceArt/list32/<game json> on brokenspire: a kind made in
Blender ("record": its measures' file, "model": its name there; its FBX and pictures in SourceArt/list32) or one of a pack's bodies with a pack's clips ("mesh",
"pack_clips"); its row of the monsters' table; the groups the wilds lay (HerdKinds32); the voices (rdc_sound_prep.py SourceArt/list32/foes32_sounds.json
SourceArt/list32/audio_foes32 first). Its measures as the game has them go to SourceArt/list32/<game json's name>_measured.json"""
import json, os
import unreal
import foes32_ue as F

eal = unreal.EditorAssetLibrary


def body(e, again):
    """(the mesh, its clips, their measures) of a kind made in Blender; its looks (more than one painted hide) as {look: [materials]}"""
    J = F.jread(e["record"]); v = J[e["model"]]; k = e.get("folder", e["model"]); dst = f"{F.ROOT}/Foes/{k}"; C = v["clips"]
    mesh, seqs = F.skinned(os.path.join(F.ART, v["fbx"]), dst, k, {n: float(c["seconds"]) for n, c in C.items()}, again)
    looks = e.get("looks") or [None]; base = os.path.basename(v["maps"][0]).rsplit("_", 1)[0]; src = os.path.join(F.ART, os.path.dirname(v["maps"][0])); mats = {}
    for l in looks:
        px = base if l is None else e["map"].format(look=l); mats[l] = F.material(px[2:] if px.startswith("T_") else px, dst, src, px, cut=bool(e.get("cut")), again=again, **e.get("mat", {}))
    F.dress(mesh, lambda slot: mats[looks[0]])
    R = {"walk": C["Walk"]["ground_speed_cm_s"], "hits": {n: c["hit_s"] for n, c in C.items() if c.get("hit_s") is not None}, "reach": {n: c.get("reach_cm") for n, c in C.items() if c.get("reach_cm")}, "low": 0.0, "height": v["box_cm"][1][2] * float(e.get("scale", 1.0))}
    if "Run" in C: R["run"] = C["Run"]["ground_speed_cm_s"]
    return mesh, seqs, R, mats


def run(P, level, js, again=""):
    again = again == "again"; J = F.jread(js); out = []
    for e in J["kinds"]:          # (the imports first, the level let go: they are big)
        if e.get("record"): body(e, again)
    F.obj_gc(); les, g = level("brokenspire"); snd = F.sounds(g, "foes32_sounds.json", "audio_foes32", {e["sound"] for e in J["kinds"]}); P(f"{len(snd)} sound sets"); have = {str(k).split(".")[1] for k in g.get_editor_property("sounds").keys() if str(k).startswith("Monster.")}; defs = []
    for e in J["kinds"]:
        if e.get("record"): mesh, seqs, R, mats = body(e, False); share = 1.0
        else: mesh, seqs, R, share = F.pack_body(e); mats = {None: None}
        assert e["sound"] in have, (e["name"], "no voice", e["sound"]); q = e.get("shot")
        if q and not q.get("theme"): q["theme"] = "Bullet"
        for l in (e.get("looks") or [None]):
            x = dict(e, name=e["name"] + (f"_{l}" if l else "")); d = F.monster(x, mesh, seqs, R); d.set_editor_property("mesh_yaw", float(e.get("mesh_yaw", 0.0 if e.get("record") else -90.0)))
            if not e.get("record"): d.set_editor_property("mesh_z", -float(e["half_height"]) - R["low"])
            if l and l != e["looks"][0]: d.set_editor_property("materials", [mats[l]] * len(mesh.get_editor_property("materials")))
            defs.append(d); out.append({"name": x["name"], "height_cm": round(R["height"], 1), "walk_cm_s": round(d.get_editor_property("walk_speed"), 1), "run_cm_s": round(d.get_editor_property("run_speed"), 1), "hits_s": [round(h, 3) for h in d.get_editor_property("hit_times")], "bones_shared": round(share, 3)})
    P(f"{js}: monsters (replaced, new) {F.upsert(g, 'monsters', defs, 'name')}"); names = {str(d.get_editor_property("name")) for d in g.get_editor_property("monsters")}
    items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; hs = []; gone = set()
    for h in J["herds"]:
        assert set(h["defs"]) <= names, (h["id"], set(h["defs"]) - names); gone |= {l for l in h.get("loot", []) if l.split("|")[0] not in items}; hs.append(F.herd({**h, "loot": [l for l in h.get("loot", []) if l.split("|")[0] in items]}))
    if gone: P(f"loot not on the level: {sorted(gone)}")
    P(f"groups (replaced, new) {F.upsert(g, 'herd_kinds32', hs, 'id')}"); g.modify(); assert les.save_current_level()
    json.dump({"_doc": f"985's measures of the kinds of {js}, as the game has them", "kinds": out}, open(os.path.join(F.ART, js[:-5].replace("_game", "") + "_measured.json"), "w", encoding="utf-8", newline="\n"), indent=1)