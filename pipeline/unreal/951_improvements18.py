"""The list of 2026-11-27 (docs/improvements18.txt; the plan docs/improvements18_plan.md) on `brokenspire`:

    951_improvements18.py windows   phase 3: Closed Structures' windows boarded. Every window piece of the towns' kits (Town.<style>_WallWindow
                                    and _WallWindow2, Holy., Forge., Mage.) and every wild village house mesh is measured once: its triangles
                                    are laid flat on the wall's plane on a 2 cm grid and the enclosed holes found (an opening: a hole the
                                    piece's own faces surround, its bottom over the floor). The openings go to the generator
                                    (WindowHoles18: a piece's in its piece frame, out +X; a house mesh's in the mesh's own frame with the
                                    side's way out) and to SourceArt/list18/windows18.json, for RD/RDList18b.cpp to board them.

    951_improvements18.py stalls    phase 4: the squares' stands of twenty designs a style (SourceArt/list18/stalls18.json): each design's
                                    parts written as pieces (Stall18.<design>.<n>: a pack's mesh, a Blueprint (the Docks' stands as the town's
                                    own Town.Stall1-3), or the engine's cube in a Heaven material) in the stand's frame, each design laid once in
                                    the editor's world and measured (one wider than the 2.6 m square drawn in), the designs and their trades on
                                    the generator (StallDesigns18); every trade suited by three or more of each style (asserted)

    951_improvements18.py gates     phase 5: the towns' gates of 20 medieval and 4 modern designs (SourceArt/list18/gates18.json): each frame and
                                    leaf part a piece (Gate18.<design>.f<n> / .l<n>; the first design's leaf the town's own Town.Gate), each part
                                    measured alone in the editor's world: one over the passage takes no collision, every part's box outside it a
                                    hidden Town.Collider; the wall's cut clamped to the frame's reach; the designs on the generator (GateDesigns18),
                                    the saved town built again (gates18_measured.json)

    951_improvements18.py tents     phase 6: the wilds' tent spots' designs (SourceArt/wilderness/tents18.json) on the generator (TentDesigns18),
                                    their new pieces as t18_<piece>#<n> by wild_tables.lay_table
    951_improvements18.py tents_survey <dir>   their new pieces measured and pictured alone, from four sides, before their fronts are set

    951_improvements18.py giants    phase 7: the giants (SourceArt/wilderness/giants18.json) on the generator (GiantKinds18): monster kinds of the map by
                                    name with their heights, the peaceful elephant's kind made from the Troll's (appended, weight 0, band 99)

Run on the editor with any level open: it opens brokenspire and saves it."""
import sys, gc, json, os, math
import unreal

EAL = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
OUT = os.path.join(unreal.Paths.project_dir(), "SourceArt", "list18", "windows18.json")
REPORT = []
CELL = 2.0
BAND = 60.0


def tris_of(mesh, xf=None):
    """the mesh's triangles (LOD 0, every section) as lists of three (x, y, z), through xf if given"""
    out = []
    for s in range(mesh.get_num_sections(0)):
        r = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, s)
        vs, ts = r[0], r[1]
        P = [xf.transform_location(v) if xf else v for v in vs]
        P = [(p.x, p.y, p.z) for p in P]
        for i in range(0, len(ts) - 2, 3):
            out.append((P[ts[i]], P[ts[i + 1]], P[ts[i + 2]]))
    return out


def reveal(tris, u_of, v_of, x_of, h, ring=15.0):
    """the faces round a hole (within ring cm of its rectangle, not inside it): their range along the wall's normal, the opening's two
    faces (inner, outer)"""
    u0, u1, v0, v1 = h[:4]
    xs = []
    for t in tris:
        cu = sum(u_of(p) for p in t) / 3.0; cv = sum(v_of(p) for p in t) / 3.0
        if u0 - ring <= cu <= u1 + ring and v0 - ring <= cv <= v1 + ring and not (u0 + 2 < cu < u1 - 2 and v0 + 2 < cv < v1 - 2):
            xs += [x_of(p) for p in t]
    return (min(xs), max(xs)) if xs else None


