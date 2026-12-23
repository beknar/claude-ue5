"""A new path for the Warlock's three old sword cuts (the user's of 2026-12-22: her right wrist narrowed to a point in Slash1 to 3
and turned over several times, her thumb was not round the hilt: "find a new movement path that doesn't require weapon rotation and
thus doesn't require wrist rotation"). In Blender and the three.js viewer only: the game keeps its clips.

The clips aimed the blade first (darkcaster_clips.py's "blade") and left the wrist to follow: it twisted through 187 to 340 degrees
with the forearm's twist bone still, so the skin at the wrist wound up to 30 % of its width. With an untwisted wrist the held sword
lies in the plane her elbow bends in, square to the forearm. So here a cut is a swing in one plane: the plane (its lean to her right
and its yaw), the upper arm's angle in it, the elbow's bend, and the hand tipped in that same plane (its deviation: the blade 90
degrees off the forearm at none, 60 at 30 degrees). The wrist has no twist and no flexion at any time, and the sword never turns
about its own length but by the plane's own slow turn.

Angles are read in the plane: 0 her front, 90 up (leaned to her right by `lean`), 180 her back, -90 down. The elbow folds, and the
blade lies, toward the greater angle. The torso, the legs, the head and the left arm stay the clip's.

The collarbone comes forward and lifts with the arm, and the paths keep the upper arm from crossing her chest: a first version cut flat
across to her left with the collarbone still, and bent her shoulder unnaturally (the user's of 2026-12-22, Slash1 at 0.62 s). Each
record says how far the shoulder goes.

Her grip: the fingers closed on the hilt until their skin touches it, the thumb laid round it from the other side, above the index
finger (a pose of the hand's own bones, the same at every key), from another clip's hand (--grip_from) as the start.

  blender -b -P anim_slash_fix.py -- <export dir> <Hero> <clip file name> <out dir> [--mesh <mesh.glb>] [--weapon Sword]
          [--grip_from <clip>] [--record <json>]
(numpy only besides anim30_measure and anim_elbow_fix: Blender's Python runs it. The game is not touched.)"""
import argparse, json, math, os, struct, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M
from anim_elbow_fix import Arm, unit, rot3, m2q, turn_of

RATE = 96                    # (written keys a second)
DEV_LO = -30.0               # (degrees: the hand tipped toward the blade, a wrist's own limit)
COLLAR = (20.0, 12.0, 28.0)  # (degrees the collarbone comes forward, goes back and lifts, at most, with the arm)
HILT_R = (1.45, 1.65)        # (cm: the hilt's radius under the fingers, and under the thumb nearer the guard)
# each clip's keys: seconds, the plane's lean to her right, its yaw to her right, the upper arm's angle, the elbow's bend, the hand's
# deviation. The first and the last are her ready stance, the same in all three.
READY = (-22.0, 4.0, -96.0, 26.0, -20.0)
PATHS = {
    "AS_DarkCaster_Slash1": [(0.0,) + READY, (0.14, 10.0, 30.0, -30.0, 62.0, -14.0), (0.28, 50.0, 12.0, 50.0, 62.0, -4.0),
                             (0.345, 48.0, 12.0, 20.0, 48.0, -10.0), (0.42, 28.0, 2.0, -28.0, 20.0, -22.0), (0.50, 14.0, -16.0, -48.0, 15.0, -27.0),
                             (0.62, 2.0, -34.0, -58.0, 15.0, -29.0), (0.84, -12.0, -12.0, -62.0, 26.0, -24.0), (1.083,) + READY],
    "AS_DarkCaster_Slash2": [(0.0,) + READY, (0.33, 10.0, 12.0, 54.0, 66.0, -4.0), (0.41, 5.0, 8.0, 18.0, 46.0, -10.0),
                             (0.50, -2.0, 0.0, -42.0, 14.0, -26.0), (0.72, -14.0, 0.0, -64.0, 15.0, -29.0), (1.208,) + READY],
    "AS_DarkCaster_Slash3": [(0.0,) + READY, (0.28, -30.0, 6.0, -146.0, 78.0, -30.0), (0.335, -22.0, 2.0, -104.0, 44.0, -30.0),
                             (0.39, -14.0, -6.0, -55.0, 9.0, -30.0), (0.60, -14.0, -6.0, -58.0, 11.0, -30.0), (1.042,) + READY],
}


