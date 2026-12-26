"""The arcane village (village32.py arcane): after Kethrys Spire: blue-grey gothic stone, steep slate roofs, crocketed pinnacles, green copper cones,
runes of cyan and violet light in a slot of their own, crystals, stones that hang in the air. Front +X, metres; see village32_kit.py."""
import math, random
from mathutils import Matrix, Vector
import village32_kit as v
import village32_paving
from village32_kit import House, M, beam, borrow, finish, gable, glass, hip, k, on, opening, plate, put, shell, slab, wall
from mage31 import (BA, BC, BR, CP, CU, CY, FLAT, GA, GC, IR, PN, RN, SL, ST, VI, bars, cone, crockets, crystal, disc_ring, finial, gablet, glyph, lancet, moved, mould, ngon, nring, oct_storey, pennant, pinnacle, polar, ribs, rune_circle, runes_up, star_finial, strip, strip_ring)
from kit31 import arch, box, card, lathe, prism, ring, tube
from village32_holy import round_

KIND = "Arcane"; FL = 0.24; DW, DH = 1.30, 2.40; TAU = 2 * math.pi; PLANK, FLAG, AM = "wharf_plank", "flag_arcane", "glow_amber"
WARM, CYAN, VIOLET = (1.0, 0.74, 0.46), (0.35, 0.88, 1.0), (0.66, 0.42, 1.0)


def tympanum(w, z, h, x=0.0, col=CY, seed=1):
    """a pointed field over a square doorway's head, a small circle of runes alight in it"""
    A = arch(w, h, 0.02, n=6, z=z); prism(A, 0.10, at=(x + 0.02, 0, 0), mat=ST); ring(A, 0.12, 0.24, at=(x + 0.08, 0, 0), mat=ST); r = min(h * 0.33, w * 0.24); put(lambda: rune_circle(r, col, seed, 6, 2, 0.0, 24, 0.022, 8), (x + 0.09, 0, z + h * 0.40))


class S:
    """the arcane way with a window and a doorway: pointed heads, leaded glass, a moulded frame of stone; a square leaf under a pointed field of runes"""
    leaf = "Door"; pane = GA

    @classmethod
    def win(s, z, w, h, kind, t):
        glass(z, w, h, kind, -t * 0.5, s.pane)
        if kind == "circle":
            for x, d, q in ((0.04, 0.18, 0.15), (-t - 0.02, 0.08, 0.10)): put(lambda: disc_ring(w / 2, w / 2 + q, 0, d, ST, 20), (x, 0, z + w / 2))
            put(lambda: disc_ring(w / 2 + 0.15, w / 2 + 0.20, 0, 0.10, CP, 20), (0.05, 0, z + w / 2)); return
        o = opening(0, z, w, h, kind); ring(o, 0.12, 0.20, at=(0.05, 0, 0), mat=ST); ring(o, 0.08, 0.08, at=(-t - 0.01, 0, 0), mat=ST); box((0.30, w + 0.44, 0.12), at=(0.08, 0, z - 0.12), mat=ST, bevel=0.02); box((0.18, w + 0.24, 0.07), at=(-t - 0.05, 0, z - 0.07), mat=ST)
        B = arch(w + 0.36, h + 0.18, h - w * 0.95, n=6, z=z)[2:-2]; crockets([((0.10, y, q), (0.3, y * 1.2, q - z - h * 0.6), 0.13) for y, q in B[::2]])

    @classmethod
    def door(s, z, w, h, kind, t):
        o = opening(0, z, w, h, kind); ring(o, 0.16, 0.20, at=(0.05, 0, 0), mat=ST); ring(o, 0.10, 0.08, at=(-t - 0.01, 0, 0), mat=ST); box((0.26, w + 0.56, 0.14), at=(0.08, 0, z + h + 0.12), mat=ST, bevel=0.02); tympanum(w + 0.12, z + h + 0.25, min(0.95, w * 0.62), 0.0, CY, 3)
        for sd in (-1, 1): put(lambda: runes_up(z + 0.35, z + h - 0.2, 0.10, 0.0, CY, 5 + sd, 0.028), (0.165, sd * (w / 2 + 0.085), 0))


# ------------------------------------------------------------------------------------------------ the parts of a house
def base(x0, x1, y0, y1, gap): round_(x0, x1, y0, y1, v.DEEP, 1.42, 0.14, ST, gap); round_(x0, x1, y0, y1, 0.42, 0.08, 0.09, ST, gap)


def course(x0, x1, y0, y1, z, rune=True, out=0.16):
    """a string course over a band of runes, round the four walls"""
    round_(x0, x1, y0, y1, z, 0.16, out, ST)
    if rune: round_(x0, x1, y0, y1, z - 0.34, 0.05, 0.07, ST); [on(ax, s, c, a, lambda: strip(w - 0.7, z - 0.285, 0.27, RN, 0.0, 0.045)) for ax, s, c, a, w in (("X", 1, x1, (y0 + y1) / 2, y1 - y0), ("X", -1, x0, (y0 + y1) / 2, y1 - y0), ("Y", 1, y1, (x0 + x1) / 2, x1 - x0), ("Y", -1, y0, (x0 + x1) / 2, x1 - x0))]


def shafts(x0, x1, y0, y1, z1, r=0.30, pin=2.2, cap=CU, which=((-1, -1), (-1, 1), (1, -1), (1, 1))):
    """eight-sided shafts at the corners, a pinnacle on each"""
    for sx, sy in which:
        p = ((x1 if sx > 0 else x0) - sx * 0.10, (y1 if sy > 0 else y0) - sy * 0.10, 0)
        def one(): ngon(8, r, v.DEEP, z1); nring(8, r, [(-0.05, v.DEEP), (0.12, v.DEEP), (0.12, 0.42), (-0.05, 0.56)]); mould(8, r, z1 - 0.62, 0.16, 0.08); mould(8, r, z1 - 0.18, 0.24, 0.13)
        put(one, p)
        if pin: pinnacle(p[0], p[1], z1, r * 1.5, pin, 3, cap=cap)


def wainscot(x0, x1, y0, y1, fl, door, h=0.80):
    """a dado of blind tracery round a room; door: (y, w) left open"""
    for a, b in ((y0, door[0] - door[1] / 2 - 0.14), (door[0] + door[1] / 2 + 0.14, y1)): on("X", -1, x1, (a + b) / 2, lambda: strip(b - a, fl, h, PN, 0.0, 0.05, 1.4))
    on("X", 1, x0, (y0 + y1) / 2, lambda: strip(y1 - y0, fl, h, PN, 0.0, 0.05, 1.4)); on("Y", 1, y0, (x0 + x1) / 2, lambda: strip(x1 - x0, fl, h, PN, 0.0, 0.05, 1.4)); on("Y", -1, y1, (x0 + x1) / 2, lambda: strip(x1 - x0, fl, h, PN, 0.0, 0.05, 1.4))


def wallrunes(x, y, seed, r=0.52, z=1.95):
    """a circle of runes alight on each side wall of a room, between its windows"""
    for s, c in ((-1, CY), (1, VI)): on("Y", -s, s * y, x, lambda: (put(lambda: disc_ring(r + 0.03, r + 0.09, 0, 0.05, BR, 28), (0, 0, z)), put(lambda: rune_circle(r, c, seed + s, 7, 3, 0.0, 28, 0.026, 8), (0.012, 0, z))))


def ties(x0, x1, y0, y1, z, n, w=0.18, h=0.22, m=PLANK):
    for i in range(n): x = x0 + (x1 - x0) * (i + 0.5) / n; beam((x, y0 + 0.1, z), (x, y1 - 0.1, z), w, h, m)


def verge(axis, at, a0, a1, ze, zr, out, up, n=6, top=1.3, size=0.20):
    """a coping of stone up a gable's two slopes, leaves curling off it, a finial at its point; (across a, out along `axis`, z)"""
    m = (a0 + a1) / 2; p = (lambda a, z: (at, a, z)) if axis == "X" else (lambda a, z: (a, at, z)); C = []
    for a, s in ((a0, -1), (a1, 1)):
        g = (zr - ze) / abs(m - a); e = a + s * out; beam(p(e, ze - g * out + up), p(m, zr + up), 0.24, 0.26, ST); d = Vector((0, s * g, 1)) if axis == "X" else Vector((s * g, 0, 1))
        for i in range(n): t = (i + 0.7) / (n + 0.5); C.append((p(e + (m - e) * t, ze - g * out + up + (zr - ze + g * out) * t + 0.12), d, size))
    crockets(C)
    if top: finial(zr + up + 0.05, top, 0.12, p(m, 0)[:2])


