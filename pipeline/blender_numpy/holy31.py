"""The list of 2026-12-24, PR 6 and 7: Vel Morrath after the user's picture (velmorrath1.png): white marble temples with gold trim, flat
balustraded roofs, crimson domes with gold ribs and finials, tall pointed windows, crimson banners and white drapes; a bell tower, an arch over
the street, banner poles. The wall modules are the town's: 3 m wide, 3 m a storey, their line at x 0, the outside +X, their foot at z 0.

    blender -b -P pipeline/blender_numpy/holy31.py -- claude_ue5/SourceArt/list31/kits/holy [--only a,b] [--maps <dir>]"""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit31 as k
from kit31 import arch, box, card, cut, lathe, prism, ring, tube, uv_panel, uv_strip

KIT = "holy31"; IN, OUT = 0.20, 0.20          # (a wall's inner and outer face from its line)
GOLD, WHITE, STONE, RED = "gold_leaf", "marble_smooth", "marble_block", "dome_crimson"


def finial(z, h=1.2, r=0.16, at=(0, 0)):
    """a gold finial h m tall on z"""
    P = [(0.0, 0), (r, 0.0), (r * 0.9, 0.06), (r * 0.35, 0.14), (r * 0.35, 0.22), (r * 1.15, 0.34), (r * 1.15, 0.42), (r * 0.3, 0.52), (r * 0.62, 0.6), (r * 0.18, 0.7), (0.0, 1.0)]
    return lathe([(a, b * h) for a, b in P], at=(at[0], at[1], z), mat=GOLD, seg=10)


def dome(r, z, h=None, ribs=12, at=(0, 0), lantern=True, seg=48):
    """a crimson dome of radius r on z, slightly onioned, gold ribs, a gold ring at its foot, a finial; its top's height"""
    h = h or r * 1.02; L = []
    for i in range(13):
        a = i / 12 * math.pi / 2; q = math.cos(a) ** 0.82; L.append((max(0.02, r * q * (1.0 + 0.045 * math.sin(a * 2.4))), z + h * math.sin(a)))
    lathe(L, at=(at[0], at[1], 0), mat=RED, seg=seg)
    for j in range(ribs):
        a = 2 * math.pi * j / ribs; c, s = math.cos(a), math.sin(a)
        tube([(at[0] + (q + 0.015 * r) * c, at[1] + (q + 0.015 * r) * s, zz) for q, zz in L[:-1]], max(0.028, r * 0.018), GOLD, seg=5, caps=False)
    lathe([(r * 1.0, z - 0.02), (r * 1.07, z - 0.02), (r * 1.09, z + r * 0.045), (r * 1.03, z + r * 0.09), (r * 0.98, z + r * 0.09)], at=(at[0], at[1], 0), mat=GOLD, seg=seg)
    top = z + h
    if lantern and r > 1.6:
        q = r * 0.17
        lathe([(q * 1.3, top - 0.08), (q * 1.3, top + 0.1), (q, top + 0.12), (q, top + q * 2.0), (q * 1.25, top + q * 2.05), (q * 1.25, top + q * 2.25)], at=(at[0], at[1], 0), mat=WHITE, seg=16)
        lathe([(q * 1.2 * math.cos(i / 6 * math.pi / 2), top + q * 2.25 + q * 1.2 * math.sin(i / 6 * math.pi / 2)) for i in range(7)], at=(at[0], at[1], 0), mat=GOLD, seg=16)
        top += q * 3.4
    finial(top - 0.03, max(0.7, r * 0.42), max(0.07, r * 0.05), at); return top + max(0.7, r * 0.42)


def column(x, y, h, r=0.16, z=0.0):
    """a white column with a gold capital and foot"""
    lathe([(r * 1.5, 0), (r * 1.5, 0.1), (r * 1.2, 0.16), (r, 0.24), (r * 0.94, h * 0.5), (r * 0.88, h - 0.34)], at=(x, y, z), mat=WHITE, seg=14)
    lathe([(r * 0.92, h - 0.36), (r * 1.05, h - 0.32), (r * 0.95, h - 0.27), (r * 1.55, h - 0.06), (r * 1.7, h - 0.05), (r * 1.7, h)], at=(x, y, z), mat=GOLD, seg=14)


def slab(mat=STONE): return box((IN + OUT, 3.0, 3.0), at=(0, 0, 0), mat=mat)


def bands(gold=True, door=False):
    """the storey's string course at its top: a white moulding with a gold fillet, and a low plinth's line"""
    box((0.10, 3.0, 0.16), at=(OUT + 0.05, 0, 2.84), mat=WHITE); box((0.16, 3.0, 0.05), at=(OUT + 0.08, 0, 2.95), mat=WHITE)
    if gold: box((0.03, 3.0, 0.06), at=(OUT + 0.115, 0, 2.87), mat=GOLD)


def pilaster(y, h=2.84):
    box((0.09, 0.30, h), at=(OUT + 0.045, y, 0), mat=WHITE); box((0.13, 0.38, 0.14), at=(OUT + 0.065, y, 0), mat=WHITE)
    box((0.13, 0.36, 0.20), at=(OUT + 0.065, y, h - 0.24), mat=GOLD, bevel=0.03)


