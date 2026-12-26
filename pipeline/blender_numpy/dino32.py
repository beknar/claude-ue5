"""dino32.py: the dinosaurs of the steppes, all by script (the list of 2026-12-25, docs/improvements32_plan.md, PRs 4 and 5).
  blender -b -P dino32.py -- only=<kind,...> [stage=skin|move|all] [render=<dir>] [cache=<dir>] [res=<texels>] [nobake=1] [out=<dir>]
skin: the shape (dino32_kinds.py, dino32_hunters.py: distance fields, dino32_sdf.py), its triangles, weights and unwrap
(dino32_body.py), its two coats baked (dino32_skin.py, dino32_coats.py), kept as <cache>/<Name>.blend and .npz; move: its clips
(dino32_move.py) measured on the skinned mesh, a clip whose measures fail refused, the FBX, the measures into
SourceArt/list32/dinos32.json, and the pictures. Out: SourceArt/list32/kits/dinos/SK_Dino_<Name>.fbx, T_Dino_<Name>_<A|B>_{D,N,ORM}.png."""
import json, math, os, pickle, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import bpy
import numpy as np
from mathutils import Vector
import dino32_sdf as D, dino32_body as B, dino32_skin as S
import dino32_kinds as K1
KINDS = dict(K1.KINDS)
if os.path.exists(os.path.join(HERE, "dino32_hunters.py")): import dino32_hunters as K2; KINDS.update(K2.KINDS)
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
opt = {a.split("=", 1)[0]: a.split("=", 1)[1] for a in argv if "=" in a}
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list32")); OUT = opt.get("out", os.path.join(SRC, "kits", "dinos")); CACHE = opt.get("cache", os.path.join(OUT, "_cache")); REN = opt.get("render", CACHE)
T0 = time.time()


def log(*a): print(f"[{time.time() - T0:6.1f}]", *a, flush=True)


def scene():
    bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; sc.unit_settings.scale_length = 0.01; sc.render.fps = 30; return sc


def armature(A, sc):
    ad = bpy.data.armatures.new("Armature"); arm = bpy.data.objects.new("Armature", ad); sc.collection.objects.link(arm); bpy.context.view_layer.objects.active = arm; arm.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); eb = {}
    for n, p, h, t in A.bones:
        b = ad.edit_bones.new(n); b.head, b.tail = h, t; b.use_connect = False; eb[n] = b
        if p: b.parent = eb[p]
        d = (t - h).normalized(); b.align_roll(Vector((0, 0, 1)) if abs(d.z) < 0.95 else Vector((1, 0, 0)))
    bpy.ops.object.mode_set(mode='OBJECT'); return arm


def lights(sc, L):
    """a day's light for the pictures: a sun, a bright sky, a plain ground"""
    sc.render.engine = 'BLENDER_EEVEE'; sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'; sc.view_settings.exposure = 0.35
    w = bpy.data.worlds.new("w"); w.use_nodes = True; bg = w.node_tree.nodes["Background"]; bg.inputs[0].default_value = (0.62, 0.70, 0.80, 1); bg.inputs[1].default_value = 0.75; sc.world = w
    s = bpy.data.objects.new("sun", bpy.data.lights.new("sun", 'SUN')); s.data.energy = 3.6; s.data.angle = 0.02; s.data.color = (1.0, 0.95, 0.86); s.rotation_euler = (math.radians(38), math.radians(8), math.radians(28)); sc.collection.objects.link(s)
    me = bpy.data.meshes.new("ground"); k = 40 * L; me.from_pydata([(-k, -k, 0), (k, -k, 0), (k, k, 0), (-k, k, 0)], [], [(0, 1, 2, 3)]); g = bpy.data.objects.new("ground", me); sc.collection.objects.link(g); m = bpy.data.materials.new("ground"); m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs["Base Color"].default_value = (0.30, 0.27, 0.22, 1); b.inputs["Roughness"].default_value = 0.95; me.materials.append(m)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam")); sc.collection.objects.link(cam); sc.camera = cam; cam.data.clip_start = L * 0.01; cam.data.clip_end = 100 * L; return cam


def shoot(sc, cam, fp, tgt, ang, el, width, w=1100, h=700, lens=70, ortho=False):
    a, e = math.radians(ang), math.radians(el); d = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))); cam.data.type = 'ORTHO' if ortho else 'PERSP'; cam.data.lens = lens; cam.data.sensor_width = 36
    cam.data.ortho_scale = width; cam.location = Vector([float(x) for x in tgt]) + d * (width * lens / 36.0); cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); sc.render.resolution_x, sc.render.resolution_y = w, h; sc.render.filepath = fp; bpy.ops.render.render(write_still=True); return fp


def sheet(files, cols, out):
    import farm_animals as FA
    FA.sheet(files, cols, out)
    for f in files: os.remove(f)


