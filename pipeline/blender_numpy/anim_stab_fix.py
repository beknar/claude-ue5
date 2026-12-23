"""The Martial Artist's three dagger stabs moved as three videos move (the user's of 2026-12-22; in Blender and the viewer only, the game as it was):

  Stab1  the straight stab: the right foot steps, then the right hand goes straight out at shoulder height, the blade in line with the forearm,
         the forefinger laid along it, the palm turning down on the way; the left guards at her chin
  Stab2  the reverse grip (the blade out of the little finger's side): from under her chin the fist is punched straight out, the blade hanging down
  Stab3  both daggers in the reverse grip, the arms half a round apart: each rises from low before her, out ahead, up over her head and folds
         back past her cheek and her chest; four cuts, right, left, right, left, the chest turning with each

  blender -b -P anim_stab_fix.py -- <export dir> <Hero> <Stab1,Stab2,Stab3 (or some)> <overlay dir> [--record <folder>] [--fist <json>]

Writes <overlay>/<Hero>/clips/<clip>.glb and <overlay>/<Hero>/clip_grips.json: how the blades lie in each hand in these clips, a turn of the
hand's frame put before the game's own grip (hero_viewer.py's; her 60 blades share one line and one edge way, so one turn does for all).
The hands' fingers are solved once and kept in the --fist file.

Another hero takes the same three (the Rogue, the user's of 2026-12-22: "replace the rogue's stabs with the martial artist's stabs"): the turns and
the arms' ways are the same, the feet's places go by her legs' length and the hilt's place in the hand by her palm's (both 1 for the Martial Artist,
whose numbers these are), and a cloak with bones of its own hangs from her upper back (hang()).
"""
import argparse, json, math, os, re, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M
import anim_chi_fix as C
from anim_chi_fix import X, Y, Z, cubic, smooth, blend, keep_fists, make_fist, report, turned, lines_apart
from anim_elbow_fix import unit, rot3, m2q, turn_of
from anim_slash_fix import crossings, write

BLADE = "Dagger"
HOLD_R = 1.0                               # (cm: the fingers' skin off the hilt's line)
OUT = 2.4                                  # (cm: the hilt's line out of the middle of the hand, on the palm's skin)
LEG, PALM = 0.768, 0.1082                  # (m: the Martial Artist's leg, hip to ankle, and palm, wrist to the middle knuckle: the tracks and the holds are hers)
CLOAK = ((0.0, 0.0), (0.35, 0.04), (0.6, 0.08), (0.8, 0.12))    # (each bone down a cloak's chain: its share of the hips' turn against her upper back's, its lag in s)
BACK, LEAN, GATHER, HEM = (0.0, 0.6, 0.9, 1.0), 14.0, 0.15, 1.0   # (to keep the hem over the floor as she sinks: each bone's share of a turn back, the most of it in
                                           #  degrees, then the cloth gathered by so much of its length at most; the hem's height in cm)
