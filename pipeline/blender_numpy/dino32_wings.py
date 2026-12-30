"""dino32_wings.py: the Pteranodon's clips (dino32_acts.py's anim_of asks for them): on the ground it stands and walks on its knuckles, the long fingers
folded back and up beside it, their hide gathered along them by the `sheet_*` bones (each lies across the wing from the arm to the trailing edge and
turns along the finger as the wing shuts, as a fan's); in the air it glides and beats. The clips in the air are at the standing height of the hips:
their lowest point is told and not judged (P.air)."""
import math
import numpy as np
from dino32_move import R3, turn, rx, rz, app, nrm, frame, sm, key, blend, Pose

ARM = ["upperarm", "forearm", "hand", "wing_01", "wing_02", "wing_03"]
MIR = np.diag([1.0, -1.0, 1.0])
W = lambda *b: dict(bones=list(b))


class Wings:
    def __init__(self, mk):
        self.mk = mk; self.rig = r = mk.rig; self.h = mk.h; self.g = getattr(mk.A, "grown", 1.0); ix = r.ix; self.d0, self.n0 = {}, {}
        for b in ARM + ["sheet_01", "sheet_02", "sheet_03", "sheet_04", "thigh", "shin", "meta", "foot"]:
            i = ix[b + "_l"]; d = nrm(r.T[i] - r.H[i]); n = np.array([0, 0, 1.0]) if b.startswith(("upper", "fore", "hand", "wing", "sheet")) else np.array([0, 1.0, 0]); self.d0[b] = d; self.n0[b] = nrm(n - d * (n @ d))
        H = lambda b: r.H[ix[b + "_l"]]; self.L1 = np.linalg.norm(H("forearm") - H("upperarm")); self.L2 = np.linalg.norm(H("hand") - H("forearm")); self.L3 = np.linalg.norm(H("wing_01") - H("hand"))

    def aim(self, P, sides):
        """sides: {"l": {bone: (way (F, 3), normal (F, 3))}, "r": ...}, all given as for the left side, in the world's axes: written as the bones' own turns"""
        r = self.rig; ix = r.ix; G, _ = r.fk(P); done = {}
        for sd, D in sides.items():
            for b, (d, n) in D.items():
                d = np.broadcast_to(np.asarray(d, float), (P.F, 3)); n = np.broadcast_to(np.asarray(n, float), (P.F, 3)); g = frame(d, n) @ frame(self.d0[b], self.n0[b]).T
                if sd == "r": g = MIR @ g @ MIR
                nm = b + "_" + sd; pr = r.names[r.par[ix[nm]]]; gp = done.get(pr, G[ix[pr]]); P.Q[nm] = np.swapaxes(gp, 1, 2) @ g; done[nm] = g
        return P

    def shut(self, P, kn, open_=0.0):
        """the arms on the ground: kn[side] (F, 3) where the knuckles stand (as for the left side), the fingers folded back; open_: 0 shut, 1 half raised"""
        r = self.rig; F = P.F; G, p = r.fk(P); o = np.broadcast_to(np.asarray(open_, float), (F,))[:, None]; sides = {}
        for sd in "lr":
            s = p[r.ix["upperarm_" + sd]].copy(); s = s * [1, 1 if sd == "l" else -1, 1]; k = kn[sd]; mt = nrm(np.array([0.16, 0.10, 1.0])) * self.L3; wr = k + mt; v = wr - s; D = np.linalg.norm(v, axis=1); lim = (self.L1 + self.L2) * 0.985; over = np.maximum(D / (self.L1 + self.L2), 0); P.over = np.maximum(P.over, over); D2 = np.minimum(D, lim); u = v / D[:, None]
            pole = np.array([-0.80, 0.55, 0.12]); pole = nrm(pole - u * (u @ pole)[:, None]); x = (self.L1 ** 2 + D2 ** 2 - self.L2 ** 2) / (2 * D2); y = np.sqrt(np.maximum(self.L1 ** 2 - x ** 2, 0)); el = s + u * x[:, None] + pole * y[:, None]; out = np.array([0.15, 1.0, 0.15])
            d2 = nrm(wr - el); f1 = nrm(np.array([-0.60, 0.13, 0.79]) * (1 - o) + np.array([-0.30, 0.55, 0.78]) * o); f2 = nrm(np.array([-0.78, 0.02, 0.62]) * (1 - o) + np.array([-0.55, 0.50, 0.66]) * o); f3 = nrm(np.array([-0.93, -0.07, 0.36]) * (1 - o) + np.array([-0.86, 0.30, 0.42]) * o); nn = np.array([0.0, 1.0, 0.0]) + 0 * f1; lie = lambda d, n, a: nrm(d * math.cos(math.radians(a)) + np.cross(n, d) * math.sin(math.radians(a)))
            hip = np.array([-20.0, 11.0, 62.0]) * self.g; sides[sd] = {"upperarm": (nrm(el - s), out), "sheet_01": (nrm(hip - el), out), "forearm": (d2, out), "sheet_02": (nrm(k + f1 * 74.0 * self.g - (el + wr) / 2), out), "hand": (-nrm(mt), out), "wing_01": (f1, nn), "sheet_03": (lie(f1, nn, 7), nn), "wing_02": (f2, nn), "sheet_04": (lie(f2, nn, 6), nn), "wing_03": (f3, nn)}
        P.elbow = sides; return self.aim(P, sides)

    def stand(self, F):
        """the knuckles' places at rest, as for the left side"""
        return {sd: np.tile(np.array([0.43 * self.h, 0.31 * self.h, 6.9 * self.g]), (F, 1)) for sd in "lr"}

    def spread(self, P, roll=0.0, bend=0.0, tip=0.0, sweep=0.0, fold=0.0, twist=0.0, trail=0.0):
        """the wings out, turned from their rest in the chest's axes: roll up +, bend the forearm's more, tip the fingers', sweep back the arm, fold the fingers
        back, twist the leading edge down, trail the hind edge up; each a number, a track, or a pair for left and right"""
        F = P.F; T = lambda v, i: np.broadcast_to(np.asarray(v[i] if isinstance(v, tuple) else v, float), (F,))
        for i, (sd, y) in enumerate((("l", 1), ("r", -1))):
            ro, be, ti, sw, fo, tw, tr = [T(v, i) for v in (roll, bend, tip, sweep, fold, twist, trail)]; P.Q["upperarm_" + sd] = turn(tw * 0.6, y * sw, y * ro); P.Q["forearm_" + sd] = turn(tw * 0.4, -y * sw * 0.8, y * be); P.Q["hand_" + sd] = turn(0, y * fo * 0.25, y * ti * 0.3)
            P.Q["wing_01_" + sd] = turn(0, y * fo * 0.45, y * ti * 0.5); P.Q["wing_02_" + sd] = turn(0, y * fo * 0.2, y * ti * 0.35); P.Q["wing_03_" + sd] = turn(0, y * fo * 0.1, y * ti * 0.35)
            for k, s in (("sheet_01", 0.6), ("sheet_02", 0.9), ("sheet_03", 1.0), ("sheet_04", 1.0)): P.Q[k + "_" + sd] = turn(tr * s, 0, 0)
        return P

    def trail_legs(self, P, sway=0.0):
        """the legs held out behind in the air"""
        s = np.broadcast_to(np.asarray(sway, float), (P.F,)); z = lambda a: np.stack([np.full(P.F, a[0]), np.full(P.F, a[1]), a[2] + s * 0.06], 1)
        return self.aim(P, {sd: {"thigh": (z((-0.80, 0.30, -0.42)), (0, 1, 0)), "shin": (z((-0.96, 0.05, -0.16)), (0, 1, 0)), "meta": (z((-0.99, 0.02, 0.02)), (0, 1, 0)), "foot": (z((-0.97, 0.02, -0.22)), (0, 1, 0))} for sd in "lr"})


