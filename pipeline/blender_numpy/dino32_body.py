"""dino32_body.py: a dinosaur's description (dino32_kinds.py fills one in) and what is made of it: the skin's triangles from the field
(dino32_sdf.py), thinned region by region (the head keeps more than the flank), mirrored; teeth, claws, plates and feathers as pieces
of their own; the skin weights from the shapes' own bones; the unwrap in charts cut along the animal's middle and down its limbs."""
import math
import bpy, bmesh
import numpy as np
from mathutils import Vector
import dino32_sdf as D

F = np.float32


def V3(*a): return np.array(a, float)


def unit(v): v = np.asarray(v, float); return v / max(np.linalg.norm(v), 1e-9)


def rot_y(p, c, deg):
    """points turned about the side axis through c: nose down +"""
    p = np.atleast_2d(np.asarray(p, float)).copy(); a = math.radians(deg); q = p[:, :3] - np.asarray(c, float)
    p[:, 0] = c[0] + q[:, 0] * math.cos(a) + q[:, 2] * math.sin(a); p[:, 2] = c[2] - q[:, 0] * math.sin(a) + q[:, 2] * math.cos(a); return p


class Animal:
    def __init__(self, name, h, tris, tex=2048):
        self.name, self.h, self.tex = name, h, tex          # (h: the lattice's step in cm; tris: {region: triangles of both sides})
        self.tris = tris; self.field = D.Field(); self.bones = []; self.parts = []; self.legs = []
        self.spine_chain = []; self.region = None; self.coats = {}; self.anim = {}; self.eyes = []; self.smooth = 8
        self.chart = None; self.density = {}; self.sail = None

    # ---- bones: name, parent, head, tail; a name ending in * is a left and a right one
    def bone(self, name, parent, head, tail):
        if name.endswith("*"):
            for sd, y in (("l", 1), ("r", -1)):
                m = np.array([1, y, 1.0]); par = parent[:-1] + "_" + sd if parent.endswith("*") else parent
                self.bones.append((name[:-1] + "_" + sd, par, Vector(np.asarray(head) * m), Vector(np.asarray(tail) * m)))
        else: self.bones.append((name, parent, Vector(head), Vector(tail)))

    def seg(self, name):
        name = name.replace("*", "_l"); b = next(b for b in self.bones if b[0] == name); return np.array(b[2]), np.array(b[3])

    def chain(self, names, parent, pts):
        """bones end to end through pts"""
        for i, n in enumerate(names): self.bone(n, parent, pts[i], pts[i + 1]); parent = n

    def leg(self, kind, parent, names, pts, bend, follow=0.8):
        """names (4, each with *), pts (5: hip, knee, ankle, ball, toe tip); the last bone is planted"""
        p = parent; self.leg_len = float(pts[0][2])
        for i, n in enumerate(names): self.bone(n, p, pts[i], pts[i + 1]); p = n
        for sd in ("l", "r"):
            self.legs.append(dict(id=f"{kind}_{sd}", kind=kind, bones=[n[:-1] + "_" + sd for n in names], bend=bend, follow=follow))

    # ---- pieces of their own: a tube along points with elliptic rings (rx across, ry along `up`), pointed where rx is 0
    def tube(self, tag, pts, rx, ry, w, up=(0, 0, 1), n=8, side=False, sharp=1.0, dens=None):
        pts = np.asarray(pts, float); m = len(pts); up = np.asarray(up, float)
        ups = up if up.ndim == 2 else np.tile(up, (m, 1)); ws = w if isinstance(w, list) else [w] * m
        vs, wt, tri, uv, par, rings = [], [], [], [], [], []
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))]); Lt = max(L[-1], 1e-6)
        circ = max(2 * math.pi * float(np.mean(np.maximum(rx, ry))) * 0.75, 1e-3)
        for i, p in enumerate(pts):
            t = unit(pts[min(i + 1, m - 1)] - pts[max(i - 1, 0)]); u = unit(ups[i] - t * (ups[i] @ t)); s = np.cross(t, u)
            wi = ws[i] if isinstance(ws[i], dict) else {ws[i]: 1.0}; r = []
            for k in range(n + 1):                                    # (the seam's vertices are made twice: the UVs part there)
                a = 2 * math.pi * k / n; ca, sa = math.cos(a), math.sin(a)
                if sharp != 1.0: ca, sa = math.copysign(abs(ca) ** sharp, ca), math.copysign(abs(sa) ** sharp, sa)
                r.append(len(vs)); vs.append(p + s * rx[i] * ca + u * ry[i] * sa); wt.append(wi); uv.append((k / n * circ, L[i])); par.append((L[i] / Lt, k / n))
            rings.append(r)
        for i in range(m - 1):
            A, B = rings[i], rings[i + 1]; za, zb = rx[i] <= 1e-4 and ry[i] <= 1e-4, rx[i + 1] <= 1e-4 and ry[i + 1] <= 1e-4
            for k in range(n):
                if zb and za: continue
                if zb: tri.append((A[k], A[k + 1], B[k]))
                elif za: tri.append((A[k], B[k + 1], B[k]))
                else: tri += [(A[k], A[k + 1], B[k + 1]), (A[k], B[k + 1], B[k])]
        for i, r in ((0, rings[0]), (m - 1, rings[-1])):              # (an open end closed)
            if rx[i] > 1e-4 and i > 0: c = len(vs); vs.append(pts[i]); wt.append(wt[r[0]]); uv.append((0.5 * circ, L[i])); par.append((L[i] / Lt, 0.5)); tri += [(r[k], r[k + 1], c) for k in range(n)]
        self.add_part(tag, vs, tri, wt, uv, par, side, dens)

    def ball(self, tag, c, r, axis, w, side=False, n=14, m=10, dens=None):
        ax = unit(axis); up = V3(0, 0, 1) if abs(ax[2]) < 0.9 else V3(1, 0, 0); th = np.linspace(math.pi, 0, m + 1)
        rr = r * np.sin(th); rr[0] = rr[-1] = 0
        self.tube(tag, [np.asarray(c) + ax * r * math.cos(a) for a in th], rr, rr, w, up, n, side, dens=dens)

    def add_part(self, tag, vs, tri, wt, uv, par, side=False, dens=None, keep=False):
        vs = np.asarray(vs, float); tri = np.asarray(tri, int); mid = vs.mean(0); q = vs[tri]
        if not keep and np.einsum("ij,ij->i", np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]), q.mean(1) - mid).sum() < 0: tri = tri[:, ::-1]
        uv = np.asarray(uv, float); par = np.asarray(par, float)
        fix = lambda w, sd: {(b[:-1] + "_" + sd if b.endswith("*") else b): x for b, x in w.items()}
        self.parts.append(dict(tag=tag, V=vs, T=tri, w=[fix(w, "l") for w in wt], uv=uv, par=par, dens=dens, side=1))
        if side: self.parts.append(dict(tag=tag, V=vs * [1, -1, 1], T=tri[:, ::-1], w=[fix(w, "r") for w in wt], uv=uv * [-1, 1], par=par, dens=dens, side=-1))

    def eye(self, c, r, look, bone="head", slit=False, lid=1.16, open_=(1.0, 0.68), k=None, roll=0.0):
        """an eyeball in its lids: the skin swells round it and an almond is cut out of the swelling"""
        look = unit(look); c = np.asarray(c, float); yaw = math.degrees(math.atan2(look[1], look[0])); pit = -math.degrees(math.asin(look[2]))
        self.field.ell("lid", c, (r * lid,) * 3, bone, k if k is not None else r * 0.6, True, "lid")
        self.field.ell("lidcut", c + look * r * 1.05, (r * 0.85, r * open_[0], r * open_[1]), bone, r * 0.12, True, "lid", rot=(pit, yaw, roll), op="-")
        self.ball("eye", c, r, look, bone, True, dens=2.2); self.eyes.append((c, look, r, slit))