def pchip(ts, vs, t):
    """a monotone cubic through the keys (no overshoot: an angle never leaves the range of the keys about it), at rest at both ends"""
    ts, vs = np.asarray(ts, float), np.asarray(vs, float); h = np.diff(ts); d = np.diff(vs) / h; m = np.zeros(len(ts))
    for k in range(1, len(ts) - 1):
        if d[k - 1] * d[k] > 0:
            w1, w2 = 2 * h[k] + h[k - 1], h[k] + 2 * h[k - 1]; m[k] = (w1 + w2) / (w1 / d[k - 1] + w2 / d[k])
    k = int(np.clip(np.searchsorted(ts, t, side="right") - 1, 0, len(ts) - 2)); u = (t - ts[k]) / h[k]; u2, u3 = u * u, u * u * u
    return float((2 * u3 - 3 * u2 + 1) * vs[k] + (u3 - 2 * u2 + u) * h[k] * m[k] + (3 * u2 - 2 * u3) * vs[k + 1] + (u3 - u2) * h[k] * m[k + 1])


def basis(line, hinge):
    """an orthonormal frame from a bone's line and the hinge across it"""
    x = unit(line); z = unit(hinge - x * (hinge @ x)); return np.stack([x, np.cross(z, x), z], 1)


class Swing:
    def __init__(self, body, arm):
        self.b, self.a = body, arm; R = body.world_rest; ix = body.index
        S, E, H = (R[i][:3, 3] for i in (arm.ua, arm.la, arm.hd)); U0, F0 = M._rot3(R[arm.ua]), M._rot3(R[arm.la]); hg = U0 @ arm.hinge
        self.Lu, self.Lf = float(np.linalg.norm(E - S)), float(np.linalg.norm(H - E))
        self.BU, self.BF, self.BH = basis(E - S, hg).T @ U0, basis(H - E, hg).T @ F0, basis(H - E, hg).T @ M._rot3(R[arm.hd])
        self.cl = body.parent[arm.ua]; self.chest = ix['spine_03']; self.fwd = unit(body.fwd); self.up = np.array([0.0, 1.0, 0.0]); self.right = np.cross(self.fwd, self.up)
        if self.right @ (R[arm.ua][:3, 3] - R[arm.other][:3, 3]) < 0: self.right = -self.right

    def pose(self, W, q, grip):
        """the pose W with her sword arm set by a path's five values and her hand by the grip"""
        lean, yaw, au, bend, dev = q; a = self.a; r = math.radians
        f = self.fwd * math.cos(r(yaw)) + self.right * math.sin(r(yaw)); side = self.right * math.cos(r(yaw)) - self.fwd * math.sin(r(yaw))
        u = self.up * math.cos(r(lean)) + side * math.sin(r(lean)); way = lambda d: f * math.cos(r(d)) + u * math.sin(r(d)); hg = np.cross(f, u)
        W2 = dict(W); T = self.collar(W, way(au)); a.under(W2, W, self.cl, T); W = dict(W2); S = W[a.ua][:3, 3]; E = S + way(au) * self.Lu; H = E + way(au + bend) * self.Lf
        for i, Rn, p in ((a.ua, basis(way(au), hg) @ self.BU, S), (a.la, basis(way(au + bend), hg) @ self.BF, E),
                         (a.hd, rot3(hg, dev) @ basis(way(au + bend), hg) @ self.BH, H)):
            T = np.eye(4); T[:3, :3] = Rn; T[:3, 3] = p; a.under(W2, W, i, T @ np.linalg.inv(self.rigid(W[i])))
        for i in a.tws: W2[i] = W2[a.la] @ np.linalg.inv(self.b.world_rest[a.la]) @ self.b.world_rest[i]          # (no twist: at rest)
        for i in grip: W2[i] = W2[a.hd] @ grip[i]
        return W2

    def chest_turn(self, W):
        return M._rot3(W[self.chest]) @ M._rot3(self.b.world_rest[self.chest]).T

    def collar(self, W, d):
        """the collarbone's turn for an upper arm pointing along d: brought forward (or back) and lifted with the arm, as a shoulder
        does (frozen, the whole bend fell on the shoulder's own joint: the user's of 2026-12-22, Slash1 at 0.62 s)"""
        C = self.chest_turn(W); d = C.T @ d; v = float(d @ self.fwd); e = max(0.0, (float(d @ self.up) + 0.6) / 1.6)
        lift = rot3(np.cross(self.right, self.up), COLLAR[2] * e * e * (3 - 2 * e)); bring = rot3(np.cross(self.right, self.fwd), (COLLAR[0] if v > 0 else COLLAR[1]) * v)
        T = np.eye(4); T[:3, :3] = C @ bring @ lift @ C.T; p = W[self.cl][:3, 3]; T[:3, 3] = p - T[:3, :3] @ p
        return T

    def shoulder(self, W):
        """the upper arm in her chest's frame, degrees: (raised over level, across her chest past straight ahead (- her own side),
        rolled outward about its own line from a hanging arm's)"""
        C = self.chest_turn(W); d, h = self.a.upper(W); d, h = C.T @ d, C.T @ h; k = np.cross(-self.up, d); n = float(np.linalg.norm(k))
        ref = (rot3(k, math.degrees(math.atan2(n, float(-self.up @ d)))) if n > 1e-6 else np.eye(3)) @ self.fwd; fold = np.cross(h, d)
        return (math.degrees(math.asin(np.clip(d @ self.up, -1, 1))), math.degrees(math.asin(np.clip(-d @ self.right, -1, 1))),
                math.degrees(math.atan2(float(np.cross(ref, fold) @ d), float(ref @ fold))))

    @staticmethod
    def rigid(Mt):
        T = np.eye(4); T[:3, :3] = M._rot3(Mt); T[:3, 3] = Mt[:3, 3]; return T


