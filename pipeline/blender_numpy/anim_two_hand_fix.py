"""A two-handed clip's arms solved together, in Blender, for the three.js viewer (the user's of 2026-12-21, the Warrior's B29_Smash2H
with the Troll's Maul: "the right elbow starts to cross inwards ... at .23s, then at .57s the left elbow crosses inwards so now the
arms are in a full twist ... the left elbow continues to bend inwards into her body ... at .79s the left arm continues to bend into
the right arm ... the arms continue to merge until the end of the animation at 1.33s").

What was measured in the clip (anim_elbow_fix.py's `lie`, the bones' centre lines): the right elbow 15 to 53 degrees inward of the
line from its shoulder to its wrist from 0.17 s to 0.58 s (its wrist turned 124 degrees instead, from +60 to -64); the left elbow
inward from 0.33 s and over the top of its line (94 to 143 degrees) from 0.58 s to the end; the arms' centre lines 1.0 cm apart at
0.79 s. From the blow on the maul points forward, down and to her LEFT with her right hand the upper one: its butt then lies back
and to her right, along and over her straight right forearm (24 degrees off it), so the left hand's place on the haft is across
the right arm. No swing of an elbow mends that with the maul kept where it is: the maul's own pose is part of what is solved.

What her arms can do (this file's own cost, at the clip's last key): the weapon is rigid in her right hand, the left hand rigid
16 cm toward the butt, 33 cm of haft lie behind the right hand and her arms are 42 cm long. With her torso upright no pose of her
arms holds the maul below about level: the poses that reach lower have a forearm turned past its range, or both arms straight and
rolled over at the shoulder (the clip's own -29 degrees is held by a right forearm turned 82 degrees and the left arm across the
right). So her torso can be leaned into the blow (--lean: her spine's three bones about her right, her neck and head part of the
way back, eased in between --lean_from and --lean_to), and the weapon ends where her arms hold it well: about level before her
hips instead of pointing at the ground.

A clip is every weapon's that attacks with it (weapons.json): the solve is made on --weapon, and each of the others is measured
against her body with the solved clip, printed and recorded, one that is in her longer than before said. --clear_all keeps them all out
of her in the solve. Not for the Warrior's B29_Smash2H: the shaman staffs' butts lie 67 cm behind the right hand (the maul's 33), and
kept clear of her they put her left elbow inward again (40 degrees, 0.67 s): what this was made to mend. So those two have a clip
of their own (--as <a new clip file> --with "<another weapon>", each kept out of her): their blow goes down to her front right and the
butt past her left hip, where both elbows stay outward. The viewer gives it to them by <out dir>/<Hero>/weapon_clips.json, written
beside it (hero_viewer.py --overlay).

For every key but the first (the clip's own pose, where it joins her ready stance; solved too with --free_first) this chooses, all the keys together:
  - the weapon's pose: its grip moved (cm about the clip's, carried with her shoulders when she leans), its haft turned off the
    clip's way and rolled about its own line (the right hand's turn round the haft: the weapon is the right hand's);
  - the left hand's roll round the haft (its place along the haft, and how it lies on it, are the first key's, rigid to the haft);
  - each elbow's swing round the line from its shoulder to its wrist (two-bone IK: the upper arm and the forearm are solved, so an
    arm may bend more or less than the clip's did).
A key's cost: each wrist's comfort (anim30_measure.wrist_parts' three, from the first key's grip, squared over their reach; past
their bounds dear), each elbow off its natural way and inward of its line or of its shoulder (anim_elbow_fix's measures; an arm
held straight has its way too, so the whole arm's roll is seen: WAY_MIN), a wrist across her middle, an arm in her torso (a signed
field of her posed torso, the arm a few balls), an arm by her head, the arms in each other (their bones capsules of the skin's own
radii, the fists balls), the haft in an arm, the weapon in her torso or thighs or nearer her head than the clip ever brings it,
and the weapon off the clip's (its grip's cm, its head's height dear and its place across cheap, the hands' rolls: squared).
Between keys: the weapon's pose off the clip's must change slowly, the elbows' ways (cm), the upper arms' turn about their own
lines and the wrists' turns (degrees), all squared.
A key's candidates: every weapon pose of the grids about the clip's with its best arms; states scattered over the whole reach, the
best walked down their own cost; and a neighbouring key's best states carried over rigid to her chest (a pose her arms hold well
goes on with her body, whatever the clip's weapon does between: the grids about the clip's pose never reach it once the clip's
weapon is where her arms cannot hold it), from the key before, then from the key after. The keys are chosen from the candidates
by a shortest path, then refined off the grids.
The written clip has the upper arms', forearms', hands' and forearm twist bones' rotation channels of both arms, and the leaned
bones', on SUB times the clip's keys (the in-betweens solved too, so the left hand stays on the haft between the clip's own keys).

  blender -b -P anim_two_hand_fix.py -- <export dir> <Hero> <clip file name> <out dir> --weapon "<name>"
          [--lean <degrees> --lean_from <s> --lean_to <s>] [--mesh <her mesh.glb, when skin_elbow_fix.py made another>]
          [--as <new clip file name> [--with "<name>" ...]] [--w_bow <an inward elbow's weight>]
          [--w_headz <the weight of its head's height off the clip's>] [--tilt_max <degrees the haft may turn off the clip's>]
          [--ease_in <s: a weapon in her at the first key drawn out over it>]
          [--free_first: the first key solved as the others: a clip that starts with an arm or its weapon in her (the Mage's, the Summoner's)]
          [--seed <an earlier solve's record: its states, scattered, tried too>]
          [--record <json>] [--clear_all] [--states <json: the solved states kept, or read when the file is there and was solved from the same inputs>] [--check]
(numpy only besides anim30_measure and anim_elbow_fix: Blender's Python runs it; the game is not touched. --check only compares
this file's arm solve with the clip's own poses and writes nothing. The Warrior's B29_Smash2H: --lean 40 --lean_from 0.5
--lean_to 0.833; the shaman staffs' own: --weapon "Shaman's Totem Staff" --with "Primitive Shaman's Staff"
--as AS_Warrior3_B29_Smash2H_Staff --w_bow 40 --w_headz 0.02 --tilt_max 130 --ease_in 0.21 --seed <the maul's record> and the
same lean. All of the Warrior's with --twist clip: solved before a frozen twist bone took the usual share.
The other heroes' (2026-12-22), all with --clear_all and --mesh <skin_elbow_fix.py's mesh, the Martial Artist's the export's>; the staffs' clips with
--weapon "Wizard's Staff" --w_bow 40:
  the Warlock's Swing2H         --weapon "Troll's Maul" --w_bow 10 --ease_in 0.21
  the Martial Artist's Smash2H  --free_first --tilt_max 130 --w_headz 0.1 --lean 40 --lean_from 0.5 --lean_to 0.833; Swing2H, Thrust2H --ease_in 0.21
  the Summoner's Smash2H        --free_first --tilt_max 130 --w_headz 0.05 --lean 28 --lean_from 0.5 --lean_to 0.833; Swing2H, Thrust2H --free_first
  the Mage's Smash2H            --free_first --tilt_max 130 --w_headz 0.04; Swing2H, Thrust2H --free_first)"""
import argparse, json, math, os, struct, sys, time
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M
import anim_elbow_fix as A1
from anim_elbow_fix import unit, rot3, angle, m2q, hermite, roll_between, Arm, UP

SUB = 4                                              # (new keys a clip's key)
PSI = np.arange(-180.0, 180.0, 20.0)                 # (an elbow's scanned swings, degrees round the shoulder-to-wrist line)
DG_R, DG_U, DG_F = (-16, -8, 0, 8, 16), (-32, -24, -16, -8, 0, 8, 16), (-24, -16, -8, 0, 8)   # (the grip moved: her right, up, her front, cm)
TILT, TILT_AZ = (20.0, 40.0, 60.0), 8                # (the haft tilted off the clip's way: degrees, ways round it)
SPIN = (-40.0, -20.0, 0.0, 20.0, 40.0)               # (the right hand, and the weapon with it, rolled round the haft's line)
RHO = np.arange(-90.0, 91.0, 30.0)                   # (the left hand rolled round the haft's line, from the first key's lie)
KEEP = 300                                           # (a key's best candidates kept for the shortest path, besides each grip place's best)
# (beyond the grids: states scattered over the whole reach and the key before's own, the best refined; then the key after's)
N_RAND, N_TOP, N_BACK, RAND_ITS, TILT_MAX = 20000, 60, 30, 20, 90.0
N_CARRY = 24                                         # (a neighbouring key's best states carried over rigid to her chest)
STEPS = ((4.0, 10.0), (2.0, 5.0), (1.0, 2.5), (0.5, 1.2))    # (the refining's steps: cm, degrees)
WAY_MIN = 1.0                                        # (an arm held straight has its elbow's way too: the whole arm's roll is seen)
# (her torso leaned into the blow: each bone's share of the lean about her right, the neck and head part of the way back)
LEAN_BONES = (("spine_01", 0.30), ("spine_02", 0.35), ("spine_03", 0.35), ("neck_01", -0.20), ("head", -0.25))
WAY_F0, WAY_F1 = 0.1, 0.7                            # (the elbow's natural way's share of her front: an arm raised bends it forward, an arm let down back)
WR_LO, WR_HI, WR_NORM, TURN_NORM = A1.WR_LO, A1.WR_HI, A1.WR_NORM, A1.TURN_NORM
W_COMF, W_PAST, W_TURN = 30.0, 1.0, 40.0             # (a wrist: its comfort, degrees past its bounds squared, its turn between keys)
W_MEDIAL, W_WAY, W_BOW, BOW_MIN, POLE_MIN = 1.0, A1.W_WAY, A1.W_BOW, A1.BOW_MIN, A1.POLE_MIN
W_MOVE, W_ROLL = A1.W_MOVE, A1.W_ROLL                # (between keys: an elbow's way, cm squared; an upper arm's turn about its line)
W_IN, W_HEAD, HEAD_R = 60.0, 12.0, A1.HEAD_R         # (an arm in her torso, a cm; an arm nearer her head's middle than HEAD_R, a cm)
W_CROSS, CROSS_FREE = 0.3, 6.0                       # (a wrist farther across her middle than CROSS_FREE cm: cm squared)
W_ARMS, ARMS_GAP = 30.0, 0.5                         # (the arms in each other: a cm short of their radii and this gap)
W_HAFT = 30.0                                        # (the haft in an arm, a cm)
W_MACE, CLEAR = 30.0, 2.0                            # (the weapon in her torso: a cm inside CLEAR of it)
W_BERTH = 0.3                                        # (the weapon's head nearer her head than the clip's own least: cm squared)
W_G, W_SPIN, W_RHO = 0.015, 0.004, 0.002             # (the weapon off the clip's: its grip's cm, the hands' rolls' degrees: squared)
W_HEADZ, W_HEADXY = 0.03, 0.002                      # (its head's middle off the clip's: its height's cm and its cm across, squared)
W_LOCK, LOCK_CM = 1.0, 3.0                           # (an arm locked straight: its elbow nearer its line than this, cm squared)
W_DG, W_DTILT, W_DSPIN = 0.15, 0.04, 0.01            # (between keys: the weapon's pose off the clip's changing, cm and degrees squared)
R_UPPER, R_FORE, R_FIST, R_HAFT = 4.5, 3.3, 5.0, 1.8 # (cm: the limbs' radii, from her skin at rest)
BALLS = ((0.0, 3.0), (0.33, 2.8), (0.66, 2.4), (1.0, 2.2))    # (the forearm's balls against her torso: (its share from the elbow, cm))
BIG = 1e6
# (a state's bounds: the grip moved, the tilt's three, the hands' rolls; the elbows' swings are free)
X_LO = np.array([-40.0, -45, -40, -TILT_MAX, -TILT_MAX, -TILT_MAX, -60, -120, -1e9, -1e9])
X_HI = np.array([40.0, 40, 30, TILT_MAX, TILT_MAX, TILT_MAX, 60, 120, 1e9, 1e9])
RIGHT, FRONT = np.array([-1.0, 0.0, 0.0]), np.array([0.0, 0.0, 1.0])      # (glTF: her right is -X, her front +Z, at the root)


