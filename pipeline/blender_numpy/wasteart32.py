"""The list of 2026-12-25, PR 9: the wasteland's static pieces (docs/improvements32_plan.md): abandoned cars, the broken road and what stands by it,
junk and dead trees, a petrol station, ruined houses, a bunker's door, a crashed aircraft, a scrap fort. placeskit32.py makes, measures and pictures
them; placestex32.py makes their atlases (W32_Cars, _Road, _Scrap, _House, _Signs, _Plane, _Wood).

    blender -b -t 4 -P wasteart32.py -- <kits dir> <tex dir> [--only SM_W32_Car_Sedan,Fort_Wall,...] [--render <dir>]

Writes SM_W32_<Name>.fbx (cm, the pivot at the middle of the foot on the ground, z 0; a wall's in the middle of its base line, its front +X) and
SourceArt/list32/wasteart32.json: a car's "search_cm" is where a player stands to search it, "search_way" the way they look, "out_cm" a clear
place behind them. The maker's marks and the places' names are invented. A run gives the same meshes again."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from placeskit32 import *
import placeskit32 as P
from junkkit32 import seat, engine, lamp, steering, tyre, rimmed, barrel, can, radiator

KIT = "wasteart32"
PRED, PYEL, PBLU, POLI, PCRE, PWHI = "paint_red", "paint_yellow", "paint_blue", "paint_olive", "paint_cream", "paint_white"
RUST, STEEL, IRON, RUBBER, VINYL, GLASS, LENS, CHEQ = "rust_plate", "steel_raw", "iron_dark", "rubber", "vinyl", "glass", "lens", "chequer"


# ================================================================================================ solids to cut and to be cut
def solid(pts, vec, mat=IRON, name="solid"):
    """a flat outline of 3D points pushed along vec"""
    bm = bmesh.new(); f = bm.faces.new([bm.verts.new(V(p)) for p in pts]); r = bmesh.ops.extrude_face_region(bm, geom=[f]); bmesh.ops.translate(bm, vec=V(vec), verts=[e for e in r["geom"] if isinstance(e, bmesh.types.BMVert)]); return K.uv_box(K.link(bm, name, mat, False), mat)


def block(x0, x1, y0, y1, z0, z1, mat=IRON): return K.box((x1 - x0, y1 - y0, z1 - z0), ((x0 + x1) / 2, (y0 + y1) / 2, z0), mat)
def rodc(a, b, r, seg=20, mat=IRON): return K.tube([a, b], r, mat, seg)


def loft(loops, mat, name="loft"):
    """closed loops of as many points each, joined one to the next, both ends closed"""
    bm = bmesh.new(); R_ = [[bm.verts.new(V(p)) for p in L] for L in loops]; n = len(R_[0])
    for a, b in zip(R_, R_[1:]):
        for k in range(n): bm.faces.new([a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]])
    for L in (R_[0], R_[-1]): c = bm.verts.new(sum((v.co for v in L), V((0, 0, 0))) / n); [bm.faces.new([L[k], L[(k + 1) % n], c]) for k in range(n)]
    return K.uv_box(K.link(bm, name, mat, True), mat)


def dent(ob, amp, scale, seed=0, hits=()):
    """the skin worn uneven, and hit: (place, radius, push)"""
    for v in ob.data.vertices:
        w = v.co.copy(); v.co += V((noise.noise(w / scale + V((seed, 0, 0))), noise.noise(w / scale + V((0, seed, 7))), noise.noise(w / scale + V((3, 0, seed))))) * amp
        for p, r, push in hits: q = (w - V(p)).length / r; v.co += V(push) * (1 - smooth01(q)) if q < 1 else V((0, 0, 0))
    return ob


# ================================================================================================ the cars
_seat = seat
def seat(*a, **k):
    """junkkit32's seat, its quilting in the cushion's own cloth (one atlas)"""
    o = _seat(*a, **k)
    for q in flatten(o):
        if q.data.materials[0].name[4:] == "canvas": q.data.materials[0] = part_material(VINYL)
    return o


def wheel_lite(at, R, w, out, mat=RUST, lean=0.0):
    """a wheel seen only from outside: a turned tyre and a turned rim"""
    h = w / 2; r = R * .60; t = lathe([(r, -h * .8), (R * .80, -h), (R * .95, -h * .8), (R, -h * .4), (R, h * .4), (R * .95, h * .8), (R * .80, h), (r, h * .8), (r, -h * .8)], (0, 0, 0), RUBBER, 16); d = lathe([(0, -.02), (r * 1.02, -.02), (r * 1.02, h * .70), (r * .86, h * .72), (r * .80, h * .15), (r * .35, h * .30), (r * .28, h * .62), (0, h * .62)], (0, 0, 0), mat, 14); return put([t, d], T4(at) @ Rz(lean) @ Rx(rad(-90 * out)))


def wheel(at, R, w, out, flat_=0.0, style="holes", mat=STEEL, burnt=False, rim=None, det=.55):
    """a wheel standing at at (its hub's place on the ground plane is under it); flat_: how far its tyre has gone down; burnt: the bare rim"""
    keep = DET[0]; DET[0] = det; rim = rim or R * .60; o = flatten(rimmed(R, w, rim, out, mat, style, 5))
    if not burnt: o += flatten(tyre(R, w, rim, 14, .010, .7, .3, 22))
    DET[0] = keep; o = put(o, T4(at) @ Ry(.4 * at[0]))
    if flat_:                                                                  # (the rubber spread on the ground under the rim)
        for ob in o:
            M = ob.matrix_world.copy(); I = M.inverted()
            for v in ob.data.vertices:
                p = M @ v.co; z0 = at[2] - R + flat_
                if p.z < z0 + .05: u = min(1, (z0 + .05 - p.z) / (flat_ + .05)); p.y += (p.y - at[1]) * .35 * u; p.z = max(p.z, z0 + (p.z - z0) * .12)
                v.co = I @ p
    return o


def shards(pts, t, rng, n=3, big=.42, mat=GLASS):
    """what is left of a window in its frame: jagged pieces in some of its corners (pts: its corners round)"""
    Q = [V(p) for p in pts]; m = len(Q); o = []
    for k in rng.sample(range(m), min(n, m)):
        a, b, c = Q[k], Q[(k + 1) % m], Q[(k - 1) % m]; u, v = rng.uniform(.25, 1) * big * 1.5, rng.uniform(.25, 1) * big * 1.5; e, f = a.lerp(b, min(u, .95)), a.lerp(c, min(v, .95)); mid = (e + f) / 2; o.append(pane([a, e, e.lerp(mid, .55).lerp(a, rng.uniform(.1, .5)), mid.lerp(a, rng.uniform(-.25, .35)), f.lerp(mid, .5).lerp(a, rng.uniform(.1, .55)), f], t, mat, dent=0, step=.6))
    return o


class Car:
    """a car's skin: a body lofted from its lines over x (belt: its shoulder, low: its sill, half: its half width, crown), a cabin from its levels
    [(z, rear x, front x, half width)]"""
    def __init__(s, L, belt, low, half, levels, paint, seed=1, cabin_paint=None, step=.16, crown=.05, boxy=.14):
        s.L, s.belt, s.low, s.half, s.levels, s.paint, s.rng, s.crown = L, belt, low, half, levels, paint, random.Random(seed), crown; s.seed = seed; s.z0, s.z1 = levels[0][0], levels[-1][0]; n = int(L / step); X = [-L / 2 + L * k / n for k in range(n + 1)]; loops = []
        for x in X:
            zs, zb, w = float(curve(belt, x)), float(curve(low, x)), float(curve(half, x)); h = [(.0, zb), (.55 * w, zb), (.90 * w, zb + .01), (.972 * w, zb + .09), (w, zb + (zs - zb) * .42), (.992 * w, zb + (zs - zb) * .72), (.970 * w, zs - .055), (.925 * w, zs - .012), (.80 * w, zs + crown * .22), (.45 * w, zs + crown * .75), (0, zs + crown)]; loops.append([(x, y, z) for y, z in h] + [(x, -y, z) for y, z in h[-2:0:-1]])
        s.body = loft(loops, paint, "body"); s.cab = loft([s.ring(z, 0, boxy) for z in s.zs()], cabin_paint or paint, "cab"); s.inner = loft([s.ring(z, .045, boxy, -.045 if k else -.12) for k, z in enumerate(s.zs())], IRON); s.parts = []; s.wins = []; s.cutb, s.cutc = [], [s.inner]; s.caves = []

    def at(s, z, k): return float(np.interp(z, [q[0] for q in s.levels], [q[k] for q in s.levels]))
    def zs(s): return sorted({q[0] for q in s.levels} | {s.z0 + (s.z1 - s.z0) * k / 5 for k in range(5)})

    def ring(s, z, less, r0, dz=0.0, nl=8, nw=3, nc=5):
        """the cabin's line at the height z: its four corners rounded by r0 m, `less` m inside it"""
        a, b, w = s.at(z, 1) + less, s.at(z, 2) - less, s.at(z, 3) - less; c, h = (a + b) / 2, max(.02, (b - a) / 2); w = max(.02, w); r = max(.01, min(r0 - less, h * .9, w * .9)); o = []
        C = [(h - r, w - r, 0), (-h + r, w - r, 90), (-h + r, -w + r, 180), (h - r, -w + r, 270)]
        for k, (x, y, q) in enumerate(C):
            o += [(c + x + r * math.cos(rad(q + 90 * i / (nc - 1))), y + r * math.sin(rad(q + 90 * i / (nc - 1))), z + dz) for i in range(nc)]; e = V((C[(k + 1) % 4][0] + r * math.cos(rad(q + 90)), C[(k + 1) % 4][1] + r * math.sin(rad(q + 90)), 0)); g = V((x + r * math.cos(rad(q + 90)), y + r * math.sin(rad(q + 90)), 0)); n = nl if k % 2 == 0 else nw; o += [(c + g.lerp(e, i / n).x, g.lerp(e, i / n).y, z + dz) for i in range(1, n)]
        return o

    def cave(s, x0, x1, w, z0, z1=3.0, mat=RUST): s.cutb.append(block(x0, x1, -w, w, z0, z1)); s.caves.append((x0, x1, w, z0, mat)); return s
    def arches(s, places, R, depth=.30):
        for x, zc in places:
            for m in (1, -1): w = float(curve(s.half, x)); s.cutb.append(rodc((x, m * (w - depth), zc), (x, m * (w + .3), zc), R, 22)); s.caves.append((x - R, x + R, None, 0, IRON))
        return s

    def sidewin(s, xa, xb, z0, z1, sides=(1, -1), glass=2, door=0):
        """a side window between the lines xa and xb (functions of z or numbers)"""
        fa, fb = [(q if callable(q) else (lambda z, q=q: q)) for q in (xa, xb)]
        for m in sides: P_ = [(fa(z0), z0), (fb(z0), z0), (fb(z1), z1), (fa(z1), z1)]; s.cutc.append(solid([(x, m * .25, z) for x, z in P_], (0, m * 1.3, 0))); s.wins.append(([(x, m * (s.at(z, 3) - .022), z) for x, z in P_], glass))

    def endwin(s, z0, z1, way, inset=.10, glass=3):
        w0, w1 = s.at(z0, 3) - inset, s.at(z1, 3) - inset; k = 2 if way > 0 else 1; mid = (s.at(s.z1, 1) + s.at(s.z1, 2)) / 2; s.cutc.append(solid([(mid, -w0, z0), (mid, w0, z0), (mid, w1, z1), (mid, -w1, z1)], (way * 9, 0, 0))); s.wins.append(([(s.at(z, k) - way * .022, y, z) for y, z in ((-w0, z0), (w0, z0), (w1, z1), (-w1, z1))], glass))

    def doorway(s, x0, x1, side_, z0, z1):
        """a side's door gone: its hole through the sill's top to the window"""
        s.cutb.append(block(x0, x1, *sorted((side_ * .45, side_ * 1.6)), z0, 3)); L_ = [(min(x1, s.at(z, 2) - .17), z) for z in (s.z0, s.z0 + (z1 - s.z0) * .5, z1)]; s.cutc.append(solid([(x, side_ * .25, z) for x, z in [(x0, s.z0 - .2), (L_[0][0], s.z0 - .2)] + L_ + [(x0, z1)]], (0, side_ * 1.35, 0)))

    def build(s, amp=.010, hits=(), inside=RUST, glass=True):
        dent(s.body, amp, .55, s.seed, hits); dent(s.cab, amp * .7, .5, s.seed + 5, hits); dent(s.inner, amp * .7, .5, s.seed + 5, hits); s.body.data.validate(); K.cut(s.body, *s.cutb); K.cut(s.cab, *s.cutc)
        for x0, x1, w, z0, mat in s.caves:
            if w: retile(s.body, mat, lambda c, n: x0 - .02 < c.x < x1 + .02 and abs(c.y) < w + .02 and c.z > z0 - .02 and not (n.z > .5 and c.z > z0 + .1) and (n.z > .5 or (V((x0 + x1, 0, 0)) / 2 - V((c.x, c.y, 0))).dot(n) > 0))
            else: retile(s.body, mat, lambda c, n: x0 - .01 < c.x < x1 + .01 and c.z < 1.4 and (V(((x0 + x1) / 2, 0, .3)) - V((c.x, 0, c.z))).dot(V((n.x, 0, n.z))) > .05 and abs(c.y) > .3 or (x0 < c.x < x1 and abs(n.y) > .9 and abs(c.y) < float(curve(s.half, c.x)) - .15 and c.z < 1.2 and abs(c.y) > .3))
        retile(s.cab, inside, lambda c, n: V((c.x - (s.at(c.z, 1) + s.at(c.z, 2)) / 2, c.y, 0)).dot(V((n.x, n.y, 0))) < -.02 or (n.z < -.5 and c.z > s.z1 - .3)); s.parts += [s.body, s.cab]
        if glass:
            for q, n in s.wins: s.parts += shards(q, .007, s.rng, n) if n else []
        return s


def bumper(x, z, w, mat, r=.055, bow=.10, droop=0.0, n=3, seed=0):
    y = [-1, -.8, 0, .8, 1]; return sweep([(x - math.copysign(bow * (1.6 if abs(q) == 1 else .25 if q else 0), x), q * w, z - droop * (q + 1) / 2) for q in y], [r * .8, r, r, r, r * .8], mat, 8, n, flat_=.55, up=(0, 0, 1), rough=.12, cap=mat, seed=seed)


def door(pts, hinge, open_, paint, side_, t=.045, win=None, handle=None):
    """a door leaf on its hinge line x = hinge: its sheet, its lining, its handle; pts, win: its lines in (x, z), swung out by open_ degrees"""
    y = 0.0; o = [side(pts, y, t, paint, holes=[win] if win else [], dent=.008, step=.30)]; a, b = min(p[0] for p in pts), max(p[0] for p in pts); z0 = min(p[1] for p in pts); zb = min(p[1] for p in win) if win else max(p[1] for p in pts); o.append(side([(a + .07, z0 + .06), (b - .07, z0 + .06), (b - .07, zb - .06), (a + .07, zb - .06)], -side_ * (t / 2 + .012), .016, VINYL, dent=.006, step=.4)); hx = a + .12 if hinge > (a + b) / 2 else b - .12; o.append(K.box((.13, .02, .025), (hx, side_ * (t / 2 + .008), zb - .09), STEEL)); return o


def hang(o, at, open_, side_, sag_=0.0):
    """parts made about x, y = 0, z swung about the upright line at `at` (its x is the hinge's)"""
    return put(o, T4((at[0], at[1], 0)) @ Rz(rad(open_ * side_)) @ Ry(rad(sag_)) @ T4((-at[0], 0, 0)))


def tail(x, y, z, w=.12, h=.10, mat=PRED): return [K.box((.03, w + .03, h + .03), (x + .008, m * y, z - .015), STEEL) for m in (1, -1)] + [K.box((.035, w, h), (x - .004, m * y, z), mat) for m in (1, -1)]


def motor(x, z, s=1.0): return [K.box((.55 * s, .34 * s, .34 * s), (x, 0, z), IRON, bevel=.03), K.box((.46 * s, .20 * s, .10 * s), (x, 0, z + .34 * s), RUST, bevel=.02), drum((x - .05, 0, z + .40 * s), (x - .05, 0, z + .50 * s), .13 * s, RUST, 12), K.box((.26 * s, .17 * s, .20 * s), (x + .15, .42 * s, z + .10), RUBBER, bevel=.01), radiator(T4((x + .42 * s, 0, z - .02)), .62 * s, .42 * s), pipe([(x + .1, .10, z + .30), (x + .3, .22, z + .42), (x + .42, .20, z + .34)], .025, RUBBER)]


def sedan_shape(paint, seed, **k):
    return Car(4.7, [(-2.35, .72), (-2.28, .86), (-2.05, .93), (-1.2, .97), (.8, .97), (1.5, .92), (2.05, .84), (2.28, .74), (2.35, .60)], [(-2.35, .46), (-2.05, .32), (-1.0, .24), (1.0, .24), (2.05, .30), (2.35, .42)], [(-2.35, .66), (-2.25, .80), (-1.9, .87), (0, .91), (1.7, .88), (2.2, .80), (2.35, .66)], [(.93, -1.62, 1.06, .815), (1.00, -1.58, 1.00, .80), (1.30, -1.10, .42, .685), (1.375, -.98, .25, .635), (1.42, -.86, .08, .54), (1.445, -.60, -.15, .33)], paint, seed, **k)


def sedan(paint=PBLU, seed=3, burnt=False, lite=False):
    c = sedan_shape(paint, seed, step=.31 if lite else .16); zw, zt = 1.015, 1.315
    c.arches([(1.40, .33), (-1.38, .33)], .395); c.cave(-1.18, .92, .775, .34, mat="burnt_panel" if burnt else RUST); c.cave(-2.18, -1.36, .66, .40, mat=IRON); c.cave(1.08, 2.12, .60, .42, mat=IRON)
    c.sidewin(-.20, lambda z: c.at(z, 2) - .19, zw, zt, (1,) if not burnt else (1, -1), 2); c.sidewin(lambda z: c.at(z, 1) + .20, -.28, zw, zt, (1, -1), 2 if seed % 2 else 1); c.endwin(zw, zt, 1, .13, 3); c.endwin(zw, zt, -1, .14, 2)
    if not burnt: c.doorway(-.20, .82, -1, .42, 1.315)
    c.build(.012, [((2.25, .7, .75), .55, (-.10, -.08, -.04)), ((-.4, .1, 1.44), .7, (0, 0, -.06 if not burnt else -.20)), ((-1.0, -.9, .6), .45, (0, .06, 0))], inside="burnt_panel" if burnt else VINYL, glass=not burnt and not lite); o = c.parts
    st = "burnt_iron" if burnt else STEEL; ru = "burnt_panel" if burnt else RUST; o += [bumper(2.40, .50, .82, st, .06, .16, .13, 3 if not lite else 1, 1), bumper(-2.40, .52, .80, st, .06, .14, 0, 3 if not lite else 1, 2)]
    if not lite:
        o += [K.box((.05, 1.0, .17), (2.300, 0, .565), IRON, rot=(0, -.12, 0))] + [K.box((.03, .96, .018), (2.330 - .012 * k, 0, .585 + .042 * k), st) for k in range(4)]
        o += flatten([lamp((2.27, .64, .64), (1, .05, 0), .085, False, st)] if not burnt else []) + [lathe([(0, 0), (.08, 0), (.085, .03), (.06, .035), (.0, .012)], (0, 0, 0), st, 14)]; place(o[-1], T4((2.28, -.64, .64)) @ Ry(PI / 2))
        if not burnt: o += tail(-2.300, .56, .69, .20, .09)
        # ---- under the bonnet, the bonnet itself lifted; the boot open and searched
        o += flatten(motor(1.62, .44, .92)); bon = quad((1.02, .66, .985), (2.16, .60, .84), (2.16, -.60, .84), (1.02, -.66, .985), .018, ru if burnt else paint, .035, .010, .24); o += put([bon], T4((1.02, 0, .985)) @ Ry(rad(-38 if not burnt else -9)) @ Rx(rad(4)) @ T4((-1.02, 0, -.985)))
        if not burnt: o += [bar((1.75, .52, .80), (1.66, .50, 1.38), .016, .016, IRON)]
        lid = quad((-1.38, .70, .985), (-2.20, .68, .915), (-2.20, -.68, .915), (-1.38, -.70, .985), .018, ru if burnt else paint, .025, .010, .24); o += put([lid], T4((-1.38, 0, .985)) @ Ry(rad(62 if not burnt else 18)) @ T4((1.38, 0, -.985)))
        # ---- the seats, the dash
        if burnt:
            for y, x in ((.37, .10), (-.37, .10)): o += [tube([(x + .25, y - .2, .52), (x + .25, y + .2, .52), (x - .22, y + .2, .50), (x - .42, y + .18, 1.02), (x - .42, y - .18, 1.02), (x - .22, y - .2, .50), (x + .25, y - .2, .52)], .014, st, 5)] + [tube([(x + .25, y + d, .53), (x - .22, y + d, .51), (x - .40, y + d * .9, 1.0)], .006, st, 4) for d in (-.12, -.04, .04, .12)] + [tube([(x + .2, y + d, .36), (x + .2, y + d, .52)], .012, st, 4) for d in (-.17, .17)]
            o += [tube([(-.62, -.62, .52), (-.62, .62, .52), (-.98, .62, .56), (-1.12, .60, .98), (-1.12, -.60, .98), (-.98, -.62, .56), (-.62, -.62, .52)], .014, st, 5)] + [tube([(-.62, y, .53), (-.98, y, .57), (-1.10, y, .97)], .006, st, 4) for y in (-.45, -.3, -.15, 0, .15, .3, .45)]
        else:
            keep = DET[0]; DET[0] = .62; o += flatten([seat((.06, .37, .62), .46, .54, .26, VINYL, legs=.26, head=False), seat((-.02, -.37, .62), .46, .54, .42, VINYL, legs=.26, head=False)]); DET[0] = keep; o += [K.box((.50, 1.34, .16), (-.86, 0, .46), VINYL, bevel=.04), K.box((.14, 1.34, .50), (-1.10, 0, .56), VINYL, rot=(0, -.28, 0), bevel=.04)]
        o += [K.box((.26, 1.46, .20), (.80, 0, .80), "burnt_panel" if burnt else VINYL, bevel=.04), steering((.52, .37, .90), (-.80, 0, .60), .175), tube([(.52, .37, .90), (.80, .37, .70)], .018, st)]
        if not burnt:
            o += [K.box((.012, .12, .07), (.30, -.99, 1.0), STEEL)][:0]; d = door([(-.18, .40), (.80, .40), (.80, .96), (.36, 1.30), (-.16, 1.30)], .80, 0, paint, 1, win=[(-.10, 1.00), (.66, 1.00), (.32, 1.25), (-.10, 1.25)])
            # (the door that is off lies on the ground beside the car)
            o += put(d, T4((.15, -1.55, .055)) @ Rz(.35) @ Rx(rad(-86)) @ T4((-.3, 0, -.85))); o += [K.box((.09, .035, .11), (.62, .985, 1.00), STEEL, bevel=.01)]
    # ---- the wheels
    f = .07
    if burnt: P.move_ = None; o = put(o, T4((0, 0, -.13)) @ Ry(rad(-.8)))
    else: o = put(o, T4((0, 0, -.055)) @ Rx(rad(.8)) @ Ry(rad(.7)))
    for k, (x, m) in enumerate(((1.40, 1), (1.40, -1), (-1.38, 1), (-1.38, -1))):
        if burnt:
            if k != 2: o += wheel((x, m * .77, .205), .205, .17, m, 0, "holes", "burnt_iron", True, .200)
        elif k == 1: o += [K.box((.22, .30, .16), (x, m * .72, 0), "burnt_rubber"), drum((x, m * .62, .24), (x, m * .80, .24), .13, RUST, 14)]
        elif lite: o += wheel_lite((x, m * .775, .325), .325, .20, m, STEEL if k else RUST, .1 * (k - 1)) if k != seed % 4 else []
        else: o += wheel((x, m * .775, .335 - (.0 if k == 3 else .04)), .335, .20, m, f if k != 3 else .02, "slots", STEEL if k else RUST, det=.5)
    return o


def van(seed=7):
    c = Car(5.2, [(-2.6, .98), (-2.45, 1.05), (1.4, 1.05), (1.9, 1.02), (2.35, .94), (2.55, .80), (2.6, .66)], [(-2.6, .44), (-2.4, .34), (2.2, .32), (2.6, .42)], [(-2.6, .86), (-2.48, .94), (0, .97), (1.8, .95), (2.35, .88), (2.6, .70)], [(1.01, -2.54, 2.06, .90), (1.10, -2.54, 1.98, .895), (1.72, -2.50, 1.32, .85), (1.92, -2.44, 1.06, .80), (2.02, -2.30, .86, .70), (2.06, -1.9, .4, .45)], PCRE, seed, cabin_paint=PCRE); zw, zt = 1.12, 1.70
    c.arches([(1.62, .36), (-1.55, .36)], .43); c.cave(-2.40, 1.55, .83, .44, mat=RUST); c.sidewin(.62, lambda z: c.at(z, 2) - .22, zw, zt, (1, -1), 2); c.endwin(zw, zt, 1, .13, 3)
    # (the load's door slid back on the right, the rear pair: one gone, one ajar)
    c.cutb.append(block(-.85, .42, -1.6, -.5, .50, 3)); c.cutc.append(block(-.85, .42, -1.6, -.4, .8, 1.80)); c.cutb.append(block(-3, -2.3, -.80, .80, .52, 3)); c.cutc.append(block(-3, -2.2, -.76, .76, .8, 1.84))
    c.build(.012, [((2.4, -.6, .8), .6, (-.12, .06, 0)), ((-1.0, .9, 1.3), .7, (0, -.07, 0)), ((-1, 0, 2.05), .9, (0, 0, -.05))], inside=RUST); o = c.parts
    slide_ = side([(-.66, 0), (.66, 0), (.66, 1.20), (-.66, 1.20)], 0, .04, PCRE, dent=.010, step=.3); o += put([slide_, side([(-.5, .72), (.5, .72), (.5, 1.10), (-.5, 1.10)], -.026, .012, IRON, dent=0, step=.6)], T4((-1.48, -1.025, .52)) @ Rx(rad(4.5))); o += [bar((-2.3, -.985, 1.06), (.45, -.985, 1.06), .03, .02, STEEL)]
    rd_ = front([(-.37, 0), (.37, 0), (.37, 1.28), (-.37, 1.28)], 0, .04, PCRE, holes=[[(-.24, .72), (.24, .72), (.22, 1.12), (-.22, 1.12)]], dent=.008, step=.3); o += put([rd_] + shards([(0, -.24, .72), (0, .24, .72), (0, .22, 1.12), (0, -.22, 1.12)], .006, c.rng, 2), T4((-2.56, .77, .54)) @ Rz(rad(-112)) @ T4((0, -.37, 0)))
    o += [bumper(2.66, .52, .86, IRON, .075, .18, .0, 3, 3), bumper(-2.66, .46, .86, IRON, .06, .06, .10, 3, 4), K.box((.05, .96, .16), (2.545, 0, .70), IRON, rot=(0, -.15, 0))] + [K.box((.03, .92, .02), (2.575 - .008 * k, 0, .715 + .045 * k), STEEL) for k in range(3)] + flatten([lamp((2.47, .70, .78), (1, .1, .05), .095, False, STEEL)]) + tail(-2.60, .87, .92, .06, .22)
    keep = DET[0]; DET[0] = .62; o += flatten([seat((1.02, .42, .80), .48, .60, .16, VINYL, legs=.34), seat((1.02, -.42, .80), .48, .60, .16, VINYL, legs=.34)]); DET[0] = keep; o += [K.box((.30, 1.60, .22), (1.72, 0, .88), VINYL, bevel=.04), steering((1.48, .42, 1.03), (-.55, 0, .83), .20), tube([(1.48, .42, 1.03), (1.68, .42, .72)], .018, IRON), front([(-.82, .45), (.82, .45), (.80, 1.15), (-.80, 1.15)], .60, .02, RUST, dent=.008, step=.4)]
    # ---- what is left of the load
    o += [K.box((.52, .40, .34), (-1.9, .50, .445), "chequer", rot=(0, 0, .2), bevel=.01), K.box((.44, .52, .30), (-1.25, .52, .445), RUST, rot=(0, 0, -.15), bevel=.01), K.box((.40, .34, .30), (-1.80, .47, .79), PRED, rot=(0, 0, -.1), bevel=.02)] + can(T4((-1.7, -.45, .445)) @ Rz(.5), PRED); o += [bar((-2.0, y, 2.105), (.15, y, 2.095), .03, .03, IRON) for y in (.50, -.50)] + [bar((x, -.60, 2.135), (x, .60, 2.135), .03, .03, IRON) for x in (-1.85, -.95, -.05)] + [bar((x, y, 1.98), (x, y, 2.10), .03, .03, IRON) for x in (-1.85, -.05) for y in (.50, -.50)]
    o += [K.box((.10, .04, .22), (1.72, m * .99, 1.18), IRON, bevel=.01) for m in (1,)]; o = put(o, T4((0, 0, -.045)) @ Rx(rad(-.9)))
    for k, (x, m) in enumerate(((1.62, 1), (1.62, -1), (-1.55, 1), (-1.55, -1))): o += wheel((x, m * .83, .365 - (.045 if k != 1 else .01)), .365, .21, m, .07 if k != 1 else .02, "holes", STEEL if k % 2 else RUST)
    return o


def pickup(seed=5):
    c = Car(5.0, [(-2.5, .92), (-2.42, .98), (.62, .98), (1.3, .99), (2.05, .95), (2.42, .84), (2.5, .66)], [(-2.5, .56), (-2.3, .46), (2.2, .38), (2.5, .48)], [(-2.5, .84), (-2.42, .89), (0, .92), (1.8, .90), (2.35, .82), (2.5, .68)], [(.94, -.52, 1.02, .84), (1.02, -.50, .96, .83), (1.42, -.42, .52, .72), (1.52, -.36, .36, .67), (1.575, -.26, .22, .56), (1.60, -.05, .05, .30)], POLI, seed, crown=.045); zw, zt = 1.05, 1.44
    c.arches([(1.55, .40), (-1.45, .40)], .455); c.cave(-.42, .92, .78, .46, mat=RUST); c.cave(-2.40, -.62, .74, .60, mat=RUST); c.sidewin(-.34, lambda z: c.at(z, 2) - .19, zw, zt, (1,), 2); c.endwin(zw, zt, 1, .13, 3); c.endwin(zw, zt, -1, .16, 1); c.cutb.append(block(-3, -2.3, -.74, .74, .62, 3)); c.doorway(-.30, .74, -1, .50, zt)
    c.build(.013, [((2.4, .55, .8), .6, (-.14, -.06, -.02)), ((-1.6, .92, .75), .5, (0, -.07, 0)), ((0, 0, 1.6), .6, (0, 0, -.04))], inside=VINYL); o = c.parts
    d = door([(-.28, .50), (.74, .50), (.74, 1.03), (.48, 1.42), (-.28, 1.42)], .74, 0, POLI, -1, win=[(-.20, 1.07), (.62, 1.07), (.42, 1.36), (-.20, 1.36)]); o += put(d, T4((.76, -.93, 0)) @ Rz(rad(58)) @ Ry(rad(2.5)) @ T4((-.74, 0, 0)))
    gate_ = front([(-.73, 0), (.73, 0), (.73, .36), (-.73, .36)], 0, .05, POLI, dent=.010, step=.3); o += put([gate_], T4((-2.47, 0, .60)) @ Ry(rad(-104)) @ Rx(rad(2)))
    o += [bumper(2.56, .60, .86, STEEL, .07, .16, .0, 3, 5), bar((-2.60, -.8, .50), (-2.60, .8, .53), .06, .12, IRON), K.box((.05, 1.02, .22), (2.44, 0, .66), IRON, rot=(0, -.10, 0))] + [K.box((.03, .03, .20), (2.475, y, .67), STEEL, rot=(0, -.10, 0)) for y in [-.45 + .15 * k for k in range(7)]] + flatten([lamp((2.40, m * .66, .76), (1, .1 * m, 0), .095, False, STEEL) for m in (1, -1)]) + tail(-2.49, .82, .80, .07, .16)
    bon = quad((1.06, .66, 1.045), (2.36, .62, .925), (2.36, -.62, .925), (1.06, -.66, 1.045), .018, RUST, .02, .012, .24); o.append(P.move(bon, 0, 0, .012) or bon)
    o += [K.box((.52, 1.44, .16), (.06, 0, .62), VINYL, bevel=.05), K.box((.15, 1.44, .52), (-.24, 0, .74), VINYL, rot=(0, -.18, 0), bevel=.05), K.box((.26, 1.50, .22), (.82, 0, .82), IRON, bevel=.04), steering((.52, .38, .98), (-.72, 0, .70), .19), tube([(.52, .38, .98), (.80, .38, .70)], .018, IRON)]
    # ---- in its bed: a tyre, a drum, boards
    keep = DET[0]; DET[0] = .5; o += put(tyre(.36, .22, .22, 14, .01, .7, .3, 22), T4((-1.95, .32, .725)) @ Rx(PI / 2) @ Rx(.10)); DET[0] = keep; o += put([barrel((0, 0, 0), (0, 0, 1), PBLU, .27, .84)], T4((-1.95, -.42, .87)) @ Rz(.25) @ Ry(PI / 2)); o += [bar((-2.35, y, .63 + .02 * k), (-.75, y + .12, .64 + .02 * k), .16, .03, RUST) for k, y in enumerate((.52, .05))]
    o = put(o, T4((0, 0, -.05)) @ Rx(rad(1.4)) @ Ry(rad(-1.0)))
    for k, (x, m) in enumerate(((1.55, 1), (1.55, -1), (-1.45, 1), (-1.45, -1))): o += wheel((x, m * .79, .40 - (.05 if k in (0, 3) else .01)), .40, .23, m, .075 if k in (0, 3) else .015, "holes", RUST if k in (0, 3) else PYEL)
    return o


def bus(seed=9):
    c = Car(10.0, [(-5, 1.22), (-4.9, 1.30), (4.8, 1.30), (4.95, 1.25), (5, 1.15)], [(-5, .50), (-4.7, .40), (4.7, .40), (5, .50)], [(-5, 1.10), (-4.88, 1.20), (0, 1.22), (4.85, 1.20), (5, 1.10)], [(1.26, -4.93, 4.93, 1.17), (1.40, -4.93, 4.93, 1.165), (2.45, -4.86, 4.80, 1.12), (2.72, -4.78, 4.66, 1.06), (2.86, -4.6, 4.45, .92), (2.92, -4.2, 4.0, .60)], PRED, seed, cabin_paint=PCRE, step=.62, crown=.0, boxy=.20); zw, zt = 1.46, 2.32
    c.arches([(3.25, .47), (-2.75, .47)], .56, .38); c.cave(-4.80, 4.78, 1.08, .78, mat=RUST); W = [-4.62 + 1.16 * k for k in range(8)]
    for k, x in enumerate(W): (c.sidewin(x, x + 1.04, zw, zt, (1,), (2, 0, 3, 1, 2, 0, 1, 2)[k]), c.sidewin(x, x + 1.04, zw, zt, (-1,), (1, 2, 0, 2, 3, 1, 0, 0)[k]) if k < 7 else None)
    c.endwin(1.44, 2.42, 1, .17, 4); c.endwin(1.50, 2.30, -1, .28, 2); c.cutb.append(block(3.86, 4.74, -2, -.70, .46, 3)); c.cutc.append(block(3.86, 4.74, -2, -.70, 1.0, 2.46))
    c.build(.014, [((-3.0, 1.2, .9), .9, (0, -.10, 0)), ((4.9, .8, 1.0), .7, (-.14, -.05, 0)), ((-1, 0, 2.9), 1.4, (0, 0, -.10)), ((1.0, -1.2, 1.9), .8, (0, .06, 0))], inside=PCRE); o = c.parts
    o += [K.box((9.7, .035, .16), (0, m * 1.215, 1.10), PCRE) for m in (1,)] + [K.box((8.5, .035, .16), (-.68, -1.215, 1.10), PCRE)] + [K.box((.40, .50, .035), (4.30, -.93, .55), CHEQ), K.box((.04, .88, .30), (4.10, -.93, .50), IRON)][:1]
    o += [bumper(5.08, .55, 1.14, IRON, .09, .12, .06, 3, 6), bumper(-5.06, .55, 1.12, IRON, .08, .10, 0, 3, 7), K.box((.05, 1.0, .22), (4.985, 0, .74), IRON)] + [K.box((.03, .94, .022), (5.02, 0, .765 + .05 * k), STEEL) for k in range(4)] + flatten([lamp((4.985, m * .86, .84), (1, 0, 0), .11, False, STEEL) for m in (1, -1)]) + tail(-5.02, .92, .82, .14, .16) + [K.box((.05, 1.9, .24), (4.80, 0, 2.55), IRON, rot=(0, .12, 0))]
    # ---- the door's two leaves folded in, a rail; the seats
    for x, a in ((3.88, 78), (4.72, 100)): o += put([side([(0, 0), (.40, 0), (.40, 1.84), (0, 1.84)], 0, .03, PRED, holes=[[(.06, .95), (.34, .95), (.34, 1.74), (.06, 1.74)]], dent=.005, step=.4)], T4((x, -1.15, .56)) @ Rz(rad(a)))
    for k in range(7):
        for y in (.68, -.68):
            if (k, y) in ((2, -.68), (5, .68), (6, -.68)): continue
            x = -4.05 + 1.02 * k; a = .1 * ((k * 7) % 3 - 1); o += put([K.box((.42, .84, .10), (.05, 0, .40), VINYL), K.box((.09, .84, .56), (-.19, 0, .46), VINYL, rot=(0, -.16, 0)), tube([(-.26, -.40, 0), (-.20, -.40, .40), (-.28, -.40, 1.08), (-.28, .40, 1.08), (-.20, .40, .40), (-.26, .40, 0)], .016, STEEL, 5)], T4((x, y, .785)) @ Rz(a) @ Ry(.25 if k == 4 else 0))
    keep = DET[0]; DET[0] = .55; o += flatten(seat((3.95, .62, 1.30), .48, .6, .12, VINYL, legs=.5, head=False)); DET[0] = keep; o += [K.box((.36, 1.0, .40), (4.62, .62, .92), IRON, bevel=.05), steering((4.40, .62, 1.50), (-.35, 0, .94), .24), tube([(4.40, .62, 1.50), (4.52, .62, 1.15)], .02, IRON)] + [tube([(3.70, -.62, .8), (3.70, -.62, 2.68)], .018, STEEL, 6)]
    o = put(o, T4((0, 0, -.06)) @ Rx(rad(1.2)))
    for k, (x, m) in enumerate(((3.25, 1), (3.25, -1), (-2.75, 1), (-2.75, -1))): o += wheel((x, m * 1.04, .47 - (.06 if k in (1, 3) else .015)), .47, .27, m, .09 if k in (1, 3) else .02, "holes", RUST if k % 2 else PCRE, det=.42)
    return o


def crushed(o, z0, z1, f, seed, lean=0.0):
    """the parts pressed down: what stands over z0 brought into f of its height, folded"""
    for ob in flatten(o):
        M = ob.matrix_world.copy(); I = M.inverted()
        for v in ob.data.vertices: p = M @ v.co; u = max(0, p.z - z0); k = u / (z1 - z0); n = noise.noise(V((p.x * 1.9, p.y * 1.9, seed))); p.z = z0 * .85 + (p.z - z0) * .85 * (p.z < z0) + u * f * (1 + .35 * n); p.x += .10 * k * math.sin(p.y * 5 + seed) + lean * k; p.y += .10 * k * n + .05 * k * math.sin(p.x * 6); v.co = I @ p
    return o


def points(L, w, way="boot", at=None):
    """where a player stands to search it, which way they look, a clear place behind them"""
    if way == "boot": p, d = (-(L / 2 + .62), 0.0, 0.0), (1, 0, 0)
    else: p, d = at, (0, 1 if at[1] < 0 else -1, 0)
    q = [p[k] - d[k] * 1.3 for k in range(3)]; return dict(search_cm=ue(p), search_way=[d[0], -d[1], 0], out_cm=ue(q))


def cars():
    A = dict(fam=["W32_Cars"])
    def do(name, make, what, **k):
        if not (K.want("SM_W32_" + name) or K.want(name)): return
        P.start(["W32_Cars"], 1.0); make(); k.setdefault("foot", None); P.finish("SM_W32_" + name, what, KIT, reach=.8, **k)
    do("Car_Sedan", sedan, "an abandoned saloon car, a door off beside it, bonnet up, boot open", **points(4.7, 1.8), extra_views=((150, 18, (-.6, 0, .7), 5.2, 45), (-60, 14, (0, -.4, .7), 4.6, 45)))
    do("Car_Van", van, "an abandoned delivery van, its side door slid back, one rear door gone", **points(5.2, 1.9), extra_views=((196, 14, (-1.5, 0, 1.0), 5.2, 45), (-70, 12, (0, -.4, 1.0), 5.2, 45)))
    do("Car_Pickup", pickup, "an abandoned pickup, its door hanging, its tailgate down, a drum and a tyre in its bed", **points(5.0, 1.85), extra_views=((160, 24, (-1.2, 0, .8), 5.0, 45), (-55, 14, (.2, -.4, .8), 4.6, 45)))
    do("Car_Bus", bus, "an abandoned bus, 10 m, its door open (0.88 x 2 m), its seats inside, most windows broken", **points(10, 2.4, "door", (4.30, -1.85, 0)), door_cm=ue((4.30, -1.2, .56)), extra_views=((-60, 10, (3.2, -.8, 1.3), 6.5, 45), (150, 14, (-2.5, 0, 1.4), 8.5, 45)))
    do("Car_Burnt", lambda: sedan("burnt_panel", 4, True), "a burnt-out saloon car on its bare rims, its roof sunk, its seats' springs", **points(4.7, 1.8), burnt=True, extra_views=((-60, 16, (0, 0, .7), 4.6, 45),))
    def heap():
        rng = random.Random(21); pile = crushed(sedan(PRED, 11, lite=True), .45, 1.40, .62, 1); b = crushed(sedan(PYEL, 12, lite=True), .45, 1.40, .50, 2, .10); put(b, T4((.10, .05, 3.0)) @ Rz(rad(12)) @ Ry(rad(3))); drop(b, pile, .10); pile += b; c = crushed(sedan(PCRE, 14, lite=True), .45, 1.40, .55, 3, -.05); put(c, T4((-.25, .10, 4.5)) @ Rz(rad(171)) @ Rx(rad(6)) @ Ry(rad(-5))); drop(c, pile, .10); return pile + c
    do("CarHeap", heap, "three cars crushed on each other", **points(4.7, 1.8), foot=2.7)


def do(names, make, what, slots, det=1.0, **k):
    """one piece made if it is wanted; make() may give the points that go into its record"""
    name = "SM_W32_" + names
    if not (K.want(name) or K.want(names)): return
    P.start(slots, det); pts = make(); return P.finish(name, what, KIT, **{**k, **(pts if isinstance(pts, dict) else {})})


# ================================================================================================ the road
ASPH, EDGE, DIRT, AWHI, AYEL, GALV, CONC = "asphalt", "asphalt_edge", "dirt", "asphalt_white", "asphalt_yellow", "galv", "concrete"


def road(holes, seed, end=None):
    """12 m of road along x, 8 m across, 12 cm thick: its lines are its own faces; holes: (x, y, r) broken through to the dirt; end(y): where it
    crumbles away. Both whole ends are straight and flat, so one follows the other without a step"""
    rng = random.Random(seed); T = .12; X = [-6 + .25 * k for k in range(49)]; Y = [-4.0, -3.72, -3.60, -3.48] + [-3.24 + .26 * k for k in range(12)] + [-.16, -.055, .055, .16] + [.38 + .26 * k for k in range(12)] + [3.48, 3.60, 3.72, 4.0]; keep = {1, 2, 3, len(Y) - 2, len(Y) - 3, len(Y) - 4} | {k for k, y in enumerate(Y) if abs(y) < .2}
    H = [(x, y, r, rng.uniform(0, 40)) for x, y, r in holes]; bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); G, S = [], []

    def hole(x, y):
        """how far in the hole nearest (1: its edge), the hole"""
        b = (9, None)
        for h in H:
            dx, dy = x - h[0], y - h[1]; t = math.atan2(dy, dx); R = h[2] * (1 + .30 * noise.noise(V((math.cos(t) * 1.4, math.sin(t) * 1.4, h[3]))) + .13 * noise.noise(V((math.cos(t) * 4, math.sin(t) * 4, h[3])))); q = math.hypot(dx, dy) / R
            if q < b[0]: b = (q, h, R)
        return b
    for i, x in enumerate(X):
        row, st = [], []
        for j, y in enumerate(Y):
            e = min(1, (6 - abs(x)) / .8); px, py, kind = x, y, "top"
            if 0 < i < len(X) - 1 and 3 < j < len(Y) - 4: px += rng.uniform(-.07, .07); py += rng.uniform(-.07, .07) * (j not in keep)
            if j in (0, len(Y) - 1): kind = "foot"
            elif j in (1, len(Y) - 2): py += math.copysign(1, y) * e * (.14 * noise.noise(V((x * 1.7, y, seed))) - .05)
            q = hole(px, py)
            if kind == "top" and q[1]:
                h = q[1]; d = V((px - h[0], py - h[1], 0)); n = d.normalized() if d.length > 1e-4 else V((1, 0, 0))
                if q[0] < 1: kind = "hole"; d = n * q[2] * .90 if q[0] > .66 else d; px, py = h[0] + d.x, h[1] + d.y
                elif q[0] < 1.34 and j not in (1, 2, len(Y) - 2, len(Y) - 3): d = n * q[2] * 1.02; px, py = h[0] + d.x, h[1] + d.y
            if end and kind != "foot":
                g = end(py)
                if px > g + .25: kind = "gone"
                elif px > g - .02: px = g + (.05 if px > g + .12 else -.02); kind = "gone" if px > g else kind
            z = {"top": T + (.014 * noise.noise(V((px * .9, py * .9, seed))) * e if abs(x) < 5.9 else 0), "hole": .022 + .015 * noise.noise(V((px * 4, py * 4, 1))), "gone": max(0.0, .03 - .10 * (px - (end(py) if end else 0)) / 1.3) + .012 * noise.noise(V((px * 2, py * 2, 3))) * (px < 5.9) - (.02 if px > 5.9 else 0), "foot": 0.0}[kind]
            row.append(bm.verts.new((px, py, z))); st.append(kind)
        G.append(row); S.append(st)
    names = [ASPH, EDGE, DIRT, AWHI, AYEL]; dash = lambda x: (x + 6) % 3 < 1.75
    for i in range(len(X) - 1):
        for j in range(len(Y) - 1):
            k = [S[i][j], S[i + 1][j], S[i + 1][j + 1], S[i][j + 1]]; f = bm.faces.new([G[i][j], G[i + 1][j], G[i + 1][j + 1], G[i][j + 1]]); m = ASPH; xm, ym = X[i] + .12, (Y[j] + Y[j + 1]) / 2
            if "foot" in k: m = DIRT
            elif all(q in ("hole", "gone") for q in k): m = DIRT
            elif any(q in ("hole", "gone") for q in k): m = EDGE
            elif abs(abs(ym) - 3.54) < .05: m = AWHI
            elif abs(ym) < .05 and dash(xm): m = AYEL
            if m in (AWHI, AYEL) and noise.noise(V((xm * .8, ym * .3, seed + 9))) > .22: m = ASPH      # (the paint worn off)
            f.material_index = names.index(m)
            for lp in f.loops: c = lp.vert.co; t = K.tile_m(m); lp[uvl].uv = (c.y / t, c.x / t) if m in (AWHI, AYEL) else (c.x / t, c.y / t)
    # ---- closed under it
    N = len(Y); B = [[bm.verts.new((r[0].co.x, r[0].co.y, -.10)), bm.verts.new((r[-1].co.x, r[-1].co.y, -.10))] for r in G]
    def low(vs, m):
        f = bm.faces.new(vs); f.material_index = names.index(m); n = f.normal; f.normal_update()
        for lp in f.loops: c = lp.vert.co; t = K.tile_m(m); lp[uvl].uv = ((c.x + c.y) / t, c.z / t) if abs(f.normal.z) < .5 else (c.x / t, c.y / t)
    for i in range(len(X) - 1): low([G[i][0], B[i][0], B[i + 1][0], G[i + 1][0]], DIRT); low([G[i][-1], G[i + 1][-1], B[i + 1][1], B[i][1]], DIRT); low([B[i][0], B[i][1], B[i + 1][1], B[i + 1][0]], DIRT)
    low([v for v in G[0][::-1]] + [B[0][0], B[0][1]][:0] + [B[0][0], B[0][1]], EDGE); low(G[-1] + [B[-1][1], B[-1][0]], EDGE); idx = [f.material_index for f in bm.faces]; o = K.link(bm, "road", ASPH, False); o.data.materials.clear(); [o.data.materials.append(part_material(n)) for n in names]; o.data.polygons.foreach_set("material_index", idx)
    return o


