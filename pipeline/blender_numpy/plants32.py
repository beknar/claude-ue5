"""plants32.py: the dinosaur steppes' Mesozoic plants (the list of 2026-12-25, PR 3), made from shapes: cycads, tree ferns, araucarias, a
ginkgo, a cheirolepid conifer, giant horsetails, a bennettite with its flowers, a seed fern, ground ferns, club moss, a hollow araucaria log
and a petrified stump. Static meshes; the leaves are strips of real geometry, bent, folded and cut along the outline of a painted leaf.

    blender -b -P plants32.py -- <out dir> [--tex <dir of P32_*.png>] [--only Name,Name] [--render <dir>] [--grove] [--nofar] [--samples N]
        <out dir>   SM_P32_<Name>.fbx, and SM_P32_<Name>_Far.fbx for the trees of 8 m and more (claude_ue5/SourceArt/list32/kits/plants)
        --tex       the pictures of plants32_tex.py (default claude_ue5/SourceArt/list32/tex/plants); a far form's own are baked into it:
                    P32_Far_<Name>_D (colour, cut mask in its alpha), _N (OpenGL's green), _ORM (R occlusion, G rough, B 0, A translucency)
        --render    each plant from the side, from three quarters and close up at 1.7 m, on one sheet; --grove: them together by a 1.8 m figure
Run plants32_tex.py (barks, leaves) first. Measures: claude_ue5/SourceArt/list32/plants32.json.

The files: centimetres, Z up, UE = Blender (x, -y, z) as the project's other kits; the origin on the ground at the stem, the root going 20 cm
under it. Slots P32_<id>: a leaf atlas (cycad, fern, araucaria, ginkgo, conifer, horsetail, bennettite, seedfern, clubmoss) or a tiling bark
(plants32_tex.json's "bark" set; UVs in metres / "tile_m"); each slot's pictures are P32_<id>_D/_N/_ORM. Leaves are drawn from both faces.
Vertex colours, linear: R sway (0 at the root, 1 at the tips), G phase (one number a branch, its leaves near it), B ambient occlusion (from
the plant's own density of leaf and wood), A 1. The far form: four pictures of the tree crossed, each with a face for each side (3 cm apart,
so a two-sided material does not fight), and one from above over the crown."""
import json, math, os, random, sys, time
import bpy
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list32"))
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def arg(n, d=None): return ARGS[ARGS.index(n) + 1] if n in ARGS else d


OUT = os.path.abspath(ARGS[0]) if ARGS and not ARGS[0].startswith("--") else os.path.join(ART, "kits", "plants")
TEX = arg("--tex", os.path.join(ART, "tex", "plants")); ONLY = (arg("--only") or "").split(",") if "--only" in ARGS else []
SHOTS = arg("--render"); SAMPLES = int(arg("--samples", "48"))
DATA = json.load(open(os.path.join(ART, "plants32_tex.json"), encoding="utf-8")); ATLAS = json.load(open(os.path.join(ART, "plants32_atlas.json"), encoding="utf-8"))
TILE = {t["id"]: float(t.get("tile_m", 1.0)) for t in DATA["textures"]}
UP = np.array([0.0, 0.0, 1.0]); GOLD = math.pi * (3 - math.sqrt(5))


def U(v): return v / (np.linalg.norm(v) + 1e-12)
def V(*a): return np.array(a, float)
def polar(az, el): return V(math.cos(az) * math.cos(el), math.sin(az) * math.cos(el), math.sin(el))
def lerp(a, b, t): return a + (b - a) * t
def step(t, a, b): t = min(1.0, max(0.0, (t - a) / (b - a))); return t * t * (3 - 2 * t)


class Plant:
    def __init__(s, name, seed, crown=None):
        s.name, s.rng = name, random.Random(seed); s.v, s.sw, s.ph, s.nm = [], [], [], []; s.f, s.uv, s.m, s.dens = [], [], [], []; s.mats = []
        s.crown = crown; s.trunk = []; s.notes = {}

    def slot(s, mat):
        if mat not in s.mats: s.mats.append(mat)
        return s.mats.index(mat)

    def vert(s, p, sway, phase, n=None):
        s.v.append((float(p[0]), float(p[1]), float(p[2]))); s.sw.append(min(1.0, max(0.0, float(sway))) if p[2] > 0.0205 else 0.0); s.ph.append(float(phase) % 1.0); s.nm.append(n); return len(s.v) - 1

    def face(s, idx, uv, mat, dens=1.0): s.f.append(tuple(idx)); s.uv.append(uv); s.m.append(s.slot(mat)); s.dens.append(dens)

    def grow(s, k):
        """the whole plant larger, its root as deep as it was"""
        f = lambda q: np.array([q[0] * k, q[1] * k, q[2] * k if q[2] > 0 else q[2]]); s.v = [f(q) for q in s.v]; s.trunk = [(i, f(c)) for i, c in s.trunk]

    # ---------------------------------------------------------------------------------------------- wood
    def tube(s, P, R, mat, sides=8, sway=0.0, phase=0.5, shape=None, el=None, cap=None, trunk=False, flip=False, turn=0.0):
        """a tapering tube along P (m). shape(i, angle, p) -> (radius factor, shift along the tube). el: an atlas swatch instead of a tiling bark"""
        P = np.asarray(P, float); n = len(P); R = np.broadcast_to(np.asarray(R, float), (n,)); sway = np.broadcast_to(np.asarray(sway, float), (n,))
        T = np.gradient(P, axis=0) if n > 2 else np.repeat((P[-1] - P[0])[None], n, 0); T = np.array([U(t) for t in T])
        a = U(np.cross(T[0], V(1, 0, 0) if abs(T[0][0]) < 0.8 else V(0, 1, 0))); rings = []; L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
        for i in range(n):
            a = U(a - T[i] * a.dot(T[i])); b = np.cross(T[i], a); ring = []
            for k in range(sides):
                q = 2 * math.pi * k / sides + turn; f, al = shape(i, q, P[i]) if shape else (1.0, 0.0)
                ring.append(s.vert(P[i] + (a * math.cos(q) + b * math.sin(q)) * R[i] * f + T[i] * al, sway[i], phase))
            rings.append(ring)
            if trunk: s.trunk += [(j, P[i]) for j in ring]
        if el: r = ATLAS[mat][el]["rect"]; uv = lambda k, i: (lerp(r[0], r[2], 0.1 + 0.8 * k / sides), lerp(r[1], r[3], 0.02 + 0.96 * L[i] / L[-1]))
        else: g = max(0.25, round(2 * math.pi * float(np.max(R)) / TILE[mat] * 4) / 4); g = max(1, round(g)) if g > 0.8 else g; uv = (lambda k, i: (L[i] / TILE[mat], k / sides * g)) if mat == "log_wood" else (lambda k, i: (k / sides * g, L[i] / TILE[mat]))      # (the log's wood was painted with its grain across)
        for i in range(n - 1):
            for k in range(sides):
                k1 = (k + 1) % sides; q = [rings[i][k], rings[i][k1], rings[i + 1][k1], rings[i + 1][k]]; w = [uv(k, i), uv(k + 1, i), uv(k + 1, i + 1), uv(k, i + 1)]
                if flip: q.reverse(); w.reverse()
                s.face(q, w, mat)
        if cap:                                                   # (the end closed: "point" a tip, or a bark id laid flat over it)
            c = s.vert(P[-1] + T[-1] * R[-1] * (0.8 if cap == "point" else 0.05), sway[-1], phase)
            for k in range(sides):
                k1 = (k + 1) % sides
                if cap == "point": s.face([rings[-1][k], rings[-1][k1], c], [uv(k, n - 1), uv(k + 1, n - 1), uv(k + 0.5, n - 1)], mat)
                else: f = lambda j: (0.5 + 0.48 * math.cos(2 * math.pi * j / sides), 0.5 + 0.48 * math.sin(2 * math.pi * j / sides)); s.face([rings[-1][k], rings[-1][k1], c], [f(k), f(k1), (0.5, 0.5)], cap)
        return rings

    def scales(s, P, R, mat, count, w, h, out, sway=0.0, phase=0.5, lift=0.6, from_t=0.0):
        """old leaf bases in a spiral up a trunk: blunt four-sided wedges that point out and up"""
        P = np.asarray(P, float); R = np.asarray(R, float); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); r = s.rng; t_ = TILE[mat]
        for j in range(count):
            t = lerp(from_t, 1.0, (j + 0.5) / count); d = t * L[-1]; c = np.array([np.interp(d, L, P[:, k]) for k in range(3)]); rad = float(np.interp(d, L, R)); i = min(len(P) - 2, int(np.searchsorted(L, d, "right")) - 1)
            T = U(P[i + 1] - P[i]); a = U(np.cross(T, V(1, 0, 0) if abs(T[0]) < 0.8 else V(0, 1, 0))); b = np.cross(T, a); q = j * GOLD + r.uniform(-0.12, 0.12); n = a * math.cos(q) + b * math.sin(q); sd = np.cross(T, n)
            k = r.uniform(0.75, 1.2); o = c + n * rad * 0.93; W, H, O = w * k / 2, h * k / 2, out * r.uniform(0.6, 1.25); sw = float(np.interp(d, L, np.broadcast_to(sway, (len(P),))))
            lo = [s.vert(o + x * sd + y * T, sw, phase) for x, y in ((0, -H), (W, 0), (0, H), (-W, 0))]; e = o + n * O + T * O * lift
            hi = [s.vert(e + (x * sd + y * T) * r.uniform(0.35, 0.6), sw, phase) for x, y in ((0, -H), (W, 0), (0, H), (-W, 0))]; u0, v0 = r.random(), r.random()
            m = [(u0, v0), (u0 + W / t_, v0 + H / t_), (u0, v0 + 2 * H / t_), (u0 - W / t_, v0 + H / t_)]
            for x in range(4): y = (x + 1) % 4; s.face([lo[x], lo[y], hi[y], hi[x]], [m[x], m[y], (m[y][0] + O / t_, m[y][1]), (m[x][0] + O / t_, m[x][1])], mat)
            s.face(hi, m, mat)

    # ---------------------------------------------------------------------------------------------- leaves
    def leaf(s, fam, el, P, S, sway=(0.0, 1.0), phase=0.5, fold=0.0, across=2, wide=1.0, mirror=False, power=1.4, dens=None, t0=0.0, t1=1.0):
        """an atlas element laid along P, as wide as its picture is; S: its right hand side at each point (or one for all); fold: its halves raised (rad)"""
        E = ATLAS[fam][el]; P = np.asarray(P, float); n = len(P) - 1; S = np.broadcast_to(np.asarray(S, float), P.shape); u0, v0, u1, v1 = E["rect"]; rows = np.array(E["rows"])
        L = float(np.linalg.norm(np.diff(P, axis=0), axis=1).sum()) / (t1 - t0); M = L * E["aspect"] * wide / (u1 - u0); K = len(rows) - 1; T = np.gradient(P, axis=0); prev = None; cf, sf = math.cos(fold), math.sin(fold)
        for i in range(n + 1):
            t = lerp(t0, t1, i / n); lo, hi = max(0, math.floor((t - 0.35 / n) * K)), min(K, math.ceil((t + 0.35 / n) * K)); l, r = rows[lo:hi + 1, 0].min(), rows[lo:hi + 1, 1].max(); mid = (rows[max(0, lo - 2):hi + 3].mean())
            mid = min(max(mid, l + 1e-4), r - 1e-4); Ti = U(T[i]); Si = U(S[i] - Ti * S[i].dot(Ti)); N = np.cross(Si, Ti); wl, wr = (mid - l) * M, (r - mid) * M; sw = lerp(sway[0], sway[1], t ** power); vt = lerp(v0, v1, t)
            if mirror: wl, wr, l, r = wr, wl, r, l
            nl, nr = U(N * cf + Si * sf), U(N * cf - Si * sf); a = P[i] - Si * wl * cf + N * wl * sf; b = P[i] + Si * wr * cf + N * wr * sf; edge = 0.08 * (sway[1] - sway[0]) * t
            row = [(s.vert(a, sw + edge, phase, nl), (l, vt)), *([(s.vert(P[i], sw, phase, N), (mid, vt))] if across > 1 else []), (s.vert(b, sw + edge, phase, nr), (r, vt))]
            if prev:
                for (p, pu), (q, qu), (q1, qu1), (p1, pu1) in zip(prev, prev[1:], row[1:], row): s.face([p, q, q1, p1], [pu, qu, qu1, pu1], fam, E["cover"] if dens is None else dens)
            prev = row

    def curve(s, p, az, el, L, droop, n, wander=0.0, power=1.3):
        """a frond's line: it sets off at az, el and bows down by droop (rad) in all, wandering a little sideways"""
        P = [np.asarray(p, float)]; w = s.rng.uniform(-1, 1) * wander
        for i in range(n): t = (i + 0.5) / n; P.append(P[-1] + polar(az + w * t * t, el - droop * t ** power) * L / n)
        return np.array(P)

    def side(s, P, roll=0.0):
        """the right hand side of a leaf whose face looks up, turned by roll"""
        T = np.gradient(P, axis=0); out = []; h = None
        for t in T:
            t = U(t); c = np.cross(t, UP); c = U(c) if np.linalg.norm(c) > 0.08 else (h if h is not None else U(np.cross(t, V(0.3, 1, 0)))); h = c; n = np.cross(c, t); out.append(c * math.cos(roll) + n * math.sin(roll))
        return np.array(out)

    def frond(s, fam, el, p, az, elev, L, droop, n=8, fold=0.35, roll=0.0, sway0=0.05, phase=0.5, stalk=0.12, r=0.012, stem="stem", wide=1.0, wander=0.25, sides=3, tip=1.0):
        """one simple pinnate leaf: its stalk and midrib a thin tube, its blade a folded strip"""
        n_ = n + 2; P = s.curve(p, az, elev, L, droop, n_, wander); S = s.side(P, roll); k = max(1, round(stalk * n_)); sw = lambda t: sway0 + (tip - sway0) * t ** 1.4
        q = [*range(0, n_ - 1, 2), n_ - 1]; s.tube(P[q], [lerp(r, r * 0.35, i / n_) for i in q], fam, sides, [sw(i / n_) for i in q], phase, el=stem); s.leaf(fam, el, P[k:], S[k:], (sw(k / n_), tip), phase, fold, wide=wide, mirror=s.rng.random() < 0.5)
        return P

    def fern(s, p, az, elev, L, droop, pairs, el, w=0.24, seg=2, sway0=0.1, phase=0.5, r=0.016, stem="stem", hang=0.5, wander=0.3, roll=0.0, bare=0.1, ragged=0.0):
        """a tree fern's leaf: every side branch (pinna) a strip of its own, none like another"""
        g = s.rng; n = 7; P = s.curve(p, az, elev, L, droop, n, wander); S = s.side(P, roll); t_ = np.linspace(0, 1, n + 1); sw = lambda t: sway0 + (1 - sway0) * t ** 1.4; at = lambda A, t: np.array([np.interp(t, t_, A[:, k]) for k in range(3)])
        s.tube(P, np.linspace(r, r * 0.25, n + 1), "fern", 3, [sw(t) for t in t_], phase, el=stem); T = np.gradient(P, axis=0)
        for i in range(pairs):
            for sd in (-1, 1):
                if g.random() < ragged: continue
                t = bare + (0.97 - bare) * ((i + 0.25 + 0.25 * (sd > 0) + g.uniform(-0.12, 0.12)) / pairs) ** 0.92; x = (t - bare) / (1 - bare)
                ln = L * w * (0.42 + 0.58 * step(x, 0, 0.34)) * (1 - step(x, 0.42, 1.12)) ** 0.8 * g.uniform(0.86, 1.1)
                if ln < 0.04: continue
                a = math.radians(lerp(84, 42, x) + g.uniform(-6, 6)); Ti, Si = U(at(T, t)), U(at(S, t)); N = np.cross(Si, Ti); d = U(Ti * math.cos(a) + Si * sd * math.sin(a) + N * g.uniform(0.0, 0.22)); q = [at(P, t)]
                for j in range(seg): d = U(d + V(0, 0, -hang * g.uniform(0.7, 1.3) * (j + 0.6) / seg) + Ti * 0.05); q.append(q[-1] + d * ln / seg)
                q = np.array(q); s0 = sw(t); s.leaf("fern", el, q, np.cross(d, N), (s0, min(1.0, s0 + 0.25)), phase + g.uniform(-0.04, 0.04), g.uniform(-0.1, 0.25), mirror=g.random() < 0.5, wide=g.uniform(0.9, 1.1))
        return P

    def rope(s, fam, el, P, sway, phase, wide=1.0, turn=0.0, t0=0.0, t1=1.0):
        """a shoot leafy all round: two strips crossed along it"""
        S = s.side(P, turn); T = np.gradient(P, axis=0); s.leaf(fam, el, P, S, sway, phase, across=1, wide=wide, mirror=s.rng.random() < 0.5, t0=t0, t1=t1); s.leaf(fam, el, P, np.array([np.cross(U(t), a) for t, a in zip(T, S)]), sway, phase, across=1, wide=wide, mirror=s.rng.random() < 0.5, t0=t0, t1=t1)

    # ---------------------------------------------------------------------------------------------- finishing
    def occlusion(s, k):
        """how much sky each vertex sees through the plant: its leaf and wood area laid in a grid, and the light's way out of it summed"""
        v = np.array(s.v); lo = v.min(0) - 0.05; ext = (v.max(0) + 0.05 - lo); c = max(float(ext.max()) / 56, 0.012); G = np.zeros(np.ceil(ext / c).astype(int) + 1, np.float32)
        for f, d in zip(s.f, s.dens):
            q = v[list(f)]; ar = np.linalg.norm(np.cross(q[1] - q[0], q[2] - q[0])) / 2 + (np.linalg.norm(np.cross(q[2] - q[0], q[3] - q[0])) / 2 if len(f) == 4 else 0); m = max(1, min(6, int(math.ceil(math.sqrt(ar) / c))))
            if len(f) == 4: pts = [(q[0] * (1 - a) + q[1] * a) * (1 - b) + (q[3] * (1 - a) + q[2] * a) * b for a in (np.arange(m) + 0.5) / m for b in (np.arange(m) + 0.5) / m]
            else: pts = [q.mean(0)]
            i = ((np.array(pts) - lo) / c).astype(int); np.add.at(G, (i[:, 0], i[:, 1], i[:, 2]), ar * d / len(pts) / c ** 3)
        n = 34; i = np.arange(n) + 0.5; z = 1 - 1.35 * i / n; a = i * GOLD; D = np.stack([np.cos(a) * np.sqrt(1 - z * z), np.sin(a) * np.sqrt(1 - z * z), z], 1); W = np.where(z > 0, 0.35 + z, 0.35); acc = np.zeros(len(v)); top = np.array(G.shape)
        for d, w in zip(D, W):
            tau = np.zeros(len(v))
            for j in range(40):
                q = ((v + d * c * (1.2 + j * 1.4) - lo) / c).astype(int); ok = ((q >= 0) & (q < top)).all(1)
                if not ok.any(): break
                tau[ok] += G[q[ok, 0], q[ok, 1], q[ok, 2]] * c * 1.4 * 0.5
            acc += w * np.exp(-k * tau)
        return np.clip(0.12 + 0.95 * acc / W.sum(), 0.0, 1.0)

    def build(s, k=0.55, bend=0.0):
        """the Blender object, in centimetres"""
        v = np.array(s.v); name = "SM_P32_" + s.name; me = bpy.data.meshes.new(name); me.from_pydata((v * 100).tolist(), [], s.f); ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
        ao = s.occlusion(k); vi = np.empty(len(me.loops), int); me.loops.foreach_get("vertex_index", vi); uv = me.uv_layers.new(name="UVMap"); uv.data.foreach_set("uv", np.array([c for f in s.uv for c in f], np.float32).ravel())
        col = np.stack([np.array(s.sw), np.array(s.ph), ao, np.ones(len(v))], 1).astype(np.float32); ca = me.color_attributes.new("Col", "FLOAT_COLOR", "CORNER"); ca.data.foreach_set("color", col[vi].ravel())
        for m in s.mats: me.materials.append(material(m))
        me.polygons.foreach_set("material_index", np.array(s.m, np.int32)); me.polygons.foreach_set("use_smooth", np.ones(len(s.f), bool)); fn = np.zeros((len(v), 3))
        for f in s.f: q = v[list(f)]; c = np.cross(q[1] - q[0], q[2] - q[0]) if len(f) == 3 else np.cross(q[2] - q[0], q[3] - q[1]); fn[list(f)] += c
        N = np.array([U(fn[i]) if n is None else n for i, n in enumerate(s.nm)])
        if s.crown is not None and bend:                          # (a crown's leaves lean their light a little to the crown's outside, so it reads as one body)
            c, sq = np.array(s.crown[0]), np.array(s.crown[1]); o = (v - c) / sq; o /= np.linalg.norm(o, axis=1)[:, None] + 1e-9; leafy = np.array([n is not None for n in s.nm]); sg = np.sign((N * o).sum(1))[:, None]; N2 = N + bend * o * np.where(sg == 0, 1, sg); N2 /= np.linalg.norm(N2, axis=1)[:, None]; N = np.where(leafy[:, None], N2, N)
        me.validate(verbose=False); me.normals_split_custom_set(N[vi].tolist() if len(me.loops) == len(vi) else [tuple(N[l.vertex_index]) for l in me.loops]); me.update(); return ob


