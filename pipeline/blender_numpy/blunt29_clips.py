"""The blunt weapons' clips for every hero (the list of 2026-12-17, docs/improvements29.txt: "create animations for every character
for their use"; the plan docs/improvements29_plan.md, PR 18). tripo_build.py's clip maker, on each hero's own rig (after
tripo_proportions: the Warlock's arms lengthened as her build's). Three blows a set:
  one-handed (mace, hammer, flail: the Warrior (Warrior3), the Warlock (DarkCaster), the Rogue (Rogue2 under SK_JRPG_Rogue))
    B29_Smash     an overhead smash: raised over her right shoulder, the head back over it, brought down in front of her
    B29_Swing     a side swing: cocked out to her right, swung round at her chest's height across to her left, her waist turning
    B29_Thrust    a jab: drawn back by her right ribs, the head punched straight out at the foe, the haft rising out of her fist
  two-handed (the maul and the staffs: the Warrior, the Warlock, the Mage (Caster), the Summoner (Summoner5 under Summoner4), the
  Martial Artist (MartialArtist3)): both hands on the haft, the left a fist's span below the right (toward the butt)
    B29_Smash2H   weapon5_clips' overhead chop's places (the haft raised over her head, brought down at full reach)
    B29_Swing2H   weapon5_clips' horizontal sweep's places (round her from her right to her left, the waist turning)
    B29_Thrust2H  a two-handed jab: the hands drawn back by her right hip, then driven out ahead, the haft rising
A hero may have her own places for some two-handed keys (HERO2, by her tag, as weapon5_clips' HERO_PLACES): the Summoner's.
The weapon in the right hand is held as 855's two-handed grips hold a sword (weapon5_clips' "sword" way: the haft along her
thumb's way leaning 25 degrees toward the forearm, through the palm point; its frame's y, the head's spread, the fingers' way),
so 979 bluntclips puts every blunt mesh's frame (979 blunt's, weapon_frames.json) there: the grip point (grip_share up the haft)
under the right palm, the head along the thumb's way. The two-handed set is solved by weapon5_clips' machinery (solve2, swing:
the haft's turn in her hands chosen over the whole clip, the left hand's own turn, her arms clear of her torso and head, the
follow-through solved from the blow's arms); the one-handed set by the same rules for one arm (blunt29's solve1, swing1: the
right hand exactly on its haft way, the wrist kept in its comfortable range, the haft's turn about itself chosen over the clip,
the arm moved out of her body, the left fist in a guard, out for balance or back, as the blow wants). Each clip ends held at its
follow-through (the game blends to her idle).
Measured per clip (<out_dir>/blunt29_times.json and, merged by hero, claude_ue5/SourceArt/list29/blunt29_clips.json):
  - its length, keys and the hit: where the head (a stand-in HEAD cm past the right palm along the haft) moves fastest, relative
    to her pelvis, after the wind-up;
  - the palm on the grip: the right palm is the grip point by construction (the game's grip is made there, 979); the left palm's
    distance from the haft's line and from its place on it, in every frame and half way between frames (each bone's local turn
    slerped, as the engine blends: the in-between measure of dungeon-heroes.md);
  - each wrist's worst degrees past its limits (rogue_clips' FLEX / DEV / TWIST) and past its comfortable range (weapon5_clips'
    COMFORT), frames and in-betweens;
  - her hands' and arms' nearest point outside her torso (weapon5_clips' torso: negative inside), the forearms' gap (two hands),
    the haft's nearest point outside her torso (from its butt, HEAD's second number behind the palm, to the head);
  - what the blow does: the head's drop from the wind-up to the hit (a smash must come down), its way across her (a swing from
    her right to her left), the palm's way forward (a jab).
Pictures (workbench, a cyan haft and an orange head on the right hand along the game's grip; two hands: a magenta bar along the
left hand's own haft way, which must lie on the cyan one): <out_dir>/pics/<clip>_<wind|hit>_<front|side|three_quarter>.png.
Blender (each hero, as its build is made: the same GLB, name, tag and height, so the skeleton is the game's):
  tripo_build.py -- "ai models/Warrior3.glb" <list29>/blunt29_clips/Warrior3 SK_JRPG_Warrior3 Warrior3 165 blunt29_clips.py
  tripo_build.py -- "ai models/Warlock.glb" <list29>/blunt29_clips/DarkCaster SK_JRPG_DarkCaster DarkCaster 170 blunt29_clips.py <jrpg_darkcaster/hair.json>
  tripo_build.py -- <jrpg_rogue/Rogue2_Animated.glb> <list29>/blunt29_clips/Rogue SK_JRPG_Rogue Rogue 170 blunt29_clips.py
  tripo_build.py -- "ai models/Mage.glb" <list29>/blunt29_clips/Caster SK_JRPG_Caster Caster 170 blunt29_clips.py
  tripo_build.py -- <jrpg_summoner4/Summoner5_Animated.glb> <list29>/blunt29_clips/Summoner4 SK_JRPG_Summoner4 Summoner4 168 blunt29_clips.py
  tripo_build.py -- "ai models/MartialArtist3.glb" <list29>/blunt29_clips/MartialArtist SK_JRPG_MartialArtist MartialArtist 165 blunt29_clips.py
(<list29> claude_ue5/SourceArt/list29; give absolute paths). B29_CLIPS=<names> makes some clips only (e.g. B29_Smash,B29_Thrust2H).
Each clip made is kept in B29_CACHE_DIR (default <out_dir>/cache, <clip>.json: every frame's bone turns) and taken from there by a
later run made by the same code (the hash of the helpers and of the clip's hand's section here, kept with it: B29_FRESH=1 solves it
again whatever, B29_KEEP_CACHE=1 or =<names> takes it whatever). The two-handed solves take minutes a clip: run some clips
a process with B29_PART=1 (made and kept only: no measures, pictures or record; give each its own out_dir, the hero's cache dir
in B29_CACHE_DIR), then the whole hero once more: every clip from the cache, measured, pictured and exported.
Alone, for a look without the export: blender -b -P blunt29_clips.py -- <model.glb> <out_dir> <Tag>"""
import json, math, os, sys, time
import bpy
from mathutils import Vector, Quaternion, Matrix
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import caster_clips as C
import darkcaster_clips as DC
import rogue_clips as R
import weapon5_clips as W5
D, F, U = C.D, C.F, C.U
FPS = C.FPS

ONE = ("Warrior3", "DarkCaster", "Rogue")                                   # (tags whose heroes wield a mace, a hammer, a flail)
TWO = ("Warrior3", "DarkCaster", "Caster", "Summoner4", "MartialArtist")    # (the maul's and the staffs')
HEAD = {"1H": (45.0, 10.0), "2H": (110.0, 60.0)}   # (the stand-in: cm past the right palm to the head's middle, cm of it behind the palm:
                                                   # a staff of about 170 held at 0.36 of it from its butt, blunt29.json's grip_share)
TIMES = {"B29_Smash": (0.36, 0.52, 0.74, 1.15), "B29_Swing": (0.32, 0.48, 0.70, 1.10), "B29_Thrust": (0.30, 0.44, 0.64, 1.00),
         "B29_Smash2H": (0.44, 0.62, 0.86, 1.35), "B29_Swing2H": (0.38, 0.56, 0.80, 1.25), "B29_Thrust2H": (0.34, 0.50, 0.72, 1.10)}
# (the keys as played: each on a whole frame. The blow fell between two frames (0.52 s, frame 12.48) and the frame before it held
# the one-handed smash's hammer upright over her outstretched arm; the solves keep TIMES, the clips are played on PLAY: retime)
PLAY = {n: tuple(round(v * FPS) / FPS for v in t[:3]) + (t[3],) for n, t in TIMES.items()}
CLIPS1 = ("B29_Smash", "B29_Swing", "B29_Thrust")
CLIPS2 = ("B29_Smash2H", "B29_Swing2H", "B29_Thrust2H")


def clamp01(x): return min(max(x, 0.0), 1.0)


# ---------------------------------------------------------------- the blow's timing
# (caster_clips.ease between every two keys stops the motion at every key: the head moved fastest half way between the wind-up and
# the blow, the one-handed smash's "hit" at the top of its arc, over her head. The clips are solved with the keys eased linearly
# (LINEAR), then played back on a clock that eases in to the wind-up, speeds up from it to the blow (the blow the fastest moment)
# and slows from it to the follow-through: warp)
EASE = C.ease


class LINEAR:
    def __enter__(self): C.ease = lambda u: u
    def __exit__(self, *a): C.ease = EASE


