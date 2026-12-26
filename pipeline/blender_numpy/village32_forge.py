"""The forge village (village32.py forge): after Ashenreach: sooty brick, black riveted iron, copper; saw-tooth, barrel and gabled iron roofs, stacks,
pipes, gauges, gear trims, windows lit by furnaces. Front +X, metres; see village32_kit.py."""
import math, random
from mathutils import Matrix, Vector
import village32_kit as v
import village32_paving
from village32_kit import F, House, beam, borrow, finish, gable, glass, hip, k, on, opening, plate, put, shell, slab, vault, wall
from forge31 import AMBER, BRASS, BRICK, COPPER, GLOW, IRON, MOLTEN, ROOF, WIN, bars, cap, chain, drum, gauge, handwheel, hoop, lantern, lathe, pipe, railing, rivet_line, rivets, rod, stack, turned, window
from kit31 import box, prism, ring, tube

KIND = "Forge"; FL = 0.24; DW, DH = 1.30, 2.40; TAU = 2 * math.pi; PLANK = "wharf_plank"
WARM, LAMPC, HEARTH = (1.0, 0.62, 0.30), (1.0, 0.72, 0.42), (1.0, 0.40, 0.12)


class S:
    """the forge's way with a window and a doorway"""
    leaf = "Door"

    @staticmethod
    def win(z, w, h, kind, t):
        glass(z, w, h, kind, -t * 0.5, WIN)
        if kind == "circle":
            for x, d, m in ((-0.03, 0.12, BRASS), (-t - 0.05, 0.08, IRON)): turned([(w / 2, 0), (w / 2 + 0.11, 0), (w / 2 + 0.11, d * 0.6), (w / 2 + 0.06, d), (w / 2, d), (w / 2, 0)], (x, 0, z + w / 2), "X", m, 20)
            rivets([((0.05, (w / 2 + 0.085) * math.cos(a), z + w / 2 + (w / 2 + 0.085) * math.sin(a)), (1, 0, 0)) for a in [TAU * i / 8 for i in range(8)]], 0.02, BRASS); return
        o = opening(0, z, w, h, kind); ring(o, 0.10, 0.16, at=(0.02, 0, 0), mat=IRON); ring(o, 0.07, 0.07, at=(-t - 0.01, 0, 0), mat=IRON); box((0.30, w + 0.36, 0.09), at=(0.05, 0, z - 0.09), mat=IRON); box((0.16, w + 0.24, 0.06), at=(-t - 0.05, 0, z - 0.06), mat=IRON)
        if kind == "square": box((0.12, w + 0.46, 0.18), at=(0.06, 0, z + h + 0.08), mat=IRON); rivets(rivet_line((0.12, -w / 2 - 0.2, z + h + 0.17), (0.12, w / 2 + 0.2, z + h + 0.17), 6, (1, 0, 0)), 0.028, COPPER)

    @staticmethod
    def door(z, w, h, kind, t):
        o = opening(0, z, w, h, kind); ring(o, 0.17, 0.14, at=(0.03, 0, 0), mat=IRON); ring(o, 0.10, 0.08, at=(-t - 0.01, 0, 0), mat=IRON); box((0.10, w + 0.5, 0.14), at=(0.06, 0, z + h + 0.17), mat=COPPER)
        R = [q for s in (-1, 1) for q in rivet_line((0.10, s * (w / 2 + 0.085), z + 0.1), (0.10, s * (w / 2 + 0.085), z + h), 8, (1, 0, 0))]; rivets(R, 0.032)


def corners(x0, x1, y0, y1, z1, z0=v.DEEP, w=0.42, m=IRON, rv=True):
    """riveted iron angles up a building's corners"""
    for sx, x in ((-1, x0), (1, x1)):
        for sy, y in ((-1, y0), (1, y1)):
            bars([((x + sx * 0.02, y - sy * (w / 2 - 0.05), z0), (x + sx * 0.02, y - sy * (w / 2 - 0.05), z1), 0.08, w), ((x - sx * (w / 2 - 0.05), y + sy * 0.02, z0), (x - sx * (w / 2 - 0.05), y + sy * 0.02, z1), w, 0.08)], m)
            if rv: rivets(rivet_line((x + sx * 0.06, y - sy * 0.24, 0.1), (x + sx * 0.06, y - sy * 0.24, z1), max(3, int(z1 / 0.55)), (sx, 0, 0)) + rivet_line((x - sx * 0.24, y + sy * 0.06, 0.1), (x - sx * 0.24, y + sy * 0.06, z1), max(3, int(z1 / 0.55)), (0, sy, 0)), 0.03)


def band(x0, x1, y0, y1, z, h=0.16, out=0.06, m=IRON, gap=None):
    """an iron band round the four walls; gap: (y, w) left open in the front (the doorway)"""
    Y = [(y0 - out, y1 + out)] if gap is None else [(y0 - out, gap[0] - gap[1] / 2), (gap[0] + gap[1] / 2, y1 + out)]
    for a, b in Y: box((out + 0.03, b - a, h), at=(x1 + out / 2 - 0.015, (a + b) / 2, z), mat=m)
    box((out + 0.03, y1 - y0 + 2 * out, h), at=(x0 - out / 2 + 0.015, (y0 + y1) / 2, z), mat=m)
    for y, s in ((y0, -1), (y1, 1)): box((x1 - x0, out + 0.03, h), at=((x0 + x1) / 2, y + s * (out / 2 - 0.015), z), mat=m)


def plinth(x0, x1, y0, y1, gap): band(x0, x1, y0, y1, v.DEEP, 1.0 + 0.36, 0.09, IRON, gap); band(x0, x1, y0, y1, 0.36, 0.06, 0.13, ROOF, gap)


def door_lamp(hs, x1, y, z=2.35, side=1, off=1.05):
    """a lantern on a bracket beside the doorway"""
    yy = y + side * off; tube([(x1 - 0.02, yy, z + 0.35), (x1 + 0.22, yy, z + 0.52), (x1 + 0.42, yy, z + 0.46), (x1 + 0.45, yy, z + 0.33)], 0.025, IRON, 6); rod((x1 - 0.02, yy, z + 0.05), (x1 + 0.2, yy, z + 0.5), 0.018, IRON, 5); turned([(0, 0), (0.10, 0), (0.10, 0.05), (0, 0.05)], (x1, yy, z + 0.35), "X", BRASS, 10); lantern((x1 + 0.45, yy, z - 0.22), 0.56); hs.light("outside", (x1 + 0.45, yy, z + 0.02), 22, LAMPC, 700)


def hood(x1, y, z, w=2.2, d=1.05):
    """a sheet-iron awning over the doorway on two brackets"""
    vault("X", y - w / 2, y + w / 2, x1 - 0.05, x1 + d, [(y - w / 2 + w * i / 10, z + 0.42 * math.sin(math.pi * i / 10)) for i in range(11)], 0.05, ROOF, COPPER, COPPER)
    for s in (-1, 1): yy = y + s * (w / 2 - 0.10); bars([((x1, yy, z + 0.02), (x1 + d, yy, z + 0.02), 0.07, 0.07), ((x1 + 0.02, yy, z - 0.75), (x1 + d * 0.85, yy, z), 0.055, 0.055)])


def trim_gear(x, y, z, R, n=18, m=COPPER, spokes=6, w=0.14):
    """a gear standing on a wall as its trim"""
    put(lambda: F.gear(R, n, w, m, spokes), (x + w * 0.75, y, z))


def ties(x0, x1, y0, y1, z, n, h=0.20, w=0.14, m=PLANK, axis="Y"):
    for i in range(n):
        f = (i + 0.5) / n
        beam((x0 + (x1 - x0) * f, y0 + 0.1, z), (x0 + (x1 - x0) * f, y1 - 0.1, z), w, h, m) if axis == "Y" else beam((x0 + 0.1, y0 + (y1 - y0) * f, z), (x1 - 0.1, y0 + (y1 - y0) * f, z), w, h, m)


def inside_pipes(x0, x1, y, z=2.62, s=1):
    """two mains along a wall inside, over a head's height, with a wheel and a gauge"""
    pipe([(x0 + 0.38, y - s * 0.16, 3.05), (x0 + 0.38, y - s * 0.16, z), (x1 - 0.5, y - s * 0.16, z)], 0.07, COPPER, 8); rod((x0 + 0.36, y - s * 0.14, z + 0.24), (x1 - 0.36, y - s * 0.14, z + 0.24), 0.045, IRON, 8)
    X = (x0 + x1) / 2; handwheel(0.13, (X + 0.8, y - s * 0.34, z), "Y"); gauge((X - 0.7, y - s * 0.03, z - 0.30), 0.12, -s * math.pi / 2)


def iron_door():
    """the leaf, its hinge's line at the pivot, running along +Y (Unreal's -Y), its outer face at x 0"""
    w, h = DW - 0.02, DH - 0.02; box((0.07, w - 0.02, h - 0.02), at=(-0.045, w / 2, 0.01), mat=PLANK)
    for z in (0.02, 0.92, h - 0.22): box((0.095, w - 0.02, 0.18), at=(-0.045, w / 2, z), mat=IRON)
    for y in (0.08, w - 0.09): box((0.09, 0.14, h - 0.02), at=(-0.045, y, 0.01), mat=IRON)
    R = [q for x, s in ((0.003, 1), (-0.093, -1)) for z in (0.11, 1.01, h - 0.13) for q in rivet_line((x, 0.05, z), (x, w - 0.05, z), 7, (s, 0, 0))]; rivets(R, 0.026, COPPER)
    for z in (0.35, h - 0.45): rod((-0.02, 0.012, z - 0.09), (-0.02, 0.012, z + 0.09), 0.022, BRASS, 6)
    for x, s in ((0.0, 1), (-0.09, -1)): turned([(0, 0), (0.07, 0), (0.07, 0.012), (0, 0.012)], (x, w - 0.16, 1.12), (s, 0, 0), BRASS, 10); tube([(x + s * 0.01, w - 0.16 + 0.055 * math.cos(a), 1.06 + 0.055 * math.sin(a)) for a in [TAU * i / 10 for i in range(11)]], 0.011, BRASS, 5, caps=False)
    prism(opening(0, 0, 0.5, 0.42, "square"), 0.10, at=(-0.045, w / 2, 1.62), mat=IRON); uvp = prism(opening(0, 0, 0.40, 0.32, "square"), 0.115, at=(-0.045, w / 2, 1.67), mat=WIN); k.uv_panel(uvp, w / 2 - 0.2, w / 2 + 0.2, 1.2, 2.2)
    bars([((x, w / 2 + d, 1.67), (x, w / 2 + d, 1.99), 0.02, 0.02) for x in (0.02, -0.11) for d in (-0.1, 0.0, 0.1)])
    v.LEAF["Door"] = finish(KIND, "Door", None, 3000, leaf={"width": round(DW * 100), "height": round(DH * 100), "hinge": "at the pivot; the leaf runs along Unreal's -Y (a width below zero in 916's way), its outer face looks +X; open is yaw +90"})


