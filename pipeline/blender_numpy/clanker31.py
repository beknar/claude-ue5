"""The list of 2026-12-24, PR 10 ("some mechanical steampunk clankers walking around", after E:\\tmp\\ashen1.png and ashen2.png): three
riveted boiler automatons for Ashenreach's streets, made from boxes, turned shapes and pipes with kit31's common code, each part held
wholly by one bone (rig31.py).

    Porter  2.2 m: a copper boiler on iron legs, two amber eyes under a domed cap, a flywheel at its hip, strongboxes on its back
    Walker  3.0 m: the round-bodied one of ashen1.png: an iron ball of a boiler, four round eyes, a glowing grate under them, a copper
            turret, short stacks on its shoulders, heavy hanging arms
    Hauler  4.5 m: the one before the great forge in ashen2.png: a banded barrel of a boiler tapering under, a tall flared chimney, pipes
            round its shoulders, a small furnace window, segmented arms, a hopper on its back

    blender -b -P clanker31.py -- <out dir> [--only Porter,Walker,Hauler] [--maps <dir of T31_*_D.png ...>]

<out dir>: claude_ue5/SourceArt/list31/kits/walkers (ignored) for the stage, pipeline/unreal/walkers31.py. Each to <out>/SK_Clanker_<Kind>.fbx (cm; its clips the takes) and .glb (metres, for asset_viewer31.py), its measures into
claude_ue5/SourceArt/list31/clanker31.json. The front +X. Slots: T31_iron_rivet, T31_copper_rivet, T31_brass_worn, T31_glow_orange,
T31_glow_amber.

Clips (30 a second): Idle; Walk (in place: the planted foot goes back under it at one speed, `stride_cm` a loop, so the game plays it at
speed / walk_speed_cm_s); Turn (to its left on the spot, `turn_deg` a loop) and TurnR (to its right): the planted feet hold the ground
while the game turns it; Vent (it squats, shakes and lets its steam go from `vent_from_s` to `vent_to_s`). Every clip but Walk and the turns
begins and ends in Idle's first pose. The feet are solved from the ground up, so what `measured` says of them is read back from the
keys, at the frames and half way between them: the lowest point of the soles, how far a planted foot slides, how far a joint opens."""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Matrix, Vector
import kit31 as K
import rig31 as R31
from rig31 import V, rx, ry, rz, stick, place, move, toward, smooth01

IRON, COPPER, BRASS, FIRE, EYE = "iron_rivet", "copper_rivet", "brass_worn", "glow_orange", "glow_amber"
PI = math.pi


# ================================================================================================ the parts
def disc(at, axis, r, w, mat=IRON, seg=18, dome=0.25):
    """a joint: a drum of radius r and width w about an axis, its ends a little domed"""
    a = V(axis).normalized(); h = w / 2
    return stick(V(at) - a * h, V(at) + a * h, [(0, -dome * r * 0.35), (r * 0.55, -dome * r * 0.3), (r * 0.9, 0), (r, w * 0.12), (r, w * 0.88), (r * 0.9, w), (r * 0.55, w + dome * r * 0.3), (0, w + dome * r * 0.35)], mat, seg)


def rivets(points, r, mat=IRON):
    """rivet heads: [(place, way out), ...], one mesh of six-sided domes"""
    import bmesh
    bm = bmesh.new()
    for p, n in points:
        M = Matrix.Translation(p) @ toward(n); lo = [bm.verts.new(M @ V((r * math.cos(k * PI / 3), r * math.sin(k * PI / 3), -r * 0.15))) for k in range(6)]
        hi = [bm.verts.new(M @ V((r * 0.55 * math.cos(k * PI / 3), r * 0.55 * math.sin(k * PI / 3), r * 0.6))) for k in range(6)]
        for k in range(6): bm.faces.new([lo[k], lo[(k + 1) % 6], hi[(k + 1) % 6], hi[k]])
        bm.faces.new(hi)
    return K.uv_box(K.link(bm, "rivets", mat, True), mat)


def ring_rivets(at, r, n, size, axis=(0, 0, 1), arc=(0.0, 2 * PI), out=1.0, mat=IRON):
    """n rivets round a circle of radius r about an axis; out: their way (1 from the middle, 0 along the axis)"""
    M = Matrix.Translation(at) @ toward(axis); full = abs(arc[1] - arc[0] - 2 * PI) < 1e-6; P = []
    for k in range(n):
        a = arc[0] + (arc[1] - arc[0]) * k / (n if full else max(n - 1, 1)); d = V((math.cos(a), math.sin(a), 0))
        P.append((M @ (d * r), M.to_3x3() @ (d * out + V((0, 0, 1 - out)))))
    return rivets(P, size, mat)