def steep(hs, axis, a0, a1, b0, b1, ze, zr, eave=0.25, over=0.22, t=0.14, n=6, top=1.3):
    """a steep slate gable with copings and a copper ridge"""
    gable(axis, a0, a1, b0, b1, ze, zr, eave, over, t, SL, PLANK, ST); g = (zr - ze) / ((a1 - a0) / 2); up = t * math.hypot(1, g); m = (a0 + a1) / 2
    for b in (b0 - over, b1 + over): verge(axis, b, a0, a1, ze, zr, eave, up, n, top)
    beam(*(((b0 - over, m, zr + up + 0.02), (b1 + over, m, zr + up + 0.02)) if axis == "X" else ((m, b0 - over, zr + up + 0.02), (m, b1 + over, zr + up + 0.02))), 0.28, 0.14, CP)
    hs.roof_box(axis, a0, m, b0, b1, ze, zr); hs.roof_box(axis, m, a1, b0, b1, zr, ze); return g


def lamp(hs, x, y, z=2.55, col=CY, light=CYAN, s=0.62, cd=16):
    """the wrought wall lantern beside a doorway"""
    put(lambda: M.wall_lamp(col), (x, y, z), 0, 0, s); hs.light("outside", (x + 0.70 * s, y, z - 0.42 * s), cd, light, 700)


def shards(x, y, n, h, seed=1, z=0.0, spread=0.35, mats=(GC, CY, GC, VI)):
    """a cluster of crystals grown out of the ground"""
    R = random.Random(seed); crystal(z - 0.1, h, h * 0.13, (x, y), mats[0], (0.08, seed))
    for i in range(n): a = TAU * i / n + R.uniform(-0.3, 0.3); q = R.uniform(0.35, 0.65) * h; crystal(z - 0.1, q, q * 0.15, (x + spread * math.cos(a), y + spread * math.sin(a)), mats[(i + 1) % len(mats)], (R.uniform(0.2, 0.5), a))


def chimney(hs, x, y, z0, z1, w=0.62, foot=False):
    """a slim stack of stone, an open pot of copper on it"""
    box((w, w, z1 - z0), at=(x, y, z0), mat=ST); box((w + 0.16, w + 0.16, 0.14), at=(x, y, z1 - 0.30), mat=ST, bevel=0.03); box((w + 0.10, w + 0.10, 0.10), at=(x, y, z1), mat=ST)
    lathe([(0.13, z1 + 0.05), (0.24, z1 + 0.10), (0.17, z1 + 0.26), (0.20, z1 + 0.60), (0.24, z1 + 0.66), (0.17, z1 + 0.66), (0.13, z1 + 0.05)], at=(x, y, 0), mat=CP, seg=10); hs.smoke.append((x + 0.20, y, z1 + 0.66))


def dormer(axis, sgn, c, a, z, w=1.1, h=1.7, deep=2.0, pane=GA):
    """a lit pointed window in a steep little gable of its own, standing off a roof; its face at c"""
    def one():
        sp = h - w * 0.62; box((deep, w, sp), at=(-deep / 2, 0, z), mat=ST); prism([(-w / 2, z + sp), (w / 2, z + sp), (0, z + sp + w * 0.95)], deep, at=(-deep / 2, 0, 0), mat=ST); lancet(w * 0.46, h * 0.80, z + 0.12, 0.0, pane, 0, 0.08)
        g = w * 0.95 / (w / 2)
        for s in (-1, 1): plate([(0.18, 0, z + sp + w * 0.95 + 0.16), (-deep, 0, z + sp + w * 0.95 + 0.16), (-deep, s * (w / 2 + 0.16), z + sp - g * 0.16 + 0.16), (0.18, s * (w / 2 + 0.16), z + sp - g * 0.16 + 0.16)], 0.07, SL, ST, ST, up=(0, s, 0.4))
        finial(z + sp + w * 0.95 + 0.1, 0.7, 0.07, (0.08, 0), seg=6)
    on(axis, sgn, c, a, one)


def leafdoor(name, w, h, side=1, col=CY):
    """a leaf of dark planks bound in iron and brass, a circle of runes in it; its hinge at the pivot, along +Y (side -1: -Y)"""
    W = w - 0.02; Y = side * (W / 2 + 0.01); box((0.07, W, h - 0.03), at=(-0.045, Y, 0.01), mat=PLANK)
    for s in (-1, 1):
        x = -0.045 + s * 0.04
        for z in (0.02, h * 0.36, h - 0.21): box((0.025, W, 0.16), at=(x, Y, z), mat=IR)
        for q in (0.06, W - 0.06): box((0.02, 0.12, h - 0.03), at=(x, side * (q + 0.01), 0.01), mat=IR)
        r = W * 0.33; zc = h * 0.68; put(lambda: disc_ring(r + 0.02, r + 0.07, 0, 0.03, BR, 28), (x, Y, zc)); put(lambda: rune_circle(r, col, 4, 6, 2, 0.0, 28, 0.018, 8), (x + s * 0.004, Y, zc), 0 if s > 0 else math.pi); put(lambda: disc_ring(0.05, 0.075, 0, 0.03, BR, 12), (x + s * 0.03, side * (W - 0.13), 1.05))
    for z in (0.35, h * 0.62): lathe([(0, -0.09), (0.022, -0.09), (0.022, 0.09), (0, 0.09)], at=(-0.02, side * 0.012, z), mat=BR, seg=6)
    v.LEAF[name] = finish(KIND, name, None, 3000, leaf={"width": round(-side * w * 100), "height": round(h * 100), "hinge": "at the pivot; its outer face looks +X; open is yaw %+d" % (90 * side)})


def doors(): leafdoor("Door", DW, DH)
def hall_doors(): leafdoor("HallDoorL", 1.10, 3.40, 1, VI); leafdoor("HallDoorR", 1.10, 3.40, -1, VI)


# ------------------------------------------------------------------------------------------------ the houses
def house1():
    """a scholar's cottage: one steep slate gable with a rose of blue glass, pinnacles at its corners, crystals at its wall"""
    hs = House(FL); x0, x1, y0, y1 = -4.0, 2.7, -3.2, 3.2; ze, zr = 3.45, 7.5; L = [(y0, ze + 0.05), (0, zr + 0.05), (y1, ze + 0.05)]; W = [(x, 1.15, 0.85, 1.85, "point") for x in (-2.4, 1.0)]
    shell(hs, S, x0, x1, y0, y1, {"front": L, "back": L, "all": ze + 0.05}, (0, DW, DH, "square"), {"front": [(s * 2.05, 1.15, 0.85, 1.85, "point") for s in (-1, 1)] + [(0, 4.35, 1.25, 1.25, "circle")], "left": W, "right": W, "back": [(0, 1.6, 1.1, 2.9, "point")]}, 0.4, ST, ST, ST, FLAG)
    steep(hs, "X", y0, y1, x0, x1, ze, zr, 0.22, 0.24, n=7, top=1.5); ties(x0, x1, y0, y1, 3.46, 3); [beam((x0 + (x1 - x0) * (i + 0.5) / 3, 0, 3.5), (x0 + (x1 - x0) * (i + 0.5) / 3, 0, zr), 0.14, 0.14) for i in range(3)]; beam((x0 + 0.1, 0, zr - 0.18), (x1 - 0.1, 0, zr - 0.18), 0.16, 0.22)
    base(x0, x1, y0, y1, (0, DW + 0.5)); shafts(x0, x1, y0, y1, 3.7, 0.30, 2.3); wainscot(x0 + 0.4, x1 - 0.4, y0 + 0.4, y1 - 0.4, FL, (0, DW)); hs.steps(x1, 0, 2.2, 0.95, 2, ST, 0.36, CP); lamp(hs, x1, 1.22, 2.45); lamp(hs, x1, -1.22, 2.45)
    for s in (-1, 1): put(lambda: runes_up(3.75, 4.9, 0.13, 0.03, VI, 11 + s, 0.035), (x1, s * 1.45, 0))
    chimney(hs, x0 + 1.2, 1.5, 5.0, 8.3); shards(x1 + 0.55, -2.35, 5, 1.25, 3); shards(0.0, y1 + 0.45, 4, 0.9, 5); hs.light("crystal", (x1 + 0.6, -2.35, 0.9), 6, CYAN, 400); hs.light("inside", (-0.65, 0, 2.9), 42, WARM, 900); wallrunes(-0.7, 2.8, 7); finish(KIND, "House1", hs, 25000)


