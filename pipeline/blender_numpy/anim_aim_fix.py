"""A shot's arms solved again, in Blender, for the three.js viewer (the user's of 2026-12-22, the Warrior's W5_Bow and W5_Shoot: "W5 bow
starts with the string inside her arm at 0s, then her arm merges into her body at .17s, then her hand merges into her head at .41s, her
arm travels through her head with the hand sticking out the back at .63s, with the animation ending with the bow string through her
body. the string in all cases should end up bending around her instead of through her body"; "in W5 Shoot, her arm starts bending into
her body at .09s, ending up entirely in her body at .17s").

What was measured in the clips (anim_elbow_fix.py's `lie`): the bow's drawing hand stood 13 to 14 cm from her head's middle and behind
it from 0.62 s, its elbow 9 to 11 cm inward; the bow's string lies 24 cm behind the grip, as far as her elbow, and with the wrist
straight it passes through the forearm; the crossbow's right elbow was 9 to 12 cm inward of its line from 0.17 to 0.63 s (its wrist up
to 14 degrees past its range), the grip held before the middle of her chest.

The torso, the legs, the head and the fingers stay the clip's. Both arms are solved over all the keys together: a state is each hand's
place and turn and each elbow's swing (two-bone IK, anim_two_hand_fix.arm_eval: the wrists' comfort and bounds, the elbows' natural
side, the arms out of her torso, thighs and head), and a shot's own rules on top:
  bow       the arrow's way to the front and the limbs about upright while she aims; the right hand's fingers at the string, drawn to
            the right of her jaw by --draw_at, loosed at the clip's hit time, the hand flown back beside her head (never behind it) and
            let down; the string (straight, or in two to her fingers) and the limbs off her forearm, upper arm, torso and head
  crossbow  the bolt's way to the front and the stock upright while she aims, a small kick after the shot, the left palm under the
            fore-end; the stock off her torso and out of both arms
  blow      (the same day, B29_Thrust: "her elbow bending unnaturally into the body at .51s") a one-handed blow: the right hand's place and
            the haft's way near the clip's own, the hand free to move so the haft stays out of her side while she draws it back
            (anim_elbow_fix.py keeps the hand where it was: its thrust put the haft 4 to 5 cm in her); the left arm the clip's own, and
            the first and the last key
A shot's first and last key are one pose (the crossbow: the clip's own first; the bow: solved, the clip's own string being in her arm),
so the clip loops. The search: the ready and the aiming pose each from states scattered over their reach, the keys between laid from
them, then random moves of a few keys at a time under a bump, both hands together or one, kept when the whole clip's cost (each key's
own, and how the hands, elbows and wrists change from key to key) falls.

The bow's string: what still would touch her is bent round her, and the drawn string goes to her fingers. For every written key the
string is a line of points between the limbs' tips (through her fingers while she holds it) pushed out of her posed skin and pulled
taut again; <out dir>/<Hero>/strings.json keeps them in the bow's own frame for hero_viewer.py, which draws the string through them in
place of the mesh's own straight one.

  blender -b -P anim_aim_fix.py -- <export dir> <Hero> <clip file name> <out dir> --weapon "<name>" --kind bow|crossbow|blow
          [--mesh <her mesh.glb, when skin_elbow_fix.py made another>] [--record <json>] [--states <npz: kept, or read when there>]
          [--moves <n>] [--seed <n>] [--ahead <cm: the aim held this much farther before her: the Warlock's crossbow, 10>]
(numpy only besides anim30_measure, anim_elbow_fix and anim_two_hand_fix: Blender's Python runs it; the game is not touched.)"""
import argparse, json, math, os, struct, sys, time
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M
import anim_elbow_fix as A1
import anim_two_hand_fix as T
from anim_elbow_fix import unit, m2q, hermite, Arm, UP
from anim_two_hand_fix import rvec, rvec_of, arm_eval, pair_pen, seg_dist, pt_seg, dot, nrm

SUB = 4
FRONT = np.array([0.0, 0.0, 1.0])
RIGHT = np.array([-1.0, 0.0, 0.0])
# (the times each kind's phases ease over, seconds)
BOW = {"up": (0.04, 0.26), "down": (0.80, 1.08), "to_string": (0.08, 0.25), "draw": (0.27, 0.52), "loose": 0.583, "back": 0.10}
XBOW = {"up": (0.02, 0.24), "down": (0.60, 0.92), "on": (0.06, 0.22), "off": (0.60, 0.80), "shot": 0.40}
XBOW_AT = (-0.15, 1.18, 0.20)  # (the crossbow's grip while she aims: before her right breast, metres)
BLOW_KEEP = (0.34, 0.46)     # (s: from here on a one-handed blow keeps to the clip's own hand and haft)
BUILT_ON = (np.array([0.0032, 1.3480, 0.0180]), 0.419)     # (the places here are the Warrior's: her shoulders' middle at the first key, her arm's length)
STRING_R = 0.35              # (cm: the string's own radius and a little)
R_FORE, R_UPPER, R_HEAD = 3.9, 4.7, 11.0
W_STR, W_LIMB, W_HOOK, W_AIM = 14.0, 14.0, 1.2, 0.12


def ease(t, a, b):
    u = min(1.0, max(0.0, (t - a) / max(b - a, 1e-6)))
    return u * u * (3 - 2 * u)


def degs(a, b):
    """degrees between unit ways (broadcast)"""
    return np.degrees(np.arccos(np.clip((a * b).sum(-1), -1, 1)))


def turn_deg(A, B):
    return np.degrees(np.arccos(np.clip((np.einsum("...ij,...ij->...", A, B) - 1) / 2, -1, 1)))


def mix(Ra, Rb, u):
    return M.q2m(M.slerp(m2q(Ra), m2q(Rb), u))