# ================================================================================================ the weights
def chain_shares(A, names, pts, soft):
    """a chain of bones' shares at points along it: each bone from its head to the next one's, over a soft joint"""
    # (a chain is given from its far end: the tail's bones point backward, the others forward)
    J = [A.seg(n)[1] if n.startswith("tail_") else A.seg(n)[0] for n in names] + [A.seg(names[-1])[1]]; J = np.array(J); L = np.linalg.norm(np.diff(J, axis=0), axis=1); cum = np.concatenate([[0], np.cumsum(L)])
    best = np.full(len(pts), 1e18); s = np.zeros(len(pts))
    for i in range(len(names)):
        ab = J[i + 1] - J[i]; t = ((pts - J[i]) @ ab) / max(L[i] ** 2, 1e-9)
        lo = -1e9 if i == 0 else 0.0; hi = 1e9 if i == len(names) - 1 else 1.0; tc = np.clip(t, lo, hi)
        d = np.linalg.norm(pts - J[i] - tc[:, None] * ab, axis=1); m = d < best - 1e-9; best[m] = d[m]; s[m] = cum[i] + tc[m] * L[i]
    W = np.zeros((len(pts), len(names))); st = lambda x: 0.5 + 0.5 * np.tanh(x)
    edge = [np.ones(len(pts))] + [st((s - cum[i]) / soft) for i in range(1, len(names))] + [np.zeros(len(pts))]
    for i in range(len(names)): W[:, i] = edge[i] - edge[i + 1]
    return np.clip(W, 0, 1)