def nrm(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def dot(a, b): return (a * b).sum(-1)


def rotv(axis, deg):
    """rotation matrices (..., 3, 3) about unit axes (..., 3) by degrees (...)"""
    axis = np.asarray(axis, float); t = np.radians(np.asarray(deg, float))
    axis, t = np.broadcast_arrays(axis, t[..., None]); t = t[..., 0]
    x, y, z = axis[..., 0], axis[..., 1], axis[..., 2]; c, s = np.cos(t), np.sin(t); C = 1 - c
    R = np.empty(t.shape + (3, 3))
    R[..., 0, 0] = c + x * x * C; R[..., 0, 1] = x * y * C - z * s; R[..., 0, 2] = x * z * C + y * s
    R[..., 1, 0] = y * x * C + z * s; R[..., 1, 1] = c + y * y * C; R[..., 1, 2] = y * z * C - x * s
    R[..., 2, 0] = z * x * C - y * s; R[..., 2, 1] = z * y * C + x * s; R[..., 2, 2] = c + z * z * C
    return R


def rvec(w):
    """rotation matrices (..., 3, 3) of rotation vectors (..., 3), degrees"""
    w = np.asarray(w, float); a = np.linalg.norm(w, axis=-1)
    ax = np.where(a[..., None] > 1e-9, w / np.maximum(a[..., None], 1e-12), np.array([1.0, 0.0, 0.0]))
    return rotv(ax, a)


def rvec_of(R):
    """a rotation matrix's rotation vector, degrees"""
    q = m2q(R); s = float(np.linalg.norm(q[:3]))
    if s < 1e-9: return np.zeros(3)
    a = 2 * math.atan2(s, float(q[3]))
    if a > math.pi: a -= 2 * math.pi
    return q[:3] / s * math.degrees(a)


def seg_dist(p1, q1, p2, q2):
    """the least distance between segments p1-q1 and p2-q2 (..., 3), broadcast"""
    d1, d2, r = q1 - p1, q2 - p2, p1 - p2
    a, e, f = dot(d1, d1), dot(d2, d2), dot(d2, r)
    c, b = dot(d1, r), dot(d1, d2)
    den = a * e - b * b
    s = np.where(den > 1e-12, np.clip((b * f - c * e) / np.maximum(den, 1e-12), 0, 1), 0.0)
    t = (b * s + f) / np.maximum(e, 1e-12)
    s = np.where(t < 0, np.clip(-c / np.maximum(a, 1e-12), 0, 1), np.where(t > 1, np.clip((b - c) / np.maximum(a, 1e-12), 0, 1), s))
    t = np.clip(t, 0, 1)
    return np.linalg.norm((p1 + d1 * s[..., None]) - (p2 + d2 * t[..., None]), axis=-1)


def pt_seg(p, a, b):
    """the least distance from points p to segments a-b (..., 3), broadcast"""
    d = b - a; t = np.clip(dot(p - a, d) / np.maximum(dot(d, d), 1e-12), 0, 1)
    return np.linalg.norm(p - (a + d * t[..., None]), axis=-1)


class Field:
    """her posed torso as a signed field on a grid: metres inside it (+), or from it (-)"""
    def __init__(self, body, X, step=0.02, pad=0.14):
        T = X[body.tidx]
        N = np.zeros_like(X)
        a, b, c = X[body.tF[:, 0]], X[body.tF[:, 1]], X[body.tF[:, 2]]
        fn = np.cross(b - a, c - a)
        for k in range(3): np.add.at(N, body.tF[:, k], fn)
        N = nrm(N[body.tidx])
        self.lo = T.min(0) - pad; self.step = step; self.pad = pad
        self.n = np.ceil((T.max(0) + pad - self.lo) / step).astype(int) + 1
        g = np.stack(np.meshgrid(*[self.lo[i] + step * np.arange(self.n[i]) for i in range(3)], indexing="ij"), -1).reshape(-1, 3)
        dist, nn = M.nearest4(T, g)
        d = -np.einsum("nkj,nkj->nk", g[:, None, :] - T[nn], N[nn]).mean(1)
        r = dist.mean(1)
        inside = (d > 0) & (d >= 0.6 * r) & (r <= 0.15)                  # (anim30_measure.Body.inside's rule)
        self.v = np.where(inside, d, -dist.min(1)).reshape(self.n)

    def __call__(self, P):
        q = (np.asarray(P, float) - self.lo) / self.step
        out = ((q < 0) | (q > self.n - 1.001)).any(-1)
        over = np.linalg.norm(np.maximum(0.0, np.maximum(-q, q - (self.n - 1.001))) * self.step, axis=-1)
        q = np.clip(q, 0, self.n - 1.001); i = np.floor(q).astype(int); f = q - i
        v = np.zeros(q.shape[:-1])
        for dx in (0, 1):
            for dy in (0, 1):
                for dz in (0, 1):
                    w = (f[..., 0] if dx else 1 - f[..., 0]) * (f[..., 1] if dy else 1 - f[..., 1]) * (f[..., 2] if dz else 1 - f[..., 2])
                    v += w * self.v[i[..., 0] + dx, i[..., 1] + dy, i[..., 2] + dz]
        return np.where(out, -(self.pad + over), v)       # (outside the grid: at least its margin and the way out from her)


class Lean:
    """a clip with her torso leaned forward into the blow: eased in from t0 to t1 and kept to the clip's end. Her arms are solved
    on the leaned body; her hips and legs are the clip's"""
    def __init__(self, base, body, deg, t0, t1, axis):
        self.base, self.body, self.length = base, body, base.length
        self.deg, self.t0, self.t1, self.axis = float(deg), float(t0), float(t1), np.asarray(axis, float)
        self.parts = [(body.index[nm], sh) for nm, sh in LEAN_BONES if nm in body.index]
        assert self.parts and abs(sum(sh for _, sh in self.parts if sh > 0) - 1.0) < 1e-6, "the torso's bones of the lean"

    def amount(self, T):
        u = min(1.0, max(0.0, (float(T) - self.t0) / max(self.t1 - self.t0, 1e-6)))
        return self.deg * u * u * (3 - 2 * u)

    def local(self, T):
        out = self.base.local(T); a = self.amount(T)
        if a < 1e-6: return out
        W = self.body.world(out)
        for i, sh in self.parts:
            t, q, sc = out.get(i, self.body.rest[i])
            Pw = M._rot3(W[self.body.parent[i]])          # (the clip's own parent: turns about one line add up down the chain)
            Rn = Pw.T @ rotv(self.axis, a * sh) @ Pw @ M.trs(np.zeros(3), q, np.ones(3))[:3, :3]
            out[i] = (t, m2q(Rn), sc)
        return out


class Side:
    """one arm's constants for the solve: its bones' lines and hinges in their own frames, the wrist's frame, its fist"""
    def __init__(self, body, arm, W0):
        R = body.world_rest; a = arm
        self.a, self.s, self.sg = a, a.s, (1.0 if a.s == "r" else -1.0)
        U0, F0, H0 = (M._rot3(R[i]) for i in (a.ua, a.la, a.hd))
        self.Lu = float(np.linalg.norm(R[a.la][:3, 3] - R[a.ua][:3, 3])); self.Lf = float(np.linalg.norm(R[a.hd][:3, 3] - R[a.la][:3, 3]))
        eu = unit(U0.T @ (R[a.la][:3, 3] - R[a.ua][:3, 3])); ef = unit(F0.T @ (R[a.hd][:3, 3] - R[a.la][:3, 3]))
        hu = unit(a.hinge - eu * (a.hinge @ eu))
        hf = F0.T @ U0 @ a.hinge; hf = unit(hf - ef * (hf @ ef))
        self.Bu = np.stack([eu, hu, np.cross(eu, hu)], 1); self.Bf = np.stack([ef, hf, np.cross(ef, hf)], 1)
        self.A = H0.T @ F0                               # (the wrist's turn over rest: D = F' H A)
        self.ax0, self.t0, self.p0 = a.ax0, a.t0, a.p0
        # (the fist's middle in the hand's frame: her hand's own skin at the first key)
        low = [str(n).lower() for n in body.dom]
        sel = np.array([n.endswith("_" + a.s) and n.startswith(("hand", "thumb", "index", "middle", "ring", "pinky")) for n in low])
        X = body.skin(W0)
        self.fist = (np.c_[X[sel], np.ones(int(sel.sum()))] @ np.linalg.inv(W0[a.hd]).T)[:, :3].mean(0)
        self.grip0 = np.array(M.wrist_parts(body, W0, a.s)[:3])     # (the comfortable wrist: her ready stance's grip)


def swing_frame(sd, ax, front):
    """the two ways a swing is counted between, across lines ax (n, 3): 0 is under the line (ahead of it, for a line near upright),
    90 to the arm's own side of an arm held forward"""
    c = np.where((np.abs(ax @ UP) < 0.94)[:, None], -UP, front)
    e1 = nrm(c - ax * dot(c, ax)[:, None])
    return e1, sd.sg * np.cross(e1, ax)


def psi_toward(sd, env, P, Et):
    """the swings (n,) whose elbows lie nearest the points Et (n, 3), for hands at P"""
    S = env["S"][sd.s]
    e1, e2 = swing_frame(sd, nrm(P - S), env["front"])
    return np.degrees(np.arctan2(dot(Et - S, e2), dot(Et - S, e1)))


def no_field(P): return np.full(np.asarray(P).shape[:-1], -0.3)


def arm_eval(sd, env, P, H, psi, hA=None, hB=None, detail=False):
    """one arm solved for hands at P (n, 3) turned H (n, 3, 3), each with the swings psi (m,) or (n, m) degrees: the cost (n, m);
    detail: also the elbows, the wrists and the measures. hA, hB (n, 3): the haft's ends, kept out of the arm"""
    S, r, f = env["S"][sd.s], env["right"] * sd.sg, env["front"]
    n = len(P)
    psi = np.broadcast_to(np.asarray(psi, float), (n, np.asarray(psi).shape[-1]))
    d = P - S; D = np.linalg.norm(d, axis=1); ax = d / np.maximum(D, 1e-9)[:, None]
    reach = sd.Lu + sd.Lf
    bad = (D > reach + 0.003) | (D < 0.10)                # (3 mm past the arm's length: the clip's own straight arm is at it)
    Dc = np.clip(D, 0.10, reach - 0.0005)
    al = (sd.Lu ** 2 - sd.Lf ** 2 + Dc ** 2) / (2 * Dc); h = np.sqrt(np.maximum(sd.Lu ** 2 - al ** 2, 0.0))
    e1, e2 = swing_frame(sd, ax, f)
    cs, sn = np.cos(np.radians(psi)), np.sin(np.radians(psi))
    pole = e1[:, None, :] * cs[..., None] + e2[:, None, :] * sn[..., None]                      # (n, m, 3)
    E = S + ax[:, None, :] * al[:, None, None] + pole * h[:, None, None]
    a_dir = nrm(E - S); b_dir = nrm(P[:, None, :] - E)
    hw = nrm(np.cross(pole, ax[:, None, :]))
    F = np.stack([b_dir, hw, np.cross(b_dir, hw)], -1) @ sd.Bf.T                                 # (the forearm's world turn)
    Dm = np.einsum("nmji,njk->nmik", F, H @ sd.A)
    axw = nrm(Dm @ sd.ax0)
    ca = axw @ sd.ax0
    fl = np.degrees(np.arctan2(axw @ sd.p0, ca)); dv = np.degrees(np.arctan2(axw @ sd.t0, ca))
    t1 = Dm @ sd.t0; k = np.cross(axw, sd.ax0); sk = np.linalg.norm(k, axis=-1)
    kk = k / np.maximum(sk, 1e-9)[..., None]; th = np.arctan2(sk, ca)[..., None]
    t1 = np.where(sk[..., None] > 1e-6, t1 * np.cos(th) + np.cross(kk, t1) * np.sin(th) + kk * dot(kk, t1)[..., None] * (1 - np.cos(th)), t1)
    tw = np.degrees(np.arctan2(np.cross(sd.t0, t1) @ sd.ax0, t1 @ sd.t0))
    wr = np.stack([fl, dv, tw], -1)
    comf = W_COMF * (((wr - sd.grip0) / WR_NORM) ** 2).sum(-1)
    past = np.maximum(0.0, np.maximum(WR_LO - wr, wr - WR_HI)).max(-1)
    # ---- the elbow (anim_elbow_fix.Arm.lie and way_off, for many)
    pl = np.broadcast_to(h[:, None] * 100, pole.shape[:2])
    dn = -UP - ax * (-(ax @ UP))[:, None]; lv = np.linalg.norm(dn, axis=1); dd = dn / np.maximum(lv, 1e-9)[:, None]
    o = r - ax * (ax @ r)[:, None]; o = o - dd * dot(o, dd)[:, None]; lo = np.linalg.norm(o, axis=1); o = o / np.maximum(lo, 1e-9)[:, None]
    fade = np.clip((lv - 0.25) / 0.25, 0, 1) * np.minimum(1.0, lo / 0.5) * (lv > 1e-3) * (lo > 1e-3)
    po = dot(pole, o[:, None, :]); pdn = dot(pole, dd[:, None, :])
    phi = np.degrees(np.arctan2(po, pdn))
    bow = np.maximum(0.0, -po) * np.maximum(pl, BOW_MIN) * fade[:, None]
    fz = WAY_F0 + WAY_F1 * np.clip((ax @ UP) / 0.5, -1, 1)
    g = A1.WAY[0] * r + A1.WAY[1] * UP + fz[:, None] * f
    gp = nrm(g - ax * dot(ax, g)[:, None])
    off = np.degrees(np.arccos(np.clip(dot(pole, gp[:, None, :]), -1, 1)))
    medial = np.maximum(0.0, -((E - S) @ r)) * 100
    wb = np.clip(pl / 12.0, WAY_MIN, 1.0)                # (a straight arm's elbow has its way too: the arm's roll is seen)
    cost = comf + W_PAST * past ** 2 + wb * (W_MEDIAL * medial + W_WAY * off) + W_BOW * bow ** 2 + W_LOCK * np.maximum(0.0, LOCK_CM - pl) ** 2
    # ---- her middle, her torso, her head
    cross = np.maximum(0.0, -((P - env["mid"]) @ r) * 100 - CROSS_FREE)
    cost = cost + (W_CROSS * cross ** 2)[:, None]
    fist = P + np.einsum("nij,j->ni", H, sd.fist)
    fld = env["field"]
    pen = np.maximum(0.0, fld(fist) * 100 + R_FIST - 1.0)[:, None] * np.ones_like(pl)
    for share, rad in BALLS:
        pen = np.maximum(pen, np.maximum(0.0, fld(E + (P[:, None, :] - E) * share) * 100 + rad))
    pen = np.maximum(pen, np.maximum(0.0, fld(S + (E - S) * 0.8) * 100 + 2.0))
    for A_, B_, rad in env["thighs"]:                    # (her thighs: capsules)
        pen = np.maximum(pen, np.maximum(0.0, rad + R_FIST - 1.0 - pt_seg(fist, A_, B_) * 100)[:, None])
        pen = np.maximum(pen, np.maximum(0.0, rad + 2.2 - pt_seg(P, A_, B_) * 100)[:, None])
        pen = np.maximum(pen, np.maximum(0.0, rad + 2.4 - pt_seg(E + (P[:, None, :] - E) * 0.66, A_, B_) * 100))
    cost = cost + W_IN * pen
    hd = np.full(pl.shape, 99.0)
    if env["head"] is not None:
        for kq in range(5):
            hd = np.minimum(hd, np.linalg.norm(E + (P[:, None, :] - E) * kq / 6 - env["head"], axis=-1) * 100)
        hd = np.minimum(hd, (np.linalg.norm(fist - env["head"], axis=-1) * 100 - 2.0)[:, None])
        cost = cost + W_HEAD * np.maximum(0.0, HEAD_R - hd)
    # ---- the haft kept out of this arm (the forearm's last 40 % is by the fist, where the haft is)
    hin = np.zeros(pl.shape)
    if hA is not None:
        dF = seg_dist(E, E + (P[:, None, :] - E) * 0.6, hA[:, None, :], hB[:, None, :]) * 100
        dU = seg_dist(S + (E - S) * 0.25, E, hA[:, None, :], hB[:, None, :]) * 100
        hin = np.maximum(0.0, R_FORE + R_HAFT + 0.5 - dF) + np.maximum(0.0, R_UPPER + R_HAFT + 0.5 - dU)
        cost = cost + W_HAFT * hin
    cost = np.where(bad[:, None], BIG, cost)
    if not detail: return cost, E, fist
    U = np.stack([a_dir, hw, np.cross(a_dir, hw)], -1) @ sd.Bu.T
    return {"cost": cost, "E": E, "fist": fist, "wr": wr, "phi": phi, "bow": bow, "off": off, "pl": pl, "medial": medial, "past": past,
            "t_comf": comf, "t_way": wb * W_WAY * off, "t_med": wb * W_MEDIAL * medial, "t_bow": W_BOW * bow ** 2, "t_past": W_PAST * past ** 2,
            "in": pen, "head": hd, "haft_in": hin, "cross": np.broadcast_to(cross[:, None], pl.shape), "U": U, "F": F, "ud": a_dir, "hw": hw,
            "bad": np.broadcast_to(bad[:, None], pl.shape), "comf": comf}


def pair_pen(env, sr, sl, Er, Pr, fr, El, Pl, fl_):
    """the arms in each other, cm short (broadcast over the leading shapes): forearm to forearm, forearm to the other upper arm, a fist
    to the other forearm and upper arm"""
    Sr, Sl = env["S"]["r"], env["S"]["l"]
    g = ARMS_GAP
    pen = np.maximum(0.0, 2 * R_FORE + g - seg_dist(Er, Pr, El, Pl) * 100)
    pen = pen + np.maximum(0.0, R_FORE + R_UPPER + g - seg_dist(Er, Pr, Sl + (El - Sl) * 0.3, El) * 100)
    pen = pen + np.maximum(0.0, R_FORE + R_UPPER + g - seg_dist(Sr + (Er - Sr) * 0.3, Er, El, Pl) * 100)
    pen = pen + np.maximum(0.0, R_FIST + R_FORE + g - pt_seg(fl_, Er, Er + (Pr - Er) * 0.85) * 100)
    pen = pen + np.maximum(0.0, R_FIST + R_FORE + g - pt_seg(fr, El, El + (Pl - El) * 0.85) * 100)
    pen = pen + np.maximum(0.0, R_FIST + R_UPPER + g - pt_seg(fl_, Sr + (Er - Sr) * 0.3, Er) * 100)
    pen = pen + np.maximum(0.0, R_FIST + R_UPPER + g - pt_seg(fr, Sl + (El - Sl) * 0.3, El) * 100)
    return pen


class Solver:
    def __init__(self, A):
        self.A = A
        d = os.path.join(A.export, A.hero)
        self.body = body = M.Body(A.mesh or os.path.join(d, "mesh.glb"))
        meta = json.load(open(os.path.join(d, "clips.json"), encoding="utf-8"))
        self.cm = next(c for c in meta["clips"] if c.get("file", c["name"]) == A.clip)
        if A.as_clip in {c.get("file", c["name"]) for c in meta["clips"]}: sys.exit(f"  --as {A.as_clip}: she has a clip of that name. Nothing written.")
        self.src = os.path.join(d, "clips", A.clip + ".glb")
        self.clip0 = self.clip = M.Clip(body, self.src, root_lock=bool(self.cm.get("root_lock")))
        self.J, self.B = M.read_glb(self.src)
        an = self.J["animations"][0]
        self.chan = {(self.J["nodes"][c["target"]["node"]].get("name"), c["target"]["path"]): c for c in an["channels"]}
        self.keys = M.acc(self.J, self.B, an["samplers"][self.chan[("upperarm_r", "rotation")]["sampler"]]["input"])[:, 0]
        for s in "rl":
            for b in ("upperarm", "lowerarm", "hand"):
                kt = M.acc(self.J, self.B, an["samplers"][self.chan[(f"{b}_{s}", "rotation")]["sampler"]]["input"])[:, 0]
                assert np.allclose(kt, self.keys), "the arms' channels share their keys"
        self.n = len(self.keys)
        self.poses0 = self.poses = [body.world(self.clip.local(float(t))) for t in self.keys]     # (the clip's own)
        self.arm = {s: Arm(body, s) for s in "rl"}
        self.lean = float(getattr(A, "lean", 0.0) or 0.0); self.lean_names = []
        if self.lean:
            W0_ = self.poses[0]; r0 = W0_[self.arm["r"].ua][:3, 3] - W0_[self.arm["l"].ua][:3, 3]; r0[1] = 0
            self.clip = Lean(self.clip0, body, self.lean, A.lean_from, A.lean_to, -unit(r0))
            self.poses = [body.world(self.clip.local(float(t))) for t in self.keys]
            self.lean_names = [body.name[i] for i, _ in self.clip.parts]
        ar = self.arm["r"]; ar.hold(A.export, A.hero, A.weapon)
        self.sd = {s: Side(body, self.arm[s], self.poses[0]) for s in "rl"}
        self.uh, self.line = ar.haft[0], ar.line                          # (the haft's way and line in the right hand's frame)
        xs = ar.wx @ self.uh
        self.butt, self.tip = float(xs.min()) - 0.02, float(ar.haft[1])
        self.tipc = float(xs[int(np.argmax(ar.wr))])                      # (the head's middle along the haft: where the weapon is widest)
        W0 = self.poses[0]
        self.Trel = np.linalg.inv(W0[ar.hd]) @ W0[self.arm["l"].hd]       # (the left hand on the weapon: the first key's, rigid to the haft)
        self.xl = float((self.Trel[:3, 3] - self.line) @ self.uh)         # (the left hand bone along the haft from the right grip, m)
        far = (np.abs(xs) > A1.FIST_CM / 100) & (np.abs(xs - self.xl) > A1.FIST_CM / 100)
        self.wx, self.wr, self.top = ar.wx[far], ar.wr[far], ar.top[far]  # (the weapon's points outside both fists)
        self.tw_res = {s: (self.arm[s].read_twist_share if A.twist == "clip" else self.arm[s].twist_or_usual)(self.poses0) for s in "rl"}
        self.others = self.other_weapons()                # (the clip's other weapons: their name, their arm holding them, their points)
        self.ox, self.orad = np.zeros((0, 3)), np.zeros(0)                # (their points that no weapon before them covers)
        for _, a, f in self.others if self.A.clear_all or self.A.as_clip else []:
            hx, hr = np.r_[self.wx, self.ox], np.r_[self.wr, self.orad]
            new = np.array([not ((np.linalg.norm(hx - p, axis=1) < 0.025) & (hr >= r - 0.004)).any() for p, r in zip(a.wx[f], a.wr[f])], bool)
            self.ox, self.orad = np.r_[self.ox, a.wx[f][new]], np.r_[self.orad, a.wr[f][new]]
            self.butt = min(self.butt, float((a.wx @ self.uh).min()) - 0.02)
        self.sets = skin_sets(body); self.pin = {s: M.Pinch(body, s) for s in "lr"}
        self.thigh = []                                   # (each thigh a capsule of her skin's own radius, cm)
        for s in "rl":
            if f"thigh_{s}" in body.index and f"calf_{s}" in body.index:
                R = body.world_rest; sel = np.array([str(nm).lower() == f"thigh_{s}" for nm in body.dom])
                if sel.any():
                    d = pt_seg(body.rest_skin[sel], R[body.index[f"thigh_{s}"]][:3, 3], R[body.index[f"calf_{s}"]][:3, 3])
                    self.thigh.append((s, float(np.percentile(d, 85)) * 100))
        pc = body.parent[self.arm["r"].ua]                # (her chest: the bone her collar bones hang on)
        self.seed = None
        if A.seed:
            with open(A.seed, encoding="utf-8") as fh: self.seed = np.array(json.load(fh)["states"], float)
            assert self.seed.shape == (self.n, 10), "the seed's record is of another clip"
        self.chest = body.parent[pc] if str(body.name[pc]).lower().startswith("clavicle") else pc
        self.envs = [self.env_of(W, W0) for W, W0 in zip(self.poses, self.poses0)]
        self.envs[0]["ease"] = 0.0; _, R0_, G0_ = self.frame_of(self.envs[0], np.zeros(10))
        e0 = float(self.weapon_in(self.envs[0], R0_, G0_)[0][0])          # (how far the first key's own weapon is in her margin, cm)
        for t, e in zip(self.keys, self.envs):
            u = min(1.0, float(t) / A.ease_in) if A.ease_in else 1.0
            e["ease"] = 0.0 if A.free_first else e0 * (1 - u * u * (3 - 2 * u))
        self.berth = min(A1.BERTH, min(e["head_gap"] for e in self.envs))
        self.low = min(e["low"] for e in self.envs)
        print(f"  the left hand lies {-self.xl * 100:.1f} cm toward the butt of the right; the weapon's head never nearer her head than "
              f"{min(e['head_gap'] for e in self.envs):.0f} cm in the clip, its lowest {self.low * 100:.0f} cm over the ground", flush=True)

    def other_weapons(self):
        """the other weapons that attack with this clip, one of each shape"""
        out, seen = [], set()
        for w in json.load(open(os.path.join(self.A.export, self.A.hero, "weapons.json"), encoding="utf-8"))["weapons"]:
            if not w.get("mesh") or w.get("bone") != "hand_r" or not any(str(p).rsplit("/", 1)[-1].split(".")[0] == self.A.clip for p in w.get("attacks", [])): continue
            shape = (w["mesh"], json.dumps(w["grip"], sort_keys=True))
            if w["name"] == self.A.weapon or shape in seen or (self.A.as_clip and w["name"] not in self.A.also): continue
            seen.add(shape)
            a = Arm(self.body, "r"); a.hold(self.A.export, self.A.hero, w["name"])
            if len(a.wx) == len(self.arm["r"].wx) and np.allclose(a.wx, self.arm["r"].wx, atol=1e-3): continue      # (the same weapon of another tier)
            if any(len(a.wx) == len(o.wx) and np.allclose(a.wx, o.wx, atol=1e-3) for _, o, _ in out): continue
            xs = a.wx @ self.uh
            out.append((w["name"], a, (np.abs(xs) > A1.FIST_CM / 100) & (np.abs(xs - self.xl) > A1.FIST_CM / 100)))
        return out

    # ---- a key's surroundings: her shoulders, her sides, her torso's field, her head, the clip's weapon
    def env_of(self, W, W0=None, field=True):
        """W: her pose the arms are solved on; W0: the clip's own pose (its weapon: the state's zero and what the head is kept by)"""
        b = self.body; ar, al = self.arm["r"], self.arm["l"]
        if W0 is None: W0 = W
        Sr, Sl = W[ar.ua][:3, 3].copy(), W[al.ua][:3, 3].copy()
        r = Sr - Sl; r[1] = 0; r = unit(r)
        Rr = M._rot3(W0[ar.hd]); pr = W0[ar.hd][:3, 3]
        carried = (Sr + Sl) / 2 - (W0[ar.ua][:3, 3] + W0[al.ua][:3, 3]) / 2          # (her shoulders' shift by the lean: the grip goes with it)
        e = {"S": {"r": Sr, "l": Sl}, "right": r, "front": np.cross(UP, r), "mid": (Sr + Sl) / 2, "W": W,
             "head": ar.head_mid(W), "R0": Rr, "G0": pr + Rr @ self.line + carried, "u0": Rr @ self.uh,
             "H0": pr + Rr @ (self.line + self.uh * self.tipc)}
        e["field"] = Field(b, b.skin(W)) if field else no_field
        e["thighs"] = [(W[b.index[f"thigh_{s}"]][:3, 3], W[b.index[f"calf_{s}"]][:3, 3], rad) for s, rad in self.thigh]
        Pw = pr + self.wx @ Rr.T; hm0 = ar.head_mid(W0)   # (the clip's own weapon by the clip's own head)
        e["head_gap"] = float(np.linalg.norm(Pw[self.top] - hm0, axis=1).min()) * 100 if hm0 is not None and self.top.any() else 999.0
        e["low"] = float((Pw[:, 1] - self.wr).min())
        return e

    # ---- hands from a weapon's pose: Rb (n, 3, 3) the weapon's turn before its roll, Gb (n, 3) its grip's place
    def roll(self, deg):
        """(the turn, the shift) of a roll round the haft's line, in the right hand's frame"""
        R = rotv(self.uh, deg)
        return R, self.line - R @ self.line

    def right_hand(self, Rb, Gb, spin):
        Rs, ts = self.roll(spin)
        pb = Gb - Rb @ self.line
        return pb + np.einsum("nij,nj->ni", Rb, np.broadcast_to(ts, pb.shape)), Rb @ Rs

    def left_hand(self, Rb, Gb, rho):
        Rs, ts = self.roll(rho)
        pb = Gb - Rb @ self.line
        Rl = Rs @ self.Trel[:3, :3]; tl = np.einsum("...ij,j->...i", Rs, self.Trel[:3, 3]) + ts
        return pb + np.einsum("nij,nj->ni", Rb, np.broadcast_to(tl, pb.shape)), Rb @ Rl

    def weapon_in(self, env, Rb, Gb):
        """how far the weapon (and the clip's others kept clear) is inside its margin off her torso and thighs, cm; its points"""
        pb = Gb - Rb @ self.line
        Pw = pb[:, None, :] + np.einsum("nij,pj->npi", Rb, self.wx)
        pen = np.maximum(0.0, env["field"](Pw) * 100 + self.wr * 100 + CLEAR).max(1)
        for A_, B_, rad in env["thighs"]:
            pen = np.maximum(pen, np.maximum(0.0, rad + self.wr * 100 + CLEAR - pt_seg(Pw, A_, B_) * 100).max(1))
        if len(self.ox):                                  # (the clip's other weapons, where they reach past this one)
            Po = pb[:, None, :] + np.einsum("nij,pj->npi", Rb, self.ox)
            pen = np.maximum(pen, np.maximum(0.0, env["field"](Po) * 100 + self.orad * 100 + CLEAR).max(1))
            for A_, B_, rad in env["thighs"]:
                pen = np.maximum(pen, np.maximum(0.0, rad + self.orad * 100 + CLEAR - pt_seg(Po, A_, B_) * 100).max(1))
        return pen, Pw

    def weapon_cost(self, env, Rb, Gb):
        """the weapon's own cost at each pose: in her torso, by her head, under the clip's lowest"""
        pen, Pw = self.weapon_in(env, Rb, Gb)
        c = W_MACE * np.maximum(0.0, pen - env["ease"])
        if env["head"] is not None and self.top.any():
            gap = np.linalg.norm(Pw[:, self.top] - env["head"], axis=-1).min(1) * 100
            c = c + W_BERTH * np.maximum(0.0, self.berth - gap) ** 2
        low = (Pw[..., 1] - self.wr).min(1)
        return c + W_MACE * np.maximum(0.0, min(self.low, 0.05) - low) * 100

    def fidelity(self, env, x, Rb, Gb):
        """the weapon's pose off the clip's: its grip's place, its head's middle (its height dear, across cheap), the hands' rolls"""
        hd = (Gb + (Rb @ self.uh) * self.tipc) - env["H0"]
        dz = (hd @ UP) * 100; dxy = np.linalg.norm(hd - np.outer(hd @ UP, UP), axis=1) * 100
        return W_G * (x[:, 0:3] ** 2).sum(1) + W_HEADZ * dz ** 2 + W_HEADXY * dxy ** 2 + W_SPIN * x[:, 6] ** 2 + W_RHO * x[:, 7] ** 2

    def haft_ends(self, Rb, Gb):
        ub = Rb @ self.uh
        return Gb + ub * self.butt, Gb + ub * min(self.tip, 0.7)

    # ---- states: x = (dG 3 (her right, up, her front, cm), tilt 3 (a rotation vector, degrees, world), spin, rho, psi r, psi l)
    def frame_of(self, env, x):
        x = np.atleast_2d(np.asarray(x, float))
        Rb = rvec(x[:, 3:6]) @ env["R0"]
        Gb = env["G0"] + (x[:, 0:1] * env["right"] + x[:, 1:2] * UP + x[:, 2:3] * env["front"]) / 100
        return x, Rb, Gb

    def states(self, k, x):
        """the states x (n, 10) of key k in full: their own costs and what the links between keys need"""
        env = self.envs[k]
        x, Rb, Gb = self.frame_of(env, x)
        hA, hB = self.haft_ends(Rb, Gb)
        Pr, Hr = self.right_hand(Rb, Gb, x[:, 6]); Pl, Hl = self.left_hand(Rb, Gb, x[:, 7])
        dr = arm_eval(self.sd["r"], env, Pr, Hr, x[:, 8:9], hA, hB, detail=True)
        dl = arm_eval(self.sd["l"], env, Pl, Hl, x[:, 9:10], hA, hB, detail=True)
        pp = pair_pen(env, self.sd["r"], self.sd["l"], dr["E"][:, 0], Pr, dr["fist"], dl["E"][:, 0], Pl, dl["fist"])
        wc = self.weapon_cost(env, Rb, Gb)
        fid = self.fidelity(env, x, Rb, Gb)
        c = dr["cost"][:, 0] + dl["cost"][:, 0] + W_ARMS * pp + wc + fid
        return {"x": x, "c": c, "Er": dr["E"][:, 0], "El": dl["E"][:, 0], "wr_r": dr["wr"][:, 0], "wr_l": dl["wr"][:, 0],
                "udr": dr["ud"][:, 0], "hwr": dr["hw"][:, 0], "udl": dl["ud"][:, 0], "hwl": dl["hw"][:, 0], "Q": rvec(x[:, 3:6]),
                "pair": pp, "weapon": wc, "fid": fid, "r": dr, "l": dl, "Pr": Pr, "Hr": Hr, "Pl": Pl, "Hl": Hl, "Rb": Rb, "Gb": Gb}

    def link(self, p, q):
        """the cost between each state of one key (n0) and each of the next (n1)"""
        dG = W_DG * ((p["x"][:, None, 0:3] - q["x"][None, :, 0:3]) ** 2).sum(2)
        tr = np.einsum("aij,bij->ab", p["Q"], q["Q"])
        dT = W_DTILT * np.degrees(np.arccos(np.clip((tr - 1) / 2, -1, 1))) ** 2
        dS = W_DSPIN * ((p["x"][:, None, 6] - q["x"][None, :, 6]) ** 2 + (p["x"][:, None, 7] - q["x"][None, :, 7]) ** 2)
        c = dG + dT + dS
        for s in "rl":
            c = c + W_MOVE * (np.linalg.norm(p["E" + s][:, None, :] - q["E" + s][None, :, :], axis=2) * 100) ** 2
            c = c + W_ROLL * roll_between(p["ud" + s], p["hw" + s], q["ud" + s], q["hw" + s]) ** 2
            c = c + W_TURN * (((p["wr_" + s][:, None, :] - q["wr_" + s][None, :, :]) / TURN_NORM) ** 2).sum(2)
        return c

    def own_state(self, k):
        """key k's pose as the clip has it, as a state (no cost of its own)"""
        env = self.envs[k]; W = env["W"]; out = {"x": np.zeros((1, 10)), "c": np.zeros(1), "Q": np.eye(3)[None]}
        for s in "rl":
            a = self.arm[s]
            ud, hw = a.upper(W)
            out["E" + s] = W[a.la][:3, 3][None].copy(); out["ud" + s] = ud[None]; out["hw" + s] = hw[None]
            out["wr_" + s] = np.array(M.wrist_parts(self.body, W, s)[:3])[None]
        return out

    # ---- a key's candidates: every weapon pose of the grids with its best arms
    def climb(self, k, top, ct, steps, its):
        """states walked down their own cost at key k: each by the best single step of its ten, while any gains"""
        ar = np.arange(len(top))
        for dcm, ddeg in steps:
            D = np.zeros((20, 10))
            for i in range(10): D[2 * i, i] = dcm if i < 3 else ddeg; D[2 * i + 1, i] = -D[2 * i, i]
            for _ in range(its):
                tr = np.clip(top[:, None, :] + D[None], X_LO, X_HI).reshape(-1, 10)
                cc = self.states(k, tr)["c"].reshape(len(top), 20); j = cc.argmin(1); better = cc[ar, j] < ct - 1e-9
                if not better.any(): break
                top[better] = tr.reshape(len(top), 20, 10)[better, j[better]]; ct[better] = cc[better, j[better]]
        return top, ct

    def carry(self, ka, X, kb, n=N_CARRY):
        """key ka's best states as states of key kb: the weapon (and the hands on it) rigid to her chest, each with every pair of
        the elbows' scanned swings. A pose her arms hold well goes on with her body, whatever the clip's weapon does between"""
        ea, eb = self.envs[ka], self.envs[kb]
        X = np.atleast_2d(np.asarray(X, float))
        if len(X) > n: X = X[np.argsort(self.states(ka, X)["c"])[:n]]
        _, Rb, Gb = self.frame_of(ea, X)
        D = eb["W"][self.chest] @ np.linalg.inv(ea["W"][self.chest])
        R2 = D[:3, :3] @ Rb; d = (Gb @ D[:3, :3].T + D[:3, 3] - eb["G0"]) * 100
        base = np.c_[d @ eb["right"], d @ UP, d @ eb["front"], np.array([rvec_of(r @ eb["R0"].T) for r in R2]), X[:, 6:8]]
        pr, pl = np.meshgrid(PSI, PSI, indexing="ij")
        return np.clip(np.c_[np.repeat(base, pr.size, 0), np.tile(pr.ravel(), len(base)), np.tile(pl.ravel(), len(base))], X_LO, X_HI)

    def scatter(self, k, seeds=None, n=N_RAND, keep=N_TOP):
        """the best of n states scattered over the whole reach (and of the seeds: a neighbouring key's states), refined"""
        rng = np.random.default_rng(7919 * k + n)
        X = np.zeros((0, 10))
        if n:
            tv = rng.normal(size=(n, 3)); tv = tv / np.linalg.norm(tv, axis=1, keepdims=True) * rng.uniform(0, TILT_MAX, n)[:, None]
            X = np.c_[rng.uniform(X_LO[0], X_HI[0], n), rng.uniform(X_LO[1], X_HI[1], n), rng.uniform(X_LO[2], X_HI[2], n), tv,
                      rng.uniform(X_LO[6], X_HI[6], n), rng.uniform(X_LO[7], X_HI[7], n), rng.uniform(-180, 180, (n, 2))]
        if seeds is not None and len(seeds): X = np.r_[np.asarray(seeds, float), X]
        c = np.concatenate([self.states(k, X[o:o + 5000])["c"] for o in range(0, len(X), 5000)])
        o = np.argsort(c)[:keep]
        top, ct = self.climb(k, X[o].copy(), c[o].copy(), STEPS[:2], RAND_ITS)
        return top[ct < BIG / 2]

    def still(self, k):
        """key k's clip pose is key k-1's (her shoulders and the weapon within 2 mm and 0.2 degrees)"""
        a, b = self.envs[k - 1], self.envs[k]
        return (k > 1 and max(np.linalg.norm(a["S"][s] - b["S"][s]) for s in "rl") < 0.002 and np.linalg.norm(a["G0"] - b["G0"]) < 0.002
                and A1.turn_of(a["R0"].T @ b["R0"]) < 0.2)

    def candidates(self, k, prev=None):
        env = self.envs[k]; t0 = time.time()
        if prev is not None and self.still(k):
            st = self.states(k, prev)
            print(f"  key {k:2d} t={self.keys[k]:.3f}: the clip's pose is the key before's: its {len(prev)} states; the best alone {st['c'].min():7.1f}",
                  flush=True)
            return st
        u0 = env["u0"]
        a1 = unit(np.cross(u0, UP if abs(u0 @ UP) < 0.9 else FRONT)); a2 = np.cross(u0, a1)
        tv = [np.zeros(3)] + [(math.cos(z) * a1 + math.sin(z) * a2) * dg for dg in TILT for z in np.arange(TILT_AZ) * 2 * math.pi / TILT_AZ]
        dg = np.array([(a, b, c) for a in DG_R for b in DG_U for c in DG_F], float)
        X = np.zeros((len(dg) * len(tv), 10)); X[:, 0:3] = np.repeat(dg, len(tv), 0); X[:, 3:6] = np.tile(np.array(tv), (len(dg), 1))
        L = len(X)
        _, Rb, Gb = self.frame_of(env, X)
        hA, hB = self.haft_ends(Rb, Gb)
        wc = self.weapon_cost(env, Rb, Gb)
        fid = self.fidelity(env, X, Rb, Gb)
        m = len(PSI)
        def best(side, turns, w_turn):
            """each weapon pose's best turn of this hand for each swing: (the cost (L, m), the turn, the elbow, the wrist's place, the fist)"""
            C = np.full((L, m), np.inf); T = np.zeros((L, m)); E = np.zeros((L, m, 3)); Pb = np.zeros((L, m, 3)); Fb = np.zeros((L, m, 3))
            for tn in turns:
                for o in range(0, L, 4096):
                    sl = slice(o, o + 4096)
                    P, H = (self.right_hand if side == "r" else self.left_hand)(Rb[sl], Gb[sl], tn)
                    c, e, fi = arm_eval(self.sd[side], env, P, H, PSI, hA[sl], hB[sl])
                    c = c + w_turn * tn ** 2
                    up = c < C[sl]
                    C[sl] = np.where(up, c, C[sl]); T[sl] = np.where(up, tn, T[sl]); E[sl] = np.where(up[..., None], e, E[sl])
                    Pb[sl] = np.where(up[..., None], P[:, None, :], Pb[sl]); Fb[sl] = np.where(up[..., None], fi[:, None, :], Fb[sl])
            return C, T, E, Pb, Fb
        Cr, Tr, Er, Pr, Fr = best("r", SPIN, W_SPIN)
        Cl, Tl, El, Pl, Fl = best("l", RHO, W_RHO)
        # (each weapon pose's pairs of swings: the six best of each arm, against each other)
        top = 6
        jr = np.argsort(Cr, 1)[:, :top]; jl = np.argsort(Cl, 1)[:, :top]
        ar_ = np.arange(L)[:, None]
        pp = pair_pen(env, self.sd["r"], self.sd["l"], Er[ar_, jr][:, :, None, :], Pr[ar_, jr][:, :, None, :], Fr[ar_, jr][:, :, None, :],
                      El[ar_, jl][:, None, :, :], Pl[ar_, jl][:, None, :, :], Fl[ar_, jl][:, None, :, :])
        tot = Cr[ar_, jr][:, :, None] + Cl[ar_, jl][:, None, :] + W_ARMS * pp + (wc + fid)[:, None, None]
        flat = tot.reshape(L, -1); pick = flat.argmin(1); ir, il = pick // top, pick % top
        cst = flat[np.arange(L), pick]
        per = cst.reshape(len(dg), len(tv))
        order = np.unique(np.r_[np.argsort(cst)[:KEEP], np.arange(len(dg)) * len(tv) + per.argmin(1)])
        order = order[np.argsort(cst[order])]
        order = order[cst[order] < BIG / 2]
        x = X[order].copy()
        x[:, 6] = Tr[order, jr[order, ir[order]]]; x[:, 7] = Tl[order, jl[order, il[order]]]
        x[:, 8] = PSI[jr[order, ir[order]]]; x[:, 9] = PSI[jl[order, il[order]]]
        grid_best = float(self.states(k, x)["c"].min())
        x = np.r_[x, self.scatter(k, self.carry(k - 1, prev, k) if prev is not None else None)]
        if self.seed is not None:                         # (round another weapon's solve of this clip: a family the scatter alone may miss)
            j = np.random.default_rng(104729 + k).normal(size=(3000, 10)) * np.array([8, 8, 8, 25, 25, 25, 20, 30, 30, 30])
            x = np.r_[x, self.scatter(k, np.clip(self.seed[k] + j, X_LO, X_HI), n=0, keep=N_TOP)]
        st = self.states(k, x)
        print(f"  key {k:2d} t={self.keys[k]:.3f}: {L} weapon poses, {len(order)} kept (the grids' best {grid_best:7.1f}), {len(x) - len(order)} "
              f"scattered; the best alone {st['c'].min():7.1f} "
              f"(moved {np.round(st['x'][st['c'].argmin(), :3], 0)} cm, tilted {np.linalg.norm(st['x'][st['c'].argmin(), 3:6]):.0f}, "
              f"spin {st['x'][st['c'].argmin(), 6]:.0f}, rho {st['x'][st['c'].argmin(), 7]:.0f}); the clip's weapon with its best arms "
              f"{cst[int(np.where((X[:, :6] == 0).all(1))[0][0])]:7.1f}  ({time.time() - t0:.0f} s)", flush=True)
        return st

    # ---- the clip's own arms through this file's solve: how near it comes (the check)
    def check(self):
        worst = {"U": 0.0, "F": 0.0, "wrist": 0.0, "elbow_cm": 0.0, "hand_cm": 0.0}
        envs = self.envs if not self.lean else [self.env_of(W, field=False) for W in self.poses0]      # (the clip's own, unleaned)
        for k in range(self.n):
            env = envs[k]; W = env["W"]
            for s in "rl":
                a, sd = self.arm[s], self.sd[s]
                S, E, P = (W[i][:3, 3] for i in (a.ua, a.la, a.hd)); H = M._rot3(W[a.hd])
                # (the clip's own swing in arm_eval's frame)
                ax = unit(P - S)
                if np.linalg.norm((E - S) - ax * ((E - S) @ ax)) < 0.03: continue     # (an arm near straight: the clip turns it as it likes)
                d = arm_eval(sd, env, P[None], H[None], psi_toward(sd, env, P[None], E[None])[:, None], detail=True)
                worst["U"] = max(worst["U"], A1.turn_of(d["U"][0, 0].T @ M._rot3(W[a.ua])))
                worst["F"] = max(worst["F"], A1.turn_of(d["F"][0, 0].T @ M._rot3(W[a.la])))
                worst["wrist"] = max(worst["wrist"], float(np.abs(d["wr"][0, 0] - np.array(M.wrist_parts(self.body, W, s)[:3])).max()))
                worst["elbow_cm"] = max(worst["elbow_cm"], float(np.linalg.norm(d["E"][0, 0] - E)) * 100)
            # (the hands from the weapon's own pose: the right exactly, the left by the first key's lie on the haft)
            _, Rb, Gb = self.frame_of(env, np.zeros(10))
            Pr, Hr = self.right_hand(Rb, Gb, np.zeros(1)); Pl, Hl = self.left_hand(Rb, Gb, np.zeros(1))
            worst["hand_cm"] = max(worst["hand_cm"], float(np.linalg.norm(Pr[0] - W[self.arm["r"].hd][:3, 3])) * 100)
            if k == 0: worst["hand_cm"] = max(worst["hand_cm"], float(np.linalg.norm(Pl[0] - W[self.arm["l"].hd][:3, 3])) * 100)
        print("  the clip's own arms through this solve, at most:", {k: round(v, 3) for k, v in worst.items()},
              "(degrees: the upper arm's and forearm's turn, the wrist's three; cm: the elbow, the hands)")
        return worst


# ---------------------------------------------------------------- the written clip
def skin_sets(body):
    """her skin by part: each arm's forearm, hand, upper arm (past its first 30 %) and all of it; and the rest of her"""
    low = np.array([str(n).lower() for n in body.dom]); R = body.world_rest; out = {}
    pre = lambda *ps: np.array([n.startswith(ps) for n in low])
    for s in "rl":
        end = np.array([n.endswith("_" + s) for n in low])
        A0, A1_ = R[body.index[f"upperarm_{s}"]][:3, 3], R[body.index[f"lowerarm_{s}"]][:3, 3]
        f = (body.rest_skin - A0) @ unit(A1_ - A0) / np.linalg.norm(A1_ - A0)
        out[s] = {"fore": end & pre("lowerarm"), "hand": end & pre("hand", "thumb", "index", "middle", "ring", "pinky"),
                  "upper": end & pre("upperarm") & (f > 0.3), "all": end & pre(*A1.OWN)}
    out["body"] = ~(out["r"]["all"] | out["l"]["all"])
    return out


def near(Pa, Pb, ra=None):
    """the least distance (m) from points Pa (less their radii ra) to points Pb"""
    best = np.inf
    for o in range(0, len(Pa), 256):
        d = np.sqrt(((Pa[o:o + 256, None, :] - Pb[None, :, :]) ** 2).sum(2)).min(1)
        if ra is not None: d = d - ra[o:o + 256]
        best = min(best, float(d.min()))
    return best


def pose_report(sv, W, X=None):
    """the measures of one pose (cm, degrees): each elbow round its line and inward of it, each wrist, the arms' centre lines and skins
    apart, the left palm off the haft, the arms in her torso, the weapon from her body and from her arms"""
    b = sv.body; ar, al = sv.arm["r"], sv.arm["l"]; ss = sv.sets
    X = b.skin(W) if X is None else X
    out = {}
    for s in "rl":
        phi, _, pl, bow = sv.arm[s].lie(W); w3 = M.wrist_parts(b, W, s)
        out[s] = {"phi": phi, "bow": bow, "pole": pl, "wrist": list(w3[:3]), "past": w3[3]}
    Sr, Er, Pr = (W[i][:3, 3] for i in (ar.ua, ar.la, ar.hd)); Sl, El, Pl = (W[i][:3, 3] for i in (al.ua, al.la, al.hd))
    out["lines"] = float(min(seg_dist(Er, Pr, El, Pl), seg_dist(Er, Pr, Sl, El), seg_dist(Sr, Er, El, Pl))) * 100
    out["skins"] = min(near(X[ss["r"]["fore"]], X[ss["l"]["fore"] | ss["l"]["hand"] | ss["l"]["upper"]]),
                       near(X[ss["l"]["fore"]], X[ss["r"]["hand"] | ss["r"]["upper"]])) * 100
    out["palm"] = ar.other_palm(W)
    out["along"] = float(((np.linalg.inv(W[ar.hd]) @ W[al.hd])[:3, 3] - sv.line) @ sv.uh) * 100
    m = M.pose_measure(b, W, X=X, pin=sv.pin)
    out["arms_in"] = float(max(m["arms_in"].values()))
    Pw = W[ar.hd][:3, 3] + sv.wx @ M._rot3(W[ar.hd]).T
    out["weapon_body"] = near(Pw, X[ss["body"]], sv.wr) * 100
    out["weapon_arms"] = near(Pw, X[ss["r"]["fore"] | ss["r"]["upper"] | ss["l"]["fore"] | ss["l"]["upper"]], sv.wr) * 100
    hm = ar.head_mid(W)
    out["weapon_head"] = float(np.linalg.norm(Pw[sv.top] - hm, axis=1).min()) * 100 if hm is not None and sv.top.any() else 999.0
    return out


def build(sv, x):
    """the written keys (SUB a key): (their times, the eight channels' turns, the poses under the clip's own keys)"""
    n, body, keys = sv.n, sv.body, sv.keys
    ks = ([] if sv.A.free_first else [sv.own_state(0)]) + [sv.states(k, x[k]) for k in range(0 if sv.A.free_first else 1, n)]
    Ek = {s: np.array([ks[k]["E" + s][0] for k in range(n)]) for s in "rl"}
    names = [nm for s in "rl" for nm in [f"{b}_{s}" for b in ("upperarm", "lowerarm", "hand")] + [body.name[i] for i in sv.arm[s].tws]] + list(sv.lean_names)
    tt, qs, at_keys = [], {nm: [] for nm in names}, []
    for k in range(n):
        for j in range(SUB if k < n - 1 else 1):
            u = j / SUB; t = float(keys[k] + (keys[k + 1] - keys[k]) * u) if j else float(keys[k])
            W = sv.poses[k] if j == 0 else body.world(sv.clip.local(t))
            W2 = dict(W)
            if k or j or sv.A.free_first:
                xt = x[k] if j == 0 else hermite(x, k, u)
                env = sv.envs[k] if j == 0 else sv.env_of(W, body.world(sv.clip0.local(t)) if sv.lean else None, field=False)
                _, Rb, Gb = sv.frame_of(env, xt)
                for s in "rl":
                    a, sd = sv.arm[s], sv.sd[s]
                    P, H = (sv.right_hand(Rb, Gb, xt[6:7]) if s == "r" else sv.left_hand(Rb, Gb, xt[7:8]))
                    psi = np.array([xt[8 if s == "r" else 9]]) if j == 0 else psi_toward(sd, env, P, hermite(Ek[s], k, u)[None])
                    d = arm_eval(sd, env, P, H, psi[:, None], detail=True)
                    S = env["S"][s]
                    for bone, Rn, pn, skip in ((a.ua, d["U"][0, 0], S, (a.la,)), (a.la, d["F"][0, 0], d["E"][0, 0], (a.hd,)),
                                               (a.hd, H[0], d["E"][0, 0] + d["F"][0, 0] @ (sd.Bf[:, 0] * sd.Lf), ())):
                        Mn = np.eye(4); Mn[:3, :3] = Rn; Mn[:3, 3] = pn
                        a.under(W2, W, bone, Mn @ np.linalg.inv(W[bone]), skip=skip)
                    # (the forearm's twist bones at their shares of the wrist's twist; the first key's own turn off it eased away)
                    a.set_twist(W2, float(d["wr"][0, 0, 2]), sv.tw_res[s][0] * (1 - u) if k == 0 and not sv.A.free_first else 0.0)
            for nm in names:
                i = body.index[nm]
                qs[nm].append(m2q(M._rot3(np.linalg.inv(W2[body.parent[i]]) @ W2[i])))
            tt.append(t)
            if j == 0: at_keys.append(W2)
    for arr in qs.values():                                   # (each key on its neighbour's side of the sphere)
        for i in range(1, len(arr)):
            if arr[i] @ arr[i - 1] < 0: arr[i] = -arr[i]
    return tt, qs, at_keys


def write(sv, tt, qs, dst):
    J, B = sv.J, sv.B
    an = J["animations"][0]; B2 = bytearray(B)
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
    for nm, arr in qs.items():
        c = sv.chan.get((nm, "rotation"))
        if c is None and nm in sv.lean_names:             # (a leaned bone the clip never turned: its channel is new)
            node = next(i for i, nd in enumerate(J["nodes"]) if nd.get("name") == nm)
            c = {"sampler": -1, "target": {"node": node, "path": "rotation"}}; an["channels"].append(c)
        if c is None: continue
        an["samplers"].append({"input": ti, "output": add(arr, "VEC4"), "interpolation": "LINEAR"})
        c["sampler"] = len(an["samplers"]) - 1
    J["buffers"][0]["byteLength"] = len(B2)
    js = json.dumps(J, separators=(",", ":")).encode("utf-8"); js += b" " * ((4 - len(js) % 4) % 4)
    while len(B2) % 4: B2.append(0)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "wb") as fh:
        fh.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(B2)) + struct.pack("<II", len(js), 0x4E4F534A) + js
                 + struct.pack("<II", len(B2), 0x004E4942) + bytes(B2))


