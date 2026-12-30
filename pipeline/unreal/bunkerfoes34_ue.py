"""988 foes: who lives in the bunkers (the list of 2026-12-28, docs/improvements34_plan.md, PR 12; RD/RDBunkerFoes34.cpp) on the level `bunkers`, from
SourceArt/list34/bunker_foes34.json. First pipeline/blender_numpy/bunkerfoes34.py (its folder is this part's argument: kits/, tex/), and
rdc_sound_prep.py SourceArt/list34/bunker_foes34_sounds.json SourceArt/list34/audio_bunkerfoes34. Run it after `988 level` (which writes the level's monsters
and its lines of kinds anew), then 979 types,resist, then 869.
- the eight kinds imported: the mesh, its clips (checked against Blender's lengths), its material from its own pictures; under /Game/RandomDungeon/Bunker34/Foes
- each one's line of the monsters' table: the clips' own ground speeds, each blow's moment and reach, a shot's release, all from bunkerfoes34.json; what else it
  does (FRDFoe34): its muzzle in its bone's frame and the axis a sentry's swivel turns about, both MEASURED on the imported skeleton
- the voices; the lines of kinds by the game's tier for a bunker's first and second tier, and its bosses. Every kind a line names is on the level, or it stops
again: the meshes, clips and pictures imported over what is there"""
import json, os
import unreal
import foes32_ue as F

ROOT = "/Game/RandomDungeon/Bunker34"; FOES = ROOT + "/Foes"
ML = unreal.MathLibrary; nm = unreal.Name


def comp(p): return unreal.Vector(float(p[0]), -float(p[1]), float(p[2]))          # (Blender's front +X, left +Y, in Unreal)


def measure(e, mesh, seqs, R):
    """the muzzle in its bone's frame and the turned bone's axis; the skeleton stands as Blender built it, or it stops"""
    n = e["name"]; q = e.get("foe34", {}); ref = F.APE.get_reference_pose(mesh.get_editor_property("skeleton")); out = {}; worst = (0.0, "")
    names = {str(b) for b in F.APE.get_bone_names(ref)}
    for b, at in R["bones"].items():
        assert b in names, (n, "the import has no bone", b); d = (F.APE.get_bone_pose(ref, nm(b), F.WORLD).translation - comp(at)).length(); worst = max(worst, (round(d, 2), b))
    assert worst[0] < 2.0, (n, "its bones are not where Blender put them", worst); out["bones_off_cm"] = worst
    if q.get("muzzle_bone"):
        c = R["clips"][e["shot"]["clip"]]; b = q["muzzle_bone"]; assert c["muzzle_bone"] == b, (n, "the record's muzzle is on", c["muzzle_bone"]); s = seqs[e["shot"]["clip"]]
        t = F.APE.get_bone_pose(F.APE.get_anim_pose_at_time(s, c["release_s"] * s.get_play_length() / c["seconds"], unreal.AnimPoseEvaluationOptions()), nm(b), F.WORLD)
        out["muzzle"] = ML.inverse_transform_location(t, comp(c["muzzle_cm"])); assert out["muzzle"].length() < 200, (n, "its muzzle is far off its bone", out["muzzle"])
    if q.get("turn_bone"):
        t = F.APE.get_bone_pose(ref, nm(q["turn_parent"]), F.WORLD); out["axis"] = ML.inverse_transform_direction(t, unreal.Vector(0, 0, 1))
    return out


