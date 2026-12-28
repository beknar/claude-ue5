"""dino34.py: about 130 more animals for the dinosaur steppes, made from data (the list of 2026-12-28, docs/improvements34_plan.md, PR 16).
  blender -b -P dino34.py -- <out dir> [only=<Kind,..>] [family=<f,..>] [stage=mesh|rig|clips|sheet|merge|all] [part=<i>/<n>] [skip=1] [res=<texels>] [clips=<name+..>]
Each row of SourceArt/list34/dinos34.json is a kind (its family's numbers with its own over them): dinosaurs (dino34_body, _heads, _dress), flyers, birds, the
lizard and the dragonfly (dino34_small), on dino32's shapes, skins and motions. mesh: the shape, its triangles, its one coat, a picture; rig: that with its bones;
clips (all): its clips measured on the skinned mesh, a refused one made again softer, the FBX, <Kind>.json, three pictures. One kind needs no other: run several
Blenders with part=1/3 ... ; skip=1 leaves the kinds whose json is there. sheet: the pictures of a family into sheets/<family>.jpg; merge: every <Kind>.json into
SourceArt/list34/dinos34_measured.json, a line a kind. Out: SK_Dino_<Kind>.fbx, T_Dino_<Kind>_A_{D,N,ORM}.png (names, axes and options are dino32's)."""
import json, math, os, sys, time, traceback
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); os.environ.setdefault("DINO_THREADS", "4")
import bpy
import numpy as np
from mathutils import Matrix, Vector
import dino32 as D32
import dino32_body as B, dino32_skin as S, dino32_out as O, dino32_move as M
import dino34_body as Y, dino34_heads as HD, dino34_dress as DR, dino34_coats as C, dino34_acts as X
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
opt = {a.split("=", 1)[0]: a.split("=", 1)[1] for a in argv if "=" in a}; OUT = os.path.abspath(next((a for a in argv if "=" not in a), "."))
SRC = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list34")); DATA = os.path.join(SRC, "dinos34.json"); REC = os.path.join(SRC, "dinos34_measured.json"); log = D32.log; TILES = os.path.join(OUT, "_tiles")


def kinds():
    """every kind's numbers: its family's (a kind's `like`: another family's; a family's `like`: over that one's), its own over them"""
    d = json.load(open(DATA, encoding="utf-8")); out = {}
    for r in d["kinds"] + d["others"]:
        fam = d["families"][r.get("like", r["family"])]; base = json.loads(json.dumps(d["families"][fam["like"]])) if "like" in fam else {}; p = X.lay(base, json.loads(json.dumps(fam))); mine = json.loads(json.dumps(r)); hs = {k: mine.pop(k) for k in ("dress",) if k in mine}; p = X.lay(p, mine); p.update(hs); out[p["name"]] = p
    return out


def shape(p):
    """the animal of p's numbers, the hip joint 100 high"""
    four = "fore" in p["build"]; b = p["build"]; long_ = b["neck"] > 150
    if four: A, ln = Y.shell(p, 3 if b["body"] > 105 else 2, 6 if long_ else 3, 7 if b["tail"] > 260 else 6, p.get("step", 0.62))
    else: A, ln = Y.biped(p)
    HD.head34(A); DR.dress(A)
    if b.get("ribs", 0): Y.ribs34(A, 6, -0.055 * b["chest"][0] * 2 * b["ribs"], 0.045 * b["body"])
    if four:
        P = Y.hindpillar(A, b["legs"]) if not b["legs"].get("toes") else Y.hindleg(A, b["legs"]); Q = Y.foreleg(A, b["fore"]); hands = None; legs = [("R", P), ("F", Q)]
    else: P, hands = Y.finish_biped(A); legs = [("R", P)]
    Y.regions(A, legs, hands, p["head"]["len"], 1.6 if any(o["is"] == "frill" for o in p["head"].get("on", [])) else 0.0)
    if hasattr(A, "sail_x"):                                               # a sail's two sides are charts of their own
        ch = A.chart; q = A.sail_x; A.chart = lambda d, c, n, s: "sail" + s if q[0, 0] < c[0] < q[-1, 0] and c[2] > np.interp(c[0], q[:, 0], q[:, 2]) + 6 and not d.startswith(("head", "jaw")) else ch(d, c, n, s)
    DR.dress(A, True); A.density.update(featherB=0.7, featherW=0.75, featherC=0.7, featherT=0.7, featherH=0.8, featherQ=0.6, scute=0.8, plate=0.9, spike=0.8); return A


def body(p):
    if p["family"] in ("flyers", "birds", "lizard", "dragonfly"): import dino34_small as SM; return SM.shape(p)
    return shape(p)