# ------------------------------------------------------------------------------------------------ the houses
def house1():
    """a worker's cottage: a gable of sooty brick with a gear in it, a tall stack at its side, a barrel of copper on its flank"""
    hs = House(FL); x0, x1, y0, y1 = -3.7, 2.9, -3.2, 3.2; ze, zr = 3.35, 5.85; g = lambda y: ze + (zr - ze) * (1 - abs(y) / 3.2) + 0.05; L = [(y0, ze + 0.05), (0, zr + 0.05), (y1, ze + 0.05)]; dy = 0.55
    shell(hs, S, x0, x1, y0, y1, {"front": L, "back": L, "all": ze + 0.05}, (dy, DW, DH, "square"), {"front": [(-1.75, 1.15, 0.95, 1.45, "round"), (0, 4.0, 0.95, 0.95, "circle")], "left": [(-1.9, 1.15, 0.95, 1.4, "square"), (1.1, 1.15, 0.95, 1.4, "square")], "right": [(0.9, 1.15, 0.95, 1.4, "square")], "back": [(1.5, 1.2, 0.85, 1.35, "round")]})
    gable("X", y0, y1, x0, x1, ze, zr, 0.5, 0.4); hs.roof_box("X", y0 - 0.5, 0, x0 - 0.4, x1 + 0.4, ze - 0.39, zr); hs.roof_box("X", 0, y1 + 0.5, x0 - 0.4, x1 + 0.4, zr, ze - 0.39)
    ties(x0, x1, y0, y1, 3.42, 3, 0.2, 0.16); bars([((x0 + (x1 - x0) * (i + 0.5) / 3, 0, 3.5), (x0 + (x1 - x0) * (i + 0.5) / 3, 0, zr - 0.02), 0.13, 0.13) for i in range(3)], PLANK); beam((x0 + 0.1, 0, zr - 0.12), (x1 - 0.1, 0, zr - 0.12), 0.14, 0.2)
    plinth(x0, x1, y0, y1, (dy, DW + 0.34)); corners(x0, x1, y0, y1, ze - 0.42); hs.steps(x1, dy, 2.0, 0.85, 2, "cobble_soot", 0.36, IRON)
    # (the gable's iron: its verge, a collar band; the ridge's cap)
    for s in (-1, 1): beam((x1 + 0.42, s * 3.62, ze - 0.24), (x1 + 0.42, 0, zr + 0.12), 0.07, 0.24, IRON); beam((x0 - 0.42, s * 3.62, ze - 0.24), (x0 - 0.42, 0, zr + 0.12), 0.07, 0.24, IRON)
    beam((x0 - 0.42, 0, zr + 0.22), (x1 + 0.42, 0, zr + 0.22), 0.34, 0.09, COPPER); band(x0, x1, y0, y1, ze - 0.55, 0.16, 0.05)
    trim_gear(x1 + 0.40, 0, zr + 0.16, 0.42, 12, BRASS, 5, 0.10); hood(x1, dy, 2.92, 2.1, 0.95); door_lamp(hs, x1, dy, 2.3, 1, 1.22)
    # (the stack, on a foot of its own at the right side)
    X, Y = -1.6, y1 + 0.42; box((1.35, 1.0, 5.4), at=(X, Y, v.DEEP), mat=BRICK, bevel=0.03); box((1.5, 1.15, 0.14), at=(X, Y, 4.38), mat=IRON); box((1.45, 1.1, 1.3), at=(X, Y, v.DEEP), mat=IRON, bevel=0.03); stack((X, Y + 0.05), 4.45, 8.0, 0.34, IRON, 3, 16); hs.smoke.append((X, Y + 0.05, 8.0)); hs.cbox("stack", (X, Y, 1.7), (1.35, 1.0, 5.4))
    window(0.55, 0.8, (X, Y + 0.505, 0.75), math.pi / 2, 0.07, 0.1, IRON)
    # (a copper tank and its pipes at the left)
    drum((-0.95, y0 - 0.52, 1.25), (0.85, y0 - 0.52, 1.25), 0.42, COPPER, 16, 3); bars([((x, y0 - 0.52, v.DEEP), (x, y0 - 0.52, 0.95), 0.16, 0.7) for x in (-0.6, 0.5)]); pipe([(-0.35, y0 - 0.52, 1.6), (-0.35, y0 - 0.52, 2.5), (-0.35, y0 + 0.02, 2.5)], 0.08, COPPER, 8); gauge((0.35, y0 - 0.96, 1.25), 0.13, -math.pi / 2); handwheel(0.15, (-0.35, y0 - 0.78, 2.1), "Y")
    rod((-0.35, y0 - 0.70, 2.1), (-0.35, y0 - 0.52, 2.1), 0.03, BRASS, 6); hs.cbox("tank", (-0.05, y0 - 0.52, 0.35), (1.9, 0.86, 2.7))
    inside_pipes(x0 + 0.35, x1 - 0.35, y0 + 0.35, 2.72, -1); hs.light("inside", (-0.4, 0, 2.9), 32, WARM, 900); finish(KIND, "House1", hs, 25000)


def house2():
    """a workshop: two saw teeth of lit glazing, a wide front with a gear over the doorway"""
    hs = House(FL); x0, x1, y0, y1 = -4.3, 3.1, -4.2, 4.2; ze, zt = 3.45, 5.15; xm = -0.6; e = 0.05; dy = -1.3
    L = [(x0, ze + e), (xm - 0.01, zt + e), (xm, ze + e), (x1, zt + e)]
    shell(hs, S, x0, x1, y0, y1, {"front": zt + e, "back": ze + e, "left": L, "right": L}, (dy, DW, DH, "square"),
          {"front": [(1.75, 1.05, 1.7, 1.75, "round")] + [(y, 3.72, 1.35, 0.95, "square") for y in (-3.0, -1.0, 1.0, 3.0)], "left": [(-2.6, 1.15, 1.1, 1.5, "square"), (1.2, 1.15, 1.1, 1.5, "square")], "right": [(-2.6, 1.15, 1.1, 1.5, "square"), (1.2, 1.15, 1.1, 1.5, "square")]})
    # (the second tooth's lit wall, on a girder)
    H_ = [opening(y, 3.85, 1.35, 0.95, "square") for y in (-2.7, -0.9, 0.9, 2.7)]; wall("X", 1, xm, y0 + 0.3, y1 - 0.3, zt + e, H_, 0.2, IRON, IRON, IRON, foot=ze - 0.02, caps=True, bands=()); beam((xm - 0.1, y0 + 0.1, ze - 0.03), (xm - 0.1, y1 - 0.1, ze - 0.03), 0.3, 0.24, IRON)
    for y in (-2.7, -0.9, 0.9, 2.7): on("X", 1, xm, y, lambda: (glass(3.85, 1.35, 0.95, "square", -0.1, WIN), ring(opening(0, 3.85, 1.35, 0.95, "square"), 0.07, 0.08, at=(0.02, 0, 0), mat=IRON)))
    up = 0.14 * math.hypot(1, (zt - ze) / 3.7)
    for a, b, lo in ((xm, x1, 0.0), (x0, xm, 0.45)):
        g = (zt - ze) / (b - a); plate([(a - lo, y0 - 0.25, ze - g * lo + up), (b + 0.22, y0 - 0.25, zt + g * 0.22 + up), (b + 0.22, y1 + 0.25, zt + g * 0.22 + up), (a - lo, y1 + 0.25, ze - g * lo + up)], 0.14, ROOF, PLANK, IRON, up=(0, 0, 1)); hs.roof_box("Y", a - lo, b + 0.22, y0 - 0.25, y1 + 0.25, ze - g * lo, zt + g * 0.22)
        beam((b + 0.24, y0 - 0.28, zt + g * 0.22 + 0.08), (b + 0.24, y1 + 0.28, zt + g * 0.22 + 0.08), 0.12, 0.26, IRON); bars([((a, y, ze + 0.02 - 0.1), (b, y, zt - 0.10), 0.12, 0.18) for y in (-2.1, 0, 2.1)], IRON)
        for y in (y0 - 0.27, y1 + 0.27): beam((a - lo, y, ze - g * lo + 0.10), (b + 0.22, y, zt + g * 0.22 + 0.10), 0.07, 0.24, IRON)
    bars([((xm - 0.12, y, ze - 0.05), (x0 + 0.2, y, ze - 0.05), 0.12, 0.14) for y in (-2.1, 0, 2.1)] + [((x1 - 0.2, y, ze - 0.05), (xm - 0.1, y, ze - 0.05), 0.12, 0.14) for y in (-2.1, 0, 2.1)])
    tube([(xm + 0.07, y0 - 0.1, ze + 0.22), (xm + 0.07, y1 + 0.1, ze + 0.22)], 0.09, COPPER, 8)
    plinth(x0, x1, y0, y1, (dy, DW + 0.34)); corners(x0, x1, y0, y1, ze - 0.05); hs.steps(x1, dy, 2.2, 0.85, 2, "cobble_soot", 0.36, IRON); band(x0, x1, y0, y1, 3.36, 0.2, 0.06)
    trim_gear(x1 + 0.03, 0.18, 3.0, 0.52, 16, BRASS, 6, 0.12); trim_gear(x1 + 0.03, 0.88, 3.42, 0.32, 10, COPPER, 5, 0.12); hood(x1, dy, 2.92, 2.1, 0.95); door_lamp(hs, x1, dy, 2.3, -1, 1.25)
    stack((x0 + 0.9, y1 - 0.9), 3.9, 7.4, 0.36, IRON, 3, 16); hs.smoke.append((x0 + 0.9, y1 - 0.9, 7.4)); stack((x0 + 0.9, y1 - 2.0), 3.9, 6.6, 0.26, COPPER, 2, 14); hs.smoke.append((x0 + 0.9, y1 - 2.0, 6.6))
    # (a riser and a wheel on the left wall)
    pipe([(-0.7, y0 - 0.2, v.DEEP), (-0.7, y0 - 0.2, 2.95), (2.4, y0 - 0.2, 2.95), (2.4, y0 + 0.05, 2.95)], 0.12, COPPER, 9); handwheel(0.22, (-0.7, y0 - 0.5, 1.3), "Y"); rod((-0.7, y0 - 0.45, 1.3), (-0.7, y0 - 0.2, 1.3), 0.035, BRASS, 6); gauge((-0.7, y0 - 0.34, 2.0), 0.16, -math.pi / 2)
    inside_pipes(x0 + 0.35, x1 - 0.35, y0 + 0.35, 2.80, -1); hs.light("inside", (-0.6, 0, 2.9), 38, WARM, 1000); finish(KIND, "House2", hs, 25000)


def arc(y0, y1, zs, zc, n=14, p=2.0): c, w = (y0 + y1) / 2, (y1 - y0) / 2; return [(c - w * math.cos(math.pi * i / n), zs + (zc - zs) * math.sin(math.pi * i / n)) for i in range(n + 1)]