def plate(r, seed, M, mat=ASPH, t=.11):
    """a broken piece of the road's slab"""
    rng = random.Random(seed); n = rng.randint(5, 8); P_ = [(r * rng.uniform(.65, 1.1) * math.cos(2 * PI * (k + rng.uniform(-.3, .3)) / n), r * rng.uniform(.65, 1.1) * math.sin(2 * PI * (k + rng.uniform(-.3, .3)) / n)) for k in range(n)]; o = K.prism(P_, t, (0, 0, 0), mat); place(o, M @ Ry(-PI / 2)); retile(o, EDGE, lambda c, q: abs(q.dot((M.to_3x3() @ V((0, 0, 1))))) < .5); return o


def road_straight():
    road([(-2.6, -1.9, .72), (1.7, 1.75, .95), (3.4, -2.6, .50), (-4.2, 2.3, .42)], 5); rng = random.Random(4)
    for k, (x, y) in enumerate(((2.75, 1.2), (.9, 2.6), (-2.0, -1.1), (-3.4, -2.4), (2.6, -2.9), (1.8, 1.7), (-2.7, -2.0))): plate(rng.uniform(.10, .19), 40 + k, T4((x, y, .15 if k < 5 else .06)) @ Rz(k) @ Rx(rng.uniform(-.25, .25)) @ Ry(rng.uniform(-.25, .25)), t=.07)
    return dict(runs="x", width_cm=800, length_cm=1200, top_cm=12)


