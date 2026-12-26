"""The list of 2026-12-25, PRs 13 to 16: three kinds of village (forge, holy, arcane) after Ashenreach, Vel Morrath and Kethrys Spire: five open houses,
landmarks, the square's middle piece and the lanes' small things of each. Meshes to SourceArt/list32/kits/villages/SM_V32_<Kind>_<Name>.fbx (ignored),
measures to SourceArt/list32/villages32.json (cm, Unreal's frame).

    blender -b -P pipeline/blender_numpy/village32.py -- <forge|holy|arcane|all> [--only House1,Well] [--maps <dir of T31_*_D.png ...>]
                                                         [--pics <dir>] [--quick] [--scene day,dusk] [--paving]

--pics: pictures of each piece (three-quarter, front; an open building's inside at eye height, both ways) and, with --scene, a small village of the
kind. --paving: only the square and the paths, laid (with --only Square,Path and the middle
piece: Fountain or RuneCircle). --quick: fewer samples. The FRONT of every piece is +X (Blender's and Unreal's); the pivot is the middle at the ground.
The painted maps (list 31's art31/maps) are ignored by git: --maps names the folder that has them; without them the meshes are the same, the pictures grey."""
import importlib, math, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Vector
import village32_kit as v
k = v.k
ARGS = k.ARGS; opt = lambda n, d=None: ARGS[ARGS.index(n) + 1] if n in ARGS else d
KINDS = ["forge", "holy", "arcane"] if ARGS[0] == "all" else [ARGS[0]]; ONLY = opt("--only", "").split(",") if "--only" in ARGS else []; PICS = opt("--pics"); QUICK = "--quick" in ARGS; SCENE = opt("--scene", "").split(",") if "--scene" in ARGS else []


# ------------------------------------------------------------------------------------------------ the pictures
def link(ob): bpy.context.scene.collection.objects.link(ob); return ob


def setup():
    s = bpy.context.scene; s.render.engine = "CYCLES"; p = bpy.context.preferences.addons["cycles"].preferences
    for t in ("OPTIX", "CUDA"):
        try:
            p.compute_device_type = t; p.get_devices()
            for d in p.devices: d.use = d.type == t
            s.cycles.device = "GPU"; break
        except Exception as e: print("no", t, e)
    s.cycles.samples = 32 if QUICK else 72; s.cycles.use_denoising = True; s.cycles.use_adaptive_sampling = True; s.cycles.max_bounces = 6; s.render.use_persistent_data = True; s.view_settings.view_transform = "AgX"; s.view_settings.look = "AgX - Medium High Contrast"; s.render.image_settings.file_format = "JPEG"; s.render.image_settings.quality = 90
    w = bpy.data.worlds.new("sky"); s.world = w; w.use_nodes = True; nt = w.node_tree; sky = nt.nodes.new("ShaderNodeTexSky"); bg = nt.nodes["Background"]; nt.links.new(sky.outputs[0], bg.inputs[0]); sky.name = "Sky"; sky.sun_disc = False
    sun = link(bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN"))); sun.data.angle = 0.02; cam = link(bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))); s.camera = cam; cam.data.clip_end = 2000
    light("day")


def light(which):
    s = bpy.context.scene; sky = s.world.node_tree.nodes["Sky"]; bg = s.world.node_tree.nodes["Background"]; sun = bpy.data.objects["Sun"]
    if which == "day": sky.sun_elevation = math.radians(38); sky.sun_rotation = math.radians(60); bg.inputs[1].default_value = 0.16; sun.data.energy = 4.2; sun.data.color = (1, 0.95, 0.86); sun.rotation_euler = (math.radians(50), 0, math.radians(38)); s.view_settings.exposure = 0.25
    else: sky.sun_elevation = math.radians(1.0); sky.sun_rotation = math.radians(200); bg.inputs[1].default_value = 0.16; sun.data.energy = 0.35; sun.data.color = (0.55, 0.68, 1.0); sun.rotation_euler = (math.radians(48), 0, math.radians(-60)); s.view_settings.exposure = 1.3


def man(at=(0, 0, 0), rot=0.0):
    """a figure 180 cm tall, for the scale"""
    L = [(0, 0), (0.13, 0), (0.12, 0.45), (0.17, 0.9), (0.16, 1.1), (0.21, 1.4), (0.17, 1.5), (0.06, 1.54), (0.10, 1.62), (0.11, 1.70), (0.07, 1.78), (0, 1.80)]; o = k.lathe(L, mat="cloth_white", seg=14); o.name = "Man"; m = bpy.data.materials.get("Man") or bpy.data.materials.new("Man"); m.use_nodes = True; m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.05, 0.25, 0.7, 1); o.data.materials.clear(); o.data.materials.append(m)
    o.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(rot, 4, "Z") @ Matrix.Diagonal((0.75, 1.1, 1, 1)); return o


