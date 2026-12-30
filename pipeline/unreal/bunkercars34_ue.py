"""988 vehicles: the vehicles of the bunkers' halls (the list of 2026-12-28, docs/improvements34_plan.md, PR 14; RD/RDBunkerCar34.cpp) on the level `bunkers`, from
SourceArt/list34/bunker_cars34.json. Run it after `988 level` (which writes the level's monsters anew), 985 junkcars (whose rigs, rows and sounds it reads on brokenspire)
and pack_closure.py (the truck: bunker_packs34.json), then 979 types,resist, then 869.
- list 32's rows of the rigs and the sounds Car.* and Monster.Junkcar.* copied from brokenspire as text; Car.Cannon34 and Car.Lock34 copies of those at another pitch
- each vehicle's line of the monsters' table (weight 0: the hall alone lays it) and its FRDBunkerCarDef34: the hall's own speeds, turns and distances, its weak places
- a pack's vehicle: its parts or its model turned and scaled into the vehicle's frame, MEASURED against the footprint the json gives it; the truck's bed is found on its
  own faces, and a gun of three pieces stood on it
- the hall's own things (Hall34.*: the gate, the pillars, the low walls, the lamps, the painted lines) from boxes, as 988's halls are"""
import gc, json, os
import unreal
import foes32_ue as F
from junkcars32_ue import box

V = unreal.Vector; ML = unreal.MathLibrary; nm = unreal.Name


def bed_top(m, x, y):
    """the highest face that looks up over a point of a mesh, in its own frame"""
    best = None
    for s in range(m.get_num_sections(0)):
        vs, ts, *_ = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, s)
        for i in range(0, len(ts) - 2, 3):
            a, b, c = (vs[ts[i + k]] for k in range(3)); d = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y)
            if abs(d) < 1e-3: continue
            u = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) / d; w = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) / d
            if u < 0 or w < 0 or u + w > 1: continue
            z = u * a.z + w * b.z + (1 - u - w) * c.z; best = z if best is None or z > best else best
    assert best is not None, (m.get_name(), "no face over", x, y); return best


def hall_pieces(gen, K, P):
    """the hall's things: in the frame they are laid in (the gate's back on the wall, the lamp from the ceiling down, a line 1 m long)"""
    M = K.materials()["BunkerDeep"]; pieces = dict(gen.get_editor_property("pieces"))
    for k in [k for k in pieces if str(k).startswith("Hall34.")]: del pieces[k]
    slats = [("box", 24, 30, -240, 240, z, z + 26, "steel" if i % 2 else "dado") for i, z in enumerate(range(6, 370, 28))]
    gate = slats + [("box", 14, 44, -276, -240, 0, 420, "wall"), ("box", 14, 44, 240, 276, 0, 420, "wall"), ("box", 14, 52, -276, 276, 370, 430, "steel"), ("box", 14, 47, -276, -270, 0, 420, "hazard"), ("box", 14, 47, 270, 276, 0, 420, "hazard"),
                    ("box", 30, 33, -200, 200, 118, 138, "hazard"), ("box", 44, 50, 252, 264, 120, 150, "red")]
    pillar = [("box", -46, 46, -46, 46, 0, 900, "wall"), ("box", -50, 50, -50, 50, 0, 24, "steel"), ("box", -48.5, 48.5, -48.5, 48.5, 60, 84, "hazard"), ("box", -48.5, 48.5, -48.5, 48.5, 108, 132, "hazard"), ("box", -50, 50, -50, 50, 860, 900, "steel")]
    low = [("box", -150, 150, -17, 17, 0, 100, "wall"), ("box", -150, 150, -20, 20, 0, 14, "steel"), ("box", -150, 150, -20, 20, 98, 110, "hazard")] + [("box", x - 4, x + 4, -20, 20, 14, 98, "steel") for x in (-146, 0, 146)]
    lamp = [("cyl", "z", 0, 0, -165, 330, 1.6, "black"), ("cyl", "z", 0, 0, -337, 14, 14, "steel"), ("cyl", "z", 0, 0, -349, 10, 44, "steel"), ("cyl", "z", 0, 0, -355, 3, 36, "lamp")]
    new = {"Gate": (gate, V(60, 560, 430), True), "Pillar": (pillar, V(100, 100, 900), True), "Low": (low, V(300, 40, 110), True), "Lamp": (lamp, V(88, 88, 360), False), "Line": ([("box", -50, 50, -7, 7, -1, 0.5, "hazard")], V(100, 14, 1), False)}
    for n, (parts, size, solid) in new.items(): pieces[nm("Hall34." + n)] = K.own(K.build("Hall_" + n, parts, M), size, solid)
    gen.set_editor_property("pieces", pieces); P(f"the hall's pieces {sorted(new)}")


