"""The list of 2026-12-28, PR 2: "the arch in kethrys will often move chaotically". Two faces of one mesh that look the same way, lie in one
plane and overlap are drawn at the same depth, and which of the two a pixel shows changes from frame to frame. This lists them in the kits'
GLBs: for each mesh the overlapping area by the pair of materials, left out where both faces carry the same material and the same picture at
the same place (nothing to see). Faces inside another part count too: the scan does not ask what is seen, so a line is a place to look at.
kit31.py's export asks the same question of each piece it writes (overlaps) and lifts the smaller of two such faces (kit31.lift).

    python pipeline/blender_numpy/coplanar34.py <out.json> <dir of GLBs> [<dir> ...] [--only a,b] [--least 0.02] [--jobs 6]"""
import glob, json, os, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
import numpy as np

EPS_D = 0.0015          # (m: closer than this along the normal is one depth to the eye at street distances)


def clip(P, Q):
    """the area of two triangles' overlap in their plane"""
    def area(p): return 0.5 * sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p)))
    if area(Q) < 0: Q = Q[::-1]
    out = [tuple(p) for p in P]
    for i in range(3):
        a, b = Q[i], Q[(i + 1) % 3]; ex, ey = b[0] - a[0], b[1] - a[1]; inp = out; out = []
        if not inp: return 0.0
        for j in range(len(inp)):
            p, q = inp[j], inp[(j + 1) % len(inp)]; sp = ex * (p[1] - a[1]) - ey * (p[0] - a[0]); sq = ex * (q[1] - a[1]) - ey * (q[0] - a[0])
            if sp >= 0: out.append(p)
            if (sp >= 0) != (sq >= 0): t = sp / (sp - sq); out.append((p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])))
    return abs(area(out)) if len(out) > 2 else 0.0


def triangles(path):
    """a GLB's triangles in the world (m, Z up), their UVs, their materials"""
    raw = open(path, "rb").read(); n, _ = struct.unpack_from("<II", raw, 12); J = json.loads(raw[20:20 + n]); B = 20 + n + 8; T = []; U = []; M = []; names = []
    ty = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}; cn = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
    def acc(i):
        a = J["accessors"][i]; v = J["bufferViews"][a["bufferView"]]; d = ty[a["componentType"]]; c = cn[a["type"]]; o = B + v.get("byteOffset", 0) + a.get("byteOffset", 0); st = v.get("byteStride", 0); w = np.dtype(d).itemsize * c
        if st and st != w: return np.stack([np.frombuffer(raw, d, c, o + k * st) for k in range(a["count"])])
        return np.frombuffer(raw, d, a["count"] * c, o).reshape(-1, c)
    def mat(nd):
        if "matrix" in nd: return np.array(nd["matrix"], float).reshape(4, 4).T
        m = np.eye(4); x, y, z, w = nd.get("rotation", [0, 0, 0, 1]); m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(nd.get("scale", [1, 1, 1])); m[:3, 3] = nd.get("translation", [0, 0, 0]); return m
    def walk(i, W):
        nd = J["nodes"][i]; W = W @ mat(nd)
        for p in J["meshes"][nd["mesh"]]["primitives"] if "mesh" in nd else []:
            if p.get("mode", 4) != 4: continue
            co = acc(p["attributes"]["POSITION"]).astype(float) @ W[:3, :3].T + W[:3, 3]; co = np.stack([co[:, 0], -co[:, 2], co[:, 1]], axis=1); ix = acc(p["indices"]).astype(np.int64).reshape(-1, 3) if "indices" in p else np.arange(len(co)).reshape(-1, 3)
            uv = acc(p["attributes"]["TEXCOORD_0"]).astype(float) if "TEXCOORD_0" in p["attributes"] else np.zeros((len(co), 2)); m = J["materials"][p["material"]]["name"].split(".")[0] if "material" in p else "none"
            if m not in names: names.append(m)
            T.append(co[ix]); U.append(uv[ix]); M.append(np.full(len(ix), names.index(m)))
        for c in nd.get("children", []): walk(c, W)
    for i in J["scenes"][J.get("scene", 0)]["nodes"]: walk(i, np.eye(4))
    return (np.concatenate(T), np.concatenate(U), np.concatenate(M), names) if T else (np.zeros((0, 3, 3)), None, None, names)


