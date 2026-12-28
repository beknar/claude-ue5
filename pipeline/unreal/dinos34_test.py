"""dinos34_test: the wilderness test's steps dinos34 and herds34 (the list of 2026-12-28, PR 16: RD/RDList34g.cpp, 987 dinos). Imported by 888_wilderness_test.py, whose
globals it is given; not run by itself. In the editor: 884's runner ... 888 dinos34 -Light, then 888 herds34 -Light.

dinos34   the table whole (every kind's mesh, clips, blows' times, bones, levels of detail, materials and loot, loaded one after another); then a sample of kinds of every
          family (dinos34=<Model>+<Model> these, dinos34=all every kind on the ground: some 40 minutes): on the ground at its size, its walk or run without a slip, its blow
          lands on her or (those that flee) it runs from her when she strikes it, dead it lies down; two pictures each, standing and dead, looked at apart; pterosaurs
          standing and flying, one frightened takes off; water birds on their water's face; dragonflies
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
        """the gentlest of the spots round her, dry and of the steppes 20 m each way"""
        p0 = her(); best = None
        for i in range(-reach, reach + 1):
            for j in range(-reach, reach + 1):
                x, y = p0.x / 100 + step * i, p0.y / 100 + step * j; q = [h.sample(x + 20 * a, y + 20 * b) for a in (-1, 0, 1) for b in (-1, 0, 1)]
                if any(s["water"] or s["biome"] != "dinosaur steppes" for s in q): continue
                s = max(k["h"] for k in q) - min(k["h"] for k in q)
                if best is None or s < best[0]: best = (s, x, y)
        assert best, "no open ground in the steppes here"; return best

    def slip(rows):
        """rows: (body x, y, [(foot x, y, z over the ground)...]) a frame while it went: how far its planted feet moved against how far it went (0: they hold the ground; about 1: they
        are carried along with it)"""
        if len(rows) < 12: return None
        gone = held = 0.0
        for f in range(len(rows[0][2])):
            z = sorted(r[2][f][2] for r in rows); lo, hi = z[len(z) // 20], z[-1 - len(z) // 20]; top = lo + 0.2 * max(hi - lo, 1.0)
            for a, b in zip(rows, rows[1:]):
                d = math.hypot(b[0] - a[0], b[1] - a[1])
                if d < 0.3 or d > 60.0 or a[2][f][2] > top or b[2][f][2] > top: continue
                gone += d; held += math.hypot(b[2][f][0] - a[2][f][0], b[2][f][1] - a[2][f][1])
        return round(held / gone, 3) if gone > 60.0 else None

    def one(k, hx, hy, tier, res):
        """a kind on the ground, 9 m or more before her"""
        g = G["gen"]; c = h.cb(); e = res[k["model"]] = {"family": k["family"]}; far = max(7.0, k["length"] / 100.0 * 1.3, k["height"] / 55.0); h.quiet(True); h.ground_put(hx, hy); c.set_health(c.get_max_health())
        m = g.spawn_test_dino34(k["name"], hx + far, hy, tier, 0.0)
        if m is None: e["missing"] = True; return
        try:
            yield from h.rwait(1.2); q = m.get_actor_location(); face(q); m.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=math.degrees(math.atan2(her().y - q.y, her().x - q.x)) + 60.0), True)
            G["pawn"].set_actor_hidden_in_game(True); yield from h.rwait(0.4); b = [n for n in bones(m) if str(n).lower() != "root"]; feet = [n for n in b if str(n).startswith(("foot", "toe"))]; gz = lambda n: m.mesh.get_socket_location(n).z - g.wild_ground_z(m.mesh.get_socket_location(n))
            bx = m.mesh.get_skinned_asset().get_bounds().box_extent; e.update(mesh_cm=round(2 * bx.z * abs(m.mesh.get_world_scale().z)), built_cm=round(k["height"]), low_bone_cm=round(min(gz(n) for n in b), 1), health=round(m.get_max_health()), clip=str(h.b32_line(m)["clip"]), title=str(m.get_editor_property("title")))
            e["picture"] = bool((yield from h.shot_wait13("d34_" + k["model"].lower(), sec=8.0))); G["pawn"].set_actor_hidden_in_game(False); h0 = max(z for z in (gz(n) for n in b))
            # ---- let at her (a peaceful one struck first); those that flee run from her
            h.quiet(False); flees = k["flees"]; hits = 0; loss = 0.0; rows = []; clips = set(); d0 = h.b32_dist(her(), m.get_actor_location()); t0 = h.now(); most = 7.0 if flees else min(60.0, 12.0 + 100.0 * far / max(60.0, k["run"] or k["walk"])); last = c.get_health()
            if flees or k["herd"]["passive"]: m.apply_damage(max(1.0, 0.02 * m.get_max_health()), G["pawn"])
            while h.now() - t0 < most and hits < 2 and not m.is_dead():
                x = c.get_health()
                if x < last - 0.01: hits += 1; loss += last - x
                c.set_health(c.get_max_health()); last = c.get_health(); l = m.get_actor_location(); ln = h.b32_line(m); clips.add(str(ln["clip"])); face(l)
                if "Walk" in str(ln["clip"]) or "Run" in str(ln["clip"]): rows.append((l.x, l.y, [(p.x, p.y, p.z - g.wild_ground_z(p)) for p in (m.mesh.get_socket_location(n) for n in feet)]))
                yield
            e.update(hits=hits, loss=round(loss, 1), went_off_cm=round(h.b32_dist(her(), m.get_actor_location()) - d0), slip=slip(rows), frames_going=len(rows), clips=sorted(clips))
            # ---- dead: it lies lower than it stood, on the ground
            h.quiet(True); m.apply_damage(1e8, G["pawn"]); yield from h.rwait(max(3.2, k["seconds"].get("Death", 3.0) + 0.6)); e["dies"] = bool(m.is_dead()); z = [gz(n) for n in b]; e["lies"] = round(max(z) / max(h0, 1.0), 2); e["dead_low_cm"] = round(min(z), 1)
            q = m.get_actor_location(); h.ground_put(q.x / 100 - far, q.y / 100); face(q, -10); G["pawn"].set_actor_hidden_in_game(True); e["death_picture"] = bool((yield from h.shot_wait13("d34_" + k["model"].lower() + "_dead", sec=8.0)))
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
                # ---- water birds: the nearest herd of a kind that swims with still water by it, within 5 km
                p = her(); x, y = p.x / 100, p.y / 100; best = None
                for d in range(0, 6):
                    for u in range(-d, d + 1):
                        for v in range(-d, d + 1):
                            if max(abs(u), abs(v)) != d: continue
                            for q in herds(x + 1000 * u, y + 1000 * v, 500):
                                if q["way"] == "waterbird" and q["pond"] >= 6 and q["n"] >= 3 and next(k for k in K if k["name"] == q["kind"])["waterline"] > 0 and best is None: best = q
                            yield
                    if best: break
                w = res["water_birds"] = {"found": bool(best)}
                if best:
                    w.update(kind=best["kind"], n=best["n"], pond_m=best["pond"]); g.wild_put_her(best["cx"] - 45, best["cy"]); yield from h.wait_chunks(30, 50); yield from h.wait_cover16(40); h.quiet(True); mine = lambda: [q for q in air() if q["herd"] == best["id"]]; yield from h.laid32(lambda: len(mine()) >= 2, 40.0); L = mine()
                    w.update(swimming=len(L), off_the_face_cm=[round(q["over_water"] + q["waterline"], 1) for q in L], clips=sorted({q["clip"] for q in L}))
                    if L: q = L[0]; face(unreal.Vector(q["x"], q["y"], q["z"]), -8); w["picture"] = bool((yield from h.shot_wait13("d34_waterbirds", sec=8.0)))
            res["state"] = state()
        except Exception as x: res["error"] = str(x) + traceback.format_exc()[-900:]
        finally: h.q27_cvar("rd.Herds32", 1); put_back(hour0, start, heat)
        W = res["kinds"]; ok = {k: e for k, e in W.items() if not e.get("missing")}; R = {k["model"]: k for k in K}; fl = [k for k in ok if R[k]["flees"]]; fi = [k for k in ok if not R[k]["flees"]]; allof = lambda f: bool(ok) and all("slip" in e and f(k, e) for k, e in ok.items())
        # (a slip only of those that went far enough to be read; which they are stands in the record)
        slips = {k: e["slip"] for k, e in ok.items() if e.get("slip") is not None}; res["slip_most"] = max(slips.values(), default=None); res["slip_read"] = len(slips)
        conds = {"no_error": "error" not in res, "all_there": len(ok) == len(pick) > 0, "their_size": allof(lambda k, e: 0.7 * e["built_cm"] <= e["mesh_cm"] <= 1.7 * e["built_cm"]), "on_the_ground": allof(lambda k, e: -15 <= e["low_bone_cm"] <= 45), "a_clip_plays": allof(lambda k, e: e["clip"] not in ("", "None", "-")),
                 "its_name": allof(lambda k, e: R[k]["title"] in e["title"]), "no_slip": len(slips) >= max(1, len(ok) // 3) and max(slips.values()) <= 0.5, "each_hurts_her": all(ok[k].get("hits", 0) >= 1 for k in fi), "the_others_flee": all(ok[k].get("went_off_cm", 0) > 200 for k in fl), "each_dies": allof(lambda k, e: e.get("dies")),
                 "each_lies_down": allof(lambda k, e: e.get("lies", 9) < 0.85 and -40 <= e["dead_low_cm"] <= 45), "pictures": allof(lambda k, e: e.get("picture") and e.get("death_picture"))}
        if "table" in res or not a: t = res.get("table", {}); conds["the_table"] = t.get("in_the_game") == len(K) and t.get("companies") == len(J["companies"]) and not t.get("bad")
        if not a:
            p, d, w = res.get("pterosaurs", {}), res.get("dragonflies", {}), res.get("water_birds", {})
            conds.update(pterosaurs_fly=p.get("flying", 0) >= 2 and bool(p.get("over_ground_cm")) and p["over_ground_cm"][0] > 800 and min(p.get("moved_cm") or [0]) > 100, pterosaurs_stand_and_take_off=p.get("standing", 0) >= 1 and p.get("took_off", 0) >= 1 and p.get("climbing") is True, dragonflies=d.get("flying", 0) >= 5 and 0 < (d.get("over_ground_cm") or [0])[0] and d["over_ground_cm"][1] < 400,
                         water_birds_swim=w.get("swimming", 0) >= 2 and all(abs(v) <= 2 for v in w["off_the_face_cm"]))
        done("dinos34", res, conds)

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
        conds = {"no_error": "error" not in res, "found_more_often": c.get("herds", 0) >= 2 * max(1, c.get("list32", 0)), "many_kinds": c.get("kinds", 0) >= 60, "most_families": len(c.get("families", {})) >= 13, "none_in_the_water": c.get("in_the_water") == 0, "more_met_on_the_way": on.get("herds_met", 0) >= max(6, 2 * off.get("herds_met", 0)), "kinds_met": on.get("kinds_met", 0) >= 8,
                 "none_with_0": off.get("new_bodies_most") == 0 and off.get("air_most") == 0, "bodies_capped": 0 < on.get("bodies_most", 0) <= MOST + 4 and on.get("air_most", 99) <= MOST_AIR + 4, "nothing_missing": st.get("bad") == 0, "its_own_time": 0 < st.get("tick_ms", 0) < 1.0}
        done("herds34", res, conds)

    return {"dinos34": step_dinos34, "herds34": step_herds34}