def head_path(arm, ctx, frames, hand):
    """the head's way relative to her pelvis, its length (cm) from the first frame at each frame"""
    cm = ctx["cm"]; ln = HEAD[hand][0]; pts = []
    for fr in frames:
        set_pose(arm, fr); pr, b = grip_now(arm, ctx); pts.append((pr + b * (ln * cm) - arm.pose.bones["pelvis"].head) / cm)
    acc = [0.0]
    for p0, p1 in zip(pts, pts[1:]): acc.append(acc[-1] + (p1 - p0).length)
    return acc


def warp(t, acc, tw, tr, tf, te, pw, pr, pf):
    """the solved clip's time at the played clip's time t: eased to the wind-up in time; from it to the blow the head's way gone
    as u squared (its speed rising evenly to the blow), from the blow to the follow-through as 1 - (1 - u) squared (falling
    evenly): the head is fastest at the blow whatever the solver did between the keys (timed by the keys alone, the Warlock's
    staff was fastest upright over her head)"""
    # (t on the played keys pw, pr, pf; the solved clip's keys tw, tr, tf, its end te)
    if t <= pw: return tw * EASE(clamp01(t / pw))
    if t >= pf: return tf + (t - pf) * (te - tf) / max(te - pf, 1e-6)
    A = lambda x: acc[min(len(acc) - 1, int(math.floor(x * FPS)))] + (acc[min(len(acc) - 1, int(math.floor(x * FPS)) + 1)] - acc[min(len(acc) - 1, int(math.floor(x * FPS)))]) * (x * FPS - math.floor(x * FPS))
    if t <= pr: u = (t - pw) / (pr - pw); lo, hi = tw, tr; want = A(tw) + (A(tr) - A(tw)) * u * u
    else: u = (t - pr) / (pf - pr); lo, hi = tr, tf; want = A(tr) + (A(tf) - A(tr)) * (1.0 - (1.0 - u) ** 2)
    for _ in range(40):
        mid = 0.5 * (lo + hi)
        if A(mid) < want: lo = mid
        else: hi = mid
    return 0.5 * (lo + hi)


def blend(a, b, u):
    """a pose a share u from a to b as the engine blends: each bone's local turn slerped, its place and scale lerped"""
    out = {}
    for n in a:
        l0, q0, s0 = a[n]; l1, q1, s1 = b[n]
        if q0.dot(q1) < 0.0: q1 = -q1
        out[n] = (l0.lerp(l1, u), q0.slerp(q1, u), s0.lerp(s1, u))
    return out


def retime(arm, ctx, frames, name, hand):
    tw, tr, tf, te = TIMES[name]; pw, pr, pf, _ = PLAY[name]; n = len(frames) - 1; out = []; acc = head_path(arm, ctx, frames, hand)
    for j in range(n + 1):
        x = warp(j / FPS, acc, tw, tr, tf, te, pw, pr, pf) * FPS; i0 = max(0, min(n - 1, int(math.floor(x)))); u = clamp01(x - i0)
        out.append(blend(frames[i0], frames[i0 + 1], u) if u > 1e-4 else dict(frames[i0]))
    return out


# ---------------------------------------------------------------- the one-handed set
# A one-handed pose: (twist, lean, knees, where the right hand goes (cm from the base of her neck: right, forward, up), the haft's way,
# the elbow's way (out, forward, up from her right side), the left arm (upper arm, forearm, hand ways: caster_clips.arm)), and the way
# the head's face should rather lead (the haft's turn about itself is chosen by solve1 / swing1: the edge breaks ties). A fist holds
# the haft across the palm: it leaves the forearm at 65 degrees (the thumb's way leaning 25 toward the forearm), so a haft aimed
# ahead is held with the forearm angled down to it (weapon5_clips' lesson for the two-handed cuts); solve1 turns each key's haft
# within AIM1 degrees to where the wrist takes it.
LG = {"guard": (D("l", 0.30, 0.40, -0.85), D("l", -0.30, 0.90, 0.15), D("l", -0.25, 0.90, 0.30)),     # (the fist before her left chest)
      "out": (D("l", 0.55, 0.25, -0.75), D("l", 0.30, 0.60, -0.55), D("l", 0.20, 0.70, -0.50)),       # (out to her left, for balance)
      "back": (D("l", 0.40, -0.30, -0.85), D("l", 0.25, 0.20, -0.95), D("l", 0.15, 0.35, -0.90))}     # (drawn back by her hip)
POLE1 = (0.7, -0.1, -0.7)
GUARD1 = ((8, 2, 6, (14, 22, -24), D("r", 0.05, 0.55, 0.85), POLE1, LG["guard"]), D("r", 0.0, 0.85, -0.55))


def smash1(k):
    """raised over her right shoulder (the head back over it, the elbow out and up), over the top, down in front of her at full
    reach, on down past her left knee"""
    if k == "guard": return GUARD1
    if k == "wind": return (22, -8, 6, (12, 2, 24), D("r", 0.15, -0.75, 0.65), (0.9, 0.3, 0.25), LG["guard"]), D("r", 0.0, 1.0, 0.3)
    if k == "mid": return (8, 2, 8, (10, 16, 20), D("r", 0.05, 0.25, 1.0), (0.9, 0.2, 0.1), LG["guard"]), D("r", 0.0, 1.0, -0.2)
    if k == "release": return (-8, 12, 12, (6, 30, -18), D("r", -0.05, 0.95, -0.25), POLE1, LG["back"]), D("r", 0.0, -0.25, -1.0)
    # (the head on down ahead of her, not straight down: a fist holds the haft at 65 degrees off the forearm, and aimed 60 degrees
    # down at her belly's height the wrist bent 14 degrees past its limits toward the little finger)
    return (-15, 14, 13, (2, 26, -40), D("r", -0.15, 0.85, -0.5), POLE1, LG["back"]), D("r", 0.0, -0.5, -0.85)


def swing1(k):
    """cocked out to her right (the haft back over her shoulder, as a bat), swung round her at her chest's height, the head level
    as it crosses before her, on round to her left"""
    if k == "guard": return GUARD1
    if k == "wind": return (48, -2, 8, (22, 2, -4), D("r", 0.25, -0.5, 0.85), (0.7, -0.5, -0.5), LG["guard"]), D("r", -0.3, 1.0, 0.0)
    if k == "mid": return (20, 3, 10, (18, 24, -12), D("r", 0.8, 0.5, 0.25), POLE1, LG["guard"]), D("r", -0.4, 0.9, 0.0)
    if k == "release": return (-15, 8, 12, (2, 32, -18), D("r", -0.35, 0.92, 0.15), POLE1, LG["out"]), D("r", -1.0, 0.0, 0.0)
    # (round to her left and still ahead: swung on behind her left side the wrist bent 22 degrees past its limits toward the
    # little finger as the fist rolled over)
    return (-42, 6, 10, (-12, 26, -22), D("r", -0.85, 0.5, 0.05), POLE1, LG["out"]), D("r", -0.5, -0.85, 0.0)


def thrust1(k):
    """drawn back by her right ribs (the haft rising ahead out of her fist), punched straight out at the foe, the waist turning
    into it, eased back a little"""
    if k == "guard": return GUARD1
    if k == "mid": return None
    if k == "wind": return (30, -4, 9, (14, 6, -22), D("r", -0.05, 0.85, 0.5), (0.6, -0.6, -0.5), LG["guard"]), D("r", 0.0, 0.0, 1.0)
    # (the haft rising 40 degrees out of the fist punched ahead: rising 24 the wrist bent 11 to 17 degrees past its limits toward the
    # little finger, the fist holding it at 65 degrees off the forearm)
    if k == "release": return (-12, 12, 14, (4, 38, -16), D("r", -0.08, 0.75, 0.65), POLE1, LG["back"]), D("r", 0.0, -0.65, 0.75)
    return (-6, 9, 12, (8, 30, -18), D("r", -0.05, 0.75, 0.65), POLE1, LG["back"]), D("r", 0.0, -0.65, 0.75)


KEYS1 = {"B29_Smash": smash1, "B29_Swing": swing1, "B29_Thrust": thrust1}
ROUND1 = {"B29_Swing"}                 # (the head swung round her by its compass way, not over the top: weapon5_clips.round_turn)
AIM1 = 30.0                            # (degrees a key's haft may turn from its written way; 12 at the blow, where it is the blow)
AIM1_RELEASE = 12.0


def spec1(ctx, prm, edge):
    tw, le, kn, at, haft, pole, left = prm
    sp = C.body(ctx, twist=tw, lean=le, knees=kn, hips=W5.HIPS)
    chest = Quaternion(U, math.radians(-tw)) @ F
    pro = 0.6 * W5.PROTRACT * clamp01((5.0 - at[2]) / 25.0); elev = W5.ELEVATE * clamp01((at[2] - 6.0) / 16.0)
    sp["clavicle_r"] = [("toward", chest, pro)] + ([("toward", U, elev)] if elev > 0.0 else [])
    b, e = W5.square(haft, edge)
    sp.update(R.reach("r", at, D("r", *pole), None, {"front": b, "up": e})); sp.update(DC.fist("r"))
    sp.update(C.arm("l", *left, curl=20, thumb=8)); sp.update(DC.fist("l"))
    return sp


