"""The holy village (village32.py holy): after Vel Morrath: white marble with gold trim, columns, arches, balustraded roofs, crimson domes with gold
ribs, low gables, a temple with a gold dome. Front +X, metres; see village32_kit.py."""
import math, random
from mathutils import Matrix, Vector
import village32_kit as v
import village32_paving
from village32_kit import H, House, area2, beam, borrow, finish, gable, glass, hip, k, on, opening, plate, put, shell, slab, wall
from holy31 import column, finial, star
from kit31 import arch, box, card, lathe, prism, ring, tube, uv_strip

KIND = "Holy"; FL = 0.24; DW, DH = 1.40, 2.75; TAU = 2 * math.pi
GOLD, WHITE, STONE, RED, FLOOR, CLOTH, AMBER = "gold_leaf", "marble_smooth", "marble_block", "dome_crimson", "marble_floor", "cloth_white", "glow_amber"
WARM = (1.0, 0.80, 0.55); PX = [(1, 0), (0, 1), (-1, 0), (0, -1)]


class S:
    """the holy village's way with a window and a doorway: white and gold frames, amber leaded glass, a white sill"""
    leaf = "Door"

    @staticmethod
    def win(z, w, h, kind, t):
        glass(z, w, h, kind, -t * 0.5, "glass_amber")
        if kind == "circle":
            for x, m, a, b in ((-0.02, WHITE, 0.0, 0.16), (0.03, GOLD, 0.05, 0.10), (-t - 0.04, WHITE, 0.0, 0.10)): r = w / 2; M_ = Matrix.Translation((x, 0, z + r)) @ Matrix.Rotation(math.pi / 2, 4, "Y"); o = lathe([(r + a, 0), (r + b, 0), (r + b, 0.09), (r + a, 0.09), (r + a, 0)], mat=m, seg=20); o.matrix_world = M_
            return
        o = opening(0, z, w, h, kind); ring(o, 0.13, 0.13, at=(0.04, 0, 0), mat=WHITE); ring([(a * (1 + 0.12 / w), b if b < z + 0.01 else b + 0.055) for a, b in o], 0.045, 0.17, at=(0.05, 0, 0), mat=GOLD); ring(o, 0.08, 0.07, at=(-t - 0.01, 0, 0), mat=WHITE)
        box((0.28, w + 0.46, 0.11), at=(0.07, 0, z - 0.11), mat=WHITE, bevel=0.02); box((0.20, w + 0.30, 0.07), at=(0.05, 0, z - 0.18), mat=GOLD); box((0.18, w + 0.24, 0.07), at=(-t - 0.05, 0, z - 0.07), mat=WHITE)

    @staticmethod
    def door(z, w, h, kind, t):
        o = opening(0, z, w, h, kind); ring(o, 0.20, 0.15, at=(0.04, 0, 0), mat=WHITE); ring([(a * (1 + 0.20 / w), b if b < z + 0.01 else b + 0.10) for a, b in o], 0.06, 0.20, at=(0.05, 0, 0), mat=GOLD); ring(o, 0.12, 0.08, at=(-t - 0.01, 0, 0), mat=WHITE); box((0.24, 0.26, 0.34), at=(0.08, 0, z + h - 0.02), mat=GOLD, bevel=0.03)


def round_(x0, x1, y0, y1, z, h, out, m, gap=None):
    """a moulding round the four walls; gap: (y, w) left open in the front"""
    Y = [(y0 - out, y1 + out)] if gap is None else [(y0 - out, gap[0] - gap[1] / 2), (gap[0] + gap[1] / 2, y1 + out)]
    for a, b in Y: box((out + 0.03, b - a, h), at=(x1 + out / 2 - 0.015, (a + b) / 2, z), mat=m)
    box((out + 0.03, y1 - y0 + 2 * out, h), at=(x0 - out / 2 + 0.015, (y0 + y1) / 2, z), mat=m)
    for y, s in ((y0, -1), (y1, 1)): box((x1 - x0, out + 0.03, h), at=((x0 + x1) / 2, y + s * (out / 2 - 0.015), z), mat=m)


def base(x0, x1, y0, y1, gap): round_(x0, x1, y0, y1, v.DEEP, 1.30, 0.12, WHITE, gap); round_(x0, x1, y0, y1, 0.30, 0.10, 0.08, WHITE, gap); round_(x0, x1, y0, y1, 0.40, 0.04, 0.05, GOLD, gap)


def cornice(x0, x1, y0, y1, z): round_(x0, x1, y0, y1, z - 0.10, 0.06, 0.08, GOLD); round_(x0, x1, y0, y1, z, 0.16, 0.16, WHITE); round_(x0, x1, y0, y1, z + 0.16, 0.10, 0.28, WHITE); round_(x0, x1, y0, y1, z + 0.26, 0.05, 0.30, GOLD)


def quoins(x0, x1, y0, y1, z0, z1, w=0.42):
    """a pilaster's two faces at each corner, a gold capital"""
    for sx, x in ((-1, x0), (1, x1)):
        for sy, y in ((-1, y0), (1, y1)):
            c = (x - sx * (w / 2 - 0.07), y - sy * (w / 2 - 0.07)); box((w, w, z1 - z0), at=(*c, z0), mat=WHITE); box((w + 0.10, w + 0.10, 0.16), at=(*c, z0), mat=WHITE, bevel=0.02); box((w + 0.10, w + 0.10, 0.18), at=(*c, z1 - 0.30), mat=GOLD, bevel=0.04)


def flat(hs, x0, x1, y0, y1, z, hole=None, t=0.24):
    """a flat roof that is the room's ceiling too"""
    slab(x0 + 0.02, x1 - 0.02, y0 + 0.02, y1 - 0.02, z + t, t, FLOOR, WHITE, WHITE, [hole] if hole else []); hs.cbox("roof", ((x0 + x1) / 2, (y0 + y1) / 2, z + t / 2), (x1 - x0, y1 - y0, t))


def balusters(p, q, z, h=0.62, step=0.42, r=0.075):
    """turned balusters in a row, one mesh"""
    p, q = Vector((*p, z)), Vector((*q, z)); n = max(1, round((q - p).length / step)); P = [(0.8, 0), (0.5, 0.22), (1.05, 0.5), (0.5, 0.85), (0.8, 1.0)]; V, F, U = [], [], []; g = 6
    for i in range(n):
        c = p + (q - p) * ((i + 0.5) / n); b = len(V)
        for a, e in P: V += [c + Vector((a * r * math.cos(TAU * j / g), a * r * math.sin(TAU * j / g), e * h)) for j in range(g)]
        for m in range(len(P) - 1):
            for j in range(g): F.append((b + m * g + j, b + m * g + (j + 1) % g, b + (m + 1) * g + (j + 1) % g, b + (m + 1) * g + j)); U.append([(j / 18, P[m][1] / 5), ((j + 1) / 18, P[m][1] / 5), ((j + 1) / 18, P[m + 1][1] / 5), (j / 18, P[m + 1][1] / 5)])
    return v.raw("balusters", V, F, U, [0] * len(F), [WHITE], True)


def balustrade(x0, x1, y0, y1, z, sides="fblr", h=0.62, posts=True):
    """round a flat roof's edge, its middle 14 cm in from the walls' faces"""
    d = 0.14; X0, X1, Y0, Y1 = x0 + d, x1 - d, y0 + d, y1 - d; L = {"f": ((X1, Y0), (X1, Y1)), "b": ((X0, Y0), (X0, Y1)), "l": ((X0, Y0), (X1, Y0)), "r": ((X0, Y1), (X1, Y1))}
    for s in sides:
        (a, b), (c, e) = L[s]; m = ((a + c) / 2, (b + e) / 2); w = (0.26, abs(e - b) + 0.26) if a == c else (abs(c - a) + 0.26, 0.26); box((*w, 0.12), at=(*m, z), mat=WHITE); box((*w, 0.10), at=(*m, z + 0.12 + h), mat=WHITE, bevel=0.02); balusters((a, b), (c, e), z + 0.12, h)
    if posts:
        for x in (X0, X1):
            for y in (Y0, Y1): box((0.36, 0.36, h + 0.34), at=(x, y, z), mat=WHITE, bevel=0.02); box((0.42, 0.42, 0.06), at=(x, y, z + h + 0.34), mat=GOLD); lathe([(0, 0), (0.10, 0.02), (0.17, 0.16), (0.10, 0.30), (0.03, 0.42), (0, 0.44)], at=(x, y, z + h + 0.38), mat=GOLD, seg=10)


def dome(r, z, h=None, ribs=12, at=(0, 0), seg=32, mat=RED, rib=GOLD, fin=None, inner=None):
    """a ribbed dome on z, its foot in a gold ring; inner: the material of its inside, seen from a room under it"""
    h = h or r * 1.0; L = [(max(0.02, r * math.cos(a) ** 0.82 * (1 + 0.045 * math.sin(a * 2.4))), z + h * math.sin(a)) for a in [math.pi / 2 * i / 9 for i in range(10)]]; lathe(L, at=(*at, 0), mat=mat, seg=seg)
    for j in range(ribs): a = TAU * j / ribs; c, s = math.cos(a), math.sin(a); tube([(at[0] + (q + 0.015 * r) * c, at[1] + (q + 0.015 * r) * s, zz) for q, zz in L[:-1]], max(0.028, r * 0.02), rib, seg=5, caps=False)
    lathe([(r * 0.98, z - 0.03), (r * 1.08, z - 0.03), (r * 1.10, z + r * 0.05), (r * 1.03, z + r * 0.09), (r * 0.98, z + r * 0.09)], at=(*at, 0), mat=GOLD, seg=seg)
    if inner: o = lathe([(max(0.01, a - 0.08), b - 0.06) for a, b in L], at=(*at, 0), mat=inner, seg=seg); o.data.flip_normals()
    f = fin or max(0.7, r * 0.6); finial(z + h - 0.04, f, max(0.08, f * 0.12), at); return z + h + f


