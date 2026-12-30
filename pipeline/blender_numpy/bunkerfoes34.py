"""Who lives in the wasteland's bunkers (the list of 2026-12-28, docs/improvements34_plan.md, PR 12): eight kinds sculpted, painted, rigged and animated by script on
mutants32.py (its assembly, its clips' measures, its sheets), foekit32.py (the field, the mesh, the painting) and foeclips32.py (poses, gaits).

    Dweller   1.85 m: a boiler suit, a gas mask on a shaven scabbed head, a length of pipe with its elbow still on it
    Nailer    1.80 m: a leather apron, a welder's mask, a nail gun held in both hands and fed by a hose from the tank on its back
    Warden    2.00 m: riot plate over a padded suit, a visored helmet, a tall shield on its left arm, a baton that sparks
    Chained   2.65 m: a bare giant in an iron mask and collar, a length of chain hanging from each wrist
    Blind     1.1 m high on its hands and feet: pale, eyeless, all ears and mouth; it came out of the vents
    Spore     1.80 m: what a fungus made of a dweller: shelves, stalks and sacs that glow; it bursts
    Sentry    1.35 m: a gun on a tripod: its swivel turns, its twin barrels kick
    Spider    0.75 m: a six-legged drone: a pod, a cluster of eyes, two blades before it

    blender -b -P bunkerfoes34.py -- <out> [--only Dweller,Nailer,...] [--render <dir>] [--clay] [--size 2048] [--nobake] [--noviews] [--noclips] [--dry] [--clips Walk,Run] [--draft]
    blender -b -P bunkerfoes34.py -- <out> --lineup --render <dir>          the written FBX files side by side

<out> is a scratch folder (nothing binary lands in the repository): <out>/kits/SK_Bunker_<Name>.fbx (cm, the armature "Armature", first bone root; one slot
M_Bunker_<Name>), <out>/tex/T_Bunker_<Name>_D / _N (OpenGL's green) / _ORM (/ _E) .png. The painted tiles are list 32's (SourceArt/list32/tex/foes/src/maps, or
the folder in BUNKER_TILES), read only. Measures into SourceArt/list34/bunkerfoes34.json; a clip past a limit stops the kind before anything of it is written.
Clips, 30 a second: Idle, Walk, Run (in place), Attack1, Attack2, Roar, Hit, Death. The front +X, UE = Blender (x, -y, z). The sentry has no Walk and no Run."""
import copy, json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
import foekit32 as F
import foeclips32 as C
import mutants32 as MU
import rig31 as R31
from foekit32 import V, F32, sstep, mix, noise, fbm, cells, unit, tone
from mutants32 import Foe, SIDES, rad, PI, opt, ARGS, m_, limb, near_of, vein_h, scar_h, wrinkle, curve_of, of, trunk, ragged, eyes, teeth, claws

KINDS = ("Dweller", "Nailer", "Warden", "Chained", "Blind", "Spore", "Sentry", "Spider")
OUT = os.path.abspath(ARGS[0]) if ARGS and not ARGS[0].startswith("-") else ""
HERE = os.path.dirname(os.path.abspath(__file__)); SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt"))
RECORD = os.path.join(SA, "list34", "bunkerfoes34.json")
MU.PRE = "Bunker_"; MU.KITS = os.path.join(OUT, "kits"); MU.TEX = os.path.join(OUT, "tex")
MU.TILES = F.Tiles(os.environ.get("BUNKER_TILES", os.path.join(SA, "list32", "tex", "foes", "src", "maps"))); MU.TILES.stand_in = MU.DRAFT
ONLY = opt("--only", ",".join(KINDS)).split(",")
W1 = (0.34, 0.13, 0.03)          # (rust's own brown, for a tint)


def lathe(prof, a, axis, seg=12, u=None):
    """foekit32's lathe, its rings all in one frame: one whose profile turns back into itself (a lens' rim, a barrel's mouth) was twisted shut by a tube's turning frame"""
    a, d = V(a), V(axis).normalized(); u = V(u) if u is not None else d.orthogonal(); u = (u - d * u.dot(d)).normalized(); w = d.cross(u); bm = bmesh.new(); A = [2 * PI * (j + 0.5) / seg for j in range(seg)]
    R = [[bm.verts.new(a + d * z + (u * math.cos(q) + w * math.sin(q)) * max(r, 1e-4)) for q in A] for r, z in prof]
    for P, Q in zip(R, R[1:]): [bm.faces.new((P[j], P[(j + 1) % seg], Q[(j + 1) % seg], Q[j])) for j in range(seg)]
    bm.faces.new(R[0][::-1]); bm.faces.new(R[-1]); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-4); return F.joined(bm, "tube")


F.lathe = lathe


# ================================================================================================ painters of its own
def sub(c, info): q = copy.copy(c); q.info = dict(info, edges=c.info.get("edges")) if c.info.get("edges") is not None else dict(info); return q


def suit_h(c):
    """a work suit: its cloth, long folds, and rings of folds where it is gathered (d.gather: places and how far)"""
    P = c.P; _, t = c.tiles.tri("rag_cloth", P, c.N, 0.30); g = np.zeros(len(P), F32); q = P + 0.022 * np.stack([noise(P, 0.11, 6), noise(P, 0.11, 7), noise(P, 0.11, 8)], 1)
    for p, r, ax in getattr(c.part.foe, "gather", ()): d = P - np.array(p, F32); g = g + np.exp(-(np.linalg.norm(d, axis=1) / r) ** 2) * (1 - np.abs(np.sin((q - np.array(p, F32)) @ np.array(ax, F32) * 88 / c.part.foe.K)) ** 0.8 * 1.6)
    return 0.0006 * t + 0.0050 * noise(P, (0.075, 0.075, 0.19), 12) + 0.0030 * noise(P, (0.035, 0.035, 0.10), 13) + 0.0060 * g * c.info.get("folds", 1)


def suit_look(c):
    P = c.P; _, t = c.tiles.tri("rag_cloth", P, c.N, 0.30); col, _ = c.tiles.tri("rag_cloth", P, c.N, 0.30); f = fbm(P, 0.28, 4); dye = np.array(c.info.get("dye", (0.24, 0.25, 0.20)), F32); col = tone(col, dye) * (1 + 0.30 * f)[:, None]; cv = np.clip(curve_of(c, 0.02) * 6, -1, 1)
    col = mix(col, dye * 1.75 + 0.03, 0.40 * sstep(0.15, 0.9, cv + 0.25 * noise(P, 0.03, 9))); oil = sstep(0.10, 0.38, fbm(P, 0.16, 21, 4)); col = mix(col, col * np.array([0.42, 0.37, 0.32], F32), 0.85 * oil); hp = np.clip(c.h / 0.006, -1, 1); col = col * (1 + 0.24 * hp)[:, None]
    bl = c.info.get("blood")
    if bl: d = np.min([np.linalg.norm((P - np.array(b[:3], F32)) * np.array([1, 1, 0.6], F32), axis=1) / b[3] for b in bl], 0); col = mix(col, (0.115, 0.030, 0.022), 0.85 * sstep(1.0, 0.45, d + 0.55 * fbm(P, 0.07, 31, 3)))
    col = MU.grime(c, col, c.info.get("dust", 0.40), (0.26, 0.225, 0.175), 0.55); return np.clip(col * (0.42 + 0.58 * c.ao)[:, None], 0, 1), 0.92 - 0.16 * oil, 0.0, None, 1 - 0.25 * sstep(0.2, 1, -hp)


def rubber_h(c): return 0.0010 * noise(c.P, 0.035, 3) + 0.0004 * noise(c.P, 0.008, 5) + c.info.get("rib", 0.0) * np.sin(c.P @ np.array(c.info.get("way", (0, 0, 1)), F32) * 420)


def rubber_look(c):
    P = c.P; f = fbm(P, 0.06, 4); base = np.array(c.info.get("dye", (0.055, 0.056, 0.052)), F32); col = base * (1 + 0.45 * f)[:, None]; dust = np.clip(0.55 * sstep(-0.1, 0.5, f + 0.5 * c.N[:, 2]), 0, 1); col = mix(col, (0.20, 0.185, 0.155), 0.45 * dust); cv = np.clip(curve_of(c, 0.008) * 5, 0, 1); col = mix(col, base * 2.6 + 0.02, 0.5 * cv)
    return np.clip(col * (0.45 + 0.55 * c.ao)[:, None], 0, 1), np.clip(0.52 + 0.30 * dust, 0, 1), 0.0, None, 1.0


def none_h(c): return np.zeros(len(c.P), F32)


def glass_look(c):
    """a lens or a visor: near black, dirty at its rim, a little light behind it (info glow: colour, strength)"""
    P = c.P; f = fbm(P, 0.03, 8, 3); col = np.zeros((len(P), 3), F32) + np.array(c.info.get("dye", (0.035, 0.040, 0.034)), F32); dirt = sstep(0.1, 0.5, f + 0.6 * (1 - c.ao)); col = mix(col, (0.21, 0.185, 0.14), 0.55 * dirt); scr = np.exp(-(np.abs(noise(P, (0.10, 0.012, 0.016), 9)) / 0.03) ** 2); col = mix(col, (0.30, 0.30, 0.28), 0.22 * scr); g = c.info.get("glow"); em = None
    if g is not None:
        k = np.ones(len(P), F32); at = c.info.get("at")
        if at is not None: k = sstep(c.info["r"] * 1.05, c.info["r"] * 0.15, np.linalg.norm(P - np.array(at, F32), axis=1)) * 0.8 + 0.2
        em = np.array(g[:3], F32) * (g[3] * k * (1 - 0.7 * dirt))[:, None]; col = np.maximum(col, em * 0.6)
    return np.clip(col, 0, 1), np.clip(0.10 + 0.45 * dirt + 0.12 * scr, 0, 1), 0.0, em, 1.0


def lamp_look(c): col = np.zeros((len(c.P), 3), F32) + np.array(c.info["glow"][:3], F32); return np.clip(col, 0, 1), 0.3, 0.0, col * c.info["glow"][3], 1.0


def hazard_look(c):
    """yellow and black bars, worn to the metal"""
    q = sub(c, dict(c.info, paint=(0.60, 0.42, 0.07), paint_share=c.info.get("paint_share", 0.30))); col, ro, me, em, cav = F.rust_look(q); s = (c.P @ np.array(c.info.get("way", (0, 0.7, 0.7)), F32)) / c.info.get("bar", 0.05); k = sstep(-0.08, 0.08, np.sin(s * PI)); painted = 1 - np.clip(me * 3, 0, 1); return mix(col, col * 0.13, k * painted), ro, me, em, cav


def fungus_h(c):
    P = c.P; a = c.info.get("axis", (0, 0, 1)); under = sstep(0.1, -0.35, c.N @ np.array(a, F32)); o = np.array(c.info.get("at", (0, 0, 0)), F32); q = P - o; ax = V(a).normalized(); u = np.array(ax.orthogonal().normalized(), F32); w = np.array(ax, F32); v = np.cross(w, u); th = np.arctan2(q @ v, q @ u); r = np.hypot(q @ u, q @ v)
    x, _, _ = cells(P, 0.030, 5); return under * 0.0022 * np.sin(th * c.info.get("gills", 46)) + (1 - under) * (0.0024 * sstep(0.38, 0.12, x) + 0.0020 * np.sin(r * 260 + 4 * noise(P, 0.05, 3)) + 0.0014 * noise(P, 0.018, 9))


def fungus_look(c):
    P = c.P; a = np.array(V(c.info.get("axis", (0, 0, 1))).normalized(), F32); up = c.N @ a; under = sstep(0.1, -0.35, up); o = np.array(c.info.get("at", (0, 0, 0)), F32); R = c.info.get("r", 0.12); q = P - o; r = np.linalg.norm(q - np.outer(q @ a, a), axis=1) / R; f = fbm(P, 0.05, 3); x, _, _ = cells(P, 0.030, 5)
    top = mix((0.27, 0.135, 0.075), (0.56, 0.40, 0.24), sstep(0.35, 0.95, r + 0.2 * f)); top = mix(top, (0.66, 0.58, 0.44), 0.85 * sstep(0.36, 0.20, x)); top = mix(top, (0.72, 0.62, 0.47), 0.6 * sstep(0.88, 1.02, r)); gl = np.array(c.info.get("dye", (0.62, 0.50, 0.33)), F32) * (0.72 + 0.28 * np.clip(c.h / 0.0022, -1, 1))[:, None]; col = mix(top, gl, under)
    em = np.array([0.42, 0.72, 0.20], F32) * (under * 0.22 * np.clip(0.4 - c.h / 0.003, 0, 1))[:, None]; return np.clip(col * (0.45 + 0.55 * c.ao)[:, None], 0, 1), 0.62 - 0.1 * f, 0.0, em, 1.0


def flesh_h(c):
    P = c.P; d = c.part.foe; K = d.K; _, t = c.tiles.tri("skin_sick", P, c.N, 0.38); k1, _ = wrinkle(P, 0.034 * K, 4); k2, _ = wrinkle(P, 0.011 * K, 6); fibre = noise(P, (0.012, 0.012, 0.13), 15) * 0.0007 * K; x, _, w = cells(P, 0.05 * K, 33); scab = (w > 0.72) * sstep(0.32, 0.08, x) * 0.0022 * d.flesh.get("scabs", 1.0)
    return K * (0.0009 * k1 + 0.0004 * k2) + 0.0005 * t + fibre + scab + vein_h(d.veins, c, d.flesh.get("vein", 0.7)) + scar_h(d.scars, c)


def flesh_look(c):
    P = c.P; d = c.part.foe; K = d.K; s = d.flesh; a, t = c.tiles.tri("skin_sick", P, c.N, 0.42); b, t2 = c.tiles.tri("skin_burn", P, c.N, 0.30); f = fbm(P, 0.22 * K, 1, 4); f2 = fbm(P, 0.07 * K, 2, 3); cv = np.clip(curve_of(c, 0.016 * K) * 6 * K, -1, 1)
    col = tone(a, s["base"]); col = mix(col, tone(a, s["alt"]), sstep(-0.1, 0.4, f)); col = mix(col, tone(b, s["sore"]), s.get("sores", 0.4) * sstep(0.08, 0.45, f2)); x, _, w = cells(P, 0.05 * K, 33); col = mix(col, (0.23, 0.095, 0.070), 0.75 * (w > 0.72) * sstep(0.34, 0.10, x) * s.get("scabs", 1.0)); col = mix(col, s["veins"], s.get("veined", 0.5) * near_of(d.veins, c)); col = mix(col, (0.56, 0.36, 0.31), 0.55 * near_of(d.scars, c, 1.8)); col = mix(col, (0.27, 0.085, 0.075), 0.8 * near_of(d.scars, c, 0.5))
    col = col * (1 + np.where(cv > 0, 0.24, 0.50) * cv)[:, None]; pads = np.clip(c.h / 0.0024, 0, 1); col = col * (0.84 + 0.18 * pads)[:, None]; hands = limb(c, "fingers", "hand", reach=0.06); col = mix(col, s.get("hands", (0.24, 0.18, 0.145)), 0.45 * hands); col = MU.grime(c, col, 0.25, (0.27, 0.225, 0.17), 0.5); em = None
    for at, r, rgb, k in getattr(d, "tint", ()): w_ = sstep(r, r * 0.45, np.linalg.norm(P - np.array(at, F32), axis=1) + 0.2 * r * f2); col = mix(col, rgb, k * w_)
    return np.clip(col * (0.46 + 0.54 * c.ao)[:, None], 0, 1), np.clip(s.get("rough", 0.60) - 0.05 * t, 0.25, 0.95), 0.0, em, 0.8 + 0.2 * pads


def sac_h(c): _, t = c.tiles.tri("skin_burn", c.P, c.N, 0.25); return 0.0003 * t + 0.0014 * noise(c.P, 0.026, 9) + vein_h(c.part.foe.veins, c, 0.5)


def sac_look(c):
    """skin stretched thin over something that glows"""
    P = c.P; d = c.part.foe; core = np.zeros(len(P), F32)
    for p, r, w in d.sacs: q = P - np.array(p, F32); core = np.maximum(core, sstep(0.0, 1.0, (q @ np.array(w, F32)) / r) * (np.linalg.norm(q, axis=1) < r * 1.7))
    cap = np.exp(-(np.abs(noise(P, 0.030, 41) + 0.3 * noise(P, 0.010, 42)) / 0.05) ** 2); clot = sstep(0.1, 0.5, fbm(P, 0.04, 44, 3)); s = np.clip((0.12 + 0.95 * core) * (1 - 0.45 * clot), 0, 1); col = mix((0.17, 0.12, 0.055), (0.32, 0.37, 0.09), sstep(0.05, 0.5, s)); col = mix(col, (0.62, 0.74, 0.30), sstep(0.5, 1.0, s)); col = mix(col, (0.20, 0.10, 0.045), 0.7 * cap)
    return np.clip(col * (0.55 + 0.45 * c.ao)[:, None], 0, 1), 0.30, 0.0, np.array([0.40, 0.78, 0.14], F32) * (s ** 2.0 * 0.62 * (1 - 0.55 * cap))[:, None], 1.0


F.PAINT.update(suit=(suit_h, suit_look), rubber=(rubber_h, rubber_look), glass=(none_h, glass_look), lamp=(none_h, lamp_look), hazard=(F.rust_h, hazard_look), fungus=(fungus_h, fungus_look), flesh34=(flesh_h, flesh_look), sac=(sac_h, sac_look))


def dress_h(c):
    out = np.zeros(len(c.P), F32); d = c.part.foe
    for m, w in c.mats.items():
        if w.max() > 1e-3: p, info = d.wear.get(m, ("flesh34", {})); out = out + w * F.PAINT[p][0](sub(c, info))
    return out


def dress_look(c):
    """the body's field worn as d.wear says: {what a shape is made of: (painter, its info)}; what is not named is skin"""
    d = c.part.foe; n = len(c.P); col = np.zeros((n, 3), F32); em = np.zeros((n, 3), F32); ro = np.zeros(n, F32); me = np.zeros(n, F32); cav = np.zeros(n, F32); tot = np.zeros(n, F32) + 1e-6
    for m, w in c.mats.items():
        if w.max() <= 1e-3: continue
        p, info = d.wear.get(m, ("flesh34", {})); q = sub(c, info); q.h = F.PAINT[p][0](q); a = F.PAINT[p][1](q); col += np.broadcast_to(a[0], (n, 3)) * w[:, None]; ro += w * a[1]; me += w * a[2]; cav += w * a[4]; tot += w
        if a[3] is not None: em += a[3] * w[:, None]
    return np.clip(col / tot[:, None], 0, 1), ro / tot, me / tot, em / tot[:, None] if em.max() > 0.01 else None, cav / tot


# ================================================================================================ small hard things
def block(c, h, M=None, bevel=0.005, seg=1, taper=None):
    """a box with its edges taken off: its middle, its halves, its turn; taper: (y, z) scale of its +X end"""
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=2.0)
    for v in bm.verts:
        k = taper if taper and v.co.x > 0 else (1, 1); v.co = V((v.co.x * h[0], v.co.y * h[1] * k[0], v.co.z * h[2] * k[1]))
    if bevel: bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bevel, min(h) * 0.8), segments=seg, affect="EDGES", profile=0.5)
    bm.transform(Matrix.Translation(V(c)) @ (M.to_4x4() if M is not None else Matrix())); return F.joined(bm, "block")


def ring(at, axis, R, r, m=20, seg=6, squash=None):
    a = V(axis).normalized(); u = a.orthogonal().normalized(); w = a.cross(u); return F.tube([V(at) + (u * math.cos(t) + w * math.sin(t)) * R for t in np.linspace(0, 2 * PI, m + 1)[:-1]], r if squash is None else 1.0, seg if squash is None else 4, closed=True, squash=squash, side=[a] * m if squash else None)


def links(pts, L=0.042, w=0.013, r=0.0048, m=8, seg=4, up=None):
    """a chain laid along points: its links turn about by turns"""
    P = [V(p) for p in pts]; ln = [0.0]
    for a, b in zip(P, P[1:]): ln.append(ln[-1] + (b - a).length)
    n = max(1, int(ln[-1] / (L * 1.42))); out = []

    def at(s):
        i = min(len(P) - 2, max(0, int(np.searchsorted(ln, s, "right")) - 1)); return P[i].lerp(P[i + 1], (s - ln[i]) / max(1e-6, ln[i + 1] - ln[i]))
    for i in range(n):
        s = (i + 0.5) * ln[-1] / n; c = at(s); d = (at(min(ln[-1], s + 0.01)) - at(max(0, s - 0.01))).normalized(); u = V(up) if up is not None else d.orthogonal(); u = (u - d * u.dot(d)).normalized(); v = d.cross(u); u = (u + v if i % 2 else u - v).normalized()
        out.append(F.tube([c + d * (L * math.sin(t) + math.copysign(L * 0.10, math.sin(t))) + u * w * math.cos(t) for t in np.linspace(0, 2 * PI, m + 1)[:-1]], r, seg, closed=True))
    return F.merge(out)


