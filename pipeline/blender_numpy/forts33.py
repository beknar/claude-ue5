"""The list of 2026-12-26, PR 6 and PR 7: the wasteland's scrap buildings: the raiders' fort (a wall with a firing walk, its stair, a gatehouse and
its leaf, a tower to climb, the bunkhouse, the boss's hall, the workshop, the cookhouse and what stands in them), the scavengers' camp (homes of a
container, of cars, of pallets under a tarp, the market stand, the healer's tent, the still, the garden, the shed, the mast, the kitchen) and the
wasteland villages' houses, water tower, stalls, wall and gate. Built with wasteart32.py's and placeskit32.py's shapes on list 32's own atlases
(W32_Scrap, W32_Cars, W32_House, W32_Plane, W32_Road, W32_Wood); no picture of its own.

    & "C:\\Program Files\\Blender Foundation\\Blender 5.1\\blender.exe" -b -t 4 -P pipeline/blender_numpy/forts33.py -- [fbx dir] [texture dir] [--only a,b] [--render dir]

Writes SM_W33_<Name>.fbx into claude_ue5/SourceArt/list33/fbx33 (ignored) and the measures into claude_ue5/SourceArt/list33/forts33.json.

- A piece: the front +X, the origin the middle of its foot at the ground, z 0 (a leaf's: its hinge; the wind pump's wheel's: its hub). Lists in the
  json are Unreal's centimetres, yaws Unreal's degrees (0: +X, 90: +Y).
- Everything that stands on the ground goes on down to z -70 cm under its edge (the props -10), and a doorway's step runs on down as a ramp to
  -70: the ground under a building may fall 4 in 100.
- A leaf runs along Unreal's -Y from its hinge, its outer face +X, as list 32's village leaves do; `width` is signed so, `open_yaw` how it opens.
- "checks" are measured on the finished mesh: a body 70 cm wide and 180 cm high walked along each way in 5 cm steps, climbing 45 cm at most
  (`ways`), pushed outward from the places it could fall off (`holds`), a doorway's clear width and height by rays, the room's floor and ceiling
  on a grid, rays from the room's middle that find a way out other than its door and windows (`leaks`), the beds' and posts' places."""
import json, math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import placeskit32 as P
import wasteart32 as W
from wasteart32 import (V, K, J, PI, T4, Rx, Ry, Rz, rad, put, place, flatten, tube, bar, lathe, quad, spike, sweep, chunk, tree, world, ue, corr, tyre_, car_door, facing, clad, grain, barbed, wheel_lite, seat, wire,
                        PRED, PYEL, PBLU, POLI, PCRE, PWHI, RUST, STEEL, IRON, RUBBER, GLASS, LENS, CHEQ, CORR, PLANK, JUNK, HAZ, CLOTH, COAL, BRICK, CONC, DIRT, GALV, HULL, HGREY, PIN, HBAND, PFLOOR, TORN, BOARDS, LINO)

HERE = os.path.dirname(os.path.abspath(__file__)); KIT = "forts33"
P.ART = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list33"))
if not (P.ARGS and not P.ARGS[0].startswith("--")): P.OUT = os.path.join(P.ART, "fbx33")
RECORD = os.path.join(P.ART, KIT + ".json"); RENDER, P.RENDER = P.RENDER, None                                              # (pictured here, after the checks, the rooms lit)
CLOTHB = "canvas"; SKIRT = -.70; ZF = .15; RING = 24.0
WAVE = .13; DW, DH = 1.26, 2.28                                                            # (every doorway)
PAINTS = [RUST, RUST, PBLU, PCRE, POLI, PRED, PYEL, STEEL]
S_ = ["W32_Scrap", "W32_Cars", "W32_House"]


# ================================================================================================ the shapes
def hexa(lo, hi, mat):
    """a closed solid of four points below and the four over them"""
    bm = bmesh.new(); a, b = [bm.verts.new(V(p)) for p in lo], [bm.verts.new(V(p)) for p in hi]; bm.faces.new(a); bm.faces.new(b)
    for k in range(4): bm.faces.new([a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]])
    return K.uv_box(K.link(bm, "hexa", mat, False), mat)


def blk(x0, x1, y0, y1, z0, z1, mat): return hexa([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], mat)
def lie(x0, x1, y0, y1, z0, z1, mat=PLANK): return grain(blk(x0, x1, y0, y1, z0, z1, mat))          # (a timber lying along y)
def beam(a, b, w=.10, h=None, mat=PLANK): return grain(bar(a, b, w, h or w, mat))


def on(M, make):
    """what make() builds about the origin, set by M"""
    have = set(bpy.data.objects); r = make(); [place(o, M) for o in [o for o in bpy.data.objects if o not in have]]; return r


def nail(F, spec, x=.03, small=1.0): on(F, lambda: clad(0, 0, 0, 0, spec, x, small))                 # (wasteart32's patches: doors, bonnets, plates)


def pads(b=None, down=SKIRT):
    """each thing standing on the ground (outside the box b: x0, x1, y0, y1) carried on down to `down` in the outline of its own foot"""
    bpy.context.view_layer.update()
    for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
        c = world(o); lo, hi = c.min(0), c.max(0); m = (lo + hi) / 2; q = sorted({(round(p[0], 3), round(p[1], 3)) for p in c[c[:, 2] < lo[2] + .05].tolist()})
        if not down + .005 < lo[2] < .06 or lo[2] < -.12 or not .10 < hi[2] - lo[2] < 1.9 or len(q) < 3 or (b and b[0] < m[0] < b[1] and b[2] < m[1] < b[3]): continue
        turn = lambda a, b_, p: (b_[0] - a[0]) * (p[1] - a[1]) - (b_[1] - a[1]) * (p[0] - a[0]); H = []
        for run in (q, q[::-1]):
            k = []
            for p in run:
                while len(k) > 1 and turn(k[-2], k[-1], p) <= 1e-5: k.pop()
                k.append(p)
            H += k[:-1]
        e = np.ptp(np.array(H), 0) if len(H) > 2 else [0, 0]; mid = np.mean(H, 0)
        if min(e) < .02 or max(e) > 1.3: continue
        H = [mid + (np.array(p) - mid) * (1 - .008 / max(.05, float(np.linalg.norm(np.array(p) - mid)))) for p in H]; W.solid([(p[0], p[1], down) for p in H], (0, 0, lo[2] + .012 - down), o.data.materials[0].name[4:])


class Wall:
    """a wall from a to b, its outside on the right of that way: a closed core of thickness t with holes (u0, u1, z0, z1), under a top (a height or
    a function of u, straight between `breaks`), and a skin of scrap over its outer face from zs up"""
    def __init__(s, a, b, z0, top, holes=(), t=.07, core=PLANK, skin="mix", breaks=(), seed=1, zs=None, rag=.0, paint=RUST, kinds=("corr", "corr", "corr", "flat", "plank")):
        a, b = V((*a, 0)), V((*b, 0)); d = (b - a).normalized(); s.L = L = (b - a).length; n = V((d.y, -d.x, 0)); s.F = Matrix(((n.x, d.x, 0, a.x), (n.y, d.y, 0, a.y), (0, 0, 1, 0), (0, 0, 0, 1))); s.t = t; s.holes = holes
        s.top = top if callable(top) else (lambda u: top); s.rng = random.Random(seed); s.o = (core, skin, rag, paint, kinds); s.zs = z0 if zs is None else zs; s.k = 0
        cols = sorted({0.0, L, *breaks, *[q for h in holes for q in h[:2]]})
        for u0, u1 in zip(cols, cols[1:]):
            z = z0
            for h in sorted([h for h in holes if h[0] < u1 - 1e-4 and h[1] > u0 + 1e-4], key=lambda h: h[2]):
                if h[2] > z + .01: s.fill(u0, u1, z, lambda u, q=h[2]: q)
                z = h[3]
            s.fill(u0, u1, z, s.top)

    def fill(s, u0, u1, z, top):
        core, skin, rag, paint, kinds = s.o; e0, e1 = u0 + .004 * (u0 < 1e-4), u1 - .004 * (u1 > s.L - 1e-4); q = lambda x, u, z_: s.F @ V((x, u, z_)); t = s.t
        if min(top(u0), top(u1)) < z + .01 and max(top(u0), top(u1)) < z + .02: return
        hexa([q(-t, e0, z), q(0, e0, z), q(0, e1, z), q(-t, e1, z)], [q(-t, e0, max(z + .002, top(e0))), q(0, e0, max(z + .002, top(e0))), q(0, e1, max(z + .002, top(e1))), q(-t, e1, max(z + .002, top(e1)))], core)
        z = max(z, s.zs)
        if skin == "none": return
        n = max(1, round((u1 - u0) / .85)); w = (u1 - u0) / n
        for i in range(n):
            c = u0 + (i + .5) * w; h = min(top(c - w / 2), top(c + w / 2)) - z - .01 + (s.rng.uniform(-.09, .09) if rag and top is s.top else 0); s.k += 1; x = .024 + .016 * (s.k % 2)
            if h < .10: continue
            kind = skin if skin in ("corr", "plank", "flat", "box") else s.rng.choice(kinds)
            if w < .20 or (h < .30 and kind != "box"): kind = "flat"
            if kind == "box": place(corr(w, h, paint, waves=max(1, round(w / .27)), nv=1), s.F @ T4((x, c, z)) @ Matrix.Diagonal((1.7, 1, 1, 1)))
            elif kind == "corr": place(corr(w + (.05 if n > 1 and 0 < i < n - 1 else 0), h, waves=max(1, round(w / WAVE)), nv=1, rag=rag * .4, seed=s.k), s.F @ T4((x, c, z)))
            elif kind == "flat": place(blk(-.008, .010, -w / 2 + .004, w / 2 - .004, 0, h, paint if skin == "flat" else s.rng.choice(PAINTS)), s.F @ T4((x - .010, c, z)))
            else:
                m = max(1, round(w / .20)); [place(blk(-.012, .012, -w / m / 2 + .004, w / m / 2 - .004, 0, h - s.rng.uniform(0, .05 if h > .8 else 0), PLANK), s.F @ T4((.016 + .006 * (j % 2), c - w / 2 + (j + .5) * w / m, z))) for j in range(m)]

    def frame(s, h, mat=PLANK, bars=0, sill=False, w=.09, proud=.075, shutter=None):
        """a hole's timbers, outside its clear way; bars in it; a shutter propped open over it"""
        (u0, u1, z0, z1), e = h, .004; f = lambda *a: place(blk(*a, mat), s.F); f(-s.t - .015, proud, u0 - w, u0 + e, z0 - (e if not sill else .03), z1 + .001); f(-s.t - .015, proud, u1 - e, u1 + w, z0 - (e if not sill else .03), z1 + .001); place(lie(-s.t - .015, proud + .012, u0 - w - .04, u1 + w + .04, z1 - e, z1 + w, mat), s.F)
        if sill: place(lie(-s.t - .03, proud + .05, u0 - w - .03, u1 + w + .03, z0 - .07, z0 + e, mat), s.F)
        for k in range(bars): u = u0 + (u1 - u0) * (k + 1) / (bars + 1); put([bar((.0, u, z0 - .01), (.0, u, z1 + .01), .022, .022, RUST)], s.F)
        if shutter:
            H = z1 - z0; a = rad(56); place(corr(u1 - u0 + .10, H, CORR, waves=round((u1 - u0) / .13), nv=1) if shutter == CORR else quad((0, -(u1 - u0) / 2 - .05, 0), (0, (u1 - u0) / 2 + .05, 0), (0, (u1 - u0) / 2 + .05, H), (0, -(u1 - u0) / 2 - .05, H), .014, shutter, 0, .008, .5), s.F @ T4((proud + .02, (u0 + u1) / 2, z1 + .02)) @ Ry(PI - a))
            for u in (u0 + .04, u1 - .04): put([bar((proud, u, z0 + .10), (proud + H * .86 * math.sin(a), u, z1 - H * .86 * math.cos(a)), .02, .02, IRON)], s.F)


class Hut:
    """a closed box of a building: its footing down to SKIRT, floor at ZF, four walls (front +x, left +y, back, right), and its doorway; the roof is
    laid apart. zx: the roof's underside at x (straight between `breaks`). Holes: side -> [(middle, width, z0, z1)] in the building's own x or y"""
    def __init__(s, x0, x1, y0, y1, zx, holes=None, door=None, floor=PLANK, foot=CONC, breaks=(), posts=PLANK, dh=DH, dw=DW, seed=1, sides=None, t=.07, **k):
        s.b = (x0, x1, y0, y1); s.zx = zx if callable(zx) else (lambda x: zx); H = {q: list((holes or {}).get(q, [])) for q in ("front", "left", "back", "right")}; s.door = door; s.w = {}; s.t = t; s.high = 0
        if door is not None: H["front"].append((door, dw, ZF - .02, ZF + dh))
        s.H = H; blk(x0 - .06, x1 + .06, y0 - .06, y1 + .06, SKIRT, ZF - .03, foot); lie(x0 + .01, x1 - .002, y0 + .01, y1 - .01, ZF - .03, ZF, floor)
        to = {"front": lambda c, w: (c - w / 2 - y0, c + w / 2 - y0), "left": lambda c, w: (x1 - c - w / 2, x1 - c + w / 2), "back": lambda c, w: (y1 - c - w / 2, y1 - c + w / 2), "right": lambda c, w: (c - w / 2 - x0, c + w / 2 - x0)}
        E = {"front": ((x1, y0), (x1, y1), lambda u: s.zx(x1)), "left": ((x1, y1), (x0, y1), lambda u: s.zx(x1 - u)), "back": ((x0, y1), (x0, y0), lambda u: s.zx(x0)), "right": ((x0, y0), (x1, y0), lambda u: s.zx(x0 + u))}
        for i, (q, (a, b, top)) in enumerate(E.items()):
            hs = [(*to[q](c, w), z0, z1) for c, w, z0, z1 in H[q]]; br = [x1 - v if q == "left" else v - x0 for v in breaks] if q in ("left", "right") else ()
            s.w[q] = Wall(a, b, ZF - .02, top, hs, breaks=br, seed=seed * 10 + i, t=t, **{**k, **((sides or {}).get(q, {}))})
        if door is not None: s.w["front"].frame((*to["front"](door, dw), ZF, ZF + dh))
        if posts:
            for x, y in ((x0, y0), (x0, y1), (x1, y0), (x1, y1)): sx, sy = (1 if x > x0 else -1), (1 if y > y0 else -1); blk(x - .07 + .02 * sx, x + .07 + .02 * sx, y - .07 + .02 * sy, y + .07 + .02 * sy, ZF - .025, s.zx(x) - .003, posts)

    def wins(s, side, bars=2, shutter=None, only=None, **k):
        for i, h in enumerate(s.w[side].holes):
            if h[2] > ZF + .3 and (only is None or i == only): s.w[side].frame(h, bars=bars, sill=True, shutter=shutter, **k)

    def step(s, w=None, land=.55, mat=PLANK, x=None, y=None): ramp((s.b[1] if x is None else x) + .06, s.door if y is None else y, w or DW + .30, land, mat)

    def rec(s, leaf="Door_Tin", **k):
        pads(s.b); x0, x1, y0, y1 = s.b; t = s.t; zc = min(s.zx(x0 + t), s.zx(x1 - t)); r = dict(room=room(x0 + t, y0 + t, x1 - t, y1 - t, ZF, zc), **k)
        o = [(q, c - w / 2, c + w / 2, a, b) for q, hs in s.H.items() for c, w, a, b in hs]; r["_box"] = (s.b, s.high or max(s.zx(x0), s.zx(x1), s.zx(0)) + .03, o, [((x0 + x1) / 2, (y0 + y1) / 2, 1.6), (x0 + .7, y0 + .7, 1.5), (x1 - .7, y1 - .7, 1.5)])
        if s.door is not None: r["doors"] = [door_(leaf, x1, s.door)]; r.setdefault("_way", {"in": [(x1 + 1.6, s.door), (x1 - .7, s.door), ((x0 + x1) / 2, (y0 + y1) / 2)]})
        return r


def room(x0, y0, x1, y1, z, zc): return {"x0": round(x0 * 100, 1), "y0": round(-y1 * 100, 1), "x1": round(x1 * 100, 1), "y1": round(-y0 * 100, 1), "floor_z": round(z * 100, 1), "ceiling_z": round(zc * 100, 1)}
def door_(leaf, x, y, w=DW, h=DH): return {"leaf": "SM_W33_" + leaf if leaf else None, "hinge": ue((x - .035, y - w / 2, ZF)), "width": -round(w * 100, 1), "height": round(h * 100, 1), "yaw": 0, "open_yaw": 90, "_x": x - .035, "_y": y, "_w": w, "_h": h}
def ramp(x, y, w, land, mat=PLANK):
    """the doorstep: level from the doorway, then down one in two under the ground to SKIRT"""
    a, b, z = x - .05, x + land, ZF - .012; e = b + (z - SKIRT) * 2; q = [(a, z), (b, z), (e, SKIRT), (a, SKIRT)]; o = W.solid([(p, y - w / 2, r) for p, r in q], (0, w, 0), mat); grain(o); return o


def tin(x0, x1, y0, y1, z0, z1, over=(.30, .30, .30), mat=CORR, under=PLANK, seed=1, t=.05, other=(RUST, CORR, CORR, CORR, CORR, PBLU)):
    """a roof's plane: its underside at z0 over x0 and z1 over x1, boards under sheets of iron; over: past x0, x1 and both ends of y. Gives z(x) of its top"""
    k = (z1 - z0) / (x1 - x0); a, b, c, d = x0 - over[0], x1 + over[1], y0 - over[2], y1 + over[2]; f = lambda x: z0 + (x - x0) * k; rng = random.Random(seed)
    hexa([(a, c, f(a)), (b, c, f(b)), (b, d, f(b)), (a, d, f(a))], [(a, c, f(a) + t), (b, c, f(b) + t), (b, d, f(b) + t), (a, d, f(a) + t)], under); L = math.hypot(b - a, (b - a) * k); up = 1 if k >= 0 else -1; ca, sa = (b - a) / L, (b - a) * k / L
    m = max(1, math.ceil(L / 3.4)); n = max(1, round((d - c) / .92)); w = (d - c) / n
    for i in range(n):
        for j in range(m):
            l = L / m + .10 * (m > 1); s0 = L / m * j - (.05 if j else 0) + rng.uniform(-.03, .03); lift = .024 + .034 * (i % 2) + .040 * (j if up > 0 else m - 1 - j); X, Z = a + ca * s0 - sa * lift, f(a) + t + sa * s0 + ca * lift
            q = corr(w + .06, min(l, L - s0 + .06), rng.choice(other) if mat == CORR else mat, waves=max(2, round(w / (WAVE + .01))), nv=1, seed=i); place(q, Matrix(((sa, 0, ca, X), (0, 1, 0, c + (i + .5) * w), (-ca, 0, sa, Z), (0, 0, 0, 1))))
    return lambda x: f(x) + t + .07


POSTS = []


def rail(pts, h=1.0, mat=PLANK, n=2, r=.035, posts=True, step=1.5, board=0):
    """a railing along points at the floor: posts and n rails, the top one h over it; board: closed to that height"""
    P_ = [V(p) for p in pts]
    for a, b in zip(P_, P_[1:]):
        L = (b - a).length; m = max(1, round(L / step)); q = [a.lerp(b, i / m) for i in range(m + 1)] if posts else []
        for p in q:
            if all((p - o).length > .06 for o in POSTS): POSTS.append(p); bar(p - V((0, 0, .06)), p + V((0, 0, h + .02)), .07, .07, mat)
        if board: d = (b - a).cross(V((0, 0, 1))).normalized() * .013; W.solid([a - d - V((0, 0, .10)), b - d - V((0, 0, .10)), b - d + V((0, 0, board)), a - d + V((0, 0, board))], d * 2, mat)
        for i in range(n): z = h * (i + 1) / n; beam(a + V((0, 0, z)), b + V((0, 0, z)), .045, .10, mat)


def dr(x, y, z=0.0, mat=RUST, band=None, lid=True, seg=12, R=.29, H=.88, M=None):
    """a barrel, in few faces"""
    q = [(0, .0), (R - .01, 0), (R, .02), (R - .006, H * .32), (R + .010, H * .335), (R - .006, H * .35), (R - .006, H * .65), (R + .010, H * .665), (R - .006, H * .68), (R, H - .02), (R - .012, H), (R - .02, H - .025)] + ([(0, H - .025)] if lid else [(R - .02, .05), (0, .05)])
    b = lathe(q, (0, 0, 0), mat, seg); (P.retile(b, band, lambda c, n: H * .36 < c.z < H * .63 and math.hypot(c.x, c.y) > R * .8) if band else None); return place(b, (M or T4((x, y, z)) @ Rz(x * 3 + y)))


def crate(x, y, z=0.0, s=(.6, .6, .5), yaw=0.0, mat=PLANK):
    M = T4((x, y, z)) @ Rz(yaw); a, b, h = s; o = [blk(-a / 2, a / 2, -b / 2, b / 2, 0, h, mat)]
    for q in (.0, h - .07): o += [grain(blk(-a / 2 - .015, a / 2 + .015, -b / 2 - .015, b / 2 + .015, q + .002, q + .068, mat))]
    return put(o, M)


def pallet(M, L=1.2, w=1.0): return put([lie(x - .05, x + .05, -L / 2, L / 2, 0, .09) for x in (-w / 2 + .05, 0, w / 2 - .05)] + [grain(lie(-w / 2, w / 2, -L / 2 + (L - .11) * k / 5, -L / 2 + .11 + (L - .11) * k / 5, .09, .112)) for k in range(6)], M)
def bulb(x, y, z, drop=.35, shade=RUST): bar((x, y, z), (x, y, z - drop), .012, .012, IRON); lathe([(.02, .10), (.13, 0), (.135, .012), (.02, .125), (0, .125), (0, .10), (.02, .10)], (x, y, z - drop), shade, 10); lathe([(0, 0), (.035, .02), (.045, .055), (.02, .10), (0, .10)], (x, y, z - drop - .015), LENS, 8); return (x, y, z - drop - .05)
def li(p, cd=30, lamp=True, color=(1.0, .72, .42), r=800, what="lamp"): return {"what": what, "at": ue(p), "color": list(color), "candelas": cd, "radius": r, "lamp": lamp}
def pose(x, y, z, yaw=0.0): return [*ue((x, y, z)), yaw]                      # (yaw is Unreal's)
def cloth(a, b, c, d, mat=CLOTHB, n=6, sagd=.06, rag=.12, m=4, t=.012, seed=1):
    """a cloth between a-b (its hung edge) and d-c, sagging, its far edge torn"""
    a, b, c, d = map(V, (a, b, c, d)); return P.tarp(lambda u, v: a.lerp(b, u).lerp(d.lerp(c, u), v) - V((0, 0, sagd * 4 * v * (1 - v) * (.7 + .3 * math.sin(u * 9 + seed)) + .3 * sagd * math.sin(u * PI * 5) * v)), n, m, mat, t, rag, .008)
def lamp_out(x, y, z, r=.11, way=(1, 0, -.35)): J.lamp((x, y, z), way, r, True); bar((x - .02, y, z), (x - .22, y, z + .06), .03, .03, IRON); return (x + .25 * way[0], y + .25 * way[1], z - .08)
def bucket(x, y, z=0.0, mat=STEEL): return lathe([(0, 0), (.11, 0), (.15, .28), (.158, .28), (.158, .295), (.14, .295), (.10, .02), (0, .02)], (x, y, z), mat, 10)
def tins(x0, x1, y, z, seed=1, dx=0): rng = random.Random(seed); n = int((x1 - x0) / .13); return [lathe([(0, 0), (.042, 0), (.042, .12), (0, .12)], ((y, x0 + .13 * k, z) if dx else (x0 + .13 * k, y, z)), rng.choice([PRED, PBLU, PYEL, STEEL, RUST]), 7) for k in range(n) if rng.random() < .75]