def holes(tris, u_of, v_of, keep=None, min_area=900.0):
    """triangles laid flat by (u, v) on a CELL grid; the empty regions the faces surround (not touching the grid's edge), as
    (u0, u1, v0, v1, area cm2)"""
    tt = [t for t in tris if keep is None or keep(t)]
    if not tt: return []
    us = [u_of(p) for t in tt for p in t]; vs = [v_of(p) for t in tt for p in t]
    u0, v0 = min(us) - CELL, min(vs) - CELL
    nu, nv = int((max(us) - u0) / CELL) + 3, int((max(vs) - v0) / CELL) + 3
    full = bytearray(nu * nv)
    for t in tt:
        a = [((u_of(p) - u0) / CELL, (v_of(p) - v0) / CELL) for p in t]
        (ax, ay), (bx, by), (cx, cy) = a
        den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        i0, i1 = int(min(ax, bx, cx)), int(max(ax, bx, cx)) + 1
        j0, j1 = int(min(ay, by, cy)), int(max(ay, by, cy)) + 1
        if abs(den) < 1e-6:
            # (a face edge on to the plane: its line's cells)
            n = max(i1 - i0, j1 - j0, 1) * 2
            for (px, py), (qx, qy) in ((a[0], a[1]), (a[1], a[2]), (a[0], a[2])):
                for k in range(n + 1):
                    x, y = px + (qx - px) * k / n, py + (qy - py) * k / n
                    if 0 <= int(x) < nu and 0 <= int(y) < nv: full[int(x) * nv + int(y)] = 1
            continue
        for i in range(max(0, i0), min(nu, i1 + 1)):
            for j in range(max(0, j0), min(nv, j1 + 1)):
                x, y = i + 0.5, j + 0.5
                l1 = ((by - cy) * (x - cx) + (cx - bx) * (y - cy)) / den
                l2 = ((cy - ay) * (x - cx) + (ax - cx) * (y - cy)) / den
                if l1 >= -0.05 and l2 >= -0.05 and l1 + l2 <= 1.05: full[i * nv + j] = 1
    seen = bytearray(nu * nv); out = []
    for s in range(nu * nv):
        if full[s] or seen[s]: continue
        st = [s]; seen[s] = 1; cells = []; edge = False
        while st:
            c = st.pop(); cells.append(c); i, j = divmod(c, nv)
            if i == 0 or j == 0 or i == nu - 1 or j == nv - 1: edge = True
            for d in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
                if 0 <= d[0] < nu and 0 <= d[1] < nv:
                    k = d[0] * nv + d[1]
                    if not full[k] and not seen[k]: seen[k] = 1; st.append(k)
        area = len(cells) * CELL * CELL
        if edge or area < min_area: continue
        ii = [c // nv for c in cells]; jj = [c % nv for c in cells]
        out.append((u0 + min(ii) * CELL, u0 + (max(ii) + 1) * CELL, v0 + min(jj) * CELL, v0 + (max(jj) + 1) * CELL, area))
    return out


def piece_openings(g):
    """the towns' window pieces, in the piece frame (out +X, along Y, up Z): their openings and the wall's faces"""
    res = {}
    for name, pc in g.get_editor_property("pieces").items():
        n = str(name)
        if "WallWindow" not in n or n.startswith(("Modern", "Heaven", "Lab")): continue
        m = pc.get_editor_property("mesh")
        if not m: continue
        tr = tris_of(m, pc.get_editor_property("adjust"))
        xs = [p[0] for t in tr for p in t]
        hs = holes(tr, lambda p: p[1], lambda p: p[2])
        zmin = min(p[2] for t in tr for p in t)
        hs = [h for h in hs if h[2] > zmin + 30.0 and h[1] - h[0] >= 20.0 and h[3] - h[2] >= 20.0]
        hl = []
        for h in sorted(hs, key=lambda h: -h[4]):
            rv = reveal(tr, lambda p: p[1], lambda p: p[2], lambda p: p[0], h) or (min(xs), max(xs))
            hl.append([round(v, 1) for v in h[:4]] + [round(rv[0], 1), round(rv[1], 1)])
        res[n] = {"mesh": m.get_path_name(), "x_in": round(min(xs), 1), "x_out": round(max(xs), 1), "holes": hl}
        REPORT.append(f"windows: {n}: {len(hs)} opening(s) {res[n]['holes'][:2]}, faces x {res[n]['x_in']}..{res[n]['x_out']}")
    return res


def house_openings(g):
    """the wild village houses (the places' table's house pieces, one pack mesh each): on each of the four sides, the faces in its outer
    60 cm band laid flat on the side's plane; the enclosed holes over 60 cm above the floor (doors reach the floor) are its windows"""
    res = {}
    meshes = set()
    # (the village houses' open copies that FitWildHouse furnishes (WildHouses, 916))
    for h in g.get_editor_property("wild_houses"):
        m = h.get_editor_property("mesh")
        if m: meshes.add(m)
    for m in meshes:
        tr = tris_of(m)
        P = [p for t in tr for p in t]
        bx = (min(p[0] for p in P), max(p[0] for p in P)); by = (min(p[1] for p in P), max(p[1] for p in P)); zmin = min(p[2] for p in P)
        out = []
        for side, (ax, sg) in {"+x": (0, 1), "-x": (0, -1), "+y": (1, 1), "-y": (1, -1)}.items():
            # (the mesh's outermost on that side: its dormers' and gables' openings go through it there. The ground storey's windows are
            # painted on its walls: no hole through any section of the mesh (a slice at the wall's face found only the plaster panels
            # between the beams, a storey high), so there is nothing there to see through or to board)
            edge = (bx if ax == 0 else by)[1 if sg > 0 else 0]
            keep = lambda t, ax=ax, edge=edge: all(abs(p[ax] - edge) < BAND for p in t)
            other = 1 - ax
            hs = holes(tr, lambda p, o=other: p[o], lambda p: p[2], keep)
            band = [t for t in tr if keep(t)]
            for h in hs:
                if h[2] > zmin + 60.0 and 30.0 <= h[1] - h[0] <= 300.0 and 30.0 <= h[3] - h[2] <= 300.0:
                    rv = reveal(band, lambda p, o=other: p[o], lambda p: p[2], lambda p, a=ax: p[a], h) or (edge - 10.0 * sg, edge)
                    out.append({"side": side, "face_a": round(rv[0], 1), "face_b": round(rv[1], 1), "u0": round(h[0], 1), "u1": round(h[1], 1), "z0": round(h[2], 1), "z1": round(h[3], 1)})
        res[m.get_path_name()] = out
        REPORT.append(f"windows: house {m.get_name()}: {len(out)} window(s)")
    return res


BOARD = "/Game/CastleofEternalMist/Meshes/Beam/SM_Plank_200_B"


def board(g):
    """the plank the boards are made of, turned to the board's frame: its thinnest way X, its longest Y, the other Z, centred"""
    m = unreal.load_asset(BOARD)
    assert m, "951: the plank is missing: " + BOARD
    bb = m.get_bounding_box()
    lo, hi = bb.min, bb.max
    corners = [unreal.Vector(x, y, z) for x in (lo.x, hi.x) for y in (lo.y, hi.y) for z in (lo.z, hi.z)]
    best = None
    for p in (0, 90):
        for yw in (0, 90):
            for r in (0, 90):
                rot = unreal.Rotator(roll=r, pitch=p, yaw=yw)
                xf = unreal.Transform(rotation=rot); pts = [xf.transform_location(c) for c in corners]
                ex = [max(getattr(q, a) for q in pts) - min(getattr(q, a) for q in pts) for a in "xyz"]
                if ex[0] <= ex[2] <= ex[1] and (best is None or ex[1] - ex[0] > best[1][1] - best[1][0]):
                    mid = unreal.Vector(*[(max(getattr(q, a) for q in pts) + min(getattr(q, a) for q in pts)) / 2.0 for a in "xyz"])
                    best = (rot, ex, mid)
    assert best, "951: the plank's axes not found"
    rot, ex, mid = best
    g.set_editor_property("board_mesh18", m)
    g.set_editor_property("board_adjust18", unreal.Transform(location=unreal.Vector(-mid.x, -mid.y, -mid.z), rotation=rot, scale=unreal.Vector(1, 1, 1)))
    g.set_editor_property("board_size18", unreal.Vector(*ex))
    REPORT.append(f"windows: the board {m.get_name()}: {ex[0]:.1f} thick, {ex[1]:.1f} long, {ex[2]:.1f} wide (turned {rot})")


def windows():
    les.load_level(MAP)
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    board(g)
    data = {"pieces": piece_openings(g), "houses": house_openings(g)}
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f: json.dump(data, f, indent=1)
    holes18 = []
    for n, d in data["pieces"].items():
        for h in d["holes"]:
            w = unreal.RDWindowHole18()
            w.set_editor_property("key", n); w.set_editor_property("side", 0)
            w.set_editor_property("box", unreal.Box(unreal.Vector(h[4], h[0], h[2]), unreal.Vector(h[5], h[1], h[3])))
            holes18.append(w)
    for mp, hs in data["houses"].items():
        for h in hs:
            w = unreal.RDWindowHole18()
            w.set_editor_property("key", mp); w.set_editor_property("side", {"+x": 1, "-x": 2, "+y": 3, "-y": 4}[h["side"]])
            w.set_editor_property("box", unreal.Box(unreal.Vector(h["face_a"], h["u0"], h["z0"]), unreal.Vector(h["face_b"], h["u1"], h["z1"])))
            holes18.append(w)
    g.set_editor_property("window_holes18", holes18)
    g.modify(); les.save_current_level()
    REPORT.append(f"windows: {len(holes18)} openings on brokenspire's generator, {OUT}")
    del g


STALLS = os.path.join(unreal.Paths.project_dir(), "SourceArt", "list18", "stalls18.json")
TRADES = ["weaponsmith", "armourer", "shieldmaker", "jeweller", "potions", "food", "scribe", "bookseller", "herbalist", "tinker", "chandler", "enchanter"]
CUBE = "/Engine/BasicShapes/Cube"
HV = "/Game/RandomDungeon/Heaven"


HV_MATS = {}


def hv_material(name):
    """a material instance of Heaven's kit by its name (heaven_kit.py's); the folder read once (PR #149's review)"""
    if not HV_MATS:
        for p in EAL.list_assets(HV, recursive=True, include_folder=False):
            n = p.split("/")[-1].split(".")[0]
            if n.startswith("MI_") and n not in HV_MATS: HV_MATS[n] = p
    return unreal.load_asset(HV_MATS[name]) if name in HV_MATS else None


BP_PIECES = {}          # (a Blueprint's path: the town's own piece of it, Town.Stall1-3: its Adjust as the town has always laid it)
IDENT = unreal.Transform()


def part_piece(p, pieces):
    """a design's part: (its piece's name, the piece, its own place in the stand's frame). A pack's mesh or a Blueprint is a piece of its own
    placed by its Adjust (the place identity); a box is the engine's cube in a Heaven material, one shared piece a material
    (Stall18.Box.<material>), placed by its own transform (PR #149's review: a piece a box made a component a box)"""
    if "box" in p:
        cx, cy, cz, ex, ey, ez = p["box"]
        nm = "Stall18.Box." + p["material"]
        if nm not in pieces:
            pc = unreal.RDPiece()
            m = unreal.load_asset(CUBE); assert m, "951: the engine's cube"
            mat = hv_material(p["material"]); assert mat, "951: Heaven's material " + p["material"]
            pc.set_editor_property("mesh", m); pc.set_editor_property("material", mat)
            pc.set_editor_property("size", unreal.Vector(100, 100, 100))
            pieces[nm] = pc
        # (the engine's cube is 100 cm about its middle)
        return nm, pieces[nm], unreal.Transform(location=unreal.Vector(cx, cy, cz), rotation=unreal.Rotator(0, 0, 0), scale=unreal.Vector(ex / 50.0, ey / 50.0, ez / 50.0))
    pc = unreal.RDPiece()
    if p.get("actor") and p["mesh"].split(".")[0] in BP_PIECES:
        # (the Docks' market stands: the town's own pieces of them (882), not the draft's guess at their place (they measured 4 m across))
        src = BP_PIECES[p["mesh"].split(".")[0]]
        pc.set_editor_property("actor_class", src.get_editor_property("actor_class")); pc.set_editor_property("adjust", src.get_editor_property("adjust"))
        pc.set_editor_property("size", src.get_editor_property("size"))
        return None, pc, IDENT
    sc = p.get("scale", 1.0)
    sv = unreal.Vector(*sc) if isinstance(sc, list) else unreal.Vector(sc, sc, sc)
    xf = unreal.Transform(location=unreal.Vector(p["x"], p["y"], p["z"]), rotation=unreal.Rotator(roll=0, pitch=0, yaw=p.get("yaw", 0.0)), scale=sv)
    if p.get("actor"):
        bp = unreal.load_asset(p["mesh"]); assert bp, "951: the Blueprint " + p["mesh"]
        pc.set_editor_property("actor_class", bp.generated_class())
    else:
        m = unreal.load_asset(p["mesh"]); assert m, "951: the mesh " + p["mesh"]
        pc.set_editor_property("mesh", m)
        bb = m.get_bounding_box(); pc.set_editor_property("size", bb.max - bb.min)
        # (small goods (an apple, a jar) fade out past 50 m, as the town's other small things do)
        sz = bb.max - bb.min
        if max(sz.x * sv.x, sz.y * sv.y, sz.z * sv.z) < 60.0: pc.set_editor_property("cull_distance", 5000.0)
    pc.set_editor_property("adjust", xf)
    return None, pc, IDENT


def measure_design(parts, at):
    """the design laid in the editor's world at `at` (its parts as actors, as the town lays them: the piece's Adjust, then the part's own
    place): the union of their bounds in the stand's frame, and the actors (to take away)"""
    acts = []
    for pc, px in parts:
        xf = pc.get_editor_property("adjust") * px
        loc = xf.translation + at
        ac = pc.get_editor_property("actor_class")
        if ac:
            a = eas.spawn_actor_from_class(ac, loc, xf.rotation.rotator())
            if a: a.set_actor_scale3d(xf.scale3d)
        else:
            a = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, xf.rotation.rotator())
            a.static_mesh_component.set_static_mesh(pc.get_editor_property("mesh")); a.set_actor_scale3d(xf.scale3d)
            mt = pc.get_editor_property("material")
            if mt:
                for i in range(a.static_mesh_component.get_num_materials()): a.static_mesh_component.set_material(i, mt)
        if a: acts.append(a)
    lo = [1e9] * 3; hi = [-1e9] * 3
    for a in acts:
        o, e = a.get_actor_bounds(False)
        for k, ax in enumerate("xyz"):
            lo[k] = min(lo[k], getattr(o, ax) - getattr(e, ax) - getattr(at, ax)); hi[k] = max(hi[k], getattr(o, ax) + getattr(e, ax) - getattr(at, ax))
    return lo, hi, acts


