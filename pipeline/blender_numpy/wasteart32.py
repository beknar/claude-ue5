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


# ================================================================================================ houses, the kiosk, the petrol station
PLAST, CLAP, SHING, LINO, WALLP, BOARDS, BRICK, TIMB, CEM, PDOOR = "plaster", "clapboard", "shingles", "lino", "wallpaper", "boards", "brick", "timber", "cement", "paint_door"
SOLE = -.18


def ragged(lo, hi, z0, z1, seed, step=.28):
    """a broken wall's top from lo (z0) to hi (z1): courses fallen out in steps"""
    rng = random.Random(seed); n = max(2, int(abs(hi - lo) / step)); o = []
    for k in range(n + 1): u = k / n; o.append((lo + (hi - lo) * u, z0 + (z1 - z0) * u + (rng.uniform(-.13, .13) if 0 < k < n else 0)))
    return o


def wall(ax, at, lo, hi, top, out, inn, inward, t=.25, wins=(), doors=(), edge=BRICK, step=.42):
    """a wall across ax ("x": it stands at x = at and runs along y), its top a height or a line of (along, z) from lo to hi; wins: (a0, a1, z0, z1)
    or a polygon; doors: (a0, a1, z); inward: +1 or -1, the side the room is on"""
    T = [(lo, top), (hi, top)] if not isinstance(top, (list, tuple)) else list(top); P_ = [(lo, SOLE)]
    for a0, a1, z in sorted(doors): P_ += [(a0, SOLE), (a0, z), (a1, z), (a1, SOLE)]
    P_ += [(hi, SOLE)] + T[::-1]; H = [[(w[0], w[2]), (w[1], w[2]), (w[1], w[3]), (w[0], w[3])] if not isinstance(w[0], tuple) else list(w) for w in wins]; o = (front if ax == "x" else side)(P_, at, t, out, holes=H, dent=.006, step=step); A = V((1, 0, 0)) if ax == "x" else V((0, 1, 0))
    retile(o, inn, lambda c, n: n.dot(A) * inward > .7); retile(o, edge, lambda c, n: abs(n.dot(A)) < .5); me = o.data; k = [m.name for m in me.materials].index("P32_" + edge); tl = K.tile_m(edge); uv = me.uv_layers.active.data; B = V((A.y, A.x, 0))
    for p in me.polygons:                                                       # (its broken edges and the sides of its holes: courses across the wall)
        if p.material_index == k:
            for li in p.loop_indices: c = me.vertices[me.loops[li].vertex_index].co; uv[li].uv = (c.dot(A) / tl, (c.z if abs(p.normal.z) < .75 else c.dot(B)) / tl)
    return o


def frame(ax, at, w, t=.25, r=.055, mat=TIMB, bars=1, glass=2, seed=1, sill=True, proud=.03):
    """a window's frame in its hole, its bars, what is left of its glass"""
    a0, a1, z0, z1 = w; to = (lambda a, z, d=0: (at + d, a, z)) if ax == "x" else (lambda a, z, d=0: (a, at + d, z)); d = t + 2 * proud; o = []; rng = random.Random(seed)
    def b(p, q, w_, h_): return beam(to(*p), to(*q), w_, h_, mat)
    o += [b((a0 - .04, z0 + r / 2 - .01), (a1 + .04, z0 + r / 2 - .01), d + (.06 if sill else 0), r), b((a0, z1 - r / 2 + .01), (a1, z1 - r / 2 + .01), d, r)]
    for a in (a0 + r / 2 - .01, a1 - r / 2 + .01): o.append(K.box((d - .01, r, z1 - z0 - 2 * r + .02) if ax == "x" else (r, d - .01, z1 - z0 - 2 * r + .02), to(a, z0 + r - .01), mat))
    n = bars + 1
    for k in range(1, n):
        a = a0 + (a1 - a0) * k / n; h = (z1 - z0 - 2 * r) * (1 if rng.random() < .65 else .45); o.append(K.box((.035, .035, h) if ax == "x" else (.035, .035, h), to(a, z0 + r), mat))
    if glass:
        for k in range(n): x0, x1 = a0 + (a1 - a0) * k / n + .03, a0 + (a1 - a0) * (k + 1) / n - .03; o += shards([to(x0, z0 + r), to(x1, z0 + r), to(x1, z1 - r), to(x0, z1 - r)], .006, rng, min(glass, rng.randint(0, 3)), .34)
    return o


def casing(ax, at, a0, a1, z, t=.25, mat=TIMB, w=.09):
    """a doorway's boards on both faces of the wall, outside the clear way"""
    o = []
    for m in (1, -1):
        d = at + m * (t / 2 + .012); to = (lambda a, z_: (d, a, z_)) if ax == "x" else (lambda a, z_: (a, d, z_)); sz = (.024, w) if ax == "x" else (w, .024)
        o += [K.box((*sz, z - .005), to(a, 0), mat) for a in (a0 - w / 2 - .004, a1 + w / 2 + .004)] + [beam(to(a0 - w, z + w / 2 - .005), to(a1 + w, z + w / 2 - .005), .024, w, mat)]
    return o


def rubble(places, seed, mats=(BRICK, PLAST, BOARDS), r=(.05, .16)):
    rng = random.Random(seed); o = []
    for x, y, sx, sy, n in places:
        for k in range(n):
            px, py = x + rng.gauss(0, .5) * sx, y + rng.gauss(0, .5) * sy; m = rng.choice(mats); q = rng.uniform(*r)
            o.append(grain(K.box((q * 7, .13, .03), (px, py, .03), m, rot=(rng.uniform(-.1, .1), rng.uniform(-.10, .10), rng.uniform(0, 3)))) if m == BOARDS else chunk(q, m, (px, py, .02 + q * .35), rng.randint(0, 9999)))
    return o


def slope(X, zE, pitch, m, outline, mat, t=.05, holes=(), under=BOARDS, over=.35):
    """half a pitched roof (m: +1 the front): outline in (y, s), s up the slope from the eave"""
    c, sn = math.cos(pitch), math.sin(pitch); f = lambda y, s_: (m * (X / 2 + over - s_ * c), y, zE + (s_ - over / c) * sn + .10); o = pane([f(*p) for p in outline], t, mat, holes=[[f(*p) for p in h] for h in holes], dent=.012, step=.5); U = V((m * sn, 0, c)); retile(o, under, lambda c_, n: n.dot(U) < -.6); retile(o, TIMB, lambda c_, n: abs(n.dot(U)) < .5); return o


def bed_iron(M): return put([bar(a, b, .035, .035, "bolt_rust") for a, b in (((-1, -.45, .32), (1, -.45, .32)), ((-1, .45, .32), (1, .45, .32)), ((-1, -.45, .32), (-1, .45, .32)), ((1, -.45, .32), (1, .45, .32)))], M)


def house_a(X=7.0, Y=8.0, H=2.62):
    """clapboard, a pitched roof, its right half gone to the rafters"""
    t = .25; pitch = math.atan2(1.55, X / 2); xf, yr = X / 2 - t / 2, Y / 2 - t / 2; dr = (-.63, .63, 2.32); w1, w2 = (-3.05, -1.55, .95, 2.05), (1.55, 3.05, .95, 2.05); K.box((X - .02, Y - .02, .20), (0, 0, SOLE), LINO)
    wall("x", xf, -Y / 2, Y / 2, [(-4, H), (2.0, H)] + ragged(2.0, 4.0, H, H - .35, 1)[1:], CLAP, WALLP, -1, wins=(w1, w2), doors=(dr,), edge=TIMB); frame("x", xf, w1, glass=2, seed=2); frame("x", xf, w2, glass=1, seed=3); casing("x", xf, *dr)
    w3, w4 = (-2.9, -1.7, 1.10, 2.0), (1.2, 2.7, .95, 2.05); wall("x", -xf, -Y / 2, Y / 2, [(-4, H), (1.1, H)] + ragged(1.1, 4.0, H, 1.35, 5)[1:], CLAP, WALLP, 1, wins=(w3, [(1.25, .95), (2.7, .95), (2.7, 1.45), (2.1, 1.62), (1.25, 1.75)]), edge=TIMB); frame("x", -xf, w3, glass=2, seed=5)
    # ---- the gable ends: the left whole, the right burst
    g = lambda x: H + .02 + (X / 2 - abs(x)) * math.tan(pitch) * .985; x1 = X / 2 - t; w5 = (-.75, .75, .95, 2.05); wall("y", -yr, -x1, x1, [(-x1, g(x1)), (0, g(0)), (x1, g(x1))], CLAP, WALLP, 1, wins=(w5,), edge=TIMB); frame("y", -yr, w5, glass=2, seed=7); wall("y", yr, -x1, x1, [(-x1, 1.32), (-2.6, 1.05), (-2.2, 1.45), (-1.7, 1.38), (-1.45, 2.35), (-.9, 2.75), (-.55, 3.3), (.1, 3.55), (.4, 3.35), (.95, 3.12), (1.5, 3.02), (2.2, 2.85), (2.6, 2.5), (x1, 2.30)], CLAP, WALLP, -1, edge=TIMB)
    # ---- a wall inside, with its way through; the studs of a bare stretch
    wall("y", .95, -x1, .95, [(-x1, 2.55), (-1.6, 2.58), (-.4, 2.45), (.1, 2.05), (.6, 2.10), (.95, 1.75)], WALLP, WALLP, 1, t=.14, doors=((-1.65, -.35, 2.15),), edge=TIMB); casing("y", .95, -1.65, -.35, 2.15, .14); [K.box((.07, .11, 2.5 - .3 * k), (1.35 + .45 * k, .95, 0), TIMB) for k in range(2)]
    # ---- the roof
    c = math.cos(pitch); S = (X / 2 + .35) / c; top = S - .02; edge_ = ragged(0, top, .55, 1.15, 11, .45); e1 = [(z, a) for a, z in edge_]; edge2 = ragged(0, top, -.35, .75, 12, .45); e2 = [(z, a) for a, z in edge2]
    slope(X, H, pitch, 1, [(-4.35, 0)] + e1 + [(-4.35, top)], SHING, holes=[[(-1.6, 1.3), (-1.1, 1.15), (-.75, 1.6), (-.95, 2.15), (-1.45, 2.05)]]); slope(X, H, pitch, -1, [(-4.35, 0)] + e2 + [(-4.35, top)], SHING, holes=[[(-3.2, 1.9), (-2.5, 1.7), (-2.2, 2.3), (-2.7, 2.7), (-3.1, 2.5)]])
    beam((0, -4.3, g(0) + .02), (0, 2.9, g(0) - .02), .06, .20, TIMB); rng = random.Random(9)
    for k in range(13):
        y = -4.0 + .66 * k
        for m in (1, -1):
            f = 1.0 if y < 1.0 else rng.choice((1.0, .55, .35, 0 if m < 0 else 1.0))
            if y > 3.4 and m < 0 or f == 0: continue
            a = V((m * (X / 2 + .25), y, g(X / 2 + .25) - .05)); b = V((m * .04, y, g(0) - .03)); (a, b) = (a, a.lerp(b, f)) if y < 2.9 or m > 0 else (a, a.lerp(b, .3)); beam(a, b, .045, .13, TIMB)
    for k in range(4): y = -3.4 + 1.32 * k; beam((-xf, y, H - .078), (xf, y, H - .078), .045, .12, TIMB)
    # ---- down inside, by the walls
    beam((-2.9, 3.70, .06), (.2, 3.55, .10), .045, .13, TIMB); beam((-3.0, 3.45, .05), (-1.2, 3.72, .16), .13, .045, TIMB); pt = slope(X, H, pitch, 1, [(-.5, 0), (.4, -.05), (.6, .7), (.25, 1.0), (-.6, .8)], SHING); place(pt, T4((-2.55, 3.20, .10)) @ Rz(1.2) @ Ry(rad(8)) @ Ry(pitch) @ T4((-(X / 2), 0, -H - .1))); rubble([(-2.9, 3.3, .5, .6, 9), (3.0, 3.4, .35, .5, 5), (-3.1, -.2, .2, 1.2, 4)], 3)
    K.box((.62, 1.70, .86), (-2.93, -2.75, .02), PDOOR); K.box((.66, 1.74, .04), (-2.93, -2.75, .88), CEM, bevel=.01); K.box((.40, .02, .60), (-2.60, -3.10, .12), PDOOR, rot=(0, 0, .5)); K.box((.62, .62, .88), (-2.93, -1.50, .02), IRON, bevel=.02); [drum((-2.93 + a * .15, -1.50 + b * .15, .895), (-2.93 + a * .15, -1.50 + b * .15, .915), .09, RUST, 10) for a in (1, -1) for b in (1, -1)]
    d = K.box((.04, .84, 2.0), (0, 0, 0), PDOOR, bevel=.004); place(d, T4((3.02, -1.12, .04)) @ Rz(rad(7)) @ Ry(rad(-7)))         # (the door off its hinges, against the wall)
    return None