def measure(sv, new):
    """the clip before and after as the page plays them, 120 times a second"""
    b = sv.body; ar, al = sv.arm["r"], sv.arm["l"]
    mine = set()
    def gather(i):
        mine.add(i)
        for c in ar.kids.get(i, []): gather(c)
    gather(ar.ua); gather(al.ua)
    for nm in sv.lean_names[:1]: gather(b.index[nm])      # (a leaned torso carries all over it)
    keep = [i for i in b.name if i not in mine]
    hb = b.index.get("head")
    ts = np.arange(0.0, float(sv.keys[-1]) + 1e-6, 1 / 120)
    rows = {"before": [], "after": []}; ch = {"head_end_cm": [0.0, 0.0], "haft_lean_deg": [0.0, 0.0], "grip_cm": [0.0, 0.0], "others_moved_cm": 0.0}
    if sv.lean: ch["torso_lean_deg"] = [0.0, 0.0]; ch["her_head_moved_cm"] = [0.0, 0.0]; ch["shoulders_moved_cm"] = [0.0, 0.0]
    tips = {"before": [], "after": []}
    tip = np.r_[sv.line + sv.uh * sv.tip, 1.0]; grip = np.r_[sv.line, 1.0]
    for t in ts:
        W0, W1 = b.world(sv.clip0.local(float(t))), b.world(new.local(float(t)))
        rows["before"].append(pose_report(sv, W0)); rows["after"].append(pose_report(sv, W1))
        if sv.lean:
            i3 = b.index[sv.lean_names[2]] if len(sv.lean_names) > 2 else b.index[sv.lean_names[0]]
            for nm, v in (("torso_lean_deg", A1.turn_of(M._rot3(W0[i3]).T @ M._rot3(W1[i3]))),
                          ("her_head_moved_cm", float(np.linalg.norm(W0[hb][:3, 3] - W1[hb][:3, 3])) * 100 if hb is not None else 0.0),
                          ("shoulders_moved_cm", float(np.linalg.norm((W0[ar.ua][:3, 3] + W0[al.ua][:3, 3]) / 2
                                                                      - (W1[ar.ua][:3, 3] + W1[al.ua][:3, 3]) / 2)) * 100)):
                if v > ch[nm][0]: ch[nm] = [round(float(v), 2), round(float(t), 3)]
        tips["before"].append((W0[ar.hd] @ tip)[:3]); tips["after"].append((W1[ar.hd] @ tip)[:3])
        for nm, v in (("head_end_cm", float(np.linalg.norm((W0[ar.hd] @ tip - W1[ar.hd] @ tip)[:3])) * 100),
                      ("haft_lean_deg", angle(M._rot3(W0[ar.hd]) @ sv.uh, M._rot3(W1[ar.hd]) @ sv.uh)),
                      ("grip_cm", float(np.linalg.norm((W0[ar.hd] @ grip - W1[ar.hd] @ grip)[:3])) * 100)):
            if v > ch[nm][0]: ch[nm] = [round(v, 2), round(float(t), 3)]
        ch["others_moved_cm"] = max(ch["others_moved_cm"], max(float(np.linalg.norm(W0[i][:3, 3] - W1[i][:3, 3])) for i in keep) * 100)
    out = {}
    for nm, R in rows.items():
        o = {}
        for s in "rl":
            phi = np.array([r[s]["phi"] for r in R]); bow = np.array([r[s]["bow"] for r in R]); w = np.array([r[s]["wrist"] for r in R])
            past = np.array([r[s]["past"] for r in R])
            o[s] = {"elbow_most_inward_deg": [round(float(phi.min()), 1), round(float(ts[phi.argmin()]), 3)],
                    "elbow_inward_of_line_cm": [round(float(bow.max()), 2), round(float(ts[bow.argmax()]), 3)],
                    "seconds_elbow_inward": round(float((bow > 0.5).sum()) / 120, 3),
                    "wrist_flexion": [round(float(w[:, 0].min()), 1), round(float(w[:, 0].max()), 1)],
                    "wrist_deviation": [round(float(w[:, 1].min()), 1), round(float(w[:, 1].max()), 1)],
                    "wrist_twist": [round(float(w[:, 2].min()), 1), round(float(w[:, 2].max()), 1)],
                    "wrist_past_range_deg": [round(float(past.max()), 2), round(float(ts[past.argmax()]), 3)],
                    "wrist_fastest_turn_deg_in_1_24s": [round(float(np.abs(w[5:, i] - w[:-5, i]).max()), 1) for i in range(3)]}
        for key, fn in (("lines", np.argmin), ("skins", np.argmin), ("arms_in", np.argmax), ("weapon_body", np.argmin), ("weapon_arms", np.argmin),
                        ("weapon_head", np.argmin)):
            v = np.array([r[key] for r in R]); i = int(fn(v)); o[key + "_cm"] = [round(float(v[i]), 2), round(float(ts[i]), 3)]
        pv = np.array([r["palm"] for r in R]); av = np.array([r["along"] for r in R])
        o["left_palm_off_haft_cm"] = [round(float(pv.min()), 2), round(float(pv.max()), 2)]
        o["left_hand_along_haft_cm"] = [round(float(av.min()), 2), round(float(av.max()), 2)]
        o["seconds_arm_lines_under_6cm"] = round(float((np.array([r["lines"] for r in R]) < 6.0).sum()) / 120, 3)
        tp = np.array(tips[nm]); sp = np.linalg.norm(tp[1:] - tp[:-1], axis=1) * 120
        o["weapon_head_fastest_m_s"] = [round(float(sp.max()), 2), round(float(ts[int(sp.argmax())]), 3)]
        o["weapon_head_path_m"] = round(float(np.linalg.norm(tp[1:] - tp[:-1], axis=1).sum()), 3)
        out[nm] = o
    out["change"] = {k: (v if isinstance(v, list) else round(v, 3)) for k, v in ch.items()}
    return out