def road_broken():
    end = lambda y: 1.6 + 1.3 * noise.noise(V((y * .45, 3.1, 0))) + .55 * noise.noise(V((y * 1.6, 7.7, 0))) + .22 * noise.noise(V((y * 4.1, 1, 0))); road([(-3.0, 1.6, .85), (-.9, -2.0, 1.0), (-4.4, -2.6, .45)], 8, end); rng = random.Random(12)
    for k in range(26):
        y = rng.uniform(-3.5, 3.5); u = rng.random() ** 1.3; x = end(y) + .30 + u * 3.6; r = rng.uniform(.22, .62) * (1 - .55 * u)
        if x + r > 5.9: continue
        plate(r, 100 + k, T4((x, y, .075 - .09 * u)) @ Rz(rng.uniform(0, 6)) @ Rx(rng.uniform(-.22, .22)) @ Ry(rng.uniform(-.30, .10)))
    for k in range(14): y = rng.uniform(-3.4, 3.4); x = end(y) + rng.uniform(.2, 3.4); chunk(rng.uniform(.05, .13), EDGE, (min(5.7, x), y, .03), k)
    return dict(runs="x", width_cm=800, length_cm=1200, top_cm=12, crumbles="toward +x; its -x end meets the next road")


def guard_rail():
    W_ = [(.0, .335), (.028, .300), (.075, .262), (.080, .215), (.030, .172), (.030, .148), (.080, .105), (.075, .058), (.028, .020), (.0, -.015)]; n = 20; hit = lambda y: -.30 * math.exp(-((y - .55) / .55) ** 2); drop_ = lambda y: -.10 * math.exp(-((y - .7) / .8) ** 2)
    G = [[V((.10 + a * (1 - .5 * math.exp(-((y - .55) / .35) ** 2)) + hit(y), y, .44 + b + drop_(y) - .02)) for a, b in W_] for y in [-2 + 4 * k / n for k in range(n + 1)]]; shell(G, .006, GALV, .006)
    for y, lean in ((-1.85, 0), (.10, -13), (1.80, 3)):
        o = [K.box((.012, .11, .95), (.055 - .012, 0, -.22), GALV), K.box((.012, .11, .95), (-.055, 0, -.22), GALV), K.box((.10, .010, .95), (-.006, 0, -.22), GALV), K.box((.055, .09, .22), (.075, 0, .47), GALV)]; put(o, T4((0 + hit(y) * .2, y, 0)) @ Ry(rad(lean)))
    P.bolts([((.150 + hit(y) * .9, y + d, .60), (1, 0, 0)) for y in (-1.85, 1.80) for d in (-.03, .03)], .012, GALV); return dict(runs="y", length_cm=400)


