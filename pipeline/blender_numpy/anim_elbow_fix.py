"""A clip's elbow swung to a natural side and its wrist solved with it, in Blender, for the three.js viewer (the user's of 2026-12-21:
the Warrior's B29_Smash raised her mace with the elbow turned in across her chest and her forearm across her face; then, the elbow
swung out, "at .34s the wrist rotates so that it's twisted unnaturally ... at .50s the wrist rotates again so that it's at an
unnatural angle": the first version chose each key's wrist alone, to keep the mace's haft where the clip pointed it, so the wrist
sat at its twist's limit through the wind-up, flipped from +74 to -74 degrees for one key and jumped 87 degrees into the blow; then
"at .50s, the elbow curves inwards instead of either remaining straight or moving slightly outwards": the keys where the arm is
straight had been held as the clip has them, and the clip ends its blow with the straight arm turned 56 degrees inward about its own
line (and turns it back out over the next quarter second), so the bent keys before it were drawn inward to meet it; and the wrist's
comfort had been measured from the rest pose, where no grip is: her ready stance holds the mace with the forearm turned 50 degrees,
and from the rest pose a forearm turned the other way, which only the inward elbow allows, looked the easier).

Works on the viewer's own data (922's export: the hero's mesh.glb with its skin and the clip's glb), so the skeleton is the one the
page poses and nothing is retargeted. For one arm, the hand's place is kept at every key; what is chosen at each key is
  - the elbow's swing round the line from the shoulder to the wrist (a scan every STEP degrees), and
  - the wrist's flexion, deviation and twist (anim30_measure.wrist_parts' three, a scan inside their ranges),
all the keys together, as a shortest path over both scans:
  a key's cost   the arm in her torso (anim30_measure's skinned measure), the forearm by her head, the elbow inward of her shoulder
                 and off a natural way (out to her side, down and forward: `WAY`; weighted by how bent the arm is), the elbow inward
                 of the line from the shoulder to the wrist (cm, squared: seen from above the arm is straight or bows outward),
                 the wrist's comfort (each of the three squared over its range, from the rest pose or, --grip first, from the
                 first key's wrist: the grip of her ready stance),
                 the weapon's haft off the way the clip pointed it (--weapon: its long axis through the fit's grip; squared, cheap up
                 to --free <seconds> (the wind-up: her wrist decides where the mace goes) and dear after it (the blow's path)),
                 the weapon in her body (its haft and head against her posed skin, her own upper arm a capsule),
                 the weapon's head nearer her own head than BERTH cm (a comfortable wrist alone swung the mace's ball past
                 her face on the way up; the clip's own least is 41 cm),
                 and, a little, the swing off the clip's own pose (between ways as good, the clip's);
  between keys   the elbow's way (cm, squared), the upper arm's turn about its own line (degrees, squared: a straight arm's swing
                 moves no joint, and turns its skin all the same) and the wrist's turn (degrees, squared): no flip, no jump.
A key where the arm is straight (the elbow under POLE_MIN cm from the shoulder-to-wrist line) keeps its hand as the clip has it, place
and turn, so the weapon stays on the clip's path: its swing turns the arm about its own line under the hand, its wrist is the one
that follows, and where its elbow "lies" is where its hinge would bend it. The first and the last key are the clip's own pose,
and so is a straight key the scan leaves unswung. --free_ends last (first, both) solves the clip's end as the other keys: for a clip
that ends in the fault itself (the Rogue's B29_Swing holds its turned in elbow to its end: kept, the arm snapped back to it).
--w_stay <weight> (0.07) is the pull of the clip's own swing: 0 for the Warlock's B29_Smash, whose nearly straight arm it drew from one
side of its line to the other in 0.1 s.
--keep <an earlier solve's record> --keep_to <seconds> takes the keys up to that time from the earlier solve (its swings and wrists)
and solves the rest to meet them: a fix to one part of a clip leaves the parts already looked at as they were.
The chosen swings are then refined off the scan's steps (each key's own cost and its ways to both neighbours), and the chosen
wrists off the scan's grid with the weapon kept CLEAR cm from every vertex of her skin at every key that
is written (the ones between the clip's own too: a haft clear of her head at two keys passed through her hair between them), and
the forearm's twist bones (one, or two) are set to their shares of the hand's twist (the share and each key's own offset read from the clip).
The fixed clip is written apart from the export: <out>/<Hero>/clips/<clip>.glb, the same file with the upper arm's, the hand's and the
forearm twist's rotation channels on new keys (SUB times the clip's own rate: the swing and the wrist eased between the keys' own,
so the hand stays on its path between the clip's keys). hero_viewer.py's --overlay <out> takes it in place of the export's.

  blender -b -P anim_elbow_fix.py -- <export dir> <Hero> <clip file name> <out dir> [--side r] [--weapon Mace] [--free 0.42]
          [--mesh <her mesh.glb, when skin_elbow_fix.py made another>] [--grip rest|first] [--keep <record json> --keep_to <s>]
          [--record <json>]
(numpy only besides anim30_measure: Blender's Python runs it; the game is not touched.)
For a one-handed clip: the solved hand's turn is chosen, so the weapon leans off the clip's aim. A clip whose other hand lies on the
haft (its palm a median under TWO_HANDS cm off the haft's line) is refused, nothing written: anim_two_hand_fix.py solves both of
its arms with the weapon.

The Warrior's B29_Smash as the viewer has it (R = claude_ue5/SourceArt/hero_viewer/blender_fix/Warrior/clips: the solve's record
AS_Warrior3_B29_Smash.json and AS_Warrior3_B29_Smash.windup.json, the wrist's solve of an earlier version of this script, whose
keys up to 0.42 s it keeps: this version alone does not make that wind-up again):
  blender -b -P pipeline/blender_numpy/anim_elbow_fix.py -- renders/HeroViewer/export30 Warrior AS_Warrior3_B29_Smash
          renders/HeroViewer/blender_fix --weapon Mace --free 0.42 --mesh renders/HeroViewer/blender_fix/Warrior/mesh.glb
          --grip first --keep R/AS_Warrior3_B29_Smash.windup.json --keep_to 0.42 --record R/AS_Warrior3_B29_Smash.json"""
import argparse, json, math, os, struct, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M

STEP = 15                    # (degrees between the swing's scanned angles)
SUB = 4                      # (new keys a clip's key)
POLE_MIN = 3.0               # (cm: the elbow nearer the shoulder-to-wrist line than this is a straight arm: its hand is kept)
WAY = (0.6, -1.0, 0.8)       # (the elbow's natural way: her right (the arm's own side), up, her front)
HEAD_UP, HEAD_R = 9.0, 13.0  # (cm: her head a ball this far over the head bone, the forearm kept this far from its middle)
W_IN, W_HEAD, W_MEDIAL, W_WAY, W_MOVE = 60.0, 12.0, 2.5, 0.6, 0.06
W_BOW, BOW_MIN = 2.0, 4.0    # (the elbow inward of the shoulder-to-wrist line: cm, squared; a straight arm's as if this far off the line)
W_ROLL = 0.005               # (between keys: the upper arm's turn about its own line, degrees, squared)
W_PAST = 1.0                 # (a kept hand's wrist past the refined wrist's bounds: degrees, squared)
W_STAY = 0.07                # (a degree of swing off the clip's own pose: between ways as good, the clip's)
BIG = 1e9
# (the wrist's scan: flexion toward the palm +, deviation toward the thumb +, twist; inside wrist_parts' ranges)
FL_G = np.arange(-40.0, 51.0, 10.0); DV_G = np.array([-25.0, -18.0, -11.0, -4.0, 3.0, 10.0]); TW_G = np.arange(-70.0, 71.0, 10.0)
WR_LO, WR_HI = np.array([-45.0, -27.0, -74.0]), np.array([55.0, 12.0, 74.0])     # (the refined wrist's bounds)
WR_NORM = np.array([50.0, 25.0, 75.0])                                           # (comfort: each of the three over its reach)
TURN_NORM = 60.0                                                                 # (a turn between keys: degrees over this)
W_COMF, W_TURN, W_LEAN, W_LEAN_AFTER, W_MACE = 30.0, 40.0, 0.004, 0.03, 10.0
CLOUD_CM, SKIN_R, UPPER_R, FIST_CM = 2.0, 3.0, 4.5, 8.0                          # (the scan: her skin a cloud of points this far apart, each a ball)
CLEAR = 1.5                  # (cm: the refined weapon's surface this far from her skin, on every vertex, at every key written)
TWO_HANDS = 8.0              # (cm: her other palm this near the haft's line over half the clip's keys is a hand on the haft)
BERTH, W_BERTH = 38.0, 0.3   # (cm: the weapon's head (its last 30 %) this far from her head's middle; a cm short, squared)
OWN = ("upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")
UP = np.array([0.0, 1.0, 0.0])


