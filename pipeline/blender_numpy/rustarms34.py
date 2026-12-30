"""The bunkers' own improvised weapons (the list of 2026-12-28, docs/improvements34_plan.md, PR 13): what rustarms32.py's ten did not have, made with its parts
and painted as they are, in an atlas of their own.

    NailGun  FlameThrower          FireAxe  TrenchSpike  BoltCutterGlaive

    blender -b -P rustarms34.py -- <kits dir> <tex dir> [--tiles <list 32's tex/foes/src/maps>] [--only A,B] [--render <dir>] [--size 2048] [--nobake] [--draft]

<kits dir>/SM_Rust_<Name>.fbx (cm, one slot M_Rust_Arms34), <tex dir>/T_Rust_Arms34_D / _N (OpenGL's green) / _ORM.png; SourceArt/list34/rustarms34.json.
The folders by default SourceArt/list34/kits/arms and tex/arms; the painted tiles are list 32's (SourceArt/list32/tex/foes/src/maps: ignored by git, so in another
worktree --tiles names the ones of the tree that has them). --only writes nothing, as there.
The frame of each is rustarms32.py's: the pivot in the middle of the right hand's grip; +X the way of the barrel or the haft; +Z up for a gun, the way the edge
faces for a blade; UE = Blender (x, -y, z)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rustarms32 as R
from rustarms32 import F, V, Arm, box, sheet, turned, pipe, rod, bar, nut, rivet, coil, handle, trigger, opt, DARK, IRON, ARGS
import math

LIST32 = R.ROOT
R.ROOT = os.path.normpath(os.path.join(LIST32, "..", "list34"))
R.KITS = os.path.abspath(ARGS[0]) if ARGS and not ARGS[0].startswith("-") else os.path.join(R.ROOT, "kits", "arms")
R.TEX = os.path.abspath(ARGS[1]) if len(ARGS) > 1 and not ARGS[1].startswith("-") else os.path.join(R.ROOT, "tex", "arms")
R.TILES = F.Tiles(os.path.abspath(opt("--tiles") or os.path.join(LIST32, "tex", "foes", "src", "maps"))); R.TILES.stand_in = R.DRAFT
R.ATLAS = "Rust_Arms34"; R.RECORD = "rustarms34.json"; R.WHERE = "arms"

RED = (0.47, 0.095, 0.06); YELLOW = (0.60, 0.42, 0.07); GREEN = (0.24, 0.31, 0.22); WOOD = (0.29, 0.185, 0.10); BRIGHT = (0.42, 0.40, 0.37)


# ================================================================================================ the guns
def nail_gun():
    """a builder's nailer with its guard sawn away: a drum of nails, an air flask behind, tape round the grip"""
    a = Arm("NailGun", kind="gun, one hand", barrel_axis=[1, 0, 0], up=[0, 0, 1]); ax = V((0.22, 0, 1)).normalized(); z = 0.088
    a.add(handle((0, 0, 0), ax, (1, 0, 0), 0.112, 0.0205, (1.0, 0.80)), "tape", None, grain=tuple(ax), turn=0.016); a.grip(ax, 0.0185, 0.112); a.add([box(ax * -0.061, (0.050, 0.036, 0.012), 0.003, (0, 12, 0))], "steel", dye=DARK, rust=0.6)
    # ---- the housing, its cap, the driver's sleeve and the shoe it is pressed down on
    a.add([sheet([(-0.046, 0.048), (0.100, 0.050), (0.128, 0.060), (0.128, z + 0.030), (0.100, z + 0.042), (-0.030, z + 0.042), (-0.056, z + 0.020)], 0.052, 0.006, seg=2)], "rust", 50, size=0.2, dent=0.25, paint=YELLOW, paint_share=0.10)
    a.add([turned([(0.0, 0), (0.024, 0.001), (0.0275, 0.006), (0.0275, 0.030), (0.022, 0.034)], (0.020, 0, z + 0.040), (0, 0, 1), 16)], "rust", 45, size=0.18, dent=0.2, paint=YELLOW, paint_share=0.02); a.add([rivet((x, y * 0.026, zz), (0, y, 0), 0.0046, 0.003) for y in (1, -1) for x, zz in ((-0.030, 0.066), (0.060, 0.062), (0.112, 0.074), (0.112, 0.110), (-0.022, 0.116))], "steel", 40, dye=IRON, rust=0.45)
    a.add([pipe((0.122, 0, z), 0.112, 0.0150, 0.0060, seg=14, deep=0.05), turned([(0.0150, 0), (0.0205, 0.002), (0.0205, 0.018), (0.0150, 0.020)], (0.128, 0, z), seg=6)], "steel", dye=DARK, rust=0.5)
    a.add([box((0.226, 0, z - 0.020), (0.020, 0.024, 0.018), 0.002), box((0.170, 0, z - 0.022), (0.110, 0.008, 0.007), 0.001)], "steel", 40, dye=BRIGHT, rust=0.35); a.add([coil((0.150, 0, z), (1, 0, 0), 0.0185, 7, 0.0085, 0.0016, 5, 10)], "steel", 80, dye=BRIGHT, rust=0.3)
    # ---- the drum of nails under the sleeve, a strip of them leaving it
    a.add([turned([(0.0, -0.018), (0.034, -0.017), (0.038, -0.013), (0.038, 0.013), (0.034, 0.017), (0.0, 0.018)], (0.092, 0, 0.012), (0, 1, 0), 18)], "rust", 45, size=0.18, dent=0.2, paint=GREEN, paint_share=0.05); a.add([nut((0.092, y * 0.017, 0.012), (0, y, 0), 0.0085, 0.005) for y in (1, -1)], "steel", 40, dye=IRON, rust=0.5)
    a.add([box((0.138, 0, 0.042), (0.024, 0.016, 0.062), 0.002, (0, 38, 0))], "steel", 40, dye=IRON, rust=0.5); a.add([rod((0.112 + 0.010 * i, 0.0105, 0.026 + 0.0085 * i), (0.140 + 0.010 * i, 0.0105, 0.004 + 0.0085 * i), 0.0014, 5) for i in range(5)], "steel", 60, dye=BRIGHT, rust=0.35)
    # ---- the air flask behind, its hose
    a.add([turned([(0.0, 0), (0.012, 0.001), (0.0185, 0.008), (0.0200, 0.018), (0.0200, 0.082), (0.0165, 0.092), (0.008, 0.098), (0.008, 0.108), (0.0, 0.110)], (-0.050, 0, z + 0.014), (-1, 0, 0), 14)], "rust", 50, size=0.18, dent=0.15, paint=(0.20, 0.33, 0.36), paint_share=0.12)
    a.add([bar([(-0.150, 0, z + 0.014), (-0.168, 0.008, z), (-0.140, 0.026, z - 0.022), (-0.085, 0.030, z - 0.020), (-0.036, 0.026, z - 0.010)], 0.0042, 7, 3)], "leather", 80, dye=(0.09, 0.085, 0.08)); trigger(a, 0.034, 0.050)
    a.rec.update(muzzle_cm=[23.6, 0, round(z * 100, 1)], left_hand_cm=[1.0, 2.5, -1.0], left_hand_note="over the right hand when two are used"); return a