def close_hand(body, arm, W):
    """her fingers and thumb on the hilt: {bone: its place and turn in the hand's frame}; how far each phalanx' skin is off the hilt"""
    ix = body.index; s = arm.s; inv = np.linalg.inv(W[arm.hd]); L = {i: inv @ W[i] for i in range(len(body.nodes))}
    u, line = arm.haft[0], arm.line; R0 = np.linalg.inv(body.world_rest[arm.hd])
    kn = unit((R0 @ body.world_rest[ix[f"index_01_{s}"]])[:3, 3] - (R0 @ body.world_rest[ix[f"pinky_01_{s}"]])[:3, 3])
    jn = [body.name[j] for j in body.joints]; ibm = {n: body.ibm[k] for k, n in enumerate(jn)}; dom = body.dom
    P1 = np.c_[body.P, np.ones(len(body.P))]
    pts = lambda G, n: ((P1[dom == n] @ (G[ix[n]] @ ibm[n]).T)[:, :3] - line)
    off = lambda Q: np.linalg.norm(Q - np.outer(Q @ u, u), axis=1) * 100
    G = dict(L); out = {}
    def turned(G, chain, k, R):
        """the chain from its k-th bone on, turned by R about that bone's joint"""
        G2 = dict(G); p = G[chain[k]][:3, 3]; T = np.eye(4); T[:3, :3] = R; T[:3, 3] = p - R @ p
        for i in chain[k:]: G2[i] = T @ G[i]
        return G2
    # (the fingers: each joint opened or closed about the knuckles' line until its bone's skin touches the hilt, from the knuckle on)
    for fn in ("index", "middle", "ring", "pinky"):
        ch = [ix[f"{fn}_{j}_{s}"] for j in ("01", "02", "03") if f"{fn}_{j}_{s}" in ix]
        if len(ch) < 3: continue
        for sweep in range(4):
            for k in range(3):
                def cost(d):
                    G2 = turned(G, ch, k, rot3(kn, d)); c = 0.0
                    for j in range(k, 3):
                        Q = pts(G2, body.name[ch[j]])
                        if len(Q): c += (0.5 if j > k else 1.0) * (float(np.percentile(off(Q), 4)) - HILT_R[0]) ** 2
                    return c + 0.0004 * d * d
                ds = np.arange(-40, 41, 2.0); d = float(ds[int(np.argmin([cost(x) for x in ds]))]); G = turned(G, ch, k, rot3(kn, d))
    # (the thumb: its three bones laid round the hilt from the palm's side, a little nearer the guard than the index finger)
    ch = [ix[f"thumb_{j}_{s}"] for j in ("01", "02", "03")]; nm = [body.name[i] for i in ch]
    idx = np.concatenate([pts(G, f"index_{j}_{s}") for j in ("02", "03")]) @ u if (dom == f"index_02_{s}").any() else np.array([0.025])
    at = float(np.percentile(idx, 90)) + 0.007                                     # (metres along the hilt: the thumb's middle there)
    tip = pts(G, f"index_03_{s}").mean(0); tip = unit(tip - u * (tip @ u)); th0 = pts(G, nm[0]).mean(0); th0 = unit(th0 - u * (th0 @ u))
    sgn = 1.0 if np.cross(th0, pts(G, nm[2]).mean(0)) @ u > 0 else -1.0
    axes = lambda: [np.array(v) for v in np.eye(3)]
    def around(Q):
        """how far round the hilt from the thumb's root (degrees, the way it closes)"""
        q = Q.mean(0); q = q - u * (q @ u); return math.degrees(math.atan2(sgn * float(np.cross(th0, q) @ u), float(th0 @ q))) % 360
    fing = np.concatenate([pts(G, f"{fn}_{j}_{s}") for fn in ("index", "middle") for j in ("02", "03") if f"{fn}_{j}_{s}" in ix])
    def tcost(G2, base):
        c = 0.0
        for k, w in ((1, 1.0), (2, 1.5)):
            Q = pts(G2, nm[k])
            if not len(Q): continue
            c += 6 * w * (float(np.percentile(off(Q), 4)) - HILT_R[1]) ** 2 + 2.0 * w * ((float((Q @ u).mean()) - at) * 100) ** 2
        Q = pts(G2, nm[2])
        g = around(Q); g = g - 360 if g > 270 else g
        c += 0.004 * (g - 150.0) ** 2                                              # (its last bone on the far side, over against the palm)
        dd = np.sqrt(((Q[::3, None, :] - fing[None, ::3, :]) ** 2).sum(2)).min() * 100; c += 8 * max(0.0, 0.25 - dd) ** 2
        for k in range(3): c += 0.0006 * turn_of(M._rot3(G2[ch[k]]) @ M._rot3(base[ch[k]]).T) ** 2 * (1.0 if k == 0 else 0.25)
        return c
    base = dict(G); best = tcost(G, base)
    for step in (16.0, 8.0, 4.0, 2.0, 1.0):
        for it in range(30):
            hit = False
            for k in range(3):
                for ax in axes():
                    for sg in (-1, 1):
                        G2 = turned(G, ch, k, rot3(ax, sg * step)); c = tcost(G2, base)
                        if c < best - 1e-6: G, best, hit = G2, c, True
            if not hit: break
    rep = {n: [round(float(off(pts(G, n)).min()), 2), round(float(np.percentile(off(pts(G, n)), 50)), 2)]
           for n in sorted(set(dom)) if n.split("_")[0] in ("thumb", "index", "middle", "ring", "pinky") and n.endswith("_" + s)}
    kids = [i for i in range(len(body.nodes)) if (body.name[i] or "").split("_")[0] in ("thumb", "index", "middle", "ring", "pinky") and (body.name[i] or "").endswith("_" + s)]
    return {i: G[i] for i in kids}, {"skin_off_hilt_axis_cm (least, median)": rep, "thumb_round_deg": round(around(pts(G, nm[2])), 0), "thumb_cost": round(best, 2)}