def drum(r, z, h, at=(0, 0), n=8, seg=32, open_=False, col=True, win=(0.5, 0.8)):
    """a dome's drum: a white shaft, gold arches with lit glass, small columns between; open_: a tube seen from inside too"""
    lathe([(r + 0.20, z), (r + 0.20, z + 0.14), (r, z + 0.20), (r, z + h - 0.12), (r + 0.16, z + h - 0.06), (r + 0.16, z + h), (r - 0.1, z + h)], at=(*at, 0), mat=WHITE, seg=seg)
    if open_: o = lathe([(r - 0.12, z - 0.26), (r - 0.12, z + h + 0.02)], at=(*at, 0), mat=WHITE, seg=seg); o.data.flip_normals()
    for i in range(n):
        a = TAU * i / n; w, hh = win
        if hh: put(lambda: (glass(z + 0.26, w, hh, "round", 0.0, "glass_amber", 0.05, 0.0), ring(opening(0, z + 0.26, w, hh, "round"), 0.06, 0.10, at=(0.01, 0, 0), mat=GOLD)), (at[0] + r * math.cos(a), at[1] + r * math.sin(a), 0), a)
        if open_ and hh: put(lambda: (glass(z + 0.26, w, hh, "round", 0.0, "glass_amber", 0.05, 0.0), ring(opening(0, z + 0.26, w, hh, "round"), 0.05, 0.07, mat=GOLD)), (at[0] + (r - 0.13) * math.cos(a), at[1] + (r - 0.13) * math.sin(a), 0), a + math.pi)
        if col: b = a + math.pi / n; column(at[0] + (r + 0.08) * math.cos(b), at[1] + (r + 0.08) * math.sin(b), h - 0.24, 0.07, z + 0.18)


def oculus(r, at=(0, 0), n=32): return [(at[0] + r * math.cos(TAU * i / n), at[1] + r * math.sin(TAU * i / n)) for i in range(n)]


def beams(x0, x1, y0, y1, z, n, m=WHITE, gap=None):
    """white beams with a gold bead under a ceiling, across Y"""
    for i in range(n):
        x = x0 + (x1 - x0) * (i + 0.5) / n
        if gap and gap[0] < x < gap[1]: continue
        beam((x, y0 + 0.1, z - 0.11), (x, y1 - 0.1, z - 0.11), 0.22, 0.24, m); beam((x, y0 + 0.1, z - 0.24), (x, y1 - 0.1, z - 0.24), 0.08, 0.04, GOLD)
    for y, s in ((y0, 1), (y1, -1)): box((x1 - x0, 0.10, 0.14), at=((x0 + x1) / 2, y + s * 0.05, z - 0.14), mat=GOLD)


def wall_lamp(hs, x, y, z=2.3, cd=22, r=0.13):
    """a gold bracket with a round amber lamp"""
    lathe([(0, -0.16), (0.09, -0.10), (0.11, 0.0), (0.09, 0.10), (0, 0.16)], at=(x, y, z), mat=GOLD, seg=8); tube([(x, y, z), (x + 0.18, y, z - 0.10), (x + 0.32, y, z - 0.02), (x + 0.33, y, z + 0.12)], 0.022, GOLD, 6); lathe([(0, 0.10), (0.10, 0.12), (0.12, 0.16), (0.07, 0.18), (0, 0.18)], at=(x + 0.33, y, z), mat=GOLD, seg=10)
    lathe([(0, 0.17), (r * 0.7, 0.20), (r, 0.30), (r * 0.7, 0.41), (0, 0.45)], at=(x + 0.33, y, z), mat=AMBER, seg=12); lathe([(0.05, 0.43), (0.06, 0.46), (0, 0.56)], at=(x + 0.33, y, z), mat=GOLD, seg=8); hs.light("outside", (x + 0.33, y, z + 0.30), cd, WARM, 700)


def frieze(x, y0, y1, z, h=0.34): f = box((0.04, y1 - y0, h), at=(x + 0.02, (y0 + y1) / 2, z), mat="gold_frieze"); uv_strip(f, "gold_frieze", z, z + h)


def pediment(x, y, w, z, rise, d, sun=True):
    """a low gable with gold edges over a front, d m deep behind x, a gold sun in it"""
    prism([(-w / 2, z), (w / 2, z), (0, z + rise)], d, at=(x - d / 2, y, 0), mat=STONE); E = [(-w / 2 - 0.12, z), (0, z + rise + 0.02), (w / 2 + 0.12, z)]; ring(E, 0.16, d + 0.22, at=(x - d / 2, y, 0), mat=WHITE); ring([(a * 0.97, b - 0.03) for a, b in E], 0.05, d + 0.30, at=(x - d / 2, y, 0), mat=GOLD)
    if sun:
        r = min(0.42, rise * 0.30); c = z + rise * 0.42; P = []
        for i in range(24): a = TAU * i / 24; q = r * (1.0 if i % 2 == 0 else 0.62); P.append((y + q * math.sin(a), c + q * math.cos(a)))
        prism(P, 0.07, at=(x + 0.02, 0, 0), mat=GOLD); lathe([(0.0, 0.10), (r * 0.40, 0.08), (r * 0.52, 0.0)], mat=GOLD, seg=16).matrix_world = Matrix.Translation((x + 0.05, y, c)) @ Matrix.Rotation(math.pi / 2, 4, "Y")


def planter(x, y, s=1.0):
    lathe([(0.20 * s, 0), (0.24 * s, 0.05 * s), (0.12 * s, 0.14 * s), (0.30 * s, 0.42 * s), (0.36 * s, 0.56 * s), (0.30 * s, 0.56 * s), (0.27 * s, 0.50 * s), (0, 0.50 * s)], at=(x, y, 0), mat=WHITE, seg=14); lathe([(0.33 * s, 0.50 * s), (0.38 * s, 0.53 * s), (0.38 * s, 0.57 * s), (0.31 * s, 0.57 * s)], at=(x, y, 0), mat=GOLD, seg=14); lathe([(0, 0.45 * s), (0.26 * s, 0.52 * s), (0.30 * s, 0.70 * s), (0.16 * s, 0.95 * s), (0, 1.02 * s)], at=(x, y, 0), mat="verdigris", seg=9, smooth=False)


def door_leaf(name, w, h, arch_=True, two=False, side=1):
    """a leaf of crimson panels in gold on white, its hinge at the pivot, running along +Y (side -1: along -Y)"""
    W = w - 0.02; L = 2 * W if two else W; c = 0.0
    if arch_: A = opening(W / 2 + 0.01, 0.01, W, h - 0.03, "round")
    else: A = opening(W / 2 + 0.01, 0.01, W, h - 0.03, "square")
    q = lambda P: [(side * a, b) for a, b in P]; prism(q(A), 0.07, at=(-0.045, 0, 0), mat=WHITE)
    m = (W / 2 + 0.01, h * 0.45); I = [(m[0] + (a - m[0]) * (1 - 0.13 / (W / 2) * 0.95), m[1] + (b - m[1]) * (1 - 0.13 / m[1] * 0.95)) for a, b in A]
    for s in (-1, 1):
        x = -0.045 + s * 0.036; prism(q(I), 0.012, at=(x, 0, 0), mat=RED); ring(I if side > 0 else [(-a, b) for a, b in reversed(I)], 0.05, 0.03, at=(x, 0, 0), mat=GOLD); box((0.035, W * 0.78, 0.09), at=(x, side * m[0], h * 0.36), mat=GOLD); box((0.035, W * 0.78, 0.05), at=(x, side * m[0], h * 0.09), mat=GOLD)
        P = []
        for i in range(16): a = TAU * i / 16; r = min(0.30, W * 0.26) * (1 if i % 2 == 0 else 0.45); P.append((side * m[0] + r * math.sin(a), h * 0.58 + r * math.cos(a)))
        prism(P, 0.03, at=(x + s * 0.004, 0, 0), mat=GOLD); lathe([(0, 0), (0.05, 0), (0.05, 0.012), (0.018, 0.03), (0.035, 0.06), (0, 0.075)], mat=GOLD, seg=10).matrix_world = Matrix.Translation((-0.045 + s * 0.035, side * (W - 0.09), 1.08)) @ Matrix.Rotation(s * math.pi / 2, 4, "Y")
    for z in (0.4, h * 0.62): lathe([(0, -0.08), (0.02, -0.08), (0.02, 0.08), (0, 0.08)], at=(-0.02, side * 0.012, z), mat=GOLD, seg=6)
    v.LEAF[name] = finish(KIND, name, None, 3000, leaf={"width": round(-side * w * 100), "height": round(h * 100), "hinge": "at the pivot; its outer face looks +X; open is yaw %+d" % (90 * side)})


def doors(): door_leaf("Door", DW, DH)
def temple_doors(): door_leaf("TempleDoorL", 1.10, 3.40, False); door_leaf("TempleDoorR", 1.10, 3.40, False, False, -1)


# ------------------------------------------------------------------------------------------------ the houses
def portico(hs, x1, y, w, d, h, rise, cols=2, steps=2):
    """columns before a doorway under a small pediment, on a platform at the floor's height with steps before it"""
    hs.steps(x1, y, w + 0.5, d + 0.15, steps, WHITE, 0.36, GOLD); Y = [y - w / 2 + 0.05, y + w / 2 - 0.05] if cols == 2 else [y - w / 2 + 0.05, y - w / 2 + 0.75, y + w / 2 - 0.75, y + w / 2 - 0.05]
    for a in Y: column(x1 + d - 0.22, a, h - hs.floor, 0.15, hs.floor); hs.cbox("column", (x1 + d - 0.22, a, h / 2), (0.36, 0.36, h))
    box((d + 0.1, w + 0.44, 0.34), at=(x1 + d / 2 - 0.05, y, h), mat=WHITE, bevel=0.02); frieze(x1 + d - 0.0, y - w / 2 - 0.2, y + w / 2 + 0.2, h + 0.04, 0.26); box((d + 0.2, w + 0.6, 0.08), at=(x1 + d / 2, y, h + 0.34), mat=GOLD); pediment(x1 + d + 0.02, y, w + 0.5, h + 0.42, rise, d + 0.05); finial(h + 0.42 + rise + 0.12, 0.7, 0.09, (x1 + d - 0.12, y))