def house_b(X=7.0, Y=8.0):
    """plastered brick under one slope of iron, a corner of it fallen down"""
    def wall(*a, **k): return globals()["wall"](*a, step=.75, **k)
    t = .25; xf, yr = X / 2 - t / 2, Y / 2 - t / 2; hx = lambda x: 2.75 + (x + X / 2) / X * .55; HF, HB = hx(X / 2), hx(-X / 2); dr = (.67, 1.93, 2.32); w1 = (-2.6, -1.0, .90, 2.10); K.box((X - .02, Y - .02, .20), (0, 0, SOLE), CEM); x1 = X / 2 - t
    wall("x", xf, -Y / 2, Y / 2, [(-4, HF), (2.5, HF)] + ragged(2.5, 4.0, HF, 1.75, 21)[1:], PLAST, PLAST, -1, wins=(w1,), doors=(dr,)); frame("x", xf, w1, bars=2, glass=2, seed=12); beam((xf, .45, 2.37), (xf, 2.15, 2.37), t + .05, .15, TIMB)
    wall("x", -xf, -Y / 2, Y / 2, [(-4, .75)] + ragged(-3.95, -1.4, .75, HB - .05, 22) + [(4, HB)], PLAST, PLAST, 1, wins=((1.3, 2.4, 1.15, 2.05),)); frame("x", -xf, (1.3, 2.4, 1.15, 2.05), bars=1, glass=1, seed=13)
    w3 = (-.2, 1.1, .95, 2.05); wall("y", -yr, -x1, x1, [(-x1, .70)] + ragged(-x1 + .05, -.5, .70, 1.9, 23)[:-1] + ragged(-.5, 1.2, 2.45, hx(1.2), 24) + [(x1, hx(x1))], PLAST, PLAST, 1, wins=(w3,)); frame("y", -yr, w3, bars=1, glass=2, seed=14)
    w4 = (-1.6, -.2, .95, 2.05); wall("y", yr, -x1, x1, [(-x1, hx(-x1)), (1.4, hx(1.4))] + ragged(1.4, x1, hx(1.4), 1.80, 25)[1:], PLAST, PLAST, -1, wins=(w4,)); frame("y", yr, w4, bars=1, glass=1, seed=15)
    # ---- brick showing where the plaster has come off: a skin of it, let into the wall
    for ax, at, P_ in (("x", X / 2 + .004, [(2.15, .0), (3.6, -.05), (3.75, 1.2), (3.2, 1.75), (2.75, 1.25), (2.5, .7)]), ("x", X / 2 + .004, [(-3.6, 2.2), (-3.0, 2.05), (-2.85, 2.55), (-3.3, 3.0), (-3.75, 2.8)]), ("y", Y / 2 + .004, [(-3.0, .0), (-1.9, .0), (-2.1, .6), (-2.6, .95), (-3.1, .7)]), ("y", -Y / 2 - .004, [(1.6, .05), (2.9, .0), (3.1, .9), (2.4, 1.5), (1.9, .9)])): (front if ax == "x" else side)(P_, at, .012, BRICK, dent=.002, step=.5)
    # ---- the iron over it, on its purlins; two sheets slid down into the fallen corner
    for k, x in enumerate((3.1, 1.6, .1, -1.4, -2.9)): y0 = (-3.9, -3.9, -2.2, -1.2, -.7)[k]; y1 = (2.6, 3.95, 4.15, 4.15, 4.15)[k]; beam((x, y0, hx(x) + .05), (x, y1, hx(x) + .05), .07, .12, TIMB)
    a = math.atan2(.55, X); L_ = 7.55; rng = random.Random(5)
    for k in range(9):
        y = -3.72 + .93 * k; lo_, hi_ = 0.0, L_
        if y < -1.8: lo_ = (4.6, 3.9, 3.0)[k]                                  # (its back part gone)
        if k == 8: hi_ = 5.4
        if k == 5: continue                                                   # (a whole sheet gone: the sky)
        q = corr(.96, hi_ - lo_, waves=6, nv=3, rag=.25 if k < 3 or k == 8 else .06, seed=k + 3); place(q, T4((-3.75 + lo_ * math.cos(a), y, hx(-3.75 + lo_ * math.cos(a)) + .135 + .038 * (k % 2))) @ Rz(rng.uniform(-.008, .008)) @ Ry(PI / 2 - a) @ Rz(PI)) if hi_ - lo_ > .3 else None
    for M in (T4((-3.05, -3.35, .06)) @ Rz(rad(70)) @ Ry(rad(30)), T4((-3.3, -2.3, .05)) @ Rz(rad(8)) @ Ry(rad(14))): place(corr(.92, 1.9, waves=7, nv=3, bend_=.08, rag=.2, seed=31), M)
    beam((-3.1, -3.6, .06), (-.8, -3.62, .30), .07, .12, TIMB); rubble([(-3.0, -3.0, .55, .7, 14), (3.1, 3.5, .25, .3, 5), (-4.0, -3.6, .5, .8, 9)], 6, (BRICK, BRICK, PLAST))
    # ---- a hearth, a table, shelves: by the walls
    K.box((.55, 1.5, 1.15), (-2.95, 3.0, .02), BRICK); K.box((.62, 1.7, .10), (-2.95, 3.0, 1.17), TIMB, bevel=.01); K.box((.30, 1.0, 1.9), (-3.08, 3.0, 1.27), BRICK); K.box((.02, .70, .62), (-2.672, 3.0, .10), "coal"); tb = [K.box((.75, 1.35, .045), (0, 0, .74), TIMB, bevel=.006)] + [K.box((.06, .06, .74), (a_ * .31, b_ * .60, 0), TIMB) for a_, b_ in ((1, 1), (1, -1), (-1, 1))]; put(tb, T4((2.85, -2.9, .03)) @ Ry(rad(-3)) @ Rx(rad(5)))
    [grain(K.box((1.5, .22, .03), (-.4, 3.63, z), TIMB, rot=(0, r_, 0))) for z, r_ in ((1.15, 0), (1.55, .14))]
    return None


def kiosk(X=5.0, Y=6.0, H=3.0):
    t = .25; xf, yr = X / 2 - t / 2, Y / 2 - t / 2; x1 = X / 2 - t; dr = (1.02, 2.28, 2.32); w1 = (-2.45, .55, .85, 2.20); K.box((X - .02, Y - .02, .20), (0, 0, SOLE), LINO)
    wall("x", xf, -3, 3, H, PLAST, PLAST, -1, wins=(w1,), doors=(dr,), edge=CEM); frame("x", xf, w1, bars=2, glass=3, seed=33, mat=PDOOR); casing("x", xf, *dr, mat=PDOOR); w2 = (-1.3, .9, 1.0, 2.1); wall("y", -yr, -x1, x1, H, PLAST, PLAST, 1, wins=(w2,), edge=CEM); frame("y", -yr, w2, bars=1, glass=2, seed=35, mat=PDOOR)
    w3 = (.2, 1.6, 1.0, 2.1); wall("y", yr, -x1, x1, [(-x1, 2.35)] + ragged(-x1 + .05, -.7, 2.30, 2.72, 41) + [(-.6, H), (x1, H)], PLAST, PLAST, -1, wins=(w3,), edge=CEM); frame("y", yr, w3, bars=1, glass=1, seed=36, mat=PDOOR); wall("x", -xf, -3, 3, [(-3, H), (.9, H)] + ragged(.9, 3, H - .15, 2.30, 42), PLAST, PLAST, 1, edge=CEM)
    # ---- a band of paint round the front and its foot, its roof with the back corner fallen in
    beam((X / 2 + .012, -3.0, .30), (X / 2 + .012, .90, .30), .024, .55, PDOOR); beam((X / 2 + .012, 2.40, .30), (X / 2 + .012, 3.0, .30), .024, .55, PDOOR)
    o = flat([(-2.72, -3.22), (2.95, -3.22), (2.95, 3.22), (-.35, 3.22), (-.55, 2.7), (-.2, 2.2), (-.65, 1.7), (-1.05, 1.75), (-1.3, 1.1), (-1.9, 1.25), (-2.2, .7), (-2.72, .85)], H + .09, .16, CEM, dent=.006, step=.5); retile(o, PLAST, lambda c, n: n.z < -.7)
    for P_ in ([(2.86, -3.13), (2.86, 3.13)], [(2.80, -3.13), (-2.66, -3.13)], [(2.80, 3.13), (-.25, 3.13)]): beam((*P_[0], H + .27), (*P_[1], H + .27), .16, .22, CEM)
    for k, x in enumerate((-2.2, -1.4, -.6)): beam((x, .3 + .2 * k, H - .06), (x, 2.8 if k else 1.7, H - .06 - (0 if k else .25)), .08, .12, TIMB)
    sl = flat([(-.7, -.6), (.55, -.75), (.75, .3), (.1, .7), (-.65, .55)], 0, .14, CEM, dent=.006, step=.5); place(sl, T4((-1.72, 2.05, .62)) @ Rx(rad(52)) @ Rz(.15)); rubble([(-1.75, 2.25, .7, .55, 14), (-2.95, 2.4, .3, .8, 6)], 8, (CEM, PLAST, BRICK))
    # ---- on its roof and walls: a cooler's box, a vent, a downpipe, a meter
    K.box((.85, 1.0, .62), (.9, -1.6, H + .22), "galv" if 0 else PWHI, bevel=.02); [bar((1.333, -2.0 + .1 * k, H + .30), (1.333, -2.0 + .1 * k, H + .74), .02, .03, IRON) for k in range(9)]; K.box((.95, 1.1, .06), (.9, -1.6, H + .165), RUST); lathe([(0, 0), (.09, 0), (.09, .5), (.17, .54), (.17, .60), (0, .68)], (-.9, -2.2, H + .16), RUST, 12); pipe([(-1.9, 3.30, H + .12), (-1.9, 3.12, H - .25), (-1.9, 3.06, H - .5), (-1.9, 3.06, .25), (-1.9, 3.16, .10)][:0] + [(1.9, 3.27, H + .02), (1.9, 3.08, H - .35), (1.9, 3.07, .30), (1.9, 3.22, .12)], .045, PDOOR, 8); K.box((.42, .14, .55), (-.6, 3.06, 1.15), STEEL, bevel=.01); pipe([(-.6, 3.05, 1.70), (-.6, 3.05, 2.5)], .02, IRON, 6)
    # ---- its name over the front
    f = front([(-2.0, 0), (2.0, 0), (2.0, 1.0), (-2.0, 1.0)], 0, .02, "kiosk_sign", dent=.003, step=.5); picture(f, (0, 1, 0), (0, 0, 1), (-2, 0), (2, 1)); fr = [K.box((.05, 4.06, 1.06), (-.045, 0, -.03), PDOOR)] + [bar((-.10, y, .15), (-.55, y, -.02), .05, .05, TIMB) for y in (-1.7, 1.7)]; put([f] + fr, T4((3.04, -.2, H + .22)) @ Rx(rad(-2.2)))
    return None


