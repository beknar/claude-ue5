"""forts33_layout: the raiders' fort and the scavengers' camp of the wasteland, five times the small ones (the user's list of 2026-12-26, docs/improvements33_plan.md, PR 6).
From the scrap kit's record (SourceArt/list33/forts33.json, blender_numpy/forts33.py: each piece's box, doors, posts, beds, in Unreal's axes, cm) the two rows of the scenery's
kinds and every house's furniture into SourceArt/list33/forts33_places.json, which 986 forts reads. A place's frame: metres, its gate at +X. Two pieces may not stand in each
other (their boxes on the ground, by separating axes), nor on a way: the gate's lane, each door's front, each post's and each work's stand.   python forts33_layout.py [picture.png]"""
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); L33 = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list33"))
K = {k[7:]: v for k, v in json.load(open(os.path.join(L33, "forts33.json"), encoding="utf-8"))["pieces"].items()}
RING = 25.3          # (the wall's middle line: 5.3 times the ground of the small ones' 11 m)


def rot(x, y, a): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); return x * c - y * s, x * s + y * c


class Place:
    def __init__(s, name): s.name = name; s.kit = []; s.solid = []; s.ways = []; s.doors = []

    def box(s, x0, y0, x1, y1, x, y, yaw):
        q = [rot(a, b, yaw) for a, b in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]; return [(a + x, b + y) for a, b in q]

    def put(s, piece, x, y, yaw=0.0, z=0.0, far=0, free=False, box=None):
        """a piece of the kit; free: it may stand where another does (a wall's neighbour, a leaf in its gate, a string of lamps over a way)"""
        b = K[piece]["box_cm"]; m, M = b["min"], b["max"]; s.kit.append(f"{piece}|{x:.3f}|{y:.3f}|{yaw % 360:.2f}|{z:g}|{far}")
        if not free: q = box or (m[0] / 100, m[1] / 100, M[0] / 100, M[1] / 100); s.solid.append((piece, s.box(*q, x, y, yaw)))
        for d in K[piece].get("doors") or []:
            h, w = d["hinge"], d["width"]; dx, dy = rot(h[0] / 100 + 1.0, (h[1] + w / 2) / 100, yaw); s.doors.append((piece, x + dx, y + dy))
        return lambda px, py: tuple(round(v, 2) for v in (x + rot(px / 100, py / 100, yaw)[0], y + rot(px / 100, py / 100, yaw)[1]))

    def way(s, what, x0, y0, x1, y1): s.ways.append((what, [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]))
    def stand(s, what, x, y, r=0.35): s.way(what, x - r, y - r, x + r, y + r)

    def check(s):
        def apart(A, B):
            for P in (A, B):
                for i in range(len(P)):
                    ax, ay = P[i][1] - P[(i + 1) % len(P)][1], P[(i + 1) % len(P)][0] - P[i][0]; a = [ax * x + ay * y for x, y in A]; b = [ax * x + ay * y for x, y in B]
                    if max(a) <= min(b) + 1e-6 or max(b) <= min(a) + 1e-6: return True
            return False
        bad = [(a[0], b[0]) for i, a in enumerate(s.solid) for b in s.solid[i + 1:] if not apart(a[1], b[1])]
        bad += [(w[0], a[0]) for w in s.ways for a in s.solid if w[0] != a[0] + "'s door" and not apart(w[1], a[1])]          # (a door's front is on its own ramp)
        bad += [("out of the ring", a[0]) for a in s.solid if max(math.hypot(*p) for p in a[1]) > RING - 1.75]
        assert not bad, (s.name, bad)


def ring(p, wall, half_gate, stairs=()):
    """wall sections round the ring from one side of the gate to the other, 4 cm apart at their front corners; half_gate: the angle its own end takes"""
    a = math.degrees(math.atan2(2.0, RING)); first = half_gate + a; n = round((360 - 2 * first) / (2 * a + 0.09)) ; step = (360 - 2 * first) / n; gap = (step - 2 * a) * math.pi / 180 * RING * 100
    if gap < 0: n -= 1; step = (360 - 2 * first) / n; gap = (step - 2 * a) * math.pi / 180 * RING * 100
    assert 0 <= gap < 22, (p.name, "the ring does not close", gap); posts = []
    for i in range(n + 1):
        t = first + i * step; x, y = RING * math.cos(math.radians(t)), RING * math.sin(math.radians(t)); q = "Fort_WalkStair" if i in stairs else wall
        f = p.put(q, x, y, t, far=1, free=True); posts.append((f, t))
        if i in stairs: sx, sy = f(-186, 270); p.stand("a stair's foot", sx, sy, 0.5)
    print(f"{p.name}: {n + 1} sections, step {step:.3f} deg, {gap:.1f} cm apart"); return posts