def house1():
    """a small shrine-house: a low crimson gable with a pillared porch"""
    hs = House(FL); x0, x1, y0, y1 = -4.2, 2.6, -3.3, 3.3; ze, zr = 3.55, 5.15; L = [(y0, ze + 0.05), (0, zr + 0.05), (y1, ze + 0.05)]
    shell(hs, S, x0, x1, y0, y1, {"front": L, "back": L, "all": ze + 0.05}, (0, DW, DH, "round"), {"front": [(s * 2.25, 1.0, 0.95, 1.95, "round") for s in (-1, 1)], "left": [(x, 1.0, 0.95, 1.95, "round") for x in (-2.6, 0.7)], "right": [(x, 1.0, 0.95, 1.95, "round") for x in (-2.6, 0.7)], "back": [(0, 3.4, 0.9, 0.9, "circle")]}, 0.4, STONE, WHITE, WHITE, FLOOR)
    gable("X", y0, y1, x0, x1, ze, zr, 0.45, 0.30, 0.14, RED, WHITE, GOLD); hs.roof_box("X", y0 - 0.45, 0, x0 - 0.3, x1 + 0.3, ze - 0.22, zr); hs.roof_box("X", 0, y1 + 0.45, x0 - 0.3, x1 + 0.3, zr, ze - 0.22)
    for x in (x0 - 0.30, x1 + 0.30): ring([(y0 - 0.5, ze - 0.22), (0, zr + 0.04), (y1 + 0.5, ze - 0.22)], 0.24, 0.16, at=(x, 0, 0), mat=WHITE); ring([(y0 - 0.5, ze + 0.02), (0, zr + 0.28), (y1 + 0.5, ze + 0.02)], 0.05, 0.20, at=(x, 0, 0), mat=GOLD)
    beam((x0 - 0.35, 0, zr + 0.18), (x1 + 0.35, 0, zr + 0.18), 0.26, 0.12, GOLD); finial(zr + 0.24, 0.9, 0.11, (x0 - 0.28, 0)); base(x0, x1, y0, y1, (0, DW + 0.5)); quoins(x0, x1, y0, y1, 0.0, ze - 0.12); round_(x0, x1, y0, y1, ze - 0.22, 0.13, 0.10, WHITE); beams(x0 + 0.4, x1 - 0.4, y0 + 0.3, y1 - 0.3, 3.62, 3)
    portico(hs, x1, 0, 2.5, 1.45, 3.05, 0.95); hs.light("inside", (-0.8, 0, 2.9), 20, WARM, 900); wall_lamp(hs, x1, -1.38, 2.2); wall_lamp(hs, x1, 1.38, 2.2); finish(KIND, "House1", hs, 25000)


def house2():
    """a flat-roofed house with a balustrade and a crimson dome over its room: the room looks up into it"""
    hs = House(FL); x0, x1, y0, y1 = -4.2, 3.4, -3.8, 3.8; zc = 3.7; c = (-0.4, 0)
    W = [(x, 1.0, 1.0, 2.05, "round") for x in (-2.5, 1.7)]
    shell(hs, S, x0, x1, y0, y1, {"all": zc + 0.26}, (0, DW, DH, "round"), {"front": [(s * 2.35, 1.0, 1.0, 2.05, "round") for s in (-1, 1)], "left": W, "right": W, "back": [(s * 1.6, 1.0, 1.0, 2.05, "round") for s in (-1, 1)]}, 0.4, STONE, WHITE, WHITE, FLOOR)
    flat(hs, x0, x1, y0, y1, zc, oculus(1.9, c)); cornice(x0, x1, y0, y1, zc - 0.14); balustrade(x0, x1, y0, y1, zc + 0.24); drum(2.02, zc + 0.24, 1.0, c, 8, 32, True); dome(2.06, zc + 1.24, 1.95, 12, c, 32, RED, GOLD, 1.3, "cloth_white"); lathe([(1.78, zc - 0.05), (1.92, zc - 0.07), (1.92, zc + 0.02), (1.78, zc + 0.02), (1.78, zc - 0.05)], at=(*c, 0), mat=GOLD, seg=32); hs.cbox("dome", (*c, zc + 1.6), (3.4, 3.4, 2.8))
    base(x0, x1, y0, y1, (0, DW + 0.5)); quoins(x0, x1, y0, y1, 0.0, zc - 0.16); hs.steps(x1, 0, 2.4, 0.95, 2, WHITE, 0.36, GOLD); [wall_lamp(hs, x1, s * 1.25, 2.2) for s in (-1, 1)]
    prism([(-1.05, 3.12), (1.05, 3.12), (0, 3.75)], 0.22, at=(x1 + 0.10, 0, 0), mat=WHITE); ring([(-1.12, 3.12), (0, 3.80), (1.12, 3.12)], 0.07, 0.34, at=(x1 + 0.12, 0, 0), mat=GOLD); beams(x0 + 0.4, x1 - 0.4, y0 + 0.3, y1 - 0.3, zc, 4, gap=(c[0] - 2.1, c[0] + 2.1)) ; [planter(x1 + 0.6, s * 2.35, 0.9) for s in (-1, 1)]
    hs.light("inside", (*c, 2.9), 24, WARM, 1000); finish(KIND, "House2", hs, 25000)


def house3():
    """a merchant's house: an arcade before the door, an upper storey behind its terrace, a small dome on the corner"""
    hs = House(FL); x0, x1, y0, y1 = -4.7, 2.0, -3.9, 3.9; zc = 3.55; W = [(x, 1.0, 1.0, 1.95, "round") for x in (-3.0, 0.1)]
    shell(hs, S, x0, x1, y0, y1, {"all": zc + 0.26}, (0, DW, DH, "round"), {"front": [(s * 2.5, 1.0, 1.0, 1.95, "round") for s in (-1, 1)], "left": W, "right": W, "back": [(1.6, 1.0, 1.0, 1.95, "round")]}, 0.4, STONE, WHITE, WHITE, FLOOR); flat(hs, x0, x1, y0, y1, zc); beams(x0 + 0.4, x1 - 0.4, y0 + 0.3, y1 - 0.3, zc, 4)
    # (the arcade: three round arches on columns, a terrace on it)
    X = x1 + 1.75; hs.steps(x1, 0, y1 - y0 + 0.1, 1.95, 2, FLOOR, 0.36, GOLD); w = y1 - y0; H_ = [opening(y, FL + 0.02 + (0 if y == 0 else 0), 2.0, 2.95, "round", 8) for y in (-2.45, 0, 2.45)]
    plate([(X, y0, FL), (X, y1, FL), (X, y1, zc + 0.26), (X, y0, zc + 0.26)], 0.42, STONE, STONE, WHITE, [[(X, a, b if b > FL + 0.05 else FL + 0.001) for a, b in h] for h in H_], up=(1, 0, 0), rim=WHITE)
    for y in (-2.45, 0, 2.45): ring(opening(y, FL + 0.02, 2.0, 2.95, "round", 8), 0.10, 0.12, at=(X + 0.02, 0, 0), mat=GOLD)
    for y in (-1.225, 1.225): column(X + 0.12, y, 1.92, 0.13, FL)
    for s, y in ((-1, y0), (1, y1)):
        Q = [opening((x1 + X) / 2 - 0.2, FL + 0.02, 1.0, 2.6, "round", 6)]; plate([(x1 - 0.05, y, FL), (X, y, FL), (X, y, zc + 0.26), (x1 - 0.05, y, zc + 0.26)], 0.40, STONE, STONE, WHITE, [[(a, y, b if b > FL + 0.05 else FL + 0.001) for a, b in h] for h in Q], up=(0, s, 0), rim=WHITE)
    for y in (y0 + 0.32, -1.225, 1.225, y1 - 0.32): hs.cbox("pier", (X - 0.21, y, 1.9), (0.42, 0.5, 3.4))
    slab(x1 - 0.05, X - 0.02, y0 + 0.02, y1 - 0.02, zc + 0.24, 0.24, FLOOR, WHITE, WHITE); hs.cbox("terrace", ((x1 + X) / 2, 0, zc + 0.12), (1.8, w, 0.24)); cornice(x0, X, y0, y1, zc - 0.12); balustrade(x0, X, y0, y1, zc + 0.24, "flr")
    # (the storey above, set back)
    a0, a1, b0, b1 = x0 + 0.05, 0.4, y0 + 0.05, y1 - 0.05; z2 = zc + 0.22; zt = z2 + 3.0; box((a1 - a0, b1 - b0, zt - z2), at=((a0 + a1) / 2, 0, z2), mat=STONE); cornice(a0, a1, b0, b1, zt - 0.14); balustrade(a0, a1, b0, b1, zt + 0.10); quoins(a0, a1, b0, b1, z2, zt - 0.16, 0.36); hs.cbox("upper", ((a0 + a1) / 2, 0, (z2 + zt) / 2), (a1 - a0, b1 - b0, zt - z2)); slab(a0, a1, b0, b1, zt + 0.12, 0.14, FLOOR, WHITE, WHITE)
    def lit(w_, h_, z_): glass(z_, w_, h_, "round", 0.0, "glass_amber", 0.06, 0.0); ring(opening(0, z_, w_, h_, "round"), 0.12, 0.13, at=(0.04, 0, 0), mat=WHITE); ring(opening(0, z_, w_ + 0.24, h_ + 0.12, "round"), 0.04, 0.17, at=(0.05, 0, 0), mat=GOLD); box((0.24, w_ + 0.4, 0.1), at=(0.06, 0, z_ - 0.1), mat=WHITE)
    for y in (-2.4, 0, 2.4): on("X", 1, a1, y, lambda: lit(1.0, 2.0, z2 + 0.35))
    for s, y in ((-1, b0), (1, b1)):
        for x in (-3.3, -1.0): on("Y", s, y, x, lambda: lit(0.9, 1.7, z2 + 0.6))
    for y in (-1.6, 1.6): on("X", -1, a0, y, lambda: lit(0.9, 1.7, z2 + 0.6))
    c = (a0 + 1.5, b0 + 1.6); drum(1.15, zt + 0.12, 1.0, c, 8, 24, False, True, (0.42, 0.62)); dome(1.2, zt + 1.12, 1.25, 8, c, 24, RED, GOLD, 1.1); hs.cbox("dome", (*c, zt + 1.2), (2.1, 2.1, 2.2))
    base(x0, x1, y0, y1, (0, y1 - y0 - 0.1)); quoins(x0, X, y0, y1, 0.0, zc - 0.14); [wall_lamp(hs, x1, s * 1.25, 2.2) for s in (-1, 1)]
    for y in (-1.225, 1.225): put(lambda: borrow(H, H.dressing, "Banner"), (a1 + 0.02, y, zt - 0.35), 0, 0, 0.72)
    hs.light("inside", (-1.35, 0, 2.9), 21, WARM, 950); finish(KIND, "House3", hs, 25000)


