"""The wasteland's improvised weapons (the list of 2026-12-25, docs/improvements32_plan.md, PR 11): ten props of pipe, plank, scrap and tape, outer shapes only,
one painted atlas for all of them, by foekit32.py.

    PipeRifle  SawnOff  BoltPistol  ScopedRifle          RebarClub  SawAxe  Machete  PipeWrench  SpikedBat          RoadShield

    blender -b -P rustarms32.py -- <kits dir> <tex dir> [--only A,B] [--render <dir>] [--size 2048] [--nobake] [--draft]

<kits dir>/SM_Rust_<Name>.fbx (cm, one slot M_Rust_Arms), <tex dir>/T_Rust_Arms_D / _N (OpenGL's green) / _ORM.png; SourceArt/list32/rustarms32.json.
(--only builds those alone, with an atlas of their own under T_Rust_Arms_part: nothing is exported.)

The frame of every one: the pivot in the middle of the right hand's grip; +X the way of the barrel, the haft or the shield's face; +Z up for a gun and a
shield, the way the edge faces for a blade; UE = Blender (x, -y, z). The grip is given by its middle (0, 0, 0), its axis, its radius and its length."""
import json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector
import foekit32 as F
from foekit32 import V, F32, Field, Part, sstep, mix, noise, fbm, tone

ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
def opt(n, d=None): return ARGS[ARGS.index(n) + 1] if n in ARGS else d


ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list32"))
KITS = os.path.abspath(ARGS[0]) if ARGS and not ARGS[0].startswith("-") else os.path.join(ROOT, "kits", "foes")
TEX = os.path.abspath(ARGS[1]) if len(ARGS) > 1 and not ARGS[1].startswith("-") else os.path.join(ROOT, "tex", "foes")
RENDER = opt("--render"); SIZE = int(opt("--size", "2048")); DRAFT = "--draft" in ARGS; NOBAKE = "--nobake" in ARGS; rad = math.radians; PI = math.pi
TILES = F.Tiles(os.path.join(TEX, "src", "maps")); TILES.stand_in = DRAFT
MOST = 6000
# (what a second set of arms, rustarms34.py, names its own: its atlas and slot, its record, the word of its folders under its ROOT)
ATLAS = "Rust_Arms"; RECORD = "rustarms32.json"; WHERE = "foes"


# ================================================================================================ hard parts
def beveled(ob, w, seg=1, angle=40):
    if w: m = ob.modifiers.new("b", "BEVEL"); m.width = w; m.segments = seg; m.limit_method = "ANGLE"; m.angle_limit = rad(angle); m.harden_normals = False
    return F.applied(ob)


def box(c, s, bevel=0.002, rot=(0, 0, 0), taper=(1, 1), seg=1):
    """a block: its middle, its sides; taper (y, z) at its +X end"""
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts: k = (taper[0], taper[1]) if v.co.x > 0 else (1, 1); v.co = V((v.co.x * s[0], v.co.y * s[1] * k[0], v.co.z * s[2] * k[1]))
    bm.transform(Matrix.Translation(V(c)) @ (Matrix.Rotation(rad(rot[2]), 4, "Z") @ Matrix.Rotation(rad(rot[1]), 4, "Y") @ Matrix.Rotation(rad(rot[0]), 4, "X"))); return beveled(F.joined(bm, "box"), bevel, seg)


def sheet(pts, t, bevel=0.0015, y=0.0, seg=1, thin=None):
    """an outline in the XZ plane given a thickness t about y; thin {point's number: its share of the thickness} (a ground edge)"""
    bm = bmesh.new(); n = len(pts); A = [bm.verts.new((x, y - t / 2 * (thin or {}).get(i, 1), z)) for i, (x, z) in enumerate(pts)]; B = [bm.verts.new((x, y + t / 2 * (thin or {}).get(i, 1), z)) for i, (x, z) in enumerate(pts)]; bm.faces.new(A); bm.faces.new(B[::-1])
    for i in range(n): bm.faces.new((A[i], B[i], B[(i + 1) % n], A[(i + 1) % n]))
    bm.normal_update(); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4], ngon_method="EAR_CLIP")          # (without the normals an outline that goes in and out is filled across)
    return beveled(F.joined(bm, "sheet"), bevel, seg, 50)


def turned(prof, a, axis=(1, 0, 0), seg=14, closed=False, hexa=False, up=(0, 0, 1)):
    """a turned thing whose outline may go back inside itself: prof [(radius, along)]"""
    a, d = V(a), V(axis).normalized(); u = V(up); u = (u - d * u.dot(d)).normalized() if abs(u.dot(d)) < 0.95 else d.orthogonal().normalized(); w = d.cross(u); bm = bmesh.new(); R = []
    for r, z in prof: R.append([bm.verts.new(a + d * z + (u * math.cos(2 * PI * j / seg) + w * math.sin(2 * PI * j / seg)) * r) for j in range(seg)] if r > 1e-5 else [bm.verts.new(a + d * z)] * seg)
    for A, B in list(zip(R, R[1:])) + ([(R[-1], R[0])] if closed else []):
        for j in range(seg):
            q = [A[j], A[(j + 1) % seg], B[(j + 1) % seg], B[j]]; q = [v for i, v in enumerate(q) if v not in q[:i]]
            if len(q) > 2: bm.faces.new(q)
    if not closed:
        for r_, f in ((R[0], 1), (R[-1], -1)):
            if len(set(r_)) > 2: bm.faces.new(r_[::f])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); return F.joined(bm, "turned")


def pipe(a, L, ro, ri, axis=(1, 0, 0), seg=14, deep=0.05): c = 0.0012; return turned([(ro - c, 0), (ro, c), (ro, L - c), (ro - c, L), (ri + c * 0.5, L), (ri, L - c), (ri, L - deep), (0, L - deep - 0.004)], a, axis, seg)
def rod(a, b, r, seg=8): return F.tube([a, b], r, seg)
def bar(pts, r, seg=6, k=4, **q): P = F.curve(pts, k) if k else pts; return F.tube(P, r, seg, **q)
def nut(a, axis, r, h): return turned([(r * 0.9, 0), (r, h * 0.12), (r, h * 0.88), (r * 0.9, h)], a, axis, 6)
def rivet(p, n, r=0.004, h=0.002): return turned([(r, -0.001), (r, h * 0.4), (r * 0.7, h), (0, h * 1.1)], p, n, 7)


def coil(a, axis, r, turns, pitch, w, seg=5, n=10, start=0.0):
    """wire wound round a haft"""
    a, d = V(a), V(axis).normalized(); u = d.orthogonal().normalized(); v = d.cross(u); return F.tube([a + d * pitch * i / n + (u * math.cos(2 * PI * i / n + start) + v * math.sin(2 * PI * i / n + start)) * r for i in range(int(turns * n) + 1)], w, seg)


class Arm:
    def __init__(s, name, **k): s.name = name; s.parts = []; s.rec = k
    def add(s, ob, kind, sharp=38, **info):
        ob = F.merge(ob) if isinstance(ob, list) else ob; p = Part(ob, kind, "x", sharp=sharp, info=info); s.parts.append(p); return p
    def grip(s, axis, r, L): s.rec["grip"] = {"middle_cm": [0, 0, 0], "axis": [round(x, 3) for x in V(axis).normalized()], "radius_cm": round(r * 100, 2), "length_cm": round(L * 100, 1)}


GRIPDYE = (0.31, 0.28, 0.24); DARK = (0.175, 0.17, 0.17); IRON = (0.24, 0.225, 0.215)


def handle(a, axis, up, L, r, squash=(1.0, 0.8), dye=GRIPDYE, bump=0.0, tape=True, fat=()):
    """a taped grip about the origin: a soft oval along `axis`"""
    ax = V(axis).normalized(); n = 9; P = [ax * (L * (i / (n - 1) - 0.5)) for i in range(n)]; R = [r * (1 + bump * math.sin(PI * i / (n - 1) * 3) * 0.08 + (0.10 if i in (0, n - 1) else 0)) for i in range(n)]; ob = F.tube(P, R, 12, side=V(up))
    # (an oval: narrower across)
    u = V(up); u = (u - ax * u.dot(ax)).normalized(); w = ax.cross(u); M = Matrix((ax, u, w)).transposed(); D = M @ Matrix.Diagonal((1, squash[0], squash[1])) @ M.inverted(); ob.data.transform(D.to_4x4()); ob.data.transform(Matrix.Translation(V(a))); return ob