def grown(A, G, ob, arm, sc, s):
    """the mesh and a new armature at the animal's own size"""
    ob.parent = None; ob.modifiers.clear(); ob.data.transform(Matrix.Scale(s, 4)); ob.data.update(); bpy.data.objects.remove(arm); Y.real(A, G, s); arm = D32.armature(A, sc); ob.parent = arm; md = ob.modifiers.new("Armature", 'ARMATURE'); md.object = arm; return arm


def person(sc):
    import farm_animals as FA
    return FA.stick_figure(sc)[0]


def tile(name, i): return os.path.join(TILES, f"{name}_{i}.png")


def picture(A, G, ob, arm, files, sc, acts=None, met=None):
    """three pictures: standing beside a figure of 180 cm with its name, in the middle of its walk (or its flight), as its first blow lands"""
    os.makedirs(TILES, exist_ok=True); V = G["V"]; lo, hi = V.min(0), V.max(0); L = max(hi[0] - lo[0], (hi[2] - lo[2]) * 1.45, 1.0); cam = D32.lights(sc, L); ob.data.materials.clear(); ob.data.materials.append(S.material(A.name + "_A", files["A"])); sc.eevee.taa_render_samples = 24
    if acts and "Idle" in acts: O.play(arm, acts["Idle"]); sc.frame_set(0)
    man = person(sc); a, e = math.radians(38), math.radians(11); side = np.array([math.cos(a), math.sin(a), 0]); x0, x1 = float((V @ side).min()), float((V @ side).max()); small = L < 260; off = x1 + (34 if not small else 0.10 * L + 30); m0 = side * off; man.location = m0; man.rotation_euler = (0, 0, a - math.pi / 2)
    w = (off + 30 - x0) * 1.06; h = max(hi[2], 185.0); W, H = 620, 400; w = max(w, h * 1.18 * W / H); c = side * ((x0 + off + 30) / 2) + np.array([0, 0, w * H / W * 0.5 - 0.06 * w]); cu = bpy.data.curves.new("label", 'FONT'); cu.body = f"{A.name}  {getattr(A, 'length', 0) / 100:.1f} m"; t = bpy.data.objects.new("label", cu); t.visible_shadow = False; sc.collection.objects.link(t); mt = bpy.data.materials.new("label"); mt.use_nodes = True; bs = next(n for n in mt.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); bs.inputs["Base Color"].default_value = (0, 0, 0, 1); cu.materials.append(mt)
    d = np.array([math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e)]); cu.size = 0.055 * w; t.rotation_euler = (math.pi / 2 - e, 0, a); up = np.cross(d, side); up = up if up[2] > 0 else -up; t.location = c - side * 0.48 * w + up * (0.5 * w * H / W - 0.065 * w); f = [D32.shoot(sc, cam, tile(A.name, 0), c, 38, 11, w, W, H, ortho=True)]; bpy.data.objects.remove(t); bpy.data.objects.remove(man)
    if small and not acts: D32.shoot(sc, cam, tile(A.name, 1), (lo + hi) / 2, 38, 11, L * 1.1, W, H)
    if acts:
        pick = [n for n in ("Fly", "Flap", "Swim", "Run") if n in acts][:1] + [n for n in ("Attack1", "Peck", "Graze", "Glide", "Idle") if n in acts][:1]; c = (lo + hi) / 2
        for i, n in enumerate(pick[:2]):
            O.play(arm, acts[n]); N = int(acts[n].frame_range[1]); hit = met[n].get("hit_s"); sc.frame_set(int(round(hit * 30)) if hit else int(N * 0.30)); D32.shoot(sc, cam, tile(A.name, i + 1), c, 18 if n in ("Run", "Walk", "Swim") else 48, 8 if not met[n].get("in_the_air") else 28, L * 1.22, W, H)
        O.play(arm, None); sc.frame_set(0)
    for o in list(sc.objects):
        if o not in (ob, arm): bpy.data.objects.remove(o)


def halved(files, res):
    """the mask's picture at half the size: nothing in it is fine"""
    for f in files.values():
        im = bpy.data.images.load(f["ORM"]); im.colorspace_settings.name = 'Non-Color'; im.scale(res, res); im.filepath_raw = f["ORM"]; im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im)


