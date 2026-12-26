"""The list of 2026-12-25, PR 9 ("junk vehicles that are crossing the desert that can be fought and destroyed"): four vehicles welded from
scrap, each a rig of rigid parts with its clips, its burnt wreck and three loose pieces (junkkit32.py has the parts, rig31.py the rig).

    Buggy    3.8 m: a tube frame with its V-eight in the open behind two seats, paddle tyres at the back, a gun at the right seat
    Pickup   5.5 m: an old pickup under scrap armour, a gunner's turning seat and gun on a post in its bed
    WarRig   11 m: a three-axled lorry with a plough of a ram, a tank under a catwalk, a plated fighting deck, a crow's nest with a gun
    Sidecar  2.6 m: a V-twin motorcycle, a scrap tub beside it with a gun at its nose

    blender -b -P junkcars32.py -- <out dir> [--only Buggy,Pickup,WarRig,Sidecar] [--sheets <dir>] [--quick] [--noexport]

<out dir>: claude_ue5/SourceArt/list32/kits/cars (ignored). SK_Junk_<Name>.fbx (cm, its clips the takes; .glb in metres), SM_Junk_<Name>_Wreck,
_Wheel, _Door, _Plate.fbx; the measures into claude_ue5/SourceArt/list32/junkcars32.json. --sheets: pictures of each view, seat and clip into
<dir>/<Name>/ (junkcars32_tex.py sheet lays them together); --quick: the pictures of the rest pose only, nothing measured or written.

Bones: root; body (on its springs); axle_* (unsprung, under root); steer_l, steer_r and wheel_* under the axles; gun_yaw, gun_pitch;
seat_driver, seat_gunner; exhaust_*; the flags' and loose chains' own; door (the piece Death throws off). Each rests unturned at its pivot.
Clips: Idle (2 s), Drive (every wheel whole turns a loop, over `drive.path_cm`), Hit, Death (a wheel and the door come off and lie down)."""
import json, math, os, random, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import junkkit32 as J
from junkkit32 import *

T4 = Matrix.Translation
def Rz(a): return Matrix.Rotation(a, 4, "Z")
def Ry(a): return Matrix.Rotation(a, 4, "Y")
def Rx(a): return Matrix.Rotation(a, 4, "X")
def mir(p, m): return V((p[0], p[1] * m, p[2]))


# ================================================================================================ what they share
def axles(r, S, rows):
    """bones and wheels: rows [(axle, x, z, half track, R, w, rim radius, steers, turns a loop, [left look, right look])]; a look: dict(mat, style, lugs, lug, skew, out)"""
    S["wheels"] = []; S["axle"] = {}
    for name, x, z, hy, R, w, rim, st, turns, looks, tags in rows:
        r.bone(name, "root", (x, 0, z)); r.moving.add(name); S["axle"][name] = []
        for m, tag, lk in ((1, tags[0], looks[0]), (-1, tags[1], looks[1])):
            par = name
            if st: par = "steer_" + ("l" if m > 0 else "r"); r.bone(par, name, (x, m * (hy - w * 0.5 - 0.03), z))
            b = r.bone("wheel_" + tag, par, (x, m * hy, z)); C = T4((x, m * hy, z)); k = dict(mat=STEEL, style="holes", lugs=20, lug=0.022, skew=0.5, nuts=5, disc=0.3, dual=0.0, cover=0.55); k.update(lk)
            for off in ([0.0] if not k["dual"] else [-k["dual"], k["dual"]]):
                r.on(b, [place(p, C @ T4((0, m * off, 0))) for p in tyre(R, w, rim, k["lugs"], k["lug"], k["cover"], k["skew"]) + rimmed(R, w, rim, m, k["mat"], k["style"] if off >= 0 else "plain", k["nuts"], disc=k["disc"] if off >= 0 else 0.2)])
            if k.get("spike"): r.on(b, spike((x, m * (hy + w * 0.36 + 0.05), z), (0, m, 0), 0.045, k["spike"], STEEL))
            S["wheels"].append(dict(b=b, c=V((x, m * hy, z)), R=R, w=w, steer=par if st else None, axle=name, turns=turns)); S["axle"][name].append(b)


def joint(r, nodes, rad, mat=IRON, bone="body"):
    """tubes between named places with a welded sleeve at both ends"""
    for a, b in nodes:
        a, b = V(a), V(b); d = (b - a).normalized(); L = (b - a).length; e = min(0.05, L * 0.2)
        g = 7 if DET[0] > 0.6 else 5 if DET[0] > 0.5 else 4; r.on(bone, tube([a, b], rad, mat, 9), stick(a, a + d * e, [(rad * 1.30, 0), (rad * 1.30, e * 0.7), (rad * 1.0, e)], RUST, g), stick(b, b - d * e, [(rad * 1.30, 0), (rad * 1.30, e * 0.7), (rad * 1.0, e)], RUST, g))


def shock(r, a, ba, b, bb, rad=0.05, wire=0.008, turns=6, mat=RED):
    """a coil over its damper: from a (bone ba) to b (bone bb)"""
    a, b = V(a), V(b); d = (b - a).normalized(); L = (b - a).length; w = blend(ba, a + d * L * 0.12, bb, a + d * L * 0.88)
    r.on(w, coil(a + d * L * 0.12, a + d * L * 0.88, rad, wire, turns, mat)); r.on(ba, drum(a, a + d * L * 0.55, rad * 0.42, STEEL, 10), stick(a + d * L * 0.09, a + d * L * 0.125, [(0, 0), (rad * 1.15, 0), (rad * 1.15, L * 0.035), (0, L * 0.035)], IRON, 14), drum(a - V((0, rad * 0.6, 0)), a + V((0, rad * 0.6, 0)), rad * 0.45, IRON, 10))
    r.on(bb, drum(b, b - d * L * 0.60, rad * 0.24, ALLOY, 8), stick(b - d * L * 0.125, b - d * L * 0.09, [(0, 0), (rad * 1.15, 0), (rad * 1.15, L * 0.035), (0, L * 0.035)], IRON, 14), drum(b - V((0, rad * 0.6, 0)), b + V((0, rad * 0.6, 0)), rad * 0.45, IRON, 10))


def link(r, a, ba, b, bb, rad=0.018, mat=IRON):
    a, b = V(a), V(b); r.on(blend(ba, a, bb, b), tube([a, a.lerp(b, 0.33), a.lerp(b, 0.66), b], rad, mat, 8))
    for p, bn in ((a, ba), (b, bb)): r.on(bn, drum(p - V((0, rad * 1.6, 0)), p + V((0, rad * 1.6, 0)), rad * 1.7, STEEL, 10))


def leaf(r, x, y, z, half, axle, n=5, rise=0.09, w=0.065, t=0.011, hang=0.0):
    """a pack of leaf springs along X over an axle at (x, z): its eyes on the body, its middle on the axle"""
    top = z + rise + 0.03
    for k in range(n):
        h = half * (1 - 0.17 * k); G = [[(x + h * u, y + e, z + 0.055 + t * (n - k) + rise * (u * h / half) ** 2) for e in (-w / 2, w / 2)] for u in ([q / 5 - 1 for q in range(11)] if DET[0] > 0.6 else [q / 3 - 1 for q in range(7)])]
        r.on(lambda co: {"body": min(1.0, abs(co.x - x) / half) ** 1.5, axle: 1 - min(1.0, abs(co.x - x) / half) ** 1.5}, shell(G, t * 0.92, IRON))
    for s in (1, -1): e = V((x + half * s, y, z + 0.055 + t * n + rise)); r.on("body", drum(e - V((0, w * 0.75, 0)), e + V((0, w * 0.75, 0)), 0.024, STEEL, 10), bar(e, e + V((0.0, 0, 0.10 + hang)), 0.05, 0.03))
    for s in (1, -1): r.on(axle, tube([(x + 0.05 * s, y - w * 0.62, z - 0.05), (x + 0.05 * s, y - w * 0.62, z + 0.055 + t * (n + 1.6)), (x + 0.05 * s, y + w * 0.62, z + 0.055 + t * (n + 1.6)), (x + 0.05 * s, y + w * 0.62, z - 0.05)], 0.009, STEEL, 6))
    r.on(axle, K.box((0.16, w * 1.35, 0.02), (x, y, z + 0.052 + t * (n + 1)), IRON, bevel=0.004), K.box((0.15, w, 0.05), (x, y, z + 0.012), IRON))


def beam(r, name, x, z, hy, rad=0.045, diff=0.13, dy=0.0, face=1):
    """a live axle: its tube, the pumpkin of its gears, flanges at its ends"""
    prof = [(0, 0), (rad * 1.5, 0), (rad * 1.5, 0.025), (rad, 0.035)]
    L = 2 * hy; c = hy + dy; prof += [(rad, c - diff * 1.3), (diff * 0.55, c - diff * 0.9), (diff * 0.93, c - diff * 0.4), (diff, c), (diff * 0.93, c + diff * 0.4), (diff * 0.55, c + diff * 0.9), (rad, c + diff * 1.3), (rad, L - 0.035), (rad * 1.5, L - 0.025), (rad * 1.5, L), (0, L)] if diff else [(rad, L - 0.035), (rad * 1.5, L - 0.025), (rad * 1.5, L), (0, L)]
    r.on(name, stick((x, -hy, z), (x, hy, z), prof, IRON, 16))
    if diff:
        r.on(name, stick((x - 0.02 * face, dy, z), (x + diff * 1.9 * face, dy, z), [(0, 0), (diff * 0.9, 0), (diff * 0.55, diff * 0.95), (diff * 0.36, diff * 1.3), (diff * 0.42, diff * 1.5), (diff * 0.42, diff * 1.75), (0, diff * 1.75)], IRON, 14), stick((x - diff * 0.55 * face, dy, z), (x - diff * 1.15 * face, dy, z), [(diff * 0.98, 0), (diff * 0.98, 0.02), (diff * 0.82, diff * 0.3), (diff * 0.4, diff * 0.5), (0, diff * 0.55)], RUST, 16),
             bolts([(V((x - diff * 0.70 * face, dy + diff * 0.9 * math.cos(q), z + diff * 0.9 * math.sin(q))), (-face, 0, 0)) for q in [2 * PI * k / 10 for k in range(10)]], 0.010))


def hubs(r, S):
    """the steering's uprights and the tie rod behind the front axle"""
    F = [w for w in S["wheels"] if w["steer"]]
    for w in F:
        m = 1 if w["c"].y > 0 else -1; p = r.head[w["steer"]]; r.on(w["steer"], drum(p - V((0, 0, 0.10)), p + V((0, 0, 0.10)), 0.026, STEEL, 10), stick(p, w["c"], [(0.045, 0), (0.06, 0.03), (0.05, "0.9"), (0, "1.0")], IRON, 12), bar(p + V((0, 0, -0.05)), p + V((-0.17, -0.05 * m, -0.06)), 0.03, 0.022))
        r.on(w["axle"], drum(p + V((0, 0, 0.10)), p + V((0, 0, 0.135)), 0.036, IRON, 10), drum(p - V((0, 0, 0.135)), p - V((0, 0, 0.10)), 0.036, IRON, 10), bar(p + V((0, -0.06 * m, 0.0)), p + V((0, 0.012 * m, 0.118)), 0.05, 0.03), bar(p + V((0, -0.06 * m, 0.0)), p + V((0, 0.012 * m, -0.118)), 0.05, 0.03))
    a, b = [r.head[w["steer"]] + V((-0.17, -0.05 * (1 if w["c"].y > 0 else -1), -0.06)) for w in F]; link(r, a, F[0]["steer"], b, F[1]["steer"], 0.013, STEEL)
    return a, b


def arch(r, bone, x, z, R, y0, y1, a0, a1, mat, t=0.005, lip=0.0, n=14, facets=0, dent=0.004):
    """a mudguard: a bent sheet over a wheel from y0 to y1, its outer lip turned down"""
    n = facets or n; m = 1 if y1 > y0 else -1; G = []
    for k in range(n + 1):
        q = math.radians(a0 + (a1 - a0) * k / n); c, s = math.cos(q), math.sin(q); row = [(x + R * c, y0 + (y1 - y0) * j / 3, z + R * s) for j in range(4)]
        if lip: row += [(x + (R - lip * 0.45) * c, y1 + 0.012 * m, z + (R - lip * 0.45) * s), (x + (R - lip) * c, y1 + 0.014 * m, z + (R - lip) * s)]
        G.append(row)
    r.on(bone, shell(G, t, mat, dent))


def gauges(M, n, mat=IRON):
    o = []
    for k in range(n): o += [place(p, M) for p in (stick((0, 0.09 * (k - (n - 1) / 2), 0), (-0.03, 0.09 * (k - (n - 1) / 2), 0), [(0.034, 0), (0.036, 0.012), (0.030, 0.016), (0, 0.016)], STEEL, 12), stick((0, 0.09 * (k - (n - 1) / 2), 0), (-0.03, 0.09 * (k - (n - 1) / 2), 0), [(0.030, 0), (0.030, 0.0175), (0, 0.0185)], LENS, 12))]
    return o


def scrap(rng, x0, x1, z0, z1, n, jag=0.12):
    """outlines of irregular plates side by side over x0..x1, their tops uneven"""
    out = []; x = x0; W = (x1 - x0) / n; t = z1
    for k in range(n):
        a, b = x0 + W * k - 0.02, x0 + W * (k + 1) + 0.02; t0, t1 = z1 + rng.uniform(-jag, jag), z1 + rng.uniform(-jag, jag); out.append([(a, z0 + rng.uniform(-0.02, 0.02)), (b, z0 + rng.uniform(-0.02, 0.02)), (b + rng.uniform(-0.03, 0.03), t1), (a + (b - a) * rng.uniform(0.35, 0.65), max(t0, t1) + rng.uniform(-0.02, 0.05)), (a + rng.uniform(-0.03, 0.03), t0)])
    return out