def trigger(a, x, z, two=False):
    """a bent rod guard and a blade in it"""
    a.add([bar([(x + 0.045, 0, z), (x + 0.047, 0, z - 0.020), (x + 0.030, 0, z - 0.034), (x - 0.002, 0, z - 0.034), (x - 0.020, 0, z - 0.022)], 0.0028, 6, 3)], "steel", 50, dye=DARK, rust=0.55)
    a.add([sheet([(x + 0.012 + d, z + 0.004), (x + 0.020 + d, z + 0.004), (x + 0.015 + d, z - 0.012), (x + 0.020 + d, z - 0.025), (x + 0.013 + d, z - 0.024), (x + 0.007 + d, z - 0.012)], 0.005, 0.001) for d in ((0, 0.016) if two else (0,))], "steel", 40, dye=IRON, rust=0.3)


# ================================================================================================ the guns
def pipe_rifle():
    a = Arm("PipeRifle", kind="gun, two hands", barrel_axis=[1, 0, 0], up=[0, 0, 1]); ax = V((0.30, 0, 1)).normalized(); z = 0.094
    a.add(handle((0, 0, 0), ax, (1, 0, 0), 0.105, 0.0190, (1.0, 0.78)), "tape", None, grain=tuple(ax), turn=0.017); a.grip(ax, 0.0175, 0.105); a.add(box((0.022, 0, 0.060), (0.075, 0.026, 0.018), 0.002), "steel", dye=DARK, rust=0.6)
    a.add([box((0.115, 0, z - 0.002), (0.265, 0.040, 0.046), 0.003), box((0.055, 0, z + 0.024), (0.13, 0.030, 0.010), 0.002), box((0.21, 0, z - 0.026), (0.06, 0.030, 0.016), 0.002)], "rust", size=0.22, dent=0.35, paint=(0.27, 0.33, 0.24), paint_share=0.02); a.add([rivet((x, y * 0.020, z + dz), (0, y, 0), 0.0045, 0.003) for y in (1, -1) for x in (0.0, 0.08, 0.16, 0.235) for dz in (0.014, -0.016)], "steel", 40, dye=IRON, rust=0.5)
    a.add([pipe((0.235, 0, z), 0.40, 0.0140, 0.0085, seg=14), turned([(0.014, 0), (0.0215, 0.002), (0.0215, 0.040), (0.0165, 0.046), (0.0165, 0.052), (0.0205, 0.055), (0.0205, 0.068), (0.0138, 0.071)], (0.242, 0, z), seg=8), turned([(0.0138, 0), (0.0195, 0.003), (0.0195, 0.034), (0.0138, 0.037)], (0.590, 0, z), seg=8)], "steel", dye=DARK, rust=0.62)
    a.add([pipe((0.25, 0, z - 0.034), 0.27, 0.0090, 0.0055, seg=10, deep=0.02), turned([(0.009, 0), (0.013, 0.002), (0.013, 0.02), (0.009, 0.022)], (0.500, 0, z - 0.034), seg=6)], "steel", dye=(0.30, 0.20, 0.12), rust=0.75)
    a.add([bar([(x, 0.0, z + 0.0155), (x, 0.0155, z + 0.004), (x, 0.0125, z - 0.022), (x, 0.0, z - 0.0445), (x, -0.0125, z - 0.022), (x, -0.0155, z + 0.004)], 0.0022, 5, 2, closed=False) for x in (0.335, 0.470)] + [box((x, 0, z + 0.020), (0.011, 0.008, 0.010), 0.001) for x in (0.335, 0.470)], "steel", 60, dye=(0.42, 0.41, 0.39), rust=0.25)
    a.add([sheet([(0.305, z - 0.038), (0.455, z - 0.038), (0.448, z - 0.066), (0.425, z - 0.073), (0.402, z - 0.066), (0.380, z - 0.073), (0.356, z - 0.066), (0.334, z - 0.073), (0.311, z - 0.064)], 0.034, 0.005, seg=2)], "wood", 60, grain=(1, 0, 0), dye=(0.29, 0.175, 0.095)); a.add([coil((x, 0, z - 0.030), (1, 0, 0), 0.0, 0.1, 0.01, 0.001) for x in ()] or [rivet((0.38, 0.017, z - 0.05), (0, 1, 0), 0.006, 0.003), rivet((0.38, -0.017, z - 0.05), (0, -1, 0), 0.006, 0.003)], "steel", 40, dye=IRON, rust=0.6)
    a.add([box((0.150, 0, z - 0.105), (0.052, 0.024, 0.150), 0.003, (0, -9, 0)), box((0.163, 0, z - 0.181), (0.060, 0.029, 0.010), 0.002, (0, -9, 0))], "rust", size=0.2, dent=0.4, paint=(0.42, 0.33, 0.14), paint_share=-0.05); a.add([box((0.155, 0, z - 0.135), (0.0555, 0.0270, 0.040), 0.003, (0, -9, 0))], "tape", 50, grain=(-0.156, 0, 0.988), turn=0.015)
    trigger(a, 0.040, 0.052); a.add([rod((0.135, -0.018, z + 0.006), (0.135, -0.052, z + 0.012), 0.0048), F.ico((0.135, -0.056, z + 0.013), 0.0095, 2)], "steel", 60, dye=IRON, rust=0.35)
    S = [(-0.012, 0, z + 0.004), (-0.07, 0, z + 0.004), (-0.16, 0, z - 0.004), (-0.275, 0, z - 0.012)]; S2 = [(-0.012, 0, z - 0.016), (-0.05, 0, z - 0.022), (-0.15, 0, z - 0.078), (-0.275, 0, z - 0.105)]
    a.add([bar(S, 0.0095, 9, 3), bar(S2, 0.0080, 8, 3)], "steel", 60, dye=DARK, rust=0.6); a.add([box((-0.284, 0, z - 0.056), (0.024, 0.040, 0.140), 0.005, (0, 4, 0), seg=2)], "wood", 60, grain=(0, 0, 1), dye=(0.27, 0.17, 0.10)); a.add([F.tube([(-0.105, 0, z - 0.001), (-0.18, 0, z - 0.006), (-0.225, 0, z - 0.009)], [0.0125, 0.0165, 0.0130], 10)], "tape", 60, grain=(1, 0, 0), turn=0.02)
    a.add([box((0.602, 0, z + 0.023), (0.007, 0.0045, 0.020), 0.001), box((0.02, 0.0055, z + 0.034), (0.010, 0.004, 0.012), 0.0008), box((0.02, -0.0055, z + 0.034), (0.010, 0.004, 0.012), 0.0008)], "steel", 40, dye=IRON, rust=0.3); a.rec.update(muzzle_cm=[63.5, 0, z * 100], left_hand_cm=[38.0, 0, round((z - 0.055) * 100, 1)]); return a