def window(w, z, h, spring, glass=None):
    """a pointed opening in the wall with its white and gold frame (the hole goes through: 951 windows fills it)"""
    o = slab(); A = arch(w, h, spring, z=z); cut(o, prism(A, 1.2, mat=STONE))
    ring(A, 0.13, 0.12, at=(OUT + 0.05, 0, 0), mat=WHITE); ring(arch(w + 0.26, h + 0.13, spring + 0.0, z=z), 0.05, 0.16, at=(OUT + 0.06, 0, 0), mat=GOLD)
    box((0.30, w + 0.5, 0.12), at=(OUT + 0.10, 0, z - 0.12), mat=WHITE, bevel=0.02); box((0.22, w + 0.3, 0.08), at=(OUT + 0.06, 0, z - 0.2), mat=GOLD, bevel=0.02)


# ------------------------------------------------------------------------------------------------ the temples' wall modules
def temple_walls():
    if k.want("T_Wall"):
        slab(); bands(); pilaster(-1.35); pilaster(1.35)
        A = arch(1.5, 2.1, 1.25, z=0.35); ring(A, 0.09, 0.07, at=(OUT + 0.035, 0, 0), mat=WHITE)          # (a blind arch)
        k.export("T_Wall", KIT)
    if k.want("T_WallWindow"):
        window(0.95, 0.85, 1.75, 1.05); bands(); pilaster(-1.35); pilaster(1.35); k.export("T_WallWindow", KIT, hole=[0.95, 0.85, 2.6])
    if k.want("T_WallWindow2"):
        window(1.25, 0.55, 2.15, 1.25); bands(); pilaster(-1.35); pilaster(1.35)
        for y in (-0.92, 0.92): column(OUT + 0.14, y, 2.2, 0.075, 0.42)
        k.export("T_WallWindow2", KIT, hole=[1.25, 0.55, 2.7])
    if k.want("T_Doorway"):
        # (the opening as the town's door leaf wants it: 116 cm by 218, square; a gilded pointed tympanum over it)
        o = slab(); cut(o, box((1.2, 1.16, 2.40), at=(0, 0, -0.22), mat=STONE)); bands(); pilaster(-1.35); pilaster(1.35)
        ring([(-0.58, 0), (-0.58, 2.18), (0.58, 2.18), (0.58, 0)], 0.10, 0.10, at=(OUT + 0.05, 0, 0), mat=GOLD)
        k.export("T_Doorway", KIT, door=[1.16, 2.18])
    if k.want("T_Pillar"):
        box((0.62, 0.62, 3.0), mat=STONE, bevel=0.03); box((0.74, 0.74, 0.2), mat=WHITE, bevel=0.02); box((0.76, 0.76, 0.2), at=(0, 0, 2.8), mat=WHITE, bevel=0.03); box((0.70, 0.70, 0.10), at=(0, 0, 2.7), mat=GOLD, bevel=0.02)
        k.export("T_Pillar", KIT)
    if k.want("T_FlatRoof"):
        box((3.0, 3.0, 0.24), at=(0, 0, 0), mat="marble_floor"); k.export("T_FlatRoof", KIT)
    if k.want("T_Parapet"):
        # (a frieze, a cornice, a balustrade: 1.7 m over the roof's foot)
        o = box((0.44, 3.0, 0.62), at=(0.05, 0, 0), mat=WHITE); f = box((0.04, 3.0, 0.42), at=(0.05 + 0.24, 0, 0.1), mat="gold_frieze"); uv_strip(f, "gold_frieze", 0.1, 0.52)
        box((0.74, 3.0, 0.14), at=(0.16, 0, 0.62), mat=WHITE); box((0.60, 3.0, 0.07), at=(0.11, 0, 0.76), mat=GOLD)
        for i in range(8): lathe([(0.075, 0), (0.075, 0.05), (0.045, 0.1), (0.085, 0.26), (0.045, 0.46), (0.07, 0.52), (0.07, 0.56)], at=(0.12, -1.3125 + i * 0.375, 0.83), mat=WHITE, seg=8)
        box((0.30, 3.0, 0.12), at=(0.12, 0, 1.39), mat=WHITE, bevel=0.02); k.export("T_Parapet", KIT)
    if k.want("T_ParapetCorner"):
        box((0.84, 0.84, 0.84), at=(0, 0, 0), mat=WHITE, bevel=0.03); box((0.62, 0.62, 1.0), at=(0, 0, 0.84), mat=WHITE, bevel=0.03); box((0.78, 0.78, 0.10), at=(0, 0, 1.84), mat=GOLD, bevel=0.03)
        lathe([(0.3, 1.94), (0.33, 2.02), (0.30, 2.2), (0.2, 2.45), (0.08, 2.62), (0.02, 2.66)], mat=RED, seg=16, rib=(8, 0.05)); finial(2.62, 0.7, 0.07); k.export("T_ParapetCorner", KIT)


