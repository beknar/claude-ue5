"""A hero's elbows weighted again, in Blender, for the three.js viewer (the user's of 2026-12-21: in the Warrior's B29_Smash "the bicep
narrows unnaturally when nearing the elbow").

The narrowing is not the clip's: the elbow bends as a clean hinge (no roll about the forearm's line). It is the skin's weights. On the
Warrior's mesh the forearm's share of the upper arm's skin is 2 % nine centimetres above the elbow joint, 40 % at 6.5 cm, 81 % at
3.5 cm and 97 % at the joint, and nothing blends on the forearm's side: the blend's middle sits 5.5 cm up the upper arm, so the
lower bicep swings with the forearm and thins whenever the elbow bends (its least width 0.79 of rest at the idle's 55 degrees, 0.50
at 96, 0.28 at 134), in every clip.

Works on the viewer's own data (922's export: <export>/<Hero>/mesh.glb): only the mesh's JOINTS_0 / WEIGHTS_0 bytes change, so the
skeleton, the picture and every clip stay as they are. For each arm, every vertex with any upper arm or forearm weight within ZONE
of the elbow joint has those two weights' sum shared again by its rest place along the arm:
  forearm share = smoothstep((x + h) / 2h),  x: cm past the elbow joint along the arm (negative: the upper arm's side),
  h: the blend's half width, INNER cm in the elbow's pit (her front at rest: the side the forearm folds onto, a soft crease) to
     OUTER cm at its point (her back: a shorter blend keeps the elbow's point instead of rounding it away), by the vertex's place
     round the arm. Tried on the Warrior at 96 and 134 degrees: 3.5 / 1.5 kept the most width (0.84 of rest at the worst band) with
     a hard crease and a spike at the point, 5.0 / 2.0 the roundest and thinnest (0.77); 4.0 / 2.5 between them (0.80).
Its other weights (a twist bone's, the hand's) are kept. A place is a function of the rest position alone, so the doubled vertices
of a seam get the same weights.

  blender -b -P skin_elbow_fix.py -- <export dir> <Hero> <out dir> [--inner 4.0] [--outer 2.5] [--pics <dir>]
          [--clip <clip glb> --times 0.0,0.21,0.417] [--dist 1.25] [--tag <before the pictures' names>] [--family] [--leave_over <cm>] [--zone -14 9] [--record <json>]
writes <out>/<Hero>/mesh.glb (hero_viewer.py's --overlay <out> takes it in place of the export's) and, with --pics, workbench
pictures of the arms before and after at the clip's times. numpy only besides anim30_measure and bpy's pictures; the game is not
touched (its mesh keeps the old weights until the same rule is put into the hero's build).

The Warrior's as the viewer has it (its record claude_ue5/SourceArt/hero_viewer/blender_fix/Warrior/skin_elbow.json):
  blender -b -P pipeline/blender_numpy/skin_elbow_fix.py -- renders/HeroViewer/export30 Warrior renders/HeroViewer/blender_fix
          --clip renders/HeroViewer/export30/Warrior/clips/AS_Warrior3_B29_Smash.glb
          --times 0.0,0.083,0.125,0.167,0.208,0.25,0.292,0.333,0.375,0.417,0.458,0.5,0.667
          --record claude_ue5/SourceArt/hero_viewer/blender_fix/Warrior/skin_elbow.json

The other heroes (the user's of 2026-12-22): --family shares the sum of the whole upper arm's and the whole forearm's bones (their twist
bones too) and keeps each side's own split. Only her arm's own surface takes the new share: full within ON_ARM cm of the arm's line, none
from REACH cm, eased between (a cloak or hair welded to the sleeve was torn from it: edges of 2 cm drawn to 7 on the Rogue). --leave_over: a piece of skin that
long keeps its weights: the Rogue's cloak (141 cm) hangs in tatters round her elbows, and half taken by the new share they stood out as slivers.
  Warlock --family --zone -18 14, Mage --family --zone -18 12, Rogue --family --zone -14 16 --leave_over 120, Summoner --family --zone -14 14.
The Martial Artist's elbows keep their width: her mesh is the export's."""
import argparse, json, math, os, struct, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M