GROUND = dict(pp=-10, np=-3, hp=7)
AIR = dict(pp=0, sp=2, np=40, nc=-10, hp=-52)


def ground(WG, F, keys=None, N=None, steps=(), hit=None, weapon=None, open_=0.0, loop=False, hands=None):
    mk = WG.mk; t = {k: np.full(F, float(v)) for k, v in GROUND.items()}
    for k, v in (keys or {}).items(): t[k] = t.get(k, 0.0) + (key(F, [(0, 0)] * (v[0][0] > 0) + list(v) + [(F - 1, 0)] * (v[-1][0] < F - 1)) if isinstance(v, list) else v)
    t["loop"] = loop; P = mk.body(F, t); feet = mk.feet0(F); P.moves = {i: np.zeros(F, bool) for i in feet}; kn = WG.stand(F)
    for sd, rows in (hands or {}).items(): kn[sd] = kn[sd] + np.stack([key(F, [(r[0], r[i]) for r in rows]) * WG.h for i in (1, 2, 3)], 1)
    mk.done(P, feet); WG.shut(P, kn, open_); P.loop = loop; P.hit = hit; P.weapon = weapon
    if loop: P.still = True; del P.moves
    return P


def idle(WG):
    N = 150; F = N + 1; w = lambda *s: WG.mk.waves(F, s); L = 20
    return ground(WG, F, dict(pz=0.006 * w((4, 1, 0)), py=w((1, 0.012, 0.1)), pp=0.7 * w((4, 1, 0.1)), sp=-0.6 * w((4, 1, 0.05)), nw=L * w((1, 0.8, 0), (2, 0.35, 0.15)), hw=0.6 * L * w((1, 0.8, 0.95), (2, 0.45, 0.1)), np=5 * w((1, 0.6, 0.3), (2, 0.4, 0.05)), hp=-4 * w((1, 0.6, 0.3), (2, 0.4, 0.05)), hr=5 * w((1, 0.7, 0.2), (3, 0.3, 0.4)), tw=12 * w((1, 1, 0.3)), jaw=np.maximum(0, 1.5 + 2 * w((3, 1, 0.2)))), loop=True)