# ================================================================================================ the buggy
def buggy():
    DET[0] = 1.0; r = Rig("Junk_Buggy"); S = dict(name="Buggy", drive_T=1.2); rng = random.Random(7); r.bone("root", None, (0, 0, 0)); r.bone("body", "root", (0, 0, 0.62)); body = lambda *o: r.on("body", *o)
    fl, rl = dict(mat=YEL, style="holes", lugs=22, lug=0.018, spike=0.17), dict(mat=STEEL, style="beadlock", lugs=16, lug=0.036, skew=0.25, cover=0.42, disc=-0.35)
    axles(r, S, [("axle_f", 1.15, 0.36, 0.75, 0.36, 0.20, 0.185, True, 7, (fl, dict(fl, mat=RUST, style="slots")), ("fl", "fr")), ("axle_r", -1.15, 0.42, 0.79, 0.42, 0.33, 0.20, False, 6, (rl, dict(rl, mat=RUST)), ("rl", "rr"))])
    tl, tr = hubs(r, S); beam(r, "axle_f", 1.15, 0.36, 0.57, 0.036, 0); beam(r, "axle_r", -1.15, 0.42, 0.66, 0.042, 0.12, face=1)
    link(r, (0.80, 0.22, 0.42), "body", tl.lerp(tr, 0.35), "steer_l", 0.012, STEEL)
    N0, N1 = lambda m: V((1.42, 0.25 * m, 0.42)), lambda m: V((1.38, 0.25 * m, 0.62))
    L1, L2, L3 = lambda m: V((0.72, 0.46 * m, 0.34)), lambda m: V((-0.54, 0.57 * m, 0.34)), lambda m: V((-1.42, 0.38 * m, 0.50))
    U1, U2, U3 = lambda m: V((0.68, 0.50 * m, 0.80)), lambda m: V((-0.54, 0.62 * m, 0.88)), lambda m: V((-1.46, 0.40 * m, 0.90))
    A1, A2 = lambda m: V((0.20, 0.45 * m, 1.52)), lambda m: V((-0.58, 0.47 * m, 1.60))
    for m in (1, -1):
        joint(r, [(N0(m), L1(m)), (L1(m), L2(m)), (L2(m), L3(m)), (N1(m), U1(m)), (U1(m), U2(m)), (U2(m), U3(m)), (N0(m), N1(m)), (L1(m), U1(m)), (L2(m), U2(m)), (L3(m), U3(m)), (U1(m), A1(m)), (A1(m), A2(m)), (A2(m), U3(m))], 0.024)
        joint(r, [(L1(m), U2(m)), (L2(m), U3(m)), (U1(m).lerp(U2(m), 0.42), A1(m).lerp(A2(m), 0.55))], 0.017)
        body(pipe([U2(m), V((-0.57, 0.62 * m, 1.24)), V((-0.58, 0.57 * m, 1.50)), A2(m)], 0.026, IRON, 9))
    joint(r, [(N0(1), N0(-1)), (N1(1), N1(-1)), (L1(1), L1(-1)), (U1(1), U1(-1)), (L2(1), L2(-1)), (A1(1), A1(-1)), (A2(1), A2(-1)), (L3(1), L3(-1)), (U3(1), U3(-1)), (U2(1), U2(-1))], 0.022)
    joint(r, [(A1(1), A2(-1)), (A1(-1), A2(1)), (A2(1), U2(-1).lerp(A2(-1), 0.1))], 0.015)
    # ---- the springs, the arms, the axles' ties
    for m in (1, -1):
        t = V((1.10, 0.47 * m, 0.80)); joint(r, [(U1(m).lerp(N1(m), 0.35), t), (L1(m).lerp(N0(m), 0.45), t)], 0.016); shock(r, (1.15, 0.45 * m, 0.40), "axle_f", t, "body", 0.045, 0.008, 6, YEL); link(r, L1(m) + V((0, 0.02 * m, 0.03)), "body", (1.13, 0.50 * m, 0.36), "axle_f", 0.017)
        shock(r, (-1.26, 0.50 * m, 0.44), "axle_r", (-1.40, 0.45 * m, 0.90), "body", 0.055, 0.010, 6, YEL); r.on("axle_r", bar((-1.15, 0.50 * m, 0.43), (-1.28, 0.50 * m, 0.43), 0.05, 0.05)); link(r, (-0.54, 0.50 * m, 0.38), "body", (-1.13, 0.52 * m, 0.40), "axle_r", 0.022)
    link(r, (-0.62, 0.0, 0.55), "body", (-0.95, 0, 0.43), "axle_r", 0.028, STEEL)
    # ---- the nose: a bent bonnet, side sheets, a belly plate
    up = V((0, 0, 0.028)); body(quad(U1(1) + up, N1(1) + up, N1(-1) + up, U1(-1) + up, 0.004, YEL, crown=0.05, dent=0.010, step=0.12), quad(N0(1), L1(1), L1(-1), N0(-1), 0.004, IRON), front([(-0.27, 0.42), (0.27, 0.42), (0.26, 0.64), (-0.26, 0.64)], 1.425, 0.005, RUST, step=0.12))
    for m in (1, -1): o = V((0, 0.024 * m, 0)); body(patch([N0(m) + o, L1(m) + o, U1(m) + o, N1(m) + o], 0.004, YEL if m > 0 else RED, n=(0, m, 0), weld=False, bolt=0.17, dent=0.006))
    body(patch([(0.98, -0.16, 0.795), (1.28, -0.20, 0.700), (1.30, 0.05, 0.700), (1.05, 0.12, 0.785)], 0.006, RUST, n=(0.2, 0, 1), dent=0), [spike((0.80 + 0.13 * k, 0, 0.835 - 0.035 * k), (0.25, 0, 1), 0.020, 0.11) for k in range(4)])
    # ---- the floor, the bulkhead, the dash with its gauges
    body(flat([(0.72, -0.46), (0.72, 0.46), (-0.54, 0.57), (-0.54, -0.57)], 0.325, 0.005, CHEQ), pane([(-0.60, -0.56, 0.34), (-0.60, 0.56, 0.34), (-0.60, 0.60, 0.88), (-0.60, 0.48, 1.12), (-0.60, -0.48, 1.12), (-0.60, -0.60, 0.88)], 0.004, STEEL, dent=0.006),
         pane([(0.60, -0.47, 0.66), (0.60, 0.47, 0.66), (0.56, 0.48, 0.90), (0.56, -0.48, 0.90)], 0.004, IRON), gauges(T4((0.555, 0.27, 0.80)), 3), bar((0.70, 0.27, 0.36), (0.62, 0.27, 0.42), 0.30, 0.012, CHEQ), [bar((0.66, 0.27 + 0.09 * k, 0.36), (0.58, 0.27 + 0.09 * k, 0.50), 0.05, 0.014, STEEL) for k in (-1, 0, 1)])
    way = V((-0.85, 0, 0.52)).normalized(); c = V((0.27, 0.27, 0.87)); body(steering(c, way, 0.165), tube([c, V((0.60, 0.27, 0.67))], 0.016, STEEL), tube([(0.12, 0.0, 0.33), (0.14, 0.0, 0.62)], 0.010, STEEL, 6), stick((0.14, 0, 0.60), (0.142, 0, 0.66), [(0, 0), (0.022, 0.01), (0.026, 0.03), (0.018, 0.055), (0, 0.06)], VINYL, 10), bar((0.02, 0.0, 0.34), (0.26, 0.0, 0.34), 0.12, 0.10, IRON))
    for y in (0.28, -0.28): body(seat((-0.18, y, 0.50), 0.44, 0.60, 0.24, VINYL if y > 0 else CANVAS, legs=0.17))
    r.bone("seat_driver", "body", (-0.18, 0.28, 0.50)); r.bone("seat_gunner", "body", (-0.18, -0.28, 0.50))
    # ---- the sides: the left one is the piece that comes off
    r.bone("door", "body", (0.62, 0.545, 0.60)); r.moving.add("door"); o = lambda x, z: V((x, 0.545 + (0.62 - x) * 0.095, z))
    D = [o(0.60, 0.40), o(-0.46, 0.38), o(-0.48, 0.80), o(-0.20, 0.93), o(0.22, 0.90), o(0.60, 0.80)]; r.on("door", pane(D, 0.005, BLU, dent=0.007), bolts([(p.lerp(o(0.05, 0.62), 0.07) + V((0, 0.004, 0)), (0, 1, 0)) for p in J.split(D, 0.22)], 0.012), patch([o(-0.05, 0.42) + V((0, 0.007, 0)), o(-0.44, 0.44) + V((0, 0.007, 0)), o(-0.40, 0.70) + V((0, 0.007, 0)), o(-0.12, 0.64) + V((0, 0.007, 0))], 0.006, RUST, n=(0, 1, 0), dent=0),
        [drum(o(0.61, z) - V((0, 0.02, 0.04)), o(0.61, z) + V((0, -0.02, 0.04)), 0.014, STEEL, 8) for z in (0.48, 0.72)], bar(o(-0.30, 0.78) + V((0, 0.03, 0)), o(-0.42, 0.78) + V((0, 0.03, 0)), 0.02, 0.02, STEEL))
    q = lambda x, z: V((x, -0.545 - (0.62 - x) * 0.095, z)); body(patch([q(0.64, 0.40), q(0.02, 0.36), q(0.05, 0.84), q(0.62, 0.78)], 0.005, HAZ, n=(0, -1, 0), bolt=0.2, weld=False, dent=0.007), patch([q(0.10, 0.37), q(-0.52, 0.36), q(-0.50, 0.98), q(-0.18, 1.04), q(0.08, 0.90)], 0.007, CORR, n=(0, -1, 0), dent=0.004))
    # ---- the roof: scrap over the bars, a roll, lamps; a net at the driver's side
    body(patch([(0.24, 0.40, 1.555), (0.22, -0.44, 1.555), (-0.22, -0.47, 1.595), (-0.26, 0.45, 1.60)], 0.005, RED, n=(0, 0, 1), bolt=0.2, weld=False, dent=0.010), patch([(-0.18, 0.49, 1.607), (-0.20, -0.30, 1.607), (-0.62, -0.46, 1.632), (-0.60, 0.46, 1.632)], 0.006, CORR, n=(0, 0, 1), dent=0.004), roll((-0.44, -0.42, 1.715), (-0.44, 0.44, 1.715), 0.075))
    for y in (-0.33, -0.11, 0.11, 0.33): body(lamp((0.27, y, 1.625), (1, 0, 0.0), 0.062, cage=False, mat=IRON), tube([(0.23, y, 1.53), (0.24, y, 1.60)], 0.010, IRON, 6))
    body(net(lambda u, v: U1(1).lerp(U2(1), 0.45 + 0.52 * u).lerp(A1(1).lerp(A2(1), 0.12 + 0.80 * u), 0.10 + 0.88 * v) + V((0, 0.02 * math.sin(PI * u) * math.sin(PI * v) + 0.01, 0)), 6, 6, 0.0042))
    # ---- the front: a hoop, a striped ram, spikes, chains, lamps
    for m in (1, -1): joint(r, [(N0(m), V((1.60, 0.30 * m, 0.42))), (N1(m), V((1.58, 0.30 * m, 0.80)))], 0.020); body(lamp((1.50, 0.36 * m, 0.72), (1, 0, 0), 0.085, mat=STEEL), bar((1.58, 0.30 * m, 0.74), (1.48, 0.36 * m, 0.64), 0.03, 0.01))
    body(pipe([(1.60, -0.56, 0.40), (1.60, -0.55, 0.72), (1.59, -0.40, 0.84), (1.59, 0.40, 0.84), (1.60, 0.55, 0.72), (1.60, 0.56, 0.40)], 0.026, IRON, 9), patch([(1.63, -0.66, 0.35), (1.63, 0.66, 0.37), (1.63, 0.64, 0.57), (1.63, -0.63, 0.55)], 0.010, HAZ, n=(1, 0, 0), bolt=0.24, dent=0.008))
    for y, L in ((-0.55, 0.15), (-0.28, 0.17), (0, 0.17), (0.28, 0.17), (0.55, 0.14)): body(spike((1.635, y, 0.46), (1, 0.12 * y, 0), 0.032, L))
    body(links(sag((1.62, -0.40, 0.83), (1.62, 0.40, 0.83), 0.13), 0.05, 0.0065), links(sag((1.62, 0.50, 0.775), (1.62, 0.02, 0.84), 0.16), 0.05, 0.0065))
    # ---- mudguards: small ones that steer, scrap ones over the paddles
    for m, s in ((1, "steer_l"), (-1, "steer_r")):
        arch(r, s, 1.15, 0.36, 0.415, 0.66 * m, 0.87 * m, 35, 160, RED if m > 0 else BLU, 0.004, 0.03); r.on(s, tube([(1.15, 0.63 * m, 0.40), (1.15, 0.635 * m, 0.60), (1.17, 0.70 * m, 0.772)], 0.011, IRON, 6), tube([(1.10, 0.63 * m, 0.40), (0.95, 0.635 * m, 0.56), (0.90, 0.70 * m, 0.69)], 0.011, IRON, 6))
        arch(r, "body", -1.15, 0.44, 0.56, 0.62 * m, 0.98 * m, 28, 150, CORR if m > 0 else YEL, 0.005, 0.05, facets=7, dent=0.006); joint(r, [(U3(m).lerp(U2(m), 0.22), V((-1.36, 0.80 * m, 0.945))), (U3(m).lerp(U2(m), 0.72), V((-0.90, 0.80 * m, 0.925)))], 0.014)
        # ---- a step bar between the wheels
        body(pipe([L1(m) + V((-0.06, 0, 0)), V((0.52, 0.72 * m, 0.33)), V((0.30, 0.80 * m, 0.33)), V((-0.30, 0.82 * m, 0.33)), V((-0.46, 0.76 * m, 0.34)), L2(m) + V((0.04, 0, 0))], 0.021, IRON, 8)); joint(r, [(V((0.05, 0.50 * m, 0.34)), V((0.05, 0.81 * m, 0.33)))], 0.015)
    body(flat([(0.34, -0.55), (0.34, -0.80), (-0.40, -0.82), (-0.42, -0.60)], 0.355, 0.004, CHEQ), can(T4((-0.05, -0.72, 0.36)) @ Rz(PI / 2), RED), can(T4((-0.05 - 0.01, -0.72, 0.36)) @ T4((-0.36, 0, 0)) @ Rz(PI / 2), OLI))
    for x in (-0.05, -0.41): body(shell([[(x + e, y, z) for e in (-0.02, 0.02)] for y, z in ((-0.62, 0.62), (-0.70, 0.62), (-0.81, 0.62), (-0.815, 0.50), (-0.81, 0.36))], 0.004, CANVAS))
    # ---- the engine, its pipes, the radiator behind it, the tank
    E = T4((-1.02, 0, 0.80)) @ Rz(PI); col = [V((-1.24, -0.50, 0.70)), V((-1.24, 0.50, 0.70))]; body(engine(E, "stacks", [E.inverted() @ c for c in col], 0.95, fan=True))
    for m, n in ((1, "exhaust_l"), (-1, "exhaust_r")):
        c = V((-1.24, 0.50 * m, 0.70)); r.bone(n, "body", c); P = [c + V((0.03, 0, 0)), c + V((-0.14, 0.01 * m, 0.02)), V((-1.58, 0.50 * m, 0.86)), V((-1.70, 0.47 * m, 1.20))]; r.on(n, stackpipe(P, 0.040, 0.10), stick(c + V((0.05, 0, 0)), c - V((0.06, 0, 0)), [(0, 0), (0.05, 0), (0.05, 0.03), (0.042, 0.10), (0, 0.10)], RUST, 12)); S.setdefault("exhaust", {})[n] = V((-1.722, 0.462 * m, 1.42))
    body([bar((-0.80, 0.0, 0.62), (-0.80, 0.44 * m, 0.62), 0.05, 0.03) for m in (1, -1)], [bar((-1.24, 0.0, 0.62), (-1.24, 0.40 * m, 0.60), 0.05, 0.03) for m in (1, -1)], radiator(T4((-1.60, 0, 0.60)), 0.62, 0.46), pipe([(-1.58, 0.18, 1.02), (-1.45, 0.20, 1.12), (-1.36, 0.08, 1.06)], 0.022, RUBBER, 8), pipe([(-1.58, -0.18, 0.66), (-1.48, -0.22, 0.62), (-1.36, -0.10, 0.72)], 0.022, RUBBER, 8))
    joint(r, [(L3(m), V((-1.62, 0.33 * m, 0.60))) for m in (1, -1)] + [(U3(m), V((-1.62, 0.33 * m, 1.02))) for m in (1, -1)], 0.014)
    body(drum((-0.74, 0.40, 1.06), (-0.74, -0.40, 1.06), 0.115, RED, 18), [K.tube([(-0.74 + 0.122 * math.cos(q), y, 1.06 + 0.122 * math.sin(q)) for q in [2 * PI * k / 16 for k in range(17)]], 0.007, STEEL, 5) for y in (-0.26, 0.26)], drum((-0.70, 0.12, 1.16), (-0.69, 0.12, 1.205), 0.028, STEEL, 10))
    # ---- the back bumper, tail lamps
    body(pipe([L3(1), V((-1.72, 0.44, 0.52)), V((-1.84, 0.34, 0.54)), V((-1.84, -0.34, 0.54)), V((-1.72, -0.44, 0.52)), L3(-1)], 0.024, IRON, 9), patch([(-1.865, -0.40, 0.46), (-1.865, 0.40, 0.44), (-1.865, 0.38, 0.62), (-1.865, -0.39, 0.60)], 0.006, RUST, n=(-1, 0, 0), dent=0.006), [spike((-1.87, y, 0.53), (-1, 0, 0.1), 0.026, 0.12) for y in (-0.27, 0, 0.27)], [lamp((-1.86, 0.46 * m, 0.60), (-1, 0, 0), 0.042, cage=False, mat=RED) for m in (1, -1)])
    # ---- the gun on a swinging arm from the dash
    G = V((0.52, -0.28, 1.05)); joint(r, [(U1(-1).lerp(U1(1), 0.22), G - V((0, 0, 0.10))), (U1(-1).lerp(A1(-1), 0.30), G - V((0, 0, 0.12)))], 0.018); r.bone("gun_yaw", "body", G - V((0, 0, 0.08))); r.bone("gun_pitch", "gun_yaw", G); g, mz = gun(1.22, 0.86); r.on("gun_pitch", [place(p, T4(G)) for p in g]); S["muzzle"] = mz
    r.on("gun_yaw", drum(G - V((0, 0, 0.12)), G - V((0, 0, 0.055)), 0.034, STEEL, 12), [bar(G + V((0, 0.075 * m, -0.085)), G + V((0, 0.075 * m, 0.02)), 0.012, 0.05) for m in (1, -1)], bar(G + V((0, -0.08, -0.085)), G + V((0, 0.08, -0.085)), 0.05, 0.014))
    r.flag("flag_a", "body", (-1.50, -0.42, 2.30), 0.72, 0.44, CLOTH, pole=(-1.46, -0.40, 0.88)); r.flag("flag_b", "body", (-1.49, 0.41, 2.02), 0.40, 0.17, CANVAS, pole=(-1.46, 0.40, 0.88), rag=0.7, nu=8)
    S["men"] = {"driver": man((-0.18, 0.28, 0.50), 0.22, [(0.24, 0.42, 0.90), (0.24, 0.14, 0.90)], [(0.50, 0.37, 0.33), (0.50, 0.19, 0.33)], knees=0.05), "gunner": man((-0.18, -0.28, 0.50), 0.20, [G + V((-0.37, 0.08, 0.03)), G + V((-0.37, -0.08, 0.03))], [(0.52, -0.20, 0.33), (0.52, -0.40, 0.33)], knees=0.05)}
    S["gun_arc"] = dict(yaw=[-50, 40], pitch=[-12, 35]); S["boxes"] = [("body", (0.05, 0, 0.62), (1.62, 0.60, 0.29)), ("body", (-0.20, 0, 1.24), (0.50, 0.52, 0.42)), ("body", (-1.22, 0, 0.95), (0.62, 0.56, 0.40)), ("axle_f", (1.15, 0, 0.38), (0.36, 0.88, 0.36)), ("axle_r", (-1.15, 0, 0.43), (0.42, 0.97, 0.42))]
    S["close"] = [(125, 22, (0.1, 0, 0.95), 2.6), (-60, 30, (0.1, 0, 0.95), 2.6)]; S["detail"] = [(205, 25, (-1.1, 0, 0.8), 2.6), (25, 12, (1.1, 0, 0.55), 2.4)]
    S.update(lost="wheel_fr", collapse=0.085, shake=1.0, plate=RUST); return r, S