def flame_thrower():
    """a lance of pipe over two fuel bottles, a pilot flame's jet under its mouth"""
    a = Arm("FlameThrower", kind="gun, two hands", barrel_axis=[1, 0, 0], up=[0, 0, 1]); ax = V((0.30, 0, 1)).normalized(); z = 0.092
    a.add(handle((0, 0, 0), ax, (1, 0, 0), 0.108, 0.0195, (1.0, 0.78)), "tape", None, grain=tuple(ax), turn=0.017); a.grip(ax, 0.0178, 0.108)
    a.add([box((0.080, 0, z - 0.002), (0.220, 0.042, 0.048), 0.004), box((0.020, 0, 0.060), (0.080, 0.028, 0.020), 0.002)], "rust", size=0.22, dent=0.35, paint=RED, paint_share=0.0); a.add([rivet((x, y * 0.021, z + dz), (0, y, 0), 0.0045, 0.003) for y in (1, -1) for x in (-0.010, 0.080, 0.170) for dz in (0.015, -0.017)], "steel", 40, dye=IRON, rust=0.5)
    # ---- the lance: its pipe, a sleeve with holes for the hand, the flared mouth blackened by its own fire
    a.add([pipe((0.185, 0, z), 0.470, 0.0150, 0.0095, seg=14), turned([(0.0150, 0), (0.0220, 0.002), (0.0220, 0.026), (0.0150, 0.028)], (0.190, 0, z), seg=6), turned([(0.0150, 0), (0.0190, 0.003), (0.0190, 0.020), (0.0150, 0.023)], (0.520, 0, z), seg=8)], "steel", dye=DARK, rust=0.62)
    a.add([turned([(0.0152, 0), (0.0215, 0.004), (0.0215, 0.150), (0.0152, 0.154)], (0.290, 0, z), seg=16)], "rust", 50, size=0.2, dent=0.2); a.add([turned([(0.0150, 0), (0.0170, 0.010), (0.0290, 0.070), (0.0310, 0.074), (0.0285, 0.074), (0.0150, 0.012)], (0.650, 0, z), seg=16)], "steel", 50, dye=(0.10, 0.09, 0.085), rust=0.35)
    # ---- the pilot jet, its thin pipe back to the valve; the valve's wheel
    a.add([bar([(0.700, 0, z - 0.040), (0.640, 0, z - 0.036), (0.480, 0, z - 0.030), (0.200, 0.012, z - 0.034)], 0.0040, 7, 3), turned([(0.0040, 0), (0.0075, 0.002), (0.0075, 0.016), (0.0045, 0.020)], (0.690, 0, z - 0.040), (1, 0, 0), 8), box((0.640, 0, z - 0.020), (0.012, 0.012, 0.036), 0.002)], "steel", 60, dye=(0.42, 0.27, 0.15), rust=0.35)
    a.add([F.tube([V((0.150, -0.040 - 0.0, z)) + V((math.cos(t), 0, math.sin(t))) * 0.020 for t in [2 * math.pi * i / 12 for i in range(13)]], 0.0034, 6), rod((0.150, -0.018, z), (0.150, -0.044, z), 0.0042), rod((0.131, -0.040, z), (0.169, -0.040, z), 0.0028), rod((0.150, -0.040, z - 0.019), (0.150, -0.040, z + 0.019), 0.0028)], "rust", 60, size=0.15, dent=0.05, paint=RED, paint_share=0.15)
    # ---- two bottles side by side under the body, strapped; their hoses
    for y in (0.034, -0.034):
        a.add([turned([(0.0, 0), (0.020, 0.001), (0.030, 0.010), (0.0325, 0.024), (0.0325, 0.190), (0.0275, 0.208), (0.013, 0.218), (0.013, 0.232), (0.0, 0.234)], (0.075, y, 0.018), seg=16)], "rust", 50, size=0.2, dent=0.25, paint=YELLOW if y > 0 else RED, paint_share=0.08)
        a.add([bar([(0.308, y, 0.018), (0.330, y, 0.022), (0.336, y * 0.7, 0.045), (0.300, y * 0.5, 0.062), (0.230, y * 0.45, z - 0.022)], 0.0050, 7, 3)], "leather", 80, dye=(0.09, 0.085, 0.08))
    a.add([box((x, 0, 0.018), (0.016, 0.140, 0.071), 0.010, seg=2) for x in (0.120, 0.235)], "steel", 60, dye=IRON, rust=0.55); a.add([box((x, 0, 0.060), (0.014, 0.024, 0.030), 0.002) for x in (0.120, 0.170)], "steel", dye=DARK, rust=0.6); trigger(a, 0.036, 0.050)
    # ---- a frame of rod for the shoulder
    a.add([bar([(-0.026, 0, z + 0.010), (-0.120, 0, z + 0.008), (-0.255, 0, z + 0.002)], 0.0090, 9, 3), bar([(-0.026, 0, z - 0.016), (-0.120, 0, z - 0.040), (-0.255, 0, z - 0.085)], 0.0075, 8, 3)], "steel", 60, dye=DARK, rust=0.6); a.add([box((-0.262, 0, z - 0.042), (0.022, 0.038, 0.125), 0.005, (0, 3, 0), seg=2)], "leather", 60, dye=(0.21, 0.13, 0.08))
    a.rec.update(muzzle_cm=[72.4, 0, round(z * 100, 1)], left_hand_cm=[36.0, 0, round((z - 0.022) * 100, 1)]); return a