# ==================================================================================================== materials (the preview's; the game's are the stage's)
def material(mid, far=False):
    name = "P32_" + mid; m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); new = nt.nodes.new; ln = nt.links.new; leafy = mid in ATLAS or mid.startswith("Far_"); out = new("ShaderNodeOutputMaterial"); b = new("ShaderNodeBsdfPrincipled")
    if mid == "figure": b.inputs["Base Color"].default_value = (0.35, 0.13, 0.08, 1); b.inputs["Roughness"].default_value = 0.8; ln(b.outputs[0], out.inputs[0]); return m

    def img(suf, colour):
        p = os.path.join(TEX, f"P32_{mid}_{suf}.png"); n = new("ShaderNodeTexImage"); n.name = suf
        if os.path.exists(p): n.image = bpy.data.images.load(p, check_existing=True); n.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"; n.image.alpha_mode = "CHANNEL_PACKED"
        return n
    d, n, o = img("D", True), img("N", False), img("ORM", False); vc = new("ShaderNodeVertexColor"); vc.layer_name = "Col"; sp = new("ShaderNodeSeparateColor"); ln(vc.outputs[0], sp.inputs[0]); so = new("ShaderNodeSeparateColor"); ln(o.outputs[0], so.inputs[0])
    ao = new("ShaderNodeMath"); ao.operation = "MULTIPLY"; ln(sp.outputs[2], ao.inputs[0]); ln(so.outputs[0], ao.inputs[1]); mr = new("ShaderNodeMapRange"); mr.inputs["To Min"].default_value = 0.35; ln(ao.outputs[0], mr.inputs[0])
    mx = new("ShaderNodeMix"); mx.data_type = "RGBA"; mx.blend_type = "MULTIPLY"; mx.inputs[0].default_value = 1.0; ln(d.outputs[0], mx.inputs[6]); ln(mr.outputs[0], mx.inputs[7]); ln(mx.outputs[2], b.inputs["Base Color"])
    nm = new("ShaderNodeNormalMap"); nm.uv_map = "UVMap"; ln(n.outputs[0], nm.inputs["Color"]); ln(nm.outputs[0], b.inputs["Normal"]); ln(so.outputs[1], b.inputs["Roughness"]); b.inputs["Specular IOR Level"].default_value = 0.35 if leafy else 0.3; sh = b.outputs[0]
    if leafy:
        tr = new("ShaderNodeBsdfTranslucent"); bright = new("ShaderNodeMix"); bright.data_type = "RGBA"; bright.blend_type = "MULTIPLY"; bright.inputs[0].default_value = 1.0; ln(mx.outputs[2], bright.inputs[6]); bright.inputs[7].default_value = (1.0, 1.15, 0.6, 1); ln(bright.outputs[2], tr.inputs[0]); ln(nm.outputs[0], tr.inputs[1])
        ms = new("ShaderNodeMixShader"); k = new("ShaderNodeMath"); k.operation = "MULTIPLY"; k.inputs[1].default_value = 0.5; ln(o.outputs[1], k.inputs[0]); ln(k.outputs[0], ms.inputs[0]); ln(b.outputs[0], ms.inputs[1]); ln(tr.outputs[0], ms.inputs[2])
        cut = new("ShaderNodeMath"); cut.operation = "GREATER_THAN"; cut.inputs[1].default_value = 0.4; ln(d.outputs[1], cut.inputs[0]); tp = new("ShaderNodeBsdfTransparent"); ma = new("ShaderNodeMixShader"); ln(cut.outputs[0], ma.inputs[0]); ln(tp.outputs[0], ma.inputs[1]); ln(ms.outputs[0], ma.inputs[2]); sh = ma.outputs[0]
    ln(sh, out.inputs[0]); return m