def furnish(name):
    """a house's furniture in its own frame: its bunks where the kit left room, a table and a bench, lockers and things that open along its walls, the door's way kept"""
    v = K[name]; r = v["room"]; x0, y0, x1, y1 = (r[k] for k in ("x0", "y0", "x1", "y1")); out = []; used = []
    for d in v.get("doors") or []: h, w = d["hinge"], d["width"]; used.append((h[0] - 190, h[1] + min(w, 0) - 10, h[0] + 60, h[1] + max(w, 0) + 10))
    def fits(b): return b[0] >= x0 + 4 and b[1] >= y0 + 4 and b[2] <= x1 - 4 and b[3] <= y1 - 4 and all(b[2] <= u[0] or b[0] >= u[2] or b[3] <= u[1] or b[1] >= u[3] for u in used)
    def lay(piece, x, y, yaw, size, kind="", room=0, sure=False):
        """size: (front to back, across) at yaw 0; room: cm kept free before its front"""
        c, s = rot(1, 0, yaw); hx, hy = (size[0] / 2, size[1] / 2) if abs(c) > 0.5 else (size[1] / 2, size[0] / 2); b = [x - hx, y - hy, x + hx, y + hy]
        if not (sure or fits(b)): return False
        w = list(b); i = 2 if c > 0.5 else 0 if c < -0.5 else 3 if s > 0.5 else 1; w[i] += room if i > 1 else -room; used.append(w); out.append(f"{piece}|{x:.0f}|{y:.0f}|{yaw % 360:g}" + (f"|{kind}" if kind else "")); return True
    for b in v.get("beds") or []: lay("Bed", b[0], b[1], b[3], (205, 98), sure=True)          # (where the kit left room for it, measured there)
    def along(piece, size, kind="", room=60, walls=("back", "left", "right", "front")):
        """the first free place along a wall, its back to it"""
        for w in walls:
            yaw = {"back": 0, "left": 90, "right": 270, "front": 180}[w]; lo, hi = (y0, y1) if w in ("back", "front") else (x0, x1); q = lo + size[1] / 2 + 6
            while q <= hi - size[1] / 2 - 6:
                x, y = {"back": (x0 + size[0] / 2 + 6, q), "front": (x1 - size[0] / 2 - 6, q), "left": (q, y0 + size[0] / 2 + 6), "right": (q, y1 - size[0] / 2 - 6)}[w]
                if lay(piece, x, y, yaw, size, kind, room): return True
                q += 12
        return False
    if name == "BossHall":
        t = v["throne"]; assert lay("W33.Throne", t[0], t[1], t[3], (130, 255), room=120, sure=True); out.append("Chest|250|385|180|chest"); assert lay("TableLong", -60, 190, 90, (200, 240)); along("Chest", (70, 100), "chest"); along("Crate", (80, 80), "crate"); along("W33.Locker", (75, 95))
    elif name == "Bunkhouse": [along("W33.Locker", (75, 95), walls=("front", "right", "left")) for _ in range(3)]; along("Chest", (70, 100), "chest", walls=("front",)); lay("TableLong", 90, -190, 0, (210, 245))
    elif name in ("Cookhouse", "Workshop", "MechShed"): along("Barrel", (75, 75), "barrel", walls=("left", "right")); along("Crate", (80, 80), "crate", walls=("right", "left"))
    elif name == "HealTent": return []
    else:
        along("Crate", (80, 80), "crate"); along("Barrel", (75, 75), "barrel")
        for tx, ty in ((x * 20, y * 20) for x in range(-12, 13) for y in range(-15, 16)):
            if (x1 - x0) > 300 and lay("TableLong", tx, ty, 0, (200, 245)): break
        else: along("Bench", (70, 212), room=30)
        if name.startswith("House"): along("W33.Locker", (75, 95))
    return out