def shelf(M, n=4, w=1.6, stock=1.0, seed=1):
    rng = random.Random(seed); o = [K.box((.42, .03, 1.75), (0, m * w / 2, 0), RUST) for m in (1, -1)] + [K.box((.012, w - .03, 1.7), (-.19, 0, .03), PCRE)]
    for k in range(n):
        z = .10 + .44 * k; o.append(K.box((.40, w - .03, .025), (.01, 0, z), PCRE)); y = -w / 2 + .12
        while y < w / 2 - .14:
            if rng.random() < .55 * stock:
                m = rng.choice([PRED, PBLU, PYEL, RUST, STEEL, POLI]); x = rng.uniform(-.05, .10)
                o.append(lathe([(0, 0), (.040, 0), (.040, .115), (0, .115)], (x, y, z + .026), m, 8) if rng.random() < .7 else K.box((.10, .12, .19), (x, y, z + .026), m, rot=(0, 0, rng.uniform(-.4, .4))))
            y += rng.uniform(.11, .26)
    return put(o, M)


def kiosk_inside():
    # ---- the counter by the window, its till; shelves along the left and back walls, one fallen; a cooler
    put([K.box((.55, 2.3, .92), (0, 0, .02), PCRE), K.box((.66, 2.42, .05), (0, 0, .94), VINYL, bevel=.01), K.box((.03, 2.1, .10), (-.29, 0, .75), PBLU), K.box((.38, .40, .16), (.02, -.55, .99), IRON, bevel=.03), K.box((.22, .36, .20), (-.04, -.55, 1.14), IRON, rot=(0, -.5, 0), bevel=.02), K.box((.34, .32, .07), (.35, -.55, .99), STEEL, rot=(0, .1, .1))], T4((1.15, -1.45, 0)) @ Rz(0))
    shelf(T4((-1.0, -2.50, .02)) @ Rz(PI / 2), 4, 2.2, 1.0, 3); shelf(T4((-2.0, -.90, .02)), 4, 1.6, .7, 5); shelf(T4((-.15, 2.42, .22)) @ Rz(rad(-88)) @ Ry(rad(-9)) @ T4((0, 0, -.2)), 4, 1.2, .3, 8)
    put([K.box((.62, .72, 1.85), (0, 0, 0), PWHI, bevel=.02), K.box((.03, .60, 1.50), (.312, 0, .22), IRON), K.box((.05, .05, 1.6), (.33, .31, .18), PWHI), K.box((.05, .05, 1.6), (.33, -.31, .18), PWHI), K.box((.05, .72, .26), (.32, 0, 1.58), PRED)] + shards([(.345, -.28, .25), (.345, .28, .25), (.345, .28, 1.55), (.345, -.28, 1.55)], .006, random.Random(4), 3), T4((-2.0, .42, .02)))
    rng = random.Random(6)
    for k in range(16): x, y = rng.uniform(-1.4, 1.9), rng.uniform(-1.9, 1.9); q = lathe([(0, 0), (.040, 0), (.040, .115), (0, .115)], (0, 0, 0), rng.choice([PRED, PBLU, PYEL, STEEL, RUST]), 8); place(q, T4((x, y, .062)) @ Rz(rng.uniform(0, 6)) @ Ry(PI / 2))
    return dict(origin="the kiosk's own: laid at the same place", counter_cm=ue((.35, -1.45, 0)), clerk_way=[1, 0, 0])


def petrol_station():
    # ---- four posts on two islands, the canopy over them: its frame, its belly of sheets, its fascia; one corner torn down
    H = 4.3; tilt = lambda x, y: -1.05 * smooth01((x - .8) / 3.4) * smooth01((y - 2.2) / 4.0) - .06 * math.sin(y * .6)
    for m in (1, -1): K.box((1.25, 9.2, .20), (m * 2.1, 0, -.05), CONC, bevel=.03)
    for x in (2.1, -2.1):
        for y in (3.3, -3.3): h = H + tilt(x, y); K.box((.42, .42, .70), (x, y, .15), CONC, bevel=.03); K.box((.20, .20, h - .30), (x, y, .30), PCRE if (x, y) != (2.1, 3.3) else RUST); K.box((.34, .34, .03), (x, y, .855), IRON); [K.box((.09, .012, .5), (x + m * .14, y, h - .52), IRON) for m in (1, -1)]
    def rail(a, b, w, h, mat, n=8, dz=0): P_ = [V(a).lerp(V(b), k / n) for k in range(n + 1)]; P_ = [V((p.x, p.y, H + dz + tilt(p.x, p.y))) for p in P_]; return [bar(p, q, w, h, mat) for p, q in zip(P_, P_[1:])]
    [rail((x, -5.9, 0), (x, 5.9, 0), .14, .22, RUST, dz=.12) for x in (2.1, -2.1)]; [rail((-3.9, y, 0), (3.9, y, 0), .08, .14, RUST, 6, dz=.31) for y in (-5.4, -3.6, -1.8, 0, 1.8, 3.6, 5.4)]
    rng = random.Random(3)
    for k in range(12):                                                        # (the belly's sheets, some gone, one hanging)
        y = -5.42 + .985 * k
        if k in (4, 9): continue
        hang_ = k == 7; G = [[V((-3.85 + 7.7 * i / 10, y + .97 * j / 2 - .48, H - .015 + tilt(-3.85 + 7.7 * i / 10, y) - (.9 * smooth01((i - 5) / 5) if hang_ else 0) - .008 * (k % 2))) for j in range(3)] for i in range(11)]; shell(G, .010, PCRE, .006)
    G = lambda j0, j1: [[V((-3.95 + 7.9 * i / 12, y, H + .40 + .016 * (jn % 2) + tilt(-3.95 + 7.9 * i / 12, y))) for jn, y in enumerate(np.linspace(j0, j1, 25))] for i in range(13)]; shell(G(-5.95, 1.2), .008, CORR); shell(G(2.1, 5.7), .008, CORR)
    def fascia(a, b, n, gone=()):
        a, b = V(a), V(b); d = (b - a) / n; out_ = d.cross(V((0, 0, 1))).normalized()
        for k in range(n):
            if k in gone: continue
            p, q = a + d * k, a + d * (k + 1); q = p.lerp(q, .992); z0, z1 = H + tilt(p.x, p.y), H + tilt(q.x, q.y); sag_ = rng.uniform(-.03, .03)
            for lo_, hi_, m, e in ((-.16, .30, PRED, 0), (.30, .62, PCRE, .0)): quad((p.x, p.y, z0 + lo_ + sag_), (q.x, q.y, z1 + lo_ - sag_), (q.x, q.y, z1 + hi_ - .004 - sag_), (p.x, p.y, z0 + hi_ - .004 + sag_), .035, m, .0, .012, .5)
    fascia((4, -6, 0), (4, 6, 0), 6, (5,)); fascia((-4, 6, 0), (-4, -6, 0), 6, (2,)); fascia((-4, -6, 0), (4, -6, 0), 4); fascia((4, 6, 0), (-4, 6, 0), 4, (0,)); quad((4.1, 4.3, .02), (4.9, 5.9, .02), (4.75, 6.05, .72), (3.95, 4.5, .74), .035, PRED, .0, .02, .4)
    for m in (1, -1): [K.box((.22, 1.25, .07), (m * 2.1 + .0, y, H - .10 + tilt(m * 2.1, y)), IRON) for y in (-1.6, 1.4)]
    pipe([(3.9, 5.2, H - .8 + 0), (3.95, 5.3, H - 1.6), (3.8, 5.25, H - 2.2)], .012, RUBBER, 5)
    return dict(pumps_cm=[ue((m * 2.1, y, .15)) for m in (1, -1) for y in (1.3, -1.3)], clear_under_cm=300)


def pump_a():
    """an old round-shouldered pump"""
    sh = [(-.36, .10), (.36, .10), (.36, 1.38), (.33, 1.50), (.25, 1.58), (.12, 1.62), (-.12, 1.62), (-.25, 1.58), (-.33, 1.50), (-.36, 1.38)]; K.prism(sh, .44, (0, 0, 0), PRED); K.box((.50, .78, .11), (0, 0, 0), IRON, bevel=.015); K.prism([(-.27, 1.12), (.27, 1.12), (.27, 1.38), (.18, 1.48), (-.18, 1.48), (-.27, 1.38)], .02, (.224, 0, 0), PCRE)
    [bar((.240, -.20 + .1 * k, 1.20), (.240, -.17 + .1 * k, 1.20), .012, .10, IRON) for k in range(5)]; K.prism([(-.27, .22), (.27, .22), (.27, 1.02), (-.27, 1.02)], .02, (.224, 0, 0), PRED); [bar((.238, -.22, z), (.238, .22, z), .012, .018, IRON) for z in (.30, .36, .42)]; lathe([(0, -.03), (.10, -.03), (.10, .035), (.13, .06), (.17, .14), (.17, .22), (.12, .29), (.05, .32), (0, .32)], (0, 0, 1.60), PWHI, 16); drum((.21, 0, .72), (.25, 0, .72), .035, STEEL, 10)
    K.box((.10, .07, .22), (0, .385, .95), IRON, bevel=.01); pipe([(-.05, .37, 1.35), (-.03, .52, 1.32), (.02, .60, .95), (.10, .58, .40), (.20, .55, .10), (.45, .60, .025), (.62, .35, .025), (.55, .05, .025), (.72, -.18, .030)], .020, RUBBER, 7); pipe([(.72, -.18, .035), (.80, -.27, .045), (.93, -.33, .035)], .018, STEEL, 7); K.box((.16, .05, .06), (.76, -.23, .012), RUST, rot=(0, 0, -.8), bevel=.01); return None