def walk(WG):
    """the hind feet by mk.gait, the knuckles a quarter of a stride behind them, on the same ground"""
    mk = WG.mk; P = mk.gait(False); I = P.info; F = P.F; N = I["N"]; S = I["stride"]; d = I["duty"]; u0 = np.arange(F) / N; kn = WG.stand(F); slide = 0
    for sd, ph in (("l", 0.27), ("r", 0.77)):
        u = (u0 + 1 - ph) % 1.0; st = u < d; s = u / d; w = np.clip((u - d) / (1 - d), 0, 1); half = 0.5 * S * d; m = -S * (1 - d); h00, h10, h01, h11 = 2 * w ** 3 - 3 * w ** 2 + 1, w ** 3 - 2 * w ** 2 + w, -2 * w ** 3 + 3 * w ** 2, w ** 3 - w ** 2; kn[sd][:, 0] += np.where(st, half - S * d * s, h00 * -half + h10 * m + h01 * half + h11 * m); kn[sd][:, 2] += np.where(st, 0, 0.16 * WG.h * np.sin(np.pi * w) ** 1.4)
    WG.shut(P, kn); G, p = WG.rig.fk(P); v = I["speed"] / 30
    for sd, ph in (("l", 0.27), ("r", 0.77)):
        u = (u0 + 1 - ph) % 1.0; q = p[WG.rig.ix["wing_01_" + sd]][:, 0] + v * np.arange(F); on = u < d - 1e-6; i = np.nonzero(on[1:] & on[:-1])[0]; slide = max(slide, float(np.abs(np.diff(q))[i].max()))
    P.extra = dict(knuckles_slip_cm_a_frame=round(slide, 3)); return P


def glide(WG):
    N = 90; F = N + 1; w = lambda *s: WG.mk.waves(F, s); t = dict(loop=True, **AIR); t["pr"] = 3.5 * w((1, 1, 0)); t["pz"] = 0.02 * w((1, 1, 0.2)); t["pp"] = 1.5 * w((1, 1, 0.3)); t["nw"] = 7 * w((1, 1, 0.1)); t["hw"] = 6 * w((1, 1, 0.05)); t["hr"] = -3 * w((1, 1, 0)); t["tw"] = 5 * w((1, 1, 0.4)); P = WG.mk.body(F, t)
    WG.spread(P, roll=(5 + 1.5 * w((1, 1, 0.5), (3, 0.4, 0)), 5 - 1.5 * w((1, 1, 0.5), (3, 0.4, 0.2))), bend=-3, tip=(-7 + 2.0 * w((3, 1, 0)), -7 + 2.0 * w((3, 1, 0.1))), sweep=2, fold=8, twist=2, trail=(3 + 2 * w((5, 1, 0)), 3 + 2 * w((5, 1, 0.3)))); WG.trail_legs(P, w((2, 1, 0))); P.loop = True; P.air = True; return P