def bend(points, n=5):
    """a pipe's way made round (Catmull-Rom through its points)"""
    P = [V(p) for p in points]; P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; out = []
    for a, b, c, d in zip(P, P[1:], P[2:], P[3:]):
        for k in range(n):
            t = k / n; out.append(0.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out + [P[-2]]


def pipe(points, r, mat=IRON, seg=9, n=5): return K.tube(bend(points, n), r, mat, seg)


def flange(at, axis, r, w, mat=BRASS, seg=18):
    a = V(axis).normalized(); return stick(V(at) - a * w / 2, V(at) + a * w / 2, [(r * 0.7, 0), (r, 0), (r, w), (r * 0.7, w)], mat, seg)


def eye(at, way, r, glow=EYE, rim=BRASS, bars=1, seg=18):
    """a round lit porthole: its rim, its glass, bars across it"""
    a = V(way).normalized(); at = V(at); M = Matrix.Translation(at) @ toward(a)
    o = [stick(at - a * r * 0.5, at + a, [(r * 1.0, 0), (r * 1.3, 0.0), (r * 1.34, r * 0.5), (r * 1.22, r * 0.78), (r * 1.0, r * 0.8), (r * 0.94, r * 0.55)], rim, seg),
         stick(at, at + a, [(r * 0.98, -0.02 * r), (r * 0.7, r * 0.14), (r * 0.35, r * 0.2), (0, r * 0.22)], glow, seg)]
    for k in range(bars):
        q = PI * k / max(bars, 1) + PI / 4 * (bars > 1)
        o.append(place(K.box((r * 2.1, r * 0.14, r * 0.12), (0, 0, r * 0.3), IRON), M @ Matrix.Rotation(q + PI / 2, 4, "Z")))
    o.append(rivets([(M @ V((r * 1.17 * math.cos(q), r * 1.17 * math.sin(q), r * 0.29)), a) for q in [PI / 4 * j for j in range(8)]], r * 0.1, IRON))
    return o


def grate(at, pitch, w, h, yaw=0.0, n=5, glow=FIRE):
    """a furnace mouth: an arched frame, bars before a glow; at: its foot's middle, leaned by pitch (its face looking down for +)"""
    M = Matrix.Translation(at) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Rotation(pitch, 4, "Y"); o = []; A = K.arch(w, h, h * 0.5, 5, False)
    o.append(K.prism(A, 0.02 * w, (0.0, 0, 0), glow)); o.append(K.ring(A, w * 0.13, w * 0.34, (w * 0.06, 0, 0), BRASS))
    o.append(K.box((w * 0.36, w * 1.3, w * 0.12), (w * 0.07, 0, -w * 0.12), IRON, bevel=w * 0.03))
    for k in range(n):
        y = w * (-0.5 + (k + 1) / (n + 1)); top = h * 0.5 + math.sqrt(max(0.0, 1 - (2 * y / w) ** 2)) * h * 0.5
        o.append(K.tube([(w * 0.09, y, 0), (w * 0.09, y, top)], w * 0.03, IRON, 6))
    o.append(K.tube([(w * 0.11, -w / 2, h * 0.42), (w * 0.11, w / 2, h * 0.42)], w * 0.03, IRON, 6))
    return [place(p, M) for p in o]


def stack(at, r, h, mat=IRON, way=(0, 0, 1), flare=1.45, seg=16):
    """a chimney: a foot flange, a shaft with a band, a flared collar open at its top"""
    a, w = V(at), V(way).normalized()
    return [stick(a, a + w * h, [(r * 1.5, 0), (r * 1.5, r * 0.3), (r * 1.1, r * 0.45), (r, h * 0.3), (r, h * 0.72), (r * flare, h * 0.86), (r * flare, h * 0.97), (r * flare * 0.93, h), (r * flare * 0.8, h), (r * 0.8, h * 0.84), (0, h * 0.82)], mat, seg),
            flange(a + w * h * 0.55, w, r * 1.12, r * 0.35, BRASS, seg), flange(a + w * h * 0.93, w, r * flare * 1.05, r * 0.22, BRASS, seg)]


def wheel(at, r, w, axis=(0, 1, 0), spokes=6):
    """a flywheel about an axis"""
    M = Matrix.Translation(at) @ toward(axis); o = [K.lathe([(r * 0.84, -w / 2), (r, -w / 2), (r, w / 2), (r * 0.84, w / 2), (r * 0.84, -w / 2)], (0, 0, 0), IRON, 22),
        K.lathe([(0, -w * 0.9), (r * 0.18, -w * 0.9), (r * 0.18, w * 0.9), (0, w * 0.9)], (0, 0, 0), BRASS, 10)]
    for k in range(spokes): o.append(place(K.box((r * 0.72, r * 0.09, w * 0.45), (r * 0.5, 0, -w * 0.22), BRASS), Matrix.Rotation(2 * PI * k / spokes, 4, "Z")))
    return [place(p, M) for p in o]


def foot(S, y, L, W, H, ax=0.0):
    """a flat iron foot, its sole on the ground: a sole plate, an instep, three toes, a heel; the sole's corners"""
    o = [K.box((L * 0.62, W, H * 0.42), (ax, y, 0), IRON, bevel=H * 0.08),
         K.box((L * 0.42, W * 0.72, H * 0.5), (ax - L * 0.02, y, H * 0.4), IRON, bevel=H * 0.16),
         K.box((L * 0.2, W * 0.6, H * 0.55), (ax - L * 0.36, y, 0), IRON, bevel=H * 0.1)]
    for k in (-1, 0, 1):
        x = ax + L * (0.40 + (0.05 if k == 0 else 0)); o.append(K.box((L * 0.3, W * 0.27, H * 0.5), (x, y + k * W * 0.345, 0), IRON, bevel=H * 0.1))
        o.append(K.box((L * 0.11, W * 0.29, H * 0.6), (x + L * 0.12, y + k * W * 0.345, 0), BRASS, bevel=H * 0.1))
    o.append(rivets([(V((ax + dx * L, y + dy * W, H * 0.42)), (0, 0, 1)) for dx in (-0.25, 0.24) for dy in (-0.42, 0.42)], H * 0.09, BRASS))
    x0, x1 = ax - L * 0.46, ax + L * 0.625
    return o, [V((x0, y - W * 0.3, 0)), V((x0, y + W * 0.3, 0)), V((x1, y - W * 0.49, 0)), V((x1, y + W * 0.49, 0)), V((ax - L * 0.31, y - W / 2, 0)), V((ax - L * 0.31, y + W / 2, 0))]


def claw(at, r, L, side):
    """three iron fingers half shut round a palm, hanging down from the wrist"""
    at = V(at); o = [stick(at, at - V((0, 0, L * 0.3)), [(r * 0.7, -0.02), (r, 0.02), (r * 1.08, "0.5"), (r * 0.9, 1.0 * L * 0.3), (0, L * 0.32)], IRON, 14), flange(at - V((0, 0, L * 0.13)), (0, 0, 1), r * 1.14, L * 0.06, BRASS, 14)]
    for q in (0.0, 2.2, -2.2):
        d = V((math.cos(q), math.sin(q), 0)); a = at + d * r * 0.72 - V((0, 0, L * 0.26)); b = a + d * r * 0.75 - V((0, 0, L * 0.3)); c = b - d * r * 0.75 - V((0, 0, L * 0.4))
        t = d.cross(V((0, 0, 1)))
        o += [disc(a, t, r * 0.24, r * 0.5, BRASS, 10), stick(a, b, [(r * 0.24, 0), (r * 0.2, "1.0")], IRON, 8), disc(b, t, r * 0.24, r * 0.46, IRON, 10),
              stick(b, c, [(r * 0.24, 0), (r * 0.18, "0.55"), (0.0, "1.0")], IRON, 8)]
    return o


# ================================================================================================ the body plan they share
def limbs(rig, S):
    """the bones and parts of the legs and arms of a spec S (metres, its left side's; mirrored to its right)"""
    q = S["q"]; rig.bone("root", None, (0, 0, 0)); rig.bone("hips", "root", S["hips"]); rig.bone("body", "hips", S["body"]); rig.bone("head", "body", S["head"])
    S["sole"] = {}
    for sd, m in (("L", 1), ("R", -1)):
        F = lambda p: V((p[0], p[1] * m, p[2]))
        H, N, A = F(S["hip"]), F(S["knee"]), F(S["ankle"])
        rig.bone("thigh_" + sd, "hips", H); rig.bone("shin_" + sd, "thigh_" + sd, N); rig.bone("foot_" + sd, "shin_" + sd, A)
        # ---- the thigh: a strut in a sleeve; the hip's drum
        t = q * S.get("leg", 1.0)
        rig.on("thigh_" + sd, disc(H, (0, 1, 0), 0.165 * t, 0.17 * t, IRON, 20), disc(H + V((0, 0.09 * t * m, 0)), (0, 1, 0), 0.075 * t, 0.06 * t, BRASS, 12),
               ring_rivets(H + V((0, 0.088 * t * m, 0)), 0.122 * t, 8, 0.012 * t, (0, m, 0), out=0.0, mat=BRASS),
               stick(H, N, [(0.1 * t, 0.04 * t), (0.115 * t, 0.10 * t), (0.115 * t, "0.52"), (0.1 * t, "0.55"), (0.07 * t, "0.57"), (0.062 * t, "1.0")], COPPER if S["skin"] == COPPER else IRON, 14),
               flange(H.lerp(N, 0.5), N - H, 0.128 * t, 0.045 * t, BRASS, 14), flange(H.lerp(N, 0.27), N - H, 0.122 * t, 0.03 * t, IRON, 14))
        # ---- the shin: the knee's drum and cap, a flared casing with bands
        rig.on("shin_" + sd, disc(N, (0, 1, 0), 0.115 * t, 0.2 * t, IRON, 16), disc(N, (0, 1, 0), 0.05 * t, 0.25 * t, BRASS, 10),
               stick(N + V((0.05 * t, 0, 0.01)), N + V((0.3 * t, 0, 0.03 * t)), [(0.1 * t, 0), (0.092 * t, 0.05 * t), (0.06 * t, 0.085 * t), (0, 0.1 * t)], S["skin"], 12),
               stick(N, A, [(0.055 * t, 0.06 * t), (0.085 * t, 0.12 * t), (0.128 * t, "0.45"), (0.135 * t, "0.78"), (0.11 * t, "0.86"), (0.06 * t, "0.9"), (0.05 * t, "1.0")], IRON, 16),
               flange(N.lerp(A, 0.45), A - N, 0.142 * t, 0.04 * t, BRASS, 16), flange(N.lerp(A, 0.76), A - N, 0.147 * t, 0.045 * t, BRASS, 16),
               ring_rivets(N.lerp(A, 0.6), 0.134 * t, 10, 0.013 * t, A - N))
        o, sole = foot(S, A.y, S["foot"][0], S["foot"][1], S["foot"][2], A.x + S["foot"][3]); S["sole"]["foot_" + sd] = sole
        rig.on("foot_" + sd, o, disc(A, (0, 1, 0), 0.085 * t, 0.2 * t, BRASS, 14), stick(A, A - V((0, 0, A.z * 0.75)), [(0.08 * t, 0), (0.11 * t, "1.0")], IRON, 12))
        # ---- the piston behind it: its cylinder on the thigh, its rod on the shin, each aimed at the other
        P0 = H.lerp(N, 0.12) + V((-0.15 * t, 0.0, 0)); P1 = N.lerp(A, 0.5) + V((-0.15 * t, 0.0, 0)); D = P1 - P0
        rig.bone("pcyl_" + sd, "thigh_" + sd, P0); rig.bone("prod_" + sd, "shin_" + sd, P1); S.setdefault("pistons", {})[sd] = (P0, P1)
        rig.on("thigh_" + sd, K.tube([P0, P0 + V((0.12 * t, 0, 0))], 0.03 * t, IRON, 8)); rig.on("shin_" + sd, K.tube([P1, P1 + V((0.1 * t, 0, 0))], 0.03 * t, IRON, 8))
        rig.on("pcyl_" + sd, disc(P0, (0, 1, 0), 0.045 * t, 0.09 * t, BRASS, 10), stick(P0, P1, [(0.03 * t, 0), (0.045 * t, 0.03 * t), (0.045 * t, "0.56"), (0.054 * t, "0.57"), (0.054 * t, "0.62"), (0.026 * t, "0.63")], COPPER, 12))
        rig.on("prod_" + sd, disc(P1, (0, 1, 0), 0.04 * t, 0.09 * t, BRASS, 10), stick(P1, P0, [(0.022 * t, 0), (0.022 * t, "0.72")], BRASS, 8))
        # ---- the arm
        a = q * S.get("arm", 1.0); G, E, W_ = F(S["shoulder"]), F(S["elbow"]), F(S["wrist"])
        rig.bone("arm_" + sd, "body", G); rig.bone("fore_" + sd, "arm_" + sd, E); rig.bone("hand_" + sd, "fore_" + sd, W_); r = 0.21 * a
        rig.on("arm_" + sd, stick(G - V((0, 0.17 * a * m, 0)), G + V((0, m, 0)), [(r * 0.8, 0), (r, 0.03 * a), (r * 1.02, 0.14 * a), (r * 0.9, 0.26 * a), (r * 0.6, 0.35 * a), (0, 0.39 * a)], S["skin"], 20),
               flange(G - V((0, 0.02 * a * m, 0)), (0, 1, 0), r * 1.07, 0.05 * a, BRASS, 20), ring_rivets(G + V((0, 0.075 * a * m, 0)), r * 0.915, 10, 0.014 * a, (0, m, 0), out=0.75),
               stick(G, E, [(0.09 * a, 0), (0.11 * a, 0.18 * a), (0.11 * a, "0.6"), (0.125 * a, "0.63"), (0.125 * a, "0.72"), (0.08 * a, "0.76"), (0.07 * a, "1.0")], IRON, 14),
               flange(G.lerp(E, 0.52), E - G, 0.122 * a, 0.03 * a, BRASS, 14))
        f = [(0.07 * a, 0.02 * a), (0.12 * a, 0.09 * a), (0.15 * a, "0.28")]
        for k in range(S.get("rings", 3)): b0 = 0.30 + 0.56 * k / S.get("rings", 3); b1 = 0.30 + 0.56 * (k + 0.82) / S.get("rings", 3); f += [(0.165 * a, str(b0)), (0.165 * a, str(b1)), (0.14 * a, str(b1 + 0.01))]
        f += [(0.13 * a, "0.92"), (0.07 * a, "0.95"), (0.06 * a, "1.0")]
        rig.on("fore_" + sd, disc(E, (0, 1, 0), 0.115 * a, 0.2 * a, IRON, 16), disc(E, (0, 1, 0), 0.05 * a, 0.25 * a, BRASS, 10), stick(E, W_, f, IRON, 18),
               flange(E.lerp(W_, 0.26), W_ - E, 0.16 * a, 0.03 * a, BRASS, 18), ring_rivets(E.lerp(W_, 0.9), 0.133 * a, 8, 0.013 * a, W_ - E),
               K.tube(bend([E + V((-0.02, 0.1 * a * m, -0.04 * a)), E.lerp(W_, 0.35) + V((-0.13 * a, 0.13 * a * m, 0)), E.lerp(W_, 0.8) + V((-0.08 * a, 0.14 * a * m, 0))], 4), 0.02 * a, COPPER, 6))
        rig.on("hand_" + sd, claw(W_, 0.105 * a, S["hand"], m))
    for n, b, at in S["vents"]: rig.bone(n, b, at)
    if "wheel" in S: rig.bone("wheel", S["wheel"][0], S["wheel"][1])


def bands(rig, bone, at, prof, zs, over, w, mat, nr=0, rs=0.014, seg=28):
    """hoops round a turned body at heights zs, standing `over` out of it, with nr rivets each"""
    P = sorted((z, r) for r, z in prof if r > 0.01)
    for z in zs:
        r = float(np.interp(z, [p[0] for p in P], [p[1] for p in P])); rig.on(bone, stick(V(at) + V((0, 0, z - w / 2)), V(at) + V((0, 0, z + w / 2)), [(r - 0.02, 0), (r + over, 0.0), (r + over, w), (r - 0.02, w)], mat, seg))
        if nr: rig.on(bone, ring_rivets(V(at) + V((0, 0, z)), r + over, nr, rs, mat=IRON if mat != IRON else BRASS))


def surface(at, r, az, el): d = V((math.cos(el) * math.cos(az), math.cos(el) * math.sin(az), math.sin(el))); return V(at) + d * r, d


def porter():
    S = dict(q=0.70, leg=1.0, arm=1.0, skin=COPPER, hips=(0, 0, 0.98), body=(0, 0, 1.06), head=(0.02, 0, 1.72), hip=(0, 0.20, 0.97), knee=(0.10, 0.21, 0.56), ankle=(0, 0.21, 0.14),
             foot=(0.36, 0.21, 0.12, 0.05), shoulder=(0, 0.45, 1.53), elbow=(-0.05, 0.55, 1.18), wrist=(0.06, 0.55, 0.84), hand=0.22,
             vents=[("vent_L", "body", (-0.16, 0.17, 2.18)), ("vent_R", "body", (0.12, -0.36, 1.36))], wheel=("body", (0.02, 0.0, 0.0)))
    S["wheel"] = ("body", (-0.02, -0.365, 1.22))
    rig = R31.Rig("Clanker_Porter"); limbs(rig, S)
    rig.on("hips", K.box((0.24, 0.30, 0.15), (0, 0, 0.90), IRON, bevel=0.03), stick((0, 0, 1.0), (0, 0, 1.12), [(0.13, 0), (0.16, 0.04), (0.16, 0.12)], IRON, 18), disc((0, 0, 0.97), (0, 1, 0), 0.09, 0.44, BRASS, 14))
    B = [(0, 0), (0.17, 0.0), (0.235, 0.06), (0.305, 0.18), (0.325, 0.32), (0.315, 0.46), (0.27, 0.57), (0.19, 0.63), (0.15, 0.65), (0, 0.66)]; at = (0, 0, 1.06)
    rig.on("body", K.lathe(B, at, COPPER, 28)); bands(rig, "body", at, B, (0.12, 0.34, 0.52), 0.012, 0.045, BRASS, 18, 0.011)
    rig.on("body", stick((0, -0.36, 1.53), (0, 0.36, 1.53), [(0.10, 0), (0.10, 0.72)], IRON, 14))
    # ---- the furnace's little door, gauges, the flywheel's bearing
    rig.on("body", grate((0.330, 0, 1.17), 0.0, 0.17, 0.17), K.box((0.10, 0.19, 0.16), (0.27, 0, 1.165), IRON, bevel=0.01), eye(*surface((0, 0, 1.46), 0.315, 0.62, 0.05), 0.042, EYE, bars=0, seg=12), eye(*surface((0, 0, 1.46), 0.315, -0.62, 0.05), 0.042, EYE, bars=0, seg=12))
    rig.on("body", stick((-0.02, -0.28, 1.22), (-0.02, -0.40, 1.22), [(0.05, 0), (0.05, 0.12)], IRON, 10)); rig.on("wheel", wheel((-0.02, -0.365, 1.22), 0.155, 0.04))
    # ---- the head: a collar, a domed cap with a brim, two eyes, a breathing grille
    rig.on("head", stick((0.02, 0, 1.70), (0.02, 0, 2.03), [(0.12, 0), (0.12, 0.03), (0.145, 0.05), (0.15, 0.17), (0.185, 0.185), (0.185, 0.205), (0.145, 0.215), (0.12, 0.27), (0.07, 0.31), (0, 0.325)], COPPER, 24), flange((0.02, 0, 1.895), (0, 0, 1), 0.192, 0.022, BRASS, 24))
    for m in (1, -1): rig.on("head", eye((0.02 + 0.156 * math.cos(0.42), 0.156 * math.sin(0.42) * m, 1.825), (math.cos(0.42), math.sin(0.42) * m, 0), 0.040, EYE, bars=0, seg=14))
    for k in range(3): rig.on("head", K.box((0.03, 0.09, 0.010), (0.158, 0, 1.740 + 0.018 * k), IRON))
    rig.on("head", stick((0.02, 0, 2.01), (0.02, 0, 2.10), [(0.03, 0), (0.022, 0.05), (0.03, 0.06), (0, 0.09)], BRASS, 10))
    # ---- the back: a frame, a boiler tank, two strongboxes, the chimney at its left
    rig.on("body", K.box((0.05, 0.54, 0.05), (-0.31, 0, 1.12), IRON), K.box((0.36, 0.52, 0.035), (-0.44, 0, 1.12), IRON, bevel=0.008))
    for y in (-0.24, 0.24): rig.on("body", K.box((0.04, 0.04, 0.50), (-0.30, y, 1.10), IRON), K.tube([(-0.60, y, 1.14), (-0.30, y, 1.42)], 0.014, BRASS, 6))
    for (sx, sy, sz), (x, y, z) in (((0.30, 0.44, 0.24), (-0.47, 0.0, 1.157)), ((0.25, 0.34, 0.19), (-0.45, 0.03, 1.400))):
        rig.on("body", K.box((sx, sy, sz), (x, y, z), IRON, bevel=0.012))
        for k in (-0.3, 0.3): rig.on("body", K.box((sx + 0.014, 0.035, sz + 0.012), (x, y + k * sy, z - 0.004), BRASS))
        rig.on("body", K.box((0.02, 0.07, 0.07), (x - sx / 2, y, z + sz * 0.5), BRASS, bevel=0.006), rivets([(V((x - sx / 2, y + a * sy, z + b * sz)), (-1, 0, 0)) for a in (-0.42, 0.42) for b in (0.12, 0.88)], 0.011, BRASS))
    rig.on("body", stack((-0.16, 0.17, 1.58), 0.05, 0.60, IRON), pipe([(-0.05, 0.28, 1.30), (-0.20, 0.33, 1.36), (-0.24, 0.27, 1.55), (-0.16, 0.17, 1.62)], 0.026, COPPER),
           pipe([(0.10, -0.29, 1.46), (0.15, -0.37, 1.44), (0.12, -0.36, 1.36)], 0.022, BRASS, 8, 4), pipe([(0.24, 0.20, 1.18), (0.30, 0.17, 1.10), (0.20, 0.10, 1.03)], 0.02, COPPER, 8, 4))
    W = dict(T=1.13, stride=1.22, duty=0.62, lift=0.12, crouch=0.10, bob=0.018, sway=0.035, swing=0.42, bend=0.5, roll=0.045, yaw=0.12, turn=50.0, turn_T=1.6, idle=4.0, vent=3.2, hold=0.06)
    return rig, S, W


def walker():
    S = dict(q=0.98, leg=0.98, arm=1.12, skin=IRON, hips=(0, 0, 1.24), body=(0, 0, 1.36), head=(0, 0, 2.58), hip=(0, 0.42, 1.18), knee=(0.12, 0.45, 0.70), ankle=(0, 0.45, 0.20),
             foot=(0.56, 0.34, 0.17, 0.07), shoulder=(-0.02, 0.88, 2.22), elbow=(-0.08, 1.00, 1.66), wrist=(0.10, 1.00, 1.14), hand=0.36, rings=4,
             vents=[("vent_L", "body", (-0.24, 0.50, 2.96)), ("vent_R", "body", (-0.24, -0.50, 2.96))], wheel=("body", (-0.74, 0, 1.92)))
    rig = R31.Rig("Clanker_Walker"); limbs(rig, S); C = V((0, 0, 1.96)); r = 0.70
    rig.on("hips", K.box((0.36, 0.56, 0.22), (0, 0, 1.06), IRON, bevel=0.05), disc((0, 0, 1.18), (0, 1, 0), 0.12, 0.86, BRASS, 16), stick((0, 0, 1.24), (0, 0, 1.40), [(0.24, 0), (0.30, 0.05), (0.30, 0.15)], IRON, 22),
           pipe([(0.17, 0.16, 1.12), (0.30, 0.18, 1.18), (0.30, 0.18, 1.34)], 0.03, COPPER, 8, 4), pipe([(0.17, -0.16, 1.12), (0.30, -0.18, 1.18), (0.30, -0.18, 1.34)], 0.03, COPPER, 8, 4))
    # ---- the ball of the boiler: its plates' seams, a belt, a skirt under it
    B = [(0, -0.70)] + [(r * math.cos(e), r * math.sin(e)) for e in [math.radians(d) for d in range(-78, 79, 12)]] + [(0, 0.70)]
    rig.on("body", K.lathe(B, C, IRON, 32)); bands(rig, "body", C, B, (0.0,), 0.03, 0.10, BRASS, 30, 0.018, 32); bands(rig, "body", C, B, (-0.42, 0.40), 0.014, 0.045, IRON, 22, 0.015, 32)
    for k in range(8):
        a = PI / 8 + PI / 4 * k; pts = [surface(C, r + 0.006, a, math.radians(e)) for e in range(6, 72, 11)]
        rig.on("body", K.tube([p for p, _ in pts], 0.014, IRON, 6), rivets([(surface(C, r, a + 0.055 * s, math.radians(e))) for e in range(12, 68, 14) for s in (1, -1)], 0.013))
    # ---- its face: two great eyes, two small ones between and under, the furnace's grate
    for az, el, q in ((0.44, 0.24, 0.115), (-0.44, 0.24, 0.115), (0.0, 0.36, 0.070), (0.98, 0.20, 0.060), (-0.98, 0.20, 0.060)): rig.on("body", eye(*surface(C, r + 0.01, az, el), q, EYE, bars=2 if q > 0.1 else 0))
    rig.on("body", grate((0.525, 0, 1.485), 0.52, 0.44, 0.30, n=6), K.box((0.16, 0.60, 0.05), (0.66, 0, 1.80), COPPER, rot=(0, 0.25, 0), bevel=0.015))
    # ---- the turret: a ring, a copper dome with slits lit from inside, a cap; it turns
    rig.on("body", flange((0, 0, 2.60), (0, 0, 1), 0.36, 0.08, BRASS, 28))
    rig.on("head", stick((0, 0, 2.62), (0, 0, 2.95), [(0.30, 0), (0.30, 0.10), (0.33, 0.11), (0.33, 0.14), (0.28, 0.16), (0.23, 0.24), (0.13, 0.295), (0.05, 0.31), (0.05, 0.34), (0.075, 0.35), (0, 0.38)], COPPER, 26))
    for az in (0.0, 0.62, -0.62): rig.on("head", place(K.box((0.03, 0.12, 0.05), (0.295, 0, 2.645), FIRE), Matrix.Rotation(az, 4, "Z")))
    rig.on("head", ring_rivets((0, 0, 2.745), 0.333, 16, 0.013, mat=BRASS))
    # ---- the shoulders' yoke, four stacks, the pipes; a wheel on its back
    rig.on("body", stick((-0.02, -0.74, 2.22), (-0.02, 0.74, 2.22), [(0.17, 0), (0.17, 1.48)], IRON, 16))
    for m in (1, -1):
        rig.on("body", stack((-0.24, 0.50, 2.36) if m > 0 else (-0.24, -0.50, 2.36), 0.075, 0.62, IRON), stack((-0.02, 0.62 * m, 2.36), 0.05, 0.36, COPPER),
               pipe([(0.12, 0.66 * m, 2.05), (0.24, 0.72 * m, 2.22), (0.10, 0.60 * m, 2.44), (-0.02, 0.42 * m, 2.54)], 0.036, COPPER, 9),
               pipe([(-0.42, 0.40 * m, 1.58), (-0.66, 0.46 * m, 1.72), (-0.64, 0.48 * m, 2.12), (-0.36, 0.52 * m, 2.36)], 0.042, IRON, 9),
               pipe([(0.40, 0.50 * m, 1.66), (0.50, 0.60 * m, 1.80), (0.36, 0.68 * m, 2.00), (0.10, 0.74 * m, 2.10)], 0.028, BRASS, 8))
    rig.on("body", K.box((0.16, 0.40, 0.46), (-0.70, 0, 1.70), IRON, bevel=0.03)); rig.on("wheel", wheel((-0.82, 0, 1.92), 0.24, 0.06, (1, 0, 0)))
    S["wheel_axis"] = "X"
    W = dict(T=1.70, stride=1.66, duty=0.63, lift=0.17, crouch=0.13, bob=0.028, sway=0.085, swing=0.26, bend=0.30, roll=0.06, yaw=0.10, turn=45.0, turn_T=2.2, idle=5.0, vent=3.8, hold=0.05)
    return rig, S, W


def hauler():
    S = dict(q=1.42, leg=1.12, arm=1.06, skin=IRON, hips=(0, 0, 1.92), body=(0, 0, 2.08), head=(0.55, 0, 3.30), hip=(0, 0.56, 1.82), knee=(0.20, 0.60, 1.08), ankle=(0, 0.60, 0.30),
             foot=(0.88, 0.56, 0.25, 0.10), shoulder=(0.0, 1.14, 3.26), elbow=(-0.10, 1.34, 2.44), wrist=(0.20, 1.34, 1.72), hand=0.56, rings=5,
             vents=[("vent_L", "body", (-0.16, 0.0, 4.46)), ("vent_R", "body", (-0.10, 0.70, 3.98))], wheel=("body", (0.0, -0.0, 0.0)))
    S["wheel"] = ("body", (0.30, -0.92, 2.76))
    rig = R31.Rig("Clanker_Hauler"); limbs(rig, S); at = (0, 0, 2.06)
    rig.on("hips", K.box((0.52, 0.76, 0.34), (0, 0, 1.64), IRON, bevel=0.07), disc((0, 0, 1.82), (0, 1, 0), 0.19, 1.16, BRASS, 18), stick((0, 0, 1.92), (0, 0, 2.14), [(0.32, 0), (0.42, 0.08), (0.42, 0.20)], IRON, 24),
           K.box((0.10, 0.44, 0.24), (0.28, 0, 1.70), BRASS, bevel=0.03))
    # ---- the barrel: tapering under, its hoops, a shoulder plate and a flat dome over it
    B = [(0, -0.02), (0.40, 0.0), (0.52, 0.10), (0.66, 0.26), (0.80, 0.44), (0.86, 0.56), (0.86, 1.20), (0.82, 1.36), (0.62, 1.50), (0.36, 1.57), (0, 1.60)]
    rig.on("body", K.lathe(B, at, IRON, 36)); bands(rig, "body", at, B, (0.12, 0.26), 0.022, 0.06, COPPER, 0, 0, 36); bands(rig, "body", at, B, (0.50, 1.22), 0.03, 0.10, BRASS, 30, 0.024, 36); bands(rig, "body", at, B, (0.86,), 0.018, 0.06, IRON, 30, 0.02, 36)
    for k in range(10): a = PI / 10 + PI / 5 * k; rig.on("body", K.box((0.03, 0.07, 0.60), (0.862 * math.cos(a), 0.862 * math.sin(a), 2.62), IRON, rot=(0, 0, a)))
    # ---- the furnace window, the glow under its skirt (ashen2.png's rings of fire), gauges
    rig.on("body", grate((0.905, 0, 2.70), 0.0, 0.40, 0.44, n=5), K.box((0.20, 0.44, 0.34), (0.80, 0, 2.68), IRON, bevel=0.02), K.box((0.24, 0.62, 0.05), (0.94, 0, 2.62), BRASS, bevel=0.015),
           stick((0, 0, 2.245), (0, 0, 2.285), [(0.60, 0), (0.625, 0.0), (0.655, 0.04), (0.60, 0.04)], FIRE, 36))
    for az in (0.52, -0.52): rig.on("body", eye(*surface((0, 0, 3.05), 0.87, az, 0.0), 0.075, EYE, bars=0, seg=14))
    # ---- the head: a hooded lamp housing low between its shoulders, one wide slit and a great eye
    rig.on("head", stick((0.42, 0, 3.42), (0.98, 0, 3.40), [(0.24, 0), (0.26, 0.05), (0.26, 0.40), (0.29, 0.42), (0.29, 0.50), (0.24, 0.52), (0.20, 0.50)], COPPER, 24), eye((0.93, 0, 3.402), (1, 0, -0.03), 0.165, EYE, bars=2, seg=22),
           K.box((0.40, 0.56, 0.06), (0.80, 0, 3.66), IRON, rot=(0, 0.10, 0), bevel=0.02), disc((0.52, 0, 3.42), (0, 1, 0), 0.13, 0.66, BRASS, 14))
    for m in (1, -1): rig.on("head", pipe([(0.62, 0.27 * m, 3.38), (0.52, 0.40 * m, 3.30), (0.40, 0.36 * m, 3.14)], 0.032, BRASS, 8, 4))
    # ---- the chimney, two lesser stacks, the pipes round its shoulders, the yoke
    rig.on("body", stack((-0.16, 0, 3.58), 0.17, 0.92, IRON, seg=24, flare=1.5), stack((-0.10, 0.70, 3.36), 0.09, 0.62, COPPER), stack((-0.34, -0.56, 3.38), 0.08, 0.50, IRON),
           stick((0, -0.98, 3.26), (0, 0.98, 3.26), [(0.25, 0), (0.25, 1.96)], IRON, 18), flange((0, 0.88, 3.26), (0, 1, 0), 0.29, 0.08, BRASS, 20), flange((0, -0.88, 3.26), (0, 1, 0), 0.29, 0.08, BRASS, 20))
    for m in (1, -1):
        rig.on("body", pipe([(0.42, 0.76 * m, 2.66), (0.60, 0.94 * m, 2.90), (0.50, 0.92 * m, 3.30), (0.22, 0.66 * m, 3.60), (0.0, 0.34 * m, 3.64)], 0.065, COPPER, 10),
               pipe([(-0.60, 0.60 * m, 2.50), (-0.86, 0.74 * m, 2.80), (-0.74, 0.76 * m, 3.30), (-0.36, 0.54 * m, 3.52)], 0.075, IRON, 10),
               pipe([(0.66, 0.40 * m, 2.42), (0.82, 0.52 * m, 2.30), (0.62, 0.40 * m, 2.12), (0.40, 0.24 * m, 2.06)], 0.045, BRASS, 9), pipe([(0.10, 0.80 * m, 2.46), (0.14, 0.96 * m, 2.40), (0.10, 0.70 * m, 2.16)], 0.04, IRON, 8, 4))
    rig.on("body", stick((0.30, -0.76, 2.76), (0.30, -0.98, 2.76), [(0.08, 0), (0.08, 0.22)], IRON, 12)); rig.on("wheel", wheel((0.30, -0.92, 2.76), 0.22, 0.06))
    # ---- the hopper on its back: a slatted iron bin, its coals glowing
    rig.on("body", K.box((0.56, 1.16, 0.06), (-1.06, 0, 2.52), IRON), K.box((0.05, 1.20, 0.62), (-1.36, 0, 2.52), IRON, bevel=0.012), K.box((0.60, 0.05, 0.62), (-1.07, 0.58, 2.52), IRON, bevel=0.012), K.box((0.60, 0.05, 0.62), (-1.07, -0.58, 2.52), IRON, bevel=0.012),
           K.box((0.08, 1.26, 0.07), (-1.37, 0, 3.10), BRASS, bevel=0.015), K.box((0.10, 0.30, 0.70), (-0.82, 0, 2.46), IRON))
    for y in (-0.36, 0.0, 0.36): rig.on("body", K.box((0.03, 0.08, 0.60), (-1.395, y, 2.53), BRASS))
    rng = np.random.default_rng(31)
    for k in range(26):
        s = 0.12 + 0.10 * rng.random(); rig.on("body", K.box((s, s, s), (-1.08 + 0.42 * (rng.random() - 0.5), 0.98 * (rng.random() - 0.5), 2.95 + 0.10 * rng.random()), IRON if k % 4 else FIRE, rot=tuple(rng.random(3) * 3), foot=False, bevel=0.02))
    for m in (1, -1): rig.on("body", K.tube([(-1.34, 0.50 * m, 3.06), (-0.62, 0.62 * m, 3.36)], 0.03, IRON, 7))
    W = dict(T=2.45, stride=2.45, duty=0.64, lift=0.24, crouch=0.20, bob=0.045, sway=0.13, swing=0.24, bend=0.34, roll=0.05, yaw=0.08, turn=40.0, turn_T=3.0, idle=6.0, vent=4.4, hold=0.05)
    return rig, S, W


# ================================================================================================ the clips
def foot_way(p, W):
    """a foot over the loop's share p from its landing: (x along its way in strides' metres, lift 0..1, pitch, planted)"""
    d, L = W["duty"], W["stride"]
    if p <= d: return L * d / 2 - L * p, 0.0, 0.0, True
    q = (p - d) / (1 - d); a, b = -L * d / 2, L * d / 2; v = -L * (1 - d)
    x = (2 * q ** 3 - 3 * q * q + 1) * a + (q ** 3 - 2 * q * q + q) * v + (-2 * q ** 3 + 3 * q * q) * b + (q ** 3 - q * q) * v
    return x, 16 * (q * (1 - q)) ** 2, 0.34 * math.sin(PI * min(q / 0.45, 1.0)) - 0.16 * math.sin(PI * max(0.0, (q - 0.55) / 0.45)), False


class Clips:
    def __init__(s, rig, S, W): s.r, s.S, s.W = rig, S, W; s.err = 0.0

    def set_foot(s, P, sd, x, y_yaw, lift, pitch):
        """a foot's pivot from where its sole is to be: x ahead of its rest, turned y_yaw about the walker's middle, `lift` m clear"""
        f = "foot_" + sd; A = s.r.head[f]; T = rz(y_yaw); M = T @ ry(pitch); low = min((M @ (c - A)).z for c in s.S["sole"][f]); at = T @ V((A.x, A.y, 0)) + V((x, 0, 0)); at.z = lift - low
        s.err = max(s.err, P.leg("thigh_" + sd, "shin_" + sd, f, at, M, T @ V((1, 0.06 if sd == "L" else -0.06, 0)))); return f

    def body(s, P, sway=0.0, z=0.0, x=0.0, roll=0.0, yaw=0.0, pitch=0.0, lean=0.0, twist=0.0, hx=0.0, hy=0.0):
        h = s.r.head["hips"]; P.world("hips", rz(yaw) @ ry(pitch) @ rx(roll), h + V((x, sway, z - s.W["crouch"]))); P.rot("body", rz(-yaw + twist) @ ry(lean - pitch) @ rx(-roll * 0.55)); P.rot("head", rz(hx) @ ry(hy))

    def arms(s, P, L=(0.0, 0.0), R=(0.0, 0.0), out=0.0):
        """each arm's swing back (+) and its elbow's bend"""
        for sd, m, (a, b) in (("L", 1, L), ("R", -1, R)): P.rot("arm_" + sd, rx(out * m) @ ry(a)); P.rot("fore_" + sd, ry(-b)); P.rot("hand_" + sd, ry(b * 0.45))

    def finish(s, P, turns):
        for sd in "LR": P0, P1 = s.S["pistons"][sd]; a, b = P.at("thigh_" + sd, P0), P.at("shin_" + sd, P1); P.aim("pcyl_" + sd, b, P1); P.aim("prod_" + sd, a, P0)
        P.rot("wheel", (rx if s.S.get("wheel_axis") == "X" else ry)(2 * PI * turns))

    def walk(s, P, u):
        W = s.W; c = 2 * PI * (u - W["duty"] / 2); sw = W["sway"] * math.cos(c)            # (over the left foot half way through its hold)
        s.body(P, sw, W["bob"] * math.cos(2 * c), 0.0, W["roll"] * math.cos(c) * -0.5, -W["yaw"] * math.cos(2 * PI * u), 0.0, 0.035 + 0.02 * math.sin(2 * c), W["yaw"] * 0.8 * math.cos(2 * PI * u), -0.06 * math.cos(2 * PI * u), 0.02 * math.sin(2 * c))
        for sd, o in (("L", 0.0), ("R", 0.5)): x, l, p, _ = foot_way((u + o) % 1.0, W); s.set_foot(P, sd, x, 0.0, l * W["lift"], p)
        a = W["swing"] * math.cos(2 * PI * (u - 0.03)); s.arms(P, (a, W["bend"] - 0.35 * a), (-a, W["bend"] + 0.35 * a), 0.03); s.finish(P, u)

    def turn(s, P, u, way=1):
        """on the spot, to its left (way 1): in its own space the planted foot goes round it the other way at the turn's own rate"""
        W = s.W; d, G = W["duty"], math.radians(W["turn"]) * way; c = 2 * PI * (u - d / 2)
        s.body(P, W["sway"] * math.cos(c), W["bob"] * math.cos(2 * c) * 0.7, 0.0, W["roll"] * math.cos(c) * -0.5, 0.0, 0.0, 0.02, 0.05 * way + 0.03 * math.sin(c), 0.22 * way, 0.0)
        for sd, o in (("L", 0.0), ("R", 0.5)):
            x, l, p, _ = foot_way((u + o) % 1.0, dict(W, stride=1.0)); s.set_foot(P, sd, 0.0, x * G, l * W["lift"] * 0.6, p * 0.35)
        a = 0.10 * math.cos(c); s.arms(P, (a, W["bend"]), (-a, W["bend"]), 0.06); s.finish(P, u)

    def idle(s, P, u, extra=None):
        W = s.W; c = 2 * PI * u; b = 0.5 - 0.5 * math.cos(2 * c); e = dict(z=0.0, pitch=0.0, lean=0.0, hx=0.0, hy=0.0, arm=0.0, bend=0.0, out=0.0, sway=0.0); e.update(extra or {}); k = 0.0 if extra else 1.0
        look = 0.42 * (smooth01((u - 0.12) / 0.10) - smooth01((u - 0.36) / 0.12)) - 0.34 * (smooth01((u - 0.60) / 0.10) - smooth01((u - 0.84) / 0.12))
        s.body(P, e["sway"] + k * W["sway"] * 0.22 * math.sin(c), e["z"] + W["crouch"] * 0.55 - k * W["bob"] * 0.5 * b, 0.0, 0.0, 0.0, e["pitch"], 0.02 + e["lean"] + k * 0.012 * b, 0.0, k * look + e["hx"], e["hy"] - k * 0.03 * b)
        for sd in "LR": s.set_foot(P, sd, 0.0, 0.0, 0.0, 0.0)
        a = 0.03 * math.sin(c) * k; s.arms(P, (a + e["arm"], W["bend"] * 0.6 + 0.03 * b * k + e["bend"]), (-a * 0.7 + e["arm"], W["bend"] * 0.6 + 0.04 * b * k + e["bend"]), 0.03 + e["out"]); s.finish(P, u)

    def vent(s, P, u):
        """it squats, holds, shakes while its steam goes, stands up again"""
        W = s.W; t = u * W["vent"]; down = smooth01(t / 0.7) - smooth01((t - (W["vent"] - 0.9)) / 0.8); go = smooth01((t - 0.75) / 0.12) - smooth01((t - (W["vent"] - 1.2)) / 0.4)
        sh = go * math.sin(2 * PI * 9.0 * t); s.idle(P, u, dict(z=-W["crouch"] * 1.5 * down + 0.0035 * sh * W["crouch"] / 0.1, lean=0.10 * down - 0.05 * go + 0.004 * sh, hy=-0.22 * go + 0.10 * down, arm=0.18 * down, bend=0.25 * down, out=0.16 * down + 0.012 * sh))


# ================================================================================================ the run
MADE = {"Porter": (porter, 2.2), "Walker": (walker, 3.0), "Hauler": (hauler, 4.5)}


def measure(rig, S, W, acts):
    """from the keys, at each frame and half way between: the soles' lowest point, a planted foot's slide, the joints, the pistons, the box"""
    out = {}; low_mesh = 1e9; reach = 0.0; tall = 0.0
    for n, act in acts.items():
        M = R31.matrices(rig, act); T = M[-1][0]; low = 1e9; planted_low = -1e9; slide = {"foot_L": [], "foot_R": []}; pist = 0.0
        for t, m in M:
            u = t / T
            for f, o in (("foot_L", 0.0), ("foot_R", 0.5)):
                c = [m[f] @ k for k in S["sole"][f]]; z = min(k.z for k in c); low = min(low, z)
                if n == "Walk": hold = (u + o) % 1.0; planted = hold <= W["duty"]; back = V((W["stride"] * hold, 0, 0)); c = [k + back for k in c]
                elif n in ("Turn", "TurnR"): hold = (u + o) % 1.0; planted = hold <= W["duty"]; g = rz(math.radians(W["turn"]) * hold * (1 if n == "Turn" else -1)); c = [g @ k for k in c]
                else: planted, hold = True, u
                if planted: planted_low = max(planted_low, z); slide[f].append((int((u + o) if n in ("Walk", "Turn", "TurnR") else 0), [k[:2] for k in c]))
            for sd in "LR":
                P0, P1 = S["pistons"][sd]; a, b = m["thigh_" + sd] @ P0, m["shin_" + sd] @ P1; q = m["pcyl_" + sd] @ P1; pist = max(pist, (q - a).normalized().cross(b - a).length * 100)
            v = R31.skinned(rig, m); low_mesh = min(low_mesh, float(v[:, 2].min())); reach = max(reach, float(np.hypot(v[:, 0], v[:, 1]).max())); tall = max(tall, float(v[:, 2].max()))
        sl = 0.0
        for f in slide:
            for hold in {h for h, _ in slide[f]}:
                a = np.array([c for h, c in slide[f] if h == hold]); sl = max(sl, float((a.max(0) - a.min(0)).max()) * 100)
        jw, jn = R31.joints(rig, M)
        out[n] = {"sole_lowest_cm": round(low * 100, 3), "planted_sole_highest_cm": round(planted_low * 100, 3), "planted_slide_cm": round(sl, 3), "joint_open_cm": jw, "piston_off_cm": round(pist, 3), "ends_meet_cm": round(max((M[0][1][b].translation - M[-1][1][b].translation).length for b in rig.order) * 100, 4)}
    return out, low_mesh, reach, tall


def main():
    for name, (make, tall_m) in MADE.items():
        if not K.want(name): continue
        K.reset(); rig, S, W = make(); ob = rig.build(); C = Clips(rig, S, W)
        clips = {"Idle": R31.frames(rig, C.idle, W["idle"]), "Walk": R31.frames(rig, C.walk, W["T"]), "Turn": R31.frames(rig, C.turn, W["turn_T"]),
                 "TurnR": R31.frames(rig, lambda P, u: C.turn(P, u, -1), W["turn_T"]), "Vent": R31.frames(rig, C.vent, W["vent"])}
        acts = {n: R31.key(rig.arm, n, f) for n, f in clips.items()}; got, low, reach, tall = measure(rig, S, W, acts)
        whole = max(R31.deform_check(rig, acts[n], [0.2, 0.7]) for n in acts); lo, hi = rig.co.min(0), rig.co.max(0); T = {n: round((len(f) - 1) / R31.FPS, 4) for n, f in clips.items()}
        half = float(np.abs(rig.co[:, 1]).max())
        rec = {"fbx": f"SK_Clanker_{name}.fbx", "height_cm": round(float(hi[2]) * 100, 1), "half_width_cm": round(half * 100, 1), "front_cm": round(float(hi[0]) * 100, 1), "back_cm": round(float(-lo[0]) * 100, 1),
               "radius_cm": round(half * 100 + 4), "reach_cm": round(reach * 100, 1), "tallest_cm": round(tall * 100, 1), "triangles": rig.tris, "slots": [m.name for m in ob.data.materials], "bones": rig.order,
               "stride_cm": round(W["stride"] * 100, 1), "walk_speed_cm_s": round(W["stride"] * 100 / T["Walk"], 2), "planted_share": W["duty"], "turn_deg": W["turn"], "turn_deg_s": round(W["turn"] / T["Turn"], 2),
               "clips": {n: {"length_s": T[n], "frames": len(f)} for n, f in clips.items()}, "vent_from_s": 0.8, "vent_to_s": round(W["vent"] - 1.0, 2),
               "vents": {n: {"bone": n, "on": b, "at_cm": [round(at[0] * 100, 1), round(-at[1] * 100, 1), round(at[2] * 100, 1)]} for n, b, at in S["vents"]},
               "feet": {f: {"bone": f, "pivot_z_cm": round(rig.head[f].z * 100, 1), "sole_cm": [[round(c.x * 100, 1), round(-c.y * 100, 1), 0.0] for c in S["sole"][f]]} for f in ("foot_L", "foot_R")},
               "measured": {**got, "mesh_lowest_cm": round(low * 100, 3), "leg_short_cm": round(C.err * 100, 4), "weights_off_cm": whole}}
        base = R31.write(rig, clips); rec["read_back"] = R31.read_back(base + ".fbx"); R31.save_json("clanker31", name, rec)
        print("CLANKER31", name, {k: rec[k] for k in ("height_cm", "tallest_cm", "radius_cm", "reach_cm", "triangles", "walk_speed_cm_s")}); print("  ", rec["read_back"])
        for n, m in rec["measured"].items(): print("  ", n, m)


main()