def sawn_off():
    a = Arm("SawnOff", kind="gun, one or two hands", barrel_axis=[1, 0, 0], up=[0, 0, 1]); ax = V((0.62, 0, 1)).normalized(); z = 0.078
    a.add(handle((0, 0, 0), ax, (1, 0, 0), 0.110, 0.0205, (1.0, 0.82), bump=0.5), "wood", None, grain=tuple(ax), dye=(0.27, 0.145, 0.075)); a.grip(ax, 0.0185, 0.11); a.add([F.tube([ax * (-0.052 + 0.004 * i) for i in range(8)], [0.0215] * 8, 12, side=V((1, 0, 0)))], "tape", None, grain=tuple(ax), turn=0.013)
    a.add([sheet([(0.018, 0.040), (0.050, 0.046), (0.135, 0.046), (0.135, z + 0.018), (0.060, z + 0.020), (0.030, z + 0.006)], 0.046, 0.006, seg=2)], "steel", 50, dye=IRON, rust=0.5); a.add([rivet((x, y * 0.0225, zz), (0, y, 0), 0.005, 0.0025) for y in (1, -1) for x, zz in ((0.055, 0.060), (0.110, 0.060), (0.120, 0.082))], "steel", 40, dye=(0.38, 0.35, 0.31), rust=0.35)
    for y in (0.0136, -0.0136): a.add([pipe((0.130, y, z), 0.225, 0.0132, 0.0098, seg=16, deep=0.07)], "steel", dye=DARK, rust=0.5)
    a.add([box((0.240, 0, z + 0.011), (0.215, 0.007, 0.007), 0.001), F.ico((0.345, 0, z + 0.017), 0.0033, 1)], "steel", 40, dye=DARK, rust=0.4); a.add([box((0.318, 0, z), (0.016, 0.060, 0.032), 0.004, seg=2)], "rust", size=0.2, dent=0.2)
    a.add([sheet([(0.140, z - 0.004), (0.262, z - 0.004), (0.270, z - 0.016), (0.255, z - 0.032), (0.160, z - 0.036), (0.140, z - 0.030)], 0.050, 0.009, seg=3)], "wood", 60, grain=(1, 0, 0), dye=(0.27, 0.145, 0.075)); a.add([F.tube([(0.170 + 0.005 * i, 0, z - 0.004) for i in range(9)], 1.0, 14, squash=None, side=V((0, 1, 0)))] if 0 else [coil((0.178, 0, z - 0.008), (1, 0, 0), 0.0305, 4, 0.0055, 0.0016, 5, 12)], "steel", 80, dye=(0.42, 0.40, 0.37), rust=0.35)
    for y in (0.012, -0.012): a.add([sheet([(0.030, z + 0.004), (0.046, z + 0.006), (0.040, z + 0.022), (0.026, z + 0.038), (0.014, z + 0.040), (0.022, z + 0.028), (0.026, z + 0.016)], 0.008, 0.0015, y=y)], "steel", 40, dye=IRON, rust=0.35)
    trigger(a, 0.052, 0.046, True); a.add([box((0.052, 0, z + 0.022), (0.030, 0.010, 0.006), 0.0015)], "steel", 40, dye=IRON, rust=0.3); a.rec.update(muzzle_cm=[35.5, 0, z * 100], left_hand_cm=[20.5, 0, round((z - 0.022) * 100, 1)]); return a


def bolt_pistol():
    a = Arm("BoltPistol", kind="gun, one hand", barrel_axis=[1, 0, 0], up=[0, 0, 1]); ax = V((0.24, 0, 1)).normalized(); z = 0.090
    a.add(handle((0, 0, 0), ax, (1, 0, 0), 0.112, 0.0205, (1.0, 0.80)), "tape", None, grain=tuple(ax), turn=0.016); a.grip(ax, 0.0185, 0.112); a.add([box(ax * -0.060, (0.046, 0.034, 0.012), 0.003, (0, 13, 0))], "steel", dye=DARK, rust=0.6)
    a.add([sheet([(-0.040, 0.049), (0.120, 0.052), (0.150, 0.062), (0.150, z + 0.022), (0.110, z + 0.030), (-0.020, z + 0.030), (-0.046, z + 0.014)], 0.040, 0.004, seg=2)], "rust", 50, size=0.2, dent=0.3, paint=(0.62, 0.40, 0.08), paint_share=0.08); a.add([rivet((x, y * 0.0195, zz), (0, y, 0), 0.0045, 0.003) for y in (1, -1) for x, zz in ((-0.028, 0.070), (0.05, 0.068), (0.135, 0.076), (0.135, 0.104), (-0.02, 0.110))], "steel", 40, dye=IRON, rust=0.45)
    a.add([pipe((0.145, 0, z), 0.115, 0.0185, 0.0115, seg=16, deep=0.05), turned([(0.0185, 0), (0.0245, 0.002), (0.0245, 0.022), (0.0185, 0.024)], (0.150, 0, z), seg=6), turned([(0.0185, 0), (0.0225, 0.002), (0.0225, 0.012), (0.0185, 0.014)], (0.238, 0, z), seg=16)], "steel", dye=DARK, rust=0.5); a.add([turned([(0.0045, 0), (0.0045, 0.05), (0.0085, 0.052), (0.0085, 0.060), (0.001, 0.064)], (0.200, 0, z), seg=6)], "steel", dye=(0.45, 0.42, 0.38), rust=0.3)
    # (the air flask under the barrel, its hose; the spring on top; the bolts in a side rack)
    a.add([turned([(0.0, 0), (0.009, 0.001), (0.015, 0.007), (0.0165, 0.016), (0.0165, 0.082), (0.014, 0.092), (0.007, 0.098), (0.007, 0.110), (0.0, 0.112)], (0.135, 0, z - 0.040), seg=14)], "rust", 50, size=0.18, dent=0.15, paint=(0.20, 0.33, 0.36), paint_share=0.12); a.add([bar([(0.246, 0, z - 0.040), (0.262, 0.008, z - 0.040), (0.250, 0.026, z - 0.030), (0.205, 0.029, z - 0.018), (0.150, 0.026, z - 0.012), (0.120, 0.020, z - 0.012)], 0.0042, 7, 3)], "leather", 80, dye=(0.09, 0.085, 0.08))
    a.add([coil((-0.010, 0, z + 0.036), (1, 0, 0), 0.0075, 9, 0.0105, 0.0016, 5, 9)], "steel", 80, dye=(0.42, 0.40, 0.37), rust=0.3); a.add([rod((-0.022, 0, z + 0.036), (0.100, 0, z + 0.036), 0.0035), box((-0.024, 0, z + 0.034), (0.010, 0.024, 0.020), 0.002), box((0.100, 0, z + 0.034), (0.010, 0.020, 0.018), 0.002)], "steel", 40, dye=IRON, rust=0.4)
    for i in range(4): a.add([turned([(0.0036, 0), (0.0036, 0.040), (0.0070, 0.041), (0.0070, 0.047), (0.002, 0.049)], (0.004 + i * 0.0165, -0.0265, 0.070), (0, 0, 1), 6)], "steel", 40, dye=(0.40, 0.36, 0.31), rust=0.4)
    a.add([box((0.029, -0.0235, 0.082), (0.072, 0.006, 0.013), 0.0015)], "leather", 50, dye=(0.20, 0.12, 0.07)); trigger(a, 0.036, 0.052); a.add([box((0.142, 0, z + 0.030), (0.006, 0.004, 0.016), 0.001)], "steel", 40, dye=IRON, rust=0.3); a.rec.update(muzzle_cm=[26.0, 0, z * 100], left_hand_cm=[1.0, 2.5, -1.0], left_hand_note="over the right hand when two are used"); return a