def house4():
    """a keeper's house with a slender tower: a hipped crimson roof, a white minaret with a lit gallery"""
    hs = House(FL); x0, x1, y0, y1 = -4.0, 3.2, -3.4, 3.4; zc = 3.6; W = [(x, 1.0, 1.0, 1.95, "round") for x in (-2.3, 1.4)]; dy = 0.6
    shell(hs, S, x0, x1, y0, y1, {"all": zc + 0.26}, (dy, DW, DH, "round"), {"front": [(-1.75, 1.0, 1.35, 2.05, "round")], "left": [(1.4, 1.0, 1.0, 1.95, "round"), (-1.0, 1.0, 1.0, 1.95, "round")], "right": W, "back": [(1.2, 1.0, 1.0, 1.95, "round")]}, 0.4, STONE, WHITE, WHITE, FLOOR); flat(hs, x0, x1, y0, y1, zc); beams(x0 + 0.4, x1 - 0.4, y0 + 0.3, y1 - 0.3, zc, 4)
    cornice(x0, x1, y0, y1, zc - 0.12); hip(x0, x1, y0, y1, zc + 0.34, zc + 2.15, 3.0, 3.0, 0.36, 0.12, RED, WHITE, GOLD); hs.cbox("roof", ((x0 + x1) / 2, 0, zc + 1.0), (4.4, 4.0, 1.7)); g = 1.81 / 3.0; u = 0.12 * math.hypot(1, g)
    for sx in (-1, 1):
        for sy in (-1, 1): cx, cy = (x1 if sx > 0 else x0), (y1 if sy > 0 else y0); beam((cx + sx * 0.36, cy + sy * 0.36, zc + 0.34 - g * 0.36 + u), (cx - sx * 3.0, cy - sy * 3.0, zc + 2.15 + u), 0.14, 0.12, GOLD)
    m = (x0 + x1) / 2; box((1.4, 1.0, 0.16), at=(m, 0, zc + 2.2), mat=WHITE); finial(zc + 2.34, 1.2, 0.14, (m, 0))
    # (the tower: its shaft stands behind the back left corner, on its own foot)
    c = (x0 + 0.2, y0 + 0.15); r = 1.02
    zb = zc + 0.20; lathe([(0, zb), (r + 0.28, zb), (r + 0.28, zb + 0.5), (r, zb + 0.7), (r * 0.94, 9.4), (r + 0.55, 10.0), (r + 0.55, 10.18), (0, 10.18)], at=(c[0] + 1.1, c[1] + 1.15, 0), mat=STONE, seg=20); C = (c[0] + 1.1, c[1] + 1.15)
    for z in (zb + 0.72, 6.9, 9.35): lathe([(r * 0.9, z), (r + 0.10, z), (r + 0.10, z + 0.12), (r * 0.9, z + 0.12)], at=(*C, 0), mat=GOLD, seg=20)
    lathe([(r + 0.50, 10.16), (r + 0.62, 10.18), (r + 0.62, 10.26), (0, 10.26)], at=(*C, 0), mat=GOLD, seg=20)
    for i in range(8):
        a = TAU * i / 8; p = [(C[0] + (r + 0.45) * math.cos(b), C[1] + (r + 0.45) * math.sin(b)) for b in (a, a + TAU / 8)]; balusters(p[0], p[1], 10.26, 0.6, 0.3, 0.06); box((0.16, 0.16, 0.8), at=(*p[0], 10.26), mat=WHITE); tube([(*p[0], 10.92), (*p[1], 10.92)], 0.055, WHITE, 6); column(C[0] + 0.78 * math.cos(a), C[1] + 0.78 * math.sin(a), 2.0, 0.085, 10.26)
        put(lambda: (glass(0, 0.36, 1.1, "round", 0, "glass_amber", 0.05, 0.0), ring(opening(0, 0, 0.36, 1.1, "round"), 0.05, 0.1, mat=GOLD)), (C[0] + (r * 0.965) * math.cos(a), C[1] + r * 0.965 * math.sin(a), 7.6 if i % 2 else 5.5), a) if i % 2 or i in (0, 6) else None
    lathe([(0, 10.3), (0.42, 10.3), (0.42, 12.2), (0, 12.2)], at=(*C, 0), mat=AMBER, seg=12); lathe([(0, 12.2), (1.0, 12.22), (1.0, 12.42), (0, 12.42)], at=(*C, 0), mat=WHITE, seg=20); dome(0.98, 12.42, 1.15, 8, C, 24, RED, GOLD, 1.4); hs.light("tower", (*C, 11.3), 60, WARM, 1200); hs.cbox("tower", (*C, 8.0), (1.9, 1.9, 8.4))
    base(x0, x1, y0, y1, (dy, DW + 0.5)); quoins(x0, x1, y0, y1, 0.0, zc - 0.14); hs.steps(x1, dy, 2.3, 0.95, 2, WHITE, 0.36, GOLD); [wall_lamp(hs, x1, dy + s * 1.2, 2.2) for s in (-1, 1)]
    hs.light("inside", (m, 0, 2.9), 21, WARM, 950); finish(KIND, "House4", hs, 25000)


def house5():
    """an elder's house: a barrel-vaulted hall of white with arched ends, side roofs with balustrades, crimson cloth at its door"""
    hs = House(FL); x0, x1, y0, y1 = -4.4, 3.2, -4.1, 4.1; zs = 3.5; q = 2.75; zc = 5.65; n = 14; A = [(-q * math.cos(math.pi * i / n), zs + (zc - zs) * math.sin(math.pi * i / n)) for i in range(n + 1)]; T = [(y0, zs + 0.26)] + [(-q - 0.38, zs + 0.26)] + [(a * 1.13, zs + 0.10 + (b - zs) * 1.13 + 0.16) for a, b in A[1:-1]] + [(q + 0.38, zs + 0.26), (y1, zs + 0.26)]
    W = [(x, 1.0, 1.0, 1.95, "round") for x in (-2.6, 1.4)]
    shell(hs, S, x0, x1, y0, y1, {"front": T, "back": T, "all": zs + 0.26}, (0, DW, DH, "round"), {"front": [(s * 2.6, 1.0, 1.0, 1.95, "round") for s in (-1, 1)] + [(0, 3.85, 1.35, 1.35, "circle")], "left": W, "right": W, "back": [(0, 3.7, 1.5, 1.5, "circle")]}, 0.4, STONE, WHITE, WHITE, FLOOR)
    v.vault("X", -q, q, x0 + 0.1, x1 - 0.1, A, 0.18, RED, WHITE, GOLD)
    for x in [x0 + 0.5 + i * 1.32 for i in range(6)]: tube([(x, a * 1.075, 0.02 + zs + (b - zs) * 1.075) for a, b in A], 0.055, GOLD, 5)
    for x in (-3.2, -1.7, -0.2, 1.3, 2.4): tube([(x, a * 0.985, b - 0.03) for a, b in A], 0.06, GOLD, 5)
    for s in (-1, 1): y = s * (q + y1) / 2; slab(x0 + 0.02, x1 - 0.02, min(s * q, s * y1), max(s * q, s * y1), zs + 0.24, 0.24, FLOOR, WHITE, WHITE); hs.cbox("roof", ((x0 + x1) / 2, y, zs + 0.12), (x1 - x0, y1 - q, 0.24)); beam((x0 + 0.3, s * q, zs - 0.10), (x1 - 0.3, s * q, zs - 0.10), 0.24, 0.24, WHITE); beam((x0 + 0.3, s * q, zs - 0.24), (x1 - 0.3, s * q, zs - 0.24), 0.10, 0.05, GOLD)
    hs.cbox("vault", ((x0 + x1) / 2, 0, 5.75), (x1 - x0, 3.4, 0.2)); cornice(x0, x1, y0, y1, zs - 0.12); balustrade(x0, x1, y0, y1, zs + 0.24, "lr")
    for x in (x0 + 0.2, x1 - 0.2): P = [(a * 1.14, zs + 0.28 + (b - zs) * 1.14) for a, b in A]; ring(P, 0.20, 0.56, at=(x, 0, 0), mat=WHITE); [ring([(a * 1.03, b + (b - zs) * 0.03) for a, b in P], 0.10, 0.07, at=(x + s * 0.27, 0, 0), mat=GOLD) for s in (-1, 1)]
    finial(6.45, 1.3, 0.15, (x1 - 0.2, 0)); finial(6.45, 1.0, 0.12, (x0 + 0.2, 0)); base(x0, x1, y0, y1, (0, DW + 0.5)); quoins(x0, x1, y0, y1, 0.0, zs - 0.14); hs.steps(x1, 0, 2.6, 0.95, 2, WHITE, 0.36, GOLD); [wall_lamp(hs, x1, s * 1.25, 2.2) for s in (-1, 1)]
    for s in (-1, 1): put(lambda: borrow(H, H.dressing, "Banner"), (x1 + 0.12, s * 1.72, 3.42), 0, 0, 0.60); planter(x1 + 0.62, s * 2.65, 0.9)
    hs.light("inside", (-0.6, 0, 2.9), 24, WARM, 1000); finish(KIND, "House5", hs, 25000)