class Shot:
    def __init__(self, A):
        self.A = A
        T.W_CROSS = 0.0                                  # (a hand at the string or the fore-end does cross her chest)
        d = os.path.join(A.export, A.hero)
        self.body = body = M.Body(A.mesh or os.path.join(d, "mesh.glb")); ix = body.index
        self.cm = next(c for c in json.load(open(os.path.join(d, "clips.json"), encoding="utf-8"))["clips"] if c.get("file", c["name"]) == A.clip)
        self.src = os.path.join(d, "clips", A.clip + ".glb")
        self.clip = M.Clip(body, self.src, root_lock=bool(self.cm.get("root_lock")))
        self.J, self.B = M.read_glb(self.src)
        an = self.J["animations"][0]
        self.chan = {(self.J["nodes"][c["target"]["node"]].get("name"), c["target"]["path"]): c for c in an["channels"]}
        self.keys = M.acc(self.J, self.B, an["samplers"][self.chan[("upperarm_r", "rotation")]["sampler"]]["input"])[:, 0]
        self.n = len(self.keys)
        self.poses = [body.world(self.clip.local(float(t))) for t in self.keys]
        self.arm = {s: Arm(body, s) for s in "rl"}
        self.sd = {s: T.Side(body, self.arm[s], self.poses[0]) for s in "rl"}
        for s in "rl":                                   # (the forearm's twist bone: the clip's own share where it reads one, else half)
            self.arm[s].twist_or_usual(self.poses)
        self.bow, self.blow = A.kind == "bow", A.kind == "blow"
        self.w, self.o = ("l", "r") if self.bow else ("r", "l")            # (the hand that holds the weapon, the other)
        for s in "rl": self.sd[s].grip0 = np.array([0.0, -5.0, 0.0])
        if not self.bow and not self.blow: self.sd["r"].grip0 = np.array([0.0, -12.0, 0.0])   # (a pistol grip: the hand hangs off the thumb's side)
        self.thigh = []
        for s in "rl":
            sel = np.array([str(nm).lower() == f"thigh_{s}" for nm in body.dom]); R = body.world_rest
            dd = pt_seg(body.rest_skin[sel], R[ix[f"thigh_{s}"]][:3, 3], R[ix[f"calf_{s}"]][:3, 3])
            self.thigh.append((s, float(np.percentile(dd, 85)) * 100))
        self.envs = [self.env_of(W) for W in self.poses]
        # ---- the hands' own ways in their frames (toward the fingers, the thumb, the palm), and the drawing fingers' hook
        self.way = {}
        for s in "rl":
            a = self.arm[s]; C = a.H0.T @ a.F0
            self.way[s] = (C @ a.ax0, C @ a.t0, C @ a.p0)
        self.hooks = []
        for W in self.poses:
            Hi = np.linalg.inv(W[self.arm[self.o].hd])
            self.hooks.append(np.mean([(Hi @ W[ix[f"{f}_{j}_{self.o}"]])[:3, 3] for f in ("index", "middle", "ring") for j in ("02", "03")], 0))
        self.weapon(A.weapon)
        mid = self.envs[0]["mid"]; ln = self.sd["r"].Lu + self.sd["r"].Lf; self.size = ln / BUILT_ON[1]
        if np.linalg.norm(mid - BUILT_ON[0]) < 0.005 and abs(self.size - 1) < 0.01: self.size, self.shift = 1.0, None
        else: self.shift = mid; print(f"  her shoulders {mid.round(3)}, her arms {self.size:.2f} times the Warrior's: a shot's places set to them")

    def place(self, p):
        """a place given on the Warrior's body, on this one's: from her shoulders' middle, by her arms' length"""
        p = np.asarray(p, float)
        return p if self.shift is None else self.shift + (p - BUILT_ON[0]) * self.size

    def xbow_at(self):
        """where her right hand holds a crossbow to shoot (--ahead: cm farther before her, for a fuller body than the Warrior's)"""
        return self.place(XBOW_AT) + np.array([0.0, 0.0, self.A.ahead / 100])

    def env_of(self, W, field=True):
        b = self.body
        Sr, Sl = W[self.arm["r"].ua][:3, 3].copy(), W[self.arm["l"].ua][:3, 3].copy()
        r = Sr - Sl; r[1] = 0; r = unit(r)
        return {"S": {"r": Sr, "l": Sl}, "right": r, "front": np.cross(UP, r), "mid": (Sr + Sl) / 2, "W": W, "head": self.arm["r"].head_mid(W),
                "field": T.Field(b, b.skin(W)) if field else T.no_field,
                "thighs": [(W[b.index[f"thigh_{s}"]][:3, 3], W[b.index[f"calf_{s}"]][:3, 3], rad) for s, rad in self.thigh]}

    # ---- the weapon in the hand that holds it
    def weapon(self, name):
        ws = json.load(open(os.path.join(self.A.export, self.A.hero, "weapons.json"), encoding="utf-8"))["weapons"]
        w = next(x for x in ws if x["name"] == name and x.get("mesh")); self.mesh_name = w["mesh"]
        G = M.trs(M.UE_T(w["grip"]["t"]), M.UE_Q(w["grip"]["q"]), M.UE_S(w["grip"]["s"])); self.G = G
        P = M.weapon_points(os.path.join(self.A.export, "weapons", w["mesh"] + ".glb"))
        hand = lambda Q: (np.c_[np.atleast_2d(Q), np.ones(len(np.atleast_2d(Q)))] @ G.T)[:, :3]
        if self.bow:
            self.string = bow_string(os.path.join(self.A.export, "weapons", w["mesh"] + ".glb"))
            self.fw, self.up = G[:3, 0].copy(), G[:3, 1].copy()             # (the arrow's way +X, the limbs +Y in the mesh)
            xs, lo, hi = self.string["x"], self.string["y0"], self.string["y1"]
            self.tips = hand([[xs, lo, 0], [xs, hi, 0]]); self.rest = hand([[xs, 0.0, 0]])[0]
            Q = P[P[:, 0] > xs + 0.01]
            ax, st = 1, 0.06
        elif self.blow:
            # (the haft's way in the hand: from the fist to the head, the weapon's far end)
            Ph = hand(P); f = self.sd["r"].fist; self.fw = unit(Ph[np.argsort(np.linalg.norm(Ph - f, axis=1))[-40:]].mean(0) - f)
            self.up = unit(np.cross(self.fw, [0.0, 0.0, 1.0] if abs(self.fw[2]) < 0.8 else [1.0, 0.0, 0.0])); Q = P; ax, st = None, 0.05
        else:
            # (the bolt's way and the stock's up are the same in the hand for every crossbow: 855's grips)
            self.fw, self.up = unit(np.array([-0.41, -0.55, -0.73])), unit(np.array([-0.37, -0.63, 0.68]))
            self.up = unit(self.up - self.fw * (self.up @ self.fw))
            Q = P; ax, st = None, 0.05
        Qh = hand(Q); u = self.up if self.bow else self.fw
        h = Qh @ u; pts, rad = [], []
        for x in np.arange(h.min(), h.max(), st):
            s = (h >= x) & (h < x + st)
            if not s.any(): continue
            c = Qh[s].mean(0)
            if not self.bow and not self.blow:           # (the stock alone: the limbs of a crossbow stand out to its sides)
                side = np.cross(self.up, self.fw); s2 = s & (np.abs(Qh @ side - np.median(Qh @ side)) < 0.05)
                if not s2.any(): continue
                c = Qh[s2].mean(0); s = s2
            pts.append(c); rad.append(float(np.percentile(np.linalg.norm(np.cross(Qh[s] - c, u), axis=1), 80)))
        self.wx, self.wr = np.array(pts), np.minimum(np.array(rad), 0.12 if self.blow else 0.035) * 100 + (1.5 if self.blow else 0.0)      # (a blow: ten weapons share the clip)
        far = np.linalg.norm(self.wx - self.sd[self.w].fist, axis=1) > 0.09
        self.far = far
        if not self.bow and not self.blow:
            # (the left palm's place: under the stock, this far ahead of the right fist)
            f = self.sd["r"].fist; ln = (Qh - f) @ self.fw; side = np.cross(self.up, self.fw)
            mid = np.median(Qh @ side)
            self.under = []
            for x in (0.13, 0.16, 0.19):
                s = (np.abs(ln - x) < 0.02) & (np.abs(Qh @ side - mid) < 0.04)
                low = float((Qh[s] @ self.up).min())
                self.under.append(self.fw * (f @ self.fw + x) + self.up * (low - 0.022) + side * mid)
            self.under = np.array(self.under)
        print(f"  {name} ({w['mesh']}): {len(self.wx)} points along it, radius {self.wr.min():.1f} to {self.wr.max():.1f} cm")

    # ---- the design: each key's wishes
    def design(self):
        W0 = self.poses[0]; own = {s: (W0[self.arm[s].hd][:3, 3].copy(), M._rot3(W0[self.arm[s].hd])) for s in "rl"}
        self.own = own; self.wish = []
        D = BOW if self.bow else XBOW
        for k, t in enumerate(self.keys):
            t = float(t); e = self.envs[k]; q = {"t": t}
            if self.blow:
                W = self.poses[k]; q.update(aim=0.0, fw=FRONT, up=UP, on=0.0, other_free=0.0, own=tuple(W[self.arm["r"].hd][:3, 3:4].T) + (M._rot3(W[self.arm["r"].hd]),))
                self.wish.append(q); continue
            q["aim"] = ease(t, *D["up"]) * (1 - ease(t, *D["down"]))
            if self.bow:
                q["fw"] = unit(FRONT + 0.0 * UP); q["up"] = UP
                held = t <= D["loose"] + 1e-3
                q["on"] = ease(t, *D["to_string"]) if held else 0.0
                q["pull"] = ease(t, *D["draw"]) if held else 0.0
                q["nock"] = e["head"] + (np.array(self.A.draw_at) / 100) @ np.array([RIGHT, UP, FRONT])
                q["back"] = 0.0 if held else ease(t, D["loose"], D["loose"] + D["back"]) * (1 - ease(t, 0.78, 1.02))
                q["free"] = own["r"]
                q["other_free"] = (1 - ease(t, 0.0, 0.16)) if t < 0.3 else ease(t, 0.80, 1.06)
            else:
                kick = 5.0 * ease(t, D["shot"], D["shot"] + 0.04) * (1 - ease(t, D["shot"] + 0.05, D["shot"] + 0.17))
                q["fw"] = unit(FRONT * math.cos(math.radians(kick)) + UP * math.sin(math.radians(kick))); q["up"] = UP; q["kick"] = kick
                q["on"] = ease(t, *D["on"]) * (1 - ease(t, *D["off"]))
                q["free"] = own["l"]; q["other_free"] = 1 - q["on"]
            self.wish.append(q)

    # ---- a key's cost for many states
    def cost(self, k, S):
        """S: (Pw, Hw, pw, Po, Ho, po) arrays over n states -> (cost, features for the links)"""
        env, q = self.envs[k], self.wish[k]; Pw, Hw, pw, Po, Ho, po = S; w, o = self.w, self.o
        way0, f0, f1 = A1.WAY, T.WAY_F0, T.WAY_F1
        hp = Pw[:, None, :] + np.einsum("nij,pj->npi", Hw, self.wx[self.far]); rad = self.wr[self.far]
        # (a crossbow at her chest: the grip hangs under the shooting line, so its elbow goes out, near the hand's height)
        if not self.bow and not self.blow: a = q["aim"]; A1.WAY = (0.6 + 0.4 * a, -1.0 + 0.7 * a, 0.8)
        dw = arm_eval(self.sd[w], env, Pw, Hw, pw[:, None], detail=True)
        A1.WAY = way0
        # (the drawing arm's elbow goes along her shoulders' line, out and back, at the shoulder's height; let down it hangs)
        if self.bow: a = max(q["on"], q["pull"], q["back"]); A1.WAY = (0.6 + 0.4 * a, -1.0 + 1.1 * a, 0.8); T.WAY_F0, T.WAY_F1 = f0 * (1 - a), f1 * (1 - a)
        do = arm_eval(self.sd[o], env, Po, Ho, po[:, None], detail=True)
        A1.WAY, T.WAY_F0, T.WAY_F1 = way0, f0, f1
        c = dw["cost"][:, 0] + do["cost"][:, 0]
        r_, l_ = (do, dw) if o == "r" else (dw, do); Pr, Pl = (Po, Pw) if o == "r" else (Pw, Po)
        pen = pair_pen(env, self.sd["r"], self.sd["l"], r_["E"][:, 0], Pr, r_["fist"], l_["E"][:, 0], Pl, l_["fist"])
        c = c + T.W_ARMS * np.maximum(0.0, pen - (6.0 * q["on"] if not self.bow else 0.0))
        fw, up = Hw @ self.fw, Hw @ self.up
        a = q["aim"]
        off = degs(fw, q["fw"]); lean = degs(up, q["up"])
        c = c + W_AIM * a * off ** 2 + 0.05 * a * np.maximum(0.0, lean - (12.0 if self.bow else 3.0)) ** 2
        # ---- the weapon out of her: her torso, thighs, head, both arms (the holding forearm's own hand end aside)
        inn = np.maximum(0.0, env["field"](hp) * 100 + rad + 1.0).max(1)
        for A_, B_, tr in env["thighs"]: inn = np.maximum(inn, np.maximum(0.0, tr + rad + 1.0 - pt_seg(hp, A_, B_) * 100).max(1))
        inn = np.maximum(inn, np.maximum(0.0, R_HEAD + rad + 1.0 - np.linalg.norm(hp - env["head"], axis=-1) * 100).max(1))
        Ew, Eo = dw["E"][:, 0], do["E"][:, 0]; Sw, So = env["S"][w], env["S"][o]
        g = lambda Aa, Bb, R: np.maximum(0.0, R + rad + 0.5 - pt_seg(hp, Aa[:, None, :], Bb[:, None, :]) * 100).max(1)
        inn = inn + g(Ew, Ew + (Pw - Ew) * 0.7, R_FORE) + g(Sw + (Ew - Sw) * 0.2, Ew, R_UPPER) + g(So + (Eo - So) * 0.2, Eo, R_UPPER)
        inn = inn + g(Eo, Eo + (Po - Eo) * 0.7, R_FORE)
        c = c + W_LIMB * inn
        ho = Ho @ self.way[o][0]; th = Ho @ self.way[o][1]; pa = Ho @ self.way[o][2]
        hook = Po + Ho @ self.hooks[k]
        if self.bow:
            ta, tb = Pw + Hw @ self.tips[0], Pw + Hw @ self.tips[1]
            rest = Pw + Hw @ self.rest
            want = rest * (1 - q["pull"]) + q["nock"] * q["pull"]
            # (drawn: the string's middle back along the arrow's own line, at the place by her jaw)
            # (her elbow on the string's own side of the arrow: never over to her left behind her head or neck)
            c = c + max(q["on"], q["back"]) * 0.6 * np.maximum(0.0, 3.0 - ((Eo - Po) @ RIGHT) * 100) ** 2
            line = np.linalg.norm(np.cross(hook - rest, fw), axis=1) * 100
            c = c + q["on"] * (W_HOOK * (np.linalg.norm(hook - want, axis=1) * 100) ** 2 + 0.5 * q["pull"] * np.maximum(0.0, line - 1.0) ** 2)
            c = c + q["on"] * (0.012 * np.maximum(0.0, degs(ho, fw) - 20.0) ** 2 + 0.008 * np.maximum(0.0, degs(th, up) - 25.0) ** 2)
            mid = np.where((q["on"] > 0.97), 1.0, 0.0) * hook + (1 - np.where(q["on"] > 0.97, 1.0, 0.0)) * rest
            sp = np.concatenate([ta[:, None] + (mid - ta)[:, None] * np.linspace(0, 1, 12)[None, :, None],
                                 mid[:, None] + (tb - mid)[:, None] * np.linspace(0, 1, 12)[None, :, None]], 1)
            si = np.maximum(0.0, env["field"](sp) * 100 + STRING_R + 1.5).max(1)
            for A_, B_, tr in env["thighs"]: si = np.maximum(si, np.maximum(0.0, tr + STRING_R + 1.0 - pt_seg(sp, A_, B_) * 100).max(1))
            hd = np.linalg.norm(sp - env["head"], axis=-1) * 100
            si = si + np.maximum(0.0, (R_HEAD - 1.5 * q["pull"]) + STRING_R - hd).max(1)
            for Aa, Bb in ((ta, mid), (mid, tb)):
                si = si + np.maximum(0.0, R_FORE + STRING_R + 0.8 - seg_dist(Aa, Bb, Ew, Pw) * 100)
                si = si + np.maximum(0.0, R_UPPER + STRING_R + 0.8 - seg_dist(Aa, Bb, Sw + (Ew - Sw) * 0.15, Ew) * 100)
                if q["on"] < 0.5:
                    si = si + np.maximum(0.0, R_FORE + 1.0 - seg_dist(Aa, Bb, Eo, hook) * 100) + np.maximum(0.0, R_UPPER + 0.5 - seg_dist(Aa, Bb, So, Eo) * 100)
            c = c + W_STR * si
            # (ready: the bow before her left hip, its limbs up and a little out; aiming: the hand on the arrow's line)
            tgt = self.place([0.19, 1.10, 0.24]) * (1 - a) + (q["nock"] + np.array([0.0, -0.01, 0.45 * self.size])) * a
            c = c + 0.03 * (np.linalg.norm(Pw - tgt, axis=1) * 100) ** 2
            c = c + (1 - a) * (0.004 * degs(up, unit(np.array([0.25, 1.0, 0.25]))) ** 2 + 0.004 * degs(fw, unit(np.array([0.1, -0.15, 1.0]))) ** 2)
            if q["back"] > 0:                            # (loosed: beside her head, out and a little back)
                to = q["nock"] + np.array([-0.06, -0.02, -0.04])
                c = c + 0.10 * q["back"] * (np.linalg.norm(hook - to, axis=1) * 100) ** 2 + 0.004 * q["back"] * degs(ho, unit(np.array([0.1, 0.45, 1.0]))) ** 2
            # (her hand never behind her head: ahead of its middle less 2 cm)
            c = c + 2.0 * np.maximum(0.0, ((env["head"] - hook) @ FRONT) * 100 - 0.0) ** 2 * (hook[:, 1] > env["head"][1] - 0.16)
        elif self.blow:
            Pi, Hi = q["own"]
            # (the blow itself is the clip's own: only while she draws it back may the hand and the haft leave their way)
            kp = 0.12 + 0.88 * max(1 - ease(q["t"], 0.02, 0.12), ease(q["t"], *BLOW_KEEP))
            c = c + kp * (0.25 * (np.linalg.norm(Pw - Pi, axis=1) * 100) ** 2 + 0.05 * degs(fw, Hi @ self.fw) ** 2) + 0.0005 * turn_deg(Hw, Hi) ** 2
        else:
            f = self.sd["l"].fist
            palm = Po + Ho @ f
            pl = Pw[:, None, :] + np.einsum("nij,pj->npi", Hw, self.under)
            dd = np.linalg.norm(palm[:, None, :] - pl, axis=-1).min(1) * 100
            c = c + q["on"] * (W_HOOK * dd ** 2 + 0.010 * np.maximum(0.0, degs(pa, up) - 30.0) ** 2)
            c = c + a * 0.06 * (np.linalg.norm(Pw - self.xbow_at(), axis=1) * 100) ** 2
            Pi, Hi = self.own["r"]
            c = c + (1 - a) * (0.03 * (np.linalg.norm(Pw - Pi, axis=1) * 100) ** 2 + 0.004 * turn_deg(Hw, Hi) ** 2)
        if q["other_free"] > 0:
            Pf, Hf = q["free"]
            c = c + q["other_free"] * (0.03 * (np.linalg.norm(Po - Pf, axis=1) * 100) ** 2 + 0.003 * turn_deg(Ho, Hf) ** 2)
        return c, {"Pw": Pw, "Po": Po, "Hw": Hw, "Ho": Ho, "Ew": Ew, "Eo": Eo, "ww": dw["wr"][:, 0], "wo": do["wr"][:, 0],
                   "tip": Pw + Hw @ (self.up * 0.5 if self.bow else self.fw * 0.5)}

    def reach(self, k, s, P):
        """hands no farther than an arm's length (a move past it would only be thrown away)"""
        S0 = self.envs[k]["S"][s]; d = P - S0; D = np.linalg.norm(d, axis=-1, keepdims=True); m = self.sd[s].Lu + self.sd[s].Lf - 0.001
        return S0 + d * np.minimum(1.0, m / np.maximum(D, 1e-9))

    def links(self, F):
        """how the clip moves: F: per key features over n states (aligned) -> cost (n,)"""
        c = 0.0
        for nm, v1, v2 in (("Pw", 0.010, 0.05), ("Po", 0.008, 0.035), ("Ew", 0.03, 0.06), ("Eo", 0.03, 0.06), ("tip", 0.004, 0.012)):
            X = np.stack([f[nm] for f in F]) * 100
            if self.blow and nm in ("Pw", "tip"):        # (a blow's hand and haft: smooth against the clip's own way, or a fast jab is blunted)
                Pi, Hi = zip(*(self.wish[k]["own"] for k in self.span[:len(X)])); Pi = np.array(Pi).reshape(-1, 3)
                X = X - 100 * (Pi if nm == "Pw" else Pi + np.array([h @ self.fw for h in Hi]) * 0.5)[:, None]
            d1 = X[1:] - X[:-1]; c = c + v1 * (d1 ** 2).sum((0, 2))
            if len(X) > 2:
                d2 = d1[1:] - d1[:-1]
                if self.bow and nm in ("Po", "Eo"):      # (the loose is a snap: its own two keys not held back)
                    mid = np.array([not (0.55 < self.keys[k + 1] < 0.67) for k in self.span[0:len(d2)]], float); d2 = d2 * mid[:, None, None]
                c = c + v2 * (d2 ** 2).sum((0, 2))
        for nm in ("ww", "wo"):
            X = np.stack([f[nm] for f in F]); d1 = X[1:] - X[:-1]
            c = c + 0.012 * (d1 ** 2).sum((0, 2))
        return c

    # ---- the search
    def scatter(self, k, base, n=24000, spread=(0.10, 45.0), rng=None):
        """the best of n states scattered round a base (hands' places and turns), the elbows anywhere, walked down their cost"""
        def many(m, S0, sp, dg, ds):
            sg = lambda: rng.normal(size=(m, 3))
            Pw = S0[0] + sg() * sp; Hw = rvec(sg() * dg) @ S0[1]; Po = S0[3] + sg() * sp; Ho = rvec(sg() * dg) @ S0[4]
            Pw, Po = self.reach(k, self.w, Pw), self.reach(k, self.o, Po)
            if self.blow:
                O = self.states0[k]; m1 = np.ones(m); r3 = lambda v: np.repeat(np.asarray(v)[None], m, 0)
                return (Pw, Hw, rng.uniform(-180, 180, m) if ds is None else S0[2] + rng.normal(size=m) * ds, r3(O[3]), r3(O[4]), m1 * O[5])
            if ds is None: return (Pw, Hw, rng.uniform(-180, 180, m), Po, Ho, rng.uniform(-180, 180, m))
            return (Pw, Hw, S0[2] + rng.normal(size=m) * ds, Po, Ho, S0[5] + rng.normal(size=m) * ds)
        S = many(n, base, *spread, None)
        c = np.concatenate([self.cost(k, tuple(x[o:o + 4000] for x in S))[0] for o in range(0, n, 4000)])
        best = []
        for j in np.argsort(c)[:24]: best.append((float(c[j]), tuple(x[j].copy() if x.ndim > 1 else float(x[j]) for x in S)))
        out = []
        for c0, s0 in best:
            sp, dg, ds = 0.05, 22.0, 30.0
            for it in range(70):
                S = many(160, s0, sp, dg, ds); c = self.cost(k, S)[0]; j = int(c.argmin())
                if c[j] < c0: c0, s0 = float(c[j]), tuple(x[j].copy() if x.ndim > 1 else float(x[j]) for x in S)
                else: sp, dg, ds = sp * 0.88, dg * 0.88, ds * 0.88
            out.append((c0, s0))
        out.sort(key=lambda x: x[0])
        return out

    def solve(self):
        rng = np.random.default_rng(self.A.seed); n, keys = self.n, self.keys; self.design(); t0 = time.time()
        near_key = lambda t: int(np.abs(keys - t).argmin())
        own = self.own
        def look(fw, up): fw = unit(fw); up = unit(up - fw * (up @ fw)); return np.stack([fw, up, np.cross(fw, up)], 1)
        hand_for = lambda fw, up: look(fw, up) @ look(self.fw, self.up).T
        marks = {}
        def mark(t, base, spread=(0.10, 45.0), nn=24000):
            k = near_key(t); got = self.scatter(k, base, n=nn, spread=spread, rng=rng); marks[k] = got[0][1]
            print(f"  t={keys[k]:.3f}: the best poses alone {[round(c, 1) for c, _ in got[:5]]}  ({time.time() - t0:.0f} s)", flush=True); return got[0][1]
        if self.bow:
            q = self.wish[near_key(0.52)]
            ow = self.way["r"]; Ho = look(FRONT, UP) @ look(ow[0], ow[1]).T
            aim = (q["nock"] + np.array([0.0, 0.0, 0.45 * self.size]), hand_for(FRONT, UP), 0.0, q["nock"] - Ho @ self.hooks[near_key(0.52)], Ho, 0.0)
            ready = (self.place([0.19, 1.10, 0.24]), hand_for(unit(np.array([0.1, -0.15, 1.0])), unit(np.array([0.25, 1.0, 0.25]))), 0.0, own["r"][0], own["r"][1], 0.0)
            s0 = mark(0.0, ready); marks[n - 1] = s0
            s1 = mark(0.52, aim)
            nock = mark(0.26, s1[:3] + (s1[3] + np.array([-0.02, 0.0, 0.18]), s1[4], s1[5]), (0.08, 25.0))
            mark(0.58, s1, (0.02, 6.0), 6000); mark(0.66, s1, (0.06, 25.0)); mark(0.79, marks[near_key(0.66)], (0.03, 10.0), 6000)
        elif self.blow:
            self.states0 = []
            for k in range(n):
                W = self.poses[k]; s_ = []
                for s in "rl":
                    P_ = W[self.arm[s].hd][:3, 3].copy()
                    s_ += [P_, M._rot3(W[self.arm[s].hd]), float(T.psi_toward(self.sd[s], self.envs[k], P_[None], W[self.arm[s].la][:3, 3][None])[0])]
                self.states0.append(tuple(s_))
            marks[0], marks[n - 1] = self.states0[0], self.states0[-1]
            for t in np.arange(0.125, keys[-1] - 0.05, 0.125): mark(float(t), self.states0[near_key(t)], (0.05, 25.0), 6000)
        else:
            Hl = np.eye(3); pw = self.way["l"]
            Pw = self.xbow_at(); Hw = hand_for(FRONT, UP)
            Hl = look(unit(np.array([-0.5, 0.0, 0.85])), UP) @ look(pw[0], pw[2]).T        # (the left palm up under the stock)
            pal = Pw + Hw @ self.under[1]
            aim = (Pw, Hw, 0.0, pal - Hl @ self.sd["l"].fist, Hl, 0.0)
            psi = [float(T.psi_toward(self.sd[s], self.envs[0], own[s][0][None], self.poses[0][self.arm[s].la][:3, 3][None])[0]) for s in "rl"]
            marks[0] = marks[n - 1] = (own["r"][0], own["r"][1], psi[0], own["l"][0], own["l"][1], psi[1])
            s1 = mark(0.38, aim); mark(0.25, s1, (0.03, 10.0), 6000); mark(0.58, s1, (0.03, 10.0), 6000)
        # ---- the keys between, laid from the marks (the elbows by their swings, the short way)
        ks = sorted(marks); S = [None] * n
        for a, b in zip(ks[:-1], ks[1:]):
            A_, B_ = marks[a], marks[b]
            for k in range(a, b + 1):
                u = (k - a) / (b - a); u = u * u * (3 - 2 * u)
                sh = lambda x, y: x + ((y - x + 180) % 360 - 180) * u
                S[k] = (self.reach(k, self.w, A_[0] * (1 - u) + B_[0] * u), mix(A_[1], B_[1], u), sh(A_[2], B_[2]), self.reach(k, self.o, A_[3] * (1 - u) + B_[3] * u), mix(A_[4], B_[4], u), sh(A_[5], B_[5]))
        if self.blow: S = [s[:3] + o[3:] for s, o in zip(S, self.states0)]
        self.S = S
        one = lambda k: self.cost(k, tuple(np.asarray(x)[None] if np.ndim(x) else np.array([x]) for x in S[k]))
        own_c, feat = [], []
        for k in range(n): c, f = one(k); own_c.append(float(c[0])); feat.append(f)
        fixed = {0, n - 1}
        m = 40; moves = self.A.moves; took = 0
        for it in range(moves):
            fr = it / moves; sc = 1.0 * (1 - fr) + 0.06 * fr
            sc *= math.exp(rng.normal() * 0.8)
            c0 = int(rng.integers(1, n - 1)); wid = float(rng.choice([0.6, 1.2, 2.5, 5.0]))
            span = [k for k in range(n) if k not in fixed and abs(k - c0) <= 2.2 * wid]
            bump = [math.exp(-0.5 * ((k - c0) / wid) ** 2) for k in span]
            kind = int(rng.integers(0, 5)) if not self.blow else int(rng.choice([0, 0, 3]))               # (0 the weapon's hand, 1 the other, 2 both together, 3 the elbows, 4 all)
            dP = rng.normal(size=(2, m, 3)) * 0.03 * sc; dR = rng.normal(size=(2, m, 3)) * 14.0 * sc; dp = rng.normal(size=(2, m)) * 22.0 * sc
            if kind in (1, 3): dP[0] = 0; dR[0] = 0
            if kind in (0, 3): dP[1] = 0; dR[1] = 0
            if kind == 2: dP[1] = dP[0]; dR[1] = dR[0]
            if kind == 2: dp *= 0.3
            if self.blow: dp[1] = 0
            dP[:, 0] = 0; dR[:, 0] = 0; dp[:, 0] = 0     # (state 0: as it is)
            lo, hi = max(0, span[0] - 2), min(n - 1, span[-1] + 2)
            cand, F, tot = {}, [], np.zeros(m)
            for k in range(lo, hi + 1):
                if k in span:
                    b = bump[span.index(k)]; s = S[k]
                    R0 = rvec(dR[0] * b)
                    Pw = s[0] + dP[0] * b; Hw = R0 @ s[1]
                    if kind == 2: Po = Pw + np.einsum("nij,j->ni", R0, s[3] - s[0]); Ho = R0 @ s[4]
                    else: Po = s[3] + dP[1] * b; Ho = rvec(dR[1] * b) @ s[4]
                    Pw, Po = self.reach(k, self.w, Pw), self.reach(k, self.o, Po)
                    st = (Pw, Hw, s[2] + dp[0] * b, Po, Ho, s[5] + dp[1] * b)
                    c, f = self.cost(k, st); tot += c; cand[k] = (st, c, f); F.append(f)
                else: F.append({a: np.broadcast_to(v, (m,) + v.shape[1:]) for a, v in feat[k].items()})
            self.span = list(range(lo, hi + 1))
            tot = tot + self.links(F)
            j = int(tot.argmin())
            if j and tot[j] < tot[0] - 1e-9:
                took += 1
                for k, (st, c, f) in cand.items():
                    S[k] = tuple(x[j].copy() if x.ndim > 1 else float(x[j]) for x in st); own_c[k] = float(c[j]); feat[k] = {a: v[j:j + 1].copy() for a, v in f.items()}
            if it % max(1, moves // 8) == 0 or it == moves - 1:
                self.span = list(range(n)); lk = float(self.links(feat)[0])
                print(f"  move {it:5d}: {took} taken, the keys' own {sum(own_c):8.1f}, between them {lk:7.1f}  ({time.time() - t0:.0f} s)", flush=True)
        self.own_c = own_c; print("  each key's own:", " ".join(f"{t:.2f}:{c:.0f}" for t, c in zip(keys, own_c)))
        return S

    # ---- the written keys
    def build(self):
        S, body, keys, n = self.S, self.body, self.keys, self.n
        names = [nm for s in ("r" if self.blow else "rl") for nm in [f"{b}_{s}" for b in ("upperarm", "lowerarm", "hand")] + [body.name[i] for i in self.arm[s].tws]]
        E = {s: [] for s in "rl"}
        for k in range(n):
            f = self.cost(k, tuple(np.asarray(x)[None] if np.ndim(x) else np.array([x]) for x in S[k]))[1]
            E[self.w].append(f["Ew"][0]); E[self.o].append(f["Eo"][0])
        pos = {self.w: np.array([s[0] for s in S]), self.o: np.array([s[3] for s in S])}
        rot = {self.w: [s[1] for s in S], self.o: [s[4] for s in S]}; psi = {self.w: [s[2] for s in S], self.o: [s[5] for s in S]}
        tt, qs = [], {nm: [] for nm in names}
        for k in range(n):
            for j in range(SUB if k < n - 1 else 1):
                u = j / SUB; t = float(keys[k] + (keys[k + 1] - keys[k]) * u) if j else float(keys[k])
                W = self.poses[k] if j == 0 else body.world(self.clip.local(t)); W2 = dict(W); env = self.envs[k] if j == 0 else self.env_of(W, field=False)
                for s in ("r" if self.blow else "rl"):
                    a, sd = self.arm[s], self.sd[s]
                    P = pos[s][k][None] if j == 0 else hermite(pos[s], k, u)[None]; H = (rot[s][k] if j == 0 else mix(rot[s][k], rot[s][k + 1], u))[None]
                    ps = np.array([psi[s][k]]) if j == 0 else T.psi_toward(sd, env, P, hermite(np.array(E[s]), k, u)[None])
                    d = arm_eval(sd, env, P, H, ps[:, None], detail=True)
                    for bone, Rn, pn, skip in ((a.ua, d["U"][0, 0], env["S"][s], (a.la,)), (a.la, d["F"][0, 0], d["E"][0, 0], (a.hd,)),
                                               (a.hd, H[0], d["E"][0, 0] + d["F"][0, 0] @ (sd.Bf[:, 0] * sd.Lf), ())):
                        Mn = np.eye(4); Mn[:3, :3] = Rn; Mn[:3, 3] = pn
                        a.under(W2, W, bone, Mn @ np.linalg.inv(W[bone]), skip=skip)
                    a.set_twist(W2, float(d["wr"][0, 0, 2]))
                for nm in names:
                    i = body.index[nm]; qs[nm].append(m2q(M._rot3(np.linalg.inv(W2[body.parent[i]]) @ W2[i])))
                tt.append(t)
        for arr in qs.values():
            for i in range(1, len(arr)):
                if arr[i] @ arr[i - 1] < 0: arr[i] = -arr[i]
        return tt, qs

    def write(self, tt, qs):
        J, B2 = json.loads(json.dumps(self.J)), bytearray(self.B); an = J["animations"][0]
        chan = {(J["nodes"][c["target"]["node"]].get("name"), c["target"]["path"]): c for c in an["channels"]}
        def add(arr, typ):
            flat = np.asarray(arr, np.float32).reshape(-1)
            while len(B2) % 4: B2.append(0)
            off = len(B2); B2.extend(flat.tobytes())
            J["bufferViews"].append({"buffer": 0, "byteOffset": off, "byteLength": 4 * len(flat)})
            a = {"bufferView": len(J["bufferViews"]) - 1, "componentType": 5126, "count": len(arr), "type": typ}
            if typ == "SCALAR": a["min"] = [float(min(arr))]; a["max"] = [float(max(arr))]
            J["accessors"].append(a); return len(J["accessors"]) - 1
        ti = add(tt, "SCALAR")
        for nm, arr in qs.items():
            c = chan[(nm, "rotation")]
            an["samplers"].append({"input": ti, "output": add(arr, "VEC4"), "interpolation": "LINEAR"}); c["sampler"] = len(an["samplers"]) - 1
        J["buffers"][0]["byteLength"] = len(B2)
        js = json.dumps(J, separators=(",", ":")).encode("utf-8"); js += b" " * ((4 - len(js) % 4) % 4)
        while len(B2) % 4: B2.append(0)
        dst = os.path.join(self.A.out, self.A.hero, "clips", self.A.clip + ".glb"); os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, "wb") as fh:
            fh.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(B2)) + struct.pack("<II", len(js), 0x4E4F534A) + js
                     + struct.pack("<II", len(B2), 0x004E4942) + bytes(B2))
        return dst


