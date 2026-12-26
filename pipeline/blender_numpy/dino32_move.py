"""dino32_move.py: the dinosaurs' motions (dino32.py). A clip is worked out for all its frames at once in numpy: each bone's turn from its rest in
the animal's own axes (X forward, Y left, Z up), its parent's turn before it, the pelvis moved. Feet are planted by two-bone IK (hip, knee,
ankle) with the instep leaning over the ball as the leg passes, so a planted toe does not move by a hair. Everything is measured on the
skinned mesh (`skin`), and dino32_out.py checks it against Blender's own deformation once.
Kept from the farm animals (farm_animals.py, brokenspire.md): legs never drawn straight (the pelvis is lowered until the stride fits the
legs), clips of whole 30ths, a stride's speed read from its planted feet, the last key of a loop equal to its first."""
import math
import numpy as np
from dino32_sdf import pchip

R3 = np.eye(3)


def ry(a): a = np.radians(np.atleast_1d(np.asarray(a, float))); c, s = np.cos(a), np.sin(a); o, z = np.ones_like(a), np.zeros_like(a); return np.stack([np.stack([c, z, s], -1), np.stack([z, o, z], -1), np.stack([-s, z, c], -1)], -2)
def rz(a): a = np.radians(np.atleast_1d(np.asarray(a, float))); c, s = np.cos(a), np.sin(a); o, z = np.ones_like(a), np.zeros_like(a); return np.stack([np.stack([c, -s, z], -1), np.stack([s, c, z], -1), np.stack([z, z, o], -1)], -2)
def rx(a): a = np.radians(np.atleast_1d(np.asarray(a, float))); c, s = np.cos(a), np.sin(a); o, z = np.ones_like(a), np.zeros_like(a); return np.stack([np.stack([o, z, z], -1), np.stack([z, c, -s], -1), np.stack([z, s, c], -1)], -2)
def turn(p=0, y=0, r=0): return rz(y) @ ry(p) @ rx(r)
def app(M, v): return np.einsum("...ij,...j->...i", M, v)
def nrm(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def frame(d, n): d = nrm(d); n = nrm(n - d * (n * d).sum(-1, keepdims=True)); return np.stack([d, n, np.cross(d, n)], -1)
def sm(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)


def quat(M):
    """(…,3,3) -> w, x, y, z"""
    M = np.asarray(M); t = np.stack([1 + M[..., 0, 0] + M[..., 1, 1] + M[..., 2, 2], 1 + M[..., 0, 0] - M[..., 1, 1] - M[..., 2, 2], 1 - M[..., 0, 0] + M[..., 1, 1] - M[..., 2, 2], 1 - M[..., 0, 0] - M[..., 1, 1] + M[..., 2, 2]], -1); k = t.argmax(-1)
    a, b, c = M[..., 2, 1] - M[..., 1, 2], M[..., 0, 2] - M[..., 2, 0], M[..., 1, 0] - M[..., 0, 1]; d, e, f = M[..., 0, 1] + M[..., 1, 0], M[..., 0, 2] + M[..., 2, 0], M[..., 1, 2] + M[..., 2, 1]
    q = np.stack([np.stack([t[..., 0], a, b, c], -1), np.stack([a, t[..., 1], d, e], -1), np.stack([b, d, t[..., 2], f], -1), np.stack([c, e, f, t[..., 3]], -1)], -2); q = np.take_along_axis(q, k[..., None, None], -2)[..., 0, :]; return nrm(q)


def unquat(q):
    w, x, y, z = np.moveaxis(q, -1, 0); return np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)], -1), np.stack([2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)], -1), np.stack([2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)], -1)], -2)


def blend(A, B, t):
    a, b = quat(A), quat(B); s = np.sign((a * b).sum(-1, keepdims=True)); b = b * np.where(s == 0, 1, s); t = np.asarray(t)[..., None]; d = np.clip((a * b).sum(-1, keepdims=True), -1, 1); th = np.arccos(d); sn = np.sin(th); lin = sn < 1e-4
    wa = np.where(lin, 1 - t, np.sin((1 - t) * th) / np.where(lin, 1, sn)); wb = np.where(lin, t, np.sin(t * th) / np.where(lin, 1, sn)); return unquat(nrm(a * wa + b * wb))


class Pose:
    def __init__(self, F): self.F = F; self.Q = {}; self.off = np.zeros((F, 3)); self.over = np.zeros(F)

    def add(self, b, M):
        M = np.broadcast_to(M, (self.F, 3, 3)); self.Q[b] = self.Q[b] @ M if b in self.Q else np.array(M)