def skin_weights(A, V, names):
    """the left half's weights (n, bones)"""
    bi = {n: i for i, n in enumerate(names)}; size = float(np.ptp(V[:, 0]))
    adds, S = A.field.shares(V, tau=0.004 * size); W = np.zeros((len(V), len(names))); fix = lambda b: b.replace("*", "_l")
    for j, p in enumerate(adds):
        s = S[:, j]; m = s > 1e-4
        if not m.any(): continue
        if isinstance(p.bones, str): W[m, bi[fix(p.bones)]] += s[m]; continue
        chain = [fix(b) for b in p.bones]
        if p.kind == "loft":
            t, *_ , R = p.loft_uv(V[m].astype(F)); jx = np.minimum(t.astype(int), p.m - 2); f = (t - jx)[:, None]; pts = p.C[jx] * (1 - f) + p.C[jx + 1] * f; rad = np.minimum(R[:, 0], R[:, 1:3].mean(1))
        elif p.kind == "cones": _, pts, rad = p.cones(V[m].astype(F))
        else: pts = V[m]; rad = np.full(m.sum(), float(p.r.min()))
        cs = chain_shares(A, chain, pts.astype(float), np.maximum(0.45 * rad, 0.5))
        for i, b in enumerate(chain): W[m, bi[b]] += s[m] * cs[:, i]
    return W / W.sum(1)[:, None]


# ================================================================================================ the triangles
def decimate(V, Tq, region, targets, log):
    """thinned region by region: the others held by a weight while one is brought down to its number (of one side's triangles)"""
    sc = bpy.context.scene; me = bpy.data.meshes.new("hi"); me.from_pydata(V.tolist(), [], Tq.tolist()); me.update()
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces[:]); bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new("hi", me); sc.collection.objects.link(ob)
    for r in targets:
        me = ob.data; n = len(me.vertices); co = np.empty(n * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
        tv = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", tv); tv = tv.reshape(-1, 3)
        reg = region(co); fr = region(co[tv].mean(1)); have = int((fr == r).sum()); tot = len(tv)
        if have <= targets[r]: continue
        ob.vertex_groups.clear(); vg = ob.vertex_groups.new(name="g"); vg.add(np.nonzero(reg == r)[0].tolist(), 1.0, 'REPLACE')
        md = ob.modifiers.new("d", 'DECIMATE'); md.ratio = (tot - have + targets[r]) / tot; md.use_collapse_triangulate = True
        md.vertex_group = "g"; md.vertex_group_factor = 1000.0
        new = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        ob.modifiers.clear(); old = ob.data; ob.data = new; bpy.data.meshes.remove(old)
        log(f"  region {r}: {have} -> {targets[r]}")
    me = ob.data; bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces[:]); bmesh.ops.dissolve_degenerate(bm, dist=1e-4, edges=bm.edges[:]); bmesh.ops.triangulate(bm, faces=bm.faces[:]); bm.to_mesh(me); bm.free()
    co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
    T = np.empty(len(me.loops), np.int64); me.loops.foreach_get("vertex_index", T); T = T.reshape(-1, 3)
    bpy.data.objects.remove(ob); bpy.data.meshes.remove(me); return co, T


def edges_of(T):
    e = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), axis=1); return np.unique(e, axis=0)


