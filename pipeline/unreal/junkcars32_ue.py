"""junkcars32_ue: 985 junkcars[=again] (the list of 2026-12-25, PR 12): the junk vehicles on brokenspire. Their models from blender_numpy/junkcars32.py (SourceArt/
list32/kits/cars, its measures junkcars32.json) and their painted steel (tex/cars/maps) under /Game/RandomDungeon/List32/Cars; each one's row of the monsters' table
and its FRDCarKind32 (its wheels, boxes, seats, gun as measured; how it drives and fights from junkcars32_game.json); its crew sat on their cushions by the driving
clip's own pelvis; the convoys' HerdKinds32; the sounds (rdc_sound_prep.py SourceArt/list32/cars32_sounds.json SourceArt/list32/audio_cars32 first). Again after
951 giants or 980 monsters only if they left a kind out (they replace theirs alone); then 979 types,resist, 910, 935, 945 level, 869"""
import json, math, os, re
import unreal
import foes32_ue as F

ROOT = F.ROOT + "/Cars"; KIT = os.path.join(F.ART, "kits", "cars"); TEX = os.path.join(F.ART, "tex", "cars", "maps")
eal = unreal.EditorAssetLibrary


def pelvis(clip):
    o = unreal.AnimPoseEvaluationOptions(); p = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, 0.0, o)
    return unreal.AnimPoseExtensions.get_bone_pose(p, "pelvis", unreal.AnimPoseSpaces.WORLD).translation


def box(b):
    """an FBox marked valid (its constructor takes the corners alone)"""
    x = unreal.Box(); assert x.import_text("(Min=(X=%f,Y=%f,Z=%f),Max=(X=%f,Y=%f,Z=%f),IsValid=True)" % (*b[0], *b[1])), b; return x