def beat(F, N, k=1.0):
    """one beat's tracks: down in the first half, the fingers folded in on the way up"""
    u = np.arange(F) / N; c = lambda ph: np.cos(2 * np.pi * (u - ph)); s = lambda ph: np.sin(2 * np.pi * (u - ph)); up = np.clip(-s(0), 0, 1) ** 1.2
    return dict(roll=6 + 30 * k * c(0.0), bend=-4 + 9 * k * c(0.10) - 10 * up, tip=-4 + 13 * k * c(0.17), sweep=3 - 6 * s(0.0), fold=8 + 24 * up, twist=2 + 9 * s(0.02), trail=3 + 13 * s(0.06)), c, s


def flap(WG, N=26):
    F = N + 1; q, c, s = beat(F, N); t = dict(loop=True, **AIR); t["pz"] = -0.10 * c(0.08); t["px"] = 0.02 * s(0); t["pp"] = -3 + 3 * c(0.2); t["np"] = AIR["np"] + 5 * c(0.12); t["hp"] = AIR["hp"] + 3 - 7 * c(0.14); t["tp"] = 5 * c(0.3); P = WG.mk.body(F, t); WG.spread(P, **q); WG.trail_legs(P, c(0.35) * 1.5); P.loop = True; P.air = True; return P


def snap(WG, N=26, hit=13):
    """a snap of the beak on the wing: one beat with the neck thrown down and forward"""
    F = N + 1; q, c, s = beat(F, N, 1.1); t = {k: np.full(F, float(v)) for k, v in AIR.items()}; K = lambda *r: key(F, [(0, 0)] + list(r) + [(N, 0)]); t["pz"] = -0.10 * c(0.08) + K((8, 0.08), (hit, -0.12)); t["px"] = 0.02 * s(0) + K((7, -0.10), (hit, 0.22)); t["pp"] = -3 + 3 * c(0.2) + K((7, -10), (hit, 14)); t["np"] = t["np"] + 5 * c(0.12) + K((7, -34), (hit, 20)); t["hp"] = t["hp"] + 3 - 7 * c(0.14) + K((7, 24), (hit, -8)); t["jaw"] = K((7, 14), (hit - 3, 26), (hit, 1)); t["tp"] = 5 * c(0.3); P = WG.mk.body(F, t); WG.spread(P, **q); WG.trail_legs(P, c(0.35) * 1.5); P.loop = False; P.air = True; P.hit = hit; P.weapon = W("head", "jaw"); return P