class Rig:
    def __init__(self, A, G):
        self.A = A; self.names = [b[0] for b in A.bones]; self.ix = {n: i for i, n in enumerate(self.names)}; self.par = [self.ix[b[1]] if b[1] else -1 for b in A.bones]; self.H = np.array([list(b[2]) for b in A.bones], float); self.T = np.array([list(b[3]) for b in A.bones], float)
        self.V = np.asarray(G["V"], float); W = np.asarray(G["W"], float); k = np.argsort(-W, 1)[:, :4]; self.wi = k; self.ww = np.take_along_axis(W, k, 1); self.ww /= self.ww.sum(1)[:, None]; self.W = W; self.dom = W.argmax(1)
        self.h = A.leg_len; self.legs = {l["id"]: l for l in A.legs}; vt = np.array([""] * len(self.V), object); vt[G["T"].ravel()] = np.repeat(G["tag"], 3); self.vtag = vt
        for l in A.legs:
            b = [self.ix[n] for n in l["bones"]]; l["ib"] = b; l["ip"] = self.par[b[0]]; hp, kn, an, bl = self.H[b[0]], self.H[b[1]], self.H[b[2]], self.H[b[3]]; l["rest"] = (hp, kn, an, bl); l["toe"] = float(np.linalg.norm(self.T[b[3]] - bl)); l["n0"] = nrm(np.cross(kn - hp, an - hp)); d = an - hp; l["sg"] = float(np.sign((kn - hp) @ np.cross(l["n0"], d))); l["len"] = (np.linalg.norm(kn - hp), np.linalg.norm(an - kn))
            m = (W[:, b[3]] > 0.98) & (self.V[:, 2] < A.sole_h); l["sole"] = np.nonzero(m)[0]

    def fk(self, P, upto=None):
        """each bone's turn (F, 3, 3) and its head's place"""
        G = [None] * len(self.names); p = [None] * len(self.names)
        for i, n in enumerate(self.names):
            q = P.Q.get(n); j = self.par[i]
            if j < 0: G[i] = np.broadcast_to(R3, (P.F, 3, 3)) if q is None else q; p[i] = np.broadcast_to(self.H[i], (P.F, 3))
            else:
                G[i] = G[j] if q is None else G[j] @ q; p[i] = p[j] + app(G[j], self.H[i] - self.H[j])
                if n == "pelvis": p[i] = p[i] + P.off
        return G, p

    def plant(self, P, feet):
        """the legs' turns: feet[id] = dict(ball (F, 3), foot (F, 3, 3) turns of the toes, meta (F) the instep's lean in degrees, yaw (F))"""
        G, p = self.fk(P); mx = np.zeros(P.F)
        for id_, f in feet.items():
            l = self.legs[id_]; hp, kn, an, bl = l["rest"]; b = l["ib"]; Gp = G[l["ip"]]; hip = p[l["ip"]] + app(Gp, hp - self.H[l["ip"]]); L1, L2 = l["len"]; LM = (L1 + L2) * 0.985; yaw = f.get("yaw", np.zeros(P.F)); m = np.asarray(f["meta"], float); up = f.get("lean", 1.0)
            ds = []; gr = np.arange(0, 64, 3.0)
            for g in gr: ds.append(np.linalg.norm(f["ball"] - app(turn(m + g * up, yaw), bl - an) - hip, axis=1))
            ds = np.array(ds); ok = ds <= LM; first = np.where(ok.any(0), ok.argmax(0), ds.argmin(0)); e = gr[first]; j = np.maximum(first - 1, 0); a, c = ds[j, np.arange(P.F)], ds[first, np.arange(P.F)]; fr = np.where((first > 0) & (a > LM) & (c <= LM), (a - LM) / np.maximum(a - c, 1e-9), 1.0); e = np.where(first > 0, gr[j] + fr * (e - gr[j]), 0.0); m = m + e * up
            Gm = turn(m, yaw); ank = f["ball"] - app(Gm, bl - an); d = ank - hip; D = np.linalg.norm(d, axis=1); mx = np.maximum(mx, D / (L1 + L2)); D2 = np.clip(D, abs(L1 - L2) * 1.02, (L1 + L2) * 0.998); u = d / D[:, None]
            n = app(rz(yaw), l["n0"]); n = nrm(n - u * (n * u).sum(1)[:, None]); x = (L1 ** 2 + D2 ** 2 - L2 ** 2) / (2 * D2); hh = np.sqrt(np.maximum(L1 ** 2 - x ** 2, 0)); knee = hip + u * x[:, None] + np.cross(n, u) * (hh * l["sg"])[:, None]
            G1 = frame(knee - hip, n) @ frame(kn - hp, l["n0"]).T; an2 = hip + u * D2[:, None]; G2 = frame(an2 - knee, n) @ frame(an - kn, l["n0"]).T; Gf = f["foot"]
            nm = l["bones"]; P.Q[nm[0]] = np.swapaxes(Gp, 1, 2) @ G1; P.Q[nm[1]] = np.swapaxes(G1, 1, 2) @ G2; P.Q[nm[2]] = np.swapaxes(G2, 1, 2) @ Gm; P.Q[nm[3]] = np.swapaxes(Gm, 1, 2) @ Gf
        P.over = np.maximum(P.over, mx); return mx

    def skin(self, P, which=None, frames=None):
        """the vertices' places (F, n, 3)"""
        G, p = self.fk(P); G = np.stack(G, 1); p = np.stack(p, 1); M = p - app(G, self.H[None])
        if frames is not None: G, M = G[frames], M[frames]
        V = self.V if which is None else self.V[which]; wi = self.wi if which is None else self.wi[which]; ww = self.ww if which is None else self.ww[which]; out = np.zeros((len(G), len(V), 3), np.float32)
        for k in range(4):
            i = wi[:, k]; w = ww[:, k]; m = w > 1e-6
            if m.any(): out[:, m] += (w[m][None, :, None] * (np.einsum("fnij,nj->fni", G[:, i[m]], V[m]) + M[:, i[m]])).astype(np.float32)
        return out