def ground(m, r=400):
    me = bpy.data.meshes.new("Ground"); me.from_pydata([(-r, -r, 0), (r, -r, 0), (r, r, 0), (-r, r, 0)], [], [(0, 1, 2, 3)]); uv = me.uv_layers.new(name="UVMap"); t = k.tile_m(m)
    for i, (x, y) in enumerate(((-r, -r), (r, -r), (r, r), (-r, r))): uv.data[i].uv = (x / t, y / t)
    c = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
    for d in c.data: d.color = (0.85, 0.85, 0.85, 1)
    me.materials.append(k.material(m)); return link(bpy.data.objects.new("Ground", me))


def shot(path, eye, at, lens=35, size=(960, 640)):
    s = bpy.context.scene; c = s.camera; c.location = eye; c.rotation_euler = (Vector(at) - Vector(eye)).to_track_quat("-Z", "Y").to_euler(); c.data.lens = lens; s.render.resolution_x, s.render.resolution_y = size; s.render.filepath = path; bpy.ops.render.render(write_still=True)


def lamp(at, cd, colour, scale=1.0):
    d = bpy.data.lights.new("L", "POINT"); d.energy = cd * 9 * scale; d.color = colour; d.shadow_soft_size = 0.12; o = link(bpy.data.objects.new("L32", d)); o.location = (at[0] / 100, -at[1] / 100, at[2] / 100); return o


