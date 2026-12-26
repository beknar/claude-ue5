"""dino32_skin.py: a dinosaur's textures (dino32.py): every texel's place on the animal is found, put back on the field's own skin, and a
coat (dino32_kinds.py) says there its colour, its roughness and how high its scales, folds and scutes stand. The heights are turned into
the normal map in the mesh's own tangent frame (MikkTSpace, as Unreal's), the hollows into the occlusion.
Maps: T_Dino_<Name>_<A|B>_D (colour, sRGB), _N (normal, OpenGL's green: flip it in Unreal), _ORM (occlusion, roughness, metal 0)."""
import math, os
import bpy
import numpy as np
import dino32_sdf as D

F = np.float32


def hexc(h): return np.array([int(h[i:i + 2], 16) / 255.0 for i in (1, 3, 5)], F)


def ss(a, b, x):
    t = np.clip((np.asarray(x, F) - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def raster(uv, res, isl):
    """each texel's triangle and its weights there: (texel numbers, triangles, weights)"""
    I, B, K = [], [], []; q = uv * res - 0.5
    lo = np.maximum(np.floor(q.min(1)).astype(int) - 1, 0); hi = np.minimum(np.ceil(q.max(1)).astype(int) + 1, res - 1)
    for ti in range(len(uv)):
        x0, y0 = lo[ti]; x1, y1 = hi[ti]
        if x1 < x0 or y1 < y0: continue
        a, b, c = q[ti]; den = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
        if abs(den) < 1e-9: continue
        X = np.arange(x0, x1 + 1)[None]; Y = np.arange(y0, y1 + 1)[:, None]
        l0 = ((b[1] - c[1]) * (X - c[0]) + (c[0] - b[0]) * (Y - c[1])) / den; l1 = ((c[1] - a[1]) * (X - c[0]) + (a[0] - c[0]) * (Y - c[1])) / den; l2 = 1 - l0 - l1
        # (texels a little outside the edge are the triangle's too, where no other has them: no hairlines)
        eg = np.array([np.hypot(*(b - c)), np.hypot(*(c - a)), np.hypot(*(a - b))]) / abs(den) * 0.75
        m = (l0 >= -eg[0]) & (l1 >= -eg[1]) & (l2 >= -eg[2])
        if not m.any(): continue
        yy, xx = np.nonzero(m); I.append((yy + y0) * res + xx + x0); B.append(np.stack([l0[m], l1[m], l2[m]], 1)); K.append(np.full(len(yy), ti))
    I = np.concatenate(I); B = np.concatenate(B).astype(F); K = np.concatenate(K)
    o = np.lexsort((-B.min(1), I)); I, B, K = I[o], B[o], K[o]; first = np.concatenate([[True], I[1:] != I[:-1]])       # (each texel to the triangle it is most inside)
    I, B, K = I[first], B[first], K[first]; B = np.clip(B, 0, None); B /= B.sum(1)[:, None]; o = np.argsort(K, kind="stable")
    return I[o], K[o], B[o]


class Ctx:
    """what a coat is told of each texel: P, N (at rest), W (bones' shares), tag, par (a piece's own along, round), z(name) (a shape
    zone's share), s (cm along the spine from the nose end 0), th (round it: 0 the back, 1 the belly), cav (+ hollow, - ridge), px (cm a texel)"""

    def __init__(self, A): self.A = A

    def share(self, *pre):
        ix = [i for i, n in enumerate(self.names) if n.startswith(pre)]; return self.W[:, ix].sum(1) if ix else np.zeros(self.n, F)

    def z(self, name): return self.zone.get(name, np.zeros(self.n, F))

    def fill(self, h): return np.tile(hexc(h), (self.n, 1))

    def noise(self, size, oct=4, seed=0, st=(1, 1, 1), P=None): Q = (self.P if P is None else P) * np.array(st, F) / size; return D.threaded(lambda s: D.fbm(Q[s], oct, seed), len(Q))

    def ridged(self, size, oct=3, seed=0, st=(1, 1, 1)): Q = self.P * np.array(st, F) / size; return D.threaded(lambda s: D.ridged(Q[s], oct, seed), len(Q))

    def cells(self, size, seed=0, st=(1, 1, 1), P=None):
        """scales about `size` cm across (a number or one a texel): dome 0..1 (0 in the grooves), the scale's own number"""
        Q = (self.P if P is None else P) * np.array(st, F) / (size if np.isscalar(size) else 1.0)
        f1, f2, k = D.threaded(lambda s: D.worley(Q[s], seed), len(Q)); return np.clip((f2 - f1) * 1.7, 0, 1), k


def mixc(c, h, t):
    t = np.clip(np.broadcast_to(np.asarray(t, F), (len(c),)), 0, 1)[:, None]; h = hexc(h) if isinstance(h, str) else h; return c * (1 - t) + h * t


def scales(c, lay):
    """scales of several sizes, each where its share says: lay = [(size cm, height cm, share, seed)], the share an array or 1. Under
    three texels across a scale is left to the game's detail (it would only be noise)"""
    H = np.zeros(c.n, F); K = np.zeros(c.n, F); Gv = np.zeros(c.n, F); tot = np.zeros(c.n, F) + 1e-5
    for size, ht, sh, seed in lay:
        sh = np.broadcast_to(np.asarray(sh, F), (c.n,)); m = sh > 0.01
        if not m.any(): continue
        size = max(size, 3.2 * c.px); d, k = np.zeros(c.n, F), np.zeros(c.n, F); Q = c.P[m] + 0.12 * size * np.stack([D.threaded(lambda s: D.vnoise(c.P[m][s] / (0.6 * size), 40 + i), int(m.sum())) for i in range(3)], 1)
        a, b = c.cells(size, seed, P=Q); d[m], k[m] = a, b
        dome = 1 - (1 - np.clip(d * 1.25, 0, 1)) ** 2.4; H += sh * ht * dome; K += sh * k; Gv += sh * (1 - np.clip(d * 3.2, 0, 1)); tot += sh
    return H / np.maximum(tot, 1), K / tot, Gv / np.maximum(tot, 1)


def folds(c, along, size, depth, share, seed=5, stretch=5.0, sharp=2.0):
    """skin folds: creases across `along` (a field of cm: they run where it is constant), wandering, about `size` cm apart"""
    share = np.asarray(share, F); m = share > 0.01; out = np.zeros(c.n, F)
    if not m.any(): return out
    Pm = c.P[m]; al = np.asarray(along, F)[m] / size; w = D.threaded(lambda s: D.fbm(Pm[s] / (size * 3.5), 2, seed), len(Pm)) * 1.3
    Q = np.stack([al + w, Pm[:, 1] / (size * stretch) + 11, Pm[:, 2] / (size * stretch) + 3 + 0.2 * Pm[:, 0] / (size * stretch)], 1)
    r = D.threaded(lambda s: 1 - np.abs(D.vnoise(Q[s], seed + 1)), len(Q)); r2 = D.threaded(lambda s: 1 - np.abs(D.vnoise(Q[s] * np.array([2.1, 1.7, 1.7], F), seed + 2)), len(Q))
    out[m] = -depth * share[m] * (np.clip(r, 0, 1) ** (2 * sharp) + 0.45 * np.clip(r2, 0, 1) ** (2 * sharp)); return out


def bake(A, G, ob, coats, res, out, log, save=True):
    """coats: {A: fn(ctx) -> dict(col, rough, h)}; the maps of each written. The mesh's tangents are Blender's MikkTSpace"""
    me = ob.data; T, uv, W = G["T"], G["uv"], G["W"].astype(F); ns = G["skin_t"]; V = G["V"].astype(F)
    me.calc_tangents(uvmap="UVMap"); nl = len(me.loops)
    ln = np.empty(nl * 3); me.loops.foreach_get("normal", ln); lt = np.empty(nl * 3); me.loops.foreach_get("tangent", lt); bs = np.empty(nl); me.loops.foreach_get("bitangent_sign", bs)
    ln = ln.reshape(-1, 3, 3).astype(F); lt = lt.reshape(-1, 3, 3).astype(F); bs = bs.reshape(-1, 3)[:, 0].astype(F)
    I, K, B = raster(uv, res, G["isl"]); n = len(I); log(f"bake {res}: {n} texels, {n / res ** 2:.2f} of the picture")
    ip = lambda X: np.einsum("nij,ni->nj", X[K], B)
    P = ip(V[T]); N0 = ip(ln); T0 = ip(lt); N = N0 / np.maximum(np.linalg.norm(N0, axis=1), 1e-9)[:, None]
    skin = K < ns; h = A.h; Ps = P[skin]
    order = np.nonzero(skin)[0]

    def proj(s):
        p = Ps[s].copy(); e = 0.35 * h
        d = A.field.eval(p, 8 * h); g = A.field.grad(p, e, 8 * h); p = p - g * np.clip(d, -2 * h, 2 * h)[:, None]; p = p - g * np.clip(A.field.eval(p, 8 * h), -h, h)[:, None]
        g = A.field.grad(p, e, 8 * h); return p, g
    Pn, Nn = D.threaded(proj, len(Ps), 12_000)
    off = np.linalg.norm(Pn - Ps, axis=1); bad = ((Nn * N[skin]).sum(1) < 0.2) | (off > 3 * h); Pn[bad] = Ps[bad]; Nn[bad] = N[skin][bad]
    P[skin] = Pn; N[skin] = Nn; N /= np.maximum(np.linalg.norm(N, axis=1), 1e-9)[:, None]
    log(f"  onto the skin: {np.median(off):.2f} cm in the middle, {np.percentile(off, 99):.2f} at the 99th, {bad.mean() * 100:.2f} % left on the triangles")
    # hollows: how far the skin is, asked out along the normal; and the skin's own bend
    size = float(np.ptp(V[:, 0])); ao = np.ones(n, F); cav = np.zeros(n, F)

    def occl(s):
        p, nn = Pn[s], Nn[s]; a = np.zeros(len(p), F); w = 1.0; tot = 0.0
        for r in (0.004, 0.012, 0.03, 0.07):
            r = r * size; d = A.field.eval(p + nn * r, None if r > 40 * h else r); a += w * np.clip((r - d) / r, 0, 1); tot += w; w *= 0.8
        r = 0.006 * size; e = np.cross(nn, np.array([0.3, 0.9, 0.2], F)); e /= np.linalg.norm(e, axis=1)[:, None]; f = np.cross(nn, e); c = np.zeros(len(p), F)
        for q in (e, -e, f, -f): c += A.field.eval(p + q * r, r * 2)
        return np.clip(1 - 1.15 * a / tot, 0.12, 1), -c / (4 * r)
    ao[skin], cav[skin] = D.threaded(occl, len(Pn), 12_000)
    c = Ctx(A); c.P, c.N, c.n, c.names = P, N, n, G["names"]; c.W = np.einsum("nij,ni->nj", W[T][K], B) if n * W.shape[1] < 1.5e8 else None
    if c.W is None:
        c.W = np.zeros((n, W.shape[1]), F)
        for j in range(W.shape[1]): c.W[:, j] = (W[:, j][T][K] * B).sum(1)
    c.tag = G["tag"][K]; c.par = np.einsum("nij,ni->nj", G["par"].astype(F)[K], B); c.cav, c.ao = cav, ao; c.side = np.sign(G["V"][T][:, :, 1].mean(1))[K]; c.pid = G["pid"][K]
    adds = [p for p in A.field.prims if p.op == "+"]; zn = sorted({p.zone for p in adds}); Z = np.zeros((n, len(zn)), F)

    def zones(s):
        _, S = A.field.shares(Pn[s], tau=0.0012 * size); out_ = np.zeros((len(S), len(zn)), F)
        for j, p in enumerate(adds): out_[:, zn.index(p.zone)] += S[:, j]
        return out_
    Z[skin] = D.threaded(zones, len(Pn), 40_000); c.zone = {z: Z[:, i] for i, z in enumerate(zn)}
    sp = next(p for p in adds if p.name == A.spine); Pa = P.copy()

    def along(s):
        t, a, b, e, R = sp.loft_uv(Pa[s]); return t * sp.ds + e, np.abs(np.arctan2(a, b)) / math.pi, np.where(b > 0, b / R[:, 1], b / R[:, 2]), np.abs(a) / R[:, 0]
    c.s, c.th, c.vb, c.va = D.threaded(along, n); c.s = c.s.astype(F); c.th = c.th.astype(F); c.L = sp.L
    # texels' step in space, for the heights' slopes
    d1, d2 = (uv[:, 1] - uv[:, 0]) * res, (uv[:, 2] - uv[:, 0]) * res; det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]; det = np.where(np.abs(det) < 1e-9, 1e-9, det); E1, E2 = G["V"][T[:, 1]] - G["V"][T[:, 0]], G["V"][T[:, 2]] - G["V"][T[:, 0]]
    Pu = ((E1 * d2[:, 1:2] - E2 * d1[:, 1:2]) / det[:, None]).astype(F); Pv = ((E2 * d1[:, 0:1] - E1 * d2[:, 0:1]) / det[:, None]).astype(F)
    c.px = float(np.median(np.linalg.norm(Pu[K[skin][::50]], axis=1)))
    grid = -np.ones(res * res, np.int64); grid[I] = np.arange(n); isl = G["isl"][K]; x, y = I % res, I // res
    def nbr(dx, dy):
        xx, yy = x + dx, y + dy; ok = (xx >= 0) & (xx < res) & (yy >= 0) & (yy < res); j = np.where(ok, grid[np.clip(yy, 0, res - 1) * res + np.clip(xx, 0, res - 1)], -1); ok = (j >= 0) & (isl[np.maximum(j, 0)] == isl); return np.where(ok, j, np.arange(n)), ok
    R_, Rk = nbr(1, 0); L_, Lk = nbr(-1, 0); U_, Uk = nbr(0, 1); D_, Dk = nbr(0, -1)
    g11 = (Pu * Pu).sum(1)[K]; g12 = (Pu * Pv).sum(1)[K]; g22 = (Pv * Pv).sum(1)[K]; dt = np.maximum(g11 * g22 - g12 * g12, 1e-9)
    # (texels at the islands' rims are padded out from what is baked)
    have = np.zeros((res, res), bool); have.reshape(-1)[I] = True; pads = []; hv = have.copy(); src = grid.reshape(res, res).copy()
    for _ in range(max(4, res // 256)):
        ns_ = src.copy()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            r = np.roll(src, (dy, dx), (0, 1)); m = (ns_ < 0) & (r >= 0); ns_[m] = r[m]
        src = ns_
    files = {}
    for name, fn in coats.items():
        log(f"  coat {name}"); o = fn(c); col = np.clip(o["col"], 0, 1).astype(F); hgt = o["h"].astype(F); rough = np.clip(o["rough"], 0.04, 1)
        hu = (hgt[R_] - hgt[L_]) / np.maximum(Rk.astype(F) + Lk, 1); hvv = (hgt[U_] - hgt[D_]) / np.maximum(Uk.astype(F) + Dk, 1)
        a = (g22 * hu - g12 * hvv) / dt; b = (g11 * hvv - g12 * hu) / dt; g = a[:, None] * Pu[K] + b[:, None] * Pv[K]; gl = np.linalg.norm(g, axis=1); g *= (np.minimum(gl, 1.6) / np.maximum(gl, 1e-6))[:, None]
        nn = N - g; nn /= np.linalg.norm(nn, axis=1)[:, None]
        Bt = np.cross(N0, T0) * bs[K][:, None]; M = np.stack([T0, Bt, N0], 2)            # nn = M @ ts
        dtm = np.linalg.det(M); ok = np.abs(dtm) > 0.05; ts = np.tile(np.array([0, 0, 1], F), (n, 1)); ts[ok] = np.linalg.solve(M[ok], nn[ok][:, :, None])[:, :, 0]; ts[:, 2] = np.maximum(ts[:, 2], 0.05); ts /= np.linalg.norm(ts, axis=1)[:, None]
        # small hollows from the heights: darker in the grooves
        blur = hgt.copy()
        for _ in range(3): blur = 0.2 * (blur + blur[R_] + blur[L_] + blur[U_] + blur[D_])
        small = np.clip((hgt - blur) / max(float(np.std(hgt[skin] - blur[skin])) * 4, 1e-6), -1, 1); aot = np.clip(ao * (1 + 0.22 * np.minimum(small, 0)), 0, 1)
        orm = np.stack([aot, rough, np.zeros(n, F)], 1); files[name] = {}
        for k, X in (("D", col), ("N", ts * 0.5 + 0.5), ("ORM", orm)):
            im = np.zeros((res, res, 3), F); m = src >= 0; im[m] = X[src[m]]; im[~m] = X.mean(0) if k != "N" else (0.5, 0.5, 1)
            r = res
            if k != "D" and res > 2048: im = im.reshape(res // 2, 2, res // 2, 2, 3).mean((1, 3)); r = res // 2
            if k == "N": q = im * 2 - 1; im = q / np.maximum(np.linalg.norm(q, axis=2), 1e-6)[..., None] * 0.5 + 0.5
            fp = os.path.join(out, f"T_Dino_{A.name}_{name}_{k}.png"); files[name][k] = fp
            I2 = bpy.data.images.new(os.path.basename(fp), r, r, alpha=False, float_buffer=False); I2.colorspace_settings.name = "sRGB" if k == "D" else "Non-Color"
            px = np.ones((r, r, 4), F); px[..., :3] = im; I2.pixels.foreach_set(px.ravel()); I2.filepath_raw = fp; I2.file_format = 'PNG'; I2.save(); bpy.data.images.remove(I2)
        log(f"  coat {name}: mean colour {[round(float(v), 2) for v in col[skin].mean(0)]}, heights {hgt[skin].min():.2f} to {hgt[skin].max():.2f} cm, {c.px:.2f} cm a texel")
    return files, dict(size=res, cm_per_texel=round(c.px, 3), cover=round(n / res ** 2, 3))


def material(name, files):
    """for the pictures: the three maps on Blender's own surface"""
    m = bpy.data.materials.new(name)
    if m.node_tree is None: m.use_nodes = True
    nt = m.node_tree; b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'); L = nt.links
    def tex(k, cs):
        t = nt.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(files[k], check_existing=False); t.image.colorspace_settings.name = cs; return t
    d = tex("D", "sRGB"); o = tex("ORM", "Non-Color"); nn = tex("N", "Non-Color"); sp = nt.nodes.new("ShaderNodeSeparateColor"); L.new(o.outputs[0], sp.inputs[0])
    mx = nt.nodes.new("ShaderNodeMix"); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs[0].default_value = 0.75; L.new(d.outputs[0], mx.inputs[6]); L.new(sp.outputs[0], mx.inputs[7]); L.new(mx.outputs[2], b.inputs["Base Color"])
    L.new(sp.outputs[1], b.inputs["Roughness"]); nm = nt.nodes.new("ShaderNodeNormalMap"); L.new(nn.outputs[0], nm.inputs["Color"]); L.new(nm.outputs[0], b.inputs["Normal"])
    if "Specular IOR Level" in b.inputs: b.inputs["Specular IOR Level"].default_value = 0.4
    nt.nodes.active = d; return m