def scoped_rifle():
    a = Arm("ScopedRifle", kind="gun, two hands", barrel_axis=[1, 0, 0], up=[0, 0, 1]); ax = V((0.55, 0, 1)).normalized(); z = 0.080
    # ---- a hewn stock, its grip taped
    pts = [(-0.345, 0.055), (-0.340, -0.062), (-0.300, -0.070), (-0.150, -0.022), (-0.090, -0.014), (-0.072, -0.052), (-0.052, -0.066), (-0.026, -0.058), (0.000, -0.004), (0.028, 0.030), (0.060, 0.036), (0.180, 0.038), (0.420, 0.044), (0.440, 0.054), (0.436, 0.072), (0.050, 0.072), (0.010, 0.060), (-0.040, 0.034), (-0.090, 0.030), (-0.130, 0.046), (-0.200, 0.058)]
    a.add([sheet(pts, 0.040, 0.0085, seg=3)], "wood", 60, grain=(1, 0, 0), dye=(0.255, 0.155, 0.085), size=0.35); H = handle((-0.024, 0, -0.004), V((0.52, 0, 0.8)), (1, 0, 0), 0.098, 0.0245, (1.0, 0.86)); a.add(H, "tape", None, grain=(0.52, 0, 0.8), turn=0.016)
    a.add([box((-0.350, 0, -0.006), (0.014, 0.042, 0.128), 0.004, seg=2)], "leather", 50, dye=(0.11, 0.085, 0.07)); a.add([F.tube([(-0.185, 0, 0.018), (-0.215, 0, 0.012), (-0.262, 0, 0.002), (-0.290, 0, -0.004)], [1, 1.05, 1.05, 1], 14, squash=None, side=V((0, 0, 1)))] if 0 else [box((-0.235, 0, 0.066), (0.13, 0.034, 0.020), 0.007, (0, 4, 0), seg=2)], "cloth", 60, dye=(0.33, 0.28, 0.20), size=0.18, folds=0.2, dust=-9); a.add([bar([(x, 0, 0.078), (x, 0.0215, 0.055), (x, 0.0215, zb), (x, 0, zb - 0.012), (x, -0.0215, zb), (x, -0.0215, 0.055)], 0.0026, 5, 2, closed=True) for x, zb in ((-0.275, -0.052), (-0.200, -0.032))], "rope", 80, lay=0.004, deep=0.0006, line=np.array([[-0.24, 0, 0.0], [-0.23, 0, 0]], F32), at=np.array([0, 0.01], F32), dye=(0.40, 0.33, 0.23))
    a.add([turned([(0.012, 0), (0.0165, 0.003), (0.0165, 0.215), (0.013, 0.222)], (0.0, 0, z + 0.006), seg=14), box((0.105, 0, z - 0.008), (0.19, 0.030, 0.020), 0.002)], "steel", dye=DARK, rust=0.35); a.add([box((0.100, -0.0155, z + 0.010), (0.070, 0.004, 0.012), 0.001)], "steel", dye=(0.42, 0.40, 0.37), rust=0.2)
    a.add([rod((0.030, -0.014, z + 0.006), (0.024, -0.048, z - 0.010), 0.0048), F.ico((0.0235, -0.053, z - 0.013), 0.0095, 2), box((0.030, 0, z + 0.020), (0.03, 0.02, 0.012), 0.003)], "steel", 60, dye=(0.38, 0.36, 0.33), rust=0.25)
    a.add([turned([(0.0150, 0), (0.0150, 0.10), (0.0118, 0.16), (0.0105, 0.56)], (0.215, 0, z + 0.006), seg=14), pipe((0.765, 0, z + 0.006), 0.085, 0.0165, 0.0075, seg=12, deep=0.03)], "steel", dye=DARK, rust=0.45); a.add([box((0.785 + 0.018 * i, 0, z + 0.006), (0.007, 0.0345, 0.012), 0.0008) for i in range(3)], "steel", 40, dye=(0.05, 0.05, 0.05), rust=0.6)
    a.add([bar([(x, 0, z + 0.0225), (x, 0.0225, z), (x, 0.0205, 0.050), (x, 0, 0.038), (x, -0.0205, 0.050), (x, -0.0225, z)], 0.0028, 5, 2, closed=True) for x in (0.250, 0.405)], "steel", 80, dye=(0.42, 0.40, 0.37), rust=0.4); a.add([F.tube([(0.300 + 0.012 * i, 0, 0.066) for i in range(8)], [0.0262 + 0.0012 * (i % 2) for i in range(8)], 14, side=V((0, 1, 0)))], "tape", None, grain=(1, 0.1, 0), turn=0.021, dye=(0.33, 0.29, 0.21))
    # ---- the scope: a tube, two bells, its rings bolted, glass
    zs = z + 0.056; a.add([turned([(0.0135, 0), (0.0205, 0.002), (0.0205, 0.040), (0.0130, 0.062), (0.0130, 0.175), (0.0235, 0.215), (0.0235, 0.272), (0.0210, 0.274), (0.0200, 0.262), (0, 0.260)], (-0.022, 0, zs), seg=16), turned([(0.008, 0), (0.010, 0.001), (0.010, 0.012), (0.0075, 0.014)], (0.080, 0, zs + 0.011), (0, 0, 1), 10), turned([(0.008, 0), (0.010, 0.001), (0.010, 0.012), (0.0075, 0.014)], (0.080, -0.011, zs), (0, -1, 0), 10)], "steel", 40, dye=(0.13, 0.13, 0.135), rust=0.28)
    a.add([F.ico((0.239, 0, zs), 1.0, 2, (0.004, 0.0195, 0.0195)), F.ico((-0.0225, 0, zs), 1.0, 2, (0.003, 0.0165, 0.0165))], "glass", None); a.add([turned([(0.0135, 0), (0.0175, 0.001), (0.0175, 0.011), (0.0135, 0.012)], (x, 0, zs), seg=12) for x in (0.050, 0.118)] + [box((x + 0.006, 0, zs - 0.024), (0.012, 0.018, 0.022), 0.002) for x in (0.050, 0.118)] + [nut((x + 0.006, 0.0165, zs - 0.012), (0, 1, 0), 0.004, 0.005) for x in (0.050, 0.118)], "steel", 40, dye=IRON, rust=0.5); a.add([F.tube([(0.135 + 0.006 * i, 0, zs) for i in range(4)], 0.0142, 12)], "tape", None, grain=(1, 0, 0), turn=0.012)
    a.add([sheet([(0.105, 0.040), (0.165, 0.040), (0.160, 0.004), (0.112, 0.004)], 0.026, 0.003)], "rust", 45, size=0.2, dent=0.3); trigger(a, 0.040, 0.036); a.add([box((0.828, 0, z + 0.026), (0.006, 0.004, 0.018), 0.001)], "steel", 40, dye=IRON, rust=0.3)
    # (a sling of webbing hanging)
    P = F.curve([(0.40, 0, 0.040), (0.30, 0.010, -0.050), (0.10, 0.014, -0.120), (-0.12, 0.010, -0.125), (-0.27, 0, -0.060)], 5); a.add([F.tube(P, 1.0, 4, squash=(0.013, 0.0014), side=V((0, 1, 0)))], "leather", 60, dye=(0.23, 0.155, 0.095))
    # ---- all of it moved so that the middle of the hand is the pivot
    M = V((0.024, 0, 0.004)); shift(a, M); a.grip(V((0.52, 0, 0.8)), 0.0225, 0.098); a.rec.update(muzzle_cm=[87.4, 0, round((z + 0.010) * 100, 1)], left_hand_cm=[36.5, 0, 6.2], scope_eye_cm=[round((-0.022 + 0.024) * 100, 1), 0, round((zs + 0.004) * 100, 1)]); return a


# ================================================================================================ the clubs and blades
def rebar_club():
    a = Arm("RebarClub", kind="blunt, one or two hands", haft_axis=[1, 0, 0], up=[0, 0, 1])
    for i in range(3):
        P = [V((-0.115 + 0.83 * t, 0.0098 * math.cos(2 * PI * i / 3 + 3.2 * t), 0.0098 * math.sin(2 * PI * i / 3 + 3.2 * t))) for t in np.linspace(0, 1, 15)]; P[-1] += V((0.0, 0.03 * math.cos(2 * PI * i / 3 + 3), 0.03 * math.sin(2 * PI * i / 3 + 3))); P[-2] += V((0, 0.012 * math.cos(2 * PI * i / 3 + 3), 0.012 * math.sin(2 * PI * i / 3 + 3))); a.add(F.tube(P, 0.0085, 8), "bar", 60, **F.along(P), rib=0.014, size=0.25)
    S = Field(); S.box((0.615, 0.004, 0.0), (0.098, 0.074, 0.080), "x", rot=(12, 8, 6), round_=0.010); S.box((0.665, -0.02, 0.02), (0.060, 0.070, 0.066), "x", rot=(-14, 20, 28), round_=0.010, k=0.01); g = np.random.default_rng(4)
    for v in ((0.11, 0.09, 0.09), (0.12, -0.10, -0.07), (-0.10, -0.08, 0.10), (-0.08, 0.10, -0.09), (0.0, 0.11, 0.02)): w = V(v).normalized(); S.box(V((0.625, 0, 0)) + V(v) + w * 0.045, (0.07, 0.07, 0.06), "x", rot=tuple(g.uniform(-40, 40, 3)), op="cut", k=0.004, round_=0.004)
    b = F.body(S, 2000, 0.0055, "concrete", disp=lambda P: 0.006 * noise(P, 0.05, 4) + 0.005 * fbm(P, 0.022, 7, 3), name="lump"); b.info["onfield"] = True; a.parts.append(b)
    for p, w, L in (((0.62, 0.05, 0.04), (0.2, 0.8, 0.6), 0.075), ((0.66, -0.05, -0.04), (0.5, -0.6, -0.65), 0.08), ((0.58, -0.04, 0.05), (-0.2, -0.5, 0.85), 0.065)): q = V(p); w = V(w).normalized(); P = [q, q + w * L * 0.6, q + w * L + V((0.012, 0, 0.004))]; a.add(F.tube(P, 0.006, 6), "bar", 60, **F.along(P), rib=0.012)
    a.add(handle((0, 0, 0), (1, 0, 0), (0, 0, 1), 0.205, 0.0215, (1, 1)), "tape", None, grain=(1, 0.05, 0), turn=0.020); a.add([F.tube([(x + 0.0035 * i, 0, 0) for i in range(4)], [0.021, 0.0225, 0.0225, 0.021], 10) for x in (0.115, 0.300, 0.470)], "leather", 60, dye=(0.22, 0.14, 0.085)); a.add([bar([(-0.112, 0, 0), (-0.140, 0.018, -0.006), (-0.155, 0, -0.016), (-0.138, -0.016, -0.008), (-0.110, -0.004, 0)], 0.004, 6, 3)], "leather", 80, dye=(0.21, 0.13, 0.08)); a.grip((1, 0, 0), 0.0215, 0.20); a.rec["head"] = (0.50, 0.76); a.rec["left_hand_cm"] = [18.0, 0, 0]; return a