# ================================================================================================ poles and lamps
DEAD, PWOOD, TWIG, CERA, WIRE, BOLT, PSTEEL = "deadwood", "pole_wood", "twig", "ceramic", "wire", "bolt_rust", "pole_steel"
def grain(parts):
    """a timber's grain (up the tile) turned to run along a part that lies"""
    for q in flatten(parts):
        for l in q.data.uv_layers.active.data: l.uv = (l.uv[1], l.uv[0])
    return parts


def beam(a, b, w, h, mat=None): return grain(bar(a, b, w, h, mat or PWOOD))
def insulator(at): return lathe([(0, 0), (.022, 0), (.022, .06), (.045, .062), (.058, .085), (.040, .10), (.050, .125), (.034, .145), (.026, .165), (.034, .18), (.018, .20), (0, .20)], at, CERA, 10)


def head(z=7.35, broken=()):
    """a power pole's cross arms, its insulators, its transformer"""
    o = [beam((.14, -1.25, z), (.14, 1.25, z), .10, .12, PWOOD), beam((.14, -.75, z - .62), (.14, .80, z - .62), .10, .11, PWOOD)] + [bar((.17, m * .62, z - .04), (.17, m * .05, z - .55), .008, .035, BOLT) for m in (1, -1)]; pts = []
    for k, y in enumerate((-1.12, -.62, .62, 1.12)):
        if k in broken: continue
        o.append(insulator((.14, y, z + .055))); pts.append((.14, y, z + .20))
    o += [insulator((.14, m * .62, z - .565)) for m in (1,)]; pts.append((.14, .62, z - .42)); o += [K.tube([(.23, 0, z - .10 * 0 - .62), (-.18, 0, z - .62)], .012, BOLT, 6), K.tube([(.23, 0, z), (-.18, 0, z)], .012, BOLT, 6)]
    o += [lathe([(0, 0), (.19, 0), (.21, .03), (.21, .62), (.225, .63), (.225, .67), (.10, .72), (0, .72)], (-.38, 0, z - 1.95), PSTEEL, 16)] + [lathe([(0, 0), (.03, 0), (.045, .03), (.03, .06), (.045, .09), (.025, .13), (0, .13)], (-.38, m * .09, z - 1.24), CERA, 8) for m in (1, -1)] + [K.box((.20, .10, .06), (-.14, 0, z - q), BOLT) for q in (1.45, 1.85)] + [pipe([(-.38, .09, z - 1.10), (-.30, .30, z - .9), (.05, .60, z - .45), (.14, .62, z - .36)], .010, WIRE, 5)]
    return o, pts