# ================================================================================================ the fort
def half(x, h=2.0): return h * (RING + x) / RING                               # (half a section's width at x: sections narrow toward the fort's middle)


def firing_walk(open_=None, seed=4, spec=(), feet=True):
    """a section of the wall: the scrap front to 3.05 m, a closed core, planks to stand on at 2.0 m, a rail on the inner edge (open between open_)"""
    f = Wall((-.06, -2), (-.06, 2), SKIRT, 3.02, t=.07, seed=seed, zs=-.12, rag=1, kinds=("corr", "corr", "corr", "corr", "flat")); nail(f.F @ T4((0, 2, 0)), spec); xb = -1.22
    hexa([(xb, -half(xb), SKIRT), (-.13, -half(-.13), SKIRT), (-.13, half(-.13), SKIRT), (xb, half(xb), SKIRT)], [(xb, -half(xb), 1.955), (-.13, -half(-.13), 1.955), (-.13, half(-.13), 1.955), (xb, half(xb), 1.955)], PLANK)
    for k in range(5): a, b = -.135 - .222 * k, -.135 - .222 * k - .214; q = 2.0 - .004 * (k % 2); grain(hexa([(b, -half(b), 1.95), (a, -half(a), 1.95), (a, half(a), 1.95), (b, half(b), 1.95)], [(b, -half(b), q), (a, -half(a), q), (a, half(a), q), (b, half(b), q)], PLANK))
    lie(-.11, -.02, -2, 2, 3.02, 3.065); e = half(xb - .06) - .05; xr = xb - .055
    for y in (-e, 0, e):
        if not (open_ and open_[0] + .05 < y < open_[1] - .05): blk(xr - .05, xr + .05, y - .05, y + .05, SKIRT, 3.02, PLANK)
        else: blk(xr - .05, xr + .05, y - .05, y + .05, SKIRT, 1.94, PLANK)
    for y0, y1 in ([(-e, e)] if not open_ else [(-e, open_[0])] + ([(open_[1], e)] if e - open_[1] > .12 else [])):
        for z in (2.45, 2.96): lie(xr + .05, xr + .085, y0, y1, z - .055, z + .055)
        lie(xr + .05, xr + .08, y0, y1, 2.0, 2.10)
    if open_: [blk(xr - .05, xr + .05, y - .05, y + .05, 1.9, 3.02, PLANK) for y in open_ if abs(abs(y) - e) > .1]; POSTS.extend(V((xr, y, 2.0)) for y in open_)
    lie(xr - .085, xr - .05, -e, e, .55, .70) if not open_ else None; lie(xr - .085, xr - .05, -e, e, 1.55, 1.70) if not open_ else None
    for y, h, a in ((-1.75, .42, .2), (-.65, .34, -.2), (.35, .46, .12), (1.5, .38, -.15)): spike((-.03, y, 3.0), (.35, a, 1), .026, h, RUST, 5)
    if feet: [put([tyre_(.33 + .02 * (k % 2), .21, 12)], T4((.20, y, .16)) @ Rx(rad(5 * (-1) ** k)) @ Ry(rad(80))) for k, y in enumerate((-1.55, -.85, 1.2))]
    return f


def ring_gap():
    """sections side by side on a ring of RING m: the widest opening between two at the front, and how far two walks overlap at the inner edge"""
    n = int(math.ceil(2 * PI * RING / 4.0)); t = PI / n; w = 2 * RING * math.tan(t); g = lambda x: 2 * ((RING + x) * math.tan(t) - half(x)) * 100; m = n - 1; g2 = lambda x: 2 * ((RING + x) * math.tan(PI / m) - half(x)) * 100
    return {"sections": n, "gap_front_cm": round(g(-.02), 1), "gap_walk_inner_cm": round(g(-1.2), 1), "with_one_less": {"sections": m, "gap_front_cm": round(g2(-.02), 1), "gap_walk_inner_cm": round(g2(-1.2), 1)}, "ok": abs(g(-.02)) < 15 and abs(g(-1.2)) < 15 and g2(-.02) < 15}


def wall_walk():
    firing_walk(None, 4, [("doorb", -1.35, 1.0, 4), ("doorr", .1, 2.1, -5), ("hoody", 1.25, 1.15, 3), ("plate", -1.25, 2.30, -4), ("haz", .10, 1.05, 2), ("plate", 1.35, 2.42, 6)]); beam((-1.33, -1.6, .2), (-1.33, -.1, 1.5), .03, .11)
    put([tyre_(.33, .2, 12)], T4((-1.52, 1.0, .29)) @ Ry(rad(70))); return dict(length_cm=400, walk={"z": 200, "y0": -200, "y1": 200, "x0": -120, "x1": -14, "depth": 106}, ring=ring_gap(), posts=[pose(-.62, y, 2.0) for y in (1.0, -1.0)], runs="y", outside="+x",
        _way={"along": [(-.67, -1.6, 2.0), (-.67, 1.6)]}, _hold={"walk": [(-.67, y, 2.0) for y in (-1.2, 0, 1.2)]}, _dirs="x")


def steps(x0, x1, y0, rise, run, n, bury, z0=0.0, solid=True, mat=PLANK, dy=1):
    """n treads going up along dy from y0, and `bury` more going down before them; solid: each a block down to SKIRT"""
    for k in range(-bury + 1, n + 1):
        z = z0 + rise * k; a, b = y0 + dy * run * (k - 1), y0 + dy * run * k; a, b = min(a, b), max(a, b)
        if solid: blk(x0 + .015, x1 - .015, a, b, SKIRT, z - .035, PLANK)
        elif k > 0: grain(blk(x0 + .02, x1 - .02, *((a, a + .02) if dy > 0 else (b - .02, b)), z - rise, z - .04, mat))
        a, b = (a - .02, b) if dy > 0 else (a, b + .02); grain(lie(x0, x1, a, b, z - (.036 if solid else .045), z, mat))


def walk_stair():
    firing_walk((.72, 1.80), 9, [("doory", -1.3, 1.1, -4), ("hoodb", .2, 1.0, 3), ("plate", 1.35, 1.25, 5), ("haz", -.2, 2.25, -2), ("doorc", 1.3, 2.35, 2)]); r = 2.0 / 11; x0, x1 = -2.42, -1.33; ys = -1.88
    steps(x0, x1, ys, r, .26, 10, 4); blk(x0 + .015, x1 - .015, .72, 1.80, SKIRT, 1.965, PLANK); lie(x0, -1.24, .70, 1.82, 1.955, 2.0)
    a, b = (x0 + .02, ys + .13, r), (x0 + .02, .72, 2.0); rail([a, b], .95, step=.9, board=.70); rail([(x0 + .02, .74, 2.0), (x0 + .02, 1.80, 2.0), (-1.30, 1.80, 2.0)], 1.0, step=1.1)
    return dict(length_cm=400, walk={"z": 200, "y0": -200, "y1": 200, "x0": -120, "x1": -14, "depth": 106}, stair={"foot": ue((-1.86, ys - .35, 0)), "top": ue((-1.86, 1.25, 2.0)), "step_cm": round(r * 100, 1), "tread_cm": 26}, posts=[pose(-.62, -1.0, 2.0)], runs="y", outside="+x", note="a wall section in itself, laid in place of a Fort_WallWalk: its inner rail is open where the stair arrives",
        _way={"stair": [(-1.86, ys - 1.3, 0), (-1.86, 1.25), (-.67, 1.25), (-.67, -1.6)], "along": [(-.67, -1.6, 2.0), (-.67, 1.6)]}, _hold={"walk": [(-.67, -1.2, 2.0), (-.67, 0, 2.0)], "landing": [(-1.86, 1.25, 2.0)], "flight": [(-1.86, ys + .26 * 6.5, r * 7)]}, _dirs="x")


def gate_house():
    h, E, B, zb = 2.27, 4.85, 2.74, 3.5; r = 1.5 / 8; run = .24; S = 7 * run + .07; hs = lambda x: E + x * E / RING
    top = lambda u: (lambda y: 3.02 if y > B + S else 4.52 if y <= B else 4.52 - (y - B) / S * 1.50)(abs(u - E))
    f = Wall((-.06, -E), (-.06, E), SKIRT, top, [(E - h, E + h, SKIRT, 3.24)], breaks=(E - B - S, E - B, E + B, E + B + S), t=.07, seed=21, zs=-.12, rag=1, kinds=("corr", "corr", "corr", "flat"))
    nail(f.F @ T4((0, E, 0)), [("doorr", -3.2, 1.25, 4), ("hoody", 3.3, 1.2, -4), ("plate", -3.6, 2.35, 5), ("doorb", 3.0, 2.35, 3), ("haz", -1.45, 3.95, 3), ("haz", 1.45, 3.95, -3), ("hub", 0, 3.95, 0), ("plate", -.62, 3.92, 4), ("plate", .64, 3.90, -5)])
    for m in (1, -1):
        s = lambda y: m * y
        hexa([(-1.22, s(B), SKIRT), (-.13, s(B), SKIRT), (-.13, s(hs(-.13)), SKIRT), (-1.22, s(hs(-1.22)), SKIRT)], [(-1.22, s(B), 1.955), (-.13, s(B), 1.955), (-.13, s(hs(-.13)), 1.955), (-1.22, s(hs(-1.22)), 1.955)], PLANK); a0, a1 = sorted((s(h), s(B))); blk(-1.92, -.13, a0, a1, SKIRT, 3.40, PLANK)
        ys = B + 7 * run; grain(hexa([(-1.22, s(ys), 1.95), (-.13, s(ys), 1.95), (-.13, s(hs(-.13)), 1.95), (-1.22, s(hs(-1.22)), 1.95)], [(-1.22, s(ys), 2.0), (-.13, s(ys), 2.0), (-.13, s(hs(-.13)), 2.0), (-1.22, s(hs(-1.22)), 2.0)], PLANK))
        for k in range(1, 8): y1, y0 = ys - run * (k - 1), ys - run * k; z = 2.0 + r * k; a, b = sorted((s(y0), s(y1))); blk(-1.205, -.14, a, b, 1.95, z - .035, PLANK); a, b = sorted((s(y0), s(y1 + .02))); grain(lie(-1.22, -.135, a, b, z - .036, z))
        # ---- the posts of the gate, its foot
        blk(-.05, .19, *sorted((s(h + .01), s(h + .25))), SKIRT, 5.0, PLANK); blk(-1.25, -1.01, *sorted((s(h + .003), s(h + .10))), SKIRT, 3.40, IRON); spike((.07, s(h + .13), 5.0), (.1, .15 * m, 1), .045, .6, RUST, 6)
        xr = -1.275; rail([(xr, s(hs(-1.3) - .05), 2.0), (xr, s(ys), 2.0)], 1.0, step=2); rail([(xr, s(ys), 2.0), (xr, s(B + .04), zb)], 1.0, step=.9, board=.72); rail([(xr - .04, s(B - .05), zb), (-1.90, s(B - .05), zb)], 1.0, step=2)
        [put([tyre_(.34, .21, 12)], T4((.36, s(h + .62), .11 + .205 * k)) @ Rz(k)) for k in range(2)]; cloth((.10, s(3.55) - .42, 2.95 + .35), (.10, s(3.55) + .42, 2.95 + .35), (.16, s(3.55) + .40, 1.5), (.16, s(3.55) - .40, 1.5), CLOTH, 5, .0, .3, 5)
        # ---- the roof's posts
        for x in (-.20, -1.86): blk(x - .05, x + .05, *sorted((s(2.56), s(2.66))), zb, 5.72 + .09 * (x + 1.86) / 1.66 * 1.6, PLANK)
    for x in (-.24, -.75, -1.30, -1.80): lie(x - .09, x + .09, -h - .3, h + .3, 3.24, 3.46)
    for k in range(8): a = -.135 - .2235 * k; lie(a - .216, a, -B, B, 3.455, zb - .004 * (k % 2))
    lie(.02, .16, -h - .3, h + .3, 3.24, 3.46); lie(-.11, -.02, -B, B, 4.52, 4.565); rail([(-1.93, -B + .05, zb), (-1.93, B - .05, zb)], 1.0, step=1.35); lie(-1.95, -1.91, -B, B, zb - .1, zb + .22)
    tin(-1.92, -.10, -2.62, 2.62, 5.70, 5.84, (.35, .45, .35), seed=5); barbed((-.02, -2.5, 4.56), (-.02, 2.5, 4.56), 13, .12, 3); a = lamp_out(.44, h + .13, 3.72); b = lamp_out(.44, -h - .13, 3.72); c = bulb(-1.0, 0, 5.74, .25)
    hinge = 2.14; L = lambda m: {"leaf": "SM_W33_Fort_GateLeaf", "hinge": ue((-1.13, -m * hinge, 0)), "width": -213 * m, "yaw": 0 if m > 0 else 180, "open_yaw": -90 * m}
    return dict(length_cm=970, opening_cm=[454, 324], open_leaves_clear_cm=406, leaves=[L(1), L(-1)], walk={"z": 200, "y0": -485, "y1": 485, "bridge_z": 350, "bridge_y0": -274, "bridge_y1": 274, "x0": -120, "x1": -14}, lights=[li(a, 40, r=1000), li(b, 40, r=1000), li(c, 25)], posts=[pose(-.65, 1.5, zb), pose(-.65, -1.5, zb)], runs="y", outside="+x", note="nine metres seventy of wall on one line; the neighbours meet its ends at 15 degrees",
        _way={"over": [(-.67, 4.78, 2.0), (-.67, -4.78)], "through": [(2.5, 0, 0), (-3.5, 0)], "through_left": [(2.5, 1.65, 0), (-3.5, 1.65)]}, _hold={"steps": [(-.67, m * (B + 3.5 * run), 2.0 + 4 * r) for m in (1, -1)], "bridge": [(-1.0, 0, zb), (-1.0, 2.2, zb), (-1.0, -2.2, zb)]}, _dirs="x", _gate=(-.7, 0, 0.0))


def gate_leaf():
    H0, H1, L = .12, 3.14, 2.12
    for y in (.045, L / 2, L - .045): blk(-.045, .045, y - .04, y + .04, H0, H1, IRON)
    for z in (H0, 1.60, H1 - .08): lie(-.04, .04, .05, L - .05, z, z + .08, IRON)
    for m in (1, -1):
        M = Matrix.Identity(4) if m > 0 else T4((0, L, 0)) @ Rz(PI)
        def face():
            for k in range(3): w = (L - .02) / 3; place(corr(w + (.04 if k == 1 else 0), H1 - H0 - .06, (CORR, RUST, CORR)[k], waves=6, nv=1, seed=k), T4((.060 + .016 * (k % 2), .01 + w * (k + .5), H0 + .03)))
            on(T4((.074, 0, 0)) @ Matrix.Diagonal((.35, 1, 1, 1)), lambda: clad(0, 0, 0, 0, [("doorc" if m > 0 else "doorb", .62, 1.05, 3 * m), ("plate", 1.5, 1.15, -4), ("haz", 1.06, 2.05, 2 * m), ("hoodr" if m > 0 else "hoody", 1.1, 2.62, -2)], -.03))
        on(M, face)
    [K.box((.06, .10, .16), (0, -.005, z), IRON) for z in (.5, 1.6, 2.7)]; return dict(leaf_width_cm=212, pivot="its hinge at the ground, the leaf along Unreal's -Y; the second one turned 180 degrees")


def tower_climb():
    Fz = 5.0; r = Fz / 26; run = .25; M_ = Fz / 2; xa0, xa1, xb0, xb1 = -.83, .24, -2.05, -.98; ys = -1.5; X, Y = 2.12, 2.68; top = 7.55
    legs = [(X, Y), (X, -Y), (-X - .02, Y), (-X - .02, -Y), (X, 0), (-X - .02, 0), (.34, Y), (-.905, -Y - .02), (.34, -.0)]
    for i, (x, y) in enumerate(legs): sweep([(x, y, SKIRT), (x, y, 2.4), (x, y, (top - (X - x) * .06 + .02) if i < 6 else Fz - .1)], [.105, .095, .080], PLANK, 8, 2, rough=.05, seed=x * 2 + y)
    # ---- the frame on the ground, closed down to SKIRT (open where one goes in)
    for x in (X, -X - .02): lie(x - .07, x + .07, -Y, Y, SKIRT, .07)
    grain(lie(-X, X, Y - .07, Y + .07, SKIRT, .068)); grain(lie(.36, X, -Y - .07, -Y + .07, SKIRT, .068)); grain(lie(-X, -.92, -Y - .07, -Y + .07, SKIRT, .068))
    # ---- the two flights, the half landing between them
    steps(xa0, xa1, ys, r, run, 12, 4, solid=False); [blk(xa0 + .01, xa1 - .01, ys + run * (k - 1), ys + run * k, SKIRT, r * k - .035, PLANK) for k in (0, -1, -2)]
    steps(xb0, xb1, -ys, r, run, 12, 0, z0=M_, solid=False, dy=-1)
    for x in (xa0 - .02, xa1 + .02): beam((x, ys - .05, -.12), (x, -ys + .05, M_ - .12), .045, .20)
    for x in (xb0 - .02, xb1 + .02): beam((x, -ys + .05, M_ - .12), (x, ys - .05, Fz - .12), .045, .20)
    for k in range(5): a = -ys + .235 * k; grain(lie(xb0 - .02, xa1 + .02, a, a + .228, M_ - .045, M_ - .004 * (k % 2)))
    for x in (xb0 + .1, (xa0 + xb1) / 2, xa1 - .1): lie(x - .05, x + .05, -ys - .02, Y, M_ - .19, M_ - .045)
    # ---- the platform: its floor beside the second flight, and the landing where that comes up
    n = 13; w = (X + .06 - xb1 - .02) / n
    for k in range(n): x = xb1 + .02 + w * k; lie(x + .004, x + w - .004, -Y - .06, Y + .06, Fz - .05, Fz - .004 * (k % 2))
    for k in range(5): a = -Y - .06 + .247 * k; grain(lie(-X - .06, xb1 + .02, a, a + .24, Fz - .05, Fz - .004 * (k % 2)))
    for y in (-Y + .02, -1.35, 0, 1.35, Y - .02): grain(lie((xb1 - .02) if y > -1 else -X - .06, X + .06, y - .06, y + .06, Fz - .21, Fz - .05))
    # ---- what keeps one on it: scrap breast walls, rails by the flights
    B = lambda a, b, z, h, seed, spec=(), **k: nail((lambda w_: w_.F @ T4((0, w_.L / 2, 0)))(Wall(a, b, z, z + h, t=.05, seed=seed, rag=1, **k)), [(q[0], q[1], z + q[2], q[3]) for q in spec])
    B((X + .02, -Y), (X + .02, Y), Fz, 1.10, 31, [("doorb", 1.2, .55, 3), ("plate", -.4, .55, -5), ("doory", -1.7, .55, -3)]); B((X, Y + .02), (xb1, Y + .02), Fz, 1.10, 32, [("hoodr", .3, .55, -3)]); B((-X, -Y - .02), (X, -Y - .02), Fz, 1.10, 33, [("doorc", 1.1, .55, 2), ("haz", -.8, .7, 3)]); B((-X - .04, ys + .05), (-X - .04, -Y), Fz, 1.10, 34)
    rail([(xb1 + .06, ys + .02, Fz), (xb1 + .06, Y - .05, Fz)], 1.0, step=1.45); lie(xb1 + .03, xb1 + .06, ys + .02, Y, Fz, Fz + .12)
    rail([(-X, -ys, M_), (-X, ys, Fz)], .95, step=1.2, board=.70); rail([(xa1 + .06, ys + .13, r), (xa1 + .06, -ys, M_)], .95, step=1.2, board=.70); rail([((xa0 + xb1) / 2, ys + .6, r * 3.4), ((xa0 + xb1) / 2, -ys, M_)], .95, step=1.2); rail([((xa0 + xb1) / 2, -ys, M_), ((xa0 + xb1) / 2, ys, Fz)], .95, step=1.2, board=.70)
    rail([(xa1 + .06, -ys, M_), (xa1 + .06, Y - .03, M_), (-X, Y - .03, M_), (-X, -ys, M_)], 1.0, step=1.3)
    # ---- braces, the roof, its lamp and flag
    for a, b in (((X + .09, -Y, .3), (X + .09, 0, 4.6)), ((X + .09, Y, .3), (X + .09, 0, 4.6)), ((X, Y + .10, .3), (.34, Y + .10, 4.6)), ((X, -Y - .10, .3), (.34, -Y - .10, 4.6)), ((-X - .11, Y, .3), (-X - .11, 0, 2.3)), ((-X - .11, -Y, 4.6), (-X - .11, 0, 2.3))): beam(a, b, .035, .11)
    for z in (2.35,): lie(X + .03, X + .13, -Y, Y, z, z + .13)
    for x in (X, -X - .02): lie(x - .05, x + .05, -Y - .1, Y + .1, top - (X - x) * .06 - .10, top - (X - x) * .06)
    tin(-X, X, -Y, Y, top - 2 * X * .06, top, (.40, .45, .40), seed=8); a = bulb(.6, 0, top - .10, .40); tube([(X, -Y, 7.3), (X, -Y, 9.0)], .025, IRON, 6); cloth((X, -Y + .02, 8.95), (X, -Y + .02, 8.25), (X + .05, -Y + 1.15, 8.45), (X + .05, -Y + 1.15, 8.75), CLOTH, 4, .0, .35, 6)
    put([tyre_(.33, .2, 12)], T4((X + .16, 1.4, 2.1)) @ Ry(PI / 2)); wire([(X + .12, 1.4, Fz - .1), (X + .14, 1.4, 2.42)])
    xl = (xa0 + xa1) / 2; xr = (xb0 + xb1) / 2
    return dict(platform_z=500, stair={"foot": ue((xl, ys - .5, 0)), "top": ue((xr, -2.1, Fz)), "step_cm": round(r * 100, 1), "tread_cm": 25, "flights": 2, "goes_in": "from Unreal's +Y side"}, lights=[li(a, 40, r=1100)], posts=[pose(1.45, -1.7, Fz), pose(1.45, 1.7, Fz), pose(.4, 1.9, Fz, -90)],
        _way={"up": [(xl, -4.2, 0), (xl, 2.08), (xr, 2.08), (xr, -2.1), (.6, -2.1), (1.4, 0), (1.4, 2.0)]}, _hold={"platform": [(1.4, 2.0, Fz), (1.4, -2.0, Fz), (1.4, 0, Fz), (-.3, 1.0, Fz), (-.3, -2.1, Fz)], "top landing": [(xr, -2.1, Fz)], "half landing": [(xr, 2.08, M_), (xl, 2.08, M_)], "flights": [(xl, ys + run * 6.5, r * 7), (xr, -ys - run * 6.5, M_ + r * 7)]})


# ================================================================================================ the leaves of the doors
def leaf_(make, w=DW - .04, h=DH - .03):
    def go():
        make(w, h); [K.box((.05, .07, .10), (0, .0, z), IRON) for z in (.35, h - .35)]; [put([tube([(.045 * m, w - .12, 1.0), (.085 * m, w - .12, 1.02), (.085 * m, w - .12, 1.18), (.045 * m, w - .12, 1.20)], .010, IRON, 5)], Matrix.Identity(4)) for m in (1, -1)]
        return dict(leaf_width_cm=round(w * 100, 1), leaf_height_cm=round(h * 100, 1), pivot="its hinge at the floor, the leaf along Unreal's -Y, its outer face +X")
    return go
def leaf_tin(w, h):
    for y in (.045, w - .045): blk(-.025, .020, y - .04, y + .04, .02, h, PLANK)
    for z in (.06, h / 2, h - .16): lie(-.026, .018, .08, w - .08, z, z + .10)
    place(corr(w - .01, h - .03, CORR, waves=8, nv=1), T4((.040, w / 2, .025))); clad(0, 0, 0, 0, [("plate", w / 2, 1.55, 5)], .01, 1); lie(.05, .075, .06, w - .06, .42, .56)