# ================================================================================================ the pickup
def pickup():
    DET[0] = 0.75; r = Rig("Junk_Pickup"); S = dict(name="Pickup", drive_T=1.5); rng = random.Random(11); r.bone("root", None, (0, 0, 0)); r.bone("body", "root", (0, 0, 0.80)); body = lambda *o: r.on("body", *o); XF, XR = 1.62, -1.58
    a, b = dict(mat=STEEL, style="holes", lugs=20, lug=0.022), dict(mat=OLI, style="holes", lugs=18, lug=0.028, skew=0.4)
    axles(r, S, [("axle_f", XF, 0.40, 0.80, 0.40, 0.25, 0.215, True, 8, (a, dict(a, mat=RUST, style="slots", lugs=16, lug=0.030)), ("fl", "fr")), ("axle_r", XR, 0.457, 0.80, 0.457, 0.29, 0.225, False, 7, (b, dict(b, mat=YEL, style="beadlock")), ("rl", "rr"))])
    tl, tr = hubs(r, S); beam(r, "axle_f", XF, 0.40, 0.58, 0.040, 0.10, dy=0.16, face=-1); beam(r, "axle_r", XR, 0.457, 0.64, 0.048, 0.14)
    for m in (1, -1): leaf(r, XF, 0.43 * m, 0.40, 0.52, "axle_f", 4, 0.07); leaf(r, XR, 0.43 * m, 0.457, 0.62, "axle_r", 6, 0.08); shock(r, (XF - 0.12, 0.50 * m, 0.42), "axle_f", (XF - 0.16, 0.44 * m, 0.86), "body", 0.038, 0.007, 6, YEL); shock(r, (XR + 0.12, 0.54 * m, 0.47), "axle_r", (XR + 0.24, 0.48 * m, 0.84), "body", 0.038, 0.007, 6, YEL)
    link(r, (1.28, 0.36, 0.50), "body", tl.lerp(tr, 0.12), "steer_l", 0.013, STEEL); link(r, (-0.25, 0, 0.58), "body", (XR + 0.24, 0, 0.457), "axle_r", 0.035, STEEL); link(r, (0.55, 0.05, 0.56), "body", (XF - 0.20, 0.16, 0.41), "axle_f", 0.028, STEEL)
    # ---- the ladder frame
    for m in (1, -1): body(bar((2.52, 0.42 * m, 0.62), (0.9, 0.42 * m, 0.62), 0.06, 0.13), bar((0.95, 0.42 * m, 0.615), (-2.60, 0.42 * m, 0.66), 0.06, 0.13))
    for x, z in ((2.3, 0.62), (0.75, 0.58), (-0.5, 0.63), (-1.15, 0.66), (-2.1, 0.66), (-2.55, 0.66)): body(bar((x, -0.42, z), (x, 0.42, z), 0.07, 0.09))
    # ---- the bonnet, its crown and its rolled edges, the blower through it
    def hood(x, y): q = abs(y) / 0.72; return 1.185 - 0.075 * ((x - 0.98) / 1.25) ** 1.6 + 0.045 * (1 - q * q) - 0.05 * max(0.0, (q - 0.86) / 0.14) ** 2 + 0.018 * (0.30 < q < 0.42)
    XS = [0.98 + 1.27 * k / 12 for k in range(13)]; YS = [-0.72, -0.68, -0.62, -0.52, -0.42, -0.30, -0.22, -0.10, 0, 0.10, 0.22, 0.30, 0.42, 0.52, 0.62, 0.68, 0.72]; body(shell([[(x, y, hood(x, y)) for y in YS] for x in XS], 0.005, RED, dent=0.010))
    body(patch([(1.72, -0.62, hood(1.72, 0.6) + 0.018), (2.16, -0.58, hood(2.16, 0.6) + 0.015), (2.12, -0.22, hood(2.12, 0.2) + 0.012), (1.78, -0.26, hood(1.78, 0.2) + 0.016)], 0.006, RUST, n=(0.1, 0, 1), dent=0.003), [spike((1.86 + 0.09 * k, -0.42, hood(1.9, 0.4) + 0.01), (0.2, 0, 1), 0.020, 0.10) for k in range(3)])
    E = T4((1.52, 0, 0.86)); col = [V((1.30, 0.42, 0.66)), V((1.30, -0.42, 0.66))]; body(engine(E, "blower", [E.inverted() @ c for c in col], 0.88, fan=True), radiator(T4((2.16, 0, 0.66)), 1.00, 0.46)); body(shell([[(1.585 + p * 0.285 * c_, p * 0.205 * s_, hood(1.585 + p * 0.285 * c_, p * 0.205 * s_) + 0.004 + h) for h, p in ((-0.02, 1.0), (0.022, 1.0), (0.022, 1.18), (-0.004, 1.24))] for c_, s_ in [(max(-1, min(1, 1.35 * math.cos(q))), max(-1, min(1, 1.35 * math.sin(q)))) for q in [2 * PI * k / 20 for k in range(20)]]], 0.004, RUBBER, closed=True), pane([(1.585 + 0.29 * c_, 0.21 * s_, hood(1.585, 0) - 0.002) for c_, s_ in [(max(-1, min(1, 1.35 * math.cos(q))), max(-1, min(1, 1.35 * math.sin(q)))) for q in [2 * PI * k / 20 for k in range(20)]]], 0.022, IRON, dent=0))
    for m in (1, -1): body(pipe([col[0 if m > 0 else 1], V((1.18, 0.44 * m, 0.56)), V((0.6, 0.54 * m, 0.50)), V((-0.40, 0.55 * m, 0.50)), V((-0.60, 0.62 * m, 0.52))], 0.036, RUST, 9))
    # ---- the front wings: a rolled shoulder, a side cut round the wheel, a flare welded on, a liner behind
    for m in (1, -1):
        top = lambda x: 1.165 - 0.085 * ((x - 0.98) / 1.45) ** 1.6 - 0.07 * max(0.0, (x - 2.2) / 0.22) ** 2; XW = [0.98 + 1.44 * k / 12 for k in range(13)]; c = [BLU, RED][m > 0]
        body(shell([[(x, 0.70 * m, top(x) - 0.045), (x, 0.735 * m, top(x) - 0.010), (x, 0.80 * m, top(x)), (x, 0.86 * m, top(x) - 0.010), (x, 0.905 * m, top(x) - 0.040), (x, 0.925 * m, top(x) - 0.10), (x, 0.93 * m, top(x) - 0.17)] for x in XW], 0.004, c, dent=0.006)); A = arc(XF, 0.42, 0.525, 172, 8, 14)
        body(side([(0.98, 0.52), (1.09, 0.50)] + A + [(2.20, 0.50), (2.42, 0.58), (2.42, top(2.42) - 0.165)] + [(x, top(x) - 0.165) for x in (2.2, 1.9, 1.6, 1.3, 0.98)], 0.93 * m, 0.004, c, dent=0.006, step=0.17)); arch(r, "body", XF, 0.42, 0.535, 0.92 * m, 1.02 * m, 6, 174, RUST, 0.005, 0.02); arch(r, "body", XF, 0.42, 0.54, 0.50 * m, 0.925 * m, 4, 176, IRON, 0.004)
        body(side([(1.075, 0.50)] + arc(XF, 0.42, 0.54, 176, 4, 12) + [(2.17, 0.50), (2.30, 0.60), (2.30, 1.02), (0.98, 1.08), (0.98, 0.52)], 0.505 * m, 0.004, IRON)); body(side([(2.25, 0.96), (2.42, 0.96), (2.428, hood(2.25, 0.7) - 0.075), (2.413, hood(2.25, 0.7) - 0.035), (2.38, hood(2.25, 0.7) - 0.012), (2.25, hood(2.25, 0.7) - 0.004)], 0.692 * m, 0.012, c, dent=0)); body(pane([(2.42, y * m, top(2.42) + z) for y, z in ((0.70, -0.045), (0.735, -0.010), (0.80, 0.0), (0.86, -0.010), (0.905, -0.040), (0.925, -0.10), (0.93, -0.17))] + [(2.42, 0.93 * m, 0.58), (2.42, 0.62 * m, 0.58), (2.42, 0.62 * m, top(2.42) - 0.045)], 0.004, c), lamp((2.445, 0.775 * m, 0.80), (1, 0, 0), 0.095))
        body(bolts([(V((XF + 0.535 * math.cos(q), 0.972 * m, 0.42 + 0.535 * math.sin(q))), (math.cos(q), 0, math.sin(q))) for q in [0.25 + 0.33 * k for k in range(9)]], 0.010))
    body(front([(-0.64, 0.58), (0.64, 0.58), (0.64, 0.66), (-0.64, 0.66)], 2.42, 0.005, RED), shell([[(x, y, 0.965 if z is None else hood(2.25, y) + z) for y in YS[1:-1]] for x, z in ((2.425, None), (2.43, -0.075), (2.415, -0.035), (2.38, -0.012), (2.262, -0.002))], 0.005, RED, dent=0.004), [bar((2.415, y, 0.64), (2.41, y, 1.0), 0.030, 0.030, IRON) for y in [-0.56 + 0.14 * k for k in range(9)]], [bar((2.43, -0.62, z), (2.43, 0.62, z), 0.02, 0.035, RUST) for z in (0.75, 0.88)])
    # ---- the ram: a beam on struts, spikes, a hoop over it
    body(K.box((0.12, 1.96, 0.20), (2.62, 0, 0.46), RUST, bevel=0.012), patch([(2.69, -0.94, 0.45), (2.69, -0.10, 0.45), (2.69, -0.14, 0.67), (2.69, -0.92, 0.68)], 0.010, HAZ, n=(1, 0, 0), bolt=0.2, dent=0.005), patch([(2.69, -0.04, 0.44), (2.69, 0.95, 0.46), (2.69, 0.93, 0.66), (2.69, -0.02, 0.69)], 0.010, STEEL, n=(1, 0, 0), dent=0.006))
    for m in (1, -1): body(bar((2.48, 0.42 * m, 0.60), (2.62, 0.42 * m, 0.57), 0.08, 0.12), bar((2.20, 0.42 * m, 0.50), (2.58, 0.70 * m, 0.48), 0.05, 0.05), pipe([(2.62, 0.58 * m, 0.64), (2.66, 0.58 * m, 0.92), (2.60, 0.50 * m, 1.14), (2.60, 0.0, 1.17)], 0.030, IRON, 9), bar((2.65, 0.57 * m, 0.96), (2.42, 0.60 * m, 0.98), 0.03, 0.03), spike((2.60, 0.97 * m, 0.56), (0.25, m, 0), 0.036, 0.13))
    for y in (-0.80, -0.48, -0.16, 0.16, 0.48, 0.80): body(spike((2.69, y, 0.56), (1, 0, 0.0), 0.036, 0.15))
    body(pipe([(2.655, -0.58, 0.90), (2.67, 0, 0.91), (2.655, 0.58, 0.90)], 0.022, IRON, 8), links(sag((2.66, -0.56, 0.90), (2.66, 0.20, 0.90), 0.10), 0.055, 0.0075))
    # ---- the cab: floor, bulkhead, back, posts, a crowned roof
    BL, RF = 1.20, 1.80; body(flat([(1.0, -0.90), (1.0, 0.90), (-0.60, 0.90), (-0.60, -0.90)], 0.585, 0.006, CHEQ), front([(-0.90, 0.58), (0.90, 0.58), (0.90, 1.17), (-0.90, 1.17)], 1.0, 0.005, IRON), quad((0.99, -0.90, 1.165), (0.99, 0.90, 1.165), (0.86, 0.90, 1.205), (0.86, -0.90, 1.205), 0.005, RED))
    body(pane([(-0.62, -0.92, 0.58), (-0.62, 0.92, 0.58), (-0.62, 0.92, 1.20), (-0.60, 0.80, 1.77), (-0.60, -0.80, 1.77), (-0.62, -0.92, 1.20)], 0.005, RED, holes=[[(-0.61, -0.52, 1.32), (-0.61, 0.52, 1.32), (-0.605, 0.46, 1.64), (-0.605, -0.46, 1.64)]], dent=0.006), [bar((-0.63, y, 1.29), (-0.62, y, 1.67), 0.022, 0.022) for y in (-0.36, -0.18, 0, 0.18, 0.36)], bar((-0.635, -0.56, 1.48), (-0.635, 0.56, 1.48), 0.03, 0.008))
    for m in (1, -1):
        body(quad((0.98, 0.93 * m, 0.52), (0.80, 0.93 * m, 0.52), (0.80, 0.93 * m, BL), (0.98, 0.93 * m, BL - 0.03), 0.005, RED if m > 0 else BLU), quad((-0.30, 0.93 * m, 0.52), (-0.64, 0.93 * m, 0.52), (-0.64, 0.93 * m, BL), (-0.30, 0.93 * m, BL), 0.005, RED), quad((-0.30, 0.93 * m, BL), (-0.64, 0.93 * m, BL), (-0.62, 0.80 * m, 1.76), (-0.30, 0.80 * m, 1.77), 0.005, RED), bar((0.80, 0.915 * m, 0.555), (-0.30, 0.915 * m, 0.555), 0.05, 0.07, RUST))
        body(bar((0.90, 0.895 * m, BL - 0.01), (0.44, 0.775 * m, 1.765), 0.05, 0.065, RED), bar((0.46, 0.785 * m, 1.765), (-0.62, 0.795 * m, 1.765), 0.05, 0.05, RED), bar((-0.33, 0.915 * m, BL), (-0.33, 0.80 * m, 1.76), 0.05, 0.06, RED))
    body(bar((0.45, -0.79, 1.765), (0.45, 0.79, 1.765), 0.05, 0.05, RED)); RX = [0.52, 0.47, 0.36, 0.15, -0.08, -0.30, -0.50, -0.60, -0.645]; RY = [-0.835, -0.80, -0.70, -0.48, -0.24, 0, 0.24, 0.48, 0.70, 0.80, 0.835]; rz_ = lambda x, y: RF + 0.035 - 0.045 * (y / 0.80) ** 2 - 0.035 * max(0, abs(y) - 0.70) / 0.13 - 0.04 * max(0, (x - 0.40) / 0.12) ** 2 - 0.02 * max(0, (-0.55 - x) / 0.1); body(shell([[(x, y, rz_(x, y)) for y in RY] for x in RX], 0.005, RED, dent=0.012))
    # ---- the windscreen: bars before the driver, a plate with a slit before the other seat
    w = lambda y, q: V((0.905 - 0.455 * q, y * (0.90 - 0.115 * q), BL - 0.02 + 0.575 * q)); body([tube([w(y, 0.0) + V((0.02, 0, 0)), w(y, 1.0) + V((0.02, 0, 0))], 0.011, IRON, 6) for y in (0.90, 0.75, 0.60, 0.45, 0.30, 0.15)], [tube([w(0.08, q) + V((0.03, 0, 0)), w(0.97, q) + V((0.03, 0, 0))], 0.011, IRON, 6) for q in (0.3, 0.72)], bar(w(0.03, 0), w(0.03, 1.0), 0.05, 0.05, RUST))
    o = V((0.024, 0, 0.018)); body(patch([w(-1.0, -0.02) + o, w(0.05, -0.02) + o, w(0.05, 1.0) + o, w(-1.0, 1.0) + o], 0.008, RUST, n=(0.78, 0, 0.62), bolt=0.17, dent=0.006, step=0.12, holes=[[w(-0.86, 0.52) + o, w(-0.12, 0.52) + o, w(-0.12, 0.70) + o, w(-0.86, 0.70) + o]]), pane([w(-0.9, 0.73) + o * 1.4, w(-0.06, 0.73) + o * 1.4, w(-0.06, 0.70) + V((0.10, 0, 0.02)), w(-0.9, 0.70) + V((0.10, 0, 0.02))], 0.005, STEEL, dent=0))
    body([lamp((0.50, y, 1.895), (1, 0, 0), 0.070, cage=False, mat=IRON) for y in (-0.52, -0.18, 0.18, 0.52)], tube([(0.44, -0.66, 1.845), (0.44, 0.66, 1.845)], 0.014, IRON, 7), [tube([(0.44, y, 1.80), (0.45, y, 1.87)], 0.010, IRON, 6) for y in (-0.52, -0.18, 0.18, 0.52)])
    # ---- inside: the dash, the wheel, the bench of two seats, the levers
    body(shell([[(x, y, z) for y in (-0.88, -0.45, 0, 0.45, 0.88)] for x, z in ((0.88, 1.17), (0.70, 1.15), (0.655, 1.11), (0.66, 0.98), (0.74, 0.90), (0.95, 0.88))], 0.006, OLI), gauges(T4((0.652, 0.38, 1.045)), 3), K.box((0.10, 0.34, 0.16), (0.70, -0.42, 0.86), IRON, bevel=0.01))
    way = V((-0.80, 0, 0.60)).normalized(); c = V((0.44, 0.40, 1.07)); body(steering(c, way, 0.19), tube([c, V((0.85, 0.40, 0.76))], 0.018, STEEL), [bar((0.90, 0.40 + 0.11 * k, 0.60), (0.80, 0.40 + 0.11 * k, 0.76), 0.06, 0.014, STEEL) for k in (-1, 0, 1)], tube([(0.42, 0.05, 0.59), (0.40, 0.05, 0.80), (0.30, 0.06, 1.00)], 0.010, STEEL, 6), stick((0.303, 0.06, 0.99), (0.29, 0.062, 1.05), [(0, 0), (0.02, 0.01), (0.026, 0.03), (0.02, 0.055), (0, 0.062)], VINYL, 10), bar((0.30, 0.05, 0.60), (0.62, 0.05, 0.60), 0.24, 0.06, IRON))
    for y, mt in ((0.40, VINYL), (-0.40, CANVAS)): body(seat((-0.08, y, 0.84), 0.50, 0.58, 0.20, mt, legs=0.25, head=False))
    r.bone("seat_driver", "body", (-0.08, 0.40, 0.84))
    # ---- the doors: the left one is the piece that comes off
    r.bone("door", "body", (0.80, 0.93, 0.90)); r.moving.add("door")
    for m, bn, c in ((1, "door", OLI), (-1, "body", RED)):
        dd = r.on; D = lambda x, z: V((x, (0.935 if z <= BL else 0.935 - (z - BL) * 0.235) * m, z)); dd(bn, quad(D(0.79, 0.60), D(-0.29, 0.60), D(-0.29, BL), D(0.79, BL - 0.01), 0.005, c, crown=0.022 * m, dent=0.008, step=0.16), quad(D(0.77, 0.62) - V((0, 0.045 * m, 0)), D(-0.27, 0.62) - V((0, 0.045 * m, 0)), D(-0.27, BL - 0.01) - V((0, 0.045 * m, 0)), D(0.77, BL - 0.02) - V((0, 0.045 * m, 0)), 0.004, IRON))
        fr = [D(0.79, BL), D(0.43, 1.735), D(-0.28, 1.735), D(-0.28, BL)]; dd(bn, [bar(p, q, 0.035, 0.035, c) for p, q in zip(fr, fr[1:])], bar(D(0.79, BL - 0.01) - V((0, 0.022 * m, 0)), D(-0.29, BL - 0.01) - V((0, 0.022 * m, 0)), 0.055, 0.022, c), bar(D(0.79, 0.61) - V((0, 0.022 * m, 0)), D(-0.29, 0.61) - V((0, 0.022 * m, 0)), 0.045, 0.022, c), [bar(D(x, 0.61) - V((0, 0.022 * m, 0)), D(x, BL - 0.01) - V((0, 0.022 * m, 0)), 0.045, 0.02, c) for x in (0.78, -0.28)])
        e = V((0, 0.024 * m, 0)); dd(bn, patch([D(0.60, 1.27) + e, D(-0.27, 1.24) + e, D(-0.27, 1.50) + e, D(0.20, 1.53) + e, D(0.50, 1.46) + e], 0.006, RUST if m > 0 else CORR, n=(0, m, 0.2), dent=0.004, bolt=0.2, weld=False), [bar(D(x, 1.48) + e * 0.6, D(x - 0.02, 1.74) + e * 0.6, 0.018, 0.018) for x in (0.12, -0.06)], bar(D(-0.12, 1.12) + V((0, 0.035 * m, 0)), D(-0.24, 1.12) + V((0, 0.035 * m, 0)), 0.03, 0.02, STEEL), [bar(D(x, 1.12), D(x, 1.12) + V((0, 0.035 * m, 0)), 0.016, 0.016, STEEL) for x in (-0.13, -0.23)], [drum(D(0.80, z) - V((0, 0, 0.05)), D(0.80, z) + V((0, 0, 0.05)), 0.016, STEEL, 8) for z in (0.74, 1.08)])
        dd(bn, patch([D(0.62, 0.68) + e * 1.45, D(0.05, 0.66) + e * 1.45, D(0.08, 1.02) + e * 1.45, D(0.56, 1.07) + e * 1.45], 0.007, YEL if m > 0 else RUST, n=(0, m, 0), bolt=0.19, weld=False, dent=0.004)); mm = D(0.80, 1.28) + V((0.02, 0.13 * m, 0)); dd(bn, tube([D(0.76, 1.20), mm], 0.008, IRON, 6), K.box((0.025, 0.12, 0.19), mm - V((0, 0, 0.07)), IRON, bevel=0.008), K.box((0.006, 0.10, 0.165), mm - V((0.014, 0, 0.058)), LENS))
    # ---- the bed: a plate floor notched for the wheels, sides cut round them, tubs, a tailgate on chains
    A = arc(XR, 0.46, 0.60, 172, 8, 14); body(flat([(-0.70, -0.90), (-0.70, 0.90), (XR + 0.62, 0.90), (XR + 0.62, 0.60), (XR - 0.62, 0.60), (XR - 0.62, 0.90), (-2.62, 0.90), (-2.62, -0.90), (XR - 0.62, -0.90), (XR - 0.62, -0.60), (XR + 0.62, -0.60), (XR + 0.62, -0.90)], 0.87, 0.006, CHEQ), front([(-0.90, 0.60), (0.90, 0.60), (0.90, 1.30), (-0.90, 1.30)], -0.70, 0.005, OLI))
    for m in (1, -1):
        c = [OLI, RED][m > 0]; body(side([(-0.70, 0.60)] + [(x, z) for x, z in reversed(A)] + [(-2.64, 0.60), (-2.64, 1.30), (-0.70, 1.30)], 0.93 * m, 0.005, c, dent=0.008, step=0.18)); body(bar((-0.70, 0.93 * m, 1.31), (-2.64, 0.93 * m, 1.31), 0.05, 0.035, c)); arch(r, "body", XR, 0.46, 0.61, 0.92 * m, 1.03 * m, 6, 174, RUST, 0.005, 0.02); arch(r, "body", XR, 0.46, 0.605, 0.605 * m, 0.925 * m, 2, 178, IRON, 0.004); body(side(arc(XR, 0.46, 0.605, 178, 2, 14), 0.605 * m, 0.004, IRON), [K.box((0.04, 0.03, 0.62), (x, 0.945 * m, 0.66), c, bevel=0.006) for x in (-0.78, -2.50)])
    for m in (1, -1): body([p for q in scrap(rng, -2.60, -0.74, 1.16, 1.50, 5) for p in patch([V((a_, (0.965 + 0.10 * (z - 1.16)) * m, z)) for a_, z in q], 0.006, rng.choice([RUST, CORR, STEEL, YEL, RUST]), n=(0, m, 0), dent=0.008, bolt=0.24, weld=False)], [spike((-0.95 - 0.33 * k, 0.99 * m, 1.36), (0, m, 0.15), 0.026, 0.14) for k in range(5)], [bar((x, 0.94 * m, 1.18), (x, 0.965 * m, 1.52), 0.04, 0.02) for x in (-0.9, -1.65, -2.4)])
    body(quad((-2.66, 0.90, 0.88), (-2.66, -0.90, 0.88), (-2.72, -0.88, 1.32), (-2.72, 0.88, 1.32), 0.006, YEL, dent=0.012), [bar((-2.67, y, 0.89), (-2.725, y, 1.31), 0.05, 0.02, YEL) for y in (-0.7, 0, 0.7)], patch([(-2.735, 0.20, 1.02), (-2.735, -0.62, 1.00), (-2.76, -0.55, 1.36), (-2.76, 0.10, 1.40)], 0.006, RUST, n=(-1, 0, 0), dent=0.005), [links(sag((-2.62, 0.92 * m, 1.34), (-2.73, 0.80 * m, 1.20), 0.02, 4), 0.04, 0.006) for m in (1, -1)])
    body(K.box((0.10, 1.80, 0.14), (-2.72, 0, 0.60), RUST, bevel=0.01), [lamp((-2.775, 0.70 * m, 0.67), (-1, 0, 0), 0.05, cage=False, mat=RED) for m in (1, -1)], [bar((-2.55, 0.42 * m, 0.66), (-2.70, 0.42 * m, 0.67), 0.05, 0.08) for m in (1, -1)], pipe([(-2.76, 0.0, 0.66), (-2.83, 0, 0.64), (-2.84, 0, 0.58), (-2.79, 0, 0.55)], 0.016, STEEL, 7, 3))
    # ---- in the bed: cans, a spare, ammunition, a roll; a net and a roll on the cab
    body(can(T4((-0.83, 0.68, 0.875)), RED), can(T4((-0.83, 0.30, 0.875)), OLI), [K.box((0.18, 0.40, 0.24), (-0.84, y, z), OLI, rot=(0, 0, a_), bevel=0.012) for y, z, a_ in ((-0.30, 0.875, 0), (-0.72, 0.875, 0.1), (-0.52, 1.12, -0.12))], roll((-2.48, -0.50, 0.955), (-2.48, 0.50, 0.955), 0.082), [place(p, T4((-0.83, 0.0, 1.475)) @ Ry(0.10) @ Rz(PI / 2)) for p in tyre(0.33, 0.20, 0.19, 18, 0.018) + rimmed(0.33, 0.20, 0.19, 1, RUST, "slots")])
    body(roll((-0.02, -0.62, 1.915), (0.02, 0.66, 1.915), 0.085, CANVAS, 3), K.box((0.34, 0.46, 0.17), (-0.36, 0.42, 1.825), OLI, bevel=0.012), K.box((0.30, 0.36, 0.20), (-0.36, -0.10, 1.83), RUST, rot=(0, 0, 0.12), bevel=0.012), net(lambda u, v: V((0.22 - 0.78 * u, -0.72 + 1.44 * v, 1.835 + 0.215 * (math.sin(PI * min(1, max(0, u))) ** 0.45) * (math.sin(PI * v) ** 0.35))), 7, 10, 0.0045))
    # ---- side pipes behind the cab
    for m, n in ((1, "exhaust_l"), (-1, "exhaust_r")): c = V((-0.60, 0.62 * m, 0.52)); r.bone(n, "body", c); r.on(n, stackpipe([c + V((0.04, 0, 0)), c + V((-0.05, 0.12 * m, -0.01)), V((-0.68, 0.98 * m, 0.52)), V((-0.70, 1.04 * m, 0.70)), V((-0.70, 1.05 * m, 1.15)), V((-0.72, 1.05 * m, 1.52))], 0.042, 0.10)); body(bar((-0.68, 0.93 * m, 1.05), (-0.68, 1.03 * m, 1.05), 0.03, 0.03), bar((-0.68, 0.93 * m, 0.80), (-0.68, 1.03 * m, 0.80), 0.03, 0.03)); S.setdefault("exhaust", {})[n] = V((-0.728, 1.05 * m, 1.72))
    # ---- the gun: a post with legs, a ring, the turning cradle with its shield, the gunner's seat and footrest
    Y = V((-1.58, 0, 1.50)); G = V((-1.36, 0, 2.06)); body(drum((-1.58, 0, 0.87), (-1.58, 0, 1.44), 0.055, IRON, 14), [tube([(-1.58 + 0.34 * math.cos(q), 0.34 * math.sin(q), 0.88), (-1.58 + 0.04 * math.cos(q), 0.04 * math.sin(q), 1.30)], 0.020, IRON, 7) for q in (0.8, 2.36, 3.93, 5.5)], stick((-1.58, 0, 1.43), (-1.58, 0, 1.50), [(0, 0), (0.13, 0), (0.14, 0.01), (0.14, 0.07), (0, 0.07)], STEEL, 20), bolts([(V((-1.58 + 0.34 * math.cos(q), 0.34 * math.sin(q), 0.885)), (0, 0, 1)) for q in (0.8, 2.36, 3.93, 5.5)], 0.02))
    r.bone("gun_yaw", "body", Y); r.bone("gun_pitch", "gun_yaw", G); r.bone("seat_gunner", "gun_yaw", (-1.98, 0, 1.46)); ya = lambda *o: r.on("gun_yaw", *o); g, mz = gun(1.45, 1.12, twin=True); r.on("gun_pitch", [place(p, T4(G)) for p in g]); S["muzzle"] = mz
    ya(stick(Y, Y + V((0, 0, 0.09)), [(0, 0), (0.125, 0), (0.125, 0.05), (0.07, 0.09), (0, 0.09)], IRON, 18), bar(Y + V((-0.02, 0, 0.07)), Y + V((0.22, 0, 0.30)), 0.09, 0.07), [bar(Y + V((0.20, 0.15 * m, 0.27)), G + V((0, 0.15 * m, 0.03)), 0.016, 0.07) for m in (1, -1)], bar(Y + V((0.20, -0.16, 0.29)), Y + V((0.20, 0.16, 0.29)), 0.07, 0.03), tube([Y + V((0.02, 0, 0.06)), Y + V((-0.24, 0, -0.10)), V((-1.98, 0, 1.30))], 0.026, IRON, 8), seat((-1.98, 0, 1.46), 0.42, 0.42, 0.16, VINYL, head=False), tube([Y + V((0.0, 0, 0.03)), Y + V((-0.10, 0, -0.30)), V((-1.70, 0, 1.12))], 0.020, IRON, 7), bar((-1.70, -0.30, 1.12), (-1.70, 0.30, 1.12), 0.05, 0.02), [bar((-1.70, 0.22 * m, 1.115), (-1.52, 0.22 * m, 1.115), 0.11, 0.010, CHEQ) for m in (1, -1)])
    for m in (1, -1): ya(patch([(-1.14, 0.17 * m, 1.72), (-1.26, 0.52 * m, 1.76), (-1.28, 0.50 * m, 2.34), (-1.20, 0.30 * m, 2.44), (-1.14, 0.17 * m, 2.42)], 0.008, RUST if m > 0 else YEL, n=(1, 0.3 * m, 0), bolt=0.17, dent=0.003, step=0.15), bar(Y + V((0.20, 0.14 * m, 0.30)), (-1.15, 0.21 * m, 1.90), 0.03, 0.03), bar(Y + V((0.20, 0.15 * m, 0.36)), (-1.18, 0.30 * m, 2.16), 0.022, 0.022))
    r.flag("flag_a", "body", (-2.54, 0.90, 2.62), 0.85, 0.52, SKULL, pole=(-2.52, 0.89, 1.20)); r.flag("flag_b", "body", (-2.54, -0.90, 2.20), 0.55, 0.20, CLOTH, pole=(-2.52, -0.89, 1.20), rag=0.7, nu=9)
    S["men"] = {"driver": man((-0.08, 0.40, 0.84), 0.20, [(0.42, 0.54, 1.10), (0.42, 0.26, 1.10)], [(0.70, 0.50, 0.59), (0.70, 0.30, 0.59)], knees=0.04), "gunner": man((-1.98, 0, 1.46), 0.08, [G + V((-0.47, 0.10, 0.05)), G + V((-0.47, -0.10, 0.05))], [(-1.62, 0.22, 1.12), (-1.62, -0.22, 1.12)], knees=0.25)}
    S["gun_arc"] = dict(yaw=[-180, 180], pitch=[-8, 45]); S["boxes"] = [("body", (1.72, 0, 0.82), (1.02, 0.98, 0.42)), ("body", (0.15, 0, 1.18), (0.80, 0.97, 0.70)), ("body", (-1.70, 0, 1.06), (1.10, 1.04, 0.52)), ("gun_yaw", (-1.62, 0, 1.94), (0.52, 0.48, 0.48))]; S["top"] = 2.0
    S["close"] = [(118, 14, (0.2, 0.3, 1.2), 2.7), (150, 28, (-1.6, 0, 1.7), 3.2)]; S["detail"] = [(35, 24, (1.7, 0, 0.85), 3.0), (212, 28, (-1.9, 0, 1.1), 3.4)]
    S.update(lost="wheel_fr", collapse=0.10, shake=0.9, plate=RED, throw=(0.7, 1.05)); return r, S