def overlaps(T, U, M, least=1e-4):
    """the pairs of triangles that overlap in one plane, looking the same way: [(i, j, m2)], those left out that show alike (one material, one
    picture at one place)"""
    T = np.asarray(T, float); U = np.asarray(U, float); N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); L = np.linalg.norm(N, axis=1); keep = np.flatnonzero(L > 2e-5); T, U, M, N = T[keep], U[keep], np.asarray(M)[keep], N[keep] / L[keep, None]
    if not len(T): return []
    D = np.einsum("ij,ij->i", N, T.mean(axis=1)); found = []; lo, hi = T.min(axis=1), T.max(axis=1)
    for sn in (0.0, 0.5):
        for sd in (0.0, 0.5):
            key = np.concatenate([np.floor(N * 50 + sn), np.floor(D[:, None] / (2 * EPS_D) + sd)], axis=1).astype(np.int64); _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel(); order = np.argsort(inv, kind="stable"); s = inv[order]
            for g in np.split(order, np.flatnonzero(np.diff(s)) + 1):
                if len(g) < 2: continue
                g = np.sort(g); W = np.maximum(hi[g] - lo[g], 0).argmax(axis=1); ax = np.bincount(W, minlength=3).argmax(); g = g[np.argsort(lo[g, ax], kind="stable")]; st = lo[g, ax]; end = np.searchsorted(st, hi[g, ax] - 1e-3)
                for a in range(len(g) - 1):          # (swept along the group's longest way: only what begins before this one ends)
                    r = g[a + 1:end[a]]
                    if not len(r): continue
                    i = g[a]; o = np.minimum(hi[r], hi[i]) - np.maximum(lo[r], lo[i]); r = r[((o > 1e-3).sum(axis=1) >= 2) & (o > -1e-3).all(axis=1)]
                    if len(r): found.append(np.stack([np.minimum(r, i), np.maximum(r, i)], axis=1))
    if not found: return []
    Pr = np.unique(np.concatenate(found), axis=0); I, J = Pr[:, 0], Pr[:, 1]
    ok = (np.einsum("ij,ij->i", N[I], N[J]) >= 0.9998) & (np.abs(np.einsum("ikj,ij->ik", T[J] - T[I][:, :1], N[I])).max(axis=1) <= EPS_D); Pr = Pr[ok]; I, J = Pr[:, 0], Pr[:, 1]
    # (two triangles apart in their plane along an edge of either: no overlap, told for all at once)
    def apart(P, Q, n):
        r = np.zeros(len(P), bool)
        for e in range(3):
            v = P[:, (e + 1) % 3] - P[:, e]; m = np.cross(n, v); m /= np.maximum(np.linalg.norm(m, axis=1), 1e-9)[:, None]; r |= np.einsum("ikj,ij->ik", Q - P[:, e][:, None], m).max(axis=1) < 5e-4
        return r
    if len(Pr): Pr = Pr[~(apart(T[I], T[J], N[I]) | apart(T[J], T[I], N[J]))]
    out = []
    for i, j in Pr.tolist():
        n = N[i]
        a = np.cross(n, [0, 0, 1.0] if abs(n[2]) < 0.9 else [1.0, 0, 0]); a /= np.linalg.norm(a); b = np.cross(n, a); B = np.stack([a, b], axis=1); P, Q = T[i] @ B, T[j] @ B; s = clip(P.tolist(), Q.tolist())
        if s < least: continue
        if M[i] == M[j]:          # (the same picture at the same place: the two show alike)
            A3 = np.concatenate([P, np.ones((3, 1))], axis=1); c = Q.mean(axis=0); w = np.linalg.solve(A3.T, np.append(c, 1.0)); d = w @ U[i] - U[j].mean(axis=0)
            if np.abs(d - np.round(d)).max() < 0.01: continue
        out.append((int(keep[i]), int(keep[j]), s))
    return out


def scan(path, least=0.02):
    T, U, M, names = triangles(path); out = {}
    for i, j, s in overlaps(T, U, M) if len(T) else []:
        k = " / ".join(sorted((names[M[i]], names[M[j]]))); r = out.setdefault(k, {"m2": 0.0, "n": 0, "at": None, "most": 0.0}); r["m2"] += s; r["n"] += 1
        if s > r["most"]: n = np.cross(T[i][1] - T[i][0], T[i][2] - T[i][0]); r["most"] = s; r["at"] = [round(float(x), 2) for x in T[i].mean(axis=0)]; r["normal"] = [round(float(x), 2) for x in n / np.linalg.norm(n)]
    return {k: {**r, "m2": round(r["m2"], 3), "most": round(r["most"], 3)} for k, r in sorted(out.items(), key=lambda e: -e[1]["m2"]) if r["m2"] >= least}


def one(a):
    f, least = a; return f"{os.path.basename(os.path.dirname(f))}/{os.path.splitext(os.path.basename(f))[0]}", scan(f, least)


if __name__ == "__main__":
    A = sys.argv[1:]; opt = {}
    for k in ("--only", "--least", "--jobs"):
        if k in A: i = A.index(k); opt[k] = A[i + 1]; del A[i:i + 2]
    OUT, DIRS = A[0], A[1:]; ONLY = set(opt["--only"].split(",")) if "--only" in opt else None; LEAST = float(opt.get("--least", 0.02))
    t0 = time.time(); F = [f for d in DIRS for f in glob.glob(os.path.join(os.path.normpath(d), "*.glb")) if not ONLY or os.path.splitext(os.path.basename(f))[0] in ONLY]; F.sort(key=os.path.getsize, reverse=True); res = {}
    with ProcessPoolExecutor(int(opt.get("--jobs", 6))) as ex:
        for k, r in ex.map(one, [(f, LEAST) for f in F]):
            if r: res[k] = r
    res = dict(sorted(res.items())); json.dump(res, open(OUT, "w", encoding="utf-8", newline="\n"), indent=1)
    for k, r in sorted(res.items(), key=lambda e: -sum(v["m2"] for v in e[1].values())): print("COPLANAR34", k, "; ".join(f"{m.replace('T31_', '')} {v['m2']} at {v['at']}" for m, v in r.items())[:400])
    print("COPLANAR34 done:", len(F), "meshes,", len(res), "with faces in one plane,", round(time.time() - t0, 1), "s")