def pump_b():
    """a square one, its face torn off, its door hanging"""
    b = K.box((.52, .86, 1.72), (0, 0, .10), PCRE); K.cut(b, block(.12, .6, -.34, .34, 1.14, 1.62), block(-.05, .6, -.36, .36, .22, .94)); retile(b, IRON, lambda c, n: c.x < .255 and c.x > -.2 and abs(c.y) < .37 and .2 < c.z < 1.64 and not abs(c.y) > .42); K.box((.58, .92, .11), (0, 0, 0), CONC if 0 else IRON, bevel=.012); K.box((.54, .88, .20), (0, 0, 1.82), PBLU, bevel=.012)
    front([(-.31, 1.18), (.31, 1.18), (.31, 1.58), (-.31, 1.58)], .15, .02, IRON, dent=.003, holes=[[(-.24, 1.40), (.02, 1.40), (.02, 1.52), (-.24, 1.52)]]); [K.box((.02, .05, .08), (.165, -.20 + .085 * k, 1.42), PWHI) for k in range(3)]; pipe([(.1, .1, .3), (.12, .12, .6), (.05, -.1, .8), (.1, -.2, .9)], .025, STEEL, 6); drum((.02, -.12, .28), (.02, .16, .28), .11, RUST, 12); drum((0, .22, .5), (.14, .22, .5), .05, STEEL, 8)
    d = quad((0, 0, 0), (0, .70, 0), (0, .70, .70), (0, 0, .70), .02, PBLU, .01, .01, .3); place(d, T4((.275, -.36, .22)) @ Rz(rad(-62)) @ Rx(rad(-4))); K.box((.10, .08, .24), (0, -.47, 1.0), IRON, bevel=.01); pipe([(-.06, -.44, 1.60), (-.04, -.62, 1.55), (0, -.68, 1.1), (.02, -.64, .5), (.1, -.62, .32)], .020, RUBBER, 7); return None


def walk(slots, make, door, rect, **k):
    """how much of a building's floor a body gets to, measured on the piece as it stands"""
    P.start(slots, .8); make(); return P.reach(P.joined("walk"), door, rect, **k)


def bunker():
    # ---- the concrete head, its round way; the bank it is sunk in, held back by two wings
    h = K.box((1.6, 5.0, 3.1), (-.8, 0, -.2), CONC); dent(h, .0, 1); K.cut(h, rodc((-3, 0, 1.28), (1, 0, 1.28), 1.16, 36)); K.box((1.9, 5.3, .26), (-.72, 0, 2.90), CONC, bevel=.04)
    for m in (1, -1): w = K.prism([(0, -.2), (2.1, -.2), (2.1, .55), (1.7, .75), (0, 2.75)], .30, (0, 0, 0), CONC, axis="X"); place(w, T4((0.0, m * 2.35, 0)) @ Rz(-PI / 2) @ Matrix.Diagonal((1, 1, 1, 1)) if m else 1)
    top = lambda x, y: 3.02 * smooth01(1 - max(0, math.hypot(max(0, abs(y) - 2.2) / 3.6, max(0, -x - 2.3) / 3.2, max(0, x + .1) / 2.5))) * (1 + .05 * noise.noise(V((x, y, 2)))) + .16 * noise.noise(V((x * .9, y * .9, 5))) + .05 * noise.noise(V((x * 3, y * 3, 1)))
    G = [[V((-5.6 + 8.0 * i / 26, -6 + 12 * j / 34, max(-.12, top(-5.6 + 8.0 * i / 26, -6 + 12 * j / 34) - .10))) for j in range(35)] for i in range(27)]; bm = bmesh.new(); A = [[bm.verts.new(p) for p in r] for r in G]; B = [[bm.verts.new((p.x, p.y, -.5)) for p in r] for r in G]
    for i in range(26):
        for j in range(34): bm.faces.new([A[i][j], A[i + 1][j], A[i + 1][j + 1], A[i][j + 1]]); bm.faces.new([B[i][j + 1], B[i + 1][j + 1], B[i + 1][j], B[i][j]])
    for i in range(26): bm.faces.new([A[i][0], B[i][0], B[i + 1][0], A[i + 1][0]]); bm.faces.new([A[i][34], A[i + 1][34], B[i + 1][34], B[i][34]])
    for j in range(34): bm.faces.new([A[0][j], A[0][j + 1], B[0][j + 1], B[0][j]]); bm.faces.new([A[26][j], B[26][j], B[26][j + 1], A[26][j + 1]])
    e = K.uv_box(K.link(bm, "bank", DIRT, True), DIRT); K.cut(e, block(-1.45, 9, -2.32, 2.32, -.6, 2.95), rodc((-2.4, 0, 1.28), (0, 0, 1.28), 1.21, 24)); K.box((3.0, 4.3, .16), (.75 + .0, 0, -.14), CONC)
    # ---- the way in: a steel throat, black behind it
    th = lathe([(1.165, -.02), (1.165, .10), (1.10, .10), (1.10, -1.9), (0, -1.9), (0, -2.0), (1.155, -2.0), (1.155, -.02), (1.165, -.02)], (0, 0, 0), IRON, 36); retile(th, "coal", lambda c, n: c.z < -1.0); place(th, T4((0, 0, 1.28)) @ Ry(PI / 2)); K.box((1.3, 1.35, .10), (-.72, 0, .13), CHEQ)
    # ---- the door, ajar on its hinges
    d = [lathe([(0, 0), (1.02, 0), (1.14, .04), (1.14, .20), (1.08, .26), (.95, .26), (.92, .22), (0, .22)], (0, 0, 0), RUST, 36), lathe([(0, .22), (.26, .22), (.26, .32), (.20, .36), (0, .36)], (0, 0, 0), STEEL, 18)] + [bar((.24 * math.cos(a), .24 * math.sin(a), .25), (.94 * math.cos(a), .94 * math.sin(a), .25), .12, .09, IRON) for a in [PI / 4 + PI / 2 * k for k in range(4)]]; ring_ = [K.tube([(.34 * math.cos(a), .34 * math.sin(a), .46) for a in [2 * PI * k / 20 for k in range(21)]], .022, STEEL, 6)] + [bar((0, 0, .44), (.34 * math.cos(a), .34 * math.sin(a), .46), .03, .03, STEEL) for a in (.3, .3 + 2.094, .3 + 4.189)]; d += ring_ + flatten(P.bolts([((1.03 * math.cos(a), 1.03 * math.sin(a), .262), (0, 0, 1)) for a in [2 * PI * (k + .5) / 16 for k in range(16)]], .035, STEEL))
    d += [bar((0, y, .30), (1.36, y, .13), .16, .08, IRON) for y in (.42, -.42)]; put(d, T4((.16, 1.36, 1.28)) @ Rz(rad(58)) @ T4((0, -1.36, 0)) @ Ry(PI / 2) @ Rz(PI / 2)); [drum((.16, 1.36, 1.28 + z - .14), (.16, 1.36, 1.28 + z + .14), .07, STEEL, 12) for z in (.42, -.42)]; [K.box((.20, .22, .24), (.05, 1.42, 1.28 + z - .12), IRON) for z in (.42, -.42)]
    K.box((.03, .9, .30), (.0, -1.85, 2.2), HAZ); K.box((.10, .16, .24), (.05, -1.65, 1.35), PYEL, bevel=.01); pipe([(.03, -1.65, 1.58), (.03, -1.65, 2.05)], .018, IRON, 6); rubble([(1.2, -1.7, .7, .3, 7), (1.6, 1.8, .6, .2, 4)], 2, (CONC,), (.06, .15)); lathe([(0, 0), (.10, 0), (.10, .5), (.16, .52), (.20, .62), (.14, .70), (0, .72)], (-1.1, 1.5, 3.14), RUST, 12)
    return dict(way_cm=ue((.9, 0, 0)), way_in=[-1, 0, 0], opening_r_cm=110)


def buildings():
    H_ = ["W32_House", "W32_Cars"]; HA = ["W32_House", "W32_Scrap", "W32_Cars"]; K_ = ["W32_House", "W32_Signs", "W32_Cars"]; ask = lambda n: K.want("SM_W32_" + n) or K.want(n)
    for n, make, sl, y, what in (("House_Ruin_A", house_a, H_, 0.0, "a ruined clapboard house, 8 x 7 m, half its roof gone to the rafters"), ("House_Ruin_B", house_b, HA, 1.30, "a ruined house of plastered brick, 8 x 7 m, under iron sheets, a corner fallen")):
        if ask(n): r = walk(sl, make, (4.6, y), (-3.2, -3.7, 3.2, 3.7)); print("WALK32", n, r); do(n, make, what, sl, .8, reach=1.4, foot=5.3, fig=(4.5, y + .9, 0), door_cm=ue((3.5, y, 0)), doorway_cm=[120, 230], walk=r, extra_views=((8, 10, (0, y, 1.3), 10, 45), (0, 62, (0, 0, .6), 11, 45), (0, 6, (-2.6, 0, 1.2), 5.0, 20, False), (120, 8, (1.5, -2.5, 1.2), 4.6, 20, False)))
    if ask("Kiosk") or ask("KioskInside"):
        r = walk(K_, lambda: (kiosk(), kiosk_inside()), (3.4, 1.65), (-2.2, -2.7, 2.2, 2.7), wide=.9); print("WALK32 Kiosk", r); do("Kiosk", kiosk, "a petrol station's kiosk, 6 x 5 m, its back corner fallen in", K_, .8, reach=1.4, foot=3.9, fig=(3.2, 2.6, 0), door_cm=ue((2.5, 1.65, 0)), doorway_cm=[120, 230], walk_with_inside=r, extra_views=((10, 8, (0, 0, 1.6), 9, 45), (0, 60, (0, 0, .6), 9, 45), (205, 16, (0, 0, 1.6), 9, 45)))
        do("KioskInside", kiosk_inside, "the kiosk's counter, shelves and cooler", ["W32_Cars"], .8, reach=.8, fig=(1.9, .9, 0), extra_views=((35, 30, (0, -.6, .8), 6, 45),))
    do("PetrolStation", petrol_station, "a petrol station's canopy, 12 x 8 m on four posts, a corner torn down", ["W32_Cars", "W32_Road", "W32_Scrap"], .8, reach=1.4, fig=(3.4, -.5, 0), foot=7.2, extra_views=((20, 4, (0, 0, 2.3), 14, 45), (-60, 10, (2.0, 3.2, 2.6), 9, 45))); do("Pump_A", pump_a, "an old round-shouldered petrol pump, its hose down", ["W32_Cars"], .8, foot=.45); do("Pump_B", pump_b, "a square petrol pump, its door open", ["W32_Cars"], .8, foot=.5)
    do("BunkerDoor", bunker, "a bunker's concrete head in a bank of earth, its round steel door ajar", ["W32_Road", "W32_Cars", "W32_Scrap"], .8, reach=1.6, dust=.7, fig=(1.6, -.8, 0), extra_views=((8, 8, (0, 0, 1.4), 7.5, 45), (-40, 12, (0, 0, 1.4), 6, 45)))


# ================================================================================================ the aircraft
HULL, HGREY, PIN, HBAND, EMBL, PFLOOR, TORN = "hull", "hull_grey", "plane_in", "hull_band", "emblem", "plane_floor", "torn"
FR, FC = 1.72, 1.06                                                             # (the fuselage's radius, its middle over the ground: its belly is dug in)