# ================================================================================================ the war rig
def warrig():
    DET[0] = 0.24; r = Rig("Junk_WarRig"); S = dict(name="WarRig", drive_T=1.6); rng = random.Random(5); r.bone("root", None, (0, 0, 0)); r.bone("body", "root", (0, 0, 1.30)); body = lambda *o: r.on("body", *o); XF, XM, XR = 3.62, -2.55, -4.00
    a, b = dict(mat=RUST, style="holes", lugs=22, lug=0.028, spike=0.20, nuts=8), dict(mat=STEEL, style="holes", lugs=20, lug=0.032, skew=0.35, nuts=8, dual=0.165, disc=-0.2)
    axles(r, S, [("axle_f", XF, 0.50, 1.08, 0.50, 0.32, 0.26, True, 6, (a, dict(a, mat=YEL)), ("fl", "fr")), ("axle_m", XM, 0.60, 1.02, 0.60, 0.29, 0.29, False, 5, (dict(b, mat=RED), b), ("ml", "mr")), ("axle_r", XR, 0.60, 1.02, 0.60, 0.29, 0.29, False, 5, (b, dict(b, mat=RUST)), ("rl", "rr"))])
    tl, tr = hubs(r, S); beam(r, "axle_f", XF, 0.50, 0.82, 0.060, 0); beam(r, "axle_m", XM, 0.60, 0.70, 0.075, 0.21); beam(r, "axle_r", XR, 0.60, 0.70, 0.075, 0.21)
    for m in (1, -1): leaf(r, XF, 0.52 * m, 0.50, 0.72, "axle_f", 5, 0.09, 0.09, 0.014); leaf(r, XM, 0.52 * m, 0.60, 0.62, "axle_m", 6, 0.08, 0.10, 0.015); leaf(r, XR, 0.52 * m, 0.60, 0.62, "axle_r", 6, 0.08, 0.10, 0.015); shock(r, (XF + 0.14, 0.62 * m, 0.52), "axle_f", (XF + 0.20, 0.54 * m, 1.00), "body", 0.05, 0.010, 6, YEL)
    link(r, (2.95, 0.55, 0.80), "body", tl.lerp(tr, 0.10), "steer_l", 0.018, STEEL); link(r, (0.2, 0, 0.92), "body", (XM + 0.38, 0, 0.60), "axle_m", 0.05, STEEL); link(r, (XM - 0.25, 0, 0.60), "axle_m", (XR + 0.38, 0, 0.60), "axle_r", 0.045, STEEL)
    for m in (1, -1): body(bar((4.75, 0.45 * m, 0.98), (-5.30, 0.45 * m, 0.98), 0.09, 0.22))
    for x in (4.5, 2.5, 0.9, -0.6, -1.8, -3.28, -4.8, -5.3): body(bar((x, -0.45, 0.97), (x, 0.45, 0.97), 0.10, 0.14))
    # ---- the nose: a high narrow bonnet, its left side open on the engine, a cage of a grille
    HT = lambda x, y: 1.99 - 0.03 * (4.55 - x) * 0 + 0.055 * (1 - (y / 0.62) ** 2) - 0.05 * max(0, (abs(y) - 0.52) / 0.10) ** 2 - 0.02 * max(0.0, x - 4.2); XS = [2.56 + 1.96 * k / 12 for k in range(13)]; YS = [-0.62, -0.58, -0.52, -0.36, -0.18, 0, 0.18, 0.36, 0.52, 0.58, 0.62]
    body(shell([[(x, y, HT(x, y)) for y in YS] for x in XS], 0.006, OLI, dent=0.012), side([(2.56, 1.18), (4.50, 1.18), (4.50, 1.93), (2.56, 1.93)], -0.62, 0.006, OLI, dent=0.010), [patch([(x, -0.633, 1.32), (x + 0.30, -0.633, 1.32), (x + 0.28, -0.633, 1.80), (x + 0.01, -0.633, 1.80)], 0.005, RUST, n=(0, -1, 0), weld=False, dent=0.004) for x in (2.80, 3.90)], [quad((x, -0.628, 1.45), (x, -0.628, 1.72), (x + 0.045, -0.665, 1.71), (x + 0.045, -0.665, 1.46), 0.004, OLI, dent=0) for x in [3.24 + 0.09 * k for k in range(6)]])
    body(side([(2.56, 1.18), (2.92, 1.18), (2.86, 1.93), (2.56, 1.93)], 0.62, 0.006, OLI), bar((2.56, 0.60, 1.20), (4.50, 0.60, 1.20), 0.05, 0.08), bar((2.56, 0.60, 1.93), (4.50, 0.60, 1.93), 0.04, 0.05), bar((4.48, 0.60, 1.18), (4.48, 0.60, 1.95), 0.06, 0.05), flat([(2.56, -0.60), (4.48, -0.60), (4.48, 0.60), (2.56, 0.60)], 1.12, 0.006, IRON), front([(-0.62, 1.12), (0.62, 1.12), (0.62, 1.98), (-0.62, 1.98)], 2.57, 0.006, IRON))
    E = T4((3.62, 0, 1.55)); col = [V((3.10, 0.66, 1.34)), V((3.15, -0.50, 1.24))]; body(engine(E, "filters", [E.inverted() @ (c / 1.0) for c in col], 1.28, fan=True, low=True), radiator(T4((4.40, 0, 1.16)), 1.10, 0.74, 0.09), [bar((x, -0.42, 1.18), (x, 0.42, 1.18), 0.08, 0.12) for x in (3.25, 4.0)], pipe([(4.36, 0.30, 1.86), (4.20, 0.34, 1.92), (4.02, 0.14, 1.88)], 0.035, RUBBER, 9), pipe([(4.36, -0.30, 1.24), (4.22, -0.34, 1.22), (4.05, -0.12, 1.40)], 0.035, RUBBER, 9))
    body(front([(-0.66, 1.10), (0.66, 1.10), (0.66, 2.02), (0.58, 2.08), (-0.58, 2.08), (-0.66, 2.02)], 4.52, 0.010, RUST, holes=[[(-0.54, 1.22), (0.54, 1.22), (0.54, 1.94), (-0.54, 1.94)]], dent=0.003), [bar((4.535, y, 1.18), (4.535, y, 1.98), 0.035, 0.035, STEEL) for y in [-0.48 + 0.12 * k for k in range(9)]], bar((4.55, -0.60, 1.58), (4.55, 0.60, 1.58), 0.05, 0.03, RUST), bolts([(V((4.526, y, z)), (1, 0, 0)) for y in (-0.60, 0.60) for z in (1.2, 1.45, 1.7, 1.95)], 0.02), [spike((4.52, y, 2.08), (0.25, 0, 1), 0.030, 0.20) for y in (-0.40, 0, 0.40)])
    # ---- the front wings: bent from five flat facets, a step behind them; lamps in cages
    for m in (1, -1):
        c = OLI if m > 0 else BLU; arch(r, "body", XF, 0.52, 0.70, 0.66 * m, 1.32 * m, 12, 178, c, 0.008, 0.08, facets=6, dent=0.012); arch(r, "body", XF, 0.52, 0.708, 1.02 * m, 1.18 * m, 40, 128, RUST, 0.008, 0, facets=3, dent=0.004)
        body(pane([(XF + 0.69 * math.cos(q), 0.665 * m, 0.52 + 0.69 * math.sin(q)) for q in [math.radians(10 + 168 * k / 8) for k in range(9)]], 0.006, IRON), [bar((x, 0.45 * m, 1.05), (x, 1.05 * m, z), 0.06, 0.04) for x, z in ((4.18, 0.92), (3.02, 0.80))]); body(lamp((4.62, 0.86 * m, 1.36), (1, 0, 0), 0.135, mat=STEEL), tube([(4.44, 0.62 * m, 1.24), (4.56, 0.86 * m, 1.20)], 0.022, IRON, 8), lamp((4.56, 1.10 * m, 1.24), (1, 0, 0), 0.08, mat=IRON), tube([(4.44, 0.62 * m, 1.24), (4.52, 1.10 * m, 1.14)], 0.018, IRON, 8))
        body(flat([(2.88, 0.66 * m), (2.88, 1.28 * m), (1.02, 1.28 * m), (1.02, 0.66 * m)], 0.78, 0.008, CHEQ), side([(2.88, 0.50), (2.88, 0.80), (1.02, 0.80), (1.02, 0.52)], 1.285 * m, 0.008, RUST, dent=0.008), [bar((x, 0.45 * m, 0.92), (x, 1.24 * m, 0.77), 0.05, 0.05) for x in (2.6, 1.9, 1.2)])
    # ---- the ram: two curved blades meeting in a prow, teeth, spikes, struts, chains
    for m in (1, -1):
        G = []
        for k in range(9):
            u = k / 8; x0 = 5.44 - 0.72 * u; y = 1.36 * u * m; G.append([(x0 + dx, y, z) for dx, z in ((0.06, 0.20), (0.0, 0.34), (-0.05, 0.58), (-0.06, 0.82), (-0.03, 1.04), (0.06, 1.22))])
        body(shell(G, 0.016, RUST if m > 0 else STEEL, dent=0.014)); at = lambda u, z, o=0.0: V((5.44 - 0.72 * u + o * 0.88 + (0.06 if z < 0.3 or z > 1.1 else -0.05), (1.36 * u + o * 0.47) * m, z)); nn = V((0.88, 0.47 * m, 0))
        body([patch([at(u0, z0, 0.018), at(u1, z0 + 0.03, 0.018), at(u1 - 0.02, z1, 0.018), at(u0 + 0.03, z1 + 0.03, 0.018)], 0.012, mt, n=nn, bolt=0.16, dent=0.004) for u0, u1, z0, z1, mt in ((0.12, 0.46, 0.40, 0.98, HAZ), (0.56, 0.93, 0.36, 0.86, HAZ if m > 0 else YEL))])
        body([spike(at(u, 0.24, -0.01), (0.80, 0.42 * m, -0.10), 0.045, 0.17, STEEL, 6) for u in (0.10, 0.28, 0.46, 0.64, 0.82, 0.97)], [spike(at(u, 1.21), (0.55, 0.30 * m, 1), 0.040, 0.26) for u in (0.12, 0.37, 0.62, 0.90)], bar(at(0.02, 1.21, 0.0), at(1.0, 1.21, 0.0), 0.05, 0.06, IRON), bar(at(0.02, 0.22, -0.03), at(1.0, 0.22, -0.03), 0.05, 0.06, IRON))
        body(bar((4.55, 0.45 * m, 0.98), at(0.36, 0.80, -0.06), 0.11, 0.14), bar((4.45, 0.45 * m, 0.92), at(0.78, 0.50, -0.06), 0.09, 0.09), bar((4.30, 0.62 * m, 1.10), at(0.80, 1.05, -0.05), 0.07, 0.07), links(sag(at(0.12, 1.18, 0.07), at(0.90, 1.18, 0.07), 0.22, 11), 0.11, 0.014))
    body(bar((5.40, 0, 0.18), (5.40, 0, 1.34), 0.10, 0.10, IRON), spike((5.44, 0, 0.90), (1, 0, 0.1), 0.055, 0.06))
    # ---- the cab: floor, back, posts, roof; plates with slits, a visor, a rack of tyres
    FL, BL, RF, W = 1.22, 2.02, 2.80, 1.14; body(flat([(2.60, -W + 0.02), (2.60, W - 0.02), (0.92, W - 0.02), (0.92, -W + 0.02)], FL, 0.008, CHEQ), front([(-W, 0.95), (W, 0.95), (W, BL), (-W, BL)], 2.58, 0.006, OLI, dent=0.008), pane([(0.92, -W, 0.95), (0.92, W, 0.95), (0.92, W, BL), (0.94, W - 0.10, RF - 0.03), (0.94, -W + 0.10, RF - 0.03), (0.92, -W, BL)], 0.006, OLI, holes=[[(0.925, -0.45, 2.20), (0.925, 0.45, 2.20), (0.93, 0.42, 2.55), (0.93, -0.42, 2.55)]], dent=0.010), [bar((0.915, y, 2.16), (0.925, y, 2.59), 0.025, 0.025) for y in (-0.27, -0.09, 0.09, 0.27)])
    for m in (1, -1):
        c = OLI if m > 0 else RUST; body(quad((2.58, W * m, 0.95), (2.30, W * m, 0.95), (2.30, W * m, BL), (2.58, W * m, BL), 0.006, OLI), quad((1.24, W * m, 0.95), (0.92, W * m, 0.95), (0.92, W * m, BL), (1.24, W * m, BL), 0.006, c), quad((1.24, W * m, BL), (0.92, W * m, BL), (0.94, (W - 0.10) * m, RF - 0.03), (1.24, (W - 0.10) * m, RF - 0.03), 0.006, c), bar((2.30, W * m - 0.02 * m, 1.00), (1.24, W * m - 0.02 * m, 1.00), 0.06, 0.12, RUST), bar((2.50, (W - 0.03) * m, BL), (2.16, (W - 0.12) * m, RF - 0.03), 0.07, 0.08, OLI), bar((1.27, (W - 0.02) * m, BL), (1.27, (W - 0.12) * m, RF - 0.03), 0.06, 0.06, OLI), bar((2.18, (W - 0.12) * m, RF - 0.04), (0.92, (W - 0.12) * m, RF - 0.04), 0.06, 0.06, OLI))
    body(quad((2.58, -W, BL - 0.015), (2.58, W, BL - 0.015), (2.47, W - 0.02, BL + 0.02), (2.47, -W + 0.02, BL + 0.02), 0.006, OLI), bar((2.17, -W + 0.12, RF - 0.04), (2.17, W - 0.12, RF - 0.04), 0.06, 0.06, OLI)); RX = [2.26, 2.20, 2.05, 1.75, 1.45, 1.15, 0.98, 0.90]; RY = [-1.07, -1.02, -0.90, -0.60, -0.30, 0, 0.30, 0.60, 0.90, 1.02, 1.07]; body(shell([[(x, y, RF + 0.03 - 0.03 * (y / 1.0) ** 2 - 0.035 * max(0, abs(y) - 0.95) / 0.12 - 0.05 * max(0, (x - 2.10) / 0.16) ** 2) for y in RY] for x in RX], 0.007, OLI, dent=0.014))
    w = lambda y, q: V((2.505 - 0.335 * q, y * (W - 0.05 - 0.10 * q), BL + 0.0 + (RF - 0.06 - BL) * q)); o = V((0.034, 0, 0.016))
    for m, mt in ((1, STEEL), (-1, RUST)): A_, B_ = (0.03 * m, 0.99 * m) if m > 0 else (0.99 * m, 0.03 * m); body(patch([w(A_, -0.02) + o, w(B_, -0.02) + o, w(B_, 1.0) + o, w(A_, 1.0) + o], 0.012, mt, n=(0.9, 0, 0.42), bolt=0.2, dent=0.005, step=0.14, holes=[[w(m * p, q) + o for p, q in ((0.20, 0.44), (0.86, 0.44), (0.86, 0.68), (0.20, 0.68))][::m]]), [bar(w(m * p, 0.40) + o * 1.5, w(m * p, 0.72) + o * 1.5, 0.018, 0.018) for p in (0.36, 0.53, 0.70)])
    body(quad(w(-1.0, 1.0) + V((0.03, 0, 0.04)), w(1.0, 1.0) + V((0.03, 0, 0.04)), w(1.0, 0.93) + V((0.40, 0, 0.02)), w(-1.0, 0.93) + V((0.40, 0, 0.02)), 0.008, RED, dent=0.010), [tube([w(y, 1.0) + V((0.03, 0, 0.0)), w(y, 0.93) + V((0.36, 0, 0.0))], 0.012, IRON, 6) for y in (-0.9, 0, 0.9)], [spike(w(y, 0.93) + V((0.40, 0, 0.02)), (1, 0, 0.1), 0.024, 0.15) for y in (-0.85, -0.51, -0.17, 0.17, 0.51, 0.85)])
    body([lamp((2.20, y, RF + 0.14), (1, 0, 0), 0.095, cage=abs(y) < 0.5, mat=IRON) for y in (-0.75, -0.25, 0.25, 0.75)], tube([(2.10, -0.95, RF + 0.04), (2.10, 0.95, RF + 0.04)], 0.018, IRON, 7), [tube([(2.10, y, RF + 0.0), (2.12, y, RF + 0.10)], 0.012, IRON, 6) for y in (-0.75, -0.25, 0.25, 0.75)])
    # ---- the rack over it: a frame, a spare, boxes under a net
    for m in (1, -1): joint(r, [(V((1.90, 0.85 * m, RF)), V((1.90, 0.85 * m, RF + 0.26))), (V((0.96, 0.85 * m, RF)), V((0.96, 0.85 * m, RF + 0.26))), (V((1.90, 0.85 * m, RF + 0.26)), V((0.96, 0.85 * m, RF + 0.26)))], 0.018)
    joint(r, [(V((x, 0.85, RF + 0.26)), V((x, -0.85, RF + 0.26))) for x in (1.90, 0.96)], 0.018)
    body([place(p, T4((1.42, 0.38, RF + 0.18)) @ Rx(PI / 2 + 0.05)) for p in tyre(0.42, 0.24, 0.23, 18, 0.024, seg=26) + rimmed(0.42, 0.24, 0.23, 1, YEL, "slots")], K.box((0.55, 0.62, 0.24), (1.42, -0.42, RF + 0.03), RUST, rot=(0, 0, 0.06), bevel=0.012), roll((1.14, -0.75, RF + 0.36), (1.70, -0.72, RF + 0.36), 0.09), net(lambda u, v: V((1.78 - 0.74 * u, -0.84 + 0.86 * v, RF + 0.05 + 0.41 * (math.sin(PI * u) ** 0.4) * (math.sin(PI * v) ** 0.4))), 5, 5, 0.007))
    # ---- inside
    body(shell([[(x, y, z) for y in (-1.10, -0.5, 0, 0.5, 1.10)] for x, z in ((2.48, 1.98), (2.24, 1.95), (2.18, 1.90), (2.20, 1.74), (2.30, 1.64), (2.55, 1.62))], 0.008, IRON), gauges(T4((2.185, 0.52, 1.82)) @ Matrix.Scale(1.3, 4), 4)); way = V((-0.62, 0, 0.78)).normalized(); c = V((1.98, 0.52, 1.92)); body(steering(c, way, 0.23), tube([c, V((2.35, 0.52, 1.46))], 0.022, STEEL), [bar((2.52, 0.52 + 0.12 * k, FL + 0.03), (2.40, 0.52 + 0.12 * k, FL + 0.20), 0.07, 0.016, STEEL) for k in (-1, 0, 1)], tube([(1.98, 0.10, FL), (1.94, 0.10, 1.60), (1.86, 0.12, 1.84)], 0.013, STEEL, 6), stick((1.862, 0.12, 1.83), (1.84, 0.122, 1.90), [(0, 0), (0.028, 0.01), (0.034, 0.04), (0.024, 0.07), (0, 0.08)], VINYL, 10))
    for y, mt in ((0.52, VINYL), (-0.52, CANVAS)): body(seat((1.48, y, 1.62), 0.52, 0.62, 0.16, mt, legs=0.39))
    r.bone("seat_driver", "body", (1.48, 0.52, 1.62))
    # ---- the doors
    r.bone("door", "body", (2.30, W, 1.50)); r.moving.add("door")
    for m, bn, c in ((1, "door", RED), (-1, "body", OLI)):
        D = lambda x, z, e=0.0: V((x, (W + 0.006 + e - max(0, z - BL) * 0.128) * m, z)); r.on(bn, quad(D(2.29, 1.08), D(1.25, 1.08), D(1.25, BL), D(2.29, BL), 0.006, c, crown=0.02 * m, dent=0.010), quad(D(2.27, 1.10, -0.05), D(1.27, 1.10, -0.05), D(1.27, BL - 0.01, -0.05), D(2.27, BL - 0.01, -0.05), 0.005, IRON)); fr = [D(2.29, BL), D(2.12, RF - 0.09), D(1.26, RF - 0.09), D(1.26, BL)]; r.on(bn, [bar(p, q, 0.045, 0.045, c) for p, q in zip(fr, fr[1:])], bar(D(2.29, BL, -0.025), D(1.25, BL, -0.025), 0.06, 0.03, c), bar(D(2.29, 1.09, -0.025), D(1.25, 1.09, -0.025), 0.055, 0.03, c), [bar(D(x, 1.09, -0.025), D(x, BL, -0.025), 0.055, 0.03, c) for x in (2.27, 1.27)])
        r.on(bn, patch([D(2.18, 1.20, 0.03), D(1.36, 1.17, 0.03), D(1.34, 1.72, 0.03), D(1.95, 1.80, 0.03), D(2.16, 1.62, 0.03)], 0.010, RUST if m > 0 else HAZ, n=(0, m, 0), bolt=0.2, dent=0.005), patch([D(2.22, BL + 0.02, 0.03), D(1.26, BL + 0.02, 0.03), D(1.26, BL + 0.40, 0.03), D(2.14, BL + 0.36, 0.03)], 0.010, STEEL, n=(0, m, 0.1), bolt=0.22, weld=False, dent=0.004), [bar(D(x, BL + 0.36, 0.02), D(x, RF - 0.08, 0.02), 0.022, 0.022) for x in (1.95, 1.75, 1.55)], bar(D(1.50, 1.90, 0.045), D(1.34, 1.90, 0.045), 0.035, 0.025, STEEL), [bar(D(x, 1.90), D(x, 1.90, 0.045), 0.02, 0.02, STEEL) for x in (1.48, 1.36)], [drum(D(2.31, z) - V((0, 0, 0.07)), D(2.31, z) + V((0, 0, 0.07)), 0.022, STEEL, 8) for z in (1.25, 1.85)])
        q = V((2.62, 1.52 * m, 2.42)); body(tube([(2.48, 1.12 * m, 2.06), q - V((0, 0, 0.18))], 0.013, IRON, 6), tube([(2.30, 1.08 * m, 2.60), q + V((0, 0, 0.18))], 0.013, IRON, 6), K.box((0.04, 0.20, 0.42), q - V((0, 0, 0.21)), IRON, bevel=0.012), K.box((0.008, 0.17, 0.38), q - V((0.022, 0, 0.19)), LENS))
    # ---- the stacks behind the cab
    for m, n in ((1, "exhaust_l"), (-1, "exhaust_r")):
        c = V((0.70, 0.96 * m, 1.10)); r.bone(n, "body", c); r.on(n, stackpipe([c - V((0.0, 0.10 * m, 0.14)), c, c + V((0, 0.02 * m, 0.6)), c + V((0, 0.02 * m, 1.4)), c + V((-0.02, 0.02 * m, 2.25)), c + V((-0.12, 0.02 * m, 2.48))], 0.072, 0.16, STEEL), [stick(c + V((0, 0.02 * m, z)), c + V((0, 0.02 * m, z + 0.62)), [(0.074, 0), (0.105, 0.0), (0.105, 0.03)] + [(0.105 - 0.007 * (k % 2), 0.05 + 0.05 * k) for k in range(11)] + [(0.105, 0.59), (0.105, 0.62), (0.074, 0.62)], RUST, 14) for z in (0.55, 1.35)]); body([bar((0.92, 0.80 * m, z), (0.72, 0.92 * m, z), 0.05, 0.05) for z in (1.55, 2.35)], pipe([(3.10, 0.66 * m, 1.30) if m > 0 else (3.15, -0.50, 1.22), (2.75, 0.68 * m, 1.02), (1.6, 0.58 * m, 0.95), (0.85, 0.62 * m, 0.92), (0.70, 0.84 * m, 0.94)], 0.06, RUST, 10)); S.setdefault("exhaust", {})[n] = c + V((-0.21, 0.02 * m, 2.70))
    # ---- the tank under its catwalk: a drum in a cradle, hoops, seams, a hatch, valves
    TZ, TR = 2.02, 0.80; X0, X1 = 0.42, -2.30; body(stick((X0, 0, TZ), (X1, 0, TZ), [(0, 0), (0.30, 0.01), (0.56, 0.06), (0.74, 0.15), (TR, 0.28), (TR, 1.35), (TR, 2.44), (0.74, 2.57), (0.56, 2.66), (0.30, 2.71), (0, 2.72)], YEL, 32), [stick((x, 0, TZ), (x - 0.09, 0, TZ), [(TR - 0.02, 0), (TR + 0.016, 0), (TR + 0.016, 0.09), (TR - 0.02, 0.09)], RUST, 32) for x in (0.06, -0.62, -1.30, -1.90)], [bead([V((x, TR * math.cos(q) * 1.002, TZ + TR * math.sin(q) * 1.002)) for q in [2 * PI * k / 26 for k in range(27)]], 0.010, mat=STEEL) for x in (-0.25, -0.98)])
    body([shell([[(x + e, (TR + 0.03) * math.cos(q), TZ + (TR + 0.03) * math.sin(q)) for e in (-0.07, 0.07)] for q in [math.radians(200 + 14 * k) for k in range(11)]], 0.03, IRON) for x in (-0.05, -1.55)], [bar((x, 0.60 * m, 1.06), (x, 0.60 * m, 1.52), 0.12, 0.06) for x in (-0.05, -1.55) for m in (1, -1)], patch([(0.0 - 0.10, TR * 0.90, TZ + 0.42), (-0.55, TR * 0.90, TZ + 0.42), (-0.52, TR + 0.02, TZ + 0.05), (-0.12, TR + 0.02, TZ + 0.02)], 0.010, RUST, n=(0, 1, 0.3), dent=0), patch([(-0.75, -TR - 0.015, TZ - 0.10), (-1.25, -TR - 0.015, TZ - 0.14), (-1.22, -TR * 0.93, TZ + 0.34), (-0.80, -TR * 0.93, TZ + 0.36)], 0.010, OLI, n=(0, -1, 0.2), dent=0))
    CZ = TZ + TR + 0.10; body(flat([(0.30, -0.34), (0.30, 0.34), (-2.30, 0.34), (-2.30, -0.34)], CZ, 0.010, CHEQ), [bar((x, -0.36, CZ - 0.02), (x, 0.36, CZ - 0.02), 0.05, 0.05) for x in (0.26, -0.56, -1.40, -2.24)], [bar((x, 0.30 * m, CZ - 0.02), (x, 0.32 * m, TZ + 0.73), 0.04, 0.05) for x in (0.0, -1.0, -1.95) for m in (1, -1)], stick((-0.90, 0, CZ), (-0.90, 0, CZ + 0.12), [(0, 0), (0.24, 0), (0.24, 0.06), (0.27, 0.065), (0.27, 0.10), (0.20, 0.12), (0, 0.12)], RUST, 20), tube([(-0.98, -0.08, CZ + 0.11), (-0.98, -0.05, CZ + 0.17), (-0.98, 0.05, CZ + 0.17), (-0.98, 0.08, CZ + 0.11)], 0.010, STEEL, 6))
    joint(r, [(V((x, 0.36, CZ)), V((x, 0.40, CZ + 0.42))) for x in (0.22, -0.60, -1.42, -2.22)] + [(V((0.22, 0.40, CZ + 0.42)), V((-2.22, 0.40, CZ + 0.42)))], 0.016)
    # ---- the skirts: plates with spikes below the tank, drums and cans on the left
    for m in (1, -1):
        body(bar((0.60, 1.26 * m, 1.40), (-1.78, 1.26 * m, 1.40), 0.06, 0.06), bar((0.60, 1.26 * m, 0.72), (-1.78, 1.26 * m, 0.72), 0.06, 0.06), [bar((x, 0.45 * m, 0.98), (x, 1.26 * m, 0.98), 0.07, 0.07) for x in (0.40, -0.60, -1.60)], [bar((x, 1.26 * m, 0.70), (x, 1.26 * m, 1.42), 0.06, 0.05) for x in (0.56, -0.60, -1.74)], flat([(0.60, 0.45 * m), (0.60, 1.26 * m), (-1.78, 1.26 * m), (-1.78, 0.45 * m)], 1.03, 0.008, CHEQ))
        body([p for q in scrap(rng, -1.76, 0.58, 0.62, 1.52, 4, 0.10) for p in patch([V((a_, 1.30 * m, z)) for a_, z in q], 0.010, rng.choice([RUST, STEEL, CORR, BLU, RUST, OLI]), n=(0, m, 0), dent=0.012, bolt=0.27, weld=False, step=0.24)], [spike((x, 1.31 * m, 1.02), (0, m, 0.1), 0.040, 0.24) for x in (0.30, -0.28, -0.86, -1.44)])
    body(barrel((0.18, 0.98, 1.04), (0, 0, 1), BLU, 0.24, 0.80), barrel((-0.36, 1.00, 1.04), (0, 0, 1), RUST, 0.24, 0.80), can(T4((-0.80, 1.02, 1.04)) @ Rz(0.1), RED), can(T4((-1.04, 1.02, 1.04)), OLI), can(T4((-1.28, 1.02, 1.04)) @ Rz(-0.08), YEL), tube([(0.46, 1.27, 1.62), (-1.46, 1.27, 1.60)], 0.012, CANVAS, 6), [tube([(x, 1.27, 1.40), (x, 1.27, 1.64)], 0.012, IRON, 6) for x in (0.46, -0.50, -1.46)])
    body([place(p, T4((-0.05 - 0.98 * k, -1.36, 1.72)) @ Rz(0) @ Rx(0.10)) for k in range(2) for p in tyre(0.44, 0.24, 0.25, 18, 0.026, seg=26)], [bar((-0.05 - 0.98 * k, -0.78, 1.80), (-0.05 - 0.98 * k, -1.42, 1.74), 0.06, 0.06) for k in range(2)], [bar((-0.05 - 0.98 * k, -1.50, 1.42), (-0.05 - 0.98 * k, -1.52, 2.03), 0.07, 0.03, RUST) for k in range(2)])
    # ---- the fighting deck: a floor, plated walls that lean, a gate behind, mudguards under it
    DZ = 1.46; body(flat([(-2.42, -1.26), (-2.42, 1.26), (-5.34, 1.26), (-5.34, -1.26)], DZ, 0.012, CHEQ), [bar((x, -1.26, DZ - 0.06), (x, 1.26, DZ - 0.06), 0.07, 0.10) for x in (-2.46, -3.28, -4.55, -5.30)], [bar((-2.42, 1.24 * m, DZ - 0.05), (-5.34, 1.24 * m, DZ - 0.05), 0.07, 0.12, RUST) for m in (1, -1)], [bar((x, 0.45 * m, 1.10), (x, 0.45 * m, DZ - 0.05), 0.08, 0.10) for x in (-2.6, -3.28, -4.0, -4.8, -5.25) for m in (1, -1)])
    for m in (1, -1):
        body([bar((x, 1.24 * m, DZ), (x, 1.31 * m, DZ + 0.98), 0.06, 0.05) for x in (-2.46, -3.42, -4.38, -5.30)], bar((-2.46, 1.29 * m, DZ + 0.62), (-5.30, 1.29 * m, DZ + 0.62), 0.05, 0.05)); body([p for q in scrap(rng, -5.34, -2.42, DZ - 0.10, DZ + 0.95, 5, 0.16) for p in patch([V((a_, (1.285 + 0.07 * (z - DZ)) * m, z)) for a_, z in q], 0.010, rng.choice([RUST, STEEL, CORR, RED, RUST, YEL, OLI]), n=(0, m, 0), dent=0.016, bolt=0.27, weld=False, step=0.26)], [spike((x, 1.33 * m, DZ + 0.52), (0, m, 0.15), 0.042, 0.26) for x in (-2.75, -3.30, -3.90, -4.50, -5.05)])
    body(patch([(-5.36, 1.30, DZ - 0.10), (-5.36, 0.16, DZ - 0.12), (-5.40, 0.14, DZ + 0.82), (-5.40, 1.30, DZ + 0.92)], 0.012, OLI, n=(-1, 0, 0), bolt=0.25, dent=0.014, weld=False), patch([(-5.36, 0.10, DZ - 0.11), (-5.36, -1.30, DZ - 0.10), (-5.40, -1.30, DZ + 0.78), (-5.40, -0.55, DZ + 0.98), (-5.40, 0.08, DZ + 0.80)], 0.012, RUST, n=(-1, 0, 0), bolt=0.25, dent=0.014, weld=False), [spike((-5.41, y, DZ + 0.40), (-1, 0, 0.1), 0.04, 0.22) for y in (-0.95, -0.35, 0.60, 1.0)], bar((-5.32, -1.28, DZ + 0.60), (-5.32, 1.28, DZ + 0.60), 0.05, 0.05), K.box((0.12, 2.40, 0.18), (-5.44, 0, 0.86), RUST, bevel=0.012), [lamp((-5.51, 0.95 * m, 0.95), (-1, 0, 0), 0.065, cage=False, mat=RED) for m in (1, -1)], [bar((-5.25, 0.45 * m, 0.98), (-5.42, 0.45 * m, 0.95), 0.08, 0.14) for m in (1, -1)])
    for m in (1, -1): body(pane([(-4.72, 0.74 * m, 1.18), (-4.72, 1.26 * m, 1.18), (-4.76, 1.26 * m, 0.42), (-4.76, 0.74 * m, 0.44)], 0.012, RUBBER, dent=0.02), bar((-4.72, 0.45 * m, 1.18), (-4.72, 1.28 * m, 1.18), 0.04, 0.04))
    # ---- on the deck: drums, crates, a heap under a tarp; a torn awning at the back
    body(barrel((-2.78, 0.86, DZ + 0.01), (0, 0, 1), RED), barrel((-2.80, -0.86, DZ + 0.01), (0, 0, 1), OLI), K.box((0.60, 0.52, 0.42), (-4.95, 0.86, DZ + 0.01), OLI, rot=(0, 0, 0.1), bevel=0.014), K.box((0.46, 0.44, 0.34), (-4.92, 0.88, DZ + 0.44), RUST, rot=(0, 0, -0.2), bevel=0.014), [place(p, T4((-4.86, -0.66, DZ + 0.16 + 0.27 * k)) @ Rz(0.5 * k) @ Rx(PI / 2)) for k in range(2) for p in tyre(0.46, 0.27, 0.26, 18, 0.026, seg=26)], can(T4((-4.32, 1.02, DZ + 0.01)), RED), can(T4((-4.10, 1.02, DZ + 0.01)), RED))
    for m in (1, -1): joint(r, [(V((-5.28, 1.18 * m, DZ)), V((-5.28, 1.10 * m, 3.05))), (V((-4.15, 1.18 * m, DZ)), V((-4.15, 1.10 * m, 3.12)))], 0.024)
    joint(r, [(V((-5.28, 1.10, 3.05)), V((-5.28, -1.10, 3.05))), (V((-4.15, 1.10, 3.12)), V((-4.15, -1.10, 3.12)))], 0.024); body(tarp(lambda u, v: V((-4.08 - 1.52 * v, -1.16 + 2.32 * u, (3.155 - 0.07 * min(1, v / 0.78)) - 0.10 * math.sin(PI * min(1, v / 0.78)) * math.sin(PI * u) - 0.55 * max(0, v - 0.78) / 0.22)), 11, 8, CANVAS, 0.010, 0.30, 0.02), tarp(lambda u, v: V((-4.18 - 1.06 * u, 1.17, 3.10 - 0.62 * v - 0.05 * u)), 9, 5, CANVAS, 0.010, 0.55, 0.02))
    # ---- the crow's nest: four braced posts, a ladder, an eight-sided basket of plates, the turning gun and its seat
    NX, NZ = -3.42, 3.02; P4 = [(NX + sx * 0.42, sy * 0.42) for sx, sy in ((1, 1), (1, -1), (-1, -1), (-1, 1))]; joint(r, [(V((x * 1.0 + (x - NX) * 0.35, y * 1.35, DZ)), V((x, y, NZ))) for x, y in P4], 0.034); L_ = lambda i, z: V((P4[i][0] + (P4[i][0] - NX) * 0.35 * (NZ - z) / (NZ - DZ), P4[i][1] * (1 + 0.35 * (NZ - z) / (NZ - DZ)), z))
    joint(r, [(L_(i, DZ + 0.15), L_((i + 1) % 4, DZ + 0.80)) for i in range(4)] + [(L_((i + 1) % 4, DZ + 0.82), L_(i, NZ - 0.08)) for i in range(4)] + [(L_(i, DZ + 0.81), L_((i + 1) % 4, DZ + 0.81)) for i in range(4)], 0.017)
    O8 = [(NX + 0.92 * math.cos(PI / 8 + PI / 4 * k), 0.92 * math.sin(PI / 8 + PI / 4 * k)) for k in range(8)]; body(flat(O8, NZ + 0.02, 0.012, CHEQ), [bar((x, y, NZ - 0.02), (NX, 0, NZ - 0.02), 0.05, 0.05) for x, y in O8[::1]], [bar((*O8[k], NZ), (O8[k][0] + 0.05 * math.cos(PI / 8 + PI / 4 * k), O8[k][1] + 0.05 * math.sin(PI / 8 + PI / 4 * k), NZ + 0.62), 0.045, 0.045) for k in range(8)], [bar((*O8[k], NZ + 0.58), (*O8[(k + 1) % 8], NZ + 0.58), 0.04, 0.05) for k in range(8) if k != 3])
    for k in range(8):
        if k == 3: continue
        (xa, ya), (xb, yb) = O8[k], O8[(k + 1) % 8]; n = V(((xa + xb) / 2 - NX, (ya + yb) / 2, 0)).normalized(); d = V((xb - xa, yb - ya, 0)); A0 = V((xa, ya, 0)) + n * 0.035 - d * 0.03; t0, t1 = 0.62 + rng.uniform(-0.05, 0.16), 0.62 + rng.uniform(-0.05, 0.16); body(patch([A0 + V((0, 0, NZ - 0.08)), A0 + d * 1.06 + V((0, 0, NZ - 0.06)), A0 + d * 1.05 + n * 0.05 + V((0, 0, NZ + t1)), A0 + d * 0.01 + n * 0.05 + V((0, 0, NZ + t0))], 0.009, [RUST, YEL, STEEL, RED, RUST, CORR, OLI, RUST][k], n=n, bolt=0.24, weld=False, dent=0.008, step=0.24), spike(A0 + d * 0.5 + n * 0.02 + V((0, 0, NZ + 0.26)), n + V((0, 0, 0.2)), 0.034, 0.22))
    for y in (-0.19, 0.19): body(tube([(-4.26, 0.58 + y, DZ), (-4.16, 0.58 + y, NZ + 0.70)], 0.018, IRON, 7))
    body([tube([(-4.255 + 0.006 * k, 0.39, DZ + 0.24 * (k + 1)), (-4.255 + 0.006 * k, 0.77, DZ + 0.24 * (k + 1))], 0.012, STEEL, 6) for k in range(8)], [bar((-4.18, 0.58 + y, NZ + 0.02), (-4.02, 0.50 + y, NZ + 0.0), 0.03, 0.03) for y in (-0.19, 0.19)])
    Y = V((NX, 0, NZ + 0.10)); G = V((NX + 0.26, 0, NZ + 0.80)); r.bone("gun_yaw", "body", Y); r.bone("gun_pitch", "gun_yaw", G); r.bone("seat_gunner", "gun_yaw", (NX - 0.38, 0, NZ + 0.30)); ya = lambda *o: r.on("gun_yaw", *o); body(stick((NX, 0, NZ + 0.02), (NX, 0, NZ + 0.10), [(0, 0), (0.17, 0), (0.17, 0.05), (0.13, 0.08), (0, 0.08)], STEEL, 20)); g, mz = gun(1.60, 1.12); r.on("gun_pitch", [place(p, T4(G)) for p in g]); S["muzzle"] = mz
    ya(stick(Y, Y + V((0, 0, 0.08)), [(0, 0), (0.13, 0), (0.13, 0.05), (0.08, 0.08), (0, 0.08)], IRON, 18), bar(Y + V((0.0, 0, 0.06)), G + V((-0.0, 0, -0.16)), 0.09, 0.08), [bar(G + V((0, 0.10 * m, -0.18)), G + V((0, 0.10 * m, 0.03)), 0.014, 0.07) for m in (1, -1)], bar(G + V((0, -0.11, -0.17)), G + V((0, 0.11, -0.17)), 0.07, 0.03), tube([Y + V((0, 0, 0.04)), Y + V((-0.20, 0, 0.03)), V((NX - 0.38, 0, NZ + 0.17))], 0.026, IRON, 8), seat((NX - 0.38, 0, NZ + 0.30), 0.42, 0.40, 0.12, VINYL, head=False))
    for m in (1, -1): ya(patch([G + V((0.20, 0.09 * m, -0.20)), G + V((0.12, 0.42 * m, -0.16)), G + V((0.11, 0.40 * m, 0.30)), G + V((0.20, 0.09 * m, 0.36))], 0.009, STEEL if m > 0 else RED, n=(1, 0.3 * m, 0), bolt=0.17, dent=0.003, step=0.16), bar(G + V((0, 0.10 * m, -0.12)), G + V((0.19, 0.14 * m, -0.08)), 0.03, 0.03), bar(G + V((0, 0.105 * m, 0.0)), G + V((0.14, 0.26 * m, 0.10)), 0.022, 0.022))
    # ---- loose chains, flags
    for k, (x, y, z, L) in enumerate(((-2.60, 1.34, 1.36, 0.50), (-2.62, -1.34, 1.36, 0.52), (4.10, 0.70, 1.10, 0.0))):
        if L: n = f"chain_{k + 1}"; r.bone(n, "body", (x, y, z)); r.on(n, links([(x, y, z), (x, y, z - L)], 0.085, 0.012), stick((x, y, z - L - 0.02), (x, y, z - L - 0.17), [(0, 0), (0.030, 0.02), (0.045, 0.08), (0.03, 0.13), (0, 0.15)], RUST, 9))
    body(links(sag((0.50, 1.33, 1.50), (-1.74, 1.33, 1.50), 0.16, 13), 0.11, 0.014), links(sag((0.50, -1.33, 0.86), (-1.74, -1.33, 0.86), 0.14, 13), 0.11, 0.014))
    r.flag("flag_a", "body", (-5.30, 1.20, 4.35), 1.25, 0.80, SKULL, pole=(-5.28, 1.20, 1.50)); r.flag("flag_b", "body", (-5.30, -1.20, 3.95), 0.95, 0.42, CLOTH, pole=(-5.28, -1.20, 1.50), rag=0.55); r.flag("flag_c", "body", (0.86, -1.02, 3.95), 0.62, 0.24, CLOTH, pole=(0.90, -1.02, 2.70), rag=0.6, nu=9)
    S["men"] = {"driver": man((1.48, 0.52, 1.62), 0.16, [(1.96, 0.70, 1.95), (1.96, 0.34, 1.95)], [(2.32, 0.63, FL), (2.32, 0.41, FL)], knees=0.04), "gunner": man((NX - 0.38, 0, NZ + 0.30), 0.04, [G + V((-0.47, 0.10, 0.05)), G + V((-0.47, -0.10, 0.05))], [(NX + 0.16, 0.26, NZ + 0.03), (NX + 0.16, -0.26, NZ + 0.03)], knees=0.45)}
    S["gun_arc"] = dict(yaw=[-180, 180], pitch=[-6, 45]); S["boxes"] = [("body", (4.02, 0, 1.18), (1.48, 1.34, 0.96)), ("body", (1.72, 0, 1.92), (0.92, 1.24, 1.32)), ("body", (-0.92, 0, 1.76), (1.72, 1.40, 1.24)), ("body", (-3.95, 0, 1.68), (1.52, 1.42, 0.94)), ("body", (-3.42, 0, 3.38), (0.98, 0.98, 0.80))]; S["top"] = 3.9
    S["close"] = [(62, 12, (1.6, 0.5, 2.1), 3.6), (30, 26, (NX, 0, 3.7), 3.8)]; S["detail"] = [(38, 16, (4.0, 0, 1.3), 4.8), (140, 20, (-1.0, 0.6, 1.8), 4.6), (205, 26, (-4.4, 0, 2.1), 5.0), (-40, 18, (1.4, -0.6, 2.0), 5.2)]
    S.update(lost="wheel_fl", collapse=0.12, shake=0.8, ride=1.2, jolt=0.7, plate=RUST, plate_size=1.5, throw=(1.0, 1.5), door_go=(-0.8, 1.6), hit_T=0.8, buckle=1.5); return r, S