# ================================================================================================ the blades
def fire_axe():
    """a firefighter's axe out of its wall case: an ash haft, a red head gone to rust, its edge ground bright again"""
    a = Arm("FireAxe", kind="edge, two hands", haft_axis=[1, 0, 0], edge_faces=[0, 0, 1])
    pts = F.curve([(-0.215, 0, -0.022), (-0.190, 0, -0.012), (-0.120, 0, 0.002), (0.0, 0, 0.0), (0.250, 0, -0.004), (0.480, 0, 0.0), (0.640, 0, 0.0)], 4); a.add(F.tube(pts, [0.0225 if i < 2 else 0.0170 for i in range(len(pts))], 12, side=V((0, 0, 1))), "wood", 70, grain=(1, 0, 0), dye=WOOD)
    # ---- the head: a body round the haft, the bit flaring up to its edge, the spike behind
    a.add([box((0.590, 0, 0.002), (0.066, 0.040, 0.062), 0.005, seg=2)], "rust", 50, size=0.2, dent=0.2, paint=RED, paint_share=0.12)
    a.add([sheet([(0.566, 0.026), (0.614, 0.026), (0.624, 0.070), (0.650, 0.122), (0.632, 0.134), (0.600, 0.141), (0.570, 0.142), (0.540, 0.137), (0.516, 0.126), (0.552, 0.070)], 0.026, 0.002, thin={3: 0.05, 4: 0.05, 5: 0.05, 6: 0.05, 7: 0.05, 8: 0.05, 2: 0.55, 9: 0.55})], "rust", 25, size=0.2, dent=0.12, paint=RED, paint_share=0.02)
    a.add([sheet([(0.570, -0.024), (0.612, -0.024), (0.604, -0.060), (0.622, -0.118), (0.596, -0.078), (0.580, -0.052)], 0.022, 0.0015, thin={2: 0.7, 3: 0.08, 4: 0.6})], "rust", 30, size=0.2, dent=0.1, paint=RED, paint_share=0.04)
    a.add([box((0.628, 0, 0.0), (0.012, 0.012, 0.030), 0.002)] + [rivet((0.590, y * 0.020, 0.0), (0, y, 0), 0.007, 0.004) for y in (1, -1)], "steel", 40, dye=IRON, rust=0.5)
    # ---- the hold's leather, a cord at its foot; wire where the haft split
    a.add([handle((0, 0, 0), (1, 0, 0), (0, 0, 1), 0.225, 0.0200, (1, 0.88))], "leather", None, dye=(0.225, 0.135, 0.08)); a.add([coil((x, 0, 0.0), (1, 0, 0), 0.0190, 6, 0.0048, 0.0021, 5, 10) for x in (0.330, 0.500)], "steel", 80, dye=BRIGHT, rust=0.4)
    a.grip((1, 0, 0), 0.0195, 0.22); a.rec["head"] = (0.50, 0.66); a.rec["left_hand_cm"] = [20.0, 0, 0]; return a