def tooth_arch(x, y, z, r, rz, n=17, m=COPPER, d=0.16):
    """half a gear round an arched front: a rim and its teeth"""
    P = [(y - r * math.cos(math.pi * i / 20), z + rz * math.sin(math.pi * i / 20)) for i in range(21)]; ring(P, 0.20, d, at=(x, 0, 0), mat=m)
    for i in range(n): a = math.pi * (i + 0.5) / n; box((d, 0.21, 0.24), at=(x, y - (r + 0.30) * math.cos(a), z + (rz + 0.30) * math.sin(a)), mat=m, rot=(-(a - math.pi / 2), 0, 0), foot=False)
    rivets([((x + d / 2, y - (r + 0.10) * math.cos(math.pi * (i + 0.5) / n), z + (rz + 0.10) * math.sin(math.pi * (i + 0.5) / n)), (1, 0, 0)) for i in range(n)], 0.03, BRASS)


def house3():
    """a boiler-smith's: a barrel roof of ribbed iron, half a gear round its front, a great fan of lit glass"""
    hs = House(FL); x0, x1, y0, y1 = -4.4, 3.3, -3.5, 3.5; zs, zc = 3.0, 5.75; A = arc(y0, y1, zs, zc, 16); T = [(a, z + 0.05) for a, z in A]; dy = 0.0
    fan = (0, 3.35, 2.7, 1.55, "round")
    shell(hs, S, x0, x1, y0, y1, {"front": T, "back": T, "all": zs + 0.05}, (dy, DW, DH, "square"), {"front": [fan, (-2.1, 1.1, 0.95, 1.55, "round"), (2.1, 1.1, 0.95, 1.55, "round")], "left": [(-2.4, 1.1, 1.0, 1.45, "round"), (1.4, 1.1, 1.0, 1.45, "round")], "right": [(-2.4, 1.1, 1.0, 1.45, "round"), (1.4, 1.1, 1.0, 1.45, "round")], "back": [(0, 3.2, 1.3, 1.3, "circle")]})
    vault("X", y0, y1, x0 - 0.3, x1 + 0.3, A, 0.13, ROOF, IRON, IRON); hs.roof_box("X", y0, -1.9, x0, x1, zs, 5.3); hs.roof_box("X", -1.9, 1.9, x0, x1, 5.55, 5.551); hs.roof_box("X", 1.9, y1, x0, x1, 5.3, zs)
    for x in (x0 - 0.2, -2.3, -0.5, 1.4): tube([(x, y * 1.045, 0.16 + z) for y, z in A], 0.075, IRON, 6)
    for x in (-2.9, -0.9, 1.1): tube([(x, y * 0.965, z - 0.10) for y, z in A[1:-1]], 0.07, COPPER, 6)          # (the ribs inside)
    for y, s in ((y0, -1), (y1, 1)): box((x1 - x0 + 0.6, 0.26, 0.2), at=((x0 + x1) / 2, y + s * 0.06, zs - 0.12), mat=IRON)
    tooth_arch(x1 + 0.10, 0, zs + 0.05, 3.42, 2.72, 17); plinth(x0, x1, y0, y1, (dy, DW + 0.34)); corners(x0, x1, y0, y1, zs - 0.14); hs.steps(x1, dy, 2.2, 0.9, 2, "cobble_soot", 0.36, IRON)
    box((0.10, 6.9, 0.22), at=(x1 + 0.05, 0, 3.0), mat=IRON); rivets(rivet_line((x1 + 0.10, -3.4, 3.11), (x1 + 0.10, 3.4, 3.11), 20, (1, 0, 0)), 0.035, COPPER)
    door_lamp(hs, x1, dy, 2.25, 1, 1.08); door_lamp(hs, x1, dy, 2.25, -1, 1.08)
    for y, z1, r in ((-1.7, 8.2, 0.34), (1.7, 7.4, 0.28)): X = x0 + 1.0; stack((X, y), 4.9, z1, r, IRON if y < 0 else COPPER, 3, 16); hs.smoke.append((X, y, z1))
    lathe([(0, 5.6), (0.75, 5.6), (0.75, 5.95), (0.62, 6.05), (0.62, 6.35), (0.80, 6.42), (0.5, 6.75), (0.12, 6.95), (0.12, 7.2), (0, 7.3)], at=(0.6, 0, 0), mat=COPPER, seg=16)          # (a vent)
    # (a standing boiler at the right side, its pipe into the wall)
    X, Y = -0.5, y1 + 0.62; F.tower((X, Y), v.DEEP, 2.4, 0.52, COPPER, 3, 16); pipe([(X + 0.4, Y, 1.9), (X + 0.85, Y, 1.9), (X + 0.85, y1 - 0.02, 1.9)], 0.08, COPPER, 8); gauge((X, Y + 0.56, 1.5), 0.15, math.pi / 2); hs.cbox("boiler", (X, Y, 1.0), (1.2, 1.2, 4.0))
    hs.light("inside", (-0.55, 0, 2.9), 36, WARM, 1000); finish(KIND, "House3", hs, 25000)


def house4():
    """a foreman's house: a gabled hall and, over its corner, an iron tower with a lit gallery and a copper dome"""
    hs = House(FL); x0, x1, y0, y1 = -4.1, 3.0, -3.4, 3.4; ze, zr = 3.75, 6.0; xm = (x0 + x1) / 2; L = [(x0, ze + 0.05), (xm, zr + 0.05), (x1, ze + 0.05)]; dy = 0.9
    shell(hs, S, x0, x1, y0, y1, {"left": L, "right": L, "all": ze + 0.05}, (dy, DW, DH, "square"), {"front": [(-1.35, 1.0, 1.5, 1.65, "round")], "left": [(-1.9, 1.15, 0.95, 1.45, "round"), (0.9, 1.15, 0.95, 1.45, "round")], "right": [(0.6, 1.15, 0.95, 1.45, "round"), (-1.8, 1.15, 0.95, 1.45, "round")]})
    slab(x0 + 0.3, x1 - 0.3, y0 + 0.3, y1 - 0.3, 3.62, 0.12, PLANK, PLANK); ties(x0, x1, y0, y1, 3.44, 4, 0.2, 0.18, IRON); hs.cbox("ceiling", (xm, 0, 3.56), (6.6, 6.2, 0.12))
    gable("Y", x0, x1, y0, y1, ze, zr, 0.45, 0.35); hs.roof_box("Y", x0 - 0.45, xm, y0, y1, ze - 0.29, zr); hs.roof_box("Y", xm, x1 + 0.45, y0, y1, zr, ze - 0.29); beam((xm, y0 - 0.38, zr + 0.2), (xm, y1 + 0.38, zr + 0.2), 0.34, 0.09, COPPER)
    for y in (y0 - 0.37, y1 + 0.37):
        for a, b in ((x0 - 0.46, xm), (x1 + 0.46, xm)): beam((a, y, ze - 0.2), (b, y, zr + 0.12), 0.07, 0.24, IRON)
    plinth(x0, x1, y0, y1, (dy, DW + 0.34)); corners(x0, x1, y0, y1, ze - 0.4); hs.steps(x1, dy, 2.1, 0.85, 2, "cobble_soot", 0.36, IRON); band(x0, x1, y0, y1, ze - 0.62, 0.16, 0.05)
    # (a dormer over the front: a lit window in an iron hood)
    box((1.3, 1.7, 1.3), at=(x1 - 1.0, dy, 4.0), mat=BRICK); window(1.0, 1.0, (x1 - 0.345, dy, 4.15), 0, 0.09, 0.14, IRON); vault("X", dy - 1.0, dy + 1.0, x1 - 2.4, x1 - 0.15, arc(dy - 1.0, dy + 1.0, 5.15, 5.65, 8), 0.07, ROOF, IRON, IRON)
    hood(x1, dy, 2.9, 2.1, 0.95); door_lamp(hs, x1, dy, 2.3, 1, 1.25)
    # (the tower: over the room's ceiling at the back left corner, its foot corbelled out of the walls)
    X, Y, w = x0 + 1.42, y0 + 1.42, 3.0; box((w, w, 5.9), at=(X, Y, 3.66), mat=BRICK)
    for i, q in enumerate((0.05, 0.12, 0.2)): box((w + 2 * q, w + 2 * q, 0.13), at=(X, Y, 3.70 + i * 0.13), mat=IRON)
    C = w / 2; bars([((X + sx * C, Y + sy * C, 4.0), (X + sx * C, Y + sy * C, 9.5), 0.34, 0.34) for sx in (-1, 1) for sy in (-1, 1)])
    for z in (6.4, 9.35): box((w + 0.36, w + 0.36, 0.2), at=(X, Y, z), mat=IRON); rivets([((X + s * (C + 0.18), Y - C + i * w / 7, z + 0.1), (s, 0, 0)) for s in (-1, 1) for i in range(8)] + [((X - C + i * w / 7, Y + s * (C + 0.18), z + 0.1), (0, s, 0)) for s in (-1, 1) for i in range(8)], 0.035, COPPER)
    for a in range(4):
        n = Vector((math.cos(a * math.pi / 2), math.sin(a * math.pi / 2), 0)); p = Vector((X, Y, 0)) + n * (C + 0.005); u = Vector((-n.y, n.x, 0))
        for s in (-0.62, 0.62): window(0.85, 1.9, tuple(p + u * s + Vector((0, 0, 7.0))), a * math.pi / 2, 0.09, 0.14, IRON)
    box((w + 0.9, w + 0.9, 0.14), at=(X, Y, 9.55), mat=ROOF); r = C + 0.38; railing([(X + sx * r, Y + sy * r, 9.69) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1), (1, 1))], 0.8); lathe([(0, 9.6), (1.25, 9.6), (1.25, 10.6), (1.42, 10.68), (1.42, 10.8), (0, 10.8)], at=(X, Y, 0), mat=IRON, seg=20)
    for i in range(8): a = TAU * (i + 0.5) / 8; window(0.55, 0.75, (X + 1.24 * math.cos(a), Y + 1.24 * math.sin(a), 9.8), a, 0.05, 0.08, COPPER, False)
    cap(1.35, 10.78, 1.15, (X, Y), COPPER, 20, 8, 1.5, IRON); put(lambda: F.gear(0.72, 16, 0.14, BRASS, 6), (X + C + 0.10, Y, 5.45)); hs.cbox("tower", (X, Y, 7.3), (3.2, 3.2, 7.2))
    stack((x0 + 1.3, y1 - 1.0), 4.2, 7.9, 0.32, IRON, 3, 16); hs.smoke.append((x0 + 1.3, y1 - 1.0, 7.9))
    pipe([(x1 - 0.9, y0 - 0.17, v.DEEP), (x1 - 0.9, y0 - 0.17, 3.05), (x0 + 0.5, y0 - 0.17, 3.05), (x0 + 0.5, y0 - 0.17, 5.2), (x0 + 0.5, y0 + 0.05, 5.2)], 0.10, COPPER, 8); gauge((x1 - 0.9, y0 - 0.29, 1.6), 0.15, -math.pi / 2)
    hs.light("inside", (xm, 0, 2.9), 34, WARM, 950); finish(KIND, "House4", hs, 25000)