def leaf_car(w, h):
    blk(-.020, .016, .0, w, .02, h, RUST); on(T4((.0, w / 2, .0)), lambda: [facing(car_door(PBLU), T4((.05, .02, .66)) @ Rx(rad(2))), facing(car_door(PCRE), T4((.06, -.02, 1.66)) @ Rx(rad(-2)))]); [lie(-.045, -.02, .05, w - .05, z, z + .10) for z in (.3, 1.1, 1.9)]
def leaf_plank(w, h):
    n = 6; [blk(-.018, .018, w * k / n + .004, w * (k + 1) / n - .004, .02 + .01 * (k % 2), h - .02 * (k % 3), PLANK) for k in range(n)]
    for m in (1, -1): [lie(*sorted((m * .018, m * .044)), .05, w - .05, z, z + .13) for z in (.28, h - .42)]
    beam((.031, .10, .42), (.031, w - .10, h - .44), .026, .12); K.box((.012, .55, .5), (.024, w / 2, 1.12), RUST)
def leaf_hull(w, h):
    blk(-.022, .022, .0, w, .02, h, HULL); [blk(-.034, .034, y, y + .05, .03, h - .01, STEEL) for y in (.01, w - .06)]; [lie(-.033, .033, .06, w - .06, z, z + .05, STEEL) for z in (.03, h / 2, h - .07)]
    for m in (1, -1): put([lathe([(0, 0), (.15, 0), (.15, .012), (0, .012)], (0, 0, 0), GLASS, 14), lathe([(.15, 0), (.195, 0), (.195, .02), (.15, .02), (.15, 0)], (0, 0, 0), TORN, 14)], T4((.022 * m, w / 2, 1.65)) @ Ry(PI / 2 * m))


# ================================================================================================ the fort's buildings
def bunkhouse():
    zx = lambda x: 3.35 - abs(x) * .27; h = Hut(-2.5, 2.5, -4.5, 4.5, zx, {"front": [(-2.6, .9, 1.25, 1.95), (2.7, .9, 1.25, 1.95)], "back": [(0, .9, 1.45, 2.0)], "left": [(0, .8, 1.35, 2.0)]}, door=0, breaks=(0,), seed=3, rag=0); h.wins("front", 2, CORR); h.wins("back", 2); h.wins("left", 2); h.step()
    tin(0, 2.5, -4.5, 4.5, zx(0), zx(2.5), (.04, .40, .35), seed=4); zt = tin(-2.5, 0, -4.5, 4.5, zx(2.5), zx(0), (.40, .04, .35), seed=5); [beam((s * .10, -4.9, 3.46 + .008 * s), (s * .10, 4.9, 3.46 + .008 * s), .24, .03, RUST) for s in (1, -1)]; [grain(lie(-2.42, 2.42, y - .05, y + .05, 2.66, 2.78)) for y in (-2.2, 2.2)]
    nail(h.w["front"].F @ T4((0, 4.5, 0)), [("doorr", -3.85, 1.0, 3), ("haz", 1.4, .75, -2), ("hoodb", 3.8, .95, -3), ("plate", -1.35, .95, 4)], .02); nail(h.w["left"].F @ T4((0, 2.5, 0)), [("doory", -1.5, 1.0, -3), ("plate", 1.5, 1.2, 4)], .02); nail(h.w["back"].F @ T4((0, 4.5, 0)), [("doorc", -2.5, 1.1, 3), ("haz", 2.4, 1.2, 3)], .02); nail(h.w["right"].F @ T4((0, 2.5, 0)), [("hoodo", .5, 1.2, 3)], .02)
    for x, y in ((-1.4, 2.6), (-1.1, -1.4)): put([tyre_(.33, .2, 12)], T4((x, y, zt(x) + .09)) @ Ry(-.26))
    dr(2.95, 4.0, -.02, RUST, PRED); crate(3.0, 3.35, -.05, yaw=.3); [put([tyre_(.33, .2, 12)], T4((2.95, -3.6, .10 + .2 * k)) @ Rz(k)) for k in range(2)]; a = bulb(0, -2.2, 2.66, .30); b = bulb(0, 2.2, 2.66, .30); c = lamp_out(2.85, 1.0, 2.62); return h.rec("Door_Tin", lights=[li(a, 28), li(b, 28), li(c, 25)], beds=[pose(-1.32, y, ZF) for y in (3.75, 2.45, 1.15, -1.15, -2.45, -3.75)], windows=4, _in=[((2.2, -4.1, 1.7), (-1.5, 1.5, 1.0))], _free=[-1.32])


def bus_face(F, u0, u1, zt, paint, wins, door=None, wheels=(), glassy=True):
    """a bus's side over a wall's core: painted sheets, its band of windows (u, kind: "glass", "plate", "open"), rub rails, dead wheels, the roof's round edge"""
    q = lambda o: put(o, F); cut = sorted([(d - DW / 2 - .02, d + DW / 2 + .02) for d in ([door] if door is not None else [])]); runs = []; a = u0
    for c, d in cut: runs.append((a, c)); a = d
    runs.append((a, u1))
    for a, b in runs:
        n = max(1, round((b - a) / 1.7)); w = (b - a) / n
        for k in range(n): q([quad((.022, a + w * k + .004, .06), (.022, a + w * (k + 1) - .004, .06), (.022, a + w * (k + 1) - .004, 1.27), (.022, a + w * k + .004, 1.27), .018, paint, .012, .006, .6)])
        [q([lie(.028, .052, a, b, z, z + .05, STEEL)]) for z in (.42, .92, 1.27)]; q([blk(.004, .036, a, b, 2.16, zt - .10, paint)])
    q([blk(.006, .034, u0, u1, zt - .10, zt - .02, paint)]); E = sorted({u0, u1, *[w for u, k in wins for w in (u - .47, u + .47)], *[x for c in cut for x in c]})
    for a, b in zip(E, E[1:]):
        m = (a + b) / 2
        if b - a < .015 or any(c < m < d for c, d in cut) or any(abs(u - m) < .47 for u, _ in wins): continue
        q([blk(.004, .036, a, b, 1.32, 2.16, paint)])
    for u, k in wins:
        if k != "open": q([blk(.002, .014, u - .47, u + .47, 1.32, 2.16, GLASS)])
        if k == "plate": q([quad((.045, u - .50, 1.30), (.045, u + .50, 1.33), (.045, u + .48, 2.14), (.045, u - .49, 2.18), .012, random.Random(int(u * 100)).choice([RUST, CORR, PCRE, RUST]), 0, .008, .5)])
        else: q([bar((.05, u + d, 1.30), (.05, u + d, 2.18), .020, .020, RUST) for d in (-.24, 0, .24)]); q([lie(.012, .034, u - .47, u + .47, 1.70, 1.735, IRON)])
    for u in wheels: put(flatten(wheel_lite((0, 0, 0), .46, .22, 1, RUST)), F @ T4((.06, u, .26)) @ Rz(-PI / 2)); q([place(tube([(.045, .54 * math.cos(t), .54 * math.sin(t)) for t in np.linspace(.0, PI, 9)], .035, paint, 6), T4((0, u, .26)))])
    q([tube([(-.13, u0 - .008, zt - .01), (-.13, u1 + .008, zt - .01)], .155, paint, 12)])


def bus_nose(F, L, zt, paint):
    """a bus's front over the wall of its end: the windscreen's two panes, lamps, a grille, its bumper"""
    q = lambda *o: put(list(o), F); q(quad((.024, .02, .10), (.024, L - .02, .10), (.024, L - .02, 1.30), (.024, .02, 1.30), .02, paint, .05, .008, .5), blk(.006, .034, .02, L - .02, 2.28, zt - .02, paint), blk(.006, .034, .02, .16, 1.28, 2.28, paint), blk(.006, .034, L - .16, L - .02, 1.28, 2.28, paint), blk(.006, .036, L / 2 - .04, L / 2 + .04, 1.28, 2.28, paint))
    for a, b in ((.16, L / 2 - .04), (L / 2 + .04, L - .16)): q(blk(.002, .016, a, b, 1.28, 2.28, GLASS)); [q(bar((.05, a - .04, z), (.05, b + .04, z + .02), .025, .025, RUST)) for z in (1.5, 1.78, 2.06)]
    [q(lie(.09, .115, L / 2 - .5, L / 2 + .5, .62 + .09 * k, .66 + .09 * k, STEEL)) for k in range(5)]; q(lie(.06, .20, .0, L, .24, .42, STEEL)); q(tube([(-.13, -.012, zt - .012), (-.13, L + .012, zt - .012)], .155, paint, 12)); [on(F, lambda y=y: J.lamp((.09, y, .82), (1, 0, 0), .11, False)) for y in (.36, L - .36)]


def boss_hall():
    x0, xm, x1 = -3.5, 1.1, 3.5; y0, yc, y1 = -5.5, -3.06, 5.5; z1 = 2.78; zh = lambda x: 3.05 + (x - x0) / (xm - x0) * .75; D = 1.35; t = .07
    blk(x0 - .06, x1 + .06, yc, y1 + .06, SKIRT, ZF - .03, CONC); blk(-2.6 - .06, x1 + .06, y0 - .06, yc, SKIRT, ZF - .03, CONC); lie(x0 + .01, x1 - .002, yc, y1 - .01, ZF - .03, ZF, PLANK); lie(-2.59, x1 - .002, y0 + .01, yc, ZF - .03, ZF - .002, CHEQ); z0 = ZF - .02
    wins = [(yc + .62 + 1.05 * k, "glass plate open plate x plate open glass".split()[k]) for k in range(8)]; wins = [(y - yc, k) for y, k in wins if abs(y - D) > .47 + DW / 2 + .05 and y < y1 - .5]
    f = Wall((x1, yc), (x1, y1), z0, z1, [(D - yc - DW / 2, D - yc + DW / 2, ZF - .02, ZF + DH)] + [(u - .44, u + .44, 1.35, 2.13) for u, k in wins if k == "open"], skin="none", core=PCRE); bus_face(f.F, 0, y1 - yc, z1 + .05, PYEL, wins, D - yc, (1.35, 7.2)); f.frame((D - yc - DW / 2, D - yc + DW / 2, ZF, ZF + DH), IRON, w=.07, proud=.06)
    n = Wall((x1, y1), (xm, y1), z0, z1, skin="none", core=PCRE); bus_nose(n.F, x1 - xm, z1 + .05, PYEL); hl = Wall((xm, y1), (x0, y1), z0, lambda u: zh(xm - u), seed=41); b = Wall((x0, y1), (x0, yc), z0, zh(x0), [(y1 - 2.4 - .5, y1 - 2.4 + .5, 1.5, 2.1)], seed=42); b.frame(b.holes[0], bars=3, sill=True)
    Wall((x0, yc), (-2.6, yc), z0, z1 + .04, seed=43); kw = dict(skin="box", paint=PBLU, core=PCRE); cb = Wall((-2.6, yc), (-2.6, y0), z0, z1, seed=44, **kw); cs = Wall((-2.6, y0), (x1, y0), z0, z1, seed=45, **kw); cf = Wall((x1, y0), (x1, yc), z0, z1, seed=46, skin="none", core=PCRE)
    # ---- the container's doors, its frame
    for k in range(2): w = (yc - y0) / 2; on(cf.F, lambda k=k: [place(corr(w - .06, z1 - .22, PBLU, waves=4, nv=1), T4((.03, w * (k + .5), .16)) @ Matrix.Diagonal((1.6, 1, 1, 1))), *[bar((.075, w * (k + q), .14), (.075, w * (k + q), z1 - .04), .035, .035, STEEL) for q in (.3, .72)], *[bar((.10, w * (k + q) - .12, 1.1), (.10, w * (k + q) + .06, 1.1), .02, .04, IRON) for q in (.3, .72)]])
    for x, y in ((x1, y0), (x1, yc), (-2.6, y0), (-2.6, yc)): blk(x - .08, x + .08, y - .08, y + .08, ZF - .025, z1 + .10, PBLU)
    blk(-2.6 - .04, x1 + .04, y0 - .05, yc + .05, z1, z1 + .07, RUST); [grain(lie(-2.6, x1, y - .046, y + .046, z1 + .02, z1 + .13, PBLU)) for y in (y0, yc)]; [blk(-2.5 + .75 * k, -2.0 + .75 * k, y0 + .1, yc - .1, z1 + .06, z1 + .095, PBLU) for k in range(8)]
    # ---- the bus's roof; the hall's, over it, on its posts
    blk(xm - .02, x1 - .12, yc + .06, y1 - .12, z1, z1 + .13, PYEL); [blk(1.7, 2.5, y, y + .7, z1 + .12, z1 + .20, PYEL) for y in (-.8, 3.4)]; Wall((xm, yc), (xm, y1), z1 + .02, zh(xm), t=.06, seed=47, kinds=("flat", "corr")); Wall((x0, yc), (xm, yc), z1 + .03, lambda u: zh(x0 + u), t=.06, seed=48, skin="corr", breaks=())
    zt = tin(x0, xm, yc, y1, zh(x0), zh(xm), (.40, .40, .35), seed=6); [blk(xm - .07, xm + .07, y - .07, y + .07, ZF - .01, z1 + .01, PLANK) for y in (yc + .15, -.35, 3.05, y1 - .16)]; lie(xm - .06, xm + .06, yc, y1 - .08, z1 - .15, z1 - .002); [blk(x - .07, x + .07, yc - .07, yc + .07, ZF - .01, z1 + .01, IRON) for x in (-2.45, -.7)]; [grain(lie(x0 + .08, xm - .06, y - .06, y + .06, 2.72, 2.86)) for y in (-.35, 3.05)]
    ramp(x1 + .06, D, DW + .5, .8, CHEQ); nail(hl.F @ T4((0, 2.3, 0)), [("doorr", 1.1, 1.1, 3), ("plate", -1.0, 1.5, 4)], .02); nail(b.F @ T4((0, 4.28, 0)), [("hoodr", -3.2, 1.1, 3), ("haz", 2.6, .9, -3), ("doorc", 1.2, 1.1, 3)], .02); nail(cs.F @ T4((0, 3.05, 0)), [("plate", -1.4, 1.4, 5), ("haz", 1.5, 1.8, 3)], .05)
    [spike((3.3, y, z1 + .10), (.5, .1, 1), .05, .7, RUST, 6) for y in (.2, 2.5)]; [spike((x1 - .1, D + s * .85, 2.75), (.6, s * .25, 1), .05, .75, RUST, 6) for s in (1, -1)]; cloth((x1 + .12, D - .95 - .55, 2.62), (x1 + .12, D - .95 + .1, 2.62), (x1 + .16, D - .95 + .08, 1.35), (x1 + .16, D - .95 - .53, 1.35), CLOTH, 4, 0, .3, 5); cloth((x1 + .12, D + .85, 2.62), (x1 + .12, D + 1.5, 2.62), (x1 + .16, D + 1.48, 1.35), (x1 + .16, D + .87, 1.35), CLOTH, 4, 0, .3, 5, seed=4)
    put([lathe([(0, 0), (.24, 0), (.255, .02), (.19, .06), (.07, .055), (.045, .09), (0, .09)], (0, 0, 0), STEEL, 14)], T4((x1 + .08, D, 2.66)) @ Ry(PI / 2)); a = bulb(-1.2, -.35, 2.74, .30); c = bulb(-1.2, 3.05, 2.74, .30); d = bulb(.4, -4.3, z1, .30); e = lamp_out(x1 + .34, D + .0, 2.98); dr(3.95, 3.3, -.02, RUST, HAZ); dr(3.95, -.55, -.02, PBLU)
    pads((x0, x1, y0, y1)); return dict(room=room(x0 + t, yc + .1, xm - .1, y1 - t, ZF, 2.72), rooms={"bus": room(xm + .1, yc + .1, x1 - t, y1 - t, ZF, z1), "container": room(-2.6 + t, y0 + t, x1 - t, yc - .1, ZF, z1)}, doors=[door_("Door_Car", x1, D)], lights=[li(a, 34, r=900), li(c, 34, r=900), li(d, 24), li(e, 35, r=900)], throne=pose(-2.75, 1.25, ZF), beds=[pose(2.25, -4.86, ZF, 180)], windows=3, _way={"in": [(x1 + 1.8, D), (2.4, D), (-1.2, 1.2)], "container": [(-1.2, 1.2, ZF), (.2, -1.5), (.2, -4.3), (2.2, -4.2)]}, _box=((x0, x1, y0, y1), 3.85, [("front", D - DW / 2, D + DW / 2, ZF, ZF + DH), ("back", 1.9, 2.9, 1.5, 2.1)] + [("front", y - .44, y + .44, 1.35, 2.13) for y in [yc + u for u, k in wins if k == "open"]], [(-1.2, 1.2, 1.5), (2.3, 4.5, 1.5), (0, -4.3, 1.5), (-3.0, -2.5, 1.5)]), _in=[((.7, 5.0, 1.75), (-1.6, -2.0, 1.1)), ((-3.1, -2.6, 1.7), (2.0, 2.5, 1.2))])


def throne():
    blk(-.72, .62, -.80, .80, -.10, .16, PLANK); blk(-.62, .45, -.68, .68, .16, .30, RUST); [lie(.44, .48, -.70, .70, .19, .28, HAZ)]
    put(seat((0, 0, 0), .56, .80, .16, legs=.22), T4((.02, 0, .52)) @ Matrix.Scale(1.18, 4))
    for m in (1, -1):
        blk(-.35, .36, m * .47 - .07, m * .47 + .07, .30, .72, RUST); sweep([(-.42, m * .50, .74), (0, m * .52, .79), (.36, m * .52, .78), (.50, m * .50, .66)], [.05, .06, .06, .045], STEEL, 8, 2, flat_=.7, cap=STEEL); put([lathe([(0, 0), (.17, 0), (.18, .02), (.13, .05), (.05, .05), (.03, .07), (0, .07)], (0, 0, 0), STEEL, 12)], T4((.20, m * .545, .50)) @ Rx(rad(-90 * m)))
        put([tyre_(.33, .22, 12)], T4((-.30, m * .98, .23)) @ Rx(rad(8 * m)) @ Ry(PI / 2) @ Rz(1)); lathe([(0, 0), (.06, 0), (.05, .16), (0, .16)], (.42, m * .62, .30), COAL, 8)
    for k in range(7): a = rad(-54 + 18 * k); q = V((0, math.sin(a), math.cos(a))); L = 1.25 + .18 * (k % 2) + .25 * (k == 3); p = V((-.50, 0, .72)); sweep([p + q * .15, p + q * L * .6, p + q * L + V((-.10, 0, 0))], [.045, .045, .052], (STEEL, RUST)[k % 2], 8, 2, cap=IRON)
    lathe([(0, 0), (.24, 0), (.255, .02), (.19, .06), (.07, .055), (.045, .09), (0, .09)], (0, 0, 0), STEEL, 16).matrix_world = T4((-.44, 0, 1.78)) @ Ry(PI / 2); [spike((-.54, m * .30, 1.56), (0, m * .35, 1), .04, .95, RUST, 6) for m in (1, -1)]
    blk(-.60, -.48, -.42, .42, .30, 1.60, RUST); return dict(seat=pose(.05, 0, .58), foot_step_cm=30)


def workshop():
    zx = lambda x: 3.05 + (x + 3) / 6 * .55; h = Hut(-3, 3, -4, 4, zx, {"front": [(0, 5.0, ZF - .02, 2.95)], "back": [(1.6, 1.1, 1.5, 2.15)], "left": [(.3, 1.0, 1.4, 2.1)]}, seed=7, floor=CONC); h.w["front"].frame(h.w["front"].holes[0], w=.12, proud=.08); h.wins("back", 3); h.wins("left", 2, CORR); ramp(3.06, 0, 5.3, .5, CONC)
    zt = tin(-3, 3, -4, 4, zx(-3), zx(3), (.35, .75, .35), seed=11); [grain(lie(-2.92, 2.92, y - .06, y + .06, 2.86, 3.0)) for y in (-1.35, 1.35)]
    nail(h.w["front"].F @ T4((0, 4, 0)), [("doorb", -3.2, 1.05, 4), ("hoodr", 3.22, 1.15, -3), ("hub", -3.2, 2.05, 0), ("plate", 3.25, 2.15, 4)], .02); nail(h.w["left"].F @ T4((0, 3, 0)), [("doory", 1.8, 1.0, 3), ("plate", -1.7, 1.2, 4)], .02); nail(h.w["right"].F @ T4((0, 3, 0)), [("haz", .6, 1.7, 3), ("doorc", -1.4, 1.05, -3), ("hoodo", 1.6, .9, 2)], .02); nail(h.w["back"].F @ T4((0, 4, 0)), [("doorr", 1.8, 1.1, 3), ("plate", -2.8, 1.4, 4)], .02)
    # ---- the bench along the back, the board of tools over it
    blk(-2.92, -2.22, -2.6, .6, .92 + ZF - .08, .92 + ZF, PLANK); [blk(x - .05, x + .05, y - .05, y + .05, ZF, ZF + .85, PLANK) for x in (-2.82, -2.30) for y in (-2.5, -1.0, .5)]; lie(-2.9, -2.3, -2.5, .5, ZF + .30, ZF + .34); z = ZF + .92
    blk(-2.925, -2.90, -2.4, .4, z + .35, z + 1.15, BOARDS); [put([bar((-2.88, y, z + .48), (-2.88, y + .02, z + .48 + L), .022, .045, m), blk(-2.90, -2.855, y - .06, y + .06, z + .46 + L, z + .54 + L, STEEL)], Matrix.Identity(4)) for y, L, m in ((-2.2, .42, RUST), (-1.9, .34, PLANK), (-1.6, .48, STEEL), (-1.25, .30, RUST), (-.9, .44, PLANK), (-.55, .36, STEEL), (-.2, .46, RUST), (.12, .3, STEEL))]
    blk(-2.62, -2.38, -.15, .02, z, z + .10, IRON); blk(-2.62, -2.48, -.19, .06, z + .10, z + .24, IRON); bar((-2.36, -.06, z + .16), (-2.22, -.06, z + .16), .02, .02, STEEL); put([lathe([(0, 0), (.10, 0), (.10, .03), (.03, .04), (0, .04)], (0, 0, 0), STEEL, 10)], T4((-2.5, -1.4, z))); crate(-2.6, -2.1, z, (.34, .5, .22), .1, PRED); J.can(T4((-2.55, .95, ZF)), PRED); J.can(T4((-2.55, 1.18, ZF)) @ Rz(.3), POLI)
    dr(-2.5, 3.3, ZF, PBLU); dr(-1.85, 3.5, ZF, RUST, HAZ); [put([tyre_(.35, .22, 12)], T4((2.35, 3.45, ZF + .11 + .215 * k)) @ Rz(k)) for k in range(4)]; wire([(0, 1.35, 2.86), (0, 1.35, 2.30)], .012); put([tube([(0, 0, 0), (0, .07, -.05), (0, .06, -.14), (0, -.03, -.16)], .016, IRON, 6)], T4((0, 1.35, 2.32)))
    a = bulb(-1.6, -1.35, 2.88, .30); b = bulb(.8, 1.35, 2.88, .25); c = lamp_out(3.42, 0, 3.10, way=(1, 0, -.5)); put([tyre_(.33, .2, 12)], T4((-1.0, 2.0, zt(-1.0) + .09))); r = h.rec(None, lights=[li(a, 36, r=900), li(b, 30, r=900), li(c, 30)], posts=[pose(-1.75, -1.0, ZF, 180), pose(1.2, 2.2, ZF)], windows=2); d = door_(None, 3, 0, 5.0, 2.8); d["width"] = -500; r["doors"] = [d]
    r.update(_way={"in": [(4.6, 0), (0, 0), (-1.75, -1.0)]}, _in=[((2.6, -3.3, 1.8), (-2.4, .3, 1.1))], _bench=1); return r