def pole_a():
    sweep([(0, 0, -.30), (.02, 0, 2.5), (-.01, .015, 5.2), (0, 0, 7.95)], [.165, .150, .130, .108], PWOOD, 12, 3, rough=.04, cap=DEAD, jag=.01, seed=2, scale=.5); _, pts = head()
    for k in range(9): z = 2.4 + .45 * k; K.tube([(0, 0, z), (0, (.29 if k % 2 else -.29), z + .02)], .011, BOLT, 5)
    K.box((.012, .20, .28), (.142, .0, 1.75), PSTEEL); lathe([(.168, 0), (.176, 0), (.176, .10), (.168, .10), (.168, 0)], (0, 0, .75), BOLT, 12)
    pipe([(.14, -1.12, 7.52), (.17, -1.20, 7.2), (.12, -1.17, 6.2), (.22, -1.28, 5.3), (.17, -1.14, 4.9)], .010, WIRE, 5); return dict(wires_cm=[ue(p) for p in pts])


def pole_down():
    # ---- the stump, splintered at breast height; the pole on the ground with its arms under it, its wires run out
    sweep([(-3.6, 0, -.3), (-3.58, .01, .55), (-3.55, .02, 1.05)], [.17, .16, .15], PWOOD, 12, 2, rough=.05, cap=DEAD, jag=.22, seed=3, scale=.4)
    for k in range(7): a = k * .9; stick((-3.55 + .09 * math.cos(a), .02 + .09 * math.sin(a), .85), (-3.55 + .13 * math.cos(a), .02 + .12 * math.sin(a), 1.12 + .14 * (k % 3)), [(0, 0), (.034, .02), (.030, .20), (0, .24 + .05 * (k % 3))], DEAD, 5)
    sweep([(-3.25, .22, .16), (-1.0, .10, .20), (1.4, -.06, .42), (3.55, -.20, .74)], [.150, .140, .125, .108], PWOOD, 12, 3, rough=.05, cap=DEAD, jag=.12, seed=5, scale=.4); o, pts = head(7.35, (0, 2)); A, B = V((-3.45, .22, .17)), V((3.60, -.20, .75)); d = (B - A).normalized(); up = V((0, -.62, .78)); y = up.cross(d).normalized(); up = d.cross(y); M = Matrix((up, y, d)).transposed().to_4x4(); M.translation = B - d * 7.95; put(o, M); z = min(float(world(q)[:, 2].min()) for q in o); g = [q for q in o if float(world(q)[:, 2].min()) < -.35]
    rng = random.Random(3)
    W0 = [M @ V(p) for p in pts]
    for k, s0 in enumerate(W0[:3]):
        a = rng.uniform(-.6, .6) + (.5 if s0[1] > 0 else -.5) + PI * (k % 2 == 1); p = V(s0); w_ = V((math.cos(a), math.sin(a), 0)); L = [p - V((0, 0, .03)), p + w_ * .12 + V((0, 0, -.10 * p.z)), p + w_ * .26 - V((0, 0, p.z * .55))]; q = V((p.x, p.y, .03)) + w_ * .48
        for j in range(16): L.append(q.copy()); a += rng.uniform(-.5, .55); q += V((math.cos(a), math.sin(a), 0)) * .33; q.z = .012 + .05 * max(0, noise.noise(V((j * .6, k, 0))))
        pipe(L, .011, WIRE, 5)
    return dict(lies="along x, its head at +x")


