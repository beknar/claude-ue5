"""dinos34_test: the wilderness test's steps dinos34 and herds34 (the list of 2026-12-28, PR 16: RD/RDList34g.cpp, 987 dinos). Imported by 888_wilderness_test.py, whose
globals it is given; not run by itself. In the editor: 884's runner ... 888 dinos34 -Light, then 888 herds34 -Light.

dinos34   the table whole (every kind's mesh, clips, blows' times, bones, levels of detail, materials and loot, loaded one after another); then a sample of kinds of every
          family (dinos34=<Model>+<Model> these, dinos34=all every kind on the ground: some 40 minutes): on the ground at its size, its walk or run without a slip, its blow
          lands on her or (those that flee) it runs from her when she strikes it, dead it lies down; two pictures each, standing and dead, looked at apart; pterosaurs
          standing and flying, one frightened takes off; water birds on their water's face; dragonflies
lean34    a long body on a slope, level and leaning (rd.Lean34 0 and 1): how far its head and its tail are off the ground when it is dead
matrix34  the wilds' ground laid anew at three far places, the engine's "InverseFast ... non-invertible" lines counted with rd.PlantsFull34 0 and 1 (RD/RDDegen28.cpp)
herds34   the companies of 6 km of the steppes counted; the same 2 km walked with rd.Dinos34 0 and 1: herds met, kinds, bodies, frame times"""
import json, math, os, statistics, time, traceback, types
import unreal

DATA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list34", "dinos34_game.json"))
DEATHS = ["Bajadasaurus", "Camarasaurus", "Shunosaurus"]          # (their death poses were not looked at in Blender)
MOST = 40; MOST_AIR = 24