# ---------------------------------------------------------------- the bow's string
def bow_string(path):
    """a bow mesh's own string: the connected part that is a thin upright line behind the grip: its x and its ends (metres, the mesh's frame),
    and the box its vertices lie in"""
    J, B = M.read_glb(path); best = None
    for me in J["meshes"]:
        for p in me["primitives"]:
            V = M.acc(J, B, p["attributes"]["POSITION"]); F = M.acc(J, B, p["indices"]).reshape(-1, 3).astype(int)
            _, inv = np.unique(np.round(V, 5), axis=0, return_inverse=True); inv = inv.ravel(); par = list(range(int(inv.max()) + 1))
            def root(a):
                while par[a] != a: par[a] = par[par[a]]; a = par[a]
                return a
            for f in F:
                a, b, c = (root(inv[i]) for i in f); par[b] = a; par[root(c)] = root(a)
            lab = np.array([root(i) for i in inv])
            for l in set(lab.tolist()):
                Q = V[lab == l]; e = Q.max(0) - Q.min(0)
                if e[1] > 0.8 and e[0] < 0.02 and e[2] < 0.02 and (best is None or e[1] > best["y1"] - best["y0"]):
                    best = {"x": float((Q[:, 0].min() + Q[:, 0].max()) / 2), "y0": float(Q[:, 1].min()), "y1": float(Q[:, 1].max()),
                            "lo": [float(x) for x in Q.min(0)], "hi": [float(x) for x in Q.max(0)], "r": float(max(e[0], e[2]) / 2), "wrap": None}
            # (what is wound on the string: a part no longer than a hand or two that lies along it)
            for l in set(lab.tolist()):
                Q = V[lab == l]; lo, hi = Q.min(0), Q.max(0)
                if best and 0.03 < hi[1] - lo[1] < 0.4 and lo[0] > best["x"] - 0.03 and hi[0] < best["x"] + 0.03 and max(abs(lo[2]), abs(hi[2])) < 0.03 and lo[0] <= best["x"] <= hi[0]:
                    best["wrap"] = {"lo": [float(x) for x in lo], "hi": [float(x) for x in hi]}
    assert best, f"{path}: no string found"
    return best