def lamp_post():
    lathe([(0, 0), (.17, 0), (.17, .02), (.10, .03), (.095, .55), (.075, .60), (.0, .60)], (0, 0, 0), PSTEEL, 14); P.bolts([((.13 * math.cos(a), .13 * math.sin(a), .024), (0, 0, 1)) for a in (.8, 2.4, 3.9, 5.5)], .02, BOLT); K.box((.012, .11, .26), (.097, 0, .20), BOLT)
    L = [(0, 0, .5), (.01, 0, 1.8), (.03, .0, 3.0), (.16, .03, 3.75), (.62, .10, 4.45), (1.30, .20, 4.95), (1.95, .30, 5.02), (2.40, .37, 4.70)]; sweep(L, [.068, .066, .062, .058, .054, .046, .040, .036], PSTEEL, 10, 4, rough=.03, seed=2, flat_=.9); h = lathe([(0, 0), (.10, .02), (.15, .10), (.165, .20), (.05, .28), (.04, .36), (0, .36)], (0, 0, 0), PSTEEL, 14); g = lathe([(0, -.055), (.07, -.045), (.115, .0), (.12, .03), (0, .03)], (0, 0, 0), CERA, 14, arc=2 * PI); put([h, g], T4((2.52, .39, 4.40)) @ Ry(rad(-28)) @ Rx(rad(8))); pipe([(2.42, .37, 4.72), (2.60, .42, 4.45), (2.52, .30, 4.10), (2.62, .36, 3.80)], .008, WIRE, 5); return dict(lamp_cm=ue((2.50, .39, 4.35)))


# ================================================================================================ signs
def panel(w, h, z, pict, x=0.0, M=None, bow=None, corners=None, back=PSTEEL, both=False, step=.22):
    """a sheet w x h, its foot at z, with its picture on the front (+X) and bare metal behind"""
    c = corners or [(-w / 2, 0), (w / 2, 0), (w / 2, h), (-w / 2, h)]; f = front(c, x + .004, .006, pict, dent=.003, step=step); b = front(c, x - .0045, .008, back, dent=0, step=step); o = [f, b]
    if both: g = front(c, x - .003, .006, pict, dent=0, step=step); picture(g, (0, -1, 0), (0, 0, 1), (-w / 2, 0), (w / 2, h)); o = [f, g]
    picture(f, (0, 1, 0), (0, 0, 1), (-w / 2, 0), (w / 2, h))
    for q in o:
        for v in q.data.vertices:
            if bow: v.co.x += bow(v.co.y, v.co.z)
    return put(o, T4((0, 0, z)) if M is None else M)


def post(y, h, r=.035, lean=(0, 0), x=-.045, mat=PSTEEL): return [place(q, T4((x, y, 0)) @ Rx(rad(lean[0])) @ Ry(rad(lean[1]))) for q in [K.tube([(0, 0, -.25), (0, 0, h)], r, mat, 8)]]


def signs():
    S_ = ["W32_Signs", "W32_Wood"]
    def a():
        panel(2.4, 1.2, 1.45, "sign_a", bow=lambda y, z: .16 * smooth01((y - .55) / .65) * smooth01((z - .5) / .7) - .05 * smooth01((-y - .7) / .5)); post(-.75, 2.62); post(.75, 2.55, lean=(2, 0)); [bar((-.025, -1.1, z), (-.025, .95, z), .02, .05, PSTEEL) for z in (1.62, 2.38)]
    def b(): put(panel(.80, .80, 0, "sign_b", M=T4((0, 0, 0)), bow=lambda y, z: .06 * math.sin(y * 4 + z * 3)) , T4((.0, 0, 1.55)) @ Rx(rad(6))); post(0, 2.42, lean=(1.5, -4))
    def c(): k = .2929; w = .84; q = w * k; h = w / 2; put(panel(w, w, 0, "sign_c", M=T4((0, 0, 0)), corners=[(-h + q, 0), (h - q, 0), (h, q), (h, w - q), (h - q, w), (-h + q, w), (-h, w - q), (-h, q)], bow=lambda y, z: -.13 * smooth01((-y - .02) / .4) * smooth01((.55 - z) / .5)), T4((0, 0, 1.52)) @ Rx(rad(-7))); post(0, 2.44, lean=(-2.5, 0))
    def d():
        w, h = 1.7, 3.4; panel(w, h, 1.6, "sign_d", x=.10, both=False, bow=None); put(panel(w, h, 0, "sign_d", M=T4((0, 0, 0))), T4((-.10, 0, 1.6)) @ Rz(PI)); [bar(p, q, .26, .08, PSTEEL) for p, q in (((0, -w / 2 - .03, 1.55), (0, -w / 2 - .03, 5.06)), ((0, w / 2 + .03, 1.55), (0, w / 2 + .03, 5.06)), ((0, -w / 2 - .07, 5.05), (0, w / 2 + .07, 5.05)), ((0, -w / 2 - .07, 1.57), (0, w / 2 + .07, 1.57)))]; [K.box((.14, .14, 1.85), (0, m * .52, -.25), PSTEEL, bevel=.01) for m in (1, -1)]; K.box((.7, 1.7, .22), (0, 0, -.08), PSTEEL, bevel=.03); K.box((.10, w - .02, h - .02), (0, 0, 1.61), BOLT)
    do("Sign_A", a, "a rusted way sign: three invented places and their miles", S_, extra_views=((0, 6, (0, 0, 1.9), 4.2, 45),)); do("Sign_B", b, "a rusted bend sign, one post", S_); do("Sign_C", c, "a bent stop sign, one post", S_); do("Sign_D", d, "a petrol station's price board, 5 m", S_, fig=(1.2, 1.6, 0), extra_views=((5, 4, (0, 0, 3.2), 6.0, 45),))