def skin(X, n, at, gone, tile, t=.035, inner=PIN, seed=1, rag=.09, girth=FR):
    """a tube of sheet over X and n steps round (0: the top, a quarter: +y): at(x, a) its point, gone(x, a) where it is torn away, tile(x, a) its
    outside's; its torn edge is ragged and bent, its rim bare metal"""
    rng = random.Random(seed); m = len(X); AN = [2 * PI * k / n for k in range(n)]; there = [[not gone((X[i] + X[i + 1]) / 2, AN[j] + PI / n) for j in range(n)] for i in range(m - 1)]; pts = {}
    def edge(i, j):
        k = [there[a][b % n] for a in (i - 1, i) if 0 <= a < m - 1 for b in (j - 1, j)]; return (not all(k) or i in (0, m - 1)) and any(k)
    for i in range(m):
        for j in range(n):
            x, a = X[i], AN[j]; b = 0.0
            if edge(i, j): x += rng.uniform(-rag, rag) * 1.6; a += rng.uniform(-rag, rag) / girth; b = rng.uniform(-.06, .09)
            p = V(at(x, a)); c = V(at(x, a + PI)); r = (p - c).normalized() if (p - c).length > 1e-3 else V((1, 0, 0)); pts[i, j] = (p + r * b, p + r * (b - t))
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); vs = {}; names = []; idx = []
    def vert(i, j, k): j %= n; return vs.setdefault((i, j, k), None) or vs.__setitem__((i, j, k), bm.verts.new(pts[i, j][k])) or vs[i, j, k]
    def face(q, mat, uv):
        if len(set(q)) < 4: return
        f = bm.faces.new([vert(*v) for v in q]); names.append(mat) if mat not in names else None; idx.append(names.index(mat)); tl = K.tile_m(mat)
        for lp, (u, v) in zip(f.loops, uv): lp[uvl].uv = (u / tl, v / tl)
    g = lambda j: AN[1] * j * girth
    for i in range(m - 1):
        for j in range(n):
            if not there[i][j]: continue
            u, v, u1, v1 = g(j), X[i], g(j + 1), X[i + 1]; face([(i, j, 0), (i + 1, j, 0), (i + 1, j + 1, 0), (i, j + 1, 0)], tile((X[i] + X[i + 1]) / 2, AN[j] + PI / n), [(u, v), (u, v1), (u1, v1), (u1, v)]); face([(i, j + 1, 1), (i + 1, j + 1, 1), (i + 1, j, 1), (i, j, 1)], inner, [(u1, v), (u1, v1), (u, v1), (u, v)])
            for (a, b), nb in (((i, j), (i, j + 1)), i - 1 >= 0 and there[i - 1][j]), (((i + 1, j + 1), (i + 1, j)), i + 1 < m - 1 and there[i + 1][j]), (((i + 1, j), (i, j)), there[i][(j - 1) % n]), (((i, j + 1), (i + 1, j + 1)), there[i][(j + 1) % n]):
                if not nb: face([(*a, 0), (*b, 0), (*b, 1), (*a, 1)], TORN, [(0, 0), (.4, 0), (.4, t), (0, t)])
    ob = K.link(bm, "skin", HULL, True); ob.data.materials.clear(); [ob.data.materials.append(part_material(q)) for q in names]; ob.data.polygons.foreach_set("material_index", idx); return ob


def hoop(x, at, a0, a1, n=20, w=.07, d=.075, mat=PIN):
    """a rib inside the skin from the angle a0 to a1"""
    G = []
    for k in range(n + 1): a = a0 + (a1 - a0) * k / n; p, c = V(at(x, a)), V(at(x, a + PI)); r = (c - p).normalized(); G.append([p + r * .03 + V((-w / 2, 0, 0)), p + r * (.03 + d) + V((-w / 2, 0, 0)), p + r * (.03 + d) + V((w / 2, 0, 0)), p + r * .03 + V((w / 2, 0, 0))])
    bm = bmesh.new(); Q = [[bm.verts.new(p) for p in g] for g in G]
    for a, b in zip(Q, Q[1:]): [bm.faces.new([a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]]) for k in range(4)]
    bm.faces.new(Q[0][::-1]); bm.faces.new(Q[-1]); return K.uv_box(K.link(bm, "rib", mat, True), mat)


def livery(x, a):
    z = math.cos(a); return HBAND if .02 < z < .30 else HGREY if z >= .30 else HULL
def round_(x, a, sagat=None): return (x, FR * math.sin(a), FC + FR * math.cos(a))


def port(at, x, a, r=.17):
    """a round window: its rim, its dusty pane"""
    p, c = V(at(x, a)), V(at(x, a + PI)); w = (p - c).normalized(); q = [lathe([(r, -.03), (r + .045, -.03), (r + .045, .022), (r + .01, .030), (r - .012, .012), (r - .012, -.03), (r, -.03)], (0, 0, 0), TORN, 16), lathe([(0, -.045), (r + .02, -.045), (r + .02, .004), (0, .004)], (0, 0, 0), GLASS, 16)]; return put(q, T4(p) @ toward(w))


def plane_body():
    L = 14.0; dip = lambda x, a: .16 * math.exp(-((x + 1.5) / 1.4) ** 2) * max(0, math.cos(a)) ** 2 + .05 * noise.noise(V((x * .7, math.sin(a) * 1.4, math.cos(a) * 1.4)))
    at = lambda x, a: (x, (FR - dip(x, a)) * math.sin(a), FC + (FR - dip(x, a)) * math.cos(a)); X = [-7 + L * k / 38 for k in range(39)]
    e1 = lambda a: 6.35 + .55 * noise.noise(V((math.cos(a) * 1.6, math.sin(a) * 1.6, 3))) + .35 * math.sin(a * 5) * .5; e0 = lambda a: -6.35 + .60 * noise.noise(V((math.cos(a) * 1.7, math.sin(a) * 1.7, 8))) + .16 * math.sin(a * 6 + 1)
    def gone(x, a):
        z, y = math.cos(a), math.sin(a)
        if x > e1(a) or x < e0(a): return True
        if -4.6 < x < -2.35 and y > 0 and -.50 < z < .60: return True          # (the loading door, on the left)
        d = math.hypot((x - 2.6) / 1.35, ((a if a < PI else a - 2 * PI) + .75) / .62) + .28 * noise.noise(V((x * 1.6, a * 2.2, 4))); return d < 1 or math.hypot((x + .4) / .55, (a - 1.05) / .30) + .3 * noise.noise(V((x * 2, a * 3, 9))) < 1
    skin(X, 40, at, gone, livery, seed=4)
    # ---- its ribs and stringers, bare where the skin is gone
    fl = math.acos((.05 - FC) / FR)
    for k in range(17):
        x = -6.4 + .80 * k
        if -4.5 < x < -2.4: hoop(x, at, -fl, .92, 16); hoop(x, at, 2.10, fl, 3)
        elif abs(x - 2.4) < 1.3 and k % 2: hoop(x, at, -.30, fl, 16)
        else: hoop(x, at, -fl, fl, 22)
    for a in (-1.45, -.95, -.45, .45, .98, 1.75, -1.85):
        P_ = [V(at(-6.6 + 1.1 * k, a)) for k in range(13)]; c = V((0, 0, FC)); P_ = [p + (V((p.x, 0, FC)) - p).normalized() * .055 for p in P_ if not (1.6 < a < 1.9 or .9 < a < 1.1) or p.x > -2.2]; [bar(p, q, .035, .035, PIN) for p, q in zip(P_[::2], P_[2::2])]
    for x in (-6.0 + .0, -5.2, -1.6, .8 + .8, 3.8, 4.6, 5.4): [port(at, x, m * 1.18) for m in (1, -1) if not (m == 1 and -4.7 < x < -2.2) and not (m == -1 and 1.0 < x < 4.2)]
    # ---- the loading door's frame, its leaf on the ground
    for x in (-4.72, -2.24): hoop(x, at, .85, 2.15, 9, .10, .11, TORN)
    # ---- the floor, level with the ground at the ends
    f = flat([(-6.7, -1.27), (-6.1, -1.27), (6.0, -1.27), (6.5, -1.27), (6.3, -.6), (6.75, -.1), (6.4, .5), (6.6, 1.27), (5.8, 1.27), (-6.0, 1.27), (-6.6, 1.27), (-6.35, .55), (-6.75, .1), (-6.4, -.6)], .075, .09, PFLOOR, dent=.004, step=.8); [bar((-5.8, y, .125), (5.7, y, .125), .05, .02, TORN) for y in (-.62, .62)]
    # ---- what it carried: by the walls, a way 1.3 m wide between
    rng = random.Random(7)
    def crate(x, y, w, d, h, z=.12, r=0): return put([K.box((w, d, h), (0, 0, 0), TIMB if 0 else HGREY, bevel=.01)] + [K.box((w + .02, .05, h + .012), (0, m * d * .32, .004), TORN) for m in (1, -1)], T4((x, y, z)) @ Rz(r))
    crate(4.9, -.92, .90, .52, .55, r=.05); crate(3.9, -.94, .70, .50, .46, r=-.08); crate(4.75, -.95, .55, .45, .38, .675, .2); crate(-.9, -.93, 1.0, .52, .62, r=.03); crate(-5.4, -.97, .6, .46, .5, r=.08); put(drum_(HBAND, None, 2, 5, seg=14), T4((-2.0, -.92, .12))); put(drum_(HBAND, None, 2, 6, seg=14), T4((1.2, .60 + .32, .12)))
    for x in (4.0, 4.6, 5.2): put([K.box((.44, .36, .04), (0, 0, .42), HBAND), K.box((.44, .03, .55), (0, .20, .50), HBAND, rot=(.12, 0, 0)), bar((-.2, -.15, .42), (-.2, -.15, 0), .025, .025, TORN), bar((.2, -.15, .42), (.2, -.15, 0), .025, .025, TORN)], T4((x, 1.05, .12)))
    for k in range(4): a = rng.uniform(-.5, .5); x = 1.7 + .5 * k; p = V(at(x, a - .3)); pipe([p - V((0, 0, .1)), p + V((.05, .1 - .1 * k, -.35)), p + V((.12, .05, -.55 - .06 * k))], .012, RUBBER, 5)
    ld = [[V((x, 1.95 + 1.55 * j / 5 , .16 + .30 * math.sin(PI * j / 5) - .08 * j / 5)) for j in range(6)] for x in np.linspace(-4.5, -2.5, 6)]; o = shell(ld, .04, HGREY, .015); return None