class Shape:
    """her posed body asked how far outside it a point is (metres, negative inside) and the way out: her torso's field, her arms, thighs
    and head as round limbs (her skin itself told a point by her loose hair as inside her: the string flickered from key to key)"""
    def __init__(self, shot, W, X, fingers):
        b = shot.body; ix = b.index; self.field = T.Field(b, X); g = lambda n: W[ix[n]][:3, 3]; self.caps = []
        for s in "rl":
            S, E, P = g(f"upperarm_{s}"), g(f"lowerarm_{s}"), g(f"hand_{s}")
            self.caps += [(S + (E - S) * 0.25, E, R_UPPER / 100), (E, P if s == "l" or not fingers else E + (P - E) * 0.8, R_FORE / 100)]
        self.caps += [(A_, B_, r / 100) for A_, B_, r in ((g(f"thigh_{s}"), g(f"calf_{s}"), rad) for s, rad in shot.thigh)]
        m = shot.arm["r"].head_mid(W); self.caps.append((m, m + 1e-4, (R_HEAD - 1.5) / 100))

    def __call__(self, P):
        h = 0.012; f = lambda Q: -self.field(Q)
        d = f(P); n = np.stack([f(P + e) - f(P - e) for e in np.eye(3) * h], -1); n = nrm(np.where(np.linalg.norm(n, axis=1)[:, None] > 1e-9, n, FRONT))
        for A_, B_, r in self.caps:
            t = np.clip(((P - A_) @ (B_ - A_)) / max((B_ - A_) @ (B_ - A_), 1e-12), 0, 1); v = P - (A_ + t[:, None] * (B_ - A_)); L = np.linalg.norm(v, axis=1)
            less = L - r < d; d = np.where(less, L - r, d); n = np.where(less[:, None], v / np.maximum(L, 1e-6)[:, None], n)
        return d, n