ROOM = {"Rogue": 0.12}                     # (a hero's own room at her waist: a low hand so much further out, in arm's lengths)
SABRE = 27.0                               # (degrees between the hand's way and the blade laid along it)
# The tracks are anim_chi_fix.py's (pel, che, head: turn toward her left, tilt to her left, tilt to the front; at: the pelvis' place, her left and
# front; fl / fr_: a foot's ball on the ground (her left, front, up; m), its turn, its heel's lift), here from the middle between her feet.
#   ar / al  the wrist from its shoulder in arm's lengths (front, up, inward)      pr / pl  the palm's way (front, up, inward)
#   pol      where the right elbow points (outward, up, front) when it is not down and a little out
#   wr / wl  the wrist (flexion, deviation toward the thumb; degrees)              grip     how the right and the left hand hold
STABS = {
    "Stab1": {"length": 2.00, "hit": 0.90, "grip": ("sabre", "reverse"),
        "pel": [(0, 22, 0, 2), (.30, 20, 0, 3), (.60, 22, 0, 4), (.78, 34, 0, 5), (.90, 42, 0, 6), (1.20, 42, 0, 6), (1.42, 28, 0, 4), (1.65, 21, 0, 3), (2.0, 22, 0, 2)],
        "che": [(0, -8, 0, 4), (.35, -14, 0, 5), (.60, -8, 0, 6), (.72, 20, 0, 8), (.82, 42, 0, 9), (.90, 50, 0, 9), (1.20, 50, 0, 9), (1.32, 36, 0, 8), (1.45, 8, 0, 6), (1.60, -8, 0, 5), (2.0, -8, 0, 4)],
        "head": [(0, 0, 0, 3), (.60, 2, 0, 4), (.90, 10, 0, 4), (1.20, 10, 0, 4), (1.55, 0, 0, 3), (2.0, 0, 0, 3)],
        "at": [(0, 0, -.02), (.12, 0, -.03), (.38, 0, .10), (.62, 0, .16), (.90, 0, .25), (1.20, 0, .25), (1.45, 0, .17), (1.72, 0, .05), (2.0, 0, -.02)],
        "fr": [(0, .955), (.38, .93), (.62, .925), (.90, .93), (1.20, .93), (1.50, .93), (2.0, .955)], "sup": [(0, 0), (.36, 0), (.60, .8), (1.40, .8), (1.58, 0), (2.0, 0)],
        "fr_": [(0, -.09, .16, 0, 6, 0), (.08, -.09, .16, 0, 6, 6), (.20, -.09, .28, .05, 5, -6), (.33, -.09, .42, .015, 4, -10), (.40, -.09, .42, 0, 4, 0), (1.56, -.09, .42, 0, 4, 0), (1.66, -.09, .36, .035, 5, 4), (1.78, -.09, .18, .02, 6, 0), (1.86, -.09, .16, 0, 6, 0), (2.0, -.09, .16, 0, 6, 0)],
        "fl": [(0, .10, -.19, 0, 42, 10), (.30, .10, -.19, 0, 42, 20), (.62, .10, -.19, 0, 40, 34), (.76, .10, -.14, .015, 34, 38), (.92, .10, -.05, 0, 32, 28), (1.20, .10, -.05, 0, 32, 28), (1.46, .10, -.05, 0, 34, 26), (1.60, .10, -.12, .02, 38, 24), (1.74, .10, -.19, 0, 42, 14), (2.0, .10, -.19, 0, 42, 10)],
        "ar": [(0, .44, -.51, .06), (.40, .41, -.51, .06), (.55, .45, -.48, .06), (.65, .61, -.35, .06), (.75, .83, -.21, .02), (.83, .94, -.12, -.03), (.90, .99, -.08, -.06), (1.20, .99, -.08, -.06), (1.30, .88, -.13, -.02), (1.40, .64, -.28, .06), (1.52, .47, -.44, .06), (1.68, .43, -.51, .06), (2.0, .44, -.51, .06)],
        "pol": (.12, -.70, -.70),
        "al": [(0, .50, -.04, .06), (.60, .48, -.03, .06), (.80, .46, -.06, -.12), (.90, .46, -.08, -.18), (1.20, .46, -.08, -.18), (1.50, .48, -.04, .0), (2.0, .50, -.04, .06)],
        "pr": [(0, .0, -.35, .94), (.55, 0, -.35, .94), (.88, 0, -.85, .52), (1.20, 0, -.85, .52), (1.55, 0, -.35, .94), (2.0, 0, -.35, .94)], "pl": [(0, .8, .0, .7), (2.0, .8, 0, .7)],
        "wr": [(0, 0, -22), (2.0, 0, -22)], "wl": [(0, 0, -6), (2.0, 0, -6)]},
    "Stab2": {"length": 1.70, "hit": 0.66, "grip": ("reverse", "reverse"),
        "pel": [(0, 26, 0, 1), (.20, 24, 0, 1), (.45, 34, 0, 2), (.66, 40, 0, 3), (.95, 40, 0, 3), (1.25, 31, 0, 2), (1.70, 26, 0, 1)],
        "che": [(0, 22, 0, 3), (.16, 18, 0, 3), (.32, 30, 0, 4), (.48, 46, 0, 5), (.62, 54, 0, 6), (.95, 54, 0, 6), (1.10, 45, 0, 5), (1.30, 28, 0, 4), (1.55, 22, 0, 3), (1.70, 22, 0, 3)],
        "head": [(0, 2, 0, 3), (.62, 8, 0, 4), (.95, 8, 0, 4), (1.50, 2, 0, 3), (1.70, 2, 0, 3)],
        "at": [(0, 0, -.01), (.18, 0, -.03), (.62, 0, .06), (.95, 0, .06), (1.35, 0, .0), (1.70, 0, -.01)], "fr": [(0, .955), (.62, .945), (.95, .945), (1.70, .955)], "sup": [(0, 0), (1.7, 0)],
        "fr_": [(0, -.09, .20, 0, 6, 0), (1.70, -.09, .20, 0, 6, 0)], "fl": [(0, .10, -.21, 0, 44, 12), (.18, .10, -.21, 0, 44, 10), (.62, .10, -.21, 0, 36, 24), (.95, .10, -.21, 0, 36, 24), (1.40, .10, -.21, 0, 44, 12), (1.70, .10, -.21, 0, 44, 12)],
        "ar": [(0, .42, -.20, .10), (.12, .41, -.19, .10), (.21, .49, -.14, .06), (.29, .62, -.05, .07), (.37, .77, .01, .11), (.45, .89, .03, .14), (.54, .96, -.01, .14), (.66, .985, -.04, .14), (.95, .985, -.04, .14), (1.05, .92, -.02, .14), (1.15, .78, .0, .13), (1.26, .60, -.06, .08), (1.40, .47, -.16, .08), (1.55, .42, -.20, .10), (1.70, .42, -.20, .10)],
        "al": [(0, .54, .01, -.12), (.35, .54, .0, -.15), (.62, .55, -.05, -.20), (.95, .55, -.05, -.20), (1.40, .54, .0, -.12), (1.70, .54, .01, -.12)],
        "pr": [(0, .15, -.10, 1), (.60, .05, -.12, 1), (.95, .05, -.12, 1), (1.70, .15, -.10, 1)], "pl": [(0, .8, 0, .7), (1.70, .8, 0, .7)],
        "wr": [(0, 0, -4), (.60, 0, 4), (.95, 0, 4), (1.70, 0, -4)], "wl": [(0, 0, -6), (1.70, 0, -6)]},
    "Stab3": {"length": 3.00, "hit": 0.47, "grip": ("reverse", "reverse"),
        "pel": [(0, 18, 0, 2), (.20, 24, 0, 3), (.47, 32, 0, 3), (.72, 28, 0, 1), (.98, 16, 0, 2), (1.22, 8, 0, 3), (1.45, 8, 0, 1), (1.62, 18, 0, 2), (1.84, 32, 0, 3), (2.06, 28, 0, 1), (2.30, 14, 0, 2), (2.50, 8, 0, 3), (2.76, 10, 0, 1), (3.0, 18, 0, 2)],
        "che": [(0, 10, 0, 5), (.20, 28, 0, 7), (.47, 46, 0, 5), (.72, 40, 0, -1), (.98, 8, 0, 3), (1.22, -24, 0, 5), (1.45, -26, 0, 0), (1.62, 4, 0, 5), (1.84, 46, 0, 5), (2.06, 38, 0, -1), (2.30, 2, 0, 3), (2.50, -24, 0, 5), (2.76, -22, 0, 0), (3.0, 10, 0, 5)],
        "head": [(0, 2, 0, 3), (.47, 8, 0, 1), (.98, 2, 0, 0), (1.22, -4, 0, 1), (1.62, 2, 0, 3), (1.84, 8, 0, 1), (2.50, -4, 0, 1), (3.0, 2, 0, 3)],
        "at": [(0, 0, .0), (.47, 0, .05), (.98, 0, .01), (1.22, 0, .04), (1.62, 0, .0), (1.84, 0, .05), (2.25, 0, .01), (2.50, 0, .04), (3.0, 0, 0)], "fr": [(0, .93), (.47, .945), (.72, .955), (1.0, .935), (1.22, .945), (1.62, .93), (1.84, .945), (2.06, .955), (2.5, .945), (3.0, .93)], "sup": [(0, 0), (3, 0)],
        "fr_": [(0, -.09, .22, 0, 8, 0), (3.0, -.09, .22, 0, 8, 0)], "fl": [(0, .10, -.23, 0, 40, 16), (.47, .10, -.23, 0, 34, 24), (1.22, .10, -.23, 0, 42, 16), (1.84, .10, -.23, 0, 34, 24), (2.5, .10, -.23, 0, 42, 16), (3.0, .10, -.23, 0, 40, 16)],
        "ar": [(.00, .54, -.62, .06), (.13, .58, -.68, .08), (.24, .70, -.62, .12), (.33, .84, -.44, .10), (.40, .94, -.24, .10), (.47, .98, -.04, .10), (.54, .94, .20, .10), (.62, .82, .44, .10), (.72, .60, .66, .06), (.84, .42, .68, -.17), (.96, .40, .46, -.17), (1.08, .40, .18, -.17), (1.20, .46, -.05, -.08), (1.33, .46, -.28, .03), (1.47, .46, -.48, .10), (1.62, .58, -.61, .08),
               (1.70, .70, -.56, .12), (1.77, .85, -.38, .10), (1.83, .95, -.16, .10), (1.89, .97, .08, .10), (1.96, .88, .32, .10), (2.05, .68, .60, .08), (2.16, .45, .69, -.17), (2.27, .40, .46, -.17), (2.38, .40, .16, -.17), (2.49, .46, -.06, -.08), (2.62, .46, -.28, .03), (2.78, .46, -.48, .10), (3.00, .54, -.62, .06)],
        "al": [(.00, .46, .38, -.17), (.13, .40, .14, -.17), (.26, .49, -.12, -.09), (.40, .46, -.34, .03), (.56, .56, -.52, .08), (.78, .58, -.64, .04), (.92, .58, -.65, .06), (1.01, .68, -.56, .12), (1.08, .82, -.40, .10), (1.15, .93, -.20, .10), (1.22, .98, .00, .10), (1.29, .94, .22, .10), (1.37, .80, .46, .10), (1.46, .62, .60, .06), (1.55, .48, .50, -.17), (1.64, .40, .28, -.17), (1.75, .52, .02, -.08), (1.88, .46, -.26, .03),
               (2.02, .56, -.50, .08), (2.15, .58, -.63, .04), (2.24, .60, -.64, .08), (2.32, .74, -.50, .13), (2.39, .88, -.30, .10), (2.46, .96, -.08, .10), (2.53, .97, .12, .10), (2.61, .90, .32, .10), (2.72, .76, .50, .09), (2.86, .58, .54, .05), (3.00, .46, .38, -.17)],
        "pr": [(0, 0, 0, 1), (3.0, 0, 0, 1)], "pl": [(0, 0, 0, 1), (3.0, 0, 0, 1)], "wr": [(0, 0, 0), (3.0, 0, 0)], "wl": [(0, 0, 0), (3.0, 0, 0)]},
}