ZONE = [-14.0, 9.0]          # (cm past the elbow joint along the arm: the vertices looked at: --zone)
ON_ARM = 5.5                 # (cm from the arm's line: her arm's own surface)
REACH = 9.0                  # (cm from the arm's line: farther is not the arm)
BANDS = ((-9.5, -6.0), (-6.0, -3.0), (-3.0, -1.0), (1.0, 3.0), (3.0, 6.0))   # (cm past the joint: the skin measured, by its rest place)


def unit(v): return v / max(np.linalg.norm(v), 1e-12)


def smooth(x):
    x = np.clip(x, 0.0, 1.0)
    return x * x * (3 - 2 * x)


class Elbow:
    """one arm's elbow at rest: each vertex's place along the arm (cm past the joint) and round it (+1 the pit, -1 the point)"""

    def __init__(self, body, side):
        ix, R0, X0 = body.index, body.world_rest, body.rest_skin
        self.side = side
        self.ua, self.la, self.hd = (ix[f"{n}_{side}"] for n in ("upperarm", "lowerarm", "hand"))
        A, E, H = (R0[i][:3, 3] for i in (self.ua, self.la, self.hd))
        w = unit(unit(E - A) + unit(H - E))                               # (the arm's line through the elbow)
        d = X0 - E
        self.x = d @ w * 100
        rad = d - np.outer(d @ w, w)
        self.r = np.linalg.norm(rad, axis=1) * 100
        flex = body.fwd - (body.fwd @ w) * w                              # (the forearm folds toward her front: anim30_measure's hinge)
        self.c = (rad @ unit(flex)) / np.maximum(self.r / 100, 1e-9)
        jn = [body.name[j] for j in body.joints]
        self.ju, self.jl = jn.index(f"upperarm_{side}"), jn.index(f"lowerarm_{side}")
        self.near = (self.x > ZONE[0]) & (self.x < ZONE[1]) & (self.r < REACH)

    def share(self, inner, outer):
        h = outer + (inner - outer) * (1 + np.clip(self.c, -1, 1)) / 2
        return smooth((self.x + h) / (2 * h))


def piece_sizes(body):
    """each vertex's piece of skin's size (cm, its longest side at rest): the pieces are what the triangles join, a seam's doubled vertices as one"""
    _, w = np.unique(np.round(body.rest_skin * 1e4).astype(np.int64), axis=0, return_inverse=True); w = w.ravel()
    F = w[body.F]; at = np.arange(w.max() + 1)
    while True:                                                           # (each point takes the least number among its triangles', to the end)
        low = at[F].min(1); new = at.copy()
        for k in range(3): np.minimum.at(new, F[:, k], low)
        new = new[new]
        if (new == at).all(): break
        at = new
    c = at[w]; size = np.zeros(len(w))
    for q in np.unique(c): size[c == q] = np.ptp(body.rest_skin[c == q], axis=0).max() * 100
    return size


def weights_of(Jn, Wt, j):
    return np.where(Jn == j, Wt, 0.0).sum(1)