def plane_nose():
    L = 5.6; r = lambda x: FR * (1 if x < -.2 else math.sqrt(max(0, 1 - ((x + .2) / 3.0) ** 2.3))); cz = lambda x: FC - .42 * smooth01((x + .2) / 3.0); crush = lambda x, a: .22 * math.exp(-((x - 2.2) / .5) ** 2) * (.5 + .5 * math.sin(a * 3 + 1)) + .06 * noise.noise(V((x, math.sin(a) * 1.5, math.cos(a) * 1.5)))
    def at(x, a): x = min(x, 2.79); q = max(.02, r(x) * (1 - .55 * crush(x, a))); top = .16 * smooth01((x - .2) / .5) * max(0, math.cos(a)) ** 2 * (x < 2); return (x, q * math.sin(a), cz(x) + (q - top) * math.cos(a))
    X = [-2.8 + .235 * k for k in range(13)] + [.22 + .19 * k for k in range(13)] + [2.62, 2.72, 2.78]; e0 = lambda a: -2.25 + .55 * noise.noise(V((math.cos(a) * 1.7, math.sin(a) * 1.7, 5))) + .18 * math.sin(a * 6)
    W_ = [(.62, 1.30, .04, .52), (.62, 1.30, .60, 1.04), (.10, .52, .72, 1.10)]
    def gone(x, a): b = abs(a if a < PI else a - 2 * PI); return x < e0(a) or any(x0 < x < x1 and a0 < b < a1 for x0, x1, a0, a1 in W_)
    skin(X, 36, at, gone, lambda x, a: HBAND if x > 1.95 else livery(x, a), seed=6, rag=.05); fl = math.acos((.05 - FC) / FR)
    for x in (-1.75, -.95, -.15): hoop(x, at, -fl, fl, 20)
    for x0, x1, a0, a1 in W_:
        for m in (1, -1): q = lambda x, a: V(at(x, m * a)); [tube([q(x0, a) for a in np.linspace(a0, a1, 4)], .028, TORN, 5), tube([q(x1, a) for a in np.linspace(a0, a1, 4)], .028, TORN, 5), tube([q(x0, a0), q((x0 + x1) / 2, a0), q(x1, a0)], .032, TORN, 5), tube([q(x0, a1), q((x0 + x1) / 2, a1), q(x1, a1)], .032, TORN, 5)]; shards([q(x0, a0), q(x0, a1), q(x1, a1), q(x1, a0)], .008, random.Random(int(x0 * 10) + m), 3 if m > 0 else 2, .40)
    place(lathe([(0, .0), (.40, .0), (.40, .03), (.33, .10), (.18, .17), (0, .19)], (0, 0, 0), HBAND, 20), T4((2.70, 0, cz(2.75))) @ Ry(PI / 2))
    # ---- the flight deck: a floor, two seats, the panel, the bulkhead with its way through
    flat([(-2.2, -1.25), (.9, -1.20), (.9, 1.20), (-2.2, 1.25), (-1.95, .5), (-2.35, 0), (-2.0, -.6)], .075, .09, PFLOOR, dent=.004, step=.8)
    B = [(math.sin(a) * (FR - .06), FC + math.cos(a) * (FR - .06)) for a in np.linspace(-fl + .02, fl - .02, 25)]; bk = front([(.45, .12), (.45, 2.05), (-.45, 2.05), (-.45, .12)][::-1][:0] + B[::-1] + [(-.45, .10), (-.45, 2.12), (.45, 2.12), (.45, .10)][::1 if B[-1][0] < 0 else 1][:0], -1.05, .04, PIN, holes=[[(-.45, .16), (.45, .16), (.45, 2.12), (-.45, 2.12)]], dent=.005, step=.6)
    for m in (1, -1): put([K.box((.46, .48, .12), (0, 0, .36), HBAND, bevel=.03), K.box((.12, .48, .66), (-.24, 0, .44), HBAND, rot=(0, -.16, 0), bevel=.03), K.box((.30, .30, .36), (0, 0, 0), TORN)], T4((-.05, m * .56, .12))); [tube([(.55, m * .56, .60), (.42, m * .56, .84)], .02, TORN, 5), tube([(.42, m * .56 + .15 * math.cos(b), .86 + .11 * math.sin(b)) for b in np.linspace(-3.6, .46, 9)], .014, TORN, 5)]
    K.box((.22, 2.0, .42), (.78, 0, .62), PIN, rot=(0, -.3, 0), bevel=.02); [place(lathe([(0, 0), (.055, 0), (.06, .012), (.045, .016), (0, .010)], (0, 0, 0), TORN, 10), T4((.655 + .0, y, z)) @ toward((-1, 0, .3))) for y in (-.72, -.56, -.40, .40, .56, .72) for z in (.80, .94)]; K.box((.30, .30, .40), (.45, 0, .12), PIN, bevel=.02)
    e = front([(-.55, 0), (.55, 0), (.55, 1.1), (-.55, 1.1)], 0, .012, EMBL, dent=0, step=.25); picture(e, (0, 1, 0), (0, 0, 1), (-.55, 0), (.55, 1.1)); M = T4((0, 0, 0))                    # (its badge, wrapped on its left side)
    for v in e.data.vertices: a = 1.48 - (v.co.z - .55) / FR; p = V(at(-.70 - v.co.y, a)); c = V((p.x, 0, FC)); v.co = p + (p - c).normalized() * (.014 + v.co.x)
    e2 = tube([(-.4, .5, FC + FR - .1), (-.55, .5, FC + FR + .5)], .018, TORN, 5)
    [chunk(rng_ * .9, DIRT if 0 else TORN, (2.5 + .5 * math.cos(k), 1.5 * math.sin(k * 1.7), .03), k) for k, rng_ in enumerate((.10, .16, .12, .09))]; return dict(open_end="-x: the body's")


def airfoil(c, t, n=9):
    """a wing's section: (along, up) round, from its trailing edge over the top to its nose and back under; its nose at +c/2"""
    f = lambda u: 5 * t * (.2969 * math.sqrt(u) - .126 * u - .3516 * u * u + .2843 * u ** 3 - .1036 * u ** 4); U = [(1 - math.cos(PI * k / n)) / 2 for k in range(n + 1)]; return [(c / 2 - u * c, f(u) * c + .03 * c * 4 * u * (1 - u)) for u in U[::-1]] + [(c / 2 - u * c, -f(u) * c * .75 + .03 * c * 4 * u * (1 - u)) for u in U[1:-1]]


def plane_wing():
    S_ = 9.4; chord = lambda s_: 3.1 - 1.55 * s_; tk = lambda s_: .165 - .05 * s_; back = lambda s_: -.45 * s_; n = 14; rng = random.Random(3); O = []; loops = []
    for k in range(n + 1): s_ = k / n; y = .55 + (S_ - .55) * s_; b = .35 * s_ ** 2; loops.append([(x + back(s_) + (rng.uniform(-.05, .05) if k == 0 else 0), y + (rng.uniform(-.22, .10) if k == 0 else 0), z + b) for x, z in airfoil(chord(s_), tk(s_))])
    tip = [(x * .55 + back(1.0), S_ + .22, z * .4 + .36) for x, z in airfoil(chord(1), tk(1))]; w = loft(loops + [tip], HULL, "wing"); dent(w, .018, .9, 3, [((.4, 6.5, .4), .9, (-.10, 0, -.10))]); retile(w, HBAND, lambda c, q: c.y > 8.2); retile(w, TORN, lambda c, q: c.y < .62 and q.y < -.6); O.append(w); [retile(w, HGREY, lambda c, q: q.z > .1 and c.y <= 8.2)]
    # ---- the root torn open: spars and a rib stand out of it
    for x, h in ((.75, .40), (-.45, .36)): O += [K.box((.05, 1.7 + x * .3, h), (x, .25, -.17), PIN), K.box((.16, 1.6, .025), (x, .28, -.17 + h), TORN)]
    r0 = airfoil(chord(0) * .93, tk(0) * .9); O.append(K.prism([(-x, z) for x, z in r0][::-1], .03, (0, 0, 0), PIN, axis="X")); place(O[-1], T4((0, .22, 0)) @ Rz(-PI / 2))
    for k in range(4): O.append(pipe([(.3 - .2 * k, .6, .05), (.32 - .22 * k, .1, .02), (.4 - .25 * k, -.35 - .1 * k, -.15)], .018, RUBBER, 5))
    # ---- its flap hanging, its aileron
    O.append(put([shell([[V((-.62 * i / 4, y, .05 - .06 * i / 4)) for i in range(5)] for y in np.linspace(1.0, 4.4, 7)], .05, HULL, .01)], T4((-1.36, 0, .02)) @ Rz(rad(4)) @ Ry(rad(-34)))[0]); O.append(bar((-1.55, 5.1, .10), (-1.30, 8.0, .30), .03, .02, TORN))
    # ---- the engine: a nacelle, a radial's cylinders, a bent propeller
    e = [lathe([(.50, 0), (.60, .03), (.66, .14), (.66, .75), (.58, 1.25), (.40, 1.9), (.18, 2.45), (0, 2.6), ], (0, 0, 0), HGREY, 24), lathe([(.50, 0), (.50, .55), (0, .55)], (0, 0, 0), IRON, 24)]; [flip_(q) for q in e[1:]]; e += [lathe([(0, -.10), (.17, -.10), (.22, .10), (.22, .5), (0, .5)], (0, 0, 0), RUST, 14)] + [place(lathe([(.075, .20), (.075, .24), (.095, .245), (.095, .27), (.075, .275), (.075, .31), (.095, .315), (.095, .34), (.075, .345), (.075, .40), (.05, .47), (0, .47), (0, .20)][:-1] + [(0, .20)], (0, 0, 0), RUST, 8), T4((0, 0, .22)) @ Rz(2 * PI * k / 9) @ Ry(PI / 2)) for k in range(9)] + [lathe([(0, -.52), (.06, -.50), (.15, -.38), (.19, -.22), (.19, -.08), (0, -.08)], (0, 0, 0), HBAND, 16)]
    for k, curl in enumerate((.9, -.15, .55)):
        G = [];
        for i in range(9): u = i / 8; r_ = .12 + 1.32 * u; wd = .085 + .06 * math.sin(PI * min(1, u * 1.1)); wd *= 1 - .6 * max(0, u - .85) / .15; tw = 1.0 - .75 * u; z = -.22 + curl * u ** 2.2; r2 = r_ - .25 * abs(curl) * u ** 3; G.append([V((r2, d * wd * math.cos(tw), z + d * wd * math.sin(tw))) for d in (-1, 0, 1)])
        e.append(put([shell(G, .028, TORN)], Rz(rad(20 + 120 * k)))[0])
    put(e, T4((2.05, 3.55, -.10)) @ Ry(-PI / 2)); O += e
    put(O, T4((0, -4.5, 0))); put(O, Rx(rad(2.0)) @ Ry(rad(-3))); lo = sorted(float(world(q)[:, 2].min()) for q in flatten(O))[0]; put(O, T4((0, 0, -lo - .32))); return dict(root="-y, torn", tip="+y")


def flip_(o): o.data.flip_normals(); return o


