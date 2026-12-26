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


if __name__ == "__main__":
    for make in (cars,): make()