# ================================================================================================ the sidecar motorcycle
def sidecar():
    DET[0] = 1.3; r = Rig("Junk_Sidecar"); S = dict(name="Sidecar", drive_T=0.9, wheels=[], axle={}); r.bone("root", None, (0, 0, 0)); r.bone("body", "root", (0, 0, 0.50)); body = lambda *o: r.on("body", *o)
    Y, C = 0.42, -0.42; AF, AR, AS = V((0.95, Y, 0.33)), V((-0.72, Y, 0.33)), V((-0.40, -0.93, 0.275)); U = V((-0.469, 0, 0.883)); H = V((0.60, Y, 0.895)); S["steer_axis"] = U.copy(); F = lambda s, y=0.0, off=0.0: AF + U * s + V((0.883, 0, 0.469)) * off + V((0, y, 0))
    r.bone("steer_l", "body", H); r.moving.add("steer_l")
    for name, par, at, R, w, rim, turns, wb, lk, steer in (("axle_f", "steer_l", AF, 0.33, 0.115, 0.225, 5, "wheel_fl", dict(mat=STEEL, style="wire", lugs=26, lug=0.014), "steer_l"), ("axle_r", "root", AR, 0.33, 0.135, 0.215, 5, "wheel_rl", dict(mat=RUST, style="wire", lugs=24, lug=0.017), None), ("axle_s", "root", AS, 0.275, 0.135, 0.165, 6, "wheel_side", dict(mat=YEL, style="holes", lugs=18, lug=0.016), None)):
        r.bone(name, par, at); r.moving.add(name); r.bone(wb, name, at); m = -1 if wb == "wheel_side" else 1
        r.on(wb, [place(p, T4(at)) for p in tyre(R, w, rim, lk["lugs"], lk["lug"], 0.55, 0.45) + rimmed(R, w, rim, m, lk["mat"], lk["style"], 5, hub=0.038)]); S["wheels"].append(dict(b=wb, c=at.copy(), R=R, w=w, steer=steer, axle=name, turns=turns)); S["axle"][name] = [wb]
    S["under"] = ("axle_f", "axle_s", "axle_r", "steer_l")
    # ---- the fork: slider legs, sprung tubes, two yokes, the bars, the lamp, a short mudguard
    for m in (1, -1):
        y = 0.098 * m; r.on("axle_f", stick(F(-0.03, y, 0), F(0.34, y, 0), [(0, 0), (0.026, 0.005), (0.026, "0.9"), (0.030, "0.92"), (0.030, "1.0"), (0, "1.0")], ALLOY, 11)); r.on("steer_l", tube([F(0.26, y), F(0.82, y)], 0.017, STEEL, 9)); r.on(blend("axle_f", F(0.34, y), "steer_l", F(0.50, y)), coil(F(0.34, y), F(0.50, y), 0.026, 0.0045, 7, RUST))
    r.on("axle_f", drum(AF - V((0, 0.13, 0)), AF + V((0, 0.13, 0)), 0.013, STEEL, 9)); d = V((0.883, 0, 0.469))
    for s, w in ((0.53, 0.13), (0.76, 0.12)): r.on("steer_l", bar(F(s, -w), F(s, w), 0.075, 0.032, IRON), bar(F(s), F(s) - d * 0.055, 0.07, 0.030, IRON))
    r.on("steer_l", drum(F(0.50, 0, -0.050), F(0.80, 0, -0.050), 0.016, STEEL, 9)); body(stick(F(0.555, 0, -0.050), F(0.735, 0, -0.050), [(0.018, 0), (0.040, 0), (0.040, 0.025), (0.033, 0.03), (0.033, 0.15), (0.040, 0.155), (0.040, 0.18), (0.018, 0.18)], IRON, 14))
    T = F(0.80); r.on("steer_l", pipe([(0.285, Y + 0.38, 1.075), (0.40, Y + 0.33, 1.115), T + V((0.0, 0.09, 0.045)), T + V((0.0, -0.09, 0.045)), (0.40, Y - 0.33, 1.115), (0.285, Y - 0.38, 1.075)], 0.012, IRON, 8, 4), [bar(T + V((0, 0.05 * m, -0.03)), T + V((0, 0.05 * m, 0.055)), 0.03, 0.03, STEEL) for m in (1, -1)])
    for m in (1, -1): a, b = V((0.285, Y + 0.385 * m, 1.074)), V((0.375, Y + 0.342 * m, 1.106)); r.on("steer_l", drum(a, b, 0.0185, VINYL, 9), bar(b + V((0.02, -0.02 * m, 0)), b + V((0.055, 0.0, -0.005)), 0.012, 0.012, STEEL), bar(b + V((0.055, 0, -0.005)), a + V((0.075, 0.02 * m, -0.005)), 0.014, 0.007, STEEL), spike(a + V((0.0, 0.0, 0)), (a - b), 0.018, 0.09))
    r.on("steer_l", lamp(F(0.62, 0, 0.165), (1, 0, -0.05), 0.092, mat=IRON), [bar(F(0.62, 0.098 * m, 0.0), F(0.62, 0.080 * m, 0.13), 0.012, 0.03) for m in (1, -1)], patch([F(0.86, 0.17, 0.05), F(0.86, -0.17, 0.05), F(1.03, -0.12, 0.0), F(1.03, 0.12, 0.0)], 0.005, RUST, n=(0.88, 0, 0.47), bolt=0.12, dent=0.004), [bar(F(0.79, 0.09 * m, 0.0), F(0.90, 0.10 * m, 0.035), 0.014, 0.014) for m in (1, -1)], pipe([F(0.78, 0.12), F(0.70, 0.17, 0.06), F(0.45, 0.13, 0.05), F(0.36, 0.115, 0.02)], 0.005, RUBBER, 4))
    arch(r, "axle_f", AF.x, AF.z, 0.365, Y - 0.075, Y + 0.075, 48, 158, RED, 0.004, 0.022, n=9, dent=0.006); r.on("axle_f", [tube([AF + V((0, 0.115 * m, 0)), AF + V((0.36 * math.cos(q), 0.078 * m, 0.36 * math.sin(q)))], 0.006, IRON, 6) for m in (1, -1) for q in (1.05, 2.55)])
    # ---- the frame
    N = F(0.62, 0, -0.050); N2 = F(0.70, 0, -0.050); fr = [([N2, (0.30, Y, 0.885), (-0.12, Y, 0.80), (-0.32, Y, 0.70)], 0.022), ([N, (0.44, Y, 0.55), (0.37, Y, 0.30)], 0.020)]
    for m in (1, -1): fr += [([(0.37, Y, 0.31), (0.33, Y + 0.10 * m, 0.225), (0.10, Y + 0.12 * m, 0.215), (-0.24, Y + 0.12 * m, 0.225), (-0.31, Y + 0.115 * m, 0.34), (-0.33, Y + 0.10 * m, 0.70)], 0.015), ([(-0.12, Y + 0.02 * m, 0.80), (-0.33, Y + 0.10 * m, 0.70), (-0.62, Y + 0.13 * m, 0.72), (-0.92, Y + 0.12 * m, 0.70)], 0.014)]
    for p, rd in fr: body(pipe(p, rd, IRON, 9))
    body(bar((-0.31, Y - 0.12, 0.34), (-0.31, Y + 0.12, 0.34), 0.05, 0.05), bar((-0.90, Y - 0.125, 0.70), (-0.90, Y + 0.125, 0.70), 0.03, 0.03), bar((-0.33, Y - 0.11, 0.70), (-0.33, Y + 0.11, 0.70), 0.03, 0.03))
    for m in (1, -1): link(r, (-0.31, Y + 0.13 * m, 0.34), "body", AR + V((0, 0.112 * m, 0)), "axle_r", 0.017, IRON); shock(r, AR + V((0.03, 0.155 * m, 0.01)), "axle_r", V((-0.60, Y + 0.155 * m, 0.70)), "body", 0.034, 0.006, 7, YEL); r.on("axle_r", drum(AR + V((0, 0.10 * m, 0)), AR + V((0, 0.165 * m, 0)), 0.014, STEEL, 9))
    P = Rz(PI / 2); r.on(blend("body", (-0.08, Y, 0.33), "axle_r", (-0.70, Y, 0.33)), place(belt([(0.05, 0.345, 0.040), (0.72, 0.33, 0.092)], Y - 0.083, 0.014, IRON, 0.008), P)); r.on("wheel_rl", drum(AR + V((0, -0.088, 0)), AR + V((0, -0.078, 0)), 0.088, STEEL, 18)); body(drum((-0.05, Y - 0.092, 0.345), (-0.05, Y - 0.05, 0.345), 0.037, STEEL, 12))
    # ---- the engine: a round case, two finned barrels in a V, their heads and rods, a carburettor with a big filter, a kick lever
    E = V((0.10, Y, 0.375)); body(drum(E - V((0, 0.085, 0)), E + V((0, 0.085, 0)), 0.115, ALLOY, 20), drum(E + V((0, 0.08, 0)), E + V((0, 0.115, 0)), 0.092, STEEL, 18), K.box((0.24, 0.15, 0.15), (-0.09, Y, 0.265), ALLOY, bevel=0.02), drum((-0.12, Y + 0.07, 0.345), (-0.12, Y + 0.115, 0.345), 0.062, STEEL, 16), bolts([(E + V((0.080 * math.cos(q), 0.115, 0.080 * math.sin(q))), (0, 1, 0)) for q in [2 * PI * k / 8 for k in range(8)]], 0.008), K.box((0.20, 0.16, 0.035), (0.10, Y, 0.215), IRON))
    for s in (1, -1):
        u = V((math.sin(math.radians(23)) * s, 0, math.cos(math.radians(23)))); a = E + u * 0.09; fin = [(0, 0), (0.050, 0)] + [q for k in range(6) for q in ((0.056, 0.024 + 0.026 * k), (0.084, 0.026 + 0.026 * k), (0.084, 0.033 + 0.026 * k), (0.056, 0.035 + 0.026 * k))] + [(0.056, 0.185), (0, 0.185)]; body(stick(a, a + u * 0.2, fin, ALLOY, 16)); hd = Matrix.Translation(a + u * 0.185) @ toward(u)
        body([place(p, hd) for p in [K.box((0.135, 0.150, 0.055), (0, 0, 0), ALLOY, bevel=0.015), K.box((0.110, 0.125, 0.040), (0, 0, 0.054), RED if s > 0 else STEEL, bevel=0.015)] + [K.box((0.150, 0.165, 0.005), (0, 0, 0.010 + 0.014 * k), ALLOY) for k in range(3)] + [bolts([(V((x, y, 0.094)), (0, 0, 1)) for x in (-0.035, 0.035) for y in (-0.04, 0.04)], 0.008)]]); body([tube([E + V((0.03 * s + 0.018 * q, -0.092, 0.08)), a + u * 0.20 + V((0.018 * q, -0.082, 0))], 0.006, STEEL, 6) for q in (-1, 1)], pipe([a + u * 0.215 + V((0, -0.075, 0)), a + u * 0.23 + V((0, -0.13, 0.03)), (0.10, Y - 0.10, 0.74)], 0.004, RUBBER, 4))
    body(pipe([(0.10, Y + 0.03, 0.60), (0.10, Y + 0.09, 0.61), (0.10, Y + 0.13, 0.61)], 0.020, ALLOY, 9), drum((0.10, Y + 0.115, 0.61), (0.10, Y + 0.155, 0.61), 0.058, RUST, 16), bolts([(V((0.10, Y + 0.155, 0.61)), (0, 1, 0))], 0.012), bar((-0.12, Y + 0.115, 0.345), (-0.12, Y + 0.145, 0.345), 0.025, 0.025), bar((-0.12, Y + 0.138, 0.345), (-0.23, Y + 0.145, 0.47), 0.016, 0.022, STEEL), drum((-0.23, Y + 0.13, 0.47), (-0.23, Y + 0.20, 0.47), 0.012, VINYL, 8))
    for m in (1, -1): body(drum((0.12, Y + 0.10 * m, 0.300), (0.12, Y + 0.27 * m, 0.330), 0.011, IRON, 8), drum((0.12, Y + 0.17 * m, 0.3125), (0.12, Y + 0.275 * m, 0.331), 0.019, RUBBER, 9))
    # ---- the pipes, both on the left
    for n, p in (("exhaust_l", [(0.225, Y + 0.05, 0.665), (0.325, Y + 0.10, 0.640), (0.385, Y + 0.155, 0.46), (0.30, Y + 0.185, 0.262), (-0.10, Y + 0.19, 0.250), (-0.52, Y + 0.215, 0.262)]), ("exhaust_r", [(-0.030, Y + 0.05, 0.665), (-0.115, Y + 0.10, 0.650), (-0.215, Y + 0.17, 0.555), (-0.40, Y + 0.215, 0.475), (-0.66, Y + 0.225, 0.455)])):
        c = V(p[-2]); r.bone(n, "body", c); r.on(n, stackpipe(p, 0.022, 0.12, RUST), stick(V(p[-2]).lerp(V(p[-1]), 0.05), V(p[-1]), [(0.023, 0), (0.040, 0.03), (0.040, "0.9"), (0.026, "1.0")], IRON, 12)); body(bar(V(p[-2]) - V((0, 0.02, 0)), (V(p[-2]).x, Y + 0.12, V(p[-2]).z + 0.0), 0.02, 0.012)); q = V(p[-1]); S.setdefault("exhaust", {})[n] = q + (q - V(p[-2])).normalized() * 0.12
    # ---- the tank, a drop cut by hand: its rings, its cap, a strap; the saddle on its springs; a box under it
    G = []
    for x, w, z0, z1 in ((0.505, 0.035, 0.945, 1.000), (0.485, 0.085, 0.915, 1.020), (0.42, 0.130, 0.890, 1.040), (0.32, 0.148, 0.872, 1.043), (0.20, 0.140, 0.850, 1.020), (0.08, 0.110, 0.830, 0.970), (-0.02, 0.070, 0.815, 0.910), (-0.07, 0.030, 0.815, 0.865)): G.append([(x, Y + w * c_ * (1 - 0.18 * (s_ < 0)), (z0 + z1) / 2 + (z1 - z0) / 2 * s_) for c_, s_ in [(math.copysign(abs(math.cos(q)) ** 0.75, math.cos(q)), math.copysign(abs(math.sin(q)) ** 0.8, math.sin(q))) for q in [2 * PI * k / 16 for k in range(17)]]])
    body(shell(G, 0.004, RED, dent=0.003), pane([G[0][k] for k in range(16)], 0.004, RED, dent=0), pane([G[-1][k] for k in range(16)], 0.004, RED, dent=0), stick((0.33, Y, 1.035), (0.33, Y, 1.07), [(0, 0), (0.036, 0), (0.036, 0.022), (0.028, 0.030), (0, 0.030)], STEEL, 14), patch([(0.42, Y + 0.143, 0.93), (0.22, Y + 0.150, 0.915), (0.24, Y + 0.143, 0.995), (0.40, Y + 0.137, 1.005)], 0.004, HAZ, n=(0, 1, 0), dent=0), [shell([[(0.13 + e, Y + 0.127 * c_, 0.922 + 0.098 * s_) for e in (-0.012, 0.012)] for c_, s_ in [(math.copysign(abs(math.cos(q)) ** 0.75, math.cos(q)), math.copysign(abs(math.sin(q)) ** 0.8, math.sin(q))) for q in [2 * PI * k / 16 for k in range(16)]]], 0.004, VINYL, closed=True)])
    ring = [(0.16 * math.cos(q) - 0.02, 0.150 * math.sin(q) * (1 - 0.62 * max(0.0, math.cos(q)) ** 0.8)) for q in [2 * PI * k / 18 for k in range(18)]]; sd = V((-0.26, Y, 0.83)); body(shell([[sd + V((x * f, y * f, z + 0.030 * (f * x / 0.16 < -0.4) * f)) for f, z in ((0.02, -0.022), (0.40, -0.018), (0.75, -0.012), (0.95, -0.026), (1.02, -0.050), (0.98, -0.078), (0.60, -0.082), (0.02, -0.082))] for x, y in ring], 0.006, VINYL, closed=True))
    body([coil((-0.36, Y + 0.075 * m, 0.70), (-0.36, Y + 0.075 * m, 0.775), 0.024, 0.005, 3.5, STEEL) for m in (1, -1)], bar((-0.14, Y, 0.765), (-0.16, Y, 0.80), 0.05, 0.02), K.box((0.17, 0.19, 0.22), (-0.215, Y, 0.45), OLI, bevel=0.018), drum((-0.215, Y - 0.02, 0.67), (-0.215, Y - 0.02, 0.695), 0.028, STEEL, 10))
    arch(r, "body", AR.x, AR.z, 0.425, Y - 0.095, Y + 0.095, 12, 152, BLU, 0.004, 0.0, n=11, dent=0.007); body([tube([(-0.90, Y + 0.12 * m, 0.70), (AR.x + 0.42 * math.cos(2.62), Y + 0.09 * m, AR.z + 0.42 * math.sin(2.62))], 0.008, IRON, 6) for m in (1, -1)], lamp((-1.125, Y, 0.50), (-1, 0, 0.1), 0.036, cage=False, mat=IRON), bar((-1.10, Y, 0.50), (-1.085, Y, 0.535), 0.03, 0.03))
    body([tube([(-0.50, Y + 0.13 * m, 0.72), (-0.50, Y + 0.13 * m, 0.80), (-0.96, Y + 0.13 * m, 0.80), (-0.90, Y + 0.12 * m, 0.70)], 0.008, IRON, 6) for m in (1, -1)], [tube([(x, Y - 0.13, 0.80), (x, Y + 0.13, 0.80)], 0.008, IRON, 6) for x in (-0.55, -0.68, -0.82, -0.95)], roll((-0.62, Y - 0.23, 0.885), (-0.62, Y + 0.23, 0.885), 0.075), K.box((0.22, 0.27, 0.16), (-0.83, Y, 0.808), RUST, rot=(0, 0, 0.06), bevel=0.01))
    # ---- the chair's frame and its arm, shock and mudguard
    for y in (C + 0.25, C - 0.27): body(pipe([(0.66, y, 0.30), (0.55, y, 0.265), (-0.70, y, 0.265), (-0.80, y, 0.31)], 0.017, IRON, 9))
    for x in (0.50, -0.05, -0.62): body(tube([(x, C + 0.25, 0.265), (x, C - 0.27, 0.265)], 0.015, IRON, 8))
    body(tube([(0.32, Y - 0.10, 0.232), (0.32, C + 0.25, 0.265)], 0.020, STEEL, 9), tube([(-0.28, Y - 0.12, 0.262), (-0.28, C + 0.25, 0.265)], 0.020, STEEL, 9), tube([(0.30, Y - 0.02, 0.84), (0.22, C + 0.25, 0.300)], 0.016, STEEL, 8), tube([(-0.33, Y - 0.10, 0.69), (-0.38, C + 0.25, 0.30)], 0.016, STEEL, 8), [drum(V(p) - V((0.028, 0, 0)), V(p) + V((0.028, 0, 0)), 0.030, RUST, 10) for p in ((0.32, C + 0.25, 0.265), (-0.28, C + 0.25, 0.265), (0.30, Y - 0.02, 0.84), (-0.33, Y - 0.10, 0.69))])
    link(r, (0.02, C - 0.295, 0.275), "body", AS + V((0, 0.115, 0)), "axle_s", 0.020, STEEL); r.on("axle_s", drum(AS + V((0, 0.02, 0)), AS + V((0, 0.135, 0)), 0.017, STEEL, 9)); shock(r, AS + V((0.02, 0.118, 0.02)), "axle_s", (-0.38, C - 0.365, 0.60), "body", 0.030, 0.0055, 6, RED); body(bar((-0.38, C - 0.36, 0.60), (-0.38, C - 0.27, 0.58), 0.04, 0.03))
    arch(r, "body", AS.x, AS.z, 0.355, AS.y + 0.105, AS.y - 0.105, 18, 168, CORR, 0.005, 0.05, n=9, dent=0.006); body([bar((AS.x + 0.355 * math.cos(q), AS.y + 0.10, AS.z + 0.35 * math.sin(q)), (AS.x + 0.32 * math.cos(q), C - 0.285, AS.z + 0.33 * math.sin(q)), 0.03, 0.012) for q in (0.65, 2.45)], [spike((AS.x + 0.355 * math.cos(q), AS.y, AS.z + 0.355 * math.sin(q)), (math.cos(q), 0, math.sin(q)), 0.018, 0.10) for q in (1.0, 1.57, 2.14)])
    # ---- the chair: a boat of bent sheet, its deck, its back, a rolled edge, plates, spikes on the nose
    ST = ((0.985, 0.045, 0.60, 0.50), (0.86, 0.130, 0.69, 0.385), (0.68, 0.205, 0.755, 0.325), (0.44, 0.262, 0.785, 0.300), (0.15, 0.285, 0.790, 0.292), (-0.20, 0.290, 0.800, 0.290), (-0.50, 0.285, 0.840, 0.290), (-0.72, 0.265, 0.890, 0.305)); prof = [(1.0, 1.0), (1.0, 0.72), (0.99, 0.42), (0.94, 0.16), (0.78, 0.03), (0.40, 0.0), (0.0, 0.0)]; prof += [(-a, b) for a, b in reversed(prof[:-1])]
    G = [[(x, C + hw * a, z0 + (z1 - z0) * b) for a, b in prof] for x, hw, z1, z0 in ST]; body(shell(G, 0.005, BLU, dent=0.006)); body(pane([G[0][k] for k in range(len(prof))], 0.005, BLU, dent=0), pane([G[-1][k] for k in range(len(prof))], 0.006, OLI, dent=0.005))
    DK = [(x, hw, z1) for x, hw, z1, _ in ST[:4]] + [(0.30, 0.274, 0.788)]; body(shell([[(x, C + hw * t, z1 + (0.050 * (1 - t * t)) * min(1, hw / 0.2)) for t in (-1, -0.8, -0.45, 0, 0.45, 0.8, 1)] for x, hw, z1 in DK], 0.005, YEL, dent=0.005)); e = [V((x, C + hw * s, z1)) for s, sq in ((1, ST[::-1]), (-1, ST)) for x, hw, z1, _ in sq if x < 0.4]
    body(pipe([V((0.30, C + 0.274, 0.790))] + [V((x, C + hw, z1 + 0.004)) for x, hw, z1, _ in ST if x < 0.29], 0.013, RUBBER, 7), pipe([V((0.30, C - 0.274, 0.790))] + [V((x, C - hw, z1 + 0.004)) for x, hw, z1, _ in ST if x < 0.29], 0.013, RUBBER, 7), pipe([(0.30, C + 0.274, 0.790), (0.295, C + 0.14, 0.825), (0.295, C - 0.14, 0.825), (0.30, C - 0.274, 0.790)], 0.013, RUBBER, 7), pipe([(-0.72, C + 0.265, 0.892), (-0.72, C, 0.898), (-0.72, C - 0.265, 0.892)], 0.013, RUBBER, 7))
    body(flat([(0.80, C - 0.12), (0.80, C + 0.12), (0.40, C + 0.22), (-0.66, C + 0.235), (-0.66, C - 0.235), (0.40, C - 0.22)], 0.325, 0.006, CHEQ), patch([(0.88, C + 0.145, 0.44), (0.40, C + 0.283, 0.40), (0.42, C + 0.283, 0.66), (0.80, C + 0.180, 0.64)], 0.006, RUST, n=(0.25, 1, 0), bolt=0.13, dent=0.002), [spike((0.985 - 0.02 * abs(k), C + 0.045 * k, 0.560 - 0.03 * abs(k)), (1, 0.28 * k, 0.05), 0.022, 0.12) for k in (-1, 0, 1)], pipe([(0.60, C + 0.26, 0.40), (0.88, C + 0.18, 0.40), (1.02, C, 0.42), (0.88, C - 0.18, 0.40), (0.60, C - 0.26, 0.40)], 0.017, IRON, 8), patch([(-0.727, C + 0.20, 0.42), (-0.727, C - 0.10, 0.40), (-0.727, C - 0.13, 0.68), (-0.727, C + 0.17, 0.72)], 0.006, RUST, n=(-1, 0, 0), bolt=0.13, dent=0.003))
    r.bone("door", "body", (0.42, C - 0.30, 0.60)); r.moving.add("door"); r.on("door", patch([(0.42, C - 0.300, 0.40), (-0.02, C - 0.312, 0.38), (-0.04, C - 0.316, 0.93), (0.16, C - 0.316, 0.99), (0.40, C - 0.304, 0.90)], 0.008, OLI, n=(0, -1, 0), bolt=0.14, dent=0.007, step=0.13), [bar((x, C - 0.290, 0.42), (x, C - 0.300, 0.90), 0.03, 0.012) for x in (0.34, 0.05)], [spike((x, C - 0.315, 0.66), (0, -1, 0.1), 0.022, 0.10) for x in (0.32, 0.19, 0.06)])
    # ---- in it: the seat, a spare wheel on its back, cans, a belt of rounds, the gun on its post
    body(seat((-0.40, C, 0.50), 0.40, 0.46, 0.22, CANVAS, legs=0.17, head=False)); r.bone("seat_driver", "body", (-0.26, Y, 0.83)); r.bone("seat_gunner", "body", (-0.40, C, 0.50))
    body([place(p, T4((-0.845, C + 0.02, 0.60)) @ Rz(PI / 2) @ Rx(0.05)) for p in tyre(0.275, 0.13, 0.165, 18, 0.016) + rimmed(0.275, 0.13, 0.165, 1, RUST, "holes", hub=0.034)], bar((-0.72, C + 0.02, 0.60), (-0.86, C + 0.02, 0.60), 0.05, 0.05), can(T4((-0.62, C - 0.355, 0.345)) @ Matrix.Scale(0.62, 4), RED), bar((-0.62, C - 0.27, 0.335), (-0.62, C - 0.42, 0.335), 0.14, 0.012))
    Q = V((0.46, C, 0.865)); GP = V((0.46, C, 1.045)); body(stick((0.46, C, 0.80), Q, [(0, 0), (0.075, 0), (0.075, 0.018), (0.034, 0.026), (0.034, "1.0"), (0, "1.0")], STEEL, 16), bolts([(V((0.46 + 0.058 * math.cos(q), C + 0.058 * math.sin(q), 0.832)), (0, 0, 1)) for q in [2 * PI * k / 6 for k in range(6)]], 0.009))
    r.bone("gun_yaw", "body", Q); r.bone("gun_pitch", "gun_yaw", GP); g, mz = gun(1.02, 0.92); r.on("gun_pitch", [place(p, T4(GP)) for p in g]); S["muzzle"] = mz; ya = lambda *o: r.on("gun_yaw", *o); ya(stick(Q, Q + V((0, 0, 0.05)), [(0, 0), (0.050, 0), (0.050, 0.025), (0.03, 0.05), (0, 0.05)], IRON, 14), bar(Q + V((0, 0, 0.03)), Q + V((0, 0, 0.075)), 0.06, 0.06), bar(Q + V((0, -0.095, 0.075)), Q + V((0, 0.095, 0.075)), 0.055, 0.022), [bar(Q + V((0, 0.092 * m, 0.07)), GP + V((0, 0.092 * m, 0.03)), 0.012, 0.05) for m in (1, -1)])
    for m in (1, -1): ya(patch([GP + V((0.17, 0.075 * m, -0.14)), GP + V((0.11, 0.30 * m, -0.11)), GP + V((0.10, 0.28 * m, 0.24)), GP + V((0.17, 0.075 * m, 0.28))], 0.007, STEEL if m > 0 else RUST, n=(1, 0.25 * m, 0), bolt=0.13, dent=0.003, step=0.12), bar(GP + V((0, 0.095 * m, -0.06)), GP + V((0.165, 0.11 * m, -0.05)), 0.02, 0.02), bar(GP + V((0, 0.095 * m, 0.01)), GP + V((0.125, 0.20 * m, 0.07)), 0.016, 0.016))
    r.flag("flag_a", "body", (-0.95, Y - 0.11, 2.00), 0.55, 0.32, CLOTH, pole=(-0.90, Y - 0.115, 0.70)); r.flag("flag_b", "body", (-0.73, C - 0.24, 1.62), 0.34, 0.15, CANVAS, pole=(-0.715, C - 0.235, 0.60), rag=0.6, nu=8)
    S["men"] = {"driver": man((-0.26, Y, 0.82), -0.10, [(0.30, Y + 0.375, 1.09), (0.30, Y - 0.375, 1.09)], [(0.11, Y + 0.225, 0.345), (0.11, Y - 0.225, 0.345)], knees=0.62), "gunner": man((-0.40, C, 0.50), 0.05, [GP + V((-0.385, 0.083, 0.045)), GP + V((-0.385, -0.083, 0.045))], [(0.40, C + 0.09, 0.335), (0.40, C - 0.09, 0.335)], knees=0.06)}
    S["gun_arc"] = dict(yaw=[-25, 110], pitch=[-6, 40]); S["boxes"] = [("body", (0.06, Y, 0.60), (0.98, 0.26, 0.50)), ("body", (0.06, C, 0.60), (1.00, 0.33, 0.36)), ("body", (AS.x, AS.y, 0.36), (0.38, 0.14, 0.34)), ("gun_yaw", (0.62, C, 1.09), (0.40, 0.31, 0.24))]; S["top"] = 2.0
    S["close"] = [(62, 16, (-0.05, Y, 0.95), 2.4), (-52, 22, (-0.05, C, 0.85), 2.5)]; S["detail"] = [(68, 10, (0.10, Y, 0.55), 1.9), (18, 22, (0.65, 0.0, 0.70), 2.4), (215, 24, (-0.6, 0, 0.70), 2.6), (-88, 16, (0.0, C, 0.60), 2.4)]
    S.update(lost="wheel_side", collapse=0.045, shake=0.9, ride=0.8, jolt=0.8, fall_pitch=0.15, plate=OLI, plate_size=0.6, throw=(0.35, 0.60), door_go=(0.30, -0.70), door_tilt=-PI / 2 * 5); return r, S