def house2():
    """a warlock's house: a square of stone under one tall pointed roof of slate, a lit dormer on each of its sides"""
    hs = House(FL); x0, x1, y0, y1 = -4.1, 2.9, -3.5, 3.5; zc = 3.55; W = [(x, 1.15, 0.9, 1.85, "point") for x in (-2.4, 1.2)]
    shell(hs, S, x0, x1, y0, y1, {"all": zc + 0.35}, (0, DW, DH, "square"), {"front": [(s * 2.2, 1.15, 0.9, 1.85, "point") for s in (-1, 1)], "left": W, "right": W, "back": [(s * 1.5, 1.15, 0.9, 1.85, "point") for s in (-1, 1)]}, 0.4, ST, ST, ST, FLAG)
    slab(x0 + 0.02, x1 - 0.02, y0 + 0.02, y1 - 0.02, zc + 0.2, 0.2, PLANK, PLANK, PLANK); hs.cbox("ceiling", ((x0 + x1) / 2, 0, zc + 0.1), (7.0, 7.0, 0.2)); ties(x0, x1, y0, y1, zc - 0.10, 4)
    ze, zr = zc + 0.55, 10.4; hip(x0, x1, y0, y1, ze, zr, 3.5, 3.5, 0.22, 0.13, SL, PLANK, ST); g = (zr - ze) / 3.5; u = 0.13 * math.hypot(1, g); m = (x0 + x1) / 2; C = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            p, q = (m + sx * 3.72, sy * 3.72, ze - g * 0.22 + u), (m, 0, zr + u); beam(p, q, 0.20, 0.16, CP)
            for i in range(9): t = (i + 0.8) / 10; C.append(([a + (b - a) * t for a, b in zip(p, q)], (sx, sy, 0.8), 0.24 * (1 - 0.5 * t)))
    crockets(C, CP); put(lambda: star_finial(zr - 0.1, 2.6, 0.42), (m, 0, 0)); hs.cbox("roof", (m, 0, zc + 1.7), (5.0, 5.0, 2.6)); hs.cbox("roof top", (m, 0, zc + 4.4), (2.0, 2.0, 2.8))
    for ax, s, c in (("X", 1, x1 - 0.55), ("X", -1, x0 + 0.55), ("Y", 1, y1 - 0.55), ("Y", -1, y0 + 0.55)): dormer(ax, s, c, 0 if ax == "X" else m, zc + 0.95, 1.5, 2.3, 2.2, GC)
    base(x0, x1, y0, y1, (0, DW + 0.5)); course(x0, x1, y0, y1, zc + 0.24, False); shafts(x0, x1, y0, y1, zc + 0.5, 0.36, 2.6); wainscot(x0 + 0.4, x1 - 0.4, y0 + 0.4, y1 - 0.4, FL, (0, DW)); hs.steps(x1, 0, 2.2, 0.95, 2, ST, 0.36, CP); lamp(hs, x1, 1.25, 2.45, VI, VIOLET); lamp(hs, x1, -1.25, 2.45, VI, VIOLET)
    put(lambda: M.wall_lamp(CY), (x0, 0, 3.2), math.pi, 0, 0.7); hs.light("inside", (m, 0, 2.9), 42, WARM, 950); wallrunes(-0.6, 3.1, 14); finish(KIND, "House2", hs, 25000)


def house3():
    """an astronomer's: a slate hall with, over its corner, an eight-sided tower with a lit gallery and a copper cone"""
    hs = House(FL); x0, x1, y0, y1 = -4.3, 2.9, -3.5, 3.5; ze, zr = 3.85, 7.6; m = (x0 + x1) / 2; L = [(x0, ze + 0.05), (m, zr + 0.05), (x1, ze + 0.05)]; dy = 0.95
    shell(hs, S, x0, x1, y0, y1, {"left": L, "right": L, "all": ze + 0.05}, (dy, DW, DH, "square"), {"front": [(-1.55, 1.10, 1.25, 2.05, "point")], "left": [(-2.4, 1.15, 0.9, 1.85, "point"), (1.0, 1.15, 0.9, 1.85, "point")], "right": [(-2.4, 1.15, 0.9, 1.85, "point"), (1.0, 1.15, 0.9, 1.85, "point"), (m, 4.6, 1.1, 1.1, "circle")], "back": [(1.6, 1.15, 0.9, 1.85, "point")]}, 0.4, ST, ST, ST, FLAG)
    slab(x0 + 0.3, x1 - 0.3, y0 + 0.3, y1 - 0.3, 3.72, 0.14, PLANK, PLANK); hs.cbox("ceiling", (m, 0, 3.65), (6.6, 6.4, 0.14)); ties(x0, x1, y0, y1, 3.50, 4); steep(hs, "Y", x0, x1, y0, y1, ze, zr, 0.22, 0.24, n=7, top=1.4)
    X, Y = x0 + 1.45, y0 + 1.45; R = 1.55
    def tower():
        nring(8, R, [(-0.4, 3.9), (0.12, 4.3), (0.12, 4.5), (0.0, 4.6)]); ngon(8, R, 3.86, 9.4); strip_ring(8, R, 6.0, 1.5, PN, 1.0, 0.04); mould(8, R, 5.6, 0.26, 0.14); mould(8, R, 7.65, 0.34, 0.24); M.around(8, R, lambda: lancet(0.62, 1.45, 8.05, 0, GA, 0, 0.09)); strip_ring(8, R, 7.42, 0.26, RN, 0.6, 0.05); mould(8, R, 9.55, 0.36, 0.30); ngon(8, R, 9.4, 9.7)
        cone(8, R + 0.24, 9.86, 4.6, CU, 9, 0.17, rib=0.03, sag=0.10, top=1.9)
    put(tower, (X, Y, 0)); hs.cbox("tower", (X, Y, 7.0), (2.9, 2.9, 6.2)); hs.light("tower", (X, Y - R - 0.5, 8.6), 14, WARM, 600)
    base(x0, x1, y0, y1, (dy, DW + 0.5)); shafts(x0, x1, y0, y1, 3.6, 0.30, 0); wainscot(x0 + 0.4, x1 - 0.4, y0 + 0.4, y1 - 0.4, FL, (dy, DW)); hs.steps(x1, dy, 2.2, 0.95, 2, ST, 0.36, CP); lamp(hs, x1, dy + 1.22, 2.45); lamp(hs, x1, dy - 1.22, 2.45)
    dormer("X", 1, x1 - 0.55, dy, 4.25, 1.3, 2.0, 2.0, GC); chimney(hs, x0 + 1.4, 2.2, 4.8, 8.3); shards(x1 + 0.5, -2.95, 4, 1.0, 8, mats=(VI, GC, CY, GC)); hs.light("inside", (m, 0, 2.9), 42, WARM, 950); wallrunes(-0.7, 3.1, 21); finish(KIND, "House3", hs, 25000)