def one(k, p):
    t0 = time.time(); sc = D32.scene(); st = opt.get("stage", "all"); A = body(p); A.name = p["name"]; res = int(opt.get("res", p.get("texels", 1024))); A.tex = res; arm = D32.armature(A, sc); G = B.build(A, log); ob = B.make_object(A, G, arm, sc, log); A.coats = {"A": C.make(p)}
    files, info = S.bake(A, G, ob, A.coats, res, OUT, log); s = p["m"] * 100.0 / (A.span if hasattr(A, "span") else Y.along34(A)); A.length = p["m"] * 100; arm = grown(A, G, ob, arm, sc, s); log(f"{k}: grown {s:.3f}, hips {A.leg_len:.0f} cm, {len(G['T'])} triangles")
    halved(files, res // 2)
    if st in ("mesh", "rig"): picture(A, G, ob, arm, files, sc); return
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
    if hasattr(A, "maker"): mk, names, make = A.maker(A, G)
    else: A.anim = X.anim(A); mk = X.Mover(M.Rig(A, G)); names, make = X.names(A.anim), X.make
    rig = mk.rig; thr = O.Through(rig, G); acts, met = {}, {}; base = mk.a; only = opt.get("clips"); tries = {}
    for n in names:
        if only and n not in only.split("+"): continue
        best = None
        for i in range(6 if not hasattr(A, "maker") else 1):
            mk.a = A.anim = X.softer(base, n, i); mk.soft = 0.86 ** i; P = make(mk, n); m, sk = O.measure(mk, n, P, thr); bad = [b for b in m["refused"] if not (b.startswith("not lying") and p.get("lies", 0.75) >= m["lying_height_share"] or b.startswith("the trunk") and p.get("hangs", 0) * rig.h >= m["trunk_lowest_cm"] or b.startswith("through") and p.get("through", 0) >= m["limbs_through_percent"])]; m["refused"] = bad
            if best is None or len(bad) < len(best[0]["refused"]): best = (m, P, sk)
            if not bad: break
        mk.a = A.anim = base; mk.soft = 1.0; m, P, sk = best; met[n] = m; tries[n] = i + 1
        if getattr(P, "hit", None) is not None: m["weapon"] = ", ".join(P.weapon.get("tags", P.weapon.get("bones", ["tail's end"])))
        a = O.action(arm, n, O.keys_of(rig, arm, P)); acts[n] = a; f = P.F * 2 // 5; O.play(arm, a); sc.frame_set(f); ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); co = np.empty(len(ev.data.vertices) * 3); ev.data.vertices.foreach_get("co", co); e = float(np.linalg.norm(co.reshape(-1, 3) - sk[f], axis=1).max()); O.play(arm, None); m["blender_cm"] = round(e, 4)
        if e > 0.05 + 0.0002 * A.length: m["refused"].append(f"Blender's skin {e:.3f} cm off")
        log(f"  {n} (try {i + 1}): " + json.dumps({q: v for q, v in m.items() if q in ("frames", "ground_speed_cm_s", "planted_slide_cm", "lowest_cm", "limbs_through_percent", "legs_straight", "hit_s", "forward_cm", "lying_height_share", "refused")}))
    if not opt.get("nopics"): picture(A, G, ob, arm, files, sc, acts, met)
    bad = [n for n in met if met[n]["refused"]]
    for n in bad: bpy.data.actions.remove(acts.pop(n)); log(f"  REFUSED {k} {n}: {met[n]['refused']}")
    if only: return
    fp = os.path.join(OUT, f"SK_Dino_{k}.fbx"); ob.data.materials.clear(); ob.data.materials.append(bpy.data.materials.new("M_Dino_" + k)); O.export(arm, ob, acts, sc, fp); V, T = G["V"], G["T"]; lo, hi = V.min(0), V.max(0)
    sl = [m["planted_slide_cm"] for n, m in met.items() if "planted_slide_cm" in m]; gs = lambda n: met.get(n, {}).get("ground_speed_cm_s"); balls = A.balls(A, G, s) if hasattr(A, "balls") else O.spheres(rig, G)
    rec = dict(family=p["family"], fbx=os.path.basename(fp), textures={c: {q: os.path.basename(f) for q, f in v.items()} for c, v in files.items()}, length_cm=round(float(hi[0] - lo[0]), 1), length_along_body_cm=round(A.length, 1), width_cm=round(float(hi[1] - lo[1]), 1), height_cm=round(float(hi[2] - lo[2]), 1), hip_cm=round(rig.h, 1), triangles=len(T), vertices=len(V), bones=len(rig.names), walk_cm_s=gs("Walk"), run_cm_s=gs("Run"), worst_slip_cm=max(sl) if sl else None, lowest_cm={n: m["lowest_cm"] for n, m in met.items()}, clips=met, refused=bad, tries=tries, body_spheres=balls, uv=G["uv_info"], bone_names=rig.names)
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=fp); s2 = bpy.context.scene; a2 = next(o for o in s2.objects if o.type == 'ARMATURE'); m2 = [o for o in s2.objects if o.type == 'MESH']; a2.data.pose_position = 'REST'; bpy.context.view_layer.update(); q = np.concatenate([np.array([o.matrix_world @ Vector(c) for c in o.bound_box]) for o in m2]); size = (q.max(0) - q.min(0)) * 100
    rb = dict(triangles=sum(len(f.vertices) - 2 for o in m2 for f in o.data.polygons), bones=len(a2.data.bones), root=next(b.name for b in a2.data.bones if b.parent is None), size_cm=[round(float(x), 1) for x in size], takes={a.name.split("|")[-1]: [round(float(x), 1) for x in a.frame_range] for a in bpy.data.actions}); rb["ok"] = bool(0 <= len(T) - rb["triangles"] <= 4 and len(rb["takes"]) == len(acts) and rb["bones"] == len(rig.names) and abs(size[0] - (hi[0] - lo[0])) < 1 + 0.002 * A.length); rec["read_back"] = rb
    rec["disk_mb"] = round(sum(os.path.getsize(f) for f in [fp] + [q for v in files.values() for q in v.values()]) / 1e6, 1); rec["built_s"] = round(time.time() - t0, 1)
    with open(os.path.join(OUT, k + ".json"), "w", encoding="utf-8", newline="\n") as f: json.dump(rec, f)
    log(f"DONE {k}: {rec['triangles']} tris, {rec['disk_mb']} MB, {len(acts)} takes, slip {rec['worst_slip_cm']}, refused {bad}, read back {rb['ok']}, {rec['built_s']} s")