def pictures(kind, mod, names):
    os.makedirs(PICS, exist_ok=True); g = ground(mod.GROUND); s = bpy.context.scene
    for full in names:
        ob = bpy.data.objects[full]; r = v.REC[full]; ob.hide_render = False; sx, sy, sz = (x / 100 for x in r["size"]); lo, hi = [x / 100 for x in r["min"]], [x / 100 for x in r["max"]]; top = hi[2]; low = max(0.0, lo[2]); big = max(sx, sy, top - low); nm = full[7:]; c = Vector(((lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, (low + top) / 2)); small = big < 4.5
        lift = 0.0
        if lo[2] < -0.02 and lo[2] > -0.99: lift = 0.0          # (a moving piece about its axle: held over the ground)
        if r.get("axis") or full.endswith("Hammer") or "Leaf" in full or full.endswith("Float"): lift = -lo[2] + 0.1; ob.location.z = lift; c.z = (lo[2] + top) / 2 + lift
        L = [lamp((x["at"][0], x["at"][1], x["at"][2]), x["candelas"], x["color"]) for x in r.get("lights", [])]; m = man((hi[0] + (0.5 if small else 1.2), -lo[1] * 0.0 + (sy / 2 + 0.5) * 0.9 - (lo[1] + hi[1]) / 2, 0)); d = Vector((sx, sy, top - low)).length * 1.12 + 1.6; size = (640, 480) if small else (960, 640)
        if top > 1.5 * max(sx, sy): size = size[1], size[0]
        shot(os.path.join(PICS, nm + "_34.jpg"), c + Vector((0.78, -0.62 if not r.get("open_house") else -0.70, 0.30)) * d, c, 38, size); shot(os.path.join(PICS, nm + "_front.jpg"), c + Vector((1.0, 0.0, 0.05)) * (d + sx / 2), c, 42, size)
        if r.get("open_house") or r.get("rooms"):
            shot(os.path.join(PICS, nm + "_back.jpg"), c + Vector((-0.74, 0.66, 0.34)) * d, c, 38, size); R = r["rooms"][0]; f = r["floor_z"] / 100; x0, x1, y0, y1 = R["min"][0] / 100, R["max"][0] / 100, -R["max"][1] / 100, -R["min"][1] / 100
            s.view_settings.exposure = 0.9; shot(os.path.join(PICS, nm + "_inA.jpg"), (x1 - 0.3, y0 + 0.4, f + 1.65), (x0 + 0.6, y1 - 1.0, f + 1.55), 18, size); shot(os.path.join(PICS, nm + "_inB.jpg"), (x0 + 0.3, y1 - 0.4, f + 1.65), (x1 - 0.6, y0 + 1.0, f + 1.45), 18, size); s.view_settings.exposure = 0.25
        for o in L + [m]: bpy.data.objects.remove(o, do_unlink=True)
        ob.location.z = 0; ob.hide_render = True; print("PIC", nm, flush=True)
    bpy.data.objects.remove(g, do_unlink=True)


def paving(kind, mod):
    """the square with its middle piece on it and paths laid from it, end to end: from a standing eye, from above, at a seam and at the edge"""
    K = mod.KIND; made = [ground("harbour_stone")]; mid = "RuneCircle" if K == "Arcane" else "Fountain"
    def place(nm, M): o = bpy.data.objects.get(f"SM_V32_{K}_{nm}"); c = link(bpy.data.objects.new("S32", o.data)); c.matrix_world = M; made.append(c)
    place("Square", Matrix()); place(mid, Matrix())
    for m in v.REC[f"SM_V32_{K}_{mid}"].get("moving", []): place(m["piece"][len(f"SM_V32_{K}_"):], Matrix.Translation((m["at"][0] / 100, -m["at"][1] / 100, m["at"][2] / 100)))
    for i in range(4): place("Path", Matrix.Translation((10.8 + 4 * i, 0, 0)))
    made += [man((12.6, 0.7, 0.05)), man((-1.5, 6.5, 0.06))]
    for w in ("day", "dusk"):
        light(w)
        for nm, eye, at, lens in (("eye", (16.5, -3.0, 1.70), (0, 0, 0.9), 24), ("above", (3.01, 0, 36), (3, 0, 0), 38), ("edge", (12.6, 5.6, 1.6), (9.6, 4.0, 0), 24), ("seam", (14.8, -2.4, 1.6), (14.8, 0, 0), 24)):
            if w == "day" or nm == "eye": shot(os.path.join(PICS, f"{K}_paving_{nm}_{w}.jpg"), eye, at, lens, (1280, 720))
    light("day"); [bpy.data.objects.remove(o, do_unlink=True) for o in made]


def village(kind, mod):
    """the kind's houses, landmarks and small things set round a square, by day and by dusk"""
    K = mod.KIND; made = [ground(mod.GROUND)]; X = []; doors = {}
    def place(nm, x, y, a, z=0.0, M=None):
        o = bpy.data.objects.get(f"SM_V32_{K}_{nm}")
        if not o: print("NOT MADE", nm); return None
        c = link(bpy.data.objects.new("S32", o.data)); c.matrix_world = M or Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(a), 4, "Z"); made.append(c); return c.matrix_world
    for nm, x, y, a in mod.SCENE:
        M = place(nm, x, y, a); r = v.REC.get(f"SM_V32_{K}_{nm}")
        if M is None: continue
        P = lambda q: M @ Matrix.Translation((q[0] / 100, -q[1] / 100, q[2] / 100))
        for d in r.get("doors", []): place(d["piece"], 0, 0, 0, 0, P(d["hinge"]))
        for m in r.get("moving", []): place(m["piece"][len(f"SM_V32_{K}_"):], 0, 0, 0, 0, P(m["at"]))
        for p, at in (r.get("leaves") or {}).items(): place(p, 0, 0, 0, 0, P(at) @ Matrix.Rotation(math.radians(75 if p.endswith("L") else -75), 4, "Z"))
        for l in r.get("lights", []):
            if l["what"] != "inside" or r.get("open_house"): X.append((P(l["at"]).translation, l))
    lamps = []
    for p, l in X: lamps.append(lamp((p.x * 100, -p.y * 100, p.z * 100), l["candelas"], l["color"], 1.6))
    for x, y, a in mod.PEOPLE: made.append(man((x, y, 0), math.radians(a)))
    s = bpy.context.scene; was = s.cycles.samples; s.cycles.samples = 48 if QUICK else 128
    for w in SCENE:
        light(w)
        for o in lamps: o.hide_render = w == "day"
        for i, (eye, at, lens) in enumerate(mod.EYES): shot(os.path.join(PICS, f"{K}_village_{w}{i + 1}.jpg"), eye, at, lens, (1280, 720)); print("SCENE", K, w, i + 1, flush=True)
    light("day"); s.cycles.samples = was
    for o in made + lamps: bpy.data.objects.remove(o, do_unlink=True)


# ------------------------------------------------------------------------------------------------ run
if __name__ == "__main__":
    t0 = time.time(); k.reset()
    if PICS: setup()
    for kind in KINDS:
        mod = importlib.import_module("village32_" + kind); done = []; v.LEAF.clear(); fns = []
        for nm, fn in mod.PIECES.items():
            if (not ONLY or nm in ONLY or nm in mod.ALWAYS or SCENE) and fn not in fns: fns.append(fn)
        for fn in fns: before = set(bpy.data.objects.keys()); fn(); done += [n for n in bpy.data.objects.keys() if n not in before and n.startswith("SM_V32_") and (not ONLY or n.split("_")[-1] in ONLY)]
        print(f"V32 {kind}: {len(done)} pieces, {time.time() - t0:.0f} s", flush=True)
        if PICS and "--paving" not in ARGS: pictures(kind, mod, done)
        if PICS and "--paving" in ARGS: paving(kind, mod)
        if PICS and SCENE: village(kind, mod)
    print(f"V32 done {time.time() - t0:.0f} s", flush=True)