def plane_tail():
    x0 = 2.6; r = lambda x: .34 + (FR - .34) * smooth01((x + 3.6) / 6.0) ** .9; cz = lambda x: FC + .62 * smooth01((1.6 - x) / 5.0); dm = lambda x, a: .06 * noise.noise(V((x * .8, math.sin(a) * 1.5, math.cos(a) * 1.5 + 4)))
    at = lambda x, a: (x, (r(x) - dm(x, a)) * math.sin(a), cz(x) + (r(x) - dm(x, a)) * math.cos(a)); X = [-3.6 + 6.3 * k / 20 for k in range(21)]; e1 = lambda a: 2.10 + .55 * noise.noise(V((math.cos(a) * 1.7, math.sin(a) * 1.7, 15))) + .16 * math.sin(a * 5)
    skin(X, 32, at, lambda x, a: x > e1(a) or math.hypot((x - .2) / .6, (a - 5.1) / .33) < 1, livery, seed=9, rag=.07); fl = math.acos((.05 - FC) / FR); [hoop(x, at, -fl if x > 0 else -PI + .02, fl if x > 0 else PI - .02, 18) for x in (1.75, .95, .15, -.7, -1.6)]
    lathe_ = lathe([(0, 0), (.22, .02), (.33, .12), (.34, .22), (0, .22)], (0, 0, 0), HBAND, 16); place(lathe_, T4((-3.78, 0, cz(-3.6))) @ Ry(PI / 2)); flat([(2.4, -1.2), (2.0, -.4), (2.45, .2), (2.1, 1.2), (.2, 1.02), (.2, -1.02)], .075, .09, PFLOOR, dent=.004, step=.8); front([(math.sin(a) * (r(.1) - .07), cz(.1) + math.cos(a) * (r(.1) - .07)) for a in np.linspace(0, 2 * PI, 24, endpoint=False)], .1, .04, PIN, dent=.008, step=.6)
    # ---- the fin with its rudder and badge, one tailplane whole, one broken short
    def plane(P0, P1, c0, c1, t0, t1, mat, n=6, sw=0.0, up=False, rag=0.0, seed=1):
        rg = random.Random(seed); A, B = V(P0), V(P1); L_ = []
        for k in range(n + 1):
            u = k / n; p = A.lerp(B, u); c = c0 + (c1 - c0) * u; t = t0 + (t1 - t0) * u; j = rag if k == n else 0; L_.append([p + (V((x, rg.uniform(-j, j) * 0 + z * .8, rg.uniform(-j, j))) if up else V((x, rg.uniform(-j, j), z * .8))) for x, z in airfoil(c, t)])
        return dent(loft(L_, mat, "plane"), .012, .8, seed)
    f = plane((-2.35, 0, 1.95), (-3.25, 0, 5.05), 2.5, 1.25, .11, .10, HGREY, 8, up=True); retile(f, HBAND, lambda c, q: c.z > 4.30); [bar((-3.05 - .05, m * .0, 2.3), (-3.62, 0, 4.9), .01, .20, TORN) for m in (0,)]; tailp = [plane((-2.55, .25, 2.0), (-2.95, 3.35, 2.10), 1.9, 1.05, .11, .10, HULL, 7, seed=2), plane((-2.55, -.25, 2.0), (-2.75, -1.55, 1.93), 1.9, 1.5, .11, .10, HULL, 4, rag=.14, seed=3)]; retile(tailp[0], HBAND, lambda c, q: c.y > 2.75); retile(tailp[1], TORN, lambda c, q: q.y < -.6)
    for m in (1, -1):
        e = side([(-.42, 0), (.42, 0), (.42, .84), (-.42, .84)], 0, .010, EMBL, dent=0, step=.4); picture(e, (-m, 0, 0), (0, 0, 1), (-.42, 0), (.42, .84)); place(e, T4((-2.72, m * .142, 3.1)) @ Rx(rad(m * 1.2)))
    put([o for o in bpy.context.scene.objects if o.type == "MESH"], T4((0, 0, -.10)) @ Rx(rad(5)) @ T4((0, 0, 0))); return dict(open_end="+x: the body's")


def clear_height(ob, x0, x1, half):
    """the least height over the floor along a lane"""
    T, _ = P.tree([ob]); h = 9
    for x in np.arange(x0, x1, .1):
        for y in np.linspace(-half, half, 9):
            a = T.ray_cast(V((x, y, .5)), V((0, 0, -1)))[0]; b = T.ray_cast(V((x, y, .5)), V((0, 0, 1)))[0]
            if a and b: h = min(h, b.z - a.z)
    return round(h * 100, 1)


def aircraft():
    S_ = ["W32_Plane", "W32_Cars"]; ask = lambda n: K.want("SM_W32_" + n) or K.want(n)
    do("Aircraft_Nose", plane_nose, "a crashed cargo aircraft's nose: its flight deck, windows broken", S_, .8, reach=1.4, fig=(1.0, 2.6, 0), foot=2.8, extra_views=((-10, 8, (0, 0, 1.3), 7.5, 45), (180, 6, (-.8, 0, 1.2), 5.5, 45, False), (62, 10, (.2, 1, 1.4), 5, 45)))
    if ask("Aircraft_Body"):
        P.start(S_, .8); plane_body(); t = P.joined("walk"); r = P.reach(t, (8.3, 0), (-6.0, -1.0, 6.0, 1.0), wide=1.2, z=(.30, 2.2)); h = [clear_height(t, -5.8, 5.6, w_) for w_ in (.05, .45, .6)]; print("WALK32 Aircraft_Body", r, "clear height over a lane 0.1, 0.9, 1.2 m wide", h)
        do("Aircraft_Body", plane_body, "a crashed cargo aircraft's fuselage, 14 m, open at both ends and at its loading door", S_, .8, reach=1.6, fig=(7.6, .4, 0), foot=7.1, walk=r, clear_height_cm={"lane_10": h[0], "lane_90": h[1], "lane_120": h[2]}, loading_door_cm=ue((-3.45, 1.9, 0)), extra_views=((8, 6, (4.5, 0, 1.3), 6.5, 40), (0, 4, (1.5, 0, 1.5), 4.6, 20, False), (100, 14, (-3.4, 0, 1.2), 8, 45), (-60, 24, (2.4, 0, 1.6), 8, 45)))
    do("Aircraft_Wing", plane_wing, "a wing torn off, its engine and bent propeller", S_, .8, reach=1.2, fig=(2.6, -3.2, 0), foot=5.0, extra_views=((20, 14, (1.2, -1, .7), 6, 45), (-80, 14, (0, -4, .6), 5, 45))); do("Aircraft_Tail", plane_tail, "a cargo aircraft's tail: the fin, a tailplane whole, one broken", S_, .8, reach=1.4, fig=(2.9, 2.2, 0), foot=3.6, extra_views=((150, 10, (-1.6, 0, 2.2), 9, 45),))


# ================================================================================================ the scrap fort
def car_door(mat, seed=1): return put(door([(-.52, -.42), (.52, -.42), (.52, .16), (.20, .50), (-.52, .50)], .5, 0, mat, 1, win=[(-.42, .20), (.40, .20), (.13, .43), (-.42, .43)]), T4((0, 0, 0)))
def facing(o, M): return put(o, M @ Rz(-PI / 2))                                 # (a door made along x turned to face +X)
def wire(P_, r=.010): return pipe(P_, r, IRON, 5)
def barbed(a, b, n=14, r=.14, seed=1):
    rng = random.Random(seed); a, b = V(a), V(b); m = n * 6; return pipe([a.lerp(b, k / m) + V((r * math.sin(2 * PI * k / 6) * rng.uniform(.85, 1.1), 0, r * math.cos(2 * PI * k / 6) * rng.uniform(.85, 1.1) + r)) for k in range(m + 1)], .007, IRON, 3)


def clad(y0, y1, top, seed, spec, x=0.0, small=1.0):
    """a stretch of scrap wall in the plane x: sheets of iron side by side behind, then what is nailed over them: spec (kind, y, z, turn)"""
    rng = random.Random(seed); y = y0; k = 0
    while y < y1 - .05:
        w = min(rng.uniform(.62, .92), y1 - y) if y1 - y > .5 else y1 - y; h = top + rng.uniform(-.22, .10); q = corr(w + (.06 if y + w < y1 - .1 else 0), h + .15, waves=max(2, int(w / .11)), nv=3, rag=.03, seed=seed + k); place(q, T4((x - .052 + .038 * (k % 2), y + w / 2 + (.03 if y + w < y1 - .1 else 0), -.15)) @ Rx(rng.uniform(-.012, .012))); y += w; k += 1
    for kind, y, z, a in spec:
        M = T4((x + .06, y, z)) @ Rx(rad(a))
        if kind.startswith("door"): facing(car_door({"r": PRED, "b": PBLU, "y": PYEL, "c": PCRE, "o": POLI}[kind[4]]), M @ Matrix.Scale(small, 4))
        elif kind.startswith("hood"): put([quad((0, -.62, -.45), (0, .62, -.45), (0, .52, .45), (0, -.52, .45), .022, {"r": PRED, "b": PBLU, "y": PYEL, "c": PCRE, "o": POLI}[kind[4]], .06, .02, .3)], T4((.03, 0, 0)) @ M)
        elif kind == "plate": put([quad((0, -.45, -.35), (0, .45, -.35), (0, .45, .35), (0, -.45, .35), .016, RUST, .02, .012, .4)] + flatten(P.bolts([((.02, m * .40, n * .30), (1, 0, 0)) for m in (1, -1) for n in (1, -1)], .02, STEEL)), M)
        elif kind == "haz": put([K.box((.02, 1.1, .22), (0, 0, -.11), HAZ)], T4((.02, 0, 0)) @ M)
        elif kind == "plank": put([grain(K.box((.035, 1.9, .17), (0, 0, -.085), PLANK))], T4((.05, 0, 0)) @ M)
        elif kind == "tyre": put([tyre_(.33, .20, 15)], T4((.07, 0, 0)) @ M @ Ry(PI / 2))
        elif kind == "hub": put([lathe([(0, 0), (.20, 0), (.215, .02), (.16, .05), (.06, .045), (.04, .07), (0, .07)], (0, 0, 0), STEEL, 14)], M @ Ry(PI / 2))


def studs(ys, h, x=-.14, mat=PLANK, brace=True):
    for y in ys: K.box((.12, .12, h + .2), (x, y, -.2), mat)
    for z in (.55, h - .45): grain(K.box((.07, ys[-1] - ys[0] + .3, .12), (x + .055 - .1 + .0 - .055, (ys[0] + ys[-1]) / 2, z), mat))
    if brace: [bar((x - .06, y, h * .72), (x - 1.15, y, -.10), .09, .09, mat) for y in ys[::2]]


def fort_wall():
    clad(-2, 2, 3.05, 4, [("doorb", -1.35, .98, 4), ("doorr", .15, 1.92, -5), ("hoody", 1.25, 1.05, 3), ("plate", -1.25, 2.20, -4), ("haz", .10, .98, 2), ("plate", 1.35, 2.30, 6), ("plank", -.15, 2.72, 2)]); studs([-1.85, -.6, .6, 1.85], 3.05)
    for k in range(6): put([tyre_(.33 + .02 * (k % 2), .21, 15)], T4((.20 + .02 * (k % 3), -1.66 + .665 * k, .20)) @ Rx(rad(4 * (-1) ** k)) @ Ry(rad(84)) if k not in (2,) else T4((.42, -1.66 + .665 * k, .11)))
    for y, h, a in ((-1.6, .5, .25), (-.9, .42, -.2), (-.2, .55, .1), (.6, .45, .35), (1.3, .52, -.15), (1.75, .40, .2)): spike((-.02, y, 2.95), (.25, a, 1), .028, h, RUST, 6)
    barbed((-.10, -1.95, 2.98), (-.10, 1.95, 3.02), 11, .13, 3); return dict(length_cm=400, runs="y", outside="+x")