def put1(arm, ctx, prm, edge):
    """the pose applied; the right wrist's (flexion, deviation, twist)"""
    n0 = len(ctx.get("wrists", [])); R.apply(arm, spec1(ctx, prm, edge), ctx); ws = ctx["wrists"][n0:]; del ctx["wrists"][n0:]
    return next((w for s, w in ws if s == "r"), (0.0, 0.0, 0.0))


def solve1(arm, ctx, prm, edge_hint, cone=AIM1, rolls=12):
    """a one-handed key: the haft within `cone` of its way, turned about itself, where her right wrist is least strained and her
    arm clears her body; returns (prm, edge)"""
    def roll(p):
        b = p[4].normalized(); h = (edge_hint - b * edge_hint.dot(b)); h = h.normalized() if h.length > 1e-4 else b.orthogonal().normalized(); best = None
        for k in range(rolls):
            e = Quaternion(b, math.radians(360.0 * k / rolls)) @ h
            c = W5.strain(put1(arm, ctx, p, e)) ** 2 + 0.002 * math.degrees(e.angle(h)) ** 2
            if best is None or c < best[0]: best = (c, e)
        return best[1]
    b0 = prm[4].normalized(); side_ = b0.cross(U); side_ = side_.normalized() if side_.length > 1e-3 else C.OUT["r"].copy()
    best = None
    for pa in (-cone, 0.0, cone):
        for ya in (-cone, 0.0, cone):
            b = (Quaternion(U, math.radians(ya)) @ Quaternion(side_, math.radians(pa)) @ b0).normalized()
            p = prm[:4] + (b,) + prm[5:]; e = roll(p); w = put1(arm, ctx, p, e)
            c = W5.strain(w) ** 2 + 10.0 * max(0.0, side_clearance(arm, ctx, "r")[0]) ** 2 + 0.08 * math.degrees(b.angle(b0)) ** 2
            if best is None or c < best[0]: best = (c, p, e)
    _, p, e = best
    return clear1(arm, ctx, p, e)[0], e


def clear1(arm, ctx, prm, edge, tries=8):
    """the right hand moved out (level, along her torso's outward way at the arm's nearest point) until the right arm clears her
    body or `tries` moves; returns the params and the shortfall"""
    put1(arm, ctx, prm, edge); short, d, nrm = side_clearance(arm, ctx, "r")
    for _ in range(tries):
        if short <= 0.0: break
        h = Vector((nrm.x, nrm.y, 0.0)); h = h.normalized() if h.length > 0.2 else F.copy()
        st = h * (short + 0.5) * 0.8; at = prm[3]
        prm = prm[:3] + ((at[0] + st.dot(C.OUT["r"]), at[1] + st.dot(F), at[2] + st.dot(U)),) + prm[4:]
        put1(arm, ctx, prm, edge); short, d, nrm = side_clearance(arm, ctx, "r")
    return prm, short


def nlerp(a, b, u):
    v = a * (1.0 - u) + b * u
    return v.normalized() if v.length > 1e-6 else b.normalized()


def swing_1h(arm, ctx, keys, round_from=None):
    """a one-handed clip frame by frame (keys: [(seconds, params, edge)]): the body, the hand's place, the haft and its edge eased
    between keys (the haft round her from key `round_from` on), the edge carried from the frame before by the haft's own turn; the
    haft's turn about itself one of 13 a frame, chosen over the whole clip (the least strain on the right wrist, at most 30 degrees
    from frame to frame); the hand moved out of her body where a frame brings the arm into it (the moves widened and smoothed over
    the neighbouring frames); each frame solved with the upper arm rather as it was a frame ago. Returns the frames"""
    n = int(round(keys[-1][0] * FPS)); base = []; carry = None
    for i in range(n + 1):
        t = i / FPS
        j = max(k for k in range(len(keys) - 1) if keys[k][0] <= t + 1e-6) if t < keys[-1][0] else len(keys) - 2
        (t0, a, ea), (t1, b, eb) = keys[j], keys[j + 1]
        u = C.ease(clamp01((t - t0) / (t1 - t0)))
        lerp = lambda x, y: x + (y - x) * u
        turn = lambda v0, v1: Quaternion((1.0, 0.0, 0.0, 0.0)).slerp(v0.normalized().rotation_difference(v1.normalized()), u) @ v0.normalized()
        haft = W5.round_turn(a[4].normalized(), b[4].normalized(), u) if round_from is not None and j >= round_from else turn(a[4], b[4])
        edge = turn(ea, eb)
        if carry is not None: edge = carry[0].normalized().rotation_difference(haft.normalized()) @ carry[1]
        edge = (edge - haft * edge.dot(haft)).normalized(); carry = (haft.copy(), edge.copy())
        prm = (lerp(a[0], b[0]), lerp(a[1], b[1]), lerp(a[2], b[2]), tuple(lerp(a[3][q], b[3][q]) for q in range(3)), haft,
               tuple(lerp(a[5][q], b[5][q]) for q in range(3)), tuple(nlerp(a[6][q], b[6][q], u) for q in range(3)))
        base.append((prm, edge))
    OFFS = [15.0 * k for k in range(-6, 7)]
    key_edge = {int(round(k[0] * FPS)): k[2] for k in keys}
    cost = []
    for fi, (prm, edge) in enumerate(base):
        row = []
        for deg in OFFS:
            e = Quaternion(prm[4].normalized(), math.radians(deg)) @ edge
            ke = key_edge.get(fi)
            anchor = 0.2 * math.degrees(e.angle((ke - prm[4].normalized() * ke.dot(prm[4].normalized())).normalized())) ** 2 if ke is not None else 0.0
            row.append(W5.strain(put1(arm, ctx, prm, e)) ** 2 + 0.01 * deg * deg + anchor)
        cost.append(row)
    step = lambda a, b: 0.15 * min(abs(a - b), 360.0 - abs(a - b)) ** 2 + (1e6 if min(abs(a - b), 360.0 - abs(a - b)) > 30.0 else 0.0)
    acc = [cost[0][:]]; back = []
    for i in range(1, len(cost)):
        prev = acc[-1]; row, bk = [], []
        for j, dj in enumerate(OFFS):
            k = min(range(len(OFFS)), key=lambda k: prev[k] + step(OFFS[k], dj)); bk.append(k); row.append(prev[k] + step(OFFS[k], dj) + cost[i][j])
        acc.append(row); back.append(bk)
    j = min(range(len(OFFS)), key=lambda k: acc[-1][k]); path = [j]
    for bk in reversed(back): j = bk[j]; path.append(j)
    path.reverse()
    base = [(prm, Quaternion(prm[4].normalized(), math.radians(OFFS[j])) @ edge) for (prm, edge), j in zip(base, path)]
    # (a frame whose wrist is past its limits: the haft and its edge turned together up to 16 degrees (up, down, to either side)
    # where the wrist is least strained, the turns eased over the frames round it. With the haft only eased between the keys the
    # wrists went 10 to 18 degrees past their limits between them, toward the little finger or the thumb)
    turns = []
    for prm, edge in base:
        b0 = prm[4].normalized(); side_ = b0.cross(U); side_ = side_.normalized() if side_.length > 1e-3 else C.OUT["r"].copy()
        w0 = put1(arm, ctx, prm, edge); best = (W5.strain(w0) ** 2, 0.0, 0.0)
        if R.over(*w0) > 0.0:
            for pa in (-16.0, -8.0, 0.0, 8.0, 16.0):
                for ya in (-16.0, -8.0, 0.0, 8.0, 16.0):
                    if pa == 0.0 and ya == 0.0: continue
                    q = Quaternion(U, math.radians(ya)) @ Quaternion(side_, math.radians(pa))
                    w = put1(arm, ctx, prm[:4] + ((q @ b0).normalized(),) + prm[5:], q @ edge)
                    c = W5.strain(w) ** 2 + 0.02 * (pa * pa + ya * ya)
                    if c < best[0]: best = (c, pa, ya)
        turns.append((best[1], best[2], side_))
    ease_t = []
    for i in range(len(turns)):
        ws_ = [(max(0.0, 1.0 - abs(i - k) / 3.0), turns[k]) for k in range(max(0, i - 2), min(len(turns), i + 3))]
        ws_ = [(w, t) for w, t in ws_ if w > 0.0]; W = sum(w for w, _ in ws_)
        # (each frame's own turn or its neighbours' eased in, whichever is the larger)
        pa = max([turns[i][0]] + [w * t[0] for w, t in ws_ if abs(w * t[0]) > abs(turns[i][0])], key=abs) if W else 0.0
        ya = max([turns[i][1]] + [w * t[1] for w, t in ws_ if abs(w * t[1]) > abs(turns[i][1])], key=abs) if W else 0.0
        ease_t.append((pa, ya))
    nb = []
    for (prm, edge), (pa, ya), (_, _, side_) in zip(base, ease_t, turns):
        q = Quaternion(U, math.radians(ya)) @ Quaternion(side_, math.radians(pa))
        nb.append((prm[:4] + ((q @ prm[4].normalized()).normalized(),) + prm[5:], q @ edge))
    ctx["b29_turns"] = [(round(a, 1), round(b, 1)) for a, b in ease_t]
    base = nb
    moves = [Vector(clear1(arm, ctx, prm, edge)[0][3]) - Vector(prm[3]) for prm, edge in base]
    wide = [max(moves[max(0, i - 3):i + 4], key=lambda v: v.length) for i in range(len(moves))]
    smooth = [sum(wide[max(0, i - 2):i + 3], Vector()) / len(wide[max(0, i - 2):i + 3]) for i in range(len(wide))]
    smooth = [v if v.length <= 10.0 else v.normalized() * 10.0 for v in smooth]
    frames = []; ctx.pop("prev_arm", None); ctx["roll_scale"] = 0.02; ctx["cont_w"] = 0.025
    for (prm, edge), mv in zip(base, smooth):
        prm = prm[:3] + (tuple(Vector(prm[3]) + mv),) + prm[4:]
        frames.append(R.apply(arm, spec1(ctx, prm, edge), ctx))
        ctx["prev_arm"] = {s_: arm.pose.bones[f"upperarm_{s_}"].matrix.to_quaternion() for s_ in "rl"}
    ctx.pop("prev_arm", None); ctx.pop("roll_scale", None); ctx.pop("cont_w", None)
    return frames