def run(P, K):
    J = json.load(open(os.path.join(K.SA, "bunker_cars34.json"), encoding="utf-8")); rigs = {e["rig"] for e in J["kinds"]}
    # ---- list 32's own, as text
    assert K.les.load_level(K.WILD); g = K.gen_of_open()
    mt = {str(m.get_editor_property("name")): m.export_text() for m in g.get_editor_property("monsters") if str(m.get_editor_property("name")) in rigs}
    ct = {str(c.get_editor_property("def")): c.export_text() for c in g.get_editor_property("car_kinds32") if str(c.get_editor_property("def")) in rigs}
    assert set(mt) == rigs and set(ct) == rigs, ("985 junkcars first: not on brokenspire", rigs - set(mt), rigs - set(ct))
    t = g.get_editor_property("sounds"); st = {str(k): t[k].export_text() for k in t.keys() if str(k).startswith(("Car.", "Monster.Junkcar."))}; assert "Car.Engine" in st, "no Car.* sounds on brokenspire"; del g, t; K.collect()
    assert K.les.load_level(K.DST); gen = K.gen_of_open(); assert gen.get_editor_property("bunker34"), "988 level first"
    hall_pieces(gen, K, P)
    # ---- the sounds
    t = gen.get_editor_property("sounds")
    for k, x in st.items(): s = unreal.RDSoundSet(); s.import_text(x); t[nm(k)] = s
    for k, (like, vol, pitch) in J["sound_copies"].items(): s = unreal.RDSoundSet(); s.import_text(st[like]); s.set_editor_property("volume", vol); s.set_editor_property("pitch", pitch); t[nm(k)] = s
    gen.set_editor_property("sounds", t)
    burnt = F.need("/Game/RandomDungeon/List32/Cars/MI_J32_burnt_panel"); defs = []; cars = []; rec = {}
    for e in J["kinds"]:
        n = e["name"]; D = e["drive"]; L = e.get("look"); q = e.get("shot", J["shot"]); d = unreal.RDMonsterDef(); d.import_text(mt[e["rig"]]); S = d.set_editor_property
        # ---- its line of the monsters' table
        S("name", n); S("title", e["title"]); S("health_factor", float(e["hp"])); S("damage_factor", float(e["dmg"])); S("capsule_radius", float(e["radius"])); S("capsule_half_height", float(e["half_height"])); S("mesh_z", -float(e["half_height"]))
        S("tier", 0); S("weight", 0.0); S("wild_tier_min", 99); S("wild_tier_max", 99); S("body_bones", [nm(b) for b, _ in e["body"]]); S("body_radii", [float(r) for _, r in e["body"]])
        S("blow_type", F.dmg(e["blow"])); S("shot_type", F.dmg(q["type"])); rs = []
        for ty, share, rule, *_ in e["resists"]:
            r = unreal.RDResist29(); r.set_editor_property("type", F.dmg(ty)); r.set_editor_property("share", float(share)); r.set_editor_property("rule", getattr(unreal.RDResistRule29, {"Fixed": "FIXED", "Tier": "TIER", "HighTier": "HIGH_TIER"}[rule])); rs.append(r)
        S("resists29", rs); S("shoots", True)
        for k, v in (("ranged_range", "range"), ("ranged_min", "min"), ("ranged_damage", "share"), ("ranged_cooldown", "cooldown"), ("ranged_speed", "speed"), ("ranged_fx_scale", "scale")): S(k, float(q[v]))
        S("ranged_theme", q["theme"]); S("ranged_fx", F.need(q["fx"])); S("ranged_muzzle_fx", F.need(q["muzzle"])); S("ranged_hit_fx", F.need(q["hit"]))
        mesh = d.get_editor_property("mesh"); bones = {str(b) for b in unreal.AnimPoseExtensions.get_bone_names(unreal.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property("skeleton")))}
        assert {b for b, _ in e["body"]} <= bones, (n, "bones its rig has not got", {b for b, _ in e["body"]} - bones); defs.append(d)
        # ---- how it drives: list 32's row of its rig with the hall's numbers
        c = unreal.RDCarKind32(); c.import_text(ct[e["rig"]]); C = c.set_editor_property; C("def", n)
        for a, k in (("top_speed", "top"), ("cruise_speed", "cruise"), ("accel", "accel"), ("turn_radius", "turn_radius"), ("steer_deg", "steer_deg"), ("sight_cm", "sight"), ("keep_off", "keep_off"), ("ram_share", "ram"), ("burst_gap", "gap"), ("spread", "spread"), ("boom_cm", "boom_cm")): C(a, float(D[k]))
        C("burst", int(D["burst"])); C("crew_share", float(J["crew_share"]))
        w = unreal.RDBunkerCarDef34(); W = w.set_editor_property; bs = list(c.get_editor_property("boxes")); mid = (max(b.max.x for b in bs) + min(b.min.x for b in bs)) / 2.0
        for a, v in (("tier_min", int(e["tiers"][0])), ("tier_max", int(e["tiers"][1])), ("weight", float(e["weight"])), ("mid_x", mid), ("reverse_speed", float(D["reverse"])), ("charge_min", float(D["charge"][0])), ("charge_max", float(D["charge"][1])),
                     ("rev_seconds", float(D["rev_s"])), ("charge_wait", float(D["wait_s"])), ("crash_stun", float(D["crash_s"])), ("aim_hold", float(D["aim_s"])), ("gun_turn", float(D["gun_turn"])), ("pivot", "pivot" in D), ("pivot_rate", float(D.get("pivot", 50))), ("gun_sound", nm(D.get("gun_sound", "Car.Gun")))): W(a, v)
        ws = []
        for name, kind, at, rad, mul in e["weak"]:
            x = unreal.RDCarWeak34()
            for a, v in (("name", nm(name)), ("kind", nm(kind)), ("at", F.V(at)), ("radius", float(rad)), ("mul", float(mul))): x.set_editor_property(a, v)
            ws.append(x)
        W("weak", ws); lo = [1e9] * 3; hi = [-1e9] * 3
        if L:
            # ---- a pack's: everything of it in the vehicle's frame
            T = unreal.Transform(V(0, 0, float(L["lift"])), K.rot(yaw=float(L["yaw"])), V(*[float(L["scale"])] * 3)); con = lambda p: ML.transform_location(T, F.V(p)); parts = []
            def reach(b, tr):
                v = K.bounds_of(b, tr)
                for i in range(3): lo[i] = min(lo[i], v[2 * i]); hi[i] = max(hi[i], v[2 * i + 1])
            def part(name, m, at, role, piv=None):
                x = unreal.RDCarPart34()
                for a, v in (("name", nm(name)), ("mesh", m), ("at", at), ("role", nm(role)), ("pivot", piv or V(0, 0, 0)), ("radius", float(L["wheel_radius"]))): x.set_editor_property(a, v)
                parts.append(x); reach(m.get_bounding_box(), at)
            for name, spec, role, *piv in L["parts"]: part(name, F.need(spec if spec.startswith("/Game/") else L["pack"] + spec), T, role, con(piv[0]) if piv else None)
            if L.get("model"):
                m = F.need(L["model"]); have = {str(b) for b in unreal.AnimPoseExtensions.get_bone_names(unreal.AnimPoseExtensions.get_reference_pose(m.get_editor_property("skeleton")))}
                assert {b for b, *_ in L["bones"]} <= have, (n, "bones its model has not got", {b for b, *_ in L["bones"]} - have); W("model", m); W("model_at", T); bb = m.get_bounds(); o, x = bb.origin, bb.box_extent
                reach(unreal.Box(V(o.x - x.x, o.y - x.y, o.z - x.z), V(o.x + x.x, o.y + x.y, o.z + x.z)), T); bl = []
                for b, role, rad in L["bones"]:
                    y = unreal.RDCarBone34(); y.set_editor_property("bone", nm(b)); y.set_editor_property("role", nm(role)); y.set_editor_property("radius", float(rad)); bl.append(y)
                W("bones", bl)
            G = L.get("bed_gun")
            if G:
                bed = next(p.get_editor_property("mesh") for p in parts if str(p.get_editor_property("name")) == "bed"); x, y = G["at"]; back = ML.inverse_transform_location(T, V(x, y, 0)); z = con((back.x, back.y, bed_top(bed, back.x, back.y))).z; sc = float(G["scale"]); s3 = V(sc, sc, sc)
                assert 60 < z < 180, (n, "the bed's floor at", z); at = lambda up: unreal.Transform(V(x, y, z + up * sc), K.rot(), s3); foot = [hi[2]]
                part("gun_stand", F.need(G["stand"]), at(0), "Body"); part("gun", F.need(G["platform"]), at(float(G["platform_up"])), "Yaw")
                for spec in G["gun"]: part("gun", F.need(spec), at(float(G["gun_up"])), "Pitch")
                gun = V(x, y, z + float(G["gun_up"]) * sc); mz = V(*[float(q_) * sc for q_ in G["muzzle"]]); P(f"{n}: the bed's floor at {z:.0f} cm, its gun at {gun.z:.0f}, over sides and cab of {foot[0]:.0f}")
            else: gun = con(L["gun_at"]); z = con(L["muzzle_at"]); mz = V(z.x - gun.x, z.y - gun.y, z.z - gun.z)
            W("parts", parts); W("burnt", burnt); W("mid_x", float(L["mid_x"])); hl, hw = L["half"]
            C("half_length", float(hl)); C("half_width", float(hw)); C("axle_f", float(L["axles"][0])); C("axle_r", float(L["axles"][1])); C("half_track", float(L["half_track"])); C("gun", True); C("gun_round", True); C("gun_at", gun); C("muzzle", mz)
            C("gun_pitch_min", float(L["pitch"][0])); C("gun_pitch_max", float(L["pitch"][1])); C("boxes", [box([[b[i] - b[i + 3] for i in range(3)], [b[i] + b[i + 3] for i in range(3)]]) for b in L["boxes"]])
            C("engine_at", F.V(L["engine"])); C("exhausts", [F.V(x) for x in L["exhausts"]]); C("wreck", None); C("debris", [])
            # (nobody sits in it to be seen; two may climb out)
            seats = []
            for _ in range(0 if "pivot" in D else 2): x = unreal.RDCarSeat32(); x.set_editor_property("bone", nm("body")); seats.append(x)
            C("seats", seats); m0, m1 = float(L["mid_x"]) - hl, float(L["mid_x"]) + hl
            rec[n] = {"seen_cm": [[K.r1(a) for a in lo], [K.r1(a) for a in hi]], "footprint_cm": [[m0, -hw], [m1, hw]], "gun_at_cm": [K.r1(gun.x), K.r1(gun.y), K.r1(gun.z)], "muzzle_cm": [K.r1(mz.x), K.r1(mz.y), K.r1(mz.z)]}
            assert lo[0] > m0 - 25 and hi[0] < m1 + 25 and lo[1] > -hw - 25 and hi[1] < hw + 25 and -25 < lo[2] < 25, (n, "what is seen is not where its footprint is", rec[n])
            # (the tank was drawn at half its size inside a footprint that held it)
            assert hi[0] - lo[0] > 1.7 * hl and hi[1] - lo[1] > 1.7 * hw, (n, "what is seen is far smaller than its footprint", rec[n])
        W("car", c); cars.append(w)
    P(f"monsters (replaced, new) {F.upsert(gen, 'monsters', defs, 'name')}"); gen.set_editor_property("bunker_cars34", cars)
    back = [(str(c.get_editor_property("car").get_editor_property("def")), c.get_editor_property("tier_min"), c.get_editor_property("tier_max"), len(c.get_editor_property("parts")), len(c.get_editor_property("weak")), len(c.get_editor_property("car").get_editor_property("boxes"))) for c in gen.get_editor_property("bunker_cars34")]
    assert len(back) == len(J["kinds"]) and all(any(a <= x <= b for _, a, b, *_ in back) for x in range(1, 32)), ("a tier without a vehicle", back)
    gen.modify(); assert K.les.save_current_level(); P(f"vehicles (name, tiers, parts, weak places, boxes) {back}")
    json.dump({"_doc": "Written by 988 vehicles: what is seen of a pack's vehicle, its footprint, its gun, in its own frame (cm).", "vehicles": rec}, open(os.path.join(K.SA, "bunker_cars34_measured.json"), "w", encoding="utf-8", newline="\n"), indent=1)