def house5():
    """the engineer's: a brick ground storey, an iron storey standing out over it, a hipped roof, a balcony, a boiler at its side"""
    hs = House(FL); x0, x1, y0, y1 = -3.9, 3.2, -3.6, 3.6; zc = 3.55; dy = -0.9; q = 0.3
    shell(hs, S, x0, x1, y0, y1, {"all": 3.7}, (dy, DW, DH, "square"), {"front": [(1.65, 1.0, 1.55, 1.7, "round")], "left": [(-2.0, 1.15, 1.0, 1.45, "round"), (1.1, 1.15, 1.0, 1.45, "round")], "right": [(-2.0, 1.15, 1.0, 1.45, "round"), (0.2, 1.15, 1.0, 1.45, "round")], "back": [(1.7, 1.15, 1.0, 1.45, "round")]})
    slab(x0 + 0.3, x1 - 0.3, y0 + 0.3, y1 - 0.3, zc + 0.1, 0.12, PLANK, PLANK); ties(x0, x1, y0, y1, 3.44, 4, 0.2, 0.18, IRON); hs.cbox("ceiling", ((x0 + x1) / 2, 0, 3.6), (7.0, 7.1, 0.16))
    # (the storey above: a shell of riveted iron over brick, its beams' ends under it)
    X0, X1, Y0, Y1 = x0 - q, x1 + q, y0 - q, y1 + q; box((X1 - X0, Y1 - Y0, 2.75), at=((X0 + X1) / 2, 0, 3.68), mat=BRICK); band(X0, X1, Y0, Y1, 3.62, 0.3, 0.07); band(X0, X1, Y0, Y1, 6.15, 0.26, 0.07); corners(X0, X1, Y0, Y1, 6.2, 3.7, 0.5, IRON, False)
    bars([((x, s * 3.3, 3.55), (x, s * 3.95, 3.55), 0.16, 0.18) for s in (-1, 1) for x in [x0 + 0.2 + i * 0.96 for i in range(8)]] + [((x1 - 0.2, y, 3.55), (x1 + 0.36, y, 3.55), 0.16, 0.18) for y in [y0 + 0.3 + i * 1.1 for i in range(7)]])
    rivets([p for z in (3.77, 6.28) for p in rivet_line((X1 + 0.07, Y0, z), (X1 + 0.07, Y1, z), 18, (1, 0, 0)) + rivet_line((X0, Y0 - 0.07, z), (X1, Y0 - 0.07, z), 18, (0, -1, 0)) + rivet_line((X0, Y1 + 0.07, z), (X1, Y1 + 0.07, z), 18, (0, 1, 0))], 0.035, COPPER)
    for y in (-2.75, 0.95, 2.6): window(0.95, 1.6, (X1 + 0.005, y, 4.3), 0, 0.09, 0.14, IRON)
    window(1.1, 2.1, (X1 + 0.005, dy, 4.05), 0, 0.11, 0.16, COPPER, False)
    for s in (-1, 1):
        for x in (-2.7, -0.4, 1.9): window(0.95, 1.6, (x, s * (Y1 + 0.005), 4.3), s * math.pi / 2, 0.09, 0.14, IRON)
    for y in (-1.8, 1.8): window(0.95, 1.6, (X0 - 0.005, y, 4.3), math.pi, 0.09, 0.14, IRON)
    hip(X0, X1, Y0, Y1, 6.42, 8.3, 2.7, 2.7, 0.45); box((2.3, 2.6, 0.1), at=((X0 + X1) / 2, 0, 8.5), mat=IRON); railing([((X0 + X1) / 2 + a * 1.1, b * 1.25, 8.6) for a, b in ((1, 1), (-1, 1), (-1, -1), (1, -1), (1, 1))], 0.6)
    g = (8.3 - 6.42) / 2.7; u = 0.14 * math.hypot(1, g); hs.cbox("upper", ((X0 + X1) / 2, 0, 5.0), (X1 - X0, Y1 - Y0, 2.7)); hs.cbox("roof", ((X0 + X1) / 2, 0, 7.3), (4.6, 5.0, 2.2))
    for sx in (-1, 1):
        for sy in (-1, 1): cx, cy = (X1 if sx > 0 else X0), (Y1 if sy > 0 else Y0); beam((cx + sx * 0.45, cy + sy * 0.45, 6.42 - g * 0.45 + u), (cx - sx * 2.7, cy - sy * 2.7, 8.3 + u), 0.2, 0.12, COPPER)
    # (the balcony over the doorway: the hood of it)
    box((1.15, 2.6, 0.12), at=(X1 + 0.5, dy, 3.82), mat=ROOF); railing([(X1 + 0.05, dy - 1.25, 3.94), (X1 + 1.02, dy - 1.25, 3.94), (X1 + 1.02, dy + 1.25, 3.94), (X1 + 0.05, dy + 1.25, 3.94)], 0.95); bars([((x1 + 0.05, dy + s * 1.15, 2.75), (X1 + 0.95, dy + s * 1.15, 3.8), 0.09, 0.12) for s in (-1, 1)])
    plinth(x0, x1, y0, y1, (dy, DW + 0.34)); corners(x0, x1, y0, y1, 3.5); hs.steps(x1, dy, 2.1, 0.9, 2, "cobble_soot", 0.36, IRON); door_lamp(hs, x1, dy, 2.25, 1, 1.15)
    stack((X0 + 1.3, 2.2), 6.6, 10.2, 0.36, IRON, 3, 16); hs.smoke.append((X0 + 1.3, 2.2, 10.2)); stack((X0 + 1.3, 1.15), 6.9, 9.3, 0.26, COPPER, 2, 14); hs.smoke.append((X0 + 1.3, 1.15, 9.3))
    # (a boiler lying at the left side under the storey above, its pipe up the wall)
    Y = y0 - 0.62; drum((-2.6, Y, 1.05), (0.4, Y, 1.05), 0.55, IRON, 18, 4); box((2.6, 0.9, 1.65), at=(-1.1, Y, v.DEEP), mat=BRICK); pipe([(0.2, Y, 1.05), (0.95, Y, 1.05), (0.95, Y, 3.6)], 0.10, COPPER, 8); gauge((-1.1, Y - 0.57, 1.15), 0.17, -math.pi / 2); handwheel(0.2, (0.95, Y - 0.3, 1.7), "Y"); hs.cbox("boiler", (-1.1, Y, 0.35), (3.1, 1.1, 2.6))
    inside_pipes(x0 + 0.35, x1 - 0.35, y0 + 0.35, 2.80, -1); hs.light("inside", (-0.35, 0, 2.9), 36, WARM, 1000); finish(KIND, "House5", hs, 25000)


# ------------------------------------------------------------------------------------------------ the forges
def hearth(x, w, h, d=1.4, m=BRICK, foot=0.0):
    """a furnace against a back wall at x, its glowing mouth looking +X"""
    o = box((d, w, h - foot), at=(x + d / 2, 0, foot), mat=m); mw, mh = w * 0.46, h * 0.42; A = k.arch(mw, mh, mh - mw * 0.42, n=6, pointed=False, z=foot + h * 0.13); k.cut(o, prism(A, d * 1.2, at=(x + d, 0, 0), mat=m)); X = x + d
    ring(A, 0.22, 0.2, at=(X + 0.04, 0, 0), mat=IRON); q = prism(A, 0.1, at=(x + d * 0.42, 0, 0), mat=MOLTEN); box((d * 0.55, mw - 0.05, 0.16), at=(x + d * 0.70, 0, foot + h * 0.13 - 0.02), mat=MOLTEN); bars([((x + d * 0.8, y, foot + h * 0.13), (x + d * 0.8, y, foot + h * 0.13 + mh * 0.34), 0.06, 0.06) for y in [mw * (i / 7 - 0.5) for i in range(1, 7)]])
    box((d + 0.16, w + 0.16, 0.2), at=(x + d / 2, 0, h - 0.1), mat=IRON); box((d + 0.12, w + 0.12, 0.18), at=(x + d / 2, 0, foot + h * 0.66), mat=IRON); rivets(rivet_line((X + 0.06, -w / 2, foot + h * 0.66 + 0.09), (X + 0.06, w / 2, foot + h * 0.66 + 0.09), int(w / 0.3), (1, 0, 0)), 0.04, COPPER)
    return X, foot + h * 0.13 + mh * 0.5


def anvil(x, y, z, s=1.0, rot=0.0):
    def one():
        lathe([(0, 0), (0.30, 0), (0.27, 0.5), (0, 0.5)], mat=PLANK, seg=10); hoop(0.29, 0.12, 0.03, 0.02, seg=10, back=0.03); box((0.30, 0.26, 0.10), at=(0, 0, 0.5), mat=IRON, bevel=0.02); box((0.18, 0.14, 0.12), at=(0, 0, 0.6), mat=IRON); box((0.52, 0.18, 0.13), at=(0.02, 0, 0.72), mat=IRON, bevel=0.015); turned([(0.075, 0), (0.05, 0.16), (0, 0.30)], (-0.24, 0, 0.79), (-1, 0, 0.1), IRON, 8)
    put(one, (x, y, z), rot, 0, s)