def torn(d, tris, vox, dye, off, cut, only, name, lo, hi, paint="cloth", **k): s = F.shell(d.f, tris if not MU.DRAFT else tris // 2, vox, paint, off, cut, only, name, np.array(lo), np.array(hi)); s.info.update(dye=dye, **k); d.parts.append(s); return s


def pad(d, at, r, bone, only, off=0.020, paint=(0.12, 0.135, 0.14), share=0.30, tris=420, vox=0.008, M=None, kind="rust", p=3.0, t=None, **k):
    """a hard pad formed on the body: a rounded square of a shell round `at` (its halves r, its turn M), held by one bone"""
    c = np.array(V(at), F32); R = np.array(M if M is not None else Matrix.Identity(3), F32); r = np.array(r, F32)
    def cut(P): q = np.abs((P - c) @ R) / r; return ((q ** p).sum(1) ** (1 / p) - 1) * float(r.min())
    s = F.shell(d.f, tris if not MU.DRAFT else tris // 2, vox, kind, (lambda P: off) if not callable(off) else off, cut, only, "pad", c - float(r.max()) * 1.25, c + float(r.max()) * 1.25); s.hold = bone; s.info.update(paint=paint, paint_share=share, size=0.35, dent=0.4, **k); d.parts.append(s); return s


# ================================================================================================ the common man
FIST = (64, 80, 62)
SUIT = dict(torso="suit", arms="suit", fore="suit", legs="suit", boots="boot", hands="glove", head="skin")


def man(name, K=1.0, bulk=1.0, baggy=0.012, hunch=0.0, curl_l=(20, 36, 40), curl_r=FIST, hsize=(0.72, 0.0225), wide=1.0, belly=0.0, **wear):
    """a man of 1.80 m by his bones and shapes, scaled by K: `bulk` his flesh, `baggy` what his clothes stand off him, `hunch` how far his head hangs forward (m)"""
    d = Foe(name); f = d.f; w = dict(SUIT, **wear); b = bulk; g = lambda part: baggy if w[part] != "skin" else 0.0; T, A, FA, L, BT = w["torso"], w["arms"], w["fore"], w["legs"], w["boots"]; hu = hunch
    f.ell((0, 0, 0.985), (0.115 * b + g("legs"), 0.155 * b + g("legs"), 0.105), "pelvis", 0.07, mat=L); f.ell((0.0, 0, 1.10), (0.108 * b + g("torso"), 0.142 * b + g("torso"), 0.13), "spine_01", 0.08, mat=T); f.ell((0.0, 0, 1.235), (0.122 * b + g("torso"), 0.158 * b * wide + g("torso"), 0.13), "spine_02", 0.08, mat=T); f.ell((-0.012 + 0.10 * hu, 0, 1.375), (0.128 * b + g("torso"), 0.178 * b * wide + g("torso"), 0.115), "spine_03", 0.07, mat=T, rot=(0, 60 * hu, 0))
    if belly: f.ell((0.055, 0, 1.09), (0.10 * b + belly, 0.13 * b + belly * 0.7, 0.13), "spine_01", 0.06, mat=T)
    for y in (1, -1):
        s = "l" if y > 0 else "r"; f.ell((-0.055, 0.075 * y, 0.945), (0.085 * b + g("legs"), 0.085 * b + g("legs"), 0.10), "pelvis", 0.05, mat=L); f.ell((0.070 + 0.10 * hu, 0.078 * y * wide, 1.355), (0.055 * b, 0.082 * b, 0.065), "spine_03", 0.04, mat=T, rot=(8 * y, 10, 0)); f.cap((-0.02 + 0.2 * hu, 0.045 * y, 1.535 - 0.2 * hu), (-0.018, 0.165 * y * wide, 1.475), 0.046 * b, 0.050 * b, "spine_03", 0.05, mat=T); f.cap((-0.060, 0.120 * y * wide, 1.37), (-0.030, 0.095 * y, 1.14), 0.062 * b, 0.048 * b, "spine_02", 0.06, mat=T)
        # ---- the arm, let down and a little out
        S = V((-0.012 + 0.06 * hu, 0.200 * y * wide, 1.452 - 0.05 * hu)); E = S + V((-0.05, 0.50 * y, -0.86)).normalized() * 0.285; W = E + V((0.24, 0.26 * y, -0.93)).normalized() * 0.255; d.j["arm_" + s] = (S, E, W)
        f.ell(S + V((0, 0.012 * y, 0.0)), (0.070 * b + g("arms") * 0.7, 0.066 * b + g("arms") * 0.7, 0.078 * b), "upperarm_" + s, 0.05, mat=A); f.cap(S, E, 0.053 * b + g("arms"), 0.043 * b + g("arms"), "upperarm_" + s, 0.04, mat=A); f.ell(S.lerp(E, 0.52) + V((0.022 * b, 0, 0)), (0.034 * b + g("arms"), 0.036 * b + g("arms"), 0.085), "upperarm_" + s, 0.025, axis=E - S, mat=A); f.ell(S.lerp(E, 0.50) + V((-0.022 * b, 0.006 * y, 0)), (0.036 * b + g("arms"), 0.038 * b + g("arms"), 0.095), "upperarm_" + s, 0.025, axis=E - S, mat=A)
        f.ell(E + V((-0.012, 0, 0)), (0.040 * b + g("fore"), 0.040 * b + g("fore"), 0.044), "forearm_" + s, 0.025, mat=FA); f.cap(E, W, 0.043 * b + g("fore"), 0.029 * b + g("fore") * 0.6, "forearm_" + s, 0.03, mat=FA); f.ell(E.lerp(W, 0.32) + V((0.008, 0.012 * y, 0)), (0.040 * b + g("fore"), 0.040 * b + g("fore"), 0.085), "forearm_" + s, 0.025, axis=W - E, mat=FA)
        down = (W - E).normalized() * 0.088; size, r_ = hsize; back = V((-0.15, 0.95 * y, 0.25)); n0 = len(f.p); MU.hand(d, s, W, down, back, size * (0.5 + 0.5 * b), 4, "hand_" + s, thumb=V((0.85, -0.55 * y, -0.25)), curl=curl_l if y > 0 else curl_r, r=r_)
        for q in f.p[n0:]: q["mat"] = w["hands"]
        dn = down.normalized(); bk = (back - dn * back.dot(dn)).normalized(); ac = dn.cross(bk).normalized(); ac = ac if ac.x > 0 else -ac; d.j["grip_" + s] = (W + down * 1.02 + dn * 0.012 - bk * 0.030 * (0.5 + 0.5 * b), ac, dn, bk)
        if w["hands"] == "glove": f.cap(W - dn * 0.045, W + dn * 0.012, 0.040 * b, 0.036 * b, "forearm_" + s, 0.012, mat="glove")
        # ---- the leg and the boot
        H, Kn, An = V((-0.005, 0.096 * y, 0.925)), V((0.022, 0.110 * y, 0.505)), V((-0.028, 0.118 * y, 0.098)); d.j[s] = (H, Kn, An)
        f.cap(H, Kn, 0.082 * b + g("legs"), 0.056 * b + g("legs"), "thigh_" + s, 0.05, mat=L); f.ell(H.lerp(Kn, 0.42) + V((0.024, 0.006 * y, 0)), (0.060 * b + g("legs"), 0.060 * b + g("legs"), 0.15), "thigh_" + s, 0.04, axis=Kn - H, mat=L); f.ell(Kn + V((0.014, 0, 0.004)), (0.050 * b + g("legs"), 0.050 * b + g("legs"), 0.058), "shin_" + s, 0.03, mat=L)
        f.cap(Kn, An + V((0, 0, 0.10)), 0.052 * b + g("legs"), 0.042 * b + g("legs"), "shin_" + s, 0.04, mat=L); f.ell(Kn.lerp(An, 0.32) + V((-0.026 * b, 0, 0)), (0.045 * b + g("legs"), 0.047 * b + g("legs"), 0.10), "shin_" + s, 0.03, axis=An - Kn, mat=L); d.j["foot_y_" + s] = An.y
        if BT == "boot":
            f.cap(An + V((0.0, 0, -0.01)), An + V((-0.002, 0, 0.155)), 0.047 * b, 0.057 * b, "shin_" + s, 0.02, mat="boot"); f.cap((-0.060, An.y, 0.052), (0.125, An.y + 0.013 * y, 0.047), 0.046, 0.044, "foot_" + s, 0.03, mat="boot"); f.ell((0.108, An.y + 0.012 * y, 0.052), (0.072, 0.052, 0.046), "foot_" + s, 0.02, mat="boot"); f.ell(An + V((0, 0, -0.012)), (0.052, 0.046, 0.055), "foot_" + s, 0.03, mat="boot"); f.box((0.036, An.y + 0.008 * y, 0.013), (0.138, 0.049, 0.013), "foot_" + s, 0.006, round_=0.012, mat="sole", fine=0.3)
        else:
            f.cap(An + V((0, 0, 0.06)), An, 0.040 * b, 0.042 * b, "foot_" + s, 0.03, mat=BT); f.cap((-0.055, An.y, 0.045), (0.10, An.y + 0.012 * y, 0.036), 0.043 * b, 0.036 * b, "foot_" + s, 0.03, mat=BT)
            for dx, dy, r2 in ((0.165, -0.030, 0.021), (0.168, -0.004, 0.016), (0.158, 0.018, 0.015), (0.142, 0.038, 0.014)): p = V((dx, An.y + (0.012 + dy * b) * y, r2 * b + 0.002)); f.cap(p - V((0.06, 0, -0.012)), p, r2 * b, r2 * b, "foot_" + s, 0.010, mat=BT, fine=0.3)
    # ---- the neck and the head
    N0, N1 = V((-0.018 + 0.18 * hu, 0, 1.485 - 0.05 * hu)), V((0.012 + 0.75 * hu, 0, 1.600 - 0.28 * hu)); f.cap(N0, N1, 0.058 * b, 0.052 * b, "neck", 0.045, mat=w["head"]); d.H = N1 + V((0.012 + 0.10 * hu, 0, 0.088 - 0.10 * hu)); d.N = (N0, N1)
    d.bones([("root", None, (0, 0, 0)), ("pelvis", "root", (0, 0, 0.965)), ("spine_01", "pelvis", (-0.005, 0, 1.055)), ("spine_02", "spine_01", (-0.008, 0, 1.180)), ("spine_03", "spine_02", (-0.012, 0, 1.310)), ("neck", "spine_03", N0), ("head", "neck", N1 + V((0, 0, 0.01))), ("jaw", "head", d.H + V((0.005, 0, -0.045)))]
            + [(f"{n}_{s}", p if p == "spine_03" else f"{p}_{s}", d.j["arm_" + s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("upperarm", "spine_03"), ("forearm", "upperarm"), ("hand", "forearm")))]
            + [(f"{n}_{s}", p if p == "pelvis" else f"{p}_{s}", d.j[s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin")))])
    for s, _ in SIDES: MU.finger_bones(d, s, "hand_" + s)
    d.K = 1.0; d.want = K; d.wear = {"suit": ("suit", {}), "boot": ("leather", dict(dye=(0.085, 0.068, 0.055))), "sole": ("rubber", {}), "glove": ("leather", dict(dye=(0.20, 0.135, 0.085))), "rubber": ("rubber", {}), "steel": ("steel", dict(rust=0.45)), "iron": ("rust", dict(size=0.4, dent=1.0)), "sac": ("sac", {})}
    d.flesh = dict(base=(0.50, 0.415, 0.345), alt=(0.42, 0.375, 0.335), sore=(0.47, 0.265, 0.220), veins=(0.30, 0.215, 0.29)); d.sacs = []; d.gather = []; d.face_r = 0.17 * K; return d


def times(x, k):
    if isinstance(x, Vector): return x * k
    if isinstance(x, tuple): return tuple(times(a, k) for a in x)
    if isinstance(x, list): return [times(a, k) for a in x]
    return x


def sized(d):
    """the design made its own size, before any part is cut from it (the ways in `grip` and `tips` stay ways)"""
    k = d.want; d.scaled(k); d.K = k
    for n, v in list(d.j.items()):
        if n.startswith("grip"): d.j[n] = (v[0] * k,) + tuple(v[1:])
        elif n.startswith("tips"): d.j[n] = [(p * k, w, r * k) for p, w, r in v]
        else: d.j[n] = times(v, k) if not isinstance(v, float) else v * k
    d.H = d.H * k; d.N = (d.N[0] * k, d.N[1] * k)
    for s, _ in SIDES:
        if "arm_" + s in d.j: S, E, W = d.j["arm_" + s]; H, Kn, An = d.j[s]; d.gather += [(E, 0.085 * k, (W - S).normalized()), (W.lerp(E, 0.22), 0.055 * k, (W - E).normalized()), (S.lerp(E, 0.12), 0.07 * k, (E - S).normalized()), (Kn, 0.10 * k, (0, 0, 1)), (An + V((0, 0, 0.19 * k)), 0.085 * k, (0, 0, 1)), (H + V((0, 0, -0.03 * k)), 0.09 * k, (0.2, 0, 1))]
    d.gather += [(V((0.05, 0, 1.03)) * k, 0.16 * k, (0, 0, 1))]; return d


def bald(d, mat="skin", ears=True):
    """a bare head: a skull, a face with its sockets, a jaw"""
    f = d.f; H = d.H; h = lambda x, y, z: H + V((x, y, z)); f.ell(h(-0.008, 0, 0.026), (0.094, 0.074, 0.092), "head", 0.03, mat=mat); f.ell(h(0.045, 0, -0.025), (0.052, 0.056, 0.070), "head", 0.03, mat=mat, fine=0.7); f.ell(h(0.088, 0, -0.018), (0.016, 0.012, 0.026), "head", 0.014, mat=mat, fine=0.9, rot=(0, -18, 0))
    for y in (1, -1):
        f.cap(h(0.080, 0.012 * y, 0.022), h(0.055, 0.055 * y, 0.024), 0.014, 0.012, "head", 0.014, mat=mat, fine=0.8); f.ell(h(0.052, 0.050 * y, -0.022), (0.026, 0.018, 0.018), "head", 0.018, mat=mat, fine=0.7); f.ell(h(0.082, 0.029 * y, 0.004), (0.020, 0.018, 0.0135), "head", 0.008, mat=mat, op="cut", fine=1.0)
        f.cap(h(-0.010, 0.056 * y, -0.045), h(0.060, 0.026 * y, -0.092), 0.021, 0.018, "jaw", 0.022, mat=mat, fine=0.5)
        if ears: f.ell(h(-0.012, 0.076 * y, -0.006), (0.020, 0.008, 0.030), "head", 0.008, mat=mat, rot=(0, 12, 0)); f.ell(h(-0.008, 0.084 * y, -0.004), (0.011, 0.006, 0.018), "head", 0.004, mat=mat, op="cut")
    f.ell(h(0.068, 0, -0.090), (0.026, 0.028, 0.020), "jaw", 0.018, mat=mat, fine=0.6); f.ell(h(0.086, 0, -0.058), (0.026, 0.026, 0.0055), "head", 0.006, mat=mat, op="cut", fine=1.0)


# ================================================================================================ the dweller
def dweller():
    d = man("Dweller", 1.03, 1.0, 0.014, hunch=0.05); f = d.f; bald(d); H = d.H; h = lambda x, y, z: H + V((x, y, z))
    # ---- the mask's face: rubber drawn over the face, its snout
    f.ell(h(0.045, 0, -0.030), (0.066, 0.070, 0.088), "head", 0.010, mat="rubber", fine=0.7); f.ell(h(0.095, 0, -0.058), (0.040, 0.042, 0.040), "head", 0.020, mat="rubber", fine=0.7)
    for y in (1, -1): f.ell(h(0.084, 0.037 * y, 0.008), (0.030, 0.032, 0.030), "head", 0.012, mat="rubber", fine=0.7)
    d.wear["suit"] = ("suit", dict(dye=(0.205, 0.225, 0.165), dust=0.55, blood=[(0.14, -0.05, 1.32, 0.13), (0.10, 0.10, 0.80, 0.09), (0.05, -0.36, 1.10, 0.10)])); return sized(d)


def mask_parts(d, lens=(0.95, 0.62, 0.16, 0.55), side=None):
    """a gas mask's glasses, canister and straps"""
    k = d.K; h = lambda x, y, z: d.H + V((x, y, z)) * k
    for y in (1, -1):
        a, w = h(0.104, 0.042 * y, 0.010), V((0.90, 0.36 * y, 0.02)).normalized(); d.add(F.lathe([(x * k, z * k) for x, z in ((0.027, -0.010), (0.031, 0.0), (0.031, 0.009), (0.0245, 0.013), (0.0245, 0.006))], a, w, 16), "steel", "head", sharp=35, rust=0.35, dye=(0.17, 0.165, 0.15)); d.add(F.ico(a + w * 0.004 * k, 1.0, 2, (0.0255 * k, 0.0255 * k, 0.0075 * k), axis=w), "glass", "head", glow=lens, at=tuple(a + w * 0.01 * k), r=0.027 * k)
    a = h(0.122, 0, -0.068); w = V((0.90, 0, -0.42)).normalized(); c = [(0.028, -0.012), (0.034, 0.0), (0.041, 0.006), (0.041, 0.016), (0.0385, 0.018), (0.0385, 0.026), (0.041, 0.028), (0.041, 0.040), (0.0385, 0.042), (0.0385, 0.050), (0.041, 0.052), (0.041, 0.066), (0.034, 0.071), (0.030, 0.067)]
    if side: w = V(side).normalized(); a = h(0.098, 0.034 * math.copysign(1, side[1]), -0.066)
    d.add(F.lathe([(x * k, z * k) for x, z in c], a, w, 18), "rust", "head", sharp=40, paint=(0.21, 0.24, 0.17), paint_share=0.32, size=0.2, dent=0.2, bump=0.5); d.add(F.lathe([(0.030 * k, 0.0), (0.030 * k, 0.003 * k)], a + w * 0.0665 * k, w, 14), "rubber", "head", sharp=40)
    only = of("head", "jaw"); MU.strap(d, h(-0.004, 0, 0.018), (0.16, 0, 1), 0.020 * k, 0.005 * k, 30, 0.0045 * k, only, dye=(0.10, 0.075, 0.055)); MU.strap(d, h(0.0, 0, 0.004), (1, 0, 0.10), 0.020 * k, 0.005 * k, 30, 0.0045 * k, only, x=(0, 1, 0), dye=(0.10, 0.075, 0.055)); MU.strap(d, h(-0.004, 0, -0.022), (-0.18, 0, 1), 0.018 * k, 0.005 * k, 30, 0.0045 * k, only, dye=(0.10, 0.075, 0.055))


def belt(d, z=1.010, w=0.045, dye=(0.12, 0.08, 0.055), pouches=()):
    k = d.K; only = lambda q: q["bone"] in ("pelvis", "spine_01"); _, p = MU.strap(d, V((0, 0, z)) * k, (0.04, 0, 1), w * k, 0.010 * k, 36, 0.010 * k, only, dye=dye); b = max(p, key=lambda q: q.x); d.add(F.merge([block(b + V((0.006, 0, 0)) * k, (0.004 * k, 0.027 * k, 0.024 * k), None, 0.002)]), "steel", "pelvis", sharp=40, rust=0.4)
    for a, h_, r in pouches:
        q = min(p, key=lambda q: abs(math.atan2(q.y, q.x) - rad(a))); o = V((q.x, q.y, 0)).normalized(); M = Matrix((o, V((0, 0, 1)).cross(o), V((0, 0, 1)))).transposed(); c = q + o * 0.026 * k + V((0, 0, -0.045 * k)); d.add(F.merge([block(c, (r[0] * k, r[1] * k, h_ * k), M, 0.007 * k), block(c + o * 0.004 * k + V((0, 0, h_ * 0.62 * k)), ((r[0] + 0.004) * k, (r[1] + 0.004) * k, h_ * 0.42 * k), M, 0.006 * k)]), "leather", "pelvis", sharp=35, dye=(0.155, 0.115, 0.075))
    return p


def dweller_parts(d):
    k = d.K; mask_parts(d); belt(d, pouches=((62, 0.050, (0.026, 0.045)), (-75, 0.060, (0.024, 0.040)))); G, up, dn, bk = d.j["grip_r"]
    # ---- the pipe: from behind the fist out before it, an elbow and a flange on its end
    w = (up * 0.88 + dn * 0.48).normalized(); a, b = G - w * 0.17 * k, G + w * 0.66 * k; side = w.cross(bk).normalized(); e1 = b + (w * 0.055 + side * 0.055) * k; e2 = b + (w * 0.060 + side * 0.125) * k; pts = F.curve([a, a.lerp(b, 0.5), b, b + w * 0.040 * k + side * 0.018 * k, e1, e2], 4); r = 0.0185 * k
    d.add(F.tube(pts, r, 10), "rust", "hand_r", sharp=45, size=0.22, dent=0.3); obs = [F.lathe([(r, 0), (r * 1.55, 0.002), (r * 1.55, 0.038 * k), (r, 0.040 * k)], G + w * 0.56 * k, w, 8), F.lathe([(r, 0), (r * 1.5, 0.002), (r * 1.5, 0.030 * k), (r, 0.032 * k)], b + (w * 0.058 + side * 0.080) * k, side, 8), F.lathe([(r, 0), (0.047 * k, 0.001), (0.047 * k, 0.012 * k), (r * 0.8, 0.013 * k)], e2, side, 12)]
    for i in range(4): t = PI / 4 + i * PI / 2; o = w * math.cos(t) + side.cross(w) * math.sin(t); obs.append(F.bolt(e2 + side * 0.012 * k + o * 0.034 * k, side, 0.007 * k, 0.008 * k))
    d.add(F.merge(obs), "steel", "hand_r", sharp=35, rust=0.75); d.add(F.tube([a + w * 0.03 * k, G + w * 0.10 * k], r * 1.16, 10), "tape", "hand_r", sharp=60, grain=tuple(w), turn=0.024, dye=(0.12, 0.115, 0.105))
    # ---- a plate on one knee (it follows the skin under it: held by the shin alone it hung clear of a bent knee), one on the shoulder; a number on his back is long gone; a scarf of rag at the neck
    only = of("shin", "thigh"); Kn = d.j["l"][1]; MU.scrap(d, Kn + V((0.10, 0, -0.035)) * k, (-1, 0, 0), (0, 0, 1), 0.105 * k, 0.15 * k, only, seed=3, t=0.006, lift=0.010 * k, bolts=False, grid=(4, 4), size=0.25)
    S = d.j["arm_r"][0]; MU.scrap(d, S + V((0.0, -0.09, 0.07)) * k, (0, 0.75, -0.66), (0, 0.6, 0.8), 0.17 * k, 0.16 * k, of("upperarm_r"), paint=(0.44, 0.30, 0.08), paint_share=0.0, seed=8, hold="upperarm_r", t=0.006, lift=0.012 * k, size=0.25)
    MU.strap(d, S.lerp(d.j["arm_r"][1], 0.42), d.j["arm_r"][1] - S, 0.028 * k, 0.007 * k, 18, 0.010 * k, of("upperarm_r"), dye=(0.13, 0.085, 0.06)); N0, N1 = d.N; c = N0.lerp(N1, 0.30)
    for i in range(3): pts_, _ = F.loop(d.f, c + V((0.004, 0, 0.016 * i)) * k, (0.35 + 0.10 * i, 0.08 * (-1) ** i, 1), 22, 0.010 * k, lambda q: q["bone"] in ("neck", "spine_03")); d.add(F.tube(pts_, 0.0155 * k, 6, closed=True), "cloth", "follow", dye=(0.30, 0.115, 0.075), dust=0, folds=0.5)
    # ---- a hose that hangs from the canister to his breast
    for i, (a_, w_, L_) in enumerate((((-0.06, 0.05, 0.09), (0.4, 0.3, -1), 0.10), ((-0.05, -0.06, 0.08), (0.2, -0.3, -1), 0.12), ((0.02, 0.03, 0.11), (1, 0.2, 0), 0.08))): F.crawl(d.f, d.H + V(a_) * k, w_, L_, 0.0030, 0.0014, 40 + i, 0.014, 0.5, 0.2, out=d.veins)
    for i, (a_, w_, L_) in enumerate((((0.03, 0.05, 0.12), (-1, -0.3, 0.1), 0.13), ((-0.06, -0.06, 0.08), (-0.4, 0.1, -1), 0.08), ((-0.08, 0.02, 0.08), (-0.1, 1, -0.6), 0.07))): F.crawl(d.f, d.H + V(a_) * k, w_, L_, 0.0050, 0.0022, 70 + i, 0.014, 0.12, 0, out=d.scars)


# ================================================================================================ the nailer
def nailer():
    d = man("Nailer", 1.0, 1.04, 0.010, hunch=0.07, curl_l=FIST, belly=0.018, fore="skin"); f = d.f; bald(d)
    for s, y in SIDES: S, E, W = d.j["arm_" + s]; f.cap(E.lerp(S, 0.06), E.lerp(S, 0.20), 0.066, 0.064, "upperarm_" + s, 0.010, mat="suit")          # (the sleeves rolled)
    d.wear["suit"] = ("suit", dict(dye=(0.235, 0.165, 0.115), dust=0.45, blood=[(0.12, 0.02, 1.36, 0.07)])); d.flesh.update(base=(0.485, 0.375, 0.300), sores=0.55); return sized(d)


def gun_frame(d):
    """the nail gun's own axes while the arm hangs: its barrel along the forearm, its top toward the front"""
    G, up, dn, bk = d.j["grip_r"]; x = dn; z = (up - x * up.dot(x)).normalized(); return G, Matrix((x, z.cross(x), z)).transposed()


def nailer_parts(d):
    k = d.K; f = d.f; O, M = gun_frame(d); at = lambda x, y, z: O + M @ (V((x, y, z)) * k); X, Y, Z = (M @ V(a) for a in ((1, 0, 0), (0, 1, 0), (0, 0, 1))); B = lambda c, h, bv=0.005, tp=None: block(at(*c), tuple(q * k for q in h), M, bv * k, taper=tp)
    # ---- the gun
    d.add(F.merge([B((0.055, 0, 0.098), (0.180, 0.034, 0.042), 0.010), B((0.275, 0, 0.100), (0.048, 0.026, 0.032), 0.006, (0.7, 0.75)), B((-0.125, 0, 0.092), (0.030, 0.040, 0.052), 0.008)]), "rust", "hand_r", sharp=35, paint=(0.56, 0.29, 0.05), paint_share=0.34, size=0.22, dent=0.2, bump=0.6)
    d.add(F.merge([B((0.004, 0, 0.0), (0.020, 0.0165, 0.075), 0.006), B((0.345, 0, 0.018), (0.0165, 0.0165, 0.066), 0.006)]), "rubber", "hand_r", sharp=40)
    ba = [(0.017, 0.0), (0.017, 0.060), (0.024, 0.062), (0.024, 0.090), (0.016, 0.092), (0.016, 0.130), (0.021, 0.132), (0.021, 0.165), (0.010, 0.166), (0.010, 0.150)]; d.add(F.merge([F.lathe([(r * k, z * k) for r, z in ba], at(0.315, 0, 0.100), X, 12), F.lathe([(r * k, z * k) for r, z in ((0.009, 0), (0.009, 0.22))], at(0.10, 0, 0.152), X, 8), F.tube([at(0.045, 0, 0.052), at(0.072, 0, 0.040), at(0.078, 0, 0.0), at(0.060, 0, -0.030), at(0.022, 0, -0.036)], 0.0045 * k, 6)] + [B((x, 0, 0.143), (0.006, 0.036, 0.006), 0.002) for x in (-0.06, 0.0, 0.06, 0.12, 0.18)]), "steel", "hand_r", sharp=40, rust=0.35)
    dr = at(0.170, -0.050, 0.030); d.add(F.merge([F.lathe([(r * k, z * k) for r, z in ((0.02, 0.0), (0.074, 0.002), (0.078, 0.008), (0.078, 0.086), (0.074, 0.092), (0.02, 0.094))], dr, Y, 20), B((0.170, 0, 0.075), (0.040, 0.030, 0.030), 0.005)]), "steel", "hand_r", sharp=35, rust=0.55, dye=(0.15, 0.155, 0.16)); d.add(F.merge([F.tube([at(0.170 + 0.052 * math.cos(t), -0.052, 0.030 + 0.052 * math.sin(t)), at(0.170 + 0.052 * math.cos(t), -0.068, 0.030 + 0.052 * math.sin(t))], 0.0050 * k, 5) for t in np.linspace(0, 2 * PI, 11)[:-1]]), "steel", "hand_r", rust=0.2, dye=(0.42, 0.41, 0.39))          # (the heads of its nails)
    # ---- where the left hand holds it: a grip under the barrel
    Gl, upl, dnl, bkl = d.j["grip_l"]; tgt = at(0.345, 0, 0.018); A0 = Matrix((dnl, upl, dnl.cross(upl))).transposed(); x_ = (X * 0.62 - Y * 0.78).normalized(); z_ = (Z - x_ * Z.dot(x_)).normalized(); A1 = Matrix((x_, z_, x_.cross(z_))).transposed(); Q = A1 @ A0.inverted(); d.fore_R = Q; d.fore = tgt - Q @ (Gl - d.h("hand_l")); d.muzzle = at(0.48, 0, 0.100); d.muzzle_way = X
    # ---- the tank on its back, its straps, the hose
    c = V((-0.215, 0.0, 1.24)) * k; w = V((0.10, 0, 1)).normalized(); d.add(F.lathe([(r * k, (z - 0.22) * k) for r, z in ((0.018, 0.0), (0.055, 0.010), (0.078, 0.035), (0.082, 0.060), (0.082, 0.38), (0.078, 0.41), (0.050, 0.438), (0.018, 0.446))], c, w, 20), "rust", "spine_03", sharp=45, paint=(0.33, 0.045, 0.030), paint_share=0.38, size=0.30, dent=0.6)
    d.add(F.merge([ring(c + w * z * k, w, 0.0835 * k, 1, 22, squash=(0.011 * k, 0.003 * k)) for z in (-0.12, 0.12)] + [F.lathe([(r * k, z * k) for r, z in ((0.012, 0), (0.012, 0.03), (0.020, 0.032), (0.020, 0.048), (0.008, 0.050))], c + w * 0.225 * k, w, 10), ring(c + w * 0.285 * k, V((0, 1, 0)), 0.026 * k, 0.0045 * k, 14, 5)]), "steel", "spine_03", sharp=40, rust=0.5); g_ = c + w * 0.10 * k + V((-0.06, 0.075, 0)) * k; d.add(F.lathe([(0.026 * k, 0), (0.026 * k, 0.012 * k), (0.022 * k, 0.014 * k)], g_, V((-0.6, 0.8, 0)), 14), "steel", "spine_03", rust=0.2, dye=(0.40, 0.33, 0.14))
    for y in (1, -1): MU.strap(d, V((-0.03, 0.095 * y, 1.36)) * k, (0.06, 1, 0.20 * y), 0.036 * k, 0.008 * k, 34, 0.014 * k, lambda q: q["bone"] in ("spine_01", "spine_02", "spine_03") , dye=(0.14, 0.09, 0.06))
    S, E, W_ = d.j["arm_r"]; a0 = c + w * 0.262 * k; way = [a0, a0 + V((-0.02, -0.05, 0.05)) * k, V((-0.13, -0.15, 1.50)) * k, S + V((-0.085, -0.055, 0.0)) * k, S.lerp(E, 0.55) + V((-0.095, -0.03, 0)) * k, E + V((-0.085, -0.03, 0.0)) * k, E.lerp(W_, 0.55) + V((-0.085, -0.045, 0.0)) * k, at(-0.205, 0.0, 0.055), at(-0.150, 0, 0.092)]; pts = F.curve(way, 5); n = len(pts) - 1; H = np.array([list(p) for p in pts], F32)
    def hold(P, ix):
        i = np.argmin(((P[:, None] - H[None]) ** 2).sum(2), 1) / n; W = np.zeros((len(P), len(ix)), F32); ks = [(0.0, "spine_03"), (0.27, "spine_03"), (0.42, "upperarm_r"), (0.60, "upperarm_r"), (0.68, "forearm_r"), (0.80, "forearm_r"), (0.92, "hand_r"), (1.0, "hand_r")]
        for (a, b0), (b, b1) in zip(ks, ks[1:]): t = np.clip((i - a) / (b - a), 0, 1); m = (i >= a) & (i <= b); t = t * t * (3 - 2 * t); W[m, ix[b0]] = 0; W[m, ix[b1]] = 0; W[m, ix[b0]] += (1 - t)[m]; W[m, ix[b1]] += t[m]
        return W / W.sum(1, keepdims=True)
    d.add(F.tube(pts, 0.0125 * k, 7), "rubber", hold, rib=0.0008, dye=(0.075, 0.060, 0.050))
    # ---- the welder's mask: a bent plate with a dark window, on a band
    h = lambda x, y, z: d.H + V((x, y, z)) * k; bm = bmesh.new(); gx, gy = 11, 9; vs = []
    for i in range(gx):
        u = i / (gx - 1) * 2 - 1; col = []
        for j in range(gy): v = j / (gy - 1) * 2 - 1; ww = 0.098 * (1 - 0.18 * max(0, -v) ** 1.5 - 0.10 * max(0, v) ** 2); a = u * 1.12; col.append(bm.verts.new(h(0.018 + 0.112 * math.cos(a) - 0.020 * max(0, -v) ** 2 - 0.012 * v, ww * math.sin(a) * 1.06, 0.012 + 0.135 * v)))
        vs.append(col)
    for i in range(gx - 1):
        for j in range(gy - 1): bm.faces.new((vs[i][j], vs[i + 1][j], vs[i + 1][j + 1], vs[i][j + 1]))
    o = F.joined(bm, "mask"); [o.data.flip_normals() for _ in (0,) if sum(p.normal.x for p in o.data.polygons) < 0]; m = o.modifiers.new("s", "SOLIDIFY"); m.thickness = 0.007 * k; m.offset = 0; F.applied(o); d.add(o, "rust", "head", sharp=50, paint=(0.075, 0.080, 0.078), paint_share=0.22, size=0.22, dent=0.5)
    d.add(F.merge([block(h(0.133, 0, 0.040 + s * 0.030), (0.010 * k, 0.062 * k, 0.006 * k), None, 0.002) for s in (1, -1)] + [block(h(0.133, s * 0.060, 0.040), (0.010 * k, 0.006 * k, 0.034 * k), None, 0.002) for s in (1, -1)] + [F.lathe([(0.017 * k, -0.004 * k), (0.017 * k, 0.010 * k), (0.012 * k, 0.012 * k)], h(0.0, 0.094 * s, 0.024), V((0, s, 0)), 10) for s in (1, -1)]), "steel", "head", sharp=35, rust=0.6); d.add(block(h(0.131, 0, 0.040), (0.006 * k, 0.056 * k, 0.026 * k), None, 0.002), "glass", "head", glow=(0.95, 0.42, 0.10, 0.50), at=tuple(h(0.137, 0, 0.040)), r=0.062 * k); MU.strap(d, h(-0.004, 0, 0.030), (0.10, 0, 1), 0.026 * k, 0.006 * k, 30, 0.006 * k, of("head"), dye=(0.11, 0.08, 0.055))
    # ---- the apron: hide over breast and thighs, burnt and bloody
    lo, hi = np.array((-0.02, -0.26, 0.50)) * k, np.array((0.36, 0.26, 1.42)) * k
    def cut(P): q = P / k; w_ = np.where(q[:, 2] > 1.10, 0.105 + 0.10 * sstep(1.36, 1.10, q[:, 2]), 0.205) + 0.010 * noise(P, 0.07, 3); return k * np.maximum(np.maximum(np.abs(q[:, 1]) - w_, q[:, 2] - 1.36), np.maximum(-(q[:, 2] - 0.56 + 0.05 * noise(P, 0.09, 5) + 0.05 * np.maximum(noise(P, (0.03, 0.03, 9.0), 7), 0)), 0.015 - q[:, 0]))
    s = torn(d, 1300, 0.010 * k, (0.17, 0.105, 0.065), lambda P: 0.018 + 0.030 * sstep(0.95, 0.60, P[:, 2] / k) + 0.006 * noise(P, 0.09, 6), cut, of("spine", "pelvis", "thigh"), "apron", lo, hi, "leather"); belt(d, 1.02, 0.036, pouches=((-52, 0.050, (0.024, 0.042)),))
    d.add(F.merge([F.tube([V((0.165, -0.02 + 0.016 * i, 1.19)) * k, V((0.168, -0.02 + 0.016 * i, 1.29 + 0.01 * (i % 2))) * k], 0.0035 * k, 5) for i in range(5)]), "steel", "spine_02", rust=0.3, dye=(0.35, 0.34, 0.32))
    for i, (s_, w_, L_) in enumerate((("l", (0.4, 0.2, -1), 0.20), ("r", (0.4, -0.2, -1), 0.20), ("l", (0.1, 0.6, -1), 0.16), ("r", (0.1, -0.6, -1), 0.16))): S, E, W_ = d.j["arm_" + s_]; F.crawl(f, E.lerp(W_, 0.15) + V((0.05, 0, 0)), w_, L_ * k, 0.0042, 0.0022, 20 + i, 0.02, 0.4, 0.2, out=d.veins); F.crawl(f, E.lerp(W_, 0.35) + V((-0.03 * i, 0.03, 0)), (1, 0.2 * (-1) ** i, -0.4), 0.08, 0.0045, 0.002, 60 + i, 0.014, 0.1, 0, out=d.scars)


# ================================================================================================ the warden
def warden():
    d = man("Warden", 1.10, 1.10, 0.018, hunch=0.0, curl_l=FIST, wide=1.06, head="rubber"); f = d.f; H = d.H; h = lambda x, y, z: H + V((x, y, z))
    # ---- the helmet: a shell to the nape, a brow, the chin's guard
    f.ell(h(-0.006, 0, 0.020), (0.128, 0.108, 0.122), "head", 0.01, mat="helm"); f.ell(h(-0.050, 0, -0.040), (0.088, 0.100, 0.100), "head", 0.03, mat="helm"); f.ell(h(0.060, 0, -0.080), (0.070, 0.074, 0.048), "head", 0.02, mat="helm", fine=0.4); f.ell(h(0.110, 0, 0.004), (0.070, 0.098, 0.046), "head", 0.010, mat="rubber", op="cut", fine=0.8); f.ell(h(0.030, 0, 0.0), (0.066, 0.076, 0.080), "head", 0.01, mat="rubber")
    d.wear["helm"] = ("rust", dict(paint=(0.085, 0.10, 0.11), paint_share=0.42, size=0.35, dent=0.25, bump=0.5)); d.wear["suit"] = ("suit", dict(dye=(0.090, 0.098, 0.108), dust=0.45, folds=0.8)); d.wear["glove"] = ("leather", dict(dye=(0.075, 0.068, 0.060))); return sized(d)


def warden_parts(d):
    k = d.K; f = d.f; h = lambda x, y, z: d.H + V((x, y, z)) * k; P = lambda *a: V(a) * k; T = of("spine", "pelvis"); PLT = (0.105, 0.125, 0.135)
    # ---- the visor: a band of glass in the helmet's opening, its pivots
    bm = bmesh.new(); vs = []
    for i in range(13): a = rad(-66 + 11 * i); vs.append([bm.verts.new(h(0.012 + 0.122 * math.cos(a) * (1 - 0.10 * j), 0.104 * math.sin(a), 0.046 - 0.086 * j)) for j in (0, 0.5, 1)])
    for i in range(12):
        for j in range(2): bm.faces.new((vs[i][j], vs[i + 1][j], vs[i + 1][j + 1], vs[i][j + 1]))
    o = F.joined(bm, "visor"); [o.data.flip_normals() for _ in (0,) if sum(p.normal.x for p in o.data.polygons) < 0]; m = o.modifiers.new("s", "SOLIDIFY"); m.thickness = 0.006 * k; m.offset = 1; F.applied(o); d.add(o, "glass", "head", sharp=50, glow=(0.85, 0.12, 0.05, 0.42), at=tuple(h(0.13, 0, 0.004)), r=0.10 * k); d.add(F.merge([F.lathe([(0.020 * k, 0), (0.020 * k, 0.010 * k), (0.012 * k, 0.013 * k)], h(0.004, 0.106 * s, 0.006), V((0, s, 0)), 12) for s in (1, -1)] + [F.tube([h(0.020 + 0.120 * math.cos(rad(a)), 0.106 * math.sin(rad(a)), 0.052) for a in range(-66, 67, 12)], 0.006 * k, 6)]), "steel", "head", sharp=40, rust=0.4); d.add(F.merge([F.lathe([(0.026 * k, 0), (0.030 * k, 0.004 * k), (0.030 * k, 0.026 * k), (0.022 * k, 0.030 * k)], h(0.100, 0.044 * s, -0.088), V((0.8, 0.55 * s, -0.25)), 14) for s in (1, -1)]), "rust", "head", sharp=40, paint=(0.05, 0.055, 0.055), paint_share=0.3, size=0.2)
    # ---- the plates
    pad(d, P(0.14, 0, 1.335), (0.12 * k, 0.175 * k, 0.135 * k), "spine_03", T, 0.030 * k, PLT, tris=900); pad(d, P(0.13, 0, 1.115), (0.10 * k, 0.135 * k, 0.080 * k), "spine_01", T, 0.026 * k, PLT, tris=500); pad(d, P(-0.15, 0, 1.33), (0.11 * k, 0.17 * k, 0.17 * k), "spine_03", T, 0.030 * k, PLT, tris=800)
    for s, y in SIDES:
        S, E, W = d.j["arm_" + s]; Hp, Kn, An = d.j[s]; ax = (E - S).normalized(); pad(d, S + V((0, 0.045 * y, 0.02)) * k, (0.105 * k, 0.085 * k, 0.100 * k), "upperarm_" + s, of("upperarm_" + s), 0.032 * k, PLT, tris=600); pad(d, S.lerp(E, 0.62) + V((0, 0.05 * y, 0)) * k, (0.075 * k, 0.06 * k, 0.060 * k), "upperarm_" + s, of("upperarm_" + s), 0.022 * k, PLT, tris=300); pad(d, E.lerp(W, 0.42) + V((0, 0.035 * y, 0)) * k, (0.065 * k, 0.050 * k, 0.095 * k), "forearm_" + s, of("forearm_" + s), 0.020 * k, PLT, tris=360)
        pad(d, Hp.lerp(Kn, 0.45) + V((0.09, 0.02 * y, 0)) * k, (0.075 * k, 0.090 * k, 0.130 * k), "thigh_" + s, of("thigh_" + s), 0.024 * k, PLT, tris=460); pad(d, Kn + V((0.075, 0, 0.0)) * k, (0.055 * k, 0.065 * k, 0.062 * k), "shin_" + s, of("shin_" + s, "thigh_" + s), 0.032 * k, (0.075, 0.08, 0.085), tris=300); pad(d, Kn.lerp(An, 0.56) + V((0.07, 0, 0)) * k, (0.065 * k, 0.070 * k, 0.125 * k), "shin_" + s, of("shin_" + s), 0.026 * k, PLT, tris=420)
        for t in (0.30, 0.62): MU.strap(d, Hp.lerp(Kn, t), Kn - Hp, 0.024 * k, 0.006 * k, 18, 0.010 * k, of("thigh_" + s), dye=(0.07, 0.06, 0.055))
    belt(d, 1.00, 0.050, (0.075, 0.062, 0.052), pouches=((50, 0.045, (0.024, 0.036)), (78, 0.045, (0.024, 0.034)), (-50, 0.055, (0.024, 0.040)))); d.add(F.merge([block(P(0.178, 0.085, 1.405), (0.010 * k, 0.034 * k, 0.012 * k), None, 0.002)]), "hazard", "spine_03", way=(0, 1, 0), bar=0.018)
    # ---- the baton: a grip, a guard, a shaft of rings, two prongs that spark
    G, up, dn, bk = d.j["grip_r"]; w = (up * 0.93 + dn * 0.36).normalized(); prof = [(0.0155, -0.10), (0.018, -0.098), (0.018, 0.070), (0.030, 0.072), (0.030, 0.084), (0.0165, 0.086), (0.0165, 0.56), (0.0125, 0.562)]; d.add(F.lathe([(r * k, z * k) for r, z in prof], G, w, 12), "rubber", "hand_r", sharp=40); d.add(F.merge([F.lathe([(0.0195 * k, 0), (0.0205 * k, 0.002 * k), (0.0205 * k, 0.010 * k), (0.0195 * k, 0.012 * k)], G + w * z * k, w, 12) for z in (0.20, 0.30, 0.40, 0.50)] + [F.tube([G + (w * 0.555 + bk * 0.009 * s) * k, G + (w * 0.615 + bk * 0.013 * s) * k], 0.0040 * k, 6) for s in (1, -1)]), "steel", "hand_r", sharp=40, rust=0.15); d.add(F.merge([F.lathe([(0.0178 * k, 0), (0.0178 * k, 0.020 * k)], G + w * z * k, w, 12) for z in (0.345, 0.445, 0.525)]), "lamp", "hand_r", glow=(0.30, 0.62, 1.0, 0.75)); d.tip = G + w * 0.60 * k
    # ---- the shield, where the left hand holds it in the stance
    to, R = d.carried("hand_l"); c = d.shield; bm = bmesh.new(); nx, nz = 11, 13; vs = []; hw, hh, rr = 0.31 * k, 0.585 * k, 0.62 * k
    for i in range(nx):
        u = i / (nx - 1) * 2 - 1; col = []
        for j in range(nz): v = j / (nz - 1) * 2 - 1; corner = max(0, abs(v) - 0.86) / 0.14; ww = hw * (1 - 0.14 * corner ** 2); a = u * ww / rr; col.append(bm.verts.new(c + V((rr * (math.cos(a) - 1) - 0.010 * k * max(0, abs(v) - 0.8) / 0.2, rr * math.sin(a), hh * v))))
        vs.append(col)
    win = lambda i, j: 2 <= i <= nx - 4 and 9 <= j <= 10
    for g_, keep in (("plate", False), ("pane", True)):
        b2 = bmesh.new(); mp = {}
        for i in range(nx - 1):
            for j in range(nz - 1):
                if win(i, j) != keep: continue
                b2.faces.new([mp.setdefault(q, b2.verts.new(vs[q[0]][q[1]].co)) for q in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))])
        o = F.joined(b2, g_)
        if sum(p.normal.x for p in o.data.polygons) < 0: o.data.flip_normals()
        m = o.modifiers.new("s", "SOLIDIFY"); m.thickness = 0.010 * k; m.offset = 0; F.applied(o)
        for v_ in o.data.vertices: v_.co = to(v_.co)
        way = R @ V((0, 0.55, 0.83)); d.add(o, "glass" if keep else "rust", "hand_l", sharp=40, **(dict(glow=(0.5, 0.6, 0.65, 0.05)) if keep else dict(paint=(0.115, 0.135, 0.145), paint_share=0.30, size=0.5, dent=0.8)))
    bm.free(); fr = [];
    for z, l_ in ((0.075, 0.0), (0.275, 0.0)): fr.append(block(c + V((0.012, 0.0, 0)) * k + V((0, 0, (z - 0.10 + 0.32) * 0.0)), (0.001, 0.001, 0.001), None, 0))
    [bpy.data.objects.remove(o, do_unlink=True) for o in fr]; z0, z1 = -hh + 2 * hh * 9 / 12, -hh + 2 * hh * 11 / 12; y0 = lambda i: (i / (nx - 1) * 2 - 1) * hw; yl, yr = y0(2), y0(nx - 3)
    def on(y, z, out=0.010): a = y / rr; return c + V((rr * (math.cos(a) - 1) + out * k, rr * math.sin(a), z))
    rim = [F.tube([to(on(y, z)) for y in np.linspace(yl, yr, 7)], 0.009 * k, 6) for z in (z0, z1)] + [F.tube([to(on(y, z)) for z in (z0, z1)], 0.009 * k, 6) for y in (yl, yr)] + [F.tube([to(on(y, z, 0.006)) for z in np.linspace(-hh * 0.86, hh * 0.86, 5)], 0.010 * k, 6) for y in (-hw * 0.99, hw * 0.99)] + [F.bolt(to(on(y, z, 0.004)), R @ V((1, 0, 0)), 0.010 * k, 0.008 * k) for y in (-0.24 * k, -0.08 * k, 0.08 * k, 0.24 * k) for z in (-0.52 * k, -0.20 * k, 0.12 * k, 0.52 * k)]
    d.add(F.merge(rim), "steel", "hand_l", sharp=40, rust=0.5); bars = []
    for z in (-0.445, -0.03): b2 = bmesh.new(); q = [[b2.verts.new(to(on(y, z * k + dz * k, 0.0068))) for dz in (-0.045, 0.045)] for y in np.linspace(-0.285 * k, 0.285 * k, 9)]; [b2.faces.new((q[i][0], q[i + 1][0], q[i + 1][1], q[i][1])) for i in range(8)]; o = F.joined(b2, "bar"); n_ = R @ V((1, 0, 0)); [o.data.flip_normals() for _ in (0,) if sum(p.normal.dot(n_) for p in o.data.polygons) < 0]; bars.append(o)
    d.add(F.merge(bars), "hazard", "hand_l", way=tuple(R @ V((0, 0.72, 0.70))), bar=0.050 * k); Gl, upl, dnl, _ = d.j["grip_l"]; d.add(F.merge([F.tube([Gl - upl * 0.085 * k, Gl + upl * 0.085 * k], 0.013 * k, 8)] + [F.tube([Gl + upl * s * 0.085 * k, to(on(0.0, (0.02 + 0.09 * s) * k, -0.004))], 0.010 * k, 7) for s in (1, -1)]), "steel", "hand_l", sharp=45, rust=0.5)


# ================================================================================================ the chained giant
def chained():
    d = man("Chained", 1.44, 1.42, 0.010, hunch=0.13, curl_l=(46, 62, 50), curl_r=(46, 62, 50), wide=1.20, belly=0.03, torso="skin", arms="skin", fore="skin", hands="skin", boots="skin"); f = d.f; H = d.H; h = lambda x, y, z: H + V((x, y, z))
    for y in (1, -1): f.ell((0.0, 0.21 * y, 1.475), (0.092, 0.105, 0.088), "spine_03", 0.06); f.ell((-0.10, 0.10 * y, 1.40), (0.075, 0.105, 0.12), "spine_03", 0.05); f.ell((0.115, 0.095 * y, 1.345), (0.070, 0.105, 0.075), "spine_03", 0.035, rot=(12 * y, 18, 0))
    f.ell(h(-0.004, 0, 0.012), (0.098, 0.080, 0.098), "head", 0.03); f.cap(h(-0.01, 0, -0.03), h(0.05, 0, -0.085), 0.058, 0.036, "jaw", 0.03)
    # ---- the iron mask: a bucket of plate over the face, two slots, a grille
    f.ell(h(0.030, 0, 0.0), (0.094, 0.092, 0.110), "head", 0.008, mat="iron", fine=0.4); f.box(h(0.062, 0, -0.030), (0.055, 0.066, 0.075), "head", 0.02, mat="iron", round_=0.03, fine=0.4)
    for y in (1, -1): f.box(h(0.135, 0.036 * y, 0.022), (0.030, 0.023, 0.0085), "head", 0.004, mat="iron", op="cut", rot=(-10 * y, 0, 16 * y), round_=0.004, fine=1.0)
    for i in range(4): f.box(h(0.125, 0, -0.052 - 0.016 * i), (0.030, 0.034, 0.0042), "head", 0.002, mat="iron", op="cut", round_=0.002, fine=0.8)
    d.wear["suit"] = ("suit", dict(dye=(0.20, 0.185, 0.155), dust=1.0, blood=[(0.15, 0.1, 1.1, 0.16)])); d.flesh.update(base=(0.475, 0.395, 0.335), alt=(0.395, 0.355, 0.325), sores=0.55, vein=0.9, scabs=1.0); d = sized(d); k = d.K
    # ---- the chains' own bones: two lengths from each wrist
    for s, y in SIDES: W = d.h("hand_" + s); a = W + (d.j["arm_" + s][2] - d.j["arm_" + s][1]).normalized() * -0.03 * k; d.rig.bone("chain1_" + s, "hand_" + s, a + V((0, 0.0, -0.045 * k))); d.rig.bone("chain2_" + s, "hand_" + s, d.h("chain1_" + s) + V((0, 0, -0.34))); d.rig.bone("chain3_" + s, "hand_" + s, d.h("chain2_" + s) + V((0, 0, -0.34)))
    return d


def chained_parts(d):
    k = d.K; f = d.f; h = lambda x, y, z: d.H + V((x, y, z)) * k; legs = of("thigh", "shin", "pelvis")
    # ---- what is left of his trousers
    hem = lambda P: ragged(P, np.where(P[:, 1] > 0, 0.34, 0.52) * k, 0.07, 0.10); cut = lambda P: np.maximum(-hem(P), P[:, 2] - 1.02 * k + 0.02 * noise(P, 0.12, 9)); s = torn(d, 2200, 0.012, (0.19, 0.175, 0.145), lambda P: 0.020 + 0.008 * noise(P, (0.09, 0.09, 0.2), 6) + 0.012 * sstep(0.8, 0.45, P[:, 2]), cut, legs, "trousers", (-0.5, -0.55, 0.2), (0.5, 0.55, 1.6), hem=hem, dust=0.9); s.info["cut"] = cut
    # ---- the collar, thick, with its bolts and a ring; the mask's bands
    N0, N1 = d.N; c = N0.lerp(N1, 0.42); w = (N1 - N0).normalized(); r = 0.112 * k; col = [ring(c, w, r, 1, 30, squash=(0.036 * k, 0.012 * k))] + [F.bolt(c + (w.orthogonal().normalized() * math.cos(a) + w.cross(w.orthogonal().normalized()) * math.sin(a)) * (r + 0.011 * k), w.orthogonal().normalized() * math.cos(a) + w.cross(w.orthogonal().normalized()) * math.sin(a), 0.012 * k, 0.012 * k) for a in np.linspace(0, 2 * PI, 9)[:-1]]
    d.add(F.merge(col), "rust", "neck", sharp=35, size=0.35); fr = c + (V((1, 0, 0)) - w * w.x).normalized() * (r + 0.022 * k); d.add(ring(fr, V((0, 1, 0)), 0.026 * k, 0.0065 * k, 14, 6), "rust", "neck", size=0.3); only = lambda q: q["bone"] in ("head", "jaw"); band = [F.tube(F.loop(f, h(0, 0, z), n, 28, 0.004 * k, only, x)[0], 1, 4, squash=(0.012 * k, 0.004 * k), closed=True, side=[V(n)] * 28) for z, n, x in ((0.062, (0.05, 0, 1), (1, 0, 0)), (0.0, (0, 1, 0.0), (1, 0, 0)))]; d.add(F.merge(band + [F.bolt(V(f.snap(np.array(h(0.45, 0.052 * y, z)), V((-1, 0, 0)), only)), V((0.85, 0.5 * y, 0)), 0.008 * k, 0.008 * k) for y in (1, -1) for z in (0.075, -0.02, -0.09)]), "steel", "head", sharp=40, rust=0.8)
    # ---- chains over his breast and back, from the collar under the arms
    T = lambda q: q["bone"] in ("spine_01", "spine_02", "spine_03", "pelvis")
    for y in (1, -1): pts, _ = F.loop(f, V((0.0, 0.03 * y, 1.27)) * k, (0.10, 0.62 * y, 0.78), 40, 0.014 * k, T); d.add(links(pts + [pts[0]], 0.036 * k, 0.0125 * k, 0.0046 * k, 7, 4), "steel", "follow", rust=0.75)
    # ---- the manacles; the chains that hang from them; a turn of chain round each forearm
    for s, y in SIDES:
        S, E, W = d.j["arm_" + s]; ax = (W - E).normalized(); m = W - ax * 0.030 * k; d.add(F.merge([ring(m, ax, 0.060 * k, 1, 22, squash=(0.028 * k, 0.009 * k)), F.bolt(m + V((0, y, 0)) * 0.066 * k, V((0, y, 0)), 0.013 * k, 0.014 * k)]), "rust", "forearm_" + s, sharp=35, size=0.3)
        pts = [];  u = ax.orthogonal().normalized(); v = ax.cross(u)
        for i in range(31): t = i / 30; a = 2 * PI * 2.4 * t; o = E.lerp(W, 0.30 + 0.42 * t); q = f.snap(np.array(o + (u * math.cos(a) + v * math.sin(a)) * 0.35, F32), -(u * math.cos(a) + v * math.sin(a)), of("forearm_" + s)); pts.append(V(q) + (u * math.cos(a) + v * math.sin(a)) * 0.012 * k)
        d.add(links(pts, 0.036 * k, 0.0125 * k, 0.0046 * k, 7, 4), "steel", "forearm_" + s, rust=0.75)
        for i in (1, 2, 3):
            a = d.h(f"chain{i}_{s}"); L_ = 0.34 if i < 3 else 0.28; o = [links([a + V((0, 0, 0.012)), a + V((0, 0, -L_))], 0.036 * k, 0.0140 * k, 0.0054 * k, 8, 5)]
            if i == 3: o.append(F.tube([a + V((0, 0, -L_)), a + V((0, 0, -L_ - 0.05))], 0.010 * k, 6)); o.append(block(a + V((0, 0, -L_ - 0.115)), (0.050, 0.036, 0.075), None, 0.012))
            d.add(F.merge(o), "rust" if i == 3 else "steel", f"chain{i}_{s}", sharp=45, **(dict(size=0.3) if i == 3 else dict(rust=0.75)))
    eyes(d, [h(0.090, 0.034 * y, 0.022) for y in (1, -1)], "head", 0.019 * k, [(1, 0, -0.05)] * 2, iris=[(0.95, 0.62, 0.18)] * 2, glow=[0.8, 0.8], pupil=[7, 7])
    for i, (a, w_, L_, r_) in enumerate((((0.3, -0.10, 1.40), (0.1, 0.9, -0.8), 0.34, 0.010), ((0.3, 0.14, 1.26), (0, -1, -0.5), 0.30, 0.009), ((-0.3, 0.10, 1.40), (0, -0.7, -1), 0.40, 0.011), ((-0.3, -0.12, 1.42), (0, 0.7, -1), 0.36, 0.010), ((-0.3, 0.04, 1.30), (0, -0.5, -1), 0.30, 0.009), ((0.3, 0.02, 1.12), (0, 0.8, -0.3), 0.22, 0.009))): F.crawl(f, V(a) * k, w_, L_ * k, r_, r_ * 0.4, 300 + i, 0.03, 0.12, 0, only=T, out=d.scars)
    for i, (s, t, w_, L_) in enumerate((("l", 0.2, (0.3, 0.2, -1), 0.30), ("r", 0.2, (0.3, -0.2, -1), 0.30), ("l", 0.1, (0.0, 0.6, -1), 0.26), ("r", 0.1, (0.0, -0.6, -1), 0.26))): S, E, W = d.j["arm_" + s]; F.crawl(f, S.lerp(E, t) + V((0.12, 0, 0)), w_, L_ * k, 0.0085, 0.004, 100 + i, 0.035, 0.4, 0.16, out=d.veins); F.crawl(f, E.lerp(W, 0.1) + V((0.10, 0, 0)), W - E, 0.20 * k, 0.0080, 0.004, 120 + i, 0.03, 0.4, 0.16, out=d.veins)
    F.crawl(f, V((0.3, -0.16, 1.44)) * k, (0, 0.4, 1), 0.2, 0.007, 0.003, 140, 0.03, 0.4, 0.2, out=d.veins); F.crawl(f, V((0.3, 0.16, 1.44)) * k, (0, -0.4, 1), 0.2, 0.007, 0.003, 141, 0.03, 0.4, 0.2, out=d.veins)
    for s, y in SIDES: claws(d, [(V((dx + 0.020, d.j["foot_y_" + s] / k + (0.012 + dy * 1.42) * y, r2 * 1.42 + 0.010)) * k, V((1, 0, 0)), r2 * 1.42 * k * 0.6) for dx, dy, r2 in ((0.165, -0.030, 0.021), (0.168, -0.004, 0.016), (0.158, 0.018, 0.015), (0.142, 0.038, 0.014))], "foot_" + s, 0.020 * k, dye=(0.20, 0.165, 0.12), drop=0.3)


# ================================================================================================ the spore carrier
def spore():
    d = man("Spore", 1.0, 0.94, 0.011, hunch=0.06, curl_l=(12, 24, 28), curl_r=(12, 24, 28), torso="skin", arms="skin", fore="skin", hands="skin"); f = d.f; bald(d); H = d.H; h = lambda x, y, z: H + V((x, y, z)); d.sacs = []
    # ---- what grows out of him: a hump of it over the left shoulder and the back, sacs in it
    for c, r in (((-0.10, 0.12, 1.50), (0.10, 0.12, 0.09)), ((-0.13, 0.02, 1.36), (0.085, 0.13, 0.13)), ((-0.05, 0.20, 1.46), (0.085, 0.085, 0.075))): f.ell(c, r, "spine_03", 0.05, mat="moss")
    f.ell(h(-0.030, 0.030, 0.090), (0.075, 0.066, 0.050), "head", 0.03, mat="moss")
    for p, w, r, b in (((-0.20, 0.06, 1.44), (-1, 0.2, 0.35), 0.062, "spine_03"), ((-0.185, -0.045, 1.35), (-1, -0.3, 0.1), 0.050, "spine_03"), ((-0.17, 0.15, 1.36), (-0.8, 0.6, 0.1), 0.045, "spine_03"), ((-0.13, 0.17, 1.55), (-0.5, 0.4, 1), 0.046, "spine_03"), ((0.095, 0.105, 1.41), (1, 0.35, 0.25), 0.044, "spine_03"), ((0.125, 0.035, 1.20), (1, 0.15, 0.0), 0.052, "spine_02"), ((0.105, 0.105, 1.13), (0.9, 0.6, -0.1), 0.036, "spine_01"), ((-0.10, -0.10, 1.47), (-0.6, -0.6, 0.7), 0.034, "spine_03")): w = V(w).normalized(); d.sacs.append((V(p), r, w)); f.ell(V(p) - w * r * 0.4, r * 1.15, b, 0.035, mat="moss"); f.ell(V(p) + w * r * 0.22, r, b, 0.008, mat="sac", fine=0.4)
    p = h(0.030, 0.062, -0.075); d.sacs.append((p, 0.030, V((0.3, 1, 0)).normalized())); f.ell(p, 0.032, "neck", 0.012, mat="sac", fine=0.4)
    d.flesh.update(base=(0.40, 0.375, 0.300), alt=(0.335, 0.345, 0.270), sore=(0.36, 0.23, 0.17), veins=(0.66, 0.66, 0.55), veined=0.75, vein=0.55, sores=0.6, hands=(0.20, 0.19, 0.13)); d.wear["moss"] = ("fungus", dict(axis=(0, 0, 1), at=(-0.1, 0.05, 1.3), r=0.25, dye=(0.42, 0.40, 0.27))); d.wear["suit"] = ("suit", dict(dye=(0.185, 0.195, 0.150), dust=0.7)); n = len(d.sacs); d = sized(d); d.sacs = [(p * d.K, r * d.K, w) for p, r, w in d.sacs]; return d


def cap_of(at, axis, R, H, seed, thick=0.4, m=18, wav=0.10):
    """a fungus' cap: a dome, its rim turned under, its underside drawn up to the stalk"""
    g = np.random.default_rng(seed); w = V(axis).normalized(); u = w.orthogonal().normalized(); v = w.cross(u); bm = bmesh.new(); prof = [(0.0, 1.0), (0.38, 0.90), (0.70, 0.62), (0.92, 0.22), (1.0, -0.04), (0.92, -0.10), (0.55, 0.10), (0.20, 0.30)]; ph = g.uniform(0, 6.28, 3); rings = []
    for r, z in prof: rings.append([bm.verts.new(V(at) + (u * math.cos(t) + v * math.sin(t)) * R * r * (1 + wav * r * (math.sin(3 * t + ph[0]) + 0.6 * math.sin(5 * t + ph[1]))) + w * H * (z + 0.22 * r * r * math.sin(2 * t + ph[2]))) for t in np.linspace(0, 2 * PI, m + 1)[:-1]])
    for a, b in zip(rings, rings[1:]):
        for j in range(m): bm.faces.new((a[j], a[(j + 1) % m], b[(j + 1) % m], b[j]))
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bm.faces.new(rings[-1]) if all(x.is_valid for x in rings[-1]) else None; return F.joined(bm, "cap")


def shelf_of(d, at, look, R, bone, seed, up=(0, 0, 1)):
    """a bracket that grows out of the body: a cap sunk half in it"""
    part = bone.split("_")[0]; p = V(d.f.snap(np.array(V(at), F32), V(look), lambda q: q["bone"].split("_")[0] == part)); out = -V(look).normalized(); c = p + out * R * 0.18; ax = (V(up) + out * 0.25).normalized(); d.add(cap_of(c, ax, R, R * 0.34, seed, wav=0.12), "fungus", bone, axis=tuple(ax), at=tuple(c), r=R, gills=int(26 + 160 * R))


def spore_parts(d):
    k = d.K; d.muzzle = V((0.26, 0, 1.32)) * k; f = d.f; h = lambda x, y, z: d.H + V((x, y, z)) * k; g = np.random.default_rng(4); body = lambda q: q["bone"].split("_")[0] in ("spine", "pelvis", "neck", "head")
    # ---- the great cap out of his skull, a smaller beside it, stalks
    for at, ax, R, H, b, sd in ((h(-0.045, 0.036, 0.175), (-0.22, 0.20, 1), 0.165, 0.085, "head", 1), (h(0.030, -0.042, 0.140), (0.30, -0.45, 1), 0.070, 0.045, "head", 2), (h(-0.085, -0.055, 0.100), (-0.7, -0.6, 0.8), 0.058, 0.036, "head", 3)): w = V(ax).normalized(); foot = h(-0.02, 0.01, 0.06); d.add(cap_of(at, w, R * k, H * k, sd), "fungus", b, axis=tuple(w), at=tuple(at), r=R * k, gills=int(30 + 170 * R)); d.add(F.tube(F.curve([foot, foot.lerp(at, 0.5) + V((0.006, 0.004, 0)), at + w * 0.03 * k], 4), [0.034 * k * (R / 0.165) ** 0.5 * (1 - 0.25 * t) for t in np.linspace(0, 1, 9)], 9), "fungus", b, axis=(0, 0, 1), at=tuple(foot), r=0.5, dye=(0.55, 0.50, 0.38))
    for at, lk, R, b in (((-0.02, 0.5, 1.50), (0.1, -1, 0), 0.085, "upperarm_l"), ((-0.5, 0.10, 1.28), (1, 0, 0), 0.085, "spine_02"), ((-0.5, -0.02, 1.20), (1, 0.1, 0), 0.070, "spine_02"), ((-0.5, 0.05, 1.12), (1, 0, 0), 0.055, "spine_01"), ((0.1, 0.5, 1.22), (-0.2, -1, 0), 0.060, "spine_02"), ((0.05, 0.5, 1.13), (-0.1, -1, 0), 0.048, "spine_01"), ((0.4, 0.13, 0.72), (-1, 0, 0), 0.055, "thigh_l"), ((0.4, 0.09, 0.64), (-1, 0.1, 0), 0.042, "thigh_l"), ((-0.4, -0.11, 0.40), (1, 0, 0), 0.050, "shin_r")): shelf_of(d, V(at) * k, lk, R * k, b, int(g.integers(99)))
    S, E, W = d.j["arm_l"]
    for i in range(4): shelf_of(d, E.lerp(W, 0.1 + 0.22 * i) + V((-0.12, 0.18, 0.02)), (0.6, -0.9, 0), (0.050 - 0.007 * i) * k, "forearm_l", 20 + i)
    # ---- threads that hang from it; rags of his suit's top round the waist
    for i in range(16): a = g.uniform(-2.6, 2.6); p = f.snap(np.array(V((0.5 * math.cos(a), 0.5 * math.sin(a), g.uniform(1.06, 1.50))) * k, F32), -V((math.cos(a), math.sin(a), 0)), body); p = V(p); o = V((math.cos(a), math.sin(a), 0)); L_ = g.uniform(0.06, 0.16) * k; d.add(F.tube(F.curve([p - o * 0.006, p + o * 0.016 + V((0, 0, -0.2 * L_)), p + o * 0.018 + V((0, 0.01 * g.normal(), -L_))], 3), [0.0042 * (1 - 0.6 * t) for t in np.linspace(0, 1, 7)], 5), "tuft", "follow", dye=(0.62, 0.60, 0.48))
    hem = lambda P: ragged(P, 0.90 * k, 0.05, 0.08, 6); cut = lambda P: np.maximum(-hem(P), P[:, 2] - 1.055 * k - 0.05 * noise(P, 0.08, 9)); torn(d, 700, 0.009, (0.175, 0.185, 0.140), lambda P: 0.024 + 0.010 * noise(P, (0.05, 0.05, 0.12), 6), cut, lambda q: q["bone"] in ("pelvis", "spine_01"), "waist", (-0.3, -0.3, 0.8), (0.3, 0.3, 1.2), dust=0.2, folds=1.4); d.parts[-1].hold = "follow"
    eyes(d, [h(0.074, -0.029, 0.002)], "head", 0.0165 * k, [(1, -0.1, -0.05)], iris=[(0.62, 0.80, 0.30)], glow=[0.7], pupil=[6]); d.add(F.merge([F.tube(F.curve([h(0.062, 0.029, 0.004), h(0.098, 0.036 + 0.006 * i, 0.008 + 0.012 * i), h(0.112 + 0.012 * i, 0.042 + 0.016 * i, 0.036 + 0.012 * i)], 3), [0.006 * k, 0.005 * k, 0.0045 * k, 0.004 * k, 0.004 * k, 0.004 * k, 0.0038 * k], 6) for i in range(3)]), "fungus", "head", axis=(0, 0, 1), at=tuple(h(0.06, 0.03, 0)), r=0.2, dye=(0.55, 0.50, 0.38))
    for i in range(3): c = h(0.112 + 0.012 * i, 0.042 + 0.016 * i, 0.038 + 0.012 * i); w = V((0.6, 0.35, 0.8)).normalized(); d.add(cap_of(c, w, (0.018 + 0.003 * i) * k, 0.013 * k, 30 + i, m=11), "fungus", "head", axis=tuple(w), at=tuple(c), r=0.02 * k, gills=18)
    teeth(d, [(h(0.082 + 0.010 * math.cos(a), 0.019 * math.sin(a), -0.052), (0, 0, -1), 0.008 * k, 0.0035 * k, "head") for a in np.linspace(-1.3, 1.3, 6)] + [(h(0.080 + 0.010 * math.cos(a), 0.019 * math.sin(a), -0.066), (0, 0, 1), 0.008 * k, 0.0035 * k, "jaw") for a in np.linspace(-1.2, 1.2, 5)], (0.46, 0.40, 0.24), 0.008)
    for i in range(16): a = g.uniform(0, 2 * PI); q = V((0.5 * math.cos(a), 0.5 * math.sin(a), g.uniform(1.08, 1.48))) * k; F.crawl(f, V(f.snap(np.array(q, F32), -V((math.cos(a), math.sin(a), 0)), body)), (0, g.normal(), g.normal()), 0.30, 0.0042, 0.0012, 500 + i, 0.018, 0.6, 0.35, out=d.veins)
    for i, s in enumerate("lrlr"): S, E, W = d.j["arm_" + s]; F.crawl(f, (S if i < 2 else E).lerp(E if i < 2 else W, 0.2) + V((0.05, 0, 0)), (E - S) if i < 2 else (W - E), 0.24, 0.0045, 0.0015, 540 + i, 0.018, 0.5, 0.35, out=d.veins)
    for s, y in SIDES: claws(d, d.j["tips_" + s][:-1], "fingers_" + s, 0.024, dye=(0.20, 0.17, 0.10), drop=0.1); claws(d, d.j["tips_" + s][-1:], "hand_" + s, 0.02, dye=(0.20, 0.17, 0.10), drop=0.1)


# ================================================================================================ the blind crawler
def blind():
    d = Foe("Blind"); f = d.f; d.K = 1.0; d.wide = True; d.wear = {"mouth": ("rubber", dict(dye=(0.16, 0.045, 0.045)))}; d.sacs = []; d.gather = []; d.face_r = 0.20; B = "spine_01", "spine_02", "spine_03"
    f.ell((0.14, 0, 0.665), (0.20, 0.150, 0.135), "spine_03", 0.07, rot=(0, -6, 0)); f.ell((-0.04, 0, 0.665), (0.17, 0.118, 0.110), "spine_02", 0.08); f.ell((-0.20, 0, 0.665), (0.13, 0.085, 0.085), "spine_01", 0.08); f.ell((-0.36, 0, 0.665), (0.13, 0.115, 0.095), "pelvis", 0.06)
    sp = F.curve([(0.32, 0, 0.785), (0.16, 0, 0.808), (-0.04, 0, 0.785), (-0.22, 0, 0.750), (-0.38, 0, 0.762), (-0.48, 0, 0.700)], 5); ba = lambda x: "spine_03" if x > 0.06 else "spine_02" if x > -0.12 else "spine_01" if x > -0.28 else "pelvis"; f.chain(sp, [0.024] * len(sp), [ba(p[0]) for p in sp], k=0.04)
    for p in sp[::2]: f.ell(V(p) + V((0, 0, 0.013)), (0.017, 0.012, 0.024), ba(p[0]), 0.012, rot=(0, -20, 0))
    for y in (1, -1):
        s = "l" if y > 0 else "r"
        for i in range(8): x = 0.205 - 0.050 * i; w = 0.158 * math.sin(PI * (0.36 + 0.055 * i)); f.chain(F.curve([(x, 0.02 * y, 0.79), (x - 0.015, w * 0.75 * y, 0.755), (x - 0.01, w * 1.02 * y, 0.665), (x + 0.025, w * 0.85 * y, 0.590), (x + 0.06, w * 0.38 * y, 0.545 + 0.004 * i)], 3), [0.0100] * 13, ba(x), k=0.012)
        f.ell((0.13, 0.115 * y, 0.755), (0.085, 0.060, 0.035), "spine_03", 0.03, rot=(-24 * y, 0, 0)); f.ell((-0.35, 0.085 * y, 0.715), (0.075, 0.032, 0.045), "pelvis", 0.03)
        S, E, W = V((0.200, 0.175 * y, 0.690)), V((0.120, 0.400 * y, 0.440)), V((0.330, 0.400 * y, 0.098)); d.j["arm_" + s] = (S, E, W); f.ell(S, (0.060, 0.056, 0.058), "upperarm_" + s, 0.04); f.cap(S, E, 0.042, 0.029, "upperarm_" + s, 0.03); f.ell(S.lerp(E, 0.45) + V((0.018, 0, 0.010)), (0.031, 0.031, 0.105), "upperarm_" + s, 0.018, axis=E - S); f.ell(S.lerp(E, 0.45) + V((-0.018, 0, -0.012)), (0.031, 0.031, 0.105), "upperarm_" + s, 0.018, axis=E - S)
        f.ell(E, (0.035, 0.034, 0.037), "forearm_" + s, 0.015); f.cap(E, W, 0.030, 0.0205, "forearm_" + s, 0.02); a = (W - E).normalized(); q = a.cross(V((0, 0, 1))).normalized(); [f.ell(E.lerp(W, 0.26) + q * k_, (0.024, 0.024, 0.115), "forearm_" + s, 0.014, axis=W - E) for k_ in (0.018, -0.018)]
        # ---- a hand flat on the ground
        fw = V((1, 0.22 * y, 0)).normalized(); sd = V((-fw.y, fw.x, 0)); hb = "hand_" + s; f.cap(W, W + fw * 0.02 + V((0, 0, -0.045)), 0.022, 0.025, hb, 0.02); pm = W + fw * 0.066 + V((0, 0, -0.064)); e = f.ell(pm, (0.056, 0.042, 0.020), hb, 0.02); e["M"] = np.array(Matrix((fw, sd, V((0, 0, 1)))).transposed(), F32); tips = []
        for i, an in enumerate((-62 * y, -20, -4, 12, 30) if y > 0 else (62, 20, 4, -12, -30)): w = fw * math.cos(rad(an)) + sd * math.sin(rad(an)); L = (0.085, 0.120, 0.135, 0.125, 0.100)[i]; p = pm + w * 0.044 + V((0, 0, 0.003)); m1, m2, m3 = p + w * L * 0.42 + V((0, 0, 0.026)), p + w * L * 0.78 + V((0, 0, 0.004)), p + w * L + V((0, 0, -0.021)); f.chain([p, m1, m2, m3], [0.0135, 0.0120, 0.0110, 0.0080], hb, k=0.008, fine=0.35); f.ell(m1, 0.0145, hb, 0.007); tips.append((m3, (m3 - m2).normalized(), 0.008))
        d.j["tips_" + s] = tips; d.j["palm_" + s] = pm
        # ---- a leg folded frog-wise, on the ball of its foot
        H, Kn, An = V((-0.370, 0.100 * y, 0.660)), V((-0.100, 0.330 * y, 0.520)), V((-0.400, 0.290 * y, 0.235)); d.j[s] = (H, Kn, An); f.cap(H, Kn, 0.070, 0.044, "thigh_" + s, 0.04); f.ell(H.lerp(Kn, 0.42) + V((0, 0, 0.020)), (0.050, 0.048, 0.13), "thigh_" + s, 0.025, axis=Kn - H); f.ell(Kn + V((0.010, 0.006 * y, 0.008)), (0.042, 0.042, 0.042), "shin_" + s, 0.02); f.cap(Kn, An, 0.040, 0.025, "shin_" + s, 0.03); f.ell(Kn.lerp(An, 0.33) + V((0.012, 0, -0.024)), (0.036, 0.038, 0.095), "shin_" + s, 0.02, axis=An - Kn)
        ball = V((-0.285, 0.300 * y, 0.040)); d.j["ball_" + s] = ball; f.ell(An + V((-0.016, 0, 0.0)), (0.030, 0.027, 0.032), "foot_" + s, 0.02); f.cap(An, ball, 0.028, 0.026, "foot_" + s, 0.02); f.ell(ball + V((0.004, 0, -0.012)), (0.044, 0.044, 0.027), "foot_" + s, 0.02); tt = []
        for dy, L, r_ in ((-0.026, 0.095, 0.015), (-0.004, 0.100, 0.0125), (0.016, 0.092, 0.012), (0.034, 0.078, 0.0115)): p = ball + V((0.022, dy * y, -0.016)); e_ = p + V((L, dy * 0.5 * y, 0)); e_.z = r_ + 0.002; f.chain([p, p.lerp(e_, 0.5) + V((0, 0, 0.016)), e_], [r_ * 1.1, r_, r_ * 0.85], "foot_" + s, k=0.008, fine=0.35); tt.append((e_, V((1, 0, -0.35)).normalized(), r_ * 0.8))
        d.j["tips_f" + s] = tt
    # ---- the neck and the head: no eyes, ears like a bat's, a mouth too wide
    f.cap((0.27, 0, 0.700), (0.42, 0, 0.690), 0.072, 0.052, "neck", 0.05); H = V((0.525, 0, 0.690)); d.H = H; h = lambda x, y, z: H + V((x, y, z)); [f.chain([(0.24, 0.085 * y, 0.735), (0.36, 0.055 * y, 0.715), (0.47, 0.045 * y, 0.690)], [0.024, 0.018, 0.015], "neck", k=0.018) for y in (1, -1)]
    f.ell(h(-0.015, 0, 0.022), (0.105, 0.076, 0.078), "head", 0.03); f.ell(h(0.060, 0, -0.002), (0.062, 0.060, 0.058), "head", 0.028, fine=0.8); f.ell(h(0.095, 0, -0.024), (0.040, 0.048, 0.026), "head", 0.02, fine=0.9)
    for y in (1, -1):
        s = "l" if y > 0 else "r"; f.cap(h(0.090, 0.010 * y, 0.040), h(0.055, 0.052 * y, 0.036), 0.014, 0.013, "head", 0.014, fine=0.7); f.ell(h(0.096, 0.031 * y, 0.013), (0.020, 0.021, 0.015), "head", 0.016, op="cut", fine=0.8); f.ell(h(0.076, 0.031 * y, 0.012), (0.019, 0.019, 0.014), "head", 0.012, fine=0.8); f.cap(h(0.125, 0.007 * y, 0.000), h(0.118, 0.011 * y, -0.014), 0.0045, 0.006, "head", 0.004, op="cut", mat="mouth", fine=1.0)
        f.cap(h(-0.005, 0.062 * y, -0.030), h(0.040, 0.054 * y, -0.088), 0.018, 0.017, "jaw", 0.016, fine=0.5); f.cap(h(0.040, 0.054 * y, -0.088), h(0.112, 0.020 * y, -0.100), 0.017, 0.016, "jaw", 0.016, fine=0.7); ax = V((-0.55, 0.62 * y, 0.62)).normalized(); f.ell(h(-0.045, 0.108 * y, 0.066), (0.030, 0.010, 0.066), "ear_" + s, 0.012, axis=ax, fine=0.5); f.ell(h(-0.034, 0.116 * y, 0.070), (0.020, 0.009, 0.050), "ear_" + s, 0.007, axis=ax, op="cut", fine=0.5)
    f.ell(h(0.100, 0, -0.104), (0.032, 0.036, 0.018), "jaw", 0.018, fine=0.8); f.ell(h(0.052, 0, -0.098), (0.050, 0.046, 0.011), "jaw", 0.016); f.ell(h(0.072, 0, -0.058), (0.076, 0.056, 0.024), "head", 0.010, mat="mouth", op="cut", fine=1.0)
    d.bones([("root", None, (0, 0, 0)), ("pelvis", "root", (-0.37, 0, 0.680)), ("spine_01", "pelvis", (-0.28, 0, 0.690)), ("spine_02", "spine_01", (-0.12, 0, 0.695)), ("spine_03", "spine_02", (0.05, 0, 0.705)), ("neck", "spine_03", (0.26, 0, 0.705)), ("head", "neck", (0.450, 0, 0.690)), ("jaw", "head", (0.505, 0, 0.655)), ("ear_l", "head", (0.500, 0.070, 0.720)), ("ear_r", "head", (0.500, -0.070, 0.720))]
            + [(f"{n}_{s}", p if p == "spine_03" else f"{p}_{s}", d.j["arm_" + s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("upperarm", "spine_03"), ("forearm", "upperarm"), ("hand", "forearm")))]
            + [(f"{n}_{s}", p if p == "pelvis" else f"{p}_{s}", d.j[s][i]) for s, _ in SIDES for i, (n, p) in enumerate((("thigh", "pelvis"), ("shin", "thigh"), ("foot", "shin")))])
    d.flesh = dict(base=(0.60, 0.545, 0.495), alt=(0.50, 0.480, 0.475), sore=(0.52, 0.315, 0.285), veins=(0.36, 0.30, 0.44), veined=0.62, vein=0.75, sores=0.45, scabs=0.8, rough=0.50, hands=(0.20, 0.155, 0.14)); d.want = 1.12; d.N = (V((0.27, 0, 0.7)), V((0.42, 0, 0.69))); d = sized(d); d.gather = []; k = d.K; d.tint = [(h(0.095, 0, -0.06) * k, 0.075 * k, (0.34, 0.13, 0.125), 0.75), (d.H + V((0.10, 0.031, 0.013)) * k, 0.026 * k, (0.40, 0.25, 0.25), 0.55), (d.H + V((0.10, -0.031, 0.013)) * k, 0.026 * k, (0.40, 0.25, 0.25), 0.55), (d.H + V((-0.034, 0.120, 0.070)) * k, 0.05 * k, (0.46, 0.25, 0.23), 0.6), (d.H + V((-0.034, -0.120, 0.070)) * k, 0.05 * k, (0.46, 0.25, 0.23), 0.6)]; return d


def blind_parts(d):
    k = d.K; f = d.f; h = lambda x, y, z: d.H + V((x, y, z)) * k; T_ = []
    for i, a in enumerate(np.linspace(-78, 78, 13)): T_.append((h(0.062 + 0.064 * math.cos(rad(a)), 0.044 * math.sin(rad(a)), -0.040), (0.08 * math.cos(rad(a)), 0.05 * math.sin(rad(a)), -1), (0.013 + 0.009 * ((i * 5) % 4) / 3) * k, 0.0042 * k, "head"))
    for i, a in enumerate(np.linspace(-72, 72, 11)): T_.append((h(0.060 + 0.062 * math.cos(rad(a)), 0.043 * math.sin(rad(a)), -0.092), (0.10 * math.cos(rad(a)), 0.06 * math.sin(rad(a)), 1), (0.014 + 0.010 * ((i * 3) % 4) / 3) * k, 0.0043 * k, "jaw"))
    teeth(d, T_, (0.66, 0.58, 0.42), 0.012 * k); d.add(F.ico(h(0.062, 0, -0.084), 1.0, 2, (0.046 * k, 0.026 * k, 0.009 * k)), "flesh", "jaw")
    for s, y in SIDES: claws(d, d.j["tips_" + s], "hand_" + s, 0.030 * k, 1.0, drop=0.35); claws(d, d.j["tips_f" + s], "foot_" + s, 0.020 * k, 1.0, drop=0.3)
    # ---- a ring through one ear, a strip of a hospital gown tied at the hips, a broken band of steel on one ankle
    d.add(ring(h(-0.066, 0.132, 0.086), V((0.7, 0.7, 0.1)).normalized(), 0.013 * k, 0.0022 * k, 14), "steel", "ear_l", sharp=40, rust=0.5); only = lambda q: q["bone"] in ("pelvis", "spine_01")
    lo, hi = np.array((-0.62, -0.24, 0.40)) * k, np.array((-0.14, 0.24, 0.84)) * k; hem = lambda P: P[:, 2] - (0.52 + 0.06 * sstep(0.04, 0.12, np.abs(P[:, 1] / k))) * k + 0.05 * noise(P, 0.07, 4); cut = lambda P: np.maximum(np.maximum(-hem(P), P[:, 0] + 0.235 * k + 0.03 * noise(P, 0.06, 5)), -(P[:, 0] + 0.50 * k) + 0.03 * noise(P, 0.05, 8)); s_ = torn(d, 900, 0.008, (0.36, 0.40, 0.38), lambda P: 0.012 + 0.006 * noise(P, 0.05, 6), cut, only, "gown", lo, hi, dust=0.2); s_.hold = "follow"
    An = d.j["r"][2]; Kn = d.j["r"][1]; ax = (An - Kn).normalized(); d.add(ring(An - ax * 0.030 * k, ax, 0.034 * k, 1, 18, squash=(0.013 * k, 0.004 * k)), "steel", "shin_r", sharp=40, rust=0.7)
    for i, (a, w, L) in enumerate((((0.1, 0.15, 0.78), (1, 0.2, 0), 0.34), ((0.05, -0.15, 0.78), (1, -0.2, 0), 0.34), ((-0.1, 0.14, 0.72), (-1, 0, 0.2), 0.3), ((-0.1, -0.14, 0.70), (-1, 0, 0.1), 0.3), ((0.35, 0.07, 0.72), (1, 0, -0.1), 0.18), ((0.35, -0.07, 0.72), (1, 0, -0.1), 0.18))): F.crawl(f, V(a) * k, w, L, 0.0042, 0.0018, 20 + i, 0.02, 0.5, 0.25, out=d.veins)
    for i, y in enumerate((1, -1, 1, -1)): F.crawl(f, h(0.02 - 0.03 * (i // 2), 0.05 * y, 0.07), (0.8 if i < 2 else -0.4, 0.2 * y, 0.1), 0.13, 0.0034, 0.0014, 40 + i, 0.014, 0.5, 0.3, out=d.veins)
    for i, s in enumerate("lrlr"): S, E, W = d.j["arm_" + s]; F.crawl(f, (S if i < 2 else E).lerp(E if i < 2 else W, 0.2) + V((0.04, 0, 0.02)), (E - S) if i < 2 else (W - E), 0.28, 0.0045, 0.0022, 60 + i, 0.02, 0.4, 0.2, out=d.veins)
    for i, y in enumerate((1, -1)): F.crawl(f, h(0.09, 0.046 * y, 0.016), (0.1, -y, 0.0), 0.034 * k, 0.0032, 0.0022, 80 + i, 0.008, 0.05, 0, out=d.scars)          # (where its eyes were closed over)
    for i, (a, w, L) in enumerate((((0.1, 0.2, 0.75), (-0.5, 0.1, -1), 0.16), ((0.05, 0.2, 0.76), (-0.5, 0.1, -1), 0.15), ((-0.2, -0.2, 0.72), (0.5, 0, -1), 0.14))): F.crawl(f, V(a) * k, w, L, 0.0050, 0.002, 90 + i, 0.016, 0.1, 0, out=d.scars)


# ================================================================================================ the sentry
def sentry():
    d = Foe("Sentry"); f = d.f; d.K = 1.0; d.hard = True; d.machine = sentry_pose; d.wear = {"case": ("rust", dict(paint=(0.115, 0.130, 0.110), paint_share=0.32, size=0.35, dent=0.3, bump=0.7)), "steel": ("steel", dict(rust=0.4))}; d.sacs = []; d.gather = []; d.flesh = {}; d.face_r = 0.30
    # ---- the hub, the swivel's drum, the gun's case (the soft-cornered things; the rest is hard parts)
    f.box((0, 0, 0.700), (0.095, 0.095, 0.045), "tripod", 0.004, round_=0.030, mat="case"); f.cap((0, 0, 0.74), (0, 0, 0.80), 0.075, 0.075, "swivel", 0.004, mat="steel"); f.box((0.0, 0, 0.845), (0.105, 0.135, 0.030), "swivel", 0.006, round_=0.014, mat="case")
    f.box((-0.030, 0, 1.090), (0.260, 0.095, 0.085), "gun", 0.004, round_=0.026, mat="case"); f.box((0.225, 0, 1.088), (0.050, 0.075, 0.062), "gun", 0.012, round_=0.018, mat="case"); f.box((-0.300, 0, 1.100), (0.050, 0.070, 0.060), "gun", 0.012, round_=0.016, mat="case"); d.H = V((0.05, 0, 1.12))
    d.bones([("root", None, (0, 0, 0)), ("tripod", "root", (0, 0, 0.0)), ("swivel", "root", (0, 0, 0.76)), ("gun", "swivel", (0, 0, 1.090)), ("barrels", "gun", (0.27, 0, 1.090)), ("lid", "gun", (-0.10, 0, 1.175))]); return d


def sentry_parts(d):
    A = [rad(a) for a in (0, 120, 240)]; legs, feet, rub = [], [], []
    for a in A:
        o = V((math.cos(a), math.sin(a), 0)); sd = V((-o.y, o.x, 0)); hip = o * 0.075 + V((0, 0, 0.700)); knee = o * 0.36 + V((0, 0, 0.44)); foot = o * 0.62 + V((0, 0, 0.055)); M = lambda p, q: Matrix(((q - p).normalized(), sd, (q - p).normalized().cross(sd))).transposed()
        legs += [block(hip.lerp(knee, 0.48), ((knee - hip).length / 2 + 0.02, 0.030, 0.022), M(hip, knee), 0.006), block(knee.lerp(foot, 0.50), ((foot - knee).length / 2 + 0.01, 0.021, 0.016), M(knee, foot), 0.004)]
        feet += [F.lathe([(0.0, 0), (0.030, 0.002), (0.030, 0.030), (0.0, 0.032)], hip - sd * 0.045 + V((0, 0, 0)), sd, 12), F.tube([hip - sd * 0.045, hip + sd * 0.045], 0.024, 12), F.tube([knee - sd * 0.040, knee + sd * 0.040], 0.028, 12), F.tube([V((0, 0, 0.36)) + o * 0.03, hip.lerp(knee, 0.72)], 0.010, 7), F.tube([hip.lerp(knee, 0.30) + V((0, 0, -0.035)), knee.lerp(foot, 0.35) + V((0, 0, -0.020))], 0.012, 8), F.lathe([(0.018, 0.0), (0.075, 0.004), (0.080, 0.012), (0.078, 0.030), (0.030, 0.042), (0.022, 0.060)], o * 0.62, V((0, 0, 1)), 16)] + [F.bolt(o * 0.62 + (o * math.cos(t) + sd * math.sin(t)) * 0.056 + V((0, 0, 0.032)), (0, 0, 1), 0.008, 0.008) for t in (0.8, 2.4, 3.9, 5.5)]
    legs.append(block((0, 0, 0.36), (0.050, 0.050, 0.030), None, 0.008)); d.add(F.merge(legs), "rust", "tripod", sharp=35, paint=(0.100, 0.115, 0.100), paint_share=0.25, size=0.35, dent=0.3); d.add(F.merge(feet + [F.tube([(0, 0, 0.34), (0, 0, 0.68)], 0.020, 10)]), "steel", "tripod", sharp=40, rust=0.55)
    d.add(F.merge([block((0.0, 0.0, 0.30), (0.075, 0.105, 0.055), None, 0.008), block((0.0, 0.0, 0.362), (0.080, 0.110, 0.012), None, 0.004)]), "rust", "tripod", sharp=35, paint=(0.27, 0.19, 0.06), paint_share=0.30, size=0.3)          # (its battery, slung under the hub)
    d.add(F.merge([F.tube(F.curve([(0.06, 0.09, 0.32), (0.10, 0.14, 0.40), (0.07, 0.11, 0.60), (0.03, 0.095, 0.70)], 4), 0.0095, 6), F.tube(F.curve([(-0.06, 0.09, 0.32), (-0.11, 0.13, 0.42), (-0.05, 0.12, 0.62), (-0.03, 0.095, 0.70)], 4), 0.0075, 6)]), "rubber", "tripod")
    # ---- the yoke, its bolts, a cable up to the gun
    d.add(F.merge([block((0.0, 0.122 * y, 0.975), (0.055, 0.011, 0.135), None, 0.004) for y in (1, -1)]), "rust", "swivel", sharp=35, paint=(0.115, 0.130, 0.110), paint_share=0.30, size=0.3); d.add(F.merge([F.lathe([(0.045, 0), (0.045, 0.016), (0.030, 0.022), (0.022, 0.032), (0.0, 0.033)], (0, 0.132 * y, 1.090), (0, y, 0), 16) for y in (1, -1)] + [F.bolt((dx, 0.133 * y, z), (0, y, 0), 0.0075, 0.008) for y in (1, -1) for dx in (-0.035, 0.035) for z in (0.88, 0.95)] + [ring((0, 0, 0.812), (0, 0, 1), 0.082, 0.007, 22, 6)]), "steel", "swivel", sharp=40, rust=0.45); d.add(F.tube(F.curve([(-0.09, -0.06, 0.86), (-0.17, -0.07, 0.90), (-0.20, -0.05, 0.99), (-0.17, -0.03, 1.02)], 4), 0.011, 7), "rubber", "swivel")
    # ---- the gun: hazard bars, plates, a drum and its belt, the eye
    d.add(F.merge([block((-0.03, 0.0965 * y, 1.055), (0.20, 0.003, 0.022), None, 0) for y in (1, -1)]), "hazard", "gun", way=(0.7, 0, 0.7), bar=0.042); d.add(F.merge([block((-0.10, 0, 1.180), (0.155, 0.082, 0.010), None, 0.004), block((-0.24, 0, 1.196), (0.016, 0.030, 0.008), None, 0.003)]), "rust", "lid", sharp=35, paint=(0.095, 0.108, 0.092), paint_share=0.25, size=0.3)
    dr = (-0.04, -0.105, 1.035); d.add(F.merge([F.lathe([(0.03, 0), (0.118, 0.002), (0.124, 0.010), (0.124, 0.120), (0.118, 0.128), (0.03, 0.130)], dr, (0, -1, 0), 24)] + [F.tube([(-0.04 + 0.085 * math.cos(t), -0.234, 1.035 + 0.085 * math.sin(t)), (-0.04 + 0.085 * math.cos(t), -0.240, 1.035 + 0.085 * math.sin(t))], 0.012, 8) for t in np.linspace(0, 2 * PI, 7)[:-1]]), "rust", "gun", sharp=35, paint=(0.145, 0.150, 0.105), paint_share=0.25, size=0.3); d.add(F.merge([F.tube([(0.080 + 0.020 * i * 0.8, -0.112, 1.120 + 0.010 * math.sin(i)), (0.080 + 0.020 * i * 0.8, -0.158, 1.120 + 0.010 * math.sin(i))], 0.0075, 6) for i in range(7)]), "steel", "gun", rust=0.1, dye=(0.42, 0.30, 0.12))
    e = V((0.140, 0.0, 1.235)); d.add(F.merge([block(e + V((-0.045, 0, 0)), (0.060, 0.048, 0.044), None, 0.010), block((0.09, 0, 1.180), (0.028, 0.026, 0.018), None, 0.004), F.lathe([(0.030, -0.01), (0.040, 0.0), (0.042, 0.032), (0.032, 0.034), (0.030, 0.012)], e + V((0.010, 0, 0)), (1, 0, 0), 18), F.lathe([(0.012, 0), (0.016, 0.002), (0.016, 0.022), (0.012, 0.023)], e + V((0.010, 0.0, 0.058)), (1, 0, 0), 10)]), "steel", "gun", sharp=35, rust=0.3, dye=(0.14, 0.145, 0.145)); d.add(F.ico(e + V((0.024, 0, 0)), 1.0, 2, (0.012, 0.030, 0.030)), "glass", "gun", glow=(1.0, 0.09, 0.04, 1.0), at=tuple(e + V((0.036, 0, 0))), r=0.036); d.add(F.ico(e + V((0.032, 0, 0.058)), 0.011, 1), "lamp", "gun", glow=(1.0, 0.25, 0.05, 0.8))
    # ---- the barrels: two, in jackets pierced with slots, a brake on each
    st = []
    for y in (0.034, -0.034):
        a = V((0.262, y, 1.090)); st += [F.lathe([(0.020, 0), (0.027, 0.002), (0.027, 0.030), (0.0225, 0.034), (0.0225, 0.300), (0.0275, 0.302), (0.0275, 0.318), (0.0135, 0.320), (0.0135, 0.395), (0.0215, 0.397), (0.0215, 0.475), (0.0105, 0.476), (0.0105, 0.430)], a, (1, 0, 0), 14)]
        for i in range(6):
            for t in (0.0, 1.05, 2.09): st.append(block(a + V((0.060 + 0.042 * i, 0, 0)), (0.013, 0.0245, 0.0045), Matrix.Rotation(t + 0.5 * (i % 2), 3, "X"), 0.002))
    d.add(F.merge(st), "steel", "barrels", sharp=40, rust=0.30, dye=(0.115, 0.115, 0.12)); d.add(F.merge([block((0.45, 0, 1.090), (0.012, 0.066, 0.034), None, 0.004)]), "rust", "barrels", sharp=35, paint=(0.10, 0.11, 0.10), size=0.3); d.muzzle = V((0.745, 0, 1.090))


def sentry_pose(d, q, lift, dz):
    """its values: yaw (its swivel's), tilt (its gun's, over 0 down), rec (its barrels back, m), lid (its cover open), sag (the whole head let down, m), lean (the swivel broken over)"""
    g = lambda k: float(np.ravel(q.get(k, 0))[0]); r = d.rig; h = r.head; p = R31.Pose(r); p.rot("root"); p.rot("tripod", R31.rx(rad(g("rock"))) ); p.world("swivel", R31.rz(rad(g("yaw"))) @ R31.rx(rad(g("lean"))), h["swivel"] + V((0, 0, -g("sag")))); p.rot("gun", R31.ry(rad(g("tilt")))); p.rot("barrels", None, off=V((-g("rec"), 0, 0))); p.rot("lid", R31.ry(rad(-g("lid")))); p.err = {"x": 0.0}; return p


# ================================================================================================ the spider drone
LEGS6 = (("f", 0.20, 0.135, 42), ("m", 0.00, 0.165, 90), ("b", -0.20, 0.135, 138))


def spider():
    d = Foe("Spider"); f = d.f; d.K = 1.0; d.hard = True; d.wide = True; d.wear = {"case": ("rust", dict(paint=(0.150, 0.160, 0.165), paint_share=0.30, size=0.35, dent=0.4, bump=0.7)), "case2": ("rust", dict(paint=(0.46, 0.30, 0.05), paint_share=0.22, size=0.3)), "steel": ("steel", dict(rust=0.4))}; d.sacs = []; d.gather = []; d.flesh = {}; d.face_r = 0.22
    f.box((0.0, 0, 0.475), (0.265, 0.165, 0.060), "pelvis", 0.03, round_=0.055, mat="case"); f.ell((-0.075, 0, 0.525), (0.215, 0.160, 0.100), "pelvis", 0.02, mat="case"); f.ell((-0.215, 0, 0.505), (0.110, 0.125, 0.095), "pelvis", 0.03, mat="case2"); f.box((0.0, 0, 0.412), (0.190, 0.105, 0.030), "pelvis", 0.02, round_=0.020, mat="steel"); f.ell((0.285, 0, 0.485), (0.095, 0.110, 0.078), "head", 0.01, mat="case"); f.ell((0.315, 0, 0.440), (0.060, 0.075, 0.045), "head", 0.02, mat="steel"); d.H = V((0.31, 0, 0.485))
    B = [("root", None, (0, 0, 0)), ("pelvis", "root", (0, 0, 0.465)), ("head", "pelvis", (0.225, 0, 0.480)), ("jaw", "head", (0.300, 0, 0.430))]
    for y in (1, -1):
        for n, x, sy, a in LEGS6:
            s = n + ("l" if y > 0 else "r"); o = V((math.cos(rad(a)), math.sin(rad(a)) * y, 0)); S = V((x, sy * y, 0.455)); E = S + o * 0.265 + V((0, 0, 0.190)); W = S + o * 0.475 + V((0, 0, -0.300)); d.j[s] = (S, E, W, o); f.ell(S, (0.052, 0.052, 0.048), "thigh_" + s, 0.006, mat="steel"); f.cap(S.lerp(E, 0.10), E, 0.036, 0.030, "thigh_" + s, 0.01, mat="case"); f.ell(E, 0.043, "shin_" + s, 0.006, mat="steel"); f.cap(E.lerp(W, 0.12), E.lerp(W, 0.55), 0.033, 0.024, "shin_" + s, 0.01, mat="case"); B += [("thigh_" + s, "pelvis", S), ("shin_" + s, "thigh_" + s, E), ("foot_" + s, "shin_" + s, W)]
    d.bones(B); return d


def spider_parts(d):
    for y in (1, -1):
        for n, *_ in LEGS6:
            s = n + ("l" if y > 0 else "r"); S, E, W, o = d.j[s]; sd = V((-o.y, o.x, 0)); w = (W - E).normalized(); tip = W + V((0, 0, -W.z)) + o * 0.030
            d.add(F.merge([F.tube([S - sd * 0.050, S + sd * 0.050], 0.022, 10), F.tube([S.lerp(E, 0.22) + V((0, 0, 0.045)), S.lerp(E, 0.92) + V((0, 0, 0.050))], [0.013, 0.013], 8), F.tube([S.lerp(E, 0.50) + V((0, 0, 0.048)), S.lerp(E, 0.94) + V((0, 0, 0.050))], 0.019, 8)]), "steel", "thigh_" + s, sharp=40, rust=0.35); d.add(F.merge([F.tube([E - sd * 0.046, E + sd * 0.046], 0.024, 12), F.lathe([(0.020, 0), (0.026, 0.004), (0.026, 0.024), (0.017, 0.028), (0.017, 0.45 * (W - E).length - 0.004), (0.013, 0.45 * (W - E).length)], E.lerp(W, 0.55), w, 10)]), "steel", "shin_" + s, sharp=40, rust=0.35); d.add(F.merge([F.tube([W - w * 0.02, W, tip + V((0, 0, 0.075)), tip + V((0, 0, 0.0))], [0.016, 0.024, 0.020, 0.0035], 8), block(W, (0.022, 0.028, 0.022), None, 0.005)]), "steel", "foot_" + s, sharp=45, rust=0.25, dye=(0.24, 0.24, 0.25)); d.j["tip_" + s] = tip
    # ---- the head: one great eye and five small, two blades under it, an aerial
    def on(y, z): x = 0.095 * math.sqrt(1 - (y / 0.110) ** 2 - (z / 0.078) ** 2); return V((0.285 + x, y, 0.485 + z)), V((x / 0.095 ** 2, y / 0.110 ** 2, z / 0.078 ** 2)).normalized()          # (on its face, and that place's way out)
    ey = [(*on(0, 0.016), 0.032, 1.0)] + [(*on(y, z), 0.0125, 0.85) for y, z in ((0.052, 0.030), (-0.052, 0.030), (0.058, -0.010), (-0.058, -0.010), (0.0, 0.061))]
    for p, w, r, k in ey: w = w.normalized(); d.add(F.lathe([(r * 0.9, -0.02), (r * 1.25, -0.004), (r * 1.25, 0.010), (r * 0.98, 0.012), (r * 0.95, 0.002)], p, w, 16 if r > 0.02 else 10), "steel", "head", sharp=35, rust=0.25, dye=(0.12, 0.12, 0.125)); d.add(F.ico(p + w * 0.002, 1.0, 2 if r > 0.02 else 1, (r * 0.96, r * 0.96, r * 0.42), axis=w), "glass", "head", glow=(1.0, 0.16, 0.05, k), at=tuple(p + w * r * 0.4), r=r * 1.1)
    bl = []
    for y in (1, -1): a = V((0.330, 0.050 * y, 0.425)); pts = [a, a + V((0.075, 0.032 * y, -0.030)), a + V((0.150, 0.026 * y, -0.075)), a + V((0.215, -0.012 * y, -0.135))]; bl.append(F.tube(F.curve(pts, 4), [1.0, 1.0, 1.05, 1.05, 1.0, 0.95, 0.9, 0.82, 0.72, 0.60, 0.42, 0.22, 0.03], 4, squash=(0.026, 0.0055), side=V((0.35, 0, 0.9)))); bl.append(F.tube([a + V((-0.03, -0.004 * y, 0.01)), a + V((0.012, 0.006 * y, -0.004))], 0.017, 10))
    d.add(F.merge(bl), "steel", "jaw", sharp=40, rust=0.15, dye=(0.36, 0.36, 0.365)); d.blade = V((0.545, 0, 0.29))
    # ---- on the back: vents, a hazard band, a tank, wires, the aerial; under: a coil that glows
    d.add(F.merge([block((-0.06 + 0.045 * i, 0, 0.628 - 0.0045 * i * i), (0.012, 0.070, 0.012), Matrix.Rotation(rad(-24), 3, "Y"), 0.003) for i in range(4)] + [F.bolt((x, 0.145 * y, 0.532), (0, y * 0.5, 0.8), 0.009, 0.009) for y in (1, -1) for x in (-0.12, 0.0, 0.12, 0.20)]), "steel", "pelvis", sharp=40, rust=0.5); d.add(F.lathe([(0.0, 0), (0.030, 0.008), (0.040, 0.022), (0.040, 0.150), (0.030, 0.166), (0.0, 0.172)], (-0.235, -0.086, 0.585), (0, 1, 0), 14), "rust", "pelvis", sharp=45, paint=(0.33, 0.05, 0.035), paint_share=0.3, size=0.25)
    d.add(F.merge([F.tube(F.curve([(-0.20, 0.06, 0.600), (-0.12, 0.10, 0.625), (0.02, 0.09, 0.600), (0.16, 0.055, 0.548), (0.235, 0.04, 0.530)], 4), 0.0075, 6), F.tube(F.curve([(-0.20, -0.02, 0.610), (-0.08, -0.095, 0.625), (0.08, -0.085, 0.585), (0.225, -0.045, 0.532)], 4), 0.0065, 6)]), "rubber", "follow"); d.add(F.merge([F.tube([(-0.255, 0.075, 0.57), (-0.325, 0.082, 0.645), (-0.480, 0.090, 0.690)], [0.0060, 0.0040, 0.0020], 6), F.lathe([(0.012, 0), (0.012, 0.03), (0.007, 0.034)], (-0.252, 0.075, 0.555), (-0.2, 0, 1), 8)]), "steel", "pelvis", rust=0.2); d.add(F.ico((-0.482, 0.090, 0.691), 0.0085, 1), "lamp", "pelvis", glow=(1.0, 0.25, 0.05, 0.9)); d.add(F.merge([ring((0.02, 0, 0.383), (0, 0, 1), 0.062, 0.0085, 18, 6), ring((0.02, 0, 0.366), (0, 0, 1), 0.044, 0.0070, 16, 6)]), "lamp", "pelvis", glow=(0.28, 0.60, 1.0, 0.65))


MU.MAKE = {"Dweller": dweller, "Nailer": nailer, "Warden": warden, "Chained": chained, "Blind": blind, "Spore": spore, "Sentry": sentry, "Spider": spider}
MU.PARTS = {"Dweller": dweller_parts, "Nailer": nailer_parts, "Warden": warden_parts, "Chained": chained_parts, "Blind": blind_parts, "Spore": spore_parts, "Sentry": sentry_parts, "Spider": spider_parts}
MU.SKIN = {n: (dress_h, dress_look) for n in KINDS}
MU.BODY = {"Dweller": (11000, 0.0075), "Nailer": (10500, 0.0075), "Warden": (9000, 0.0085), "Chained": (11500, 0.011), "Blind": (13000, 0.0058), "Spore": (11500, 0.0072), "Sentry": (2600, 0.0065), "Spider": (5200, 0.0060)}
MU.HIDE = {"Chained": 1}          # (nothing taken away under his trousers: what was left at the torn hem had the shin's weight alone and stood up through the cloth at a bent knee)
MU.SPREAD = {"Dweller": 0.065, "Nailer": 0.065, "Warden": 0.070, "Chained": 0.10, "Blind": 0.050, "Spore": 0.060, "Sentry": 0.004, "Spider": 0.004}
MU.VIEW = {"Dweller": (0.98, 5.6, 1.7), "Nailer": (0.96, 5.6, 1.7), "Warden": (1.05, 6.2, 1.9), "Chained": (1.32, 8.0, 2.3), "Blind": (0.48, 4.4, 0.8), "Spore": (1.00, 5.8, 1.7), "Sentry": (0.72, 4.8, 1.1), "Spider": (0.42, 4.4, 0.5)}


# ================================================================================================ how they stand and move
STAND = {"pel": (-0.01, 0, -0.030), "pelr": (0, 2, 0), "sp": (0, 5, 0), "nk": (0, -3, 0), "hd": (0, -2, 0), "ll.w": (0.10, 0.03, 0), "lr.w": (-0.10, -0.03, 0), "ll.r": (0, 0, 10), "lr.r": (0, 0, -16), "jaw": 0, "fing": 0}
STANCE = {
    "Dweller": dict(STAND, **{"pelr": (0, 4, -8), "sp": (0, 9, -6), "nk": (0, -6, 9), "hd": (0, -6, 4), "al.b": (0.34, 0.30, -0.72), "ar.b": (0.42, -0.34, -0.52), "al.r": (0, 0, 0), "ar.r": (0, 0, 0)}),
    "Nailer": dict(STAND, **{"pelr": (0, 2, -16), "sp": (0, 6, -14), "nk": (0, -5, 18), "hd": (0, -5, 10), "al.b": (0.50, 0.0, -0.50), "ar.b": (0.26, -0.04, -0.58), "ar.r": (0, 0, 0), "ar.p": (-0.8, -0.6, 0.0), "al.p": (0, 0.8, -0.9), "hk": 1, "hw": (0.90, 0.30, -0.32), "hu": (0, 0, 1)}),
    "Warden": dict(STAND, **{"pel": (-0.01, 0, -0.050), "pelr": (0, 2, -14), "sp": (0, 4, -10), "nk": (0, -2, 12), "hd": (0, -3, 10), "al.b": (0.60, -0.04, -0.52), "ar.b": (0.22, -0.42, -0.60), "ar.r": (0, 0, 0), "al.p": (0, 1.0, -0.3), "al.r": (0, 0, 0), "sk": 0, "sn": (1, 0, 0), "su": (0, 0, 1)}),
    "Chained": dict(STAND, **{"pel": (-0.02, 0, -0.06), "pelr": (0, 5, 0), "sp": (0, 12, 0), "nk": (0, -10, 0), "hd": (0, -8, 0), "al.b": (0.22, 0.42, -0.80), "ar.b": (0.22, -0.42, -0.80), "ll.w": (0.13, 0.05, 0.018), "lr.w": (-0.13, -0.05, 0.018), "cl": (0, 0, -1), "cr": (0, 0, -1), "cl2": (0, 0, -1), "cr2": (0, 0, -1)}),
    "Spore": dict(STAND, **{"pel": (-0.01, 0.02, -0.035), "pelr": (3, 4, 6), "sp": (-7, 14, 4), "nk": (6, -4, -4), "hd": (10, -6, -6), "al.b": (0.30, 0.26, -0.80), "ar.b": (0.36, -0.22, -0.74), "jaw": 6, "fing": 4}),
    "Blind": {"pel": (0, 0, -0.05), "pelr": (0, 2, 0), "sp": (0, 0, 0), "nk": (0, -4, 0), "hd": (0, -2, 0), "jaw": 5, "ear": 0, "al.w": (0.04, 0.0, 0), "ar.w": (-0.07, 0.0, 0), "ll.w": (-0.04, 0.0, 0), "lr.w": (0.05, 0.0, 0)},
    "Sentry": {"yaw": 0, "tilt": 0, "rec": 0, "lid": 0, "sag": 0, "lean": 0, "rock": 0}, "Spider": {"pel": (0, 0, -0.04), "pelr": (0, 0, 0), "sp": (0, 0, 0), "nk": (0, 0, 0), "hd": (0, 0, 0), "jaw": 4}}


def limbs_of(d):
    h = d.h; k = d.K
    if d.name == "Blind": return [C.Limb("a" + s, "upperarm_" + s, "forearm_" + s, "hand_" + s, V((d.j["palm_" + s].x, d.j["palm_" + s].y, 0.010))) for s, _ in SIDES] + [C.Limb("l" + s, "thigh_" + s, "shin_" + s, "foot_" + s, V((d.j["ball_" + s].x + 0.02, d.j["ball_" + s].y, 0.010))) for s, _ in SIDES]
    if d.name == "Spider": return [C.Limb(n + s, "thigh_" + n + s, "shin_" + n + s, "foot_" + n + s, V((d.j["tip_" + n + s].x, d.j["tip_" + n + s].y, 0.0)) if "tip_" + n + s in d.j else V((0, 0, 0))) for n, *_ in LEGS6 for s, _ in SIDES]
    if d.name == "Sentry": return []
    return [C.Limb("a" + s, "upperarm_" + s, "forearm_" + s, "hand_" + s, h("hand_" + s), True) for s, _ in SIDES] + [C.Limb("l" + s, "thigh_" + s, "shin_" + s, "foot_" + s, (h("foot_" + s).x + 0.146 * k, h("foot_" + s).y + 0.012 * y * k, 0.0)) for s, y in SIDES]


SPINE = [("spine_01", 0.30), ("spine_02", 0.35), ("spine_03", 0.35)]


def prep(d):
    """what a pose needs before there is a mesh (foeclips32's setup less its skinning): the things in the hands are placed by the stance"""
    r = d.rig; h = r.head; d.limbs = limbs_of(d); d.spine_share = [s for s in SPINE if s[0] in d.rig.head]; d.soft = []; d.soft_rules = []; d.base = STANCE[d.name]
    for L in d.limbs: a, b, c = h[L.up], h[L.lo], h[L.end]; L.l1, L.l2 = (b - a).length, (c - b).length; L.len = L.l1 + L.l2; u = (c - a).normalized(); q = b - a; q = q - u * q.dot(u); L.pole = q.normalized(); L.rel = (c - a) / L.len; L.side = u.cross(L.pole)

    def carried(bone):
        p = pose34(d, d.base); R = p.R[bone].transposed(); P0 = p.P[bone].copy(); H0 = h[bone].copy(); return (lambda x: H0 + R @ (V(x) - P0)), R
    d.carried = carried
    if d.name == "Warden": p = pose34(d, d.base); g = p.at("hand_l", d.j["grip_l"][0]); d.shield = V((max(g.x + 0.085, 0.42), 0.17, 1.03 * d.K * 0.90)); d.S = p.R["hand_l"].transposed(); F.log("the shield's middle", d.shield, "the hand's", g)


_pose = C.pose


def held(d):
    """the frame of what the right hand holds, as the arm hangs: its way, its side, its top"""
    if d.name == "Nailer": return gun_frame(d)[1]
    G, up, dn, bk = d.j["grip_r"]; x = (up * 0.93 + dn * 0.36 if d.name == "Warden" else up * 0.88 + dn * 0.48).normalized(); z = (bk - x * bk.dot(x)).normalized(); return Matrix((x, z.cross(x), z)).transposed()


def pose34(d, q, lift=None, dz=0.0):
    """foeclips32's pose, then what a kind's own things ask: a hand on a gun's fore grip, chains that hang; a machine without legs its own"""
    if getattr(d, "machine", None): return d.machine(d, q, lift, dz)
    p = _pose(d, q, lift, dz); hk = float(np.ravel(q.get("hk", 0))[0])
    if hk > 0:          # (what the right hand holds pointed at `hw`, a way of the world, its top toward `hu`)
        w = V(q["hw"]).normalized(); u = V(q.get("hu", (0, 0, 1))); u = u - w * u.dot(w); u = (u if u.length > 0.05 else V((1, 0, 0)) - w * w.x).normalized(); W = Matrix((w, u.cross(w), u)).transposed() @ held(d).transposed(); p.world("hand_r", p.R["hand_r"].to_quaternion().slerp(W.to_quaternion(), min(1.0, hk)).to_matrix()); p.rot("fingers_r")
    sk = float(np.ravel(q.get("sk", 0))[0])
    if sk > 0 and hasattr(d, "S"):          # (the shield's face turned to `sn`, its top toward `su`)
        n = V(q["sn"]).normalized(); u = V(q["su"]); u = (u - n * u.dot(n)).normalized(); W = Matrix((n, u.cross(n), u)).transposed() @ d.S.transposed(); p.world("hand_l", p.R["hand_l"].to_quaternion().slerp(W.to_quaternion(), min(1.0, sk)).to_matrix()); p.rot("fingers_l")
    if d.name == "Nailer":
        L, Lr = (next(L for L in d.limbs if L.key == key) for key in ("al", "ar")); k = float(np.ravel(q.get("free", 0))[0]); T = p.at("hand_r", d.fore) if hasattr(d, "fore") else None
        if T is not None and k < 0.999:
            for _ in range(8):          # (a grip out of the left arm's reach: the gun is drawn in)
                off = T - p.at(d.rig.parent["upperarm_l"], d.h("upperarm_l")); far = off.length - 0.975 * L.len
                if far <= 0 or k > 0: break
                Rh = p.R["hand_r"].copy(); C.solve(p, Lr, p.P["hand_r"] - off.normalized() * (far * 1.15), p.R["spine_03"] @ (Lr.pole + V(q.get("ar.p", (0, 0, 0)))).normalized()); p.world("hand_r", Rh); p.rot("fingers_r"); T = p.at("hand_r", d.fore)
            Rl = p.R["hand_r"] @ d.fore_R; T = T.lerp(p.P["hand_l"], k); Rl = Rl.to_quaternion().slerp(p.R["hand_l"].to_quaternion(), k).to_matrix(); p.err["hold"] = C.solve(p, L, T, p.R["spine_03"] @ (L.pole + V(q.get("al.p", (0, 0, 0)))).normalized()); p.world("hand_l", Rl); p.rot("fingers_l")
    if d.name == "Chained":
        for s, _ in SIDES:
            a, b = V(q.get("c" + s, (0, 0, -1))), V(q.get(f"c{s}2", (0, 0, -1))); a = a.normalized() if a.length > 1e-4 else V((0, 0, -1)); b = b.normalized() if b.length > 1e-4 else a; m = (a + b).normalized() if (a + b).length > 0.05 else a; dn = V((0, 0, -1)); at = p.at("hand_" + s, d.h("chain1_" + s))
            for i, w in ((1, a), (2, m), (3, b)): p.world(f"chain{i}_{s}", dn.rotation_difference(w).to_matrix(), at); at = p.at(f"chain{i}_{s}", d.h(f"chain{i}_{s}") + V((0, 0, -0.34)))
    return p


C.pose = pose34


def ready(d):
    """after the mesh is whole: the skinning too"""
    C.setup(d, limbs_of(d), [s for s in SPINE if s[0] in d.rig.head]); d.soft_rules = []; d.base = STANCE[d.name]
    if d.name == "Chained": d.rig.moving |= {f"chain{i}_{s}" for i in (1, 2, 3) for s in "lr"}
    if d.name == "Sentry": d.rig.moving |= {"swivel", "barrels"}
    hung = np.nonzero(np.char.startswith(d.own.astype(str), "chain"))[0]
    if len(hung): d.midv = np.setdiff1d(d.midv, hung)


def men(d, S, walk, run, idle=1.0, arms_w=None, arms_r=None, sway=1.0, drops=(0.055, 0.10)):
    """Idle, Walk and Run of a man of the scale d.K"""
    k = d.K; w = lambda f: C.swing(d, f); s_, c_ = math.sin, math.cos; Q = {}; i = idle
    Q["Idle"] = (3.4, w(lambda a: {"pel": (0.005 * s_(a) * k, 0.016 * s_(a) * k * sway, -0.007 * (1 - c_(2 * a)) / 2 * k), "pelr": (1.0 * s_(a), 0, 1.2 * s_(a)), "sp": (-1.2 * s_(a), 1.8 * s_(2 * a), 1.8 * s_(a) * i), "nk": (0, -1.0 * s_(2 * a - 0.5), 7 * s_(a) * abs(s_(a)) * i), "hd": (3 * s_(a) * i, 2 * s_(2 * a - 0.8), 6 * s_(a) * i), "al.b": (0.010 * s_(2 * a), 0.012 * s_(2 * a - 0.6), 0.010 * s_(2 * a)), "ar.b": (0.012 * s_(2 * a - 0.4), -0.010 * s_(2 * a), 0.012 * s_(2 * a)), "jaw": 0}), True)
    def gait(drop, *a, **kw):          # (the hips let down until both soles reach their places)
        for i in range(24):
            f_, g_ = C.biped(d, *a, drop=(drop + 0.006 * i) * k, **kw)
            if max(max(e.get("ll", 0), e.get("lr", 0)) for e in (_pose(d, f_(j / 30)).err for j in range(30))) < 0.002: break
        F.log(d.name, "hips let down", round(drop + 0.006 * i, 3)); return f_, g_
    v, T = walk; f_, g_ = gait(drops[0], v, T, 0.62, 0.085 * k, (24, 42), -12, 0.016 * k, 0.026 * k * sway, 4, 5, 6, arms_w or {"al": (0.24, 0.02, 0.06, 0.03), "ar": (0.16, 0.02, 0.04, 0.03)}, x0=0.02 * k, nod=1.5); Q["Walk"] = (T, f_, True, g_)
    v, T = run; f_, g_ = gait(drops[1], v, T, 0.38, 0.17 * k, (27, 74), -12, 0.030 * k, 0.018 * k, 15, 7, 10, arms_r or {"al": (0.36, 0.03, 0.16, 0.02, (0.10, 0.02, 0.16)), "ar": (0.26, 0.03, 0.10, 0.02, (0.04, 0.0, 0.10))}, x0=0.0, nod=2.5, run=True); Q["Run"] = (T, f_, True, g_); return Q


def falls(d, front, k, arms=None):
    """a death: to its knees and on its face (front), or struck back and flat"""
    if front:          # (down, the legs trail straight behind the hips: bent at the knee under them they held the chest 25 cm off the floor)
        flat = {"ll.m": 1, "lr.m": 1, "ll.b": (-0.02, 0.10, -0.994), "lr.b": (-0.02, -0.13, -0.990), "ll.r": (0, 62, 14), "lr.r": (0, 58, -18), "ll.h": 0, "lr.h": 0}
        return (2.6, [(0, {}), (0.20, {"pel": (-0.08 * k, 0, -0.03 * k), "pelr": (2, -8, 8), "sp": (3, -14, 12), "nk": (0, -6, 8), "hd": (0, -12, 6), "al.b": (0.42, 0.50, -0.40), "jaw": 16, "fall": 0}), (0.62, {"pel": (-0.02 * k, 0.01, -0.30 * k), "pelr": (3, 8, 4), "sp": (5, 16, 4), "nk": (0, 14, 0), "hd": (0, 14, 0), "al.b": (0.30, 0.26, -0.80), "ar.b": (0.36, -0.36, -0.66), "ll.h": 34, "lr.h": 42, "fall": 0.0}), (0.95, {"pel": (0.05 * k, 0.02, -0.46 * k), "pelr": (3, 16, 2), "sp": (6, 22, 0), "nk": (0, 18, 0), "hd": (0, 12, 0), "al.b": (0.46, 0.34, -0.62), "ll.w": (-0.24 * k, 0.04, 0.02), "lr.w": (-0.34 * k, -0.04, 0.02), "ll.h": 64, "lr.h": 68, "fall": 0.7}),
                      (1.34, {"pel": (0.28 * k, 0.05, -0.62 * k), "pelr": (-4, 52, -4), "sp": (2, 18, -4), "nk": (0, 0, 14), "hd": (0, -4, 12), "al.b": (0.50, 0.52, 0.25), "ar.b": (0.44, -0.62, 0.10), "ll.w": (-0.38 * k, 0.06, 0.04), "lr.w": (-0.46 * k, -0.07, 0.04), "ll.h": 86, "lr.h": 90, "fall": 1}), (1.56, {"pel": (0.44 * k, 0.06, -0.80 * k), "pelr": (-5, 86, -7), "sp": (0, 2, -4), "nk": (0, -8, 24), "hd": (0, -14, 26), "al.b": (0.03, 0.58, 0.62), "ar.b": (0.08, -0.70, 0.40), "jaw": 12, "fall": 1, **flat}), (1.70, {"pelr": (-5, 83, -7), "sp": (0, -3, -4), "fall": 1, **flat}), (1.88, {"pelr": (-5, 87, -7), "sp": (0, 0, -4), "nk": (0, -6, 26), "hd": (0, -10, 30), "fall": 1, **flat}), (2.60, {"pel": (0.45 * k, 0.06, -0.80 * k), "pelr": (-5, 88, -7), "jaw": 6, "fall": 1, **flat})], False, None, True)
    return (2.6, [(0, {}), (0.18, {"pel": (-0.05 * k, 0, -0.03 * k), "pelr": (-3, -10, -8), "sp": (-5, -16, -10), "nk": (0, -14, -6), "hd": (0, -14, 0), "al.b": (0.42, 0.62, -0.10), "jaw": 24, "fall": 0}), (0.52, {"pel": (-0.24 * k, 0.03, -0.12 * k), "pelr": (-3, -18, 4), "sp": (-4, -8, 4), "nk": (0, 4, 0), "hd": (0, 6, 4), "al.b": (0.40, 0.84, 0.0), "lr.w": (-0.42 * k, -0.06, 0), "ll.h": 0, "fall": 0.2}), (0.88, {"pel": (-0.48 * k, 0.05, -0.52 * k), "pelr": (-3, -44, 6), "sp": (-3, 8, 4), "nk": (0, 14, 0), "hd": (0, 10, 0), "al.b": (0.36, 0.84, 0.0), "ar.b": (0.44, -0.78, -0.05), "ll.w": (-0.02 * k, 0.07, 0.0), "lr.w": (-0.26 * k, -0.08, 0.0), "ll.h": -14, "lr.h": -6, "fall": 0.9}),
                  (1.16, {"pel": (-0.62 * k, 0.06, -0.80 * k), "pelr": (-4, -86, 7), "sp": (0, 6, 0), "nk": (0, 6, 0), "hd": (0, -4, 0), "al.b": (-0.10, 0.92, 0.10), "ar.b": (-0.05, -0.90, 0.16), "ll.w": (0.10 * k, 0.12, 0.12), "lr.w": (0.02 * k, -0.15, 0.08), "ll.h": -52, "lr.h": -46, "fall": 1}), (1.30, {"pelr": (-4, -82, 7), "sp": (0, 9, 0), "ll.w": (0.13 * k, 0.12, 0.08), "fall": 1}), (1.48, {"pelr": (-4, -88, 7), "sp": (0, 2, 0), "hd": (0, -6, 22), "al.b": (-0.14, 0.93, 0.06), "ar.b": (-0.12, -0.91, 0.14), "ll.w": (0.16 * k, 0.13, 0.03), "lr.w": (0.12 * k, -0.17, 0.03), "ll.h": -66, "lr.h": -66, "fall": 1}), (2.60, {"pelr": (-4, -89, 7), "hd": (0, -5, 32), "jaw": 10, "ll.r": (0, 0, 26), "lr.r": (0, 0, -30), "fall": 1})], False, None, True)


def struck(k, extra=None): return (0.50, [(0, {}), (0.09, dict({"pel": (-0.07 * k, -0.015, -0.045 * k), "pelr": (4, -7, 8), "sp": (6, -12, 16), "nk": (0, 10, 10), "hd": (8, 10, 8), "al.b": (0.44, 0.46, -0.46), "jaw": 16}, **(extra or {}))), (0.20, {"pel": (-0.05 * k, -0.01, -0.060 * k), "sp": (2, 3, 7), "jaw": 8}), (0.50, {})], False)


def grip(d, *names): return np.nonzero(np.isin(d.own, names))[0]


def dweller_moves(d):
    k = d.K; Q = men(d, None, (1.05, 1.0), (3.5, 0.60)); B = d.base
    Q["Attack1"] = (1.20, [(0, {}), (0.36, {"pel": (-0.06, 0, -0.03), "pelr": (0, -3, -22), "sp": (4, -12, -30), "nk": (0, 6, 28), "hd": (0, 4, 12), "ar.b": (-0.10, -0.42, 0.62), "ar.r": (0, -20, 0), "al.b": (0.55, 0.22, -0.42), "ll.w": (0.16, 0.03, 0.06)}), (0.45, {"pel": (-0.07, 0, -0.02), "sp": (4, -14, -33), "ar.b": (-0.16, -0.40, 0.66), "ar.r": (0, -30, 0), "ll.w": (0.24, 0.03, 0.08)}), (0.60, {"pel": (0.14, 0.02, -0.12), "pelr": (0, 14, 12), "sp": (-3, 24, 16), "nk": (0, -14, -12), "hd": (0, -8, 0), "ar.b": (0.88, -0.06, 0.02), "ar.r": (0, 42, 0), "al.b": (-0.05, 0.50, -0.62), "ll.w": (0.30, 0.04, 0), "lr.h": 34}), (0.72, {"pel": (0.15, 0.03, -0.14), "pelr": (0, 16, 16), "sp": (-4, 28, 24), "ar.b": (0.72, 0.18, -0.40), "ar.r": (0, 40, 0), "ll.w": (0.30, 0.04, 0), "lr.h": 36}), (0.96, {"ar.b": (0.55, -0.05, -0.52), "ll.w": (0.18, 0.03, 0.05), "ar.r": (0, 10, 0)}), (1.20, {})], False)
    Q["Attack2"] = (1.30, [(0, {}), (0.18, {"ar.b": (0.60, -0.02, -0.12), "ar.r": (0, -34, 0)}), (0.36, {"pel": (-0.05, 0.02, -0.05), "pelr": (0, 2, 24), "sp": (-4, 4, 38), "nk": (0, 0, -34), "hd": (0, 0, -14), "ar.b": (0.60, 0.34, 0.08), "ar.r": (0, 10, 30), "al.b": (0.10, 0.62, -0.55)}), (0.46, {"sp": (-4, 4, 42), "ar.b": (0.55, 0.40, 0.12)}), (0.62, {"pel": (0.09, 0, -0.10), "pelr": (0, 9, -8), "sp": (3, 14, -12), "nk": (0, -8, 10), "ar.b": (0.94, -0.10, -0.04), "ar.r": (0, 40, 0), "al.b": (-0.25, 0.60, -0.50), "lr.w": (-0.04, -0.03, 0), "ll.h": 10}), (0.78, {"pel": (0.08, -0.02, -0.09), "pelr": (0, 7, -24), "sp": (5, 10, -36), "nk": (0, -5, 32), "ar.b": (0.40, -0.82, -0.02), "ar.r": (0, 24, 0), "al.b": (0.10, 0.50, -0.62), "ll.h": 22}), (1.30, {"ar.r": (0, 0, 0)})], False)
    Q["Roar"] = (2.10, [(0, {}), (0.35, {"pelr": (0, -2, -10), "sp": (0, -8, -14), "nk": (0, -10, 14), "hd": (0, -12, 6), "ar.b": (0.10, -0.42, 0.72), "ar.r": (0, -8, 0), "al.b": (0.45, 0.40, -0.40)})] + [(0.55 + 0.17 * i, {"ar.b": (0.10 + 0.06 * (i % 2), -0.42, 0.72 - 0.10 * (i % 2)), "hd": (4 * (-1) ** i, -14, 6), "sp": (0, -9 + 3 * (i % 2), -14)}) for i in range(6)] + [(1.60, {"ar.b": (0.12, -0.42, 0.70), "ar.r": (0, -8, 0), "sp": (0, -8, -14), "nk": (0, -10, 14)}), (2.10, {})], False)
    Q["Hit"] = struck(k); D = falls(d, True, k); [D[1][i][1].update(x) for i, x in ((0, {"hk": 0, "hw": (1, -0.2, -0.3)}), (2, {"hk": 0, "hw": (1, -0.3, -0.3)}), (3, {"hk": 0.6, "hw": (1, -0.4, -0.1)}), (4, {"hk": 1, "hw": (0.8, -0.6, 0.10)}), (5, {"hk": 1, "hw": (0.75, -0.65, 0.02)}), (8, {"hk": 1, "hw": (0.75, -0.65, 0.02)}))]; Q["Death"] = D; w = grip(d, "hand_r"); d.blows = {"Attack1": ("reach", w, 0.45, 0.80), "Attack2": ("cross", w, 0.50, 0.85)}; return Q


def nailer_moves(d):
    k = d.K; still = {"al": (0.0, 0, 0, 0), "ar": (0.05, 0.01, 0.02, 0.03)}; Q = men(d, None, (0.95, 1.0), (3.0, 0.64), arms_w=still, arms_r={"al": (0, 0, 0, 0), "ar": (0.08, 0.02, 0.03, 0.02, (0.04, 0.0, 0.05))}); lift = {"pelr": (0, 2, -20), "sp": (0, 8, -22), "nk": (0, -4, 26), "hd": (6, 0, 14), "ar.b": (0.34, 0.02, -0.26), "ar.p": (-0.8, -1.2, 0.0), "hw": (1, 0, 0)}
    Q["Attack1"] = (1.10, [(0, {}), (0.30, {"pel": (-0.07, 0, -0.05), "pelr": (0, 2, -26), "sp": (4, -2, -32), "nk": (0, 2, 32), "ar.b": (0.22, -0.24, -0.42), "hw": (1, 0.10, -0.10)}), (0.38, {"sp": (4, -3, -34), "ar.b": (0.18, -0.26, -0.40), "hw": (1, 0.10, -0.08)}), (0.52, {"pel": (0.14, 0, -0.09), "pelr": (0, 10, -14), "sp": (-2, 14, -16), "nk": (0, -10, 20), "ar.b": (0.52, 0.04, -0.24), "hw": (1, 0.02, 0.02), "ll.w": (0.24, 0.03, 0), "lr.h": 26}), (0.62, {"pel": (0.14, 0, -0.10), "pelr": (0, 10, -14), "sp": (-2, 14, -16), "nk": (0, -10, 20), "ar.b": (0.52, 0.04, -0.26), "hw": (1, 0.02, 0.0), "ll.w": (0.24, 0.03, 0), "lr.h": 28}), (0.90, {"ll.w": (0.16, 0.03, 0.03)}), (1.10, {})], False)
    shots = []
    for i in range(3): t = 0.62 + 0.18 * i; shots += [(t, lift), (t + 0.05, dict(lift, **{"ar.b": (0.27, 0.0, -0.23), "sp": (0, 4, -25), "pel": (-0.03, 0, -0.035), "hw": (1, 0, 0.07)})), (t + 0.13, dict(lift, **{"ar.b": (0.33, 0.02, -0.26)}))]
    Q["Attack2"] = (1.80, [(0, {}), (0.40, lift)] + shots + [(1.30, lift), (1.80, {})], False); d.release = {"Attack2": 0.62}
    Q["Roar"] = (1.90, [(0, {}), (0.40, {"pelr": (0, -3, -12), "sp": (0, -12, -10), "nk": (0, -12, 12), "hd": (0, -10, 6), "ar.b": (0.50, -0.06, -0.10), "ar.p": (-0.3, -1.4, 0.0), "hw": (0.62, 0.10, 0.80)})] + [(0.58 + 0.16 * i, {"sp": (0, -12 + 3 * (i % 2), -10), "hd": (5 * (-1) ** i, -10, 6), "ar.b": (0.50, -0.06, -0.10 - 0.06 * (i % 2))}) for i in range(5)] + [(1.45, {"sp": (0, -11, -10), "ar.b": (0.50, -0.06, -0.10), "hw": (0.62, 0.10, 0.80)}), (1.90, {})], False)
    Q["Hit"] = struck(k, {"ar.b": (0.34, -0.10, -0.42), "pelr": (4, -7, -12), "sp": (6, -10, -14), "nk": (0, 10, 20)}); Q["Hit"][1][2][1].update(sp=(2, 3, -8)); D = falls(d, False, k); D[1][1][1]["free"] = 0; D[1][2][1]["free"] = 1; [x[1].__setitem__("free", 1) for x in D[1][3:]]; [D[1][i][1].update(hw=x) for i, x in ((1, (0.9, 0.2, 0.3)), (2, (0.8, -0.3, 0.6)), (3, (0.4, -0.85, 0.35)), (4, (0.1, -1, 0.05)), (7, (0.1, -1, 0.0)))]; D[1][7][1]["hu"] = (1, 0, 0.1); D[1][4][1]["hu"] = (1, 0, 0.1); D[1][3][1]["hu"] = (0.5, 0, 1); Q["Death"] = D; w = grip(d, "hand_r"); d.blows = {"Attack1": ("reach", w, 0.42, 0.70)}; return Q


def warden_moves(d):
    k = d.K; up = {"al": (0.02, 0.0, 0.0, 0.03), "ar": (0.10, 0.02, 0.04, 0.03)}; Q = men(d, None, (0.95, 1.10), (2.9, 0.68), arms_w=up, arms_r={"al": (0.03, 0, 0, 0, (0.06, 0, 0.04)), "ar": (0.22, 0.02, 0.08, 0.02, (0.0, 0.0, 0.08))}, sway=0.9)
    for n, a in (("Walk", {"al.b": (0.70, -0.04, -0.40), "sk": 1, "sn": (1, 0.10, 0.10), "su": (-0.10, 0, 1), "hk": 0.8, "hw": (0.80, -0.48, 0.42)}), ("Run", {"al.b": (0.74, -0.04, -0.34), "sk": 1, "sn": (1, 0.10, 0.18), "su": (-0.18, 0, 1), "hk": 0.8, "hw": (0.78, -0.50, 0.38)})): t, f, l, g = Q[n]; Q[n] = (t, (lambda f, a: lambda u: dict(f(u), **a))(f, a), l, g)          # (its foot clear of the knees)
    # ---- the shield thrust before it; the baton over it
    Q["Attack1"] = (1.10, [(0, {}), (0.34, {"pel": (-0.09, 0, -0.08), "pelr": (0, 4, 10), "sp": (0, 6, 22), "nk": (0, -4, -20), "hd": (0, -2, -8), "al.b": (0.64, 0.06, -0.33), "sk": 1, "sn": (1, 0, 0.05), "su": (-0.05, 0, 1), "ll.w": (0.02, 0.03, 0)}), (0.42, {"pel": (-0.10, 0, -0.09), "al.b": (0.62, 0.06, -0.31), "sk": 1}), (0.56, {"pel": (0.20, 0, -0.12), "pelr": (0, 10, -16), "sp": (0, 10, -20), "nk": (0, -10, 20), "hd": (0, -6, 10), "al.b": (0.86, 0.0, -0.34), "al.r": (0, -4, 0), "ll.w": (0.34, 0.03, 0), "lr.h": 32}), (0.68, {"pel": (0.20, 0, -0.13), "al.b": (0.84, 0.0, -0.36), "ll.w": (0.34, 0.03, 0), "lr.h": 34, "sk": 1, "sn": (1, 0, 0.12), "su": (-0.12, 0, 1)}), (0.92, {"ll.w": (0.18, 0.03, 0.05), "al.b": (0.72, 0, -0.40), "sk": 1}), (1.10, {})], False)
    Q["Attack2"] = (1.20, [(0, {}), (0.36, {"pel": (-0.04, 0, -0.05), "pelr": (0, -2, -24), "sp": (4, -10, -30), "nk": (0, 6, 30), "hd": (0, 2, 12), "ar.b": (-0.12, -0.46, 0.60), "ar.r": (0, -16, 0), "al.b": (0.60, 0.10, -0.50)}), (0.45, {"sp": (4, -12, -32), "ar.b": (-0.18, -0.44, 0.64), "ar.r": (0, -24, 0)}), (0.60, {"pel": (0.12, 0, -0.11), "pelr": (0, 10, 6), "sp": (-3, 20, 8), "nk": (0, -12, -6), "ar.b": (0.90, -0.14, 0.06), "ar.r": (0, 40, 0), "al.b": (0.30, 0.40, -0.52), "ll.w": (0.26, 0.04, 0), "lr.h": 26}), (0.72, {"pel": (0.12, 0, -0.12), "sp": (-3, 24, 12), "ar.b": (0.78, -0.02, -0.30), "ar.r": (0, 40, 0), "al.b": (0.34, 0.46, -0.48), "ll.w": (0.26, 0.04, 0), "lr.h": 28, "sk": 0.4, "sn": (1, 0.5, 0.1), "su": (0, 0, 1)}), (0.95, {"ll.w": (0.14, 0.03, 0.04), "ar.r": (0, 10, 0), "al.b": (0.66, 0.10, -0.40), "sk": 1, "sn": (1, 0.1, 0.12), "su": (-0.12, 0, 1)}), (1.20, {})], False)
    Q["Roar"] = (1.90, [(0, {}), (0.30, {"pel": (-0.01, 0, -0.08), "sp": (0, 6, -14), "ar.b": (0.10, -0.62, -0.10), "ar.r": (0, 0, 20)})] + [(0.46 + 0.17 * i, {"ar.b": ((0.58, -0.36, -0.22) if i % 2 == 0 else (0.30, -0.60, -0.10)), "sp": (0, 6, -6 if i % 2 == 0 else -14), "al.b": (0.60, -0.04 , -0.50 - 0.02 * (i % 2)), "hd": (0, -4, 10)}) for i in range(6)] + [(1.50, {"ar.b": (0.26, -0.52, -0.40), "ar.r": (0, 0, 0)}), (1.90, {})], False)
    Q["Hit"] = struck(k, {"al.b": (0.54, 0.0, -0.44)}); D = falls(d, False, k)
    # ---- it lies on its back, its shield fallen flat beside it, the baton along the floor
    for i, x in ((0, {"hk": 0, "hw": (0.8, -0.5, 0.2)}), (2, {"sk": 0.3, "sn": (0.9, 0.3, 0.4), "su": (-0.4, 0, 1), "hw": (0.7, -0.6, 0.4), "hk": 0.4}), (3, {"sk": 0.8, "sn": (0.5, 0.35, 0.9), "su": (-1, 0, 0.5), "hw": (0.3, -0.9, 0.3), "hk": 0.9}), (4, {"sk": 1, "sn": (0, 0.22, 1), "su": (-1, 0, 0), "hw": (0.1, -1, 0.06), "hk": 1}), (7, {"sk": 1, "sn": (0, 0.22, 1), "su": (-1, 0, 0), "hw": (0.1, -1, 0.02), "hk": 1})): D[1][i][1].update(x)
    Q["Death"] = D; d.blows = {"Attack1": ("reach", grip(d, "hand_l"), 0.45, 0.75), "Attack2": ("reach", grip(d, "hand_r"), 0.45, 0.80)}; return Q


def chained_moves(d):
    k = d.K; Q = men(d, None, (1.20, 1.36), (3.3, 0.84), idle=0.8, arms_w={"al": (0.22, 0.03, 0.08, 0.03), "ar": (0.22, 0.03, 0.08, 0.03)}, arms_r={"al": (0.34, 0.03, 0.18, 0.02, (0.08, 0.04, 0.16)), "ar": (0.34, 0.03, 0.18, 0.02, (0.08, -0.04, 0.16))}, sway=1.4, drops=(0.060, 0.115)); s_, c_ = math.sin, math.cos
    def hung(f, a): return lambda u: dict(f(u), **{"cl": (a * c_(2 * PI * (u - 0.10)), 0.10 * a + 0.30, -1), "cl2": (a * 1.4 * c_(2 * PI * (u - 0.22)), 0.12 * a + 0.26, -1), "cr": (-a * c_(2 * PI * (u - 0.10)), -0.10 * a - 0.30, -1), "cr2": (-a * 1.4 * c_(2 * PI * (u - 0.22)), -0.12 * a - 0.26, -1)})
    for n, a in (("Walk", 0.22), ("Run", 0.55)): t, f, l, g = Q[n]; Q[n] = (t, hung(f, a), l, g)
    # ---- both chains over his head and down on her; one swung wide, far beyond his arm
    Q["Attack1"] = (1.70, [(0, {}), (0.30, {"al.b": (0.50, 0.50, 0.20), "ar.b": (0.50, -0.50, 0.20), "cl": (0.2, 0, -1), "cr": (0.2, 0, -1)}), (0.56, {"pel": (-0.10, 0, -0.02), "pelr": (0, -8, 0), "sp": (0, -22, 0), "nk": (0, 12, 0), "hd": (0, 4, 0), "al.b": (-0.12, 0.30, 0.88), "ar.b": (-0.12, -0.30, 0.88), "cl": (-1, 0.1, -0.5), "cl2": (-0.6, 0.1, -1), "cr": (-1, -0.1, -0.5), "cr2": (-0.6, -0.1, -1), "ll.w": (0.16, 0.05, 0.10), "jaw": 0}), (0.68, {"pel": (-0.10, 0, 0.0), "sp": (0, -25, 0), "al.b": (-0.18, 0.28, 0.88), "ar.b": (-0.18, -0.28, 0.88), "cl": (-1, 0.1, 0.1), "cl2": (-1, 0.1, -0.4), "cr": (-1, -0.1, 0.1), "cr2": (-1, -0.1, -0.4), "ll.w": (0.30, 0.05, 0.14)}),
        (0.84, {"pel": (0.12, 0, -0.10), "pelr": (0, 10, 0), "sp": (0, 14, 0), "nk": (0, -12, 0), "al.b": (0.74, 0.18, 0.50), "ar.b": (0.74, -0.18, 0.50), "cl": (0.1, 0.0, 1), "cl2": (-0.9, 0.0, 0.8), "cr": (0.1, 0.0, 1), "cr2": (-0.9, 0.0, 0.8), "ll.w": (0.42, 0.05, 0.03)}), (0.98, {"pel": (0.26, 0, -0.24), "pelr": (0, 20, 0), "sp": (0, 38, 0), "nk": (0, -24, 0), "hd": (0, -8, 0), "al.b": (0.80, 0.16, -0.36), "ar.b": (0.80, -0.16, -0.36), "cl": (1, 0.0, 0.05), "cl2": (1, 0.0, -0.12), "cr": (1, 0.0, 0.05), "cr2": (1, 0.0, -0.12), "ll.w": (0.44, 0.06, 0), "lr.h": 34}),
        (1.14, {"pel": (0.26, 0, -0.26), "sp": (0, 40, 0), "al.b": (0.74, 0.16, -0.44), "ar.b": (0.74, -0.16, -0.44), "cl": (1, 0.05, -0.20), "cl2": (1, 0.0, 0.0), "cr": (1, -0.05, -0.20), "cr2": (1, 0.0, 0.0), "ll.w": (0.44, 0.06, 0), "lr.h": 34}), (1.42, {"cl": (0.5, 0, -1), "cl2": (0.6, 0, -0.6), "cr": (0.5, 0, -1), "cr2": (0.6, 0, -0.6), "ll.w": (0.26, 0.05, 0.05)}), (1.70, {})], False)
    Q["Attack2"] = (1.70, [(0, {}), (0.40, {"pel": (-0.08, -0.03, -0.08), "pelr": (0, 2, -22), "sp": (4, -4, -36), "nk": (0, 2, 36), "hd": (0, 0, 14), "ar.b": (-0.40, -0.80, 0.06), "cr": (-0.7, -0.5, -0.6), "cr2": (-0.5, -0.2, -1), "al.b": (0.55, 0.35, -0.40)}), (0.54, {"sp": (4, -6, -42), "ar.b": (-0.50, -0.74, 0.16), "cr": (-1, -0.1, -0.1), "cr2": (-1, 0.1, -0.5)}), (0.72, {"pel": (0.10, 0, -0.11), "pelr": (0, 8, 2), "sp": (-3, 12, 4), "nk": (0, -10, -4), "ar.b": (0.62, -0.72, 0.10), "cr": (0.35, -1, 0.0), "cr2": (-0.6, -1, -0.05), "al.b": (-0.10, 0.70, -0.40), "lr.h": 18}), (0.84, {"pel": (0.14, 0.03, -0.12), "pelr": (0, 9, 14), "sp": (-5, 14, 22), "nk": (0, -8, -20), "ar.b": (0.92, -0.10, 0.02), "cr": (1, -0.25, -0.05), "cr2": (1, -0.45, -0.05), "lr.h": 28}), (0.98, {"pelr": (0, 8, 26), "sp": (-6, 12, 42), "nk": (0, -6, -36), "ar.b": (0.62, 0.62, -0.06), "cr": (0.5, 1, -0.10), "cr2": (0.9, 0.6, -0.05), "al.b": (-0.40, 0.66, -0.36), "lr.h": 34}), (1.14, {"sp": (-6, 12, 40), "ar.b": (0.76, 0.42, -0.16), "cr": (-0.1, 1, -0.5), "cr2": (0.0, 1, -0.4), "lr.h": 32}), (1.32, {"ar.b": (0.68, -0.10, -0.45)}), (1.40, {"cr": (0.1, 0.4, -1), "cr2": (0.1, 0.6, -1)}), (1.70, {})], False)
    r_ = [(0, {}), (0.40, {"pel": (0, 0, -0.12), "pelr": (0, 8, 0), "sp": (0, 20, 0), "nk": (0, 8, 0), "al.b": (0.50, 0.20, -0.60), "ar.b": (0.50, -0.20, -0.60)}), (0.82, {"pel": (0, 0, -0.04), "pelr": (0, -5, 0), "sp": (0, -22, 0), "nk": (0, -16, 0), "hd": (0, -18, 0), "al.b": (0.10, 0.88, 0.10), "ar.b": (0.10, -0.88, 0.10), "cl": (0, 0.5, -1), "cr": (0, -0.5, -1), "cl2": (0, 0.2, -1), "cr2": (0, -0.2, -1), "fing": 20})] + [(0.96 + 0.13 * i, {"hd": (6 * (-1) ** i, -18, 5 * (-1) ** i), "sp": (0, -22 + 3 * (-1) ** i, 0), "cl": (0.15 * (-1) ** i, 0.3, -1), "cr": (0.15 * (-1) ** i, -0.3, -1), "cl2": (-0.25 * (-1) ** i, 0.1, -1), "cr2": (-0.25 * (-1) ** i, -0.1, -1)}) for i in range(7)] + [(1.95, {"sp": (0, -20, 0), "nk": (0, -15, 0), "al.b": (0.12, 0.86, 0.06), "ar.b": (0.12, -0.86, 0.06)}), (2.60, {})]; Q["Roar"] = (2.60, r_, False)
    Q["Hit"] = struck(k, {"cl": (-0.4, 0.2, -1), "cr": (-0.4, -0.2, -1), "cl2": (-0.7, 0.2, -1), "cr2": (-0.7, -0.2, -1)}); D = falls(d, True, k); [x[1].update(y) for x, y in zip(D[1][1:], ({"cl": (0.4, 0, -1), "cr": (0.4, 0, -1)}, {"cl": (0.1, 0.1, -1), "cr": (0.1, -0.1, -1), "cl2": (0.2, 0.2, -1), "cr2": (0.2, -0.2, -1)}, {"cl": (0.6, 0.5, -0.9), "cr": (0.6, -0.5, -0.9), "cl2": (1, 0.5, -0.15), "cr2": (1, -0.5, -0.15)}, {"cl": (0.7, 0.5, -0.65), "cr": (0.7, -0.5, -0.65), "cl2": (1, 0.2, -0.12), "cr2": (1, -0.2, -0.12)}, {"cl": (0.6, 0.5, -0.75), "cr": (0.6, -0.5, -0.75), "cl2": (1, 0.0, -0.10), "cr2": (1, -0.1, -0.10)}))]; Q["Death"] = D
    d.blows = {"Attack1": ("reach", grip(d, "chain3_l", "chain3_r"), 0.85, 1.20), "Attack2": ("reach", grip(d, "chain3_r"), 0.70, 1.10)}; return Q


def spore_moves(d):
    k = d.K; Q = men(d, None, (0.72, 1.24), (2.3, 0.72), idle=1.2, arms_w={"al": (0.08, 0.02, 0.02, 0.06), "ar": (0.12, 0.02, 0.03, 0.10)}, arms_r={"al": (0.12, 0.03, 0.05, 0.05, (0.34, 0.0, 0.40)), "ar": (0.12, 0.03, 0.05, 0.05, (0.34, 0.0, 0.44))}, sway=2.0, drops=(0.045, 0.085))
    Q["Attack1"] = (1.20, [(0, {}), (0.36, {"pel": (-0.05, 0, -0.04), "pelr": (0, -2, -10), "sp": (4, -8, -18), "nk": (0, 2, 16), "hd": (0, -6, 6), "al.b": (0.30, 0.52, 0.40), "ar.b": (0.10, -0.52, 0.52), "jaw": 16, "fing": -18}), (0.45, {"sp": (4, -10, -20), "ar.b": (0.04, -0.52, 0.58)}), (0.60, {"pel": (0.13, 0, -0.11), "pelr": (0, 12, 6), "sp": (-2, 22, 8), "nk": (0, -16, -6), "hd": (0, -8, 0), "al.b": (0.92, 0.10, 0.06), "ar.b": (0.93, -0.06, 0.02), "jaw": 26, "fing": 0, "ll.w": (0.26, 0.03, 0), "lr.h": 28}), (0.74, {"pel": (0.12, 0, -0.13), "sp": (-3, 28, 12), "al.b": (0.70, 0.06, -0.42), "ar.b": (0.70, -0.02, -0.46), "ll.w": (0.26, 0.03, 0), "lr.h": 30, "fing": 26}), (0.98, {"ll.w": (0.16, 0.03, 0.04)}), (1.20, {})], False)
    Q["Attack2"] = (2.00, [(0, {}), (0.45, {"pel": (0, 0, -0.10), "pelr": (0, 8, 0), "sp": (0, 26, 0), "nk": (0, 14, 0), "hd": (0, 12, 0), "al.b": (0.46, 0.06, -0.52), "ar.b": (0.46, -0.06, -0.52), "jaw": 0, "fing": 22})] + [(0.62 + 0.09 * i, {"sp": (3 * (-1) ** i, 26, 4 * (-1) ** i), "hd": (5 * (-1) ** i, 12, 0)}) for i in range(5)] + [(1.10, {"pel": (0, 0, -0.11), "sp": (0, 27, 0), "al.b": (0.46, 0.06, -0.52), "ar.b": (0.46, -0.06, -0.52)}), (1.26, {"pel": (0.02, 0, -0.03), "pelr": (0, -6, 0), "sp": (0, -24, 0), "nk": (0, -16, 0), "hd": (0, -20, 0), "al.b": (0.02, 0.92, 0.16), "ar.b": (0.02, -0.92, 0.16), "jaw": 34, "fing": -24}), (1.50, {"pel": (0.02, 0, -0.03), "sp": (0, -20, 0), "al.b": (0.04, 0.90, 0.08), "ar.b": (0.04, -0.90, 0.08), "jaw": 28}), (2.00, {})], False); d.release = {"Attack2": 1.26}
    Q["Roar"] = (2.00, [(0, {}), (0.45, {"sp": (-3, -10, -8), "nk": (0, -10, 0), "hd": (8, -20, 0), "al.b": (0.40, 0.42, -0.40), "ar.b": (0.44, -0.40, -0.36), "jaw": 30, "fing": -14})] + [(0.62 + 0.13 * i, {"hd": (8 + 7 * (-1) ** i, -20, 5 * (-1) ** i), "sp": (-3, -10, -8 + 3 * (-1) ** i)}) for i in range(7)] + [(1.55, {"sp": (-3, -9, -8), "hd": (8, -18, 0), "jaw": 26}), (2.00, {})], False)
    Q["Hit"] = struck(k); Q["Death"] = falls(d, False, k); w = grip(d, "hand_l", "hand_r", "fingers_l", "fingers_r"); d.blows = {"Attack1": ("reach", w, 0.45, 0.80)}; return Q


def blind_moves(d):
    s_, c_ = math.sin, math.cos; k = d.K; w = lambda f: C.swing(d, f); d.rigid_fall = True; Q = {}
    Q["Idle"] = (3.0, w(lambda a: {"pel": (0.008 * s_(a), 0.014 * s_(a), 0.006 * s_(2 * a)), "sp": (0, 1.6 * s_(2 * a), 2 * s_(a)), "nk": (4 * s_(a), 6 * s_(2 * a), 16 * s_(a) * abs(s_(a))), "hd": (14 * s_(a), 5 * s_(2 * a - 0.8), 12 * s_(a - 0.4)), "jaw": 4 + 4 * s_(3 * a), "ear": 14 * s_(3 * a)}), True)
    body = lambda amp, dz, lean: (lambda u: {"pel": (0, 0.014 * amp * s_(2 * PI * u), dz + 0.008 * amp * c_(4 * PI * (u - 0.3))), "pelr": (3 * amp * s_(2 * PI * u), lean, 5 * amp * c_(2 * PI * u)), "sp": (-2 * amp * s_(2 * PI * u), 0, -11 * amp * c_(2 * PI * (u - 0.03))), "nk": (0, -lean - 2 * amp * c_(4 * PI * (u - 0.2)), 5 * amp * c_(2 * PI * (u - 0.1))), "hd": (6 * amp * s_(2 * PI * u), 0, 3 * amp * c_(2 * PI * (u - 0.2))), "jaw": 4 * amp})
    f, g = C.crawl(d, 0.95, 0.84, 0.62, {"ll": 0.0, "ar": 0.06, "lr": 0.5, "al": 0.56}, 0.085, (0, 16), -8, 0, body(1.0, -0.03, 0), x0={"al": 0.0, "ar": 0.0, "ll": 0.03, "lr": 0.03}); Q["Walk"] = (0.8333, f, True, dict(g, T=0.8333)); f, g = C.crawl(d, 0.95, 0.8333, 0.62, {"ll": 0.0, "ar": 0.06, "lr": 0.5, "al": 0.56}, 0.085, (0, 16), -8, 0, body(1.0, -0.03, 0), x0={"al": 0.0, "ar": 0.0, "ll": 0.03, "lr": 0.03}); Q["Walk"] = (0.8333, f, True, g)
    pr = {"ll": 0.0, "lr": 0.09, "al": 0.48, "ar": 0.58}; f, g = C.crawl(d, 4.20, 0.4333, 0.27, pr, 0.13, (2, 18), -4, 0, lambda u: {"pel": (0.03 * s_(2 * PI * (u - 0.05)), 0, -0.05 + 0.035 * c_(2 * PI * (u - 0.86))), "pelr": (0, 11 * c_(2 * PI * (u - 0.33)), 0), "sp": (0, 16 * c_(2 * PI * (u - 0.90)), 2 * s_(2 * PI * u)), "nk": (0, -4 - 12 * c_(2 * PI * (u - 0.02)), 0), "hd": (0, -6 + 5 * c_(2 * PI * (u - 0.10)), 0), "ear": 34 + 8 * c_(2 * PI * u), "jaw": 14 + 6 * c_(2 * PI * u)}, x0={"al": 0.06, "ar": 0.10, "ll": 0.08, "lr": 0.02}); Q["Run"] = (0.4333, f, True, g)
    # ---- a rake with both hands, reared on its legs; a leap, its mouth before it
    Q["Attack1"] = (1.10, [(0, {}), (0.32, {"pel": (-0.05, 0, 0.02), "pelr": (0, -34, 0), "sp": (0, -20, 0), "nk": (0, 26, 0), "hd": (0, 20, 0), "jaw": 26, "ear": 30, "al.m": 1, "ar.m": 1, "al.b": (0.56, 0.42, 0.52), "ar.b": (0.50, -0.44, 0.56), "al.r": (0, -30, 0), "ar.r": (0, -30, 0)}), (0.41, {"pelr": (0, -37, 0), "sp": (0, -23, 0), "al.b": (0.50, 0.44, 0.60), "ar.b": (0.44, -0.46, 0.64)}), (0.56, {"pel": (0.14, 0, -0.06), "pelr": (0, -14, 0), "sp": (0, 4, 0), "nk": (0, 6, 0), "hd": (0, -4, 0), "jaw": 36, "al.m": 1, "ar.m": 1, "al.b": (0.94, 0.10, -0.02), "ar.b": (0.94, -0.08, -0.06), "al.r": (0, 24, 0), "ar.r": (0, 24, 0)}), (0.68, {"pel": (0.12, 0, -0.10), "pelr": (0, -4, 0), "sp": (0, 8, 0), "al.m": 1, "ar.m": 1, "al.b": (0.72, 0.04, -0.50), "ar.b": (0.72, -0.02, -0.54), "jaw": 20}), (0.92, {"al.m": 0, "ar.m": 0, "al.w": (0.08, 0.01, 0.02), "ar.w": (-0.03, 0.0, 0.02)}), (1.10, {})], False)
    Q["Attack2"] = (1.10, [(0, {}), (0.34, {"pel": (-0.14, 0, -0.16), "pelr": (0, 4, 0), "sp": (0, 8, 0), "nk": (0, 4, 0), "hd": (0, -10, 0), "jaw": 6, "ear": 40}), (0.42, {"pel": (-0.15, 0, -0.17), "jaw": 10}), (0.56, {"pel": (0.32, 0, 0.02), "pelr": (0, -8, 0), "sp": (0, -10, 0), "nk": (0, 6, 0), "hd": (0, -20, 0), "jaw": 46, "al.w": (0.30, 0.03, 0.12), "ar.w": (0.20, -0.03, 0.12), "ll.h": 26, "lr.h": 22}), (0.64, {"pel": (0.36, 0, -0.04), "pelr": (0, 0, 0), "nk": (0, 6, 0), "hd": (0, -6, 0), "jaw": -4, "al.w": (0.34, 0.03, 0), "ar.w": (0.24, -0.03, 0), "ll.h": 30, "lr.h": 28}), (0.76, {"pel": (0.28, 0, -0.08), "nk": (10, 6, 16), "hd": (18, -4, 12), "jaw": -4, "al.w": (0.34, 0.03, 0), "ar.w": (0.24, -0.03, 0)}), (0.88, {"nk": (-8, 4, -12), "hd": (-16, -4, -12), "jaw": 0, "al.w": (0.20, 0.02, 0.05), "ar.w": (0.12, -0.02, 0)}), (1.10, {"ll.h": 0, "lr.h": 0})], False)
    Q["Roar"] = (1.90, [(0, {}), (0.28, {"pel": (0, 0, -0.12), "nk": (0, 14, 0), "jaw": 0}), (0.60, {"pel": (-0.05, 0, -0.03), "pelr": (0, -14, 0), "sp": (0, -16, 0), "nk": (0, -18, 0), "hd": (0, -10, 0), "jaw": 48, "ear": 44})] + [(0.72 + 0.10 * i, {"nk": (8 * (-1) ** i, -18, 7 * (-1) ** i), "hd": (12 * (-1) ** i, -10, 6 * (-1) ** i), "ear": 44 - 20 * (i % 2)}) for i in range(8)] + [(1.52, {"pel": (-0.05, 0, -0.03), "pelr": (0, -13, 0), "sp": (0, -15, 0), "jaw": 44}), (1.90, {})], False)
    Q["Hit"] = (0.47, [(0, {}), (0.09, {"pel": (-0.08, 0.03, -0.11), "pelr": (-7, 4, -6), "sp": (-4, 8, -10), "nk": (0, 18, -14), "hd": (-14, 8, -10), "jaw": 30, "ear": 46}), (0.20, {"pel": (-0.05, 0.02, -0.09), "jaw": 12}), (0.47, {})], False)
    # (its arms give first, its chin and chest come down, then its hind legs, their knees falling out to the sides: it lies on its belly)
    down = {"al.w": (0.26, 0.10, 0.0), "ar.w": (0.10, -0.16, 0.0), "ll.w": (-0.16, 0.14, 0.0), "lr.w": (-0.02, -0.10, 0.0), "al.p": (-0.3, 1.6, 0), "ar.p": (-0.3, -1.6, 0), "ll.p": (0.2, 1.8, 0), "lr.p": (0.2, -1.8, 0)}
    Q["Death"] = (2.20, [(0, {}), (0.16, {"pel": (-0.05, 0, 0.0), "sp": (0, -10, 8), "nk": (0, -24, 8), "hd": (0, -16, 0), "jaw": 40, "ear": 46}), (0.48, {"pel": (0.05, -0.02, -0.16), "pelr": (4, 16, 4), "sp": (4, 10, 4), "nk": (0, -12, 8), "hd": (0, -10, 0), "jaw": 22, "al.w": (0.20, 0.08, 0), "ar.w": (0.02, -0.12, 0), "al.p": (-0.3, 1.2, 0), "ar.p": (-0.3, -1.2, 0), "fall": 0}),
                          (0.72, dict(down, **{"pel": (0.10, -0.01, -0.34), "pelr": (5, 14, 5), "sp": (3, 2, 3), "nk": (0, -6, 10), "hd": (6, -6, 4), "jaw": 26, "fall": 0.7})), (0.92, dict(down, **{"pel": (0.10, 0.02, -0.52), "pelr": (-6, 0, 6), "sp": (-2, 0, 3), "nk": (0, -8, 16), "hd": (20, -6, 8), "jaw": 20, "fall": 1})), (1.04, dict(down, **{"pel": (0.10, 0.02, -0.49), "pelr": (-7, -2, 6), "sp": (-3, -3, 3), "fall": 1})),
                          (1.20, dict(down, **{"pel": (0.10, 0.03, -0.53), "pelr": (-8, 0, 6), "sp": (-3, 0, 3), "nk": (0, -10, 20), "hd": (28, -6, 10), "jaw": 12, "fall": 1})), (2.20, dict(down, **{"pel": (0.10, 0.03, -0.53), "pelr": (-8, 0, 6), "sp": (-3, 1, 3), "nk": (0, -10, 24), "hd": (34, -5, 12), "jaw": 8, "ear": 24, "fall": 1}))], False, None, True)
    d.blows = {"Attack1": ("reach", grip(d, "hand_l", "hand_r"), 0.44, 0.78), "Attack2": ("reach", grip(d, "head", "jaw"), 0.45, 0.76)}; return Q


def sentry_moves(d):
    s_, c_ = math.sin, math.cos; Q = {}; w = lambda f: C.swing(d, f)
    Q["Idle"] = (6.0, w(lambda a: {"yaw": 24 * s_(a) + 5 * s_(3 * a), "tilt": 3 * s_(2 * a)}), True)
    Q["Aim"] = (1.2, w(lambda a: {"yaw": 0.5 * s_(3 * a) + 0.3 * s_(5 * a), "tilt": 0.5 * s_(2 * a) + 0.3 * s_(7 * a)}), True)          # (its barrels held on what it is after: the game turns the swivel)
    def burst(t0, n, gap): return [(t0 + gap * i + o, {"rec": r, "tilt": u}) for i in range(n) for o, r, u in ((0.0, 0.0, 0.0), (0.033, 0.050, -1.2), (gap * 0.75, 0.004, 0.0))]
    Q["Attack1"] = (0.90, [(0, {}), (0.10, {"tilt": 1.5})] + burst(0.20, 3, 0.12) + [(0.62, {"rec": 0, "tilt": 0}), (0.90, {})], False); Q["Attack2"] = (1.60, [(0, {}), (0.12, {"tilt": 2}), (0.26, {"tilt": -1})] + burst(0.40, 7, 0.11) + [(1.22, {"rec": 0, "tilt": 0}), (1.60, {})], False); d.release = {"Attack1": 0.20, "Attack2": 0.40}
    Q["Roar"] = (1.40, [(0, {}), (0.25, {"tilt": 14, "yaw": -10}), (0.50, {"tilt": -16, "yaw": 0, "lid": 26}), (0.62, {"rec": 0.05}), (0.74, {"rec": 0, "lid": 0}), (0.86, {"rec": 0.05}), (0.98, {"rec": 0}), (1.10, {"tilt": 0}), (1.40, {})], False)
    Q["Hit"] = (0.43, [(0, {}), (0.07, {"yaw": 13, "tilt": -7, "lean": 3}), (0.16, {"yaw": -6, "tilt": 4, "lean": -1.5}), (0.27, {"yaw": 2.5, "tilt": -1.5, "lean": 0}), (0.43, {})], False)
    Q["Death"] = (2.20, [(0, {}), (0.12, {"yaw": 26, "tilt": -14, "lean": 5, "lid": 40}), (0.36, {"yaw": -30, "tilt": -20, "lean": -4, "lid": 70}), (0.62, {"yaw": 18, "tilt": -6, "lean": 4, "lid": 60}), (0.90, {"yaw": 34, "tilt": 10, "lean": 12, "sag": 0.015, "lid": 74}), (1.14, {"yaw": 40, "tilt": 33, "lean": 15, "sag": 0.022, "lid": 60}), (1.28, {"tilt": 26}), (1.44, {"tilt": 32, "lean": 15}), (2.20, {"yaw": 41, "tilt": 33, "lean": 16, "sag": 0.022, "lid": 64, "rec": 0.02})], False, None, True); d.blows = {}; return Q


def spider_moves(d):
    s_, c_ = math.sin, math.cos; w = lambda f: C.swing(d, f); Q = {}; keys = [n + s for n, *_ in LEGS6 for s, _ in SIDES]
    Q["Idle"] = (2.4, w(lambda a: {"pel": (0.004 * s_(a), 0.008 * s_(a), 0.010 * s_(2 * a)), "pelr": (1.2 * s_(a), 1.0 * s_(2 * a), 1.5 * s_(a)), "hd": (0, 6 * s_(2 * a), 22 * s_(a) * abs(s_(a))), "jaw": 4 * s_(4 * a)}), True)
    ph = {"fl": 0.0, "mr": 0.02, "bl": 0.04, "fr": 0.5, "ml": 0.52, "br": 0.54}; bd = lambda amp, dz, lean: (lambda u: {"pel": (0, 0.006 * amp * s_(2 * PI * u), dz + 0.006 * amp * c_(4 * PI * (u - 0.3))), "pelr": (1.5 * amp * s_(2 * PI * u), lean, 1.5 * amp * c_(2 * PI * u)), "hd": (0, -lean, -1.5 * amp * c_(2 * PI * u)), "jaw": 0})
    f, g = C.crawl(d, 0.90, 0.50, 0.58, ph, 0.075, (0, 0), 0, 0, bd(1.0, 0.0, 0)); Q["Walk"] = (0.50, f, True, g); f, g = C.crawl(d, 3.60, 0.2333, 0.46, ph, 0.085, (0, 0), 0, 0, bd(1.4, -0.02, 3)); Q["Run"] = (0.2333, f, True, g)
    # ---- a spring with its blades; it rears and strikes with its forelegs
    Q["Attack1"] = (1.00, [(0, {}), (0.30, {"pel": (-0.10, 0, -0.10), "pelr": (0, -4, 0), "hd": (0, 6, 0), "jaw": -30}), (0.38, {"pel": (-0.11, 0, -0.11), "jaw": -34}), (0.50, {"pel": (0.24, 0, 0.05), "pelr": (0, 8, 0), "hd": (0, 10, 0), "jaw": -10, "fl.w": (0.18, 0.02, 0.10), "fr.w": (0.18, -0.02, 0.10)}), (0.58, {"pel": (0.27, 0, 0.0), "pelr": (0, 10, 0), "hd": (0, 12, 0), "jaw": 24, "fl.w": (0.22, 0.02, 0), "fr.w": (0.22, -0.02, 0)}), (0.72, {"pel": (0.18, 0, -0.03), "jaw": 10, "fl.w": (0.22, 0.02, 0), "fr.w": (0.22, -0.02, 0)}), (0.86, {"fl.w": (0.08, 0.01, 0.05), "fr.w": (0.08, -0.01, 0.05)}), (1.00, {})], False)
    Q["Attack2"] = (1.10, [(0, {}), (0.34, {"pel": (-0.08, 0, 0.06), "pelr": (0, -26, 0), "hd": (0, 16, 0), "fl.m": 1, "fr.m": 1, "fl.b": (0.62, 0.30, 0.62), "fr.b": (0.62, -0.30, 0.62), "jaw": -20}), (0.44, {"pelr": (0, -29, 0), "fl.b": (0.56, 0.32, 0.70), "fr.b": (0.56, -0.32, 0.70)}), (0.56, {"pel": (0.10, 0, -0.01), "pelr": (0, 2, 0), "hd": (0, 2, 0), "fl.m": 1, "fr.m": 1, "fl.b": (0.95, 0.06, -0.10), "fr.b": (0.95, -0.06, -0.10), "jaw": 0}), (0.70, {"pel": (0.10, 0, -0.03), "pelr": (0, 5, 0), "fl.m": 1, "fr.m": 1, "fl.b": (0.86, 0.10, -0.34), "fr.b": (0.86, -0.10, -0.34)}), (0.94, {"fl.m": 0, "fr.m": 0, "fl.w": (0.06, 0.01, 0.04), "fr.w": (0.06, -0.01, 0.04)}), (1.10, {})], False)
    Q["Roar"] = (1.40, [(0, {}), (0.24, {"pel": (0, 0, -0.14), "hd": (0, 14, 0)}), (0.50, {"pel": (-0.02, 0, 0.07), "pelr": (0, -10, 0), "hd": (0, -8, 0), "jaw": -36})] + [(0.60 + 0.09 * i, {"jaw": -36 + 40 * (i % 2), "hd": (6 * (-1) ** i, -8, 0)}) for i in range(6)] + [(1.12, {"pel": (-0.02, 0, 0.06), "pelr": (0, -9, 0), "jaw": 0}), (1.40, {})], False)
    Q["Hit"] = (0.43, [(0, {}), (0.08, {"pel": (-0.08, 0.03, -0.07), "pelr": (-9, -6, -8), "hd": (0, -12, 14), "jaw": -16}), (0.18, {"pel": (-0.05, 0.02, -0.06), "pelr": (3, 2, -2)}), (0.43, {})], False)
    curl = {q: (0.12 * V(d.j[q][3]).x, 0.12 * V(d.j[q][3]).y, -0.46) for q in keys}; air = {q: (0.62 * V(d.j[q][3]).x, 0.62 * V(d.j[q][3]).y, 0.35) for q in keys}; d.rigid_fall = True
    Q["Death"] = (1.90, [(0, {}), (0.14, dict({"pel": (-0.04, 0, 0.10), "pelr": (6, -10, 0), "jaw": -30})), (0.22, dict({"pel": (-0.05, 0.04, 0.12), "pelr": (-16, -6, 4), "fall": 0.2}, **{q + ".m": 1 for q in keys}, **{q + ".b": air[q] for q in keys})), (0.34, dict({"pel": (-0.06, 0.10, -0.02), "pelr": (-60, 0, 12), "fall": 0.8}, **{q + ".m": 1 for q in keys}, **{q + ".b": air[q] for q in keys})), (0.60, dict({"pel": (-0.06, 0.20, -0.26), "pelr": (-170, 0, 18), "fall": 1}, **{q + ".m": 1 for q in keys}, **{q + ".b": air[q] for q in keys})), (0.74, dict({"pelr": (-164, 0, 18), "fall": 1}, **{q + ".b": (0.9 * air[q][0], 0.9 * air[q][1], 0.0) for q in keys})), (0.92, dict({"pelr": (-176, 0, 18), "fall": 1}, **{q + ".b": curl[q] for q in keys})), (1.10, dict({"fall": 1}, **{q + ".b": tuple(np.array(curl[q]) * (0.92 if i % 2 else 1.10)) for i, q in enumerate(keys)})), (1.30, dict({"fall": 1}, **{q + ".b": curl[q] for q in keys})), (1.90, dict({"pel": (-0.06, 0.20, -0.26), "pelr": (-177, 0, 18), "hd": (0, 14, 0), "jaw": 6, "fall": 1}, **{q + ".m": 1 for q in keys}, **{q + ".b": curl[q] for q in keys}))], False, None, True)
    d.blows = {"Attack1": ("reach", grip(d, "jaw"), 0.42, 0.72), "Attack2": ("reach", grip(d, "foot_fl", "foot_fr"), 0.45, 0.74)}; return Q


MU.MOVES = {"Dweller": dweller_moves, "Nailer": nailer_moves, "Warden": warden_moves, "Chained": chained_moves, "Blind": blind_moves, "Spore": spore_moves, "Sentry": sentry_moves, "Spider": spider_moves}
MU.LIMITS = dict(MU.LIMITS, reach_least_cm={"Dweller": 95, "Nailer": 85, "Warden": 80, "Chained": 190, "Blind": 85, "Spore": 75, "Sentry": 0, "Spider": 70}, death_height_most_cm={"Dweller": 75, "Nailer": 75, "Warden": 95, "Chained": 110, "Blind": 60, "Spore": 75, "Sentry": 145, "Spider": 95}, through_cm=4.0, hold_cm=2.5)


def through(d, ps, step=3):
    """how deep an arm, a hand or what it holds goes into the trunk, the head or a leg (its own upper arm and what it is worn on aside), cm: each point carried back into
    the rest of the bone it might be in and asked of that bone's own shapes: (the worst, its frame, what, into what)"""
    P = d.co; own = d.own; worst = (0.0, 0, "", ""); hands = [n for n in d.rig.order if n.startswith(("forearm", "hand", "fingers", "chain"))]; into = [n for n in d.rig.order if n.startswith(("spine", "pelvis", "head", "thigh", "shin"))]
    if d.name in ("Blind", "Spider"): hands = [n for n in d.rig.order if n.startswith(("forearm", "hand", "shin", "foot", "thigh"))]; into = [n for n in d.rig.order if n.startswith(("spine", "pelvis", "head"))]
    idx = np.nonzero(np.isin(own, hands))[0]
    if not len(idx) or d.name == "Sentry": return worst
    skip = (d.f(P[idx].astype(F32), lambda q: q["bone"] in into) < 0.012) if d.name in ("Blind", "Spider") else np.zeros(len(idx), bool); idx = idx[~skip]; only = {n: (lambda q, n=n: q["bone"] == n) for n in into}
    for i in range(0, len(ps), step):
        X = C.skin(d, ps[i], idx)
        for n in into:
            R = np.array(ps[i].R[n]); Q = ((X - np.array(ps[i].P[n])) @ R + np.array(d.h(n))).astype(F32); e = d.f(Q, only[n]); j = int(e.argmin())
            if -e[j] * 100 > worst[0]: worst = (round(float(-e[j]) * 100, 1), i, str(own[idx[j]]), n)
    return worst


def animate(d):
    ready(d); out, rec, bad = MU.animate(d); L = MU.LIMITS
    for n, ps in out.items():
        t = through(d, ps); rec[n]["through"] = list(t); F.log(d.name, n, "through", t); hold = max((p.err.get("hold", 0.0) for p in ps), default=0) * 100; lim = L["through_cm"] * max(1.0, d.K) + (3.0 if n == "Death" else 0)
        if t[0] > lim: bad.append(f"{n}: {t[2]} {t[0]} cm into {t[3]} at frame {t[1]}")
        if hold: rec[n]["hold_cm"] = round(hold, 2)
        if hold > L["hold_cm"] and n != "Death": bad.append(f"{n}: the hand {hold:.1f} cm off its grip")
        if n == "Death":
            X = C.skin(d, ps[-1], np.arange(0, len(d.co), 3)); own = d.own[::3].astype(str); rec[n]["lies_cm"] = {k_: [round(float(X[m, 2].min()) * 100, 1), round(float(X[m, 2].max()) * 100, 1)] for k_ in dict.fromkeys(own) for m in (own == k_,)}; F.log(d.name, "lies (each part's least and most height)", json.dumps(rec[n]["lies_cm"]))
            if d.name != "Sentry":          # (a body that lies rests on its trunk, not on its knees and hands)
                low = {k_: v_[0] for k_, v_ in rec[n]["lies_cm"].items() if k_.startswith(("spine", "pelvis"))}; [bad.append(f"Death: {k_} hangs {v_} cm over the floor") for k_, v_ in low.items() if min(low.values()) > 7 * d.K or (v_ > 24 * d.K and k_ in ("pelvis", "spine_03"))]
        if n in getattr(d, "release", {}): i = round(d.release[n] * 30); rec[n]["release_s"] = round(i / 30, 3)
        if n in getattr(d, "release", {}) and hasattr(d, "muzzle"):
            b = {"Nailer": "hand_r", "Spore": "spine_03"}.get(d.name, "barrels"); i = round(d.release[n] * 30); a = ps[i].at(b, d.muzzle); w = ps[i].R[b] @ V(getattr(d, "muzzle_way", (1, 0, 0))); rec[n].update(muzzle_cm=[round(x * 100, 1) for x in a], muzzle_way=[round(x, 3) for x in w], muzzle_bone=b)
    return out, rec, bad


def write_foe(d, ps, rec, files):
    b = {n: C.bases(p) for n, p in ps.items()}; act = R31.key(d.rig.arm, "check", b["Attack1"]); n = len(ps["Attack1"]) - 1; dr = C.drawn_check(d, act, ps["Attack1"], (0, n // 3, n // 2, n)); jo = R31.joints(d.rig, R31.matrices(d.rig, act, 1))
    if dr > MU.LIMITS["drawn_cm"] or jo[0] > MU.LIMITS["joint_cm"]: F.log("PAST A LIMIT", d.name, "drawn", dr, "joints", jo); return False
    fbx = os.path.join(MU.KITS, "SK_" + d.rig.name + ".fbx"); C.write(d.rig, fbx, b); lo, hi = d.co.min(0) * 100, d.co.max(0) * 100; heads = {k: [round(x * 100, 1) for x in v] for k, v in d.rig.head.items()}; back = R31.read_back(fbx); D = json.load(open(RECORD, encoding="utf-8")) if os.path.exists(RECORD) else {}
    D["_"] = {"units": "cm, degrees, seconds at 30 frames a second", "frame": "the front +X, the left +Y, up +Z, standing on z 0; in Unreal (x, -y, z)", "normal": "T_*_N.png is OpenGL's (green up): flip the green channel in Unreal", "orm": "red occlusion, green roughness, blue metal; T_*_E.png the glow, black where none", "through": "how deep (cm) an arm or what it holds goes into the trunk or a leg, at which frame, what, into what", "limits": MU.LIMITS}
    D[d.name] = {"fbx": "kits/" + os.path.basename(fbx), "slot": "M_" + MU.PRE + d.name, "maps": sorted("tex/" + os.path.basename(p) for p in files.values()), "size_cm": [round(float(x), 1) for x in hi - lo], "box_cm": [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]], "triangles": d.rig.tris, "bones": heads, "drawn_cm": dr, "joint_cm": jo[0], "read_back": back, "clips": rec}
    json.dump(D, open(RECORD, "w", encoding="utf-8", newline="\n"), indent=1); F.log("BUNKER FOE written", d.name, fbx, back["triangles"], "triangles", back["root"], len(back["takes"]), "takes", back["box"]); return True


def lineup(out):
    """the eight as their FBX files hold them, in their Idle, beside a figure of 180 cm"""
    bpy.ops.wm.read_factory_settings(use_empty=True); F.studio(); F.figure((0.0, 0.0)); y = {"Dweller": 1.35, "Warden": 2.75, "Chained": 4.65, "Nailer": -1.35, "Spore": -2.75, "Sentry": -4.25, "Blind": -5.85, "Spider": -7.45}
    for n in y:
        fbx = os.path.join(MU.KITS, f"SK_{MU.PRE}{n}.fbx")
        if not os.path.exists(fbx): F.log("NOT THERE", fbx); continue
        was = set(bpy.data.objects); acts = set(bpy.data.actions); bpy.ops.import_scene.fbx(filepath=fbx); new = [o for o in bpy.data.objects if o not in was]; arm = next(o for o in new if o.type == "ARMATURE"); act = next(a for a in bpy.data.actions if a not in acts and "Idle" in a.name); R31.use(arm, act); e = bpy.data.objects.new("at_" + n, None); bpy.context.collection.objects.link(e); e.location.y = y[n]; arm.parent = e; files = {k: os.path.join(MU.TEX, f"T_{MU.PRE}{n}_{k}.png") for k in ("D", "N", "ORM", "E")}; m = F.look_material("look_" + n, {k: p for k, p in files.items() if os.path.exists(p)})
        for o in new:
            if o.type == "MESH": o.data.materials.clear(); o.data.materials.append(m)
    bpy.context.scene.frame_set(0); F.shoot(os.path.join(out, "lineup.png"), (0, -1.4, 1.25), 4, 28.0, 0.05, (2800, 760)); F.log("lineup")


def main():
    assert OUT, "bunkerfoes34.py -- <out> ..."; R = MU.RENDER; [os.makedirs(p, exist_ok=True) for p in (MU.KITS, MU.TEX, *([R] if R else []))]
    if "--lineup" in ARGS: lineup(R); return
    for n in ONLY:
        bpy.ops.wm.read_factory_settings(use_empty=True); d = MU.MAKE[n](); prep(d)
        if MU.CLAY: MU.clay(d, R); continue
        MU.assemble(d); names = {k: os.path.join(MU.TEX, f"T_{MU.PRE}{n}_{k}.png") for k in ("D", "N", "ORM", "E")}
        if MU.NOBAKE: files = {k: p for k, p in names.items() if os.path.exists(p)}
        else: files, _ = MU.paint(d)
        if files: F.look_material("M_" + MU.PRE + n, files)
        if R and not MU.NOVIEWS and files: MU.views(d, R, files)
        if MU.NOCLIPS: continue
        ps, rec, bad = animate(d)
        if R: MU.clip_sheets(d, R, ps)
        for b in bad: F.log("PAST A LIMIT", n, b)
        if bad or "--dry" in ARGS: F.log(n, "NOT WRITTEN"); continue
        write_foe(d, ps, rec, files)


if __name__ == "__main__": main()