def run(P, level, again=""):
    again = again == "again"; M = F.jread("junkcars32.json"); J = F.jread("junkcars32_game.json"); mis = {}
    def mi(slot):
        if slot not in mis:
            assert slot.startswith("J32_"), slot
            mis[slot] = F.material(slot, ROOT, TEX, slot, cut="cloth" in slot, again=again)
        return mis[slot]
    def fx(k):
        n, s = J["fx"][k]; s0 = g.get_editor_property("house_fire29_system") if n == "HouseFire29System" else F.need(n); assert s0, (k, "no effect: 978 ash first"); return s0, float(s)
    A = {}
    for e in J["kinds"]:
        n = e["model"]; v = M[n]; dst = f"{ROOT}/{n}"; mesh, seqs = F.skinned(os.path.join(KIT, v["fbx"]), dst, "Junk" + n, v["clips_s"], again); F.dress(mesh, mi)
        st = {}
        for k, r in [("Wreck", v["wreck"])] + list(v["debris"].items()): st[k] = F.static(os.path.join(KIT, r["fbx"]), dst, r["fbx"][:-4], again); F.dress(st[k], mi)
        A[n] = (dst, {k: s.get_path_name() for k, s in seqs.items()})
        P(f"{n}: {len(mesh.get_editor_property('materials'))} materials, clips {sorted(seqs)}")
    mesh = seqs = st = None
    les, g = level("brokenspire"); made = F.sounds(g, "cars32_sounds.json", "audio_cars32"); P(f"sounds {sorted(made)}")
    clip = F.need(J["crew"]["clip"]); pv = pelvis(clip); bodies = []
    for rx in J["crew"]["bodies"]:
        d, nm = rx.rsplit("/", 1)
        for p in sorted(eal.list_assets(d, recursive=False)):
            a = p.split(".")[0]
            if re.fullmatch(nm, a.rsplit("/", 1)[1]):
                m = unreal.load_asset(a)
                if isinstance(m, unreal.SkeletalMesh): bodies.append(m)
    assert len(bodies) >= 6, len(bodies)
    # (the packs' people face +Y in their own frame: a quarter turn makes them face the vehicle's front; the pelvis over the cushion's middle)
    seat = unreal.Transform(location=unreal.Vector(-pv.y, pv.x, -pv.z + float(J["crew"]["over_cushion_cm"])), rotation=unreal.Rotator(roll=0, pitch=0, yaw=-90), scale=unreal.Vector(1, 1, 1))
    P(f"crew {len(bodies)} bodies, the clip's pelvis {pv.x:.1f} {pv.y:.1f} {pv.z:.1f}")
    items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; loot = F.loot(J["loot"], items, "the vehicles", P)
    # (who climbs out of a wreck: the survivors' own kinds, every body of them)
    out = [str(m.get_editor_property("name")) for m in g.get_editor_property("monsters")]; out = [n for n in out if any(n.startswith(w + "_") for w in J["crew"]["climbs_out"])]; assert out, "no survivors on the level: 985 survivors first"
    defs = []; cars = []
    for e in J["kinds"]:
        n = e["model"]; v = M[n]; dst, sq = A[n]; seqs = {k: unreal.load_asset(p.split(".")[0]) for k, p in sq.items()}; c = e["car"]
        mesh = next(m for m in (unreal.load_asset(p.split(".")[0]) for p in eal.list_assets(dst, recursive=False)) if isinstance(m, unreal.SkeletalMesh))
        defs.append(F.monster({**e, "shot": J["shot"], "reach": 150, "walk_speed": c["cruise"], "step": 100000}, mesh, seqs, {"walk": v["drive"]["speed_cm_s"], "hits": {}}))
        k = unreal.RDCarKind32(); S = k.set_editor_property; b0 = v["collision"][0]; body = [p - q for p, q in zip(b0["centre_cm"], b0["in_bone_cm"])]; tr = list((v["track_cm"] or {}).values()); gun = v["gun"]
        ax = sorted(w["at_cm"][0] for w in v["wheels"] if w["bone"] != "wheel_side"); bs = [[[c_ - h for c_, h in zip(b["centre_cm"], b["half_cm"])], [c_ + h for c_, h in zip(b["centre_cm"], b["half_cm"])]] for b in v["collision"]]
        # (its fixed axles' middle: a lorry's two rear axles turn as one)
        fixed = [x for x in ax if x < 0]; S("def", e["name"]); S("drive", seqs["Drive"]); S("drive_cms", v["drive"]["speed_cm_s"]); S("turn_radius", v["steer"]["turning_radius_cm"]); S("steer_deg", v["steer"]["widest_deg"])
        for a, q in (("top_speed", "top"), ("cruise_speed", "cruise"), ("accel", "accel"), ("sight_cm", "sight"), ("keep_off", "keep_off"), ("ram_share", "ram"), ("burst_gap", "gap"), ("spread", "spread"), ("boom_cm", "boom_cm")): S(a, float(c[q]))
        S("burst", int(c["burst"])); S("gun_round", bool(c["round"])); S("axle_f", max(ax)); S("axle_r", sum(fixed) / len(fixed)); S("half_track", (sum(tr) / len(tr) if tr else 84.0) / 2.0)
        S("half_length", (max(b[1][0] for b in bs) - min(b[0][0] for b in bs)) / 2.0); S("half_width", (max(b[1][1] for b in bs) - min(b[0][1] for b in bs)) / 2.0)
        S("boxes", [box(b) for b in bs]); ss = []
        for i, (sn, s) in enumerate(sorted(v["seats"].items())):
            q = unreal.RDCarSeat32(); q.set_editor_property("bone", s["bone"]); mm = []
            for m in bodies[i::2]:
                x = unreal.RDCarMan32(); x.set_editor_property("mesh", m); x.set_editor_property("clip", clip); x.set_editor_property("seat", seat); mm.append(x)
            q.set_editor_property("bodies", mm); ss.append(q)
        S("crew_defs", [unreal.Name(x) for x in out]); S("crew_share", float(J["crew"]["climb_share"])); S("seats", ss); S("gun", True); S("gun_at", F.V([a - b for a, b in zip(gun["pitch_at_cm"], body)])); S("muzzle", F.V(gun["muzzle_in_gun_pitch_cm"]))
        arc = gun["arc_deg"]; S("gun_yaw_min", float(arc["yaw"][0])); S("gun_yaw_max", float(arc["yaw"][1])); S("gun_pitch_min", float(arc["pitch"][0])); S("gun_pitch_max", float(arc["pitch"][1]))
        S("exhausts", [F.V(x["at_cm"]) for x in v["exhausts"].values()]); S("engine_at", F.V(c["engine"]))
        for f in J["fx"]: s, sc = fx(f); S(f + "_fx", s); S(f + "_scale", sc)
        S("wreck", F.need(f"{dst}/{v['wreck']['fbx'][:-4]}")); S("debris", [F.need(f"{dst}/{r['fbx'][:-4]}") for r in v["debris"].values()]); cars.append(k)
    P(f"monsters (replaced, new) {F.upsert(g, 'monsters', defs, 'name')}"); g.set_editor_property("car_kinds32", cars)
    P(f"herds (replaced, new) {F.upsert(g, 'herd_kinds32', [F.herd({**h, 'loot': loot}) for h in J['herds']], 'id')}")
    back = {str(c.get_editor_property("def")): (round(c.get_editor_property("axle_f")), round(c.get_editor_property("axle_r")), len(c.get_editor_property("boxes")), len(c.get_editor_property("seats"))) for c in g.get_editor_property("car_kinds32")}
    P(f"cars {back}"); assert len(back) == 4 and all(b[2] >= 1 and b[3] == 2 for b in back.values()); g.modify(); assert les.save_current_level()