def bend(a, b, via, skin, n=30, r=STRING_R / 100, its=90):
    """the string from a to b (through via: her fingers) taut round her skin: 2 n + 1 points"""
    mid = via if via is not None else (a + b) / 2
    P = np.r_[a + (mid - a) * np.linspace(0, 1, n + 1)[:, None], mid + (b - mid) * np.linspace(0, 1, n + 1)[1:, None]]
    fix = np.zeros(len(P), bool); fix[[0, -1]] = True
    if via is not None: fix[n] = True
    s, w = skin(P); first = float((s[~fix] - r).min())
    if first >= 0: return P, first, 0.0
    for it in range(its):
        s, w = skin(P); lack = np.maximum(0.0, r - s) * ~fix
        P = P + w * np.minimum(lack, 0.01)[:, None]
        if it < its - 25:
            Q = P.copy(); Q[1:-1] = 0.5 * P[1:-1] + 0.25 * (P[:-2] + P[2:]); P = np.where(fix[:, None], P, Q)
    s, _ = skin(P)
    return P, first, float((s[~fix] - r).min())


def through(P, X, tri):
    """how many of the triangles the line of points P goes through (each stretch asked only the triangles in its own box)"""
    lo, hi = X[tri].min(1), X[tri].max(1); near = ((lo <= P.max(0)) & (hi >= P.min(0))).all(1); tri, lo, hi = tri[near], lo[near], hi[near]; n = 0
    for a, b in zip(P[:-1], P[1:]):
        k = ((lo <= np.maximum(a, b)) & (hi >= np.minimum(a, b))).all(1)
        if k.any(): n += T.crosses(a, b, X, tri[k])
    return n