def fort():
    p = Place("the raiders' fort"); gx = RING - 0.41; p.put("Fort_GateHouse", gx, 0, far=1, free=True)
    for h, yaw in ((214, -90), (-214, 270)): p.put("Fort_GateLeaf", gx - 1.13, h / 100, yaw, free=True)          # (both stand open)
    W = ring(p, "Fort_WallWalk", math.degrees(math.atan2(4.85, gx)), stairs=(1, 11, 22, 33)); p.way("the gate's lane", 6.0, -2.4, 22.0, 2.4)
    hall = p.put("BossHall", -13.6, 0.0, 0, far=1); p.put("Bunkhouse", 2.6, -15.4, 90, far=1); shop = p.put("Workshop", 1.6, 15.6, 270, far=1); cook = p.put("Cookhouse", -9.9, -13.2, 52, far=1)
    T = [p.put("Fort_TowerClimb", 18.0 * math.cos(math.radians(a)), 18.0 * math.sin(math.radians(a)), a, far=1) for a in (38, -38, 139)]
    cage = p.put("Cage", -4.6, 9.2, 300); p.put("FuelStore", 10.0, 8.0, 230); p.put("Generator", 9.6, -10.6, 135); p.put("Flag", -5.4, -6.9, 0); p.put("Dummy", 8.6, -7.2, 120); p.put("Dummy", 11.4, -5.6, 140)
    p.put("FireBarrels", 1.5, 0.0, 0); p.put("Bench", 4.6, 3.0, 220); p.put("Bench", 4.4, -3.4, 140); p.put("Bench", -2.0, 3.6, 300)
    P = []          # "<kind>|x|y|z|yaw|hold|name|health"
    def post(kind, x, y, z=0, yaw=0, hold=0, name="", hp=1): P.append(f"{kind}|{x:g}|{y:g}|{z:g}|{yaw % 360:g}|{hold}|{name}|{hp:g}"); z or p.stand(f"post {len(P)}", x, y)
    post("Raider_Shotgun32", -5.6, -1.0, name="Marrow Vance", hp=3.0)
    for k, x, y, a in (("Raider_Axe32", 6.6, 1.2, 0), ("Raider_Axe32", 6.4, -1.4, 0), ("Raider_Rifle32", 3.2, 5.6, 330), ("Raider_Shotgun32", -2.6, -4.6, 20), ("Raider_Axe32", 8.0, 4.6, 300), ("Raider_Rifle32", 13.4, -3.2, 0)): post(k, x, y, yaw=a)
    for y in (-150, 150): post("Raider_Rifle32", round(gx - 0.65, 2), y / 100, 3.5, 0, 1)
    for f, a in zip(T, (38, -38, 139)): x, y = f(145, 170 if a != -38 else -170); post("Raider_Rifle32", x, y, 5.0, a, 1)
    for i in (6, 17, 28): f, t = W[i]; x, y = f(-62, 0); post("Raider_Rifle32", x, y, 2.0, t, 1)
    for w, x, y in p.doors: p.stand(w + "'s door", x, y, 0.5)
    p.check()
    return p, dict(name="w33_fort", title="Raiders' fort", big="w32_fort_raiders", text="a town's worth of car doors stood on end; there is a rifle on every tower, and they have all seen you", guards=len(P), posts=P, homes=0, spots=[], folk=[],
        uses=["do=loot;x=%g;y=%g;r=2.4;verb=search;what=raiders' stores;things=@rusty|1|2|0.8,Tin of Beans|1|4|0.8,Scrap Metal|2|5|0.9,Canteen of Water|1|3|0.8" % (11.6, 9.4), "do=loot;x=%g;y=%g;r=2.2;verb=search;what=the cage;things=Tin of Beans|1|2|0.5,Old Battery|1|2|0.6,@rusty|1|1|0.4" % (cage(60, -200))],
        loot="@rusty|1|2|0.9;Engine Part|1|3|0.8;Old Battery|1|2|0.7;Spent Cartridges|3|8|0.9", keepers="Raider_Rifle32+Raider_Axe32+Raider_Shotgun32",
        parts=["L=clear;r=27"] + [f"L=at;fx=fire;x={1.5 + a / 100:.2f};y={b / 100:.2f};z=0.8;s=0.4" for a, b, _ in K["FireBarrels"]["fires"]] + ["L=at;box=Chest;x=-7.0;y=5.4;yaw=fixed", "L=at;box=Chest;x=12.4;y=-8.4;yaw=fixed", "L=at;box=Crate;x=6.9;y=8.9;yaw=fixed", "L=at;p=p32_Car_Pickup#;x=-1.2;y=-20.5;s=1;yaw=fixed;yawadd=5;sink=3",
               "L=at;p=p32_JunkHeap_A#;x=-19.3;y=9.9;s=0.7;yaw=rand;sink=4", "L=at;p=p32_JunkHeap_B#;x=32.5;y=11;s=0.9;yaw=rand;sink=4", "L=at;p=p32_Car_Burnt#;x=33;y=-9;s=1;yaw=fixed;yawadd=60;sink=6", "L=at;p=p32_TyreStack#;x=29.5;y=5.2;s=1;yaw=rand;sink=2", "L=at;p=p32_Barrel#;x=5.4;y=-9.6;s=1;yaw=rand;sink=2"][:12])