# ================================================================================================ the clips
def damp(t, f, k): return math.exp(-k * t) * math.sin(2 * PI * f * t) if t > 0 else 0.0


class Clips:
    def __init__(s, r, S):
        s.r, s.S = r, S; s.W = {w["b"]: w for w in S["wheels"]}; own = lambda b: r.co[r.held == r.order.index(b)] if b in r.order else np.zeros((0, 3)); s.own = {b: own(b) for b in r.order}
        rigid = [b for b in r.order if b not in ("root",) and not any(b in f for f, _ in r.flags)]; under = set(S["axle"]) | set(s.W) | {w["steer"] for w in S["wheels"] if w["steer"]} | {"door"} | set(S.get("under", ()))
        s.hull = np.concatenate([s.own[b] for b in rigid if b not in under])                                    # (what the body carries rigidly)
        s.fall = s.settle()

    def low(s, pts, M, at, head): p = (pts - np.array(head)) @ np.array(M).T; return float(p[:, 2].min()) + at[2]

    def body(s, P, z=0.0, roll=0.0, pitch=0.0, yaw=0.0, x=0.0): P.world("body", rz(yaw) @ ry(pitch) @ rx(roll), s.r.head["body"] + V((x, 0, z)))

    def wheels(s, P, hop=None, turn=None, steer=0.0):
        """every axle where its wheels' hops put it, every wheel turned"""
        hop = hop or {}
        for a, ws in s.S["axle"].items():
            c = s.r.head[a]; h = [hop.get(w, 0.0) for w in ws]
            if len(ws) == 2: dy = abs(s.W[ws[0]]["c"].y - s.W[ws[1]]["c"].y); P.world(a, rx(math.atan2(h[0] - h[1], dy)), c + V((0, 0, (h[0] + h[1]) / 2)))
            else: P.world(a, Matrix.Identity(3), c + V((0, 0, h[0])))
            for w in ws:
                if s.W[w]["steer"] and s.r.parent[w] == s.W[w]["steer"]: P.rot(s.W[w]["steer"], rz(steer))
                P.rot(w, ry(2 * PI * (turn or {}).get(w, 0.0)))

    def flags(s, P, droop, amp, cyc, u):
        for i, (B, L) in enumerate(s.r.flags):
            n = len(B)
            for k, b in enumerate(B): P.rot(b, rz(amp * (0.5 + k * 0.5) * math.sin(2 * PI * (cyc * u) - 1.5 * k + i * 1.3)) @ ry(-droop * (0.55 if k == 0 else 0.45 if k == 1 else 0.25)) @ rx(0.35 * amp * math.sin(2 * PI * cyc * u - 1.1 * k + 1 + i)))

    def small(s, P, u, a, gun=(0.0, 0.0), cyc=1):
        """the exhausts' rattle, loose chains, the gun"""
        for k, b in enumerate(x for x in s.r.order if x.startswith("exhaust")): P.rot(b, rx(0.006 * a * math.sin(2 * PI * 13 * u + k * 2)) @ ry(0.008 * a * math.sin(2 * PI * 11 * u + k)))
        for k, b in enumerate(x for x in s.r.order if x.startswith("chain")): P.rot(b, ry(0.05 * a * math.sin(2 * PI * cyc * u + k * 1.7) + 0.02 * a) @ rx(0.04 * a * math.sin(2 * PI * cyc * u + k)))
        if "gun_yaw" in s.r.order: P.rot("gun_yaw", rz(gun[0])); P.rot("gun_pitch", ry(-gun[1]))

    def idle(s, P, u):
        a = s.S["shake"]; w = 2 * PI * u; s.body(P, a * (0.0010 * math.sin(14 * w) + 0.0007 * math.sin(9 * w + 1) + 0.0015 * math.sin(w)), a * (0.0030 * math.sin(14 * w + 0.7) + 0.0018 * math.sin(5 * w)), a * 0.0012 * math.sin(9 * w))
        s.wheels(P); s.flags(P, 1.05, 0.10, 1, u); s.small(P, u, a, (0.10 * math.sin(w), 0.03 * math.sin(w + 1) + 0.02))

    def drive(s, P, u):
        a = s.S.get("ride", 1.0); w = 2 * PI * u; hop = {}
        for k, x in enumerate(s.S["wheels"]): f = 2 + (k % 3); hop[x["b"]] = 0.013 * a * max(0.0, math.sin(f * w + k * 2.1)) ** 2 + 0.006 * a * max(0.0, math.sin((f + 3) * w + k)) ** 2
        s.wheels(P, hop, {x["b"]: x["turns"] * u for x in s.S["wheels"]}); s.body(P, a * (0.012 * math.sin(2 * w) + 0.006 * math.sin(3 * w + 1.0) + 0.002 * math.sin(9 * w)), a * (0.012 * math.sin(w + 0.5) + 0.006 * math.sin(3 * w)), a * (0.009 * math.sin(2 * w + 1.4) + 0.004 * math.sin(5 * w)))
        s.flags(P, 0.10, 0.20, 4, u); s.small(P, u, 2.0, (0.03 * math.sin(w), 0.02 * math.sin(2 * w)), 3)

    def hit(s, P, u):
        t = u * s.S["hit_T"]; k = 1 - smooth01((u - 0.7) / 0.3); a = s.S.get("jolt", 1.0); s.idle(P, 0.0); P.R.clear(); P.P.clear()
        d = damp(t, 3.2, 5.5) * k; s.body(P, 0.045 * a * damp(t, 4.0, 6.0) * k, -0.085 * a * d, 0.030 * a * damp(t, 3.7, 5.0) * k, 0.020 * a * d); f = s.S["axle"]
        s.wheels(P, {ws[0]: 0.05 * a * max(0.0, damp(t, 3.2, 7.0)) * k for ws in f.values()}); g = Pose0(s, 0.0); s.flags(P, 1.05 - 0.5 * k * smooth01(t / 0.12) * (1 - u), 0.10 + 0.3 * k * math.sin(PI * u), 1, 0.0); s.small(P, 0.0, s.S["shake"], (0.10 * d, 0.03 * math.sin(1) + 0.02 + 0.12 * damp(t, 3.0, 6.0) * k))

    # -------------------------------------------------------------------------------- the end
    def settle(s):
        """how the body lies once its springs are down and a wheel is gone: the corner falls until something of it meets the ground"""
        S = s.S; L = s.W[S["lost"]]["c"]; wb = max(abs(L.x - w["c"].x) for w in S["wheels"]) or 1; tr = max(abs(L.y - w["c"].y) for w in S["wheels"]) or 1; head = s.r.head["body"]; sy, sx = (1 if L.y < 0 else -1), (1 if L.x > head.x else -1); kx = S.get("fall_pitch", 1.0)

        def at(D): ro, pi = sy * math.atan(D * 0.62 / tr), sx * kx * math.atan(D * 0.55 / wb); M = ry(pi) @ rx(ro); return M, head + V((0, 0, -S["collapse"] - D * 0.22)), ro, pi
        lo, hi = 0.0, 1.5
        for _ in range(30):
            m = (lo + hi) / 2; M, p, _, _ = at(m)
            if s.low(s.hull, M, p, head) > 0.006: lo = m
            else: hi = m
        M, p, ro, pi = at(lo); return dict(drop=lo, roll=ro, pitch=pi, z=p.z - head.z, low=s.low(s.hull, M, p, head))

    def loose(s, P, b, t, t0, go, tilt, spin, up, dur):
        """a piece thrown off: it goes `go` m along the ground in `dur` s, turns by tilt (about X) and spin (about Z), bounces, lies flat"""
        T = max(0.0, t - t0); q = min(1.0, T / dur); e = 1 - (1 - q) ** 2.2; hd = s.r.head[b]; pts = s.own[b]; f = s.fall; R0, P0, h0 = s.hub(P, b)
        if T <= 0: P.world(b, R0, P0); return
        fall = smooth01(q / 0.85); M = rz(spin * e) @ rx(tilt * fall + 0.10 * (1 if tilt > 0 else -1) * math.sin(2 * PI * 5 * T) * math.exp(-5 * T) * (q > 0.6)); M = M @ R0 if q < 1e-6 else M; rest = -((pts - np.array(hd)) @ np.array(M).T)[:, 2].min() + 0.002
        b_ = abs(math.sin(PI * (q * 2.4) ** 0.8)) * (1 - q) ** 1.5 * up if q < 1 else 0.0; k = smooth01(T / 0.10); z = P0.z * (1 - k) + (rest + b_) * k; P.world(b, M, V((P0.x + go[0] * e, P0.y + go[1] * e, max(z, rest))))

    def hub(s, P, b): p = s.r.parent[b]; R, Q, h = P.R[p], P.P[p], s.r.head[p]; return R.copy(), Q + R @ (s.r.head[b] - h), h

    def death(s, P, u):
        t = u * s.S["death_T"]; f = s.fall; S = s.S; g = smooth01(t / 0.05); T = max(0.0, t - 0.22); c = (1 - math.exp(-7.5 * T) * math.cos(13 * T)) if T > 0 else 0.0; kick = 0.10 * S.get("jolt", 1.0) * math.sin(PI * min(1.0, t / 0.34)); lost = S["lost"]; W = s.W[lost]; sg = 1 if W["c"].y > 0 else -1
        ro, pi, z = f["roll"] * c, f["pitch"] * c - 0.25 * kick, f["z"] * c + kick * 0.9; M = rz(0.05 * c * -sg) @ ry(pi) @ rx(ro); hd = s.r.head["body"]; at = hd + V((0, 0, z)); lw = s.low(s.hull, M, at, hd); at.z += max(0.0, 0.004 - lw); s.z_end = at.z - hd.z; P.world("body", M, at)
        for a, ws in S["axle"].items():
            c0 = s.r.head[a]
            if lost in ws and len(ws) == 2:                                          # (the axle hangs from the wheel it still has until its bare end is down)
                o = next(w for w in ws if w != lost); C = s.W[o]["c"]; end = s.r.head[W["steer"] or lost]; dn = math.asin(min(0.9, max(0.0, end.z - 0.14) / abs(C.y - end.y))) * smooth01((t - 0.18) / 0.30) * -sg; R = rx(dn); P.world(a, R, C + R @ (c0 - C))
            elif lost in ws: q = at + M @ (c0 - hd); q.z += max(0.0, 0.004 - s.low(s.own[a], M, q, c0)); P.world(a, M, q)
            elif len(ws) == 1: q = at + M @ (c0 - hd); q.z += 0.004 - s.low(s.own[ws[0]], M, q, c0); P.world(a, M, q)          # (a cycle's wheel leans with its frame)
            else: P.world(a, Matrix.Identity(3), c0)
            for w in ws:
                if s.W[w]["steer"] and s.r.parent[w] == s.W[w]["steer"]: P.rot(s.W[w]["steer"], rz(0.30 * smooth01((t - 0.2) / 0.5)))
                if w != lost: P.rot(w, ry(0.25 * smooth01(t / 0.6)))
        go = S.get("throw", (0.55, 0.95)); s.loose(P, lost, t, 0.10, (go[0], go[1] * sg), PI / 2 * sg, 0.7 * sg, 0.45, 1.55); s.loose(P, "door", t, 0.16, S.get("door_go", (-0.35, 0.95)), S.get("door_tilt", PI / 2 * 5), -0.6, 0.55, 1.25)
        s.flags(P, 1.05 + 0.35 * smooth01(t / 0.8) - 0.6 * math.sin(PI * min(1, t / 0.5)), 0.10 + 0.4 * math.sin(PI * min(1, t / 0.6)), 2, u if u < 1 else 1.0); s.small(P, 0.0, 1.0 - g, (0.10 * 0 + 0.30 * c, 0.0452 * (1 - c) - 0.16 * c))