def matchable(sd):
    """the twelve trades can each take a different design (a matching by augmenting paths, Hall's condition, not only a count a trade)"""
    owner = {}
    def try_(t, seen):
        for i, d in enumerate(sd):
            if i in seen or (d["trades"] and t not in d["trades"]): continue
            seen.add(i)
            if i not in owner or try_(owner[i], seen): owner[i] = t; return True
        return False
    return all(try_(t, set()) for t in range(12))


def stalls():
    les.load_level(MAP)
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    data = json.load(open(STALLS, encoding="utf-8"))
    pieces = {str(k): v for k, v in g.get_editor_property("pieces").items() if not str(k).startswith("Stall18.")}
    BP_PIECES.clear()
    for k in ("Town.Stall1", "Town.Stall2", "Town.Stall3"):
        ac = pieces[k].get_editor_property("actor_class") if k in pieces else None
        if ac: BP_PIECES[ac.get_path_name().split(".")[0].removesuffix("_C")] = pieces[k]
    designs, report, plain = [], [], []
    at = unreal.Vector(0, 0, 300000)
    for d in data["designs"]:
        names, parts, xfs = [], [], []
        for n, p in enumerate(d["parts"]):
            nm, pc, px = part_piece(p, pieces)
            if nm is None:
                nm = f"Stall18.{d['id']}.{n}"; pieces[nm] = pc
            names.append(nm); parts.append((pc, px)); xfs.append(px)
        lo, hi, acts = measure_design(parts, at)
        for a in acts: eas.destroy_actor(a)
        # (a design wider than the stands' 2.6 m square is drawn in about its middle, parts and places alike; the town's own stands
        # (Town.Stall1-3) keep their size: the squares have always made room for them)
        reach = max(abs(lo[0]), abs(hi[0]), abs(lo[1]), abs(hi[1]))
        k = min(1.0, 130.0 / reach) if reach > 132.0 else 1.0
        if all(p.get("actor") and p["mesh"].split(".")[0] in BP_PIECES for p in d["parts"]): k = 1.0
        if k < 1.0:
            for i, (pc, px) in enumerate(parts):
                if px is IDENT:
                    xf = pc.get_editor_property("adjust")
                    pc.set_editor_property("adjust", unreal.Transform(location=xf.translation * k, rotation=xf.rotation.rotator(), scale=xf.scale3d * k))
                else:
                    xfs[i] = unreal.Transform(location=px.translation * k, rotation=px.rotation.rotator(), scale=px.scale3d * k)
        ds = unreal.RDStallDesign18()
        ds.set_editor_property("id", d["id"]); ds.set_editor_property("modern", d["style"] == "modern")
        ds.set_editor_property("parts", [unreal.Name(n) for n in names]); ds.set_editor_property("part_xf", xfs)
        trades = [] if "any" in d["trades"] else [TRADES.index(t) for t in d["trades"]]
        ds.set_editor_property("trades", trades)
        designs.append(ds); plain.append({"modern": d["style"] == "modern", "trades": trades})
        report.append({"id": d["id"], "measured": [round(v) for v in lo + hi], "scaled": round(k, 3)})
        REPORT.append(f"stalls: {d['id']} {d['name']}: {len(d['parts'])} parts, x {lo[0]:.0f}..{hi[0]:.0f} y {lo[1]:.0f}..{hi[1]:.0f} z {lo[2]:.0f}..{hi[2]:.0f}" + (f", drawn in to {k:.3f}" if k < 1.0 else ""))
    # (every trade has a design of each style that suits it, and the twelve stands of a square can take twelve different ones)
    for style in (False, True):
        sd = [d for d in plain if d["modern"] == style]
        for t in range(12):
            n = sum(1 for d in sd if not d["trades"] or t in d["trades"])
            assert n >= 3, f"951: the {'modern' if style else 'medieval'} trade {TRADES[t]} has {n} designs"
        assert matchable(sd), f"951: the {'modern' if style else 'medieval'} designs cannot give twelve trades twelve different designs"
    g.set_editor_property("pieces", pieces)
    g.set_editor_property("stall_designs18", designs)
    # (the saved town built again: play on a fixed seed takes the saved section, whose pieces are not laid again (PR #149's review))
    g.build_start_section()
    g.modify(); les.save_current_level()
    with open(os.path.join(os.path.dirname(STALLS), "stalls18_measured.json"), "w", encoding="utf-8") as f: json.dump(report, f, indent=1)
    REPORT.append(f"stalls: {len(designs)} designs, {sum(len(d.get_editor_property('parts')) for d in designs)} parts on brokenspire's generator, "
                  f"{sum(1 for n in pieces if n.startswith('Stall18.'))} pieces; the saved town built again (run 869 before a package)")
    del g