def looks(A, G, ob, files, sc, coats="AB"):
    V = G["V"]; lo, hi = V.min(0), V.max(0); c = (lo + hi) / 2; H = (hi[2] - lo[2]) * 1.62; W_ = hi[1] - lo[1]; L = max(hi[0] - lo[0], H); cam = lights(sc, L); hd = np.array(A.seg("head")[0]); hl = np.linalg.norm(np.array(A.seg("head")[1]) - hd); hc = hd + [hl * 0.45, 0, 0]
    for k in coats:
        ob.data.materials.clear(); ob.data.materials.append(S.material(f"{A.name}_{k}", files[k])); fs = []
        for i, (ang, el, tgt, wd) in enumerate([(12, 4, c, L * 1.12), (48, 12, c, L * 0.98), (92, 6, c, max(H, W_) * 1.36), (-140, 22, c, L * 1.0), (0, 89, c, L * 1.12), (135, 14, c, L * 1.0), (25, 6, hc, hl * 2.6), (68, 10, hc, hl * 2.4)]): fs.append(shoot(sc, cam, os.path.join(REN, f"_{A.name}{k}{i}.png"), tgt, ang, el, wd))
        sheet(fs, 2, os.path.join(REN, f"look_{A.name}_{k}.png"))
    log("looked")


def skin_stage(k):
    sc = scene(); A = KINDS[k](); res = int(opt.get("res", A.tex)); os.makedirs(OUT, exist_ok=True); os.makedirs(CACHE, exist_ok=True); os.makedirs(REN, exist_ok=True); arm = armature(A, sc); G = B.build(A, log); ob = B.make_object(A, G, arm, sc, log)
    if opt.get("nobake"): files = {c: {m: os.path.join(OUT, f"T_Dino_{A.name}_{c}_{m}.png") for m in ("D", "N", "ORM")} for c in "AB"}; info = None
    else: files, info = S.bake(A, G, ob, A.coats, res, OUT, log)
    G["bake"] = info; pickle.dump(dict(G=G, files=files), open(os.path.join(CACHE, A.name + ".pkl"), "wb")); bpy.ops.wm.save_as_mainfile(filepath=os.path.join(CACHE, A.name + ".blend"), compress=True); log("kept"); looks(A, G, ob, files, sc)


def line_stage(ks, coat, name):
    """the kept animals side by side beside a figure of 180 cm, nearest and smallest first"""
    import farm_animals as FA
    sc = scene(); rows = []
    for k in ks:
        A = KINDS[k](); d = pickle.load(open(os.path.join(CACHE, A.name + ".pkl"), "rb")); V = d["G"]["V"]; me = bpy.data.meshes.new(A.name)
        with bpy.data.libraries.load(os.path.join(CACHE, A.name + ".blend")) as (src, dst): dst.objects = [o for o in src.objects if o.startswith("SK_Dino")]
        ob = dst.objects[0]; ob.parent = None; ob.modifiers.clear(); sc.collection.objects.link(ob); ob.data.materials.clear(); ob.data.materials.append(S.material(f"{A.name}_{coat}", d["files"][coat])); rows.append((V[:, 0].max() - V[:, 0].min(), V[:, 0].min(), V[:, 0].max(), V[:, 2].max(), V[:, 1].max(), ob))
    man = FA.stick_figure(sc); man = man or bpy.data.objects.get("Person") or next(o for o in sc.objects if o.type == 'MESH' and o not in [r[5] for r in rows]); rows.sort(key=lambda r: r[0]); x = 90.0; a = math.radians(-28); hi = 200.0; man.location = (0, 0, 0); man.rotation_euler = (0, 0, -math.pi / 2)
    for L, lo, up, h, w, ob in rows: ln = L * math.cos(a); ob.rotation_euler = (0, 0, a); ob.location = (x - lo * math.cos(a) + w * 0.5, 0, 0); x += ln + w * 0.6 + 50; hi = max(hi, h)
    cam = lights(sc, x); wd = max(x * 1.10, 0); shoot(sc, cam, os.path.join(REN, f"line_{name}_{coat}.png"), (x / 2, 0, hi * 0.42), 0, 7, wd, 2600, int(2600 * min(0.62, max(0.26, hi * 1.45 / wd)))); log("line-up")


if __name__ == "__main__":
    if opt.get("stage") == "line": line_stage(opt["only"].split(","), opt.get("coat", "A"), opt.get("name", "all")); sys.exit(0)
    for k in opt["only"].split(","):
        if opt.get("stage", "all") in ("skin", "all"): skin_stage(k)
        if opt.get("stage", "all") in ("move", "all"): import dino32_out as O; O.run(sys.modules[__name__], k, KINDS, opt, log, OUT, CACHE, REN, SRC)