def cookhouse():
    zx = lambda x: 2.80 + (x + 2) / 4 * .45; h = Hut(-2, 2, -3, 3, zx, {"front": [(1.75, 1.1, 1.15, 1.95)], "right": [(.2, .9, 1.35, 2.0)]}, door=-.7, seed=13, foot=BRICK, floor=LINO); h.wins("front", 0, PBLU); h.wins("right", 2); h.step(); zt = tin(-2, 2, -3, 3, zx(-2), zx(2), (.30, .55, .30), seed=14)
    nail(h.w["front"].F @ T4((0, 3, 0)), [("doorc", -2.3, 1.1, 3), ("hub", .55, 1.95, 0), ("haz", 2.0, .65, 2)], .02); nail(h.w["left"].F @ T4((0, 2, 0)), [("hoodr", .3, 1.2, 3), ("plate", -1.1, 1.3, 4)], .02); nail(h.w["back"].F @ T4((0, 3, 0)), [("doory", -1.4, 1.1, 3), ("plate", 1.2, 1.4, 4)], .02)
    # ---- the stove of a drum on its side, its pipe through the roof
    x, y = -1.42, 2.15; put([dr(0, 0, 0, RUST, M=Matrix.Identity(4))], T4((x, y - .44, ZF + .52)) @ Rx(-PI / 2)); [bar((x + s * .2, y + q, ZF), (x + s * .13, y + q, ZF + .32), .04, .04, IRON) for s in (1, -1) for q in (-.3, .3)]; blk(x - .26, x + .30, y - .40, y + .40, ZF + .775, ZF + .80, IRON); put([lathe([(0, 0), (.17, 0), (.19, .20), (.20, .20), (.20, .215), (.17, .215), (.16, .02), (0, .02)], (0, 0, 0), STEEL, 12)], T4((x + .02, y - .18, ZF + .80)))
    zc = zt(x) + 1.35; tube([(x - .05, y + .28, ZF + .78), (x - .05, y + .28, zc)], .085, RUST, 10); lathe([(.10, 0), (.24, -.02), (.24, .0), (0, .14), (0, .11), (.09, .02), (.10, 0)], (x - .05, y + .28, zc + .10), RUST, 10); [bar((x - .05 + .08 * m, y + .28, zc - .03), (x - .05 + .12 * m, y + .28, zc + .13), .015, .015, IRON) for m in (1, -1)]; blk(x - .22, x + .12, y + .11, y + .45, zt(x) - .02, zt(x) + .05, RUST)
    blk(-1.90, -1.35, -2.7, .6, ZF + .84, ZF + .90, PLANK); [blk(a - .04, a + .04, b - .04, b + .04, ZF, ZF + .84, PLANK) for a in (-1.85, -1.42) for b in (-2.6, -1.05, .5)]; lie(-1.88, -1.40, -2.6, .5, ZF + .35, ZF + .39); tins(-2.5, -1.3, -1.72, ZF + .90, 3, 1); put([lathe([(0, 0), (.17, 0), (.19, .22), (.20, .235), (.17, .235), (.16, .02), (0, .02)], (0, 0, 0), RUST, 12)], T4((-1.62, -.3, ZF + .90))); crate(-1.62, .28, ZF + .90, (.34, .4, .2), .1); lie(-1.92, -1.70, -2.5, .3, ZF + 1.55, ZF + 1.58); tins(-2.4, .2, -1.81, ZF + 1.58, 5, 1); a = bulb(-.2, 0, zx(-.2), .32)
    dr(2.45, 2.55, -.02, PBLU, lid=False); crate(2.45, -2.45, -.05, yaw=.2); bucket(2.5, 1.2); return h.rec("Door_Plank", lights=[li(a, 34)], smoke=[ue((x - .05, y + .28, zc + .15))], posts=[pose(-.66, 2.0, ZF, 180), pose(-.8, -1.2, ZF, 180)], windows=2, _in=[((1.6, -2.6, 1.8), (-1.5, 1.4, .9))])


# ================================================================================================ the fort's things
def cage():
    s, H = 1.25, 2.55; blk(-s - .05, s + .05, -s - .05, s + .05, -.10, .10, PLANK); D = (.10, 1.20)
    for x, y in ((s, s), (s, -s), (-s, s), (-s, -s)): blk(x - .05, x + .05, y - .05, y + .05, .10, H, IRON)
    for z in (.14, 1.30, H - .08): [grain(lie(-s, s, y - .03, y + .03, z, z + .07, RUST)) for y in (s, -s)]; lie(-s - .03, -s + .03, -s, s, z, z + .07, RUST); lie(s - .03, s + .03, -s, D[0] - .06 if z < 2 else s, z, z + .07, RUST)
    blk(s - .035, s + .035, D[0] - .08, D[0] - .01, .10, H, IRON)
    b = lambda x, y, z0=.12, z1=H - .05: bar((x, y, z0), (x, y, z1), .022, .022, RUST)
    for k in range(1, 14): q = -s + 2 * s * k / 14; b(-s, q); b(q, s); b(q, -s); (b(s, q) if q < D[0] - .1 else None); (beam((-s, q, H - .02), (s, q, H - .02), .022, .022, RUST) if k % 2 else None)
    def leaf(): [blk(-.02, .02, y - .025, y + .025, .14, H - .14, IRON) for y in (0, 1.06)]; [lie(-.02, .02, 0, 1.06, z, z + .05, IRON) for z in (.14, 1.28, H - .19)]; [bar((0, .177 * k, .16), (0, .177 * k, H - .16), .022, .022, RUST) for k in range(1, 6)]; K.box((.07, .12, .16), (0, 1.0, 1.10), STEEL)
    on(T4((s + .02, D[1] + .03, 0)) @ Rz(rad(-110 + 180)) @ T4((0, 0, 0)), leaf); [cloth((-1.0, -.9, .13), (-1.0, -.1, .13), (.5, -.15, .12), (.5, -.85, .12), CLOTHB, 5, -.04, .1, 5)]; bucket(-.95, .95, .10, RUST); nail(T4((-s, 0, 0)) @ Rz(PI), [("plate", -.5, .55, 4)], -.02); [spike((x, y, H), (x * .2, y * .2, 1), .03, .4, RUST, 5) for x in (s, -s) for y in (s, -s)]
    return dict(opening_cm=[110, 240], posts=[pose(-.2, .3, .10)], _way={"in": [(2.6, .62, 0), (.6, .62), (-.3, .3)]})


def fuel_store():
    w = 1.55; [blk(x - .05, x + .05, y - .05, y + .05, -.12, 2.25 + (x > 0) * .16, PLANK) for x in (-.55, .62) for y in (-w, w)]; tin(-.55, .62, -w, w, 2.22, 2.38, (.18, .28, .22), seed=17)
    for z in (.18, 1.10): [lie(x - .04, x + .04, -w, w, z, z + .10, RUST) for x in (-.40, .40)]; [bar((-.44, y, z + .05), (.44, y, z + .05), .06, .06, RUST) for y in (-w, 0, w)]
    for z, ys, ms in ((.28, (-1.15, -.45, .30, 1.0), (PRED, RUST, POLI, PRED)), (1.20, (-1.1, -.42, .95), (RUST, PYEL, RUST))):
        for y, m in zip(ys, ms): put([dr(0, 0, 0, m, M=Matrix.Identity(4))], T4((-.44, y, z + .29)) @ Rz(0) @ Ry(PI / 2)); (tube([(.44, y, z + .10), (.52, y, z + .10), (.53, y, z + .04)], .018, STEEL, 6) if m != RUST else None)
    for k, (y, m) in enumerate(((-1.3, PRED), (-1.02, PRED), (-.72, POLI), (.15, PRED), (.45, PYEL))): J.can(T4((.80, y, -.0)) @ Rz(.15 * (-1) ** k), m)
    dr(.85, 1.25, -.02, PRED, HAZ); lie(.655, .675, -.6, .6, 2.02, 2.22, HAZ); bucket(.85, .80); cloth((-.62, w, 2.2), (-.62, -w, 2.2), (-.70, -w, .5), (-.70, w, .5), CLOTHB, 6, 0, .3, 5); return dict(note="its front +x")


def generator():
    for y in (-.45, .45): beam((-1.0, y, .02), (.95, y, .02), .14, .22); beam((.95, y, .02), (1.20, y, .16), .12, .16)
    [lie(x - .08, x + .08, -.55, .55, .13, .18) for x in (-.8, -.3, .2, .7)]; blk(-.85, .10, -.36, .36, .18, .92, PYEL); [lie(-.70 + .13 * k, -.64 + .13 * k, -.375, .375, .34, .78, IRON) for k in range(6)]; blk(-.80, .05, -.30, .30, .92, 1.02, RUST)
    put([lathe([(0, 0), (.27, 0), (.28, .03), (.28, .50), (.25, .56), (0, .56)], (0, 0, 0), STEEL, 14)], T4((.12, 0, .55)) @ Ry(PI / 2)); blk(.2, .6, -.2, .2, .18, .30, IRON); put([lathe([(0, 0), (.20, 0), (.21, .02), (.05, .04), (0, .04)], (0, 0, 0), PRED, 12)], T4((.68, 0, .55)) @ Ry(PI / 2)); J.can(T4((.80, -.30, .18)), PRED); tube([(-.6, .18, 1.0), (-.6, .18, 1.35), (-.68, .30, 1.45)], .04, RUST, 8); blk(.106, .13, -.30, -.05, .62, .86, GLASS)
    tube([(-.95, -.50, -.12), (-.95, -.50, 3.7)], .045, RUST, 7); a = lamp_out(-.72, -.50, 3.5, .15, (1, 0, -.6)); b = lamp_out(-.72, -.20, 3.5, .15, (1, .35, -.6)); beam((-.95, -.62, 3.52), (-.95, -.05, 3.52), .05, .05, IRON)
    wire([(-.95, -.46, 3.3), (-.90, -.44, 1.6), (-.80, -.38, .95)], .012); tube([(.45, .28, .62), (.80, .75, .10), (1.1, 1.05, .015), (.6, 1.35, .015), (.0, 1.2, .015), (-.5, 1.45, .015), (-1.1, 1.3, .015)], .018, IRON, 6); return dict(lights=[li(a, 60, r=1200), li(b, 60, r=1200)], cable_end=ue((-1.1, 1.3, 0)))


def flag_():
    tube([(0, 0, -.12), (0, 0, 7.0)], .045, IRON, 8); [put([tyre_(.36, .22, 12)], T4((0, 0, .10 + .21 * k)) @ Rz(k)) for k in range(2)]; [beam((.55 * math.cos(a), .55 * math.sin(a), -.08), (.03 * math.cos(a), .03 * math.sin(a), 1.2), .06, .06) for a in (.6, 2.7, 4.8)]
    lathe([(0, 0), (.10, .02), (.12, .10), (.06, .17), (0, .18)], (0, 0, 7.0), STEEL, 10); spike((0, 0, 7.15), (0, 0, 1), .03, .4, RUST, 6); bar((0, -.05, 6.85), (0, 1.0, 6.92), .03, .03, IRON)
    f = lambda u, v: V((.16 * math.sin(v * 5.5 + u * 1.2) * v, .06 + 2.0 * v, 6.80 - 1.45 * u - .25 * v + .05 * v * math.sin(u * 7))); P.tarp(f, 8, 12, CLOTH, .012, .30, .015)
    wire([(.05, .02, 6.9), (.07, .02, 3.5), (.06, .02, 1.3)], .006); return dict(height_cm=720, cloth="toward Unreal's -Y")


def dummy():
    sweep([(0, 0, -.12), (.02, .01, .9), (0, 0, 1.75)], [.055, .05, .045], PLANK, 8, 2, rough=.06); beam((0, -.62, 1.34), (.01, .62, 1.38), .065, .065); [put([tyre_(.30 + .03 * (k == 1), .20, 14)], T4((0, 0, .72 + .195 * k)) @ Rz(k) @ Rx(.05 * (-1) ** k)) for k in range(3)]; [beam((.45 * math.cos(a), .45 * math.sin(a), -.08), (.04 * math.cos(a), .04 * math.sin(a), .55), .06, .06) for a in (0.3, 2.4, 4.5)]
    lathe([(0, 0), (.09, .0), (.135, .07), (.145, .16), (.12, .25), (.06, .30), (0, .31)], (0, 0, 1.60), CLOTHB, 12); [K.box((.012, .035, .035), (.142, y, 1.76), IRON) for y in (.05, -.05)]; put([lathe([(0, 0), (.19, 0), (.20, .025), (.14, .06), (.05, .07), (0, .07)], (0, 0, 0), STEEL, 14)], T4((0, 0, 1.87))); put([quad((0, -.24, -.24), (0, .24, -.24), (0, .24, .24), (0, -.24, .24), .014, HAZ, .03, .01, .3)], T4((.335, 0, .95)))
    [put([tyre_(.13, .07, 10)], T4((0, m * .52, 1.36)) @ Rx(PI / 2)) for m in (1, -1)]; bar((.36, .06, 1.0), (.95, .16, 1.10), .015, .015, STEEL); return dict(height_cm=195)


def bunk():
    for x in (-1.0, 1.0): [blk(x - .035, x + .035, y - .035, y + .035, 0, 1.85, RUST) for y in (-.45, .45)]; [lie(x - .02, x + .02, -.44, .44, z, z + .05, RUST) for z in (.30, .62, 1.22, 1.55, 1.80)]
    for z in (.34, 1.26):
        [beam((-1.0, y, z), (1.0, y, z), .04, .09, RUST) for y in (-.44, .44)]; [lie(-.92 + .23 * k, -.80 + .23 * k, -.43, .43, z + .02, z + .045) for k in range(9)]; P.tarp(lambda u, v, z=z: (-.95 + 1.9 * u, -.42 + .84 * v, z + .13 + .015 * math.sin(u * 13) * math.sin(v * 6) - .05 * (abs(2 * v - 1) ** 6 + abs(2 * u - 1) ** 12)), 10, 5, CLOTHB, .10, 0, .01); P.tarp(lambda u, v, z=z: (-.15 + 1.08 * u, -.46 + .92 * v, z + .205 + .02 * math.sin(u * 9 + z) * math.sin(v * 5) - .16 * abs(2 * v - 1) ** 8), 8, 8, CLOTH if z < 1 else CLOTHB, .014, 0, .012)
        put([lathe([(0, 0), (.12, .005), (.19, .04), (.20, .07), (.17, .11), (.09, .13), (0, .135)], (0, 0, 0), CLOTHB, 12)], T4((-.74, 0, z + .17)) @ Matrix.Diagonal((.8, 1.5, .8, 1)))
    [bar((.45, -.50, z), (.85, -.50, z), .03, .03, RUST) for z in (.55, .85, 1.15)]; [bar((x, -.50, .0), (x, -.48, 1.55), .03, .03, RUST) for x in (.45, .85)]; return dict(head="-x", sleeps_top_cm=[52, 144], clear_cm=[210, 100])


def table_():
    lathe([(0, 0), (.62, 0), (.63, .02), (.63, .06), (.62, .075), (.24, .075), (.235, .66), (.62, .66), (.63, .68), (.63, .72), (.62, .74), (0, .74)], (0, 0, -.005), PLANK, 20); [lathe([(0, 0), (.03, 0), (.03, .012), (0, .012)], (.48 * math.cos(a), .48 * math.sin(a), .735), IRON, 6) for a in (.4, 2.5, 4.6)]
    crate(1.02, .15, -.0, (.42, .44, .44), .2); crate(-.45, .98, 0, (.44, .42, .42), -.35); crate(-.55, -.92, 0, (.42, .42, .46), .5); blk(.85, 1.20, 0, .32, .44, .475, CLOTH); tins(-.25, .25, .30, .735, 4); put([lathe([(0, 0), (.13, 0), (.155, .035), (.145, .035), (.12, .012), (0, .012)], (0, 0, 0), STEEL, 12)], T4((.25, -.22, .736))); lathe([(0, 0), (.05, 0), (.05, .16), (.02, .22), (.02, .28), (0, .28)], (-.15, -.30, .735), GLASS, 9); return dict(top_cm=73.5, seats=[pose(1.02, .15, .46, 180), pose(-.45, .98, .44, 65), pose(-.55, -.92, .48, -59)])


def locker():
    blk(-.24, .22, -.46, .46, .05, 1.86, POLI); blk(-.22, .20, -.44, .44, 0, .05, IRON); blk(.221, .240, -.452, -.004, .08, 1.83, POLI); on(T4((.225, .455, 0)) @ Rz(rad(38 + 180)), lambda: [blk(-.010, .010, 0, .45, .08, 1.83, POLI), *[lie(-.016, .016, .10, .35, 1.50 + .06 * k, 1.52 + .06 * k, IRON) for k in range(4)]])
    blk(.2205, .226, .03, .43, .11, 1.80, IRON); [blk(.05, .235, .03, .43, z, z + .02, RUST) for z in (.55, 1.25)]; [lie(.236, .250, -.36, -.10, 1.50 + .06 * k, 1.52 + .06 * k, IRON) for k in range(4)]; K.box((.03, .03, .14), (.248, -.06, .95), STEEL); tins(.08, .40, .14, 1.27, 2, 1); crate(-.02, -.1, 1.86, (.34, .5, .24), .1); put([lathe([(0, 0), (.13, .02), (.15, .10), (.10, .17), (0, .19)], (0, 0, 0), POLI, 12)], T4((-.0, .28, 1.86))); return dict(note="its front +x")


# ================================================================================================ the scavengers' camp
def container_shell(x0, x1, y0, y1, paint, door, holes, seed, zc=2.72, floor=PLANK, ends="yy"):
    """a shipping container made a room: ribbed walls, corner posts, rails, a flat roof"""
    h = Hut(x0, x1, y0, y1, zc, holes, door=door, seed=seed, skin="box", paint=paint, core=PCRE, posts=None, floor=floor, foot=CONC);
    for x in (x0, x1):
        for y in (y0, y1): blk(x - .075, x + .075, y - .075, y + .075, ZF - .025, zc + .12, paint)
        lie(x - .06, x + .06, y0, y1, zc + .005, zc + .115, paint)
    [grain(lie(x0, x1, y - .057, y + .057, zc + .005, zc + .110, paint)) for y in (y0, y1)]; blk(x0 + .02, x1 - .02, y0 + .02, y1 - .02, zc, zc + .06, PCRE); n = int((y1 - y0) / .55); [blk(x0 + .1, x1 - .1, y0 + .16 + .55 * k, y0 + .46 + .55 * k, zc + .055, zc + .085, paint) for k in range(n)]; return h


def home_container():
    h = container_shell(-1.75, .85, -2.25, 2.25, PBLU, -.9, {"front": [(1.05, 1.0, 1.15, 1.95)], "left": [(-.45, .7, 1.4, 2.0)]}, 51); h.wins("front", 0, RUST); h.wins("left", 2); h.step(land=.5); X = 2.25
    tin(.85, X, -2.25, 2.25, 2.62, 2.38, (.0, .25, .15), seed=52); [blk(X - .05, X + .05, y - .05, y + .05, SKIRT, 2.36, PLANK) for y in (-2.1, .45, 2.1)]; lie(X - .06, X + .06, -2.25, 2.25, 2.28, 2.375); lie(.88, .95, -2.25, 2.25, 2.50, 2.60)
    nail(h.w["back"].F @ T4((0, 2.25, 0)), [("doorr", -1.2, 1.1, 3), ("plate", .9, 1.5, 4)], .05); nail(h.w["right"].F @ T4((0, 1.3, 0)), [("hoody", .1, 1.1, 3)], .05); crate(1.45, 1.7, -.05, yaw=.2); dr(1.35, 1.0 + .1, -.02, RUST, lid=False); bucket(1.75, .75); [tube([(X, .45, 1.95), (X, 1.25, 1.88), (X, 2.1, 1.95)], .006, IRON, 4)]; cloth((X, .7, 1.90), (X, 1.15, 1.88), (X + .03, 1.14, 1.25), (X + .03, .72, 1.25), CLOTH, 3, 0, .08, 3); cloth((X, 1.35, 1.88), (X, 1.85, 1.92), (X + .02, 1.84, 1.35), (X + .02, 1.37, 1.35), CLOTHB, 3, 0, .08, 3)
    put([tyre_(.33, .2, 12)], T4((-.9, 1.2, 2.90))); crate(-.5, -1.4, 2.80, (.6, .8, .35), .3); a = bulb(-.45, 0, 2.72, .32); b = bulb(1.6, -.4, 2.44, .22); return h.rec("Door_Car", lights=[li(a, 28), li(b, 20)], beds=[pose(-1.15, 1.10, ZF, 90)], windows=2, _in=[((.55, 1.95, 1.75), (-1.2, -1.4, .9))])


def car_wall(w, y0, y1, seed, z=ZF - .02, rows=2, x=.02, s=1.0):
    """car doors nailed side by side in rows over a wall's skin (u from y0 to y1 of the wall)"""
    rng = random.Random(seed); n = max(1, round((y1 - y0) / 1.06)); c = ["doorr", "doorb", "doory", "doorc", "dooro", "hoodr", "hoodb", "hoody", "hoodc", "hoodo"]; sp = []
    for r in range(rows):
        for k in range(n): sp.append((rng.choice(c[:5] if (k + r) % 3 else c[5:]), y0 + (y1 - y0) * (k + .5) / n, z + .50 + 1.0 * r + rng.uniform(-.03, .03), rng.uniform(-4, 4)))
    nail(w.F, sp[::2], x); nail(w.F, sp[1::2], x + .010)


def home_cars():
    zx = lambda x: 2.72 + (x + 2) / 4 * .35; h = Hut(-2, 2, -2.3, 2.3, zx, {"front": [(1.45, .8, 1.25, 1.95)], "back": [(-.9, .8, 1.4, 2.0)]}, door=-.55, seed=61, kinds=("flat", "flat", "corr")); h.wins("front", 2); h.wins("back", 2); h.step(); zt = tin(-2, 2, -2.3, 2.3, zx(-2), zx(2), (.28, .45, .28), seed=62)
    car_wall(h.w["left"], .1, 3.9, 3, x=.015); car_wall(h.w["right"], .1, 3.9, 4, x=.015); nail(h.w["front"].F @ T4((0, 2.3, 0)), [("doorr", -1.70, .66, 2), ("doory", -1.70, 1.68, -3), ("hoodb", 1.52, .68, 3)], .02); nail(h.w["back"].F @ T4((0, 2.3, 0)), [("doorc", -1.4, 1.1, 3), ("hoodr", 1.6, 1.0, -3), ("dooro", -.1, 1.0, 2)], .02)
    # (a car's roof and glass for a skylight's hood, tyres to hold the sheets, a bonnet over the door)
    put([quad((0, -.75, 0), (0, .75, 0), (.85, .68, -.22), (.85, -.68, -.22), .02, PYEL, .05, .01, .4)], T4((2.08, -.55, 2.72))); [bar((2.08, -.55 + m * .62, 2.45), (2.75, -.55 + m * .60, 2.56), .025, .025, IRON) for m in (1, -1)]; [put([tyre_(.33, .2, 12)], T4((x, y, zt(x) + .09))) for x, y in ((-1.0, 1.4), (.6, -1.5), (-.9, -.9))]; [put([tyre_(.33, .2, 12)], T4((2.45, 1.75, .10 + .2 * k))) for k in range(2)]; tube([(-1.9, 1.9, 2.6), (-1.9, 1.9, 4.6)], .02, IRON, 5); bar((-1.9, 1.5, 4.4), (-1.9, 2.3, 4.4), .015, .015, IRON); bar((-1.9, 1.6, 4.15), (-1.9, 2.2, 4.15), .015, .015, IRON)
    a = bulb(0, 0, zx(0), .36); return h.rec("Door_Car", lights=[li(a, 28)], beds=[pose(-.80, 1.62, ZF)], windows=2, _in=[((1.7, 1.9, 1.75), (-1.4, -1.2, .9))])