def house4():
    """a laboratory: a flat roof behind traceried parapets, a dome of blue glass on it, copper pipes and two great flasks on its side"""
    hs = House(FL); x0, x1, y0, y1 = -4.3, 3.1, -3.7, 3.7; zc = 3.65; W = [(x, 1.10, 1.0, 1.95, "point") for x in (-2.7, 1.5)]; m = (x0 + x1) / 2

    class B(S): pane = GC
    shell(hs, B, x0, x1, y0, y1, {"all": zc + 0.95}, (0, DW, DH, "square"), {"front": [(s * 2.3, 1.10, 1.0, 1.95, "point") for s in (-1, 1)], "left": W, "right": W, "back": [(s * 1.7, 1.10, 1.0, 1.95, "point") for s in (-1, 1)]}, 0.4, ST, ST, ST, FLAG)
    slab(x0 + 0.02, x1 - 0.02, y0 + 0.02, y1 - 0.02, zc + 0.24, 0.24, FLAG, PLANK, ST); hs.cbox("roof", (m, 0, zc + 0.12), (7.4, 7.4, 0.24)); ties(x0, x1, y0, y1, zc - 0.12, 4)
    course(x0, x1, y0, y1, zc + 0.10, True)
    for ax, s, c, a, w in (("X", 1, x1, 0, y1 - y0), ("X", -1, x0, 0, y1 - y0), ("Y", 1, y1, m, x1 - x0), ("Y", -1, y0, m, x1 - x0)):
        on(ax, s, c, a, lambda: (strip(w - 0.6, zc + 0.30, 0.55, PN, 0.0, 0.05, 2.0), box((0.56, w, 0.12), at=(-0.20, 0, zc + 0.93), mat=ST), [prism([(-0.30, zc + 1.05), (0.30, zc + 1.05), (0, zc + 1.55)], 0.16, at=(-0.12, y, 0), mat=ST) for y in [(i - 2.5) * w / 7 for i in range(6)]]))
    put(M.glass_dome, (m, 0, zc + 0.24), 0, 0, 0.56); hs.cbox("dome", (m, 0, zc + 1.7), (3.6, 3.6, 3.0)); hs.light("dome", (m + 2.6, 0, zc + 2.4), 18, CYAN, 800)
    put(M.pipe_flask, (m, y1 + 0.16, 0), math.pi / 2, 0, 0.80); hs.cbox("flasks", (m, y1 + 0.35, 1.4), (0.9, 0.6, 1.6)); hs.light("flasks", (m, y1 + 0.8, 1.9), 7, CYAN, 400)
    base(x0, x1, y0, y1, (0, DW + 0.5)); shafts(x0, x1, y0, y1, zc + 0.9, 0.34, 2.4); wainscot(x0 + 0.4, x1 - 0.4, y0 + 0.4, y1 - 0.4, FL, (0, DW)); hs.steps(x1, 0, 2.2, 0.95, 2, ST, 0.36, CP); lamp(hs, x1, 1.25, 2.45, VI, VIOLET); lamp(hs, x1, -1.25, 2.45, VI, VIOLET)
    hs.light("inside", (m, 0, 2.9), 42, (0.85, 0.9, 1.0), 950); wallrunes(-0.6, 3.3, 28); finish(KIND, "House4", hs, 25000)


def house5():
    """a family's house as the city's homes: a ground storey of stone, an upper storey of oak and plaster standing out over it, an oriel, a slim spire on its ridge"""
    hs = House(FL); x0, x1, y0, y1 = -4.0, 2.4, -3.2, 3.2; zc = 3.65; m = (x0 + x1) / 2; Q = zc + 0.18
    shell(hs, S, x0, x1, y0, y1, {"all": zc + 0.20}, (0, DW, DH, "square"), {"front": [(s * 2.05, 1.15, 0.85, 1.85, "point") for s in (-1, 1)], "left": [(-2.3, 1.15, 0.85, 1.85, "point"), (0.7, 1.15, 0.85, 1.85, "point")], "right": [(-2.3, 1.15, 0.85, 1.85, "point"), (0.7, 1.15, 0.85, 1.85, "point")], "back": [(1.3, 1.15, 0.85, 1.85, "point")]}, 0.4, ST, ST, ST, FLAG)
    slab(x0 + 0.02, x1 - 0.02, y0 + 0.02, y1 - 0.02, zc + 0.16, 0.16, PLANK, PLANK, PLANK); hs.cbox("ceiling", (m, 0, zc + 0.08), (6.4, 6.4, 0.16)); ties(x0, x1, y0, y1, zc - 0.11, 4)
    for i in range(4):
        a = i * math.pi / 2; c, s = math.cos(a), math.sin(a)
        for y in (-1.5, 1.5): put(lambda: borrow(M, M.timber_storeys, "H_WallUp"), (m + 3.0 * c - y * s, 3.0 * s + y * c, Q), a)
        put(lambda: borrow(M, M.timber_storeys, "H_PillarUp"), (m + 3.0 * c - 3.0 * s, 3.0 * s + 3.0 * c, Q), a)
    for r, x in ((0, m + 3.0), (math.pi, m - 3.0)): put(lambda: borrow(M, M.timber_storeys, "H_GablePos"), (x, -1.5 if r == 0 else 1.5, Q + 3.0), r); put(lambda: borrow(M, M.timber_storeys, "H_GableNeg"), (x, 1.5 if r == 0 else -1.5, Q + 3.0), r)
    ze = Q + 3.16; steep(hs, "X", -3.0, 3.0, m - 3.36, m + 3.36, ze, ze + 3.0, 0.72, 0.28, n=7, top=1.4); hs.cbox("upper", (m, 0, Q + 1.5), (6.8, 6.8, 2.9))
    put(M.oriel, (m + 3.36, 0, Q + 0.62)); put(lambda: borrow(M, M.dressing, "Fleche"), (m - 1.2, 0, ze + 3.0), 0, 0, 0.62); chimney(hs, m - 2.0, 1.7, ze + 0.8, ze + 4.2)
    base(x0, x1, y0, y1, (0, DW + 0.5)); shafts(x0, x1, y0, y1, 3.55, 0.28, 0); wainscot(x0 + 0.4, x1 - 0.4, y0 + 0.4, y1 - 0.4, FL, (0, DW)); hs.steps(x1, 0, 2.2, 1.0, 2, ST, 0.36, CP); lamp(hs, x1, 1.22, 2.45); lamp(hs, x1, -1.22, 2.45); put(lambda: borrow(M, M.dressing, "BannerCopper"), (m + 3.3, 2.75, Q + 2.2), 0, 0, 0.62)
    hs.light("inside", (m, 0, 2.9), 42, WARM, 900); wallrunes(-0.8, 2.8, 35); finish(KIND, "House5", hs, 25000)


# ------------------------------------------------------------------------------------------------ the landmarks
def spires():
    s = 45.0 / 56.6; put(M.spire_minster, scale=s); box((9.2, 9.2, 1.1), at=(0, 0, v.DEEP), mat=ST); hs = House(0)
    for i in range(4):
        a = i * math.pi / 2
        for t in (-1, 1): p = Vector((*polar(4.25 * s, a), 0)) + Vector((-math.sin(a), math.cos(a), 0)) * t * 4.25 * s; put(lambda: runes_up(1.2, 10.4, 0.26, 0.0, CY if t > 0 else VI, 40 + i * 2 + t, 0.06), p + Vector((*polar(1.45 * s / 2 + 0.06, a), 0)), a)
    hs.moving += [dict(piece="SpireRing", at=(0, 0, 36.2), moves="turns about Z", rpm=1.5), dict(piece="SpireRing", at=(0, 0, 38.4), moves="turns about Z the other way, at 0.7 of its size", rpm=-2.5, scale=0.7)]
    hs.cbox("foot", (0, 0, 5.2), (8.6, 8.6, 12.4)); hs.cbox("shaft", (0, 0, 20.0), (6.2, 6.2, 18.0)); hs.cbox("point", (0, 0, 35.0), (2.6, 2.6, 13.0)); hs.light("door", (5.2, 0, 2.6), 60, WARM, 1400); hs.light("ring", (2.6, 0, 36.2), 90, CYAN, 2500); finish(KIND, "SpireGreat", hs, 60000)
    M.needle_ring(2.05, CY, 5); finish(KIND, "SpireRing", None, 6000, axis="Z")
    # (the lesser one: three eight-sided storeys, each within the pinnacles of the one under it, a point of copper)
    hs = House(0); ngon(8, 3.0, v.DEEP, 0.35); ngon(8, 2.7, 0.35, 0.6); oct_storey(2.4, 0.6, 7.0, 0.85, 3.6, GA, 1.3, 2.0, 8.2); strip_ring(8, 2.4, 6.75, 0.42, RN, 0.8, 0.05); oct_storey(1.9, 7.6, 5.2, 0.72, 3.2, GC, 1.1, 0.9, 6.2); strip_ring(8, 1.9, 7.98, 0.40, RN, 0.8, 0.04); oct_storey(1.45, 12.8, 4.2, 0.6, 2.5, GA, 0.9, 0.7, 4.6)
    M.around(8, 1.45, lambda: gablet(1.15, 16.9, 1.5, 0, 0.18, 2)); cone(8, 1.5, 17.1, 8.6, CU, 13, 0.24, rib=0.05, sag=0.09); star_finial(25.4, 2.7, 0.45); put(lambda: put(M.portal, scale=0.72), (2.42, 0, 0.35))
    for i in range(1, 8): put(lambda: runes_up(0.9, 2.3, 0.18, 0.03, CY if i % 2 else VI, i, 0.045), (*polar(2.4, TAU * i / 8), 0), TAU * i / 8)
    hs.moving.append(dict(piece="MinorRing", at=(0, 0, 20.6), moves="turns about Z", rpm=-2.0)); hs.cbox("foot", (0, 0, 3.0), (5.2, 5.2, 8.0)); hs.cbox("shaft", (0, 0, 12.0), (3.8, 3.8, 10.0)); hs.cbox("point", (0, 0, 21.0), (1.8, 1.8, 8.0)); hs.light("door", (3.8, 0, 2.2), 40, WARM, 1100); hs.light("ring", (2.2, 0, 20.6), 60, VIOLET, 1800); finish(KIND, "SpireMinor", hs, 60000)
    M.needle_ring(1.55, VI, 9); finish(KIND, "MinorRing", None, 6000, axis="Z")