def of_hers(x, hers):
    """a length against the Martial Artist's (1 for her own)"""
    k = x / hers; return 1.0 if abs(k - 1) < 0.02 else k


# ---------------------------------------------------------------- the hold
def palm_of(rig, s):
    b, ix = rig.b, rig.ix; return of_hers(float(np.linalg.norm(b.world_rest[ix[f"middle_01_{s}"]][:3, 3] - b.world_rest[ix[f"hand_{s}"]][:3, 3])), PALM)


def hand_axes(rig, s):
    """in the hand's frame: the fingers' way, across the palm toward the thumb, out of the palm"""
    b, ix = rig.b, rig.ix; R = b.world_rest; inv = np.linalg.inv(R[ix[f"hand_{s}"]]); at = lambda n: (inv @ R[ix[f"{n}_{s}"]])[:3, 3]; A = rig.arm[s]
    d = unit(at("middle_01")); k = at("index_01") - at("pinky_01"); k = unit(k - d * (k @ d)); n = -(M._rot3(R[ix[f"hand_{s}"]]).T @ (M._rot3(R[A.la]) @ -A.p0)); return d, k, unit(n - d * (n @ d) - k * (n @ k))


def hold_turn(rig, s, how):
    """(the hand frame's turn put before the game's grip, a point of the hilt's line, the blade's way) for a grip"""
    A = rig.arm[s]; d, k, n = hand_axes(rig, s); u = A.haft[0]; q = palm_of(rig, s); c = A.line + u * ((d * 0.084 * q - A.line) @ u); e = unit(d - u * (d @ u)); a = math.radians(SABRE)
    if how == "reverse": u2 = unit(-k * math.cos(math.radians(8)) + d * math.sin(math.radians(8))); e2 = d; c2 = d * 0.084 * q + n * OUT / 100          # (its edge still to the front)
    else: u2 = d * math.cos(a) + k * math.sin(a); e2 = -k; c2 = d * 0.082 * q + n * (OUT + 0.2) / 100                                                  # (its back up, under the forefinger)
    e2 = unit(e2 - u2 * (e2 @ u2)); B = lambda u, e: np.stack([u, e, np.cross(u, e)], 1); T = np.eye(4); T[:3, :3] = B(u2, e2) @ B(u, e).T; T[:3, 3] = c2 - T[:3, :3] @ c; return T, c2, u2