def saw_axe():
    a = Arm("SawAxe", kind="edge, one or two hands", haft_axis=[1, 0, 0], edge_faces=[0, 0, 1]); pts = F.curve([(-0.135, 0, -0.012), (-0.06, 0, -0.002), (0.10, 0, 0.004), (0.30, 0, 0.0), (0.575, 0, 0.0)], 4); a.add(F.tube(pts, [0.0195 if i == 0 else 0.0165 for i in range(len(pts))], 12, side=V((0, 0, 1))), "wood", 70, grain=(1, 0, 0), dye=(0.29, 0.185, 0.10))
    c, R, n = (0.475, 0.030), 0.160, 20; P = []; th = {}
    for i in range(n + 1):
        t = rad(-6 + 192 * i / n); P.append((c[0] + (R - 0.014) * math.cos(t), c[1] + (R - 0.014) * math.sin(t)))
        if i < n:
            if i not in (7, 8, 14): t2 = rad(-6 + 192 * (i + 0.30) / n); P.append((c[0] + (R + 0.004) * math.cos(t2), c[1] + (R + 0.004) * math.sin(t2)))
            elif i == 8: P.append((c[0] + (R - 0.030) * math.cos(t + 0.05), c[1] + (R - 0.030) * math.sin(t + 0.05)))
    P += [(c[0] - R * 0.55, -0.012), (c[0] - 0.045, -0.026), (c[0] + 0.05, -0.026), (c[0] + R * 0.52, -0.010)]; a.add(sheet(P, 0.0042, 0.0), "steel", 25, dye=(0.36, 0.33, 0.30), rust=0.62)
    a.add([box((0.475, y * 0.0195, 0.004), (0.150, 0.007, 0.062), 0.002, (0, 0, 0)) for y in (1, -1)], "rust", size=0.2, dent=0.3); a.add([nut((x, y * 0.0225, zz), (0, y, 0), 0.0088, 0.0075) for y in (1, -1) for x, zz in ((0.420, 0.004), (0.475, 0.020), (0.530, 0.004))] + [rod((0.475, -0.020, 0.020), (0.475, 0.034, 0.020), 0.0045)], "steel", 40, dye=IRON, rust=0.5)
    a.add([coil((0.345, 0, 0.0), (1, 0, 0), 0.0185, 7, 0.0048, 0.0022, 5, 10), coil((0.560 - 0.005, 0, 0), (1, 0, 0), 0.0180, 3, 0.005, 0.0022, 5, 10)], "steel", 80, dye=(0.42, 0.40, 0.37), rust=0.4); a.add([handle((0, 0, 0), (1, 0, 0.012), (0, 0, 1), 0.215, 0.0200, (1, 0.88))], "leather", None, dye=(0.225, 0.135, 0.08)); a.add([coil((x, 0, 0), (1, 0, 0), 0.0196, 3, 0.0045, 0.0017, 5, 10) for x in (-0.100, 0.088)], "rope", 80, lay=0.004, deep=0.0004, line=np.array([[-0.2, 0, 0], [0.2, 0, 0]], F32), at=np.array([0, 0.4], F32), dye=(0.36, 0.29, 0.2))
    a.grip((1, 0, 0.012), 0.0195, 0.21); a.rec["head"] = (0.31, 0.65); a.rec["left_hand_cm"] = [18.0, 0, 0]; return a


def machete():
    a = Arm("Machete", kind="edge, one hand", blade_axis=[1, 0, 0], edge_faces=[0, 0, 1]); E = [(0.075, 0.020), (0.095, 0.026), (0.150, 0.030), (0.172, 0.027), (0.186, 0.032), (0.260, 0.040), (0.305, 0.046), (0.312, 0.040), (0.322, 0.048), (0.390, 0.054), (0.440, 0.053), (0.470, 0.044), (0.492, 0.026), (0.505, 0.002)]; B = [(0.488, -0.016), (0.450, -0.020), (0.300, -0.021), (0.240, -0.021), (0.234, -0.016), (0.224, -0.021), (0.100, -0.020), (0.060, -0.016), (-0.060, -0.012), (-0.060, 0.012), (0.060, 0.014)]
    # (the flat, and its ground edge a second sheet thinning to nothing)
    I = [(x - 0.004 * (i > 10), z - min(0.013, 0.45 * (z + 0.020))) for i, (x, z) in enumerate(E)]; bm = bmesh.new(); t = 0.0023; q = lambda pts, y: [bm.verts.new((x, y, z)) for x, z in pts]
    for y in (1, -1):
        i_, e_ = q(I, t * y), q(E, 0.00022 * y); b_ = q(B, t * y); bm.faces.new((i_ + b_)[::y]); [bm.faces.new((e_[k], e_[k + 1], i_[k + 1], i_[k])[::y]) for k in range(len(E) - 1)]
        if y > 0: one = (e_, i_, b_)
        else: rim, rin = one[0] + [one[1][-1]] + one[2] + [one[1][0]], e_ + [i_[-1]] + b_ + [i_[0]]; [bm.faces.new((rim[k], rim[(k + 1) % len(rim)], rin[(k + 1) % len(rim)], rin[k])) for k in range(len(rim))]
    bm.normal_update(); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4], ngon_method="EAR_CLIP"); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); a.add(F.joined(bm, "blade"), "steel", 12, dye=(0.33, 0.315, 0.295), rust=0.52)
    a.add([sheet([(-0.066, -0.021), (-0.050, -0.019), (-0.020, -0.017), (0.020, -0.018), (0.056, -0.017), (0.062, -0.012), (0.062, 0.016), (0.040, 0.019), (0.0, 0.016), (-0.040, 0.018), (-0.060, 0.025), (-0.074, 0.020), (-0.076, -0.010)], 0.0115, 0.0042, y=y * 0.0078, seg=2) for y in (1, -1)], "wood", 60, grain=(1, 0, 0), dye=(0.26, 0.15, 0.08), size=0.18); a.add([rivet((x, y * 0.0136, 0.0), (0, y, 0), 0.0046, 0.0022) for y in (1, -1) for x in (-0.048, 0.0, 0.044)], "steel", 40, dye=(0.45, 0.38, 0.26), rust=0.3)
    a.add([coil((-0.034, 0, 0), (1, 0, 0), 0.0, 0, 0.004, 0.001)] if 0 else [F.tube([(0.012 + 0.0045 * i, 0, 0) for i in range(8)], [0.0186, 0.0194, 0.0188, 0.0194, 0.0188, 0.0194, 0.0188, 0.0182], 12)], "tape", None, grain=(1, 0, 0), turn=0.0135); a.add([bar([(-0.064, 0.0, 0.0), (-0.090, 0.010, -0.012), (-0.120, 0.004, -0.045), (-0.108, -0.008, -0.075), (-0.090, -0.004, -0.040), (-0.068, 0.0, -0.004)], 0.0026, 6, 3)], "rope", 80, lay=0.004, deep=0.0005, line=np.array([[-0.12, 0, -0.08], [-0.06, 0, 0]], F32), at=np.array([0, 0.1], F32), dye=(0.40, 0.33, 0.23))
    a.add([box((0.068, 0, 0.002), (0.010, 0.022, 0.050), 0.002)], "steel", 40, dye=IRON, rust=0.5); a.grip((1, 0, 0), 0.0170, 0.125); a.rec["head"] = (0.075, 0.51); return a