def crossings(P, Q, X, F):
    """how many of her triangles the line from P to Q goes through"""
    v0, e1, e2 = X[F[:, 0]], X[F[:, 1]] - X[F[:, 0]], X[F[:, 2]] - X[F[:, 0]]; d = Q - P; h = np.cross(d, e2); den = (e1 * h).sum(1)
    ok = np.abs(den) > 1e-12; g = np.where(ok, 1 / np.where(ok, den, 1), 0); s = P - v0; a = g * (s * h).sum(1); q = np.cross(s, e1)
    c = g * (d * q).sum(1); t = g * (e2 * q).sum(1)
    return int((ok & (a >= 0) & (c >= 0) & (a + c <= 1) & (t >= 0) & (t <= 1)).sum())


def report(body, arm, sw, poses, ts):
    """what the user saw, measured: the wrist's width and twist, the sword's turn about its own length, how clear it is of her"""
    ix = body.index; R = body.world_rest; H0 = R[arm.hd][:3, 3]; ax = unit(H0 - R[arm.la][:3, 3]); X0 = body.rest_skin; h = (X0 - H0) @ ax * 100
    near = np.linalg.norm((X0 - H0) - np.outer(h / 100, ax), axis=1) < 0.07
    band = [np.where(arm.own & near & (h >= lo) & (h < lo + 2))[0] for lo in (-6, -4, -2, 0)]
    wid = lambda X, i, d: math.sqrt(float((lambda P: ((P - np.outer(P @ d, d)) ** 2).sum(1).mean())(X[i] - X[i].mean(0))))
    w0 = [wid(X0, i, ax) for i in band]; F = body.F[~arm.own[body.F].any(1)]; u = arm.haft[0]
    rows, roll, tips, prev, tw = [], 0.0, [], None, []
    for t, W in zip(ts, poses):
        X = body.skin(W); d = unit(W[arm.hd][:3, 3] - W[arm.la][:3, 3]); wp = M.wrist_parts(body, W, arm.s); Hr = M._rot3(W[arm.hd]); p = W[arm.hd][:3, 3]
        if prev is not None:
            D = Hr @ prev.T; v = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]]) / 2; an = turn_of(D)
            if np.linalg.norm(v) > 1e-9: roll += abs(an * float(unit(v) @ (Hr @ u)))
        prev = Hr; tw.append(wp[2]); tips.append(p + Hr @ (arm.line + u * arm.haft[1]))
        m = M.pose_measure(body, W, X=X, pin=arm.pin, sides=arm.s)
        rows.append({"t": round(float(t), 3), "width_pct": round(min(wid(X, i, d) / w for i, w in zip(band, w0)) * 100, 1), "wrist": [round(float(x), 1) for x in wp[:3]],
                     "blade": [round(float(x), 2) for x in Hr @ u], "hand": [round(float(x), 3) for x in p], "sword_clear_cm": round(arm.clear(W, X), 1),
                     "through_her": crossings(p + Hr @ arm.wx[0], p + Hr @ arm.wx[-1], X, F), "arm_in_cm": round(float(m["arms_in"][arm.s]), 2),
                     "shoulder": [round(x, 0) for x in sw.shoulder(W)]})
    tw = np.degrees(np.unwrap(np.radians(tw))); dt = float(ts[1] - ts[0]); tips = np.array(tips); sp = np.linalg.norm(np.diff(tips, axis=0), axis=1) / dt
    hs = np.linalg.norm(np.diff(np.array([r["hand"] for r in rows]), axis=0), axis=1) / dt
    wst = lambda k, fn: fn(rows, key=lambda r: r[k]); a, b, c, e = wst("width_pct", min), wst("sword_clear_cm", min), wst("arm_in_cm", max), sum(r["through_her"] > 0 for r in rows)
    return {"wrist_least_width_pct": [a["width_pct"], a["t"]], "wrist_twist_range_deg": round(float(np.ptp(tw)), 1), "sword_turn_about_itself_deg": round(roll, 0),
            "sword_clear_cm": [b["sword_clear_cm"], b["t"]], "sword_through_her_s": round(e * dt, 3), "arm_in_her_cm": [c["arm_in_cm"], c["t"]],
            "tip_fastest_m_s": [round(float(sp.max()), 1), round(float(ts[int(sp.argmax())]), 3)], "hand_fastest_m_s": [round(float(hs.max()), 1), round(float(ts[int(hs.argmax())]), 3)],
            "shoulder_raised_across_rolled_most_deg": [max(r["shoulder"][k] for r in rows) for k in range(3)],
            "tip_farthest_before_her_m": round(float(tips[:, 2].max()), 2)}, rows


