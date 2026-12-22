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
          [--clip <clip glb> --times 0.0,0.21,0.417] [--dist 1.25] [--tag <before the pictures' names>] [--record <json>]
writes <out>/<Hero>/mesh.glb (hero_viewer.py's --overlay <out> takes it in place of the export's) and, with --pics, workbench
pictures of the arms before and after at the clip's times. numpy only besides anim30_measure and bpy's pictures; the game is not
touched (its mesh keeps the old weights until the same rule is put into the hero's build).

The Warrior's as the viewer has it (its record claude_ue5/SourceArt/hero_viewer/blender_fix/Warrior/skin_elbow.json):
  blender -b -P pipeline/blender_numpy/skin_elbow_fix.py -- renders/HeroViewer/export30 Warrior renders/HeroViewer/blender_fix
          --clip renders/HeroViewer/export30/Warrior/clips/AS_Warrior3_B29_Smash.glb
          --times 0.0,0.083,0.125,0.167,0.208,0.25,0.292,0.333,0.375,0.417,0.458,0.5,0.667
          --record claude_ue5/SourceArt/hero_viewer/blender_fix/Warrior/skin_elbow.json"""
import argparse, json, math, os, struct, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M

ZONE = (-14.0, 9.0)          # (cm past the elbow joint along the arm: the vertices looked at)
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


def weights_of(Jn, Wt, j):
    return np.where(Jn == j, Wt, 0.0).sum(1)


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
    ap.add_argument("--record", default=""); ap.add_argument("--tag", default=""); ap.add_argument("--dist", type=float, default=1.25)
    A = ap.parse_args(argv)
    src = os.path.join(A.export, A.hero, "mesh.glb")
    body = M.Body(src)
    J, B = M.read_glb(src)
    prims = [p for nd in J["nodes"] if "mesh" in nd and "skin" in nd for p in J["meshes"][nd["mesh"]]["primitives"]]
    assert len(prims) == 1 and len(J["skins"]) == 1, "one skinned primitive (the heroes' export)"
    aj, aw = (J["accessors"][prims[0]["attributes"][k]] for k in ("JOINTS_0", "WEIGHTS_0"))
    assert aj["componentType"] == 5121 and aw["componentType"] == 5121 and aw.get("normalized"), "joints and weights as bytes"
    n = aj["count"]
    oj = J["bufferViews"][aj["bufferView"]].get("byteOffset", 0) + aj.get("byteOffset", 0)
    ow = J["bufferViews"][aw["bufferView"]].get("byteOffset", 0) + aw.get("byteOffset", 0)
    assert "byteStride" not in J["bufferViews"][aj["bufferView"]] and "byteStride" not in J["bufferViews"][aw["bufferView"]]
    Jn = np.frombuffer(B, np.uint8, n * 4, oj).reshape(n, 4).astype(np.int64)
    Wb = np.frombuffer(B, np.uint8, n * 4, ow).reshape(n, 4)
    Wt = Wb.astype(np.float64) / np.maximum(Wb.sum(1, keepdims=True), 1)
    print(f"{A.hero}: {n} vertices, the blend {A.inner} cm in the pit to {A.outer} cm at the point")
    Jn2, Wt2, changed = reweigh(body, Jn, Wt, A.inner, A.outer)
    B2 = bytearray(B)
    B2[oj:oj + n * 4] = Jn2.astype(np.uint8).tobytes()
    Wq = to_bytes(Wt2); Wq[~changed] = Wb[~changed]                        # (an unchanged vertex keeps its own bytes)
    B2[ow:ow + n * 4] = Wq.tobytes()
    dst = os.path.join(A.out, A.hero, "mesh.glb")
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    js = json.dumps(J, separators=(",", ":")).encode("utf-8"); js += b" " * ((4 - len(js) % 4) % 4)
    while len(B2) % 4: B2.append(0)
    with open(dst, "wb") as fh:
        fh.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(B2)) + struct.pack("<II", len(js), 0x4E4F534A) + js
                 + struct.pack("<II", len(B2), 0x004E4942) + bytes(B2))
    new = M.Body(dst)
    print(f"  wrote {dst} ({int(changed.sum())} of {n} vertices' weights changed)")
    rec = {"hero": A.hero, "inner_cm": A.inner, "outer_cm": A.outer, "changed": int(changed.sum()), "vertices": int(n), "poses": []}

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