def death(WG):
    """on the ground: the arms give, it goes down on its chest and lies with the neck out and the wings half open on the ground"""
    mk = WG.mk; N = 60; F = N + 1; A0 = ground(WG, F, dict(pz=[(10, 0.02), (20, -0.10), (N, -0.10)], pp=[(8, -8), (20, 4), (N, 4)], np=[(8, -20), (18, 6), (N, 6)], hp=[(8, 14), (18, 6), (N, 6)], jaw=[(8, 24), (26, 18), (N, 8)], nw=[(20, 12), (N, 12)])); E = mk.body(1, dict(dict(pp=6, sp=4, np=58, nc=-10, nw=16, hp=-44, hw=10, hr=16, tp=4), **getattr(mk.A, "limp", {}))); E.off[0] = [0.10 * WG.h, 0.05 * WG.h, -0.7 * WG.h]
    a = lambda *v: nrm(np.array(v, float)); up = np.array([0, 0, 1.0]); L = {"upperarm": (a(-0.45, 0.88, -0.06), up), "sheet_01": (a(-0.95, 0.20, -0.05), up), "forearm": (a(0.72, 0.69, -0.05), up), "sheet_02": (a(-0.90, 0.05, 0), up), "hand": (a(0.25, 0.97, 0), up), "wing_01": (a(-0.62, 0.78, 0), up), "sheet_03": (a(-0.97, 0.20, 0), up), "wing_02": (a(-0.86, 0.51, 0), up), "sheet_04": (a(-0.97, 0.10, 0), up), "wing_03": (a(-0.95, 0.30, 0), up)}
    R_ = dict(L); R_["upperarm"] = (a(-0.75, 0.62, 0.05), up); R_["forearm"] = (a(0.50, 0.86, -0.12), up); R_["hand"] = (a(-0.05, 1.0, 0), up); R_["wing_01"] = (a(-0.86, 0.5, 0), up); R_["wing_02"] = (a(-0.96, 0.27, 0), up); R_["wing_03"] = (a(-0.99, 0.14, 0), up); R_["sheet_03"] = (a(-0.98, -0.1, 0), up); R_["sheet_04"] = (a(-1, 0, 0), up)
    WG.aim(E, {"l": L, "r": R_}); lg = lambda k: {"thigh": (a(-0.35 * k, 0.92, -0.05), up), "shin": (a(-0.93, 0.35 * k, -0.04), up), "meta": (a(-0.98, 0.2, 0), up), "foot": (a(-0.95, 0.3, 0), up)}
    for b in ("thigh", "shin", "meta", "foot"): WG.n0[b] = nrm(np.array([0, 0, 1.0]) - WG.d0[b] * WG.d0[b][2]) if abs(WG.d0[b][2]) < 0.9 else nrm(np.array([1.0, 0, 0]) - WG.d0[b] * WG.d0[b][0])
    WG.aim(E, {"l": lg(1.0), "r": lg(0.6)}); rig = WG.rig; S = rig.skin(E)[0]; body = np.isin(rig.dom, [rig.ix[b] for b in ["pelvis"] + mk.nm["spine"]]); E.off[0, 2] -= S[body, 2].min()
    # the neck and the head let down until they lie, the fingers' ends too
    lay(rig, E, [mk.nm["neck"] + ["head"], mk.nm["tail"], ["upperarm_l", "forearm_l", "hand_l", "wing_01_l", "wing_02_l", "wing_03_l"], ["upperarm_r", "forearm_r", "hand_r", "wing_01_r", "wing_02_r", "wing_03_r"], ["thigh_l", "shin_l", "meta_l", "foot_l"], ["thigh_r", "shin_r", "meta_r", "foot_r"]])
    for _ in range(3): lay(rig, E, [[f"sheet_0{k}_{sd}"] for sd in "lr" for k in (1, 2, 3, 4)])
    if getattr(mk.A, "limp", None):                                        # a deep or a crested head is lower than its beak's end: the neck comes up until the head is out of the ground
        hd = np.isin(rig.dom, [rig.ix[b] for b in ("head", "jaw") if b in rig.ix]); c, s = math.cos(math.radians(2)), math.sin(math.radians(2)); up2 = np.array([[c, 0, -s], [0, 1, 0], [s, 0, c]])
        for _ in range(40):
            if rig.skin(E)[0][hd, 2].min() > -0.01 * WG.h: break
            for b in mk.nm["neck"][:2]: G, _p = rig.fk(E); i = rig.ix[b]; E.Q[b] = (G[rig.par[i]][0].T @ up2 @ G[i][0])[None]
    x = np.arange(F, dtype=float); out = Pose(F); f0, f1 = 13, 38
    for b in rig.names:
        if b == "root": continue
        lag = 0.25 if b.startswith("wing") else 0.12 if b.startswith(("hand", "sheet", "neck")) else 0.3 if b == "head" else 0.0; w = np.clip((x - f0 - lag * (f1 - f0)) / (f1 - f0), 0, 1); w = np.where(w < 1, w ** 1.6, 1.0); out.Q[b] = blend(A0.Q.get(b, np.broadcast_to(R3, (F, 3, 3))), np.broadcast_to(E.Q.get(b, R3[None])[0], (F, 3, 3)), w)
    w = np.clip((x - f0) / (f1 - f0), 0, 1) ** 1.7; out.off = A0.off * (1 - w)[:, None] + E.off[0] * w[:, None]; S = rig.skin(out)[:, :, 2].min(1); on = np.clip((x - 8) / 5, 0, 1); out.off[:, 2] -= np.where(S < 0, S, S * on); out.loop = False; out.end = E; return out