def unit(v): return v / max(np.linalg.norm(v), 1e-12)


def rot3(axis, deg):
    a = unit(np.asarray(axis, float)); t = math.radians(deg)
    K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + math.sin(t) * K + (1 - math.cos(t)) * K @ K


def rot_about(axis, deg, pivot):
    R = rot3(axis, deg); T = np.eye(4); T[:3, :3] = R; T[:3, 3] = pivot - R @ pivot
    return T


def turn_of(R):
    return math.degrees(math.acos(float(np.clip((np.trace(R) - 1) / 2, -1, 1))))


def angle(a, b):
    return math.degrees(math.acos(float(np.clip(a @ b, -1, 1))))


def m2q(R):
    """a rotation matrix's quaternion (x, y, z, w)"""
    t = R[0, 0] + R[1, 1] + R[2, 2]
    if t > 0:
        s = math.sqrt(t + 1) * 2; q = [(R[2, 1] - R[1, 2]) / s, (R[0, 2] - R[2, 0]) / s, (R[1, 0] - R[0, 1]) / s, s / 4]
    elif R[0, 0] > R[1, 1] and R[0, 0] > R[2, 2]:
        s = math.sqrt(1 + R[0, 0] - R[1, 1] - R[2, 2]) * 2
        q = [s / 4, (R[0, 1] + R[1, 0]) / s, (R[0, 2] + R[2, 0]) / s, (R[2, 1] - R[1, 2]) / s]
    elif R[1, 1] > R[2, 2]:
        s = math.sqrt(1 + R[1, 1] - R[0, 0] - R[2, 2]) * 2
        q = [(R[0, 1] + R[1, 0]) / s, s / 4, (R[1, 2] + R[2, 1]) / s, (R[0, 2] - R[2, 0]) / s]
    else:
        s = math.sqrt(1 + R[2, 2] - R[0, 0] - R[1, 1]) * 2
        q = [(R[0, 2] + R[2, 0]) / s, (R[1, 2] + R[2, 1]) / s, s / 4, (R[1, 0] - R[0, 1]) / s]
    return unit(np.array(q, float))


def hermite(V, k, u):
    """the value between keys k and k + 1 (u 0..1), eased through the keys either side (Catmull-Rom)"""
    p0, p1 = V[k], V[k + 1]
    m0 = (V[k + 1] - V[k - 1]) / 2 if k > 0 else p1 - p0
    m1 = (V[k + 2] - V[k]) / 2 if k + 2 < len(V) else p1 - p0
    u2, u3 = u * u, u * u * u
    return (2 * u3 - 3 * u2 + 1) * p0 + (u3 - 2 * u2 + u) * m0 + (-2 * u3 + 3 * u2) * p1 + (u3 - u2) * m1


def roll_between(d0, h0, d1, h1):
    """degrees the upper arm turns about its own line from each state before (its line d0, its hinge h0: n0 x 3) to each state now
    (n1 x 3): the hinge before carried by the least turn that takes the line before onto the line now, against the hinge now"""
    c = d0 @ d1.T
    v = np.cross(d0[:, None, :], d1[None, :, :])
    h = np.broadcast_to(h0[:, None, :], v.shape)
    hv = h + np.cross(v, h) + np.cross(v, np.cross(v, h)) / np.maximum(1.0 + c, 1e-3)[:, :, None]
    return np.degrees(np.arccos(np.clip((hv * h1[None, :, :]).sum(2), -1, 1)))


