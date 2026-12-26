"""The village kits' paving (village32.py; called by the three kinds' modules): the round square, radius 11 to 11.5 m, and the straight path, 4 x 2.4 m.

- The top is ONE flat sheet: every line drawn on it (rings, rays, a star, grates) is an edge of one constrained triangulation and each triangle takes the
  material of the figure it lies in, so nothing lies on anything else. Its edge is a row of whole stones, each a block of its own with one stone of the
  painted picture on it, as long or as short as it likes.
- The square: top at 6 cm, foot at -60, plain inside 3.4 m (the fountain or the rune circle stands there).
- The path: x 0 to 4 m, top at 5 cm. The sheet ends at 0 and at 4 with nothing doubled; a wall 2 cm inside either end closes it underneath."""
import math, random
from mathutils import Vector, geometry
import village32_kit as v
from village32_kit import House, area2, box, finish, inside, k, raw
TAU = 2 * math.pi; FOOT = -0.60; JOINT = 0.012
# (whole stones of the painted pictures: left, top, right, bottom in 400ths of the picture)
STONES = {"cobble_soot": [(108, 112, 152, 197), (215, 112, 257, 197), (270, 110, 317, 197), (160, 208, 203, 285), (45, 208, 90, 285), (105, 298, 150, 372), (268, 296, 313, 372)],
          "flag_arcane": [(112, 32, 223, 198), (237, 32, 343, 213), (24, 222, 98, 342), (114, 224, 225, 308), (250, 250, 343, 385)],
          "marble_smooth": [(10, 90, 210, 240), (20, 200, 230, 290), (60, 60, 230, 160), (190, 260, 390, 395), (0, 250, 180, 390)]}
KINDS = {"Forge": dict(stone="cobble_soot", field="cobble_soot", w=(0.28, 0.40), rows=2, trim="iron_rivet", path_tile=2.0),
         "Holy": dict(stone="marble_smooth", field="marble_floor", w=(0.62, 0.95), trim="gold_leaf", path_tile=2.0, middle=(0.7825, 0.38)),
         "Arcane": dict(stone="flag_arcane", field="flag_arcane", w=(0.60, 0.92), trim="copper_rivet", path_tile=2.0)}


def circle(r, n=72, a0=0.0): return [(r * math.cos(a0 + TAU * i / n), r * math.sin(a0 + TAU * i / n)) for i in range(n)]
def strip(p, q, w): d = Vector((q[0] - p[0], q[1] - p[1])).normalized() * (w / 2); return [(p[0] + d.y, p[1] - d.x), (q[0] + d.y, q[1] - d.x), (q[0] - d.y, q[1] + d.x), (p[0] - d.y, p[1] + d.x)]


def sheet(z, outline, figures, field, uv):
    """a flat top at z. figures: [(outline, material or None for a hole), ...], a later one over an earlier; field: the rest; uv: {material: fn(x, y, ref) -> (u, v)}"""
    pts, E = [], []
    for L in [outline] + [f[0] for f in figures]: n = len(pts); pts += [Vector(p) for p in L]; E += [(n + i, n + (i + 1) % len(L)) for i in range(len(L))]
    vs, _, fs, *_ = geometry.delaunay_2d_cdt(pts, E, [], 0, 1e-5, False); V = [(p.x, p.y, z) for p in vs]; F, U, S, slots = [], [], [], []
    for f in fs:
        P = [tuple(vs[i]) for i in f]; A = area2(P); c = (sum(p[0] for p in P) / 3, sum(p[1] for p in P) / 3)
        if abs(A) < 1e-7 or not inside(c, outline): continue
        m = field
        for L, q in figures:
            if inside(c, L): m = q
        if m is None: continue
        f = list(f) if A > 0 else list(f)[::-1]; t = k.tile_m(m); g = uv.get(m) or (lambda x, y, ref: (x / t, y / t))
        if m not in slots: slots.append(m)
        F.append(tuple(f)); S.append(slots.index(m)); U.append([g(vs[i].x, vs[i].y, c) for i in f])
    used = sorted({i for f in F for i in f}); ix = {o: n for n, o in enumerate(used)}
    return raw("sheet", [V[i] for i in used], [tuple(ix[i] for i in f) for f in F], U, S, slots)