def trench_spike():
    """a length of rebar ground to a point, welded to a guard of four rings for the knuckles"""
    a = Arm("TrenchSpike", kind="edge, one hand", blade_axis=[1, 0, 0], edge_faces=[0, 0, 1])
    P = [V((-0.070 + 0.300 * i / 6, 0, 0)) for i in range(7)]; a.add(F.tube(P, 0.0085, 8), "bar", 60, **F.along(P), rib=0.014, size=0.2)
    # ---- ground to three flats: its point bright
    a.add([turned([(0.0092, 0), (0.0088, 0.040), (0.0064, 0.120), (0.0034, 0.170), (0.0, 0.196)], (0.226, 0, 0), seg=3)], "steel", 25, dye=(0.44, 0.42, 0.39), rust=0.30)
    # ---- the guard: a plate before the fist, the bow round it, four studs; a cap to strike with
    a.add([sheet([(0.064, -0.030), (0.074, -0.032), (0.076, 0.0), (0.074, 0.046), (0.062, 0.050), (0.064, 0.0)], 0.030, 0.002)], "steel", 45, dye=IRON, rust=0.55)
    a.add([sheet([(0.070, 0.040), (0.072, 0.054), (0.040, 0.062), (0.0, 0.064), (-0.040, 0.062), (-0.078, 0.050), (-0.080, 0.0), (-0.070, 0.0), (-0.068, 0.042), (-0.036, 0.050), (0.0, 0.052), (0.036, 0.050)], 0.020, 0.002)], "rust", 45, size=0.18, dent=0.2)
    a.add([turned([(0.0085, 0), (0.0080, 0.004), (0.0045, 0.012), (0.0, 0.016)], (x, 0, 0.062), (0, 0, 1), 6) for x in (0.045, 0.016, -0.016, -0.045)] + [nut((-0.086, 0, 0), (1, 0, 0), 0.0165, 0.016)], "steel", 40, dye=BRIGHT, rust=0.35)
    a.add([handle((0, 0, 0), (1, 0, 0), (0, 0, 1), 0.120, 0.0185, (1.0, 0.85))], "tape", None, grain=(1, 0.05, 0), turn=0.017); a.add([coil((0.084, 0, 0), (1, 0, 0), 0.0105, 6, 0.0044, 0.0018, 5, 10)], "steel", 80, dye=BRIGHT, rust=0.4)
    a.grip((1, 0, 0), 0.0175, 0.12); a.rec["head"] = (0.10, 0.43); return a