GATES = os.path.join(unreal.Paths.project_dir(), "SourceArt", "list18", "gates18.json")


PASS_Y, PASS_Z, PASS_X = 195.0, 420.0, 150.0


def frame_colliders(gid, parts, names, xfs, pieces, at):
    """g18a's frames: each part measured alone; a part over the passage (its box across |y| < 195 below 4.2 m within 1.5 m of the wall's line)
    takes no collision (two arches stopped her in the open gate); every part's box outside the passage a hidden collider (Town.Collider, a
    1 m cube on its bottom middle: several packs' meshes have no collision, and the wall beside them had holes). The frame's reach along
    the wall on its shorter side"""
    reach = {-1: 202.0, 1: 202.0}
    names, xfs = list(names), list(xfs)
    for i, (pc, px) in enumerate(parts):
        lo, hi, acts = measure_design([(pc, px)], at)
        for a in acts: eas.destroy_actor(a)
        over = lo[1] < PASS_Y and hi[1] > -PASS_Y and lo[2] < PASS_Z and lo[0] < PASS_X and hi[0] > -PASS_X
        if over and not pc.get_editor_property("actor_class"):
            nm = str(names[i])
            # (a shared piece (a box of the stands') over the passage would keep its collision, and stop her in the open gate)
            assert nm.startswith("Gate18."), f"951 gates: {gid}'s frame part {nm} over the passage is a shared piece"
            pc.set_editor_property("collision", False)
        for sg in (-1, 1):
            y0, y1 = (max(lo[1], 202.0), hi[1]) if sg > 0 else (lo[1], min(hi[1], -202.0))
            if y1 - y0 < 5.0: continue
            if sg > 0: reach[1] = max(reach[1], hi[1])
            else: reach[-1] = max(reach[-1], -lo[1])
            cx, cy = (lo[0] + hi[0]) / 2.0, (y0 + y1) / 2.0
            names.append(unreal.Name("Town.Collider"))
            xfs.append(unreal.Transform(location=unreal.Vector(cx, cy, lo[2]), rotation=unreal.Rotator(0, 0, 0),
                                        scale=unreal.Vector(max(hi[0] - lo[0], 20.0) / 100.0, (y1 - y0) / 100.0, max(hi[2] - lo[2], 20.0) / 100.0)))
    return names, xfs, min(reach[-1], reach[1])