# ------------------------------------------------------------------------------------------------ the temple
def temple():
    """14 x 22 m with its porch: six columns and a gable, a doorway of 2.2 x 3.4 m, a nave between two rows of columns, a gold dome over the altar"""
    hs = House(0.30); fl = 0.30; x0, x1, y0, y1 = -10.6, 6.6, -6.5, 6.5; t = 0.5; zc = 6.6; c = (-6.2, 0); R_ = 3.1

    class T(S):
        leaf = ["TempleDoorL", "TempleDoorR"]

        @staticmethod
        def door(z, w, h, kind, tt):
            o = opening(0, z, w, h, kind); ring(o, 0.26, 0.20, at=(0.05, 0, 0), mat=WHITE); ring([(-w / 2 - 0.2, z), (-w / 2 - 0.2, z + h + 0.2), (w / 2 + 0.2, z + h + 0.2), (w / 2 + 0.2, z)], 0.08, 0.26, at=(0.06, 0, 0), mat=GOLD); ring(o, 0.16, 0.10, at=(-tt - 0.02, 0, 0), mat=GOLD); box((0.5, w + 0.9, 0.18), at=(0.16, 0, z + h + 0.30), mat=WHITE, bevel=0.03)
    side = [(x, 1.3, 1.3, 4.3, "round") for x in (-1.6, 1.4, 4.4)] + [(-6.2, 1.3, 1.6, 4.3, "round"), (-9.2, 1.3, 1.1, 4.3, "round")]
    shell(hs, T, x0, x1, y0, y1, {"all": zc + 0.32}, (0, 2.2, 3.4, "square"), {"left": side, "right": side, "front": [(0, 4.2, 1.7, 1.7, "circle")] + [(s * 4.1, 1.3, 1.2, 4.0, "round") for s in (-1, 1)], "back": [(0, 2.9, 2.3, 2.3, "circle")] + [(s * 4.1, 1.3, 1.2, 4.0, "round") for s in (-1, 1)]}, t, STONE, WHITE, WHITE, FLOOR, room=(-7.8, x1 - t, -2.95, 2.95))
    # (the ceiling: coffers of white and gold; the dome's eye)
    slab(x0 + 0.02, x1 - 0.02, y0 + 0.02, y1 - 0.02, zc + 0.30, 0.30, FLOOR, WHITE, WHITE, [oculus(R_ - 0.15, c, 40)]); hs.cbox("roof", ((x0 + x1) / 2, 0, zc + 0.15), (x1 - x0, y1 - y0, 0.3))
    for x in (-2.6, -0.6, 1.4, 3.4, 5.4): beam((x, y0 + 0.4, zc - 0.16), (x, y1 - 0.4, zc - 0.16), 0.34, 0.34, WHITE); beam((x, y0 + 0.4, zc - 0.35), (x, y1 - 0.4, zc - 0.35), 0.14, 0.05, GOLD)
    for y in (-3.3, 3.3): beam((x0 + 0.4, y, zc - 0.17), (x1 - 0.4, y, zc - 0.17), 0.5, 0.36, WHITE); [box((x1 - x0 - 1.0, 0.03, 0.24), at=((x0 + x1) / 2, y + s * 0.26, zc - 0.32), mat=GOLD) for s in (-1, 1)]
    for x in (-9.6, -2.6, -0.6, 1.4, 3.4, 5.4):
        for y in (-3.3, 3.3): column(x, y, zc - 0.35 - fl, 0.24, fl); hs.cbox("column", (x, y, (zc + fl) / 2), (0.62, 0.62, zc - fl))
    # (the drum and the gold dome over the altar's end)
    z = zc + 0.30; drum(R_, z, 2.1, c, 12, 40, True, True, (0.72, 1.35)); lathe([(R_ + 0.18, z), (R_ + 0.75, z), (R_ + 0.75, z + 0.22), (R_ + 0.18, z + 0.30)], at=(*c, 0), mat=WHITE, seg=40); top = dome(R_ + 0.08, z + 2.1, 3.0, 16, c, 48, GOLD, WHITE, 0.6, "cloth_white"); lathe([(0.55, z + 5.0), (0.55, z + 5.2), (0.42, z + 5.25), (0.42, z + 6.0), (0.60, z + 6.05), (0.60, z + 6.2), (0.3, z + 6.5), (0, z + 6.6)], at=(*c, 0), mat=WHITE, seg=16); put(lambda: star(0, 0.75), (c[0], c[1], z + 7.75)); finial(z + 6.5, 1.0, 0.14, c); hs.cbox("dome", (*c, z + 2.4), (5.2, 5.2, 4.8))
    lathe([(R_ - 0.32, zc - 0.08), (R_ - 0.10, zc - 0.10), (R_ - 0.10, zc + 0.02), (R_ - 0.32, zc + 0.02), (R_ - 0.32, zc - 0.08)], at=(*c, 0), mat=GOLD, seg=40)
    # (the altar: three steps, a table under a gold sun, two lamps)
    for i in range(2): box((2.3 - i * 0.45, 5.0 - i * 0.7, 0.16), at=(-9.0, 0, fl + i * 0.16 - 0.01), mat=FLOOR); box((0.03, 5.0 - i * 0.7, 0.04), at=(-9.0 + (2.3 - i * 0.45) / 2, 0, fl + i * 0.16 + 0.10), mat=GOLD)
    hs.cbox("altar steps", (-9.0, 0, fl + 0.16), (2.3, 5.0, 0.32)); Z = fl + 0.31; box((0.8, 2.2, 0.95), at=(-9.1, 0, Z), mat=WHITE, bevel=0.03); box((1.0, 2.5, 0.12), at=(-9.1, 0, Z + 0.95), mat=GOLD, bevel=0.03); frieze(-8.70, -1.05, 1.05, Z + 0.32, 0.36); card(0.7, 0.9, at=(-8.56, 0, Z + 1.08), mat="banner_crimson"); hs.cbox("altar", (-9.1, 0, Z + 0.53), (1.0, 2.5, 1.07))
    for i in range(16): a = TAU * i / 16; r = 1.35 if i % 2 == 0 else 0.98; tube([(-9.9, 0.7 * math.cos(a), Z + 2.75 + 0.7 * math.sin(a)), (-9.9, r * math.cos(a), Z + 2.75 + r * math.sin(a))], 0.05, GOLD, 5)
    lathe([(0, 0.14), (0.45, 0.10), (0.72, 0.0), (0.72, -0.08), (0, -0.08)], mat=GOLD, seg=24).matrix_world = Matrix.Translation((-9.9, 0, Z + 2.75)) @ Matrix.Rotation(math.pi / 2, 4, "Y"); lathe([(0.30, 0), (0.26, 0.1), (0.07, 0.2), (0.06, 1.3), (0.14, 1.42), (0, 1.42)], at=(-9.85, 0, Z), mat=GOLD, seg=12)
    for s in (-1, 1): lathe([(0.24, 0), (0.24, 0.06), (0.05, 0.16), (0.045, 1.5), (0.20, 1.62), (0.22, 1.68), (0, 1.68)], at=(-8.2, s * 2.15, fl + 0.0), mat=GOLD, seg=10); lathe([(0, 1.66), (0.15, 1.70), (0.19, 1.86), (0.10, 2.05), (0, 2.12)], at=(-8.2, s * 2.15, fl), mat=AMBER, seg=10); hs.light("inside", (-8.2, s * 2.15, fl + 2.2), 22, WARM, 1100)
    for s in (-1, 1): [card(0.9, 2.9, at=(x, s * (y1 - t - 0.10), 5.9), mat="banner_crimson", rot_z=-s * math.pi / 2, bow=0.04) for x in (-0.1, 2.9)]
    # (outside: base, cornice, pilasters between the windows, balustrade at the back, a gabled roof over the nave)
    base(x0, x1, y0, y1, (0, 3.4)); quoins(x0, x1, y0, y1, 0.0, zc - 0.1, 0.7); cornice(x0, x1, y0, y1, zc - 0.05)
    for s in (-1, 1):
        for x in (-7.7, -3.6, -0.1, 2.9): box((0.5, 0.18, zc - 0.1), at=(x, s * (y1 + 0.07), 0), mat=WHITE); box((0.6, 0.26, 0.2), at=(x, s * (y1 + 0.09), zc - 0.45), mat=GOLD, bevel=0.03); box((0.6, 0.26, 0.4), at=(x, s * (y1 + 0.09), 0), mat=WHITE)
    Xg = -2.5; ze, zr = zc + 0.36, zc + 3.05; X2 = x1 + 3.0; gable("X", y0 + 0.3, y1 - 0.3, Xg, X2, ze, zr, 0.45, 0.0, 0.16, RED, WHITE, GOLD); L = [(y0 + 0.3, ze - 0.1), (0, zr + 0.02), (y1 - 0.3, ze - 0.1)]; hs.roof_box("X", y0, 0, Xg, X2, ze, zr); hs.roof_box("X", 0, y1, Xg, X2, zr, ze)
    prism(L, 0.4, at=(Xg + 0.25, 0, 0), mat=STONE); beam((Xg, 0, zr + 0.22), (X2, 0, zr + 0.22), 0.3, 0.12, GOLD); balustrade(x0, Xg - 0.1, y0, y1, zc + 0.30, "blr", 0.7)
    for i in range(5): finial(zr + 0.24, 0.6, 0.08, (Xg + 0.8 + i * 2.0, 0))
    # (the porch: a platform with three steps, six columns, the gable)
    d = 3.0; hs.steps(x1, 0, 13.6, d + 0.25, 3, WHITE, 0.36, GOLD); X = x1 + d - 0.5
    for y in (-5.7, -3.5, -1.75, 1.75, 3.5, 5.7): column(X, y, zc - 0.32 - fl, 0.33, fl); hs.cbox("column", (X, y, (zc + fl) / 2), (0.8, 0.8, zc - fl))
    for s in (-1, 1): column(x1 + 0.10, s * 5.7, zc - 0.32 - fl, 0.33, fl)
    box((d + 0.2, 13.0, 0.62), at=(x1 + d / 2 - 0.05, 0, zc - 0.32), mat=WHITE, bevel=0.03); frieze(x1 + d + 0.05, -6.45, 6.45, zc - 0.22, 0.42); [box((d - 0.1, 0.03, 0.3), at=(x1 + d / 2, s * 6.51, zc - 0.16), mat=GOLD) for s in (-1, 1)]; hs.cbox("porch", (x1 + d / 2, 0, zc), (d, 13.0, 0.62)); box((d + 0.4, 13.5, 0.12), at=(x1 + d / 2, 0, zc + 0.30), mat=GOLD)
    prism([(-6.4, zc + 0.42), (6.4, zc + 0.42), (0, zr + 0.06)], 0.5, at=(X2 - 0.35, 0, 0), mat=STONE); E = [(-6.95, zc + 0.36), (0, zr + 0.22), (6.95, zc + 0.36)]; ring(E, 0.30, 0.7, at=(X2 - 0.20, 0, 0), mat=WHITE); [ring([(a, b + 0.24) for a, b in E], 0.10, 0.10, at=(x, 0, 0), mat=GOLD) for x in (X2 + 0.14, X2 - 0.54)]
    P = [((0.95 if i % 2 == 0 else 0.6) * math.sin(TAU * i / 24), zc + 1.62 + (0.95 if i % 2 == 0 else 0.6) * math.cos(TAU * i / 24)) for i in range(24)]; prism(P, 0.10, at=(X2 - 0.07, 0, 0), mat=GOLD); lathe([(0, 0.2), (0.35, 0.15), (0.5, 0.0)], mat=GOLD, seg=24).matrix_world = Matrix.Translation((X2 - 0.02, 0, zc + 1.62)) @ Matrix.Rotation(math.pi / 2, 4, "Y"); put(lambda: star(0, 0.55), (X2 - 0.2, 0, zr + 1.45)); lathe([(0.2, zr + 0.4), (0.08, zr + 0.7), (0.05, zr + 1.3)], at=(X2 - 0.2, 0, 0), mat=GOLD, seg=8)
    for s in (-1, 1): card(1.25, 4.2, at=(X + 0.42, s * 4.6, zc - 0.36), mat="banner_crimson", bow=0.06); wall_lamp(hs, x1, s * 1.75, 2.7, 45, 0.17)
    for sx, sy in ((-1, -1), (-1, 1)): p = (x0 + 0.75, sy * (y1 - 0.75)); box((1.5, 1.5, 1.5), at=(*p, zc + 0.30), mat=STONE); box((1.7, 1.7, 0.12), at=(*p, zc + 1.8), mat=GOLD); dome(0.75, zc + 1.92, 0.9, 8, p, 20, GOLD, WHITE, 0.8)
    hs.light("inside", (2.4, 0, 4.6), 60, WARM, 1500); hs.light("inside", (-5.6, 0, 5.6), 50, WARM, 1400)
    finish(KIND, "Temple", hs, 60000, pews={"between": [v.ue((-6.4, 2.9, fl)), v.ue((5.2, -2.9, fl))], "aisle": 180, "altar": v.ue((-9.1, 0, Z + 1.07))})