def build(A, log):
    """{V, T, W, names, tag (a face's: skin or a piece's), par (corner's place along and round its piece), uv0, dens} of the whole animal"""
    names = [b[0] for b in A.bones]; bi = {n: i for i, n in enumerate(names)}
    lo = np.min([p.box[0] for p in A.field.prims if p.op == "+"], axis=0); hi = np.max([p.box[1] for p in A.field.prims if p.op == "+"], axis=0)
    V, Q = D.mesh_half(A.field, A.h, (lo, hi)); log(f"half skin: {len(V)} vertices, {len(Q)} quads at {A.h} cm")
    # loose bits (a crumb where two shapes nearly meet) dropped: only the largest piece kept
    e = np.concatenate([Q[:, [0, 1]], Q[:, [1, 2]], Q[:, [2, 3]], Q[:, [3, 0]]]); lab = np.arange(len(V))
    for _ in range(4000):
        m = np.minimum(lab[e[:, 0]], lab[e[:, 1]]); new = lab.copy(); np.minimum.at(new, e[:, 0], m); np.minimum.at(new, e[:, 1], m); new = new[new]
        if (new == lab).all(): break
        lab = new
    u, c = np.unique(lab, return_counts=True); keep = lab == u[c.argmax()]
    if (~keep).any(): log(f"  dropped {len(u) - 1} loose bits, {int((~keep).sum())} vertices")
    Q = Q[keep[Q].all(1)]; ix = -np.ones(len(V), int); ix[keep] = np.arange(keep.sum()); V = V[keep]; Q = ix[Q]
    half = {k: v // 2 for k, v in A.tris.items()}
    V, T = decimate(V, Q, A.region, half, log)
    mid = np.abs(V[:, 1]) < 0.35 * A.h
    be = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), axis=1); ue, cn = np.unique(be, axis=0, return_counts=True)
    bv = np.zeros(len(V), bool); bv[ue[cn == 1].ravel()] = True; mid |= bv
    V[mid, 1] = 0.0
    for _ in range(3):                                                 # back onto the field's skin
        d = A.field.eval(V, margin=20 * A.h).astype(float); g = A.field.grad(V.astype(F), 0.6 * A.h, margin=20 * A.h).astype(float); st = np.clip(d, -A.h, A.h)
        V = V - g * st[:, None]; V[mid, 1] = 0.0; V[:, 2] = np.maximum(V[:, 2], 0)
    W = skin_weights(A, V, names)
    # the right half
    swap = np.array([bi[n[:-2] + ("_r" if n.endswith("_l") else "_l")] if n.endswith(("_l", "_r")) else bi[n] for n in names])
    W[mid] = 0.5 * (W[mid] + W[mid][:, swap])
    n = len(V); other = np.where(mid, np.arange(n), n + np.cumsum(~mid) - 1)
    Vf = np.concatenate([V, V[~mid] * [1, -1, 1]]); Wf = np.concatenate([W, W[~mid][:, swap]]); Tf = np.concatenate([T, other[T][:, ::-1]])
    # the way the triangles face: outward
    g = A.field.grad(Vf[Tf[:, 0]].astype(F), A.h, margin=20 * A.h); nn = np.cross(Vf[Tf[:, 1]] - Vf[Tf[:, 0]], Vf[Tf[:, 2]] - Vf[Tf[:, 0]])
    if (nn * g).sum() < 0: Tf = Tf[:, ::-1]
    e = edges_of(Tf)
    for _ in range(A.smooth):                                          # the shares eased along the skin
        acc = np.zeros_like(Wf); cnt = np.zeros(len(Wf)); np.add.at(acc, e[:, 0], Wf[e[:, 1]]); np.add.at(acc, e[:, 1], Wf[e[:, 0]])
        np.add.at(cnt, e[:, 0], 1); np.add.at(cnt, e[:, 1], 1); Wf = 0.5 * Wf + 0.5 * acc / np.maximum(cnt, 1)[:, None]
    # the planted toes hold their soles alone
    for lg in A.legs:
        pl = bi[lg["bones"][3]]; near = (Wf[:, pl] > 0.4) & (Vf[:, 2] < A.sole_h); Wf[near] = 0; Wf[near, pl] = 1
    nb = len(Vf); nt = len(Tf)
    VV, TT, WW = [Vf], [Tf], [Wf]; tag = [np.array(["skin"] * nt, object)]; par = [np.zeros((nt, 3, 2))]; uv = [np.zeros((nt, 3, 2))]; dens = [np.ones(nt)]
    pid = [np.zeros(nt, int)]; off = nb
    for i, p in enumerate(A.parts):
        w = np.zeros((len(p["V"]), len(names)))
        for j, wd in enumerate(p["w"]):
            for b, x in wd.items(): w[j, bi[b]] += x
        t = p["T"]; VV.append(p["V"]); TT.append(t + off); WW.append(w); off += len(p["V"]); k = len(t)
        tag.append(np.array([p["tag"]] * k, object)); par.append(p["par"][t]); uv.append(p["uv"][t]); dens.append(np.full(k, p["dens"] or A.density.get(p["tag"], 1.0))); pid.append(np.full(k, i + 1))
    G = dict(V=np.concatenate(VV), T=np.concatenate(TT), W=np.concatenate(WW), names=names, tag=np.concatenate(tag), par=np.concatenate(par), uv0=np.concatenate(uv), dens=np.concatenate(dens), pid=np.concatenate(pid), skin_v=nb, skin_t=nt)
    W = G["W"]; ix = np.argsort(-W, axis=1); kp = np.zeros_like(W, bool); np.put_along_axis(kp, ix[:, :4], True, 1)
    W = np.where(kp & (W >= 0.01), W, 0); G["W"] = W / W.sum(1)[:, None]
    log(f"skin {nt} + pieces {len(G['T']) - nt} triangles, {len(names)} bones"); return G