def dome_tower():
    s = 0.78; put(M.dome_tower, scale=s); lathe([(0, v.DEEP), ((3.1 + 1.0) * s, v.DEEP), ((3.1 + 1.0) * s, 0.0)], mat=ST, seg=32); hs = House(0)
    for i in range(8): a = TAU * (i + 0.5) / 8; put(lambda: runes_up(1.0, 6.2, 0.17, 0.0, CY if i % 2 else VI, 60 + i, 0.045), (*polar((3.1 + 0.62 + 0.42) * s, a), 0), a)
    hs.cbox("foot", (0, 0, 3.0), (6.2, 6.2, 8.0)); hs.cbox("top", (0, 0, 15.0), (5.8, 5.8, 13.0)); hs.light("door", (5.0, 0, 2.4), 45, WARM, 1200); hs.light("lantern", (0, 0, 23.6), 60, WARM, 1800); finish(KIND, "DomeTower", hs, 60000)


def hall():
    """12 x 16 m with its steps: a hall of runes under a steep slate roof on pointed arches of stone, a rose of blue glass at either end, a circle alight in its floor, an orrery on its dais"""
    hs = House(0.30); fl = 0.30; x0, x1, y0, y1 = -8.4, 4.6, -5.7, 5.7; t = 0.5; ze, zr = 6.3, 14.2; g = (zr - ze) / 5.7; L = [(y0, ze + 0.05), (0, zr + 0.05), (y1, ze + 0.05)]

    class G(S):
        leaf = ["HallDoorL", "HallDoorR"]; pane = GC

        @classmethod
        def door(s, z, w, h, kind, tt):
            o = opening(0, z, w, h, kind); ring(o, 0.24, 0.30, at=(0.08, 0, 0), mat=ST); ring(o, 0.14, 0.10, at=(-tt - 0.02, 0, 0), mat=ST); box((0.40, w + 0.9, 0.18), at=(0.14, 0, z + h + 0.20), mat=ST, bevel=0.03); tympanum(w + 0.3, z + h + 0.38, 1.9, 0.02, VI, 9)
            for i in range(2): A = arch(w + 0.9 + i * 0.55, h + 2.75 + i * 0.32, h + 0.38, n=7, z=z); ring(A, 0.22, 0.34, at=(0.14 + 0.16 * i, 0, 0), mat=ST)
            gablet(w + 2.3, z + h + 0.9, 3.0, 0.32, 0.40, 5)
            for sd in (-1, 1): put(lambda: runes_up(z + 0.4, z + h - 0.1, 0.15, 0.0, VI, 5 + sd, 0.04), (0.235, sd * (w / 2 + 0.12), 0)); pinnacle(0.35, sd * (w / 2 + 1.35), v.DEEP, 0.5, 6.6, 4)
    W = [(x, 1.4, 1.15, 4.1, "point") for x in (-7.0, -4.2, -1.4, 1.4)]
    shell(hs, G, x0, x1, y0, y1, {"front": L, "back": L, "all": ze + 0.05}, (0, 2.2, 3.4, "square"), {"left": W, "right": W, "front": [(s * 3.35, 1.5, 0.95, 3.8, "point") for s in (-1, 1)] + [(0, 7.6, 2.3, 2.3, "circle")], "back": [(0, 6.6, 3.0, 3.0, "circle")] + [(s * 2.7, 1.4, 1.2, 4.4, "point") for s in (-1, 1)]}, t, ST, ST, ST, FLAG, room=(-3.55, x1 - t, -4.55, 4.55))          # (the room before the dais, between the shafts)
    steep(hs, "X", y0, y1, x0, x1, ze, zr, 0.30, 0.35, 0.18, 12, 2.2)
    for x in (-8.4 + 0.75, -5.6, -2.8, 0.0, 2.8, 4.6 - 0.75):          # (the pointed arches that carry the roof, on shafts by the walls)
        ring(arch(9.9, 12.4, 3.1, n=10, z=fl), 0.34, 0.42, at=(x, 0, 0), mat=ST)
        for s in (-1, 1): lathe([(0.26, fl), (0.26, fl + 0.18), (0.15, fl + 0.3), (0.13, 3.0), (0.26, 3.25), (0.26, 3.42)], at=(x, s * 4.88, 0), mat=ST, seg=8)
    for x in (-5.6, -2.8, 0.0, 2.8): [beam((x, s * 4.6, 6.35), (x, s * 2.9, 6.35), 0.22, 0.30) for s in (-1, 1)]
    beam((x0 + 0.2, 0, zr - 0.25), (x1 - 0.2, 0, zr - 0.25), 0.24, 0.34); [beam((x0 + 0.3, s * 3.0, zr - 3.0 * g - 0.16), (x1 - 0.3, s * 3.0, zr - 3.0 * g - 0.16), 0.2, 0.24) for s in (-1, 1)]
    wainscot(x0 + t, x1 - t, y0 + t, y1 - t, fl, (0, 2.2), 0.95); put(lambda: rune_circle(2.05, CY, 12, 8, 3, 0.0, 56, 0.05, 14), (0.6, 0, fl - 0.008), 0, FLAT)
    # (the dais and the orrery; two crystals on stands)
    for i, r in enumerate((2.0, 1.65)): put(lambda: ngon(8, r, fl + i * 0.16 - 0.02, fl + (i + 1) * 0.16, FLAG), (-5.7, 0, 0))
    put(lambda: M.orrery_base(0.66), (-5.7, 0, fl + 0.30)); Z = fl + 0.30 + 3.1 * 0.66 + 0.30; hs.moving += [dict(piece=f"OrreryArm{i}", at=(-5.7, 0, Z), moves="turns about its own Z, tilted %d degrees" % d, tilt=d, rpm=r) for i, d, r in ((0, 0, 6.0), (1, 24, -4.0), (2, -14, 2.0))]; hs.cbox("dais", (-5.7, 0, fl + 0.16), (3.6, 3.6, 0.32)); hs.cbox("orrery", (-5.7, 0, fl + 1.3), (1.6, 1.6, 2.4))
    for s in (-1, 1): put(lambda: (ngon(8, 0.32, fl, fl + 0.9), mould(8, 0.32, fl + 0.72, 0.2, 0.12), strip_ring(8, 0.32, fl + 0.3, 0.3, RN, 0.5)), (-7.1, s * 3.4, 0)); crystal(fl + 0.85, 1.3, 0.22, (-7.1, s * 3.4), VI if s > 0 else CY); hs.cbox("crystal", (-7.1, s * 3.4, fl + 0.9), (0.7, 0.7, 1.8)); hs.light("inside", (-6.6, s * 3.2, fl + 2.6), 26, VIOLET if s > 0 else CYAN, 900)
    # (outside: buttresses between the windows, the turrets of the front, a spire on the ridge)
    base(x0, x1, y0, y1, (0, 4.0)); [on("Y", s, y1 if s > 0 else y0, -2.0, lambda: strip(11.6, 5.72, 0.36, RN, 0.0, 0.05)) for s in (-1, 1)]; [box((x1 - x0, 0.2, 0.14), at=((x0 + x1) / 2, s * (5.7 + 0.08), 6.08), mat=ST) for s in (-1, 1)]
    for s in (-1, 1):
        for x in (-5.6, -2.8, 0.0): box((0.62, 1.1, 1.9 - v.DEEP), at=(x, s * 6.1, v.DEEP), mat=ST); box((0.62, 0.8, 5.7), at=(x, s * 5.95, 0), mat=ST); box((0.74, 1.2, 0.16), at=(x, s * 6.12, 1.86), mat=ST, bevel=0.05); box((0.72, 0.92, 0.18), at=(x, s * 5.98, 5.62), mat=ST, bevel=0.05); pinnacle(x, s * 6.02, 5.78, 0.5, 3.0, 3, cap=CU); hs.cbox("buttress", (x, s * 6.05, 2.5), (0.62, 1.0, 6.6))
    for sx, x in ((1, x1 - 0.1), (-1, x0 + 0.1)):
        for s in (-1, 1):
            R = 1.0 if sx > 0 else 0.62; H = 9.6 if sx > 0 else 7.6
            def tur():
                ngon(8, R, v.DEEP, H); nring(8, R, [(-0.05, v.DEEP), (0.18, v.DEEP), (0.18, 0.5), (-0.05, 0.8)]); mould(8, R, 5.9, 0.3, 0.14); mould(8, R, H - 0.3, 0.42, 0.28)
                if sx > 0: strip_ring(8, R, 6.35, 0.36, RN, 0.5, 0.05); M.around(8, R, lambda: lancet(0.42, 1.7, 7.1, 0, GA, 0, 0.08)); [put(lambda: lancet(0.36, 1.6, z, 0, GA, 0, 0.08), (*polar(R, a), 0), a) for z, a in ((1.6, 0.0), (3.7, 0.0), (2.6, s * math.pi / 2))]
                else: strip_ring(8, R, 6.4, 0.9, PN, 1.0)
                cone(8, R + 0.2, H + 0.1, 5.4 if sx > 0 else 3.2, CU, 9, 0.2, rib=0.035, sag=0.10, top=2.0 if sx > 0 else 1.2)
            put(tur, (x, s * 5.6, 0)); hs.cbox("turret", (x, s * 5.6, (H - 1) / 2), (R * 1.9, R * 1.9, H + 1))
    put(lambda: borrow(M, M.dressing, "Fleche"), (-2.0, 0, zr + 0.1), 0, 0, 0.95)
    hs.steps(x1, 0, 4.0, 1.6, 3, FLAG, 0.36, CP); [hs.light("outside", (x1 + 1.1, s * 2.55, 3.0), 26, VIOLET, 900) for s in (-1, 1)]; [put(lambda: M.wall_lamp(VI), (x1 + 0.4, s * 2.55, 3.4)) for s in (-1, 1)]
    hs.light("inside", (1.6, 0, 5.2), 70, WARM, 1500); hs.light("inside", (-4.4, 0, 6.2), 50, WARM, 1500); finish(KIND, "Hall", hs, 60000, inside=[-790, -520, 410, 520], dais={"at": [-570, 0, 62], "radius": 200})
    for i in range(3): put(lambda: M.orrery_arms(i), scale=0.62); finish(KIND, f"OrreryArm{i}", None, 6000, axis="Z")