def gates():
    """the towns' gates' designs (SourceArt/list18/gates18.json): each frame and leaf part a piece (Gate18.<design>.f<n> / .l<n>, Heaven's boxes
    one piece a material placed by their own transform), the old gate (g01) the town's own Town.Gate as before; each design laid once in the
    editor's world and its frame's and leaf's bounds recorded; the designs on the generator (GateDesigns18) and the saved town built again"""
    les.load_level(MAP)
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    data = json.load(open(GATES, encoding="utf-8"))
    pieces = {str(k): v for k, v in g.get_editor_property("pieces").items() if not str(k).startswith("Gate18.")}
    old = pieces.get("Town.Gate"); assert old and old.get_editor_property("mesh"), "951: the town's gate piece"
    # (PR #150's review: what the stage relies on, asserted: the hidden collider piece (AddPiece skips a missing piece silently), the designs'
    # count by style)
    cb = pieces.get("Town.Collider"); assert cb and cb.get_editor_property("mesh") and cb.get_editor_property("hidden"), "951: Town.Collider, a hidden piece"
    styles = [d["style"] for d in data["designs"]]
    assert styles.count("medieval") >= 20 and styles.count("modern") >= 4, f"951 gates: {styles.count('medieval')} medieval, {styles.count('modern')} modern"
    designs, report = [], []
    at = unreal.Vector(20000, 0, 300000)
    for d in data["designs"]:
        ds = unreal.RDGateDesign18()
        ds.set_editor_property("id", d["id"]); ds.set_editor_property("modern", d["style"] == "modern")
        out = {}
        for role, key in (("f", "frame"), ("l", "leaf")):
            names, xfs, parts = [], [], []
            for n, p in enumerate(d[key]):
                assert not (role == "l" and p.get("actor")), f"951: {d['id']}'s leaf has a Blueprint (the mover lifts meshes)"
                if d["id"] == "g01" and role == "l":
                    nm, pc, px = "Town.Gate", old, IDENT          # (the gate of before, as the town has always laid it)
                else:
                    nm, pc, px = part_piece(p, pieces)
                    # (a box shares the stands' piece of its material, Stall18.Box.<material>)
                    if nm is None:
                        nm = f"Gate18.{d['id']}.{role}{n}"; pieces[nm] = pc
                    # (a leaf is laid by AddMesh, which takes no piece's material: a shared box in a leaf would lose its colour)
                    assert not (role == "l" and nm.startswith("Stall18.Box.")), f"951: {d['id']}'s leaf has a shared box"
                names.append(unreal.Name(nm)); xfs.append(px); parts.append((pc, px))
            lo, hi, acts = measure_design(parts, at) if parts else ([0] * 3, [0] * 3, [])
            for a in acts: eas.destroy_actor(a)
            out[key] = [round(v) for v in lo + hi]
            if role == "f" and parts:
                names, xfs, reach = frame_colliders(d["id"], parts, names, xfs, pieces, at)
                out["reach"] = reach
            ds.set_editor_property("frame" if role == "f" else "leaf", names)
            ds.set_editor_property("frame_xf" if role == "f" else "leaf_xf", xfs)
        # (the wall's run cut only as far as the frame reaches on its shorter side, less 5 cm: g18a's frames left the cut open between them and
        # the wall)
        cut = float(d["wall_cut_cm"])
        if "reach" in out: cut = max(0.0, min(cut, out["reach"] - 202.0 - 5.0))
        out["cut"] = round(cut)
        ds.set_editor_property("lift", float(d["lift_cm"])); ds.set_editor_property("wall_cut", cut)
        ds.set_editor_property("lintel", bool(d["lintel"])); ds.set_editor_property("lever_y", float(d.get("lever_y", 320)))
        designs.append(ds)
        report.append({"id": d["id"], "frame": out["frame"], "leaf": out["leaf"]})
        REPORT.append(f"gates: {d['id']} {d['name']}: frame {len(d['frame'])} parts {out['frame']}, leaf {len(d['leaf'])} parts {out['leaf']}, lift {d['lift_cm']}, cut {out['cut']} (asked {d['wall_cut_cm']})")
    g.set_editor_property("pieces", pieces)
    g.set_editor_property("gate_designs18", designs)
    g.build_start_section()
    g.modify(); les.save_current_level()
    with open(os.path.join(os.path.dirname(GATES), "gates18_measured.json"), "w", encoding="utf-8") as f: json.dump(report, f, indent=1)
    REPORT.append(f"gates: {len(designs)} designs on brokenspire's generator, {sum(1 for n in pieces if n.startswith('Gate18.'))} pieces; the saved town built again (run 869 before a package)")
    del g