# (the list of 2026-12-19, PR 10) A hero's own places for some one-handed keys (the hand's place only, by her tag): the Warlock's
# smash raised at (12, 2, 24) passed her forearm through her head and hair (8 cm in, at the wind-up), and its re-solve bent her wrist
# 21.7 degrees past its comfort; raised further out over her right shoulder.
HERO1 = {"DarkCaster": {("B29_Smash", "wind"): (24, 0, 20)}}


def own_keys1(tag, name, fn):
    """a one-handed clip's keys with the hero's own hand places put in (HERO1)"""
    own = {k: v for (n, k), v in HERO1.get(tag, {}).items() if n == name}
    if not own: return fn
    def f(k):
        r = fn(k)
        if k not in own or r is None: return r
        prm, edge = r
        return (prm[:3] + (own[k],) + prm[4:], edge)
    return f


def make_1h(arm, ctx, name, report):
    fn = own_keys1(hero_of()[0], name, KEYS1[name]); tw, tr, tf, te = TIMES[name]
    g = solve1(arm, ctx, *fn("guard"))
    kw = solve1(arm, ctx, *fn("wind")); kr = solve1(arm, ctx, *fn("release"), cone=AIM1_RELEASE); kf = solve1(arm, ctx, *fn("follow"))
    ks = [(0.0,) + g, (tw,) + kw, (tr,) + kr, (tf,) + kf, (te,) + kf]
    rf = None
    if fn("mid") is not None:
        km = solve1(arm, ctx, *fn("mid")); ks.insert(2, (0.5 * (tw + tr),) + km)
    if name in ROUND1: rf = 1
    for lbl, k in zip(("guard", "wind", "mid" if fn("mid") is not None else None, "release", "follow"), ks):
        if lbl: report.append("B29KEY %-12s %-7s at (%s), haft (%s)" % (name, lbl, ", ".join("%.1f" % v for v in k[1][3]), ", ".join("%.2f" % v for v in k[1][4])))
    with LINEAR(): frames = swing_1h(arm, ctx, [(t, p, e) for t, p, e in ks], round_from=rf)
    return frames


# ---------------------------------------------------------------- the two-handed set (weapon5_clips' machinery)
def thrust2(k):
    """the hands drawn back by her right hip, the haft rising ahead; driven out ahead at full reach, the waist turning into it"""
    if k == "mid": return None
    if k == "wind": return 35, -3, 10, (10, 24, -26), D("r", -0.1, 0.85, 0.5), D("r", 0.0, 0.5, -0.85)
    if k == "release": return -5, 13, 15, (2, 46, -16), D("r", -0.05, 0.9, 0.42), D("r", 0.0, 0.42, -0.9)
    return 0, 9, 12, (2, 40, -20), D("r", -0.05, 0.9, 0.4), D("r", 0.0, 0.4, -0.9)


# (the two-handed smash is weapon5_clips' overhead chop: raised over her head, struck at full reach at her chest's height, the haft
# rising a little, the head at a foe's head height. Struck lower, the haft ahead and a little down with the hands at her waist,
# the left wrist went 78 degrees past its limits, the right 28 (the fists hold the haft across the palm: it rises out of them))
# Their follow-throughs stop short, the head ahead of her as on a foe: on down to weapon5_clips' (the blade's), the wrists bent 28
# (Warrior3) to 76 (Mage, the left wrung 136 degrees about the forearm) degrees past their limits after the blow; swept on round to
# her left, 14 (Warrior3) toward the little finger
def smash2(k):
    if k == "follow": return 0, 14, 15, (0, 46, -16), D("r", 0.0, 0.95, -0.15), D("r", 0.0, -0.15, -0.95)
    return W5.two2(k)


def swing2(k):
    if k == "follow": return -45, 6, 11, (-16, 40, -24), D("r", -0.7, 0.7, 0.1), D("r", 0.65, 0.75, 0.0)
    return W5.two3(k)


KEYS2 = {"B29_Smash2H": (smash2, "two2"), "B29_Swing2H": (swing2, "two3"), "B29_Thrust2H": (thrust2, "thrust2")}
# (a hero's own keys, by her tag: (clip, key) -> a place, or a place and the haft's way (weapon5_clips.hero_key), or None (the key
# left out). The Summoner (Summoner5: her arms short, her hat's brim wide), round i29: her left wrist 76.9 degrees past its limits
# in play in the smash, 27.9 in the sweep, judged over the whole clip; Blender's own measure of the same clips said 55.2 and 31.2
# over the whole clip (frame 7 of the smash, 0.29 s, and frame 5 of the sweep, 0.21 s: both in the raise to the wind-up) but 24.5
# and 0 from the wind-up on, the only window the record judged. The raise went through the left hand turned over: from the guard
# to the chop's wind-up its wrist bent 40 to 70 degrees toward the thumb and then flipped (43 and 66 degrees from frame to frame).
# Her chop's wind-up asked at (0, 18, 40), the haft back over her head, was solved at (4.9, 28.9, -11.2) (her arms cannot clear
# the brim raised over it), the left wrist 85.9 degrees flexed there; and the half way key upright before her forehead (two2's
# mid) is then above the wind-up. Her own: the chop raised to her face, the haft upright and leaning back a little, no half way
# key (the left wrist 5.0 degrees past at worst over the whole clip, at 1/32 steps between frames, its palm 3.2 cm off the haft
# against 4.5; the head drops 46 cm to the blow against 19); the sweep's wind-up lower and nearer, the haft upright (7.8 at worst,
# 0.2 from the wind-up on; the palm 2.7 cm off against 3.2). Tried and left: the chop's wind-up at (0, 26, 34) (3.8 at worst but
# its left palm 3.7 cm off the haft against 3.2), a key half way up the sweep (22.3, the palm 7.6 cm off). The other heroes have
# none: their clips are solved as before, frame for frame)
HERO2 = {"Summoner4": {("B29_Smash2H", "wind"): ((0, 24, 28), (0.0, -0.2, 0.98)), ("B29_Smash2H", "mid"): None,
                       ("B29_Swing2H", "wind"): ((16, 34, -4), (0.1, 0.15, 0.98))}}


def own_keys(tag, name, fn0):
    """a clip's keys with the hero's own put in (HERO2); her keys as written where she has none"""
    own = {k: v for (n, k), v in HERO2.get(tag, {}).items() if n == name}
    if not own: return fn0
    return lambda k: (None if own[k] is None else W5.hero_key(fn0(k), own[k])) if k in own else fn0(k)