# ------------------------------------------------------------------------------------------------ the square and the lanes
def circle():
    """a round pavement with runes alight in it, an obelisk at its middle; its point and three stones hang in the air (pieces of their own)"""
    hs = House(0); lathe([(3.75, v.DEEP), (3.75, 0.05), (3.60, 0.12), (0, 0.12)], mat=FLAG, seg=48, smooth=False); lathe([(3.74, -0.05), (3.80, -0.05), (3.80, 0.06), (3.70, 0.08)], mat=CP, seg=48, smooth=False); put(lambda: rune_circle(3.35, CY, 12, 10, 3, 0.0, 48, 0.07, 14), (0, 0, 0.115), 0, FLAT); put(M.obelisk, (0, 0, 0.12))
    for i in range(4): a = TAU * (i + 0.5) / 4; pinnacle(*polar(3.45, a), 0.05, 0.34, 1.8, 2, cap=CU)
    hs.moving += [dict(piece="Capstone", at=(0, 0, 7.05), moves="turns about Z, and floats up and down 12 cm", rpm=2.0)] + [dict(piece=f"FloatStone{i}", at=(*polar(2.25, 0.5 + TAU * i / 3), 2.7 + 0.5 * i), moves="floats up and down 15 cm, circles the obelisk", rpm=0.8) for i in range(3)]
    hs.cbox("floor", (0, 0, -0.44), (6.6, 6.6, 1.12)); hs.cbox("obelisk", (0, 0, 2.9), (1.7, 1.7, 5.8)); hs.light("runes", (1.9, 0, 1.4), 26, CYAN, 1000); hs.light("cap", (0, 0, 6.3), 26, CYAN, 1000); finish(KIND, "RuneCircle", hs, 6000)
    M.capstone(); finish(KIND, "Capstone", None, 6000, axis="Z")
    for i in range(3): M.float_shard(i); finish(KIND, f"FloatStone{i}", None, 6000, axis="Z")


def lamp_():
    M.lamp_post(AM, CY); lathe([(0, v.DEEP), (0.34, v.DEEP), (0.34, -0.25), (0, -0.25)], mat=ST, seg=10); hs = House(0); hs.cbox("post", (0, 0, 1.6), (0.5, 0.5, 5.2)); hs.light("lamp", (0, 0, 4.05), 45, WARM, 1300); hs.light("lamp", (0, 0.62, 3.1), 14, CYAN, 700); hs.light("lamp", (0, -0.62, 3.1), 14, CYAN, 700); finish(KIND, "LampPost", hs, 6000)


def banner():
    hs = House(0); ngon(8, 0.42, v.DEEP, 0.32); ngon(8, 0.30, 0.32, 0.75); strip_ring(8, 0.30, 0.42, 0.24, RN, 0.5); lathe([(0.10, 0.7), (0.07, 1.0), (0.055, 6.2), (0.10, 6.26), (0, 6.3)], mat=IR, seg=10); finial(6.24, 1.1, 0.11); tube([(0, -0.72, 5.9), (0, 0.72, 5.9)], 0.032, BR, 8)
    for s in (-1, 1): lathe([(0, -0.09), (0.06, -0.03), (0.06, 0.03), (0, 0.14)], at=(0, s * 0.74, 5.9), mat=BR, seg=8); put(lambda: M.scroll((0, 0, 5.3), (0.42, 0, 5.78), 0.018, 1.0, 0.09), rot=s * math.pi / 2)
    pennant(1.2, 4.2, 0.10, 5.88, BA); put(lambda: pennant(1.2, 4.2, 0.10, 5.88, BA), rot=math.pi); hs.cbox("post", (0, 0, 2.8), (0.5, 0.5, 7.6)); finish(KIND, "BannerPost", hs, 6000)


def cone_tower(R, H, h, top=1.4, pane=GA):
    """an eight-sided gate's tower about the axis"""
    ngon(8, R, v.DEEP, H); nring(8, R, [(-0.05, v.DEEP), (0.14, v.DEEP), (0.14, 0.42), (-0.05, 0.62)]); strip_ring(8, R, 2.5, 1.1, PN, 1.0, 0.04); mould(8, R, 2.3, 0.2, 0.10); mould(8, R, H - 0.25, 0.36, 0.24); M.around(4, R, lambda: lancet(R * 0.42, 1.0, H - 1.5, 0, pane, 0, 0.06)); strip_ring(8, R, H - 1.95, 0.24, RN, 0.5, 0.04); cone(8, R + 0.18, H + 0.08, h, CU, 5, 0.14, rib=0.025, sag=0.10, top=top)


