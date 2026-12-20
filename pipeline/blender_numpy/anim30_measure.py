"""The heroes' clips measured on their skinned bodies (the list of 2026-12-19, docs/improvements30.txt, PR 2).

The user inspected the clips in the three.js viewer and saw elbows and forearms inside the body, knees bent backwards, wrists
twisted, the upper arm pinched at the elbow, the maul held by its head and the bow's string through her chest. This module
measures each of those on the viewer's own data (922's export: each hero's mesh.glb with its skin, each clip's glb, the weapons'
glbs and their fits in weapons.json), at every 1/30 s, as the page poses them:

- arms_in: the vertices of the arms (upper arm, forearm, hand and their twist bones) inside the torso. The torso is a star-shaped
  profile per 2 cm slice of each torso bone (pelvis, spines), taken from her rest pose's torso vertices in that bone's frame: in
  each slice, 36 sectors round the bone, each the outer radius of her skin there (the cloak's, hair's and the arms' own vertices
  are not torso). A point is inside when it lies in a slice of a bone's span and nearer the bone's line than the slice's outer
  radius at its angle, less the arm's own skin (SKIN_CM). Reported as frames and the deepest, in cm, with its time.
- elbow_back / knee_back: a joint bent the wrong way about its hinge (the hinge from the rest pose: the elbow flexes toward her
  front, the knee toward her back), in degrees; elbow_off: the elbow's bend out of its hinge's plane.
- wrist: the hand's swing off the forearm's line and its twist about it against the rest pose, in degrees.
- pinch: the share of the upper arm's thickness lost near the elbow (its vertices 5 to 25 % of its length from the elbow, their
  distance from the bone's line, posed against rest).
- grip (a clip with a weapon): the weapon's width across its long axis where her palm is (from its own vertices; under 7.5 cm is a
  handle) and the palm's place along it from the head end (0 at the head, 1 at the butt; the head is the end of more volume).
- string (a bow): the segment between the bow's two tips against the torso, deepest cm.

numpy only: importable from Blender's Python as well (the solvers take the same measures).
python anim30_measure.py <export dir> <hero> [--clips part,part] [--json out.json]"""
import re
import json, math, os, struct, sys
import numpy as np

SKIN_CM = 1.0                       # (an arm resting against her: its own skin's thickness is not "inside")
SLICE_CM = 2.0
SECTORS = 36
TORSO = ("pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05")
NOT_BODY = ("cloak", "cape", "hair", "skirt", "ponytail", "braid", "tail", "breast", "jiggle")
ARM_BONES = ("clavicle", "upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")
CT = {5126: np.float32, 5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5120: np.int8, 5122: np.int16}
NC = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


# ---------------------------------------------------------------- glTF
def read_glb(path):
    raw = open(path, "rb").read()
    n = struct.unpack("<I", raw[12:16])[0]
    J = json.loads(raw[20:20 + n])
    o = 20 + n
    B = raw[o + 8:o + 8 + struct.unpack("<I", raw[o:o + 4])[0]] if o + 8 <= len(raw) else b""
    return J, B


def acc(J, B, i):
    a = J["accessors"][i]
    v = J["bufferViews"][a["bufferView"]]
    dt = CT[a["componentType"]]
    k = NC[a["type"]]
    item = np.dtype(dt).itemsize * k
    stride = v.get("byteStride", item)
    off = v.get("byteOffset", 0) + a.get("byteOffset", 0)
    if stride == item:
        out = np.frombuffer(B, dt, a["count"] * k, off).reshape(a["count"], k)
    else:
        out = np.stack([np.frombuffer(B, dt, k, off + e * stride) for e in range(a["count"])])
    if a.get("normalized"):
        out = out.astype(np.float64) / np.iinfo(dt).max
    return out.astype(np.float64) if dt == np.float32 else out