def home_tarp():
    h = Hut(-2, 2, -2.2, 2.2, lambda x: 2.62, {"front": [(-1.25, .8, 1.25, 1.95)]}, door=.45, seed=71, kinds=("plank",), foot=DIRT, posts=PLANK); h.high = 3.3; h.wins("front", 1, CORR); h.step()
    # ---- the pallets stood against its walls, the poles
    for q, us in (("left", (.65, 1.95, 3.25)), ("right", (.65, 1.95, 3.25)), ("back", (.65, 1.95, 3.2)), ("front", (.62, 3.8))):
        for i, u in enumerate(us): [on(h.w[q].F @ T4((.045, u, ZF + .57 + 1.16 * r)) @ Rx(rad(random.Random(i + r).uniform(-2, 2))) @ Ry(PI / 2), lambda: pallet(T4((0, 0, 0)), 1.2, 1.12)) for r in ((0, 1) if q != "front" else (0,))]
    zr = 3.32; f = lambda u, v: (-2.55 + 5.1 * v, -2.62 + 5.24 * u, zr - .10 * math.sin(PI * u) - abs(2 * v - 1) ** 1.25 * .82 - .035 * math.sin(u * PI * 6) * abs(2 * v - 1) + .02 * math.sin(v * 12)); P.tarp(f, 14, 16, CLOTHB, .02, 0, .012)
    [blk(-.05, .05, y - .05, y + .05, ZF if abs(y) < 2 else SKIRT, zr - .20, PLANK) for y in (-2.33, 2.33)]; beam((0, -2.5, zr - .24), (0, 2.5, zr - .24), .08, .08)
    top = lambda x, y: f((y + 2.62) / 5.24, (x + 2.55) / 5.1)[2] - .012; q = np.linspace(-2, 2, 13)
    for a, b in zip(q, q[1:]):
        for m in (1, -1): hexa([(a, m * 2.17 - .02, 2.58), (b, m * 2.17 - .02, 2.58), (b, m * 2.17 + .02, 2.58), (a, m * 2.17 + .02, 2.58)], [(a, m * 2.17 - .02, top(a, m * 2.17)), (b, m * 2.17 - .02, top(b, m * 2.17)), (b, m * 2.17 + .02, top(b, m * 2.17)), (a, m * 2.17 + .02, top(a, m * 2.17))], CLOTHB)
        for m in (1, -1): hexa([(m * 1.97 - .02, a, 2.58), (m * 1.97 + .02, a, 2.58), (m * 1.97 + .02, b, 2.58), (m * 1.97 - .02, b, 2.58)], [(m * 1.97 - .02, a, top(m * 1.97, a)), (m * 1.97 + .02, a, top(m * 1.97, a)), (m * 1.97 + .02, b, top(m * 1.97, b)), (m * 1.97 - .02, b, top(m * 1.97, b))], CLOTHB)
    for y in (-2.55, 0, 2.55): [wire([(m * 2.5, y, 2.48), (m * 3.0, y * 1.08, 1.2), (m * 3.35, y * 1.1, -.02)], .008) if y else None for m in (1, -1)]; [spike((m * 3.35, y * 1.1, SKIRT), (m * .03, 0, 1), .03, .85, RUST, 5) if y else None for m in (1, -1)]
    P.tarp(lambda u, v: (-1.2 + 1.9 * v, 1.0 + 1.0 * u, zr + .035 - .10 * math.sin(PI * (1.0 + u + 2.62) / 5.24) - abs(2 * ((-1.2 + 1.9 * v + 2.55) / 5.1) - 1) ** 1.25 * .82), 4, 6, CLOTH, .012, .1, .012); crate(2.5, -1.9, -.05, yaw=.2); dr(2.45, 1.95, -.02, PBLU, lid=False); a = bulb(0, .3, zr - .20, .62); return h.rec("Door_Plank", lights=[li(a, 28)], beds=[pose(-.85, -1.6, ZF)], windows=1, _in=[((1.6, -1.85, 1.75), (-1.2, 1.2, .9))])