def make_2h(arm, ctx, name, report, g):
    """weapon5_clips.make_clips' two-handed cut on these keys (its key2, the follow-through solved on from the blow and freely, the
    better kept; the half way key; swing)"""
    fn0, fname = KEYS2[name]; tw, tr, tf, te = TIMES[name]
    tag = hero_of()[0]; fn0 = own_keys(tag, name, fn0)
    for (n, k), v in HERO2.get(tag, {}).items():
        if n == name: report.append("B29KEY %-12s %s's own %s: %s" % (name, tag, k, v))
    def key2(prm, label):
        at0 = prm[3]
        res, e, sp, prm = W5.solve2(arm, ctx, prm, cone=W5.AIM_RELEASE if "release" in label else W5.AIM_CONE)
        ctx.setdefault("key_arms", {})[id(prm)] = {s_: arm.pose.bones[f"upperarm_{s_}"].matrix.to_quaternion() for s_ in "rl"}
        short, d, _ = W5.clearance(arm, ctx)
        report.append("B29KEY %-12s %-16s at (%s) -> (%s), arms %.1f cm outside her torso, forearms %.1f cm apart"
                      % (name, label, ", ".join("%.0f" % v for v in at0), ", ".join("%.1f" % v for v in prm[3]), d, W5.forearms_gap(arm, ctx)))
        return prm, e
    def key_score(k):
        n0 = len(ctx.get("wrists", [])); R.apply(arm, W5.spec2(ctx, k[0], k[1]), ctx); ws = ctx["wrists"][n0:]; del ctx["wrists"][n0:]
        return sum(W5.strain(w) ** 2 for _, w in ws) + W5.elbow_cost(arm, ctx) + 10.0 * max(0.0, W5.clearance(arm, ctx)[0]) ** 2
    kw = key2(fn0("wind"), "wind"); kr = key2(fn0("release"), "release")
    ctx["prev_arm"] = {s_: arm.pose.bones[f"upperarm_{s_}"].matrix.to_quaternion() for s_ in "rl"}; ctx["cont_w"] = 0.025; ctx["roll_scale"] = 0.02
    fo = key2(fn0("follow"), "follow"); sc_c = key_score(fo)
    for k_ in ("prev_arm", "cont_w", "roll_scale"): ctx.pop(k_, None)
    fo_f = key2(fn0("follow"), "follow (free)"); sc_f = key_score(fo_f)
    if sc_f < sc_c - 5.0: fo = fo_f
    ks = [(0.0,) + g, (tw,) + kw, (tr,) + kr, (tf,) + fo, (te,) + fo]
    if fn0("mid") is not None:
        up = fname in W5.MID_UP; frm = g if up else kw
        ctx["prev_arm"] = dict(ctx.get("key_arms", {}).get(id(frm[0]), {})) or None
        if ctx["prev_arm"] is None: ctx.pop("prev_arm")
        else: ctx["cont_w"] = 0.025; ctx["roll_scale"] = 0.02
        km = key2(fn0("mid"), "mid")
        for k_ in ("prev_arm", "cont_w", "roll_scale"): ctx.pop(k_, None)
        if up: ks.insert(1, (0.5 * tw,) + km)
        else: ks.insert(2, (0.5 * (tw + tr),) + km)
    with LINEAR(): frames, short = W5.swing(arm, ctx, ks, round_blade=(fname == "two3"))
    report.append("B29KEY %-12s swing: worst frame short of CLEAR %.1f cm; refits %s" % (name, max(short, 0.0), ctx.get("swing_refits")))
    return frames


# ---------------------------------------------------------------- measures
def torso_bvh(arm, ctx):
    """her torso (weapon5_clips.torso_context's faces) as the pose deforms it, a BVH in armature space"""
    bpy.context.view_layer.update()
    inv = arm.matrix_world.inverted(); dg = bpy.context.evaluated_depsgraph_get(); verts, polys = [], []
    for o, keep, pl in ctx["torso"]:
        ev = o.evaluated_get(dg); me = ev.to_mesh(); m = inv @ ev.matrix_world; base = len(verts); vs = me.vertices
        verts.extend(m @ vs[vi].co for vi in keep); polys.extend([base + i for i in p] for p in pl)
        ev.to_mesh_clear()
    return BVHTree.FromPolygons(verts, polys)


def outside(bvh, p, cm):
    """cm p lies outside her torso (negative: inside it, where the torso is round it: weapon5_clips.surrounded)"""
    loc, nrm, _, dist = bvh.find_nearest(p)
    if loc is None: return 99.0
    d = (p - loc).dot(nrm) / cm
    if d < 0.0 and not W5.surrounded(bvh, p): d = dist / cm
    return d


def side_clearance(arm, ctx, sides="rl"):
    """weapon5_clips.clearance for the given arms only (and her head's ball): (short of CLEAR, cm outside, the outward way)"""
    bvh = torso_bvh(arm, ctx); P = arm.pose.bones; cm = ctx["cm"]; worst = None
    if "head_ball" in ctx:
        c0, r0 = ctx["head_ball"]; Bh = arm.data.bones["head"]; c = P["head"].matrix @ (Bh.matrix_local.inverted() @ c0)
        for s in sides:
            u, a, b = P[f"upperarm_{s}"].head, P[f"lowerarm_{s}"].head, P[f"hand_{s}"].head
            for p in [u.lerp(a, 0.75), a] + [a.lerp(b, t) for t in (0.35, 0.7, 1.0)]:
                d = ((p - c).length - r0) / cm; short = W5.CLEAR["fore"] - d
                if worst is None or short > worst[0]: worst = (short, d, (p - c).normalized())
    for s in sides:
        u, a, b = P[f"upperarm_{s}"].head, P[f"lowerarm_{s}"].head, P[f"hand_{s}"].head
        palm = b + P[f"hand_{s}"].matrix.to_quaternion() @ ctx["arms"][s]["palm_pt"]
        for kind, p in [("upper", u.lerp(a, 0.75)), ("fore", a)] + [("fore", a.lerp(b, t)) for t in (0.35, 0.55, 0.75, 1.0)] + [("hand", palm)]:
            loc, nrm, _, dist = bvh.find_nearest(p)
            if loc is None: continue
            d = (p - loc).dot(nrm) / cm
            if d < 0.0 and not W5.surrounded(bvh, p): d = dist / cm
            short = W5.CLEAR[kind] - d
            if worst is None or short > worst[0]: worst = (short, d, nrm.copy())
    return worst or (-99.0, 99.0, F.copy())


def set_pose(arm, fr):
    for pb in arm.pose.bones:
        if pb.name in fr: l_, q_, s_ = fr[pb.name]; pb.location = l_; pb.rotation_quaternion = q_; pb.scale = s_
    bpy.context.view_layer.update()


def half(a, b):
    """half way between two frames as the engine blends them"""
    return blend(a, b, 0.5)


def grip_now(arm, ctx):
    """the right palm (the grip point) and the haft's way, as posed"""
    P = arm.pose.bones; qr = P["hand_r"].matrix.to_quaternion()
    return P["hand_r"].head + qr @ ctx["arms"]["r"]["palm_pt"], (qr @ ctx["arms"]["r"]["local"]["front"]).normalized()


def measure_pose(arm, ctx, hand, bvh=True):
    P = arm.pose.bones; cm = ctx["cm"]; pr, b = grip_now(arm, ctx); m = {}
    ln, back = HEAD[hand]
    m["head"] = pr + b * (ln * cm); m["palm_r"] = pr; m["pelvis"] = P["pelvis"].head.copy(); m["neck"] = P["neck_01"].head.copy()
    m["wrists"] = {}
    for s in "rl":
        A = ctx["arms"][s]; w = R.wrist_of(A, P[f"lowerarm_{s}"].matrix.to_quaternion(), P[f"hand_{s}"].matrix.to_quaternion())
        m["wrists"][s] = (R.over(*w), W5.strain(w) - R.over(*w), w)
    if hand == "2H":
        pl = P["hand_l"].head + P["hand_l"].matrix.to_quaternion() @ ctx["arms"]["l"]["palm_pt"]
        d = pl - pr; along = d.dot(b)
        m["left_off_line"] = (d - b * along).length / cm; m["left_along"] = along / cm
        m["left_off_place"] = (pl - (pr - b * (W5.LEFT_ON_HILT * cm))).length / cm
        m["gap"] = W5.forearms_gap(arm, ctx)
    if bvh:
        T = torso_bvh(arm, ctx); hands, arms = 99.0, 99.0
        for s in "rl":
            u, a, h = P[f"upperarm_{s}"].head, P[f"lowerarm_{s}"].head, P[f"hand_{s}"].head
            palm = h + P[f"hand_{s}"].matrix.to_quaternion() @ ctx["arms"][s]["palm_pt"]
            hands = min(hands, outside(T, palm, cm), outside(T, h, cm))
            for p in [u.lerp(a, 0.75), a] + [a.lerp(h, t) for t in (0.35, 0.55, 0.75)]: arms = min(arms, outside(T, p, cm))
        m["hands_out"] = hands; m["arms_out"] = arms
        m["haft_out"] = min(outside(T, pr + b * (x * cm), cm) for x in [-back + 10.0 * k for k in range(int((back + ln) / 10.0) + 1)])
    return m