# ==================================================================================================== growing
def colonise(att, root, step_, di, dk, iters=400, pull=(0, 0, 0.0), rng=None):
    """space colonisation: the wood grows toward the points of a crown not yet reached. root: the first nodes, one line. Returns nodes, parents"""
    N = [np.array(p, float) for p in root]; par = [-1] + list(range(len(root) - 1)); att = np.array(att); near = np.full(len(att), 1e9); who = np.zeros(len(att), int); done = 0; pull = np.array(pull, float); seen = set()
    for _ in range(iters):
        for j in range(done, len(N)): d = np.linalg.norm(att - N[j], axis=1); m = d < near; near[m] = d[m]; who[m] = j
        done = len(N); keep = near > dk; att, near, who = att[keep], near[keep], who[keep]
        if not len(att): break
        on = near < di; new = {}
        if not on.any():                                          # (nothing in reach: the top goes on toward the nearest point)
            i = int(near.argmin()); new[who[i]] = U(att[i] - N[who[i]])
        for a, w in zip(att[on], who[on]): new[w] = new.get(w, 0) + U(a - N[w])
        grew = False
        for w, d in new.items():
            q = N[w] + U(U(d) + pull + (np.array([rng.gauss(0, 0.12) for _ in range(3)]) if rng else 0)) * step_; key = (w, tuple(np.round(q / step_ * 3).astype(int)))
            if key in seen: continue
            seen.add(key); N.append(q); par.append(int(w)); grew = True
        if not grew: break
    return np.array(N), par


def wood(p, N, par, mat, r_root, r_tip, e=2.4, sides=(10, 7, 5, 3), sway=None, phase=None, min_r=0.0, thin=2, flare=None, fixed=3):
    """the tubes of a grown skeleton: radii by the pipe rule, each chain its thickest child's; returns radii, way from the trunk, children"""
    n = len(N); ch = [[] for _ in range(n)]
    for i, q in enumerate(par):
        if q >= 0: ch[q].append(i)
    r = np.full(n, 0.0)
    for i in range(n - 1, -1, -1): r[i] = (sum(r[c] ** e for c in ch[i]) or 1.0) ** (1 / e)
    a = math.log(r_root / r_tip) / math.log(r[0]); r = r_tip * r ** a
    main = [max(c, key=lambda k: r[k]) if c else -1 for c in ch]
    for _ in range(4):
        M = N.copy()
        for i in range(fixed, n):
            if main[i] >= 0: M[i] = N[i] * 0.5 + 0.25 * (N[par[i]] + N[main[i]])
        N[:] = M
    starts = [(0, -1)]; done = 0
    while done < len(starts):
        i, q = starts[done]; done += 1; line = ([q] if q >= 0 else []) + [i]
        while main[line[-1]] >= 0 and (line[-1] != q): line.append(main[line[-1]])
        for j in line[(1 if q >= 0 else 0):]: starts += [(c, j) for c in ch[j] if c != main[j]]
        R = [r[j] for j in line]
        if q >= 0: R[0] = min(r[q] * 0.9, r[i] * 1.25)
        if max(R) < min_r or len(line) < 2: continue
        big = max(R); sd = sides[0] if big > 0.13 else sides[1] if big > 0.05 else sides[2] if big > 0.022 else sides[3]
        if big < 0.05 and len(line) > 3: k = [0, *range(1, len(line) - 1, thin), len(line) - 1]; line, R = [line[x] for x in k], [R[x] for x in k]
        P = N[line]; p.tube(P, R, mat, sd, [sway[j] for j in line] if sway is not None else 0, phase[i] if phase is not None else 0.5, shape=flare if q < 0 else None, trunk=q < 0, cap="point")
    return r, ch


def flare_of(rng, h=0.5, amount=0.7, lobes=5, rough=0.05):
    a = [rng.uniform(0, 6.28) for _ in range(4)]; w = [rng.uniform(0.6, 1.3) for _ in range(3)]
    def f(i, q, p):
        k = math.exp(-max(0.0, p[2] + 0.1) / h); return 1 + amount * k * (0.55 + 0.45 * math.cos(lobes * q + a[0]) * w[0] + 0.25 * math.cos((lobes - 2) * q + a[1])) + rough * (math.cos(2 * q + a[2] + p[2] * 0.7) * w[1] + math.cos(3 * q + a[3] - p[2] * 1.3) * w[2]), 0.0
    return f


def cone(p, at, d, L, R, mat="cone_scale", rows=11, sides=12, sway=0.4, phase=0.5, bump=0.13):
    """a seed cone: a plump spindle of scales in a spiral"""
    d = U(np.array(d)); P = np.array([np.array(at) + d * L * i / (rows - 1) for i in range(rows)]); p.tube(P, [R * max(0.16, math.sin(math.pi * (0.10 + 0.84 * i / (rows - 1))) ** 0.62) for i in range(rows)], mat, sides, sway, phase, shape=lambda i, q, c: (1 + bump * (1 if (i + round(q / (2 * math.pi) * sides)) % 2 else -1) * (0.4 if i in (0, rows - 1) else 1), 0.0), cap="point")


# ==================================================================================================== the plants
def CycadRosette():
    p = Plant("CycadRosette", 11); g = p.rng; n = 8; z = np.linspace(-0.2, 0.62, n); P = np.stack([0.05 * (z + 0.2) ** 1.4, -0.06 * (z + 0.2) ** 1.5, z], 1); R = np.array([0.26, 0.27, 0.275, 0.27, 0.262, 0.25, 0.225, 0.17])
    p.tube(P, R, "cycad_armour", 14, 0.0, 0.5, shape=flare_of(g, 0.2, 0.12, 5, 0.04), cap="point", trunk=True); p.scales(P, R * 1.0, "cycad_armour", 170, 0.085, 0.075, 0.05, from_t=0.16); top = P[-1]
    for i in range(46):
        t = (i + 0.5) / 46; az = i * GOLD + g.uniform(-0.2, 0.2); el = lerp(1.25, 0.12, t ** 0.8) + g.uniform(-0.1, 0.1); L = lerp(0.85, 1.42, step(t, 0, 0.5)) * g.uniform(0.86, 1.08)
        p.frond("cycad", g.choice(["frond1", "frond2", "frond3"]), top + V(math.cos(az), math.sin(az), 0) * lerp(0.03, 0.15, t) + V(0, 0, -0.10 * t), az, el, L, lerp(0.55, 1.05, t) * g.uniform(0.8, 1.25), 7, g.uniform(0.3, 0.6), g.uniform(-0.25, 0.25), 0.03, g.random(), 0.12, 0.013, wander=0.3)
    for i in range(7): az = g.uniform(0, 6.28); p.frond("cycad", "dead", top + V(math.cos(az), math.sin(az), 0) * 0.17 + V(0, 0, -0.13), az, g.uniform(-0.5, -0.15), g.uniform(0.7, 1.05), g.uniform(0.7, 1.0), 5, g.uniform(-0.4, 0.2), g.uniform(-0.4, 0.4), 0.02, g.random(), 0.12, 0.011, "stem_dead")
    return p, dict(k=0.5)


def CycadTree():
    p = Plant("CycadTree", 23); g = p.rng; fl = flare_of(g, 0.25, 0.35, 5, 0.05); trunk = np.array([(0, 0, -0.2), (0, 0, 0), (0.02, 0.01, 0.3), (0.06, 0.0, 0.75), (0.07, 0.04, 1.2), (0.05, 0.05, 1.55)]); R = np.array([0.2, 0.19, 0.17, 0.155, 0.16, 0.17]); sway = [0, 0, 0.01, 0.03, 0.06, 0.09]
    p.tube(trunk, R, "cycad_armour", 12, sway, 0.5, shape=fl, trunk=True, cap="point"); p.scales(trunk, R, "cycad_armour", 95, 0.085, 0.07, 0.032, sway, from_t=0.16); f = trunk[-1] - V(0, 0, 0.12)
    for a, (az, out, hgt, r) in enumerate(((0.4, 0.62, 1.38, 0.115), (2.35, 0.78, 0.92, 0.11), (4.4, 0.55, 0.62, 0.10), (5.5, 1.0, 1.12, 0.095))):
        ph = g.random(); d = V(math.cos(az), math.sin(az), 0); A = np.array([f, f + d * out * 0.45 + V(0, 0, hgt * 0.22), f + d * out * 0.85 + V(0, 0, hgt * 0.6), f + d * out + V(0, 0, hgt)]); sw = np.array([0.08, 0.11, 0.17, 0.25]); Ra = np.array([r * 1.15, r, r, r * 1.08])
        p.tube(A, Ra, "cycad_armour", 9, sw, ph, cap="point"); p.scales(A, Ra, "cycad_armour", 34, 0.07, 0.06, 0.026, sw, ph, from_t=0.25); m = 21 - 2 * a
        for i in range(m):
            t = (i + 0.5) / m; q = i * GOLD + g.uniform(-0.25, 0.25); p.frond("cycad", g.choice(["frond1", "frond2", "frond3"]), A[-1] + V(math.cos(q), math.sin(q), 0) * 0.05 * (0.4 + t), q, lerp(0.95 if a in (0, 1, 3) else 1.3, 0.05, t ** 0.75) + g.uniform(-0.12, 0.12), g.uniform(0.9, 1.25) * lerp(0.85, 1.08, t), lerp(0.5, 1.15, t) * g.uniform(0.8, 1.25), 6, g.uniform(0.25, 0.55), g.uniform(-0.3, 0.3), 0.25, ph + g.uniform(-0.05, 0.05), 0.12, 0.011, wander=0.3)
        for i in range(3): q = g.uniform(0, 6.28); p.frond("cycad", "dead", A[-1] + V(math.cos(q), math.sin(q), 0) * 0.09 - V(0, 0, 0.05), q, -0.5, g.uniform(0.6, 0.85), 0.8, 4, 0.1, g.uniform(-0.4, 0.4), 0.22, ph, 0.12, 0.009, "stem_dead")
        if a in (0, 1, 3): cone(p, A[-1] + V(0, 0, 0.02), d * 0.2 + UP, (0.62, 0.44, 0, 0.5)[a], (0.125, 0.095, 0, 0.105)[a], sway=0.28, phase=ph)
    p.grow(1.12); return p, dict(k=0.5)


def fiddle(p, at, az, h, r, phase, sway0):
    """a young frond still curled: a stalk and its spiral"""
    P = [np.array(at, float)]; d = V(math.cos(az), math.sin(az), 0)
    for i in range(4): P.append(P[-1] + (UP + d * 0.10 * i) * h / 4)
    a = math.pi / 2 - 0.35; q = h * 0.16
    for i in range(13): a += 0.62; q *= 0.86; P.append(P[-1] + (UP * math.sin(a) - d * math.cos(a)) * q)
    m = len(P); p.tube(np.array(P), [r * (1 - 0.35 * i / m) for i in range(m)], "fern", 4, [sway0 + 0.3 * i / m for i in range(m)], phase, el="stem_hair", cap="point")


def treefern(name, seed, H, r0, r1, n, L, pairs, seg, lean, dead, curls):
    p = Plant(name, seed); g = p.rng; m = 11; z = np.concatenate([[-0.2, 0.0], np.linspace(0.18, H, m)]); a = g.uniform(0, 6.28); off = lambda q: lean * (max(q, 0) / H) ** 1.7; P = np.array([(math.cos(a) * off(q) + 0.05 * math.sin(q * 1.7), math.sin(a) * off(q) + 0.05 * math.sin(q * 1.1 + 1) - 0.05 * math.sin(1), q) for q in z])
    R = np.array([lerp(r0, r1, min(1, max(0, q) / H) ** 0.6) for q in z]); sway = [0.22 * (max(0, q) / H) ** 1.7 for q in z]; f0 = flare_of(g, 0.35, 0.5, 6, 0.05); p.tube(P, R, "fern_trunk", 12, sway, 0.5, shape=lambda i, q, c: (f0(i, q, c)[0] * (1 + 0.06 * math.sin(q * 5 + i * 2.1)), 0.0), trunk=True, cap="point")
    p.scales(P, R, "fern_trunk", int(22 * H), 0.075, 0.12, 0.03, sway, from_t=0.35, lift=1.4); top = P[-1]; s0 = sway[-1]
    for i in range(n):
        t = (i + 0.5) / n; az = i * GOLD + g.uniform(-0.2, 0.2); p.fern(top + V(math.cos(az), math.sin(az), 0) * r1 * 0.6, az, lerp(1.1, 0.22, t ** 0.8) + g.uniform(-0.1, 0.1), L * lerp(0.78, 1.0, step(t, 0, 0.4)) * g.uniform(0.86, 1.08), lerp(0.75, 1.35, t) * g.uniform(0.85, 1.2), pairs, g.choice(["pinna1", "pinna2"]), 0.31, seg, s0 + 0.03, g.random(), 0.014 * L / 2.2, wander=0.35, roll=g.uniform(-0.22, 0.22))
    for i in range(dead): az = i * GOLD * 1.7 + g.uniform(-0.4, 0.4); p.fern(top + V(math.cos(az), math.sin(az), 0) * r1 * 0.9 - V(0, 0, 0.12 + 0.1 * g.random()), az, g.uniform(-0.75, -0.2), L * g.uniform(0.5, 0.8), g.uniform(0.75, 1.1), max(6, pairs - 5), "dead", 0.26, 1, s0, g.random(), 0.015, "stem_dead", 0.9, 0.5, g.uniform(-0.6, 0.6), ragged=0.22)
    for i in range(curls): az = g.uniform(0, 6.28); fiddle(p, top + V(math.cos(az), math.sin(az), 0) * r1 * 0.45, az, g.uniform(0.6, 1.0) * L / 2.2, 0.019, g.random(), s0)
    return p, dict(k=0.45)