def camp():
    p = Place("the scavengers' camp"); po = 2.48
    for s in (1, -1): p.put("VillageGatePost", math.sqrt(RING ** 2 - po ** 2), s * po, 0, far=1, free=True)
    for s, yaw in ((1, 270), (-1, 270)): p.put("VillageGateLeaf", math.sqrt(RING ** 2 - po ** 2) - 0.2, s * (po - 0.2), yaw, free=True)
    ring(p, "VillageWall", math.degrees(math.atan2(po + 0.42, RING))); p.way("the gate's lane", 6.0, -1.9, 22.0, 1.9); at = lambda a, r: (r * math.cos(math.radians(a)), r * math.sin(math.radians(a)))
    for n, a in (("Home_Container", 62), ("Home_Cars", 98), ("Home_Tarp", 134), ("Home_Tarp", -62), ("Home_Container", -98), ("Home_Cars", -134)): p.put(n, *at(a, 19.4 if n != "Home_Tarp" else 18.6), a + 180, far=1)
    shed = p.put("MechShed", -19.0, 0.0, 0, far=1); tent = p.put("HealTent", 16.0, -8.6, 125, far=1); mkt = p.put("MarketStand", 14.4, 7.6, 205); kit = p.put("CampKitchen", -8.6, 4.4, 330); still = p.put("WaterStill", 4.8, 10.2, 265)
    gard = p.put("Garden", -7.8, -6.8, 40); g2 = p.put("Garden", 2.6, -9.6, 90); pump = p.put("HandPump", 9.2, -6.0, 135); mast = p.put("RadioMast", -2.0, 11.2, 90, far=1); p.put("SolarPanels", -13.6, -5.4, 90)
    p.put("FireBarrels", 0, 0, 30); b1 = p.put("Bench", 3.3, 1.9, 210); b2 = p.put("Bench", -1.2, 3.8, 285); b3 = p.put("Bench", -1.4, -3.8, 70); p.put("LampString", 8.6, 0.0, 0, free=True); p.put("LampString", -5.6, 0.2, 0, free=True)
    S = []
    def work(kind, x, y, yaw): S.append(f"{kind}|{x:g}|{y:g}|{yaw % 360:g}"); p.stand("work " + kind, x, y, 0.3)
    q = pump(-160, 0); work("well", *q, 135); q = kit(45, -120); S.append(f"oven|{q[0]:g}|{q[1]:g}|{(330 + 180) % 360}"); q = shed(500, 120); work("anvil", *q, 180); q = gard(205, 20); work("field", *q, 40 + 180); q = g2(205, 20); work("field", *q, 90 + 180); q = mkt(190, 40); work("cart", *q, 205 + 180)
    work("chop", -14.6, 6.4, 90); work("chat", 2.9, -2.6, 135); work("chat", -3.4, -0.6, 0); work("chat", 5.6, 4.6, 200); work("play", 6.8, -2.9, 180); work("play", -5.4, -2.6, 0)
    for f, a in ((b1, 210), (b2, 285), (b3, 70)): x, y = f(0, 45); S.append(f"bench|{x:g}|{y:g}|{a}")
    F = []
    def folk(d, title, lines, f, px, py, yaw, extra=""): x, y = f(px, py) if f else (px, py); F.append(f"{d}|{title}|{'/'.join(lines)}|{x:g}|{y:g}|{yaw % 360:g}" + extra)
    W = json.load(open(os.path.join(L33, "waste33.json"), encoding="utf-8"))
    folk("WasteFolk32_1", "Trader", ["Easy. We shoot at the ones who shoot first.", "Water is worth more than anything you are carrying.", "The dead ones hear an engine from a mile off. So walk."], mkt, -35, 0, 205)
    folk("Waste33Woman_2", "Healer", ["Sit down before you fall down.", "Everything in this tent was boiled twice. That is more than you can say.", "Mutant bites I can clean. Mutant spit you wash off yourself, and quickly."], tent, 30, 30, 125)
    folk("WasteFolk32_2", "Mechanic", ["Everything out here ran once. Bring me a battery and I will be glad of it.", "Those war rigs are all engine and no brakes. Hit the wheels."], shed, -85, 90, 0, "|anvil")
    folk("WasteFolk32_3", "Old scavenger", ["There was a city on that horizon when I was small. Now there is only the horizon.", "We were nine when we put up the first wall. Count us now."], b3, 0, -45, 70)
    for i, s in enumerate((1, -1)): folk(f"Waste33Guard_{i + 1}", "Gate guard", W["camp_guards"][i::2], None, RING + 1.6, s * 3.3, 0)
    for w, x, y in p.doors: p.stand(w + "'s door", x, y, 0.5)
    sx, sy = mkt(185, -50); hx, hy = tent(120, 0); fx, fy = 2.2, -1.6
    p.check()
    return p, dict(name="w33_camp", title="Scavengers' camp", big="w32_fort_camp", text="a wall of doors round a street of tin houses; somebody is singing, and somebody on the gate is counting your blades", guards=0, posts=[], homes=6, spots=S, folk=F, loot="", keepers="",
        uses=[f"do=store;x={sx:.2f};y={sy:.2f};r=2.4;verb=trade with;what=scavengers", f"do=heal;x={hx:.2f};y={hy:.2f};r=2.2;verb=be treated by;what=the camp's healer;reuse=600;text=She cleans what needs cleaning and does not ask who did it. You sleep an hour on the cot.", f"do=heal;x={fx};y={fy};r=1.6;verb=rest at;what=scavengers' fire;reuse=600;text=Somebody hands you a tin and a spoon. You sleep an hour with your back to a car door."],
        parts=["L=clear;r=27"] + [f"L=at;fx=fire;x={rot(a / 100, b / 100, 30)[0]:.2f};y={rot(a / 100, b / 100, 30)[1]:.2f};z=0.8;s=0.4" for a, b, _ in K["FireBarrels"]["fires"]] + ["L=at;p=p32_JunkHeap_B#;x=-3.0;y=-21.0;s=0.6;yaw=rand;sink=4", "L=at;p=p32_Car_Pickup#;x=32;y=9.5;s=1;yaw=fixed;yawadd=20;sink=4", "L=at;p=p32_Barrel#;x=12.2;y=10.6;s=1;yaw=rand;sink=2", "L=at;p=p32_TyreStack#;x=-14.2;y=-1.9;s=1;yaw=rand;sink=2"])