class Pose0:                                                                          # (the first pose of Idle, for the clips that leave from it)
    def __init__(s, C, u): s.C = C


def weights(r):
    """every point's bones and weights as the mesh has them (up to four)"""
    g = [r.order.index(x.name) for x in r.ob.vertex_groups]; n = len(r.ob.data.vertices); I, Wt = np.zeros((n, 4), int), np.zeros((n, 4))
    for v in r.ob.data.vertices:
        for k, e in enumerate(sorted(v.groups, key=lambda e: -e.weight)[:4]): I[v.index, k] = g[e.group]; Wt[v.index, k] = e.weight
    Wt /= Wt.sum(1, keepdims=True); r.I, r.W = I, Wt


def skinned(r, M):
    A = np.array([[q[:] for q in M[n]] for n in r.order]); out = np.zeros_like(r.co)
    for k in range(4): B = A[r.I[:, k]]; out += r.W[:, k:k + 1] * (np.einsum("nij,nj->ni", B[:, :3, :3], r.co) + B[:, :3, 3])
    return out


def off_blender(r, act, times):
    sc = bpy.context.scene; R31.use(r.arm, act); rest = {b.name: b.matrix_local.inverted() for b in r.arm.data.bones}; worst = 0.0
    for t in times:
        sc.frame_set(int(t * R31.FPS)); dg = bpy.context.evaluated_depsgraph_get(); e = r.ob.evaluated_get(dg); me = e.to_mesh(); co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); e.to_mesh_clear(); worst = max(worst, float(np.abs(co.reshape(-1, 3) - skinned(r, {pb.name: pb.matrix @ rest[pb.name] for pb in r.arm.pose.bones})).max()) * 100)
    return round(worst, 4)


# ================================================================================================ the measures
def ue(p): return [round(p[0] * 100, 1), round(-p[1] * 100, 1), round(p[2] * 100, 1)]


def trees(r):
    tri = np.array([t.vertices[:] for t in r.ob.data.loop_triangles]); h = r.held[tri[:, 0]]; return lambda names: tri[np.isin(h, [r.order.index(n) for n in names if n in r.order])]


def widest(r, S):
    """the widest angle to which the front wheels turn, the body 5 cm down on its springs, before a wheel meets the body or the axle's links"""
    sel = trees(r); st = [w for w in S["wheels"] if w["steer"]]; soft = {b for f, _ in r.flags for b in f}; got = 0
    if not st: return 0
    dn = np.where(np.isin(r.held, [r.order.index(b) for b in r.order if b not in S["axle"] and not b.startswith(("wheel", "steer")) and b not in S.get("under", ())])[:, None], (0, 0, -0.05), 0.0); other = sel([b for b in r.order if not b.startswith(("wheel_f", "steer")) and b not in soft and b not in S.get("under", ())]); T = BVHTree.FromPolygons((r.co + dn).tolist(), other.tolist())
    for d in range(2, 46, 2):
        for w in st:
            tri = sel([w["b"]])
            for s in (1, -1):
                ax = S.get("steer_axis", V((0, 0, 1))); R = Matrix.Rotation(math.radians(d * s), 3, ax); h = np.array(r.head[w["steer"]]); co = (r.co - h) @ np.array(R).T + h
                if T.overlap(BVHTree.FromPolygons(co.tolist(), tri.tolist())): return got
        got = d
    return got


def fits(r, S):
    """each seated man against the vehicle: how far his capsules stand into it, cm (0: clear); hands, feet, hips and back touch by their work"""
    sel = trees(r); soft = {b for f, _ in r.flags for b in f}; T = BVHTree.FromPolygons(r.co.tolist(), sel([b for b in r.order if b not in soft]).tolist()); out = {}
    for who, C in S["men"].items():
        rec = {}
        for n, a, b, rad in C:
            if n in ("hand", "foot", "hips"): continue
            d = min(T.find_nearest(a.lerp(b, k / 6))[3] for k in range(7)); rec[n] = round(min(rec.get(n, 99.0), (d - rad) * 100), 1)
        out[who] = {"clear_cm": rec, "head_top_cm": round(max(max(a.z, b.z) + rad for n, a, b, rad in C if n == "head") * 100, 1)}
    return out


def boxes(r, S):
    """how much of the mesh the collision boxes hold (its flags and poles aside)"""
    solid = np.isin(r.held, [r.order.index(b) for b in r.order if not any(b in f for f, _ in r.flags)]); inside_ = np.zeros(len(r.co), bool)
    for _, c, h in S["boxes"]: inside_ |= (np.abs(r.co - np.array(c)) <= np.array(h) + 0.02).all(1)
    return round(float(inside_[solid].mean()), 3)