def TreeFern(): return treefern("TreeFern", 31, 2.75, 0.17, 0.125, 20, 2.2, 14, 2, 0.28, 8, 5)
def TreeFernTall(): return treefern("TreeFernTall", 47, 6.5, 0.27, 0.16, 30, 3.0, 18, 3, 0.75, 16, 6)


def AraucariaYoung():
    p = Plant("AraucariaYoung", 53, ((0, 0, 7.5), (3.6, 3.6, 9.5))); g = p.rng; H = 17.4; n = 24; z = np.concatenate([[-0.2, 0, 0.25, 0.6], np.linspace(1.2, H, n)]); P = np.array([(0.10 * math.sin(q * 0.5) * min(1, max(q, 0) / 3), 0.12 * math.sin(q * 0.37 + 0.8) * min(1, max(q, 0) / 3), q) for q in z]); R = np.array([0.27 * (1 - 0.93 * (max(q, 0) / H) ** 0.9) for q in z])
    sway = [0.3 * (max(0, q) / H) ** 1.7 for q in z]; at = lambda q: V(np.interp(q, z, P[:, 0]), np.interp(q, z, P[:, 1]), q); p.tube(P, R, "araucaria_bark", 12, sway, 0.5, shape=flare_of(g, 0.4, 0.5, 6, 0.04), trunk=True, cap="point"); q = 1.9; a0 = 0.0
    while q < H - 0.25:
        x = (q - 1.9) / (H - 1.9); full = 3.9 * (1 - x) ** 0.78 * (0.72 + 0.28 * step(x, 0, 0.14)) + 0.32; m = g.choice([5, 6, 6, 7]) if x > 0.08 else 4; a0 += 0.6 + g.uniform(-0.2, 0.2); ph = g.random()
        for j in range(m):
            if g.random() < 0.05: continue
            az = a0 + 2 * math.pi * j / m + g.uniform(-0.18, 0.18); L = full * g.uniform(0.78, 1.12); o = at(q + g.uniform(-0.08, 0.08)); s0 = float(np.interp(q, z, sway)); e0 = lerp(-0.12, 0.62, x ** 1.4) + g.uniform(-0.08, 0.08); ph1 = ph + j * 0.13; k = 6
            B = [o]                                               # (out and a little down, its end turned up again)
            for i in range(k): t = (i + 0.5) / k; B.append(B[-1] + polar(az + 0.12 * math.sin(3 * t + j), e0 - 0.42 * math.sin(math.pi * min(1, t * 1.15)) * (1 - 0.5 * x) + 0.45 * t * t) * L / k)
            B = np.array(B); rb = max(0.011, 0.015 * L ** 0.9); sw = lambda t: s0 + (0.9 - s0) * t ** 1.5 * min(1, L / 2.2); p.tube(B, np.linspace(rb, rb * 0.3, k + 1), "araucaria_bark", 4 if L > 1.5 else 3, [sw(i / k) for i in range(k + 1)], ph1); T = np.gradient(B, axis=0); S = p.side(B); t_ = np.linspace(0, 1, k + 1); pt = lambda A, t: np.array([np.interp(t, t_, A[:, c]) for c in range(3)])
            i0 = 2 if L > 1.6 else 1; p.rope("araucaria", g.choice(["rope1", "rope2"]), B[i0:], (sw(i0 / k), min(1, sw(1) + 0.08)), ph1, wide=min(1.5, 0.9 / max(0.6, L * (1 - i0 / k)) * 1.25), turn=g.uniform(0, 1.5)); c = max(1, int(L * 2.5))
            for i in range(c):
                for sd in (-1, 1):
                    if g.random() < 0.07: continue
                    t = lerp(0.24 if L > 1.6 else 0.12, 0.93, (i + 0.5 + g.uniform(-0.3, 0.3)) / c); ln = min(1.15, L * 0.42) * (1 - 0.55 * t) * g.uniform(0.75, 1.2) + 0.12; Ti = U(pt(T, t)); d = U(Ti * g.uniform(0.6, 0.95) + pt(S, t) * sd * 0.95 + UP * g.uniform(-0.22, 0.15)); b = pt(B, t); q1 = b + d * ln * 0.5; d2 = U(d + UP * g.uniform(0.05, 0.4) + Ti * 0.15)
                    p.rope("araucaria", g.choice(["rope1", "rope2"]), np.array([b, q1, q1 + d2 * ln * 0.5]), (sw(t), min(1, sw(t) + 0.15)), ph1 + g.uniform(-0.03, 0.03), wide=0.72 / max(ln, 0.45), turn=g.uniform(0, 1.5))
        q += lerp(0.62, 0.36, x) * g.uniform(0.75, 1.25)
    o = at(H); p.rope("araucaria", "rope1", np.array([o - V(0, 0, 0.3), o + V(0.01, 0, 0.1), o + V(0.03, 0.01, 0.55)]), (0.3, 0.5), 0.5)
    for j in range(5): az = j * 1.26; p.rope("araucaria", "rope2", np.array([o - V(0, 0, 0.1), o + polar(az, 0.5) * 0.25, o + polar(az, 0.5) * 0.25 + polar(az, 0.9) * 0.25]), (0.3, 0.5), 0.5)
    return p, dict(k=0.42, bend=0.3)


def AraucariaOld():
    p = Plant("AraucariaOld", 67, ((0, 0, 19.0), (5.5, 5.5, 4.5))); g = p.rng; H = 24.0; z = np.concatenate([[-0.2, 0, 0.3, 0.7, 1.3], np.linspace(2.4, H, 20)]); P = np.array([(0.35 * math.sin(q * 0.19) * min(1, max(q, 0) / 5), 0.28 * math.sin(q * 0.14 + 2.0) * min(1, max(q, 0) / 5), q) for q in z]); R = np.array([0.50 * (1 - 0.78 * (max(q, 0) / H) ** 1.5) for q in z])
    sway = [0.22 * (max(0, q) / H) ** 2 for q in z]; at = lambda q: V(np.interp(q, z, P[:, 0]), np.interp(q, z, P[:, 1]), q); p.tube(P, R, "araucaria_bark", 18, sway, 0.5, shape=flare_of(g, 0.7, 0.75, 7, 0.045), trunk=True, cap="point")
    for i in range(11):                                           # (dead stubs below the crown)
        q = g.uniform(7.0, 15.6); az = g.uniform(0, 6.28); o = at(q); L = g.uniform(0.25, 1.3); d = polar(az, g.uniform(-0.35, 0.15)); s0 = float(np.interp(q, z, sway)); p.tube(np.array([o, o + d * L * 0.6, o + d * L + V(0, 0, -0.08 * L)]), [0.075, 0.05, 0.03], "araucaria_bark", 5, s0, 0.5, cap="point")
    N = 32
    for i in range(N):
        x = (i + 0.5) / N; q = lerp(17.3, H - 0.1, x ** 0.9); az = i * GOLD + g.uniform(-0.3, 0.3); o = at(q); s0 = float(np.interp(q, z, sway)); ph = g.random(); reach = lerp(6.9, 3.3, x ** 1.9) * g.uniform(0.7, 1.14); rise = lerp(1.7, 0.75, x) * g.uniform(0.7, 1.25); k = 7; d = V(math.cos(az), math.sin(az), 0); sd = V(-d[1], d[0], 0); w = g.uniform(-0.5, 0.5)
        B = np.array([o + d * reach * t + sd * w * math.sin(t * 2.6) + UP * (-0.55 * reach / 6 * math.sin(math.pi * min(1, t * 1.5)) + rise * t ** 2.2) for t in np.linspace(0, 1, k + 1)]); rb = 0.035 + 0.0185 * reach; sw = lambda t: s0 + (0.85 - s0) * t ** 1.5
        p.tube(B, rb * (1 - 0.72 * np.linspace(0, 1, k + 1)), "araucaria_bark", 6, [sw(t) for t in np.linspace(0, 1, k + 1)], ph); t_ = np.linspace(0, 1, k + 1); pt = lambda A, t: np.array([np.interp(t, t_, A[:, c]) for c in range(3)]); T = np.gradient(B, axis=0); subs = 3 + int(reach * 1.55)
        for j in range(subs + 1):                                 # (side limbs toward the end, each a hand of leafy ropes turned up)
            last = j == subs; t = 1.0 if last else lerp(0.40, 0.97, (j + g.uniform(0.2, 0.8)) / subs); b = pt(B, t); Ti = U(pt(T, t)); side = (1 if j % 2 else -1) * U(np.cross(Ti, UP)); ln = 0.35 if last else lerp(1.5, 0.6, t) * g.uniform(0.7, 1.2) * min(1, reach / 4 + 0.3); d1 = U(Ti * g.uniform(0.5, 1.0) + side * (0 if last else 0.95) + UP * g.uniform(-0.05, 0.3)); C = np.array([b, b + d1 * ln * 0.55, b + d1 * ln + UP * 0.18 * ln]); s1 = sw(t); ph1 = ph + g.uniform(-0.05, 0.05)
            if not last: p.tube(C, [0.03, 0.022, 0.015], "araucaria_bark", 3, [s1, s1 + 0.03, s1 + 0.06], ph1)
            m = g.randint(8, 10)
            for h in range(m):
                u = (h + 0.5) / m; e = C[1] * (1 - u) + C[2] * u if h > 2 else C[2]; a = h * GOLD + g.uniform(-0.3, 0.3); l2 = g.uniform(0.6, 1.0); f1 = U(d1 * 0.75 + V(math.cos(a), math.sin(a), 0) * 0.95 + UP * g.uniform(-0.15, 0.35)); m1 = e + f1 * l2 * 0.5; f2 = U(f1 + UP * g.uniform(0.35, 0.9))
                p.rope("araucaria", g.choice(["rope1", "rope2", "rope1"]), np.array([e, m1, m1 + f2 * l2 * 0.5]), (s1 + 0.05, min(1, s1 + 0.2)), ph1 + g.uniform(-0.02, 0.02), wide=0.85 / l2, turn=g.uniform(0, 1.5))
    return p, dict(k=0.4, bend=0.3)


def twigs(p, fam, els, N, par, r, ch, sway, phase, limit, size, per, spread, up, hang, seg=2, fold=(-0.25, 0.3), centre=None, most=9999, across=2):
    """leafy twigs on the thin ends of a grown skeleton"""
    g = p.rng; ends = [i for i in range(1, len(N)) if r[i] <= limit and N[i][2] > 1.0]; g.shuffle(ends); made = 0
    for i in ends:
        d0 = U(N[i] - N[par[i]]); m = per + (2 if not ch[i] else 0)
        for j in range(m):
            if made >= most: return made
            o = U(N[i] - centre) if centre is not None else V(0, 0, 0); a = np.array([g.gauss(0, 1) for _ in range(3)]); d = U(d0 * 0.7 + U(a) * spread + o * 0.45 + UP * up); L = g.uniform(*size); b = N[par[i]] * (1 - (f := g.random())) + N[i] * f; P = [b]
            for k in range(seg): d = U(d - UP * hang * (k + 0.5) / seg); P.append(P[-1] + d * L / seg)
            S = p.side(np.array(P), g.uniform(-0.8, 0.8)); s0 = sway[i]; p.leaf(fam, g.choice(els), np.array(P), S, (s0, min(1, s0 + 0.25)), phase[i] + g.uniform(-0.04, 0.04), g.uniform(*fold), across=across, mirror=g.random() < 0.5); made += 1
    return made


def grown(p, att, root, step_, di, dk, mat, r_root, r_tip, H, flare, e=2.4, pull=(0, 0, 0), thin=2, min_r=0.0, top_sway=0.3, sides=(12, 7, 5, 3)):
    N, par = colonise(att, root, step_, di, dk, pull=pull, rng=p.rng); n = len(N); way = np.zeros(n); limb = np.zeros(n); k = len(root)
    for i in range(1, n): way[i] = way[par[i]] + (np.linalg.norm(N[i] - N[par[i]]) if i >= k else 0); limb[i] = limb[par[i]] if way[i] > step_ * 3.5 else p.rng.random()
    sway = np.array([0.0 if q[2] <= 0 else top_sway * (q[2] / H) ** 1.7 for q in N]) + 0.45 * (way / max(way.max(), 1e-6)) ** 1.3; phase = limb; r, ch = wood(p, N, par, mat, r_root, r_tip, e, sides, sway, phase, min_r, thin, flare, k - 3); return N, par, r, ch, sway, phase