# ---------------------------------------------------------------- keys
def key(F, rows, loop=False):
    """a value at each frame through (frame, value) keys, no overshoot"""
    r = sorted(rows); x = np.arange(F, dtype=float)
    if len(r) == 1: return np.full(F, float(r[0][1]))
    return pchip([a for a, _ in r], [b for _, b in r], np.clip(x, r[0][0], r[-1][0]))


class Maker:
    """the animal's clips. h: the hip's height, the unit of lengths in the keys"""

    def __init__(self, rig): self.rig = rig; self.A = rig.A; self.h = rig.h; self.a = rig.A.anim; self.nm = rig.A.names; self.F_ = None

    def feet0(self, F, ids=None):
        out = {}
        for id_, l in self.rig.legs.items():
            b = l["rest"][3]; st = self.a.get("stand", {}).get(id_[:-2], (0, 1.0)); q = np.array([b[0] + st[0] * self.h, b[1] * st[1], b[2]]); out[id_] = dict(ball=np.tile(q, (F, 1)), foot=np.broadcast_to(R3, (F, 3, 3)).copy(), meta=np.zeros(F), yaw=np.zeros(F), lean=1.0)
        return out

    def body(self, F, t):
        """a pose from the body's tracks (degrees; px py pz in hip heights): pp pw pr the pelvis, sp sw sr the back's whole bend, np nw the neck's, nc its curl (its
        lower half down, its upper half up), hp hw hr the head, jaw how far open, tp tw the tail's, tl its lag in frames, ap/aw/ar fp gp the arms (l, r)"""
        base = self.a.get("base", {}); g = lambda k: np.broadcast_to(np.asarray(t.get(k, 0.0), float), (F,)) + base.get(k, 0.0); P = Pose(F); P.off = np.stack([g("px"), g("py"), g("pz")], 1) * self.h; P.add("pelvis", turn(g("pp"), g("pw"), g("pr")))
        s = self.nm["spine"]; k = len(s)
        for b in s: P.add(b, turn(g("sp") / k, g("sw") / k, g("sr") / k))
        n = self.nm["neck"]; k = len(n)
        for i, b in enumerate(n): c = 1.0 if k == 1 else (1 - 2 * i / (k - 1)); P.add(b, turn(g("np") / k + g("nc") / k * c, g("nw") / k, 0))
        P.add("head", turn(g("hp"), g("hw"), g("hr"))); P.add("jaw", turn(np.maximum(g("jaw"), 0) - self.a.get("gape", 0.0), 0, 0)); tl = self.nm["tail"]; k = len(tl); lag = t.get("tl", 2.0); x = np.arange(F, dtype=float); loop = t.get("loop", False)
        tr = lambda v, i: (np.interp((x - lag * i) % (F - 1), x, v) if loop else np.interp(x - lag * i, x, v)); wt = np.linspace(0.75, 1.25, k); wt /= wt.sum()
        for i, b in enumerate(tl): P.add(b, turn(-tr(g("tp"), i) * wt[i] * 1.0, tr(g("tw"), i) * wt[i], 0))
        if "upperarm_l" in self.rig.ix and not any("upperarm_l" in l["bones"] for l in self.rig.legs.values()):
            for sd, y in (("l", 1), ("r", -1)):
                q = lambda k: g(k) + np.broadcast_to(np.asarray(t.get(k + "_" + sd, 0.0), float), (F,)); P.add("upperarm_" + sd, turn(q("ap"), y * q("aw"), y * q("ar"))); P.add("forearm_" + sd, turn(q("fp"), y * q("fw"), 0)); P.add("hand_" + sd, turn(q("gp"), y * q("gw"), y * q("gr")))
        return P

    def done(self, P, feet):
        if feet: self.rig.plant(P, feet)
        return P

    # ================================================================ loops
    def gait(self, run=False):
        """the walk or the run: one stride. The speed from the animal's size (Alexander's relation), the stride fitted to the legs"""
        a = self.a["run" if run else "walk"]; h = self.h; g = 981.0; v = math.sqrt(a["fr"] * g * h); S = a.get("stride", 2.3 * (a["fr"]) ** 0.3) * h; N = max(int(round(S / v * 30 / 2)) * 2, 8); d = a["duty"]; F = N + 1; u0 = np.arange(F) / N; biped = a.get("biped", len(self.rig.legs) == 2); ids = [i for i in self.rig.legs if not (biped and i.startswith("front"))]
        ph = {"leg_l": 0.0, "leg_r": 0.5, "rear_l": 0.0, "rear_r": 0.5}; fl = a.get("front", 0.25); ph["front_l"], ph["front_r"] = fl, (fl + 0.5) % 1; ph.update(a.get("phase", {})); roll = a.get("roll", 1.0); drop = 0.0; fk_ = 1.0
        while S * d > a.get("reach", 1.02) * h: S *= 0.98; N = max(int(round(S / v * 30 / 2)) * 2, 8); F = N + 1; u0 = np.arange(F) / N
        for tries in range(60):
            feet = self.feet0(F)
            for id_ in ids:
                l = self.rig.legs[id_]; b = l["rest"][3]; u = (u0 + (1 - ph[id_])) % 1.0; stn = u < d; s = u / d; w = np.clip((u - d) / (1 - d), 0, 1); rl = roll * (a.get("froll", 0.6) if id_.startswith("front") else 1.0); half = 0.5 * S * d; m = -S * (1 - d); h00, h10, h01, h11 = 2 * w ** 3 - 3 * w ** 2 + 1, w ** 3 - 2 * w ** 2 + w, -2 * w ** 3 + 3 * w ** 2, w ** 3 - w ** 2; xs = np.where(stn, half - S * d * s, h00 * -half + h10 * m + h01 * half + h11 * m)
                pit = fk_ * a.get("droop", 52) * rl * np.where(stn, 0, np.sin(np.pi * np.clip(w / 0.62, 0, 1)) ** 2) - 14 * rl * np.where(stn, 0, np.sin(np.pi * np.clip((w - 0.55) / 0.45, 0, 1)) ** 2); zz = (0.35 + 0.65 * fk_) * a["lift"] * h * np.where(stn, 0, (np.sin(np.pi * w) ** 1.5) * (1 + 0.3 * np.cos(np.pi * w))) + l["toe"] * 0.92 * np.sin(np.radians(np.maximum(pit, 0)))
                c = a.get("center", 0.0) + (a.get("fcenter", 0.0) if id_.startswith("front") else 0.0); ym = a.get("narrow", 0.75); yy = b[1] * (ym + (1 - ym) * 0.5 * np.where(stn, 0, np.sin(np.pi * w))); feet[id_]["ball"] = np.stack([b[0] + c * h + xs, yy, b[2] + zz], 1); feet[id_]["foot"] = turn(pit, 0, 0)
                ks = [(0, -9), (d * 0.5, 3), (d * 0.92, 27), (d, 34), (d + (1 - d) * 0.35, fk_ * a.get("fold", 62)), (d + (1 - d) * 0.8, 4), (1, -9)]; feet[id_]["meta"] = rl * pchip([q[0] for q in ks], [q[1] for q in ks], u)
            c1 = lambda x: np.cos(2 * np.pi * x); s1 = lambda x: np.sin(2 * np.pi * x); mid = u0 - d / 2; B = a.get("bob", 0.022) * (-1 if run and biped else 1); t = dict(loop=True, tl=a.get("tl", N * 0.055)); t["pz"] = B * np.cos(4 * np.pi * mid) - drop; t["py"] = a.get("sway", 0.035) * c1(mid); t["pr"] = a.get("prl", 2.6) * c1(mid + 0.02); t["pw"] = -a.get("pyw", 5.0) * c1(u0); t["pp"] = a.get("lean", 0.0) + a.get("ppt", 1.2) * np.cos(4 * np.pi * (mid - 0.1))
            if biped: t["sw"] = -1.5 * t["pw"]; t["sr"] = -0.7 * t["pr"]
            else: t["sw"] = -t["pw"] - a.get("pyw", 5.0) * c1(u0 - fl) * 0.8; t["sr"] = -t["pr"] + a.get("prl", 2.6) * c1(mid - fl); t["sp"] = a.get("spt", 0.8) * np.cos(4 * np.pi * (mid - 0.2))
            t["np"] = a.get("np", 0) + a.get("nod", 2.0) * np.cos(4 * np.pi * (u0 - 0.10)); t["nc"] = a.get("nc", 0.0); t["nw"] = -0.5 * (t["pw"] + t["sw"]); t["hw"] = -0.5 * (t["pw"] + t["sw"]); t["hr"] = -(t["pr"] + t["sr"]) * 0.8; t["hp"] = a.get("hp", 0) - 0.85 * (a.get("nod", 2.0) * np.cos(4 * np.pi * (u0 - 0.10)) + (t["pp"] - a.get("lean", 0.0)) + np.asarray(t.get("sp", 0)))
            t["tw"] = a.get("tw", 14.0) * s1(u0 - 0.05); t["tp"] = a.get("tp", 0.0) + a.get("tbob", 2.5) * np.cos(4 * np.pi * (u0 - 0.2)); t["jaw"] = a.get("jaw", 0.0) + a.get("pant", 0.0) * (1 + s1(u0 * 2)); t["ap"] = a.get("ap", 0.0); t["ap_l"] = a.get("aps", 5.0) * c1(u0 + 0.5); t["ap_r"] = a.get("aps", 5.0) * c1(u0); t["fp"] = a.get("fp", 0.0) + a.get("aps", 5.0) * 0.5 * c1(u0 * 2)
            P = self.body(F, t)
            if biped and len(self.rig.legs) == 4: self.tuck(P, a)
            mx = self.rig.plant(P, {i: feet[i] for i in ids}); lo = float(mx.max())
            if lo > a.get("tight", 0.975): drop += 0.012; continue
            # (a foot folded far back lifts its ankle, and the knee is pushed up past the back: folded less until the thigh stays under the level)
            if max(self.knee(P, i) for i in ids) > -0.15:
                if fk_ > 0.45: fk_ -= 0.05; continue
                if lo < a.get("tight", 0.975) - 0.02: drop -= 0.012; continue      # (and it runs taller than it stands)
            break
        else: pass
        P.info = dict(stride=S, speed=S / (N / 30.0), N=N, duty=d, drop=round(drop, 3), straight=round(lo, 3), fold=round(fk_, 2)); P.feet = {i: ((u0 + (1 - ph[i])) % 1.0) < d - 1e-6 for i in ids}; P.loop = True; return P

    def knee_up(self, P, leg):
        """the same in the clip's own body: along the up of what the thigh or upper arm hangs from (a body may rear)"""
        r = self.rig; b = r.legs[leg]["bones"]; G, q = r.fk(P); i, j = r.ix[b[0]], r.ix[b[1]]; return float(((q[j] - q[i]) * G[r.par[i]][:, :, 2]).sum(1).max() / np.linalg.norm(r.H[j] - r.H[i]))

    def knee(self, P, leg):
        """how high the leg's knee or elbow comes over its hip or shoulder in the clip, in shares of the bone between them"""
        r = self.rig; b = r.legs[leg]["bones"]; G, q = r.fk(P); i, j = r.ix[b[0]], r.ix[b[1]]; return float((q[j][:, 2] - q[i][:, 2]).max() / np.linalg.norm(r.H[j] - r.H[i]))

    def tuck(self, P, a):
        """a plant eater's fore limbs held up while it goes on its hind legs"""
        for sd, y in (("l", 1), ("r", -1)): u = np.arange(P.F) / (P.F - 1); w = 5 * np.cos(2 * np.pi * (u + (0.5 if y > 0 else 0))); P.add("upperarm_" + sd, turn(a.get("tk", (38, -62, 38))[0] + w, 0, 0)); P.add("forearm_" + sd, turn(a.get("tk", (38, -62, 38))[1], 0, 0)); P.add("wrist_" + sd, turn(a.get("tk", (38, -62, 38))[2], 0, 0)); P.add("hand_" + sd, turn(28, 0, 0))

    def waves(self, F, spec):
        """a loop's value: a sum of (turns in the clip, how far, phase)"""
        u = np.arange(F) / (F - 1); return sum(m * np.sin(2 * np.pi * (n * u + f)) for n, m, f in spec)

    def idle(self):
        a = self.a; i = a.get("idle", {}); N = i.get("N", 150); F = N + 1; W = lambda *s: self.waves(F, s); L = i.get("look", 12.0); br = i.get("breath", 3); t = dict(loop=True, tl=4.0)
        t["pz"] = i.get("pz", -0.012) + 0.004 * W((br, 1, 0)); t["py"] = W((1, 0.014, 0.1)); t["pr"] = W((1, 0.8, 0.1)); t["pp"] = 0.4 * W((br, 1, 0.1)); t["sp"] = -0.7 * W((br, 1, 0.05)); t["sw"] = 0.16 * L * W((1, 1, 0.0)); t["nw"] = L * W((1, 0.8, 0.0), (2, 0.35, 0.15)); t["np"] = i.get("np", 0) + 0.25 * L * W((1, 0.6, 0.3), (2, 0.35, 0.05)); t["hw"] = 0.7 * L * W((1, 0.8, 0.95), (2, 0.45, 0.1)); t["hp"] = i.get("hp", 0) - 0.2 * L * W((1, 0.6, 0.3), (2, 0.35, 0.05)) + 1.2 * W((br, 1, 0.3)); t["hr"] = 0.25 * L * W((1, 0.7, 0.2), (3, 0.3, 0.4)); t["tw"] = i.get("tw", 14) * W((1, 1, 0.3), (2, 0.35, 0.0)); t["tp"] = 2.0 * W((1, 0.8, 0.6), (br, 0.4, 0)); t["jaw"] = np.maximum(0, 1.5 + 2.0 * W((br, 1, 0.2))); t["ap"] = 2 * W((br, 1, 0)); t["fp"] = 3 * W((2, 1, 0.3)); t["gp"] = 6 * W((2, 1, 0.5))
        P = self.body(F, t); self.done(P, self.feet0(F)); P.loop = True; P.still = True; return P

    def low_mouth(self, z, way, F=1, extra=None):
        """how far along `way` (tracks) the mouth's tip comes to z cm"""
        v = np.nonzero((self.rig.dom == self.rig.ix["head"]) | (self.rig.dom == self.rig.ix["jaw"]))[0]; x = self.rig.V[v, 0]; v = v[x > np.percentile(x, 88)]; lo, hi = 0.0, 2.2
        def at(k): P = self.body(1, {q: k * w for q, w in way.items()}); self.done(P, self.feet0(1)); return float(self.rig.skin(P, v)[0, :, 2].min())
        for _ in range(26):
            m = (lo + hi) / 2
            if at(m) > z: lo = m
            else: hi = m
        return hi, at(hi)

    def graze(self, more=0.0, tries=4):
        """head down (or, the sauropod's, up among the leaves), cropping: it nods, tears and chews, moves along to the next mouthful"""
        a = self.a["graze"]; N = a.get("N", 150); F = N + 1; way = a["way"]; k, z = self.low_mouth(a.get("z", 0.02) * self.h + more, way) if a.get("solve", True) else (1.0, 0.0); W = lambda *s: self.waves(F, s); u = np.arange(F) / N; t = {q: np.full(F, k * w) for q, w in way.items()}; t["loop"] = True; t["tl"] = 4.0; A_ = a.get("amp", 1.0)
        nod = sum(np.exp(-0.5 * (((u * 5 + 0.5) % 5 - 0.5 - c) / 0.11) ** 2) * m for c, m in ((0.35, 1), (1.3, 0.8), (2.2, 1), (3.4, 0.7), (4.2, 0.9))); up = np.clip(nod, 0, 1); add = lambda q, v: t.__setitem__(q, np.asarray(t.get(q, 0.0)) + v)
        add("np", -5.0 * A_ * up); add("hp", -4.0 * A_ * up); add("hr", A_ * 7 * W((2, 0.6, 0.1), (5, 0.4, 0.3)) * (0.3 + up)); add("nw", a.get("sweep", 9.0) * W((1, 1, 0.0))); add("hw", a.get("sweep", 9.0) * 0.5 * W((1, 1, 0.9))); add("jaw", 3 + 7 * np.maximum(0, W((13, 1, 0.0))) * (0.45 + 0.55 * W((2, 0.8, 0.2)))); add("tw", a.get("tw", 16) * W((1, 1, 0.3), (3, 0.3, 0.1))); add("tp", 2 * W((2, 1, 0.1))); add("sp", -0.6 * W((3, 1, 0.05))); add("pz", 0.004 * W((3, 1, 0))); add("py", 0.012 * W((1, 1, 0.2)))
        P = self.body(F, t); self.done(P, self.feet0(F)); P.loop = True; P.still = True; P.info = dict(mouth_cm=round(z, 1)); lo = float(self.rig.skin(P)[:, :, 2].min())
        # (a nod goes deeper than the pose it nods from: the pose is raised by what went into the ground)
        return self.graze(more - lo + 0.1, tries - 1) if lo < -0.4 and tries and a.get("solve", True) else P

    # ================================================================ once
    def act(self, N, keys, steps=(), hit=None, weapon=None, arms=None, tl=1.6, lift=0.12, free=None):
        """a clip from keys: {track: [(frame, value), ...]}, starting and ending at rest; steps: (leg, from, to, dx, dy, how high) in hip heights, one after another;
        weapon: what strikes (bones' beginnings or a piece's tag), hit: the frame it does"""
        F = N + 1; t = {k: key(F, [(0, 0)] * (r[0][0] > 0) + list(r) + [(N, 0)] * (r[-1][0] < N)) for k, r in keys.items()}; t["tl"] = tl; P = self.body(F, t); feet = self.feet0(F); x = np.arange(F, dtype=float); P.moves = {i: np.zeros(F, bool) for i in feet}
        for id_, f0, f1, dx, dy, up in steps:
            l = self.rig.legs[id_]; w = np.clip((x - f0) / (f1 - f0), 0, 1); e = sm(w); f = feet[id_]; pit = 34 * np.sin(np.pi * np.clip(w / 0.7, 0, 1)) ** 2; f["ball"] = f["ball"] + np.stack([dx * self.h * e, dy * self.h * e * np.sign(l["rest"][3][1]), up * self.h * np.sin(np.pi * w) ** 1.3 + l["toe"] * 0.92 * np.sin(np.radians(pit))], 1); f["foot"] = f["foot"] @ turn(pit, 0, 0); f["meta"] = f["meta"] + 30 * np.sin(np.pi * w) ** 2; P.moves[id_] |= (w > 0) & (w < 1)
        if free: free(self, P, feet, x)
        self.done(P, feet); P.loop = False; P.hit = hit; P.weapon = weapon; return P

    def settle(self, P, roll, side, legs, limit=40.0, free=None, fix=()):
        """the last pose of the death: the body laid over by `roll` on its side, and every other bone (or those of `free`) let down onto the ground:
        the pose of least height, with nothing under the trunk's own lowest point and each joint near where it was, found by turning one joint at a time.
        P: one frame, its bones already limp; the bones' turns are written into it. limit: degrees a joint may turn from there"""
        r = self.rig; P.Q["pelvis"] = turn(0, 0, roll) @ P.Q.get("pelvis", R3[None]); trunk = ["pelvis"] + self.nm["spine"]; P.off[0, 2] = 0
        P.off[0, 2] -= r.skin(P, np.nonzero(np.isin(r.dom, [r.ix[b] for b in trunk]))[0])[0, :, 2].min(); rng = np.random.default_rng(3); D = rng.normal(size=(60, 3)); pick, grp, names = [], [], [b for b in r.names if b != "root" and b not in trunk and (free is None or b in free)]
        for b in r.names:                                                   # each bone's outermost vertices and some of the rest
            v = np.nonzero(r.dom == r.ix[b])[0]
            if b in trunk or len(v) == 0: continue
            q = r.V[v]; v = np.unique(np.concatenate([v[(q @ D.T).argmax(0)], v[rng.integers(0, len(v), 40)]])); pick.append(v); grp.append(np.full(len(v), len(pick) - 1))
        pick, grp = np.concatenate(pick), np.concatenate(grp); ng = grp.max() + 1; cnt = np.bincount(grp, minlength=ng); st = np.concatenate([[0], np.cumsum(cnt)[:-1]]); Q0 = {b: P.Q.get(b, R3[None])[0].copy() for b in names}; ang = {b: 0.0 for b in names}; soft = lambda b: 0.35 if b.startswith(("foot", "hand", "toe", "wing")) else 1.0

        def cost():
            z = r.skin(P, pick)[0, :, 2] / self.h; return 9.0 * float(np.maximum(-np.minimum.reduceat(z, st), 0).sum()) + 0.8 * float((np.bincount(grp, np.maximum(z, 0), ng) / cnt).sum()) + 0.030 * sum(soft(b) * (a / 20) ** 2 for b, a in ang.items())
        best = cost()
        for d in (14, 14, 7, 7, 3.5, 3.5, 1.7, 0.8, 0.8):
            for b in names:
                for e in ((d, 0, 0), (0, d, 0), (0, 0, d)):
                    for sg in (1, -1):
                        q0, a0 = P.Q.get(b), ang[b]; q = turn(*[sg * x for x in e])[0] @ (q0[0] if q0 is not None else R3); a = math.degrees(math.acos(np.clip((np.trace(Q0[b].T @ q) - 1) / 2, -1, 1)))
                        if a > limit * (1.3 if soft(b) < 1 else 1.0): continue
                        P.Q[b] = q[None]; ang[b] = a; c = cost()
                        if c < best - 1e-7: best = c; break
                        ang[b] = a0
                        if q0 is None: del P.Q[b]
                        else: P.Q[b] = q0
        P.off[0, 2] -= r.skin(P)[0, :, 2].min()
        from dino32_wings import lay                                        # one joint at a time leaves the tail in the air: it is laid down bone by bone
        tl = self.nm["tail"]; keep = {b: P.Q.get(b, R3[None]).copy() for b in tl}; low = lambda: [float(z) for z in (lambda s: (s.min(), np.mean([s[r.dom == r.ix[b]].min() for b in tl if (r.dom == r.ix[b]).any()])))(r.skin(P)[0, :, 2])]; tries = [(low()[1], keep)]
        for most in (15.0, 12.0, 9.0, 6.5, 4.5, 3.0, 2.0):                    # gently enough that no part of it digs itself in
            for skip in range(3):
                P.Q.update({b: q.copy() for b, q in keep.items()}); lay(r, P, [tl[skip:]], most); a, b_ = low()
                if a >= -0.012 * self.h: tries.append((b_ - a, {b: P.Q[b].copy() for b in tl}))
        P.Q.update(min(tries, key=lambda t: t[0])[1]); P.off[0, 2] -= low()[0]; return P

    def death(self):
        a = self.a.get("death", {}); N = a.get("N", 78); F = N + 1; side = a.get("side", 1); roll = a.get("roll", 84) * side; h = self.h; f0, f1 = int(N * a.get("t0", 0.24)), int(N * a.get("t1", 0.74)); x = np.arange(F, dtype=float); u = x / N
        E = self.body(1, {k: v for k, v in a.get("limp", {}).items()}); lg = []
        for id_, l in self.rig.legs.items():
            nm = l["bones"]; front = id_.startswith("front"); under = (id_[-1] == "l") == (side < 0); q = a.get("legs", {}).get(("front" if front else "rear") + ("_under" if under else "_over"), (18, -10, 12, 20) if under else (-14, 14, -6, 24)); y = 1 if id_[-1] == "l" else -1; E.Q[nm[0]] = turn(q[0], 0, y * (q[4] if len(q) > 4 else a.get("splay", -4))); E.Q[nm[1]] = turn(q[1]); E.Q[nm[2]] = turn(q[2]); E.Q[nm[3]] = turn(q[3]); lg.append(nm)
        if not any("upperarm_l" in l for l in lg) and "upperarm_l" in self.rig.ix: lg += [[b + "_" + s for b in ("upperarm", "forearm", "hand")] for s in "lr"]
        lg += a.get("chains", []); self.settle(E, roll, side, lg, limit=a.get("limit", 40)); q0 = {"jaw": [(0, 0), (f0, 24), (f1, 16), (N, 9)], "np": [(0, 0), (f0 * 0.6, -16), (f0 * 1.5, 8), (N, 0)], "hp": [(0, 0), (f0 * 0.6, -14), (f0 * 1.5, 14), (N, 0)], "pz": [(0, 0), (f0 * 0.5, -0.02), (f0, -0.10), (f1, -0.42), (N, -0.42)], "pr": [(0, 0), (f0 * 0.7, -4 * side), (f1, 26 * side), (N, 26 * side)], "py": [(0, 0), (f0 * 0.7, 0.03 * side), (f1, -0.12 * side), (N, -0.12 * side)], "tw": [(0, 0), (f0, 16 * side), (f1, -10 * side), (N, 0)], "sp": [(0, 0), (f0, 4), (N, 0)]}
        q0.update(a.get("keys", {})); t = {k: key(F, [(p, v) for p, v in r]) for k, r in q0.items()}; P = self.body(F, t); self.done(P, self.feet0(F)); w = np.clip((x - f0) / (f1 - f0), 0, 1); w = w * w * (1.0 + 0.6 * (1 - w)) / 1.0; w = np.clip(w, 0, 1); w = np.where(w > 0.999, 1, w); fall = w; out = Pose(F); sh = {}
        for b in self.rig.names:
            if b == "root": continue
            lag = 0.0
            if b.startswith("tail"): lag = 0.10 + 0.05 * (int(b[-2:]) - 1)
            elif b.startswith("neck"): lag = 0.10 + 0.05 * (int(b[-2:]) - 1)
            elif b in ("head", "jaw"): lag = 0.28
            wb = np.clip((x - f0 - lag * (f1 - f0)) / ((f1 - f0) * (1.0)), 0, 1); wb = np.where(wb < 1, wb ** 1.7, 1); A0 = P.Q.get(b, np.broadcast_to(R3, (F, 3, 3))); B0 = np.broadcast_to(E.Q.get(b, R3[None])[0], (F, 3, 3))
            if b == "jaw": B0 = np.broadcast_to(turn(9 - self.a.get("gape", 0))[0], (F, 3, 3))
            out.Q[b] = blend(A0, B0, wb)
        b1 = np.interp(x, [f1, f1 + 0.05 * N, f1 + 0.11 * N], [0, 1, 0]) * (x > f1); out.Q["pelvis"] = out.Q["pelvis"] @ turn(0, 0, 0); out.off = P.off.copy(); out.off[:, 1] = P.off[:, 1] * (1 - fall) + fall * (-side * a.get("throw", 0.55) * h); out.off[:, 0] = P.off[:, 0] * (1 - fall) + fall * a.get("fwd", 0.05) * h; out.off[:, 2] = P.off[:, 2]
        lo = self.rig.skin(out)[:, :, 2].min(1); on = np.clip((x - f0 * 0.6) / (f0 * 0.4), 0, 1); out.off[:, 2] -= np.where(lo < 0, lo, lo * on); out.loop = False; out.end = E; return out


# ================================================================================================ what each does
def clips_of(M):
    a = M.a; out = {"Idle": M.idle()}
    if "graze" in a: out["Graze"] = M.graze()
    out["Walk"] = M.gait(False)
    if "run" in a: out["Run"] = M.gait(True)
    for n, f in a["acts"].items(): out[n] = f(M)
    out["Death"] = M.death(); return out