def strings(shot, new, tt, name):
    """the string at each written key, in the bow's own frame (metres): what hero_viewer.py draws"""
    body = shot.body; ix = body.index; low = [str(x).lower() for x in body.dom]
    # (the check: how many of her skin's triangles the drawn string goes through: her torso, arms, hips and legs, not the hand that draws it)
    on = np.array([x.startswith(("upperarm", "lowerarm", "clavicle", "thigh", "calf")) and not x.startswith("lowerarm_twist_01_r") for x in low]); on[body.tidx] = True
    tri = body.F[on[body.F].all(1)]
    st = shot.string; Gm = shot.G; out, rep = [], []
    for t in tt:
        W = body.world(new.local(float(t))); X = body.skin(W); Wm = W[ix["hand_l"]] @ Gm; inv = np.linalg.inv(Wm)
        a = (Wm @ np.array([st["x"], st["y0"], 0.0, 1.0]))[:3]; b = (Wm @ np.array([st["x"], st["y1"], 0.0, 1.0]))[:3]
        hk = np.mean([W[ix[f"{f}_{j}_r"]][:3, 3] for f in ("index", "middle", "ring") for j in ("02", "03")], 0)
        lx = (inv @ np.r_[hk, 1.0])[:3]
        via = None
        # (her fingers take it over 0.1 s: a bow whose string stands farther out than the solved one's would jump onto them)
        g = ease(t, BOW["to_string"][1] - 0.1, BOW["to_string"][1])
        if g > 0 and t <= BOW["loose"] + 1e-3 and lx[0] < st["x"] + 0.02:
            u = np.clip((hk - a) @ (b - a) / ((b - a) @ (b - a)), 0.02, 0.98); foot = a + (b - a) * u; via = foot + (hk - foot) * g
        P, was, now = bend(a, b, via, Shape(shot, W, X, lx[0] < st["x"] + 0.06))
        out.append((np.c_[P, np.ones(len(P))] @ inv.T)[:, :3]); rep.append((float(t), via is not None, was * 100, now * 100, float(lx[0] - st["x"]) * 100, float(np.linalg.norm(lx[1:])) * 100,
                    through(P, X, tri), T.crosses(a, b, X, tri) if via is None else 0))
    return out, rep