def round_uv(m, r0, r1=None):
    """a picture laid round the middle: its length along the ring a whole number of times; its height from r0 to r1, or by its own size"""
    t = k.tile_m(m); n = max(1, round(TAU * (r0 + (r1 or r0)) / 2 / t))
    def g(x, y, c):
        a, b = math.atan2(y, x), math.atan2(c[1], c[0]); a += TAU * round((b - a) / TAU); r = math.hypot(x, y); return a / TAU * n, ((r - r0) / (r1 - r0) if r1 else (r - r0) / t)
    return g


def stone(P, z, m, rect, soft=0.014, sides=True):
    """a whole stone: its outline P (four corners, seen from above, turning left), its top at z, its foot at -60 cm; one stone of the picture on it.
    sides=False: a stone with others all round it, its top and its worn edges only"""
    c = sum((Vector(p) for p in P), Vector((0, 0))) / 4; I = [Vector(p) + (c - Vector(p)).normalized() * soft * 1.4 for p in P]
    V = [(p.x, p.y, z) for p in I] + [(p[0], p[1], z - soft * 0.8) for p in P] + [(p[0], p[1], FOOT) for p in P]; x0, y0, x1, y1 = rect[0] / 400, 1 - rect[3] / 400, rect[2] / 400, 1 - rect[1] / 400; T = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    e = 0.06; A = [(x0 + (x1 - x0) * (e if i in (0, 3) else 1 - e), y0 + (y1 - y0) * (e if i < 2 else 1 - e)) for i in range(4)]; F, U = [(0, 1, 2, 3)], [A]
    for i in range(4):
        j = (i + 1) % 4; F.append((4 + i, 4 + j, j, i)); U.append([T[i], T[j], A[j], A[i]])
        if sides: F.append((8 + i, 8 + j, 4 + j, 4 + i)); U.append([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])
    return raw("stone", V if sides else V[:8], F, U, [0] * len(F), [m])


def skirt(L, z, m, closed=True):
    """a wall under a line, from z down to -60 cm, looking to the line's right"""
    t = k.tile_m(m); s = 0.0
    for p, q in zip(L, L[1:] + (L[:1] if closed else [])):
        e = math.dist(p, q); raw("skirt", [(p[0], p[1], FOOT), (q[0], q[1], FOOT), (q[0], q[1], z), (p[0], p[1], z)], [(0, 1, 2, 3)], [[(s / t, 0), ((s + e) / t, 0), ((s + e) / t, (z - FOOT) / t), (s / t, (z - FOOT) / t)]], [0], [m]); s += e


def field_uv(K):
    if "middle" not in K: return {}
    a, b = K["middle"]; t = k.tile_m(K["field"]); return {K["field"]: lambda x, y, c: (x / t + a, y / t + b)}          # (the gold square of the picture at the very middle)


def measured(name, ob, probe):
    """the top read off the mesh: its heights where one walks, the greatest step between places 5 cm apart"""
    s = v.Solid(ob); hs, step = [], 0.0; R = max(math.hypot(p.co.x, p.co.y) for p in ob.data.vertices)
    for a, b in probe:
        h = s.ray(Vector((a, b, 1.0)), Vector((0, 0, -1)), 3)
        if not h: hs.append(None); continue
        hs.append(h[1].z)
        for d in ((0.05, 0), (0, 0.05)):
            q = s.ray(Vector((a + d[0], b + d[1], 1.0)), Vector((0, 0, -1)), 3); step = max(step, abs(q[1].z - h[1].z) if q else 0)
    H = [h for h in hs if h is not None]; full = ob.name; d = v.REC[full]; d["top_z"] = round(max(H) * 100, 1); d["lowest_on_top"] = round(min(H) * 100, 1); d["holes_in_top"] = len(hs) - len(H); d["highest_step_cm"] = round(step * 100, 1); d["probes"] = len(hs)
    if name == "Square": e = [max(math.hypot(p.co.x, p.co.y) for p in ob.data.vertices if abs((math.atan2(p.co.y, p.co.x) - TAU * i / 60 + math.pi) % TAU - math.pi) < TAU / 90) for i in range(60)]; d["radius"] = [round(min(e) * 100, 1), round(R * 100, 1)]
    v.save(full, d); print("PAVING", full, {a: d[a] for a in ("tris", "top_z", "lowest_on_top", "holes_in_top", "highest_step_cm", "radius", "min", "max") if a in d}, flush=True); return ob