# ------------------------------------------------------------------------------------------------ the homes: cream stone, plainer
def home_walls():
    M = "stone_cream"
    for nm, w, z, h, sp in (("H_WallWindow", 0.85, 0.95, 1.4, 1.4), ("H_WallWindow2", 0.95, 0.85, 1.65, 1.2)):
        if k.want(nm):
            o = slab(M); round_ = nm.endswith("2"); A = arch(w, h, sp if round_ else h - 0.001, pointed=False, z=z) if round_ else [(-w / 2, z), (-w / 2, z + h), (w / 2, z + h), (w / 2, z)]
            cut(o, prism(A, 1.2, mat=M)); ring(A, 0.12, 0.08, at=(OUT + 0.04, 0, 0), mat=WHITE); box((0.22, w + 0.42, 0.1), at=(OUT + 0.07, 0, z - 0.1), mat=WHITE); box((0.08, 3.0, 0.12), at=(OUT + 0.04, 0, 2.88), mat=WHITE)
            k.export(nm, KIT, hole=[w, z, z + h])
    if k.want("H_Wall"): slab(M); box((0.08, 3.0, 0.12), at=(OUT + 0.04, 0, 2.88), mat=WHITE); k.export("H_Wall", KIT)
    if k.want("H_Doorway"):
        o = slab(M); cut(o, box((1.2, 1.16, 2.40), at=(0, 0, -0.22), mat=M)); ring([(-0.58, 0), (-0.58, 2.18), (0.58, 2.18), (0.58, 0)], 0.16, 0.10, at=(OUT + 0.05, 0, 0), mat=WHITE)
        box((0.24, 1.7, 0.12), at=(OUT + 0.08, 0, 2.36), mat=WHITE, bevel=0.02); box((0.08, 3.0, 0.12), at=(OUT + 0.04, 0, 2.88), mat=WHITE); k.export("H_Doorway", KIT, door=[1.16, 2.18])
    if k.want("H_Pillar"): box((0.5, 0.5, 3.0), mat=WHITE, bevel=0.03); k.export("H_Pillar", KIT)
    if k.want("H_FlatRoof"): box((3.0, 3.0, 0.22), mat="marble_floor"); k.export("H_FlatRoof", KIT)
    if k.want("H_Parapet"):
        box((0.40, 3.0, 0.5), at=(0.02, 0, 0), mat=M); box((0.62, 3.0, 0.12), at=(0.12, 0, 0.5), mat=WHITE); box((0.32, 3.0, 0.36), at=(0.05, 0, 0.62), mat=M); box((0.42, 3.0, 0.08), at=(0.05, 0, 0.98), mat=WHITE); k.export("H_Parapet", KIT)
    if k.want("H_ParapetCorner"): box((0.66, 0.66, 1.16), mat=WHITE, bevel=0.03); lathe([(0.2, 1.16), (0.24, 1.3), (0.16, 1.5), (0.05, 1.62), (0, 1.66)], mat=WHITE, seg=12); k.export("H_ParapetCorner", KIT)


