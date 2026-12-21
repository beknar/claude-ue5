"""The clips' faults solved on her skinned body, frame by frame (the list of 2026-12-19, docs/improvements30.txt; the plan
docs/improvements30_plan.md, PRs 10 to 12). The clip makers (blunt29_clips.py, weapon5_clips.py, rogue_clips.py) solve their keys against
weapon5_clips' torso, a BVH of the bones' segments; the audit (anim30_measure.py) measures the skinned arm's vertices against the posed
torso's surface and found the forearms 1 to 8 cm in her in the solved clips. Here the same module's measures run on the clip makers' own
rig in Blender (RigBody: her bones, mesh and weights as anim30_measure.Body takes them, in its frame: glTF's axes, metres), at every frame
and at the in-betweens (each bone's local turn slerped as the engine blends: 120 a second for a 30 a second clip), and each fault is
taken out where it is:
- an arm in her body: the elbow swung round the shoulder-to-wrist line (the hand and what it holds stay where they are), the least turn
  that clears it; an arm whose hand is free (a one-handed clip's empty hand) may also swing out from the shoulder;
- a wrist twisted past its range: the twist carried by the forearm (the forearm turned about its own line, the hand kept);
- a wrist past its comfortable range (rogue_clips' flexion, deviation and twist, as 868 bluntclips29 reads it in play: the
  audit's swing alone let a forearm's roll turn flexion into a deviation 40 to 60 degrees past its range): the elbow swung and the
  forearm rolled together, the hand kept;
- an elbow pinched past its share (the upper arm's thickness lost near the elbow): a free arm's elbow opened, the hand's turn kept;
- an elbow bent the wrong way about its hinge: the upper arm turned about its own line, the forearm kept;
- a bow's string in her body: the bow arm's elbow swung and the shoulders turned back (the bow kept on her hand).
Each frame's corrections are spread over its neighbours (the largest within two frames, then averaged), so a correction never pops; the
whole clip is measured again, in-betweens too, up to ROUNDS times. The limits are the audit's: the raw limit (LIMITS) or, where her own
idle, walk and run go past it (the Mage's and the Summoner's arms inside their robe and coat), her worst there plus the audit's margin.
Blender only (numpy, mathutils): imported by the clip makers."""
import math, os, sys, json
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M

RG = np.array([[1.0, 0.0, 0.0], [0.0, 0.0, 1.0], [0.0, -1.0, 0.0]])     # (Blender: Z up, -Y ahead -> glTF: Y up, +Z ahead)
MARGIN = {"arms_in": 2.0, "string_in": 2.0, "pinch": 8.0, "wrist_swing": 10.0, "wrist_twist": 10.0, "elbow_back": 10.0,
          "elbow_off": 10.0, "knee_back": 10.0, "wrist_comfort": 5.0}  # (the audit's: hero_viewer_audit30.MARGIN)
SAFE = {"arms_in": 0.3, "string_in": 0.3, "pinch": 2.0, "wrist_swing": 4.0, "wrist_twist": 4.0, "elbow_back": 3.0, "elbow_off": 4.0,
        "knee_back": 3.0, "wrist_comfort": 3.0}
ROUNDS = 8
SUB = 4                                                                # (in-betweens: 4 a frame, 120 a second)
TAG_HERO = {"Warrior3": "Warrior", "DarkCaster": "Warlock", "Rogue": "Rogue", "Caster": "Mage", "Summoner4": "Summoner",
            "MartialArtist": "MartialArtist"}


def _np(mat):
    return np.array([[mat[i][j] for j in range(len(mat[0]))] for i in range(len(mat))], float)


def basis_np(loc, q, s):
    m = np.eye(4); R = _np(q.to_matrix())
    m[:3, :3] = R * np.array([s[0], s[1], s[2]])[None, :]; m[:3, 3] = [loc[0], loc[1], loc[2]]
    return m


def rot_about(axis, ang_deg, pivot):
    a = np.asarray(axis, float); a = a / max(np.linalg.norm(a), 1e-12); t = math.radians(ang_deg)
    K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    R = np.eye(3) + math.sin(t) * K + (1 - math.cos(t)) * K @ K
    T = np.eye(4); T[:3, :3] = R; T[:3, 3] = pivot - R @ pivot
    return T


def hero_limits(tag, record=None):
    """the limits each measure is held to for a hero: the raw one, or her own idle's, walk's and run's worst plus the audit's margin"""
    base = {}
    if record is None:
        here = os.path.dirname(os.path.abspath(__file__))
        p = os.path.join(here, "..", "..", "claude_ue5", "SourceArt", "list30", "audit30_before.json")
        record = json.load(open(p, encoding="utf-8")) if os.path.exists(p) else {}
    h = (record.get("heroes") or {}).get(TAG_HERO.get(tag, tag)) or {}
    base = h.get("baseline") or {}
    L = {}
    for k, raw in M.LIMITS.items():
        L[k] = max(raw, base.get(k, 0.0) + MARGIN.get(k, 0.0)) if k in base and base.get(k, 0.0) > 0.0 else raw
    return L, base


class RigBody:
    """her rig in Blender as anim30_measure.Body (glTF's frame, metres): the bones' rest frames, the meshes' rest vertices, weights and
    faces; poses given as clip makers' frames ({bone: (loc, quat, scale)} of matrix_basis)"""

    def __init__(self, arm, meshes, cm):
        self.arm = arm
        bones = list(arm.data.bones)
        depth = lambda b: 0 if b.parent is None else 1 + depth(b.parent)
        bones.sort(key=depth)
        self.order = [b.name for b in bones]
        names = ["__top__"] + self.order
        self.idx = {n: i for i, n in enumerate(names)}
        parent = {self.idx[b.name]: (self.idx[b.parent.name] if b.parent else 0) for b in bones}
        self.par = parent
        from mathutils import Matrix
        s = 0.01 / cm; self.m_per_unit = s
        # (the top node: Blender's world (her armature's own turn and scale too) into glTF's frame in metres)
        G = np.eye(4); G[:3, :3] = RG * s
        C4 = G @ _np(arm.matrix_world); self.C4 = C4
        Ai = np.eye(4)
        self.rest_local, self.rest_local_inv, world_rest = {}, {}, {0: C4}
        t0, q0, s0 = Matrix([list(r) for r in C4]).decompose()
        rest = {0: (np.array(t0[:]), np.array([q0.x, q0.y, q0.z, q0.w]), np.array(s0[:]))}
        for b in bones:
            ml = _np(b.matrix_local); pl = _np(b.parent.matrix_local) if b.parent else np.eye(4)
            L = np.linalg.inv(pl) @ ml
            self.rest_local[b.name] = L; self.rest_local_inv[b.name] = np.linalg.inv(L)
            world_rest[self.idx[b.name]] = C4 @ ml
            t, q, sc = Matrix([list(r) for r in L]).decompose()
            rest[self.idx[b.name]] = (np.array(t[:]), np.array([q.x, q.y, q.z, q.w]), np.array(sc[:]))
        bnames = set(self.order)
        P, F, JW = [], [], []
        base = 0
        for o in meshes:
            me = o.data; Mo = np.linalg.inv(_np(arm.matrix_world)) @ _np(o.matrix_world)     # (the mesh in her armature's space)
            gname = {g.index: g.name for g in o.vertex_groups}
            co = np.array([v.co[:] for v in me.vertices], float)
            co = (np.c_[co, np.ones(len(co))] @ Mo.T)[:, :3]
            P.append((np.c_[co, np.ones(len(co))] @ C4.T)[:, :3])
            for v in me.vertices:
                ws = sorted(((g.weight, gname.get(g.group)) for g in v.groups if gname.get(g.group) in bnames and g.weight > 0.0), reverse=True)[:8]
                JW.append(ws)
            me.calc_loop_triangles()
            F.append(np.array([lt.vertices[:] for lt in me.loop_triangles], np.int64).reshape(-1, 3) + base)
            base += len(co)
        used = sorted({n for ws in JW for _, n in ws}, key=lambda n: self.idx[n])
        jpos = {n: k for k, n in enumerate(used)}
        width = max(1, max(len(ws) for ws in JW))
        Jn = np.zeros((len(JW), width), np.int64); Wt = np.zeros((len(JW), width))
        for i, ws in enumerate(JW):
            for k, (w, n) in enumerate(ws): Jn[i, k] = jpos[n]; Wt[i, k] = w
        joints = [self.idx[n] for n in used]
        ibm = np.stack([np.linalg.inv(world_rest[j]) for j in joints])
        self.body = M.Body.from_arrays(names, parent, rest, joints, ibm, np.concatenate(P), np.concatenate(F), Jn, Wt)
        self.pin = {sd: M.Pinch(self.body, sd) for sd in "lr"}
        b = self.body
        self.arm_idx = np.where(b.is_arm)[0]
        self.arm_side = b.side[b.is_arm]

    # ---- poses
    def world(self, fr):
        W = {0: self.C4}
        for n in self.order:
            i = self.idx[n]
            v = fr.get(n)
            L = self.rest_local[n] if v is None else self.rest_local[n] @ basis_np(*v)
            W[i] = W[self.par[i]] @ L
        return W

    def to_frame(self, fr, W, names):
        """the frame with these bones' bases taken from world matrices W (each bone's parent's world from W too)"""
        from mathutils import Matrix
        out = dict(fr)
        for n in names:
            i = self.idx[n]
            B = self.rest_local_inv[n] @ np.linalg.inv(W[self.par[i]]) @ W[i]
            out[n] = Matrix([list(r) for r in B]).decompose()
        return out

    def pos(self, W, n):
        return W[self.idx[n]][:3, 3].copy()