def reweigh_all(body, Jn, Wt, inner, outer, say=print, leave_over=0.0):
    """reweigh for a rig whose twist bones carry weight by the elbow (or lie across it): the upper arm's bones' weights together against the
    forearm's together (--family); each side's own proportions kept, a side with none given to its main bone"""
    Jn, Wt = Jn.copy(), Wt.copy(); changed = np.zeros(len(Jn), bool); names = [str(body.name[j]).lower() for j in body.joints]
    mine_too = piece_sizes(body) < leave_over if leave_over > 0 else np.ones(len(Jn), bool)
    for side in "rl":
        el = Elbow(body, side)
        fam = [[j for j, nm in enumerate(names) if nm.startswith(p) and nm.endswith("_" + side)] for p in ("upperarm", "lowerarm")]
        inU, inL = np.isin(Jn, fam[0]) & (Wt > 0), np.isin(Jn, fam[1]) & (Wt > 0)
        wu, wl = np.where(inU, Wt, 0.0).sum(1), np.where(inL, Wt, 0.0).sum(1); S = wu + wl
        # (hers alone, or mostly: a lock of hair by the elbow at rest is left. Her arm's own surface takes the new share whole; cloth and hair
        #  welded to it (a cloak's hem on the Rogue's elbow) take less of it the farther they stand off, so nothing is torn from the arm)
        idx = np.where(el.near & (S > 0.5) & mine_too)[0]; old = wl[idx] / S[idx]
        L = old + (el.share(inner, outer)[idx] - old) * (1 - smooth((el.r[idx] - ON_ARM) / (REACH - ON_ARM)))
        say(f"  {side}: {len(idx)} vertices by the elbow; the forearm's bones' share by cm past the joint, before -> after:")
        for a in range(int(ZONE[0]), int(ZONE[1]), 2):
            m = (el.x[idx] >= a) & (el.x[idx] < a + 2)
            if m.sum() >= 3: say(f"     {a:4d}..{a + 2:3d}: n {m.sum():4d}  {old[m].mean():.2f} -> {L[m].mean():.2f}")
        full = 0
        for i, l in zip(idx, L):
            if abs(l - wl[i] / S[i]) < 1.5 / 255: continue
            for mine, tot, val, main in ((inU[i], wu[i], S[i] * (1 - l), el.ju), (inL[i], wl[i], S[i] * l, el.jl)):
                if tot > 1e-9: Wt[i, mine] *= val / tot
                elif val > 0:
                    free = np.where(Wt[i] <= 0)[0]
                    if not len(free): full += 1; free = [int(np.argmin(Wt[i]))]
                    Jn[i, free[0]] = main; Wt[i, free[0]] = val
            Wt[i] /= max(Wt[i].sum(), 1e-9); changed[i] = True
        say(f"     {int(changed[idx].sum())} changed" + (f", {full} with no free influence (its least one replaced)" if full else ""))
    return Jn, Wt, changed


def reweigh(body, Jn, Wt, inner, outer, say=print):
    """the joints' and weights' arrays (n, 4; weights 0..1) with both elbows shared again; (Jn, Wt, the changed vertices)"""
    Jn, Wt = Jn.copy(), Wt.copy()
    changed = np.zeros(len(Jn), bool)
    for side in "rl":
        el = Elbow(body, side)
        wu, wl = weights_of(Jn, Wt, el.ju), weights_of(Jn, Wt, el.jl)
        S = wu + wl
        idx = np.where(el.near & (S > 1e-6))[0]
        L = el.share(inner, outer)[idx]
        old = wl[idx] / S[idx]
        say(f"  {side}: {len(idx)} vertices by the elbow; the forearm's share by cm past the joint, before -> after:")
        for a in range(int(ZONE[0]), int(ZONE[1])):
            m = (el.x[idx] >= a) & (el.x[idx] < a + 1)
            if m.sum() >= 3: say(f"     {a:4d}..{a + 1:3d}: n {m.sum():4d}  {old[m].mean():.2f} -> {L[m].mean():.2f}")
        full = 0
        for i, l in zip(idx, L):
            if abs(l - wl[i] / S[i]) < 1.5 / 255: continue
            for j, val in ((el.ju, S[i] * (1 - l)), (el.jl, S[i] * l)):
                k = np.where(Jn[i] == j)[0]
                if len(k):
                    Wt[i, k[0]] = val; Wt[i, k[1:]] = 0.0
                elif val > 0:
                    free = np.where(Wt[i] <= 0)[0]
                    if not len(free):                     # (four influences already: the least of the others gives way, never the pair's own)
                        full += 1
                        free = [min((s for s in range(Jn.shape[1]) if Jn[i, s] not in (el.ju, el.jl)), key=lambda s: Wt[i, s])]
                    Jn[i, free[0]] = j; Wt[i, free[0]] = val
            Wt[i] /= max(Wt[i].sum(), 1e-9)
            changed[i] = True
        say(f"     {int(changed[idx].sum())} changed" + (f", {full} with no free influence (its least one replaced)" if full else ""))
    return Jn, Wt, changed


def to_bytes(Wt):
    """weights 0..1 as 0..255 summing to 255 a vertex (the largest remainders rounded up)"""
    q = np.floor(Wt * 255).astype(np.int64)
    rem = Wt * 255 - q
    for i in np.where(q.sum(1) != 255)[0]:
        for k in np.argsort(-rem[i])[:max(0, 255 - int(q[i].sum()))]: q[i, k] += 1
    return q.astype(np.uint8)