def crosses(p, q, X, F):
    """how many of the triangles F of the points X the segment p-q goes through (its place from her skin cannot tell a shaft right
    through her from one in her surface)"""
    d = q - p; a = X[F[:, 0]]; e1, e2 = X[F[:, 1]] - a, X[F[:, 2]] - a
    h = np.cross(d, e2); det = dot(e1, h); ok = np.abs(det) > 1e-14; f = 1 / np.where(ok, det, 1.0)
    u = f * dot(p - a, h); g = np.cross(p - a, e1); v = f * (g @ d); t = f * dot(e2, g)
    return int((ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t >= 0) & (t <= 1)).sum())


def others_report(sv, new):
    """each weapon of the clip from her body, before and after, 24 times a second: the least (cm, s), at the end, the seconds in her and the
    seconds its middle line goes through her skin (her torso, hips and legs)"""
    b = sv.body; hd = sv.arm["r"].hd; ts = np.arange(0.0, float(sv.keys[-1]) + 1e-6, 1 / 24); out = {}
    ws = [(sv.A.weapon, sv.wx, sv.wr)] + [(nm, a.wx[f], a.wr[f]) for nm, a, f in sv.others]
    F = b.tF
    for tag, clip in (("before", sv.clip0), ("after", new)):
        P = [(W, b.skin(W)) for W in (b.world(clip.local(float(t))) for t in ts)]
        for nm, wx, wr in ws:
            v = np.array([near(W[hd][:3, 3] + wx @ M._rot3(W[hd]).T, X[sv.sets["body"]], wr) for W, X in P]) * 100
            ax = wx @ sv.uh; ends = np.array([wx[ax.argmin()], wx[ax.argmax()]])
            through = sum(crosses(*(W[hd][:3, 3] + ends @ M._rot3(W[hd]).T), X, F) > 0 for W, X in P)
            out.setdefault(nm, {})[tag] = {"least_cm": [round(float(v.min()), 2), round(float(ts[v.argmin()]), 3)], "end_cm": round(float(v[-1]), 2),
                                           "seconds_in_her": round(float((v < 0).sum()) / 24, 3), "seconds_through_her": round(through / 24, 3)}
    return out