def lay_finger(rig, s, how, G, c, u, n):
    """sabre: the forefinger straight along the blade, the thumb along the hilt's other side; reverse: the thumb folded across the handle over the forefinger (over a short handle's end)"""
    b, ix = rig.b, rig.ix; jn = [b.name[j] for j in b.joints]; ibm = {m: b.ibm[k] for k, m in enumerate(jn)}; P1 = np.c_[b.P, np.ones(len(b.P))]; d, k, _ = hand_axes(rig, s)
    pts = lambda H, m: (P1[b.dom == m] @ (H[ix[m]] @ ibm[m]).T)[:, :3]; side = unit(np.cross(u, n)); side = side if side @ k > 0 else -side
    R = b.world_rest; inv = np.linalg.inv(R[ix[f"hand_{s}"]]); G = dict(G)
    fing = np.concatenate([pts(G, f"middle_{j}_{s}") for j in ("01", "02", "03")] + ([pts(G, f"index_{j}_{s}") for j in ("01", "02", "03")] if how == "reverse" else []))[::3]
    def turn(H, ch, i, Q):
        H2 = dict(H); p = H[ch[i]][:3, 3]; T = np.eye(4); T[:3, :3] = Q; T[:3, 3] = p - Q @ p
        for j in ch[i:]: H2[j] = T @ H[j]
        return H2
    for f in ("index", "thumb") if how == "sabre" else ("thumb",):
        nm = [f"{f}_{j}_{s}" for j in ("01", "02", "03")]; ch = [ix[m] for m in nm]; H = {**G, **{i: inv @ R[i] for i in ch}}; base = {i: M._rot3(H[i]) for i in ch}
        # (where the last bone's skin lies about the line: the forefinger on the blade's back and its near flat, the thumb on the other flat, further back)
        goal, off = ((c + u * 0.105 + side * 0.010 - n * 0.006, 0.55) if f == "index" else (c + u * 0.052 + n * 0.014 + side * 0.004, 0.75)); v = u
        if how == "reverse": goal, off, v = c - u * 0.026 + n * 0.012 + d * 0.012, 1.1, unit(d - 0.25 * n)
        def cost(H):
            tip = pts(H, nm[2]); way = unit(tip.mean(0) - H[ch[2]][:3, 3]); r = 0.0
            for m, w in ((nm[1], .6), (nm[2], 1.0)):
                V = pts(H, m) - c; q = np.linalg.norm(V - np.outer(V @ u, u), axis=1).min() * 100 - off; r += w * (10 * min(0, q) ** 2 + 1.5 * max(0, q) ** 2)
                D = np.sqrt(((pts(H, m)[::2, None] - fing[None]) ** 2).sum(2)).min() * 100; r += 4 * max(0.0, 0.15 - D) ** 2 * 10
            t = [turn_of(M._rot3(H[ch[0]]) @ base[ch[0]].T)] + [turn_of(M._rot3(H[ch[i]]).T @ M._rot3(H[ch[i + 1]]) @ (base[ch[i]].T @ base[ch[i + 1]]).T) for i in (0, 1)]
            return r + 0.5 * float(((tip.mean(0) - goal) ** 2).sum()) * 1e4 + 14 * (1 - way @ v) + sum(0.0008 * a * a + 0.05 * max(0, a - m) ** 2 for a, m in zip(t, (45, 45, 35)))
        c0 = cost(H)
        for step in (16.0, 8.0, 4.0, 2.0, 1.0):
            for _ in range(20):
                hit = False
                for i in range(3):
                    for ax in np.eye(3):
                        for sg in (-1, 1):
                            H2 = turn(H, ch, i, rot3(ax, sg * step)); q = cost(H2)
                            if q < c0 - 1e-5: H, c0, hit = H2, q, True
                if not hit: break
        G = H; tip = pts(G, nm[2]); print(f"  {f}_{s}: cost {c0:.2f}, {math.degrees(math.acos(min(1, unit(tip.mean(0) - G[ch[2]][:3, 3]) @ v))):.0f} degrees off its way, {np.linalg.norm(tip.mean(0) - goal) * 100:.1f} cm from its place")
    return G