def blend(a, b, u):
    out = {}
    for n in a:
        l0, q0, s0 = a[n]; l1, q1, s1 = b[n]
        if q0.dot(q1) < 0.0: q1 = -q1
        out[n] = (l0.lerp(l1, u), q0.slerp(q1, u), s0.lerp(s1, u))
    return out


class Fixer:
    def __init__(self, rig, tag, record=None):
        self.rig = rig; self.b = rig.body
        self.limits, self.base = hero_limits(tag, record)
        self.tag = tag

    # ---- the arm's depth in her torso, one side, a pose (the torso as posed: its points, normals and their tree)
    def torso_now(self, X):
        b = self.b
        T = X[b.tidx]
        N = np.zeros_like(X)
        a_, b_, c_ = X[b.tF[:, 0]], X[b.tF[:, 1]], X[b.tF[:, 2]]
        fn = np.cross(b_ - a_, c_ - a_)
        for k in range(3): np.add.at(N, b.tF[:, k], fn)
        N = N[b.tidx]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
        try:
            from mathutils.kdtree import KDTree
            kd = KDTree(len(T))
            for i, t in enumerate(T): kd.insert(t, i)
            kd.balance()
        except ImportError:
            kd = None
        return T, N, kd

    def depth(self, Xp, torso, rest_in):
        """cm past rest and skin of points Xp (and the outward way at the deepest)"""
        T, N, kd = torso
        if kd is not None:
            nn = np.zeros((len(Xp), 4), np.int64); dist = np.zeros((len(Xp), 4))
            for j, x in enumerate(Xp):
                for k, (_, i, d_) in enumerate(kd.find_n(x, 4)): nn[j, k] = i; dist[j, k] = d_
        else:
            dist, nn = M.nearest4(T, Xp)
        d = -np.einsum("nkj,nkj->nk", Xp[:, None, :] - T[nn], N[nn]).mean(1)
        r = dist.mean(1)
        d = np.where(d > 0, np.where((d >= 0.6 * r) & (r <= 0.15), d, 0.0), d)
        d = np.maximum(d, 0.0)
        cm = (d - rest_in) * 100 - M.SKIN_CM
        k = int(np.argmax(cm)) if len(cm) else 0
        out = N[nn[k]].mean(0) if len(cm) else np.zeros(3)
        return (float(cm.max()) if len(cm) else 0.0), k, out / max(np.linalg.norm(out), 1e-9)

    def skin_rows(self, W, rows):
        b = self.b
        mats = np.stack([W[j] @ b.ibm[k] for k, j in enumerate(b.joints)])
        P = np.c_[b.P[rows], np.ones(len(rows))]
        out = np.zeros((len(rows), 3))
        for k in range(b.Jn.shape[1]):
            Mk = mats[b.Jn[rows, k]]
            out += b.W[rows, k:k + 1] * np.einsum("nij,nj->ni", Mk, P)[:, :3]
        return out

    def side_depth(self, W, s, torso):
        m = self.rig.arm_side == s
        rows = self.rig.arm_idx[m]
        if not len(rows): return 0.0, None, None
        Xp = self.skin_rows(W, rows)
        d, k, nrm = self.depth(Xp, torso, self.b.rest_in[m])
        return d, Xp[k], nrm

    # ---- whole-pose measures (the audit's)
    def measure(self, fr, extra=None):
        W = self.rig.world(fr); X = self.b.skin(W)
        m = M.pose_measure(self.b, W, X, self.rig.pin)
        if extra: m.update(extra(self, W, X))
        return m, W, X

    def excess(self, m):
        ex = M.pose_excess(m, self.limits)
        if "string_in" in m: ex["string_in"] = max(0.0, m["string_in"] - self.limits.get("string_in", 0.5))
        if "haft_in" in m: ex["haft_in"] = max(0.0, m["haft_in"] - self.limits.get("arms_in", 0.5))
        return ex

    # ---- corrections, each on a frame (its locals), returning the new frame
    def swivel(self, fr, W, s, ang):
        ua, la, h = f"upperarm_{s}", f"lowerarm_{s}", f"hand_{s}"
        S = self.rig.pos(W, ua); Hp = self.rig.pos(W, h)
        R = rot_about(Hp - S, ang, S)
        W2 = dict(W)
        W2[self.rig.idx[ua]] = R @ W[self.rig.idx[ua]]
        for n in self.descend(ua):
            W2[self.rig.idx[n]] = R @ W[self.rig.idx[n]]
        W2[self.rig.idx[h]] = W[self.rig.idx[h]]
        for n in self.descend(h): W2[self.rig.idx[n]] = W[self.rig.idx[n]]
        return W2, [ua, h]

    def roll_forearm(self, fr, W, s, ang):
        la, h = f"lowerarm_{s}", f"hand_{s}"
        E = self.rig.pos(W, la); Hp = self.rig.pos(W, h)
        R = rot_about(Hp - E, ang, E)
        W2 = dict(W)
        W2[self.rig.idx[la]] = R @ W[self.rig.idx[la]]
        for n in self.descend(la): W2[self.rig.idx[n]] = R @ W[self.rig.idx[n]]
        W2[self.rig.idx[h]] = W[self.rig.idx[h]]
        for n in self.descend(h): W2[self.rig.idx[n]] = W[self.rig.idx[n]]
        return W2, [la, h]

    def roll_upperarm(self, fr, W, s, ang, ua=None, la=None):
        """the upper arm (or thigh) turned about its own line, the forearm (or calf) and what it carries kept where they were: the
        elbow's (knee's) hinge turned to the bend"""
        ua, la = ua or f"upperarm_{s}", la or f"lowerarm_{s}"
        S = self.rig.pos(W, ua); E = self.rig.pos(W, la)
        R = rot_about(E - S, ang, S)
        W2 = dict(W)
        W2[self.rig.idx[ua]] = R @ W[self.rig.idx[ua]]
        for n in self.descend(ua): W2[self.rig.idx[n]] = R @ W[self.rig.idx[n]]
        W2[self.rig.idx[la]] = W[self.rig.idx[la]]
        for n in self.descend(la): W2[self.rig.idx[n]] = W[self.rig.idx[n]]
        return W2, [ua, la]

    def swing_arm(self, fr, W, s, axis, ang):
        """the whole arm turned about the shoulder (a free hand moves with it, its turn kept)"""
        ua, h = f"upperarm_{s}", f"hand_{s}"
        S = self.rig.pos(W, ua); R = rot_about(axis, ang, S)
        W2 = dict(W)
        W2[self.rig.idx[ua]] = R @ W[self.rig.idx[ua]]
        for n in self.descend(ua): W2[self.rig.idx[n]] = R @ W[self.rig.idx[n]]
        return W2, [ua]

    def move_hands(self, fr, W, sides, delta):
        """each hand of `sides` moved by delta (its turn kept; held together, both by the same: what they hold moves whole), its arm
        solved again as two bones from the shoulder (the elbow kept on its side of the shoulder-to-hand line)"""
        W2 = dict(W); names = []
        for s in sides:
            ua, la, h = f"upperarm_{s}", f"lowerarm_{s}", f"hand_{s}"
            iu, il, ih = self.rig.idx[ua], self.rig.idx[la], self.rig.idx[h]
            S, E, H = W2[iu][:3, 3].copy(), W2[il][:3, 3].copy(), W2[ih][:3, 3].copy()
            a, b = np.linalg.norm(E - S), np.linalg.norm(H - E)
            H2 = H + delta; c = np.linalg.norm(H2 - S)
            if c > (a + b) * 0.999 or c < abs(a - b) * 1.001: return None, []
            u = (H2 - S) / c
            pole = (E - S) - np.dot(E - S, (H - S) / np.linalg.norm(H - S)) * (H - S) / np.linalg.norm(H - S)
            pole = pole - np.dot(pole, u) * u
            if np.linalg.norm(pole) < 1e-9: return None, []
            pole /= np.linalg.norm(pole)
            x = (a * a - b * b + c * c) / (2 * c); r = math.sqrt(max(a * a - x * x, 0.0))
            E2 = S + u * x + pole * r
            def turn(v0, v1, pivot):
                v0 = v0 / np.linalg.norm(v0); v1 = v1 / np.linalg.norm(v1); ax = np.cross(v0, v1); sn = np.linalg.norm(ax)
                if sn < 1e-12: return np.eye(4)
                return rot_about(ax, math.degrees(math.atan2(sn, float(np.dot(v0, v1)))), pivot)
            R1 = turn(E - S, E2 - S, S)
            keep_h = W2[ih].copy(); keep_desc = {n: W2[self.rig.idx[n]].copy() for n in self.descend(h)}
            W2[iu] = R1 @ W2[iu]
            for n in self.descend(ua): W2[self.rig.idx[n]] = R1 @ W2[self.rig.idx[n]]
            H1 = W2[ih][:3, 3]
            R2 = turn(H1 - E2, H2 - E2, E2)
            W2[il] = R2 @ W2[il]
            for n in self.descend(la): W2[self.rig.idx[n]] = R2 @ W2[self.rig.idx[n]]
            Hn = keep_h.copy(); Hn[:3, 3] = H2
            D = Hn @ np.linalg.inv(keep_h)
            W2[ih] = Hn
            for n, m in keep_desc.items(): W2[self.rig.idx[n]] = D @ m
            names += [ua, la, h]
        return W2, names

    SMOOTH_BONES = ("clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l")
    SMOOTH_DEG = 30.0

    def smooth_corrections(self, orig, frames, passes=4):
        """each arm bone's correction (its local turn against the clip's own) eased toward its neighbours' where it stands more than
        SMOOTH_DEG from their mean: the corrections then change smoothly from frame to frame, as the clip itself does; returns
        (frames, the number of bone-frames eased)"""
        from mathutils import Quaternion as _Q
        n = len(frames); out = [dict(f) for f in frames]; count = 0
        for _ in range(passes):
            eased = 0
            for b_ in self.SMOOTH_BONES:
                if b_ not in orig[0]: continue
                corr = []
                for j in range(n):
                    q0 = orig[j][b_][1]; q1 = out[j][b_][1]
                    c = q0.rotation_difference(q1)
                    if c.w < 0: c = -c
                    corr.append(c)
                for j in range(n):
                    nb = [corr[k] for k in (j - 1, j + 1) if 0 <= k < n]
                    m = nb[0] if len(nb) == 1 else nb[0].slerp(nb[1] if nb[0].dot(nb[1]) >= 0 else -nb[1], 0.5)
                    cj = corr[j] if corr[j].dot(m) >= 0 else -corr[j]
                    if math.degrees(cj.rotation_difference(m).angle) <= self.SMOOTH_DEG: continue
                    c2 = cj.slerp(m, 0.5)
                    l_, q_, s_ = out[j][b_]
                    out[j][b_] = (l_, orig[j][b_][1] @ c2, s_); eased += 1
            count += eased
            if not eased: break
        return out, count

    JUMP_BONES = SMOOTH_BONES + ("thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r")
    JUMP_DEG = 20.0

    def key_turns(self, frames, b_):
        """a bone's turn from each key to the next (degrees, the short way)"""
        out = []
        for j in range(len(frames) - 1):
            a = math.degrees(frames[j][b_][1].rotation_difference(frames[j + 1][b_][1]).angle); out.append(min(a, 360.0 - a))
        return out

    def jumps(self, orig, frames):
        """the worst key-to-key turn of an arm or leg bone past the clip's own turn there: (degrees, bone, key)"""
        w = (0.0, "", -1)
        for b_ in self.JUMP_BONES:
            if b_ not in orig[0]: continue
            for j, (s_, o_) in enumerate(zip(self.key_turns(frames, b_), self.key_turns(orig, b_))):
                if s_ - o_ > w[0]: w = (round(s_ - o_, 1), b_, j)
        return w

    def continuity(self, orig, frames, passes=8):
        """no bone turning between two keys more than JUMP_DEG past the clip's own turn there: the two keys' corrections (each bone's
        local turn against the clip's own) eased toward each other. The solve mends each pose alone and its corrections can roll an
        arm round its own line on one key and not the next: the crossbow's hand turned 76 degrees a frame where the clip turned 9,
        her upper arm 166 (PR #317's review); the measures between keys never saw it. Returns (frames, bone-keys eased)"""
        n = len(frames); out = [dict(f) for f in frames]; count = 0
        for _ in range(passes):
            eased = 0
            for b_ in self.JUMP_BONES:
                if b_ not in orig[0]: continue
                so, oo = self.key_turns(out, b_), self.key_turns(orig, b_)
                for j in range(n - 1):
                    if so[j] - oo[j] <= self.JUMP_DEG: continue
                    c0 = orig[j][b_][1].rotation_difference(out[j][b_][1]); c1 = orig[j + 1][b_][1].rotation_difference(out[j + 1][b_][1])
                    if c0.w < 0: c0 = -c0
                    if c1.dot(c0) < 0: c1 = -c1
                    m = c0.slerp(c1, 0.5)
                    for k, c in ((j, c0), (j + 1, c1)):
                        l_, q_, s_ = out[k][b_]; out[k][b_] = (l_, orig[k][b_][1] @ c.slerp(m, 0.6), s_)
                    eased += 1
            count += eased
            if not eased: break
        return out, count

    def smooth_free_hand(self, frames, held, passes=3):
        """the left hand's way against the right on the frames outside a hold smoothed (each place a quarter of each neighbour's and
        half its own, the held frames and the clip's ends kept), the left arm put on it: solved free, the crossbow's lowering moved the
        left hand 35 cm a frame against the right where the clip moved it 7 (PR #317's review); returns (frames, largest move cm)"""
        ir, il = self.rig.idx["hand_r"], self.rig.idx["hand_l"]; n = len(frames)
        rel = [np.linalg.inv(W[ir]) @ W[il] for W in (self.rig.world(f) for f in frames)]
        pos = [r[:3, 3].copy() for r in rel]
        for _ in range(passes):
            pos = [pos[j] if (j in held or j in (0, n - 1)) else 0.25 * pos[j - 1] + 0.5 * pos[j] + 0.25 * pos[j + 1] for j in range(n)]
        out = list(frames); mx = 0.0; self.rehold_refused = 0
        for j in range(n):
            if j in held or j in (0, n - 1): continue
            R = rel[j].copy(); R[:3, 3] = pos[j]
            out[j], o_ = self.rehold(frames[j], None, rel=R); mx = max(mx, o_)
        print("A30FIX free hand smoothed: moved up to %.1f cm, %d frames refused" % (mx, self.rehold_refused))
        return out, mx

    def rehold(self, fr, ref, w=1.0, rel=None):
        """the left hand put back where it held the haft against the right hand in ref (the clip's own frame before the solve): its
        place and turn in the right hand's frame, the left arm solved again as two bones from the shoulder (the elbow kept on its
        side). The solve's spread and gap corrections turn each arm's bones apart, and the Warrior's two-handed swing let go of its
        haft by 46 cm between its frames (868 bluntclips29); w under 1 moves it that share of the way (the frames easing into a
        hold); rel, when given, is the left hand's place in the right hand's frame in place of ref's; returns (frame, cm the hand was off)"""
        ir, il = self.rig.idx["hand_r"], self.rig.idx["hand_l"]
        W = self.rig.world(fr)
        if rel is not None: Wr = {ir: np.eye(4), il: rel}
        else: Wr = self.rig.world(ref)
        def part(T_):
            if w >= 1.0: return T_
            from mathutils import Matrix as _M
            qa = _M(W[il][:3, :3].tolist()).to_quaternion(); qb = _M(T_[:3, :3].tolist()).to_quaternion()
            T2 = T_.copy(); T2[:3, :3] = np.array(qa.slerp(qb, w).to_matrix())
            T2[:3, 3] = W[il][:3, 3] + (T_[:3, 3] - W[il][:3, 3]) * w
            return T2
        T = part(W[ir] @ (np.linalg.inv(Wr[ir]) @ Wr[il]))
        delta = T[:3, 3] - W[il][:3, 3]; off = float(np.linalg.norm(delta)) * 100
        turn_off = float(np.linalg.norm(T[:3, :3] - W[il][:3, :3]))
        if off < 0.05 and turn_off < 1e-3: return fr, 0.0
        # (the place out of her left arm's reach (the solve moved the right hand out with the haft): both hands moved together toward
        # her left shoulder by what is short, the weapon a few cm, the grip kept)
        iu, il_ = self.rig.idx["upperarm_l"], self.rig.idx["lowerarm_l"]
        S = W[iu][:3, 3]; a_ = np.linalg.norm(W[il_][:3, 3] - S); b_ = np.linalg.norm(W[il][:3, 3] - W[il_][:3, 3])
        c_ = np.linalg.norm(T[:3, 3] - S)
        if c_ > (a_ + b_) * 0.99 and (w < 1.0 or rel is not None):
            # (a hand outside a hold (eased in, or its free way smoothed) leaves the right hand where it is: moved with it, the
            # crossbow's lowering jumped 42 cm in a frame. The left hand's place drawn back within its reach)
            T = T.copy(); T[:3, 3] = S + (T[:3, 3] - S) / c_ * (a_ + b_) * 0.97; delta = T[:3, 3] - W[il][:3, 3]
        elif c_ > (a_ + b_) * 0.99:
            d2 = (S - T[:3, 3]) / c_ * (c_ - (a_ + b_) * 0.97)
            W3, nm3 = self.move_hands(fr, W, "r", d2)
            if W3 is not None:
                fr = self.apply(fr, W3, nm3); W = self.rig.world(fr)
                T = part(W[ir] @ (np.linalg.inv(Wr[ir]) @ Wr[il])); delta = T[:3, 3] - W[il][:3, 3]
        W2, nm = self.move_hands(fr, W, "l", delta)
        if W2 is None:
            self.rehold_refused = getattr(self, "rehold_refused", 0) + 1; return fr, off
        keep = W2[il].copy(); D = T @ np.linalg.inv(keep)
        W2[il] = T
        for n in self.descend("hand_l"): W2[self.rig.idx[n]] = D @ W2[self.rig.idx[n]]
        fr = self.apply(fr, W2, nm)
        # (the hand put on the haft with its forearm's roll left as it was bends the wrist: the Warrior's Swing2H 47 degrees past its
        # comfort at the frames re-seated (868 bluntclips29, PR #317's review). The forearm rolled about its own line, the hand kept,
        # to the least roll that brings the wrist within its comfort, else to its best)
        want_c = self.limits["wrist_comfort"] - SAFE["wrist_comfort"]
        W = self.rig.world(fr); c0 = self.comfort_past(W, "l")
        if c0 > want_c:
            best = None
            for ra in sorted(range(-90, 91, 6), key=abs):
                if not ra: continue
                Wr, nr = self.roll_forearm(fr, W, "l", ra); cp = self.comfort_past(Wr, "l")
                c = max(0.0, cp - want_c) * 10.0 + abs(ra) * 0.05
                if cp < c0 and (best is None or c < best[0]): best = (c, ra, Wr, nr)
            if best: fr = self.apply(fr, best[2], best[3])
        return fr, off

    def joint_cost(self, W2, W0=None):
        """what moving a hand may break, as a cost: an elbow bent back or off its plane, a wrist past its range (only past what it
        was in W0, when given: a fault the move did not make is not its cost)"""
        c = 0.0
        lim_back = self.limits["elbow_back"] - SAFE["elbow_back"]; lim_off = self.limits["elbow_off"] - SAFE["elbow_off"]
        lim_sw = self.limits["wrist_swing"] - SAFE["wrist_swing"]; lim_tw = self.limits["wrist_twist"] - SAFE["wrist_twist"]
        lim_p = self.limits["pinch"] - SAFE["pinch"]; X2 = X0 = None
        lim_c = self.limits["wrist_comfort"] - SAFE["wrist_comfort"]
        def wc(W_, s_):
            w3 = M.wrist_parts(self.b, W_, s_)
            return 0.0 if w3 is None else max(0.0, w3[3] - lim_c)
        for s in "lr":
            if self.rig.pin[s].ok:
                X2 = self.b.skin(W2) if X2 is None else X2; p2 = self.rig.pin[s].loss(W2, X2) * 100
                if W0 is not None:
                    X0 = self.b.skin(W0) if X0 is None else X0; p0 = self.rig.pin[s].loss(W0, X0) * 100
                else: p0 = 0.0
                c += max(0.0, p2 - max(p0, lim_p)) ** 2
        for s in "lr":
            if ("upperarm", s) not in self.b.hinge: continue
            b2, o2 = M.joint_bend(self.b, W2, ("upperarm", s)); sw2, tw2 = M.wrist(self.b, W2, s)
            e = [max(0.0, -b2 - lim_back), max(0.0, o2 - lim_off) if abs(b2) > 30 else 0.0, max(0.0, sw2 - lim_sw), max(0.0, abs(tw2) - lim_tw), wc(W2, s)]
            if W0 is not None:
                b0, o0 = M.joint_bend(self.b, W0, ("upperarm", s)); sw0, tw0 = M.wrist(self.b, W0, s)
                e0 = [max(0.0, -b0 - lim_back), max(0.0, o0 - lim_off) if abs(b0) > 30 else 0.0, max(0.0, sw0 - lim_sw), max(0.0, abs(tw0) - lim_tw), wc(W0, s)]
                e = [max(0.0, x - y) for x, y in zip(e, e0)]
            c += 10.0 * e[0] ** 2 + 10.0 * e[1] ** 2 + e[2] ** 2 + e[3] ** 2 + e[4] ** 2
        return c

    def hand_ways(self, W, sides, base):
        """the ways a hand (or both, held together) may move out: each base way, and each bent toward the shoulders (the elbows bending:
        an arm at full reach can move no other way) and across the arms' line"""
        u = np.zeros(3)
        for s in sides:
            S = self.rig.pos(W, f"upperarm_{s}"); H = self.rig.pos(W, f"hand_{s}"); u += (H - S) / max(np.linalg.norm(H - S), 1e-9)
        u = u / max(np.linalg.norm(u), 1e-9)
        out = []
        for w in base:
            w = np.asarray(w, float); w = w / max(np.linalg.norm(w), 1e-9); out.append(w)
            q = w - np.dot(w, u) * u
            if np.linalg.norm(q) > 0.2: out.append(q / np.linalg.norm(q))
            for k in (0.5, 1.0):
                v = w - k * u
                if np.linalg.norm(v) > 1e-6: out.append(v / np.linalg.norm(v))
        return out

    def push_hands(self, fr, sides, torso, want_in, extra_cost=None):
        """the hands moved out of her body (up to 10 cm, along the torso's outward way at the deepest point of the arms, or straight
        away from her middle level), the least move that clears the arms: (frame, cm moved) or (frame, None)"""
        W = self.rig.world(fr)
        deep = [(self.side_depth(W, s, torso), s) for s in "lr"]
        (d0, p0, n0), s0 = max(deep, key=lambda t: t[0][0])
        if d0 <= want_in or p0 is None: return fr, None
        c = self.b.skin(W)[self.b.tidx].mean(0); out = p0 - c; out[1] = 0.0
        ways = self.hand_ways(W, sides, [n0] + ([out] if np.linalg.norm(out) > 1e-6 else []))
        best = None
        for w in ways:
            for cm in (1, 2, 3, 4, 5, 6, 8, 10):
                W2, nm = self.move_hands(fr, W, sides, w * cm * 0.01)
                if W2 is None: continue
                dd = max(self.side_depth(W2, s, torso)[0] for s in "lr")
                cost = 100.0 * max(0.0, dd - want_in) ** 2 + 0.5 * cm * cm + self.joint_cost(W2, W) + (extra_cost(W2) if extra_cost else 0.0)
                if best is None or cost < best[0]: best = (cost, W2, nm, cm, dd)
        if best is None or best[4] >= d0: return fr, None
        return self.apply(fr, best[1], best[2]), best[3]

    def open_elbow(self, fr, W, s, ang):
        """the elbow opened (or closed) about its hinge by ang degrees, the hand's turn kept"""
        ua, la, h = f"upperarm_{s}", f"lowerarm_{s}", f"hand_{s}"
        A_, Bn, Cn, hl = self.b.hinge[("upperarm", s)]
        hg = W[self.rig.idx[ua]][:3, :3] @ hl
        E = self.rig.pos(W, la); R = rot_about(hg, ang, E)
        W2 = dict(W)
        W2[self.rig.idx[la]] = R @ W[self.rig.idx[la]]
        for n in self.descend(la): W2[self.rig.idx[n]] = R @ W[self.rig.idx[n]]
        Hh = W2[self.rig.idx[h]].copy(); Hh[:3, :3] = W[self.rig.idx[h]][:3, :3]
        D = Hh @ np.linalg.inv(W2[self.rig.idx[h]])
        W2[self.rig.idx[h]] = Hh
        for n in self.descend(h): W2[self.rig.idx[n]] = D @ W2[self.rig.idx[n]]
        return W2, [la, h]

    _desc = None

    def descend(self, n):
        if self._desc is None:
            ch = {}
            for c in self.rig.order:
                p = self.rig.par[self.rig.idx[c]]
                ch.setdefault(p, []).append(c)
            self._ch = ch; self._desc = {}
        if n not in self._desc:
            out, st = [], [n]
            while st:
                x = st.pop()
                for c in self._ch.get(self.rig.idx[x], []): out.append(c); st.append(c)
            self._desc[n] = out
        return self._desc[n]

    def apply(self, fr, W2, names):
        """the frame with the moved bones written back (their children's locals kept: each child follows its parent)"""
        return self.rig.to_frame(fr, W2, names)

    # ---- one pose, one side: the least correction that brings it within its limits
    def solve_side(self, fr, s, free, torso, want_in, want_tw, want_pinch, want_back):
        W = self.rig.world(fr)
        log = {}
        # (an elbow bent the wrong way: the upper arm turned about its own line, the least turn that bends it the right way)
        if ("upperarm", s) in self.b.hinge:
            bnd, off = M.joint_bend(self.b, W, ("upperarm", s))
            if bnd < -want_back or (abs(bnd) > 30 and off > self.limits["elbow_off"] - SAFE["elbow_off"]):
                best = None
                for ang in sorted(range(-180, 181, 10), key=abs):
                    W2, nm = self.roll_upperarm(fr, W, s, ang)
                    b2, o2 = M.joint_bend(self.b, W2, ("upperarm", s))
                    c = max(0.0, -b2 - want_back) ** 2 + (max(0.0, o2 - (self.limits["elbow_off"] - SAFE["elbow_off"])) ** 2 if abs(b2) > 30 else 0.0) + 0.0005 * ang * ang
                    if best is None or c < best[0]: best = (c, ang, nm)
                if best and best[1]:
                    W2, nm = self.roll_upperarm(fr, W, s, best[1]); fr = self.apply(fr, W2, nm); W = self.rig.world(fr); log["roll_upper"] = best[1]
        # (the arm in her body: the elbow swung round the shoulder-to-wrist line)
        d0, p0, n0 = self.side_depth(W, s, torso)
        pin = self.rig.pin[s] if self.rig.pin[s].ok else None
        def pinch_cost(W2, base):
            # (no turn may pinch the elbow more than it was, or than the limit: the swivel moves the upper arm's flesh)
            if pin is None: return 0.0
            return max(0.0, pin.loss(W2, self.b.skin(W2)) * 100 - base) ** 2
        if d0 > want_in:
            p_base = max(want_pinch, pin.loss(W, self.b.skin(W)) * 100) if pin else 0.0
            best = (100.0 * (d0 - want_in) ** 2 + self.wrist_cost(W, s, want_tw), 0)
            for ang in [a for a in range(-90, 91, 6) if a]:
                W2, nm = self.swivel(fr, W, s, ang)
                d, _, _ = self.side_depth(W2, s, torso)
                c = 100.0 * max(0.0, d - want_in) ** 2 + self.wrist_cost(W2, s, want_tw) + 0.004 * ang * ang + pinch_cost(W2, p_base)
                if c < best[0]: best = (c, ang)
            if best[1]:
                W2, nm = self.swivel(fr, W, s, best[1]); fr = self.apply(fr, W2, nm); W = self.rig.world(fr); log["swivel"] = best[1]
            d0, p0, n0 = self.side_depth(W, s, torso)
            # (a free hand: the whole arm swung out from the shoulder, along the torso's outward way at the deepest point)
            if d0 > want_in and free and p0 is not None:
                S = self.rig.pos(W, f"upperarm_{s}"); ax = np.cross(p0 - S, n0)
                if np.linalg.norm(ax) > 1e-6:
                    best = None
                    for ang in range(2, 41, 2):
                        W2, nm = self.swing_arm(fr, W, s, ax, ang)
                        d, _, _ = self.side_depth(W2, s, torso)
                        c = 100.0 * max(0.0, d - want_in) ** 2 + 0.01 * ang * ang
                        if best is None or c < best[0]: best = (c, ang)
                    if best:
                        W2, nm = self.swing_arm(fr, W, s, ax, best[1]); fr = self.apply(fr, W2, nm); W = self.rig.world(fr); log["swing"] = best[1]
        # (a wrist twisted past its range: the twist carried by the forearm)
        sw, tw = M.wrist(self.b, W, s)
        if abs(tw) > want_tw:
            best = None
            p_base = max(want_pinch, pin.loss(W, self.b.skin(W)) * 100) if pin else 0.0
            for ang in sorted(range(-90, 91, 5), key=abs):
                W2, nm = self.roll_forearm(fr, W, s, ang)
                sw2, tw2 = M.wrist(self.b, W2, s)
                d, _, _ = self.side_depth(W2, s, torso) if d0 > -1 else (0, 0, 0)
                c = (max(0.0, abs(tw2) - want_tw) ** 2 + 100.0 * max(0.0, d - max(want_in, d0)) ** 2 + 0.002 * ang * ang + pinch_cost(W2, p_base)
                     + max(0.0, self.comfort_past(W2, s) - max(self._want_c or 0.0, self.comfort_past(W, s))) ** 2)
                if best is None or c < best[0]: best = (c, ang)
            if best and best[1]:
                W2, nm = self.roll_forearm(fr, W, s, best[1]); fr = self.apply(fr, W2, nm); W = self.rig.world(fr); log["roll_fore"] = best[1]
        # (a wrist past its comfortable range: the elbow swung round the shoulder-to-wrist line and the forearm rolled about its own
        # line together, the hand kept (what it holds stays); chosen by the comfort first (cheap), the best few then by her body)
        want_c = self._want_c if self._want_c is not None else self.limits["wrist_comfort"] - SAFE["wrist_comfort"]
        c0 = self.comfort_past(W, s)
        if c0 > want_c:
            p_base = max(want_pinch, pin.loss(W, self.b.skin(W)) * 100) if pin else 0.0
            d_now = self.side_depth(W, s, torso)[0]
            cand = []
            for sa in range(-60, 61, 6):
                Ws, ns = self.swivel(fr, W, s, sa) if sa else (W, [])
                for ra in range(-90, 91, 10):
                    Wr, nr = self.roll_forearm(fr, Ws, s, ra) if ra else (Ws, [])
                    sw2, tw2 = M.wrist(self.b, Wr, s)
                    cp = self.comfort_past(Wr, s)
                    cand.append((max(0.0, cp - want_c) ** 2 + max(0.0, abs(tw2) - want_tw) ** 2 + 0.002 * (sa * sa + ra * ra), sa, ra, cp))
            cand.sort(key=lambda x: x[0]); best = None
            for cc, sa, ra, cp in cand[:8]:
                if cp >= c0: continue
                Ws, ns = self.swivel(fr, W, s, sa) if sa else (W, [])
                Wr, nr = self.roll_forearm(fr, Ws, s, ra) if ra else (Ws, [])
                d2 = self.side_depth(Wr, s, torso)[0]
                c = cc + 100.0 * max(0.0, d2 - max(want_in, d_now)) ** 2 + pinch_cost(Wr, p_base)
                if best is None or c < best[0]: best = (c, sa, ra, list(dict.fromkeys(ns + nr)), Wr, cp)
            if best:
                fr = self.apply(fr, best[4], best[3]); W = self.rig.world(fr)
                log["comfort"] = {"swivel": best[1], "roll": best[2], "past": round(c0, 1), "now": round(best[5], 1)}
        # (a pinched elbow: opened, the hand's turn kept; a hand that holds something moves with it at a cost (a bow's drawing
        # hand, a one-handed weapon), never one of two on one haft)
        if (free or not self._linked) and self.rig.pin[s].ok:
            X = self.b.skin(W); pn = self.rig.pin[s].loss(W, X) * 100
            if pn > want_pinch:
                best = None; H0 = self.rig.pos(W, f"hand_{s}")
                for ang in sorted(range(-40, 41, 4), key=abs):
                    W2, nm = self.open_elbow(fr, W, s, ang)
                    X2 = self.b.skin(W2); p2 = self.rig.pin[s].loss(W2, X2) * 100
                    b2, _ = M.joint_bend(self.b, W2, ("upperarm", s))
                    moved = 0.0 if free else np.linalg.norm(self.rig.pos(W2, f"hand_{s}") - H0) * 100
                    d2 = self.side_depth(W2, s, torso)[0]
                    c = (max(0.0, p2 - want_pinch) ** 2 + 10.0 * max(0.0, -b2 - want_back) ** 2 + 0.01 * ang * ang + 0.5 * moved * moved
                         + 100.0 * max(0.0, d2 - max(want_in, d0)) ** 2)
                    if best is None or c < best[0]: best = (c, ang)
                if best and best[1]:
                    W2, nm = self.open_elbow(fr, W, s, best[1]); fr = self.apply(fr, W2, nm); log["open"] = best[1]
        return fr, log

    def fix_knee(self, fr, s, want_back):
        """a knee bent the wrong way: the calf (and the foot with it) turned about the knee's hinge until it bends the right way by as
        much (a hyperextended knee folded down and back from the thigh), else by the least turn that brings it within its limit"""
        if ("thigh", s) not in self.b.hinge: return fr, None
        W = self.rig.world(fr)
        bnd, _ = M.joint_bend(self.b, W, ("thigh", s))
        if bnd >= -want_back: return fr, None
        th, ca = f"thigh_{s}", f"calf_{s}"
        A_, Bn, Cn, hl = self.b.hinge[("thigh", s)]
        # (first the thigh turned about its own line, 40 degrees at most (the hip's turn), the calf and foot kept: a leg bent a little
        # out of its knee's plane (a stance turned on its legs) reads the right way when the knee's hinge lies across the bend)
        best = None
        for ang in sorted(range(-40, 41, 4), key=abs):
            if not ang: continue
            W2, nm = self.roll_upperarm(fr, W, s, ang, th, ca)
            b2, _ = M.joint_bend(self.b, W2, ("thigh", s))
            if b2 >= -want_back and (best is None or abs(ang) < abs(best[0])): best = (ang, W2, nm, b2)
        if best:
            return self.apply(fr, best[1], best[2]), {"thigh_roll": best[0], "bend": round(best[3], 1)}
        hg = W[self.rig.idx[th]][:3, :3] @ hl; K = self.rig.pos(W, ca)
        want = min(-bnd, 150.0)
        best = None
        for ang in range(-355, 360, 5):
            if not ang: continue
            R = rot_about(hg, ang, K)
            W2 = dict(W); W2[self.rig.idx[ca]] = R @ W[self.rig.idx[ca]]
            for n in self.descend(ca): W2[self.rig.idx[n]] = R @ W[self.rig.idx[n]]
            b2, _ = M.joint_bend(self.b, W2, ("thigh", s))
            c = abs(b2 - want) + (1000.0 if b2 < -want_back else 0.0) + 0.01 * abs(ang)
            if best is None or c < best[0]: best = (c, ang, W2, b2)
        if best is None: return fr, None
        return self.apply(fr, best[2], [ca]), {"knee": best[1], "bend": round(best[3], 1)}

    _want_c = None

    def comfort_past(self, W, s):
        w3 = M.wrist_parts(self.b, W, s)
        return 0.0 if w3 is None else w3[3]

    def wrist_cost(self, W, s, want_tw):
        sw, tw = M.wrist(self.b, W, s)
        want_c = self._want_c if self._want_c is not None else self.limits["wrist_comfort"] - SAFE["wrist_comfort"]
        return (max(0.0, sw - (self.limits["wrist_swing"] - SAFE["wrist_swing"])) ** 2 + max(0.0, abs(tw) - want_tw) ** 2
                + max(0.0, self.comfort_past(W, s) - want_c) ** 2)

    # ---- a whole clip
    sub = SUB

    def samples(self, frames, sub=None):
        sub = sub or self.sub
        out = []
        for i, fr in enumerate(frames):
            out.append((i, 0.0, fr))
            if i + 1 < len(frames) and sub > 1:
                for k in range(1, sub): out.append((i, k / sub, blend(fr, frames[i + 1], k / sub)))
        return out

    def report(self, frames, extra=None, sub=None):
        """the audit's measures over the clip, frames and in-betweens: {measure: [samples past, frames past, worst]}"""
        rep = {}
        for i, u, fr in self.samples(frames, sub):
            m, _, _ = self.measure(fr, extra)
            vals = {"arms_in": max(m["arms_in"].values() or [0.0]),
                    "elbow_back": max([max(0.0, -b) for b, _ in m["elbow"].values()] or [0.0]),
                    "elbow_off": max([o if abs(b) > 30 else 0.0 for b, o in m["elbow"].values()] or [0.0]),
                    "knee_back": max([max(0.0, -b) for b in m["knee"].values()] or [0.0]),
                    "wrist_swing": max([sw for sw, _ in m["wrist"].values()] or [0.0]),
                    "wrist_twist": max([abs(tw) for _, tw in m["wrist"].values()] or [0.0]),
                    "pinch": max(m["pinch"].values() or [0.0]),
                    "wrist_comfort": max([w[3] for w in m.get("wrist3", {}).values()] or [0.0])}
            for k in ("string_in", "haft_in"):
                if k in m: vals[k] = m[k]
            for k, v in vals.items():
                lim = self.limits.get(k, self.limits["arms_in"] if k == "haft_in" else 0.0)
                r = rep.setdefault(k, [0, 0, 0.0, None])
                if v > lim:
                    r[0] += 1
                    if u == 0.0: r[1] += 1
                if v > r[2]: r[2] = round(float(v), 2); r[3] = round(i + u, 2)
        return {k: {"in_betweens_past": v[0] - v[1], "frames_past": v[1], "worst": v[2], "at_frame": v[3],
                    "limit": round(self.limits.get(k, self.limits["arms_in"]), 2)} for k, v in rep.items()}

    _linked = False

    def held_frames(self, frames, tol_cm=1.0):
        """the frames where the clip holds its left hand where it is at the clip's middle in the right hand's frame, within tol_cm
        (the crossbow's forestock: held between the raise and the lowering, on its way there and back otherwise)"""
        ir, il = self.rig.idx["hand_r"], self.rig.idx["hand_l"]
        rel = []
        for fr in frames:
            W = self.rig.world(fr); rel.append((np.linalg.inv(W[ir]) @ W[il])[:3, 3])
        ref = rel[len(rel) // 2]
        return {j for j, r in enumerate(rel) if float(np.linalg.norm(r - ref)) * 100 <= tol_cm}

    def fix(self, frames, free="", bound="lr", extra=None, extra_fix=None, label="", linked=False):
        """the clip's frames solved again where they go past a limit; free: the sides whose hand holds nothing that must stay (it may
        move); linked: both hands hold one thing (a hand that must move to clear her body moves both): True on every frame, "held" on
        the frames where the clip itself holds them together (held_frames: the crossbow, raised and lowered with the left hand on its
        way); returns (frames, log)"""
        frames = [dict(f) for f in frames]; orig = list(frames)
        n = len(frames); log = {"rounds": []}
        link = set(range(n)) if linked is True else (self.held_frames(frames) if linked == "held" else set())
        if linked == "held": log["held_frames"] = sorted(link)
        self._linked = bool(link)
        sides = "lr"
        kept = None   # (the round with the least past its limits: a round's correction can break what an earlier round mended)
        for rnd in range(ROUNDS + 1):
            # (which frames need work: their own pose or an in-between on either side past a limit)
            need = {}; gaps = {}; tot = [0, 0.0]
            for i, u, fr in self.samples(frames):
                m, W, X = self.measure(fr, extra)
                ex = self.excess(m)
                tot[0] += int(sum(ex.values()) > 0.0); tot[1] += float(sum(ex.values()))
                if any(v > 0.0 for v in ex.values()):
                    for j in ({i} if u == 0.0 else {i, i + 1}):
                        if j < n: need.setdefault(j, set()).update(k for k, v in ex.items() if v > 0.0)
                    # (the worst in-between of each gap, solved as a pose of its own below)
                    if u != 0.0 and sum(ex.values()) > gaps.get(i, (0.0, 0.0))[0]: gaps[i] = (sum(ex.values()), u)
            log["rounds"].append({"frames": len(need), "measures": sorted({k for v in need.values() for k in v}), "samples_past": tot[0]})
            if kept is None or tuple(tot) < kept[0]: kept = (tuple(tot), frames, rnd)
            if not need or rnd == ROUNDS: break
            tight = 0.4 * rnd
            want_in = self.limits["arms_in"] - SAFE["arms_in"] - tight
            want_tw = self.limits["wrist_twist"] - SAFE["wrist_twist"] - 3 * rnd
            want_pinch = self.limits["pinch"] - SAFE["pinch"] - 2 * rnd
            want_back = self.limits["elbow_back"] - SAFE["elbow_back"]
            self._want_c = max(2.0, self.limits["wrist_comfort"] - SAFE["wrist_comfort"] - 2 * rnd)
            def solve_pose(fr, i):
                # (linked on a held frame, or an in-between whose keys are both held)
                lk_ = int(math.floor(i)) in link and (i == int(i) or int(math.floor(i)) + 1 in link); self._linked = lk_
                W = self.rig.world(fr); X = self.b.skin(W); torso = self.torso_now(X)
                for s in sides:
                    fr, lg = self.solve_side(fr, s, s in free, torso, want_in, want_tw, want_pinch, want_back)
                    if lg: log.setdefault("moves", []).append((rnd, i, s, lg))
                    fr, lk = self.fix_knee(fr, s, self.limits["knee_back"] - SAFE.get("knee_back", 3.0))
                    if lk: log.setdefault("moves", []).append((rnd, i, s, lk))
                # (an arm still in her body with its hand at her: the hand moved out (both, held together))
                W_ = self.rig.world(fr)
                worst = max("lr", key=lambda s_: self.side_depth(W_, s_, torso)[0])
                if self.side_depth(W_, worst, torso)[0] > want_in:
                    fr, mv = self.push_hands(fr, "lr" if lk_ else worst, self.torso_now(self.b.skin(W_)), want_in)
                    if mv: log.setdefault("moves", []).append((rnd, i, "lr" if lk_ else worst, {"hands_out_cm": mv}))
                if extra_fix: fr = extra_fix(self, fr, i)
                return fr
            fixed = {}
            for i in sorted(need): fixed[i] = solve_pose(frames[i], i)
            # (an in-between past a limit between two keys within theirs (a fast blow cuts through her between its keys): the
            # worst in-between of the gap solved as a pose, and each bone's correction there given to both keys, so their blend
            # carries it; the game blends the keys the same way)
            from mathutils import Quaternion as _Q
            for i, (_, u) in sorted(gaps.items()):
                if i + 1 >= n: continue
                k0, k1 = fixed.get(i, frames[i]), fixed.get(i + 1, frames[i + 1])
                bl = blend(k0, k1, u); bl2 = solve_pose(bl, i + u)
                d = {}
                for b_, (l1, q1, s1) in bl2.items():
                    l0, q0, s0 = bl[b_]
                    if (q1 - q0).magnitude < 1e-7 and (l1 - l0).length < 1e-9: continue
                    d[b_] = (l1 - l0, q0.rotation_difference(q1))
                if not d: continue
                for j, kf in ((i, k0), (i + 1, k1)):
                    kf = dict(kf)
                    for b_, (dl, dq) in d.items():
                        l_, q_, s_ = kf[b_]; kf[b_] = (l_ + dl, q_ @ dq, s_)
                    fixed[j] = kf
                log.setdefault("moves", []).append((rnd, i + u, "gap", {"bones": len(d)}))
            # (the floor: her lowest point at each frame, before and after (a knee folded must not put a foot through the floor))
        # (each correction spread over its neighbours: a frame fixed takes its own; a neighbour within two frames of fixed ones
            # is blended toward the nearer fixed frame's correction by its distance, so nothing pops)
            new = list(frames)
            for i, fr in fixed.items(): new[i] = fr
            for j in range(n if rnd < ROUNDS // 2 else 0):     # (the later rounds' small corrections kept to their frames: spread, they undid each other)
                if j in fixed: continue
                near = [i for i in fixed if abs(i - j) <= 2]
                if not near: continue
                i = min(near, key=lambda i: abs(i - j)); w = 0.5 if abs(i - j) == 1 else 0.2
                delta = {}
                for b_, (l1, q1, s1) in fixed[i].items():
                    l0, q0, s0 = frames[i][b_]
                    if (q1 - q0).magnitude < 1e-7 and (l1 - l0).length < 1e-9: continue
                    delta[b_] = q0.rotation_difference(q1)
                if not delta: continue
                fj = dict(frames[j])
                for b_, dq in delta.items():
                    l_, q_, s_ = fj[b_]
                    from mathutils import Quaternion
                    part = Quaternion((1.0, 0.0, 0.0, 0.0)).slerp(dq, w)
                    fj[b_] = (l_, q_ @ part, s_)
                new[j] = fj
            # (no bone turning between keys past the clip's own turn: every clip, one hand or two)
            new, cn_ = self.continuity(orig, new)
            if cn_: log.setdefault("continuity", []).append(cn_)
            if linked:
                # (each arm bone's correction kept near its neighbours': the Warrior's Swing2H took corrections 145 to 178 degrees
                # apart on frames side by side (an upper arm rolled round its own line on one frame and not the next), and the
                # engine's blend between them swung each arm its own way: the left hand 28 cm off the haft between frames)
                new, sm = self.smooth_corrections(orig, new)
                if sm: log.setdefault("smoothed", []).append(sm)
                # (both hands on one haft: the left hand put back on it in every held frame, after the spread and the gaps)
                # (a hold's first and last frames eased in: put back on the held frames alone, the Warlock's crossbow hand moved
                # 39 a frame into its hold and 2 inside it, where the clip's own moved 7; the two frames either side of a held span
                # are put back two thirds and one third of the way to the clip's own place)
                offs = [0.0]
                for j in range(n):
                    dj = 0 if j in link else min([abs(j - k) for k in link] or [9])
                    if dj > 2: continue
                    new[j], o_ = self.rehold(new[j], orig[j], (1.0, 2.0 / 3.0, 1.0 / 3.0)[dj]); offs.append(o_)
                log.setdefault("rehold_cm", []).append(round(max(offs), 2))
            frames = new
        if kept is not None and kept[1] is not frames:
            frames = kept[1]; log["kept_round"] = kept[2]
        if linked == "held" and link:
            frames, sm_ = self.smooth_free_hand(frames, link); log["free_hand_smoothed_cm"] = round(sm_, 2)
        frames, lifted = self.keep_floor(orig, frames)
        if lifted: log["floor_lift_cm"] = lifted
        # (the worst turn between keys past the clip's own, before and after: the clip's own is 0 by this measure)
        log["jump_after"] = self.jumps(orig, frames)
        print("A30FIX %s: worst turn between keys past the clip's own %s" % (label, log["jump_after"]))
        return frames, log

    def keep_floor(self, before, after):
        """each frame's lowest point kept no deeper than it was (a knee folded down puts the feet lower): her pelvis lifted by the
        difference (what hangs from it follows); returns (frames, the most lifted in cm)"""
        out = []; most = 0.0
        for fb, fa in zip(before, after):
            lo_b = self.b.skin(self.rig.world(fb))[:, 1].min(); W = self.rig.world(fa); lo_a = self.b.skin(W)[:, 1].min()
            dz = lo_b - lo_a
            if dz <= 0.002: out.append(fa); continue
            ip = self.rig.idx["pelvis"]; W2 = dict(W); T = np.eye(4); T[1, 3] = dz
            W2[ip] = T @ W[ip]
            out.append(self.apply(fa, W2, ["pelvis"])); most = max(most, dz * 100)
        return out, round(most, 1)


def frames_report(fixer, before, after, extra=None):
    return {"before": fixer.report(before, extra), "after": fixer.report(after, extra)}


def summary_line(name, rep):
    def past(r): return sum(v["frames_past"] + v["in_betweens_past"] for v in r.values())
    b, a = rep["before"], rep["after"]
    return "%s: past a limit %d -> %d samples; %s" % (name, past(b), past(a), ", ".join(
        "%s %s/%s -> %s/%s" % (k, b[k]["frames_past"] + b[k]["in_betweens_past"], b[k]["worst"], a[k]["frames_past"] + a[k]["in_betweens_past"], a[k]["worst"])
        for k in sorted(a) if b[k]["frames_past"] + b[k]["in_betweens_past"] or a[k]["frames_past"] + a[k]["in_betweens_past"]))


def merge_solve(path, tag, rec, note):
    """a record of solves merged by hero's tag (and clip) into a committed json, under a lock file (heroes built side by side)"""
    import time
    path = os.path.abspath(path); os.makedirs(os.path.dirname(path), exist_ok=True)
    lock = path + ".lock"
    while True:
        try:
            fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY); os.close(fd); break
        except FileExistsError:
            try:
                if time.time() - os.path.getmtime(lock) > 120: os.remove(lock); continue
            except FileNotFoundError: continue
            time.sleep(0.5)
    try:
        J = json.load(open(path, encoding="utf-8")) if os.path.exists(path) else {}
        J["_note"] = note
        J.setdefault("heroes", {}).setdefault(tag, {}).update(rec)
        # (numpy's numbers as Python's; written whole to a side file and moved over: a failed write leaves the old record)
        def plain(o):
            if isinstance(o, np.generic): return o.item()
            if isinstance(o, np.ndarray): return o.tolist()
            raise TypeError(type(o).__name__)
        text = json.dumps(J, indent=1, default=plain)
        with open(path + ".tmp", "w", encoding="utf-8", newline="\n") as fh: fh.write(text)
        os.replace(path + ".tmp", path)
    finally:
        try: os.remove(lock)
        except FileNotFoundError: pass


# ---------------------------------------------------------------- what a hand holds, against her torso
def held(name, side, pts_fn, movable=True, linked=False):
    """a measure of points a hand carries (pts_fn(fixer, W) -> points in the body's frame: a haft, a bow's string) against her torso,
    and its fix (movable: the arm swung out at the shoulder with what it holds, the least turn that clears it; else measured only):
    (extra, extra_fix) for Fixer.fix"""
    def extra(f, W, X):
        P = pts_fn(f, W)
        return {name: float(f.b.inside(W, P, Xall=X).max() * 100) if len(P) else 0.0}

    def extra_fix(f, fr, i):
        if not movable: return fr
        W = f.rig.world(fr); X = f.b.skin(W); P = pts_fn(f, W)
        lim = f.limits.get(name, f.limits["arms_in"]) - SAFE.get(name, SAFE["arms_in"])
        d = f.b.inside(W, P, Xall=X) * 100
        if not len(d) or d.max() <= lim: return fr
        k = int(np.argmax(d)); S = f.rig.pos(W, f"upperarm_{side}"); c = X[f.b.tidx].mean(0)
        if linked:
            # (held in both hands: both moved out together, along the torso's way out at the deepest point)
            # (the ways tried: the torso's way out at the deepest point, away from her middle level, her front; up to three steps)
            cur, d0, fails = fr, float(d.max()), 0
            for step in range(3):
                W = f.rig.world(cur); X = f.b.skin(W); P = pts_fn(f, W); d = f.b.inside(W, P, Xall=X) * 100
                if d.max() <= lim: break
                k = int(np.argmax(d)); c = X[f.b.tidx].mean(0)
                T, N, kd = f.torso_now(X); _, j, nrm = f.depth(P[k:k + 1], (T, N, kd), np.zeros(1))
                nrm = np.asarray(nrm, float).reshape(-1)[:3]
                out = P[k] - c; out[1] = 0.0
                ways = f.hand_ways(W, "lr", [w for w in (nrm, out, np.asarray(f.b.fwd, float)) if np.linalg.norm(w) > 1e-6])
                best = None
                for w in ways:
                    for cm in (1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20):
                        W2, nm = f.move_hands(cur, W, "lr", w * cm * 0.01)
                        if W2 is None: fails += 1; continue
                        X2 = f.b.skin(W2)
                        d2 = f.b.inside(W2, pts_fn(f, W2), Xall=X2).max() * 100
                        arm2 = max(f.side_depth(W2, s_, f.torso_now(X2))[0] for s_ in "lr") if d2 <= lim else 0.0
                        c_ = max(0.0, d2 - lim) ** 2 * 100 + max(0.0, arm2 - f.limits["arms_in"]) ** 2 * 100 + 0.3 * cm * cm + f.joint_cost(W2, W)
                        if best is None or c_ < best[0]: best = (c_, W2, nm, d2)
                if best is None or best[3] >= d.max() - 0.05: break
                cur = f.apply(cur, best[1], best[2])
            if os.environ.get("A30_DEBUG"):
                Wf = f.rig.world(cur); dfin = float(f.b.inside(Wf, pts_fn(f, Wf), Xall=f.b.skin(Wf)).max() * 100)
                print(f"A30DBG {name} frame {i}: {d0:.2f} -> {dfin:.2f} cm, reach fails {fails}")
            return cur
        ax = np.cross(P[k] - S, P[k] - c)
        if np.linalg.norm(ax) < 1e-9: return fr
        best = None
        for ang in list(range(2, 31, 2)) + list(range(-2, -31, -2)):
            W2, nm = f.swing_arm(fr, W, side, ax, ang)
            d2 = f.b.inside(W2, pts_fn(f, W2), Xall=f.b.skin(W2)).max() * 100
            arm_d, _, _ = f.side_depth(W2, side, f.torso_now(f.b.skin(W2))) if d2 <= lim else (0.0, None, None)
            c_ = max(0.0, d2 - lim) ** 2 * 100 + max(0.0, arm_d - f.limits["arms_in"]) ** 2 * 100 + 0.01 * ang * ang + f.joint_cost(W2, W)
            if best is None or c_ < best[0]: best = (c_, ang)
        W2, nm = f.swing_arm(fr, W, side, ax, best[1])
        return f.apply(fr, W2, nm)
    return extra, extra_fix


def along_hand(rig, bone, local_pts):
    """pts_fn for points fixed in a bone's pose frame (Blender's pose-bone matrix: its head, its axes; in the armature's units)"""
    hi = rig.idx[bone]; L = np.c_[np.asarray(local_pts, float), np.ones(len(local_pts))]
    return lambda f, W: (L @ W[hi].T)[:, :3]


def _gl_world(J, name):
    par = {}
    for i, nd in enumerate(J["nodes"]):
        for c in nd.get("children", []): par[c] = i
    idx = next(i for i, nd in enumerate(J["nodes"]) if nd.get("name") == name)
    def wm(i):
        nd = J["nodes"][i]
        Mi = np.array(nd["matrix"], float).reshape(4, 4).T if "matrix" in nd else M.trs(nd.get("translation", [0, 0, 0]), nd.get("rotation", [0, 0, 0, 1]), nd.get("scale", [1, 1, 1]))
        return Mi if i not in par else wm(par[i]) @ Mi
    return wm(idx)


def bow_string(rig, export, hero, clip="W5_Bow"):
    """pts_fn of the bow's string as the audit takes it (the line between its tips) in her left hand, the game's own bow and grip
    (the viewer's export: <export>/<hero>/weapons.json and its mesh) carried by her hand's turn from the rest; None without the export"""
    try:
        d = os.path.join(export, hero); W_ = json.load(open(os.path.join(d, "weapons.json"), encoding="utf-8"))["weapons"]
        w = next(w for w in W_ if any(clip in a for a in (w.get("attacks") or [])) and w.get("mesh"))
        P = M.weapon_points(os.path.join(export, "weapons", w["mesh"] + ".glb"))
        J, _ = M.read_glb(os.path.join(d, "mesh.glb"))
    except Exception as ex:
        print("A30FIX: no bow string (%s)" % ex); return None
    a, b = M.bow_tips(P); seg = np.array([a + (b - a) * k / 19 for k in range(20)])
    G = M.trs(M.UE_T(w["grip"]["t"]), M.UE_Q(w["grip"]["q"]), M.UE_S(w["grip"]["s"]))
    He = _gl_world(J, w["bone"])
    off = (np.c_[seg, np.ones(20)] @ (He @ G).T)[:, :3] - He[:3, 3]
    body_pts = M.weapon_points(os.path.join(d, "mesh.glb"))
    k = (rig.body.P[:, 1].max() - rig.body.P[:, 1].min()) / max(body_pts[:, 1].max() - body_pts[:, 1].min(), 1e-6)
    hi = rig.idx[w["bone"]]; R0 = rig.body.world_rest[hi][:3, :3]; R0 = R0 / np.linalg.norm(R0, axis=0)
    off_k = off * k

    def pts(f, W):
        R = W[hi][:3, :3]; R = R / np.linalg.norm(R, axis=0)
        return W[hi][:3, 3] + off_k @ (R @ R0.T).T
    print("A30FIX bow string: %s in %s (grip of %s), scaled %.3f" % (w["mesh"], w["bone"], hero, k))
    return pts


def lowest(fixer, frames):
    """her skin's lowest point at each frame (cm, glTF's up)"""
    return [round(float(fixer.b.skin(fixer.rig.world(fr))[:, 1].min()) * 100, 1) for fr in frames]


# ---------------------------------------------------------------- a GLB's clips solved again (the clips carried onto another body)
LINKED_CLIPS = ("Shoot", "W5_Shoot")        # (clips holding one thing in both hands: the crossbow's)


def sample_action(arm, act, scene):
    import bpy
    ad = arm.animation_data or arm.animation_data_create()
    ad.action = act
    if hasattr(ad, "action_slot") and getattr(act, "slots", None): ad.action_slot = act.slots[0]
    f0, f1 = [int(round(v)) for v in act.frame_range]
    out = []
    for t in range(f0, f1 + 1):
        scene.frame_set(t); out.append({pb.name: pb.matrix_basis.decompose() for pb in arm.pose.bones})
    ad.action = None
    return f0, out


def key_action(arm, name, f0, frames):
    """a new action of these frames, keyed at f0.. (each bone's location, turn and scale, as tripo_build keys them)"""
    import bpy
    new = bpy.data.actions.new(name); new.use_fake_user = True
    ad = arm.animation_data or arm.animation_data_create(); ad.action = new
    if hasattr(ad, "action_slot") and hasattr(new, "slots"):
        try: ad.action_slot = new.slots.new('OBJECT', arm.name)
        except Exception: pass
    for i, fr in enumerate(frames):
        for pb in arm.pose.bones:
            if pb.name not in fr: continue
            l_, q_, s_ = fr[pb.name]
            pb.location = l_; pb.rotation_quaternion = q_; pb.scale = s_
            for prop in ("location", "rotation_quaternion", "scale"): pb.keyframe_insert(prop, frame=f0 + i, group=pb.name)
    ad.action = None
    return new


def main():
    """blender -b -P anim30_fix.py -- <in.glb> <out.glb> <tag> <clip,clip,...> [--free <clip>:<sides>,...] [--record <json> <key>]
    [--bow <viewer export> <hero>] [--dry]: the GLB's clips named (their action's name before any '.') solved again on its own body; every other clip and the body
    kept; written as a GLB again (tripo_build's input: the Rogue's and the Martial Artist's clips carried onto their bodies)"""
    import bpy, time
    argv = sys.argv[sys.argv.index("--") + 1:]
    src, dst, tag, names = argv[0], argv[1], argv[2], [n for n in argv[3].split(",") if n]
    opt = {}; i = 4
    while i < len(argv):
        if argv[i] == "--free": opt["free"] = dict(x.split(":") for x in argv[i + 1].split(",")); i += 2
        elif argv[i] == "--record": opt["record"] = (argv[i + 1], argv[i + 2]); i += 3
        elif argv[i] == "--dry": opt["dry"] = True; i += 1
        elif argv[i] == "--bow": opt["bow"] = (argv[i + 1], argv[i + 2]); i += 3
        else: raise SystemExit("anim30_fix: unknown argument " + argv[i])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    bpy.ops.import_scene.gltf(filepath=src)
    arm = next(o for o in sc.objects if o.type == 'ARMATURE')
    meshes = [o for o in sc.objects if o.type == 'MESH' and o.vertex_groups]
    for o in [o for o in sc.objects if o.type == 'MESH' and o not in meshes]: bpy.data.objects.remove(o, do_unlink=True)
    ad = arm.animation_data
    if ad:
        for t in list(ad.nla_tracks): ad.nla_tracks.remove(t)
        ad.action = None
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'; pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    zs = [(meshes[0].matrix_world @ v.co).z for v in meshes[0].data.vertices]
    cm = (max(zs) - min(zs)) / 170.0
    fps = sc.render.fps / sc.render.fps_base
    t0 = time.time(); rig = RigBody(arm, meshes, cm); fx = Fixer(rig, tag); fx.sub = max(SUB, int(math.ceil(120.0 / fps)))
    print("A30FIX %s: %d vertices, arms %d, %.0f fps (in-betweens %d a frame), limits %s (%.0f s)" % (
        tag, len(rig.body.P), len(rig.arm_idx), fps, fx.sub, {k: round(v, 1) for k, v in fx.limits.items()}, time.time() - t0))
    acts = {a.name.split(".")[0]: a for a in bpy.data.actions}
    rec = {}
    for n in names:
        act = acts.get(n)
        if act is None: print("A30FIX %s: no clip %s (%s)" % (tag, n, sorted(acts))); continue
        # (the glTF import lays a clip's keys at the scene's rate (24 after the factory settings) and the frames are sampled whole: a
        # clip keyed at another rate would be resampled (PR #317's review). The carried clips are keyed at 24 (measured); refuse others)
        fcs = list(getattr(act, "fcurves", None) or [])
        for ly in getattr(act, "layers", []):                     # (Blender 5's layered actions keep them in channel bags)
            for st in ly.strips:
                for cb in getattr(st, "channelbags", []): fcs += list(cb.fcurves)
        assert fcs, "A30FIX %s: %s has no curves to read its keys from" % (tag, n)
        offk = [k.co.x for fc in fcs for k in fc.keyframe_points if abs(k.co.x - round(k.co.x)) > 1e-3]
        if offk: raise SystemExit("A30FIX %s: %s's keys are not on whole frames at %.0f fps (%s ...): give the scene the clip's own rate" % (tag, n, fps, offk[:3]))
        t1 = time.time(); f0, frames = sample_action(arm, act, sc)
        extra = extra_fix = None
        if "Bow" in n and "bow" in opt:
            pf = bow_string(rig, *opt["bow"])
            if pf: extra, extra_fix = held("string_in", "l", pf)
        before = fx.report(frames, extra)
        # (the crossbow's Shoot holds it in both hands: solved linked, as weapon5_clips' W5_Shoot)
        fixed, log = fx.fix(frames, free=opt.get("free", {}).get(n, ""), extra=extra, extra_fix=extra_fix, label=n,
                            linked=("held" if n in LINKED_CLIPS else False)) if not opt.get("dry") else (frames, {"rounds": []})
        after = fx.report(fixed, extra)
        lo0, lo1 = lowest(fx, frames), lowest(fx, fixed)
        rec[n] = {"frames": len(frames), "fps": fps, "rounds": log["rounds"], "jump_after": log.get("jump_after"), "continuity": log.get("continuity"), "moves": len(log.get("moves", [])), "floor_lift_cm": log.get("floor_lift_cm", 0.0),
                  "lowest_cm": {"before": min(lo0), "after": min(lo1), "worst_drop": round(max(a - b for a, b in zip(lo0, lo1)), 1)},
                  "seconds": round(time.time() - t1, 0), "before": before, "after": after}
        print("A30FIX", tag, summary_line(n, {"before": before, "after": after}), "lowest %.1f -> %.1f cm (%.0f s)" % (min(lo0), min(lo1), time.time() - t1))
        if not opt.get("dry"):
            old = act.name; bpy.data.actions.remove(act)
            key_action(arm, old, f0, fixed)
    if "record" in opt:
        merge_solve(opt["record"][0], opt["record"][1], rec, "the list of 2026-12-19, PRs 11 and 12: clips carried onto a hero's body "
                    "(martialartist3_retarget.py's GLB) solved again on it by anim30_fix.py's GLB pass; each measure: the samples past its "
                    "limit (frames, in-betweens), the worst and its frame, the limit; her lowest point before and after")
    if not opt.get("dry"):
        for pb in arm.pose.bones: pb.matrix_basis.identity()
        bpy.ops.object.select_all(action='DESELECT')
        for o in [arm] + meshes: o.select_set(True)
        os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True)
        bpy.ops.export_scene.gltf(filepath=dst, export_format='GLB', use_selection=True, export_animations=True, export_animation_mode='ACTIONS',
                                  export_force_sampling=True, export_skins=True, export_yup=True, export_apply=False)
    print("A30FIX DONE")


if __name__ == "__main__":
    main()