def towers():
    borrow(H, H.sets, "BellTower"); box((5.2, 5.2, 1.25), at=(0, 0, v.DEEP), mat=WHITE); box((5.02, 5.02, 0.06), at=(0, 0, 0.25), mat=GOLD); hs = House(0); hs.cbox("tower", (0, 0, 8.0), (5.0, 5.0, 18.0)); hs.cbox("belfry", (0, 0, 20.5), (3.6, 3.6, 7.0)); hs.light("belfry", (0, 0, 18.2), 90, WARM, 1500); finish(KIND, "BellTower", hs, 60000)
    borrow(H, H.sets, "Rotunda"); lathe([(3.0, 0.05), (3.0, v.DEEP), (0, v.DEEP)][::-1], mat=WHITE, seg=32); hs = House(0.32); hs.cbox("floor", (0, 0, -0.34), (5.4, 5.4, 1.32)); hs.cbox("roof", (0, 0, 5.2), (4.6, 4.6, 3.0)); hs.light("lamp", (0, 0, 2.2), 45, WARM, 1000); finish(KIND, "Rotunda", hs, 12000)


# ------------------------------------------------------------------------------------------------ the square and the lanes
def fountain():
    """three bowls of marble in an eight-sided basin, a gold sun turning at its top (its own piece)"""
    hs = House(0); lathe([(2.7, v.DEEP), (3.2, v.DEEP), (3.2, 0.10), (3.05, 0.14), (3.05, 0.55), (2.7, 0.55), (2.7, v.DEEP)], mat=WHITE, seg=16, smooth=False); lathe([(2.62, 0.55), (3.18, 0.55), (3.18, 0.66), (2.62, 0.66), (2.62, 0.55)], mat=WHITE, seg=16, smooth=False); lathe([(3.04, 0.42), (3.09, 0.42), (3.09, 0.50), (3.04, 0.50)], mat=GOLD, seg=16, smooth=False); lathe([(0, 0.2), (2.75, 0.2), (2.75, 0.42), (0, 0.42)], mat="water", seg=16, smooth=False)
    lathe([(0, 0.1), (0.62, 0.1), (0.62, 0.55), (0.42, 0.66), (0.26, 1.2), (0.40, 1.36), (1.40, 1.72), (1.46, 1.84), (1.30, 1.84), (0.9, 1.72), (0, 1.70)], mat=WHITE, seg=24); lathe([(0, 1.74), (1.24, 1.74), (1.24, 1.78), (0, 1.78)], mat="water", seg=24); lathe([(0, 1.7), (0.30, 1.72), (0.18, 2.3), (0.26, 2.42), (0.82, 2.66), (0.86, 2.76), (0.74, 2.76), (0, 2.68)], mat=WHITE, seg=20); lathe([(0, 2.68), (0.70, 2.68), (0.70, 2.71), (0, 2.71)], mat="water", seg=20)
    for r, z in ((1.44, 1.80), (0.85, 2.72), (0.63, 0.5)): lathe([(r, z - 0.03), (r + 0.03, z - 0.03), (r + 0.03, z + 0.03), (r, z + 0.03)], mat=GOLD, seg=24)
    for i in range(8): a = TAU * i / 8; c, s = math.cos(a), math.sin(a); tube([(1.42 * c, 1.42 * s, 1.78), (1.62 * c, 1.62 * s, 1.55), (1.76 * c, 1.76 * s, 1.0), (1.8 * c, 1.8 * s, 0.4)], 0.03, "water", 5); lathe([(0.17, 0), (0.17, 0.1), (0.09, 0.2), (0.16, 0.5), (0, 0.62)], at=(2.95 * math.cos(a + math.pi / 8), 2.95 * math.sin(a + math.pi / 8), 0.66), mat=GOLD, seg=8)
    lathe([(0, 2.68), (0.2, 2.7), (0.1, 2.9), (0.06, 3.3), (0.13, 3.38), (0, 3.45)], mat=GOLD, seg=12); hs.moving.append(dict(piece="SunRing", at=(0, 0, 4.0), moves="turns about Z", rpm=2.0)); hs.cbox("basin", (0, 0, -0.17), (6.0, 6.0, 1.66)); hs.cbox("bowls", (0, 0, 1.7), (1.8, 1.8, 2.2)); hs.light("lamp", (0, 0, 4.0), 20, WARM, 900); finish(KIND, "Fountain", hs, 6000)
    lathe([(0.32 * math.sin(math.pi * i / 8), -0.32 * math.cos(math.pi * i / 8)) for i in range(9)], mat=GOLD, seg=16); o = lathe([(0.62, -0.03), (0.70, -0.03), (0.70, 0.03), (0.62, 0.03), (0.62, -0.03)], mat=GOLD, seg=32); o.matrix_world = Matrix.Rotation(math.pi / 2, 4, "Y")
    for i in range(16): a = TAU * i / 16; r = 0.62 if i % 2 else 1.0; tube([(0, 0.3 * math.cos(a), 0.3 * math.sin(a)), (0, r * math.cos(a), r * math.sin(a))], 0.028 if i % 2 else 0.036, GOLD, 5)
    finish(KIND, "SunRing", None, 6000, axis="Z")


def lamp():
    """a white column, a gold crook on either side, round amber lamps"""
    hs = House(0); box((0.72, 0.72, 1.25), at=(0, 0, v.DEEP), mat=WHITE, bevel=0.03); box((0.56, 0.56, 0.35), at=(0, 0, 0.25), mat=WHITE, bevel=0.03); box((0.64, 0.64, 0.05), at=(0, 0, 0.58), mat=GOLD); column(0, 0, 3.5, 0.13, 0.62); lathe([(0.221, 4.12), (0, 4.12)], mat=GOLD, seg=14); lathe([(0.1, 4.1), (0.16, 4.16), (0.07, 4.3), (0.05, 4.8), (0.11, 4.9), (0.03, 5.05), (0, 5.25)], mat=GOLD, seg=10)
    for s in (-1, 1):
        tube([(0, 0, 4.25), (0, s * 0.35, 4.55), (0, s * 0.70, 4.62), (0, s * 0.92, 4.46), (0, s * 0.94, 4.28)], 0.032, GOLD, 6); tube([(0, s * 0.05, 4.15), (0, s * 0.32, 4.22), (0, s * 0.42, 4.40), (0, s * 0.30, 4.50)], 0.022, GOLD, 5); lathe([(0, 4.32), (0.09, 4.28), (0.11, 4.22), (0, 4.2)][::-1], at=(0, s * 0.94, 0), mat=GOLD, seg=10); lathe([(0, 3.78), (0.13, 3.82), (0.20, 3.98), (0.14, 4.16), (0, 4.22)], at=(0, s * 0.94, 0), mat=AMBER, seg=14); lathe([(0, 3.62), (0.05, 3.72), (0.09, 3.80), (0, 3.82)], at=(0, s * 0.94, 0), mat=GOLD, seg=8); hs.light("lamp", (0, s * 0.94, 4.0), 45, WARM, 1300)
    hs.cbox("post", (0, 0, 1.9), (0.6, 0.6, 5.8)); finish(KIND, "LampPost", hs, 6000)


def banner():
    borrow(H, H.sets, "BannerPole"); box((0.9, 0.9, 1.02), at=(0, 0, v.DEEP), mat=WHITE); hs = House(0); hs.cbox("post", (0, 0, 3.0), (0.6, 0.6, 8.0)); finish(KIND, "BannerPost", hs, 6000)