def q2m(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def trs(t, q, s):
    M = np.eye(4)
    M[:3, :3] = q2m(q) * np.asarray(s)[None, :]
    M[:3, 3] = t
    return M


def slerp(a, b, f):
    d = float(np.dot(a, b))
    if d < 0: b, d = -b, -d
    if d > 0.9995: r = a + f * (b - a)
    else:
        th = math.acos(d)
        r = (math.sin((1 - f) * th) * a + math.sin(f * th) * b) / math.sin(th)
    return r / np.linalg.norm(r)


class Body:
    """a hero's skinned mesh, its skeleton and its rest pose (glTF metres; measures in cm)"""

    def __init__(self, mesh_glb):
        J, B = read_glb(mesh_glb)
        self.J = J
        self.nodes = J["nodes"]
        self.parent = {}
        for i, nd in enumerate(self.nodes):
            for c in nd.get("children", []): self.parent[c] = i
        self.name = {i: nd.get("name") for i, nd in enumerate(self.nodes)}
        self.index = {nd.get("name"): i for i, nd in enumerate(self.nodes) if nd.get("name")}
        self.rest = {i: (np.array(nd.get("translation", [0, 0, 0]), float), np.array(nd.get("rotation", [0, 0, 0, 1]), float),
                         np.array(nd.get("scale", [1, 1, 1]), float)) for i, nd in enumerate(self.nodes)}
        # (every skin's joints in one list, each skinned node's primitives read with its own skin's offset; a primitive with no
        #  joints (a rigid part) is left out, and the influences are padded to the widest primitive's)
        self.joints, ibm, joff = [], [], []
        for sk in J.get("skins", []):
            joff.append(len(self.joints)); self.joints += sk["joints"]
            ibm.append(acc(J, B, sk["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1))
        self.ibm = np.concatenate(ibm)
        P, Jn, W, F = [], [], [], []
        base, skipped = 0, 0
        for nd in self.nodes:
            if "mesh" not in nd: continue
            if "skin" not in nd: skipped += 1; continue
            off = joff[nd["skin"]]
            for p in J["meshes"][nd["mesh"]]["primitives"]:
                a = p["attributes"]
                jj = [acc(J, B, a[k]).astype(np.int64) for k in sorted(a) if k.startswith("JOINTS_")]
                ww = [acc(J, B, a[k]).astype(np.float64) for k in sorted(a) if k.startswith("WEIGHTS_")]
                if not jj or len(jj) != len(ww): skipped += 1; continue
                P.append(acc(J, B, a["POSITION"]))
                if "indices" in p: F.append(acc(J, B, p["indices"]).reshape(-1, 3).astype(np.int64) + base)
                base += len(P[-1])
                Jn.append(np.concatenate(jj, 1) + off); W.append(np.concatenate(ww, 1))
        self.skipped_parts = skipped
        width = max(j.shape[1] for j in Jn)
        Jn = [np.pad(j, ((0, 0), (0, width - j.shape[1]))) for j in Jn]
        W = [np.pad(w, ((0, 0), (0, width - w.shape[1]))) for w in W]
        self.P = np.concatenate(P).astype(np.float64)
        self.F = np.concatenate(F) if F else np.zeros((0, 3), np.int64)
        self.Jn = np.concatenate(Jn)
        self.W = np.concatenate(W)
        self._setup()

    @classmethod
    def from_arrays(cls, names, parent, rest, joints, ibm, P, F, Jn, W):
        """a body from arrays (anim30_fix.py: Blender's rig): node names, {child: parent}, {node: (t, q, s)}, the skinned joints' nodes,
        their inverse bind matrices (n, 4, 4), the rest vertices (glTF's frame: metres, Y up), the triangles, the joints' indices and
        weights per vertex (into `joints`)"""
        self = cls.__new__(cls)
        self.J = None
        self.nodes = [{"name": n} for n in names]
        self.parent = dict(parent)
        self.name = {i: n for i, n in enumerate(names)}
        self.index = {n: i for i, n in enumerate(names) if n}
        self.rest = dict(rest)
        self.joints = list(joints); self.ibm = np.asarray(ibm, float)
        self.P = np.asarray(P, float); self.F = np.asarray(F, np.int64)
        self.Jn = np.asarray(Jn, np.int64); self.W = np.asarray(W, float)
        self.skipped_parts = 0
        self._setup()
        return self

    def _setup(self):
        self.W /= np.maximum(self.W.sum(1, keepdims=True), 1e-9)
        self.influences = self.Jn.shape[1]
        jn = [self.name[j] or "" for j in self.joints]
        dom = self.Jn[np.arange(len(self.P)), self.W.argmax(1)]
        self.dom = np.array([jn[d] for d in dom])
        low = lambda s: s.lower()
        self.is_arm = np.array([any(low(n).startswith(b) for b in ARM_BONES) for n in self.dom])
        # (the shoulder is not tested: its clavicle's and the upper arm's first 75 % sink into the chest's side in every idle, the
        #  skinning's own collapse at the armpit; the faults are the elbow, the forearm and the hand in her body)
        self._rest_for_arm = True
        self.side = np.array([("l" if low(n).endswith("_l") else "r" if low(n).endswith("_r") else "") for n in self.dom])
        # (a vertex with any weight on the cloak, the hair or a breast's bone is not the torso's surface)
        loose = np.zeros(len(self.P), bool)
        for k in range(self.Jn.shape[1]):
            nm = np.array([low(jn[j]) for j in self.Jn[:, k]])
            loose |= (self.W[:, k] > 0.05) & np.array([any(s in n for s in NOT_BODY) for n in nm])
        self.is_torso = np.isin(self.dom, TORSO) & ~loose
        self.tidx = np.where(self.is_torso)[0]
        self.tF = self.F[self.is_torso[self.F].all(1)]
        self.world_rest = self.world({})
        self.rest_skin = self.skin(self.world_rest)
        for side in "lr":
            ua, la = f"upperarm_{side}", f"lowerarm_{side}"
            if ua not in self.index or la not in self.index: continue
            A0 = self.world_rest[self.index[ua]][:3, 3]; A1 = self.world_rest[self.index[la]][:3, 3]
            u = A1 - A0; Ln = np.linalg.norm(u); u /= max(Ln, 1e-9)
            f = (self.rest_skin - A0) @ u / max(Ln, 1e-9)
            shoulder = (self.side == side) & (np.char.startswith(np.char.lower(self.dom.astype(str)), "clavicle")
                                              | (np.char.startswith(np.char.lower(self.dom.astype(str)), "upperarm") & (f < 0.75)))
            self.is_arm &= ~shoulder
        self._profile()
        self._hinges()
        # (an arm's vertex inside the torso's profile at rest (the shoulder's, the armpit's) counts only what it goes deeper)
        # (skin on her chest's side weighted to the upper arm lies on the torso at rest: within 4 cm of its surface it is not the arm)
        near = np.zeros(len(self.P), bool)
        near[self.is_arm] = self.inside(self.world_rest, self.rest_skin[self.is_arm], signed=True, Xall=self.rest_skin) > -0.04
        self.is_arm &= ~near
        self.rest_in = self.inside(self.world_rest, self.rest_skin[self.is_arm], Xall=self.rest_skin)

    # ---- posing
    def world(self, local):
        """each node's world matrix, local: node -> (t, q, s) over the rest"""
        W = {}
        def get(i):
            if i in W: return W[i]
            t, q, s = local.get(i, self.rest[i])
            M = trs(t, q, s)
            p = self.parent.get(i)
            W[i] = M if p is None else get(p) @ M
            return W[i]
        for i in range(len(self.nodes)): get(i)
        return W

    def skin(self, W):
        mats = np.stack([W[j] @ self.ibm[k] for k, j in enumerate(self.joints)])     # (joints, 4, 4)
        P = np.c_[self.P, np.ones(len(self.P))]
        out = np.zeros((len(self.P), 3))
        for k in range(self.Jn.shape[1]):
            M = mats[self.Jn[:, k]]                                                     # (n, 4, 4)
            out += self.W[:, k:k + 1] * np.einsum("nij,nj->ni", M, P)[:, :3]
        return out

    def pos(self, W, name):
        return W[self.index[name]][:3, 3]

    # ---- the torso's profile (in each torso bone's rest frame)
    def _profile(self):
        self.prof = {}
        for b in TORSO:
            if b not in self.index: continue
            i = self.index[b]
            sel = self.is_torso & (self.dom == b)
            if sel.sum() < 30: continue
            inv = np.linalg.inv(self.world_rest[i])
            L = (np.c_[self.rest_skin[sel], np.ones(sel.sum())] @ inv.T)[:, :3]
            # (the bone's own axis: the longest spread of its vertices)
            c = L.mean(0)
            u, s, vt = np.linalg.svd(L - c, full_matrices=False)
            ax = vt[0] if abs(vt[0][np.argmax(abs(vt[0]))]) > 0 else vt[0]
            h = (L - c) @ ax
            e1 = vt[1]; e2 = np.cross(ax, e1)
            r2 = L - c - np.outer(h, ax)
            ang = np.arctan2(r2 @ e2, r2 @ e1)
            rad = np.linalg.norm(r2, axis=1)
            lo, hi = h.min(), h.max()
            n = max(1, int(math.ceil((hi - lo) * 100 / SLICE_CM)))
            R = np.zeros((n, SECTORS))
            si = np.clip(((h - lo) / (hi - lo + 1e-9) * n).astype(int), 0, n - 1)
            se = ((ang + math.pi) / (2 * math.pi) * SECTORS).astype(int) % SECTORS
            np.maximum.at(R, (si, se), rad)
            # (an empty sector takes its neighbours' smaller: no reach through a gap in the sampling)
            for _ in range(3):
                z = R == 0
                if not z.any(): break
                nb = np.minimum(np.roll(R, 1, 1) + (np.roll(R, 1, 1) == 0) * 9, np.roll(R, -1, 1) + (np.roll(R, -1, 1) == 0) * 9)
                R[z] = np.where(nb[z] < 9, nb[z], 0)
            self.prof[b] = (i, c, ax, e1, e2, lo, hi, n, R)

    def inside(self, W, X, signed=False, Xall=None):
        """depth (m) of each point X inside the torso (0 outside), posed by W; signed: negative outside.
        Against the posed torso's own surface: each point's nearest torso vertices (4) and their normals (from the torso's faces);
        inside when it lies behind them (their mean of -(p - q) . n), the torso's surface being closed but for its rims."""
        Xs = (Xall if Xall is not None else self.skin(W))
        T = Xs[self.tidx]
        N = np.zeros_like(Xs)
        a, b, c = Xs[self.tF[:, 0]], Xs[self.tF[:, 1]], Xs[self.tF[:, 2]]
        fn = np.cross(b - a, c - a)
        for k in range(3): np.add.at(N, self.tF[:, k], fn)
        N = N[self.tidx]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
        if len(X) == 0: return np.zeros(0)
        dist, nn = nearest4(T, X)
        d = -np.einsum("nkj,nkj->nk", X[:, None, :] - T[nn], N[nn]).mean(1)
        # (a point behind a surface point's plane but off to its side is not inside: a hand by her thigh reads "behind" the crotch's
        #  downward normals 21 cm off. Inside, the nearest surface lies along the inward normal: depth ~ distance, 15 cm at most)
        r = dist.mean(1)
        along = (d >= 0.6 * r) & (r <= 0.15)
        d = np.where(d > 0, np.where(along, d, 0.0), d)
        return d if signed else np.maximum(d, 0.0)

    # ---- the joints' hinges (from the rest pose)
    def _hinges(self):
        W = self.world_rest
        fwd = self._forward()
        self.fwd = fwd
        self.hinge = {}
        for side in "lr":
            for (a, b, c, toward) in (("upperarm", "lowerarm", "hand", fwd), ("thigh", "calf", "foot", -fwd)):
                A, Bn, C = f"{a}_{side}", f"{b}_{side}", f"{c}_{side}"
                if not all(x in self.index for x in (A, Bn, C)): continue
                u = self.pos(W, Bn) - self.pos(W, A); u /= np.linalg.norm(u)
                # (the hinge: the joint flexes its far bone toward `toward`, about the axis across both)
                hg = np.cross(u, toward); hg /= np.linalg.norm(hg)
                Rinv = W[self.index[A]][:3, :3].T
                self.hinge[(a, side)] = (A, Bn, C, Rinv @ hg)

    def _forward(self):
        """her front (glTF): from the heels to the toes"""
        W = self.world_rest
        f = np.zeros(3)
        for s in "lr":
            if f"foot_{s}" in self.index and f"ball_{s}" in self.index:
                f += self.pos(W, f"ball_{s}") - self.pos(W, f"foot_{s}")
        if np.linalg.norm(f) < 1e-6:
            for s in "lr":
                for t in (f"toes_{s}", f"toe_{s}", f"ball_{s}_end"):
                    if f"foot_{s}" in self.index and t in self.index:
                        f += self.pos(W, t) - self.pos(W, f"foot_{s}"); break
        f[1] = 0
        if np.linalg.norm(f) < 1e-6:
            self.front_guessed = True
            return np.array([0.0, 0.0, 1.0])
        return f / np.linalg.norm(f)


def nearest4(T, X):
    """each point of X's 4 nearest of T: (distances, indices); scipy's tree, else Blender's (mathutils: Blender's Python has no scipy),
    else numpy in blocks"""
    try:
        from scipy.spatial import cKDTree
        return cKDTree(T).query(X, k=4)
    except ImportError:
        pass
    try:
        from mathutils.kdtree import KDTree
        kd = KDTree(len(T))
        for i, t in enumerate(T): kd.insert(t, i)
        kd.balance()
        nn = np.zeros((len(X), 4), np.int64); dist = np.zeros((len(X), 4))
        for j, x in enumerate(X):
            got = kd.find_n(x, 4)
            for k, (_, i, d) in enumerate(got): nn[j, k] = i; dist[j, k] = d
        return dist, nn
    except ImportError:
        pass
    nn = np.zeros((len(X), 4), np.int64); dist = np.zeros((len(X), 4))
    for o in range(0, len(X), 512):
        D = ((X[o:o + 512, None, :] - T[None]) ** 2).sum(2)
        nn[o:o + 512] = np.argsort(D, 1)[:, :4]; dist[o:o + 512] = np.sqrt(np.take_along_axis(D, nn[o:o + 512], 1))
    return dist, nn


class Clip:
    def __init__(self, body, clip_glb, root_lock=False, anim=0):
        J, B = read_glb(clip_glb)
        if isinstance(anim, str):
            anim = next(i for i, a in enumerate(J["animations"]) if a.get("name") == anim)
        an = J["animations"][anim]
        self.ch = []
        self.length = 0.0
        for c in an["channels"]:
            nm = J["nodes"][c["target"]["node"]].get("name")
            if nm not in body.index or (root_lock and nm == "root"): continue
            s = an["samplers"][c["sampler"]]
            t = acc(J, B, s["input"])[:, 0]
            v = acc(J, B, s["output"])
            self.ch.append((body.index[nm], c["target"]["path"], t, v, s.get("interpolation", "LINEAR")))
            self.length = max(self.length, float(t[-1]) if len(t) else 0)
        self.body = body

    def local(self, T):
        out = {}
        for i, path, t, v, mode in self.ch:
            tt, q, s = out.get(i, self.body.rest[i])
            k = int(np.searchsorted(t, T, side="right")) - 1
            if k < 0: val = v[0]
            elif k >= len(t) - 1 or mode == "STEP": val = v[min(k, len(t) - 1)]
            else:
                f = (T - t[k]) / max(t[k + 1] - t[k], 1e-9)
                val = slerp(v[k], v[k + 1], f) if path == "rotation" else v[k] * (1 - f) + v[k + 1] * f
            if path == "translation": tt = np.array(val, float)
            elif path == "rotation": q = np.array(val, float)
            elif path == "scale": s = np.array(val, float)
            out[i] = (tt, q, s)
        return out


def joint_bend(body, W, key):
    """(signed bend about the hinge in degrees: + the right way, - the wrong way; degrees out of the hinge's plane)"""
    A, Bn, C, hl = body.hinge[key]
    a = body.pos(W, Bn) - body.pos(W, A); a /= np.linalg.norm(a)
    b = body.pos(W, C) - body.pos(W, Bn); b /= np.linalg.norm(b)
    hg = W[body.index[A]][:3, :3] @ hl
    ang = math.degrees(math.acos(max(-1.0, min(1.0, float(np.dot(a, b))))))
    if ang < 8: return ang, 0.0
    n = np.cross(a, b); n /= np.linalg.norm(n)
    s = float(np.dot(n, hg))
    off = math.degrees(math.acos(max(-1.0, min(1.0, abs(s)))))
    return (ang if s >= 0 else -ang), off


def wrist(body, W, side):
    f, h = f"lowerarm_{side}", f"hand_{side}"
    if f not in body.index or h not in body.index: return 0.0, 0.0
    fi, hi = body.index[f], body.index[h]
    R0 = body.world_rest[fi][:3, :3].T @ body.world_rest[hi][:3, :3]
    R = W[fi][:3, :3].T @ W[hi][:3, :3]
    D = R @ R0.T                                         # (the hand's turn against the forearm over its rest, in the forearm's frame)
    # (the forearm's line in its own frame: from the elbow to the wrist at rest)
    ax = np.linalg.inv(body.world_rest[fi])[:3, :3] @ (body.world_rest[hi][:3, 3] - body.world_rest[fi][:3, 3])
    ax = ax / max(np.linalg.norm(ax), 1e-9)
    # (swing: the forearm's line carried by D; twist: what is left about it)
    d = D @ ax
    swing = math.degrees(math.acos(max(-1.0, min(1.0, float(np.dot(d, ax))))))
    perp = np.cross(ax, [0.0, 0.0, 1.0] if abs(ax[2]) < 0.9 else [1.0, 0.0, 0.0]); perp /= np.linalg.norm(perp)
    # (remove the swing, then read the turn of a perpendicular about the line)
    v = np.cross(d, ax)
    if np.linalg.norm(v) > 1e-9:
        v /= np.linalg.norm(v); th = math.acos(max(-1.0, min(1.0, float(np.dot(d, ax)))))
        K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
        Rs = np.eye(3) + math.sin(th) * K + (1 - math.cos(th)) * K @ K
    else: Rs = np.eye(3)
    p2 = Rs @ (D @ perp)
    tw = math.degrees(math.atan2(float(np.dot(np.cross(perp, p2), ax)), float(np.dot(perp, p2))))
    return swing, tw


# (rogue_clips' limits, as 868's bluntclips29 reads a wrist in play: flexion toward the palm +, deviation toward the thumb +, twist)
WR_FLEX, WR_DEV, WR_TWIST = (-50.0, 60.0), (-30.0, 15.0), (-80.0, 80.0)


def _rot3(m):
    u, _, vt = np.linalg.svd(np.asarray(m, float)[:3, :3]); return u @ vt


def wrist_parts(body, W, side):
    """(flexion, deviation, twist, degrees past rogue_clips' limits) of a wrist: the hand's turn against the forearm over its rest
    (868's bc29_wrist, rogue_clips.wrist_of: the hand's way to the middle finger, across the knuckles toward the thumb, the palm's
    normal); None when the rig has no fingers. The audit's swing (wrist()) is one angle, blind to which way: a forearm turned about
    its own line keeps the swing and turns flexion into deviation, whose range is 15 degrees one way (the list of 2026-12-19, PR 10)"""
    names = [f"lowerarm_{side}", f"hand_{side}", f"middle_01_{side}", f"index_01_{side}", f"pinky_01_{side}"]
    if any(n not in body.index for n in names): return None
    fi, hi, mi, ii, pi = (body.index[n] for n in names)
    R = body.world_rest
    F0, H0 = _rot3(R[fi]), _rot3(R[hi]); F, H = _rot3(W[fi]), _rot3(W[hi])
    def unit(v): return v / max(np.linalg.norm(v), 1e-12)
    ax0 = unit(F0.T @ (R[mi][:3, 3] - R[hi][:3, 3]))
    t0 = F0.T @ (R[ii][:3, 3] - R[pi][:3, 3]); t0 = unit(t0 - np.dot(t0, ax0) * ax0)
    p0 = unit(np.cross(ax0, t0))
    if np.dot(p0, F0.T @ np.array([0.0, -1.0, 0.0])) < 0: p0 = -p0          # (toward the palm: the palms face down at rest; glTF's Y up)
    D = F.T @ H @ H0.T @ F0                                                  # (a forearm-frame way at rest -> the same way now)
    ax = unit(D @ ax0)
    fl = math.degrees(math.atan2(float(np.dot(ax, p0)), float(np.dot(ax, ax0))))
    dv = math.degrees(math.atan2(float(np.dot(ax, t0)), float(np.dot(ax, ax0))))
    t1 = D @ t0; k = np.cross(ax, ax0); sn = np.linalg.norm(k); cs = float(np.dot(ax, ax0))
    if sn > 1e-6:
        kk = k / sn; th = math.atan2(sn, cs)
        t1 = t1 * math.cos(th) + np.cross(kk, t1) * math.sin(th) + kk * np.dot(kk, t1) * (1 - math.cos(th))
    tw = math.degrees(math.atan2(float(np.dot(np.cross(t0, t1), ax0)), float(np.dot(t0, t1))))
    ex = lambda x, r: max(0.0, r[0] - x, x - r[1])
    return fl, dv, tw, max(ex(fl, WR_FLEX), ex(dv, WR_DEV), ex(tw, WR_TWIST))


class Pinch:
    def __init__(self, body, side):
        self.ok = all(x in body.index for x in (f"upperarm_{side}", f"lowerarm_{side}"))
        if not self.ok: return
        self.a, self.b = body.index[f"upperarm_{side}"], body.index[f"lowerarm_{side}"]
        W = body.world_rest
        A, Bp = W[self.a][:3, 3], W[self.b][:3, 3]
        L = np.linalg.norm(Bp - A); u = (Bp - A) / L
        X = body.rest_skin
        h = (X - A) @ u
        near = (h > L * 0.75) & (h < L * 0.95)
        dom = np.array([d.startswith(("upperarm_", "upperarm_twist")) and d.endswith("_" + side) for d in body.dom])
        self.sel = near & dom
        self.ok = self.sel.sum() > 10
        if self.ok: self.r0 = np.mean(np.linalg.norm((X[self.sel] - A) - np.outer(h[self.sel], u), axis=1))

    def loss(self, W, X):
        A, Bp = W[self.a][:3, 3], W[self.b][:3, 3]
        u = (Bp - A) / np.linalg.norm(Bp - A)
        P = X[self.sel] - A
        r = np.mean(np.linalg.norm(P - np.outer(P @ u, u), axis=1))
        return max(0.0, 1 - r / self.r0)


# ---------------------------------------------------------------- weapons
UE_T = lambda t: np.array([t[0], t[2], t[1]]) * 0.01
UE_Q = lambda q: np.array([-q[0], -q[2], -q[1], q[3]])
UE_S = lambda s: np.array([s[0], s[2], s[1]])


def weapon_points(path):
    J, B = read_glb(path)
    pts = []
    par = {}
    for i, nd in enumerate(J["nodes"]):
        for c in nd.get("children", []): par[c] = i
    def wm(i):
        nd = J["nodes"][i]
        M = np.array(nd["matrix"], float).reshape(4, 4).T if "matrix" in nd else trs(nd.get("translation", [0, 0, 0]), nd.get("rotation", [0, 0, 0, 1]), nd.get("scale", [1, 1, 1]))
        return M if i not in par else wm(par[i]) @ M
    for i, nd in enumerate(J["nodes"]):
        if "mesh" not in nd: continue
        M = wm(i)
        for p in J["meshes"][nd["mesh"]]["primitives"]:
            P = acc(J, B, p["attributes"]["POSITION"])
            pts.append((np.c_[P, np.ones(len(P))] @ M.T)[:, :3])
    return np.concatenate(pts) if pts else np.zeros((0, 3))


def weapon_profile(P):
    """the weapon's long axis, its two ends and which is the head (the end of more volume over its last fifth)"""
    c = P.mean(0)
    u = np.linalg.svd(P - c, full_matrices=False)[2][0]
    h = (P - c) @ u
    lo, hi = h.min(), h.max()
    r = np.linalg.norm((P - c) - np.outer(h, u), axis=1)
    L = hi - lo
    def bulk(a, b):
        s = (h >= a) & (h <= b)
        return float(np.mean(r[s] ** 2)) * s.sum() if s.any() else 0.0
    head_hi = bulk(hi - L * 0.2, hi) >= bulk(lo, lo + L * 0.2)
    return c, u, lo, hi, head_hi, h, r


def grip_measure(Wm, palm, prof):
    """(width in cm of the weapon at the palm, the palm's place from the head end 0..1)"""
    c, u, lo, hi, head_hi, h, r = prof
    inv = np.linalg.inv(Wm)
    p = (inv @ np.r_[palm, 1])[:3]
    hp = float((p - c) @ u)
    # (the mesh's units times the fit's scale: along the haft, and across it)
    A = Wm[:3, :3]
    su = float(np.linalg.norm(A @ u))
    v = np.cross(u, [1.0, 0.0, 0.0] if abs(u[0]) < 0.9 else [0.0, 1.0, 0.0]); v /= np.linalg.norm(v)
    w = np.cross(u, v)
    sr = 0.5 * float(np.linalg.norm(A @ v) + np.linalg.norm(A @ w))
    s = np.abs(h - hp) * su < 0.03
    width = float(2 * np.percentile(r[s], 90)) * sr * 100 if s.sum() > 3 else 0.0
    frac = (hi - hp) / (hi - lo) if head_hi else (hp - lo) / (hi - lo)
    return width, float(frac)


def bow_tips(P):
    c = P.mean(0)
    u = np.linalg.svd(P - c, full_matrices=False)[2][0]
    h = (P - c) @ u
    return P[np.argmin(h)], P[np.argmax(h)]


# ---------------------------------------------------------------- one pose
# (wrist_comfort: degrees past rogue_clips' wrist limits (wrist_parts), the measure 868 bluntclips29 holds a blow to 25)
LIMITS = {"arms_in": 0.5, "elbow_back": 10.0, "elbow_off": 45.0, "knee_back": 10.0, "wrist_swing": 75.0, "wrist_twist": 80.0,
          "pinch": 15.0, "string_in": 0.5, "wrist_comfort": 15.0}


def pose_measure(body, W, X=None, pin=None, sides="lr"):
    """the measures of one pose (W: each node's world matrix): per side the arm's depth in the torso (cm past rest and skin), the
    elbow's signed bend and its angle off the hinge's plane, the knee's bend, the wrist's swing and twist, the upper arm's pinch (%);
    {"arms_in": {"l": cm, "r": cm}, "elbow": {s: (bend, off)}, "knee": {s: bend}, "wrist": {s: (swing, twist)}, "pinch": {s: %}}"""
    X = body.skin(W) if X is None else X
    pin = pin or {s: Pinch(body, s) for s in "lr"}
    d = (body.inside(W, X[body.is_arm], Xall=X) - body.rest_in) * 100 - SKIN_CM
    out = {"arms_in": {}, "elbow": {}, "knee": {}, "wrist": {}, "wrist3": {}, "pinch": {}, "X": X}
    side = body.side[body.is_arm]
    for s in sides:
        m = side == s
        out["arms_in"][s] = float(max(d[m].max(), 0.0)) if m.any() else 0.0
        if ("upperarm", s) in body.hinge: out["elbow"][s] = joint_bend(body, W, ("upperarm", s))
        if ("thigh", s) in body.hinge: out["knee"][s] = joint_bend(body, W, ("thigh", s))[0]
        out["wrist"][s] = wrist(body, W, s)
        w3 = wrist_parts(body, W, s)
        if w3 is not None: out["wrist3"][s] = w3
        out["pinch"][s] = pin[s].loss(W, X) * 100 if pin[s].ok else 0.0
    # (every arm vertex counts once, whatever its side: the audit's arms_in)
    out["arms_in_all"] = float(max(d.max(), 0.0)) if len(d) else 0.0
    return out


def pose_excess(m, limits=None):
    """how far a pose's measures go past their limits (limits: LIMITS, or a hero's own); {measure: amount past, 0 when within}"""
    L = dict(LIMITS, **(limits or {}))
    ex = {"arms_in": max(0.0, max(m["arms_in"].values() or [0.0]) - L["arms_in"])}
    eb = [max(0.0, -b - L["elbow_back"]) for b, _ in m["elbow"].values()]
    eo = [max(0.0, off - L["elbow_off"]) if abs(b) > 30 else 0.0 for b, off in m["elbow"].values()]
    ex["elbow_back"] = max(eb or [0.0]); ex["elbow_off"] = max(eo or [0.0])
    ex["knee_back"] = max([max(0.0, -b - L["knee_back"]) for b in m["knee"].values()] or [0.0])
    ex["wrist_swing"] = max([max(0.0, sw - L["wrist_swing"]) for sw, _ in m["wrist"].values()] or [0.0])
    ex["wrist_twist"] = max([max(0.0, abs(tw) - L["wrist_twist"]) for _, tw in m["wrist"].values()] or [0.0])
    ex["pinch"] = max([max(0.0, v - L["pinch"]) for v in m["pinch"].values()] or [0.0])
    ex["wrist_comfort"] = max([max(0.0, w[3] - L["wrist_comfort"]) for w in m.get("wrist3", {}).values()] or [0.0])
    return ex


# ---------------------------------------------------------------- one clip
def audit_clip(body, clip, weapon=None, fps=30):
    """weapon: (bone name, grip dict (UE t, q, s), weapon points, profile, is_bow)"""
    n = max(2, int(round(clip.length * fps)) + 1)
    pin = {s: Pinch(body, s) for s in "lr"}
    R = {"length": round(clip.length, 3), "frames": n, "arms_in": [0, 0.0, 0.0], "elbow_back": [0, 0.0, 0.0],
         "elbow_off": [0, 0.0, 0.0], "knee_back": [0, 0.0, 0.0], "wrist_swing": [0, 0.0, 0.0], "wrist_twist": [0, 0.0, 0.0],
         "pinch": [0, 0.0, 0.0], "wrist_comfort": [0, 0.0, 0.0]}
    if weapon: R["grip"] = None; R["string_in"] = [0, 0.0, 0.0]
    def note(k, bad, v, t):
        if bad: R[k][0] += 1
        if v > R[k][1]: R[k][1], R[k][2] = round(v, 2), round(t, 3)
    arm = body.is_arm
    for f in range(n):
        T = min(clip.length, f / fps)
        W = body.world(clip.local(T))
        X = body.skin(W)
        d = (body.inside(W, X[arm], Xall=X) - body.rest_in) * 100 - SKIN_CM
        dm = float(d.max()) if len(d) else 0.0
        note("arms_in", dm > 0.5, max(dm, 0.0), T)
        for s in "lr":
            if ("upperarm", s) in body.hinge:
                b, off = joint_bend(body, W, ("upperarm", s))
                note("elbow_back", b < -10, max(-b, 0.0), T)
                note("elbow_off", abs(b) > 30 and off > 45, off if abs(b) > 30 else 0.0, T)
            if ("thigh", s) in body.hinge:
                b, off = joint_bend(body, W, ("thigh", s))
                note("knee_back", b < -10, max(-b, 0.0), T)
            sw, tw = wrist(body, W, s)
            note("wrist_swing", sw > 75, sw, T)
            note("wrist_twist", abs(tw) > 80, abs(tw), T)
            w3 = wrist_parts(body, W, s)
            if w3 is not None: note("wrist_comfort", w3[3] > LIMITS["wrist_comfort"], w3[3], T)
            if pin[s].ok:
                lo = pin[s].loss(W, X)
                note("pinch", lo > 0.15, lo * 100, T)
        if weapon:
            bone, grip, P, prof, is_bow = weapon
            G = trs(UE_T(grip["t"]), UE_Q(grip["q"]), UE_S(grip["s"]))
            Wm = W[body.index[bone]] @ G
            if is_bow:
                a, b = bow_tips(P)
                seg = np.array([a + (b - a) * k / 19 for k in range(20)])
                Ws = (np.c_[seg, np.ones(20)] @ Wm.T)[:, :3]
                ds = float(body.inside(W, Ws, Xall=X).max()) * 100
                note("string_in", ds > 0.5, ds, T)
            elif f == 0 or f == n // 2:
                hand = body.index.get(bone)
                mid = body.index.get(bone.replace("hand", "middle_01"))
                palm = (W[hand][:3, 3] + W[mid][:3, 3]) / 2 if mid is not None else W[hand][:3, 3]
                w_, fr = grip_measure(Wm, palm, prof)
                R["grip"] = {"width_cm": round(w_, 1), "from_head": round(fr, 2), "handle": w_ < 7.5 and fr > 0.4}
    return R


def load_hero(export, hero):
    d = os.path.join(export, hero)
    body = Body(os.path.join(d, "mesh.glb"))
    meta = json.load(open(os.path.join(d, "clips.json"), encoding="utf-8"))
    wpath = os.path.join(d, "weapons.json")
    weapons = json.load(open(wpath, encoding="utf-8"))["weapons"] if os.path.exists(wpath) else []
    return d, body, meta, weapons


def audit_hero(export, hero, parts=(), fps=30, say=print):
    """every clip of a hero whose name holds one of parts (all with none): {"hero", "influences", "clips": {name: audit_clip's}}"""
    d, body, meta, weapons = load_hero(export, hero)
    parts = [p.lower() for p in parts if p]
    say(f"{hero}: {len(body.P)} vertices, {body.influences} influences, torso {int(body.is_torso.sum())}, arms {int(body.is_arm.sum())}, "
        f"slices {[(b, v[7]) for b, v in body.prof.items()]}")
    out = {}
    wcache = {}
    for c in meta["clips"]:
        base_clip = bool(re.search(r"(^|_)(idle|walk|run)$", c["name"].lower())) and not re.search(r"rider|swim", c["name"].lower())
        if parts and not any(p in c["name"].lower() for p in parts) and not base_clip: continue
        p = os.path.join(d, "clips", c.get("file", c["name"]) + ".glb")
        if not os.path.exists(p): continue
        clip = Clip(body, p, c.get("root_lock", False))
        wp = None
        for w in weapons:
            if c["asset"] in (w.get("attacks") or []) and w.get("mesh"):
                wf = os.path.join(export, "weapons", w["mesh"] + ".glb")
                if not os.path.exists(wf): continue
                if wf not in wcache:
                    P = weapon_points(wf); wcache[wf] = (P, weapon_profile(P))
                P, prof = wcache[wf]
                wp = (w["bone"], w["grip"], P, prof, w.get("type") == "bow" or "bow" in w["mesh"].lower() and "crossbow" not in w["mesh"].lower())
                wp_name = w["name"]
                wp_blunt = "BLUNT" in str(w.get("damage_type", "")).upper() or any(
                    k in (str(w.get("type", "")) + " " + w["name"]).lower() for k in ("mace", "maul", "hammer", "club", "flail", "staff"))
                break
        r = audit_clip(body, clip, wp, fps)
        r["asset"] = c["asset"]; r["name"] = c["name"]
        if parts and not any(p in c["name"].lower() for p in parts): r["baseline_only"] = True
        if wp:
            r["weapon"] = wp_name
            if r.get("grip") is not None: r["grip"]["blunt"] = wp_blunt
        out[c.get("file", c["name"])] = r
        bad = failing(r)
        say(f"  {c['name']:52s} {r['length']:6.2f}s " + (" ".join(f"{k}={v[0]}f/{v[1]}@{v[2]}" for k, v in bad.items()) or "ok")
            + (f" grip={r['grip']}" if r.get("grip") else ""))
    if getattr(body, "front_guessed", False): say(f"{hero}: no ball or toe bones: her front taken as the export's +Z")
    return {"hero": hero, "influences": body.influences, "skipped_parts": body.skipped_parts, "clips": out}


def failing(r):
    """the measures a clip fails ({name: [frames, worst, its time]}), the grip's backwards hold as one"""
    bad = {k: v for k, v in r.items() if isinstance(v, list) and v[0]}
    g = r.get("grip")
    # (the head end is a blunt weapon's: a sword's guard or a shield's rim has no "head" this measure can tell)
    if g and g.get("blunt") and not g.get("handle"): bad["grip"] = [1, g.get("width_cm", 0.0), 0.0]
    return bad


def main():
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("export"); ap.add_argument("hero")
    ap.add_argument("--clips", default=""); ap.add_argument("--json", default="")
    ap.add_argument("--fps", type=int, default=30)
    A = ap.parse_args()
    R = audit_hero(A.export, A.hero, A.clips.split(","), A.fps)
    if A.json:
        json.dump(R, open(A.json, "w", encoding="utf-8"), indent=1)


if __name__ == "__main__":
    main()