def hands(rig, A, grip):
    """each hand's fingers and its hold for a clip"""
    out = {}
    for s, how in zip("rl", grip):
        arm = rig.arm[s]; arm.hold(A.export, A.hero, BLADE); T, c, u = hold_turn(rig, s, how); key = f"{how}_{s}"
        if key not in rig.fist:
            G = make_fist(rig.b, s, (c, u, HOLD_R))
            G = lay_finger(rig, s, how, G, c, u, hand_axes(rig, s)[2])
            rig.fist[key] = G; keep_fists(A.fist, rig)
        out[s] = (T, rig.fist[key])
    return out


# ---------------------------------------------------------------- a stab
class Stab(C.Kick):
    """a kick's rig with both feet down, the arms' own palms and wrists"""
    def __init__(self, rig, K, W0):
        K = dict(K, arms="ground", air=[(0, 0)], pf=[(0, 0)], th=[(0, 0, -1, 0)], sh=[(0, 0, -1, 0)], kn=[(0, 1, 0, 0)])
        flip = lambda rows, o: [(t, f, u, i * o) for t, f, u, i in rows]                # (inward -> her left: the right arm's as it is, the left's the other way)
        q = of_hers(sum(rig.seg["thigh", "r"][2:]), LEG); far = lambda rows, n: [(v[0], *(x * q for x in v[1:1 + n]), *v[1 + n:]) for v in rows]
        if q != 1: K.update(at=far(K["at"], 2), fl=far(K["fl"], 3), fr_=far(K["fr_"], 3))                                                           # (her stance by her legs)
        w = ROOM.get(rig.hero, 0.0); wide = lambda rows: [(t, f, u, i - w * smooth(-u / 0.35) * smooth((0.95 - math.hypot(f, u)) / 0.25)) for t, f, u, i in rows]
        if w: K.update(ar=wide(K["ar"]), al=wide(K["al"]))
        K["ar"], K["al"] = flip(K["ar"], 1), flip(K["al"], -1); super().__init__(rig, K, W0); self.root = np.zeros(3); self.ball0 = {s: np.zeros(3) for s in "lr"}
        for k, o in (("pr", 1), ("pl", -1)): self.tr[k] = [(t, np.array([i * o, u, f], float)) for t, f, u, i in K[k]]
        for k in ("wr", "wl"): self.tr[k] = [(v[0], v[1:]) for v in K[k]]

    def arms(self, W, t):
        g = self.g; Cs = g.turn(W, g.spine[-1])
        for k, s in (("ar", "r"), ("al", "l")):
            o = X if s == "l" else -X; up = smooth((float(self.at(k, t)[1]) - 0.1) / 0.5); pl = self.K.get("pol", (.55, -1, -.15)) if s == "r" else (.55, -1, -.15)
            d = self.at(k, t); n = float(np.linalg.norm(d)); d = d * ((0.95 + 0.037 * (1 - math.exp(-(n - 0.95) / 0.037))) / n if n > 0.95 else 1)      # (never quite straight: there the elbow snaps)
            g.arm_to(W, s, Cs @ d * sum(g.seg["upperarm", s][2:]), unit(Cs @ (pl[0] * o + pl[1] * Y + pl[2] * Z) * (1 - up) + Cs @ (0.75 * o - 0.7 * Y + 0.35 * Z) * up), unit(self.at("p" + s, t)), tuple(self.at("w" + s, t)), own=True)