def sheets(ks):
    """a family's pictures, a row a kind (standing, moving, its blow), two kinds a row"""
    sd = os.path.join(OUT, "sheets"); os.makedirs(sd, exist_ok=True); fam = {}
    for k, p in ks.items():
        if os.path.exists(tile(k, 0)): fam.setdefault(p["family"], []).append(k)
    for f, names in fam.items():
        per = int(opt.get("per", 8))
        for g in range(0, len(names), per):
            grp = names[g:g + per]; W, H = 620, 400; rows = len(grp); canvas = np.ones((rows * H, 3 * W, 4), np.float32)
            for r, k in enumerate(grp):
                for i in range(3):
                    if not os.path.exists(tile(k, i)): continue
                    im = bpy.data.images.load(tile(k, i)); a = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(a); canvas[(rows - 1 - r) * H:(rows - r) * H, i * W:(i + 1) * W] = a.reshape(H, W, 4); bpy.data.images.remove(im)
            o = bpy.data.images.new("sheet", 3 * W, rows * H); o.pixels.foreach_set(canvas.ravel()); n = f + (f"_{g // per + 1}" if len(names) > per else ""); o.filepath_raw = os.path.join(sd, n + ".jpg"); o.file_format = 'JPEG'; o.save(quality=88); bpy.data.images.remove(o); log("sheet", n, grp)


def merge(ks):
    rows = []
    for k in ks:
        fp = os.path.join(OUT, k + ".json")
        if os.path.exists(fp): rows.append(f'  {json.dumps(k)}: {json.dumps(json.load(open(fp, encoding="utf-8")))}')
    about = "The animals of dino34.py, one a line: centimetres, X forward, Y left, Z up (Unreal's Y is minus this); seconds at 30 frames; the fields are dinos32.json's, with walk_cm_s, run_cm_s, worst_slip_cm (the most a planted foot moves), lowest_cm (each clip's lowest point), disk_mb."
    with open(REC, "w", encoding="utf-8", newline="\n") as f: f.write('{\n "about": ' + json.dumps(about) + ',\n "limits": ' + json.dumps(O.LIMITS) + ',\n "animals": {\n' + ",\n".join(rows) + "\n }\n}\n")
    log(f"merged {len(rows)} kinds of {len(ks)}")


if __name__ == "__main__":
    ks = kinds(); st = opt.get("stage", "all"); os.makedirs(OUT, exist_ok=True); todo = dict(ks)
    if opt.get("family"): todo = {k: p for k, p in todo.items() if p["family"] in opt["family"].split(",")}
    if opt.get("only"): todo = {k: ks[k] for k in opt["only"].split(",")}
    if st == "sheet": sheets(todo); sys.exit(0)
    if st == "merge": merge(ks); sys.exit(0)
    if opt.get("part"): i, n = (int(x) for x in opt["part"].split("/")); todo = dict(list(todo.items())[i - 1::n])
    for k, p in todo.items():
        if opt.get("skip") and os.path.exists(os.path.join(OUT, k + ".json")): continue
        try: one(k, p)
        except Exception: log(f"FAILED {k}\n" + traceback.format_exc())