def lay(rig, P, chains, most=45.0):
    """each bone turned, from the body out, until its far end rests on the ground (or comes up out of it), by `most` degrees at most on its way down"""
    for ch in chains:
        for b in ch:
            i = rig.ix[b]; kids = [j for j in range(len(rig.names)) if j == i]; v = np.nonzero(rig.W[:, kids].sum(1) > 0.4)[0]
            if len(v) < 6: v = np.argsort(-rig.W[:, i])[:20]
            G, p = rig.fk(P); g = G[i][0]; h = p[i][0]; q = rig.V[v] - rig.H[i]; e = rig.T[i] - rig.H[i]; t = q @ e / (e @ e); q = q[t >= min(0.4, np.percentile(t, 60))]; d = nrm(app(g, e)); ax = np.cross(d, [0, 0, 1.0]); ln = np.linalg.norm(ax)
            if ln < 0.05: continue
            ax /= ln; K = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]]); rot = lambda a: R3 + math.sin(a) * K + (1 - math.cos(a)) * K @ K; low = lambda a: float((app(rot(a) @ g, q) + h)[:, 2].min()); m0 = low(0); s = 1 if low(0.02) < m0 else -1; best = 0.0
            for a in np.radians(np.arange(0.5, most if m0 > 0 else 45.0, 0.5)):
                if m0 > 0:
                    if low(s * a) <= 0: best = s * a; break
                    best = s * a
                else:
                    best = -s * a
                    if low(-s * a) >= 0: break
            P.Q[b] = (G[rig.par[i]][0].T @ rot(best) @ g)[None]


def clips(mk):
    WG = Wings(mk); G = lambda N, k, **o: ground(WG, N + 1, k, **o); step = {"r": [(0, 0, 0, 0), (4, 0, 0, 0), (8, 0.12, 0, 0.12), (12, 0.24, 0, 0), (20, 0.24, 0, 0), (24, 0.12, 0, 0.10), (28, 0, 0, 0), (30, 0, 0, 0)]}
    out = {"Idle": idle(WG), "Walk": walk(WG), "Glide": glide(WG), "Flap": flap(WG)}
    out["Attack1"] = G(30, dict(px=[(6, -0.10), (12, 0.16), (17, 0.12), (30, 0)], pz=[(6, 0.02), (12, -0.10), (30, 0)], pp=[(6, -7), (12, 12), (30, 0)], np=[(6, -20), (12, 34), (18, 18), (30, 0)], hp=[(6, 14), (12, -26), (18, -10), (30, 0)], jaw=[(6, 14), (10, 24), (12, 1), (30, 0)], tp=[(12, -8), (30, 0)]), hit=12, weapon=W("head", "jaw"), hands=step)
    out["Attack2"] = snap(WG); out["Call"] = G(57, dict(pz=[(8, -0.03), (16, 0.03), (40, 0.03), (57, 0)], np=[(8, 8), (16, -22), (40, -20), (57, 0)], hp=[(8, 6), (16, -26), (40, -22), (57, 0)], jaw=[(7, 2), (15, 26), (22, 12), (28, 25), (34, 12), (40, 22), (48, 2), (57, 0)], hw=[(16, 6), (28, -8), (40, 6), (57, 0)]), open_=key(58, [(0, 0), (8, 0), (17, 0.8), (40, 0.75), (57, 0)]))
    out["Hit"] = G(18, dict(px=[(4, -0.10), (18, 0)], pz=[(4, -0.07), (18, 0)], pp=[(4, -6), (9, 2), (18, 0)], np=[(3, -16), (8, 8), (18, 0)], hp=[(3, 12), (8, -8), (18, 0)], hr=[(4, 12), (10, -6), (18, 0)], jaw=[(4, 20), (18, 0)], nw=[(4, 12), (18, 0)])); out["Death"] = death(WG); return out


def anim(A): return dict(gape=7, walk=dict(fr=0.12, duty=0.64, lift=0.12, tw=6, nod=3, narrow=0.95, sway=0.02, pyw=3, bob=0.012, lean=GROUND["pp"], np=GROUND["np"], hp=GROUND["hp"], droop=40, reach=0.9, stride=0.95), clips=clips)