def Ginkgo():
    p = Plant("Ginkgo", 71, ((0.2, 0, 8.2), (4.2, 4.2, 5.2))); g = p.rng; att = []
    lobes = [((0.3, 0.2, 10.6), (2.3, 2.2, 3.0)), ((-1.6, 1.0, 7.8), (2.5, 2.3, 2.4)), ((1.9, -0.9, 7.2), (2.6, 2.4, 2.4)), ((0.3, -2.0, 5.6), (2.2, 2.0, 1.6)), ((-0.6, 2.3, 5.2), (1.9, 1.9, 1.5)), ((2.4, 1.7, 9.2), (1.6, 1.5, 1.9)), ((-2.6, -1.3, 5.9), (1.8, 1.7, 1.6))]
    for (c, s_) in lobes:
        for _ in range(int(80 * s_[0] * s_[1] * s_[2] / 6)): d = U(np.array([g.gauss(0, 1) for _ in range(3)])); att.append(np.array(c) + d * np.array(s_) * g.random() ** 0.36)
    root = [(0, 0, -0.2), (0, 0, 0), (0.01, 0, 0.3), (0.03, 0.02, 0.7), (0.06, 0.03, 1.15), (0.09, 0.02, 1.6), (0.10, 0.0, 2.05), (0.13, 0.0, 2.5)]; r = grown(p, att, root, 0.33, 2.4, 0.52, "ginkgo_bark", 0.30, 0.0085, 13.5, flare_of(g, 0.45, 0.7, 6, 0.05), 2.3, (0, 0, 0.18), min_r=0.0095)
    p.notes["twigs"] = twigs(p, "ginkgo", ["twig1", "twig2", "twig3"], *r[:4], r[4], r[5], 0.036, (0.40, 0.66), 3, 0.85, 0.25, 0.35, 2, (-0.2, 0.35), V(0.2, 0, 7.5), 3300); return p, dict(k=0.42, bend=0.35)


def Cheirolepis():
    p = Plant("Cheirolepis", 83, ((0.5, 0, 7.0), (3.4, 3.2, 4.8))); g = p.rng; att = []
    lobes = [((0.75, 0.1, 10.4), (1.25, 1.2, 1.5)), ((1.7, 0.7, 8.7), (1.7, 1.5, 0.95)), ((-0.9, -0.6, 8.3), (1.8, 1.6, 0.9)), ((0.9, -1.8, 6.7), (1.8, 1.7, 0.85)), ((-1.7, 1.2, 6.3), (1.9, 1.6, 0.8)), ((2.4, 1.1, 5.7), (1.7, 1.6, 0.75)), ((-1.6, -1.7, 4.6), (1.6, 1.5, 0.7)), ((0.7, 2.3, 4.6), (1.6, 1.4, 0.65))]
    for (c, s_) in lobes:
        for _ in range(int(95 * s_[0] * s_[1] * s_[2] / 2.4)): d = U(np.array([g.gauss(0, 1) for _ in range(3)])); att.append(np.array(c) + d * np.array(s_) * g.random() ** 0.36)
    zs = [-0.2, 0, 0.25, 0.6, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 4.5, 5.0, 5.5, 6.0, 6.5, 7.0, 7.5, 8.0]; root = [(0.012 * max(q, 0) ** 1.9 + 0.10 * math.sin(max(q, 0) * 0.9), 0.09 * math.sin(max(q, 0) * 0.75), q) for q in zs]
    r = grown(p, att, root, 0.30, 2.2, 0.5, "conifer_bark", 0.24, 0.008, 11.8, flare_of(g, 0.4, 0.65, 7, 0.07), 2.3, (0, 0, 0.05), min_r=0.0085)
    p.notes["twigs"] = twigs(p, "conifer", ["spray1", "spray2", "spray3", "spray4"], *r[:4], r[4], r[5], 0.032, (0.36, 0.62), 4, 0.75, 0.2, 0.4, 2, (-0.35, 0.1), V(0.5, 0, 6.0), 4200); return p, dict(k=0.4, bend=0.35)


def horsetail(name, seed, stems, spread, hgt, r0, node, wl, fans, bare):
    p = Plant(name, seed); g = p.rng
    for j in range(stems):
        a = j * GOLD + g.uniform(-0.3, 0.3); d = spread * math.sqrt((j + 0.3) / stems) * g.uniform(0.8, 1.15); c = V(math.cos(a) * d, math.sin(a) * d, 0); H = g.uniform(*hgt) * (1 - 0.22 * (d / spread) ** 2); r = r0 * (0.55 + 0.45 * H / hgt[1]) * g.uniform(0.85, 1.12); ph = g.random(); lean = g.uniform(0.02, 0.13) + 0.10 * d / spread + (0.14 if j % 6 == 5 else 0); la = a + g.uniform(-0.9, 0.9)
        z = [-0.2, 0.0]; q = -node * g.uniform(0.0, 0.8); nd = node * g.uniform(0.8, 1.15); low = bare * g.uniform(0.6, 1.35); bend = g.choice([1.8, 1.8, 2.6, 3.2])
        while q < H: q += nd * g.uniform(0.86, 1.14) * (0.6 + 0.75 * math.sin(math.pi * min(1, 0.18 + 0.8 * q / H))); z.append(min(max(q, 0.02), H))
        if z[-1] - z[-2] < 0.01: z.pop()
        P = np.array([c + V(math.cos(la), math.sin(la), 0) * lean * H * (max(0, q) / H) ** bend + V(0, 0, q) for q in z]); R = np.array([r * (1 - 0.72 * (max(0, q) / H) ** 1.5) for q in z]); sw = [0.0 if q <= 0 else 0.75 * (q / H) ** 1.6 for q in z]; p.tube(P, R, "horsetail_stem", 6, sw, ph, trunk=j == 0)
        for i in range(1, len(z)):
            t = z[i] / H
            if z[i] < 0.04: continue
            T = U(P[i] - P[i - 1]); Rr = R[i]; p.tube(np.array([P[i] - T * Rr * 0.3, P[i] + T * Rr * 2.2]), [Rr * 1.06, Rr * 1.38], "horsetail", 6, sw[i], ph, el="sheath")
            if t < low or i == len(z) - 1: continue
            x = (t - low) / (1 - low); L = wl * math.sin(math.pi * (0.16 + 0.80 * x)) ** 0.8 * g.uniform(0.85, 1.12) * (0.6 + 0.4 * H / hgt[1]); b0 = g.uniform(0, 6.28)
            for f in range(fans):
                b = b0 + 2 * math.pi * f / fans + g.uniform(-0.15, 0.15); Q = p.curve(P[i] + T * Rr * 0.8 + polar(b, 0) * Rr * 0.8, b, g.uniform(0.55, 0.9), L * g.uniform(0.88, 1.1), g.uniform(0.45, 0.85), 2); p.leaf("horsetail", g.choice(["whorl1", "whorl2"]), Q, p.side(Q), (sw[i], min(1, sw[i] + 0.25)), ph + g.uniform(-0.04, 0.04), g.uniform(-0.1, 0.12), mirror=g.random() < 0.5)
        if g.random() < 0.55: cone(p, P[-1] - V(0, 0, 0.01), P[-1] - P[-2], r0 * 3.0, r0 * 0.62, rows=6, sides=7, sway=sw[-1], phase=ph)
        else: p.tube(np.array([P[-1], P[-1] + U(P[-1] - P[-2]) * r0 * 3]), [R[-1], 0.001], "horsetail_stem", 4, [sw[-1], sw[-1] + 0.05], ph)
    return p, dict(k=0.45)


def HorsetailGiant(): return horsetail("HorsetailGiant", 89, 14, 0.62, (1.9, 4.0), 0.043, 0.30, 0.52, 4, 0.30)
def HorsetailSmall(): return horsetail("HorsetailSmall", 97, 14, 0.27, (0.45, 1.0), 0.011, 0.105, 0.21, 3, 0.22)


def flower(p, at, d, R, sway, phase, open_=1.0):
    """Williamsonia's flower: a ring of pointed bracts round a scaly dome"""
    g = p.rng; d = U(np.array(d, float)); a = U(np.cross(d, V(1, 0, 0) if abs(d[0]) < 0.8 else V(0, 1, 0))); b = np.cross(d, a); at = np.array(at, float)
    p.tube(np.array([at - d * R * 0.5, at, at + d * R * 0.05]), [R * 0.12, R * 0.2, R * 0.28], "bennettite", 6, sway, phase, el="stem"); cone(p, at + d * R * 0.02, d, R * 0.62, R * 0.27, rows=6, sides=9, sway=sway, phase=phase, bump=0.09); m = 13
    for i in range(m):
        q = 2 * math.pi * i / m + g.uniform(-0.12, 0.12); lay = i % 2; o = a * math.cos(q) + b * math.sin(q); L = R * g.uniform(0.92, 1.12) * (1 - 0.1 * lay); tilt = lerp(1.25, 0.55, open_) + 0.16 * lay + g.uniform(-0.1, 0.1); P = [at + o * R * 0.2]
        for k in range(3): t = tilt + 0.32 - 0.5 * open_ * k / 2; P.append(P[-1] + (o * math.cos(t) + d * math.sin(t)) * L / 3)
        P = np.array(P); p.leaf("bennettite", g.choice(["petal1", "petal2"]), P, np.cross(o, d) * -1, (sway, sway + 0.06), phase, 0.3, mirror=g.random() < 0.5, wide=1.0)


def Williamsonia():
    p = Plant("Williamsonia", 101); g = p.rng; T0 = np.array([(0, 0, -0.2), (0, 0, 0), (0.01, 0.01, 0.22), (0.04, 0.0, 0.5), (0.05, -0.03, 0.8)]); R0 = np.array([0.125, 0.115, 0.098, 0.088, 0.085]); sw = [0, 0, 0.02, 0.05, 0.09]; p.tube(T0, R0, "cycad_armour", 10, sw, 0.5, shape=flare_of(g, 0.2, 0.4, 5, 0.05), trunk=True, cap="point"); p.scales(T0, R0, "cycad_armour", 75, 0.05, 0.045, 0.02, sw, from_t=0.2); tips = []
    def arm(o, az, el, L, r, s0, ph, depth):
        A = p.curve(o, az, el, L, -0.75, 3, 0.4); s_ = np.linspace(s0, s0 + 0.13, 4); Ra = np.linspace(r, r * 0.84, 4); p.tube(A, Ra, "cycad_armour", 7, s_, ph, cap="point"); p.scales(A, Ra, "cycad_armour", 22, 0.042, 0.038, 0.015, s_, ph, from_t=0.2)
        if depth and g.random() < 0.9:
            for q in (-0.8, 0.75): arm(A[-1] - V(0, 0, 0.02), az + q + g.uniform(-0.2, 0.2), 0.75, L * g.uniform(0.6, 0.85), r * 0.8, s0 + 0.13, ph + 0.05, depth - 1)
        else: tips.append((A[-1], U(A[-1] - A[-2]), s0 + 0.13, ph))
    for az, z, L, d in ((0.3, 0.78, 0.55, 1), (2.5, 0.72, 0.62, 1), (4.3, 0.55, 0.6, 0), (5.4, 0.8, 0.7, 0)): arm(V(0.05, -0.02, z), az, 0.55, L, 0.066, 0.07, g.random(), d)
    for k, (o, d, s0, ph) in enumerate(tips):
        m = g.randint(13, 16); fl = k % 3 != 2
        for i in range(m): t = (i + 0.5) / m; q = i * GOLD + g.uniform(-0.25, 0.25); p.frond("bennettite", g.choice(["frond1", "frond2"]), o + V(math.cos(q), math.sin(q), 0) * 0.03, q, lerp(1.05 if fl else 1.4, 0.0, t ** 0.8) + g.uniform(-0.12, 0.12), g.uniform(0.48, 0.74), lerp(0.3, 0.95, t) * g.uniform(0.7, 1.3), 4, g.uniform(0.1, 0.4), g.uniform(-0.3, 0.3), s0, ph + g.uniform(-0.05, 0.05), 0.1, 0.007, wander=0.3)
        if fl: flower(p, o + d * 0.10, d + UP * 0.5, g.uniform(0.165, 0.205), s0 + 0.05, ph, g.choice([1.0, 0.85, 0.45]))
    for q, z in ((1.4, 0.62), (3.5, 0.7)): flower(p, V(0.045, -0.02, z) + polar(q, 0.3) * 0.13, polar(q, 0.5), 0.15, 0.06, 0.5, 0.95)
    p.grow(1.18); return p, dict(k=0.5)