def hang(rig, poses, ts):
    """a cloak's chains (summoner5_cloak.py's cloak_<chain>_<bone>, under her upper back): the top as her upper back carries it, further down hanging
    straight and turned more as her hips are, a little behind in time, leaned out behind her and gathered as far as its hem needs to clear the floor;
    every chain alike, so the sheet stays whole"""
    b = rig.b; ch = sorted((int(m.group(2)), i) for i, n in b.name.items() if (m := re.fullmatch(r"cloak_(\d+)_(\d+)", n or "")))
    if not ch: return
    n = len(ts) - 1; dt = float(ts[1] - ts[0]); up = [rig.turn(W, rig.spine[-1]) for W in poses]; hips = [rig.turn(W, rig.ix["pelvis"]) for W in poses]
    hips = [C.yaw_(math.degrees(math.atan2(R[0, 2], R[2, 2]))) for R in hips]
    sel = np.array([n.startswith("cloak") for n in b.dom.astype(str)]); P = np.c_[b.P[sel], np.ones(int(sel.sum()))]; Jn, Wt = b.Jn[sel], b.W[sel]
    def lay(W, j, u):
        back, g = LEAN * min(1.0, 2 * u), 1 - GATHER * max(0.0, 2 * u - 1)
        for k, i in ch:
            k = min(k, len(CLOAK) - 1); share, lag = CLOAK[k]; m = (j - int(round(lag / dt))) % n
            rig.put(W, i, hips[m] @ rot3(X, back * BACK[k]) @ hips[m].T @ blend(up[m], hips[m], share) @ rig.r0[i], None if k == 0 else (lambda a, c: a + (c - a) * g)(W[b.parent[i]][:3, 3], W[i][:3, 3]))
    def low(W):
        T = np.stack([(W[q] @ b.ibm[k])[1] for k, q in enumerate(b.joints)]); return float((Wt * np.einsum("nkj,nj->nk", T[Jn], P)).sum(1).min()) * 100
    need = np.zeros(n + 1)
    for j, W in enumerate(poses):
        lo, hi, V = 0.0, 1.0, dict(W); lay(V, j, 0.0)
        if low(V) >= HEM: continue
        for _ in range(8):
            mid = (lo + hi) / 2; V = dict(W); lay(V, j, mid); lo, hi = (lo, mid) if low(V) >= HEM else (mid, hi)
        need[j] = hi
    g = int(round(0.10 / dt)); ring = need[:-1]; most = np.max([np.roll(ring, k) for k in range(-g, g + 1)], 0); hat = np.hanning(2 * g + 3)[1:-1]     # (never less than it needs, and eased)
    back = sum(np.roll(most, k) * h for k, h in zip(range(-g, g + 1), hat / hat.sum()))
    for j, W in enumerate(poses): lay(W, j, float(back[j % n]))
    print(f"  the cloak leaned back by {LEAN * min(1, 2 * back.min()):.0f} to {LEAN * min(1, 2 * back.max()):.0f} degrees, gathered by {100 * GATHER * max(0, 2 * back.max() - 1):.1f} % at the most, its hem {min(low(W) for W in poses):.1f} cm over the floor at the least")