def steps(E):
    h = types.SimpleNamespace(**{k: v for k, v in E.items() if not k.startswith("__")}); G = E["G"]
    her = lambda: G["pawn"].get_actor_location()
    monsters = lambda: unreal.GameplayStatics.get_all_actors_of_class(G["w"], unreal.RDMonster)

    def state(reset=False):
        v = str(G["gen"].get_dino_state34(reset)).split("|"); k = ("kinds", "companies", "loaded", "bad", "herds", "bodies", "air", "theirs", "laid", "kinds_laid", "tick_ms", "tick_most_ms"); return {a: float(b) if "." in b else int(b) for a, b in zip(k, v)}

    def herds(x, y, half):
        k = ("id", "kind", "family", "way", "company", "place", "tier", "n", "cx", "cy", "r", "px", "py", "pond", "drinks", "bodies", "air"); out = []
        for l in G["gen"].get_dinos34(x, y, half):
            e = dict(zip(k, str(l).split("|")))
            for a in ("id", "tier", "n", "drinks", "air"): e[a] = int(e[a])
            for a in ("cx", "cy", "r", "px", "py", "pond"): e[a] = float(e[a])
            e["bodies"] = [] if e["bodies"] == "-" else [[float(v) for v in b.split(":")] for b in e["bodies"].split(";")]; out.append(e)
        return out

    def air():
        k = ("herd", "kind", "way", "x", "y", "z", "over_ground", "over_water", "waterline", "clip", "climbing"); out = []
        for l in G["gen"].get_dino_air34():
            e = dict(zip(k, str(l).split("|")))
            for a in k[3:9]: e[a] = float(e[a])
            e["climbing"] = e["climbing"] == "1"; e["herd"] = int(e["herd"]); out.append(e)
        return out

    def face(q, pitch=-4): p = her(); G["pc"].set_control_rotation(unreal.Rotator(roll=0, pitch=pitch, yaw=math.degrees(math.atan2(q.y - p.y, q.x - p.x))))

    def bones(m): return [m.mesh.get_bone_name(i) for i in range(m.mesh.get_num_bones())]

    def open_ground(step=60, reach=3):
        """the gentlest of the spots round her, dry and of the steppes 20 m each way, with no camp, find or other place where the beasts will stand (7 to 45 m past it: d16z's largest lay on a camp's awning)"""
        p0 = her(); best = None; spots = [tuple(float(v) for v in str(l).split("|")[3:5]) for l in G["gen"].get_wild_places_near(p0, 1.5 * step * reach + 80)]
        near = lambda x, y: any(math.hypot(a - min(max(a, x), x + 45), b - y) < 18 for a, b in spots)
        for i in range(-reach, reach + 1):
            for j in range(-reach, reach + 1):
                x, y = p0.x / 100 + step * i, p0.y / 100 + step * j; q = [h.sample(x + 20 * a, y + 20 * b) for a in (-1, 0, 1) for b in (-1, 0, 1)]
                if any(s["water"] or s["biome"] != "dinosaur steppes" for s in q): continue
                s = max(k["h"] for k in q) - min(k["h"] for k in q) + (50 if near(x, y) else 0)
                if best is None or s < best[0]: best = (s, x, y)
        assert best, "no open ground in the steppes here"; return best

    def bare():
        """what the dead before it dropped, not drawn: it stood before the next one's pictures (d16a)"""
        for p in unreal.GameplayStatics.get_all_actors_of_class(G["w"], unreal.RDLootPile): p.set_actor_hidden_in_game(True)

    def slip(rows):
        """rows: (body x, y, [(foot x, y, z over the ground)...], yaw, seconds) a frame while it went: how far its planted feet moved against how far it went (0: they hold the ground;
        about 1: they are carried along with it), of the frames it went straight in (a long body that turns sweeps its feet round whatever its clip does: under 12 degrees a second),
        from one frame to the next (not over a blow it struck between two), of the feet that stood (near the ground, neither coming down nor lifted: a foot still swinging is not on it)"""
        if len(rows) < 12: return None
        gone = held = 0.0
        for f in range(len(rows[0][2])):
            z = sorted(r[2][f][2] for r in rows); lo, hi = z[len(z) // 20], z[-1 - len(z) // 20]; top = lo + 0.2 * max(hi - lo, 1.0)
            for a, b in zip(rows, rows[1:]):
                d = math.hypot(b[0] - a[0], b[1] - a[1])
                if d < 0.3 or d > 60.0 or a[2][f][2] > top or b[2][f][2] > top or b[4] - a[4] > 0.12 or abs(b[2][f][2] - a[2][f][2]) > 0.10 * d + 0.3 or abs((b[3] - a[3] + 180.0) % 360.0 - 180.0) > 12.0 * max(b[4] - a[4], 0.001): continue
                gone += d; held += math.hypot(b[2][f][0] - a[2][f][0], b[2][f][1] - a[2][f][1])
        return round(held / gone, 3) if gone > 60.0 else None

    def one(k, hx, hy, tier, res):
        """a kind on the ground, 9 m or more before her"""
        g = G["gen"]; c = h.cb(); e = res[k["model"]] = {"family": k["family"]}; far = max(7.0, k["length"] / 100.0 * 1.3, k["height"] / 55.0); h.quiet(True); h.ground_put(hx, hy); c.set_health(c.get_max_health())
        # (the bearing nearest straight on with nothing solid between them: e17c's Shantungosaurus walked 205 frames against a tree)
        def way(deg):
            a = math.radians(deg); x, y = hx + far * math.cos(a), hy + far * math.sin(a); s = h.sample(x, y); p0 = her()
            if s["water"]: return x, y, False
            z = max(p0.z, g.wild_ground_z(unreal.Vector(x * 100, y * 100, p0.z + 5000))) + 160.0; r = min(140.0, max(40.0, 0.25 * k["height"]))
            hit = unreal.SystemLibrary.sphere_trace_single_by_profile(G["w"], unreal.Vector(x * 100, y * 100, z), unreal.Vector(p0.x, p0.y, z), r, "Pawn", False, [G["pawn"]], unreal.DrawDebugTrace.NONE, True)
            return x, y, hit is None
        tried = [(d,) + way(d) for d in (0, 20, -20, 40, -40, 60, -60, 90, -90, 120, -120, 150, -150, 180)]; w = next((q for q in tried if q[3]), tried[0]); e["bearing"] = w[0]; e["way_clear"] = w[3]
        m = g.spawn_test_dino34(k["name"], w[1], w[2], tier, 0.0)
        if m is None: e["missing"] = True; return
        try:
            yield from h.rwait(1.2); q = m.get_actor_location(); face(q); m.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=math.degrees(math.atan2(her().y - q.y, her().x - q.x)) + 60.0), True)
            G["pawn"].set_actor_hidden_in_game(True); yield from h.rwait(0.4); b = [n for n in bones(m) if str(n).lower() != "root"]; feet = [n for n in b if str(n).startswith(("foot", "toe"))]; gz = lambda n: m.mesh.get_socket_location(n).z - g.wild_ground_z(m.mesh.get_socket_location(n))
            bx = m.mesh.get_skinned_asset().get_bounds().box_extent; e.update(mesh_cm=round(2 * bx.z * abs(m.mesh.get_world_scale().z)), built_cm=round(k["height"]), low_bone_cm=round(min(gz(n) for n in b), 1), health=round(m.get_max_health()), clip=str(h.b32_line(m)["clip"]), title=str(m.get_editor_property("title")))
            bare(); e["picture"] = bool((yield from h.shot_wait13("d34_" + k["model"].lower(), sec=8.0))); G["pawn"].set_actor_hidden_in_game(False); h0 = max(z for z in (gz(n) for n in b))
            # ---- let at her (a peaceful one struck first); those that flee run from her
            h.quiet(False); flees = k["flees"]; hits = 0; loss = 0.0; rows = []; clips = set(); d0 = h.b32_dist(her(), m.get_actor_location()); t0 = h.now(); most = 7.0 if flees else min(60.0, 12.0 + 100.0 * far / max(60.0, k["run"] or k["walk"])); last = c.get_health()
            if flees or k["herd"]["passive"]: m.apply_damage(max(1.0, 0.02 * m.get_max_health()), G["pawn"])
            while h.now() - t0 < most and hits < 2 and not m.is_dead():
                x = c.get_health()
                if x < last - 0.01: hits += 1; loss += last - x
                c.set_health(c.get_max_health()); last = c.get_health(); l = m.get_actor_location(); ln = h.b32_line(m); clips.add(str(ln["clip"])); face(l)
                if "Walk" in str(ln["clip"]) or "Run" in str(ln["clip"]): rows.append((l.x, l.y, [(p.x, p.y, p.z - g.wild_ground_z(p)) for p in (m.mesh.get_socket_location(n) for n in feet)], m.get_actor_rotation().yaw, h.now()))
                yield
            e.update(hits=hits, loss=round(loss, 1), went_off_cm=round(h.b32_dist(her(), m.get_actor_location()) - d0), slip=slip(rows), frames_going=len(rows), clips=sorted(clips))
            # ---- dead: it lies lower than it stood, on the ground
            h.quiet(True); m.apply_damage(1e8, G["pawn"]); yield from h.rwait(max(3.2, k["seconds"].get("Death", 3.0) + 0.6)); e["dies"] = bool(m.is_dead()); z = [gz(n) for n in b]; e["lies"] = round(max(z) / max(h0, 0.75 * k["height"]), 2)          # (h0 is its highest bone in whatever it was doing: grazing, a bird has its head on the ground)
            e["dead_low_cm"] = round(min(z), 1); hd = [gz(n) for n in b if str(n) == "head"]; e["dead_head_cm"] = round(hd[0], 1) if hd else None
            q = m.get_actor_location(); h.ground_put(q.x / 100 - far, q.y / 100); face(q, -10); G["pawn"].set_actor_hidden_in_game(True); bare(); e["death_picture"] = bool((yield from h.shot_wait13("d34_" + k["model"].lower() + "_dead", sec=8.0)))
        finally:
            G["pawn"].set_actor_hidden_in_game(False); h.quiet(True)
            try: m.destroy_actor()
            except Exception: pass
        yield from h.rwait(0.2)

    def put_back(hour0, start, heat):
        g = G["gen"]
        for f in (lambda: g.clear_test_dinos34(), lambda: G["pawn"].set_actor_hidden_in_game(False), lambda: h.q27_cvar("rd.Dinos34", 1), lambda: h.q27_cvar("rd.Weather", "auto"), lambda: g.set_town_hour(hour0), lambda: g.set_editor_property("heat_from15", heat), lambda: h.cb().set_health(h.cb().get_max_health()),
                  lambda: g.wild_put_her(start.x / 100, start.y / 100), lambda: h.quiet(False)):
            try: f()
            except Exception: pass

    def done(name, res, conds): res["conds"] = conds; res["failed"] = [k for k, v in conds.items() if v is not True]; h.step_result(name, not res["failed"], **res)

    def step_dinos34():
        """PR 16: the 138 kinds (this module's head)"""
        res = {"kinds": {}}; g = G["gen"]; hour0 = g.get_town_hour(); start = her(); heat = g.get_editor_property("heat_from15"); J = json.load(open(DATA, encoding="utf-8")); K = J["kinds"]; a = next((x.split("=", 1)[1] for x in E["PLAN"] if x.startswith("dinos34=")), ""); walkers = [k for k in K if k["way"] != "dragonfly"]
        if a == "all": pick = walkers
        elif a: pick = [k for k in walkers if k["model"] in a.split("+")]
        else:
            # (of each family its smallest and its largest, and the three whose death poses nobody has seen)
            pick = []
            for f in dict.fromkeys(k["family"] for k in walkers):
                q = sorted((k for k in walkers if k["family"] == f), key=lambda k: k["length"]); pick += [q[0]] + ([q[-1]] if len(q) > 1 else [])
            pick += [k for k in walkers if k["model"] in DEATHS and k not in pick]
        try:
            yield from h.wait_ready(90); g = G["gen"]
            if str(g.get_editor_property("current_hero")) != "Warrior": g.switch_hero("Warrior"); yield from h.rwait(1.0); h.refresh(); g = G["gen"]
            h.quiet(True); g.set_editor_property("heat_from15", 25.0); g.set_town_hour(12.0); g.set_weather(1, True)
            h.q27_cvar("rd.Herds32", 0); h.q27_cvar("rd.Dinos34", 0)          # (none about; and a kind loaded to be looked at is let go at once)
            # ---- the table
            if not a or a == "all":
                bad = {}
                for n, k in enumerate(K):
                    l = str(g.check_dino34(k["name"])).split("|")
                    if len(l) < 8 or l[-1] != "-": bad[k["model"]] = l[-1] if len(l) >= 8 else "not in the table"
                    if n % 12 == 11: unreal.SystemLibrary.collect_garbage()
                    yield
                res["table"] = {"kinds": len(K), "in_the_game": state()["kinds"], "companies": state()["companies"], "bad": bad}
            res["goto"] = "|".join(h.gb_run("dinosaur steppes")); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40); yield from h.rwait(1.0); s, hx, hy = open_ground(); tier = max(1, min(30, int(g.get_wild_tier_at(hx, hy)))); res.update(slope_m=round(s, 1), tier=tier, at=[round(hx), round(hy)])
            h.ground_put(hx, hy); yield from h.wait_chunks(20, 50); yield from h.rwait(1.0)
            for k in pick: yield from one(k, hx, hy, tier, res["kinds"])
            # (one read as sliding is read again, both kept: a body that glides reads about 1 every time; one short charge read 0.64 where the same kind's three others read 0.02 to 0.25)
            for k in [k for k in pick if (res["kinds"][k["model"]].get("slip") or 0) > 0.5]:
                first = res["kinds"][k["model"]]; yield from one(k, hx, hy, tier, res["kinds"]); res["kinds"][k["model"]]["slip_first"] = first["slip"]
            h.q27_cvar("rd.Dinos34", 1)
            if not a:
                # ---- pterosaurs: some stand, some circle; she walks among those that stand: they take off
                h.ground_put(hx, hy); i = g.lay_test_dinos34("Dino_Anhanguera34", hx + 40, hy, 7, tier); r = res["pterosaurs"] = {"herd": i}; mine = lambda: [x for x in air() if x["herd"] == i]; stand = lambda: [m for m in monsters() if m.get_editor_property("herd_id32") == i and not m.is_dead()]
                yield from h.laid32(lambda: len(mine()) + len(stand()) >= 7, 20.0); L = mine(); r.update(flying=len(L), standing=len(stand())); hi = [x["over_ground"] for x in L]; r["over_ground_cm"] = [round(min(hi)), round(max(hi))] if hi else []
                p0 = {n: (x["x"], x["y"]) for n, x in enumerate(L)}; t0 = h.now(); clips = set()
                while h.now() - t0 < 14.0: clips |= {x["clip"] for x in mine()}; yield
                L = mine(); r["moved_cm"] = [round(math.hypot(x["x"] - p0[n][0], x["y"] - p0[n][1])) for n, x in enumerate(L) if n in p0]; r["clips"] = sorted(clips)
                if L: q = L[0]; G["pc"].set_control_rotation(unreal.Rotator(roll=0, pitch=28, yaw=math.degrees(math.atan2(q["y"] - her().y, q["x"] - her().x)))); r["picture"] = bool((yield from h.shot_wait13("d34_pterosaurs", sec=8.0)))
                S = stand(); b0 = len(mine())
                if S: q = S[0].get_actor_location(); h.ground_put(q.x / 100 - 5, q.y / 100); yield from h.rwait(1.5); r["climbing"] = any(x["climbing"] for x in mine()); yield from h.rwait(2.0); r["took_off"] = len(mine()) - b0
                g.clear_test_dinos34()
                # ---- dragonflies
                h.ground_put(hx, hy); i = g.lay_test_dinos34("Dino_Cretapetalura34", hx + 16, hy, 6, tier); yield from h.laid32(lambda: len(mine()) >= 6, 15.0); lo = []; clips = set(); t0 = h.now()
                while h.now() - t0 < 6.0: L = mine(); lo += [x["over_ground"] for x in L]; clips |= {x["clip"] for x in L}; yield
                res["dragonflies"] = {"flying": len(mine()), "over_ground_cm": [round(min(lo)), round(max(lo))] if lo else [], "clips": sorted(clips)}; g.clear_test_dinos34()
                # ---- water birds: the nearest flocks of a kind that swims with still water by it, within 5 km (three at most: each bird swims or stands on the shore by its own draw, three in four of them swim)
                p = her(); x, y = p.x / 100, p.y / 100; flocks = []
                for d in range(0, 6):
                    for u in range(-d, d + 1):
                        for v in range(-d, d + 1):
                            if max(abs(u), abs(v)) != d: continue
                            for q in herds(x + 1000 * u, y + 1000 * v, 500):
                                if q["way"] == "waterbird" and q["pond"] >= 6 and q["n"] >= 3 and next(k for k in K if k["name"] == q["kind"])["waterline"] > 0 and q["id"] not in [f["id"] for f in flocks]: flocks.append(q)
                            yield
                    if len(flocks) >= 3: break
                w = res["water_birds"] = {"found": bool(flocks), "tried": []}
                for best in flocks[:3]:
                    w.update(kind=best["kind"], n=best["n"], pond_m=best["pond"]); g.wild_put_her(best["cx"] - 45, best["cy"]); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40); h.quiet(True); mine = lambda: [q for q in air() if q["herd"] == best["id"]]; yield from h.laid32(lambda: len(mine()) >= 2, 40.0); L = mine()
                    w.update(swimming=len(L), off_the_face_cm=[round(q["over_water"] + q["waterline"], 1) for q in L], clips=sorted({q["clip"] for q in L}))
                    w["tried"].append([best["id"], best["n"], len(L)])
                    if len(L) < 2 and best is not flocks[:3][-1]: continue
                    if L: q = L[0]; face(unreal.Vector(q["x"], q["y"], q["z"]), -8); w["picture"] = bool((yield from h.shot_wait13("d34_waterbirds", sec=8.0)))
                    break
            res["state"] = state()
        except Exception as x: res["error"] = str(x) + traceback.format_exc()[-900:]
        finally: h.q27_cvar("rd.Herds32", 1); put_back(hour0, start, heat)
        W = res["kinds"]; ok = {k: e for k, e in W.items() if not e.get("missing")}; R = {k["model"]: k for k in K}; fl = [k for k in ok if R[k]["flees"]]; fi = [k for k in ok if not R[k]["flees"]]; allof = lambda f: bool(ok) and all("slip" in e and f(k, e) for k, e in ok.items())
        # (a slip only of those that went far enough to be read; which they are stands in the record)
        slips = {k: e["slip"] for k, e in ok.items() if e.get("slip") is not None}; res["slip_most"] = max(slips.values(), default=None); res["slip_read"] = len(slips)
        conds = {"no_error": "error" not in res, "all_there": len(ok) == len(pick) > 0, "their_size": allof(lambda k, e: 0.7 * e["built_cm"] <= e["mesh_cm"] <= 1.7 * e["built_cm"]), "on_the_ground": allof(lambda k, e: -15 <= e["low_bone_cm"] <= 45), "a_clip_plays": allof(lambda k, e: e["clip"] not in ("", "None", "-")),
                 "its_name": allof(lambda k, e: R[k]["title"] in e["title"]), "no_slip": len(slips) >= max(1, len(ok) // 3) and max(slips.values()) <= 0.5, "each_hurts_her": all(ok[k].get("hits", 0) >= 1 for k in fi), "the_others_flee": all(ok[k].get("went_off_cm", 0) > 200 for k in fl), "each_dies": allof(lambda k, e: e.get("dies")),
                 "each_lies_down": allof(lambda k, e: e.get("lies", 9) < 0.85 and -40 <= e["dead_low_cm"] <= max(45, 0.08 * e["built_cm"])), "pictures": allof(lambda k, e: e.get("picture") and e.get("death_picture"))}
        if "table" in res or not a: t = res.get("table", {}); conds["the_table"] = t.get("in_the_game") == len(K) and t.get("companies") == len(J["companies"]) and not t.get("bad")
        if not a:
            p, d, w = res.get("pterosaurs", {}), res.get("dragonflies", {}), res.get("water_birds", {})
            conds.update(pterosaurs_fly=p.get("flying", 0) >= 2 and bool(p.get("over_ground_cm")) and p["over_ground_cm"][0] > 800 and min(p.get("moved_cm") or [0]) > 100, pterosaurs_stand_and_take_off=p.get("standing", 0) >= 1 and p.get("took_off", 0) >= 1 and p.get("climbing") is True, dragonflies=d.get("flying", 0) >= 5 and 0 < (d.get("over_ground_cm") or [0])[0] and d["over_ground_cm"][1] < 400,
                         water_birds_swim=w.get("swimming", 0) >= 2 and all(abs(v) <= 2 for v in w["off_the_face_cm"]))
        done("dinos34", res, conds)

    def step_lean34():
        """PR 16: a long body on a slope of 5 to 14 degrees, its head up it, with rd.Lean34 0 and 1: how far its head's and its tail's bones are off the ground when it is dead"""
        res = {}; g = G["gen"]; hour0 = g.get_town_hour(); start = her(); heat = g.get_editor_property("heat_from15"); K = {k["model"]: k for k in json.load(open(DATA, encoding="utf-8"))["kinds"]}
        try:
            yield from h.wait_ready(90); g = G["gen"]; h.quiet(True); g.set_editor_property("heat_from15", 25.0); g.set_town_hour(12.0); g.set_weather(1, True); h.q27_cvar("rd.Herds32", 0); h.q27_cvar("rd.Dinos34", 0); res["goto"] = "|".join(h.gb_run("dinosaur steppes")); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40)
            p0 = her(); best = None
            for i in range(-14, 15):
                for j in range(-14, 15):
                    x, y = p0.x / 100 + 45 * i, p0.y / 100 + 45 * j; q = {(u, v): h.sample(x + 7 * u, y + 7 * v) for u in (-1, 0, 1) for v in (-1, 0, 1)}
                    if any(s["water"] or s["biome"] != "dinosaur steppes" for s in q.values()): continue
                    gx, gy = (q[(1, 0)]["h"] - q[(-1, 0)]["h"]) / 14.0, (q[(0, 1)]["h"] - q[(0, -1)]["h"]) / 14.0; deg = math.degrees(math.atan(math.hypot(gx, gy))); off = abs(q[(1, 0)]["h"] + q[(-1, 0)]["h"] - 2 * q[(0, 0)]["h"]) + abs(q[(0, 1)]["h"] + q[(0, -1)]["h"] - 2 * q[(0, 0)]["h"])
                    if 5.0 <= deg <= 14.0 and off < 0.8 and (best is None or abs(deg - 9) < abs(best[0] - 9)): best = (deg, x, y, math.degrees(math.atan2(gy, gx)))
                yield
            assert best, "no slope in the steppes here"; deg, x, y, up = best; res.update(slope_deg=round(deg, 1), at=[round(x), round(y)]); side = math.radians(up + 90); h.ground_put(x + 16 * math.cos(side), y + 16 * math.sin(side)); yield from h.wait_chunks(20, 50); yield from h.rwait(1.0)
            for sw in (0, 1):
                h.q27_cvar("rd.Lean34", sw)
                for n in ("Shantungosaurus", "Diplodocus" if "Diplodocus" in K else "Argentinosaurus"):
                    m = g.spawn_test_dino34(K[n]["name"], x, y, 3, up); assert m, n; r = res[f"{n}_{sw}"] = {}; gap = lambda b: m.mesh.get_socket_location(b).z - g.wild_ground_z(m.mesh.get_socket_location(b)); t0 = h.now()
                    while h.now() - t0 < 2.5: m.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=up), True); face(m.get_actor_location(), -8); yield
                    fr = [b for b in bones(m) if str(b) in ("hand_l", "hand_r", "foot_l", "foot_r")]; v = m.get_lean34(); r["feet_cm"] = {str(b): round(gap(b)) for b in fr}; r["lean_alive"] = [round(v.x, 1), round(v.y, 1)]; h.quiet(True); m.apply_damage(1e8, G["pawn"]); yield from h.rwait(K[n]["seconds"].get("Death", 3.0) + 1.2)
                    b = bones(m); tail = sorted(q for q in map(str, b) if q.startswith("tail"))[-1]; v = m.get_lean34(); r.update(lean_dead=[round(v.x, 1), round(v.y, 1)], head_cm=round(gap("head")), tail_cm=round(gap(tail))); bare(); G["pawn"].set_actor_hidden_in_game(True); face(m.get_actor_location(), -10); r["picture"] = bool((yield from h.shot_wait13(f"lean34_{n.lower()}_{sw}", sec=8.0))); G["pawn"].set_actor_hidden_in_game(False); m.destroy_actor(); yield from h.rwait(0.3)
        except Exception as x: res["error"] = str(x) + traceback.format_exc()[-900:]
        finally: h.q27_cvar("rd.Lean34", 1); h.q27_cvar("rd.Herds32", 1); h.q27_cvar("rd.Dinos34", 1); put_back(hour0, start, heat)
        ends = lambda s: max([abs(e["head_cm"] - e["tail_cm"]) for k, e in res.items() if isinstance(e, dict) and k.endswith(s) and "head_cm" in e] or [None], key=lambda q: q or 0); res["ends_apart_cm"] = {"level": ends("_0"), "leaning": ends("_1")}; w = res["ends_apart_cm"]
        done("lean34", res, {"no_error": "error" not in res, "level_before": all(e["lean_dead"] == [0, 0] for k, e in res.items() if k.endswith("_0")), "leans": all(abs(e["lean_dead"][0]) >= 0.5 * res.get("slope_deg", 99) for k, e in res.items() if k.endswith("_1")) and any(k.endswith("_1") for k in res), "its_ends_nearer_the_ground": w["level"] is not None and w["leaning"] is not None and w["leaning"] < 0.6 * w["level"]})

    def step_herds34():
        """PR 16: the companies met (this module's head)"""
        res = {}; g = G["gen"]; hour0 = g.get_town_hour(); start = her(); heat = g.get_editor_property("heat_from15"); J = json.load(open(DATA, encoding="utf-8")); near_kinds = set()
        try:
            yield from h.wait_ready(90); g = G["gen"]; h.quiet(True); g.set_editor_property("heat_from15", 25.0); g.set_town_hour(11.0); g.set_weather(1, True); h.q27_cvar("rd.Dinos34", 1); res["goto"] = "|".join(h.gb_run("dinosaur steppes")); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40)
            x, y = her().x / 100, her().y / 100
            # ---- counted: 6 x 6 km, asked in squares of 500 m (a cell asks the world some hundred points)
            A = {}; B = {}; t0 = time.time()
            for u in range(-6, 6):
                for v in range(-6, 6):
                    for q in herds(x + 500 * u + 250, y + 500 * v + 250, 249): A[q["id"]] = q
                    for l in g.get_herds32(x + 500 * u + 250, y + 500 * v + 250, 249.0): l = str(l).split("|"); B[l[0]] = l[1]
                    yield
            n = lambda f: dict(sorted(((k, sum(1 for q in A.values() if q[f] == k)) for k in {q[f] for q in A.values()}), key=lambda t: -t[1])); wet = [q for q in A.values() if h.sample(q["cx"], q["cy"])["water"]]
            res["count"] = {"herds": len(A), "list32": len(B), "kinds": len({q["kind"] for q in A.values()}), "families": n("family"), "companies": n("company"), "places": n("place"), "in_the_water": len(wet), "asked_s": round(time.time() - t0, 1)}
            # ---- 2 km: the way that keeps longest to the steppes and off the water
            best = None
            for d in range(16):
                a = d * math.pi / 8; c = sum(1 for s in range(0, 2001, 50) for q in (h.sample(x + s * math.cos(a), y + s * math.sin(a)),) if q["biome"] == "dinosaur steppes" and not q["water"])
                if best is None or c > best[0]: best = (c, a)
                yield
            a = best[1]; res["way"] = {"deg": round(math.degrees(a)), "steppes_share": round(best[0] / 41, 2)}
            for sw in (0, 1):
                h.q27_cvar("rd.Dinos34", sw); r = res["on" if sw else "off"] = {}; met = set(); kinds = set(); ms = []; bodies = []; airs = []; most = 0; t1 = time.time(); g.wild_put_her(x, y); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40); h.quiet(True); yield from h.rwait(3.0); state(True)
                for s in range(0, 2001, 20):
                    px, py = x + s * math.cos(a), y + s * math.sin(a)
                    if h.sample(px, py)["water"]: continue
                    h.ground_put(px, py); G["pc"].set_control_rotation(unreal.Rotator(roll=0, pitch=-4, yaw=math.degrees(a))); t0 = time.time(); last = t0; f = []
                    while time.time() - t0 < 2.0: yield; q = time.time(); f.append(q - last); last = q
                    f = [v for v in f[3:]]; ms += f; m = [q for q in monsters() if q.get_editor_property("herd_id32") >= 0 and not q.is_dead()]; o = sum(1 for q in m if q.get_editor_property("herd_id32") >= 0x4000000); bodies.append(len(m)); st = state(); airs.append(st["air"]); most = max(most, o)
                    # (met: a body of it within 150 m of her)
                    for q in m:
                        if h.b32_dist(q.get_actor_location(), her()) < 15000: met.add(q.get_editor_property("herd_id32")); kinds.add(str(q.get_editor_property("monster_name")))
                    for q in air():
                        if math.hypot(q["x"] - her().x, q["y"] - her().y) < 15000: met.add(q["herd"]); kinds.add(q["kind"])
                    if sw and s in (400, 1000, 1600): yield from h.shot_wait13(f"h34_{s}", sec=8.0)
                ms.sort(); r.update(herds_met=len(met), kinds_met=len(kinds), names=sorted(kinds), bodies_most=max(bodies or [0]), bodies_mean=round(statistics.mean(bodies or [0]), 1), new_bodies_most=most, air_most=max(airs or [0]), frame_ms_median=round(1000 * statistics.median(ms), 1), frame_ms_p95=round(1000 * ms[int(len(ms) * 0.95)], 1), state=state(), took_s=round(time.time() - t1))
        except Exception as e: res["error"] = str(e) + traceback.format_exc()[-900:]
        finally: put_back(hour0, start, heat)
        c, on, off = res.get("count", {}), res.get("on", {}), res.get("off", {}); st = on.get("state", {})
        conds = {"no_error": "error" not in res, "found_more_often": c.get("herds", 0) >= 2 * max(1, c.get("list32", 0)), "many_kinds": c.get("kinds", 0) >= 60, "most_families": len(c.get("families", {})) >= 13, "none_in_the_water": c.get("in_the_water") == 0, "more_met_on_the_way": on.get("herds_met", 0) >= max(5, 3 * off.get("herds_met", 0)), "kinds_met": on.get("kinds_met", 0) >= 5,          # (one walk of a kilometre and a half draws 5 to 13 herds by where the hollows and the water lie, 1 or 2 without them: seven runs)
                 "none_with_0": off.get("new_bodies_most") == 0 and off.get("air_most") == 0, "bodies_capped": 0 < on.get("bodies_most", 0) <= MOST + 4 and on.get("air_most", 99) <= MOST_AIR + 4, "nothing_missing": st.get("bad") == 0, "its_own_time": 0 < st.get("tick_ms", 0) < 1.0}
        done("herds34", res, conds)

    def step_matrix34():
        """the wilds' ground laid anew at three far places, and the engine's "InverseFast ... non-invertible" lines counted with the wilds' plant groups registered empty (rd.PlantsFull34 0) and full (1)"""
        res = {"runs": []}; g = G["gen"]; log = os.path.join(unreal.Paths.project_log_dir(), "claude_ue5.log")
        count = lambda: open(log, encoding="utf-8", errors="replace").read().count("LogUnrealMath: Error: TMatrix<T>::InverseFast")
        try:
            yield from h.wait_ready(90); h.quiet(True)
            for bits in (0, 1):
                h.q27_cvar("rd.PlantsFull34", bits); n0 = count(); by = []
                for b in ("dinosaur steppes", "forests", "savannahs"): n1 = count(); h.gb_run(b); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40); yield from h.rwait(12.0); by.append(count() - n1)
                res["runs"].append({"full": bits, "errors": count() - n0, "by": by}); unreal.log(f"MATRIX34 {res['runs'][-1]}")
        except Exception as e: res["error"] = str(e) + traceback.format_exc()[-900:]
        done("matrix34", res, {"no_error": "error" not in res, "none_with_full_groups": len(res["runs"]) == 2 and res["runs"][1]["errors"] == 0, "shown_before": len(res["runs"]) == 2 and res["runs"][0]["errors"] > 0})

    return {"matrix34": step_matrix34, "dinos34": step_dinos34, "herds34": step_herds34, "lean34": step_lean34}