def walls():
    hs = House(0); box((0.55, 4.0, 3.75), at=(0, 0, v.DEEP), mat=ST); box((0.80, 4.0, 1.42), at=(0, 0, v.DEEP), mat=ST)
    for r in (0, math.pi): put(lambda: (strip(3.9, 0.80, 1.35, PN, 0.275, 0.05, 1.4), strip(3.9, 2.28, 0.28, RN, 0.275, 0.05), box((0.12, 4.0, 0.07), at=(0.32, 0, 2.18), mat=ST), box((0.12, 4.0, 0.07), at=(0.32, 0, 2.58), mat=ST), box((0.08, 4.0, 0.06), at=(0.42, 0, 0.42), mat=ST)), rot=r)
    prism([(-0.40, 2.70), (0.40, 2.70), (0.12, 2.98), (-0.12, 2.98)], 4.0, mat=ST, axis="Y"); [prism([(-0.26, 2.75), (0.26, 2.75), (0, 3.2)], 0.30, at=(0, y, 0), mat=ST) for y in (-1.0, -0.33, 0.33, 1.0, 1.66)]
    y = -1.72; put(lambda: (ngon(8, 0.44, v.DEEP, 2.95), nring(8, 0.44, [(-0.05, v.DEEP), (0.10, v.DEEP), (0.10, 0.42), (-0.05, 0.56)]), mould(8, 0.44, 2.75, 0.24, 0.12)), (0, y, 0)); pinnacle(0, y, 2.95, 0.5, 1.9, 3, cap=CU); hs.cbox("wall", (0, 0, 1.1), (0.8, 4.0, 4.2)); finish(KIND, "Wall", hs, 6000, module=400)
    hs = House(0)
    for s in (-1, 1): put(lambda: cone_tower(0.92, 6.0, 3.4), (0, s * 3.95, 0)); hs.cbox("tower", (0, s * 3.95, 2.5), (1.8, 1.8, 7.0)); lamp(hs, 0.62, s * 3.32, 3.2, AM, WARM, 0.8, 26)

    B = [(-3.05, 4.7)] + [(-3.05 + 6.1 * i / 12, 4.7 + 1.0 * (1 - abs(i / 6 - 1) ** 1.6)) for i in range(1, 12)] + [(3.05, 4.7)]; prism(B + [(3.05, 5.65), (0, 7.0), (-3.05, 5.65)], 0.55, mat=ST); ring(B, 0.14, 0.72, mat=ST); ring([(-3.05, 5.65), (0, 7.0), (3.05, 5.65)], 0.12, 0.70, mat=CP); crockets([((0, s * (3.05 - 3.05 * t), 5.75 + 1.35 * t), (0, s * 0.45, 1), 0.2) for s in (-1, 1) for t in (0.2, 0.4, 0.6, 0.8)]); star_finial(7.0, 1.5, 0.30)
    hs.cbox("beam", (0, 0, 5.8), (0.6, 6.0, 1.2)); [put(lambda: rune_circle(0.40, VI, 9, 6, 2, 0.0, 28, 0.03, 8), (sx * 0.30, 0, 6.18), 0 if sx > 0 else math.pi) for sx in (-1, 1)]; finish(KIND, "Gate", hs, 9000, opening=600, clear_height=470, leaves={"GateLeafL": v.ue((0, -3.0, 0)), "GateLeafR": v.ue((0, 3.0, 0))})
    for nm, s in (("GateLeafL", 1), ("GateLeafR", -1)):
        w = 2.96; Y = lambda a: s * a; box((0.10, w, 2.9), at=(0, Y(w / 2 + 0.01), 0.10), mat=PLANK); [box((0.16, w, 0.16), at=(0, Y(w / 2 + 0.01), z), mat=IR) for z in (0.14, 1.0, 2.78)]; [box((0.17, 0.16, 3.0), at=(0, Y(a), 0.08), mat=IR) for a in (0.10, w - 0.08)]
        for i in range(6): lathe([(0.05, 0), (0.035, 0.12), (0.06, 0.18), (0, 0.42)], at=(0, Y(0.25 + i * (w - 0.5) / 5), 3.0), mat=IR, seg=6)
        for sx in (-1, 1): put(lambda: (disc_ring(0.66, 0.74, 0, 0.05, BR, 32), rune_circle(0.62, CY, 14, 8, 3, 0.0, 32, 0.03, 10)), (sx * 0.062, Y(w / 2), 1.92), 0 if sx > 0 else math.pi)
        finish(KIND, nm, None, 6000, hinge="at the pivot, on the lane's ground", width=round(-s * 300))


def lane_arch():
    """a pointed arch of stone over a lane of 6 m, 5.6 m clear at its middle (4.5 m 1.5 m to either side of it)"""
    hs = House(0); A = arch(6.0, 5.65, 2.0, n=8, z=0.0); O = [(-3.0, v.DEEP)] + [p for p in A if p[1] > 0.01] + [(3.0, v.DEEP)]; prism(O + [(3.95, v.DEEP), (3.95, 5.7), (0, 7.4), (-3.95, 5.7), (-3.95, v.DEEP)], 0.8, mat=ST); ring(O[1:-1], 0.20, 0.96, mat=ST); ring([(-4.0, 5.72), (0, 7.45), (4.0, 5.72)], 0.14, 1.0, mat=CP)
    crockets([((0, s * 4.0 * (1 - t), 5.86 + 1.73 * t), (0, s * 0.45, 1), 0.24) for s in (-1, 1) for t in (0.12, 0.28, 0.44, 0.60, 0.76, 0.9)]); star_finial(7.45, 1.6, 0.32)
    for s in (-1, 1): box((1.25, 1.15, 1.45), at=(0, s * 3.55, v.DEEP), mat=ST, bevel=0.05); box((1.1, 1.05, 4.2), at=(0, s * 3.55, 0.3), mat=ST); pinnacle(0, s * 3.55, 4.5, 0.86, 4.2, 4, cap=CU); hs.cbox("post", (0, s * 3.55, 1.8), (1.1, 1.1, 5.6)); [put(lambda: runes_up(0.7, 3.4, 0.19, 0.0, CY if s > 0 else VI, 7 + s, 0.045), (sx * 0.57, s * 3.55, 0), 0 if sx > 0 else math.pi) for sx in (-1, 1)]
    for sx in (-1, 1): put(lambda: rune_circle(0.42, CY, 9, 6, 2, 0.0, 28, 0.03, 8), (sx * 0.42, 0, 6.42), 0 if sx > 0 else math.pi); hs.light("lamp", (sx * 0.9, 0, 5.9), 12, CYAN, 700)
    hs.cbox("beam", (0, 0, 6.3), (0.8, 5.0, 1.1)); finish(KIND, "Arch", hs, 6000, clear_height=565, lane=600)


def bench():
    hs = House(0); box((0.52, 2.0, 0.12), at=(0, 0, 0.38), mat=ST, bevel=0.03); [box((0.40, 0.24, 0.80), at=(0, s * 0.74, -0.42), mat=ST, bevel=0.03) for s in (-1, 1)]
    for s, w, h in ((-0.64, 0.62, 0.62), (0, 0.66, 0.86), (0.64, 0.62, 0.62)): A = arch(w, h, h - w * 0.72, n=4, z=0.46); prism(A, 0.10, at=(-0.22, s, 0), mat=ST); ring(A, 0.05, 0.14, at=(-0.22, s, 0), mat=ST)
    strip(1.9, 0.52, 0.18, RN, -0.17, 0.02); put(lambda: rune_circle(0.17, CY, 3, 5, 2, 0.0, 20, 0.014, 6), (-0.155, 0, 0.90)); [pinnacle(-0.22, s * 0.98, 0.40, 0.15, 1.0, 2) for s in (-1, 1)]
    hs.cbox("bench", (0, 0, 0.25), (0.52, 2.0, 0.5)); hs.cbox("back", (-0.22, 0, 0.8), (0.12, 2.0, 0.7)); finish(KIND, "Bench", hs, 6000, seat=50, faces="+X")


def clutter():
    """a mage's yard: a table with flasks alight, a crate of crystals, tall books, a rune stone against a post, a violet brazier"""
    hs = House(0); box((0.72, 1.5, 0.08), at=(-0.75, -0.2, 0.74), mat=PLANK); [box((0.10, 0.10, 1.0), at=(-0.75 + a * 0.28, -0.2 + b * 0.65, -0.26), mat=PLANK) for a in (-1, 1) for b in (-1, 1)]; M.flask((-0.70, -0.62, 0.86), 0.16, 0.56, CY); M.flask((-0.86, -0.25, 0.86), 0.13, 0.46, VI)
    for i, (w, d, h, m, r) in enumerate(((0.32, 0.42, 0.09, CP, 0.1), (0.28, 0.38, 0.08, BA, -0.15), (0.26, 0.34, 0.07, CU, 0.3), (0.22, 0.30, 0.06, IR, -0.1))): box((w, d, h), at=(-0.70, 0.25, 0.82 + (0, 0.09, 0.17, 0.24)[i]), mat=m, rot=(0, 0, r), bevel=0.01)
    for s in (-1, 1): box((0.95, 0.06, 0.55), at=(0.45, -1.0 + s * 0.42, 0), mat=PLANK); box((0.06, 0.90, 0.55), at=(0.45 + s * 0.45, -1.0, 0), mat=PLANK)
    box((0.9, 0.84, 0.30), at=(0.45, -1.0, 0.0), mat=PLANK); R = random.Random(6); [crystal(0.26, R.uniform(0.35, 0.75), R.uniform(0.06, 0.11), (0.45 + R.uniform(-0.3, 0.3), -1.0 + R.uniform(-0.28, 0.28)), (GC, CY, GC, VI)[i % 4], (R.uniform(0.0, 0.45), R.uniform(0, 6))) for i in range(9)]
    put(lambda: (box((0.22, 0.95, 1.7), at=(0, 0, -0.1), mat=ST, bevel=0.06), put(lambda: rune_circle(0.36, CY, 21, 7, 3, 0.0, 28, 0.028, 8), (0.125, 0, 0.95))), (-0.35, 1.25, 0), -0.25, -0.16)
    lathe([(0.34, -0.05), (0.30, 0.05), (0.08, 0.16), (0.07, 0.62), (0.36, 0.82), (0.40, 0.92), (0.33, 0.92), (0, 0.80)], at=(0.85, 0.55, 0), mat=CP, seg=12); lathe([(0, 0.84), (0.30, 0.88), (0.22, 1.02), (0.08, 1.30), (0, 1.42)], at=(0.85, 0.55, 0), mat=VI, seg=7, smooth=False)
    hs.cbox("table", (-0.75, -0.2, 0.42), (0.72, 1.5, 0.84)); hs.cbox("crate", (0.45, -1.0, 0.3), (0.95, 0.9, 0.6)); hs.cbox("stone", (-0.45, 1.25, 0.75), (0.5, 0.95, 1.6)); hs.cbox("brazier", (0.85, 0.55, 0.45), (0.6, 0.6, 0.95)); hs.light("brazier", (0.85, 0.55, 1.5), 10, VIOLET, 500); finish(KIND, "YardClutter", hs, 6000)