def picture(ps, f):
    from PIL import Image, ImageDraw
    im = Image.new("RGB", (1500, 760), (196, 180, 152)); d = ImageDraw.Draw(im)
    for i, (p, r) in enumerate(ps):
        X = lambda q: (375 + 750 * i + q[0] * 13.5, 380 - q[1] * 13.5 * -1)
        for l in p.kit:
            n, x, y, yaw = l.split("|")[:4]; b = K[n]["box_cm"]; d.polygon([X(q) for q in p.box(b["min"][0] / 100, b["min"][1] / 100, b["max"][0] / 100, b["max"][1] / 100, float(x), float(y), float(yaw))], outline=(60, 50, 40), fill=(150, 110, 80))
        for n, q in p.solid: c = X((sum(a for a, _ in q) / 4, sum(b for _, b in q) / 4)); d.text((c[0] - 25, c[1] - 5), n[:13], fill=(255, 255, 255))
        for n, q in p.ways: d.polygon([X(a) for a in q], outline=(200, 30, 30))
        for l in r["posts"] + r["folk"]: v = l.split("|"); k = 1 if r["posts"] else 3; x, y = X((float(v[k]), float(v[k + 1]))); d.ellipse([x - 4, y - 4, x + 4, y + 4], fill=(220, 30, 30))
    im.save(f)


if __name__ == "__main__":
    ps = [fort(), camp()]; H = {n: furnish(n) for n in K if K[n].get("room") and n != "HealTent"}; out = []
    for p, r in ps: r.update(biomes=["wasteland"], weight=0, radius=27.0, rise=3.6, mark="fort" if r["posts"] else "scrapcamp", reach=31, kit=p.kit); out.append(r)
    json.dump({"_note": "written by blender_numpy/forts33_layout.py from forts33.json; read by 986 forts", "kinds": out, "furniture": H}, open(os.path.join(L33, "forts33_places.json"), "w", encoding="utf-8", newline="\n"), ensure_ascii=False, indent=1)
    for n, v in H.items(): print(n, v)
    print({r["name"]: [len(r["kit"]), len(r["posts"]), len(r["folk"]), len(r["spots"])] for r in out})
    if len(sys.argv) > 1: picture(ps, sys.argv[1])