def measure_clip(arm, ctx, name, frames, hand):
    tw, tr, tf, te = PLAY[name]; cm = ctx["cm"]
    per = []
    for fr in frames: set_pose(arm, fr); per.append(measure_pose(arm, ctx, hand))
    mid = []
    for a, b in zip(frames, frames[1:]): set_pose(arm, half(a, b)); mid.append(measure_pose(arm, ctx, hand, bvh=False))
    # (the hit: the head fastest relative to her pelvis after the wind-up, from frame to frame. Smoothed over three frames it came a
    # frame early: the blow's clock drops the head's speed by half at the blow, as the head slows from it to the follow-through)
    sp = [((per[k + 1]["head"] - per[k + 1]["pelvis"]) - (per[k]["head"] - per[k]["pelvis"])).length / cm * FPS for k in range(len(per) - 1)]
    sm = sp
    k = max((i for i in range(len(sm)) if (i + 0.5) / FPS >= tw), key=lambda i: sm[i])
    # (the hit at the end of that frame step, where the head arrives: the blow's own frame on the played keys)
    kh = min(len(per) - 1, k + 1); hit = kh / FPS; kw = int(round(tw * FPS))
    rel = lambda m, p: ((p - m["neck"]).dot(C.OUT["r"]) / cm, (p - m["neck"]).dot(F) / cm, (p - m["neck"]).dot(U) / cm)
    hw, hh = rel(per[kw], per[kw]["head"]), rel(per[kh], per[kh]["head"])
    wr = lambda rows, s, i: max(r["wrists"][s][i] for r in rows)
    res = {"hand": hand, "length_s": round((len(frames) - 1) / FPS, 3), "frames": len(frames),
           "keys": {"wind": tw, "release": tr, "follow": tf, "end": te}, "hit_s": round(hit, 3), "hit_frame": kh,
           "head_speed_at_hit_cm_s": round(sm[k], 0), "head_len_cm": HEAD[hand][0],
           "head_at_wind_cm": [round(v, 1) for v in hw], "head_at_hit_cm": [round(v, 1) for v in hh],
           "head_drop_wind_to_hit_cm": round(hw[2] - hh[2], 1), "head_across_wind_to_hit_cm": round(hw[0] - hh[0], 1),
           "palm_forward_wind_to_hit_cm": round(rel(per[kh], per[kh]["palm_r"])[1] - rel(per[kw], per[kw]["palm_r"])[1], 1),
           "right_palm_off_grip_cm": 0.0,
           "wrists": {s: {"past_limits_deg": round(max(wr(per, s, 0), wr(mid, s, 0)), 1), "past_comfort_deg": round(max(wr(per, s, 1), wr(mid, s, 1)), 1),
                          "past_limits_in_between_deg": round(wr(mid, s, 0), 1)} for s in "rl"},
           "hands_min_outside_torso_cm": round(min(r["hands_out"] for r in per), 1), "arms_min_outside_torso_cm": round(min(r["arms_out"] for r in per), 1),
           "haft_min_outside_torso_cm": round(min(r["haft_out"] for r in per), 1)}
    if hand == "2H":
        res["left_palm_off_haft_cm"] = {"frames": round(max(r["left_off_line"] for r in per), 2), "in_between": round(max(r["left_off_line"] for r in mid), 2)}
        res["left_palm_off_place_cm"] = {"frames": round(max(r["left_off_place"] for r in per), 2), "in_between": round(max(r["left_off_place"] for r in mid), 2)}
        res["left_palm_along_cm"] = [round(min(r["left_along"] for r in per), 1), round(max(r["left_along"] for r in per), 1)]
        res["forearms_gap_min_cm"] = round(min(r["gap"] for r in per), 1)
    res["worst_wrist_frame"] = max(range(len(per)), key=lambda i: max(per[i]["wrists"]["r"][0], per[i]["wrists"]["l"][0] if hand == "2H" else 0.0))
    for s_ in "rl":
        i = max(range(len(per)), key=lambda i: per[i]["wrists"][s_][0])
        res["wrists"][s_]["worst_frame"] = i; res["wrists"][s_]["flex_dev_twist"] = [round(v, 1) for v in per[i]["wrists"][s_][2]]
        # (past its limits from the wind-up to the follow-through, the blow itself, apart from the raise before it)
        res["wrists"][s_]["past_limits_in_blow_deg"] = round(max(per[i]["wrists"][s_][0] for i in range(int(tw * FPS), min(len(per), int(tf * FPS) + 1))), 1)
    return res


# ---------------------------------------------------------------- pictures
def bar(arm, ctx, p0, x, y, length, back, width, colour):
    """a box along x (its width along y) from `back` cm behind p0 to `length` cm past it (p0 and the ways in the armature's frame)"""
    cm = ctx["cm"]; x = x.normalized(); y = (y - x * y.dot(x)).normalized(); z = x.cross(y)
    verts = [p0 + x * (a * cm) + y * (bw * width * 0.5 * cm) + z * (dz * width * 0.5 * cm) for a in (-back, length) for bw in (-1, 1) for dz in (-1, 1)]
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    me = bpy.data.meshes.new("b29si"); me.from_pydata(verts, [], faces); ob = bpy.data.objects.new("b29si", me); bpy.context.scene.collection.objects.link(ob)
    m = bpy.data.materials.new("b29si"); m.diffuse_color = colour; me.materials.append(m); ob.matrix_world = arm.matrix_world.copy()
    return ob


def pictures(arm, ctx, name, frames, at, hand, out):
    """workbench pictures of the given frames (front, side, three-quarter), the stand-in weapon in her hand"""
    sc = bpy.context.scene; cm = ctx["cm"]
    sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'
    sc.render.resolution_x, sc.render.resolution_y = 520, 640; sc.render.image_settings.file_format = 'PNG'
    cam_d = bpy.data.cameras.new("b29cam"); cam = bpy.data.objects.new("b29cam", cam_d); sc.collection.objects.link(cam); sc.camera = cam
    h = R.model_height(sc); cam_d.type = 'ORTHO'; cam_d.ortho_scale = 1.6 * h; cam_d.clip_end = 100.0 * h
    os.makedirs(os.path.join(out, "pics"), exist_ok=True); shots = []
    ln, back = HEAD[hand]; Mw = arm.matrix_world; M3 = Mw.to_3x3()
    for moment, fi in at:
        set_pose(arm, frames[fi]); pr, b = grip_now(arm, ctx)
        qr = arm.pose.bones["hand_r"].matrix.to_quaternion(); e = (qr @ ctx["arms"]["r"]["local"]["up"]).normalized()
        obs = [bar(arm, ctx, pr, b, e, ln - 6.0, back, 3.0, (0.1, 0.9, 1.0, 1)),
               bar(arm, ctx, pr + b * ((ln - 6.0) * cm), b, e, 12.0, 0.0, 10.0, (1.0, 0.5, 0.1, 1))]
        if hand == "2H":
            ql = arm.pose.bones["hand_l"].matrix.to_quaternion(); pl = arm.pose.bones["hand_l"].head + ql @ ctx["arms"]["l"]["palm_pt"]
            obs.append(bar(arm, ctx, pl, ql @ ctx["arms"]["l"]["local"]["front"], ql @ ctx["arms"]["l"]["local"]["up"], 25.0, 4.0, 1.5, (1.0, 0.2, 0.6, 1)))
        bpy.context.view_layer.update()
        mid = Mw @ ((arm.pose.bones["pelvis"].head + arm.pose.bones["neck_01"].head) * 0.5)
        for view, dv in (("front", F + U * 0.05), ("side", C.OUT["r"] + U * 0.05), ("three_quarter", F * 0.7 + C.OUT["r"] * 0.7 + U * 0.18)):
            dw = (M3 @ dv).normalized(); loc = mid + dw * 8.0 * h
            cam.matrix_world = Matrix.LocRotScale(loc, (-dw).to_track_quat('-Z', 'Y'), Vector((1, 1, 1)))
            sc.render.filepath = os.path.join(out, "pics", f"{name}_{moment}_{view}.png"); bpy.ops.render.render(write_still=True)
            shots.append(os.path.relpath(sc.render.filepath, out).replace("\\", "/"))
        for o in obs: bpy.data.objects.remove(o, do_unlink=True)
    bpy.data.objects.remove(cam, do_unlink=True)
    return shots