def bolt_cutter_glaive():
    """long bolt cutters with one jaw taken off and a scythe of plate bolted in its place, their two arms bound into one haft"""
    a = Arm("BoltCutterGlaive", kind="edge, two hands", haft_axis=[1, 0, 0], edge_faces=[0, 0, 1])
    for s in (1, -1): a.add([F.tube(F.curve([(-0.400, 0, s * 0.026), (-0.300, 0, s * 0.017), (-0.140, 0, s * 0.0105), (0.350, 0, s * 0.0105), (0.560, 0, s * 0.014), (0.640, 0, s * 0.022)], 4), 0.0100, 9)], "rust", 60, size=0.2, dent=0.12, paint=RED, paint_share=0.05)
    a.add([F.tube([(-0.415 + 0.024 * i, 0, s * (0.0275 - 0.0012 * i)) for i in range(5)], [0.0128, 0.0140, 0.0140, 0.0140, 0.0128], 10) for s in (1, -1)], "leather", 60, dye=(0.09, 0.085, 0.08))
    # ---- the cutter's joint: two side plates, their bolts; the jaw that is left, below
    a.add([sheet([(0.600, -0.036), (0.700, -0.042), (0.735, -0.020), (0.735, 0.022), (0.700, 0.044), (0.600, 0.036)], 0.0060, 0.0015, y=y * 0.0155) for y in (1, -1)], "steel", 45, dye=IRON, rust=0.5); a.add([nut((x, y * 0.0185, zz), (0, y, 0), 0.0105, 0.0085) for y in (1, -1) for x, zz in ((0.625, 0.020), (0.625, -0.020), (0.700, 0.0))], "steel", 40, dye=BRIGHT, rust=0.45)
    a.add([sheet([(0.690, -0.034), (0.760, -0.040), (0.815, -0.030), (0.838, -0.010), (0.832, 0.002), (0.780, -0.010), (0.720, -0.006)], 0.024, 0.003, thin={4: 0.25, 5: 0.35})], "steel", 35, dye=DARK, rust=0.5)
    # ---- the blade: a long curve of plate, its ground edge up, the point forward
    a.add([sheet([(0.660, 0.006), (0.720, 0.004), (0.860, 0.030), (0.980, 0.036), (1.085, 0.014), (1.120, -0.006), (1.095, 0.052), (1.020, 0.094), (0.920, 0.112), (0.810, 0.104), (0.715, 0.070), (0.670, 0.040)], 0.0062, 0.0, thin={5: 0.06, 6: 0.06, 7: 0.06, 8: 0.06, 9: 0.06, 10: 0.10})], "steel", 20, dye=(0.35, 0.33, 0.305), rust=0.58)
    # ---- bound into one haft: tape at the hold, wire above and below
    a.add([handle((0, 0, 0), (1, 0, 0), (0, 0, 1), 0.260, 0.0225, (1.0, 0.72))], "tape", None, grain=(1, 0.05, 0), turn=0.019); a.add([coil((x, 0, 0), (1, 0, 0), 0.0235, 5, 0.0055, 0.0021, 5, 12) for x in (-0.215, 0.180, 0.440)], "steel", 80, dye=BRIGHT, rust=0.4)
    a.grip((1, 0, 0), 0.0200, 0.25); a.rec["head"] = (0.66, 1.13); a.rec["left_hand_cm"] = [24.0, 0, 0]; return a


R.MAKE = [nail_gun, flame_thrower, fire_axe, trench_spike, bolt_cutter_glaive]
R.DENSITY = {"NailGun": 1.35, "FlameThrower": 1.0, "FireAxe": 1.0, "TrenchSpike": 1.5, "BoltCutterGlaive": 0.95}

if __name__ == "__main__": R.main()