# ================================================================================================ the charts
def charts(A, G):
    """a label for each skin face: the trunk's two sides, cut across into lengths; each limb's outer and inner half, its sole; the head's
    two sides, the mouth's inside"""
    V, T = G["V"], G["T"][:G["skin_t"]]; cen = V[T].mean(1); nn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); area = np.linalg.norm(nn, axis=1) * 0.5; nn /= np.maximum(2 * area, 1e-9)[:, None]
    W = G["W"]; names = G["names"]; dom = np.array(names, object)[W[T].sum(1).argmax(1)]; side = np.where(cen[:, 1] >= 0, "L", "R")
    lab = np.array([A.chart(d, c, n, s) for d, c, n, s in zip(dom, cen, nn, side)], object)
    # neighbours
    e = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]); f = np.tile(np.arange(len(T)), 3); s = np.sort(e, 1); key = s[:, 0] * (len(V) + 1) + s[:, 1]
    o = np.argsort(key, kind="stable"); k = key[o]; same = np.nonzero(k[1:] == k[:-1])[0]; pa, pb = f[o[same]], f[o[same + 1]]; ln = np.linalg.norm(V[s[o[same], 0]] - V[s[o[same], 1]], axis=1)
    nb = [[] for _ in range(len(T))]
    for a, b, l in zip(pa, pb, ln): nb[a].append((b, l)); nb[b].append((a, l))
    for _ in range(6):                                                 # the borders eased
        new = lab.copy()
        for i in range(len(T)):
            c = {}
            for j, l in nb[i]: c[lab[j]] = c.get(lab[j], 0) + l
            b = max(c, key=c.get) if c else lab[i]
            if b != lab[i] and c[b] > 1.35 * c.get(lab[i], 0): new[i] = b
        if (new == lab).all(): break
        lab = new
    for _ in range(30):                                                # islands too small given to the neighbour they share most with
        comp = -np.ones(len(T), int); n = 0; sizes = []
        for i in range(len(T)):
            if comp[i] >= 0: continue
            st = [i]; comp[i] = n; a = 0.0; c = 0
            while st:
                x = st.pop(); a += area[x]; c += 1
                for j, _ in nb[x]:
                    if comp[j] < 0 and lab[j] == lab[x]: comp[j] = n; st.append(j)
            sizes.append((c, a)); n += 1
        big = {}
        for c in range(n):
            pass
        ch = 0; tot = area.sum()
        for c in np.argsort([s[1] for s in sizes]):
            if sizes[c][0] >= 60 and sizes[c][1] > 0.0012 * tot: continue
            fs = np.nonzero(comp == c)[0]; w = {}
            for i in fs:
                for j, l in nb[i]:
                    if comp[j] != c: w[lab[j]] = w.get(lab[j], 0) + l
            if w: lab[fs] = max(w, key=w.get); ch += 1; break
        if not ch: break
    comp = -np.ones(len(T), int); n = 0
    for i in range(len(T)):
        if comp[i] >= 0: continue
        st = [i]; comp[i] = n
        while st:
            x = st.pop()
            for j, _ in nb[x]:
                if comp[j] < 0 and lab[j] == lab[x]: comp[j] = n; st.append(j)
        n += 1
    return comp, (pa, pb)


def limb_chart(A, dom, c, n, side, limbs, spine_x):
    """the usual labels. limbs: (prefix list, axis: rows x, z from the hip down) for each limb; spine_x: where the trunk is cut across"""
    for nm, pre, ax in limbs:
        if any(dom.startswith(p) for p in pre):
            y = np.interp(-c[2], -ax[:, 1], ax[:, 2]) if len(ax) else 0
            if c[2] < A.sole_h * 0.6 and n[2] < -0.5: return nm + side + "sole"
            return nm + side + ("o" if abs(c[1]) > y else "i")
    if dom.startswith("jaw"): return "J" + side + ("in" if n[2] > 0.55 else "")
    if dom.startswith("head"): return "H" + side + ("in" if n[2] < -0.75 and A.in_mouth(c) else "")
    return "S" + side + str(int(np.searchsorted(spine_x, c[0])))