LINKED = ("x", "c", "Q", "Er", "El", "wr_r", "wr_l", "udr", "hwr", "udl", "hwl")


def one_of(st, j): return {k: st[k][j:j + 1] for k in LINKED}


def solve(sv):
    """the keys' states x (n, 10), chosen together"""
    n = sv.n; f = 0 if sv.A.free_first else 1                 # (the first key chosen)
    st = [sv.own_state(0)] if f else [sv.candidates(0)]
    for k in range(1, n): st.append(sv.candidates(k, st[-1]["x"]))
    for k in range(n - 2, f - 1, -1):                             # (a late key's good pose offered to the keys before it)
        nxt = st[k + 1]
        xb = sv.scatter(k, sv.carry(k + 1, nxt["x"][np.argsort(nxt["c"])[:N_CARRY]], k), n=0, keep=N_BACK)
        if len(xb): st[k] = sv.states(k, np.r_[st[k]["x"], xb])
    best = st[0]["c"].copy(); back = [None]
    for k in range(1, n):
        tot = best[:, None] + sv.link(st[k - 1], st[k])
        back.append(tot.argmin(0)); best = tot.min(0) + st[k]["c"]
    j = int(best.argmin()); pick = [j]
    for k in range(n - 1, 0, -1): j = int(back[k][j]); pick.append(j)
    pick = pick[::-1]
    cur = [one_of(st[k], pick[k]) for k in range(n)]
    x = np.array([c["x"][0] for c in cur])
    total = lambda: float(sum(c["c"][0] for c in cur) + sum(sv.link(cur[k - 1], cur[k])[0, 0] for k in range(1, n)))
    print(f"  the shortest path: {total():.1f}", flush=True)
    # ---- refined off the grids: any run of keys moved together by one step of one of their ten, the best runs first
    for dcm, ddeg in STEPS:
        D = np.zeros((20, 10))
        for i in range(10): D[2 * i, i] = dcm if i < 3 else ddeg; D[2 * i + 1, i] = -D[2 * i, i]
        for it in range(80):
            T = [None] * f + [sv.states(k, np.clip(x[k] + D, X_LO, X_HI)) for k in range(f, n)]
            own = np.zeros(n); lk = np.zeros(n + 1)
            for k in range(f, n): own[k] = cur[k]["c"][0]; lk[k] = sv.link(cur[k - 1], cur[k])[0, 0] if k else 0.0
            c = np.zeros((n, 20)); Lin = np.zeros((n, 20)); Lout = np.zeros((n, 20)); Ld = np.zeros((n, 20))
            for k in range(f, n):
                c[k] = T[k]["c"] - own[k]
                if k: Lin[k] = sv.link(cur[k - 1], T[k])[0] - lk[k]
                if k + 1 < n: Lout[k] = sv.link(T[k], cur[k + 1])[:, 0] - lk[k + 1]
                if k > f: Ld[k] = np.einsum("jj->j", sv.link(T[k - 1], T[k])) - lk[k]
            Pc, Pd = np.cumsum(c, 0), np.cumsum(Ld, 0)
            moves = []
            for a in range(f, n):
                g = (Pc[a:] - (Pc[a - 1] if a else 0.0)) + (Pd[a:] - Pd[a]) + Lin[a] + Lout[a:]          # (the runs a..b, each of the twenty moves)
                b, j = np.unravel_index(int(g.argmin()), g.shape)
                if g[b, j] < -1e-6: moves.append((float(g[b, j]), a, a + int(b), int(j)))
            if not moves: break
            moves.sort(); used = np.zeros(n + 2, bool)
            for _, a, b, j in moves:
                if used[max(a - 1, 0):b + 2].any(): continue                                    # (a key between two moved runs is left: their link)
                used[a:b + 1] = True
                for k in range(a, b + 1): cur[k] = one_of(T[k], j); x[k] = T[k]["x"][j]
        print(f"  refined to {dcm} cm, {ddeg} degrees: {total():.1f}", flush=True)
    return x