def square(KIND):
    K = KINDS[KIND]; R = random.Random(KIND + "square"); z = 0.06; st = K["stone"]; T = K["trim"]; hs = House(0); RI, RO = 10.02, 10.28; F, uv = [], field_uv(K); bars = []
    if KIND == "Forge":          # (two rings and eight spokes of brick, an iron ring, a drain in every other field)
        F = [(circle(RO), T), (circle(RI), "cobble_soot"), (circle(4.06), "brick_soot"), (circle(3.62), "cobble_soot")]
        def bricks(x, y, c):
            r = math.hypot(*c)
            if r < 4.05: return round_uv("brick_soot", 3.62)(x, y, c)
            a = round(math.atan2(c[1], c[0]) / (TAU / 8)) * TAU / 8; return ((x * math.cos(a) + y * math.sin(a)) / 2, (y * math.cos(a) - x * math.sin(a)) / 2)
        for i in range(8): a = TAU * i / 8; F.append((strip((4.02 * math.cos(a), 4.02 * math.sin(a)), (10.02 * math.cos(a), 10.02 * math.sin(a)), 0.42), "brick_soot"))
        F = [f for f in F if f[1] == T or f[0] != F[0][0]]; uv.update({"brick_soot": bricks, T: round_uv(T, RI, None)})
        bars = [TAU / 16 + TAU * i / 4 for i in range(4)]
        for a in bars: c, s = math.cos(a), math.sin(a); F.append((strip((7.6 * c + 0.5 * s, 7.6 * s - 0.5 * c), (7.6 * c - 0.5 * s, 7.6 * s + 0.5 * c), 0.62), None))
    elif KIND == "Holy":          # (a sun of gold on white round the middle, a frieze of gold at the edge)
        n = 16; W = "marble_smooth"; F = [(circle(RO, 96), "gold_frieze"), (circle(RI - 0.12, 96), T), (circle(RI - 0.20, 96), "marble_floor"), (circle(7.32, 96), T), (circle(7.22, 96), W)]
        for i in range(n): a = TAU * i / n; L = 6.95 if i % 2 == 0 else 5.55; h = 0.15 if i % 2 == 0 else 0.13; F.append(([(3.8 * math.cos(a - h), 3.8 * math.sin(a - h)), (L * math.cos(a), L * math.sin(a)), (3.8 * math.cos(a + h), 3.8 * math.sin(a + h))], T))
        F += [(circle(3.86, 96), T), (circle(3.62, 96), "marble_floor")]; uv.update({"gold_frieze": round_uv("gold_frieze", RI - 0.12, RO)})
    else:          # (a band of runes alight between two lines of copper, a star of eight points of copper out to the edge)
        F = [(circle(RO, 96), T), (circle(RI, 96), "flag_arcane")]; P = circle(RI + 0.02, 8, TAU / 16)
        F += [(strip(P[i], P[(i + 3) % 8], 0.11), T) for i in range(8)] + [(circle(5.02, 96), T), (circle(4.92, 96), "rune_band"), (circle(4.26, 96), T), (circle(4.16, 96), "flag_arcane")]
        uv.update({"rune_band": round_uv("rune_band", 4.26, 4.92)})
    sheet(z, F[0][0], F[1:], F[0][1], uv)
    for a in bars:
        c, s = math.cos(a), math.sin(a); X = lambda p, q: (7.6 * c + p * c - q * s, 7.6 * s + p * s + q * c, 0)
        box((0.62, 1.0, 0.012), at=X(0, 0), mat=T, rot=(0, 0, a)); [box((0.05, 1.0, 0.06), at=X(o * 0.285, 0), mat="copper_rivet", rot=(0, 0, a)) for o in (-1, 1)]; [box((0.52, 0.05, 0.06), at=X(0, o * 0.475), mat="copper_rivet", rot=(0, 0, a)) for o in (-1, 1)]; [box((0.52, 0.035, 0.05), at=X(0, -0.38 + 0.095 * i), mat=T, rot=(0, 0, a)) for i in range(9)]
    # (the edge: whole stones round it, some long, some short; under their joints a bed 2.5 cm lower)
    inner = RO + JOINT
    if K.get("rows") == 2:          # (a row of setts between the ring and the ragged one)
        n = int(TAU * 10.5 / (sum(K["w"]) / 2)); w = [R.uniform(*K["w"]) for _ in range(n)]; q = TAU / sum(w); a = 0.05; P = lambda r, b: (r * math.cos(b), r * math.sin(b)); g = JOINT / 2 / 10.5
        for i in range(n): b = a + w[i] * q; stone([P(inner, a + g), P(10.755, a + g), P(10.755, b - g), P(inner, b - g)], z - R.uniform(0.0, 0.004), st, R.choice(STONES[st]), sides=False); a = b
        inner = 10.755 + JOINT
    n = int(TAU * 10.8 / (sum(K["w"]) / 2)); w = [R.uniform(*K["w"]) for _ in range(n)]; q = TAU / sum(w); a = 0.0; P = lambda r, b: (r * math.cos(b), r * math.sin(b))
    for i in range(n):
        b = a + w[i] * q; g = JOINT / 2 / 10.8; r = (R.uniform(11.22, 11.47) if (i % 3) == 0 else R.uniform(10.88, 11.22)); d = R.uniform(-0.05, 0.05); m = R.choice(STONES[st]); stone([P(inner, a + g), P(min(r + d, 11.49), a + g), P(min(r - d, 11.49), b - g), P(inner, b - g)], z - R.uniform(0.0, 0.006), st, m); a = b
    bed = circle(10.80, 72); sheet(z - 0.025, bed, [(circle(RO - 0.10, 72), None)], st, {}); skirt(bed, z - 0.025, st)
    for i in range(-3, 4): x = i * 3.0; h = math.sqrt(10.9 ** 2 - max(abs(x) - 0.9, 0.0) ** 2); hs.cbox("floor", (x, 0, (z + FOOT) / 2), (3.0, 2 * h, z - FOOT))
    g = [(-10.2 + 0.17 * i, -10.2 + 0.17 * j) for i in range(121) for j in range(121)]
    return measured("Square", finish(KIND, "Square", hs, 8000, dirt=0.14, plain_radius=340), [p for p in g if math.hypot(*p) < 10.8])