# ------------------------------------------------------------------------------------------------ what is put on them
def dressing():
    if k.want("DomeLarge"):
        # (made 10 m wide in all; a drum with windows' blind arches, columns between them)
        R, H = 4.3, 2.3
        lathe([(R + 0.55, 0), (R + 0.55, 0.35), (R + 0.25, 0.42), (R, 0.5), (R, H), (R + 0.35, H + 0.05), (R + 0.42, H + 0.28), (R + 0.1, H + 0.34)], mat=WHITE, seg=48)
        for i in range(12):
            a = 2 * math.pi * (i + 0.5) / 12; column((R + 0.18) * math.cos(a), (R + 0.18) * math.sin(a), H - 0.5, 0.13, 0.5)
            b = 2 * math.pi * i / 12; o = ring(arch(1.0, 1.55, 1.0, z=0.6), 0.09, 0.14, at=((R + 0.03) * math.cos(b), (R + 0.03) * math.sin(b), 0), mat=GOLD, rot_z=b)
            q = prism(arch(1.0, 1.55, 1.0, z=0.6), 0.04, at=((R - 0.0) * math.cos(b), (R - 0.0) * math.sin(b), 0), mat="glow_amber", rot_z=b)
        dome(R + 0.12, H + 0.34, 4.6, 16); k.export("DomeLarge", KIT, wide=2 * (R + 0.55))
    if k.want("DomeSmall"):
        R, H = 1.35, 1.1
        lathe([(R + 0.3, 0), (R + 0.3, 0.25), (R, 0.3), (R, H), (R + 0.2, H + 0.04), (R + 0.22, H + 0.16)], mat=WHITE, seg=24)
        for i in range(8): a = 2 * math.pi * i / 8; column((R + 0.06) * math.cos(a), (R + 0.06) * math.sin(a), H - 0.3, 0.08, 0.3)
        dome(R + 0.06, H + 0.16, 1.7, 8, seg=32); k.export("DomeSmall", KIT, wide=2 * (R + 0.3))
    if k.want("Portal"):
        # (round the door: two columns a side on a plinth, a gilded pointed gable; its middle stays open 1.5 m)
        for y in (-1.02, 1.02):
            box((0.87, 0.42, 0.34), at=(0.235, y, 0), mat=WHITE, bevel=0.03); column(0.40, y, 2.35, 0.14, 0.34)
        box((0.89, 2.7, 0.26), at=(0.225, 0, 2.69), mat=WHITE, bevel=0.02); f = box((0.03, 2.62, 0.18), at=(0.685, 0, 2.73), mat="gold_frieze"); uv_strip(f, "gold_frieze", 2.73, 2.91)
        prism([(-1.35, 2.95), (1.35, 2.95), (0, 4.35)], 0.74, at=(0.15, 0, 0), mat=WHITE); ring([(-1.35, 2.95), (0, 4.35), (1.35, 2.95)], 0.13, 0.84, at=(0.20, 0, 0), mat=GOLD)
        lathe([(0.0, -0.05), (0.34, -0.05), (0.38, 0.0), (0.34, 0.05), (0.0, 0.05)], mat=GOLD, seg=24).matrix_world = __import__("mathutils").Matrix.Translation((0.55, 0, 3.42)) @ __import__("mathutils").Matrix.Rotation(math.pi / 2, 4, "Y")
        finial(4.42, 0.9, 0.1, (0.3, 0)); k.export("Portal", KIT)
    if k.want("Banner"):
        tube([(-0.2, 0, 0.1), (0.42, 0, 0.1)], 0.03, GOLD, 8); tube([(0.34, -0.55, 0.1), (0.34, 0.55, 0.1)], 0.028, GOLD, 8)
        for y in (-0.55, 0.55): lathe([(0, -0.07), (0.05, -0.03), (0.05, 0.03), (0, 0.07)], at=(0.34, y, 0.1), mat=GOLD, seg=8)
        card(0.96, 3.1, at=(0.34, 0, 0.09), mat="banner_crimson", bow=0.05); k.export("Banner", KIT)
    if k.want("Drape"):
        # (a white cloth from the parapet down the front, gathered at its foot)
        for y, h, b in ((-0.34, 4.0, 0.16), (0.06, 4.5, 0.24), (0.42, 3.7, 0.13)): card(0.5, h, at=(0.10 + b * 0.3, y, 0), mat="cloth_white", bow=b, seg=9, uv=(0, 0, 0.34, h / 1.5))
        box((0.40, 1.35, 0.08), at=(-0.05, 0, -0.02), mat=GOLD, bevel=0.02); k.export("Drape", KIT)
    if k.want("Awning"):
        # (a crimson swag awning 2.7 m wide over a front, on two gilt poles)
        import bpy, bmesh
        bm = bmesh.new(); g = []
        for i in range(9):
            u = i / 8; row = []
            for j in range(13):
                v = j / 12; sag = 0.22 * math.sin(math.pi * v) * (0.4 + 0.6 * u); row.append(bm.verts.new((1.7 * u, (v - 0.5) * 2.7, 0.0 - 0.75 * u - sag + (0.05 * math.sin(v * 18.8)) * u)))
            g.append(row)
        for i in range(8):
            for j in range(12): bm.faces.new([g[i][j], g[i + 1][j], g[i + 1][j + 1], g[i][j + 1]])
        o = k.uv_box(k.link(bm, "aw", "banner_crimson", True), "banner_crimson"); m = o.modifiers.new("t", "SOLIDIFY"); m.thickness = 0.02
        for l in o.data.uv_layers[0].data: l.uv = (0.3 + 0.4 * (l.uv[0] % 1.0) * 0.5, 0.35 + 0.25 * (l.uv[1] % 1.0) * 0.5)          # (the cloth's plain crimson, not its border)
        for y in (-1.33, 1.33): tube([(1.68, y, -2.55), (1.68, y, -0.72)], 0.035, GOLD, 8)
        tube([(0.02, -1.36, 0.0), (0.02, 1.36, 0.0)], 0.03, GOLD, 8); [tube([(-0.2, y, 0.0), (0.04, y, 0.0)], 0.025, GOLD, 6) for y in (-1.2, 1.2)]; k.export("Awning", KIT)
    if k.want("Pinnacle"):
        box((0.62, 0.62, 1.2), mat=WHITE, bevel=0.03); box((0.74, 0.74, 0.12), at=(0, 0, 1.2), mat=GOLD, bevel=0.02)
        for a in range(4):
            c, s_ = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2); prism([(-0.31, 1.32), (0.31, 1.32), (0, 1.85)], 0.08, at=(0.28 * c, 0.28 * s_, 0), mat=WHITE, rot_z=a * math.pi / 2)
        lathe([(0.30, 1.32), (0.05, 3.2)], mat=WHITE, seg=8, smooth=False); finial(3.15, 0.75, 0.09); k.export("Pinnacle", KIT)


# ------------------------------------------------------------------------------------------------ set pieces
def star(z, r):
    """a gold star of eight rays facing X"""
    P = []
    for i in range(16): a = math.pi * i / 8 + math.pi / 2; q = r * (1.0 if i % 4 == 0 else 0.62 if i % 2 == 0 else 0.2); P.append((q * math.cos(a), z + q * math.sin(a)))
    prism(P, 0.10, mat=GOLD); prism(P, 0.10, mat=GOLD, axis="Y")