TENT_COPIES18 = ["SM_Tent_C", "SM_Tent_D", "SM_Tent", "SM_Fabrics_Tents_Item02", "SM_Fabrics_Tents_Item03", "SM_Fabrics_Tents_Item04", "SM_Fabrics_Tents_Item05",
                 "SM_Fabrics_Tents_Item06", "SM_Fabrics_Tents_Item07", "SM_Fabrics_Tents_Item08", "SM_Tent_low", "SM_Tent_a", "SM_Tent_b", "SM_TarpCrate_01",
                 "SM_TarpCrate_02", "SM_Camp_01", "SM_Camp_02", "SM_Camp_03_Blender", "SM_Camp_04_SM_Camp04", "SM_Camp_05_SM_Camp05", "SM_CoveredBoxes_Var1",
                 "SM_CoveredBoxes_Var2", "SM_CoveredBoxes_Var3", "SM_Pole", "SM_WoodenWagon01", "SM_WoodenWagon02", "SM_RoofSolo", "SM_RoofShort"]
TENTS = os.path.join(unreal.Paths.project_dir(), "SourceArt", "wilderness", "tents18.json")


def tents_survey():
    """the tents' new pieces measured and pictured alone (from +X, +Y, -X, -Y, in their base colour) before their fronts are set:
    "951 tents_survey <dir>" writes <dir>/t18_<piece>_<n>_<view>.png and prints each mesh's box, simple shapes and trace flag"""
    out = sys.argv[2]; os.makedirs(out, exist_ok=True)
    J = json.load(open(TENTS, encoding="utf-8"))
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    O = unreal.Vector(0.0, 0.0, 300000.0)
    for name, paths in J["pieces"].items():
        for i, p in enumerate(paths):
            m = unreal.load_asset(p)
            if not isinstance(m, unreal.StaticMesh): REPORT.append(f"tents_survey: {p} is no static mesh ({type(m).__name__})"); continue
            b = m.get_bounding_box(); bs = m.get_editor_property("body_setup")
            sz = b.max - b.min
            REPORT.append(f"tents_survey: t18_{name}#{i + 1} {m.get_name()} size {sz.x:.0f} x {sz.y:.0f} x {sz.z:.0f} min ({b.min.x:.0f}, {b.min.y:.0f}, {b.min.z:.0f}) "
                          f"simple {sme.get_simple_collision_count(m)} flag {bs.get_editor_property('collision_trace_flag') if bs else None} nanite {m.get_editor_property('nanite_settings').enabled}")
            a = eas.spawn_actor_from_class(unreal.StaticMeshActor, O, unreal.Rotator(0, 0, 0))
            try:
                a.static_mesh_component.set_static_mesh(m)
                c = (b.min + b.max) * 0.5; c = O + c
                r = max(sz.x, sz.y, sz.z) * 1.1 + 50.0
                for view, yaw in (("px", 180.0), ("py", -90.0), ("nx", 0.0), ("ny", 90.0)):
                    d = unreal.Vector(math.cos(math.radians(yaw + 180.0)), math.sin(math.radians(yaw + 180.0)), 0.0)
                    cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, c + d * r + unreal.Vector(0, 0, sz.z * 0.25), unreal.Rotator(roll=0, pitch=-12.0, yaw=yaw))
                    try:
                        comp = cam.capture_component2d
                        rt = unreal.RenderingLibrary.create_render_target2d(world, 512, 512, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                        comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                        comp.fov_angle = 60.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                        comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                        comp.show_only_actor_components(a)
                        for _ in range(3): comp.capture_scene()
                        unreal.RenderingLibrary.export_render_target(world, rt, out, f"t18_{name}_{i + 1}_{view}.png")
                    finally:
                        eas.destroy_actor(cam)
            finally:
                eas.destroy_actor(a)


def tents():
    """phase 6: the tent spots' designs (SourceArt/wilderness/tents18.json) on brokenspire's generator: their new pieces into WildPieces as
    t18_<piece>#<n> (wild_tables.lay_table: a solid piece with no simple collision takes its own shape), the designs into TentDesigns18"""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import importlib, wild_tables
    importlib.reload(wild_tables)
    def more(k, K):
        x, y, z = (list(K.get("pile", [1.2, 0, 0])) + [0, 0, 0])[:3]
        k.set_editor_property("pile", unreal.Vector(float(x), float(y), float(z)))
        k.set_editor_property("covered", bool(K.get("covered", False)))
        k.set_editor_property("pois", [unreal.Name(p) for p in K.get("pois", [])])
    J, g = wild_tables.lay_table("tents18.json", "t18_", "tent_designs18", "designs", cls=unreal.RDTentDesign18, more=more)
    for r in wild_tables.REPORT: REPORT.append("tents: " + r)
    wild_tables.REPORT.clear()
    # (the first run took the tents' own pieces for plants the wilds grow (tents18.json not yet among wild_tables' placed tables) and made
    # solid copies of them: the copies nothing points at go)
    used = {v.get_path_name().split(".")[0] for v in g.get_editor_property("wild_pieces").values() if v}
    gone = []
    for name in TENT_COPIES18:
        c = f"{wild_tables.SOLID}/{name}_Solid"
        if c not in used and EAL.does_asset_exist(c) and EAL.delete_asset(c): gone.append(name)
    if gone: REPORT.append(f"tents: {len(gone)} solid copies of tents' pieces taken out")
    n = len(g.get_editor_property("tent_designs18"))
    assert n >= 20, f"tents: {n} designs"
    REPORT.append(f"tents: {n} designs on brokenspire's generator")
    del g


GIANTS = os.path.join(unreal.Paths.project_dir(), "SourceArt", "wilderness", "giants18.json")


def giants():
    """phase 7: the giants (SourceArt/wilderness/giants18.json) on brokenspire's generator (GiantKinds18): each a monster kind of the map by name,
    its standing height (the gallery's, else its mesh's box at its def's scale) and the height it is scaled to; asserted: every kind's def is on
    the map with a mesh, and every height between 1.5 and 5 times its kind's"""
    les.load_level(MAP)
    unreal.SystemLibrary.execute_console_command(None, "obj gc")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    J = json.load(open(GIANTS, encoding="utf-8"))
    # (phase 7b: the kinds a giant needs that no map has (the elephants): made from a copy of a kind of the map (its sounds, its pace), its mesh,
    # parts and clips its own; appended at the end of the monsters (no index of another kind moves), weight 0 and wild band 99 (no wild pick
    # takes it); made again from the first run's place on every run)
    mons = list(g.get_editor_property("monsters"))
    # (the towered elephant of the first runs, taken out (pg18b: struck, it never fought); the last of the list, so no other kind moves)
    if mons and str(mons[-1].get_editor_property("name")) == "Elephant18_Tower": mons.pop()
    for k in J["kinds"]:
        mk = k.get("make_def")
        if not mk: continue
        base = next((m for m in mons if str(m.get_editor_property("name")) == mk["copy_from"]), None)
        assert base, f"951 giants: {k['id']}'s base kind {mk['copy_from']} is not on brokenspire"
        nd = unreal.RDMonsterDef(); nd.import_text(base.export_text())
        # (none of the base kind's own: its ability, its weapon, its shot (PR #152's review: the Troll's came with the copy))
        nd.set_editor_property("ability", unreal.RDMonsterAbility.NONE); nd.set_editor_property("shoots", False)
        nd.set_editor_property("weapon_mesh", None); nd.set_editor_property("weapon_bone", "None")
        mesh = unreal.load_asset(mk["mesh"]); assert isinstance(mesh, unreal.SkeletalMesh), f"951 giants: {mk['mesh']}"
        b = mesh.get_bounds(); h = b.box_extent.z * 2.0
        nd.set_editor_property("name", k["def"]); nd.set_editor_property("title", k["name"]); nd.set_editor_property("mesh", mesh)
        nd.set_editor_property("parts", [unreal.load_asset(p) for p in mk.get("parts", [])])
        clips = mk["clips"]
        def clip(p):
            a = unreal.load_asset(p); assert a, f"951 giants: {p}"; return a
        nd.set_editor_property("idle", clip(clips["idle"])); nd.set_editor_property("walk", clip(clips["walk"]))
        nd.set_editor_property("attacks", [clip(p) for p in clips["attacks"]]); nd.set_editor_property("hit_times", [0.5] * len(clips["attacks"]))
        nd.set_editor_property("get_hit", clip(clips["hit"])); nd.set_editor_property("death", clip(clips["death"]))
        nd.set_editor_property("scale", 1.0); nd.set_editor_property("mesh_yaw", float(mk.get("mesh_yaw", -90.0)))
        nd.set_editor_property("capsule_half_height", round(h * 0.5, 1)); nd.set_editor_property("mesh_z", -round(h * 0.5, 1))
        nd.set_editor_property("capsule_radius", round(min(b.box_extent.x, b.box_extent.y) * 0.6, 1))
        for key in ("walk_speed", "walk_clip_speed", "health_factor", "damage_factor", "reach", "attack_interval"):
            if key in mk: nd.set_editor_property(key, float(mk[key]))
        nd.set_editor_property("weight", 0.0); nd.set_editor_property("tier", 0)
        nd.set_editor_property("wild_tier_min", 99); nd.set_editor_property("wild_tier_max", 99)
        at = next((i for i, m in enumerate(mons) if str(m.get_editor_property("name")) == k["def"]), -1)
        if at >= 0: mons[at] = nd
        else: mons.append(nd)
        REPORT.append(f"giants: kind {k['def']} made from {mk['copy_from']}: {round(h)} cm, capsule {round(h * 0.5)} / {round(min(b.box_extent.x, b.box_extent.y) * 0.6)}")
    g.set_editor_property("monsters", mons)
    defs = {str(d.get_editor_property("name")): d for d in g.get_editor_property("monsters")}
    out = []
    missing = [k["def"] for k in J["kinds"] if not (defs.get(k["def"]) and defs[k["def"]].get_editor_property("mesh"))]
    assert not missing, f"951 giants: kinds not on brokenspire with a mesh: {missing} (it has {sorted(n for n in defs if n[:3] in [m[:3] for m in missing])})"
    for k in J["kinds"]:
        d = defs.get(k["def"])
        assert d and d.get_editor_property("mesh"), f"951 giants: {k['id']}'s kind {k['def']} is not on brokenspire with a mesh"
        src = k.get("source_height_cm")
        if not src:
            b = d.get_editor_property("mesh").get_bounds()
            src = round(b.box_extent.z * 2.0 * d.get_editor_property("scale"), 1)
            REPORT.append(f"giants: {k['id']}'s height from its mesh's box: {src} cm")
        ratio = k["target_height_cm"] / src
        # (a peaceful kind may be a beast already of a giant's size (the elephant, 7 m): at least 0.8 of itself)
        assert (0.8 if k.get("passive") else 1.5) <= ratio <= 5.0, f"951 giants: {k['id']} {k['target_height_cm']} cm from {src}: {ratio:.2f} times"
        gk = unreal.RDGiantKind18()
        gk.set_editor_property("name", k["id"]); gk.set_editor_property("def", k["def"]); gk.set_editor_property("title", k["name"])
        gk.set_editor_property("source_cm", float(src)); gk.set_editor_property("target_cm", float(k["target_height_cm"]))
        gk.set_editor_property("passive", bool(k.get("passive", False)))
        out.append(gk)
        REPORT.append(f"giants: {k['id']} {k['name']}: {k['def']} {src} cm to {k['target_height_cm']} ({ratio:.2f} times){' peaceful' if k.get('passive') else ''}")
    g.set_editor_property("giant_kinds18", out)
    for key in ("chance_per_cell", "reach_m", "remove_m", "map_m", "shake_m"):
        assert key in J, f"951 giants: {key}"
    g.set_editor_property("giant_peaceful_share18", float(J.get("peaceful_share", 0.35)))
    g.set_editor_property("giant_chance18", float(J["chance_per_cell"])); g.set_editor_property("giant_reach_m18", float(J["reach_m"]))
    g.set_editor_property("giant_drop_m18", float(J["remove_m"])); g.set_editor_property("giant_map_m18", float(J["map_m"])); g.set_editor_property("giant_shake_m18", float(J["shake_m"]))
    g.modify(); les.save_current_level()
    REPORT.append(f"giants: {len(out)} kinds on brokenspire's generator")
    del g


PARTS = {"windows": windows, "stalls": stalls, "gates": gates, "tents": tents, "tents_survey": tents_survey, "giants": giants}
for part in (sys.argv[1] if len(sys.argv) > 1 else "").split(","):
    if part: PARTS[part]()
for r in REPORT: print("951", r)
gc.collect()
