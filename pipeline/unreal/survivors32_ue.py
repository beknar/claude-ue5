"""survivors32_ue: 985 survivors[=again] (the list of 2026-12-25, PR 11): the wasteland's survivors in arms on brokenspire, from SourceArt/list32/raiders_game.json:
the rusty arms of rustarms32.py (one material), each kind's bodies (a table row a body: <name>_<n>), the mannequin's own gun clips or the town guards' strikes, the arm in
its right hand: the grip worked out from the hold clip's own pose (a gun along the body's front in the fist's middle, a haft along the fist's axis), its gun (FRDGun32);
their groups; their voices and guns' sounds (rdc_sound_prep.py SourceArt/list32/raiders32_sounds.json SourceArt/list32/audio_raiders32 first). The holds as measured go to
SourceArt/list32/raiders_measured.json"""
import json, os
import unreal
import foes32_ue as F

ML = unreal.MathLibrary; APE = F.APE; WORLD = F.WORLD


def grip(clip, arm, gun):
    """(the arm's transform in hand_r's frame, what the hold is: the left palm's distance from the arm's own left-hand point, the arm's way) at the clip's first frame"""
    p = APE.get_anim_pose_at_time(clip, 0.0, unreal.AnimPoseEvaluationOptions()); at = lambda b: APE.get_bone_pose(p, b, WORLD).translation; hand = APE.get_bone_pose(p, "hand_r", WORLD)
    def palm(s): q = [at(f"{f}_{i}_{s}") for f in ("middle", "ring", "index") for i in ("01", "02", "03")]; return unreal.Vector(sum(v.x for v in q) / 9, sum(v.y for v in q) / 9, sum(v.z for v in q) / 9)
    c = palm("r")
    if gun: x, z = unreal.Vector(0, 1, 0), unreal.Vector(0, 0, 1)          # (the mannequin looks along +Y)
    else: x = at("index_01_r") - at("pinky_01_r"); z = at("middle_01_r") - hand.translation; x = x.normal(); z = (z - x * z.dot(x)).normal()
    w = unreal.Transform(location=c, rotation=ML.make_rot_from_xz(x, z), scale=unreal.Vector(1, 1, 1)); g = ML.make_relative_transform(w, hand); l = arm.get("left_hand_cm"); y = z.cross(x)
    miss = (palm("l") - (c + x * l[0] + y * -l[1] + z * l[2])).length() if l else None
    return g, {"left_palm_off_cm": round(miss, 1) if miss is not None else None, "left_palm_from_grip_cm": [round((palm("l") - c).dot(a), 1) for a in (x, y, z)], "way": [round(v, 2) for v in (x.x, x.y, x.z)]}


def run(P, level, again=""):
    again = again == "again"; J = F.jread("raiders_game.json"); A = F.jread("rustarms32.json"); dst = f"{F.ROOT}/Foes/RustArms"; tex = os.path.join(F.ART, "tex", "foes"); out = []
    mi = F.material("RustArms", dst, tex, "T_Rust_Arms", again=again); arms = {}
    for n, v in A.items():
        if n == "_": continue
        m = F.static(os.path.join(F.ART, v["fbx"]), dst, os.path.basename(v["fbx"])[:-4], again, solid=False); F.dress(m, lambda slot: mi); arms[n] = m
    les, g = level("brokenspire"); snd = F.sounds(g, "raiders32_sounds.json", "audio_raiders32"); P(f"{len(arms)} rusty arms, {len(snd)} sound sets"); defs = []; by = {}
    for e in J["kinds"]:
        S = J["clip_sets"][e["set"]]; arm = A[e["arm"]]
        for i, b in enumerate(e["bodies"]):
            x = dict(e, name=f"{e['name']}_{i + 1}", mesh=J["bodies"][b]["mesh"], sound=J["bodies"][b]["voice"], pack_clips=S["pack_clips"], clips=S["clips"])
            mesh, seqs, R, share = F.pack_body(x); q = x.get("shot"); x["half_height"] = round(min(R["height"], 190) / 2, 1)
            d = F.monster(x, mesh, seqs, R); d.set_editor_property("mesh_yaw", -90.0); d.set_editor_property("mesh_z", -x["half_height"] - R["low"]); gr, hold = grip(seqs[S["hold"]], arm, bool(q))
            d.set_editor_property("weapon_mesh", arms[e["arm"]]); d.set_editor_property("weapon_bone", "hand_r"); d.set_editor_property("weapon_grip", gr)
            if q:
                G = unreal.RDGun32(); m = arm["muzzle_cm"]; s = G.set_editor_property; s("muzzle", unreal.Vector(m[0], -m[1], m[2]))          # (Blender's y is Unreal's -y)
                for k in ("spread", "reload", "keep"): s(k, float(q[k]))
                for k in ("pellets", "magazine"): s(k, int(q.get(k, 1)))
                s("cover", True); s("shot_sound", "Gun." + e["arm"]); s("reload_sound", "Gun.Reload"); s("reload_clip", seqs["reload"]); d.set_editor_property("gun32", G)
            defs.append(d); by.setdefault(e["name"], []).append(x["name"])
            out.append({"name": x["name"], "height_cm": round(R["height"], 1), "walk_cm_s": round(d.get_editor_property("walk_speed"), 1), "run_cm_s": round(d.get_editor_property("run_speed"), 1), "bones_shared": round(share, 3), "clips_s": {k: round(a.get_play_length(), 2) for k, a in seqs.items()}, "hold": hold})
    P(f"survivors (replaced, new) {F.upsert(g, 'monsters', defs, 'name')}"); items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; hs = []
    for h in J["herds"]:
        ds = [n for k in h["defs"] for n in by[k]]; sh = [w / len(by[k]) for k, w in zip(h["defs"], h["shares"]) for _ in by[k]]; hs.append(F.herd({**h, "defs": ds, "shares": sh, "loot": [l for l in h.get("loot", []) if l.split("|")[0] in items]}))
    P(f"bands (replaced, new) {F.upsert(g, 'herd_kinds32', hs, 'id')}"); g.modify(); assert les.save_current_level()
    json.dump({"_doc": "985 survivors' measures, as the game has them", "kinds": out}, open(os.path.join(F.ART, "raiders_measured.json"), "w", encoding="utf-8", newline="\n"), indent=1)