def walls():
    hs = House(0); box((0.55, 4.0, 3.65), at=(0, 0, v.DEEP), mat=STONE); box((0.80, 4.0, 1.35), at=(0, 0, v.DEEP), mat=WHITE); box((0.70, 4.0, 0.06), at=(0, 0, 0.35), mat=GOLD); box((0.78, 4.0, 0.16), at=(0, 0, 2.62), mat=WHITE); box((0.86, 4.0, 0.06), at=(0, 0, 2.78), mat=GOLD); prism([(-0.36, 2.84), (0.36, 2.84), (0.10, 3.2), (-0.10, 3.2)], 4.0, mat=WHITE, axis="Y")
    for s in (-1, 1):
        for y in (-1.0, 1.0): put(lambda: (ring(arch(1.25, 1.75, 1.12, n=5, pointed=False, z=0.6), 0.08, 0.10, at=(0.02, 0, 0), mat=GOLD), card(0.62, 1.25, at=(0.05, 0, 2.05), mat="banner_crimson", seg=3) if y < 0 else None), (s * 0.275, y, 0), 0 if s > 0 else math.pi)
    y = -1.72; box((0.95, 0.56, 4.05), at=(0, y, v.DEEP), mat=WHITE, bevel=0.02); box((1.03, 0.64, 0.10), at=(0, y, 3.02), mat=GOLD); lathe([(0, 0), (0.24, 0.0), (0.27, 0.10), (0.20, 0.32), (0.06, 0.48), (0, 0.52)], at=(0, y, 3.12), mat=RED, seg=12); finial(3.58, 0.35, 0.05, (0, y))
    hs.cbox("wall", (0, 0, 1.1), (0.8, 4.0, 4.2)); finish(KIND, "Wall", hs, 6000, module=400)
    hs = House(0)
    for s in (-1, 1):
        y = s * 3.95; box((1.7, 1.9, 6.1), at=(0, y, v.DEEP), mat=STONE); box((1.95, 2.10, 1.4), at=(0, y, v.DEEP), mat=WHITE, bevel=0.03); box((1.86, 2.0, 0.07), at=(0, y, 0.40), mat=GOLD); box((2.05, 2.2, 0.28), at=(0, y, 4.85), mat=WHITE, bevel=0.04); box((2.1, 2.25, 0.07), at=(0, y, 5.13), mat=GOLD); drum(0.72, 5.2, 0.7, (0, y), 8, 20, False, False, (0.3, 0.34)); dome(0.76, 5.9, 0.85, 8, (0, y), 20, RED, GOLD, 0.9); hs.cbox("tower", (0, y, 2.0), (1.9, 2.1, 6.2))
        for sx in (-1, 1): put(lambda: borrow(H, H.dressing, "Banner"), (sx * 0.95, y, 4.35), 0 if sx > 0 else math.pi, 0, 0.8); wall_lamp(hs, 0.85, s * 3.22, 2.7, 30) if sx > 0 else None
    O = [(-3.05, 4.6)] + [(-3.05 * math.cos(math.pi * i / 12), 4.6 + 0.85 * math.sin(math.pi * i / 12)) for i in range(1, 12)] + [(3.05, 4.6)]; prism(O + [(3.05, 5.75), (-3.05, 5.75)], 0.8, mat=STONE); ring(O, 0.14, 0.92, mat=GOLD); box((1.0, 6.0, 0.16), at=(0, 0, 5.75), mat=WHITE); box((1.06, 6.0, 0.06), at=(0, 0, 5.91), mat=GOLD); put(lambda: star(0, 0.6), (0, 0, 6.75)); lathe([(0.2, 5.95), (0.08, 6.2), (0.05, 6.7)], mat=GOLD, seg=8); hs.cbox("beam", (0, 0, 5.6), (0.8, 6.0, 0.9)); finish(KIND, "Gate", hs, 9000, opening=600, clear_height=460, leaves={"GateLeafL": v.ue((0, -3.0, 0)), "GateLeafR": v.ue((0, 3.0, 0))})
    for nm, s in (("GateLeafL", 1), ("GateLeafR", -1)):
        w = 2.96; Y = lambda a: s * a; box((0.09, w, 1.05), at=(0, Y(w / 2 + 0.01), 0.10), mat=WHITE); [box((0.14, w, 0.10), at=(0, Y(w / 2 + 0.01), z), mat=GOLD) for z in (0.10, 1.12, 2.75)]
        for i in range(10): y = Y(0.10 + (w - 0.2) * i / 9); tube([(0, y, 1.15), (0, y, 3.05 + 0.25 * math.sin(math.pi * i / 9))], 0.032 if i % 9 else 0.06, GOLD, 6); lathe([(0.05, 0), (0.02, 0.05), (0, 0.18)], at=(0, y, 3.03 + 0.25 * math.sin(math.pi * i / 9)), mat=GOLD, seg=6)
        for sx in (-1, 1): put(lambda: (ring(arch(0.9, 0.7, 0.3, n=4, pointed=False, z=0.28), 0.05, 0.05, mat=GOLD)), (sx * 0.05, Y(0.8), 0), 0 if sx > 0 else math.pi); put(lambda: (ring(arch(0.9, 0.7, 0.3, n=4, pointed=False, z=0.28), 0.05, 0.05, mat=GOLD)), (sx * 0.05, Y(2.15), 0), 0 if sx > 0 else math.pi)
        o = lathe([(0.46, -0.05), (0.54, -0.05), (0.54, 0.05), (0.46, 0.05), (0.46, -0.05)], mat=GOLD, seg=20); o.matrix_world = Matrix.Translation((0, Y(w / 2), 1.98)) @ Matrix.Rotation(math.pi / 2, 4, "Y"); put(lambda: prism([((0.42 if i % 2 == 0 else 0.2) * math.sin(TAU * i / 16), (0.42 if i % 2 == 0 else 0.2) * math.cos(TAU * i / 16)) for i in range(16)], 0.08, mat=GOLD), (0, Y(w / 2), 1.98)); finish(KIND, nm, None, 6000, hinge="at the pivot, on the lane's ground", width=round(-s * 300))


def lane_arch():
    """an arch of marble over a lane of 6 m, 4.85 m clear at its middle"""
    hs = House(0); n = 14; O = [(-3.0, v.DEEP), (-3.0, 2.8)] + [(-3.0 * math.cos(math.pi * i / n), 2.8 + 2.05 * math.sin(math.pi * i / n) ** 0.8) for i in range(1, n)] + [(3.0, 2.8), (3.0, v.DEEP)]; prism(O + [(4.1, v.DEEP), (4.1, 5.5), (-4.1, 5.5), (-4.1, v.DEEP)], 1.1, mat=STONE); ring(O[1:-1], 0.22, 1.24, mat=WHITE); ring([(a * 1.075, b + (0.23 if b > 2.8 else 0)) for a, b in O[1:-1]], 0.06, 1.30, mat=GOLD)
    for s in (-1, 1): box((1.35, 1.30, 1.4), at=(0, s * 3.60, v.DEEP), mat=WHITE, bevel=0.03); box((1.28, 1.24, 0.06), at=(0, s * 3.59, 0.42), mat=GOLD); [column(sx * 0.68, s * 3.55, 4.6, 0.15, 0.42) for sx in (-1, 1)]; dome(0.55, 5.95, 0.65, 8, (0, s * 3.45), 16, RED, GOLD, 0.7); hs.cbox("post", (0, s * 3.55, 2.0), (1.4, 1.1, 6.0))
    box((1.65, 8.7, 0.30), at=(0, 0, 5.1), mat=WHITE, bevel=0.03); [uv_strip(box((0.03, 8.0, 0.2), at=(s * 0.835, 0, 5.15), mat="gold_frieze"), "gold_frieze", 5.15, 5.35) for s in (-1, 1)]; box((1.75, 8.8, 0.08), at=(0, 0, 5.4), mat=GOLD); [box((1.3, 1.3, 0.5), at=(0, s * 3.45, 5.46), mat=WHITE) for s in (-1, 1)]; prism([(-1.8, 5.46), (1.8, 5.46), (0, 6.3)], 0.9, mat=STONE); ring([(-1.9, 5.46), (0, 6.36), (1.9, 5.46)], 0.08, 1.05, mat=RED); [ring([(-1.92, 5.46), (0, 6.37), (1.92, 5.46)], 0.10, 0.08, at=(x, 0, 0), mat=GOLD) for x in (-0.54, 0.54)]; put(lambda: star(0, 0.45), (0, 0, 6.98)); hs.cbox("beam", (0, 0, 5.05), (1.1, 6.0, 0.8)); finish(KIND, "Arch", hs, 6000, clear_height=round(max(z for _, z in O) * 100), clear_height_150cm_off=round(min(z for a, z in O if abs(a) < 1.6) * 100), lane=600)


def bench():
    hs = House(0); box((0.50, 2.0, 0.12), at=(0, 0, 0.38), mat=WHITE, bevel=0.03)
    for s in (-1, 1): prism([(-0.20, -0.35), (0.20, -0.35), (0.20, 0.08), (0.11, 0.18), (0.11, 0.28), (0.20, 0.38), (-0.20, 0.38), (-0.11, 0.28), (-0.11, 0.18), (-0.20, 0.08)], 0.22, at=(0, s * 0.74, 0), mat=WHITE, axis="Y"); box((0.42, 0.26, 0.04), at=(0, s * 0.74, 0.06), mat=GOLD)
    P = [(-0.98, 0.5)] + [(-0.98 * math.cos(math.pi * i / 10), 0.78 + 0.28 * math.sin(math.pi * i / 10)) for i in range(11)] + [(0.98, 0.5)]; prism(P, 0.09, at=(-0.25, 0, 0), mat=WHITE); ring(P, 0.04, 0.12, at=(-0.25, 0, 0), mat=GOLD); [prism([(0.2 * (1 if i % 2 == 0 else 0.5) * math.sin(TAU * i / 16), 0.80 + 0.2 * (1 if i % 2 == 0 else 0.5) * math.cos(TAU * i / 16)) for i in range(16)], 0.03, at=(-0.25 + s * 0.05, 0, 0), mat=GOLD) for s in (-1, 1)]
    hs.cbox("bench", (0, 0, 0.25), (0.5, 2.0, 0.5)); hs.cbox("back", (-0.25, 0, 0.75), (0.1, 2.0, 0.6)); finish(KIND, "Bench", hs, 6000, seat=50, faces="+X")