def fort_gate():
    for m in (1, -1):
        y0, y1 = (1.36, 2.0) if m > 0 else (-2.0, -1.36); clad(y0, y1, 3.2, 11 + m, [("doorr" if m > 0 else "doory", m * 1.69, 1.25, 90 * m)], small=.68); K.box((.22, .22, 3.9), (-.10, m * 1.42 + m * 0, -.25), PLANK); K.box((.14, .14, 3.4), (-.12, m * 1.92, -.2), PLANK); [grain(K.box((.07, .58, .12), (-.23, m * 1.68, z), PLANK)) for z in (.6, 2.6)]; bar((-.18, m * 1.92, 2.3), (-1.3, m * 1.92, -.1), .09, .09, PLANK); put([tyre_(.34, .21, 15)], T4((.26, m * 1.72, .11))); put([tyre_(.33, .21, 15)], T4((.28, m * 1.70, .315)))
        spike((-.10, m * 1.42, 3.6), (0, m * .15, 1), .04, .6, RUST, 6); K.box((.03, .5, .20), (.115, m * 1.68, 2.70), HAZ)
    [grain(K.box((.16, 3.3, .18), (-.10, 0, z), PLANK)) for z in (2.98, 3.42)]; S_ = [K.box((.02, .52, .30), (.03 + .012 * (k % 2), -1.05 + .42 * k, 3.05 + .02 * (k % 2)), (RUST, PBLU, HAZ, PYEL, RUST, PRED)[k], rot=(rad(4 * (-1) ** k), 0, 0)) for k in range(6)]; put([lathe([(0, 0), (.24, 0), (.255, .02), (.19, .06), (.07, .055), (.045, .09), (0, .09)], (0, 0, 0), STEEL, 16)], T4((.075, 0, 3.22)) @ Ry(PI / 2)); barbed((-.10, -1.3, 3.50), (-.10, 1.3, 3.50), 8, .12, 5)
    # ---- its leaf, swung back out of the way
    lf = [K.box((.07, .07, 2.6), (0, y, .16), IRON) for y in (.04, 2.46)] + [K.box((.07, 2.42, .07), (0, 1.25, z), IRON) for z in (.16, 1.45, 2.69)] + [bar((0, .08, .25), (0, 2.42, 1.42), .05, .05, IRON)] + [corr(.86, 2.5, waves=7, nv=3, rag=.05, seed=50 + k) for k in range(3)]; [place(q, T4((.055 + .038 * (k % 2), .44 + .80 * k, .18))) for k, q in enumerate(lf[-3:])]; lf += facing(car_door(PCRE), T4((.155, 1.2, .95)) @ Rx(rad(-6))); lf.append(place(tyre_(.32, .2, 15), T4((-.12, 1.9, .34)) @ Ry(PI / 2))); put(lf, T4((-.26, 1.42, 0)) @ Rz(rad(86)) @ Ry(rad(1.5)))
    return dict(length_cm=400, runs="y", outside="+x", opening_cm=[260, 290])


def fort_tower():
    a = 1.36; F = 3.85
    for x, y in ((a, a), (a, -a), (-a, a), (-a, -a)): sweep([(x, y, -.3), (x * .99, y, 2.5), (x * .985, y * .99, 5.75)], [.105, .095, .080], PLANK, 9, 2, rough=.05, seed=x * 2 + y)
    for z in (1.35, F - .30):
        for s_ in (1, -1): beam_ = [grain(K.box((2.9, .09, .15), (0, s_ * (a + .11), z), PLANK)), grain(K.box((.09, 2.9, .15), (s_ * (a + .11), 0, z + .16), PLANK))]
    for s_ in (1, -1): bar((-a, s_ * (a + .13), .25), (a, s_ * (a + .13), F - .35), .035, .11, PLANK); bar((-(a + .13), s_ * a, .3), (-(a + .13), -s_ * a, F - .3), .035, .11, PLANK) if s_ > 0 else None
    [grain(K.box((.09, 2.95, .14), (x, 0, F - .19), PLANK)) for x in (-.8, 0, .8)]; rng = random.Random(4)
    for k in range(13): x = -1.44 + .24 * k; grain(K.box((.225, 3.0 + rng.uniform(-.10, .10), .05), (x, rng.uniform(-.04, .04), F - .05 + .004 * (k % 2)), PLANK)) if not (k == 12) else None
    # ---- a breast wall of scrap, open where the ladder comes up
    for M, sp in ((T4((0, a + .02, F)) @ Rz(PI / 2), [("doorb", .3, .52, 3), ("plate", -.75, .55, 5)]), (T4((-a - .02, 0, F)) @ Rz(PI), [("hoodr", -.4, .52, -3), ("haz", .75, .7, 4)]), (T4((0, -a - .02, F)) @ Rz(-PI / 2), [("doory", -.3, .52, -3), ("hub", .8, .6, 0)])):
        have = set(bpy.data.objects); clad(-1.42, 1.42, .98, int(M.translation.x * 7 + 40), sp); put([o for o in bpy.data.objects if o not in have], M @ T4((0, 0, .0)))
    have = set(bpy.data.objects); clad(-1.42, -.42, .98, 71, [("doorc", -.92, .52, 2)]); clad(.42, 1.42, .98, 75, [("plate", .92, .5, -4)]); put([o for o in bpy.data.objects if o not in have], T4((a + .02, 0, F)))
    for s_ in (1, -1): grain(K.box((2.9, .06, .10), (0, s_ * (a - .02), F + 1.0), PLANK)); grain(K.box((3.1, .09, .11), (0, s_ * (a + .03), 5.70), PLANK))
    # ---- its roof, the ladder, a lamp, a flag
    for k in range(4): q = corr(.95, 3.7, waves=7, nv=2, rag=.10, seed=60 + k); place(q, T4((-1.85, -1.29 + .86 * k, 5.80 + .036 * (k % 2))) @ Ry(rad(86)))
    lx = a + .62; [bar((lx, y, -.1), (a + .10, y, F + .95), .06, .06, PLANK) for y in (.26, -.26)]; [bar((lx - (lx - a - .10) * (z + .1) / (F + 1.05), -.30, z), (lx - (lx - a - .10) * (z + .1) / (F + 1.05), .30, z), .045, .045, RUST) for z in np.arange(.28, F + .7, .33)]
    tube([(-a, -a, 5.6), (-a, -a, 7.1)], .025, IRON, 6); P.tarp(lambda u, v: (-a - .02 - .85 * v, -a + .06 * math.sin(v * 7) * v, 7.05 - .55 * u - .10 * v), 5, 7, CLOTH, .008, .35, .02); put([tyre_(.33, .2, 15)], T4((-a - .15, .9, 2.3)) @ Ry(PI / 2)); wire([(-a - .10, .9, F - .1), (-a - .13, .9, 2.60)])
    return dict(ladder_cm=ue((lx + .45, 0, 0)), platform_top_cm=round(F * 100), ladder_top_cm=ue((a - .3, 0, F)), outside="any")


def fort_brazier():
    R_ = .29; H_ = .56; z0 = .34; b = lathe([(0, 0), (R_ - .01, 0), (R_, .02), (R_, H_), (R_ - .02, H_), (R_ - .02, .03), (0, .03)], (0, 0, z0), RUST, 22)
    K.cut(b, *[rodc((.20 * math.cos(a), .20 * math.sin(a), z0 + z), (.5 * math.cos(a), .5 * math.sin(a), z0 + z), .036, 8) for k, z in ((0, .14), (1, .28)) for a in [2 * PI * (j + .5 * k) / 7 for j in range(7)]]); [tube([(.24 * math.cos(a), .24 * math.sin(a), z0 + .08), (.33 * math.cos(a), .33 * math.sin(a), 0)], .018, IRON, 6) for a in (.4, 2.5, 4.6)]
    rng = random.Random(4); lathe([(0, z0 + .40), (.15, z0 + .385), (.268, z0 + .34), (.268, z0 + .30), (0, z0 + .30)], (0, 0, 0), COAL, 16)
    for k in range(20): a, r = rng.uniform(0, 6.28), .22 * math.sqrt(rng.random()); chunk(rng.uniform(.035, .065), COAL, (r * math.cos(a), r * math.sin(a), z0 + .42), k)
    for k in range(4): a = k * 1.6; place(grain(K.box((.46, .055, .05), (0, 0, 0), COAL if k % 2 else PLANK, foot=False)), T4((.05 * math.cos(a), .05 * math.sin(a), z0 + .53)) @ Rz(a) @ Ry(rad(-24)))
    [bar((-.34, y, z0 + H_ + .012), (.34, y, z0 + H_ + .012), .016, .016, IRON) for y in (-.12, 0, .12)][:0]; lathe([(R_, 0), (R_ + .014, .004), (R_ + .014, .024), (R_, .028), (R_, 0)], (0, 0, z0 + H_ - .03), IRON, 22); return dict(fire_cm=ue((0, 0, z0 + .50)))


def fort_bed():
    for y in (-.36, 0, .36): grain(K.box((1.95, .10, .09), (0, y, 0), PLANK))
    for k in range(9): grain(K.box((.17, .95, .028), (-.90 + .225 * k, .0, .09), PLANK))
    [K.box((.07, .07, .62), (-1.0, y, 0), PLANK) for y in (.42, -.42)]; facing(car_door(PBLU), T4((-1.02, 0, .60)) @ Rz(0) @ Rx(rad(3)))
    m = K.box((1.86, .86, .15), (.02, 0, .12), "canvas", bevel=.04); bpy.context.view_layer.update(); f = lambda u, v: (-.98 + 1.92 * u, -.43 + .86 * v, .275 + .018 * math.sin(u * 14) * math.sin(v * 6 + 1) - .03 * (abs(2 * v - 1) ** 6 + abs(2 * u - 1) ** 10)); P.tarp(f, 14, 8, "canvas", .02, 0, .010)
    def bl(u, v): x = -.20 + 1.13 * u; w = -.62 + 1.24 * v; y = max(-.475, min(.475, w)); z = .325 - max(0, abs(w) - .475) * 1.55 + .022 * noise.noise(V((x * 5, w * 6, 2))) + .05 * math.exp(-((x + .15) / .07) ** 2); return (x, y + math.copysign(.02, w) * (abs(w) > .475), max(.08, z))
    P.tarp(bl, 14, 16, CLOTH, .016, .0, .008); pl = lathe([(0, 0), (.13, .005), (.20, .04), (.215, .075), (.19, .115), (.10, .14), (0, .145)], (0, 0, 0), "canvas", 16); place(pl, T4((-.74, .02, .28)) @ Matrix.Diagonal((.85, 1.45, .95, 1))); put(flatten(can(T4((0, 0, 0)), PRED)), T4((.75, .74, 0)) @ Rz(.4) @ Matrix.Scale(.8, 4)); return dict(head="-x", sleeps_top_cm=30)


def fort():
    S_ = ["W32_Scrap", "W32_Cars"]
    do("Fort_Wall", fort_wall, "4 m of a scrap fort's wall: iron sheets, car doors, tyres; its props behind", S_, .8, reach=1.0, extra_views=((0, 6, (0, 0, 1.6), 5.5, 45),)); do("Fort_Gate", fort_gate, "a scrap fort's gate, an opening of 2.6 m, its leaf swung back", S_, .8, reach=1.0, fig=(.5, .3, 0), extra_views=((0, 6, (0, 0, 1.8), 5.8, 45),)); do("Fort_Tower", fort_tower, "a scrap fort's watchtower, 3 x 3 m, its floor at 3.85 m, a ladder", S_, .8, reach=1.0, fig=(2.5, .9, 0), extra_views=((15, 20, (0, 0, 4.6), 6.5, 45),))
    do("Fort_Brazier", fort_brazier, "a fire in a cut barrel", S_, .8, extra_views=((30, 40, (0, 0, .7), 1.8, 45),)); do("Fort_Bed", fort_bed, "a bed of pallets, a car's door at its head", S_, .8, extra_views=((30, 40, (0, 0, .3), 3.0, 45),))


if __name__ == "__main__":
    for make in (cars, road_things, junk, buildings, aircraft, fort): make()