def market_stand():
    w = 1.35; [blk(x - .04, x + .04, y - .04, y + .04, -.12, 2.62 if x < 0 else 2.28, PLANK) for x in (-1.1, .75) for y in (-w, w)]; lie(-1.14, -1.06, -w - .1, w + .1, 2.56, 2.64); lie(.71, .79, -w - .1, w + .1, 2.22, 2.30)
    P.tarp(lambda u, v: (-1.28 + 2.58 * v, -w - .18 + (2 * w + .36) * u, 2.68 - .42 * v - .05 * math.sin(u * PI * 3) ** 2 * math.sin(PI * v) - .30 * max(0, v - .86) / .14), 10, 9, CLOTH, .012, .10, .010);
    blk(.12, .82, -1.2, 1.2, .90, .955, PLANK); place(corr(2.36, .84, waves=18, nv=1), T4((.79, 0, .05))); [blk(x - .035, x + .035, y - .035, y + .035, -.1, .90, PLANK) for x in (.17, .74) for y in (-1.15, 0, 1.15)]; lie(.14, .74, -1.15, 1.15, .42, .45); nail(T4((.79, 0, 0)), [("haz", -.1, .62, 1), ("hub", .85, .5, 0)], -.02, .8)
    crate(.45, -.90, .955, (.42, .46, .16), .1); [chunk(.055, (PYEL, PRED, POLI)[k % 3], (.34 + .11 * (k % 3), -1.05 + .10 * (k // 3), 1.13), k) for k in range(12)]; tins(-.45, .10, .32, .955, 6, 1); tins(-.45, .10, .50, .955, 7, 1); put([lathe([(0, 0), (.14, 0), (.16, .10), (.17, .10), (.15, .115), (.13, .02), (0, .02)], (0, 0, 0), RUST, 12)], T4((.42, .38, .955))); J.can(T4((.45, .92, .955)) @ Matrix.Scale(.8, 4), POLI); bar((.35, .62, .975), (.65, .70, .985), .03, .05, STEEL)
    lie(-1.13, -.80, -w, w, 1.30, 1.335); lie(-1.13, -.80, -w, w, .55, .585); [bar((-1.10, y, 1.30), (-.83, y, 1.30), .04, .04, PLANK) for y in (-w, w)]; tins(-1.2, 1.2, -.96, 1.335, 9, 1); [crate(-.97, y, .585, (.3, .42, .24), .05) for y in (-1.0, -.4)]; J.can(T4((-.97, .5, .585)), PRED); [put([tube([(0, 0, 0), (0, .02, -.28)], .006, IRON, 4), lathe([(0, 0), (.06, .02), (.07, .12), (.03, .2), (0, .2)], (0, 0, -.48), m, 8)], T4((.75, y, 2.22))) for y, m in ((-.8, RUST), (-.3, STEEL), (.7, RUST))]; a = bulb(.1, .3, 2.45, .25)
    return dict(counter_cm=[240, 95.5], lights=[li(a, 22)], posts=[pose(-.35, 0, 0)], _way={"behind": [(-.35, 3.0, 0), (-.35, 0)]})


def heal_tent():
    s = 2.0; zr, ze = 3.05, 2.15; f = lambda y: zr - abs(y) / s * (zr - ze); blk(-s, s, -s, s, SKIRT, .03, DIRT); lie(-s + .02, s - .02, -s + .02, s - .02, .03, .06, PLANK)
    for m in (1, -1): P.tarp(lambda u, v, m=m: (-s - .02 + (2 * s + .35) * u, m * (s + .12) * v, zr + .02 - (zr - ze + .05) * v - .06 * math.sin(PI * v) * (1 + .3 * math.sin(u * PI * 4))), 10, 6, CLOTHB, .016, 0, .008); P.tarp(lambda u, v, m=m: (-s + 2 * s * u, m * (s + .03 + .02 * math.sin(u * PI * 6)), ze - .02 - (ze - .02 - SKIRT) * v), 10, 3, CLOTHB, .018, 0, .0)
    q = lambda y, z: (-s, y, z); W.solid([q(-s, SKIRT), q(s, SKIRT), q(s, ze - .02), q(0, zr - .02), q(-s, ze - .02)], (.02, 0, 0), CLOTHB)
    [tube([(x, 0, .0), (x, 0, zr)], .035, PLANK, 7) for x in (-s + .08,)]; [tube([(x, m * (s - .05), -.3), (x, m * (s - .05), ze - .02)], .03, PLANK, 7) for x in (-s + .08, 0, s - .02) for m in (1, -1)]; [beam((s - .02, 0, zr - .02), (s - .02, m * (s - .05), ze - .02), .06, .06) for m in (1, -1)]; beam((-s, 0, zr - .10), (s + .25, 0, zr - .10), .07, .07)
    # ---- the front's flaps tied back; the red cloth over the way in, its cross of white cloth
    for m in (1, -1): P.tarp(lambda u, v, m=m: (s + .02 + .05 * math.sin(u * 14), m * (s - .02 - .50 * u * (1 - .55 * math.sin(PI * min(1, v * 1.1)))), (f(s - .5 * u) - .05) * (1 - v) + .05 * v), 5, 7, CLOTHB, .014, 0, .006)
    cloth((s + .30, -.45, 2.98), (s + .30, .45, 2.98), (s + .32, .44, 2.36), (s + .32, -.44, 2.36), CLOTH, 4, 0, .10, 4); [blk(s + .318, s + .334, -a, a, 2.67 - b, 2.67 + b, "paint_white") for a, b in ((.17, .055), (.055, .17))]
    fb = lambda x, y: [bar((x - .9, y + d, .40), (x + .9, y + d, .40), .04, .04, RUST) for d in (-.35, .35)] + [bar((x + e, y + d, .04), (x + e, y + d, .42), .035, .035, RUST) for e in (-.8, .8) for d in (-.35, .35)] + [blk(x - .9, x + .9, y - .34, y + .34, .41, .47, CLOTHB)]
    fb(-1.0, 1.45); blk(-1.85, -1.45, -1.75, -.75, .72, .76, PLANK); [blk(x - .03, x + .03, y - .03, y + .03, .06, .72, PLANK) for x in (-1.82, -1.48) for y in (-1.72, -.78)]; tins(-1.65, -.85, -1.65, .76, 5, 1); [lathe([(0, 0), (.04, 0), (.04, .13), (.015, .17), (.015, .21), (0, .21)], (-1.55, -1.6 + .16 * k, .76), GLASS, 8) for k in range(4)]; bucket(-1.2, -1.75, .06); a = bulb(-.2, 0, zr - .07, .45)
    return dict(room=room(-s + .05, -s + .1, s, s - .1, .06, ze - .02), room_note="the ceiling is a ridge: 215 at the walls, 300 in the middle", lights=[li(a, 28)], posts=[pose(-1.0, -1.1, .06, 180), pose(.3, -.3, .06)], beds=[pose(.55, -1.36, .06)], patient=pose(-1.0, 1.45, .47), open_front_cm=[300, 215], _way={"in": [(3.6, 0, 0), (0, 0), (-1.0, -1.1)]}, _in=[((1.7, -1.2, 1.7), (-1.4, .6, .9))], _lowroof=1)


def water_still():
    # ---- the boiler over its fire, the coil in a barrel, the clean water's basin
    [blk(-.95 + dx, -.75 + dx, y - .10, y + .10, -.10, .42, BRICK) for dx in (0, .55) for y in (-.95, -.45)]; dr(-.55, -.70, .42, RUST, R=.33, H=.95); lathe([(0, 0), (.31, 0), (.20, .16), (.07, .28), (.05, .28), (0, .28)], (-.55, -.70, 1.345), "engine_alloy", 14); [chunk(.07, COAL, (-.55 + .13 * math.cos(k * 2.1), -.70 + .13 * math.sin(k * 2.1), .03), k) for k in range(6)]
    J.pipe([(-.55, -.70, 1.60), (-.55, -.70, 1.95), (-.30, -.35, 2.02), (.05, .15, 1.92), (.10, .30, 1.35)], .035, "bolt_rust", 8); [blk(-.18 + a, -.04 + a, .32 + b, .46 + b, -.10, .55, PLANK) for a in (0, .50) for b in (-.22, .22)]; blk(-.25, .55, 0.0, .72, .55, .62, PLANK); dr(.12, .36, .62, PBLU, lid=False, R=.31, H=.80); lathe([(0, 0), (.285, 0), (.285, .012), (0, .012)], (.12, .36, 1.30), GLASS, 14)
    J.pipe([(.40, .36, .78), (.56, .36, .78), (.62, .30, .68), (.62, .28, .62)], .022, "bolt_rust", 7); lathe([(0, 0), (.30, 0), (.38, .34), (.40, .34), (.40, .36), (.36, .36), (.28, .03), (0, .03)], (.75, .22, .0), STEEL, 14); lathe([(0, 0), (.335, 0), (.335, .01), (0, .01)], (.75, .22, .25), GLASS, 14); dr(-.75, .75, 0, PBLU, band=PCRE); dr(-.15, 1.15, 0, PBLU); bucket(.80, -.45); bucket(.62, -.72, mat=RUST); [beam((-.5 + .1 * k, -1.35 + .09 * (k % 3), .06 + .1 * (k // 3)), (.15 + .1 * k, -1.30 + .09 * (k % 3), .06 + .1 * (k // 3)), .09, .09) for k in range(6)]
    [blk(-1.05, -.97, y - .04, y + .04, -.1, 2.35, PLANK) for y in (-1.1, 1.1)]; [blk(.92, 1.0, y - .04, y + .04, -.1, 2.55, PLANK) for y in (-1.1, 1.1)]; tin(-1.0, .96, -1.1, 1.1, 2.34, 2.54, (.2, .3, .2), seed=23, under=RUST); return dict(basin=ue((.75, .22, .26)), smoke=[ue((-.55, -.70, .35))], posts=[pose(1.58, .22, 0, 180)], fire=ue((-.55, -.70, .15)))


def garden():
    rng = random.Random(3)
    def tub(x, y, L, w, h, mat): blk(x - w / 2, x + w / 2, y - L / 2, y + L / 2, -.10, h - .04, mat); [lie(x + m * w / 2 - .025, x + m * w / 2 + .025, y - L / 2 - .02, y + L / 2 + .02, h - .08, h, mat) for m in (1, -1)]; [grain(lie(x - w / 2, x + w / 2, y + m * L / 2 - .025, y + m * L / 2 + .025, h - .08, h, mat)) for m in (1, -1)]; blk(x - w / 2 + .03, x + w / 2 - .03, y - L / 2 + .03, y + L / 2 - .03, h - .06, h - .025, DIRT)
    def plant(x, y, z, h): n = 6; [P.leaf_strip([(x, y, z), (x + .10 * math.cos(a) * h, y + .10 * math.sin(a) * h, z + h * .6), (x + .34 * math.cos(a) * h, y + .34 * math.sin(a) * h, z + h * (.85 + .2 * (k % 2)))], [.012, .045, .006], "paint_olive", t=.004, bow=.25) for k, a in enumerate([2 * PI * k / n + rng.random() for k in range(n)])]
    for x in (-.55, .5):
        tub(x, -.72, 1.25, .62, .42, PLANK if x < 0 else PBLU); tub(x, .72, 1.25, .62, .42, RUST if x < 0 else PLANK); [plant(x + rng.uniform(-.14, .14), y + rng.uniform(-.05, .05), .39, rng.uniform(.26, .42)) for y in (-1.18, -.86, -.55, -.28, .30, .60, .90, 1.18)]
    # ---- the old windows leaned together over them
    for m in (1, -1):
        for y in (-.98, 0, .98) if m < 0 else (-.98, .98):
            M = T4((m * 1.0, y, .30)) @ Ry(rad(-34 * m)); put([blk(-.02, .02, -.47, -.41, 0, 1.55, PCRE), blk(-.02, .02, .41, .47, 0, 1.55, PCRE), *[lie(-.02, .02, -.41, .41, z, z + .06, PCRE) for z in (0, .74, 1.49)]], M); [put([bar((0, -.41, z), (0, .41, z), .012, .012, PCRE)], M) for z in (.38, 1.12)]; put([blk(-.004, .004, -.41, .10, .80, 1.49, GLASS)], M) if (y > 0) == (m > 0) else None
    lie(-.05, .05, -1.5, 1.5, 1.56, 1.62); [[beam((m * 1.0, y, -.08), (m * .02, y, 1.58), .06, .06) for m in (1, -1)] for y in (-1.49, 1.49)]; bucket(1.30, 1.55); dr(-1.25, 1.75, -.02, PBLU, lid=False); return dict(beds_of="four tubs", posts=[pose(1.75, -.2, 0, 180)])


def mech_shed():
    zx = lambda x: 2.75 + (x + 2) / 4 * .45; h = Hut(-2, 2, -2.5, 2.5, zx, {"front": [(0, 3.9, ZF - .02, 2.72)], "right": [(-.3, .8, 1.4, 2.0)]}, seed=81, floor=CONC); h.w["front"].frame(h.w["front"].holes[0], w=.10); h.wins("right", 2); ramp(2.06, 0, 4.1, .45, CONC); zt = tin(-2, 2, -2.5, 2.5, zx(-2), zx(2), (.28, .65, .28), seed=82)
    nail(h.w["left"].F @ T4((0, 2, 0)), [("doorr", -1.0, 1.0, 3), ("hoodb", .9, 1.3, -3)], .02); nail(h.w["right"].F @ T4((0, 2, 0)), [("doory", 1.2, 1.0, 3)], .02); nail(h.w["back"].F @ T4((0, 2.5, 0)), [("haz", -1.2, 1.6, 2), ("doorc", 1.0, 1.1, 3)], .02)
    blk(-1.92, -1.30, -2.2, .4, ZF + .82, ZF + .90, PLANK); [blk(x - .05, x + .05, y - .05, y + .05, ZF, ZF + .82, PLANK) for x in (-1.85, -1.38) for y in (-2.1, .3)]; z = ZF + .90; W.shelf(T4((-1.68, 1.55, ZF)), 4, 1.5, 1.2, 5); crate(-1.62, -1.8, z, (.34, .5, .22), .1, PRED); blk(-1.70, -1.45, -.30, -.12, z, z + .22, IRON); put([lathe([(0, 0), (.16, 0), (.16, .05), (.05, .06), (0, .06)], (0, 0, 0), RUST, 12)], T4((-1.6, -1.0, z))); [put([tyre_(.33, .2, 12)], T4((1.35, 2.05, ZF + .10 + .2 * k)) @ Rz(k)) for k in range(3)]
    a = bulb(-.4, 0, zx(-.4), .30); [put([tyre_(.33, .2, 12)], T4((.2, 1.2, zt(.2) + .09)))]; r = h.rec(None, lights=[li(a, 34)], posts=[pose(-.85, -.9, ZF, 180)], windows=1); d = door_(None, 2, 0, 3.9, 2.57); r["doors"] = [d]; r.update(_way={"in": [(3.6, 0), (0, 0), (-.85, -.9)]}, _in=[((1.7, -2.1, 1.7), (-1.5, .8, .9))]); return r


def radio_mast():
    H = 8.7; R = lambda z: .46 - .34 * z / H; A = [rad(90 + 120 * k) for k in range(3)]; p = lambda k, z: V((R(z) * math.cos(A[k % 3]), R(z) * math.sin(A[k % 3]), z)); blk(-.7, .7, -.7, .7, SKIRT, .06, CONC); [tube([p(k, .0), p(k, H)], .026, RUST, 6) for k in range(3)]; n = 11; Z = [H * i / n for i in range(n + 1)]
    for i in range(n):
        for k in range(3): bar(p(k, Z[i + 1]), p(k + 1, Z[i + 1]), .018, .018, RUST); bar(p(k, Z[i]), p(k + 1, Z[i + 1]), .015, .015, IRON) if (i + k) % 2 else bar(p(k + 1, Z[i]), p(k, Z[i + 1]), .015, .015, IRON)
    tube([(0, 0, H - .3), (0, 0, 10.2)], .015, STEEL, 5); [bar((0, -.5 + .06 * i, 9.2 + .22 * i), (0, .5 - .06 * i, 9.2 + .22 * i), .014, .014, STEEL) for i in range(4)]
    def dish(r, M): put([lathe([(0, 0)] + [(r * q, .34 * r * q * q) for q in (.35, .7, 1.0)] + [(r * q, .34 * r * q * q - .018) for q in (1.0, .7, .35)] + [(0, -.018)], (0, 0, 0), "paint_white", 16), *[bar((r * .8 * math.cos(a), r * .8 * math.sin(a), .22 * r), (0, 0, .75 * r), .010, .010, IRON) for a in (0, 2.1, 4.2)], lathe([(0, 0), (.04, 0), (.04, .08), (0, .08)], (0, 0, .72 * r), IRON, 8), bar((0, 0, -.02), (0, 0, -.35), .05, .05, IRON)], M)
    dish(.62, T4((.52, 0, 6.6)) @ Ry(rad(72))); dish(.45, T4((-.10, .50, 7.6)) @ Rx(rad(-75))); dish(.40, T4((-.15, -.62, 5.3)) @ Rx(rad(70)))
    for k in range(3):
        a = A[k] + rad(0); e = V((3.1 * math.cos(a), 3.1 * math.sin(a), .10)); [tube([p(k, z), e], .007, IRON, 4) for z in (H * .55, H * .93)]; blk(e.x - .2, e.x + .2, e.y - .2, e.y + .2, SKIRT, .10, CONC)
    blk(.42, .78, -.32, .32, .06, .95, POLI); [lathe([(0, 0), (.05, 0), (.05, .02), (0, .02)], (0, 0, 0), STEEL, 8).__setattr__("matrix_world", T4((.78, y, .70)) @ Ry(PI / 2)) for y in (-.18, 0, .18)]; blk(.781, .79, -.24, .24, .38, .58, GLASS); wire([(.6, -.1, .95), (.35, -.05, 1.3), (.26, -.05, 3.2)], .012); lathe([(0, 0), (.06, 0), (.06, .10), (.03, .14), (0, .14)], (.0, .0, 10.18), PRED, 8); return dict(height_cm=1030, lights=[li((0, 0, 10.35), 18, True, (1, .16, .08), 900, "beacon")], posts=[pose(1.45, 0, 0, 180)], guys_radius_cm=310)


def camp_kitchen():
    X, Y = 1.35, 1.75; [blk(x - .05, x + .05, y - .05, y + .05, -.12, 2.42 + (x > 0) * .22, PLANK) for x in (-X, X) for y in (-Y, Y)]; tin(-X, X, -Y, Y, 2.40, 2.62, (.25, .35, .25), seed=91); lie(-X - .05, -X + .05, -Y, Y, 2.31, 2.40)
    x, y = -.35, .95; b = dr(x, y, 0, RUST, lid=False, H=.80); blk(x + .27, x + .30, y - .12, y + .12, .12, .36, COAL); lathe([(0, 0), (.27, 0), (.27, .03), (0, .03)], (x, y, .66), COAL, 12); [bar((x - .3, y + d, .81), (x + .3, y + d, .81), .02, .02, IRON) for d in (-.16, 0, .16)]; lathe([(0, 0), (.20, 0), (.24, .08), (.24, .26), (.255, .28), (.225, .28), (.215, .10), (.18, .03), (0, .03)], (x, y, .82), IRON, 14); lathe([(0, 0), (.215, 0), (.215, .01), (0, .01)], (x, y, 1.03), DIRT, 12)
    tube([(x - .24, y + .1, .55), (x - .55, y + .1, .60), (x - .60, y + .1, .8), (x - .60, y + .1, 3.15)], .06, RUST, 8); lathe([(.07, 0), (.17, -.02), (.17, 0), (0, .10), (0, .08), (.06, .02), (.07, 0)], (x - .60, y + .1, 3.22), RUST, 8); blk(.45, 1.05, -1.60, .60, .86, .92, PLANK); [blk(a - .04, a + .04, c - .04, c + .04, -.10, .86, PLANK) for a in (.5, 1.0) for c in (-1.5, .5)]; lie(.50, 1.0, -1.5, .5, .36, .40); place(corr(2.1, .55, waves=15, nv=1), T4((1.055, -.5, .30)))
    tins(-1.45, -.75, .62, .92, 4, 1); put([lathe([(0, 0), (.15, 0), (.17, .14), (.18, .155), (.155, .155), (.14, .02), (0, .02)], (0, 0, 0), STEEL, 12)], T4((.75, -.35, .92))); [put([lathe([(0, 0), (.09, 0), (.12, .04), (.11, .04), (.08, .012), (0, .012)], (0, 0, 0), STEEL, 10)], T4((.78, .05 + .24 * k, .92))) for k in range(2)]; crate(.72, -1.25, .40, (.36, .4, .24)); bucket(.75, -.4, .40, RUST); [put([bar((0, 0, 0), (0, .01, -.30), .012, .02, STEEL), lathe([(0, 0), (.10, 0), (.11, .02), (0, .03)], (0, 0, -.36), IRON, 8)], T4((-X + .06, q, 2.28))) for q in (-1.2, -.8, -.4)]
    dr(-1.0, -1.35, 0, PBLU, lid=False); a = bulb(.1, -.3, 2.50, .25); return dict(smoke=[ue((x - .60, y + .1, 3.32))], lights=[li(a, 24)], posts=[pose(-.15, -.2, 0), pose(.45, 1.2, 0, 180)], fire=ue((x, y, .70)), _way={"in": [(-.2, -3.0, 0), (-.15, -.2)]})


def bench():
    [put([tyre_(.31, .20, 12)], T4((0, y, .02 + .10 + .19 * k)) @ Rz(k)) for y in (-.72, .72) for k in range(2)]; lie(-.24, .22, -1.05, 1.05, .40, .455); lie(-.36, -.31, -1.0, 1.0, .68, .90, PBLU); [bar((-.22, y, .35), (-.345, y, .92), .05, .05, RUST) for y in (-.72, .72)]; blk(-.22, .20, -.30, .28, .455, .485, CLOTH); return dict(seats=[pose(0, y, .46) for y in (-.45, .45)])


# ================================================================================================ the villages' houses
def house_container():
    x0, x1, y0, y1 = -3.05, 3.05, -2.47, 2.47; zc = 2.74; b = BI = .0; h = Hut(x0, x1, y0, y1, zc, {"front": [(1.25, 1.0, 1.2, 1.95)], "left": [(-1.2, .9, 1.35, 2.0)], "back": [(-1.2, .8, 1.4, 2.0)]}, door=-1.0, seed=101, skin="none", core=PCRE, posts=None)
    # ---- two containers side by side, each its own paint
    for q, w in h.w.items():
        for a, c, m in ([(0, w.L, PRED if q == "left" else PCRE)] if q in ("left", "right") else [(0, w.L / 2, PCRE if q == "front" else PRED), (w.L / 2, w.L, PRED if q == "front" else PCRE)]):
            cut = [(u0 - .10, u1 + .10, z0, z1) for u0, u1, z0, z1 in w.holes if a < (u0 + u1) / 2 < c]; E = sorted({a, c, *[e for u in cut for e in u[:2]]})
            for e0, e1 in zip(E, E[1:]):
                hs = [u for u in cut if u[0] < (e0 + e1) / 2 < u[1]]; zs = [(ZF, zc)] if not hs else [(ZF, hs[0][2] - .08), (hs[0][3] + .10, zc)]
                for z0, z1 in zs:
                    if z1 - z0 > .06 and e1 - e0 > .05: place(corr(e1 - e0, z1 - z0, m, waves=max(1, round((e1 - e0) / .27)), nv=1), w.F @ T4((.024, (e0 + e1) / 2, z0)) @ Matrix.Diagonal((1.7, 1, 1, 1)))
    for x in (x0, x1):
        for y, m in ((y0, PCRE), (-.075, PCRE), (.075, PRED), (y1, PRED)): blk(x - .064, x + .064, y - .064, y + .064, ZF - .025, zc + .13, m)
        lie(x - .06, x + .06, y0, -.004, zc + .005, zc + .12, PCRE); lie(x - .06, x + .06, .004, y1, zc + .005, zc + .12, PRED)
    for y, m in ((y0, PCRE), (y1, PRED), (-.065, PCRE), (.065, PRED)): grain(lie(x0, x1, y - .052, y + .052, zc + .005, zc + .114, m))
    blk(x0 + .02, x1 - .02, y0 + .02, y1 - .02, zc, zc + .05, PCRE); [[blk(x0 + .15 + .6 * k, x0 + .5 + .6 * k, a, c, zc + .045, zc + .075, m) for k in range(10)] for a, c, m in ((y0 + .1, -.15, PCRE), (.15, y1 - .1, PRED))]; grain(lie(x0 + .08, x1 - .08, -.06, .06, zc - .10, zc - .001, RUST)); [blk(x - .05, x + .05, -.05, .05, ZF, zc - .10, RUST) for x in (-1.9,)]
    h.wins("front", 0, PYEL); h.wins("left", 2); h.wins("back", 2); h.step(land=.6); nail(h.w["right"].F @ T4((0, 3.05, 0)), [("doorb", -1.5, 1.1, 3), ("plate", 1.2, 1.5, 4)], .05); nail(h.w["left"].F @ T4((0, 3.05, 0)), [("haz", -1.6, 1.3, 2)], .05)
    # ---- the roof lived on: a shade on poles, a barrel, a chair, the aerial; the porch's sheet over the door
    z = zc + .08; [blk(x - .035, x + .035, y - .035, y + .035, z - .02, z + 1.95 + (x > 0) * .15, PLANK) for x in (-.6, 1.9) for y in (.45, 2.2)]; P.tarp(lambda u, v: (-.85 + 3.0 * u, .25 + 2.15 * v, z + 1.97 + .15 * u - .14 * math.sin(PI * u) * math.sin(PI * v)), 9, 7, CLOTHB, .014, .05, .012); put(seat((0, 0, 0), .48, legs=.26), T4((.7, 1.3, z + .40)) @ Rz(.3)); dr(-1.6, 1.5, z, PBLU); crate(1.5, 1.8, z, (.5, .5, .4), .2); dr(-2.4, -1.6, z, RUST); tube([(-2.7, 2.2, z), (-2.7, 2.2, z + 2.4)], .02, IRON, 5); [bar((-2.7, 2.2 - q, z + 2.3 - .25 * k), (-2.7, 2.2 + q, z + 2.3 - .25 * k), .014, .014, IRON) for k, q in enumerate((.25, .4, .32))]
    place(corr(1.9, 1.05, waves=13, nv=1), T4((x1 + .08, -1.0, zc + .02)) @ Ry(rad(100))); [bar((x1 + .06, -1.0 + m * .85, 2.1), (x1 + .95, -1.0 + m * .85, zc - .18), .03, .03, IRON) for m in (1, -1)]; rail([(x1 - .1, .2, zc + .08), (x1 - .1, y1 - .1, zc + .08), (-.9, y1 - .1, zc + .08)], .85, RUST, 2, step=1.4); put([tyre_(.33, .2, 12)], T4((3.45, 2.0, .10))); crate(3.5, .55, -.05, (.5, .5, .4), .2)
    a = bulb(1.2, -1.2, zc, .32); c = bulb(-1.2, 1.2, zc, .32); e = bulb(x1 + .5, -1.0, zc - .06, .16); return h.rec("Door_Tin", lights=[li(a, 30), li(c, 30), li(e, 22)], beds=[pose(-1.85, 1.84, ZF), pose(-1.85, -1.84, ZF)], windows=3, _in=[((2.7, -2.1, 1.75), (-1.8, 1.0, .9))], _way={"in": [(x1 + 1.9, -1.0), (2.2, -1.0), (0, -.6)]})


def house_cars():
    X, Y = 2.75, 3.0; zx = lambda x: 2.85 + (x + X) / (2 * X) * .60; h = Hut(-X, X, -Y, Y, zx, {"front": [(-1.7, 1.0, 1.25, 1.95)], "left": [(.2, 1.0, 1.4, 2.05)], "back": [(1.2, .9, 1.45, 2.05)]}, door=.5, seed=111, kinds=("flat", "corr", "flat")); h.wins("front", 0, PRED); h.wins("left", 2); h.wins("back", 2); h.step(); zt = tin(-X, X, -Y, Y, zx(-X), zx(X), (.30, .75, .30), seed=112)
    car_wall(h.w["right"], .1, 5.4, 13, x=.015); w = h.w["left"]; car_wall(w, .1, 1.95, 14, x=.015); car_wall(w, 3.2, 5.4, 15, x=.015); nail(w.F, [("hoodr", 2.55, .72, 2)], .015); nail(h.w["front"].F @ T4((0, Y, 0)), [("hoodb", -1.7, .70, 2), ("doorc", 1.95, .68, 3), ("doory", 2.05, 1.72, -3), ("hub", -.55, 2.2, 0), ("plate", -2.55, 2.35, 3)], .02); nail(h.w["back"].F @ T4((0, Y, 0)), [("doorr", -2.0, .7, 3), ("hoody", -.7, .8, -2), ("doorb", 1.9, .7, 3), ("doorc", .6, .75, -2)], .02)
    # ---- a car on the roof, its nose over the door; the porch on two poles
    on(T4((-.45, 0, zt(-.45) + .0)) @ Ry(rad(-6.2)) @ Rz(rad(4)), lambda: W.sedan(PBLU, 5, False, True)); [tube([(X + .62, y, SKIRT), (X + .62, y, zx(X + .62) + .01)], .05, RUST, 7) for y in (-Y + .1, -.45, 1.45, Y - .1)]; [put([tyre_(.33, .2, 12)], T4((3.2, 2.3, .10 + .2 * k)) @ Rz(k)) for k in range(2)]; put(seat((0, 0, 0), .5, legs=.3), T4((3.2, -1.2, .42)) @ Rz(.0)); dr(3.15, -2.4, -.02, RUST, PYEL, lid=False)
    a = bulb(.9, -1.2, zx(.9), .45); c = bulb(-.9, 1.2, zx(-.9), .40); e = bulb(X + .4, .5, zx(X + .4), .30); return h.rec("Door_Car", lights=[li(a, 30), li(c, 30), li(e, 22)], beds=[pose(-1.60, 2.40, ZF), pose(-1.60, -2.40, ZF)], windows=3, _in=[((2.4, -2.6, 1.8), (-1.8, 1.2, .9))])


def house_ruin():
    X, Y = 3.0, 3.4; z0 = 2.80; t = .24; zx = lambda x: 2.80 + (X - abs(x)) * .28; rng = random.Random(4); H = {"front": [(-1.9, 1.0, 1.05, 2.0)], "left": [(.3, 1.0, 1.05, 2.0)], "right": [(-.6, .9, 1.1, 2.0)]}; D = .7
    h = Hut(-X, X, -Y, Y, zx, H, door=D, seed=121, skin="none", core=BRICK, posts=None, floor=BOARDS, foot=CONC, breaks=(0,), t=t)
    # ---- the plaster left on the brick outside, the breaks patched with iron, boards and a door
    def coat(q, spans):
        w = h.w[q]
        for a, b, z, z1, m in spans:
            c, d, n = (a + b) / 2, (z + z1) / 2, 18; e = [2 * PI * (k + rng.uniform(-.2, .2)) / n for k in range(n)]; s_ = [1 / max(abs(math.cos(q_)), abs(math.sin(q_))) * rng.uniform(.68, 1.0) for q_ in e]; put([W.solid([(.002, c + (b - a) / 2 * math.cos(q_) * k, d + (z1 - z) / 2 * math.sin(q_) * k) for q_, k in zip(e, s_)], (.014, 0, 0), m)], w.F)
    coat("front", [(.10, .85, 1.3, 2.6, "plaster"), (2.15, 3.2, .3, 1.6, "plaster"), (5.0, 6.6, 1.5, 2.65, "plaster")]); coat("left", [(.2, 1.6, .4, 2.4, "plaster"), (3.8, 5.6, .9, 2.5, "plaster")]); coat("back", [(.3, 2.4, .3, 2.2, "plaster"), (4.2, 6.2, 1.0, 2.6, "plaster")]); coat("right", [(.3, 1.5, .3, 2.0, "plaster"), (3.6, 5.6, .5, 2.6, "plaster")])
    def sheet(q, u, w_, z, h_, m=CORR): place(corr(w_, h_, m, waves=max(2, round(w_ / .13)), nv=1), h.w[q].F @ T4((.045, u, z)) @ Rx(rad(rng.uniform(-2, 2))))
    sheet("front", 6.15, .95, .25, 1.35); sheet("front", 5.55, .85, .20, 1.5, RUST); sheet("left", 4.9, .9, .2, 1.6); sheet("back", 3.4, 1.0, .2, 2.3); sheet("back", 2.6, .85, .25, 2.0, RUST); nail(h.w["front"].F @ T4((0, Y, 0)), [("doorb", -2.85, .75, 2)], -.01); nail(h.w["right"].F @ T4((0, X, 0)), [("doorr", .7, .85, 3), ("plate", 1.8, 1.5, 4)], -.01); nail(h.w["back"].F @ T4((0, Y, 0)), [("hoody", 1.9, .9, 3)], -.01)
    [blk(x - .16 + .06 * sx, x + .16 + .06 * sx, y - .16 + .06 * sy, y + .16 + .06 * sy, SKIRT, 2.55 - .22 * k, BRICK) for k, (x, y, sx, sy) in enumerate(((X, Y, 1, 1), (X, -Y, 1, -1), (-X, Y, -1, 1), (-X, -Y, -1, -1)))]
    for q in ("front", "left", "right"): h.wins(q, 2 if q != "front" else 1, CORR if q == "front" else None)
    h.step(mat=CONC); tin(0, X, -Y, Y, zx(0), zx(X), (.04, .40, .30), seed=122, under=BOARDS); zt = tin(-X, 0, -Y, Y, zx(X), zx(0), (.40, .04, .30), seed=123, under=BOARDS); [beam((s * .10, -Y - .35, zx(0) + .11 + .008 * s), (s * .10, Y + .35, zx(0) + .11 + .008 * s), .24, .03, RUST) for s in (1, -1)]; [grain(lie(-X + .1, X - .1, y - .07, y + .07, 2.72, 2.88)) for y in (-1.6, 1.6)]
    # ---- the old house's chimney at its side
    cx, cy = -1.9, Y + .28; blk(cx - .42, cx + .42, Y + .005, Y + .55, SKIRT, 2.9, BRICK); blk(cx - .30, cx + .30, Y + .01, Y + .48, 2.9, 4.35, BRICK); blk(cx - .35, cx + .35, Y - .04, Y + .53, 4.35, 4.45, BRICK); blk(cx - .20, cx + .20, Y + .11, Y + .37, 4.445, 4.46, COAL)
    dr(X + .5, -.55, -.02, PBLU, lid=False)
    a = bulb(.6, -1.6, 2.74, .28); c = bulb(-.6, 1.6, 2.74, .28); e = lamp_out(X + .34, D + .95, 2.35); return h.rec("Door_Plank", lights=[li(a, 30), li(c, 30), li(e, 22)], smoke=[ue((cx, Y + .24, 4.5))], beds=[pose(-1.65, 2.60, ZF), pose(-1.65, -2.60, ZF)], windows=3, _in=[((2.5, -2.9, 1.8), (-1.8, 1.2, .9))], _way={"in": [(X + 1.7, D), (2.2, D), (0, 0)]})


def house_bus():
    x0, x1, y0, y1 = -1.62, 1.62, -4.0, 4.0; zc = 2.70; D = -.6; t = .06; wins = [(.62 + 1.06 * k, "glass open plate - - plate open glass".split()[k]) for k in range(7)]; wins = [(u, k) for u, k in wins if abs(u + y0 - D) > .47 + DW / 2 + .04 and k != "-"]
    hs = [(u + y0, .90, 1.35, 2.13) for u, k in wins if k == "open"]; h = Hut(x0, x1, y0, y1, zc, {"front": hs, "back": [(1.6, .90, 1.35, 2.13)]}, door=D, seed=131, skin="none", core=PCRE, posts=None, t=t, floor=CHEQ); f = h.w["front"]; bus_face(f.F, 0, 8.0, zc + .05, PRED, wins, D - y0, (1.45, 6.7)); bw = [(.62 + 1.06 * k, "open" if abs(y1 - (.62 + 1.06 * k) - 1.6) < .3 else ("plate", "glass", "plate")[k % 3]) for k in range(7)]; u = y1 - 1.6; bw = [(w, k) for w, k in bw if abs(w - u) > .95] + [(u, "open")]; bus_face(h.w["back"].F, 0, 8.0, zc + .05, PRED, bw, None, (1.3, 6.55)); bus_nose(h.w["left"].F, x1 - x0, zc + .05, PRED)
    r = h.w["right"].F; put([blk(.004, .03, .02, x1 - x0 - .02, ZF, zc - .02, PRED), blk(.03, .045, .5, x1 - x0 - .5, 1.35, 2.15, GLASS), lie(.03, .16, 0, x1 - x0, .24, .42, STEEL), lie(.03, .055, .1, x1 - x0 - .1, 1.0, 1.06, STEEL)], r); put([bar((.07, .45, z), (.07, x1 - x0 - .45, z), .025, .025, RUST) for z in (1.55, 1.8, 2.05)], r); [put([lathe([(0, 0), (.09, 0), (.09, .02), (0, .03)], (0, 0, 0), PRED, 10)], r @ T4((.03, y, .75)) @ Ry(PI / 2)) for y in (.3, x1 - x0 - .3)]; put([tube([(-.13, -.012, zc + .038), (-.13, x1 - x0 + .012, zc + .038)], .155, PRED, 12)], r)
    blk(x0 + .10, x1 - .10, y0 + .10, y1 - .10, zc, zc + .17, PRED); [grain(lie(x0 + .16, x1 - .16, y, y + .05, zc + .16, zc + .19, PRED)) for y in np.arange(-3.4, 3.5, 1.15)]
    # ---- the awning, what is kept on the roof, the stove's pipe
    X = 4.0; ya, yb = -2.6, 1.7; P.tarp(lambda u, v: (x1 - .05 + (X - x1 + .15) * v, ya + (yb - ya) * u, zc + .02 - .36 * v - .11 * math.sin(PI * v) * (.7 + .3 * math.cos(u * PI * 6))), 13, 7, CLOTHB, .014, .08, .010); [tube([(X - .05, y, SKIRT), (X - .05, y, zc - .34)], .035, RUST, 7) for y in (ya + .1, (ya + yb) / 2 + .75, yb - .1)]; put(seat((0, 0, 0), .5, legs=.3), T4((2.6, .85, .42)) @ Rz(.2)); crate(2.7, 1.45 + .1, -.05, (.45, .45, .42), .1); dr(2.2, 2.3, -.02, PBLU, lid=False)
    z = zc + .17; crate(-.3, 2.6, z, (.8, 1.1, .4), .1); [put([tyre_(.35, .22, 12)], T4((.2, .9, z + .11 + .21 * k))) for k in range(2)]; J.roll((-.6, -1.2, z + .15), (.7, -1.0, z + .15), .15, CLOTHB, 2); dr(-.3, -2.6, z + .29, RUST, M=T4((-.7, -2.6, z + .29)) @ Ry(PI / 2)); xp, yp = -1.05, -3.2; tube([(xp, yp, ZF + .7), (xp, yp, z + .95)], .06, RUST, 8); lathe([(.07, 0), (.17, -.02), (.17, 0), (0, .10), (0, .08), (.06, .02), (.07, 0)], (xp, yp, z + 1.02), RUST, 8); lathe([(0, 0), (.24, 0), (.25, .05), (.25, .62), (.22, .70), (0, .70)], (xp, yp, ZF), RUST, 12); blk(xp + .235, xp + .262, yp - .10, yp + .10, ZF + .14, ZF + .34, IRON); h.step(land=.6, mat=PLANK)
    a = bulb(0, -1.6, zc, .30); c = bulb(0, 1.9, zc, .30); e = bulb(2.9, -.4, zc - .32, .16); return h.rec("Door_Car", lights=[li(a, 28), li(c, 28), li(e, 24)], smoke=[ue((xp, yp, z + 1.12))], beds=[pose(-1.02, 2.80, ZF, 90)], windows=3, _in=[((1.3, -3.6, 1.75), (-.8, 1.6, .9))], _way={"in": [(x1 + 1.9, D), (.9, D), (0, 0)]})


def house_plane():
    R = 2.10; zc = 1.30; xs, xe = -4.4, 3.0; at = lambda x, a: (x, (R * (1 if x > -3.2 else max(.30, 1 - ((-3.2 - x) / 1.35) ** 2 * .62))) * math.sin(a), zc + .12 * max(0, -3.2 - x) + (R * (1 if x > -3.2 else max(.30, 1 - ((-3.2 - x) / 1.35) ** 2 * .62))) * math.cos(a))
    X = [-4.55, -4.35, -4.0, -3.6, -3.2, -2.4, -1.6, -.8, 0, .8, 1.6, 2.4, 3.0]; n = 24; tile = lambda x, a: HBAND if abs(math.sin(a)) > .93 and x > -3.3 and math.cos(a) > -.1 else HGREY if math.cos(a) > .2 else HULL
    W.skin(X, n, at, lambda x, a: x > 2.2 and .5 < a < .9, tile, .035, PIN, 5, .03, R); [W.hoop(x, at, -2.15, 2.15, 14, .06, .06) for x in (-3.1, -2.0, -.9, .2, 1.3, 2.3)]
    # ---- the hull's hole patched, the back shut by a plate; the floor; the cradle it lies in
    put([quad((2.15, .75, 3.29), (3.05, .75, 3.29), (3.05, 1.72, 2.62), (2.15, 1.72, 2.62), .02, RUST, .04, .01, .4)], T4((0, 0, .02))); put([lathe([(0, 0), (.95, 0), (.95, .03), (0, .03)], (0, 0, 0), RUST, 18)], T4((-4.56, 0, at(-4.55, 0)[2] - (at(-4.55, 0)[2] - at(-4.55, PI)[2]) / 2)) @ Ry(PI / 2)); r = R - .06; yf = math.sqrt(r * r - (zc - ZF) ** 2) - .01; lie(-3.6, xe, -yf, yf, ZF - .06, ZF, PFLOOR)
    for m in (1, -1): hexa([(-3.7, m * 1.0, SKIRT), (xe - .10, m * 1.0, SKIRT), (xe - .10, m * 2.0, SKIRT), (-3.7, m * 2.0, SKIRT)], [(-3.7, m * 1.0, -.62), (xe - .10, m * 1.0, -.62), (xe - .10, m * 2.06, .38), (-3.7, m * 2.06, .38)], DIRT); [K.box((.55, .5, .34), (x, m * 2.12, .02), CLOTHB, bevel=.07, rot=(0, 0, .1 * m * k)) for k, x in enumerate((-2.8, -1.4, .3, 1.7))]
    blk(-4.4, xe, -1.2, 1.2, SKIRT, -.60, DIRT)
    # ---- its cut end shut by a wall of scrap: the door in it, a window
    D = -.35; hw = lambda u: 0; Y = 2.01; top = lambda y: zc + math.sqrt(max(0, (R - .05) ** 2 - y * y)); ys = [-Y, -1.6, -1.2, -.8, -.4, 0, .4, .8, 1.2, 1.6, Y]; f = Wall((xe - .02, -Y), (xe - .02, Y), SKIRT, lambda u: top(max(-Y, min(Y, u - Y))), [(D + Y - DW / 2, D + Y + DW / 2, ZF - .012, ZF + DH), (.85 + Y - .35, .85 + Y + .35, 1.25, 1.95)], breaks=[y + Y for y in ys[1:-1]], t=.07, seed=141, zs=-.12, kinds=("flat", "plank", "flat", "corr")); f.frame(f.holes[0]); f.frame(f.holes[1], bars=2, sill=True); ramp(xe + .04, D, DW + .3, .6)
    nail(f.F @ T4((0, Y, 0)), [("doorr", 1.0, .62, 3), ("haz", -1.3, 1.1, 88)], .02, .8); tb = [(xe + .02, at(xe, a)[1], at(xe, a)[2]) for a in np.linspace(-2.2, 2.2, 25)]; tube(tb, .05, STEEL, 6)
    # ---- a stub of the wing for a porch on one side, its round windows, an awning of cloth over the door
    for m in (1, -1): [W.port(at, x, m * 1.18, .17) for x in (-2.5, -1.45, -.35, .75)]
    wg = lambda x, y, z: (x, y, z); hexa([wg(-1.6, 1.95, 2.02), wg(1.0, 1.95, 2.02), wg(.75, 3.45, 2.26), wg(-1.1, 3.45, 2.26)], [wg(-1.6, 1.95, 2.10), wg(1.0, 1.95, 2.30), wg(.75, 3.45, 2.44), wg(-1.1, 3.45, 2.32)], HGREY); [tube([(x, 3.3, SKIRT), (x, 3.3, 2.28)], .045, RUST, 7) for x in (-.95, .6)]; put(seat((0, 0, 0), .5, legs=.3), T4((-.1, 2.75, .42)) @ Rz(1.3)); dr(-1.0, 2.7, -.02, PBLU, lid=False)
    zt = ZF + DH + .16; P.tarp(lambda u, v: (xe + .05 + 1.55 * v, D - .95 + 1.9 * u, zt + .10 - .28 * v - .06 * math.sin(PI * v)), 7, 5, CLOTH, .012, .08, .008); [tube([(xe + 1.5, D + m * .88, SKIRT), (xe + 1.5, D + m * .88, zt - .17)], .03, RUST, 6) for m in (1, -1)]; tube([(-2.9, -.7, ZF + .7), (-2.9, -.7, 4.05)], .06, RUST, 8); lathe([(.07, 0), (.17, -.02), (.17, 0), (0, .10), (0, .08), (.06, .02), (.07, 0)], (-2.9, -.7, 4.12), RUST, 8); lathe([(0, 0), (.24, 0), (.25, .05), (.25, .62), (.22, .70), (0, .70)], (-2.9, -.7, ZF), RUST, 12); crate(xe + .5, 1.45, -.05, (.5, .5, .4), .2)
    a = bulb(1.2, 0, 3.28, .55); c = bulb(-1.6, 0, 3.28, .55); w = 1.50; e = door_("Door_Hull", xe - .02, D); pads((-3.7, xe, -1.9, 1.9)); return dict(room=room(-2.55, -w, xe - .1, w, ZF, ZF + 2.42), doors=[e], lights=[li(a, 30), li(c, 30)], smoke=[ue((-2.9, -.7, 4.2))], beds=[pose(-1.45, .99, ZF)], windows=1, _way={"in": [(xe + 1.9, D), (2.2, D), (.2, 0)]}, _box=((-4.6, xe, -2.15, 2.15), 3.45, [("front", D - DW / 2, D + DW / 2, ZF, ZF + DH), ("front", .5, 1.2, 1.25, 1.95)], [(0, 0, 1.6), (-3.0, .4, 1.4), (2.4, 1.0, 1.4)]), _in=[((2.6, -1.2, 1.75), (-2.4, .5, 1.0))])


# ================================================================================================ the villages' things
def water_tower():
    a, b = 1.45, 1.05; Z = 5.3; L = lambda z: a + (b - a) * z / Z; [blk(x * a - .28, x * a + .28, y * a - .28, y * a + .28, SKIRT, .08, CONC) for x in (1, -1) for y in (1, -1)]; [tube([(x * a, y * a, -.1), (x * b, y * b, Z)], .075, RUST, 8) for x in (1, -1) for y in (1, -1)]
    for z in (1.7, 3.5): l = L(z); [beam((-l, m * l, z), (l, m * l, z), .06, .06, RUST) for m in (1, -1)]; [beam((m * l, -l, z), (m * l, l, z), .06, .06, RUST) for m in (1, -1)]
    for z0, z1 in ((.15, 1.7), (1.7, 3.5), (3.5, 5.2)): p, q = L(z0), L(z1); [[bar((-p * s, m * p, z0), (q * s, m * q, z1), .028, .028, IRON), bar((m * p, -p * s, z0), (m * q, q * s, z1), .028, .028, IRON)] for m in (1, -1) for s in (1, -1)]
    [grain(lie(-1.55, 1.55, y - .08, y + .08, Z, Z + .16)) for y in (-1.05, 0, 1.05)]; [lie(-1.5 + .3 * k, -1.24 + .3 * k, -1.55, 1.55, Z + .16, Z + .21) for k in range(10)]; T = Z + .21; R = 1.32; HT = 2.0; n = 60; q = [[V(((R + .018 * math.sin(2 * PI * k / 4)) * math.cos(2 * PI * k / n), (R + .018 * math.sin(2 * PI * k / 4)) * math.sin(2 * PI * k / n), T + HT * j)) for j in (0, 1)] for k in range(n)]; P.shell(q, .02, GALV, closed=True)
    lathe([(0, 0), (R - .03, 0), (R - .03, .02), (0, .02)], (0, 0, T + .01), RUST, 20); lathe([(0, .52), (R + .14, 0), (R + .14, -.03), (0, .48)], (0, 0, T + HT + .01), RUST, 20); [lathe([(R + .02, 0), (R + .045, 0), (R + .045, .06), (R + .02, .06), (R + .02, 0)], (0, 0, T + z), IRON, 24) for z in (.35, 1.0, 1.65)]; on(T4((R + .02, 0, T)), lambda: clad(0, 0, 0, 0, [("plate", .0, 1.3, 4)], .0))
    zt = T + HT + .50; hub = (.42, 0, 9.05); [bar((.16 * x, .16 * y, zt - .10), (.05 * x, .05 * y, 8.95), .035, .035, RUST) for x in (1, -1) for y in (1, -1)]; blk(-.16, .24, -.09, .09, 8.93, 9.17, IRON); tube([(.2, 0, 9.05), (.40, 0, 9.05)], .035, STEEL, 8); bar((-.15, 0, 9.05), (-1.25, 0, 9.08), .04, .04, RUST); put([quad((-1.15, 0, 8.72), (-1.95, 0, 8.62), (-1.95, 0, 9.50), (-1.15, 0, 9.38), .012, PRED, 0, .006, .4)], Matrix.Identity(4)); bar((0, 0, 8.95), (0, 0, zt - .1), .02, .02, STEEL)
    tube([(.55, -.55, T + .02), (.55, -.55, .55), (.9, -.55, .45), (1.0, -.55, .40)], .045, RUST, 8); lathe([(0, 0), (.32, 0), (.40, .34), (.42, .34), (.42, .36), (.38, .36), (.30, .03), (0, .03)], (1.05, -.55, .0), STEEL, 14); [bar((-1.62, y, .0), (-1.40, y, T + HT + .15), .04, .04, RUST) for y in (-.22, .22)]; [bar((-1.62 + .22 * z / 7.65, -.22, z), (-1.62 + .22 * z / 7.65, .22, z), .025, .025, RUST) for z in np.arange(.35, 7.4, .36)]
    return dict(wheel={"piece": "SM_W33_WindPump_Wheel", "at": ue(hub), "axis": "x"}, tap=ue((1.05, -.55, .4)), tank_cm=[round(T * 100), round((T + HT) * 100)])


def wind_wheel():
    n = 14; put([lathe([(0, -.05), (.06, -.05), (.07, .04), (.03, .09), (0, .09)], (0, 0, 0), IRON, 10)], Ry(PI / 2)); [put([tube([(r * math.cos(2 * PI * k / 28), r * math.sin(2 * PI * k / 28), 0) for k in range(29)], .009, RUST, 4)], Ry(PI / 2)) for r in (.42, .74)]
    for k in range(n): M = Rx(2 * PI * k / n); put([quad((-.02, -.045, .34), (.035, .045, .34), (.075, .105, .90), (-.045, -.095, .90), .008, (GALV, GALV, RUST, GALV, PRED)[k % 5], .012, .002, .6)], M); (put([bar((.0, 0, .04), (0, 0, .76), .014, .014, IRON)], M) if k % 2 == 0 else None)
    return dict(turns="about its own X through the origin", radius_cm=90)


def fire_barrels():
    rng = random.Random(6); out = []
    for k, m in enumerate((RUST, PYEL, RUST)):
        a = rad(20 + 120 * k); x, y = .62 * math.cos(a), .62 * math.sin(a); b = dr(0, 0, 0, m, lid=False, M=Matrix.Identity(4)); cs = [W.rodc((.18 * math.cos(q), .18 * math.sin(q), z), (.5 * math.cos(q), .5 * math.sin(q), z), .035, 7) for z, d in ((.18, 0), (.46, .5)) for q in [2 * PI * (j + d) / 6 for j in range(6)]]; K.cut(b, *cs); M = T4((x, y, -.03)) @ Rz(k * 1.7) @ Rx(rad(2 * (k - 1))); put([b, lathe([(0, .66), (.14, .65), (.255, .60), (.255, .56), (0, .56)], (0, 0, 0), COAL, 12), *[chunk(rng.uniform(.04, .07), COAL, (.17 * math.cos(q * 1.9), .17 * math.sin(q * 1.9), .68), q) for q in range(7)], *[beam((-.20 * math.cos(q), -.2 * math.sin(q), .62), (.24 * math.cos(q), .24 * math.sin(q), .98), .055, .055, COAL if q > 1 else PLANK) for q in (.4, 1.9, 3.6)]], M); out.append(ue((x, y, .80)))
    [put([tyre_(.33, .2, 12)], T4((1.75 * math.cos(a), 1.75 * math.sin(a), .09))) for a in (1.4, 3.5, 5.4)]; return dict(fires=out, lights=[li((0, 0, 1.25), 60, True, (1, .48, .16), 1100, "fire")], smoke=[[p[0], p[1], 100] for p in out])


def hand_pump():
    lathe([(0, .52), (.62, .52), (.64, .50), (.64, 0), (.62, -.12), (.0, -.12)], (0, 0, 0), BRICK, 18); lathe([(0, 0), (.60, 0), (.60, .05), (0, .05)], (0, 0, .52), PLANK, 14); x = .0; lathe([(0, 0), (.13, 0), (.13, .03), (.065, .05), (.065, .60), (.085, .62), (.085, .82), (.05, .88), (0, .88)], (x, 0, .57), PBLU, 14); J.pipe([(.05, 0, 1.22), (.28, 0, 1.22), (.36, 0, 1.17), (.37, 0, 1.06)], .035, PBLU, 9); tube([(0, 0, 1.40), (0, 0, 1.68)], .014, STEEL, 6); sweep([(.04, 0, 1.66), (-.28, 0, 1.72), (-.62, 0, 1.50), (-.78, 0, 1.18)], [.024, .024, .022, .026], RUST, 8, 3); bar((-.06, 0, 1.40), (-.20, 0, 1.70), .03, .05, IRON)
    lathe([(0, 0), (.25, 0), (.31, .27), (.33, .27), (.33, .29), (.29, .29), (.23, .03), (0, .03)], (.98, 0, .0), STEEL, 14); lathe([(0, 0), (.27, 0), (.27, .01), (0, .01)], (.98, 0, .20), GLASS, 14); bucket(.62, .72, 0, RUST); return dict(spout=ue((.37, 0, 1.06)), posts=[pose(-1.15, 0, 0)])


def scrap_stall():
    w = 1.4; [blk(x - .045, x + .045, y - .045, y + .045, -.12, 2.35 + (x > 0) * .20, RUST) for x in (-1.2, .70) for y in (-w, w)]; tin(-1.2, .70, -w, w, 2.32, 2.55, (.20, .55, .20), seed=151); blk(.05, .80, -1.3, 1.3, .84, .90, PLANK); [blk(x - .05, x + .05, y - .05, y + .05, -.10, .84, PLANK) for x in (.12, .72) for y in (-1.2, 1.2)]; nail(T4((.78, 0, 0)), [("doorr", -.78, .46, 1), ("doory", .62, .46, -1)], -.03, .86)
    put([lathe([(0, 0), (.20, 0), (.215, .02), (.16, .05), (.06, .045), (.04, .07), (0, .07)], (0, 0, 0), STEEL, 12)], T4((.40, -1.0, .90))); blk(.28, .34, -.72, -.28, .90, 1.28, STEEL); crate(.40, .15, .90, (.42, .46, .15), .05); [bar((.28 + .05 * k, -.02, 1.06), (.30 + .05 * k, .30, 1.08), .022, .022, (STEEL, RUST)[k % 2]) for k in range(6)]; [put([tube([(.055 * math.cos(q), .055 * math.sin(q), 0) for q in np.linspace(0, 2 * PI, 11)], .014, m, 5)], T4((.55, .55 + .16 * k, .915))) for k, m in enumerate((STEEL, RUST, STEEL))]; tins(.75, 1.2, .40, .90, 3, 1)
    lie(-1.23, -.88, -w, w, 1.35, 1.385); [bar((-1.2, y, 1.35), (-.90, y, 1.35), .04, .04, RUST) for y in (-w, w)]; tins(-1.2, .2, -1.05, 1.385, 8, 1); crate(-1.05, .8, 1.385, (.3, .5, .24)); [put([tyre_(.33, .2, 12)], T4((.35, -1.85, .10 + .2 * k)) @ Rz(k)) for k in range(3)]; dr(.42, 1.85, 0, RUST, PBLU); [put([tube([(0, 0, 0), (0, 0, -.22)], .006, IRON, 4), place(lathe([(0, 0), (.15, 0), (.16, .02), (.11, .05), (0, .055)], (0, 0, 0), m, 10), T4((0, 0, -.38)) @ Ry(PI / 2))], T4((.72, y, 2.40))) for y, m in ((-.9, STEEL), (-.35, RUST), (.5, STEEL))]; a = bulb(.1, .2, 2.46, .24)
    return dict(counter_cm=[260, 90], lights=[li(a, 22)], posts=[pose(-.42, 0, 0)], _way={"behind": [(-.42, 3.0, 0), (-.42, .6)]})


def lamp_string():
    ends = [(0, -3.0, 3.35), (0, 3.0, 3.35)]; [(sweep([(0, m * 3, -.12), (.02, m * 3, 1.6), (0, m * 3, 3.5)], [.06, .055, .045], PLANK, 8, 2, rough=.05), put([tyre_(.31, .2, 12)], T4((0, m * 3, .09)))) for m in (1, -1)]; C = [V(p) for p in J.sag(ends[0], ends[1], .55, 18)]; tube(C, .010, IRON, 5); out = []
    for k in range(2, 17, 2): p = C[k]; bar(p, p - V((0, 0, .07)), .02, .02, IRON); lathe([(0, 0), (.03, .012), (.042, .045), (.022, .085), (0, .09)], (p.x, p.y, p.z - .155), LENS, 9); out.append(p - V((0, 0, .12)))
    [cloth(C[k] - V((0, .11, .01)), C[k] + V((0, .11, -.01)), C[k] + V((.02, .02, -.26)), C[k] + V((.02, -.02, -.26)), (CLOTH, CLOTHB)[k // 2 % 2], 2, 0, 0, 2) for k in range(3, 16, 2)]; return dict(span_cm=600, bulbs=[ue(p) for p in out], lights=[li(out[1], 14, r=600), li(out[3], 14, r=600), li(out[6], 14, r=600)])


def solar():
    for m in (1, -1):
        M = T4((.0, m * 1.02, 1.05)) @ Ry(rad(-52)); put([blk(-.02, .02, -.93, .93, -.62, .62, IRON), *[lie(-.028, .030, -.95, .95, z - .02, z + .02, STEEL) for z in (-.62, .62)], *[blk(-.028, .030, y - .02, y + .02, -.62, .62, STEEL) for y in (-.94, 0, .94)], *[lie(.02, .024, -.93, .93, z - .004, z + .004, STEEL) for z in (-.41, -.205, 0, .205, .41)], *[blk(.02, .0235, y - .004, y + .004, -.62, .62, STEEL) for y in (-.70, -.47, -.235, .235, .47, .70)]], M)
        [beam((-.62, m * 1.02 + d, -.10), (-.42, m * 1.02 + d, 1.36), .06, .06, RUST) for d in (-.7, .7)]; [beam((.55, m * 1.02 + d, -.10), (.42, m * 1.02 + d, .70), .06, .06, RUST) for d in (-.7, .7)]; [beam((-.55, m * 1.02 + d, .30), (.50, m * 1.02 + d, .30), .045, .045, RUST) for d in (-.7, .7)]
    blk(-.95, -.55, -.42, .42, -.08, .38, POLI); [blk(-.93, -.58, y - .11, y + .11, .38, .56, IRON) for y in (-.25, .03, .31)]; [lathe([(0, 0), (.02, 0), (.02, .04), (0, .04)], (-.75 + s * .1, y, .56), STEEL, 6) for y in (-.25, .03, .31) for s in (1, -1)]; tube([(-.65, -.25, .60), (-.50, -.1, .85), (-.30, .2, 1.15)], .012, IRON, 5); return dict(faces="+x, 38 degrees up")


def village_wall():
    f = Wall((-.02, -2), (-.02, 2), SKIRT, 2.86, t=.07, seed=161, zs=-.12, rag=1, kinds=("corr", "corr", "flat", "corr", "plank")); nail(f.F @ T4((0, 2, 0)), [("doorc", -1.35, .95, 4), ("hoodo", .3, .85, -3), ("doorr", 1.4, 1.75, 5), ("haz", -.5, 1.95, 3), ("hub", .55, 2.05, 0)], .02); [blk(-.24, -.10, y - .07, y + .07, SKIRT, 3.0, PLANK) for y in (-1.92, -.65, .65, 1.92)]; [lie(-.30, -.24, -1.98, 1.98, z, z + .13) for z in (.55, 2.25)]; [beam((-.27, y, 2.0), (-1.30, y, SKIRT), .09, .09) for y in (-.65, .65)]
    [spike((-.05, y, 2.85), (.2, a, 1), .025, h, RUST, 5) for y, h, a in ((-1.4, .30, .2), (.1, .26, -.2), (1.2, .32, .1))]; [put([tyre_(.33, .21, 12)], T4((.20, y, .16)) @ Ry(rad(82))) for y in (-1.6, .9)]; return dict(length_cm=400, runs="y", outside="+x", height_cm=300)


def gate_post():
    blk(-.17, .17, -.17, .17, SKIRT, 3.55, PLANK); blk(-.30, .30, -.30, .30, SKIRT, .14, CONC); [blk(-.185, .185, -.185, .185, z, z + .08, RUST) for z in (.55, 1.65, 2.75)]; [put([lathe([(0, 0), (.16, 0), (.17, .02), (.12, .05), (.05, .045), (.03, .07), (0, .07)], (0, 0, 0), STEEL, 12)], T4((m * .17, 0, 2.30)) @ Ry(PI / 2 * m)) for m in (1, -1)]
    a = lamp_out(.42, 0, 3.05, .12); spike((0, 0, 3.55), (.05, .05, 1), .05, .55, RUST, 6); put([tyre_(.40, .22, 12)], T4((0, 0, .25))); cloth((.176, -.13, 2.05), (.176, .13, 2.05), (.20, .13, .95), (.20, -.13, .95), CLOTH, 3, 0, .25, 4); return dict(height_cm=355, hinge_z=[60, 170, 280], lights=[li(a, 30, r=900)], leaf_at="its own middle's y, a leaf's hinge 20 cm off it")


def village_leaf():
    L, z0, z1 = 2.2, .12, 2.72; rng = random.Random(5)
    for k, m in enumerate((PYEL, PYEL)):
        a, b = .02 + 1.09 * k, 1.09 + 1.09 * k; [blk(-.03, .03, y, y + .10, z0, z1, m) for y in (a, b - .10)]; [lie(-.03, .03, a + .10, b - .10, z, z + .10, m) for z in (z0, 1.12, z1 - .10)]; blk(-.012, .012, a + .10, b - .10, z0 + .10, 1.12, m)
        for y0, y1 in ((a + .10, (a + b) / 2 - .03), ((a + b) / 2 + .03, b - .10)): blk(-.008, .008, y0, y1, 1.22, z1 - .10, GLASS); [bar((.022 * s, (y0 + y1) / 2, 1.20), (.022 * s, (y0 + y1) / 2, z1 - .08), .016, .016, RUST) for s in (1, -1)]
        blk(-.03, .03, (a + b) / 2 - .03, (a + b) / 2 + .03, 1.22, z1 - .10, m)
    blk(-.036, .036, 1.075, 1.125, z0 + .02, z1 - .02, RUBBER); [blk(-.034, .034, L - .02, L + .0, z0 + .02, z1 - .02, RUBBER)]
    for s in (1, -1): on(Matrix.Identity(4) if s > 0 else T4((0, L, 0)) @ Rz(PI), lambda s=s: [beam((.045, .06, .42), (.045, L - .06, .50), .03, .12, RUST), quad((.050, .25, .62), (.050, .95, .60), (.050, .93, 1.05), (.050, .27, 1.08), .012, HAZ if s > 0 else RUST, 0, .006, .4), beam((.045, .06, 1.95), (.045, L - .06, 1.88), .03, .10, PLANK), quad((.055, 1.3, 1.30), (.055, 1.95, 1.34), (.055, 1.93, 1.80), (.055, 1.32, 1.78), .012, CORR if s > 0 else PCRE, 0, .006, .4)])
    [K.box((.07, .10, .14), (0, .0, z), IRON) for z in (.55, 1.65, 2.45)]; [put([tube([(.03 * m, L - .16, 1.10), (.09 * m, L - .16, 1.12), (.09 * m, L - .16, 1.38), (.03 * m, L - .16, 1.40)], .012, IRON, 5)], Matrix.Identity(4)) for m in (1, -1)]; return dict(leaf_width_cm=220, pivot="its hinge at the ground, the leaf along Unreal's -Y, both faces made")


# ================================================================================================ the measures
R_, H_ = .345, 1.80                                                            # (a hair under the game's 35 cm, for the faces it brushes)
def body_free(T, p, h=H_):
    n = 9; r = R_ - .004; return all(T.find_nearest(V((p[0], p[1], p[2] + R_ + (h - 2 * R_) * k / n)), r)[0] is None for k in range(n + 1))


def walk(T, pts, step=.05, high=.45, ground_=0.0):
    """a body walked along points [(x, y[, z at the start])]: how it went: the highest single climb and drop, the least room over its head, where it stuck"""
    z = pts[0][2] if len(pts[0]) > 2 else 0.0; P_ = [V((p[0], p[1], 0)) for p in pts]; up = dn = 0.0; head = 9.0; trail = []
    for a, b in zip(P_, P_[1:]):
        n = max(1, int(math.ceil((b - a).length / step)))
        for k in range(n + 1):
            q = a.lerp(b, k / n); z0 = z;
            if not body_free(T, (q.x, q.y, z)):
                while z - z0 < high and not body_free(T, (q.x, q.y, z)): z += .01
                if not body_free(T, (q.x, q.y, z)): return {"ok": False, "stuck_at": ue((q.x, q.y, z0)), "climb_cm": round(up * 100, 1), "drop_cm": round(dn * 100, 1)}
            else:
                while z > ground_ + .005 and z0 - z < 3 and body_free(T, (q.x, q.y, z - .01)): z -= .01
            up, dn = max(up, z - z0), max(dn, z0 - z); trail.append((q.x, q.y, z)); h = T.ray_cast(V((q.x, q.y, z + 1.0)), V((0, 0, 1)))
            if h[0] is not None: head = min(head, 1.0 + h[3])
    return {"ok": dn <= .5, "climb_cm": round(up * 100, 1), "drop_cm": round(dn * 100, 1), "headroom_cm": round(head * 100) if head < 9 else None, "end_z": round(z * 100, 1)}


def push_out(T, p, dirs, far=2.6, step=.04):
    """from p outward: how far it gets, and whether it goes over an edge (a fall of more than 50 cm in one step)"""
    out = []
    for a in dirs:
        x, y, z = p; d = (math.cos(a), math.sin(a)); s = 0.0; fell = False
        while s < far:
            q = (x + d[0] * step, y + d[1] * step); z1 = z
            while z1 - z < .45 and not body_free(T, (*q, z1)): z1 += .02
            if not body_free(T, (*q, z1)): break
            z0 = z1
            while z1 > .005 and body_free(T, (*q, z1 - .02)): z1 -= .02
            if z0 - z1 > .5: fell = True; break
            x, y, z = *q, z1; s += step
        if fell: out.append([round(math.degrees(-a)), round(s * 100)])
    return out


def opening(T, x, y, z, w, h):
    """a doorway in the plane x: its clear width and height by rays from its middle"""
    W0 = 9.0; H0 = 9.0
    for dx in (-.03, 0, .03):
        for k in range(12):
            q = V((x + dx, y, z + .08 + (h - .14) * k / 11)); l, r = T.ray_cast(q, V((0, 1, 0))), T.ray_cast(q, V((0, -1, 0))); W0 = min(W0, (l[3] if l[0] else 9) + (r[3] if r[0] else 9))
        for k in range(9): q = V((x + dx, y - (w / 2 - .06) + (w - .12) * k / 8, z + 1.0)); u, d = T.ray_cast(q, V((0, 0, 1))), T.ray_cast(q, V((0, 0, -1))); H0 = min(H0, (u[3] if u[0] else 9) + (d[3] if d[0] else 1.0 + z))
    return round(W0 * 100, 1), round(H0 * 100, 1)


def room_check(T, r, wins=0):
    x0, y0, x1, y1, z, zc = r["x0"] / 100, -r["y1"] / 100, r["x1"] / 100, -r["y0"] / 100, r["floor_z"] / 100, r["ceiling_z"] / 100; X, Y = np.linspace(x0 + .06, x1 - .06, 22), np.linspace(y0 + .06, y1 - .06, 22); low = 9.0; bad = 0; n = 0; tall = []
    for x in X:
        for y in Y:
            d = T.ray_cast(V((x, y, z + .06)), V((0, 0, -1))); bad += d[0] is None or d[3] > .10; u = T.ray_cast(V((x, y, z + .01)), V((0, 0, 1))); n += 1; h = u[3] + .01 if u[0] is not None else 9.0
            tall.append(h)
    c = np.array(tall); up = c[c > 1.95]; m = V(((x0 + x1) / 2, (y0 + y1) / 2, 0)); leaks = []; D = math.hypot(x1 - x0, y1 - y0)
    for zz in (.25, .6, .95):
        for k in range(180):
            a = 2 * PI * k / 180; h = T.ray_cast(V((m.x, m.y, z + zz)), V((math.cos(a), math.sin(a), 0)))
            if h[0] is None or h[3] > D + 2.0: leaks.append(round(math.degrees(-a)))
    return {"floor_holes": int(bad), "of": n, "ceiling_least_cm": round(float(up.min()) * 100, 1) if len(up) else None, "furnished_share": round(float((c <= 1.95).mean()), 3), "leak_angles": sorted(set(leaks))}


def ways_out(T, b, z1, opens, starts, n=6000):
    """rays all round from inside a building's box b (x0, x1, y0, y1; up to z1): those that get out other than by an opening (side, lo, hi, z0, z1)"""
    rng = random.Random(2); bad = []; out = 0; x0, x1, y0, y1 = b
    for s in starts:
        for _ in range(n):
            d = V((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1) * .7)).normalized(); t = min(((x1 if d.x > 0 else x0) - s[0]) / d.x if d.x else 99, ((y1 if d.y > 0 else y0) - s[1]) / d.y if d.y else 99, ((z1 if d.z > 0 else -.2) - s[2]) / d.z if d.z else 99); h = T.ray_cast(V(s), d)
            if h[0] is not None and h[3] < t + .45: continue
            p = V(s) + d * t; out += 1; q = [o for o in opens if (o[0] in ("front", "back") and abs(p.x - (x1 if o[0] == "front" else x0)) < .02 and o[1] - .12 < p.y < o[2] + .12 or o[0] in ("left", "right") and abs(p.y - (y1 if o[0] == "left" else y0)) < .02 and o[1] - .12 < p.x < o[2] + .12) and o[3] - .12 < p.z < o[4] + .12]
            if not q: bad.append(ue(p))
    return {"rays": n * len(starts), "out_by_openings": out - len(bad), "out_elsewhere": len(bad), **({"at": bad[:5]} if bad else {})}


def free_box(T, x, y, z, yaw, L=2.1, w=1.0):
    """whether a bed's place is clear: L along the bed, w across, from 6 cm to 1.1 m over the floor"""
    a = -rad(yaw); hit = 0
    for i in np.linspace(-L / 2 + .04, L / 2 - .04, 15):
        for j in np.linspace(-w / 2 + .04, w / 2 - .04, 8):
            for k in np.linspace(.10, 1.1, 8): hit += T.find_nearest(V((x + i * math.cos(a) - j * math.sin(a), y + i * math.sin(a) + j * math.cos(a), z + k)), .035)[0] is not None
    return hit


def skirt(ob):
    """rays level at 5 cm and at 65 cm under the ground, from all sides: how many that meet the piece above go under it below (a part that itself reaches down is closed); `loose`: those that met a
    small thing standing by it (a tyre, sunk by 10 to 20 cm)"""
    bm = bmesh.new(); bm.from_mesh(ob.data); bm.transform(ob.matrix_world); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bm.verts.index_update(); comp = {}; small = []
    for v0 in bm.verts:
        if v0.index in comp: continue
        st = [v0]; n = len(small); comp[v0.index] = n; L = []
        while st:
            v = st.pop(); L.append(v.co)
            for e in v.link_edges:
                o = e.other_vert(v)
                if o.index not in comp: comp[o.index] = n; st.append(o)
        c = np.array(L); s = c.max(0) - c.min(0); small.append(2 if c[:, 2].min() < -.6 else 1 if c[:, 2].min() > -.35 and max(s[:2]) < 1.0 and s[2] < 1.2 else 0)
    F = [[v.index for v in f.verts] for f in bm.faces]; co = np.array([v.co for v in bm.verts]); T = BVHTree.FromPolygons(co.tolist(), F); bm.free(); c, R = (co.min(0) + co.max(0)) / 2, float(np.linalg.norm((co.max(0) - co.min(0))[:2])); n = under = loose = 0
    for k in range(48):
        a = 2 * PI * k / 48; d, q = V((-math.cos(a), -math.sin(a), 0)), V((math.sin(a), -math.cos(a), 0))
        for i in range(-14, 15):
            o = V((c[0], c[1], 0)) - d * R + q * (R * .5 * i / 14); u, w = T.ray_cast(o + V((0, 0, -.05)), d), T.ray_cast(o + V((0, 0, -.65)), d)
            if u[0] is not None:
                n += 1
                if w[0] is None or w[3] > u[3] + .45: p = small[comp[F[u[2]][0]]]; loose += p == 1; under += p == 0
    return {"rays": n, "under": under, "loose": loose}


def ring_check():
    """a stretch of the fort's ring built of the sections themselves (wall, stair, gatehouse, wall, wall): walked from end to end, pushed out at each joint"""
    P.start(S_, .5); POSTS.clear(); seq = [(wall_walk, 2.0), (walk_stair, 2.0), (gate_house, 4.85), (wall_walk, 2.0), (wall_walk, 2.0)]; E = math.hypot(RING, 2.0); Rk = [math.sqrt(E * E - h * h) for _, h in seq]; half_ = [math.asin(h / E) for _, h in seq]; rest = 2 * PI - 2 * half_[2]; n = int(rest / (2 * half_[0])); g = (rest - n * 2 * half_[0]) / (n + 1); a = 0.0; mid = []
    for k, ((make, h), w) in enumerate(zip(seq, half_)): a += (half_[k - 1] + w + g) if k else 0; mid.append(a); POSTS.clear(); on(Rz(a) @ T4((Rk[k], 0, 0)), make)
    T, _ = tree([o for o in bpy.context.scene.objects if o.type == "MESH"]); at = lambda k, y: tuple((Rz(mid[k]) @ V((Rk[k] - .67, y, 0)))[:2]); path = [at(k, y) for k, (_, h) in enumerate(seq) for y in (-h + .22, h - .22)]; path[0] = (*at(0, -1.0), 2.0); q = walk(T, path)
    out = [[k, *f] for k in range(4) for m in (1, -1) for f in push_out(T, (*at(k + (m < 0), m * (seq[k + (m < 0)][1] - .22)), 2.0), [mid[k] + PI * (j > 4) + (j % 5 - 2) * .35 for j in range(10)], 1.5)]
    r = {"sections": f"one gatehouse and {n} wall sections (stairs among them) on a ring of {RING:.0f} m", "step_deg": {"wall": round(math.degrees(2 * half_[0] + g), 3), "gatehouse_to_wall": round(math.degrees(half_[0] + half_[2] + g), 3)}, "gap_cm": round(g * RING * 100, 1), "from_the_middle_cm": {"wall": round(RING * 100), "gatehouse": round(Rk[2] * 100, 1)}, "walk": q, "fell": out, "ok": q["ok"] and not out and q["climb_cm"] < 21}
    D = json.load(open(RECORD, encoding="utf-8")); D["ring"] = r; save(D); print("CHECK33 Ring", "ok" if r["ok"] else "FAILED", r, flush=True)


def backs(T, co):
    """rays from all round: how many meet a face's back"""
    rng = random.Random(1); lo, hi = co.min(0), co.max(0); c = V((lo + hi) / 2); R = float(np.linalg.norm(hi - lo)); n = b = 0; at = []
    for _ in range(3000):
        d = V((rng.gauss(0, 1), rng.gauss(0, 1), abs(rng.gauss(0, 1)))).normalized(); t = V((rng.uniform(lo[0], hi[0]), rng.uniform(lo[1], hi[1]), rng.uniform(max(0, lo[2]), hi[2]))); h = T.ray_cast(t + d * R, -d)
        if h[0] is not None and h[0].z > 0: n += 1; q = h[1].dot(-d) > .02; b += q; at.append([round(x, 2) for x in h[0]]) if q and len(at) < 4 else None
    return {"rays": n, "backs": b, **({"at": at} if b else {})}


def measure(ob, r, pts):
    T, co = tree([ob]); c = {}; bad = []; F = r["faults"]; low = float(co[:, 2].min())
    if F["thin_triangles"]: bad.append(f"thin triangles {F['thin_triangles']}")
    if F["inside_out"]: bad.append(f"inside out {F['inside_out']}")
    c["backs"] = backs(T, co)
    if c["backs"]["backs"] > c["backs"]["rays"] * .004: bad.append(f"faces from behind {c['backs']}")
    if pts.get("_low") == SKIRT:
        c["skirt"] = skirt(ob)
        if c["skirt"]["under"] > c["skirt"]["rays"] * .02: bad.append(f"open under its edge {c['skirt']}")
    if pts.get("_low") and low > pts["_low"] + .02: bad.append(f"goes down only to {low:.2f}")
    for d in r.get("doors", []):
        x, y, w, h = (d.pop(k) for k in ("_x", "_y", "_w", "_h")); d["clear_width"], d["clear_height"] = opening(T, x, y, ZF, w, h)
        if d["clear_width"] < 110 or d["clear_height"] < 215: bad.append(f"doorway {d['clear_width']} x {d['clear_height']}")
    if pts.get("_gate"): x, y, z = pts["_gate"]; c["gate_clear_cm"] = opening(T, x, y, z, 4.3, 3.2); bad += ["gate " + str(c["gate_clear_cm"])] if c["gate_clear_cm"][0] < 400 or c["gate_clear_cm"][1] < 320 else []
    if pts.get("_way"):
        c["ways"] = {}
        for n, p in pts["_way"].items():
            q = c["ways"][n] = walk(T, p)
            if not q["ok"] or q["climb_cm"] > 21 or (q["headroom_cm"] or 999) < 205: bad.append(f"way {n} {q}")
    if pts.get("_hold"):
        c["holds"] = {}
        for n, ps in pts["_hold"].items():
            fell = [f for p in ps for f in push_out(T, p, [2 * PI * k / 24 for k in range(24)] if pts.get("_dirs") != "x" else [a + b for a in (0, PI) for b in (-.7, -.35, 0, .35, .7)], 2.6 if pts.get("_dirs") != "x" else 1.6)]; c["holds"][n] = {"places": len(ps), "fell_toward_deg": fell}
            if fell: bad.append(f"falls from {n}: {fell[:6]}")
    if "room" in r:
        if pts.get("_box"):
            g = c["holes"] = ways_out(T, *pts["_box"])
            if g["out_elsewhere"]: bad.append(f"rays out {g['out_elsewhere']} at {g['at']}")
        q = c["room"] = room_check(T, r["room"]); s = [r["room"]["x1"] - r["room"]["x0"], r["room"]["y1"] - r["room"]["y0"]]; q["size_cm"] = s
        if q["floor_holes"]: bad.append(f"floor holes {q['floor_holes']}")
        if q["ceiling_least_cm"] < 240 and not pts.get("_lowroof"):
            bad.append(f"ceiling {q['ceiling_least_cm']}") if q["ceiling_least_cm"] < 205 or "Tent" in r["fbx"] else c.setdefault("notes", []).append(f"a beam or lamp hangs at {q['ceiling_least_cm']} cm")
    if r.get("beds"):
        c["beds"] = [free_box(T, b[0] / 100, -b[1] / 100, b[2] / 100, b[3]) for b in r["beds"]]
        if any(c["beds"]): bad.append(f"beds not clear {c['beds']}")
    if r.get("posts"):
        c["posts"] = [body_free(T, (p[0] / 100, -p[1] / 100, p[2] / 100 + .01)) for p in r["posts"]]
        if not all(c["posts"]): bad.append(f"posts not clear {c['posts']}")
    if "ring" in r and not r["ring"]["ok"]: bad.append(f"ring {r['ring']}")
    c["failed"] = bad; return c


# ================================================================================================ one piece made
def save(D):
    s = json.dumps(D, indent=1)                                                # (whole or not at all)
    with open(RECORD, "w", encoding="utf-8", newline="\n") as f: f.write(s + "\n")


def shots(ob, name, r, views, inside, extra):
    import junkcars32 as C
    os.makedirs(RENDER, exist_ok=True); cam = C.studio((820, 580)); ob.location.z += 1.0 if r["low_cm"] < -89 else 0; bpy.context.view_layer.update(); co = world(ob); co = co[co[:, 2] > -.02]; lo, hi = co.min(0), co.max(0); c = V((lo + hi) / 2); s = float(np.linalg.norm(hi - lo)); d = max(1.0, s * 1.35 + .4) * (1.45 if hi[2] - lo[2] > 1.2 * (hi[1] - lo[1]) else 1.05); man = C.people(J.standing((hi[0] + .5, float(c.y) - min(1.6, (hi[1] - lo[1]) * .33), 0)), "fig")
    for k, (az, el) in enumerate(views or ((35, 16), (215, 24))): C.look(cam, az, el, c, d, 50); C.shot(os.path.join(RENDER, f"{name}_{k}.png"))
    for l in r.get("lights", []):
        L = bpy.data.lights.new("l", "POINT"); L.energy = l["candelas"] * 2.2; L.color = l["color"]; L.shadow_soft_size = .08; o = bpy.data.objects.new("l", L); o.location = (l["at"][0] / 100, -l["at"][1] / 100, l["at"][2] / 100 - .06); bpy.context.scene.collection.objects.link(o)
    for o in man: o.hide_render = True
    for k, (e, t) in enumerate(inside):
        e, t = V(e), V(t); cam.location = e; cam.rotation_euler = (t - e).to_track_quat("-Z", "Y").to_euler(); cam.data.lens = 19; bpy.context.scene.view_settings.exposure = .8; C.shot(os.path.join(RENDER, f"{name}_i{k}.png")); bpy.context.scene.view_settings.exposure = 0
    for k, (az, el, at, dist, lens) in enumerate(extra): C.look(cam, az, el, at, dist, lens); C.shot(os.path.join(RENDER, f"{name}_x{k}.png"))


def do(short, make, what, slots=None, det=.6, budget=8000, low=-.70, views=None, extra=(), wave=.13, foot=True, **k):
    name = "SM_W33_" + short
    if not (K.want(name) or K.want(short)): return
    globals()["WAVE"] = wave; POSTS.clear(); P.start(slots or S_, det); pts = make() or {}; pads(None, -.10) if budget == 8000 and low != SKIRT and foot else None; pub = {a: b for a, b in pts.items() if not a.startswith("_")}; ob, r = P.finish(name, what, KIT, **{"reach": 1.1, **k, **pub}); pts["_low"] = low
    r["low_cm"] = r["box_cm"]["min"][2]; r["checks"] = measure(ob, r, pts); r["budget"] = budget
    if r["triangles"] > budget: r["checks"]["failed"].append(f"triangles {r['triangles']} over {budget}")
    D = json.load(open(RECORD, encoding="utf-8")); D["about"] = "forts33.py: centimetres and yaws in Unreal's axes; checks measured on the finished mesh"; D["pieces"][name] = r; save(D); print(f"CHECK33 {short} tris {r['triangles']}/{budget}", "FAILED " + " | ".join(r["checks"]["failed"]) if r["checks"]["failed"] else "ok", r["checks"].get("ways", ""), r["checks"].get("room", ""), r["checks"].get("notes", ""), flush=True)
    if RENDER: shots(ob, name, r, views, pts.get("_in", []), extra)


def main():
    B = 25000; SR = S_ + ["W32_Road", "W32_Wood"]
    do("Fort_WallWalk", wall_walk, "four metres of scrap wall, a firing walk behind it two metres up", budget=7000, extra=((180, 25, (-.6, 0, 1.6), 6.5, 40),)); do("Fort_WalkStair", walk_stair, "the same wall with the stair up to its walk", budget=7000, views=((35, 16), (205, 28)))
    do("Fort_GateHouse", gate_house, "the gate: four metres clear, a roofed bridge over it that carries the wall's walk across", budget=B, reach=1.4, extra=((0, 8, (0, 0, 2.6), 13, 45),)); do("Fort_GateLeaf", gate_leaf, "one leaf of the gate, both its faces made", foot=False, low=.2, extra=((180, 8, (0, 1, 1.6), 6, 45),))
    do("Fort_TowerClimb", tower_climb, "a watchtower with a stair in two flights to a platform five metres up, under a roof", budget=B, reach=1.4, views=((35, 14), (120, 14)), extra=((-90, 10, (0, 0, 2.6), 14, 45), (200, 40, (0, 0, 5), 10, 40)))
    if K.want("Ring"): ring_check()
    do("Door_Tin", leaf_(leaf_tin), "a door leaf of iron sheet on boards", low=.1, foot=False); do("Door_Car", leaf_(leaf_car), "a door leaf of two car doors on a plate", low=.1, foot=False); do("Door_Plank", leaf_(leaf_plank), "a door leaf of planks", low=.1, foot=False); do("Door_Hull", leaf_(leaf_hull), "a door leaf of aircraft skin", ["W32_Plane", "W32_Cars"], low=.1, foot=False)
    do("Bunkhouse", bunkhouse, "the raiders' bunkhouse under a pitched tin roof", budget=B, wave=.19); do("BossHall", boss_hall, "the boss's hall: a bus and a container joined under a tin roof", budget=B, wave=.30, reach=1.4); do("Throne", throne, "a throne of car seats before a fan of exhaust pipes", low=-.1); do("Workshop", workshop, "the workshop, its front open five metres", SR, budget=B, wave=.24); do("Cookhouse", cookhouse, "the cookhouse, its stove's pipe through the roof", budget=B)
    do("Cage", cage, "a barred cage, its door open", low=-.1); do("FuelStore", fuel_store, "drums and cans on a rack under a small roof", low=-.1); do("Generator", generator, "a generator on a sled, its lamp pole and cable", low=-.09); do("Flag", flag_, "a ragged red cloth on a pole of seven metres", low=-.1); do("Dummy", dummy, "a target dummy of tyres and sticks", low=-.1); do("Bunk", bunk, "a bed of two storeys", low=-.09); do("Table", table_, "a cable drum for a table, crates for seats", low=-.09); do("Locker", locker, "a steel locker, one door ajar", low=-.09)
    do("Home_Container", home_container, "half a container with a tin porch", budget=B); do("Home_Cars", home_cars, "a home walled with car doors and bonnets", budget=B); do("Home_Tarp", home_tarp, "a home of pallets under a tarp on poles", SR, budget=B)
    do("MarketStand", market_stand, "a market stand: a counter, goods, an awning", low=-.1); do("HealTent", heal_tent, "the healer's tent, open in front", SR, budget=B); do("WaterStill", water_still, "a still: a boiler, a coil in a barrel, a basin of clean water", SR, low=-.1); do("Garden", garden, "planted tubs under old windows", SR, low=-.1); do("MechShed", mech_shed, "the mechanic's shed, open in front", SR, budget=B)
    do("RadioMast", radio_mast, "a lattice mast with dishes and guys", SR, det=.5); do("CampKitchen", camp_kitchen, "a stove of a drum and a counter under a tin roof", SR, low=-.1); do("Bench", bench, "a bench of a plank on tyres", low=-.09)
    do("House_Container", house_container, "a house of two containers side by side, its roof lived on", budget=B, reach=1.3); do("House_Cars", house_cars, "a house walled with cars' doors, a car on its roof", budget=B, wave=.19, reach=1.3); do("House_Ruin", house_ruin, "a brick ruin patched with iron", ["W32_House", "W32_Scrap", "W32_Cars", "W32_Road"], budget=B, reach=1.3); do("House_Bus", house_bus, "a home in a bus, an awning before its door", budget=B, reach=1.3); do("House_Plane", house_plane, "a home in a length of aircraft hull", ["W32_Plane", "W32_Scrap", "W32_Cars", "W32_Road"], budget=B, reach=1.3)
    do("WaterTower", water_tower, "a tank on legs with a wind pump over it (its wheel apart)", SR); do("WindPump_Wheel", wind_wheel, "the wind pump's wheel", SR, foot=False, low=0, views=((35, 10), (0, 0))); do("FireBarrels", fire_barrels, "three barrels to burn wood in", low=-.09); do("HandPump", hand_pump, "a covered well with a hand pump", SR, low=-.1); do("ScrapStall", scrap_stall, "a stall of car parts and tins", low=-.1); do("LampString", lamp_string, "a string of bulbs between two poles", low=-.1); do("SolarPanels", solar, "two old solar panels and their batteries", low=-.08)
    do("VillageWall", village_wall, "four metres of scrap wall", budget=7000); do("VillageGatePost", gate_post, "a post of the village's gate, its lamp"); do("VillageGateLeaf", village_leaf, "a gate leaf of two bus doors, both its faces made", foot=False, low=.2)


if __name__ == "__main__": main(); print("DONE33", len(P.LOG), "pieces", [n for n, r in P.LOG.items() if r.get("checks", {}).get("failed")], flush=True)