def pipe_wrench():
    a = Arm("PipeWrench", kind="blunt, one or two hands", haft_axis=[1, 0, 0], up=[0, 0, 1]); red = (0.47, 0.115, 0.07)
    P = [(-0.125, -0.020), (-0.100, -0.023), (0.10, -0.017), (0.330, -0.020), (0.372, -0.030), (0.420, -0.030), (0.440, -0.018), (0.440, 0.018), (0.330, 0.018), (0.10, 0.015), (-0.100, 0.021), (-0.125, 0.018), (-0.134, 0.0)]; a.add([sheet(P, 0.0115, 0.003, seg=1), box((0.105, 0, 0.0155), (0.42, 0.021, 0.0075), 0.002), box((0.105, 0, -0.0175), (0.42, 0.021, 0.0075), 0.002), turned([(0.012, -0.0062), (0.0165, -0.0058), (0.0165, 0.0058), (0.012, 0.0062)], (-0.110, 0, 0), (0, 1, 0), 14)], "rust", 45, size=0.2, dent=0.15, paint=red, paint_share=0.16)
    # ---- the housing, the fixed jaw, the hooked jaw on its shank, the nut between
    a.add([box((0.395, 0, 0.004), (0.086, 0.040, 0.066), 0.004)], "rust", 45, size=0.2, dent=0.15, paint=red, paint_share=0.10); fj = [(0.430, -0.036), (0.476, -0.040), (0.482, -0.034)] + [(0.482 + 0.0042 * (i % 2), -0.030 + 0.0062 * i) for i in range(11)] + [(0.476, 0.040), (0.430, 0.036)]; a.add([sheet(fj, 0.030, 0.0012)], "steel", 30, dye=IRON, rust=0.45)
    hj = [(0.330, 0.026), (0.330, 0.041), (0.470, 0.041), (0.520, 0.043), (0.560, 0.036), (0.580, 0.012), (0.578, -0.030), (0.566, -0.043), (0.556, -0.040)] + [(0.549 - 0.0042 * (i % 2), -0.036 + 0.0062 * i) for i in range(9)] + [(0.545, 0.022), (0.530, 0.027), (0.470, 0.026)]; a.add([sheet(hj, 0.0235, 0.0014)], "steel", 30, dye=(0.27, 0.25, 0.235), rust=0.45)
    a.add([turned([(0.013, 0)] + [(0.0185 - 0.0022 * (i % 2), 0.002 + 0.0024 * i) for i in range(11)] + [(0.013, 0.029)], (0.352, 0, 0.034), (1, 0, 0), 14)], "steel", 60, dye=(0.36, 0.34, 0.31), rust=0.3); a.add([rod((0.395, -0.024, -0.012), (0.395, 0.024, -0.012), 0.0055)], "steel", 40, dye=IRON, rust=0.5)
    a.add([handle((0, 0, 0), (1, 0, 0), (0, 0, 1), 0.165, 0.0215, (1.0, 0.72))], "cloth", None, dye=(0.35, 0.29, 0.21), size=0.16, folds=0.15, dust=-9); a.add([coil((x, 0, 0), (1, 0, 0), 0.0, 0.1, 0.004, 0.001) for x in ()] or [F.tube([(x + 0.004 * i, 0, 0) for i in range(3)], [0.0200, 0.0222, 0.0200], 12) for x in (-0.070, 0.062)], "leather", 60, dye=(0.21, 0.13, 0.08)); a.grip((1, 0, 0), 0.0190, 0.165); a.rec["head"] = (0.33, 0.585); a.rec["left_hand_cm"] = [16.0, 0, 0]; return a


def spiked_bat():
    a = Arm("SpikedBat", kind="blunt, one or two hands", haft_axis=[1, 0, 0], up=[0, 0, 1]); prof = [(0.0, -0.140), (0.018, -0.139), (0.0255, -0.132), (0.0255, -0.122), (0.0165, -0.110), (0.0145, -0.04), (0.0150, 0.10), (0.0185, 0.22), (0.0255, 0.36), (0.0320, 0.48), (0.0345, 0.58), (0.0345, 0.655), (0.0300, 0.682), (0.016, 0.694), (0.0, 0.696)]; a.add(turned(prof, (0, 0, 0), seg=18), "wood", 50, grain=(1, 0, 0), dye=(0.34, 0.215, 0.115), size=0.35)
    a.add(handle((0, 0, 0), (1, 0, 0), (0, 0, 1), 0.205, 0.0182, (1, 1)), "tape", None, grain=(1, 0.05, 0), turn=0.019, dye=(0.30, 0.27, 0.235)); g = np.random.default_rng(11); N = []; H = []; rr = lambda x: float(np.interp(x, [p[1] for p in prof], [p[0] for p in prof]))
    for i in range(26): x = 0.40 + 0.285 * ((i * 0.618) % 1.0); t = i * 2.399 + g.uniform(-0.2, 0.2); w = V((g.uniform(-0.25, 0.25), math.cos(t), math.sin(t))).normalized(); p = V((x, 0, 0)) + V((0, w.y, w.z)).normalized() * (rr(x) - 0.004); L = g.uniform(0.030, 0.046); b = V((g.uniform(-0.008, 0.008), 0, 0)) * (i % 3 == 0); N.append(F.tube([p, p + w * L * 0.55, p + w * L * 0.85 + b, p + w * L + b * 1.6], [0.0024, 0.0023, 0.0019, 0.0002], 6)); H.append(1)
    a.add(N, "steel", 60, dye=(0.36, 0.33, 0.30), rust=0.55); a.add([coil((x, 0, 0), (1, 0, 0), r_ + 0.0014, k, 0.0060, 0.0017, 5, 14, x * 9) for x, r_, k in ((0.330, 0.0245, 4), (0.500, 0.0330, 3), (0.615, 0.0348, 4))], "steel", 80, dye=(0.40, 0.38, 0.35), rust=0.5)
    # (a cracked place bound with a riveted band)
    a.add([turned([(0.0212, 0), (0.0228, 0.001), (0.0245, 0.029), (0.0230, 0.030)], (0.255, 0, 0), seg=16)], "rust", 45, size=0.15, dent=0.1); a.add([rivet((0.270, 0.0232 * math.cos(t), 0.0232 * math.sin(t)), (0, math.cos(t), math.sin(t)), 0.0042, 0.0028) for t in np.linspace(0, 2 * PI, 6)[:-1]], "steel", 40, dye=IRON, rust=0.4); a.grip((1, 0, 0), 0.0182, 0.20); a.rec["head"] = (0.36, 0.70); a.rec["left_hand_cm"] = [16.0, 0, 0]; return a