def path(KIND):
    K = KINDS[KIND]; R = random.Random(KIND + "path"); z = 0.05; st = K["stone"]; fd = K["field"]; T = K["trim"]; hs = House(0); t = K["path_tile"]; a, b = K.get("middle", (0.0, 0.0)); Y = 0.82
    # (the picture twice in the strip's 4 m, so that it runs on from one strip to the next)
    rect = lambda x0, x1, y0, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; sheet(z, rect(0, 4, -Y - 0.07, Y + 0.07), [(rect(0, 4, -Y, Y), fd)], T, {fd: lambda x, y, c: (x / t + a + 0.5, y / t + b), T: lambda x, y, c: (x / 2.0, y / 2.0)})
    y0 = Y + 0.07; bed = y0 + 0.12
    for s in (-1, 1):
        L = rect(0, 4, y0 - 0.04, bed) if s > 0 else rect(0, 4, -bed, -y0 + 0.04); sheet(z - 0.025, L, [], st, {st: lambda x, y, c: (x / 2.0, y / 2.0)}); skirt([(4, bed), (0, bed)] if s > 0 else [(0, -bed), (4, -bed)], z - 0.025, st, False)
        n = round(4 / (sum(K["w"]) / 2)); w = [R.uniform(*K["w"]) for _ in range(n)]; q = 4 / sum(w); x = 0.0; g = JOINT / 2
        for i in range(n):
            x1 = x + w[i] * q; o = R.uniform(1.13, 1.195) if i % 2 == 0 else R.uniform(1.04, 1.13); d = R.uniform(-0.025, 0.025); yi = y0 + JOINT; Q = [(x + g, yi), (x1 - g, yi), (x1 - g, min(o + d, 1.2)), (x + g, min(o - d, 1.2))]
            if s < 0: Q = [(p, -q_) for p, q_ in Q][::-1]
            stone(Q, z - R.uniform(0.0, 0.005), st, R.choice(STONES[st]), 0.012); x = x1
    skirt([(0.02, y0), (0.02, -y0)], z - 0.03, st, False); skirt([(3.98, -y0), (3.98, y0)], z - 0.03, st, False)
    hs.cbox("floor", (2.0, 0, (z + FOOT) / 2), (4.0, 2.2, z - FOOT))
    return measured("Path", finish(KIND, "Path", hs, 1500, dirt=0.14, runs="x 0 to 400, laid end to end"), [(0.004 + 0.0499 * i, -1.0 + 0.05 * j) for i in range(80) for j in range(41)])