def measure(r, S, acts):
    out = {}
    for n, act in acts.items():
        M = R31.matrices(r, act); low, lown, top = 1e9, "", 0.0; wl = {w["b"]: [] for w in S["wheels"]}
        for t, m in M:
            v = skinned(r, m); k = int(v[:, 2].argmin())
            if v[k, 2] < low: low, lown = float(v[k, 2]), r.order[r.held[k]]
            top = max(top, float(v[:, 2].max()))
            for b in wl: wl[b].append(float(v[r.held == r.order.index(b), 2].min()))
        jw, jn = R31.joints(r, M); out[n] = {"lowest_cm": round(low * 100, 2), "lowest_bone": lown, "highest_cm": round(top * 100, 1), "joint_open_cm": jw, "wheels_low_cm": {b: [round(min(x) * 100, 2), round(max(x) * 100, 2)] for b, x in wl.items()}}
        if n in ("Idle", "Drive", "Hit"): a, b = M[0][1], M[-1][1]; out[n]["ends_meet_cm"] = round(float(np.abs(skinned(r, a) - skinned(r, b)).max()) * 100, 4)
        if n == "Drive":
            err = 0.0
            for w in S["wheels"]:
                a = np.unwrap([math.atan2(m[w["b"]].to_3x3()[0][2], m[w["b"]].to_3x3()[2][2]) for _, m in M]); way = (a[-1] - a[0]) * w["R"]; err = max(err, abs(way - S["path"]) * 100)
            out[n]["wheel_way_off_path_cm"] = round(err, 3)
        if n == "Death":
            v = skinned(r, M[-1][1]); own = lambda b: v[r.held == r.order.index(b)]; w, d = own(S["lost"]), own("door"); body = v[np.isin(r.held, [r.order.index("body")])]
            v2 = skinned(r, M[-7][1]); out[n].update(end={"body_low_cm": round(float(body[:, 2].min()) * 100, 2), "body_roll_deg": round(math.degrees(C_fall["roll"]), 1), "body_pitch_deg": round(math.degrees(C_fall["pitch"]), 1), "wheel_low_cm": round(float(w[:, 2].min()) * 100, 2), "wheel_high_cm": round(float(w[:, 2].max()) * 100, 1), "wheel_at_cm": ue(w.mean(0)), "door_low_cm": round(float(d[:, 2].min()) * 100, 2), "door_high_cm": round(float(d[:, 2].max()) * 100, 1), "door_at_cm": ue(d.mean(0)), "still_moving_cm": round(float(np.abs(v - v2)[~np.isin(r.held, [r.order.index(b) for f, _ in r.flags for b in f])].max()) * 100, 2)})
    return out


# ================================================================================================ the static pieces
def static(name, me, mats=None, extra=None):
    """a static mesh written alone in centimetres; its record"""
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob); ob.data.name = name; bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob; bpy.ops.object.material_slot_remove_unused(); me = ob.data; me.calc_loop_triangles(); co = np.array([v.co[:] for v in me.vertices])
    os.makedirs(K.OUT, exist_ok=True); bpy.ops.export_scene.fbx(filepath=os.path.join(K.OUT, name + ".fbx"), use_selection=True, object_types={"MESH"}, axis_forward="-Y", axis_up="Z", global_scale=1.0, apply_unit_scale=True, mesh_smooth_type="FACE", use_tspace=True, add_leaf_bones=False, bake_anim=False, colors_type="LINEAR", prioritize_active_color=True, path_mode="STRIP")
    lo, hi = co.min(0), co.max(0); rec = {"fbx": name + ".fbx", "size_cm": [round(float(x) * 100, 1) for x in hi - lo], "lowest_cm": round(float(lo[2]) * 100, 2), "triangles": len(me.loop_triangles), "slots": [m.name for m in me.materials], **(extra or {})}; ob.hide_render = True; return ob, rec


def cut_mesh(r, co, keep, squash=None):
    """a copy of the rig's mesh with its points at co and only the faces whose points are all in keep"""
    import bmesh
    me = r.ob.data.copy(); me.vertices.foreach_set("co", co.ravel()); bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); d = bm.verts.layers.deform.active
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if not keep(f)], context="FACES")
    if d: bm.verts.layers.deform.remove(d)
    bm.to_mesh(me); bm.free(); return me


BURN = {"paint": B_PANEL, "rust_plate": B_PANEL, "steel_raw": B_PANEL, "corrugated": B_PANEL, "hazard": B_PANEL, "chequer": B_IRON, "iron_dark": B_IRON, "engine_alloy": B_IRON, "rubber": B_RUBBER, "vinyl": B_IRON, "lens": B_IRON}


def wreck(r, S, C):
    """the burnt hulk: the last pose of Death let down on flat tyres, its cloth and cushions gone, its sheets buckled, without its door and its wheel"""
    P = R31.Pose(r); C.death(P, 1.0); M = {}
    for n in r.order:
        if n not in P.R: P.rot(n)
        M[n] = T4(P.P[n]) @ P.R[n].to_4x4() @ T4(-r.head[n])
    co = skinned(r, M); idx = {n: i for i, n in enumerate(r.order)}; wh = np.isin(r.held, [idx[w["b"]] for w in S["wheels"]]); gone = {idx[S["lost"]], idx["door"]} | {idx[b] for f, _ in r.flags for b in f}; mats = [m.name[4:] for m in r.ob.data.materials]; soft = {i for i, m in enumerate(mats) if m in SOFT}
    rng = np.random.default_rng(32); sheet_ = ~wh; push = np.array([[noise.noise(V(p) * 1.9 + V((7, 0, 0))), noise.noise(V(p) * 1.9 + V((0, 9, 0))), 1.2 * noise.noise(V(p) * 1.5 + V((0, 0, 5)))] for p in co]) * 0.055 * S.get("buckle", 1.0); co = co + np.where(sheet_[:, None], push, 0.0)
    # (flat tyres: a wheel's metal comes down, what would be under the ground is spread on it)
    for w in S["wheels"]:
        if w["b"] == S["lost"]: continue
        s_ = r.held == idx[w["b"]]; q = co[s_]; q[:, 2] -= w["R"] * 0.17; u = np.clip(-q[:, 2], 0, None); q[:, 2] = np.where(q[:, 2] < 0.004, 0.004 + 0.004 * rng.random(len(q)), q[:, 2]); q[:, 1] += np.sign(q[:, 1] - q[:, 1].mean()) * u * 0.55; co[s_] = q
    ax = np.isin(r.held, [idx[a] for a, ws in S["axle"].items() if ws != [S["lost"]]] + [idx[w["steer"]] for w in S["wheels"] if w["steer"]]); co[ax, 2] -= np.mean([w["R"] for w in S["wheels"]]) * 0.17; low = float(co[~np.isin(r.held, list(gone))][:, 2].min()); co[:, 2] = np.where(co[:, 2] < 0, 0.002, co[:, 2])
    me = cut_mesh(r, co, lambda f: f.material_index not in soft and not any(r.held[v.index] in gone for v in f.verts))
    slots = [next(b for k, b in BURN.items() if m.startswith(k)) if m not in SOFT else B_IRON for m in mats]
    for i, b in enumerate(slots): me.materials[i] = material(b)
    # (the slots of one name made one)
    first = {b: slots.index(b) for b in slots}
    for p in me.polygons: p.material_index = first[slots[p.material_index]]
    ob, rec = static(f"SM_Junk_{S['name']}_Wreck", me, extra={"pushed_up_cm": round(-min(0, low) * 100, 1)}); J.colour(ob, burnt=True, seed=11.0)
    return ob, rec


def debris(r, S):
    """a wheel, the door and a plate, each lying on z 0 about its middle"""
    out = {}; idx = {n: i for i, n in enumerate(r.order)}
    for nm, b in (("Wheel", S["lost"]), ("Door", "door")):
        i = idx[b]; me = cut_mesh(r, r.co.copy(), lambda f: all(r.held[v.index] == i for v in f.verts)); co = np.array([v.co[:] for v in me.vertices]); sg = 1 if co[:, 1].mean() > 0 else -1; q = np.stack([co[:, 0], -co[:, 2] * sg, co[:, 1] * sg], 1); c = (q.min(0) + q.max(0)) / 2; q -= (c[0], c[1], q[:, 2].min()); me.vertices.foreach_set("co", q.ravel()); out[nm] = static(f"SM_Junk_{S['name']}_{nm}", me)
    n0 = set(bpy.data.objects); s = S.get("plate_size", 1.0); rng = random.Random(S["name"]); P = [(-0.45, -0.28, 0), (0.10, -0.34, 0), (0.47, -0.20, 0), (0.40, 0.18, 0), (0.12, 0.33, 0), (-0.38, 0.25, 0)]; patch([V(p) * s + V((rng.uniform(-.05, .05), rng.uniform(-.05, .05), 0.0)) for p in P], 0.008, S["plate"], n=(0, 0, 1), bolt=0.2, dent=0.03, step=0.09); new = [o for o in bpy.data.objects if o not in n0]; ob = K.join(new, "plate"); me = ob.data.copy(); bpy.data.objects.remove(ob); z = min(v.co.z for v in me.vertices)
    for v in me.vertices: v.co.z -= z
    ob, rec = static(f"SM_Junk_{S['name']}_Plate", me); J.colour(ob); out["Plate"] = (ob, rec); return out


# ================================================================================================ the pictures
def studio(size):
    sc = bpy.context.scene; ids = bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items.keys(); sc.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in ids else "BLENDER_EEVEE_NEXT"; sc.render.resolution_x, sc.render.resolution_y = size; sc.render.image_settings.file_format = "PNG"
    try: sc.eevee.taa_render_samples = 24; sc.eevee.use_shadows = True
    except Exception as e: print("eevee", e)
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True; bg = w.node_tree.nodes["Background"]; bg.inputs[0].default_value = (0.52, 0.62, 0.78, 1); bg.inputs[1].default_value = 0.85; sc.view_settings.view_transform = "AgX"; sc.view_settings.look = "AgX - Medium High Contrast"; sc.view_settings.exposure = 0.0
    for rot, e, a, c in (((0.72, 0.18, 0.75), 4.2, 0.02, (1, 0.93, 0.82)), ((1.0, -0.3, -2.3), 1.5, 0.3, (0.75, 0.85, 1.0))): L = bpy.data.lights.new("s", "SUN"); L.energy = e; L.angle = a; L.color = c; o = bpy.data.objects.new("s", L); o.rotation_euler = rot; sc.collection.objects.link(o)
    me = bpy.data.meshes.new("ground"); me.from_pydata([(-60, -60, 0), (60, -60, 0), (60, 60, 0), (-60, 60, 0)], [], [(0, 1, 2, 3)]); g = bpy.data.objects.new("ground", me); sc.collection.objects.link(g); m = bpy.data.materials.new("ground"); m.use_nodes = True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.36, 0.27, 0.18, 1); m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1; me.materials.append(m)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); sc.collection.objects.link(cam); sc.camera = cam; return cam


def look(cam, az, el, look_at, dist, lens=60, ortho=None):
    a, e = math.radians(az), math.radians(el); d = V((math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e))); cam.location = V(look_at) + d * dist; cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler(); cam.data.lens = lens; cam.data.type = "ORTHO" if ortho else "PERSP"; cam.data.clip_end = 300
    if ortho: cam.data.ortho_scale = ortho


def shot(path): bpy.context.scene.render.filepath = path; bpy.ops.render.render(write_still=True)


def people(C, tag, matrix=None):
    out = []
    for n, a, b, rad in C: o = J.limb(a, b, rad); o.name = tag; out.append(o)
    if matrix is not None:
        for o in out: o.matrix_world = matrix @ o.matrix_world
    return out


def pictures(r, S, acts, folder, quick, statics=None):
    os.makedirs(folder, exist_ok=True); W, H = 960, 600; cam = studio((W, H)); lo, hi = r.co.min(0), r.co.max(0); mid = V(((lo[0] + hi[0]) / 2, 0, min(hi[2], S.get("top", hi[2])) * 0.46)); L = hi[0] - lo[0]; far = L * 2.0 + 1.2; f = lambda n: os.path.join(folder, n + ".png"); sc = bpy.context.scene
    fig = people(J.standing((mid.x + 0.2, hi[1] + 0.8, 0)), "fig"); (R31.use(r.arm, acts["Idle"]) if acts else None); sc.frame_set(0)
    ref = lambda on: [setattr(o, "hide_render", not on) for o in fig]
    ref(True); look(cam, 38, 14, mid, far); shot(f("01_three_quarter"))
    ref(False); look(cam, 90, 2, mid, 30, ortho=L * 1.12); shot(f("02_left")); look(cam, -90, 2, mid, 30, ortho=L * 1.12); shot(f("03_right"))
    sc.render.resolution_x = 640; wide = max(hi[1] - lo[1], hi[2]) * 1.45; look(cam, 0, 4, mid, 30, ortho=wide); shot(f("04_front")); look(cam, 180, 4, mid, 30, ortho=wide); shot(f("05_rear")); sc.render.resolution_x = W; look(cam, 90.01, 89.9, mid, 30, ortho=max(L * 1.12, (hi[1] - lo[1]) * 1.75)); cam.rotation_euler = (0, 0, PI / 2 * 0); shot(f("06_top"))
    look(cam, 215, 24, mid, far); shot(f("07_back_quarter")); look(cam, -42, 20, mid, far * 0.95); shot(f("08_right_quarter"))
    men = [people(C, "man") for C in S["men"].values()]
    for k, (az, el, at, d) in enumerate(S["close"]): look(cam, az, el, at, d, 45); shot(f(f"1{k}_seats"))
    look(cam, 60, 26, mid, far * 0.85); shot(f("09_manned"))
    for o in men: [bpy.data.objects.remove(x, do_unlink=True) for x in o]
    for k, (az, el, at, d) in enumerate(S.get("detail", [])): look(cam, az, el, at, d, 50); shot(f(f"2{k}_detail"))
    if quick: return
    for n, act in acts.items():
        R31.use(r.arm, act); end = int(act.frame_range[1])
        for k, u in enumerate({"Idle": (0, 0.25, 0.5, 0.75), "Drive": (0, 0.2, 0.4, 0.7), "Hit": (0, 0.12, 0.25, 0.5), "Death": (0.06, 0.15, 0.3, 0.45, 0.65, 1.0)}[n]): sc.frame_set(int(round(u * end))); look(cam, -52 if n == "Death" else 48, 16, mid - V((0, 0, 0.1)), far * (1.15 if n == "Death" else 0.92)); shot(f(f"3_{n}_{k}"))
    R31.use(r.arm, acts["Death"]); sc.frame_set(int(acts["Death"].frame_range[1])); look(cam, 60, 20, mid, far * 1.1); shot(f("4_Death_end_left")); r.ob.hide_render = True
    for n, ob in (statics or {}).items():
        ob.hide_render = False; b = np.array([v.co[:] for v in ob.data.vertices]); c = V((b.min(0) + b.max(0)) / 2); s = float((b.max(0) - b.min(0)).max())
        for k, az in enumerate((40, 220) if n == "Wreck" else (40,)): look(cam, az, 22 if n == "Wreck" else 40, c, s * (2.7 if n == "Wreck" else 1.9) + 0.5); shot(f(f"5_{n}_{k}"))
        ob.hide_render = True
    r.ob.hide_render = False


# ================================================================================================ the run
C_fall = {}


def run(name, make):
    t0 = time.time(); K.reset(); random.seed(32); J.RNG.seed(32); r, S = make(); n = {w["b"]: w for w in S["wheels"]}; S["path"] = 2 * PI * S["wheels"][0]["R"] * S["wheels"][0]["turns"]; S.setdefault("hit_T", 0.7); S.setdefault("death_T", 2.0); S.setdefault("hit_T", 0.7)
    kinds = {}; own = {id(o) for o, _ in r.items}; stray = [o.name for o in bpy.context.scene.objects if o.type == "MESH" and id(o) not in own and o not in [x for x, _ in r.items]]; assert not stray, stray
    for o, _ in r.items: k = o.name.split(".")[0]; kinds[k] = kinds.get(k, 0) + sum(len(p.vertices) - 2 for p in o.data.polygons)
    print("  ", dict(sorted(kinds.items(), key=lambda e: -e[1])))
    ob = r.build(); weights(r); J.colour(ob, [w["b"] for w in S["wheels"]]); print("JUNK32", name, "tris", r.tris, "verts", len(r.co), "slots", len(ob.data.materials), "bones", len(r.order), "box", r.co.min(0).round(2), r.co.max(0).round(2), f"{time.time() - t0:.0f}s", flush=True)
    by = {}
    for t in ob.data.loop_triangles: by[ob.data.materials[t.material_index].name] = by.get(ob.data.materials[t.material_index].name, 0) + 1
    print("  ", by); sheets = os.path.join(K.ARGS[K.ARGS.index("--sheets") + 1], name) if "--sheets" in K.ARGS else None; quick = "--quick" in K.ARGS
    print("   fits", fits(r, S)); print("   steer", widest(r, S), "boxes", boxes(r, S), flush=True)
    if quick: pictures(r, S, {}, sheets, True); return
    C = Clips(r, S); C_fall.clear(); C_fall.update(C.fall); T = {"Idle": 2.0, "Drive": S["drive_T"], "Hit": S["hit_T"], "Death": S["death_T"]}; clips = {"Idle": R31.frames(r, C.idle, T["Idle"]), "Drive": R31.frames(r, C.drive, T["Drive"]), "Hit": R31.frames(r, C.hit, T["Hit"]), "Death": R31.frames(r, C.death, T["Death"])}
    acts = {k: R31.key(r.arm, k, f) for k, f in clips.items()}; got = measure(r, S, acts); whole = max(off_blender(r, acts[k], [0.2, 0.5]) for k in acts); lo, hi = r.co.min(0), r.co.max(0); solid = r.co[~np.isin(r.held, [r.order.index(b) for f, _ in r.flags for b in f])]
    ang = widest(r, S); front = [w for w in S["wheels"] if w["steer"]]; still = [w for w in S["wheels"] if not w["steer"] and w["b"] != "wheel_side"]; wb = abs(front[0]["c"].x - np.mean([w["c"].x for w in still])); track = lambda ws: round(abs(ws[0]["c"].y - ws[-1]["c"].y) * 100, 1); a = math.radians(ang); rad = wb / math.tan(a) if ang else 0
    bones_at = lambda b: ue(r.head[b])
    rec = {"fbx": f"SK_Junk_{name}.fbx", "triangles": r.tris, "slots": [m.name for m in ob.data.materials], "bones": r.order, "size_cm": [round(float(x) * 100, 1) for x in hi - lo], "box_cm": {"min": [round(float(lo[0]) * 100, 1), round(float(-hi[1]) * 100, 1), round(float(lo[2]) * 100, 2)], "max": [round(float(hi[0]) * 100, 1), round(float(-lo[1]) * 100, 1), round(float(hi[2]) * 100, 1)]}, "size_without_flags_cm": [round(float(x) * 100, 1) for x in solid.max(0) - solid.min(0)],
           "wheelbase_cm": round(wb * 100, 1), "track_cm": {a_: track([n[w] for w in ws]) for a_, ws in S["axle"].items() if len(ws) == 2}, "wheels": [{"bone": w["b"], "at_cm": ue(w["c"]), "radius_cm": round(w["R"] * 100, 1), "width_cm": round(w["w"] * 100, 1), "steer": w["steer"], "turns_a_loop": w["turns"], "deg_per_cm": round(360 / (2 * PI * w["R"] * 100), 4)} for w in S["wheels"]],
           "drive": {"length_s": round((len(clips["Drive"]) - 1) / R31.FPS, 4), "path_cm": round(S["path"] * 100, 1), "speed_cm_s": round(S["path"] * 100 / ((len(clips["Drive"]) - 1) / R31.FPS), 1)}, "clips_s": {k: round((len(f) - 1) / R31.FPS, 4) for k, f in clips.items()},
           "steer": {"widest_deg": ang, "turning_radius_cm": round(rad * 100), "axis": [round(x, 4) if i != 1 else round(-x, 4) for i, x in enumerate(S.get("steer_axis", V((0, 0, 1))))], "how": "measured: the widest angle at which no front wheel meets the vehicle with its body 5 cm down; radius = wheelbase / tan(angle), to the middle of the fixed axles"},
           "seats": {b: {"bone": b, "on": r.parent[b], "at_cm": bones_at(b), "faces": [1, 0, 0], "what": "the middle of the cushion's top under the hips; he faces +X"} for b in ("seat_driver", "seat_gunner")}, "men": fits(r, S),
           "gun": {"yaw_at_cm": bones_at("gun_yaw"), "pitch_at_cm": bones_at("gun_pitch"), "muzzle_in_gun_pitch_cm": ue(S["muzzle"]), "arc_deg": S["gun_arc"]}, "exhausts": {b: {"bone": b, "at_cm": ue(p), "in_bone_cm": ue(p - r.head[b])} for b, p in S["exhaust"].items()},
           "collision": [{"bone": b, "centre_cm": ue(c), "half_cm": [round(x * 100, 1) for x in h], "in_bone_cm": ue(V(c) - r.head[b])} for b, c, h in S["boxes"]], "collision_holds_share": boxes(r, S), "lost_wheel": S["lost"], "measured": {**got, "skin_off_blender_cm": whole}}
    hulk, wr = wreck(r, S, C); bits = debris(r, S); rec["wreck"] = wr; rec["debris"] = {k: v[1] for k, v in bits.items()}
    print(json.dumps({k: rec[k] for k in ("size_cm", "drive", "steer", "men", "collision_holds_share")}), flush=True)
    for k, v in rec["measured"].items(): print("  ", k, v)
    print("  ", wr, rec["debris"])
    if sheets: pictures(r, S, acts, sheets, False, {"Wreck": hulk, **{k: v[0] for k, v in bits.items()}})
    if "--noexport" in K.ARGS: return
    for o in [o for o in bpy.context.scene.objects if o not in (r.ob, r.arm)]: bpy.data.objects.remove(o, do_unlink=True)
    base = R31.write(r, clips); rec["read_back"] = R31.read_back(base + ".fbx"); R31.save_json("junkcars32", name, rec); print("   back", {k: v for k, v in rec["read_back"].items()}, f"{time.time() - t0:.0f}s", flush=True)


MADE = {n: f for n, f in (("Buggy", globals().get("buggy")), ("Pickup", globals().get("pickup")), ("WarRig", globals().get("warrig")), ("Sidecar", globals().get("sidecar"))) if f}
if __name__ == "__main__":
    for n_, f_ in MADE.items():
        if K.want(n_): run(n_, f_)