def giant():
    """the great forge: a hall 20 m deep and 16 m wide, open at its front, its furnace glowing at its end; stacks, gears on its flank"""
    hs = House(0.12); x0, x1, y0, y1 = -10.0, 8.6, -8.0, 8.0; t = 0.6; ze, zr = 9.0, 13.0; L = [(y0, ze + 0.05), (0, zr + 0.05), (y1, ze + 0.05)]; mw, mh = 6.4, 7.4
    side = [(x, 1.6, 1.7, 5.2, "round") for x in (-7.2, -3.6, 0.0, 3.6)] + [(x, 7.15, 1.2, 1.2, "circle") for x in (-7.2, -3.6, 0.0, 3.6)]

    class G(S):
        leaf = []

        @staticmethod
        def door(z, w, h, kind, tt):
            A = opening(0, z, w, h, kind, 10); ring(A, 0.45, 0.35, at=(0.05, 0, 0), mat=IRON); ring(A, 0.2, 0.2, at=(-tt - 0.02, 0, 0), mat=IRON); P = [q for q in A]
            n = 15; rz = 3.2; c = z + h - rz
            for i in range(n): a = math.pi * (i + 0.5) / n; box((0.40, 0.42, 0.42), at=(0.05, -(rz + 0.62) * math.cos(a), c + (rz + 0.62) * math.sin(a)), mat=COPPER, rot=(-(a - math.pi / 2), 0, 0), foot=False)
            rivets([((0.23, -(rz + 0.22) * math.cos(math.pi * (i + 0.5) / 20), c + (rz + 0.22) * math.sin(math.pi * (i + 0.5) / 20)), (1, 0, 0)) for i in range(20)] + [q for s in (-1, 1) for q in rivet_line((0.23, s * (w / 2 + 0.22), z + 0.2), (0.23, s * (w / 2 + 0.22), c), 8, (1, 0, 0))], 0.06, BRASS)
    shell(hs, G, x0, x1, y0, y1, {"front": L, "back": L, "all": ze + 0.05}, (0, mw, mh, "round"), {"left": side, "right": side, "front": [(s * 5.6, 1.6, 1.7, 5.2, "round") for s in (-1, 1)], "back": [(0, 9.6, 1.8, 1.8, "circle")]}, t, floor="cobble_soot", room=(-3.4, 8.0, -4.6, 4.6))
    # (the roof, a lit monitor along its ridge)
    gable("X", y0, y1, x0, x1, ze, zr, 0.8, 0.6, 0.2); hs.roof_box("X", y0 - 0.8, 0, x0 - 0.6, x1 + 0.6, ze - 0.4, zr, 0.2); hs.roof_box("X", 0, y1 + 0.8, x0 - 0.6, x1 + 0.6, zr, ze - 0.4, 0.2)
    box((13.0, 3.4, 2.3), at=(-0.6, 0, 12.0), mat=IRON); gable("X", -1.7, 1.7, -7.1, 5.9, 14.3, 15.3, 0.4, 0.4, 0.14)
    for s in (-1, 1):
        for i in range(8): window(1.1, 0.95, (-6.0 + i * 1.55, s * 1.705, 12.98), s * math.pi / 2, 0.07, 0.12, IRON)
        beam((x1 + 0.62, s * 8.8, ze - 0.35), (x1 + 0.62, 0, zr + 0.15), 0.14, 0.4, IRON); beam((x0 - 0.62, s * 8.8, ze - 0.35), (x0 - 0.62, 0, zr + 0.15), 0.14, 0.4, IRON)
    window(1.5, 1.35, (5.905, 0, 12.85), 0, 0.09, 0.14, IRON); window(1.5, 1.35, (-7.105, 0, 12.85), math.pi, 0.09, 0.14, IRON)
    for i in range(4):          # (the trusses inside)
        x = -7.0 + i * 4.3; bars([((x, y0 + 0.4, ze - 0.1), (x, y1 - 0.4, ze - 0.1), 0.24, 0.32), ((x, y0 + 0.4, ze + 0.0), (x, 0, zr - 0.25), 0.2, 0.28), ((x, y1 - 0.4, ze + 0.0), (x, 0, zr - 0.25), 0.2, 0.28)] + [((x, a, ze), (x, a, ze + 4.0 * (1 - abs(a) / 8)), 0.12, 0.12) for a in (-4, -2, 0, 2, 4)] + [((x, a, ze), (x, b, ze + 4.0 * (1 - abs(b) / 8)), 0.12, 0.12) for a, b in ((-4, -2), (-2, 0), (2, 0), (4, 2))])
    # (outside: piers between the windows, bands, corners, a big gear in the gable)
    plinth(x0, x1, y0, y1, (0, mw + 0.9)); corners(x0, x1, y0, y1, ze - 0.7, w=0.9); band(x0, x1, y0, y1, 8.55, 0.3, 0.1)
    for s in (-1, 1):
        for x in (-9.0, -5.4, -1.8, 1.8, 5.4): box((0.8, 0.45, 9.3), at=(x, s * 8.15, v.DEEP), mat=BRICK); box((0.95, 0.6, 0.3), at=(x, s * 8.2, 8.0), mat=IRON); box((0.95, 0.6, 1.5), at=(x, s * 8.2, v.DEEP), mat=IRON)
    trim_gear(x1 + 0.12, 0, 10.55, 1.25, 20, BRASS, 6, 0.22); trim_gear(x1 + 0.12, -1.93, 9.8, 0.74, 12, COPPER, 5, 0.22); trim_gear(x1 + 0.12, 1.93, 9.8, 0.74, 12, COPPER, 5, 0.22)
    # (the furnace at the end, its flue; the stacks behind)
    X, zm = hearth(x0 + 0.55, 7.0, 6.2, 2.6); box((2.0, 4.2, 4.4), at=(x0 + 1.6, 0, 6.2), mat=BRICK); hs.cbox("furnace", (x0 + 1.85, 0, 3.1), (2.6, 7.0, 6.2)); hs.light("hearth", (X + 1.2, 0, zm + 0.3), 260, HEARTH, 2200)
    for y, zt, r in ((-4.6, 19.0, 0.95), (4.6, 17.6, 0.85)): stack((x0 + 1.9, y), 8.0, zt, r, IRON, 5, 22); hs.smoke.append((x0 + 1.9, y, zt)); box((1.9, 1.9, 8.3), at=(x0 + 1.55, y, 0.05), mat=BRICK); box((2.05, 2.05, 0.3), at=(x0 + 1.55, y, 8.2), mat=IRON); box((2.0, 2.0, 0.2), at=(x0 + 1.55, y, 4.0), mat=IRON); hs.cbox("flue", (x0 + 1.55, y, 4.2), (1.9, 1.9, 8.3))
    # (the back: piers, blind arches of iron, the furnace's pipes out of it)
    for y in (-5.4, -1.8, 1.8, 5.4): box((0.45, 0.8, 9.3), at=(x0 - 0.15, y, v.DEEP), mat=BRICK); box((0.6, 0.95, 0.3), at=(x0 - 0.2, y, 8.0), mat=IRON); box((0.6, 0.95, 1.5), at=(x0 - 0.2, y, v.DEEP), mat=IRON)
    for y in (-3.6, 0.0, 3.6): put(lambda: (ring(opening(0, 1.3, 1.9, 5.6, "round"), 0.2, 0.2, at=(0.05, 0, 0), mat=IRON), rivets(rivet_line((0.16, -1.05, 1.5), (0.16, -1.05, 5.9), 8, (1, 0, 0)) + rivet_line((0.16, 1.05, 1.5), (0.16, 1.05, 5.9), 8, (1, 0, 0)), 0.05, COPPER)), (x0, y, 0), math.pi)
    pipe([(x0 + 0.1, 0.45, 5.4), (x0 - 0.6, 0.45, 5.4), (x0 - 0.6, 0.45, 2.0), (x0 - 0.6, 4.4, 2.0), (x0 - 0.6, 4.4, v.DEEP)], 0.24, COPPER, 10); pipe([(x0 + 0.1, -0.45, 4.8), (x0 - 0.6, -0.45, 4.8), (x0 - 0.6, -0.45, 1.3), (x0 - 0.6, -4.4, 1.3), (x0 - 0.6, -4.4, v.DEEP)], 0.17, IRON, 9); handwheel(0.36, (x0 - 1.0, 0.45, 3.4), "X"); rod((x0 - 1.0, 0.45, 3.4), (x0 - 0.6, 0.45, 3.4), 0.05, BRASS, 6)
    stack((x0 + 4.4, -5.3), 9.6, 15.2, 0.5, COPPER, 3, 18); hs.smoke.append((x0 + 4.4, -5.3, 15.2))
    # (a molten channel out of the furnace, an anvil under the hammer, a quench; all behind or beside the free lane)
    F.trough((-4.6, 0, hs.floor - 0.02), 2.6, 0.7, "X", 0.62); hs.cbox("trough", (-4.6, 0, 0.35), (2.6, 1.3, 0.75)); box((1.9, 1.7, 1.1), at=(-2.3, 5.9, hs.floor - 0.5), mat=IRON, bevel=0.06); box((1.3, 1.1, 0.35), at=(-2.3, 5.9, hs.floor + 0.6), mat=IRON, bevel=0.05); hs.cbox("great anvil", (-2.3, 5.9, 0.45), (1.9, 1.7, 1.1))
    bars([((-2.3 + a * 0.95, 5.9 + b * 0.95, 0.1), (-2.3 + a * 0.95, 5.9 + b * 0.95, 7.2), 0.24, 0.24) for a in (-1, 1) for b in (-1, 1)] + [((-3.4, 5.9 + b * 0.95, 7.1), (-1.2, 5.9 + b * 0.95, 7.1), 0.3, 0.34) for b in (-1, 1)]); turned([(0, 0), (0.45, 0), (0.45, 1.5), (0.3, 1.6), (0, 1.6)], (-2.3, 5.9, 6.9), "Z", COPPER, 16); hs.moving.append(dict(piece="Hammer", at=(-2.3, 5.9, hs.floor + 3.6), moves="up and down along Z, 1.1 m each way of its place (its face 1.45 m under the pivot meets the anvil at the foot of its stroke)", stroke=110))
    for y in (-5.6, -6.6): anvil(3.2, y, hs.floor, 1.25, 0.4); hs.cbox("anvil", (3.2, y, 0.5), (0.7, 0.7, 1.0))
    # (the gears on the right flank, outside, on an engine's bed)
    Y = y1 + 0.95; hs.moving += [dict(piece="GearL", at=(3.6, Y, 3.1), moves="turns about Y", rpm=5.0), dict(piece="GearS", at=(3.6 - 2.13, Y, 3.1 + 2.13), moves="turns about Y the other way", rpm=-10.0)]
    for x, z in ((3.6, 3.1), (1.47, 5.23)): rod((x, y1 - 0.1, z), (x, Y + 0.35, z), 0.16, IRON, 10); box((0.9, 0.5, 0.9), at=(x, y1 + 0.2, z - 0.45), mat=IRON, bevel=0.05)
    drum((-6.6, y1 + 1.0, 1.5), (-2.4, y1 + 1.0, 1.5), 0.95, COPPER, 22, 5); box((3.4, 1.5, 2.0), at=(-4.5, y1 + 1.0, v.DEEP), mat=BRICK); pipe([(-4.5, y1 + 1.0, 2.4), (-4.5, y1 + 1.0, 6.6), (-4.5, y1 - 0.1, 6.6)], 0.24, COPPER, 10); gauge((-4.5, y1 + 1.98, 1.6), 0.28, math.pi / 2); hs.cbox("boiler", (-4.5, y1 + 1.0, 0.75), (4.3, 1.9, 3.5))
    pipe([(-8.6, y0 - 0.75, v.DEEP), (-8.6, y0 - 0.75, 7.9), (6.6, y0 - 0.75, 7.9), (6.6, y0 + 0.1, 7.9)], 0.26, COPPER, 10); pipe([(-7.9, y0 - 0.75, v.DEEP), (-7.9, y0 - 0.75, 7.2), (5.8, y0 - 0.75, 7.2), (5.8, y0 + 0.1, 7.2)], 0.17, IRON, 9)
    slab(x1 - 0.05, x1 + 1.6, -4.0, 4.0, hs.floor, 1.1, "cobble_soot"); hs.steps_x = x1 + 1.6; hs.cbox("ramp", (x1 + 0.8, 0, 0.0), (1.6, 8.0, 0.24))
    for s in (-1, 1): put(lambda: lantern((0, 0, 0), 1.3), (x1 + 0.75, s * 4.15, 4.0)); bars([((x1, s * 4.15, 5.5), (x1 + 0.9, s * 4.15, 5.5), 0.09, 0.12), ((x1, s * 4.15, 4.9), (x1 + 0.7, s * 4.15, 5.45), 0.06, 0.06)]); chain((x1 + 0.75, s * 4.15, 5.5), (x1 + 0.75, s * 4.15, 5.25), 0.03); hs.light("outside", (x1 + 0.75, s * 4.15, 4.6), 60, LAMPC, 1200)
    hs.light("inside", (2.0, 0, 6.5), 120, WARM, 1800); finish(KIND, "ForgeGiant", hs, 60000)