def well():
    hs = House(0); nring(8, 0.0, [(0.78, v.DEEP), (1.15, v.DEEP), (1.15, 0.18), (1.05, 0.26), (1.05, 0.78), (1.18, 0.84), (1.18, 0.96), (0.74, 0.96), (0.78, 0.84), (0.78, v.DEEP)]); strip_ring(8, 1.05, 0.38, 0.30, RN, 0.6); lathe([(0, 0.22), (0.86, 0.22), (0.86, 0.26), (0, 0.26)], mat="water", seg=8); put(lambda: disc_ring(0.60, 0.66, 0, 0.03, CY, 24), (0, 0, 0.27), 0, FLAT)
    for i in range(4): a = TAU * (i + 0.5) / 4; pinnacle(*polar(1.08, a), 0.9, 0.24, 2.5, 2, cap=CU)
    for i in range(4): put(lambda: ring(arch(1.28, 1.5, 0.75, n=5, z=0.96), 0.12, 0.16, mat=ST), (*polar(0.80, TAU * i / 4), 0), TAU * i / 4)
    ngon(4, 0.98, 2.50, 2.68); put(lambda: cone(4, 0.98, 2.68, 2.2, CU, 5, 0.16, rib=0.03, sag=0.08, top=1.2)); tube([(0, -0.80, 2.05), (0, 0.80, 2.05)], 0.05, BR, 8); tube([(0.06, 0, 2.05), (0.06, 0, 1.35)], 0.016, IR, 5); lathe([(0, 0), (0.14, 0), (0.19, 0.32), (0.17, 0.32), (0.13, 0.05), (0, 0.05)], at=(0.06, 0, 1.02), mat=CP, seg=12)
    hs.cbox("well", (0, 0, -0.02), (2.15, 2.15, 1.96)); hs.cbox("roof", (0, 0, 3.2), (1.8, 1.8, 1.2)); hs.light("water", (0, 0, 0.9), 8, CYAN, 500); finish(KIND, "Well", hs, 6000)


def wagon():
    """a crystal carter's wagon: dark planks bound in copper, brass wheels, shards packed in it, a cyan lantern on a crook; its shafts toward +X"""
    from village32_forge import wheel
    hs = House(0)
    for x, r in ((-0.80, 0.56), (0.80, 0.48)): [wheel(x, s * 0.82, r, 0.10, 8, BR, CP) for s in (-1, 1)]; tube([(x, -0.82, r), (x, 0.82, r)], 0.045, IR, 6)
    box((2.6, 1.3, 0.10), at=(0, 0, 0.78), mat=PLANK); [box((2.6, 0.07, 0.60), at=(0, s * 0.62, 0.88), mat=PLANK) for s in (-1, 1)]; [box((0.07, 1.3, 0.60), at=(s * 1.27, 0, 0.88), mat=PLANK) for s in (-1, 1)]; [box((2.72, 0.12, 0.07), at=(0, s * 0.62, 1.46), mat=CP) for s in (-1, 1)]; [box((0.12, 1.36, 0.07), at=(s * 1.27, 0, 1.46), mat=CP) for s in (-1, 1)]; [box((0.10, 0.10, 0.66), at=(a * 1.27, b * 0.62, 0.84), mat=CP) for a in (-1, 1) for b in (-1, 1)]
    for s in (-1, 1): on("Y", s, s * 0.655, 0, lambda: strip(2.35, 1.02, 0.28, RN, 0.0, 0.025))
    R = random.Random(12); box((2.45, 1.15, 0.38), at=(0, 0, 0.88), mat=PLANK); [crystal(1.2, R.uniform(0.45, 1.05), R.uniform(0.09, 0.16), (-0.95 + i * 0.17, R.uniform(-0.35, 0.35)), (GC, GC, CY, GC, VI)[i % 5], (R.uniform(0.05, 0.5), R.uniform(0, 6))) for i in range(12)]
    tube([(-1.25, 0.60, 1.4), (-1.27, 0.62, 2.35), (-1.50, 0.64, 2.62), (-1.72, 0.66, 2.50)], 0.026, IR, 6); put(lambda: M.lamp_head(CY), (-1.72, 0.66, 1.78), scale=0.7); hs.light("lamp", (-1.72, 0.66, 1.95), 10, CYAN, 500)
    for s in (-1, 1): tube([(1.25, s * 0.45, 0.80), (2.0, s * 0.42, 0.74), (3.0, s * 0.36, 0.64)], 0.042, PLANK, 6); tube([(2.2, s * 0.41, 0.0), (2.2, s * 0.41, 0.72)], 0.025, IR, 5)
    tube([(2.9, -0.42, 0.65), (2.9, 0.42, 0.65)], 0.035, CP, 6); hs.cbox("wagon", (0, 0, 0.95), (2.7, 1.8, 1.9)); finish(KIND, "Wagon", hs, 6000)


def square(): village32_paving.square(KIND)
def path(): village32_paving.path(KIND)


PIECES = {"Door": doors, "HallDoorL": hall_doors, "House1": house1, "House2": house2, "House3": house3, "House4": house4, "House5": house5, "SpireGreat": spires, "SpireMinor": spires, "DomeTower": dome_tower, "Hall": hall, "RuneCircle": circle, "LampPost": lamp_, "BannerPost": banner, "Wall": walls, "Arch": lane_arch, "Bench": bench, "YardClutter": clutter, "Well": well, "Wagon": wagon, "Square": square, "Path": path}
ALWAYS = ["Door", "HallDoorL"]; GROUND = "flag_arcane"
SCENE = [("Square", 2, 0, 0), ("Path", 12.55, -2.30, -12.3), ("Path", 16.46, -3.15, -12.3), ("Path", 20.37, -4.00, -12.3), ("House1", -17, -14, 0), ("House2", -17, -1, 0), ("House3", -17, 13, 0), ("House4", 0, -25, 90), ("House5", 12, -25, 90), ("House2", 25, -25, 90), ("House5", 2, 27, -90), ("House3", 15, 27, -90),
         ("Hall", 34, -7, 180), ("SpireGreat", 42, 14, 180), ("SpireMinor", 28, 34, 200), ("DomeTower", -30, 30, -45), ("RuneCircle", 2, 0, 0), ("Well", 12, 11, 30), ("Wagon", 14, -11, 200), ("YardClutter", 19, -15, 160), ("Bench", -4.5, 5.5, -60), ("Bench", -4.5, -5.5, 60), ("BannerPost", 22, 0.5, 180), ("BannerPost", 22, -14.5, 180), ("Arch", 24, 11, 0)] + [("LampPost", x, y, a) for x, y, a in ((-8, 4, 90), (7, -11, 0), (8, 13, 0), (18, -3, 90))] + [("Wall", -30, -18 + 4 * i, 180) for i in range(3)] + [("Gate", -30, 1.0, 180)] + [("Wall", -30, 8.0 + 4 * i, 180) for i in range(3)]
PEOPLE = [(-6, -3, 20), (8, 4, 200), (22, -7, 180), (-22, 1, 0), (9, -16, 90)]
EYES = [((-10.5, 8.2, 2.0), (32, 1, 11), 20), ((-46, -44, 30), (10, 0, 5), 30), ((-9, -9, 2.0), (34, 10, 12), 20)]