def sets():
    if k.want("BellTower"):
        # (5.4 x 5.4 m, 25 m: three storeys narrowing, an open belfry, a crimson dome)
        z = 0.0
        for w, h, n in ((4.8, 6.4, 0), (4.2, 5.6, 1), (3.7, 4.8, 2)):
            o = box((w, w, h), at=(0, 0, z), mat=STONE)
            for a in range(4):
                c, s_ = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2); A = arch(1.0 if n else 1.5, 2.7, 1.7, z=z + (1.4 if n else 0.5))
                ring(A, 0.16, 0.14, at=(w / 2 * c, w / 2 * s_, 0), mat=GOLD, rot_z=a * math.pi / 2); q = prism(A, 0.06, at=(w / 2 * c, w / 2 * s_, 0), mat="glow_amber" if n else WHITE, rot_z=a * math.pi / 2)
                for y in (-w / 2 + 0.3, w / 2 - 0.3): box((0.16, 0.46, h - 0.3), at=((w / 2 + 0.06) * c - y * s_, (w / 2 + 0.06) * s_ + y * c, z), mat=WHITE, rot=(0, 0, a * math.pi / 2))
            box((w + 0.55, w + 0.55, 0.3), at=(0, 0, z + h - 0.3), mat=WHITE, bevel=0.05); box((w + 0.36, w + 0.36, 0.1), at=(0, 0, z + h - 0.42), mat=GOLD, bevel=0.02); z += h
        w = 3.3
        for sx in (-1, 1):
            for sy in (-1, 1): box((0.5, 0.5, 3.0), at=(sx * (w / 2 - 0.25), sy * (w / 2 - 0.25), z), mat=WHITE); finial(z + 3.5, 0.9, 0.1, (sx * (w / 2 + 0.05), sy * (w / 2 + 0.05)))
        for a in range(4): c, s_ = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2); ring(arch(w - 1.0, 2.7, 1.6, z=z), 0.22, 0.4, at=((w / 2 - 0.25) * c, (w / 2 - 0.25) * s_, 0), mat=WHITE, rot_z=a * math.pi / 2)
        lathe([(0.0, 1.0), (0.05, 1.0), (0.55, 1.05), (0.42, 1.35), (0.34, 1.9), (0.12, 2.1), (0.05, 2.9)], at=(0, 0, z), mat=GOLD, seg=20)
        box((w + 0.5, w + 0.5, 0.45), at=(0, 0, z + 3.0), mat=WHITE, bevel=0.06); box((w + 0.3, w + 0.3, 0.12), at=(0, 0, z + 2.92), mat=GOLD); top = dome(1.62, z + 3.45, 2.1, 12, seg=40)
        star(top + 0.55, 0.62); k.export("BellTower", KIT)
    if k.want("StreetArch"):
        # (over a street, its arch flattened: made 15 m from pier to pier, posts 2.6 m deep; the way through 11.4 m wide at its foot and 7 m high)
        S = 15.0; pw = 2.4
        for sy in (-1, 1):
            box((2.6, pw, 7.6), at=(0, sy * (S / 2), 0), mat=STONE)
            box((2.9, pw + 0.3, 0.5), at=(0, sy * (S / 2), 0), mat=WHITE, bevel=0.04); box((2.86, pw + 0.26, 0.2), at=(0, sy * (S / 2), 4.4), mat=GOLD, bevel=0.03)
            for sx in (-1, 1): prism(arch(1.0, 2.2, 1.4, z=1.0), 0.08, at=(sx * 1.31, sy * (S / 2), 0), mat=WHITE); ring(arch(1.0, 2.2, 1.4, z=1.0), 0.1, 0.14, at=(sx * 1.33, sy * (S / 2), 0), mat=GOLD)
        W = S - pw; o = box((2.2, S + pw, 5.0), at=(0, 0, 4.6), mat=STONE); cut(o, prism(arch(W, 8.4, 3.2, n=12, pointed=False), 4.0, mat=STONE))
        ring(arch(W, 8.4, 3.2, n=12, pointed=False)[1:-1], 0.35, 2.34, mat=WHITE); ring(arch(W + 0.7, 8.75, 3.2, n=12, pointed=False)[1:-1], 0.1, 2.42, mat=GOLD)
        box((2.7, S + pw + 0.3, 0.3), at=(0, 0, 9.5), mat=WHITE, bevel=0.04); box((2.5, S + pw + 0.1, 0.1), at=(0, 0, 9.42), mat=GOLD)
        for sx in (-1, 1):
            n = int(S / 0.42)
            for i in range(n): lathe([(0.07, 0), (0.045, 0.1), (0.085, 0.3), (0.045, 0.55), (0.07, 0.62)], at=(sx * 1.15, -S / 2 + (i + 0.5) * S / n, 9.8), mat=WHITE, seg=6)
            box((0.26, S, 0.12), at=(sx * 1.15, 0, 10.42), mat=WHITE)
        for sy in (-1, 1): box((2.7, pw, 1.2), at=(0, sy * S / 2, 9.8), mat=WHITE, bevel=0.04); dome(1.15, 11.0, 1.4, 8, (0, sy * S / 2), seg=32)
        for sx in (-1, 1):
            for y in (-3.4, 3.4): card(1.1, 3.3, at=(sx * 1.24, y, 9.3), mat="banner_crimson", bow=0.05 * sx)
        k.export("StreetArch", KIT, span=S)
    if k.want("BannerPole"):
        box((0.9, 0.9, 0.35), mat=WHITE, bevel=0.04); box((0.66, 0.66, 0.5), at=(0, 0, 0.35), mat=WHITE, bevel=0.03); lathe([(0.24, 0.85), (0.24, 0.95), (0.08, 1.02), (0.065, 6.9)], mat=GOLD, seg=12); finial(6.88, 0.8, 0.12)
        tube([(0, -0.78, 6.6), (0, 0.78, 6.6)], 0.04, GOLD, 8); card(1.4, 4.6, at=(0.05, 0, 6.58), mat="banner_crimson", bow=0.06); k.export("BannerPole", KIT)
    if k.want("Rotunda"):
        # (an open shrine of eight columns under a dome, 6 m across: beside the square)
        lathe([(3.0, 0), (3.0, 0.16), (2.7, 0.16), (2.7, 0.32), (0, 0.32)], mat="marble_floor", seg=32, smooth=False)
        for i in range(8): a = 2 * math.pi * (i + 0.5) / 8; column(2.2 * math.cos(a), 2.2 * math.sin(a), 3.3, 0.2, 0.32)
        lathe([(1.9, 3.62), (2.55, 3.62), (2.55, 4.0), (2.8, 4.05), (2.8, 4.25), (2.5, 4.3), (1.9, 4.3), (1.9, 3.62)], mat=WHITE, seg=48); lathe([(2.56, 3.7), (2.6, 3.72), (2.6, 3.9), (2.56, 3.92)], mat=GOLD, seg=48); dome(2.45, 4.3, 2.6, 16)
        lathe([(0.5, 0.32), (0.5, 0.5), (0.3, 0.6), (0.3, 1.1), (0.62, 1.3), (0.66, 1.42), (0.5, 1.44), (0, 1.36)], mat=GOLD, seg=24); lathe([(0.0, 1.4), (0.3, 1.41), (0.16, 1.6), (0, 1.95)], mat="glow_amber", seg=12)
        k.export("Rotunda", KIT)