def billboard():
    W2, H, z0 = 6.0, 3.0, 2.4; rng = random.Random(6)
    for k in range(4): y = -2.6 + 5.2 * k / 3; K.box((.16, .16, z0 + H - .1), (-.22, y, -.2), PWOOD, bevel=.01); beam((-.30, y, z0 + H * .72), (-1.75, y, -.15), .10, .10, PWOOD)
    for k in range(15):                                                       # (the boards behind the paper, one gone, one hanging)
        z = z0 + .10 + .20 * k
        if k == 12: continue
        o = grain(K.box((.028, 5.96, .185), (0, 0, 0), PWOOD, foot=False)); place(o, T4((-.10 + rng.uniform(-.004, .004), 0, z)) @ Rx(rng.uniform(-.003, .003)))
    [K.box((.05, .10, H), (-.135, -2.6 + 5.2 * k / 3, z0), DEAD) for k in range(4)]
    # ---- the picture, torn: its sheets of 2 m, one of them come away
    tear = [[(-.9, 1.95), (-.55, 1.72), (-.38, 1.9), (-.12, 1.62), (.02, 1.98), (-.10, 2.38), (-.42, 2.30), (-.72, 2.45)], [(1.35, .30), (1.62, .12), (1.9, .36), (1.82, .78), (1.95, 1.05), (1.60, 1.22), (1.48, .85), (1.22, .70)]]
    def sheet(lo, hi, holes, notch=None):
        P_ = [(lo, 0)] + (notch or []) + [(hi, 0), (hi, H), (lo, H)]; f = front(P_, -.072, .007, "billboard", holes=holes, dent=.004, step=.30); picture(f, (0, 1, 0), (0, 0, 1), (-W2 / 2, 0), (W2 / 2, H)); return f
    a = sheet(-3, -1.004, []); b = sheet(-.996, .996, [tear[0]]); c = sheet(1.004, 3, [tear[1]], [(1.004, .02), (2.1, .05), (2.35, .55), (2.62, .42), (2.80, .95), (3.0, .88)][1:-1] + [(2.98, .90)][:0])
    for f in (a, b): place(f, T4((0, 0, z0)))
    for v in c.data.vertices: u = smooth01((v.co.z - 2.0) / 1.0) * smooth01((v.co.y - 1.7) / 1.3); v.co.x += .55 * u; v.co.z -= .28 * u
    place(c, T4((0, 0, z0)))
    for y, z, l in ((-.42, 2.42, .5), (1.62, 1.18, .42)):                    # (strips of paper hanging out of the tears)
        g = shell([[V((-.055 + .16 * math.sin(k / 6 * 2.2), y + d + .05 * k / 6, z0 + z - l * k / 6)) for d in (-.17, .0, .17)] for k in range(7)], .006, "billboard"); picture(g, (0, 1, 0), (0, 0, 1), (y - 1.2, z0 + z - 1.4), (y + .9, z0 + z + .5))
    [beam(p, q, .05, .12, PWOOD) for p, q in (((-.05, -3.05, z0 - .06), (-.05, 3.05, z0 - .06)), ((-.05, -3.05, z0 + H + .06), (-.05, 1.55, z0 + H + .06)))]; [beam((-.05, m * 3.05, z0 - .1), (-.05, m * 3.05, z0 + (H if m < 0 else 1.9)), .05, .10, PWOOD) for m in (1, -1)]
    for k in range(3): beam((.18 + .20 * k, -2.9, z0 - .30), (.18 + .20 * k, 2.0 + .3 * k, z0 - .30 - .02 * k), .16, .035, PWOOD)
    for k in range(4): y = -2.6 + 5.2 * k / 3; beam((-.25, y, z0 - .36), (.72, y, z0 - .36), .07, .07, PWOOD)
    return dict(picture="x+", lit_from_cm=ue((2.5, 0, 0)))


def road_things():
    R, W_ = ["W32_Road"], ["W32_Wood"]
    do("Road_Straight", road_straight, "12 m of broken road along x, 8 m across, faded lines, four holes to the dirt", R, reach=.5, dust=.45, fig=(0, 1.2, .12), extra_views=((60, 30, (1.4, 1.0, 0), 5, 40),)); do("Road_Broken", road_broken, "the road's end, crumbling toward +x", R, reach=.5, dust=.45, fig=(0, 1.2, .12), extra_views=((25, 22, (2.2, 0, 0), 7, 45),)); do("GuardRail", guard_rail, "4 m of crash barrier, bent by a hit", R, extra_views=((0, 12, (0, 0, .4), 4, 45),))
    do("Pole_A", pole_a, "an 8 m power pole with its arms, insulators and transformer", W_, fig=(.6, .8, 0), extra_views=((30, 10, (0, 0, 6.7), 5, 45),)); do("Pole_Down", pole_down, "a power pole snapped at its stump, its wires on the ground", W_, foot=4.2, extra_views=((60, 22, (2.6, 0, .3), 5.5, 45), (200, 18, (-3.2, 0, .5), 3.2, 45))); do("LampPost", lamp_post, "a street lamp bent over", W_, fig=(.6, .9, 0), foot=.35, extra_views=((60, 6, (1.8, .2, 4.6), 4, 45),)); signs()
    do("Billboard", billboard, "a 6 x 3 m billboard, its paper peeling, one sheet coming away", ["W32_Signs", "W32_Wood"], fig=(1.5, 2.2, 0), extra_views=((5, 4, (0, 0, 3.5), 9.5, 45),))


# ================================================================================================ junk, barrels, tumbleweed, dead trees
CORR, PLANK, JUNK, HAZ, CLOTH, COAL = "corrugated", "planks", "junk", "hazard", "cloth_red", "coal"


def tyre_(R=.33, w=.20, seg=18): r, h = R * .60, w / 2; return lathe([(r, -h * .75), (r * 1.06, -h), (R * .84, -h * 1.02), (R * .97, -h * .78), (R, -h * .35), (R, h * .35), (R * .97, h * .78), (R * .84, h * 1.02), (r * 1.06, h), (r, h * .75), (r * 1.12, h * .5), (r * 1.12, -h * .5), (r, -h * .75)], (0, 0, 0), RUBBER, seg)


def corr(w, h, mat=CORR, bend_=0.0, t=.006, waves=9, nv=6, rag=0.0, seed=1):
    """a corrugated sheet in the y-z plane facing +X, its foot at z 0, bowed by bend_ m"""
    n = waves * 4; rng = random.Random(seed); cutz = [rag * abs(noise.noise(V((j * .37, seed, 0)))) * 2 for j in range(n + 1)]
    return shell([[V((.016 * math.sin(2 * PI * j / 4) + bend_ * math.sin(PI * k / nv) + .4 * bend_ * math.sin(PI * j / n * 1.3 + seed), -w / 2 + w * j / n, (h - cutz[j]) * k / nv)) for k in range(nv + 1)] for j in range(n + 1)], t, mat)


def drum_(mat=RUST, band=None, dents=1, seed=1, lid=True, R=.29, H=.88, seg=20):
    """a steel barrel standing on z 0: rolled ribs, a rim, dents; band: a tile round its middle"""
    q = [(0, .02), (R - .02, .02), (R - .012, 0), (R, .006), (R, .03), (R - .006, .04), (R - .006, H * .30), (R + .008, H * .325), (R - .006, H * .35), (R - .006, H * .64), (R + .008, H * .665), (R - .006, H * .69), (R - .006, H - .04), (R, H - .03), (R, H), (R - .014, H), (R - .018, H - .022)] + ([(0, H - .022)] if lid else [(R - .018, .05), (0, .05)]); b = lathe(q, (0, 0, 0), mat, seg)
    if band: retile(b, band, lambda c, n: H * .36 < c.z < H * .63 and math.hypot(c.x, c.y) > R * .9)
    rng = random.Random(seed)
    for k in range(dents):
        a, z = rng.uniform(0, 6.28), rng.uniform(.3, .75) * H
        for v in b.data.vertices:
            d = (v.co - V((R * math.cos(a), R * math.sin(a), z))).length / .24
            if d < 1: v.co -= V((math.cos(a), math.sin(a), 0)) * .07 * (1 - smooth01(d))
    o = [b]
    if lid: o += [drum((R * .55, 0, H - .03), (R * .55, 0, H + .004), .035, IRON, 10), drum((-R * .6, 0, H - .03), (-R * .6, 0, H + .002), .02, IRON, 8)]
    return o