def road_shield():
    """an octagon of road sheet, red gone pink and grey in a pale border; behind it two planks, an arm strap and a bar to hold"""
    a = Arm("RoadShield", kind="shield, left or right hand", face_axis=[1, 0, 0], up=[0, 0, 1]); R = 0.385; x0 = 0.062; g = np.random.default_rng(6); n = 9; bm = bmesh.new(); G = {}
    ap = R * math.cos(PI / 8); inside = lambda y, z: max(abs(y), abs(z), (abs(y) + abs(z)) / math.sqrt(2)) / ap
    dents = [(g.uniform(-0.25, 0.25), g.uniform(-0.25, 0.25), g.uniform(0.05, 0.10), g.uniform(0.010, 0.022)) for _ in range(7)]
    def dep(y, z): return x0 + 0.045 - 0.16 * (y * y) - 0.05 * z * z - sum(h * math.exp(-((y - a_) ** 2 + (z - b) ** 2) / r_ ** 2) for a_, b, r_, h in dents) + 0.030 * max(0, z - 0.22 + 0.4 * (y - 0.15)) * -4 * (y > 0.02)
    rings = [bm.verts.new((dep(0, 0), 0, 0))]; prev = None; K = 8; seg = 32; L = []
    for k in range(1, K + 1):
        r = k / K; ring = []
        for j in range(seg):
            t = 2 * PI * (j + 0.0) / seg + PI / 8; d = (math.cos(t), math.sin(t)); s = ap / max(abs(d[0]), abs(d[1]), (abs(d[0]) + abs(d[1])) / math.sqrt(2)); q = r * s * (1 + (0.012 * g.normal() if k == K and j % 4 else 0)); y, z = d[0] * q, d[1] * q; ring.append(bm.verts.new((dep(y, z), y, z)))
        L.append(ring)
    for j in range(seg): bm.faces.new((rings[0], L[0][j], L[0][(j + 1) % seg]))
    for A, B in zip(L, L[1:]):
        for j in range(seg): bm.faces.new((A[j], B[j], B[(j + 1) % seg], A[(j + 1) % seg]))
    ob = F.joined(bm, "sign");
    if sum(p.normal.x for p in ob.data.polygons) < 0: ob.data.flip_normals()
    m = ob.modifiers.new("s", "SOLIDIFY"); m.thickness = 0.0034; m.offset = -1; F.applied(ob)

    def sign(P): o = np.maximum(np.maximum(np.abs(P[:, 1]), np.abs(P[:, 2])), (np.abs(P[:, 1]) + np.abs(P[:, 2])) / math.sqrt(2)) / ap; f = fbm(P, 0.20, 3); red = mix((0.50, 0.095, 0.070), (0.56, 0.30, 0.24), sstep(-0.2, 0.45, f + 0.5 * P[:, 2])); b = sstep(0.865, 0.875, o); c = mix(red, (0.62, 0.58, 0.50), b); return mix(c, (0.30, 0.30, 0.29), 1 - sstep(-0.3, 0.3, P[:, 0] * 0 + 1))
    p = a.add(ob, "sign", 45, size=0.35, dent=0.25, paint=sign, paint_share=0.15); p.info["front"] = True
    a.add([nut((dep(y, z) - 0.002, y, z), (1, 0.0, 0.0), 0.011, 0.009) for y, z in ((0.150, 0.235), (-0.150, 0.235), (0.150, -0.225), (-0.150, -0.225), (0.0, 0.10), (0.0, -0.10))], "steel", 40, dye=IRON, rust=0.6)
    a.add([box((x0 + 0.002, y, z), (0.022, 0.62, 0.075), 0.004, (0, 0, 0), seg=1) for y, z in ((0.0, 0.225), (0.0, -0.215))] + [box((x0 - 0.016, y, 0.005), (0.018, 0.060, 0.52), 0.004) for y in (0.155, -0.155)], "wood", 50, grain=(0, 1, 0), dye=(0.27, 0.18, 0.105)); a.add([rivet((x0 - 0.026, y, z), (-1, 0, 0), 0.007, 0.004) for y in (0.155, -0.155) for z in (0.225, -0.215)], "steel", 40, dye=IRON, rust=0.6)
    # (the bar the hand holds, upright at the origin, on two stays; the arm's strap beside it)
    a.add(handle((0, 0, 0), (0, 0, 1), (1, 0, 0), 0.130, 0.0165, (1, 1)), "tape", None, grain=(0, 0, 1), turn=0.017); a.add([bar([(0, 0, z), (0.002, 0, z * 1.28), (0.030, 0, z * 1.55), (dep(0, z * 1.6) - 0.010, 0, z * 1.6)], 0.0085, 8, 4) for z in (0.062, -0.062)], "steel", 60, dye=DARK, rust=0.6)
    P = F.curve([(x0 - 0.024, 0.155, 0.0), (x0 - 0.070, 0.170, 0.0), (x0 - 0.110, 0.215, 0.0), (x0 - 0.100, 0.270, 0.0), (x0 - 0.050, 0.300, 0.0), (x0 + 0.004, 0.300, 0.0)], 4); a.add([F.tube(P, 1.0, 4, squash=(0.028, 0.0022), side=V((0, 0, 1)))], "leather", 60, dye=(0.23, 0.14, 0.085)); a.add([box((x0 + 0.004, 0.300, 0.0), (0.012, 0.03, 0.075), 0.003)], "wood", 50, grain=(0, 0, 1), dye=(0.27, 0.18, 0.105)); a.grip((0, 0, 1), 0.0165, 0.13); a.rec["arm_strap_cm"] = [round((x0 - 0.10) * 100, 1), 24.0, 0]; a.rec["face_from_grip_cm"] = round(dep(0, 0) * 100, 1); return a


MAKE = [pipe_rifle, sawn_off, bolt_pistol, scoped_rifle, rebar_club, saw_axe, machete, pipe_wrench, spiked_bat, road_shield]
DENSITY = {"PipeRifle": 1.0, "SawnOff": 1.35, "BoltPistol": 1.35, "ScopedRifle": 0.95, "RebarClub": 0.9, "SawAxe": 1.0, "Machete": 1.35, "PipeWrench": 1.15, "SpikedBat": 1.05, "RoadShield": 0.62}


# ================================================================================================ painted together
def shift(a, d):
    """a finished arm moved, what its painters know of places with it"""
    d = V(d); n = np.array(d, F32); seen = set()
    for p in a.parts:
        if p.ob.data.name not in seen: p.ob.data.transform(Matrix.Translation(d)); seen.add(p.ob.data.name)
        if "line" in p.info: p.info["line"] = p.info["line"] + n
        if p.info.get("edges"): p.info["edges"].s = [(q + n, w + n, ra, rb, t) for q, w, ra, rb, t in p.info["edges"].s]
        if p.field is not None:
            for q in p.field.p:
                for k in ("c", "a", "b"):
                    if k in q: q[k] = q[k] + n
            p.field.n_ = -1
        p.info["off"] = np.array(p.info.get("off", (0, 0, 0)), F32) + n


def local(fn):
    """a painter that sees the arm at its own place"""
    def g(c):
        P = c.P; o = c.info["off"]; L = c.info.get("line"); E = c.info.get("edges"); c.P = P - o; info = c.info; c.info = dict(info)
        if L is not None: c.info["line"] = L - o
        if E: c.info["edges"] = c.part.own_edges
        try: return fn(c)
        finally: c.P = P; c.info = info
    return g


def sign_look(c): c.info["paint"] = c.info["paint"](c.P); back = c.Nl[:, 0] < -0.3; col, ro, me, em, cav = F.rust_look(c); s, t = c.tiles.tri("steel_worn", c.P, c.N, 0.3); col = np.where(back[:, None], mix(tone(s, (0.33, 0.33, 0.33)), col, 0.45), col); return col, np.where(back, 0.55, ro), np.where(back, 0.7, me), em, cav
def glass_look(c): r = np.hypot(c.P[:, 1], c.P[:, 2] - c.P[:, 2].mean()); return np.clip(np.array([0.030, 0.045, 0.055], F32) + 0.10 * sstep(0.3, 0.6, noise(c.P, 0.012, 3))[:, None], 0, 1), 0.08, 0.0, None, 1.0