def small_forge():
    """a second forge: a barrel-roofed smithy 12 m square, open at its front, a furnace, a wheel on its side"""
    hs = House(0.12); x0, x1, y0, y1 = -5.6, 4.4, -4.6, 4.6; t = 0.45; zs, zc = 4.0, 7.4; A = arc(y0, y1, zs, zc, 18); T = [(a, z + 0.05) for a, z in A]

    class G(S):
        leaf = []

        @staticmethod
        def door(z, w, h, kind, tt): A_ = opening(0, z, w, h, kind, 8); ring(A_, 0.3, 0.26, at=(0.05, 0, 0), mat=IRON); ring(A_, 0.14, 0.12, at=(-tt - 0.02, 0, 0), mat=IRON); rivets([q for s in (-1, 1) for q in rivet_line((0.18, s * (w / 2 + 0.15), z + 0.1), (0.18, s * (w / 2 + 0.15), z + h - w / 2), 6, (1, 0, 0))], 0.045, BRASS)
    W = [(-3.9, 1.3, 1.3, 2.0, "round"), (-1.2, 1.3, 1.3, 2.0, "round"), (1.5, 1.3, 1.3, 2.0, "round")]
    shell(hs, G, x0, x1, y0, y1, {"front": T, "back": T, "all": zs + 0.05}, (0, 4.0, 4.1, "round"), {"left": W, "right": W, "front": [(s * 3.3, 1.3, 1.1, 2.0, "round") for s in (-1, 1)] + [(0, 5.0, 1.5, 1.5, "circle")]}, t, floor="cobble_soot", room=(-3.2, 3.95, -2.7, 2.7))
    vault("X", y0, y1, x0 - 0.4, x1 + 0.4, A, 0.16, ROOF, IRON, IRON); hs.roof_box("X", y0, -2.5, x0, x1, zs, 6.9); hs.roof_box("X", -2.5, 2.5, x0, x1, 7.2, 7.201); hs.roof_box("X", 2.5, y1, x0, x1, 6.9, zs)
    for x in (x0 - 0.25, -3.4, -1.2, 1.0, 3.0): tube([(x, y * 1.04, 0.2 + z) for y, z in A], 0.10, IRON, 6)
    for x in (-3.0, -0.4, 2.2): tube([(x, y * 0.965, z - 0.12) for y, z in A[1:-1]], 0.09, COPPER, 6)
    tooth_arch(x1 + 0.14, 0, zs + 0.05, 4.5, 3.36, 21, COPPER, 0.22); plinth(x0, x1, y0, y1, (0, 4.6)); corners(x0, x1, y0, y1, zs - 0.15, w=0.6)
    for y, s in ((y0, -1), (y1, 1)): box((x1 - x0 + 0.8, 0.34, 0.26), at=((x0 + x1) / 2, y + s * 0.08, zs - 0.15), mat=IRON)
    X, zm = hearth(x0 + 0.42, 4.0, 3.9, 1.7); box((1.3, 2.4, 3.4), at=(x0 + 1.1, 0, 3.9), mat=BRICK); hs.cbox("furnace", (x0 + 1.27, 0, 1.95), (1.7, 4.0, 3.9)); hs.light("hearth", (X + 0.9, 0, zm + 0.2), 130, HEARTH, 1500)
    stack((x0 + 1.15, 0), 6.6, 12.0, 0.62, IRON, 4, 20); hs.smoke.append((x0 + 1.15, 0, 12.0)); stack((x0 + 1.15, 2.6), 0.1, 9.6, 0.34, COPPER, 5, 16); hs.smoke.append((x0 + 1.15, 2.6, 9.6))
    for y in (-2.3, 0.0, 2.3): put(lambda: (ring(opening(0, 1.0, 1.4, 2.6, "round"), 0.16, 0.16, at=(0.04, 0, 0), mat=IRON), rivets(rivet_line((0.13, -0.78, 1.1), (0.13, -0.78, 2.9), 5, (1, 0, 0)) + rivet_line((0.13, 0.78, 1.1), (0.13, 0.78, 2.9), 5, (1, 0, 0)), 0.04, COPPER)), (x0, y, 0), math.pi)
    box((0.12, 9.0, 0.24), at=(x0 - 0.05, 0, zs), mat=IRON); trim = put(lambda: F.gear(0.95, 20, 0.2, BRASS, 6), (x0 - 0.14, 0, 5.6), math.pi)
    anvil(1.6, 3.3, hs.floor, 1.2, 0.5); hs.cbox("anvil", (1.6, 3.3, 0.5), (0.7, 0.6, 0.95)); lathe([(0, 0), (0.42, 0), (0.46, 0.7), (0.40, 0.7), (0.38, 0.62), (0, 0.62)], at=(0.2, 3.5, hs.floor), mat=PLANK, seg=14); lathe([(0, 0.60), (0.39, 0.60), (0.39, 0.64), (0, 0.64)], at=(0.2, 3.5, hs.floor), mat="water", seg=14); hoop(0.44, hs.floor + 0.5, 0.03, 0.02, (0.2, 3.5), seg=14, back=0.03)
    Y = y0 - 0.85; hs.moving.append(dict(piece="Flywheel", at=(0.2, Y, 2.0), moves="turns about Y", rpm=12.0)); rod((0.2, y0 + 0.1, 2.0), (0.2, Y - 0.55, 2.0), 0.13, IRON, 10); box((0.7, 0.4, 3.0), at=(0.2, Y - 0.55, v.DEEP), mat=BRICK); box((0.8, 0.5, 0.3), at=(0.2, Y - 0.55, 1.85), mat=IRON, bevel=0.03); hs.cbox("wheel", (0.2, Y, 1.4), (3.4, 1.3, 4.8))
    pipe([(3.2, y1 + 0.35, v.DEEP), (3.2, y1 + 0.35, 3.3), (-3.4, y1 + 0.35, 3.3), (-3.4, y1 - 0.05, 3.3)], 0.17, COPPER, 9); handwheel(0.28, (3.2, y1 + 0.75, 1.4), "Y"); gauge((3.2, y1 + 0.54, 2.1), 0.2, math.pi / 2)
    slab(x1 - 0.05, x1 + 1.3, -2.6, 2.6, hs.floor, 1.1, "cobble_soot"); hs.steps_x = x1 + 1.3; hs.cbox("ramp", (x1 + 0.65, 0, 0.0), (1.3, 5.2, 0.24)); door_lamp(hs, x1, 0, 2.7, 1, 2.45); door_lamp(hs, x1, 0, 2.7, -1, 2.45); hs.light("inside", (0.4, 0, 3.8), 70, WARM, 1300); finish(KIND, "ForgeSmall", hs, 40000)


def moving():
    put(lambda: F.gear(2.1, 32, 0.45, IRON, 6), (0, 0, 0), math.pi / 2); finish(KIND, "GearL", None, 6000, axis="Y", teeth=32); put(lambda: F.gear(0.98, 15, 0.45, COPPER, 5), (0, 0, 0), math.pi / 2); finish(KIND, "GearS", None, 6000, axis="Y", teeth=15)
    borrow(F, F.movers, "Hammer"); finish(KIND, "Hammer", None, 6000, axis="Z", stroke=110); F.flywheel(1.6, 0.28, 0.0, 6); finish(KIND, "Flywheel", None, 6000, axis="Y")


def tower_and_chimney():
    def deep(w, x=0, y=0): box((w, w, 0.6), at=(x, y, v.DEEP), mat=BRICK)
    borrow(F, F.streets, "WaterTower"); [deep(0.9, a * 2.25, b * 2.25) for a in (-1, 1) for b in (-1, 1)]; hs = House(0); hs.cbox("legs", (0, 0, 4.0), (5.0, 5.0, 10.0)); hs.cbox("tank", (0, 0, 11.6), (5.0, 5.0, 5.0)); finish(KIND, "WaterTower", hs, 60000)
    borrow(F, F.streets, "Chimney"); deep(4.6); hs = House(0); hs.smoke.append((0, 0, 23.7)); hs.cbox("foot", (0, 0, 1.9), (4.7, 4.7, 5.8)); hs.cbox("shaft", (0, 0, 14.0), (2.6, 2.6, 19.0)); hs.light("top", (0, 0, 24.2), 40, HEARTH, 900); finish(KIND, "Chimney", hs, 60000)


# ------------------------------------------------------------------------------------------------ the square and the lanes
def fountain():
    """a boiler fountain: a standing copper boiler in a brick basin, four spouts, a great gear about it (its own piece)"""
    hs = House(0); lathe([(2.55, v.DEEP), (3.1, v.DEEP), (3.1, 0.62), (2.55, 0.62), (2.55, v.DEEP)], mat=BRICK, seg=12, smooth=False); lathe([(2.45, 0.62), (3.2, 0.62), (3.2, 0.74), (2.45, 0.74), (2.45, 0.62)], mat=IRON, seg=12, smooth=False); lathe([(0, 0.30), (2.6, 0.30), (2.6, 0.46), (0, 0.46)], mat="water", seg=12, smooth=False)
    for i in range(12): a = TAU * i / 12; box((0.22, 0.34, 0.62), at=(3.08 * math.cos(a), 3.08 * math.sin(a), 0), mat=IRON, rot=(0, 0, a))
    lathe([(0, v.DEEP), (1.15, v.DEEP), (1.15, 0.75), (0.95, 0.85), (0, 0.85)], mat=BRICK, seg=16); lathe([(0, 0.8), (0.86, 0.8), (0.86, 2.7), (0.74, 3.05), (0.42, 3.3), (0.3, 3.35), (0.3, 3.6), (0, 3.6)], mat=COPPER, seg=22)
    for z in (1.0, 1.75, 2.6): hoop(0.86, z, 0.09, 0.05, seg=22); rivets([(((0.92) * math.cos(a), 0.92 * math.sin(a), z), (math.cos(a), math.sin(a), 0)) for a in [TAU * i / 18 for i in range(18)]], 0.032, BRASS)
    stack((0, 0), 3.5, 5.0, 0.26, IRON, 1, 14); hs.smoke.append((0, 0, 5.0))
    for i in range(4):
        a = TAU * i / 4 + math.pi / 4; c, s = math.cos(a), math.sin(a); pipe([(0.8 * c, 0.8 * s, 1.35), (1.55 * c, 1.55 * s, 1.35), (1.55 * c, 1.55 * s, 1.02)], 0.09, BRASS, 8); tube([(1.55 * c, 1.55 * s, 1.03), (1.56 * c, 1.56 * s, 0.7), (1.57 * c, 1.57 * s, 0.44)], 0.045, "water", 6)
    for i in range(4): a = TAU * i / 4; window(0.42, 0.62, (0.86 * math.cos(a), 0.86 * math.sin(a), 1.9), a, 0.05, 0.08, IRON); gauge((0.80 * math.cos(a + 0.42), 0.80 * math.sin(a + 0.42), 2.85), 0.12, a + 0.42)
    hs.moving.append(dict(piece="FountainGear", at=(0, 0, 3.42), moves="turns about Z", rpm=3.0)); hs.light("lamp", (0, 0, 2.2), 30, WARM, 900); hs.cbox("basin", (0, 0, -0.13), (5.9, 5.9, 1.74)); hs.cbox("boiler", (0, 0, 2.2), (1.8, 1.8, 3.0)); finish(KIND, "Fountain", hs, 6000)
    put(lambda: F.gear(1.55, 28, 0.22, BRASS, 8, 0.24, 0.16), (0, 0, 0), 0, -math.pi / 2); finish(KIND, "FountainGear", None, 6000, axis="Z", note="its hub goes round the fountain's neck")