def blades(rig, H, A, Ws, ts, own, hit):
    """the blades' clearance: through her (seconds, but for the hand and forearm that hold one), and from each other"""
    b = rig.b; dt = float(ts[1] - ts[0]); n, near, worst = {"r": [], "l": []}, [], None
    for t, W in zip(ts, Ws):
        Xs = b.skin(W); L = {}
        for s in "rl":
            arm = rig.arm[s]; T, _ = H[s]; hw = W[arm.hd] @ T; p = lambda q: (hw @ np.r_[q, 1])[:3]; mid = arm.line + arm.haft[0] * ((np.array([0, .084, 0]) - arm.line) @ arm.haft[0]); L[s] = (p(mid + arm.haft[0] * .06), p(arm.line + arm.haft[0] * arm.haft[1]))
            F = b.F[~own[s][b.F].any(1)]
            if crossings(*L[s], Xs, F): n[s].append(round(float(t), 2))
        near.append(lines_apart(*L["r"], *L["l"]))
    W = Ws[int(np.argmin(np.abs(np.array(ts) - hit)))]; way = {}
    for s in "rl":
        arm = rig.arm[s]; u = M._rot3(W[arm.hd]) @ H[s][0][:3, :3] @ arm.haft[0]; f = unit(W[arm.hd][:3, 3] - W[arm.la][:3, 3]); way[s] = {"left_up_front": [round(float(x), 2) for x in u], "off_the_forearm_deg": round(math.degrees(math.acos(float(np.clip(u @ f, -1, 1)))))}
    return {"at_the_hit": way, "through_her_s": {s: round(len(v) * dt, 2) for s, v in n.items()}, "through_her_at": n, "blades_least_apart_cm": [round(min(near), 1), round(float(ts[int(np.argmin(near))]), 2)]}


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser(); [ap.add_argument(n) for n in ("export", "hero", "stabs", "out")]; ap.add_argument("--record", default=""); ap.add_argument("--fist", default=""); A = ap.parse_args(argv)
    d = os.path.join(A.export, A.hero); body = M.Body(os.path.join(d, "mesh.glb")); ix = body.index
    kept = {s: {ix[n]: np.array(T) for n, T in v.items()} for s, v in json.load(open(A.fist, encoding="utf-8")).items()} if A.fist and os.path.exists(A.fist) else None
    rig = C.Rig(body, kept); rig.hero = A.hero; gp = os.path.join(A.out, A.hero, "clip_grips.json"); own = {s: rig.arm[s].own for s in "lr"}
    for st in A.stabs.split(","):
        K = STABS[st]; name = f"AS_{A.hero}_{st}"; src = os.path.join(d, "clips", name + ".glb"); clip = M.Clip(body, src); W0 = body.world(clip.local(0.0)); H = hands(rig, A, K["grip"]); fists = {s: rig.fist[s] for s in "lr"}
        for s in "lr": rig.fist[s] = H[s][1]
        rig.tw = {}; k = Stab(rig, K, W0); end = K["length"]; ts = np.linspace(0, end, int(round(end * C.RATE)) + 1)
        for _ in range(30): k.pose(0.0)                                                 # (the forearms' turn settled before the first key)
        poses = [k.pose(float(t)) for t in ts]; hang(rig, poses, ts)
        loc = lambda W, i: np.linalg.inv(W[body.parent[i]]) @ W[i]; names = [i for i in ix.values() if i in body.parent and body.name[i] != "root" and body.name[body.parent[i]] is not None]
        turns = {body.name[i]: [m2q(M._rot3(loc(W, i))) for W in poses] for i in names}; turns.update({(n, "translation"): [loc(W, ix[n])[:3, 3] for W in poses] for n in ["pelvis"] + [n for n in ix if (n or "").startswith("cloak_")]})
        # (the last 0.15 s eased onto the first pose, so the clip goes round)
        for nm, v in turns.items():
            for j, t in enumerate(ts):
                w = smooth((t - (end - 0.15)) / 0.15)
                if w > 0:
                    if isinstance(nm, tuple): v[j] = v[j] * (1 - w) + v[0] * w
                    else: q = v[j] if v[j] @ v[0] > 0 else -v[j]; q = q * (1 - w) + v[0] * w; v[j] = q / np.linalg.norm(q)
        dst = os.path.join(A.out, A.hero, "clips", name + ".glb"); write(src, dst, body, ts, turns); new = M.Clip(body, dst); n = np.linspace(0, end, int(round(end * 30)) + 1); Ws = [body.world(new.local(float(t))) for t in n]
        m = np.linspace(0, clip.length, 25); b0, _ = report(rig, [body.world(clip.local(float(t))) for t in m], m); b1, rows = report(rig, Ws, n)
        f = [body.world(new.local(t))[ix["pelvis"]] for t in (0.0, end)]; bl = blades(rig, H, A, Ws, n, own, K["hit"])
        rec = {"hero": A.hero, "clip": name, "hit": K["hit"], "grip": dict(zip(("right", "left"), K["grip"])), "before": b0, "after": b1, "blades": bl, "first_last_apart": round(float(np.abs(f[0] - f[1]).max()), 4)}
        print(json.dumps({q: rec[q] for q in ("clip", "after", "blades", "first_last_apart")}))
        L = json.load(open(gp, encoding="utf-8")) if os.path.exists(gp) else []; L = [e for e in L if e["clip"] != name]
        L += [{"clip": name, "bone": f"hand_{s}", "grip": how, "turn": [round(float(x), 6) for x in H[s][0].T.reshape(-1)]} for s, how in zip("rl", K["grip"])]; L.sort(key=lambda e: (e["clip"], e["bone"]))
        with open(gp, "w", encoding="utf-8", newline="\n") as fh: fh.write("[\n " + ",\n ".join(json.dumps(e) for e in L) + "\n]\n")
        if A.record:
            os.makedirs(A.record, exist_ok=True)
            with open(os.path.join(A.record, name + ".json"), "w", encoding="utf-8", newline="\n") as fh: fh.write(json.dumps(rec, indent=1)[:-2] + ',\n "rows": [\n  ' + ",\n  ".join(json.dumps(r) for r in rows) + "\n ]\n}\n")
        for s in "lr": rig.fist[s] = fists[s]


if __name__ == "__main__":
    main()