class Arm:
    def __init__(self, body, side):
        self.b, self.s = body, side
        ix = body.index
        self.ua, self.la, self.hd = (ix[f"{n}_{side}"] for n in ("upperarm", "lowerarm", "hand"))
        self.tws = [ix[n] for n in (f"lowerarm_twist_{j}_{side}" for j in ("01", "02")) if n in ix]   # (the forearm's twist bones: one, or two)
        self.other = ix[f"upperarm_{'l' if side == 'r' else 'r'}"]
        self.head = ix.get("head")
        self.pin = {s: M.Pinch(body, s) for s in "lr"}
        self.kids = {}
        for c, p in body.parent.items(): self.kids.setdefault(p, []).append(c)
        self.hinge = unit(np.asarray(body.hinge[("upperarm", side)][3], float))       # (the elbow's hinge in the upper arm's frame)
        # (the wrist's frame at rest, as anim30_measure.wrist_parts reads it: the hand's way, across the knuckles, the palm's normal)
        R = body.world_rest
        mi, ii, pi = (ix[f"{n}_{side}"] for n in ("middle_01", "index_01", "pinky_01"))
        self.F0, self.H0 = M._rot3(R[self.la]), M._rot3(R[self.hd])
        self.ax0 = unit(self.F0.T @ (R[mi][:3, 3] - R[self.hd][:3, 3]))
        t0 = self.F0.T @ (R[ii][:3, 3] - R[pi][:3, 3]); self.t0 = unit(t0 - (t0 @ self.ax0) * self.ax0)
        p0 = unit(np.cross(self.ax0, self.t0))
        self.p0 = -p0 if p0 @ (self.F0.T @ np.array([0.0, -1.0, 0.0])) < 0 else p0
        low = [str(n).lower() for n in body.dom]
        self.own = np.array([n.endswith("_" + side) and n.startswith(OWN) for n in low])      # (this arm's own skin, from the upper arm down)
        self.twist_fit = {}               # (each twist bone's (degrees a degree of the wrist's twist, at none, the forearm's line, its rest turn))
        self.haft = None                  # ((the haft's way in the hand's frame, toward the head), metres to the head's end)
        self.hl = unit(self.H0.T @ self.F0 @ self.t0)     # (with no weapon: the knuckles' line stands for a haft)
        self.wx, self.wr = np.zeros((0, 3)), np.zeros(0)  # (the weapon's points along its haft in the hand's frame, their radii, metres)
        self.top = np.zeros(0, bool)                      # (which of them are its head: the last 30 % of the way to its end)

    def frame(self, W):
        """(shoulder, elbow, wrist, the arm's own side's way, her front) of a pose"""
        S, E, H = (W[i][:3, 3] for i in (self.ua, self.la, self.hd))
        r = S - W[self.other][:3, 3]; r[1] = 0; r = unit(r)
        f = np.cross([0, 1.0, 0], r)                  # (up x her right is her front in the pose, wherever she has turned to)
        return S, E, H, r, (f if self.s == "r" else -f)

    def under(self, W2, W, i, T, skip=()):
        W2[i] = T @ W[i]
        for c in self.kids.get(i, []):
            if c not in skip: self.under(W2, W, c, T, skip)

    def wrist_D(self, fl, dv, tw):
        """the hand's turn against the forearm over its rest, for a flexion, deviation and twist (wrist_parts read backwards)"""
        ax = unit(self.ax0 + math.tan(math.radians(fl)) * self.p0 + math.tan(math.radians(dv)) * self.t0)
        k = np.cross(self.ax0, ax); sn = np.linalg.norm(k)
        Rs = rot3(k, math.degrees(math.atan2(sn, float(self.ax0 @ ax)))) if sn > 1e-9 else np.eye(3)
        return Rs @ rot3(self.ax0, tw)

    def hand_turn(self, F, fl, dv, tw):
        """the hand's world turn for a wrist's three under a forearm turned F"""
        return F @ self.wrist_D(fl, dv, tw) @ self.F0.T @ self.H0

    def hold(self, export, hero, name):
        """the weapon she holds: its long axis through the fit's grip in the hand's frame, and points along it with its radius there"""
        w = next(x for x in json.load(open(os.path.join(export, hero, "weapons.json"), encoding="utf-8"))["weapons"]
                 if x["name"] == name and x.get("mesh"))
        if w["bone"] != f"hand_{self.s}" and w.get("off", {}).get("bone") == f"hand_{self.s}": w = w["off"]     # (its twin in the other hand)
        P = M.weapon_points(os.path.join(export, "weapons", w["mesh"] + ".glb"))
        G = M.trs(M.UE_T(w["grip"]["t"]), M.UE_Q(w["grip"]["q"]), M.UE_S(w["grip"]["s"]))
        Ph = (np.c_[P, np.ones(len(P))] @ G.T)[:, :3]                      # (the weapon's points in the hand's frame)
        c = Ph.mean(0); u = np.linalg.svd(Ph - c, full_matrices=False)[2][0]
        h = Ph @ u
        if abs(h.min()) > abs(h.max()): u, h = -u, -h                     # (toward the end farther from the hand: the head)
        u = unit(u); self.haft = (u, float(h.max())); self.hl = u
        rad = np.linalg.norm((Ph - c) - np.outer((Ph - c) @ u, u), axis=1)
        xs = [x for x in np.arange(h.min() + 0.02, h.max(), 0.04) if abs(x) > FIST_CM / 100]
        self.wx = np.array([c + u * (x - c @ u) for x in xs])
        self.wr = np.array([float(np.percentile(rad[np.abs(h - x) < 0.03], 90)) if (np.abs(h - x) < 0.03).any() else 0.02 for x in xs])
        self.top = np.array(xs) >= 0.7 * h.max()
        self.line = c - u * (c @ u)                    # (the haft's line in the hand's frame: this point, along u)
        print(f"  {name}: its head {h.max() * 100:.0f} cm past the hand bone, its butt {-h.min() * 100:.0f} cm behind, {len(xs)} points along it "
              f"(radius {self.wr.min() * 100:.1f} to {self.wr.max() * 100:.1f} cm)")

    def other_palm(self, W):
        """her other hand's palm (half way from its wrist to its middle knuckle) off the held weapon's line, cm"""
        o = "l" if self.s == "r" else "r"
        p = (W[self.b.index[f"hand_{o}"]][:3, 3] + W[self.b.index[f"middle_01_{o}"]][:3, 3]) / 2
        q = (np.linalg.inv(W[self.hd]) @ np.r_[p, 1.0])[:3] - self.line
        return float(np.linalg.norm(q - self.haft[0] * (q @ self.haft[0]))) * 100

    def swing(self, W, deg):
        """the pose with the elbow swung by deg round the shoulder-to-wrist line; the hand's place and turn kept (a straight arm's
        swing turns the arm about its own line under the hand)"""
        W2 = dict(W)
        if abs(deg) < 1e-9: return W2
        S, E, H, r, f = self.frame(W)
        self.under(W2, W, self.ua, rot_about(H - S, deg, S), skip=(self.hd,))
        return W2

    def set_twist(self, W2, tw, tw_off=0.0):
        """the forearm's twist bones, each at its share of a wrist's twist under W2's forearm (tw_off: degrees off it, one or one a bone)"""
        for i, off in zip(self.tws, np.broadcast_to(np.asarray(tw_off, float), len(self.tws))):
            if i not in self.twist_fit: continue
            slope, icpt, line, L0 = self.twist_fit[i]
            Lw = np.linalg.inv(W2[self.la]) @ W2[i]
            Lw[:3, :3] = rot3(line, slope * tw + icpt + float(off)) @ L0
            W2[i] = W2[self.la] @ Lw

    def set_hand(self, W2, W, wv, tw_off=0.0):
        """the hand (and what it carries) turned to a wrist's three under W2's forearm, the forearm's twist bone at its share of the twist"""
        F = M._rot3(W2[self.la]); Hk = M._rot3(W[self.hd]); H = W[self.hd][:3, 3]
        D = self.hand_turn(F, *wv) @ Hk.T
        T = np.eye(4); T[:3, :3] = D; T[:3, 3] = H - D @ H
        self.under(W2, W, self.hd, T)
        self.set_twist(W2, wv[2], tw_off)

    def read_twist_share(self, poses):
        """each forearm twist bone's turn about the forearm's line a degree of the wrist's twist, from the clip's own keys; each key's
        own turn off that share (degrees: keys x twist bones)"""
        out = np.zeros((len(poses), len(self.tws)))
        for j, i in enumerate(self.tws): out[:, j] = self.read_twist_bone(poses, i)
        return out

    def twist_or_usual(self, poses):
        """read_twist_share, but a twist bone the clip leaves frozen or lets wander (or whose wrist hardly twists in it) takes the usual share:
        half the wrist's twist for the one nearer the wrist, none for the one nearer the elbow; (each key's own turn off the share)"""
        res = self.read_twist_share(poses); b = self.b
        line = unit(np.linalg.inv(b.world_rest[self.la])[:3, :3] @ (b.world_rest[self.hd][:3, 3] - b.world_rest[self.la][:3, 3]))
        for j, i in enumerate(self.tws):
            fit = self.twist_fit.get(i); lo, hi = (0.3, 0.7) if j == 0 else (-0.1, 0.5)
            if fit and np.abs(res[:, j]).max() <= 10.0 and lo < fit[0] < hi: continue
            L0 = M._rot3(np.linalg.inv(b.world_rest[self.la]) @ b.world_rest[i]); share = 0.5 if j == 0 else 0.0
            self.twist_fit[i] = (share, 0.0, line, L0)
            for k, W in enumerate(poses):
                D = M._rot3(np.linalg.inv(W[self.la]) @ W[i]) @ L0.T; v = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]])
                res[k, j] = math.degrees(math.atan2(float(v @ line), float(np.trace(D)) - 1)) - share * M.wrist_parts(b, W, self.s)[2]
            print(f"  {b.name[i]}: the usual share taken, {share} of the wrist's twist (the clip's own is off it by {np.abs(res[:, j]).max():.0f} degrees at most)")
        return res

    def read_twist_bone(self, poses, bone):
        n = len(poses); b = self.b; xs, ys = [], []
        line = unit(np.linalg.inv(b.world_rest[self.la])[:3, :3] @ (b.world_rest[self.hd][:3, 3] - b.world_rest[self.la][:3, 3]))
        L0 = M._rot3(np.linalg.inv(b.world_rest[self.la]) @ b.world_rest[bone])
        perp = unit(np.cross(line, [0.0, 0.0, 1.0] if abs(line[2]) < 0.9 else [1.0, 0.0, 0.0]))
        off = 0.0
        for W in poses:
            w3 = M.wrist_parts(b, W, self.s)
            D = M._rot3(np.linalg.inv(W[self.la]) @ W[bone]) @ L0.T
            p2 = D @ perp; p2 = unit(p2 - (p2 @ line) * line)
            xs.append(w3[2]); ys.append(math.degrees(math.atan2(float(np.cross(perp, p2) @ line), float(perp @ p2))))
            off = max(off, turn_of(D @ rot3(line, ys[-1]).T))
        xs, ys = np.array(xs), np.array(ys)
        if np.ptp(xs) <= 5: return np.zeros(n)
        slope, icpt = np.polyfit(xs, ys, 1)
        self.twist_fit[bone] = (float(slope), float(icpt), line, L0)
        res = ys - (slope * xs + icpt)
        print(f"  {b.name[bone]} turns {slope:.2f} of the wrist's twist {icpt:+.1f} (over {np.ptp(xs):.0f} degrees of it; the fit "
              f"within {np.abs(res).max():.1f} degrees, its turn off the forearm's line at most {off:.1f})")
        return res

    def upper(self, W):
        """(the upper arm's line, its elbow's hinge) of a pose, as unit vectors"""
        return unit(W[self.la][:3, 3] - W[self.ua][:3, 3]), M._rot3(W[self.ua]) @ self.hinge

    def lie(self, W):
        """how the elbow lies round the line from the shoulder to the wrist: (degrees from straight under the line: + outward, to the
        arm's own side, - inward; its way as a unit vector; its cm off the line; its cm inward of the line). A straight arm's elbow
        lies where its hinge would bend it (as if BOW_MIN cm off the line); an arm raised to upright has no "under" and an arm held
        straight out to her side no "inward": there its inward fades to none"""
        S, E, H, r, f = self.frame(W)
        ax = unit(H - S)
        pole = (E - S) - ax * ((E - S) @ ax); pl = float(np.linalg.norm(pole)) * 100
        ud, hw = self.upper(W)
        ph = -np.cross(hw, ud); ph = unit(ph - ax * (ph @ ax))
        s = min(1.0, pl / POLE_MIN)
        pd = unit(s * unit(pole) + (1 - s) * ph)
        dn = -UP - ax * (-UP @ ax); lv = float(np.linalg.norm(dn))
        if lv < 1e-3: return 0.0, pd, pl, 0.0
        d = dn / lv
        o = r - ax * (r @ ax); o = o - d * (o @ d); lo = float(np.linalg.norm(o))      # (outward: her own side, for an arm held forward or back)
        if lo < 1e-3: return 0.0, pd, pl, 0.0
        o = o / lo
        fade = min(1.0, max(0.0, (lv - 0.25) / 0.25)) * min(1.0, lo / 0.5)             # (an arm held straight out to her side has no inward)
        return math.degrees(math.atan2(float(pd @ o), float(pd @ d))), pd, pl, max(0.0, -float(pd @ o)) * max(pl, BOW_MIN) * fade

    def way_off(self, W):
        """(the elbow's degrees off its natural way, the elbow's cm off the shoulder-to-wrist line, its cm inward of the shoulder,
        its degrees round the line from straight under it, its cm inward of the line)"""
        S, E, H, r, f = self.frame(W)
        ax = unit(H - S)
        phi, pd, pl, bow = self.lie(W)
        g = WAY[0] * r + WAY[1] * UP + WAY[2] * f; gp = unit(g - ax * (g @ ax))
        return angle(pd, gp), pl, max(0.0, -float((E - S) @ r)) * 100, phi, bow

    def elbow_cost(self, W):
        """the swing's own cost (no wrist in it): (cost, its parts, the elbow's place, her posed skin)"""
        b = self.b
        X = b.skin(W)
        m = M.pose_measure(b, W, X=X, pin=self.pin, sides=self.s)
        off, pl, medial, phi, bow = self.way_off(W)
        w = min(1.0, pl / 12.0)
        S, E, H, r, f = self.frame(W)
        hd = 99.0
        if self.head is not None:
            c = W[self.head][:3, 3] + np.array([0, HEAD_UP / 100, 0])
            hd = min(float(np.linalg.norm(E + (H - E) * k / 6 - c)) for k in range(5)) * 100      # (the elbow to 2/3 of the forearm)
        parts = {"arms_in": m["arms_in"][self.s], "head_cm": hd, "way_off": off, "pole_cm": pl, "medial_cm": medial, "phi": phi,
                 "bow_cm": bow}
        c = (W_IN * max(0.0, parts["arms_in"] - 0.3) + W_HEAD * max(0.0, HEAD_R - hd) + w * (W_MEDIAL * medial + W_WAY * off)
             + W_BOW * bow ** 2)
        return c, parts, E.copy(), X

    def cloud(self, X, near, reach=0.9, cell=CLOUD_CM):
        """her posed skin but this arm's own, within reach of the hand (the weapon's own reach): what the weapon must stay out of;
        one point a cell of `cell` cm (the scan), or every vertex (cell 0: the refining and the measure)"""
        P = X[~self.own]
        P = P[np.linalg.norm(P - near, axis=1) < reach]
        if cell:
            _, idx = np.unique(np.floor(P / (cell / 100)).astype(np.int64), axis=0, return_index=True)
            P = P[idx]
        return (P - near).astype(np.float32)                              # (about the hand: float32 keeps a millimetre there)

    def mace_pen(self, H, F, Pg, cloud, S, E, skin_r=SKIN_R):
        """how far (cm) the weapon's points come inside skin_r cm of her (cloud: about the hand H), for each wrist of Pg (wrists, points,
        3: in the forearm's frame over rest); skin_r None: the least distance (cm) from the weapon's surface to her instead, negative
        inside her"""
        m_, nj = Pg.shape[:2]
        if not nj: return np.zeros(m_) if skin_r is not None else np.full(m_, 99.0)
        P = (Pg.reshape(-1, 3) @ F.T).astype(np.float32)                  # (about the hand)
        r = np.tile(self.wr, m_).astype(np.float32)
        c2 = (cloud * cloud).sum(1)
        dmin = np.zeros(len(P), np.float32)
        for o in range(0, len(P), 4096):
            p = P[o:o + 4096]
            d2 = (p * p).sum(1)[:, None] + c2[None, :] - 2 * (p @ cloud.T)
            dmin[o:o + 4096] = np.sqrt(np.maximum(d2.min(1), 0))
        s0 = (S - H).astype(np.float32); ab = (E - S).astype(np.float32)                                            # (her own upper arm)
        t = np.clip(((P - s0) @ ab) / float(ab @ ab), 0, 1)
        dc = np.linalg.norm(P - (s0 + t[:, None] * ab), axis=1) - UPPER_R / 100
        if skin_r is None:
            return np.minimum(dmin - r, dc - r).reshape(m_, nj).min(1).astype(np.float64) * 100
        pen = np.maximum(np.maximum(0, skin_r / 100 + r - dmin), np.maximum(0, r - dc))
        return pen.reshape(m_, nj).max(1).astype(np.float64) * 100

    def head_mid(self, W):
        """her head's middle in a pose (None: no head bone)"""
        return None if self.head is None else W[self.head][:3, 3] + np.array([0, HEAD_UP / 100, 0])

    def berth(self, H, F, Pg, mid):
        """how far (cm) the weapon's head comes inside BERTH of her head's middle, for each wrist of Pg"""
        if mid is None or not self.top.any(): return np.zeros(len(Pg))
        d = np.linalg.norm(Pg[:, self.top] @ F.T + (H - mid), axis=2).min(1) * 100
        return np.maximum(0.0, BERTH - d)

    def head_gap(self, W):
        """the weapon's head to her head's middle (cm) in a pose"""
        mid = self.head_mid(W)
        if mid is None or not self.top.any(): return 999.0
        return float(np.linalg.norm(self.wx[self.top] @ M._rot3(W[self.hd]).T + (W[self.hd][:3, 3] - mid), axis=1).min()) * 100

    def clear(self, W, X=None):
        """the least distance (cm) from the held weapon's surface to her skin (every vertex but this arm's own) in a pose; negative: in her"""
        X = self.b.skin(W) if X is None else X
        H = W[self.hd][:3, 3]
        return float(self.mace_pen(H, np.eye(3), (self.wx @ M._rot3(W[self.hd]).T)[None], self.cloud(X, H, cell=0),
                                   W[self.ua][:3, 3], W[self.la][:3, 3], skin_r=None)[0])