def capsule_hand(grip, side=1):
    """a stand-in hand: a fist of capsules round the grip"""
    ax = V(grip["axis"]); r = grip["radius_cm"] / 100; u = V((1, 0, 0)) if abs(ax.x) < 0.8 else V((0, 0, 1)); u = (u - ax * u.dot(ax)).normalized(); w = ax.cross(u); f = Field()
    for i in range(4): c = ax * (0.032 - 0.0215 * i); f.chain([c + (u * math.cos(t) + w * math.sin(t)) * (r + 0.009) for t in np.linspace(-0.5, 3.9, 7)], [0.0095] * 7, "h")
    f.chain([ax * 0.050 + (u * math.cos(t) + w * math.sin(t)) * (r + 0.011) for t in np.linspace(4.4, 2.4, 5)], [0.0115] * 5, "h"); f.cap(-w * (r + 0.020) + ax * 0.03 - u * 0.006, -w * (r + 0.020) - ax * 0.035 - u * 0.006, 0.016, 0.016, "h", 0.012); e = -w * (r + 0.03) - u * 0.055; f.cap(-w * (r + 0.020) - u * 0.01, e, 0.022, 0.026, "h", 0.02); f.cap(e, e - u * 0.20 - w * 0.03, 0.028, 0.040, "h", 0.02); lo, hi = f.box_of(); P, Q = F.polygonise(f.raw, lo, hi, 0.004); o = F.mesh_of(P, Q, "hand"); m = bpy.data.materials.new("hand"); m.use_nodes = True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.25, 0.42, 0.62, 1); o.data.materials.append(m)
    for p in o.data.polygons: p.use_smooth = True
    return o


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True); only = opt("--only"); arms = []; parts = []
    for i, fn in enumerate(MAKE):
        a = fn()
        if only and a.name not in only.split(","):
            for p in a.parts: bpy.data.objects.remove(p.ob, do_unlink=True)
            continue
        for p in a.parts:
            p.info.setdefault("off", np.zeros(3, F32)); p.info["edges"] = F.sharp_edges(p.ob) if p.paint in ("steel", "rust", "wood", "leather", "sign") else None; p.own_edges = F.Lines(list(p.info["edges"].s)) if p.info["edges"] else None
        for p in a.parts: p.info["off"] = np.zeros(3, F32)
        a.off = V((0, 1.5 * len(arms), 0)); shift(a, a.off); arms.append(a)
    fp = []
    for w, a in enumerate(arms):
        for p in a.parts:
            t = p.ob.data.attributes.new("part", "INT", "FACE"); t.data.foreach_set("value", np.full(len(p.ob.data.polygons), len(parts), np.int32)); t = p.ob.data.attributes.new("arm", "INT", "FACE"); t.data.foreach_set("value", np.full(len(p.ob.data.polygons), w, np.int32)); parts.append(p)
    ob = F.merge([p.ob for p in parts]); ob.modifiers.clear(); ob.modifiers.new("t", "TRIANGULATE"); F.applied(ob); me = ob.data; me.materials.clear(); me.materials.append(bpy.data.materials.new("M_" + ATLAS)); me.polygons.foreach_set("material_index", np.zeros(len(me.polygons), np.int32)); n = len(me.polygons); fp = np.empty(n, np.int32); fa = np.empty(n, np.int32); me.attributes["part"].data.foreach_get("value", fp); me.attributes["arm"].data.foreach_get("value", fa)
    # (the small and near things finer on the atlas; the shield's back coarser)
    k = DENSITY; big = np.array([k[arms[w].name] for w in fa], F32); N = np.empty(n * 3, F32); me.polygons.foreach_get("normal", N); sh = [i for i, a in enumerate(arms) if a.name == "RoadShield"]
    if sh: big[(fa == sh[0]) & (N.reshape(-1, 3)[:, 0] < -0.5)] *= 0.6
    F.unwrap(ob, 60, 0.0011, big); base = os.path.join(TEX, "T_" + ATLAS + ("_part" if only else "")); painters = {q: (local(h), local(l)) for q, (h, l) in {**F.PAINT, "sign": (F.rust_h, sign_look), "glass": (F.eye_h, glass_look)}.items()}
    if NOBAKE: files = {q: f"{base}_{q}.png" for q in ("D", "N", "ORM")}; share = None
    else: os.makedirs(TEX, exist_ok=True); files, share = F.bake(ob, fp, parts, painters, SIZE, base, TILES, 1024)
    # ---- taken apart again, each at its own pivot
    mat = F.look_material("M_" + ATLAS, files); made = []; bad = []
    for w, a in enumerate(arms):
        o = ob.copy(); o.data = ob.data.copy(); o.name = o.data.name = "SM_Rust_" + a.name; bpy.context.scene.collection.objects.link(o); bm = bmesh.new(); bm.from_mesh(o.data); l = bm.faces.layers.int["arm"]; bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[l] != w], context="FACES"); bm.to_mesh(o.data); bm.free(); o.data.transform(Matrix.Translation(-a.off))
        for q in ("part", "arm"): o.data.attributes.remove(o.data.attributes[q])
        P = F.verts(o); lo, hi = P.min(0) * 100, P.max(0) * 100; o.data.calc_loop_triangles(); a.rec.update(triangles=len(o.data.loop_triangles), size_cm=[round(float(x), 1) for x in hi - lo], box_cm=[[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]]); h = a.rec.pop("head", None)
        if h: q = P[(P[:, 0] >= h[0]) & (P[:, 0] <= h[1])] * 100; a.rec["head_box_cm"] = [[round(float(x), 1) for x in q.min(0)], [round(float(x), 1) for x in q.max(0)]]
        if a.rec["triangles"] > MOST: bad.append(f"{a.name}: {a.rec['triangles']} triangles past {MOST}")
        if (P.min(0) > 0).any() or (P.max(0) < 0).any(): bad.append(f"{a.name}: the pivot is outside it")
        made.append(o); F.log(a.name, json.dumps(a.rec))
    bpy.data.objects.remove(ob, do_unlink=True)
    if RENDER: pictures(arms, made)
    for b in bad: F.log("PAST A LIMIT", b)
    if bad or only or DRAFT: F.log("NOT WRITTEN"); return
    os.makedirs(KITS, exist_ok=True); bpy.context.scene.unit_settings.scale_length = 0.01; D = {"_": {"units": "cm", "frame": "the pivot in the middle of the right hand's grip; +X the way of the barrel, the haft or the shield's face; +Z up, or the way the edge faces; in Unreal (x, -y, z)", "slot": "M_" + ATLAS, "maps": sorted(f"tex/{WHERE}/" + os.path.basename(p) for p in files.values()), "normal": "OpenGL's green: flip it in Unreal", "limits": {"triangles": MOST}, "atlas_covered": round(share, 3) if share else None}}
    for a, o in zip(arms, made):
        for x in made: x.hide_set(False)
        o.data.transform(Matrix.Scale(100, 4)); o.location = (0, 0, 0); bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o; fbx = os.path.join(KITS, f"SM_Rust_{a.name}.fbx"); bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={"MESH"}, apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="FACE", use_tspace=False, path_mode="STRIP", bake_anim=False); D[a.name] = dict(fbx=f"kits/{WHERE}/" + os.path.basename(fbx), **a.rec)
    for a in arms:          # (read back as another program reads it)
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.join(KITS, f"SM_Rust_{a.name}.fbx")); q = [o for o in bpy.context.scene.objects if o.type == "MESH"]; P = np.concatenate([np.array([(o.matrix_world @ v.co)[:] for v in o.data.vertices]) for o in q]) * bpy.context.scene.unit_settings.scale_length * 100; D[a.name]["read_back"] = {"triangles": sum(len(p.vertices) - 2 for o in q for p in o.data.polygons), "slots": sorted({m.name for o in q for m in o.data.materials}), "box_cm": [[round(float(x), 1) for x in P.min(0)], [round(float(x), 1) for x in P.max(0)]]}
    json.dump(D, open(os.path.join(ROOT, RECORD), "w", encoding="utf-8", newline="\n"), indent=1); F.log("ARMS written", len(arms))


def pictures(arms, made):
    F.studio(); f = bpy.data.objects["st_floor"]; f.location.z = -0.9
    for o in made: o.hide_render = True
    rows = []
    for a, o in zip(arms, made):
        o.hide_render = False; b = a.rec["box_cm"]; c = V([(x + y) / 200 for x, y in zip(*b)]); L = max(a.rec["size_cm"]) / 100; h = capsule_hand(a.rec["grip"]); h.hide_render = True; r = (760, 440); sh = a.name == "RoadShield"; d = L * 2.35 + 0.12
        for ang, hh in ((-90, 0.06), (-48, 0.42), (125, 0.30)) if not sh else ((0, 0.05), (-40, 0.25), (150, 0.25)): rows.append(F.shoot(os.path.join(RENDER, f"_a_{a.name}_{ang}.png"), c, ang, d if not sh else L * 4.6, hh, r))
        h.hide_render = False; rows.append(F.shoot(os.path.join(RENDER, f"_a_{a.name}_hand.png"), (c * 0.4) if not sh else V((0, 0, 0)), 62 if not sh else 205, d * 0.72 if not sh else 1.3, 0.35, r)); bpy.data.objects.remove(h, do_unlink=True); o.hide_render = True
    for i in range(0, len(rows), 20): F.sheet(os.path.join(RENDER, f"arms_{i // 20 + 1}.png"), rows[i:i + 20], 4)
    for o in made: o.hide_render = False


if __name__ == "__main__": main()