def SeedFern():
    p = Plant("SeedFern", 103); g = p.rng
    for j in range(8):
        a = j * GOLD; el = lerp(1.45, 0.95, j / 7) + g.uniform(-0.08, 0.08); H = lerp(1.65, 0.95, j / 7) * g.uniform(0.9, 1.1); o = V(math.cos(a), math.sin(a), 0) * (0.03 + 0.012 * j); ph = g.random(); A = p.curve(o, a, el, H, g.uniform(0.2, 0.7), 6, 0.9); B = np.vstack([[o * 0.7 + V(0, 0, -0.2)], A]); r = 0.021 * H / 1.4 + 0.004; t_ = np.linspace(0, 1, 7); sw = [0.0, *[0.0 if i == 0 else 0.5 * t ** 1.4 for i, t in enumerate(t_)]]
        p.tube(B, [r * 1.25, *np.linspace(r * 1.15, r * 0.16, 7)], "seedfern", 5, sw, ph, el="stem", trunk=j == 0, cap="point"); m = int(16 * H / 1.4) + 3
        for i in range(m):                                        # (a leaf that forks: two blades from one stalk)
            t = lerp(0.26, 1.0, ((i + 1) / m) ** 0.8); b = np.array([np.interp(t, t_, A[:, c]) for c in range(3)]); q = i * GOLD + g.uniform(-0.4, 0.4) + a; s0 = 0.5 * t ** 1.4; e = lerp(0.15, 1.0, t ** 1.6) + g.uniform(-0.15, 0.15); L = g.uniform(0.38, 0.56) * lerp(1.1, 0.85, t); K = p.curve(b, q, e, L * 0.3, 0.15, 2); p.tube(K, [0.006, 0.005, 0.004], "seedfern", 3, [s0, s0 + 0.05, s0 + 0.1], ph, el="stem_green")
            for sd in (-1, 1): f = g.uniform(0.26, 0.46); Q = p.curve(K[-1], q + sd * f, e - 0.12, L * g.uniform(0.85, 1.1), g.uniform(0.6, 1.15), 4, 0.3); p.leaf("seedfern", g.choice(["frond1", "frond2"]), Q, p.side(Q, sd * g.uniform(-0.1, 0.35)), (s0 + 0.1, min(1, s0 + 0.5)), ph + g.uniform(-0.05, 0.05), g.uniform(0.0, 0.3), mirror=sd > 0)
    return p, dict(k=0.5)


def groundfern(name, seed, n, L, els, el0, droop, seg, wide, curls, fold=(0.05, 0.3), dead=2):
    p = Plant(name, seed); g = p.rng; p.tube(np.array([(0, 0, -0.2), (0, 0, 0), (0.0, 0, L[1] * 0.05)]), [L[1] * 0.05, L[1] * 0.075, L[1] * 0.045], "fern", 6, 0.0, 0.5, el="stem_hair", trunk=True, cap="point")
    for i in range(n + dead):
        t = (i % n + 0.5) / n; az = i * GOLD + g.uniform(-0.35, 0.35); old = i >= n; l = g.uniform(*L) * (1 - 0.12 * (1 - t)); o = V(math.cos(az), math.sin(az), 0) * L[1] * 0.045 + V(0, 0, L[1] * 0.015)
        p.frond("fern", "dead_small" if old else g.choice(els), o, az, (lerp(el0[0], el0[1], t ** 0.8) if not old else 0.25) + g.uniform(-0.12, 0.12), l, droop * (1.5 if old else lerp(0.7, 1.2, t)) * g.uniform(0.8, 1.3), seg, g.uniform(*fold), g.uniform(-0.35, 0.35), 0.0, g.random(), 0.16, 0.0055 * L[1] / 0.8, "stem_dead" if old else "stem", wide * g.uniform(0.9, 1.1), 0.5)
    for i in range(curls): az = g.uniform(0, 6.28); fiddle(p, V(math.cos(az), math.sin(az), 0) * L[1] * 0.03, az, L[1] * g.uniform(0.25, 0.4), 0.007 * L[1] / 0.8, g.random(), 0.05)
    return p, dict(k=0.5)


def FernLarge(): return groundfern("FernLarge", 107, 18, (0.85, 1.15), ["narrow1", "narrow2"], (1.35, 0.6), 0.95, 6, 1.0, 3)
def FernMid(): return groundfern("FernMid", 109, 18, (0.52, 0.78), ["broad1", "broad2"], (1.3, 0.45), 0.9, 5, 0.9, 2, (-0.15, 0.2))
def FernLow(): return groundfern("FernLow", 113, 21, (0.34, 0.52), ["narrow2", "narrow1"], (1.05, 0.15), 0.8, 4, 1.15, 2, (0.0, 0.25), 1)


def ClubMoss():
    p = Plant("ClubMoss", 127); g = p.rng; p.tube(np.array([(0, 0, -0.2), (0, 0, 0.005)]), [0.02, 0.03], "clubmoss", 4, 0, 0.5, el="stem", trunk=True); a = [g.uniform(0, 6.28) for _ in range(4)]; rim = lambda q: 0.56 * (1 + 0.22 * math.cos(2 * q + a[0]) + 0.16 * math.cos(3 * q + a[1]) + 0.12 * math.cos(5 * q + a[2])); pts = []
    while len(pts) < 128:                                         # (a mat with an uneven rim, thinner to it, some shoots strayed beyond)
        q, d = g.uniform(0, 6.28), math.sqrt(g.random()) * (1.0 if g.random() < 0.93 else 1.3); c = V(math.cos(q), math.sin(q), 0) * d * rim(q); near = min((float(np.linalg.norm(c - o)) for o, _ in pts), default=1)
        if near > 0.045 and g.random() > 0.35 * d: pts.append((c, 1.12 - 0.5 * d + 0.22 * math.sin(c[0] * 9 + a[3]) * math.sin(c[1] * 8)))
    for c, k in pts:
        h = g.uniform(0.12, 0.2) * max(0.5, k); ph = g.random(); s0 = g.uniform(0, 3.14); d = U(V(g.gauss(0, 0.32) + c[0] * 0.5, g.gauss(0, 0.32) + c[1] * 0.5, 1)); el = g.choice(["shoot1", "shoot2", "shoot3"]); c = np.array([c[0], c[1], -0.025]); m = 3 if k > 0.7 else 2
        for q in range(m): p.leaf("clubmoss", el, np.array([c, c + (d + V(g.gauss(0, 0.16), g.gauss(0, 0.16), 0)) * h]), V(math.cos(s0 + q * 3.14 / m), math.sin(s0 + q * 3.14 / m), 0), (0.0, 0.6), ph, across=1, wide=1.25, mirror=g.random() < 0.5)
        if g.random() < 0.6: q = g.uniform(0, 6.28); l = g.uniform(0.12, 0.2); b = np.array([c[0], c[1], 0.018]); p.leaf("clubmoss", g.choice(["shoot1", "shoot2", "shoot3"]), np.array([b, b + polar(q, 0.12) * l]), V(math.sin(q), -math.cos(q), 0), (0.0, 0.2), ph, across=1, wide=1.4)
    return p, dict(k=0.35)


def AraucariaLog():
    p = Plant("AraucariaLog", 131); g = p.rng; n = 26; X = np.linspace(-3.9, 3.7, n); R = np.array([lerp(0.52, 0.40, i / (n - 1)) for i in range(n)]); P = np.array([(x, 0.16 * math.sin(x * 0.45), r * 0.98 - 0.2 + 0.03 * math.sin(x * 1.3)) for x, r in zip(X, R)]); a = [g.uniform(0, 6.28) for _ in range(9)]; sides = 40; jag = []
    for w in (0.40, 0.85): big = [g.uniform(0, 1) ** 1.5 for _ in range(9)]; jag.append([w * (0.72 * float(np.interp(k / sides * 9, range(10), big + big[:1])) + 0.28 * g.random() ** 2) for k in range(sides)])
    def skin(i, q, c): k = round(q / (2 * math.pi) * sides) % sides; f = 1 + 0.05 * math.cos(3 * q + a[0] + c[0] * 0.5) + 0.035 * math.cos(5 * q + a[1] - c[0] * 0.9) + 0.03 * math.sin(c[0] * 3 + a[2] + 2 * q); return f, (-jag[0][k] if i == 0 else jag[1][k] if i == n - 1 else 0.0)
    O = p.tube(P, R, "log_wood", sides, 0, 0.5, shape=skin); m = 12; ii = np.linspace(0, n - 1, m).round().astype(int); f_in = lambda i, q, c: ((skin(1, q, c)[0]) * (1 + 0.05 * math.sin(4 * q + a[4] + c[0])), 0.6 * skin(0 if i == 0 else n - 1 if i == m - 1 else 5, q, c)[1]); I = p.tube(P[ii], R[ii] * np.array([0.80, *([0.70] * (m - 2)), 0.80]), "log_rot", sides, 0, 0.5, shape=f_in, flip=True)
    for o, i_, fl in ((O[0], I[0], True), (O[-1], I[-1], False)):
        for k in range(sides): k1 = (k + 1) % sides; q = [o[k], o[k1], i_[k1], i_[k]]; w = [(k / 6, 0), ((k + 1) / 6, 0), ((k + 1) / 6, 0.12), (k / 6, 0.12)]; p.face(q[::-1] if fl else q, w[::-1] if fl else w, "log_wood")
    for x in (-2.35, -0.6, 1.0, 2.5):                             # (its branches stood in whorls: their broken stubs)
        t = (x + 3.9) / 7.6; r = lerp(0.52, 0.40, t); c = np.array([np.interp(x, X, P[:, k]) for k in range(3)]); b = g.uniform(0, 1.3)
        for j in range(5):
            q = b + j * 1.257 + g.uniform(-0.15, 0.15); d = V(g.uniform(0.15, 0.45), math.cos(q), math.sin(q)); d = U(d)
            if c[2] + math.sin(q) * r < 0.12: continue
            L = g.choice([0.12, 0.2, 0.35, 0.8]) * g.uniform(0.8, 1.3); o = c + V(0, math.cos(q), math.sin(q)) * r * 0.86; p.tube(np.array([o, o + d * (0.1 + L * 0.5), o + d * (0.1 + L) - UP * 0.05 * L]), [0.085, 0.055, 0.04], "log_wood", 7, 0, 0.5, cap="point", shape=lambda i, w, _c: (1 + 0.12 * math.cos(2 * w + j), 0.03 * math.cos(3 * w + j) if i == 2 else 0))
    for i in range(26):                                           # (club moss along its back)
        x = g.choice([-2.9, -1.4, 0.4, 0.7, 2.0]) + g.gauss(0, 0.35); q = math.pi / 2 + g.gauss(0, 0.45); c = np.array([np.interp(x, X, P[:, k]) for k in range(3)]); r = float(np.interp(x, X, R)); n_ = V(0, math.cos(q), math.sin(q)); b = c + n_ * r * 0.93; h = g.uniform(0.09, 0.17); s_ = g.uniform(0, 3.14)
        for w in (0, 1.57): p.leaf("clubmoss", g.choice(["shoot1", "shoot2", "shoot3"]), np.array([b, b + U(n_ + UP) * h]), V(math.cos(s_ + w), math.sin(s_ + w), 0), (0.0, 0.25), 0.4, across=1, wide=1.2)
    p.notes["radius_m"] = [0.52, 0.40]; p.notes["length_m"] = 7.6; return p, dict(k=0.5)