def lamp():
    borrow(F, F.streets, "TallLamp"); lathe([(0, v.DEEP), (0.42, v.DEEP), (0.42, -0.55), (0, -0.55)], mat=IRON, seg=14); hs = House(0)
    for s in (-1, 1): hs.light("lamp", (0, s * 1.32, 4.95), 45, LAMPC, 1300)
    hs.cbox("post", (0, 0, 2.5), (0.5, 0.5, 7.0)); finish(KIND, "LampPost", hs, 6000)


def sign():
    """a post with a gear and an anvil cut in iron: a trade's sign without a word"""
    hs = House(0); box((0.55, 0.55, 1.35), at=(0, 0, v.DEEP), mat=BRICK, bevel=0.02); box((0.62, 0.62, 0.08), at=(0, 0, 0.33), mat=IRON); box((0.20, 0.20, 3.2), at=(0, 0, 0.35), mat=IRON, bevel=0.015); cap(0.16, 3.55, 0.14, (0, 0), BRASS, 10); bars([((0, -0.1, 3.2), (0, 1.75, 3.2), 0.09, 0.12), ((0, 0.05, 2.5), (0, 0.85, 3.16), 0.06, 0.07)]); trim = 0.98
    for y in (0.55, 1.45): chain((0, y, 3.15), (0, y, 2.86), 0.022)
    prism([(0.30, 1.75), (0.30, 2.88), (1.70, 2.88), (1.70, 1.75), (1.0, 1.52)], 0.07, mat=PLANK); ring([(0.30, 1.75), (0.30, 2.88), (1.70, 2.88), (1.70, 1.75), (1.0, 1.52), (0.301, 1.7499)], 0.07, 0.11, mat=IRON)
    for x, r in ((0.05, 0), (-0.05, math.pi)): put(lambda: F.gear(0.42, 14, 0.05, COPPER, 5), (x, trim, 2.33), r)
    lantern((0, -0.32, 2.45), 0.55); bars([((0, 0, 3.1), (0, -0.34, 3.1), 0.05, 0.05), ((0, -0.32, 3.1), (0, -0.32, 3.0), 0.03, 0.03)]); hs.light("lamp", (0, -0.32, 2.7), 18, LAMPC, 600); hs.cbox("post", (0, 0, 1.3), (0.55, 0.55, 4.6)); finish(KIND, "Sign", hs, 6000)


def walls():
    """4 m of the village's wall along Y (its outside +X), 3.2 m high; the gate: two towers with 6 m between them, two leaves"""
    hs = House(0); box((0.55, 4.0, 3.55), at=(0, 0, v.DEEP), mat=BRICK); box((0.75, 4.0, 1.35), at=(0, 0, v.DEEP), mat=IRON); box((0.72, 4.0, 0.14), at=(0, 0, 2.5), mat=IRON)
    box((0.12, 4.0, 0.65), at=(0, 0, 2.55), mat=IRON); R = []
    for y in (-1.99, 0.0): box((0.86, 0.36 if y else 0.36, 4.0), at=(0, y + (0.18 if y else 0), v.DEEP), mat=IRON, bevel=0.03); box((0.94, 0.44, 0.1), at=(0, y + (0.22 if y else 0), 2.98), mat=COPPER)
    for s in (-1, 1): R += rivet_line((s * 0.375, -2, 0.22), (s * 0.375, 2, 0.22), 16, (s, 0, 0)) + rivet_line((s * 0.36, -2, 2.57), (s * 0.36, 2, 2.57), 16, (s, 0, 0))
    rivets(R, 0.035, COPPER); bars([((0, -1.85 + i * 0.37, 2.6), (0, -1.85 + i * 0.37, 3.2), 0.06, 0.14) for i in range(11)]); tube([(0.36, -2.0, 1.6), (0.36, 2.0, 1.6)], 0.09, COPPER, 8); rod((0.36, 0.9, 1.6), (0.36, 1.1, 1.6), 0.13, COPPER, 8)
    hs.cbox("wall", (0, 0, 1.1), (0.75, 4.0, 4.2)); finish(KIND, "Wall", hs, 6000, module=400)
    hs = House(0)
    for s in (-1, 1):
        y = s * 3.95; box((1.7, 1.9, 6.0), at=(0, y, v.DEEP), mat=BRICK); box((1.85, 2.05, 1.4), at=(0, y, v.DEEP), mat=IRON, bevel=0.03); box((1.9, 2.1, 0.22), at=(0, y, 4.85), mat=IRON, bevel=0.03); corners(-0.85, 0.85, y - 0.95, y + 0.95, 4.9, 0.4, 0.3, IRON, False); cap(0.85, 5.05, 0.8, (0, y), COPPER, 18, 6, 1.0, IRON)
        window(0.8, 1.7, (0.855, y, 2.2), 0, 0.09, 0.14, IRON); window(0.8, 1.7, (-0.855, y, 2.2), math.pi, 0.09, 0.14, IRON); hs.cbox("tower", (0, y, 2.0), (1.8, 2.0, 6.0)); put(lambda: lantern((0, 0, 0), 0.8), (1.15, s * 3.3, 3.2)); bars([((0.8, s * 3.3, 4.15), (1.2, s * 3.3, 4.15), 0.06, 0.08)]); rod((1.15, s * 3.3, 4.0), (1.15, s * 3.3, 4.15), 0.02, IRON, 5); hs.light("lamp", (1.15, s * 3.3, 3.55), 30, LAMPC, 900)
    F.truss((0, -3.1, 4.95), (0, 3.1, 4.95), 0.9, 0.8, 6, 0.07); put(lambda: F.gear(0.95, 22, 0.16, COPPER, 6), (0.55, 0, 5.6)); put(lambda: F.gear(0.95, 22, 0.16, COPPER, 6), (-0.55, 0, 5.6), math.pi); hs.cbox("beam", (0, 0, 5.3), (0.9, 6.0, 0.8)); finish(KIND, "Gate", hs, 9000, opening=600, clear_height=495, leaves={"GateLeafL": v.ue((0, -3.0, 0)), "GateLeafR": v.ue((0, 3.0, 0))})
    for nm, s in (("GateLeafL", 1), ("GateLeafR", -1)):
        w = 2.96; Y = lambda a: s * a; box((0.10, w, 3.0), at=(0, Y(w / 2 + 0.01), 0.10), mat=PLANK); bars([((0, Y(0.10), 0.08), (0, Y(0.10), 3.25), 0.18, 0.18), ((0, Y(w - 0.08), 0.08), (0, Y(w - 0.08), 3.25), 0.18, 0.16)] + [((0, Y(0.05), z), (0, Y(w), z), 0.17, 0.2) for z in (0.25, 1.65, 3.05)] + [((0, Y(0.15), 0.3), (0, Y(w - 0.1), 1.6), 0.15, 0.14), ((0, Y(w - 0.1), 1.7), (0, Y(0.15), 3.0), 0.15, 0.14)])
        rivets([q for x in (-1, 1) for z in (0.25, 1.65, 3.05) for q in rivet_line((x * 0.085, Y(0.1), z), (x * 0.085, Y(w - 0.1), z), 9, (x, 0, 0))], 0.035, COPPER); turned([(0.3, -0.13), (0.42, -0.13), (0.42, 0.13), (0.3, 0.13), (0.3, -0.13)], (0, Y(w - 0.75), 1.65), "X", BRASS, 18); finish(KIND, nm, None, 6000, hinge="at the pivot, on the lane's ground", width=round(-s * 300))


def pipe_bridge():
    """three mains over a lane of 6 m on two posts: 4.6 m clear"""
    hs = House(0); H = 4.75
    for s in (-1, 1): y = s * 3.7; box((1.0, 1.0, 1.7), at=(0, y, v.DEEP), mat=BRICK, bevel=0.03); box((1.1, 1.1, 0.12), at=(0, y, 0.68), mat=IRON); F.mast(0.36, 0.36, 0.75, H, 3, 0.11, 0.05, (0, y)); pipe([(0, y, 0.7), (0, y, H + 0.9), (0, y * 0.75, H + 0.9)], 0.15, COPPER, 8); hs.cbox("post", (0, y, 1.9), (1.0, 1.0, 5.8))
    F.truss((0, -4.2, H), (0, 4.2, H), 0.95, 0.62, 8, 0.06)
    for x, r, z, m in ((-0.27, 0.19, H + 0.86, COPPER), (0.28, 0.14, H + 0.82, IRON)):
        tube([(x, -4.4, z), (x, 4.4, z)], r, m, 10)
        for y in (-4.4, -2.1, 0, 2.1, 4.4): rod((x, y - 0.05, z), (x, y + 0.05, z), r * 1.3, m, 10)
    gauge((0.5, 0, H + 0.3), 0.26); gauge((-0.5, 0, H + 0.3), 0.26, math.pi); handwheel(0.26, (0.28, 1.0, H + 1.3), "Z"); rod((0.28, 1.0, H + 0.85), (0.28, 1.0, H + 1.28), 0.04, BRASS, 6)
    for s in (-1, 1): lantern((0.62, s * 2.6, H - 0.12), 0.62); bars([((0.4, s * 2.6, H + 0.55), (0.68, s * 2.6, H + 0.55), 0.05, 0.05)]); hs.light("lamp", (0.62, s * 2.6, H + 0.15), 28, LAMPC, 900)
    hs.cbox("beam", (0, 0, H + 0.4), (1.0, 8.8, 0.9)); finish(KIND, "PipeBridge", hs, 6000, clear_height=463, lane=600)


def bench():
    hs = House(0); box((0.46, 2.0, 0.08), at=(0, 0, 0.42), mat=PLANK); box((0.06, 2.0, 0.34), at=(-0.27, 0, 0.62), mat=PLANK, rot=(0, -0.15, 0))
    for s in (-1, 1): put(lambda: F.gear(0.24, 10, 0.07, IRON, 5), (0, s * 0.78, 0.20), math.pi / 2); bars([((-0.22, s * 0.78, -0.3), (-0.31, s * 0.78, 1.0), 0.07, 0.07), ((0.18, s * 0.78, -0.3), (0.18, s * 0.78, 0.42), 0.07, 0.07), ((-0.24, s * 0.78, 0.40), (0.22, s * 0.78, 0.40), 0.07, 0.05)])
    hs.cbox("bench", (-0.03, 0, 0.25), (0.6, 2.0, 0.5)); hs.cbox("back", (-0.28, 0, 0.75), (0.1, 2.0, 0.5)); finish(KIND, "Bench", hs, 6000, seat=50, faces="+X")