def heap(seed, big):
    """a mound of small junk with things you know lying in it"""
    rng = random.Random(seed); f = lambda x, y: max(0, (big[1] * (1 - (math.hypot(x / big[0], y / big[0] * 1.12)) ** 1.5)) + .10 * noise.noise(V((x * 1.7, y * 1.7, seed))) + .05 * noise.noise(V((x * 5, y * 5, seed))))
    pile = [ground(lambda t: big[0] * (1 + .12 * noise.noise(V((math.cos(t) * 1.3, math.sin(t) * 1.3, seed)))), f, JUNK, rings=(0, .16, .33, .5, .66, .80, .92, 1.0), seg=34)]
    def crate(): return [K.box((.55, .40, .34), (0, 0, 0), RUST, foot=False, bevel=.01)]
    def fridge(): return [K.box((.55, .60, 1.35), (0, 0, 0), PWHI, foot=False, bevel=.03), K.box((.05, .57, .92), (.305, 0, -.18), PWHI, foot=False, bevel=.015), K.box((.05, .57, .36), (.305, 0, .47), PWHI, foot=False, bevel=.015), K.box((.03, .03, .26), (.345, .22, .05), STEEL, foot=False)]
    def cardoor(m=PBLU): return put(door([(-.45, -.35), (.5, -.35), (.5, .18), (.18, .52), (-.45, .52)], .5, 0, m, 1, win=[(-.36, .22), (.38, .22), (.12, .46), (-.36, .46)]), Rx(PI / 2))
    def sheet_(): return put([corr(.85, 1.7, bend_=.10, waves=7, nv=4, rag=.10, seed=rng.randint(1, 99))], Ry(PI / 2) @ T4((0, 0, -.85)))
    def plank_(): return [grain(K.box((rng.uniform(1.2, 2.0), .17, .035), (0, 0, 0), PLANK, foot=False))]
    def pipe_(): return [pipe([(-.9, 0, 0), (.2, 0, .02), (.62, .12, .05), (.72, .55, .05)], .045, STEEL, 8)]
    def rim_(): return put([lathe([(0, -.03), (.10, -.03), (.12, .02), (.19, .03), (.205, -.08), (.225, -.09), (.225, -.075), (.21, .09), (.22, .10), (.205, .105), (.17, .05), (.08, .05), (0, .06)], (0, 0, 0), STEEL, 16)], Matrix.Identity(4))
    def washer(): return [K.box((.55, .56, .80), (0, 0, 0), PCRE, foot=False, bevel=.02), place(lathe([(0, .0), (.14, .0), (.17, .025), (.19, .02), (.19, -.01), (0, -.01)], (0, 0, 0), IRON, 18), T4((.283, 0, .02)) @ Ry(PI / 2))]
    kinds = {"tyre": lambda: [tyre_()], "drum": lambda: put(drum_(rng.choice([RUST, PRED, PYEL, PBLU]), None, 2, rng.randint(1, 99), seg=14), T4((0, 0, -.44))), "crate": crate, "fridge": fridge, "door": lambda: cardoor(rng.choice([PBLU, PRED, PCRE])), "sheet": sheet_, "plank": plank_, "pipe": pipe_, "rim": rim_, "washer": washer}
    mound = list(pile)
    for name, x, y, lean, sink in big[2]:                                       # (each let down onto the mound and sunk in it; only the flat things lie on the others)
        pile += settle(kinds[name], pile if name in ("sheet", "plank", "door", "pipe", "rim") else mound, (x, y), rng, 9, sink, lean)
    for k in range(big[3]): a, r = rng.uniform(0, 6.28), big[0] * rng.uniform(.55, 1.02); pile += settle(lambda: [chunk(rng.uniform(.06, .14), rng.choice([RUST, JUNK, IRON]), (0, 0, 0), rng.randint(1, 999))], pile, (r * math.cos(a), r * math.sin(a)), rng, 2, .03, .4)
    return dict(search_cm=ue((big[0] + .55, 0, 0)), search_way=[-1, 0, 0])


def tumbleweed():
    rng = random.Random(5); R = .35; c = V((0, 0, .34)); root = c + V((.02, 0, -.30)); o = []
    for k in range(46):
        z = 1 - 2 * (k + .5) / 46; a = k * 2.39996; n = V((math.sqrt(max(0, 1 - z * z)) * math.cos(a), math.sqrt(max(0, 1 - z * z)) * math.sin(a), z)); t = n.cross(V((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1)))).normalized(); P_ = [root.lerp(c, .3 + .4 * rng.random()) + n * .04] if k % 2 else [c + n * R * .35]
        for j, u in enumerate((.35, .7, 1.05, 1.4)): d = (n * math.cos(u - .5) + t * math.sin(u - .5)).normalized(); P_.append(c + V((d.x, d.y, d.z * .94)) * R * (.70 + .30 * smooth01(j / 2)) * rng.uniform(.93, 1.05))
        o.append(sweep(P_, [.0065, .0055, .0048, .0040, .0015], TWIG, 3, 1, seed=k))
        for j in (2, 3): e = P_[j] + (P_[j] - c).normalized() * .03 + t.cross(n) * rng.choice((-1, 1)) * rng.uniform(.10, .17); o.append(sweep([P_[j], P_[j].lerp(e, .5) + n * .012, e], [.0042, .0032, .001], TWIG, 3, 1, seed=k + j))
    lo = min(float(world(q)[:, 2].min()) for q in o); put(o, T4((0, 0, -lo))); return dict(middle_cm=ue((0, 0, .34 - lo)), rolls_r_cm=35)


def dead_tree(seed, H, spec):
    """a bare trunk with its limbs: spec = lean, radius, how many limbs, the limb's length"""
    rng = random.Random(seed); lean, r0, nl, ll = spec; T = [V((0, 0, -.25))]; a = rng.uniform(0, 6.28)
    for k in range(1, 7): u = k / 6; T.append(V((lean * u ** 1.4 + .22 * math.sin(a + u * 5) * u, .20 * math.sin(a * 2 + u * 4.3) * u, H * .72 * u)))
    R = [r0 * 1.35, r0 * .95, r0 * .80, r0 * .70, r0 * .58, r0 * .46, r0 * .30]; sweep(T, R, DEAD, 11, 3, rough=.16, cap=DEAD, jag=.14, seed=seed, scale=.30, twist=.25)
    for k in range(6): q = a + k * 1.05 + rng.uniform(-.2, .2); L = rng.uniform(.45, .8) * r0 / .2; sweep([(0, 0, .38), (math.cos(q) * r0 * 1.1, math.sin(q) * r0 * 1.1, .12), (math.cos(q) * (r0 + L * .6), math.sin(q) * (r0 + L * .6), .015), (math.cos(q + .3) * (r0 + L), math.sin(q + .3) * (r0 + L), -.08)], [r0 * .55, r0 * .42, r0 * .22, .015], DEAD, 7, 2, rough=.10, seed=k + seed)

    def limb(p, d, L, r, depth, sd):
        rg = random.Random(sd); P_ = [p - d * r * .5]; q = d.copy(); x = p.copy(); n = 4 if depth else 3
        for k in range(n): q = (q + V((rg.uniform(-.42, .42), rg.uniform(-.42, .42), rg.uniform(-.12, .42) if depth else rg.uniform(-.3, .3)))).normalized(); x = x + q * L / n; P_.append(x.copy())
        blunt = rg.random() < .3 and depth == 2; sweep(P_, [r * 1.15] + [r * (1 - .78 * k / n) for k in range(1, n)] + [r * .4 if blunt else .004], DEAD if depth else TWIG, {2: 7, 1: 5, 0: 3}[depth], 2 if depth else 1, rough=.08, cap=DEAD, jag=.05, seed=sd % 50, scale=.2)
        if depth:
            for k in range(3 if depth == 2 else 2): i = rg.randint(1, n - 1) if k else n - 1; e = (P_[i + 1] - P_[i]).normalized(); s = e.cross(V((rg.gauss(0, 1), rg.gauss(0, 1), rg.gauss(0, 1)))).normalized(); limb(P_[i].lerp(P_[i + 1], rg.random() * .6), (e * .75 + s * rg.uniform(.6, 1.0) + V((0, 0, .25))).normalized(), L * rg.uniform(.42, .62), r * (1 - .78 * i / n) * .62, depth - 1, sd * 7 + k * 13 + 1)
    B = bend(T, 6)
    for k in range(nl): u = .42 + .58 * (k + .6) / nl; i = min(len(B) - 2, int(u * (len(B) - 1))); q = a + k * 2.4; r = float(np.interp(u, [j / 6 for j in range(7)], R)); limb(B[i], V((math.cos(q), math.sin(q), rng.uniform(.35, .9))).normalized(), ll * rng.uniform(.75, 1.1) * (1.15 - .45 * u), r * .62, 2, seed * 100 + k)


def junk():
    A = (1.5, .72, [("fridge", -.30, .25, .55, .30), ("drum", .80, .50, .5, .22), ("washer", .25, -.55, .6, .28), ("tyre", -.85, -.55, .5, .08), ("crate", -.35, -.75, .6, .14), ("drum", -.95, .55, 1.5, .22), ("tyre", 1.05, -.45, .6, .08), ("tyre", .35, 1.05, .7, .08), ("door", .72, .0, .4, .06), ("sheet", -.75, -.05, .4, .08), ("plank", .1, -.95, .35, .04), ("pipe", -.1, .85, .5, .06), ("rim", .55, -.05, .5, .03), ("plank", .5, .35, .4, .05)], 16)
    B = (1.6, .85, [("drum", -.55, -.65, .6, .24), ("washer", -.15, .30, .7, .34), ("tyre", .55, .75, .6, .08), ("tyre", 1.05, .30, .6, .08), ("tyre", -1.05, .15, .6, .10), ("crate", .75, -.65, .6, .16), ("drum", .25, -.35, 1.5, .24), ("drum", -.45, 1.05, 1.5, .22), ("tyre", .1, -1.15, .6, .08), ("sheet", .55, .15, .4, .08), ("sheet", -.60, .25, .4, .08), ("door", -.85, -.55, .4, .06), ("pipe", .2, .75, .5, .06), ("rim", .8, -.2, .6, .03), ("plank", -.2, -.75, .4, .05), ("plank", .35, .15, .4, .05)], 16)
    S_ = ["W32_Scrap", "W32_Cars"]; do("JunkHeap_A", lambda: heap(3, A), "a heap of junk, 3 m: a fridge, a washer, drums, tyres, a car's door", S_, reach=.7, extra_views=((-60, 20, (0, 0, .5), 4, 45),)); do("JunkHeap_B", lambda: heap(8, B), "a heap of junk, 3 m: sheets, tyres, drums", S_, reach=.7, extra_views=((-60, 20, (0, 0, .5), 4, 45),))
    def stack():
        rng = random.Random(2); z = .10; pile = []
        for k in range(5): pile += put([tyre_(.335 + .012 * (k % 2), .20, 15)], T4((rng.uniform(-.04, .04), rng.uniform(-.04, .04), z)) @ Rz(k) @ Rx(rng.uniform(-.03, .03))); z += .197
        pile += put([tyre_(.33, .20, 16)], T4((.47, .06, .335)) @ Rz(rad(8)) @ Ry(rad(80))); pile += put([tyre_(.35, .21, 16)], T4((-.12, -.72, .105)) @ Rz(1)); return None
    do("TyreStack", stack, "five tyres on each other, one leaning, one flat", ["W32_Cars"])
    do("Barrel", lambda: drum_(RUST, HAZ, 3, 4, seg=24) and None, "a rusty barrel with a hazard band", S_, colour=True); do("Barrel_B", lambda: drum_(PBLU, None, 3, 9, lid=False, seg=24) and None, "a rusty barrel without its lid", ["W32_Cars"])
    W_ = ["W32_Wood"]; do("Tumbleweed", tumbleweed, "a tumbleweed, 70 cm, twigs", W_, reach=.3, extra_views=((30, 10, (0, 0, .35), 1.4, 45),)); do("DeadTree_A", lambda: dead_tree(4, 6.6, (.75, .21, 6, 2.3)), "a dead tree, 6 to 7 m", W_, fig=(1.2, 1.2, 0), foot=.6, extra_views=((60, 12, (0, 0, .9), 3.5, 45),)); do("DeadTree_B", lambda: dead_tree(11, 5.2, (-1.3, .25, 5, 2.0)), "a dead tree, leaning, 5 m", W_, fig=(1.2, 1.2, 0), foot=.7, extra_views=((60, 12, (0, 0, .9), 3.5, 45),))


if __name__ == "__main__":
    for make in (cars, road_things, junk): make()
