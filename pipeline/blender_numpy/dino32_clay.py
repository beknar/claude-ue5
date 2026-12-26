"""dino32.py: draft main"""
import json, math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Vector
import dino32_sdf as D, dino32_body as B
argv = sys.argv[sys.argv.index("--") + 1:]
opt = {a.split("=", 1)[0]: a.split("=", 1)[1] for a in argv if "=" in a}
import dino32_kinds as K1
KINDS = dict(K1.KINDS)
try:
    import dino32_hunters as K2; KINDS.update(K2.KINDS)
except ImportError: pass


def clay(A, out, k=2.0, views=None):
    """the field itself, coarse, both halves, its pieces beside it: a fast look at a shape"""
    sc = bpy.context.scene
    lo = np.min([p.box[0] for p in A.field.prims if p.op == "+"], axis=0); hi = np.max([p.box[1] for p in A.field.prims if p.op == "+"], axis=0)
    V, Q = D.mesh_half(A.field, A.h * k, (lo, hi)); n = len(V)
    V = np.concatenate([V, V * [1, -1, 1]]); Q = np.concatenate([Q, Q[:, ::-1] + n]); fs = Q.tolist(); vs = [V]; off = len(V)
    for p in A.parts: vs.append(p["V"]); fs += (p["T"] + off).tolist(); off += len(p["V"])
    V = np.concatenate(vs); me = bpy.data.meshes.new("clay"); me.from_pydata(V.tolist(), [], fs); me.update(); me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    ob = bpy.data.objects.new("clay", me); sc.collection.objects.link(ob)
    sc.render.engine = 'BLENDER_WORKBENCH'; sh = sc.display.shading; sh.light = 'STUDIO'; sh.color_type = 'SINGLE'; sh.single_color = (0.62, 0.6, 0.56); sh.show_cavity = True; sh.cavity_type = 'BOTH'; sh.show_shadows = True; sh.shadow_intensity = 0.4; sh.show_backface_culling = False
    sc.display.light_direction = (0.3, -0.4, 0.85); w = bpy.data.worlds.new("w"); w.color = (0.75, 0.78, 0.8); sc.world = w
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.clip_end = 1e5; cam.data.clip_start = 1
    lo, hi = V.min(0), V.max(0); c = (lo + hi) / 2; L = max(hi[0] - lo[0], hi[2] - lo[2]); print("CLAY", A.name, "box", lo.round(), hi.round(), flush=True)
    files = []
    hd = np.array(A.seg("head")[0]); hl = np.linalg.norm(np.array(A.seg("head")[1]) - hd)
    for tag, ang, el, tgt, wd in views or [("side", 0, 0, c, L * 1.08), ("front", 90, 3, c, L * 0.62), ("q", 40, 18, c, L * 1.02), ("top", 0, 89.9, c, L * 1.08), ("head", 0, 0, hd + [hl * 0.4, 0, 0], hl * 2.3), ("headq", 45, 12, hd + [hl * 0.4, 0, 0], hl * 2.3)]:
        a, e = math.radians(ang), math.radians(el); d = Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)))
        cam.location = Vector(tgt) + d * 8000; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.data.ortho_scale = wd; sc.render.resolution_x, sc.render.resolution_y = 900, 560
        fp = os.path.join(out, f"_{A.name}_{tag}.png"); sc.render.filepath = fp; bpy.ops.render.render(write_still=True); files.append(fp)
    import farm_animals as FA
    FA.sheet(files, 2, os.path.join(out, f"clay_{A.name}.png"))
    for x in files: os.remove(x)


os.makedirs(opt["render"], exist_ok=True)
for k in opt["only"].split(","):
    t = time.time(); bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; sc.unit_settings.scale_length = 0.01
    A = KINDS[k](); clay(A, opt["render"], float(opt.get("clay", 2))); print("took", round(time.time() - t, 1), flush=True)