def table(sv, x):
    for k in range(sv.n):
        if not k and not sv.A.free_first: print(f"  k{k:2d} t={sv.keys[k]:.3f} the clip's own"); continue
        s = sv.states(k, x[k]); r, l = s["r"], s["l"]
        part = lambda d: (f"elbow {d['phi'][0, 0]:5.0f} pole {d['pl'][0, 0]:4.1f} wrist {np.round(d['wr'][0, 0], 0)} [comfort {d['t_comf'][0, 0]:.0f} past "
                          f"{d['t_past'][0, 0]:.0f} way {d['t_way'][0, 0]:.0f} medial {d['t_med'][0, 0]:.0f} bow {d['t_bow'][0, 0]:.0f} cross "
                          f"{W_CROSS * d['cross'][0, 0] ** 2:.0f} in {d['in'][0, 0]:.1f} head {max(0.0, HEAD_R - d['head'][0, 0]):.1f} haft {d['haft_in'][0, 0]:.1f}]")
        print(f"  k{k:2d} t={sv.keys[k]:.3f} cost {s['c'][0]:6.1f} | grip {np.round(x[k, :3], 1)} cm, tilt {np.linalg.norm(x[k, 3:6]):4.1f}, spin {x[k, 6]:5.1f}, "
              f"rho {x[k, 7]:5.1f}, off the clip's {s['fid'][0]:.0f} | R {part(r)} | L {part(l)} | arms {s['pair'][0]:.1f} weapon {s['weapon'][0]:.1f}")


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("export"); ap.add_argument("hero"); ap.add_argument("clip"); ap.add_argument("out")
    ap.add_argument("--weapon", required=True); ap.add_argument("--mesh", default=""); ap.add_argument("--record", default="")
    ap.add_argument("--check", action="store_true"); ap.add_argument("--clear_all", action="store_true"); ap.add_argument("--states", default="")
    ap.add_argument("--lean", type=float, default=0.0); ap.add_argument("--lean_from", type=float, default=0.0)
    ap.add_argument("--lean_to", type=float, default=0.0)
    ap.add_argument("--as", dest="as_clip", default=""); ap.add_argument("--with", dest="also", action="append", default=[])
    ap.add_argument("--w_bow", type=float, default=W_BOW); ap.add_argument("--w_headz", type=float, default=W_HEADZ)
    ap.add_argument("--tilt_max", type=float, default=TILT_MAX); ap.add_argument("--seed", default=""); ap.add_argument("--ease_in", type=float, default=0.0)
    ap.add_argument("--free_first", action="store_true")
    ap.add_argument("--twist", choices=("usual", "clip"), default="usual", help="a forearm twist bone the clip leaves frozen: at the usual share, or as the clip has it")
    A = ap.parse_args(argv)
    if A.also and not A.as_clip: ap.error("--with names the weapons of a clip of their own: --as <new clip file name>")
    if A.as_clip == A.clip: ap.error("--as is a new clip's name")
    globals().update(W_BOW=A.w_bow, W_HEADZ=A.w_headz, TILT_MAX=A.tilt_max)
    X_LO[3:6], X_HI[3:6] = -A.tilt_max, A.tilt_max
    if A.lean and not 0 <= A.lean_from < A.lean_to: ap.error("--lean needs --lean_from and --lean_to, the first before the second")
    for p in (A.states, A.record):                        # (before the solve: a missing folder at the end would lose it)
        if p: os.makedirs(os.path.dirname(os.path.abspath(p)), exist_ok=True)
    sv = Solver(A)
    gone = set(A.also) - {nm for nm, _, _ in sv.others}
    if gone: sys.exit(f"  {sorted(gone)}: no other weapon of its own shape by that name attacks with {A.clip}. Nothing written.")
    print(f"{A.hero} {A.clip}: {sv.n} keys over {sv.keys[-1]:.3f} s, both arms on {A.weapon}"
          + (f"; her torso leaned {sv.lean:.0f} degrees from {A.lean_from:.3f} to {A.lean_to:.3f} s ({', '.join(sv.lean_names)})" if sv.lean else ""))
    sv.check()
    if A.check: return
    made = {"hero": A.hero, "clip": A.clip, "weapon": A.weapon, "cleared": [nm for nm, _, _ in sv.others] if A.clear_all or A.as_clip else [], "w_bow": W_BOW, "w_headz": W_HEADZ,
            "tilt_max": TILT_MAX, "ease_in": A.ease_in, "seed": [os.path.basename(A.seed), os.path.getsize(A.seed)] if A.seed else None, "keys": sv.n,
            "mesh_bytes": os.path.getsize(A.mesh or os.path.join(A.export, A.hero, "mesh.glb")), "clip_bytes": os.path.getsize(sv.src),
            "lean": [sv.lean, A.lean_from, A.lean_to] if sv.lean else None}
    if A.states and os.path.exists(A.states):
        with open(A.states, encoding="utf-8") as fh: got = json.load(fh)
        if not isinstance(got, dict) or got.get("made") != made:
            sys.exit(f"  {A.states} holds the states of another solve ({got.get('made') if isinstance(got, dict) else 'no inputs written'}; this one: "
                     f"{made}). Nothing written: name another file, or delete it.")
        x = np.array(got["states"])
    else:
        x = solve(sv)
        if A.states:
            with open(A.states, "w", encoding="utf-8") as fh: json.dump({"made": made, "states": x.tolist()}, fh)
    table(sv, x)
    tt, qs, at_keys = build(sv, x)
    dst = os.path.join(A.out, A.hero, "clips", (A.as_clip or A.clip) + ".glb")
    write(sv, tt, qs, dst)
    new = M.Clip(sv.body, dst, root_lock=bool(sv.cm.get("root_lock")))
    rep_ = []
    rnd = lambda p: {k: ({a: (round(float(c), 2) if not isinstance(c, list) else [round(float(z), 1) for z in c]) for a, c in v.items()}
                         if isinstance(v, dict) else round(float(v), 2)) for k, v in p.items()}
    for k in range(sv.n):
        b0, b1 = pose_report(sv, sv.poses0[k]), pose_report(sv, at_keys[k])
        rep_.append({"t": round(float(sv.keys[k]), 4), "state": [round(float(v), 2) for v in x[k]], "before": rnd(b0), "after": rnd(b1)})
        print(f"  t={sv.keys[k]:.3f}: R elbow {b0['r']['phi']:5.0f} -> {b1['r']['phi']:5.0f} (in {b0['r']['bow']:.1f} -> {b1['r']['bow']:.1f}) "
              f"L elbow {b0['l']['phi']:5.0f} -> {b1['l']['phi']:5.0f} (in {b0['l']['bow']:.1f} -> {b1['l']['bow']:.1f}) | wrists past "
              f"{b0['r']['past']:.0f}/{b0['l']['past']:.0f} -> {b1['r']['past']:.0f}/{b1['l']['past']:.0f} | arms' lines {b0['lines']:4.1f} -> {b1['lines']:4.1f} "
              f"skins {b0['skins']:4.1f} -> {b1['skins']:4.1f} | in her {b0['arms_in']:.1f} -> {b1['arms_in']:.1f} | weapon from her "
              f"{b0['weapon_body']:5.1f} -> {b1['weapon_body']:5.1f}, from her arms {b0['weapon_arms']:4.1f} -> {b1['weapon_arms']:4.1f} | palm "
              f"{b0['palm']:.1f} -> {b1['palm']:.1f}", flush=True)
    ms = measure(sv, new)
    for nm in ("before", "after"): print(f"  at 120 a second, {nm}:", json.dumps(ms[nm]))
    print("  the weapon's pose against the clip's, at most (value, at s):", ms["change"])
    wo = others_report(sv, new)
    for nm, r in wo.items():
        print(f"  {nm} from her body: {r}")
        if r["after"]["seconds_in_her"] > r["before"]["seconds_in_her"] + 0.05:
            print(f"  WARNING: {nm} is in her body {r['after']['seconds_in_her']:.2f} s with the solved clip ({r['before']['seconds_in_her']:.2f} s before)")
    a0, a1 = M.audit_clip(sv.body, sv.clip0), M.audit_clip(sv.body, new)
    strip = lambda r: {k: v for k, v in r.items() if k not in ("length", "frames")}
    print("  audit before:", strip(a0)); print("  audit after: ", strip(a1))
    print("  wrote", dst)
    if A.as_clip:                                         # (which weapons play it, by their mesh: every tier's)
        p = os.path.join(A.out, A.hero, "weapon_clips.json"); L = []
        if os.path.exists(p):
            with open(p, encoding="utf-8") as fh: L = [e for e in json.load(fh) if e["file"] != A.as_clip]
        with open(os.path.join(A.export, A.hero, "weapons.json"), encoding="utf-8") as fh: ws = json.load(fh)["weapons"]
        L.append({"clip": A.clip, "file": A.as_clip, "meshes": sorted({w["mesh"] for w in ws if w.get("mesh") and w["name"] in [A.weapon] + A.also})})
        with open(p, "w", encoding="utf-8") as fh: json.dump(L, fh, indent=1)
        print("  wrote", p, L[-1])
    if A.record:
        json.dump({"hero": A.hero, "clip": A.clip, "as": A.as_clip or None, "weapon": A.weapon, "with": A.also, "tilt_max": TILT_MAX, "ease_in_s": A.ease_in, "free_first": A.free_first, "twist": A.twist, "clear_all": A.clear_all, "seed": os.path.basename(A.seed), "sub": SUB,
                   "lean": {"degrees": sv.lean, "from_s": A.lean_from, "to_s": A.lean_to, "bones": dict(LEAN_BONES)} if sv.lean else None,
                   "state": "grip moved (her right, up, her front, cm), the haft's tilt (a rotation vector, degrees, world), the right "
                            "hand's roll round the haft, the left hand's, the right elbow's swing, the left's",
                   "weights": {"comfort": W_COMF, "past": W_PAST, "turn": W_TURN, "bow": W_BOW, "way": W_WAY, "medial": W_MEDIAL, "in": W_IN,
                               "head": W_HEAD, "cross": W_CROSS, "arms": W_ARMS, "haft": W_HAFT, "weapon_in": W_MACE, "berth": W_BERTH,
                               "grip": W_G, "head_height": W_HEADZ, "head_across": W_HEADXY, "spin": W_SPIN, "rho": W_RHO, "lock": W_LOCK, "d_grip": W_DG, "d_tilt": W_DTILT, "d_spin": W_DSPIN,
                               "move": W_MOVE, "roll": W_ROLL},
                   "grip_wrists": {s: [round(float(v), 2) for v in sv.sd[s].grip0] for s in "rl"},
                   "states": [[round(float(v), 4) for v in r] for r in x], "keys": rep_, "at_120_a_second": ms, "weapons_from_her_body": wo,
                   "audit_before": a0, "audit_after": a1}, open(A.record, "w", encoding="utf-8"), indent=1)


if __name__ == "__main__": main()