def report(shot, new, tt):
    """the written clip against the clip before, 48 a second: the elbows, wrists, arms and hands in her, her head, how fast they turn"""
    body = shot.body; ss = T.skin_sets(body); low = [str(x).lower() for x in body.dom]
    head = np.array([x.startswith(("head", "neck")) for x in low]); pin = {s: M.Pinch(body, s) for s in "lr"}; out = {}
    for nm, cl in (("before", shot.clip), ("after", new)):
        R = {s: {"inward_cm": 0.0, "inward_at": 0.0, "in_torso_cm": 0.0, "in_torso_at": 0.0, "head_cm": 99.0, "head_at": 0.0, "wrist_past": 0.0, "wrist_at": 0.0, "wr": []} for s in "rl"}
        for t in np.arange(0, shot.keys[-1] + 1e-6, 1 / 48):
            W = body.world(cl.local(float(t))); X = body.skin(W); m = M.pose_measure(body, W, X=X, pin=pin)
            skh = None
            for s in "rl":
                q = R[s]; phi, _, pl, bow = shot.arm[s].lie(W); w3 = M.wrist_parts(body, W, s); q["wr"].append(w3[:3])
                if bow > q["inward_cm"]: q["inward_cm"], q["inward_at"] = bow, float(t)
                if m["arms_in"][s] > q["in_torso_cm"]: q["in_torso_cm"], q["in_torso_at"] = m["arms_in"][s], float(t)
                if w3[3] > q["wrist_past"]: q["wrist_past"], q["wrist_at"] = w3[3], float(t)
                h = T.near(X[ss[s]["fore"] | ss[s]["hand"]][::2], X[head]) * 100
                if h < q["head_cm"]: q["head_cm"], q["head_at"] = h, float(t)
        for s in "rl":
            a = np.array(R[s].pop("wr")); R[s]["wrist_turn_deg_1_24s"] = [float(x) for x in np.abs(a[2:] - a[:-2]).max(0)]
            for k_, v in list(R[s].items()): R[s][k_] = [round(x, 1) for x in v] if isinstance(v, list) else round(float(v), 2)
        out[nm] = R
    return out


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("export"); ap.add_argument("hero"); ap.add_argument("clip"); ap.add_argument("out")
    ap.add_argument("--weapon", required=True); ap.add_argument("--kind", choices=("bow", "crossbow", "blow"), required=True)
    ap.add_argument("--mesh", default=""); ap.add_argument("--record", default=""); ap.add_argument("--states", default="")
    ap.add_argument("--moves", type=int, default=2400); ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--draw_at", type=float, nargs=3, default=(13.0, -14.0, 8.0), help="the drawn string from her head's middle: her right, up, front (cm)")
    ap.add_argument("--ahead", type=float, default=0.0, help="a crossbow's hold farther before her than the Warrior's place on her body (cm)")
    A = ap.parse_args(argv)
    sh = Shot(A)
    if A.states and os.path.exists(A.states):
        z = np.load(A.states); sh.design(); sh.S = [(z["Pw"][k], z["Hw"][k], float(z["pw"][k]), z["Po"][k], z["Ho"][k], float(z["po"][k])) for k in range(sh.n)]
        print("  the states read from", A.states)
    else:
        S = sh.solve()
        if A.states: np.savez(A.states, **{nm: np.array([s[i] for s in S]) for i, nm in enumerate(("Pw", "Hw", "pw", "Po", "Ho", "po"))})
    tt, qs = sh.build(); dst = sh.write(tt, qs)
    new = M.Clip(sh.body, dst, root_lock=bool(sh.cm.get("root_lock")))
    rep = report(sh, new, tt)
    for nm in ("before", "after"): print(f"  {nm}:", json.dumps(rep[nm]))
    a0, a1 = M.audit_clip(sh.body, sh.clip), M.audit_clip(sh.body, new); st = lambda r: {k: v for k, v in r.items() if k not in ("length", "frames")}
    print("  audit before:", st(a0)); print("  audit after: ", st(a1)); print("  wrote", dst)
    R = {"hero": A.hero, "clip": A.clip, "weapon": A.weapon, "kind": A.kind, "draw_at_cm": list(A.draw_at), "moves": A.moves, "seed": A.seed, "ahead_cm": A.ahead, "report": rep,
         "audit_before": a0, "audit_after": a1,
         "states": [[[float(x) for x in np.ravel(v)] for v in s] for s in sh.S]}
    if sh.bow:
        # (every bow that shoots with this clip: a string each)
        ws = json.load(open(os.path.join(A.export, A.hero, "weapons.json"), encoding="utf-8"))["weapons"]; seen = {}; sf = os.path.join(A.out, A.hero, "strings.json")
        for w in ws:
            if w.get("mesh") and w.get("bone") == "hand_l" and any(str(p).rsplit("/", 1)[-1].split(".")[0] == A.clip for p in w.get("attacks") or []): seen.setdefault(w["mesh"], w["name"])
        R["strings"] = {}; L = []
        for mesh, nm in seen.items():
            sh.weapon(nm); pts, rp = strings(sh, new, tt, nm); a = np.array([(x[2], x[3]) for x in rp])
            on = [x for x in rp if x[1]]
            R["strings"][mesh] = {"in_her_cm_straight": round(float(-min(0.0, a[:, 0].min())), 2), "keys_bent": int((a[:, 0] < 0).sum()), "of": len(tt),
                                  "in_her_cm_bent": round(float(-min(0.0, a[a[:, 0] < 0, 1].min() if (a[:, 0] < 0).any() else 0.0)), 2),
                                  "skin_crossed_s": [round(sum(1 for x in rp if x[7]) * float(sh.keys[1] - sh.keys[0]) / SUB, 3), "straight", round(sum(1 for x in rp if x[6]) * float(sh.keys[1] - sh.keys[0]) / SUB, 3), "bent"],
                                  "crossed_at": [(round(x[0], 3), x[6]) for x in rp if x[6]], "drawn_cm": round(float(-min([x[4] for x in on] or [0])), 1), "fingers_off_arrow_line_cm": round(float(max([x[5] for x in on] or [0])), 1),
                                  "bent_at_s": [round(x[0], 3) for x in rp if x[2] < 0]}
            print(f"  the string of {nm} ({mesh}):", {k: v for k, v in R["strings"][mesh].items() if k != "bent_at_s"}, "bent at", R["strings"][mesh]["bent_at_s"][:40])
            L.append({"clip": A.clip, "mesh": mesh, "box": {"lo": sh.string["lo"], "hi": sh.string["hi"]}, "wrap": sh.string.get("wrap"), "r": max(0.0022, sh.string["r"]),
                      "t": [round(t, 5) for t in tt], "points": [[int(round(float(v) * 1e4)) for v in p.reshape(-1)] for p in pts]})
        json.dump(L, open(sf, "w", encoding="utf-8"), separators=(",", ":")); print("  wrote", sf)
    if A.record: json.dump(R, open(A.record, "w", encoding="utf-8"), indent=1)


if __name__ == "__main__": main()