def foe34(e, M):
    q = e.get("foe34", {}); x = unreal.RDFoe34(); S = x.set_editor_property
    for k, p in (("burst_cm", "burst_cm"), ("burst_after", "burst_after"), ("burst_share", "burst_share"), ("burst_scale", "burst_fx_scale"), ("shield_stop", "shield_stop"), ("shield_arc", "shield_arc"), ("spark_scale", "spark_scale"), ("shot_gap", "shot_gap"), ("flinch_gap", "flinch_gap")):
        if k in q: S(p, float(q[k]))
    for k in ("shield_down", "shots", "knock"):
        if k in q: S(k, int(q[k]))
    for k in ("machine", "fixed"): S(k, bool(q.get(k, False)))
    if q.get("burst_type"): S("burst_type", F.dmg(q["burst_type"]))
    if q.get("burst_fx"): S("burst_fx", F.need(q["burst_fx"]))
    if q.get("spark"): S("spark_fx", F.need(q["spark"]))
    if q.get("turn_bone"): S("turn_bone", nm(q["turn_bone"])); S("turn_axis", M["axis"])
    if q.get("muzzle_bone"): S("muzzle_bone", nm(q["muzzle_bone"])); S("muzzle", M["muzzle"])
    if q.get("shots", 1) > 1: S("shot_sound", nm(f"Monster.{e['sound']}.Shot"))
    known = {"burst_cm", "burst_after", "burst_share", "burst_scale", "burst_type", "burst_fx", "shield_stop", "shield_arc", "shield_down", "spark", "spark_scale", "shot_gap", "shots", "flinch_gap", "knock", "machine", "fixed", "turn_bone", "turn_parent", "muzzle_bone"}
    assert set(q) <= known, (e["name"], "what is", set(q) - known); return x


def lines(gen, J, P):
    """the lines of kinds and the bosses; every kind they name is there and is given a weight if it has none (988 level's rule)"""
    ms = list(gen.get_editor_property("monsters")); at = {str(m.get_editor_property("name")): i for i, m in enumerate(ms)}; woken = []
    for l in J["kinds_first"] + J["kinds_deep"]:
        for k in l.split("|")[2].split(","):
            hit = [a for a in at if (a.startswith(k[:-1]) if k.endswith("*") else a == k)]; assert hit, ("no such kind on the level", k, l)
            for a in hit:
                m = ms[at[a]]
                if m.get_editor_property("weight") <= 0: m.set_editor_property("weight", 1.0); ms[at[a]] = m; woken.append(a)
    for l in J["bosses"]: q = l.split("|"); assert len(q) == 7 and q[2] in at, ("a boss of no kind", l)
    for prop in ("kinds_first", "kinds_deep", "bosses"):
        for t in range(1, 31): assert sum(int(l.split("|")[0]) <= t <= int(l.split("|")[1]) for l in J[prop]) == 1, (prop, "tier", t, "has no line, or two")
    gen.set_editor_property("monsters", ms); gen.set_editor_property("bunker_kind_lines34", J["kinds_first"]); gen.set_editor_property("bunker_deep_lines34", J["kinds_deep"]); gen.set_editor_property("bunker_boss_lines34", J["bosses"])
    P(f"lines: {len(J['kinds_first'])} for the first tier, {len(J['kinds_deep'])} for the second, {len(J['bosses'])} bosses; given a weight {woken}")