def make_object(A, G, arm, sc, log):
    me = bpy.data.meshes.new("SK_Dino_" + A.name); me.from_pydata(G["V"].tolist(), [], G["T"].tolist()); me.update()
    me.polygons.foreach_set("use_smooth", [True] * len(me.polygons)); me.update()
    assert len(me.polygons) == len(G["T"])
    ob = bpy.data.objects.new(me.name, me); sc.collection.objects.link(ob)
    # ---- the unwrap: the skin by its charts, the pieces by their own rings
    comp, (pa, pb) = charts(A, G); ns = G["skin_t"]; isl = np.concatenate([comp, comp.max() + G["pid"][ns:]]); G["isl"] = isl
    uvl = me.uv_layers.new(name="UVMap"); uv0 = G["uv0"].copy()
    ekey = {}
    for e in me.edges: ekey[tuple(sorted(e.vertices))] = e.index
    seam = np.zeros(len(me.edges), bool); T = G["T"]
    for a, b in zip(pa, pb):
        if comp[a] != comp[b]:
            s = set(T[a]) & set(T[b])
            if len(s) == 2: seam[ekey[tuple(sorted(int(x) for x in s))]] = True
    me.edges.foreach_set("use_seam", seam); uvl.data.foreach_set("uv", uv0.ravel())
    for o in sc.objects: o.select_set(False)
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    sel = np.zeros(len(T), bool); sel[:ns] = True
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_mode(type='FACE'); bpy.ops.mesh.select_all(action='DESELECT'); bpy.ops.object.mode_set(mode='OBJECT')
    me.polygons.foreach_set("select", sel); bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.uv.unwrap(method='ANGLE_BASED', margin=0.0, correct_aspect=False)
    try: bpy.ops.uv.minimize_stretch(fill_holes=True, iterations=60)
    except Exception as x: log("minimize_stretch:", x)
    bpy.ops.object.mode_set(mode='OBJECT')
    uv = np.empty(len(me.loops) * 2); me.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 3, 2)
    # each island to the same texels a cm (times its density)
    P = G["V"][T]; a3 = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1) * 0.5
    d1, d2 = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]; a2 = np.abs(d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]) * 0.5
    dn = G["dens"].copy()
    if A.skin_density is not None: dn[:ns] = A.skin_density(G["V"][T[:ns]].mean(1), isl[:ns])
    for i in np.unique(isl):
        m = isl == i; k = math.sqrt(a3[m].sum() / max(a2[m].sum(), 1e-12)) * float(np.average(dn[m], weights=a3[m] + 1e-9)); c = uv[m].reshape(-1, 2).mean(0); uv[m] = (uv[m] - c) * k * 0.001
    me.uv_layers[0].data.foreach_set("uv", uv.ravel())
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method='FRACTION', margin=0.0025, shape_method='CONCAVE')
    bpy.ops.object.mode_set(mode='OBJECT')
    me.uv_layers[0].data.foreach_get("uv", uv2 := np.empty(len(me.loops) * 2)); uv = uv2.reshape(-1, 3, 2); G["uv"] = uv
    d1, d2 = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]; a2 = np.abs(d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]) * 0.5
    dens = np.sqrt(a2 / np.maximum(a3, 1e-9)) * A.tex; m = np.arange(len(T)) < ns; o = np.argsort(dens[m]); cw = np.cumsum(a3[m][o]) / a3[m].sum()
    G["uv_info"] = dict(islands=int(isl.max() + 1), skin_charts=int(comp.max() + 1), cover=round(float(a2.sum()), 3), texels_per_cm_p5_p50_p95=[round(float(np.interp(q, cw, dens[m][o])), 3) for q in (0.05, 0.5, 0.95)])
    log("uv", G["uv_info"])
    W = G["W"]
    for n in G["names"]: ob.vertex_groups.new(name=n)
    for j, n in enumerate(G["names"]):
        for i in np.nonzero(W[:, j] > 0)[0]: ob.vertex_groups[j].add([int(i)], float(W[i, j]), 'REPLACE')
    ob.parent = arm; md = ob.modifiers.new("Armature", 'ARMATURE'); md.object = arm
    return ob