# ---------------------------------------------------------------- the maker
def hero_of():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    tag = os.environ.get("B29_TAG") or (argv[3] if len(argv) > 3 else "")
    if tag not in ONE + TWO: raise RuntimeError(f"blunt29_clips: no blunt clips for the tag {tag!r} ({sorted(set(ONE + TWO))})")
    return tag, (argv[1] if len(argv) > 1 else os.getcwd())


def upright(arm, scene):
    """her armature's turn put into its bones, as tripo_build.py does after the clip maker (MartialArtist3.glb's armature hangs
    under an empty RootNode with a quarter turn: in its own space her head was at -Y over her pelvis, and every maker here reads
    the armature's space as +Z up, -Y ahead). Each bone's whole matrix taken (its roll kept, as tripo_build), the meshes kept where
    they stand; the clips already sampled are local to each bone and stay true"""
    Mw = arm.matrix_world.copy()
    if arm.parent is None and all(abs(Mw[i][j] - (1.0 if i == j else 0.0)) < 1e-6 for i in range(4) for j in range(4)): return False
    keep = {o: o.matrix_world.copy() for o in scene.objects if o.type == 'MESH'}
    arm.parent = None; arm.matrix_world = Mw; s_ = Mw.to_scale().x
    bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='EDIT')
    for eb in arm.data.edit_bones:
        m = Mw @ eb.matrix; L = eb.length * s_
        R_ = m.to_3x3().normalized().to_4x4(); R_.translation = m.translation
        eb.matrix = R_; eb.length = L
    bpy.ops.object.mode_set(mode='POSE'); bpy.ops.object.mode_set(mode='OBJECT')
    arm.matrix_world = Matrix.Identity(4)
    for o, m in keep.items(): o.matrix_world = m
    bpy.context.view_layer.update()
    return True


def frame_check(arm):
    """her armature's frame as the clip makers take it (up +Z, facing -Y): the head above the pelvis, the toes ahead of the feet"""
    B = arm.data.bones
    up = (B["head"].head_local - B["pelvis"].head_local).normalized()
    toes = next((B[n] for n in ("ball_l", "ball_r") if n in B), None)
    fwd = ((toes.head_local - B["foot_l" if toes.name.endswith("l") else "foot_r"].head_local).normalized()) if toes else None
    return {"up_dot_z": round(up.z, 3), "toes_dot_forward": round(fwd.dot(F), 3) if fwd else None}


def cache_path(out, name):
    d = os.environ.get("B29_CACHE_DIR") or os.path.join(out, "cache")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, name + ".json")


def code_sig(hand):
    """the code that solves a clip of a hand ("1H", "2H"): the helpers' files, the blow's timing and that hand's section here (a
    clip kept by other code is made again; the measures and pictures are not in it)"""
    import hashlib
    h = hashlib.sha1(); here = os.path.dirname(os.path.abspath(__file__))
    for f in ("weapon5_clips.py", "rogue_clips.py", "caster_clips.py", "darkcaster_clips.py"): h.update(open(os.path.join(here, f), "rb").read())
    t = open(os.path.join(here, "blunt29_clips.py"), "rb").read().replace(b"\r\n", b"\n")
    at = lambda a: t.index(b"# ---------------------------------------------------------------- " + a)
    # (PR #299's review: the whole file but the other hand's set, the pictures and the record's merge: the module's head (TIMES, HEAD,
    # the clip lists) and the measures' side_clearance and torso_bvh shape the solve as much as the hand's own section)
    other = (at(b"the two-handed set"), at(b"measures")) if hand == "1H" else (at(b"the one-handed set"), at(b"the two-handed set"))
    keep = t[:other[0]] + t[other[1]:]
    keep = keep[:keep.index(b"# ---------------------------------------------------------------- pictures")] + keep[keep.index(b"# ---------------------------------------------------------------- the maker"):]
    m = keep.index(b"\ndef merge_record("); n = keep.find(b"\ndef ", m + 1)
    h.update(keep[:m] + (keep[n:] if n >= 0 else b""))
    return h.hexdigest()


SIG = {"1H": code_sig("1H"), "2H": code_sig("2H")}      # (read as the module is loaded: the code this process runs)


def cache_save(out, name, frames):
    json.dump({"sig": SIG["2H" if name in CLIPS2 else "1H"], "frames": [{b: [list(l), list(q), list(s_)] for b, (l, q, s_) in fr.items()} for fr in frames]}, open(cache_path(out, name), "w"))


def keep_any(name):
    """B29_KEEP_CACHE: 1 (every clip) or clip names: taken from the cache whatever code made them"""
    k = os.environ.get("B29_KEEP_CACHE", "")
    return k == "1" or name in [w.strip() for w in k.split(",")]


def cache_load(out, name, arm):
    p = cache_path(out, name)
    if os.environ.get("B29_FRESH") or not os.path.exists(p): return None
    rec = json.load(open(p))
    if not isinstance(rec, dict) or rec.get("sig") != SIG["2H" if name in CLIPS2 else "1H"] and not keep_any(name): print("B29 %s: the cache is of other code" % name); return None
    fr = rec["frames"]
    if not fr or set(fr[0]) != {pb.name for pb in arm.pose.bones}: return None
    return [{b: (Vector(v[0]), Quaternion(v[1]), Vector(v[2])) for b, v in f.items()} for f in fr]


HERO30 = {"Warrior3": "Warrior", "DarkCaster": "Warlock", "Rogue": "Rogue", "Caster": "Mage", "Summoner4": "Summoner",
          "MartialArtist": "MartialArtist"}


def haft30(tag, hand):
    """(cm past the palm to the head, cm of haft behind it): the farthest of her own blunt weapons of the hand's class, from 979's
    profile of the meshes (SourceArt/list30/blunt_profile30.json), else its class's stand-in, else HEAD"""
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list30", "blunt_profile30.json")
    if not os.path.exists(p): return HEAD[hand]
    J = json.load(open(p, encoding="utf-8")); two = ("staff", "maul")
    mine = [w for w in J.get("weapons", {}).values() if HERO30.get(tag) in w.get("heroes", []) and (w.get("type") in two) == (hand == "2H")
            and w.get("head_from_grip_cm") is not None]
    if not mine: return tuple(J.get("stand_in", {}).get(hand, HEAD[hand]))
    return (max(w["head_from_grip_cm"] for w in mine), max(w["butt_behind_grip_cm"] for w in mine))