def clutter():
    """a yard's heap: a coal bunker, ingots, a crucible, loose gears, a coil of chain"""
    hs = House(0); R = random.Random(5)
    for s in (-1, 1): box((1.5, 0.08, 0.95), at=(-0.55, s * 0.85, -0.25), mat=PLANK)
    box((0.08, 1.78, 0.95), at=(-1.3, 0, -0.25), mat=PLANK); bars([((x, s * 0.92, -0.4), (x, s * 0.92, 0.8), 0.09, 0.09) for x in (-1.3, 0.15) for s in (-1, 1)])
    lathe([(0, 0.72), (0.35, 0.62), (0.75, 0.30), (0.95, -0.1), (0, -0.1)][::-1], at=(-0.55, 0, 0), mat="basalt_rock", seg=11, smooth=False).scale = (0.85, 0.95, 1)
    for i in range(16): r = R.uniform(0.10, 0.2); a = R.uniform(0, TAU); q = R.uniform(0, 0.75); box((r * 1.4, r * 1.2, r), at=(-0.55 + q * 0.85 * math.cos(a), q * math.sin(a), 0.68 - 0.62 * q * q), mat="basalt_rock", rot=(R.uniform(-1, 1), R.uniform(-1, 1), R.uniform(0, 3)), bevel=r * 0.2)
    for i in range(3):
        for j in range(4 - i): box((0.62, 0.17, 0.13), at=(0.95, -1.05 + j * 0.24 + i * 0.12, 0.02 + i * 0.135), mat=COPPER if i % 2 else IRON, bevel=0.025)
    box((0.8, 1.1, 0.06), at=(0.95, -0.68, -0.03), mat=PLANK); put(lambda: F.gear(0.52, 16, 0.12, IRON, 6), (0.42, 1.32, 0.46), 0.5, -0.32); put(lambda: F.gear(0.33, 12, 0.10, BRASS, 5), (1.0, 0.75, 0.09), 0, -math.pi / 2)
    lathe([(0, 0), (0.22, 0), (0.33, 0.55), (0.30, 0.58), (0.25, 0.42), (0, 0.42)], at=(1.25, 0.15, 0), mat=IRON, seg=14); lathe([(0, 0.44), (0.27, 0.44), (0.27, 0.46), (0, 0.46)], at=(1.25, 0.15, 0), mat=MOLTEN, seg=14)
    hs.cbox("heap", (-0.55, 0, 0.3), (1.6, 1.9, 0.8)); hs.cbox("ingots", (0.95, -0.65, 0.2), (0.75, 1.1, 0.45)); finish(KIND, "YardClutter", hs, 6000)


def well():
    """a pump over a brick well: an iron frame, a wheel, a copper hood"""
    hs = House(0); lathe([(0.75, v.DEEP), (1.12, v.DEEP), (1.12, 0.80), (0.75, 0.80), (0.75, v.DEEP)], mat=BRICK, seg=18); lathe([(0.70, 0.80), (1.2, 0.80), (1.2, 0.91), (0.70, 0.91), (0.70, 0.80)], mat=IRON, seg=18); lathe([(0, 0.18), (0.78, 0.18), (0.78, 0.22), (0, 0.22)], mat="water", seg=16); hoop(1.12, 0.22, 0.07, 0.04, seg=18)
    bars([((0, s * 1.0, 0.85), (0, s * 1.0, 2.95), 0.14, 0.14) for s in (-1, 1)] + [((0.0, s * 1.0, 2.45), (0, s * 0.45, 2.92), 0.07, 0.08) for s in (-1, 1)] + [((0, -1.1, 2.95), (0, 1.1, 2.95), 0.14, 0.14)]); rod((0, -1.15, 1.95), (0, 1.35, 1.95), 0.055, IRON, 8); rod((0, -0.42, 1.95), (0, 0.42, 1.95), 0.15, PLANK, 12); handwheel(0.36, (0, 1.32, 1.95), "Y"); chain((0.14, 0, 1.95), (0.14, 0, 1.25), 0.03)
    lathe([(0, 0), (0.15, 0), (0.20, 0.32), (0.18, 0.32), (0.14, 0.05), (0, 0.05)], at=(0.14, 0, 0.92), mat=COPPER, seg=12); vault("Y", -0.95, 0.95, -1.35, 1.35, arc(-0.95, 0.95, 2.95, 3.55, 10), 0.05, ROOF, COPPER, COPPER); hs.cbox("well", (0, 0, 0.0), (2.2, 2.2, 1.85)); hs.cbox("frame", (0, 0, 2.3), (0.4, 2.3, 2.6)); finish(KIND, "Well", hs, 6000)


def wheel(x, y, r, w=0.12, spokes=10, m=IRON, hubm=BRASS):
    turned([(r * 0.88, -w / 2), (r, -w / 2), (r, w / 2), (r * 0.88, w / 2), (r * 0.88, -w / 2)], (x, y, r), "Y", m, 24); turned([(0, -w), (r * 0.17, -w), (r * 0.17, w), (0, w)], (x, y, r), "Y", hubm, 10)
    bars([((x, y, r), (x + r * 0.9 * math.cos(a), y, r + r * 0.9 * math.sin(a)), 0.05, 0.05) for a in [TAU * i / spokes for i in range(spokes)]], m)


def wagon():
    """an ore cart of iron on spoked wheels, its shafts toward +X, coal in it"""
    hs = House(0); R = random.Random(9)
    for x, r in ((-0.85, 0.55), (0.85, 0.48)):
        for s in (-1, 1): wheel(x, s * 0.86, r)
        rod((x, -0.86, r), (x, 0.86, r), 0.05, IRON, 8)
    bars([((-1.45, s * 0.45, 0.78), (1.45, s * 0.45, 0.78), 0.10, 0.14) for s in (-1, 1)] + [((x, -0.6, 0.66), (x, 0.6, 0.66), 0.12, 0.16) for x in (-0.85, 0.85)]); o = box((2.7, 1.5, 0.80), at=(0, 0, 0.86), mat=IRON)
    for q in o.data.vertices:
        if q.co.z < 0.1: q.co.x *= 0.84; q.co.y *= 0.70
    bars([((-1.36, s * 0.76, 1.66), (1.36, s * 0.76, 1.66), 0.08, 0.10) for s in (-1, 1)] + [((s * 1.36, -0.76, 1.66), (s * 1.36, 0.76, 1.66), 0.08, 0.10) for s in (-1, 1)] + [((x * 0.86, s * 0.54, 0.9), (x, s * 0.77, 1.64), 0.07, 0.07) for x in (-0.9, 0.0, 0.9) for s in (-1, 1)], COPPER); rivets([((x, s * 0.79, 1.58), (0, s, 0)) for s in (-1, 1) for x in [-1.25 + i * 0.25 for i in range(11)]], 0.026, BRASS)
    lathe([(0, 1.5), (0.95, 1.5), (0.6, 1.78), (0, 1.92)], mat="basalt_rock", seg=12, smooth=False).scale = (1.32, 0.72, 1)
    for i in range(16): r = R.uniform(0.12, 0.22); x, y = R.uniform(-1.0, 1.0), R.uniform(-0.45, 0.45); box((r * 1.4, r * 1.2, r), at=(x, y, 1.60 + 0.22 * (1 - abs(x)) * (1 - abs(y))), mat="basalt_rock", rot=(R.uniform(-1, 1), R.uniform(-1, 1), R.uniform(0, 3)), bevel=r * 0.2)
    for s in (-1, 1): tube([(1.3, s * 0.45, 0.78), (2.0, s * 0.42, 0.72), (3.1, s * 0.36, 0.62)], 0.045, PLANK, 7)
    bars([((2.95, -0.42, 0.63), (2.95, 0.42, 0.63), 0.06, 0.06)], PLANK); bars([((2.2, -0.41, 0.0), (2.2, -0.41, 0.70), 0.05, 0.05), ((2.2, 0.41, 0.0), (2.2, 0.41, 0.70), 0.05, 0.05)]); hs.cbox("wagon", (0, 0, 0.95), (2.8, 1.8, 1.9)); finish(KIND, "Wagon", hs, 6000)


def square(): village32_paving.square(KIND)
def path(): village32_paving.path(KIND)


PIECES = {"Door": iron_door, "House1": house1, "House2": house2, "House3": house3, "House4": house4, "House5": house5, "ForgeGiant": giant, "ForgeSmall": small_forge, "GearL": moving, "WaterTower": tower_and_chimney, "Fountain": fountain, "LampPost": lamp, "Sign": sign, "Wall": walls, "PipeBridge": pipe_bridge, "Bench": bench, "YardClutter": clutter, "Well": well, "Wagon": wagon, "Square": square, "Path": path}
GROUND = "cobble_soot"
# the pictures' village: [piece, x, y, turn (degrees)]
SCENE = [("Square", 2, 0, 0), ("Path", 12.48, 2.61, 14), ("Path", 16.36, 3.58, 14), ("Path", 20.24, 4.55, 14), ("House1", -17, -14, 0), ("House3", -17, -1, 0), ("House2", -17, 13, 0), ("House4", 0, -25, 90), ("House5", 12, -25, 90), ("House3", 25, -25, 90), ("House1", 2, 27, -90), ("House5", 15, 27, -90),
         ("ForgeGiant", 35, 6, 180), ("ForgeSmall", 38, -16, 180), ("WaterTower", -26, 24, 0), ("Chimney", 46, 21, 0), ("Fountain", 2, 0, 0), ("Well", 12, 10, 30), ("Wagon", 14, -9, 200), ("YardClutter", 21, -12, 160), ("Bench", -3.5, 5.5, -60), ("Bench", -3.5, -5.5, 60), ("Sign", -7, -8, 20), ("PipeBridge", 13, 18.5, 90)] + [("LampPost", x, y, a) for x, y, a in ((-7, 3, 90), (7, -11, 0), (8, 13, 0), (21, -4, 90))] + [("Wall", -30, -18 + 4 * i, 180) for i in range(3)] + [("Gate", -30, 1.0, 180)] + [("Wall", -30, 8.0 + 4 * i, 180) for i in range(3)]
PEOPLE = [(-6, -3, 20), (7, 4, 200), (22, 3, 180), (-22, 1, 0), (9, -16, 90)]
EYES = [((-12.5, 9.0, 2.0), (30, -2, 5.5), 22), ((-46, -44, 30), (10, 0, 3), 32), ((-9, 13, 2.0), (34, 2, 6.5), 26)]
ALWAYS = ["Door"]          # (the houses' walk goes past the open door)