def PetrifiedStump():
    p = Plant("PetrifiedStump", 137); g = p.rng; sides = 30; z = np.array([-0.2, 0.0, 0.12, 0.3, 0.55, 0.8, 1.0, 1.12]); R = np.array([0.74, 0.68, 0.63, 0.59, 0.565, 0.55, 0.545, 0.54]); fl = flare_of(g, 0.22, 0.42, 6, 0.0); a = [g.uniform(0, 6.28) for _ in range(5)]; crack = {5: 0.10, 13: 0.13, 14: 0.05, 22: 0.09, 27: 0.07}; tilt = V(0.20, -0.09, 0)
    def side(i, q, c): k = round(q / (2 * math.pi) * sides) % sides; f = fl(i, q, c)[0] * (1 + 0.05 * math.cos(3 * q + a[0]) + 0.04 * math.cos(5 * q + a[1]) + 0.03 * math.cos(9 * q + a[2]) + 0.012 * math.sin(7 * q + i * 2.0)) - crack.get(k, 0); return f, (0.55 * (math.cos(q) * 0.20 + math.sin(q) * 0.09 - (0.16 if 16 <= k <= 20 else 0))) if i >= 6 else 0.25 * 0.55 * math.cos(q) * 0.2 if i == 5 else 0.0
    rings = p.tube(np.stack([0 * z, 0 * z, z], 1), R, "petrified_bark", sides, 0, 0.5, shape=side, trunk=True)
    def cut(ring, up=1, inset=0.0):
        q = np.array([p.v[i] for i in ring]); c = q.mean(0); w = np.abs(q[:, :] - c).max(); ax = U(q[0] - c); N = U(np.cross(q[0] - c, q[len(ring) // 4] - c)); ay = np.cross(N, ax); mid = [p.vert(c + (v - c) * 0.55 - UP * inset * 0.5 * g.uniform(0.2, 1.4), 0, 0.5) for v in q]; e = [p.vert(v, 0, 0.5) for v in q]; o = p.vert(c - UP * inset, 0, 0.5); uv = lambda v: (0.5 + 0.47 * float((np.array(v) - c).dot(ax)) / w, 0.5 + 0.47 * float((np.array(v) - c).dot(ay)) / w); n = len(ring)
        for k in range(n):
            k1 = (k + 1) % n; A, B = [e[k], e[k1], mid[k1], mid[k]], [mid[k], mid[k1], o]
            for f in (A, B): f = f if up > 0 else f[::-1]; p.face(f, [uv(p.v[i]) for i in f], "petrified_cut")
    cut(rings[-1], 1, 0.03)
    for (x, y, h, r, tx, ty, az) in ((1.05, 0.35, 0.34, 0.40, 1.15, 0.25, 0.5), (-0.55, 1.02, 0.22, 0.30, 0.35, -0.2, 2.1), (0.75, -0.95, 0.30, 0.24, 1.45, -0.5, 4.0), (1.45, -0.35, 0.12, 0.13, 0.4, 0.4, 1.0), (-0.95, -0.55, 0.16, 0.15, 0.9, 0.3, 5.2)):
        d = polar(az, math.pi / 2 - tx); s_ = 18 if r > 0.2 else 9; low = r * math.sin(tx) + h * 0.5 * math.cos(tx); c = V(x, y, low - 0.09 - 0.05 * r); b = [g.uniform(0, 6.28) for _ in range(2)]; f = lambda i, q, _: (1 + 0.06 * math.cos(3 * q + b[0]) + 0.05 * math.cos(5 * q + b[1]), 0.05 * r * math.cos(2 * q + b[0]) * (1 if i == 2 else -1 if i == 0 else 0))
        ring = p.tube(np.array([c - d * h / 2, c, c + d * h / 2]), [r, r * 1.02, r * 0.97], "petrified_bark", s_, 0, 0.5, shape=f); cut(ring[-1], 1); cut(ring[0], -1)
    return p, dict(k=0.5)


PLANTS = [CycadRosette, CycadTree, TreeFern, TreeFernTall, AraucariaYoung, AraucariaOld, Ginkgo, Cheirolepis, HorsetailGiant, HorsetailSmall, Williamsonia, SeedFern, FernLarge, FernMid, FernLow, ClubMoss, AraucariaLog, PetrifiedStump]
FAR = {"TreeFernTall", "AraucariaYoung", "AraucariaOld", "Ginkgo", "Cheirolepis"}


# ==================================================================================================== measures and files
def export(ob):
    os.makedirs(OUT, exist_ok=True); bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ob.name + ".fbx"), use_selection=True, object_types={"MESH"}, axis_forward="-Y", axis_up="Z", global_scale=1.0, apply_unit_scale=True, mesh_smooth_type="FACE", use_tspace=False, add_leaf_bones=False, bake_anim=False, path_mode="STRIP", colors_type="LINEAR", prioritize_active_color=True)


def measure(ob, p=None):
    me = ob.data; me.calc_loop_triangles(); v = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", v); v = v.reshape(-1, 3); vi = np.empty(len(me.loops), int); me.loops.foreach_get("vertex_index", vi); c = np.empty(len(me.loops) * 4, np.float32); me.color_attributes["Col"].data.foreach_get("color", c); sw = np.zeros(len(v)); sw[vi] = c.reshape(-1, 4)[:, 0]; ao = c.reshape(-1, 4)[:, 2]; g = v[:, 2] <= 2.0; seen = np.zeros(len(v), bool); seen[vi] = True
    d = {"height_cm": round(float(v[:, 2].max()), 1), "spread_cm": [round(float(np.ptp(v[:, k])), 1) for k in (0, 1)], "triangles": len(me.loop_triangles), "vertices": len(v), "slots": [m.name for m in me.materials], "lowest_cm": round(float(v[:, 2].min()), 1),
         "ground_sway0_share": round(float((sw[g] == 0).mean()), 4), "sway_max": round(float(sw.max()), 3), "ao": [round(float(q), 2) for q in np.percentile(ao, (2, 50, 98))], "loose_vertices": int((~seen).sum())}
    if p and p.trunk:
        r = [float(np.hypot(v[i, 0] - c_[0] * 100, v[i, 1] - c_[1] * 100)) for i, c_ in p.trunk if abs(c_[2]) < min(abs(q[2]) for _, q in p.trunk) + 0.005]; d["trunk_radius_cm"] = round(float(np.mean(r)), 1); d["trunk_radius_max_cm"] = round(float(np.max(r)), 1)
        q = [(float(np.hypot(v[i, 0] - c_[0] * 100, v[i, 1] - c_[1] * 100)), c_[2]) for i, c_ in p.trunk if 1.0 < c_[2] < 1.7]
        if q: d["trunk_radius_1m3_cm"] = round(float(np.mean([a for a, _ in q])), 1)
    if p: d.update(p.notes)
    return d


# ==================================================================================================== the far form
def far(ob, name):
    """the tree pictured from four sides and from above, its colour, its normals and its occlusion, and those pictures crossed"""
    sc = bpy.context.scene; v = np.empty(len(ob.data.vertices) * 3); ob.data.vertices.foreach_get("co", v); v = v.reshape(-1, 3); rad = float(np.hypot(v[:, 0], v[:, 1]).max()) * 1.01; H = float(v[:, 2].max()) + 5; z0 = -20.0; half = 2 * rad; tall = H - z0; F = 2048; s_ = min((F - 48) / (4 * half), (F - 40 - 0) / (tall + half)); w, h = int(half * s_), int(tall * s_); hidden = [o for o in sc.objects if o is not ob and not o.hide_render]
    for o in hidden: o.hide_render = True
    ob.hide_render = False; keep = [m for m in ob.data.materials]; cam = bpy.data.objects.new("far", bpy.data.cameras.new("far")); sc.collection.objects.link(cam); cam.data.type = "ORTHO"; cam.data.clip_end = 100000; old = (sc.camera, sc.render.film_transparent, sc.view_settings.view_transform, sc.cycles.samples, sc.cycles.use_denoising, sc.render.resolution_x, sc.render.resolution_y, sc.world); sc.camera = cam; sc.render.film_transparent = True; sc.view_settings.view_transform = "Raw"; sc.cycles.samples = 24; sc.cycles.use_denoising = False; sc.world = None; sc.render.image_settings.file_format = "PNG"; sc.render.image_settings.color_mode = "RGBA"; sc.render.image_settings.color_depth = "8"
    def flat(m, what):                                            # (one colour told straight, behind the leaf's own mask)
        n = bpy.data.materials.new("bake"); n.use_nodes = True; nt = n.node_tree; nt.nodes.clear(); new, ln = nt.nodes.new, nt.links.new; mid = m.name[4:]; d = new("ShaderNodeTexImage"); d.image = bpy.data.images.load(os.path.join(TEX, f"P32_{mid}_D.png"), check_existing=True); e = new("ShaderNodeEmission"); out = new("ShaderNodeOutputMaterial")
        if what == "D": ln(d.outputs[0], e.inputs[0])
        elif what == "A": c = new("ShaderNodeVertexColor"); c.layer_name = "Col"; q = new("ShaderNodeSeparateColor"); ln(c.outputs[0], q.inputs[0]); ln(q.outputs[2], e.inputs[0])
        else:
            geo = new("ShaderNodeNewGeometry"); cr = cam.matrix_world.to_3x3(); cb = new("ShaderNodeCombineXYZ")
            for k in range(3): dt = new("ShaderNodeVectorMath"); dt.operation = "DOT_PRODUCT"; dt.inputs[1].default_value = cr.col[k]; ln(geo.outputs["Normal"], dt.inputs[0]); mm = new("ShaderNodeMath"); mm.operation = "MULTIPLY_ADD"; mm.inputs[1].default_value = 0.5; mm.inputs[2].default_value = 0.5; ln(dt.outputs["Value"], mm.inputs[0]); ln(mm.outputs[0], cb.inputs[k])
            ln(cb.outputs[0], e.inputs[0])
        s0 = e.outputs[0]
        if mid in ATLAS: cut = new("ShaderNodeMath"); cut.operation = "GREATER_THAN"; cut.inputs[1].default_value = 0.4; ln(d.outputs[1], cut.inputs[0]); tp = new("ShaderNodeBsdfTransparent"); mx = new("ShaderNodeMixShader"); ln(cut.outputs[0], mx.inputs[0]); ln(tp.outputs[0], mx.inputs[1]); ln(s0, mx.inputs[2]); s0 = mx.outputs[0]
        ln(s0, out.inputs[0]); return n
    A = {k: np.zeros((F, F, 4), np.float32) for k in "DNA"}; views = [(j * math.pi / 4, 10 + j * (w + 12), 10) for j in range(4)] + [("top", 10, 10 + h + 12)]; tmp = os.path.join(bpy.app.tempdir, "far.png"); from mathutils import Matrix, Vector
    for az, x, y in views:
        if az == "top": cam.matrix_world = Matrix.Translation((0, 0, H + 1000)); W, HH = w, w
        else: d = Vector((math.cos(az), math.sin(az), 0)); r = Vector((-d.y, d.x, 0)); M = Matrix((r, Vector((0, 0, 1)), d)).transposed().to_4x4(); M.translation = d * 5000 + Vector((0, 0, (H + z0) / 2)); cam.matrix_world = M; W, HH = w, h
        sc.render.resolution_x, sc.render.resolution_y = W, HH; sc.render.resolution_percentage = 100; cam.data.ortho_scale = max(W, HH) / s_; bpy.context.view_layer.update()
        for what in "DNA":
            for i, m in enumerate(keep): ob.data.materials[i] = flat(m, what)
            sc.render.filepath = tmp; bpy.ops.render.render(write_still=True); im = bpy.data.images.load(tmp); im.colorspace_settings.name = "Non-Color"; a = np.empty(W * HH * 4, np.float32); im.pixels.foreach_get(a); bpy.data.images.remove(im); A[what][y:y + HH, x:x + W] = a.reshape(HH, W, 4)
    for i, m in enumerate(keep): ob.data.materials[i] = m
    for m in [m for m in bpy.data.materials if m.name.startswith("bake")]: bpy.data.materials.remove(m)
    al = A["D"][..., 3].copy()
    for k in "DNA":                                               # (the colour run on past the mask: a wide mean of what is there, twice)
        c, a = A[k][..., :3] * 1.0, A[k][..., 3:]; q = np.where(a > 0.02, c / np.maximum(a, 0.02) if k != "D" else c, 0) if False else c; ww = (a > 0.5).astype(np.float32); acc, wt = q * ww, ww.copy()
        for r in (1, 2, 4, 8, 16, 32):
            for ax in (0, 1): acc = (acc + np.roll(acc, r, ax) + np.roll(acc, -r, ax)); wt = (wt + np.roll(wt, r, ax) + np.roll(wt, -r, ax))
            fill = acc / np.maximum(wt, 1e-6); m = (ww < 0.5) & (wt > 0); q = np.where(m, fill, q); ww = np.where(m, 1.0, ww); acc, wt = q * ww, ww.copy()
        A[k][..., :3] = np.where(ww > 0.5, q, [0.5, 0.5, 1.0] if k == "N" else 0.3)
    def save(n, a): im = bpy.data.images.new(n, F, F, alpha=True, float_buffer=False); im.colorspace_settings.name = "Non-Color"; im.alpha_mode = "CHANNEL_PACKED"; im.pixels.foreach_set(np.clip(a, 0, 1).astype(np.float32).ravel()); im.filepath_raw = os.path.join(TEX, n + ".png"); im.file_format = "PNG"; im.save(); bpy.data.images.remove(im)
    lin = A["D"][..., :3]; lin = lin * np.where(lin[..., 1:2] > lin[..., 0:1] * 1.02, 0.85, 1.3)      # (a card has no leaf over another to shade it: its leaves are darkened as the tree's own shade does)
    srgb = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * np.maximum(lin, 1e-6) ** (1 / 2.4) - 0.055); save(f"P32_Far_{name}_D", np.dstack([srgb, al])); save(f"P32_Far_{name}_N", np.dstack([A["N"][..., :3], np.ones((F, F))])); save(f"P32_Far_{name}_ORM", np.dstack([A["A"][..., 0], np.full((F, F), 0.75), np.zeros((F, F)), 0.35 * (al > 0.4)]))
    sc.camera, sc.render.film_transparent, sc.view_settings.view_transform, sc.cycles.samples, sc.cycles.use_denoising, sc.render.resolution_x, sc.render.resolution_y, sc.world = old; bpy.data.objects.remove(cam, do_unlink=True)
    for o in hidden: o.hide_render = False
    p = Plant(name + "_Far", 1); mat = "Far_" + name; rows = 16; sw = lambda x, z: 0.0 if z <= 0 else min(1.0, 0.3 * (max(z, 0) / H) ** 1.7 + 0.4 * (abs(x) / rad) ** 1.3 * min(1.0, z / (0.3 * H)))
    for j, (az, x, y) in enumerate(views[:4]):
        d = V(math.cos(az), math.sin(az), 0); r = V(-d[1], d[0], 0); m = al[y:y + h, x:x + w] > 0.3
        for face in (1, -1):
            prev = None
            for k in range(rows + 1):
                t = k / rows; b = m[max(0, int((t - 0.6 / rows) * h)):int((t + 0.6 / rows) * h) + 1].any(0); q = np.nonzero(b)[0]; l, rr = (max(0, q[0] - 2), min(w, q[-1] + 3)) if len(q) else (w // 2 - 1, w // 2 + 1); row = []
                for u in np.linspace(l, rr, 5): X, Z = u / s_ - rad, t * h / s_ + z0; row.append((p.vert((r * X + UP * Z + d * 3 * face) / 100, sw(X, Z), 0.5, d * face), ((x + u) / F, (y + t * h) / F)))
                if prev:
                    for a, b_, c, e in zip(prev, prev[1:], row[1:], row): f = [a, b_, c, e] if face > 0 else [e, c, b_, a]; p.face([i for i, _ in f], [q_ for _, q_ in f], mat, 0.5)
                prev = row
    az, x, y = views[4]; m = al[y:y + w, x:x + w] > 0.3; q0 = np.hypot(v[:, 0], v[:, 1]); wide = v[q0 > 0.45 * rad]; lo, hi = np.percentile(wide[:, 2], (12, 88)); far_z = [lerp(lo, hi, k) for k in (0.2, 0.75)]; G = 8
    for z in far_z:                                               # (from above: the picture from above laid flat at two heights, each as wide as the tree is there, seen on edge from the side)
        near = q0[np.abs(v[:, 2] - z) < 0.06 * H]; k_ = min(1.0, float(np.percentile(near, 99)) / rad) if len(near) > 20 else 0.5; idx = {}; dz = p.rng.uniform(-0.04, 0.04) * rad
        for a in range(G):
            for b in range(G):
                if not m[int(a * w / G):int((a + 1) * w / G) + 1, int(b * w / G):int((b + 1) * w / G) + 1].any(): continue
                q = []
                for i, k in ((b, a), (b + 1, a), (b + 1, a + 1), (b, a + 1)):
                    if (i, k) not in idx: X, Y = (i / G * 2 - 1) * rad * k_, (k / G * 2 - 1) * rad * k_; Z = z + 0.05 * rad * math.sin(X / rad * 5 + z) + dz * math.cos(Y / rad * 4); idx[i, k] = p.vert(V(X, Y, Z) / 100, sw(math.hypot(X, Y), Z), 0.5, UP)
                    q.append(idx[i, k])
                p.face(q, [((x + i * w / G) / F, (y + k * w / G) / F) for i, k in ((b, a), (b + 1, a), (b + 1, a + 1), (b, a + 1))], mat, 0.5)
    ATLAS_FAR.add(mat); o = p.build(k=0.0); ca = o.data.color_attributes["Col"].data; c = np.empty(len(ca) * 4, np.float32); ca.foreach_get("color", c); c = c.reshape(-1, 4); c[:, 2] = 1.0; ca.foreach_set("color", c.ravel()); return o


ATLAS_FAR = set()


# ==================================================================================================== pictures
def studio():
    sc = bpy.context.scene; sc.render.engine = "CYCLES"; sc.unit_settings.system = "METRIC"; sc.unit_settings.scale_length = 0.01; c = sc.cycles; c.samples = SAMPLES; c.use_denoising = True; c.transparent_max_bounces = 48; c.max_bounces = 6; pr = bpy.context.preferences.addons["cycles"].preferences
    for t in ("OPTIX", "CUDA"):
        try: pr.compute_device_type = t; pr.get_devices(); break
        except TypeError: continue
    for d in pr.devices: d.use = d.type != "CPU"
    c.device = "GPU"; sc.view_settings.view_transform = "AgX"; sc.view_settings.exposure = 0.0
    try: sc.view_settings.look = "AgX - Medium High Contrast"
    except TypeError: pass
    w = bpy.data.worlds.new("sky"); sc.world = w; w.use_nodes = True; nt = w.node_tree; sk = nt.nodes.new("ShaderNodeTexSky")
    for t in ("MULTIPLE_SCATTERING", "NISHITA"):
        try: sk.sky_type = t; break
        except TypeError: continue
    sk.sun_elevation = math.radians(42); sk.sun_rotation = math.radians(215); sk.sun_disc = False; nt.links.new(sk.outputs[0], nt.nodes["Background"].inputs[0]); nt.nodes["Background"].inputs[1].default_value = 0.11
    s = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN")); s.data.energy = 3.4; s.data.angle = 0.01; s.data.color = (1, 0.94, 0.84); s.rotation_euler = (math.radians(46), 0, math.radians(35)); sc.collection.objects.link(s)
    me = bpy.data.meshes.new("ground"); L = 40000; me.from_pydata([(-L, -L, 0), (L, -L, 0), (L, L, 0), (-L, L, 0)], [], [(0, 1, 2, 3)]); g = bpy.data.objects.new("ground", me); sc.collection.objects.link(g); m = bpy.data.materials.new("ground"); m.use_nodes = True; me.materials.append(m); n = m.node_tree; b = n.nodes["Principled BSDF"]; b.inputs["Roughness"].default_value = 0.95; tc = n.nodes.new("ShaderNodeTexCoord"); nz = n.nodes.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 0.03; nz.inputs["Detail"].default_value = 12; cr = n.nodes.new("ShaderNodeValToRGB"); cr.color_ramp.elements[0].color = (0.055, 0.042, 0.026, 1); cr.color_ramp.elements[1].color = (0.17, 0.13, 0.08, 1); cr.color_ramp.elements[0].position = 0.35; cr.color_ramp.elements[1].position = 0.65; n.links.new(tc.outputs["Object"], nz.inputs[0]); n.links.new(nz.outputs[0], cr.inputs[0]); n.links.new(cr.outputs[0], b.inputs[0])


def shoot(path, eye, at, lens, w=900, h=1000):
    from mathutils import Vector
    sc = bpy.context.scene; c = bpy.data.objects.get("cam") or bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    if c.name not in sc.collection.objects: sc.collection.objects.link(c)
    c.data.lens = lens; c.data.clip_start = 2; c.data.clip_end = 200000; c.location = eye; c.rotation_euler = (Vector(at) - Vector(eye)).to_track_quat("-Z", "Y").to_euler(); sc.camera = c; sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = w, h, 100; sc.render.image_settings.file_format = "JPEG"; sc.render.image_settings.color_mode = "RGB"; sc.render.image_settings.quality = 90; sc.render.filepath = path; bpy.ops.render.render(write_still=True)


def figure(at=(0, 0)):
    """a person 180 cm tall, for scale"""
    p = Plant("figure", 1); x, y = at
    for P, R in (([(0, 0.0, 1.50), (0, 0, 1.56), (0, 0, 1.68), (0, 0, 1.78)], [0.05, 0.085, 0.10, 0.055]), ([(0, 0, 0.88), (0, 0, 1.0), (0, 0, 1.25), (0, 0, 1.42), (0, 0, 1.5)], [0.14, 0.15, 0.165, 0.17, 0.07]), *[([(0, s * 0.10, 0.0), (0, s * 0.10, 0.5), (0, s * 0.09, 0.92)], [0.05, 0.065, 0.09]) for s in (-1, 1)], *[([(0, s * 0.19, 1.42), (0, s * 0.25, 1.12), (0.04, s * 0.27, 0.82)], [0.055, 0.045, 0.035]) for s in (-1, 1)]): p.tube(np.array(P, float) + V(x, y, 0), R, "figure", 12, cap="point")
    return p.build(k=0.0)


TILE["figure"] = 1.0


def sheet_of(files, out):
    ims = [bpy.data.images.load(f) for f in files]; h = ims[0].size[1]; A = []
    for i in ims: a = np.empty(i.size[0] * i.size[1] * 4, np.float32); i.pixels.foreach_get(a); A.append(a.reshape(i.size[1], i.size[0], 4)); bpy.data.images.remove(i)
    a = np.concatenate(A, 1); im = bpy.data.images.new("sheet", a.shape[1], h); im.pixels.foreach_set(a.ravel()); im.filepath_raw = out; im.file_format = "JPEG"; im.save(quality=88); bpy.data.images.remove(im)
    for f in files: os.remove(f)


def pictures(ob, name, fig):
    v = np.array([q.co for q in ob.data.vertices]); H = float(v[:, 2].max()); W = max(float(np.ptp(v[:, 0])), float(np.ptp(v[:, 1]))); os.makedirs(SHOTS, exist_ok=True); r = W / 2; f = []; fit = max(H * 1.12, W * 1.2, 50.0); lens = 50; dist = fit * lens / 36 * 1.0 + r; fig.location = (0, -(r + 60), 0) if H > 90 else (0, -(r + 45), 0); show(fig, H > 60)
    P = lambda n: os.path.join(SHOTS, f"_{name}_{n}.jpg"); shoot(P("a"), (dist, -0.15 * fit, max(60, H * 0.42)), (0, 0, H * 0.47), lens); f.append(P("a")); show(fig, False)
    shoot(P("b"), (dist * 0.66, dist * 0.66, max(170, H * 0.75)), (0, 0, H * 0.42), lens); f.append(P("b"))
    if H > 700: tr = 420; shoot(P("c"), (tr * 0.8, tr * 0.9, 170), (0, 0, H * 0.30 if H > 1300 else H * 0.42), 24)
    else: d = max(95, r * 0.95 + 70) if H < 260 else r * 0.7 + 110; shoot(P("c"), (d * 0.75, -d * 0.72, 170), (0, 0, min(H * 0.55, 190) if H > 60 else H * 0.3), 35)
    f.append(P("c")); sheet_of(f, os.path.join(SHOTS, name + ".jpg"))


def show(o, on): o.hide_render = not on


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True); studio(); rec_p = os.path.join(ART, "plants32.json"); rec = json.load(open(rec_p, encoding="utf-8")) if os.path.exists(rec_p) else {}; obs = {}; fig = figure(); show(fig, False); fig.data.materials[0] = material("figure")
    for fn in PLANTS:
        name = fn.__name__
        if ONLY and name not in ONLY and "--grove" not in ARGS: continue
        t = time.time(); p, kw = fn(); ob = p.build(**kw)
        if not ONLY or name in ONLY:
            export(ob); r = measure(ob, p); ob.hide_render = False
            if name in FAR and "--nofar" not in ARGS:
                fo = far(ob, name); export(fo); r["far"] = measure(fo); show(ob, False)
                if SHOTS: show(fo, True); pictures(fo, name + "_Far", fig)
                obs[name + "_Far"] = fo; show(fo, False); show(ob, True)
            elif name in FAR and "far" in rec.get(name, {}): r["far"] = rec[name]["far"]
            rec[name] = r; print("PLANT32", name, json.dumps(r), f"{time.time() - t:.0f}s", flush=True)
            if SHOTS and "--nopics" not in ARGS: pictures(ob, name, fig)
        show(ob, False); obs[name] = ob
        json.dump({f.__name__: rec[f.__name__] for f in PLANTS if f.__name__ in rec}, open(rec_p, "w", encoding="utf-8", newline="\n"), indent=1)
    if SHOTS and "--grove" in ARGS: grove(obs, fig)