def widths(body, W, X, side):
    """the arm's least width across its bone's line (cm) in each band of its skin by rest place: BANDS"""
    el = Elbow(body, side)
    out = []
    arm = (body.side == side) & np.array([d.startswith(("upperarm", "lowerarm")) for d in body.dom])
    for a, b in BANDS:
        idx = np.where(arm & el.near & (el.x >= a) & (el.x < b))[0]
        if len(idx) < 6: out.append(float("nan")); continue
        p0, p1 = (W[el.ua][:3, 3], W[el.la][:3, 3]) if a < 0 else (W[el.la][:3, 3], W[el.hd][:3, 3])
        u = unit(p1 - p0); P = X[idx] - p0; P = P - np.outer(P @ u, u); P = P - P.mean(0)
        ev = np.sort(np.maximum(np.linalg.eigvalsh(np.cov(P.T)), 0))
        out.append(4 * math.sqrt(ev[1]) * 100)
    return out


def pictures(shots, out_dir, size=720):
    """workbench pictures: shots = [(file name, vertices (glTF metres), triangles, look-at point, camera's way from it, metres)]"""
    import bpy, bmesh
    from mathutils import Vector
    to_b = lambda p: Vector((float(p[0]), -float(p[2]), float(p[1])))     # (glTF: Y up, +Z ahead -> Blender: Z up, -Y ahead)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.render.resolution_x = sc.render.resolution_y = size
    sh = sc.display.shading
    sh.light = "STUDIO"; sh.color_type = "SINGLE"; sh.single_color = (0.78, 0.6, 0.52); sh.show_cavity = True; sh.show_shadows = False
    sc.render.film_transparent = False
    world = bpy.data.worlds.new("w"); sc.world = world; world.color = (0.12, 0.13, 0.16)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); sc.collection.objects.link(cam); sc.camera = cam
    cam.data.lens = 85; cam.data.clip_start = 0.05
    os.makedirs(out_dir, exist_ok=True)
    for name, X, F, at, way, dist in shots:
        me = bpy.data.meshes.new("m")
        me.from_pydata([to_b(p) for p in X], [], [tuple(int(i) for i in f) for f in F])
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bm.to_mesh(me); bm.free()
        for p in me.polygons: p.use_smooth = True
        ob = bpy.data.objects.new("m", me); sc.collection.objects.link(ob)
        c = to_b(at); d = to_b(way).normalized()
        cam.location = c + d * dist
        cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(out_dir, name)
        bpy.ops.render.render(write_still=True)
        bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("export"); ap.add_argument("hero"); ap.add_argument("out")
    ap.add_argument("--inner", type=float, default=4.0); ap.add_argument("--outer", type=float, default=2.5)
    ap.add_argument("--pics", default=""); ap.add_argument("--clip", default=""); ap.add_argument("--times", default="")
    ap.add_argument("--family", action="store_true"); ap.add_argument("--zone", type=float, nargs=2, default=tuple(ZONE))
    ap.add_argument("--leave_over", type=float, default=0.0, help="(--family) a piece of skin this long or longer, cm, keeps its weights: a cloak")
    ap.add_argument("--record", default=""); ap.add_argument("--tag", default=""); ap.add_argument("--dist", type=float, default=1.25)
    A = ap.parse_args(argv); ZONE[:] = A.zone
    src = os.path.join(A.export, A.hero, "mesh.glb")
    body = M.Body(src)
    J, B = M.read_glb(src)
    prims = [p for nd in J["nodes"] if "mesh" in nd and "skin" in nd for p in J["meshes"][nd["mesh"]]["primitives"]]
    assert len(prims) == 1 and len(J["skins"]) == 1, "one skinned primitive (the heroes' export)"
    at = prims[0]["attributes"]; off, Jn, Wb = [], [], []          # (four influences a set: one set, or two)
    for q in range(2):
        if f"JOINTS_{q}" not in at: continue
        for k, into in ((f"JOINTS_{q}", Jn), (f"WEIGHTS_{q}", Wb)):
            a = J["accessors"][at[k]]; v = J["bufferViews"][a["bufferView"]]; n = a["count"]
            assert a["componentType"] == 5121 and "byteStride" not in v and (k[0] == "J" or a.get("normalized")), "joints and weights as bytes"
            off.append(v.get("byteOffset", 0) + a.get("byteOffset", 0)); into.append(np.frombuffer(B, np.uint8, n * 4, off[-1]).reshape(n, 4))
    Jn, Wb = np.concatenate(Jn, 1).astype(np.int64), np.concatenate(Wb, 1)
    Wt = Wb.astype(np.float64) / np.maximum(Wb.sum(1, keepdims=True), 1)
    print(f"{A.hero}: {n} vertices, the blend {A.inner} cm in the pit to {A.outer} cm at the point")
    Jn2, Wt2, changed = reweigh_all(body, Jn, Wt, A.inner, A.outer, leave_over=A.leave_over) if A.family else reweigh(body, Jn, Wt, A.inner, A.outer)
    B2 = bytearray(B)
    Wq = to_bytes(Wt2); Wq[~changed] = Wb[~changed]                        # (an unchanged vertex keeps its own bytes)
    for q, (oj, ow) in enumerate(zip(off[0::2], off[1::2])):
        B2[oj:oj + n * 4] = Jn2[:, 4 * q:4 * q + 4].astype(np.uint8).tobytes(); B2[ow:ow + n * 4] = Wq[:, 4 * q:4 * q + 4].tobytes()
    dst = os.path.join(A.out, A.hero, "mesh.glb")
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    js = json.dumps(J, separators=(",", ":")).encode("utf-8"); js += b" " * ((4 - len(js) % 4) % 4)
    while len(B2) % 4: B2.append(0)
    with open(dst, "wb") as fh:
        fh.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(B2)) + struct.pack("<II", len(js), 0x4E4F534A) + js
                 + struct.pack("<II", len(B2), 0x004E4942) + bytes(B2))
    new = M.Body(dst)
    print(f"  wrote {dst} ({int(changed.sum())} of {n} vertices' weights changed)")
    rec = {"hero": A.hero, "inner_cm": A.inner, "outer_cm": A.outer, "family": A.family, "zone_cm": list(A.zone), "leave_over_cm": A.leave_over, "changed": int(changed.sum()), "vertices": int(n), "poses": []}

    # ---- the arms measured and pictured at a clip's times, before and after
    if A.clip:
        cm = next((c for c in json.load(open(os.path.join(A.export, A.hero, "clips.json"), encoding="utf-8"))["clips"]
                   if c.get("file", c["name"]) == os.path.splitext(os.path.basename(A.clip))[0]), {})
        times = [float(t) for t in A.times.split(",") if t] or [0.0]
        shots = []
        rest_w = {s: widths(body, body.world_rest, body.rest_skin, s) for s in "rl"}
        print("  the arm's least width across its bone's line over rest, by its skin's rest place past the joint (cm): "
              + " ".join(f"[{a:g},{b:g}]" for a, b in BANDS))
        for t in times:
            row = {"t": t}
            for nm, bd in (("before", body), ("after", new)):
                cl = M.Clip(bd, A.clip, root_lock=bool(cm.get("root_lock")))
                W = bd.world(cl.local(t)); X = bd.skin(W)
                for s in "rl":
                    wd = widths(bd, W, X, s); b, off = M.joint_bend(bd, W, ("upperarm", s))
                    ratio = [round(x / r, 2) for x, r in zip(wd, rest_w[s])]
                    row[f"{nm}_{s}"] = {"bend": round(b, 1), "ratio": ratio}
                    print(f"    t={t:.3f} {nm:6s} {s}: bend {b:6.1f}  " + " ".join(f"{x:5.2f}" for x in ratio))
                if A.pics:
                    E = W[bd.index["lowerarm_r"]][:3, 3]
                    for vn, way in (("user", (-0.55, 0.5, -0.67)), ("front", (-0.45, 0.2, 0.87)), ("back", (0.25, 0.15, -0.95)), ("side", (-1, 0.1, 0.05))):
                        shots.append((f"{A.tag}t{int(round(t * 1000)):04d}_{vn}_{nm}.png", X, bd.F, E, way, A.dist))
            rec["poses"].append(row)
        if A.pics: pictures(shots, A.pics)
    if A.record: json.dump(rec, open(A.record, "w", encoding="utf-8"), indent=1)


if __name__ == "__main__": main()