def write(src, dst, body, ts, turns):
    """the clip with these bones' rotations on new keys (a bone's every other channel as it was); a key (bone, "translation") its place"""
    raw = open(src, "rb").read(); n = struct.unpack("<I", raw[12:16])[0]; J = json.loads(raw[20:20 + n]); o = 20 + n
    B = bytearray(raw[o + 8:o + 8 + struct.unpack("<I", raw[o:o + 4])[0]]); an = J["animations"][0]
    def add(arr, typ):
        arr = np.asarray(arr, "<f4")
        while len(B) % 4: B.append(0)
        J["bufferViews"].append({"buffer": 0, "byteOffset": len(B), "byteLength": arr.nbytes}); B.extend(arr.tobytes())
        acc = {"bufferView": len(J["bufferViews"]) - 1, "componentType": 5126, "count": len(arr), "type": typ}
        if typ == "SCALAR": acc["min"], acc["max"] = [float(arr.min())], [float(arr.max())]
        J["accessors"].append(acc); return len(J["accessors"]) - 1
    ti = add(ts, "SCALAR"); node = {nd.get("name"): i for i, nd in enumerate(J["nodes"])}
    chan = {(J["nodes"][c["target"]["node"]].get("name"), c["target"]["path"]): c for c in an["channels"]}
    for nm, qs in turns.items():
        nm, path = nm if isinstance(nm, tuple) else (nm, "rotation")
        qs = np.array(qs)
        for i in range(1, len(qs)):
            if path == "rotation" and qs[i] @ qs[i - 1] < 0: qs[i] = -qs[i]
        c = chan.get((nm, path))
        if c is None:
            assert nm in node, f"{nm}: no such bone in the clip"
            c = {"target": {"node": node[nm], "path": path}}; an["channels"].append(c)
        an["samplers"].append({"input": ti, "output": add(qs, "VEC4" if path == "rotation" else "VEC3"), "interpolation": "LINEAR"}); c["sampler"] = len(an["samplers"]) - 1
    while len(B) % 4: B.append(0)
    J["buffers"][0]["byteLength"] = len(B); js = json.dumps(J, separators=(",", ":")).encode(); js += b" " * (-len(js) % 4)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "wb") as fh:
        fh.write(struct.pack("<III", 0x46546C67, 2, 28 + len(js) + len(B)) + struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(B), 0x004E4942) + bytes(B))


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser(); ap.add_argument("export"); ap.add_argument("hero"); ap.add_argument("clip"); ap.add_argument("out")
    ap.add_argument("--mesh", default=""); ap.add_argument("--weapon", default="Sword"); ap.add_argument("--record", default="")
    ap.add_argument("--grip_from", default="Anim_Weapon_Shield_Attack_01_Warrior3_DarkCaster"); A = ap.parse_args(argv)
    path = PATHS[A.clip]; d = os.path.join(A.export, A.hero); src = os.path.join(d, "clips", A.clip + ".glb")
    body = M.Body(A.mesh or os.path.join(d, "mesh.glb")); clip = M.Clip(body, src, root_lock=True); arm = Arm(body, "r"); arm.hold(A.export, A.hero, A.weapon)
    G = M.Clip(body, os.path.join(d, "clips", A.grip_from + ".glb"), root_lock=True)
    grip, how = close_hand(body, arm, body.world(G.local(0.2))); print("  her grip:", json.dumps(how))
    sw = Swing(body, arm); assert abs(path[-1][0] - clip.length) < 0.01, (path[-1][0], clip.length)
    keys = np.array(path, float); keys[-1, 0] = clip.length; assert keys[:, 5].min() >= DEV_LO
    ts = np.linspace(0, clip.length, int(round(clip.length * RATE)) + 1); names = [sw.cl, arm.ua, arm.la, arm.hd] + arm.tws + sorted(grip)
    turns, poses = {body.name[i]: [] for i in names}, []
    for t in ts:
        W = body.world(clip.local(float(t))); W2 = sw.pose(W, [pchip(keys[:, 0], keys[:, j], float(t)) for j in range(1, 6)], grip); poses.append(W2)
        for i in names: turns[body.name[i]].append(m2q(M._rot3(np.linalg.inv(W2[body.parent[i]]) @ W2[i])))
    dst = os.path.join(A.out, A.hero, "clips", A.clip + ".glb"); write(src, dst, body, ts, turns)
    new = M.Clip(body, dst, root_lock=True); tm = np.linspace(0, clip.length, int(round(clip.length * 48)) + 1)
    b0, _ = report(body, arm, sw, [body.world(clip.local(float(t))) for t in tm], tm); b1, rows = report(body, arm, sw, [body.world(new.local(float(t))) for t in tm], tm)
    off = max(float(np.linalg.norm(body.world(new.local(float(t)))[arm.hd][:3, 3] - W[arm.hd][:3, 3])) for t, W in zip(ts, poses)) * 100
    print("  before:", json.dumps(b0)); print("  after: ", json.dumps(b1)); print(f"  the written clip's hand within {off:.3f} cm of the path's; wrote {dst}")
    for r in rows[::4]: print("   ", json.dumps(r))
    if A.record:
        os.makedirs(os.path.dirname(os.path.abspath(A.record)), exist_ok=True)
        json.dump({"hero": A.hero, "clip": A.clip, "weapon": A.weapon, "grip_from": A.grip_from, "keys": "seconds, the plane's lean and yaw to her right, the upper arm's angle in it, "
                   "the elbow's bend, the hand's deviation (degrees)", "path": [list(map(float, k)) for k in path], "grip": how, "before": b0, "after": b1, "rows": rows},
                  open(A.record, "w", encoding="utf-8", newline="\n"), indent=1)


if __name__ == "__main__":
    main()
