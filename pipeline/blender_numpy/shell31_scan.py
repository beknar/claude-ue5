"""Which of the wilds' meshes are seen through from outside (the list of 2026-12-24, PR 2): 983 scan's triangles, looked at from eight sides
at eye height and from a little above, by rays: a ray whose first face is turned away from the eye and drawn from one side only goes through
what looks like a wall. Prints and writes each mesh's share of such rays among the rays that meet it.

    python shell31_scan.py <983 scan's dir> [<out.json>] [--limit 0.05]

"fix" in the output is what 983 shell makes two-sided: the meshes over the limit that are walls or rocks a player walks round (leaves, grass
and cards are left: named so by their mesh). Judge the list by the pictures before the stage runs it."""
import glob, json, os, sys
from multiprocessing import Pool
import numpy as np

CARD = ("grass", "leaf", "leaves", "fern", "ivy", "flower", "bush", "reed", "plant", "tree", "moss", "web", "vine", "branch", "hay", "wheat", "corn")


def rays(lo, hi, az, el, n):
    c = (lo + hi) / 2; r = np.linalg.norm(hi - lo) / 2 + 1
    a, e = np.radians(az), np.radians(el)
    d = -np.array([np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)])
    u = np.array([-np.sin(a), np.cos(a), 0.0]); v = np.cross(u, d)
    s = np.linspace(-r, r, n); A, B = np.meshgrid(s, s)
    return c - d * r * 3 + A.reshape(-1, 1) * u + B.reshape(-1, 1) * v, d, u, v, c


def look(P, T, two, az, el, n=56):
    """one view (parallel rays): the pixels met and those whose first face is a back drawn from one side; by drawing the depth of each
    triangle over the grid"""
    lo, hi = P.min(0), P.max(0); O, d, u, v, c = rays(lo, hi, az, el, n)
    r = np.linalg.norm(hi - lo) / 2 + 1
    x, y, z = (P - c) @ u, (P - c) @ v, (P - c) @ d
    g = lambda q: (q + r) / (2 * r) * (n - 1)
    X, Y = g(x)[T], g(y)[T]; Z = z[T]
    # (the engine's winding: a front face's normal by its corners' order looks at the eye)
    N = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]) @ d
    depth = np.full((n, n), 1e18); back = np.zeros((n, n), bool)
    # (only the triangles whose box holds a pixel's middle: of a dense mesh most hold none)
    XA, XB, YA, YB = np.ceil(X.min(1)).astype(int), np.floor(X.max(1)).astype(int), np.ceil(Y.min(1)).astype(int), np.floor(Y.max(1)).astype(int); K = np.nonzero((XA <= XB) & (YA <= YB))[0]
    for i in K[np.argsort(Z.mean(1)[K])]:
        x0, x1, y0, y1 = XA[i], XB[i], YA[i], YB[i]
        gx, gy = np.meshgrid(np.arange(max(x0, 0), min(x1, n - 1) + 1), np.arange(max(y0, 0), min(y1, n - 1) + 1))
        ax, ay, bx, by, cx, cy = X[i, 0], Y[i, 0], X[i, 1], Y[i, 1], X[i, 2], Y[i, 2]
        D = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(D) < 1e-9: continue
        l0 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / D; l1 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / D; l2 = 1 - l0 - l1
        ok = (l0 >= -1e-6) & (l1 >= -1e-6) & (l2 >= -1e-6)
        zz = l0 * Z[i, 0] + l1 * Z[i, 1] + l2 * Z[i, 2]
        sub = depth[gy, gx]; near = ok & (zz < sub)
        depth[gy[near], gx[near]] = zz[near]; back[gy[near], gx[near]] = (N[i] * SIGN > 0) and not two[i]
    met = depth < 1e17
    return int(met.sum()), int((met & back).sum())


SIGN = 1.0


def judge(a):
    """one mesh from its sixteen sides (a process of its own)"""
    global SIGN
    d, P, T, two, SIGN = a; met = bad = 0; worst = 0.0
    for el in (8, 35):
        for az in range(0, 360, 45):
            m, b = look(P, T, two, az, el); met += m; bad += b; worst = max(worst, b / max(m, 1))
    return {"mesh": d["mesh"], "share": round(bad / max(met, 1), 3), "worst_view": round(worst, 3), "tris": len(T), "size_cm": [round(x) for x in (P.max(0) - P.min(0))], "pieces": d["pieces"][:8]}


def main():
    global SIGN
    src = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith("--") else None
    limit = float(sys.argv[sys.argv.index("--limit") + 1]) if "--limit" in sys.argv else 0.05
    M = []
    for f in sorted(glob.glob(os.path.join(src, "*.json"))):
        d = json.load(open(f)); P, T, two, o = [], [], [], 0
        for s in d["secs"]:
            if not s["t"]: continue
            P += s["v"]; t = np.array(s["t"]).reshape(-1, 3) + o; T.append(t); two += [s["two"]] * len(t); o += len(s["v"])
        if T: M.append((d, np.array(P, float), np.concatenate(T), np.array(two)))
    # (which corner order the engine gives a face's front: the sign for which the closed meshes, most of them, show almost no backs)
    def total(m, k=2):
        a = b = 0
        for az in range(0, 360, 360 // k):
            x, y = look(m[1], m[2], np.zeros(len(m[2]), bool), az, 12, 24); a += x; b += y
        return b / max(a, 1)
    smp = [m for m in M if len(m[2]) < 4000][:40]; r = {}
    for s in (1.0, -1.0): SIGN = s; r[s] = float(np.median([total(m) for m in smp]))
    SIGN = min(r, key=r.get); print("sign", SIGN, "median back share either way", {k: round(v, 3) for k, v in r.items()})
    with Pool(4) as pool: rows = pool.map(judge, [({"mesh": d["mesh"], "pieces": d["pieces"]}, P, T, two, SIGN) for d, P, T, two in M], chunksize=4)
    rows.sort(key=lambda q: -q["share"])
    over = [q for q in rows if q["share"] >= limit]
    card = lambda q: any(c in q["mesh"].split("/")[-1].lower() for c in CARD)
    for q in over: print(("card " if card(q) else "     ") + f"{q['share']:.3f} worst {q['worst_view']:.3f} {q['size_cm']} {q['mesh']} {q['pieces'][:4]}")
    if out: json.dump({"what": "983 scan's meshes seen through from outside (shell31_scan.py); fix: made two-sided by 983 shell", "limit": limit,
                       "fix": [q["mesh"] for q in over if not card(q)], "over": over, "meshes": len(rows)}, open(out, "w", encoding="utf-8", newline="\n"), indent=1)


if __name__ == "__main__": main()