def main():
    global W_BOW, W_ROLL
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("export"); ap.add_argument("hero"); ap.add_argument("clip"); ap.add_argument("out")
    ap.add_argument("--side", default="r"); ap.add_argument("--free", type=float, default=0.0); ap.add_argument("--record", default="")
    ap.add_argument("--weapon", default=""); ap.add_argument("--mesh", default="")
    ap.add_argument("--grip", default="rest", choices=("rest", "first"))
    ap.add_argument("--free_ends", default="none", choices=("none", "first", "last", "both"))
    ap.add_argument("--keep", default=""); ap.add_argument("--keep_to", type=float, default=-1.0)
    for nm, dv in (("comf", W_COMF), ("turn", W_TURN), ("lean", W_LEAN), ("lean_after", W_LEAN_AFTER), ("mace", W_MACE), ("berth", W_BERTH), ("stay", W_STAY),
                   ("bow", W_BOW), ("roll", W_ROLL)):
        ap.add_argument("--w_" + nm, type=float, default=dv)
    A = ap.parse_args(argv)
    W_BOW, W_ROLL = A.w_bow, A.w_roll
    d = os.path.join(A.export, A.hero)
    body = M.Body(A.mesh or os.path.join(d, "mesh.glb"))
    meta = json.load(open(os.path.join(d, "clips.json"), encoding="utf-8"))
    cm = next(c for c in meta["clips"] if c.get("file", c["name"]) == A.clip)
    src = os.path.join(d, "clips", A.clip + ".glb")
    clip = M.Clip(body, src, root_lock=bool(cm.get("root_lock")))
    arm = Arm(body, A.side)
    J, B = M.read_glb(src)
    an = J["animations"][0]
    chan = {(J["nodes"][c["target"]["node"]].get("name"), c["target"]["path"]): c for c in an["channels"]}
    cu, ch = chan[(f"upperarm_{A.side}", "rotation")], chan[(f"hand_{A.side}", "rotation")]
    cts = [chan.get((body.name[i], "rotation")) for i in arm.tws]
    keys = M.acc(J, B, an["samplers"][cu["sampler"]]["input"])[:, 0]
    assert np.allclose(keys, M.acc(J, B, an["samplers"][ch["sampler"]]["input"])[:, 0]), "the arm's channels share their keys"
    n = len(keys)
    angles = list(range(-180, 180, STEP)); zero = angles.index(0); na = len(angles)
    G = np.array([(a, b, c) for a in FL_G for b in DV_G for c in TW_G])
    print(f"{A.hero} {A.clip}: {n} keys over {keys[-1]:.3f} s, the {A.side} arm, {na} swings and {len(G)} wrists a key, "
          f"the haft's lean cheap to {A.free} s, the wrist's comfort from {'her first key' if A.grip == 'first' else 'the rest pose'}")

    # ---- the clip as it is
    poses = [body.world(clip.local(float(t))) for t in keys]
    tw_res = arm.read_twist_share(poses)
    if A.weapon:
        arm.hold(A.export, A.hero, A.weapon)
        off = float(np.median([arm.other_palm(W) for W in poses]))
        if off < TWO_HANDS:
            sys.exit(f"  {A.clip} is two-handed with {A.weapon} (her other palm a median {off:.1f} cm off its haft's line): this solves "
                     "one arm and chooses that hand's turn, which would take the haft out of her other hand. Nothing written: "
                     "anim_two_hand_fix.py solves both arms with the weapon.")
    vh = arm.F0.T @ arm.H0 @ arm.hl                                   # (the haft's way in the forearm's frame over rest)
    qj = arm.wx @ (arm.F0.T @ arm.H0).T                               # (the weapon's points there)
    Dg = np.stack([arm.wrist_D(*g) for g in G]); vg = Dg @ vh; Pg = np.einsum("wij,nj->wni", Dg, qj)
    w0 = np.array([M.wrist_parts(body, W, A.side)[:3] for W in poses])            # (the clip's own wrists)
    grip = w0[0].copy() if A.grip == "first" else np.zeros(3)         # (the comfortable wrist: her ready stance's, or the rest pose's)
    comf = lambda w: A.w_comf * float((((np.asarray(w, float) - grip) / WR_NORM) ** 2).sum())
    comf_g = A.w_comf * (((G - grip) / WR_NORM) ** 2).sum(1)
    past = lambda w: float(np.maximum(0.0, np.maximum(WR_LO - w, w - WR_HI)).max())
    stay = lambda a: A.w_stay * abs((float(a) + 180.0) % 360.0 - 180.0)
    wl = [A.w_lean if float(t) <= A.free + 1e-6 else A.w_lean_after for t in keys]
    haft0 = [M._rot3(W[arm.hd]) @ arm.hl for W in poses]
    Hp = [W[arm.hd][:3, 3] for W in poses]
    base = [arm.elbow_cost(W) for W in poses]
    mids = [arm.head_mid(W) for W in poses]

    # ---- each key's kind: "own" the clip's own pose (the first and the last key), "straight" a straight arm (its hand kept, the arm
    # turned about its own line), "bent" (its swing and its wrist chosen); the keys kept from an earlier solve are that solve's
    pinned = ([] if A.free_ends in ("first", "both") else [0]) + ([] if A.free_ends in ("last", "both") else [n - 1])
    kind = ["own" if k in pinned else ("straight" if base[k][1]["pole_cm"] < POLE_MIN else "bent") for k in range(n)]
    fix_ang, fix_wr = {k: 0.0 for k in pinned}, {}
    if A.keep:
        rec0 = json.load(open(A.keep, encoding="utf-8")); rk = rec0["keys"]
        assert len(rk) == n and all(abs(rk[k]["t"] - float(keys[k])) < 2e-3 for k in range(n)), "the kept solve is this clip's"
        for k in range(n):
            if float(keys[k]) > A.keep_to + 1e-6: continue
            kind[k] = rk[k].get("kind", "own" if rk[k]["held"] else "bent")
            fix_ang[k] = float(rec0["swing"][k]) if "swing" in rec0 else float(rk[k]["angle"])
            if kind[k] == "bent": fix_wr[k] = np.array(rec0["wrist_set"][k] if "wrist_set" in rec0 else rk[k]["after"]["wrist"], float)
        print(f"  the keys to {A.keep_to} s kept from {os.path.basename(A.keep)}: {sum(float(t) <= A.keep_to + 1e-6 for t in keys)} of {n}")
    fixed = [k in fix_ang for k in range(n)]

    # ---- the scan: each free key's cost over the swings (and, bent, the wrists); a fixed key is one state
    def one(k, W2, pa, w):
        ud, hw = arm.upper(W2)
        return {"ang": [fix_ang[k]], "E": W2[arm.la][:3, 3][None].copy(), "ud": ud[None], "hw": hw[None], "wr": np.asarray(w, float)[None],
                "C": np.zeros((1, 1)), "parts": [pa]}
    st = []
    for k, W in enumerate(poses):
        if fixed[k]:
            if kind[k] == "own": st.append(one(k, W, base[k][1], w0[k])); continue
            W2 = arm.swing(W, fix_ang[k])
            st.append(one(k, W2, arm.elbow_cost(W2)[1], fix_wr[k] if kind[k] == "bent" else M.wrist_parts(body, W2, A.side)[:3])); continue
        EL = np.zeros((na, 3)); UD = np.zeros((na, 3)); HW = np.zeros((na, 3)); parts = []
        if kind[k] == "straight":                                       # (the hand kept: the wrist follows the swing)
            C = np.full((na, na), BIG); wrs = np.zeros((na, 3))
            for j, a in enumerate(angles):
                W2 = arm.swing(W, a)
                ce, pa, EL[j], _ = base[k][:4] if j == zero else arm.elbow_cost(W2)
                UD[j], HW[j] = arm.upper(W2)
                wrs[j] = M.wrist_parts(body, W2, A.side)[:3]
                C[j, j] = ce + comf(wrs[j]) + W_PAST * past(wrs[j]) ** 2 + stay(a)
                parts.append(pa)
            st.append({"ang": [float(a) for a in angles], "E": EL, "ud": UD, "hw": HW, "wr": wrs, "C": C, "parts": parts})
            j = int(np.diag(C).argmin())
            print(f"  key {k:2d} t={keys[k]:.3f}: straight; the clip's elbow {base[k][1]['phi']:5.0f} round the line, wrist {w0[k].round(0)}; best "
                  f"alone swing {angles[j]:4d} (elbow {parts[j]['phi']:4.0f}, wrist {wrs[j].round(0)}) at {C[j, j]:6.1f}", flush=True)
            continue
        C = np.zeros((na, len(G)))
        for j, a in enumerate(angles):
            W2 = arm.swing(W, a)
            ce, pa, EL[j], Xs = base[k][:4] if j == zero else arm.elbow_cost(W2)
            UD[j], HW[j] = arm.upper(W2)
            F = M._rot3(W2[arm.la])
            lean = np.degrees(np.arccos(np.clip((vg @ F.T) @ haft0[k], -1, 1)))
            pen = arm.mace_pen(Hp[k], F, Pg, arm.cloud(Xs, Hp[k]), W2[arm.ua][:3, 3], EL[j])      # (the swung pose's own skin: her shoulder's moves)
            C[j] = ce + comf_g + wl[k] * lean ** 2 + A.w_mace * pen + A.w_berth * arm.berth(Hp[k], F, Pg, mids[k]) ** 2 + stay(a)
            parts.append(pa)
        st.append({"ang": [float(a) for a in angles], "E": EL, "ud": UD, "hw": HW, "wr": G, "C": C, "parts": parts})
        j, w = np.unravel_index(int(C.argmin()), C.shape)
        print(f"  key {k:2d} t={keys[k]:.3f}: the clip's elbow {base[k][1]['phi']:5.0f} round the line (inward of it {base[k][1]['bow_cm']:4.1f} cm), "
              f"wrist {w0[k].round(0)}; best alone swing {angles[j]:4d} (elbow {parts[j]['phi']:4.0f}) wrist {G[w]} at {C.min():6.1f}", flush=True)

    # ---- the keys chosen together: the elbow's way (cm, squared), the upper arm's turn about its line and the wrist's turn (degrees,
    # squared) from key to key
    def t_wrist(a, b): return A.w_turn * (((a[:, None, :] - b[None, :, :]) / TURN_NORM) ** 2).sum(2)
    def t_elbow(p, q):
        return (W_MOVE * (np.linalg.norm(p["E"][:, None, :] - q["E"][None, :, :], axis=2) * 100) ** 2
                + W_ROLL * roll_between(p["ud"], p["hw"], q["ud"], q["hw"]) ** 2)
    best = st[0]["C"].copy(); back = [None]
    for k in range(1, n):
        Tw, Te = t_wrist(st[k - 1]["wr"], st[k]["wr"]), t_elbow(st[k - 1], st[k])
        npv, nw = best.shape[0], Tw.shape[1]
        Aw = np.zeros((npv, nw)); Ai = np.zeros((npv, nw), int)
        for a in range(npv):
            tot = best[a][:, None] + Tw; Ai[a] = tot.argmin(0); Aw[a] = tot.min(0)
        tot = Aw[:, None, :] + Te[:, :, None]                         # (swing before, swing now, wrist now)
        Bi = tot.argmin(0); best = tot.min(0) + st[k]["C"]
        back.append((Ai, Bi))
    ja, jw = np.unravel_index(int(best.argmin()), best.shape); pick = [(int(ja), int(jw))]
    for k in range(n - 1, 0, -1):
        Ai, Bi = back[k]; a1, w1 = pick[-1]; a0 = int(Bi[a1, w1]); pick.append((a0, int(Ai[a0, w1])))
    pick = pick[::-1]
    ang = np.array([st[k]["ang"][pick[k][0]] for k in range(n)], float)
    wr = np.array([st[k]["wr"][pick[k][1]] for k in range(n)], float)
    for k in range(1, n):
        if kind[k] == "own": ang[k] = round(ang[k - 1] / 360.0) * 360.0      # (the clip's own pose: the swing a whole turn)
        elif not fixed[k]:                                                 # (unwrapped, so the in-betweens turn the short way)
            while ang[k] - ang[k - 1] > 180: ang[k] -= 360
            while ang[k] - ang[k - 1] < -180: ang[k] += 360
    for k in range(n):                                      # (a straight key the scan left unswung: the clip's own pose, exactly)
        if kind[k] == "straight" and not fixed[k] and ang[k] == 0.0: kind[k] = "own"
    # ---- the swings refined off the scan's steps: each free key's own cost and its ways to both neighbours (a bent key's wrist as
    # chosen). (The earlier versions eased each swing over its neighbours' instead: a swing is counted from the clip's own elbow, and
    # where the clip's elbow jumps from key to key, as in this blow, easing the swings moved the elbows apart.)
    def state_at(k, a):
        W2 = arm.swing(poses[k], a)
        ce, pa, E, Xs = arm.elbow_cost(W2)
        ud, hw = arm.upper(W2)
        if kind[k] != "bent":
            w = np.array(M.wrist_parts(body, W2, A.side)[:3]); c = ce + comf(w) + W_PAST * past(w) ** 2
        else:
            w = wr[k].copy(); F = M._rot3(W2[arm.la]); D = arm.wrist_D(*w); P1 = (qj @ D.T)[None]
            c = (ce + comf(w) + wl[k] * angle(F @ (D @ vh), haft0[k]) ** 2
                 + A.w_mace * float(arm.mace_pen(Hp[k], F, P1, arm.cloud(Xs, Hp[k]), W2[arm.ua][:3, 3], E)[0])
                 + A.w_berth * float(arm.berth(Hp[k], F, P1, mids[k])[0]) ** 2)
        return {"c": c + stay(a), "E": E[None], "ud": ud[None], "hw": hw[None], "wr": w[None]}
    def link(p, q): return float(t_elbow(p, q)[0, 0] + t_wrist(p["wr"], q["wr"])[0, 0])
    sta = [dict(st[k], c=0.0) if fixed[k] else state_at(k, float(ang[k])) for k in range(n)]
    frees = [k for k in range(n) if not fixed[k] and kind[k] != "own"]
    for step in (7.5, 3.75):
        for _ in range(4):
            moved = False
            for k in frees:
                tot = lambda s_: s_["c"] + (link(sta[k - 1], s_) if k else 0.0) + (link(s_, sta[k + 1]) if k < n - 1 else 0.0)
                c0 = tot(sta[k])
                for sg in (-1.0, 1.0):
                    cand = state_at(k, float(ang[k] + sg * step)); c1 = tot(cand)
                    if c1 < c0 - 1e-6: sta[k], c0, moved = cand, c1, True; ang[k] += sg * step
            if not moved: break
    for k in frees:                                         # (a kept hand's wrist follows its swing)
        if kind[k] == "straight": wr[k] = sta[k]["wr"][0]

    # ---- the wrists refined off the scan's grid, under the refined swings: the weapon against every vertex of her skin (CLEAR cm kept),
    # at every key that will be written (the keys between the clip's own too: a haft passing her head between two clear keys)
    hk = [kind[k] in ("own", "straight") for k in range(n)]
    def kept_hand(k, s): return hk[k] if s == 0 else (hk[k] and hk[k + 1])       # (the hand as the clip has it under a written key)
    def at(k, s):
        """the pose under a written key (span k, step s of SUB): (the pose before, swung (None: the clip's own), the time)"""
        u = s / SUB; t = float(keys[k] + (keys[k + 1] - keys[k]) * u) if s else float(keys[k])
        W = poses[k] if s == 0 else body.world(clip.local(t))
        if kind[k] == "own" and (s == 0 or (kind[k + 1] == "own" and ang[k] == ang[k + 1])): return W, None, t
        return W, arm.swing(W, float(ang[k]) if s == 0 else float(hermite(ang, k, u))), t
    def wrist_at(k, s): return wr[k] if s == 0 else np.clip(hermite(wr, k, s / SUB), WR_LO - 5, WR_HI + 5)
    smp = {}
    for k in range(n):
        for s in range(SUB if k < n - 1 else 1):
            if kept_hand(k, s): continue                              # (the weapon is where the clip has it)
            W, W2, t = at(k, s)
            H = W[arm.hd][:3, 3]
            smp[(k, s)] = (M._rot3(W2[arm.la]), H, W2[arm.ua][:3, 3], W2[arm.la][:3, 3], arm.cloud(body.skin(W2), H, cell=0), arm.head_mid(W))
    def short(k, s, w, both=False):
        """how far (cm) the weapon comes inside CLEAR of her skin under a written key; both: and its head inside BERTH of her head"""
        F, H, S, E, cl, mid = smp[(k, s)]
        P = (qj @ arm.wrist_D(*w).T)[None]
        sh = max(0.0, CLEAR - float(arm.mace_pen(H, F, P, cl, S, E, skin_r=None)[0]))
        return (sh, float(arm.berth(H, F, P, mid)[0])) if both else sh
    def lean_of(k, w): return angle(smp[(k, 0)][0] @ (arm.wrist_D(*w) @ vh), haft0[k])
    def tcost(a, b): return A.w_turn * float((((a - b) / TURN_NORM) ** 2).sum())
    def local(k, w):
        old = wr[k].copy(); wr[k] = w
        c = comf(w) + wl[k] * lean_of(k, w) ** 2 + (tcost(wr[k - 1], w) if k else 0.0) + (tcost(w, wr[k + 1]) if k + 1 < n else 0.0)
        for j in range(max(0, k - 2), min(n - 1, k + 2)):                 # (the spans its easing reaches)
            for s in range(SUB):
                if (j, s) in smp:
                    sh, be = short(j, s, wrist_at(j, s), both=True)
                    c += 3 * A.w_mace * sh + A.w_berth * be ** 2
        wr[k] = old
        return c
    def worst_short(): return max([short(k, s, wrist_at(k, s)) for (k, s) in smp] or [0.0])
    free = [k for k in range(n) if kind[k] == "bent" and not fixed[k]]
    print(f"  refining {len(free)} wrists over {len(smp)} written keys; the weapon within {CLEAR} cm of her by "
          f"{worst_short():.2f} cm at most before", flush=True)
    for step in (5.0, 2.5, 1.25):
        for _ in range(6):
            moved = False
            for k in free:
                cur = local(k, wr[k])
                for i in range(3):
                    for sg in (-1, 1):
                        v = wr[k].copy(); v[i] = min(max(v[i] + sg * step, WR_LO[i]), WR_HI[i])
                        c = local(k, v)
                        if c < cur - 1e-9: wr[k], cur, moved = v, c, True
            if not moved: break
    print(f"  refined: the weapon within {CLEAR} cm of her by {worst_short():.2f} cm at most", flush=True)

    # ---- the new keys: SUB a key, the pose between the clip's keys as the page blends it, the swing and the wrist eased between
    # the keys' own (a kept hand stays the clip's: only the forearm's twist bone follows its wrist)
    tt, qu, qh, qts, rep = [], [], [], [[] for _ in arm.tws], []
    for k in range(n):
        for s in range(SUB if k < n - 1 else 1):
            W, W2, t = at(k, s)
            tw_off = tw_res[k] if s == 0 else tw_res[k] + (tw_res[k + 1] - tw_res[k]) * s / SUB
            if W2 is None: W2 = W
            elif kept_hand(k, s): arm.set_twist(W2, M.wrist_parts(body, W2, A.side)[2], tw_off)
            else: arm.set_hand(W2, W, wrist_at(k, s), tw_off)
            loc = lambda i: m2q(M._rot3(np.linalg.inv(W2[body.parent[i]]) @ W2[i]))
            tt.append(t); qu.append(loc(arm.ua)); qh.append(loc(arm.hd))
            for i, qt in zip(arm.tws, qts): qt.append(loc(i))
            if s == 0:
                p0 = dict(base[k][1]); p1 = dict(p0) if kind[k] == "own" else dict(arm.elbow_cost(W2)[1])
                wa = M.wrist_parts(body, W2, A.side)[:3]
                p0.update(wrist=[round(float(x), 1) for x in w0[k]], haft_lean=0.0, weapon_clear=round(arm.clear(W, base[k][3]), 2),
                          weapon_head_gap=round(arm.head_gap(W), 1))
                p1.update(wrist=[round(float(x), 1) for x in wa], haft_lean=round(angle(M._rot3(W2[arm.hd]) @ arm.hl, haft0[k]), 1),
                          weapon_clear=p0["weapon_clear"] if hk[k] else round(arm.clear(W2), 2), weapon_head_gap=round(arm.head_gap(W2), 1))
                rnd = lambda p: {x: (v if isinstance(v, list) else round(float(v), 2)) for x, v in p.items()}
                rep.append({"t": round(t, 4), "held": kind[k] == "own", "kind": kind[k], "fixed": bool(fixed[k]), "angle": round(float(ang[k]), 1),
                            "before": rnd(p0), "after": rnd(p1)})
    for arr in (qu, qh, *qts):                                            # (each key on its neighbour's side of the sphere)
        for i in range(1, len(arr)):
            if arr[i] @ arr[i - 1] < 0: arr[i] = -arr[i]

    # ---- the fixed clip written, then measured as the page plays it (its own keys' in-betweens)
    B2 = bytearray(B)
    def add(arr, typ):
        flat = np.asarray(arr, np.float32).reshape(-1)
        while len(B2) % 4: B2.append(0)
        off = len(B2); B2.extend(flat.tobytes())
        J["bufferViews"].append({"buffer": 0, "byteOffset": off, "byteLength": 4 * len(flat)})
        acc = {"bufferView": len(J["bufferViews"]) - 1, "componentType": 5126, "count": len(arr), "type": typ}
        if typ == "SCALAR": acc["min"] = [float(min(arr))]; acc["max"] = [float(max(arr))]
        J["accessors"].append(acc)
        return len(J["accessors"]) - 1
    ti = add(tt, "SCALAR")
    for c, arr in ((cu, qu), (ch, qh), *zip(cts, qts)):
        if c is None or not len(arr): continue
        an["samplers"].append({"input": ti, "output": add(arr, "VEC4"), "interpolation": "LINEAR"})
        c["sampler"] = len(an["samplers"]) - 1
    J["buffers"][0]["byteLength"] = len(B2)
    js = json.dumps(J, separators=(",", ":")).encode("utf-8"); js += b" " * ((4 - len(js) % 4) % 4)
    while len(B2) % 4: B2.append(0)
    dst = os.path.join(A.out, A.hero, "clips", A.clip + ".glb")
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "wb") as fh:
        fh.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(B2)) + struct.pack("<II", len(js), 0x4E4F534A) + js
                 + struct.pack("<II", len(B2), 0x004E4942) + bytes(B2))
    new = M.Clip(body, dst, root_lock=bool(cm.get("root_lock")))
    worst = {"hand_off_cm": 0.0, "others_moved_cm": 0.0, "elbow_cm_a_key": 0.0, "elbow_cm_a_key_before": 0.0,
             "head_end_cm_free": 0.0, "head_end_cm_after": 0.0, "haft_lean_free": 0.0, "haft_lean_after": 0.0,
             "weapon_clear_cm_before": 99.0, "weapon_clear_cm": 99.0, "weapon_nearest_at_s": 0.0,
             "weapon_head_to_her_head_cm_before": 999.0, "weapon_head_to_her_head_cm": 999.0,
             "elbow_inward_of_line_cm_before": 0.0, "elbow_inward_of_line_cm": 0.0, "elbow_most_inward_at_s": 0.0}
    mine = set()
    def gather(i):
        mine.add(i)
        for c in arm.kids.get(i, []): gather(c)
    gather(arm.ua)
    keep = [i for i in body.name if i not in mine]
    # (the wrist as the page plays it, 120 times a second: its three, how far past their ranges, and their fastest turn in 1/24 s)
    wrist = {"before": [], "after": []}
    for t in np.arange(0.0, float(keys[-1]) + 1e-6, 1 / 120):
        W0, W1 = body.world(clip.local(float(t))), body.world(new.local(float(t)))
        wrist["before"].append(M.wrist_parts(body, W0, A.side)); wrist["after"].append(M.wrist_parts(body, W1, A.side))
        worst["hand_off_cm"] = max(worst["hand_off_cm"], float(np.linalg.norm(W0[arm.hd][:3, 3] - W1[arm.hd][:3, 3])) * 100)
        sfx = "_free" if t <= A.free + 1e-6 else "_after"
        tip = np.r_[arm.hl * (arm.haft[1] if arm.haft else 0.3), 1.0]
        worst["head_end_cm" + sfx] = max(worst["head_end_cm" + sfx], float(np.linalg.norm((W0[arm.hd] @ tip - W1[arm.hd] @ tip)[:3])) * 100)
        worst["haft_lean" + sfx] = max(worst["haft_lean" + sfx], angle(M._rot3(W0[arm.hd]) @ arm.hl, M._rot3(W1[arm.hd]) @ arm.hl))
        worst["others_moved_cm"] = max(worst["others_moved_cm"], max(float(np.linalg.norm(W0[i][:3, 3] - W1[i][:3, 3])) for i in keep) * 100)
        worst["elbow_inward_of_line_cm_before"] = max(worst["elbow_inward_of_line_cm_before"], arm.lie(W0)[3])
        b1 = arm.lie(W1)[3]
        if b1 > worst["elbow_inward_of_line_cm"]: worst["elbow_inward_of_line_cm"], worst["elbow_most_inward_at_s"] = b1, float(t)
        if len(arm.wx):                                               # (the weapon's surface to her skin, every vertex: negative in her)
            worst["weapon_clear_cm_before"] = min(worst["weapon_clear_cm_before"], arm.clear(W0))
            c1 = arm.clear(W1)
            if c1 < worst["weapon_clear_cm"]: worst["weapon_clear_cm"], worst["weapon_nearest_at_s"] = c1, float(t)
            for nm, Wx in (("weapon_head_to_her_head_cm_before", W0), ("weapon_head_to_her_head_cm", W1)):
                worst[nm] = min(worst[nm], arm.head_gap(Wx))
    for nm, cl in (("elbow_cm_a_key_before", clip), ("elbow_cm_a_key", new)):
        E = [body.world(cl.local(float(t)))[arm.la][:3, 3] for t in keys]
        worst[nm] = max(float(np.linalg.norm(E[k + 1] - E[k])) for k in range(n - 1)) * 100
    wsum = {}
    for nm, rows in wrist.items():
        a = np.array(rows)
        wsum[nm] = {"flexion": [round(float(a[:, 0].min()), 1), round(float(a[:, 0].max()), 1)],
                    "deviation": [round(float(a[:, 1].min()), 1), round(float(a[:, 1].max()), 1)],
                    "twist": [round(float(a[:, 2].min()), 1), round(float(a[:, 2].max()), 1)],
                    "past_range_deg": round(float(a[:, 3].max()), 2),
                    "fastest_turn_deg_in_1_24s": [round(float(np.abs(a[5:, i] - a[:-5, i]).max()), 1) for i in range(3)]}
    a0, a1 = M.audit_clip(body, clip), M.audit_clip(body, new)
    strip = lambda r: {k: v for k, v in r.items() if k not in ("length", "frames")}
    rolls = {}
    for nm, cl in (("before", clip), ("after", new)):         # (the upper arm's turn about its own line from each key to the next)
        U = [arm.upper(body.world(cl.local(float(t)))) for t in keys]
        rolls[nm] = [round(float(roll_between(U[k][0][None], U[k][1][None], U[k + 1][0][None], U[k + 1][1][None])[0, 0]), 1) for k in range(n - 1)]
    print("  swing by key:", " ".join(f"{a:.0f}" for a in ang))
    print("  the upper arm's turn about its line, key to key, before:", " ".join(f"{x:.0f}" for x in rolls["before"]))
    print("  the upper arm's turn about its line, key to key, after: ", " ".join(f"{x:.0f}" for x in rolls["after"]))
    for r in rep:
        if r["held"]: continue
        b_, a_ = r["before"], r["after"]
        print(f"  t={r['t']:.3f} {r['kind']:8s}{'=' if r['fixed'] else ' '} swing {r['angle']:7.1f}: the elbow round the line {b_['phi']:5.0f} -> "
              f"{a_['phi']:5.0f} (inward of it {b_['bow_cm']:4.1f} -> {a_['bow_cm']:4.1f} cm), wrist {b_['wrist']} -> {a_['wrist']}, "
              f"the haft leaned {a_['haft_lean']:5.1f}, the weapon clear of her {b_['weapon_clear']:.1f} -> {a_['weapon_clear']:.1f} cm, its "
              f"head from hers {b_['weapon_head_gap']:.0f} -> {a_['weapon_head_gap']:.0f} cm, inward of her shoulder {b_['medial_cm']:4.1f} -> "
              f"{a_['medial_cm']:4.1f} cm, off its way {b_['way_off']:5.1f} -> {a_['way_off']:5.1f}, in her {b_['arms_in']:.1f} -> "
              f"{a_['arms_in']:.1f} cm, head {b_['head_cm']:.0f} -> {a_['head_cm']:.0f} cm")
    print("  the wrist at 120 a second, before:", wsum["before"]); print("  the wrist at 120 a second, after: ", wsum["after"])
    print("  against the clip before, at 120 a second:", {k: round(v, 3) for k, v in worst.items()})
    print("  audit before:", strip(a0)); print("  audit after: ", strip(a1))
    print("  wrote", dst)
    if A.record:
        json.dump({"hero": A.hero, "clip": A.clip, "side": A.side, "free_s": A.free, "weapon": A.weapon, "grip": A.grip,
                   "grip_wrist": [round(float(x), 2) for x in grip], "kept_from": os.path.basename(A.keep) if A.keep else "",
                   "kept_to_s": A.keep_to if A.keep else None,
                   "free_ends": A.free_ends, "weights": {"comfort": A.w_comf, "stay": A.w_stay, "turn": A.w_turn, "lean": A.w_lean, "lean_after": A.w_lean_after, "weapon_in": A.w_mace,
                               "berth": A.w_berth, "berth_cm": BERTH, "clear_cm": CLEAR, "bow": W_BOW, "roll": W_ROLL},
                   "swing": [float(a) for a in ang], "wrist_set": [[float(x) for x in w] for w in wr], "upper_arm_roll": rolls,
                   "keys": rep, "wrist": wsum, "kept": {k: round(v, 3) for k, v in worst.items()}, "audit_before": a0, "audit_after": a1},
                  open(A.record, "w", encoding="utf-8"), indent=1)


if __name__ == "__main__": main()