def fix30(arm, scene, ctx, tag, out, out_frames):
    """the list of 2026-12-19, PR 10: each clip measured on her skinned body as the audit measures it (anim30_measure: the arms' skin
    against the torso's surface, the elbows, the wrists, the pinch; and the haft of her longest weapon of the clip's class), at every
    frame and at 120 a second between, and solved again where it goes past a limit (anim30_fix); before and after into
    SourceArt/list30/blunt30_solve.json. B29_FIX30=0: the clips as solved before"""
    import anim30_fix as AF
    import numpy as np
    meshes = [o for o in scene.objects if o.type == 'MESH' and o.vertex_groups]
    t0 = time.time(); rig = AF.RigBody(arm, meshes, ctx["cm"]); fx = AF.Fixer(rig, tag); fx.sub = max(AF.SUB, -(-120 // FPS))     # (120 a second between frames)
    print("B30 %s: her body (%d vertices, arms %d) in %.0f s; limits %s" % (tag, len(rig.body.P), len(rig.arm_idx), time.time() - t0,
                                                                      {k: round(v, 1) for k, v in fx.limits.items()}))
    Ar = ctx["arms"]["r"]; palm = np.array(Ar["palm_pt"][:]); front = np.array(Ar["local"]["front"][:])
    rec = {}
    for name in list(out_frames):
        hand = "2H" if name in CLIPS2 else "1H"; ln, back = haft30(tag, hand)
        xs = np.arange(-back, ln + 0.1, 2.0)
        loc = np.outer(xs * ctx["cm"], front) + palm
        # (the haft in her body: a one-handed arm swung out at the shoulder with what it holds, the least turn that clears it; held in
        # both hands, both hands moved out together)
        extra, extra_fix = AF.held("haft_in", "r", AF.along_hand(rig, "hand_r", loc), movable=True, linked=(hand == "2H"))

        t1 = time.time()
        before = fx.report(out_frames[name], extra)
        if os.environ.get("B29_FIX30", "1") != "0":
            fixed, log = fx.fix(out_frames[name], free="l" if hand == "1H" else "", extra=extra, extra_fix=extra_fix, label=name, linked=(hand == "2H"))
            after = fx.report(fixed, extra); out_frames[name] = fixed
        else:
            log, after = {"rounds": []}, before
        rep_ = {"before": before, "after": after}
        rec[name] = {"haft_cm": [round(ln, 1), round(back, 1)], "rounds": log["rounds"], "jump_after": log.get("jump_after"), "continuity": log.get("continuity"), "moves": len(log.get("moves", [])),
                     "seconds": round(time.time() - t1, 0), **rep_}
        print("B30", tag, AF.summary_line(name, rep_), "(%.0f s)" % (time.time() - t1))
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    AF.merge_solve(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list30", "blunt30_solve.json"),
                   tag, rec, "the list of 2026-12-19, PR 10: blunt29_clips.py's clips measured on her skinned body by anim30_measure's rules "
                   "(and the haft of her longest weapon of the clip's class against her torso) at every frame and 3 in-betweens a frame (120 a "
                   "second), before and after anim30_fix's solve; each measure: the samples past its limit (frames, in-betweens), the worst and "
                   "its frame, the limit (the audit's, or her own idle's, walk's and run's worst plus the audit's margin)")
    return rec


def make_clips(arm, scene, clips):
    tag, out = hero_of(); t_start = time.time()
    want = [w.strip() for w in os.environ.get("B29_CLIPS", "").split(",") if w.strip()]
    part = bool(os.environ.get("B29_PART"))
    names = [n for n in (CLIPS1 if tag in ONE else ()) + (CLIPS2 if tag in TWO else ()) if not want or n in want]
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
    turned = upright(arm, scene)
    fc = frame_check(arm); fc["turned"] = turned; print("B29 frame", tag, fc)
    if fc["up_dot_z"] < 0.95: raise RuntimeError("B29 %s: her armature is not upright in its own space: %s" % (tag, fc))
    ctx = C.context(arm); DC.add_thumb_op(ctx, arm); ctx["cm"] = R.model_height(scene) / 170.0; R.arm_context(ctx, arm)
    W5.frames(ctx, arm); W5.use(ctx, "sword"); W5.torso_context(arm, scene, ctx)
    ctx["roll_scale_key"] = 0.05; ctx["wrist_comfort"] = W5.COMFORT
    report = []; res = {"hero": tag, "frame": fc, "clips": {}}; out_frames = {}
    for n in names:
        got = cache_load(out, n, arm)
        if got: out_frames[n] = got; print("B29 %s from the cache (%d frames)" % (n, len(got)))
    if any(n in CLIPS2 and n not in out_frames for n in names):
        # (the fists' span on the haft, measured on her mesh twice: the left a fist's span toward the butt)
        ctx["elbow_rules"] = W5.ELBOWS; W5.LEFT_ON_HILT = 7.5
        for _ in range(2):
            span, below_r, above_l = W5.fist_span(arm, scene, ctx); W5.LEFT_ON_HILT = round(span, 1)
        res["left_on_haft_cm"] = W5.LEFT_ON_HILT
        report.append("B29 fists on the haft: the right reaches %.1f cm toward the butt, the left %.1f toward the head: palms %.1f cm apart" % (below_r, above_l, span))
        g2 = None
        for name in [n for n in names if n in CLIPS2 and n not in out_frames]:
            t0 = time.time()
            if g2 is None:
                at0 = W5.guard2()
                _, e, _, p = W5.solve2(arm, ctx, at0); g2 = (p, e)
                ctx.setdefault("key_arms", {})[id(p)] = {s_: arm.pose.bones[f"upperarm_{s_}"].matrix.to_quaternion() for s_ in "rl"}
            out_frames[name] = make_2h(arm, ctx, name, report, g2); cache_save(out, name, out_frames[name])
            print("B29 made %s in %.0f s" % (name, time.time() - t0))
        ctx.pop("elbow_rules", None)
    for name in [n for n in names if n in CLIPS1 and n not in out_frames]:
        t0 = time.time(); out_frames[name] = make_1h(arm, ctx, name, report); cache_save(out, name, out_frames[name])
        print("B29 made %s in %.0f s" % (name, time.time() - t0))
    if part:
        for line in report: print(line)
        for pb in arm.pose.bones: pb.matrix_basis.identity()
        bpy.context.view_layer.update()
        return out_frames
    # (the clips kept and cached as solved, their keys eased linearly; played on the blow's clock from here: retime)
    for name in list(out_frames): out_frames[name] = retime(arm, ctx, out_frames[name], name, "2H" if name in CLIPS2 else "1H")
    # (the list of 2026-12-19, PR 10: solved again on her skinned body where the audit's measures go past a limit)
    res["solve30"] = {n: {k: v for k, v in r.items() if k in ("rounds", "moves")} for n, r in fix30(arm, scene, ctx, tag, out, out_frames).items()}
    if "left_on_haft_cm" not in res and any(n in CLIPS2 for n in names):
        # (the fists' span on the haft, for the measures, when every two-handed clip came from the cache)
        ctx["elbow_rules"] = W5.ELBOWS; W5.LEFT_ON_HILT = 7.5
        for _ in range(2):
            span, below_r, above_l = W5.fist_span(arm, scene, ctx); W5.LEFT_ON_HILT = round(span, 1)
        res["left_on_haft_cm"] = W5.LEFT_ON_HILT; ctx.pop("elbow_rules", None)
    for name, frames in out_frames.items():
        hand = "2H" if name in CLIPS2 else "1H"
        m = measure_clip(arm, ctx, name, frames, hand)
        try: m["pictures"] = pictures(arm, ctx, name, frames, [("wind", int(round(PLAY[name][0] * FPS))), ("hit", m["hit_frame"])], hand, out)
        except Exception as ex: m["picture_error"] = str(ex)
        res["clips"][name] = m
        print("B29CLIP", tag, name, json.dumps({k: v for k, v in m.items() if k != "pictures"}))
    for line in report: print(line)
    res["seconds"] = round(time.time() - t_start, 0)
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    os.makedirs(out, exist_ok=True)
    json.dump(res, open(os.path.join(out, "blunt29_times.json"), "w"), indent=1)
    # (merged by hero into the committed record beside the clips' folder: claude_ue5/SourceArt/list29/blunt29_clips.json)
    rec_p = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(out))), "blunt29_clips.json")
    # (heroes made side by side: the record is read and written under a lock file)
    # (PR #299's review: a lock is stale by its own age, not by how long this process has waited, and a lock another waiter took away
    # first is no error)
    lock = rec_p + ".lock"
    while True:
        try: fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY); os.close(fd); break
        except FileExistsError:
            try:
                if time.time() - os.path.getmtime(lock) > 120: os.remove(lock); continue
            except FileNotFoundError: continue
            time.sleep(0.5)
    try: return merge_record(rec_p, tag, res, want, out_frames)
    finally:
        try: os.remove(lock)
        except FileNotFoundError: pass


def merge_record(rec_p, tag, res, want, out_frames):
    rec = json.load(open(rec_p, encoding="utf-8")) if os.path.exists(rec_p) else {}
    rec["_note"] = ("the list of 2026-12-17, PR 18: the blunt clips made by pipeline/blender_numpy/blunt29_clips.py through tripo_build.py, by "
                    "the hero's tag: each clip's length, keys and hit (the head fastest), the left palm against the haft (frames and half way "
                    "between them), the wrists past their limits and comfortable range, her hands', arms' and the haft's nearest point outside "
                    "her torso (cm, negative inside), the forearms' gap, what the blow does (the head's drop, its way across her, the palm's "
                    "way forward), the pictures in the ignored blunt29_clips/<tag>/pics. 979 bluntclips reads the hit times from here")
    rec.setdefault("heroes", {})
    prev = rec["heroes"].get(tag, {}); clips_prev = prev.get("clips", {}) if want else {}
    clips_prev.update(res["clips"]); res["clips"] = clips_prev
    rec["heroes"][tag] = res
    json.dump(rec, open(rec_p, "w", encoding="utf-8"), indent=1)
    return out_frames


if __name__ == "__main__":
    # (alone: the GLB's armature, her proportions as the build makes them, the clips made, measured and pictured; nothing exported)
    argv = sys.argv[sys.argv.index("--") + 1:]
    src, out_dir, tag_ = argv[0], argv[1], argv[2]
    os.environ["B29_TAG"] = tag_
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=src)
    sc_ = bpy.context.scene
    for o in [o for o in sc_.objects if o.type == 'MESH' and not o.vertex_groups]: bpy.data.objects.remove(o, do_unlink=True)
    arm_ = next(o for o in sc_.objects if o.type == 'ARMATURE')
    if arm_.animation_data: arm_.animation_data.action = None
    for pb in arm_.pose.bones: pb.rotation_mode = 'QUATERNION'; pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    import tripo_proportions
    tripo_proportions.apply(arm_, [o for o in sc_.objects if o.type == 'MESH' and o.vertex_groups], tag_)
    sys.argv = sys.argv[:sys.argv.index("--") + 1] + [src, out_dir, "x", tag_]
    make_clips(arm_, sc_, {})
    print("B29 DONE")