def clutter():
    """offerings by a wall: tall jars, a crimson-clothed table with a gold bowl and candles, cut marble waiting for the mason, a lily tub"""
    hs = House(0); jar = [(0, 0), (0.12, 0), (0.24, 0.28), (0.27, 0.52), (0.18, 0.78), (0.10, 0.86), (0.10, 0.96), (0.15, 1.0), (0.11, 1.0), (0.08, 0.9), (0, 0.9)]
    for x, y, s, m in ((-0.95, -1.05, 1.0, WHITE), (-0.45, -1.30, 0.8, STONE), (-0.55, -0.72, 0.68, GOLD)): lathe([(a * s, b * s) for a, b in jar], at=(x, y, 0), mat=m, seg=14); lathe([(0.262 * s, 0.44 * s), (0.285 * s, 0.46 * s), (0.285 * s, 0.52 * s), (0.262 * s, 0.54 * s)], at=(x, y, 0), mat=GOLD if m != GOLD else WHITE, seg=14)
    box((0.62, 1.3, 0.74), at=(-0.85, 0.25, 0), mat="cloth_white"); box((0.70, 1.38, 0.05), at=(-0.85, 0.25, 0.74), mat=GOLD); card(0.55, 0.62, at=(-0.485, 0.25, 0.78), mat="banner_crimson", seg=2)
    lathe([(0, 0), (0.10, 0), (0.05, 0.06), (0.20, 0.20), (0.18, 0.20), (0, 0.10)], at=(-0.85, 0.25, 0.79), mat=GOLD, seg=14)
    for y, h in ((-0.25, 0.30), (-0.12, 0.2), (0.70, 0.26)): lathe([(0, 0), (0.035, 0), (0.035, h), (0, h)], at=(-0.85, y, 0.79), mat=WHITE, seg=8); lathe([(0, h), (0.018, h + 0.03), (0, h + 0.09)], at=(-0.85, y, 0.79), mat=AMBER, seg=6)
    for sz, at, r in (((0.9, 0.55, 0.42), (0.35, 1.10, 0), 0.1), ((0.85, 0.5, 0.40), (0.38, 0.52, 0), -0.06), ((0.8, 0.5, 0.38), (0.36, 0.85, 0.42), 0.3)): box(sz, at=at, mat=STONE, rot=(0, 0, r), bevel=0.02)
    put(lambda: (column(0, 0, 1.5, 0.15), lathe([(0.255, 1.5), (0, 1.5)], mat=GOLD, seg=14), lathe([(0, 0), (0.225, 0)], mat=WHITE, seg=14)), (0.85, -0.9, 0.20), 0.5, math.pi / 2); planter(0.95, 0.1, 1.0); hs.cbox("table", (-0.85, 0.25, 0.4), (0.7, 1.4, 0.8)); hs.cbox("jars", (-0.7, -1.02, 0.45), (0.9, 0.9, 0.9)); hs.cbox("blocks", (0.37, 0.8, 0.4), (1.0, 1.2, 0.8)); hs.light("candles", (-0.6, 0.25, 1.2), 6, WARM, 350); finish(KIND, "YardClutter", hs, 6000)


def well():
    hs = House(0); lathe([(0.78, v.DEEP), (1.15, v.DEEP), (1.15, 0.12), (1.05, 0.18), (1.05, 0.72), (0.78, 0.72), (0.78, v.DEEP)], mat=WHITE, seg=16, smooth=False); lathe([(0.72, 0.72), (1.16, 0.72), (1.16, 0.84), (0.72, 0.84), (0.72, 0.72)], mat=WHITE, seg=16, smooth=False); lathe([(1.04, 0.56), (1.09, 0.56), (1.09, 0.64), (1.04, 0.64)], mat=GOLD, seg=16, smooth=False); lathe([(0, 0.16), (0.80, 0.16), (0.80, 0.20), (0, 0.20)], mat="water", seg=16)
    for i in range(4): a = TAU * (i + 0.5) / 4; column(1.0 * math.cos(a), 1.0 * math.sin(a), 1.95, 0.085, 0.84)
    lathe([(0.82, 2.78), (1.18, 2.78), (1.18, 2.92), (1.28, 2.95), (1.28, 3.04), (0.82, 3.04), (0.82, 2.78)], mat=WHITE, seg=24); lathe([(1.18, 2.83), (1.21, 2.83), (1.21, 2.89), (1.18, 2.89)], mat=GOLD, seg=24); dome(1.12, 3.04, 1.0, 8, (0, 0), 24, RED, GOLD, 0.8, WHITE); tube([(0, -0.86, 1.95), (0, 0.86, 1.95)], 0.05, GOLD, 8); tube([(0.07, 0, 1.95), (0.07, 0, 1.25)], 0.018, "cloth_white", 5); lathe([(0, 0), (0.14, 0), (0.18, 0.3), (0.16, 0.3), (0.13, 0.05), (0, 0.05)], at=(0.07, 0, 0.92), mat=GOLD, seg=12)
    hs.cbox("well", (0, 0, -0.08), (2.1, 2.1, 1.84)); hs.cbox("roof", (0, 0, 3.4), (2.2, 2.2, 1.0)); finish(KIND, "Well", hs, 6000)


def wagon():
    """a processional cart: white panels, gold wheels, a crimson canopy on four gold posts; its shafts toward +X"""
    from village32_forge import wheel
    hs = House(0)
    for x, r in ((-0.80, 0.58), (0.80, 0.50)): [wheel(x, s * 0.84, r, 0.10, 10, GOLD, GOLD) for s in (-1, 1)]; tube([(x, -0.84, r), (x, 0.84, r)], 0.045, GOLD, 6)
    box((2.6, 1.3, 0.12), at=(0, 0, 0.78), mat=WHITE); [box((2.6, 0.07, 0.55), at=(0, s * 0.62, 0.9), mat=WHITE) for s in (-1, 1)]; [box((0.07, 1.3, 0.55), at=(s * 1.27, 0, 0.9), mat=WHITE) for s in (-1, 1)]; [box((2.7, 0.12, 0.06), at=(0, s * 0.62, 1.45), mat=GOLD) for s in (-1, 1)]; [box((0.12, 1.36, 0.06), at=(s * 1.27, 0, 1.45), mat=GOLD) for s in (-1, 1)]; [uv_f(s) for s in (-1, 1)]
    for sx in (-1, 1):
        for sy in (-1, 1): tube([(sx * 1.22, sy * 0.58, 0.9), (sx * 1.22, sy * 0.58, 2.55)], 0.035, GOLD, 6); lathe([(0, 0), (0.07, 0.05), (0.02, 0.14), (0, 0.24)], at=(sx * 1.22, sy * 0.58, 2.62), mat=GOLD, seg=8)
    v.vault("X", -0.72, 0.72, -1.36, 1.36, [(-0.72 + 1.44 * i / 10, 2.45 + 0.42 * math.sin(math.pi * i / 10)) for i in range(11)], 0.04, RED, "cloth_white", GOLD); [box((2.74, 0.03, 0.26), at=(0, s * 0.72, 2.24), mat=RED) for s in (-1, 1)]; [box((2.76, 0.05, 0.04), at=(0, s * 0.72, 2.22), mat=GOLD) for s in (-1, 1)]
    box((1.9, 0.9, 0.35), at=(-0.1, 0, 0.9), mat="cloth_white", bevel=0.08); lathe([(0, 0), (0.22, 0), (0.12, 0.12), (0.30, 0.42), (0.26, 0.42), (0, 0.25)], at=(0, 0, 1.24), mat=GOLD, seg=14); lathe([(0, 0.3), (0.2, 0.4), (0.1, 0.55), (0, 0.62)], at=(0, 0, 1.24), mat=AMBER, seg=10)
    for s in (-1, 1): tube([(1.25, s * 0.45, 0.80), (2.0, s * 0.42, 0.74), (3.0, s * 0.36, 0.64)], 0.04, WHITE, 6); tube([(2.2, s * 0.41, 0.0), (2.2, s * 0.41, 0.72)], 0.025, GOLD, 5)
    tube([(2.9, -0.42, 0.65), (2.9, 0.42, 0.65)], 0.035, GOLD, 6); hs.cbox("wagon", (0, 0, 0.95), (2.7, 1.8, 1.9)); hs.cbox("canopy", (0, 0, 2.55), (2.7, 1.4, 0.6)); finish(KIND, "Wagon", hs, 6000)


def uv_f(s): f = box((2.5, 0.03, 0.34), at=(0, s * 0.665, 1.02), mat="gold_frieze"); uv_strip(f, "gold_frieze", 1.02, 1.36, "x")


def square(): village32_paving.square(KIND)
def path(): village32_paving.path(KIND)


PIECES = {"Door": doors, "TempleDoorL": temple_doors, "House1": house1, "House2": house2, "House3": house3, "House4": house4, "House5": house5, "Temple": temple, "BellTower": towers, "Rotunda": towers, "Fountain": fountain, "LampPost": lamp, "BannerPost": banner, "Wall": walls, "Arch": lane_arch, "Bench": bench, "YardClutter": clutter, "Well": well, "Wagon": wagon, "Square": square, "Path": path}
ALWAYS = ["Door", "TempleDoorL"]; GROUND = "cobble_port"
SCENE = [("Square", 2, 0, 0), ("Path", 12.6, 2, 0), ("Path", 16.6, 2, 0), ("Path", 20.6, 2, 0), ("House1", -17, -14, 0), ("House2", -17, -1, 0), ("House3", -17, 13, 0), ("House4", 0, -25, 90), ("House5", 12, -25, 90), ("House2", 25, -25, 90), ("House1", 2, 27, -90), ("House4", 15, 27, -90),
         ("Temple", 36, 2, 180), ("BellTower", 34, 20, 180), ("Rotunda", 33, -14, 180), ("Fountain", 2, 0, 0), ("Well", 12, 11, 30), ("Wagon", 14, -10, 200), ("YardClutter", 21, -13, 160), ("Bench", -3.5, 5.5, -60), ("Bench", -3.5, -5.5, 60), ("BannerPost", 20, 7.5, 180), ("BannerPost", 20, -4, 180), ("Arch", 13, 18.5, 90)] + [("LampPost", x, y, a) for x, y, a in ((-7, 4, 90), (7, -11, 0), (8, 13, 0), (17, -7, 90))] + [("Wall", -30, -18 + 4 * i, 180) for i in range(3)] + [("Gate", -30, 1.0, 180)] + [("Wall", -30, 8.0 + 4 * i, 180) for i in range(3)]
PEOPLE = [(-6, -3, 20), (7, 4, 200), (22, 1, 180), (-22, 1, 0), (9, -16, 90)]
EYES = [((-10.5, 8.2, 2.0), (20, 3, 5.5), 24), ((-46, -44, 30), (10, 0, 3), 32), ((-9, 13, 2.0), (34, 2, 6.5), 26)]