def run(P, K, folder, again):
    assert folder and os.path.isdir(os.path.join(folder, "kits")) and os.path.isdir(os.path.join(folder, "tex")), "988 foes=<the folder bunkerfoes34.py wrote: kits, tex>"
    J = json.load(open(os.path.join(K.SA, "bunker_foes34.json"), encoding="utf-8")); REC = json.load(open(os.path.join(K.SA, "bunkerfoes34.json"), encoding="utf-8")); made = {}; wrote = {}
    # ---- the kits first: an import over what is there opens another level
    for e in J["kinds"]:
        n = e["model"]; R = REC[n]; dest = f"{FOES}/{n}"
        mesh, seqs = F.skinned(os.path.join(folder, "kits", f"SK_Bunker_{n}.fbx"), dest, "Bunker_" + n, {k: c["seconds"] for k, c in R["clips"].items()}, again)
        glow = {} if e.get("glow") is None else {"Glow": float(e["glow"])}; mi = F.material("Bunker_" + n, dest, os.path.join(folder, "tex"), "T_Bunker_" + n, again=again, **glow); F.dress(mesh, lambda s: mi if s == f"M_Bunker_{n}" else None)
        made[n] = (mesh, seqs); P(f"{n}: {len(seqs)} clips, {R['triangles']} triangles")
    if not K.les.load_level(K.DST): raise AssertionError(("not loaded", K.DST))
    gen = K.gen_of_open(); assert gen.get_editor_property("bunker34"), "988 level first"
    was = (F.ART, F.ROOT)
    try:
        F.ART, F.ROOT = K.SA, ROOT; s = F.sounds(gen, "bunker_foes34_sounds.json", "audio_bunkerfoes34"); P(f"{len(s)} sound sets")
    finally: F.ART, F.ROOT = was
    defs = []
    for e in J["kinds"]:
        n = e["model"]; R = REC[n]; C = R["clips"]; mesh, seqs = made[n]; c = e["clips"]; e = dict(e)
        used = {x for v in c.values() for x in (v if isinstance(v, list) else [v])}; assert used <= set(seqs), (n, "no clip", used - set(seqs))
        speed = {"walk": C[c["walk"]].get("ground_speed_cm_s") or 60.0, "hits": {a: C[a].get("hit_s", C[a].get("release_s", 0.3)) for a in c["attacks"]}}
        if c.get("run"): speed["run"] = C[c["run"]]["ground_speed_cm_s"]
        # (the reach is a blow's own, from its middle, in the record: less its radius, and 25 cm of her own body)
        if "reach" not in e: e["reach"] = max(50.0, min(C[a]["reach_cm"] for a in c["attacks"]) - e["radius"] + 25.0)
        if e.get("shot"): e["shot"] = dict(e["shot"], release=C[e["shot"]["clip"]]["release_s"] / C[e["shot"]["clip"]]["seconds"])
        if e.get("attack_arcs") and "attack_yaws" not in e: e["attack_yaws"] = [0.0] * len(e["attack_arcs"])          # (F.monster takes the arcs with the ways only)
        assert len(e.get("attack_arcs", c["attacks"])) == len(c["attacks"]), (n, "an arc a blow")
        M = measure(e, mesh, seqs, R); d = F.monster(e, mesh, seqs, speed); d.set_editor_property("weight", 1.0); d.set_editor_property("foe34", foe34(e, M)); defs.append(d)
        v = lambda x: [round(x.x, 2), round(x.y, 2), round(x.z, 2)]
        wrote[e["name"]] = {"reach": round(e["reach"], 1), "walk_cm_s": speed["walk"], "run_cm_s": speed.get("run"), "hits_s": speed["hits"], "release_share": round(e["shot"]["release"], 3) if e.get("shot") else None, "bones_off_cm": M["bones_off_cm"], **{k: v(M[k]) for k in ("muzzle", "axis") if k in M}}
    P(f"monsters (replaced, new) {F.upsert(gen, 'monsters', defs, 'name')}"); lines(gen, J, P)
    back = {str(m.get_editor_property("name")): m for m in gen.get_editor_property("monsters")}
    for e in J["kinds"]:
        m = back[e["name"]]; q = m.get_editor_property("foe34"); assert m.get_editor_property("mesh") and m.get_editor_property("death") and m.get_editor_property("weight") > 0 and q.get_editor_property("shots") == e.get("foe34", {}).get("shots", 1), e["name"]
    gen.modify(); assert K.les.save_current_level()
    json.dump({"_doc": "Written by 988 foes: what it took from the record and measured on the imported skeletons (cm, seconds; the muzzle in its bone's frame, the axis in the turned bone's parent's).", "kinds": wrote}, open(os.path.join(K.SA, "bunker_foes34_measured.json"), "w", encoding="utf-8", newline="\n"), indent=1)
    P(f"the bunkers' own {sorted(wrote)}")