# ------------------------------------------------------------------------------------------------ the cathedral (PR 7): modules 3 m wide, 6 m a storey, outer face at x 0.25
def cathedral():
    F = 0.25
    def shell(): return box((0.62, 3.0, 5.99), at=(F - 0.31, 0, 0), mat=STONE)
    def trims():
        for y in (-1.28, 1.28):
            box((0.42, 0.44, 5.5), at=(F + 0.21, y, 0), mat=WHITE); box((0.56, 0.44, 0.5), at=(F + 0.28, y, 0), mat=WHITE); prism([(-0.22, 5.5), (0.22, 5.5), (0, 5.95)], 0.42, at=(F + 0.21, y, 0), mat=WHITE); box((0.48, 0.46, 0.1), at=(F + 0.24, y, 4.2), mat=GOLD, bevel=0.02)
        box((0.26, 3.0, 0.22), at=(F + 0.13, 0, 5.74), mat=WHITE); box((0.30, 3.0, 0.07), at=(F + 0.15, 0, 5.66), mat=GOLD); box((0.2, 3.0, 0.3), at=(F + 0.1, 0, 0), mat=WHITE)
    if k.want("C_WallOut"):
        shell(); trims(); A = arch(1.55, 4.3, 3.0, z=0.7); ring(A, 0.12, 0.12, at=(F + 0.05, 0, 0), mat=WHITE); ring(arch(0.9, 3.5, 2.5, z=0.95), 0.05, 0.08, at=(F + 0.03, 0, 0), mat=GOLD); k.export("C_WallOut", KIT)
    if k.want("C_WindowOut"):
        o = shell(); A = arch(1.6, 4.5, 3.1, z=0.7); cut(o, prism(A, 0.5, at=(F + 0.1, 0, 0), mat=STONE)); trims()
        g = prism(A, 0.03, at=(F - 0.12, 0, 0), mat="glass_amber"); uv_panel(g, -0.8, 0.8, 0.7, 5.2)
        ring(A, 0.14, 0.2, at=(F + 0.06, 0, 0), mat=GOLD); box((0.08, 0.07, 3.4), at=(F - 0.05, 0, 0.7), mat=WHITE)
        for z in (1.6, 2.6, 3.6): box((0.07, 1.56, 0.05), at=(F - 0.05, 0, z), mat=WHITE)
        for y in (-0.4, 0.4): ring(arch(0.78, 0.8, 0.02, z=3.75, y=y), 0.05, 0.08, at=(F - 0.05, 0, 0), mat=WHITE)
        k.export("C_WindowOut", KIT)
    if k.want("C_Rose"):
        import mathutils
        turn = mathutils.Matrix.Rotation(math.pi / 2, 4, "Y")
        for prof, m in (([(2.35, -0.2), (2.95, -0.2), (2.95, 0.12), (2.75, 0.26), (2.5, 0.2), (2.35, 0.05)], WHITE), ([(2.3, -0.05), (2.42, -0.05), (2.46, 0.24), (2.3, 0.18)], GOLD), ([(0.0, 0.0), (2.36, 0.0)], "glass_amber"), ([(0.0, 0.2), (0.45, 0.16), (0.5, 0.0)], GOLD)):
            lathe(prof, mat=m, seg=48).matrix_world = turn
        for i in range(12):
            a = 2 * math.pi * i / 12; tube([(0.06, 0.45 * math.cos(a), 0.45 * math.sin(a)), (0.06, 1.7 * math.cos(a), 1.7 * math.sin(a))], 0.055, WHITE, 6)
            b = a + math.pi / 12; c = 1.95; tube([(0.06, c * math.cos(b) + 0.36 * math.cos(q * math.pi / 6), c * math.sin(b) + 0.36 * math.sin(q * math.pi / 6)) for q in range(13)], 0.045, GOLD, 6)
        k.export("C_Rose", KIT)
    if k.want("C_Spire"):
        # (on a tower 11.5 m wide: a balustraded foot, an eight-sided lantern of tall arches, a white spire with gold ribs, a gold star: 30 m)
        box((11.9, 11.9, 0.7), mat=WHITE, bevel=0.06); box((11.7, 11.7, 0.16), at=(0, 0, 0.7), mat=GOLD)
        for a in range(4):
            c, s_ = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2); box((0.4, 10.4, 0.2), at=(5.4 * c, 5.4 * s_, 1.95), mat=WHITE, rot=(0, 0, a * math.pi / 2))
            for j in range(16): y = -4.9 + j * 0.653; lathe([(0.12, 0), (0.07, 0.2), (0.14, 0.5), (0.07, 0.95), (0.12, 1.1)], at=(5.4 * c - y * s_, 5.4 * s_ + y * c, 0.86), mat=WHITE, seg=6)
        for sx in (-1, 1):
            for sy in (-1, 1): box((1.5, 1.5, 3.4), at=(sx * 5.0, sy * 5.0, 0.86), mat=WHITE, bevel=0.05); box((1.7, 1.7, 0.16), at=(sx * 5.0, sy * 5.0, 4.26), mat=GOLD); lathe([(0.72, 4.42), (0.1, 8.6)], at=(sx * 5.0, sy * 5.0, 0), mat=WHITE, seg=8, smooth=False); finial(8.5, 1.2, 0.16, (sx * 5.0, sy * 5.0))
        R = 3.9; lathe([(R + 0.3, 0.86), (R + 0.3, 1.6), (R, 1.7), (R, 8.6), (R + 0.4, 8.75), (R + 0.5, 9.3), (R + 0.1, 9.4)], mat=STONE, seg=8, smooth=False)
        for i in range(8):
            a = 2 * math.pi * (i + 0.5) / 8; q = R * math.cos(math.pi / 8); A = arch(1.7, 5.4, 3.8, z=2.3); ring(A, 0.18, 0.24, at=(q * math.cos(a), q * math.sin(a), 0), mat=GOLD, rot_z=a)
            g = prism(A, 0.08, at=(q * math.cos(a), q * math.sin(a), 0), mat="glow_amber", rot_z=a); v = 2 * math.pi * i / 8; column((R + 0.1) * math.cos(v), (R + 0.1) * math.sin(v), 6.9, 0.28, 1.7); lathe([(0.34, 9.4), (0.05, 11.8)], at=((R + 0.1) * math.cos(v), (R + 0.1) * math.sin(v), 0), mat=WHITE, seg=6, smooth=False)
        lathe([(R - 0.1, 9.4), (2.3, 14.5), (1.1, 21.0), (0.16, 27.4)], mat=WHITE, seg=8, smooth=False)
        for i in range(8): v = 2 * math.pi * i / 8; tube([(r_ * math.cos(v), r_ * math.sin(v), z_) for r_, z_ in ((R - 0.08, 9.4), (2.32, 14.5), (1.12, 21.0), (0.18, 27.4))], 0.09, GOLD, 5)
        lathe([(0.0, 27.2), (0.35, 27.3), (0.42, 27.6), (0.2, 27.9), (0.12, 28.6), (0.0, 28.7)], mat=GOLD, seg=12); star(29.6, 1.15); k.export("C_Spire", KIT)
    if k.want("C_Porch"):
        # (before the great door, its back on the front wall at x 0, 15 m wide, 5.4 m out: a way 5 m wide through its middle at the street's height;
        #  a flight of five broad steps up to a terrace each side; six columns, a gable with a gold star, drapes)
        for sy in (-1, 1):
            for i in range(5): box((4.6 - i * 0.42, 5.0 - i * 0.36, 0.75), at=((4.6 - i * 0.42) / 2, sy * (2.5 + (5.0 - i * 0.36) / 2), -0.6 + i * 0.15 - 0.0), mat="marble_floor" if i == 4 else WHITE)
            # (a gap she walks through, 1.8 m, between the inner column and the outer pair)
            for y in (3.0, 5.7, 6.55): column(2.45, sy * y, 6.6 if y < 6 else 6.6, 0.36, 0.75)
            box((0.9, 0.9, 0.3), at=(3.7, sy * 2.0, 0.0), mat=WHITE, bevel=0.03) if False else None
        box((3.3, 14.2, 0.55), at=(1.6, 0, 7.35), mat=WHITE, bevel=0.04); f = box((0.04, 14.1, 0.4), at=(3.27, 0, 7.42), mat="gold_frieze"); uv_strip(f, "gold_frieze", 7.42, 7.82); box((3.6, 14.5, 0.2), at=(1.75, 0, 7.9), mat=WHITE); box((3.66, 14.56, 0.08), at=(1.78, 0, 8.1), mat=GOLD)
        prism([(-7.1, 8.18), (7.1, 8.18), (0, 11.9)], 3.2, at=(1.6, 0, 0), mat=STONE); ring([(-7.2, 8.18), (0, 11.95), (7.2, 8.18)], 0.32, 3.7, at=(1.75, 0, 0), mat=WHITE); ring([(-7.0, 8.2), (0, 11.62), (7.0, 8.2)], 0.12, 0.16, at=(3.24, 0, 0), mat=GOLD)
        import mathutils
        lathe([(0.0, 0.1), (0.85, 0.08), (0.95, 0.0), (0.95, -0.2)], mat=GOLD, seg=32).matrix_world = mathutils.Matrix.Translation((3.25, 0, 9.6)) @ mathutils.Matrix.Rotation(math.pi / 2, 4, "Y")
        finial(12.0, 1.8, 0.2, (1.75, 0))
        # (their feet 3.4 m over the street: she climbs the steps under them; at 2.15 m they stopped her)
        for y in (-4.35, 4.35): card(1.5, 3.95, at=(3.32, y, 7.35), mat="cloth_white", bow=0.3, seg=10, uv=(0, 0, 1.0, 2.6))
        for y in (-6.12, 6.12): card(0.9, 3.2, at=(3.32, y, 7.35), mat="banner_crimson", bow=0.08)
        k.export("C_Porch", KIT, way=5.0)
    if k.want("C_Front"):
        # (the nave's front over its walls: 33 m wide, a gable 9 m high between two shoulders, its face at x 0.25 over the outer stone, gilded, a blind
        #  arcade under the slopes (the rose window goes between them, 4.3 m up), crockets up the edges, a star; its back is seen from the roof)
        G = [(-16.5, 0.0), (16.5, 0.0), (16.5, 2.2), (13.4, 2.2), (0.0, 9.4), (-13.4, 2.2), (-16.5, 2.2)]
        prism(G, 0.9, at=(F - 0.45, 0, 0), mat=STONE); E = [(-16.7, 2.2), (-13.4, 2.2), (0.0, 9.4), (13.4, 2.2), (16.7, 2.2)]
        ring(E, 0.42, 1.3, at=(F - 0.42, 0, 0), mat=WHITE); ring([(a, b - 0.34) for a, b in E], 0.12, 0.16, at=(F + 0.06, 0, 0), mat=GOLD)
        f = box((0.06, 32.6, 0.7), at=(F + 0.03, 0, 0.25), mat="gold_frieze"); uv_strip(f, "gold_frieze", 0.25, 0.95); box((0.3, 33.0, 0.16), at=(F + 0.1, 0, 0.98), mat=WHITE)
        for i in range(-7, 8):
            if abs(i) < 3: continue
            y = i * 1.62; top = 9.4 - 7.2 * abs(y) / 13.4 - 0.95; h = min(top - 1.35, 4.4)
            if h > 1.0: A = arch(0.95, h, h - 0.75, z=1.3, y=y); ring(A, 0.12, 0.14, at=(F + 0.05, 0, 0), mat=GOLD); prism(A, 0.04, at=(F, 0, 0), mat=WHITE)
        for sy in (-1, 1):
            for i in range(1, 7): t_ = i / 7; finial(2.3 + 7.2 * t_, 0.9, 0.13, (F - 0.4, sy * 13.4 * (1 - t_)))
            box((1.5, 1.5, 3.2), at=(F - 0.45, sy * 15.6, 0), mat=WHITE, bevel=0.05); box((1.7, 1.7, 0.16), at=(F - 0.45, sy * 15.6, 3.2), mat=GOLD); lathe([(0.7, 3.36), (0.1, 6.6)], at=(F - 0.45, sy * 15.6, 0), mat=WHITE, seg=8, smooth=False); finial(6.5, 1.1, 0.15, (F - 0.45, sy * 15.6))
        lathe([(0.5, 9.5), (0.3, 9.9), (0.16, 10.9), (0.0, 11.0)], at=(F - 0.42, 0, 0), mat=GOLD, seg=12); star(11.7, 1.0); k.export("C_Front", KIT, wide=33.0)
    if k.want("C_Drape"):
        for y, h, b in ((-0.85, 9.0, 0.4), (-0.1, 11.0, 0.6), (0.75, 8.0, 0.35)): card(1.15, h, at=(0.25 + b * 0.3, y, 0), mat="cloth_white", bow=b, seg=12, uv=(0, 0, 0.8, h / 1.5))
        box((0.5, 3.0, 0.14), at=(0.0, 0, -0.04), mat=GOLD, bevel=0.03); k.export("C_Drape", KIT)


k.reset(); temple_walls(); home_walls(); dressing(); sets(); cathedral()