def grove(obs, fig):
    """them all together, as a corner of the steppes"""
    g = random.Random(5); lay = [("AraucariaOld", 26, 13), ("AraucariaOld", 44, -20), ("AraucariaYoung", 31, -9), ("AraucariaYoung", 38, 3), ("AraucariaYoung", 24, 27), ("Ginkgo", 17, 8.5), ("Cheirolepis", 16, -10), ("Cheirolepis", 25, -19), ("TreeFernTall", 10.5, 4.4), ("TreeFernTall", 13, 1.2), ("TreeFern", 8.2, -4.4), ("TreeFern", 9.6, 6.6), ("CycadTree", 6.6, 3.1), ("CycadRosette", 3.9, -2.1), ("CycadRosette", 7.0, -1.2), ("HorsetailGiant", 7.6, 0.9), ("HorsetailGiant", 8.4, 1.8), ("HorsetailSmall", 4.6, 1.7), ("HorsetailSmall", 5.0, 2.2), ("Williamsonia", 5.2, -3.4), ("Williamsonia", 11, -3), ("SeedFern", 5.6, 4.6), ("SeedFern", 9.5, -1.8), ("AraucariaLog", 10.8, -7.0), ("PetrifiedStump", 4.4, 0.2)]
    for _ in range(150): x = g.uniform(1.6, 22); lay.append((g.choice(["FernLarge", "FernMid", "FernMid", "FernLow", "FernLow", "ClubMoss", "ClubMoss"]), x, g.uniform(-0.62, 0.62) * (x + 2)))
    for n, x, y in lay:
        if n not in obs: continue
        o = bpy.data.objects.new(n + "_i", obs[n].data); bpy.context.scene.collection.objects.link(o); k = g.uniform(0.85, 1.12); o.location = (x * 100, y * 100, 0); o.rotation_euler = (0, 0, g.uniform(0, 6.28) if n != "AraucariaLog" else 1.15); o.scale = (k, k, k)
    fig.location = (560, -45, 0); show(fig, True); shoot(os.path.join(SHOTS, "grove_eye.jpg"), (-150, 0, 170), (900, 10, 330), 24, 1920, 1080); shoot(os.path.join(SHOTS, "grove_high.jpg"), (-900, -700, 900), (1500, 100, 450), 32, 1920, 1080)


if __name__ == "__main__": main()
