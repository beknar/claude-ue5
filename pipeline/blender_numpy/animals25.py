"""The squares' animals (the user's list of 2026-12-07, docs/improvements25.txt; its plan docs/improvements25_plan.md, PR 5):
"model several different pigeon variants in blender, then texture them, rig and animate them, then import them into the game", the
same for dogs and for cats. Nothing of the kind is in the project's packs: list 24's squares had stand-ins (the farm's hen tinted
grey-blue for the pigeons, the wilds' wolf made small for the dog, the squirrel for the cats). Each is made here from shapes, as
farm_animals.py makes the pens' animals, on its machinery (imported: its metaball body, skin weights from the shapes, two-bone legs,
in-place strides solved to the legs' reach, its measures and FBX export).

The animals (cm, facing +X, standing on z 0; one FBX a shape, its coats as textures on the same mesh and skeleton):
  Pigeon     a rock dove, 33 cm long; coats Feral (blue-grey, two black wing bars, a green and purple neck), White, Chequer (dark,
             chequered wings). Its wings are plates on two bones each (wing_<s>, wing2_<s>): spread in the reference pose, folded
             along its sides in every clip on the ground.
  Hound      a lean, deep-chested hound, 60 cm at the withers; coat Tricolour (tan, a black saddle, white legs, chest and tail tip)
  Mastiff    a heavy, broad mastiff, 72 cm; coat Fawn (a black mask and ears)
  Terrier    a small terrier, 30 cm, folded ears; coat Patched (white, tan head and a patch on the back)
  Sheepdog   a shaggy, bob-tailed sheepdog, 56 cm (its coat lumps of fur on every part); coat Grey (grey hindquarters, white the rest)
  Cat        a cat, 25 cm at the shoulder, a long tail of four bones; coats Tabby, Black, Ginger (ginger with white)
  The dogs and the cat are one rig family each (the same bones and names: root, pelvis, spine_01, spine_02, neck_01, neck_02, head,
  jaw, ear_<s>, tail_01.., upperarm / forearm / wrist / paw_front_<s>, thigh / shin / hock / paw_rear_<s>); each breed's proportions
  are its own skeleton's reference pose, so each carries its own clips (solved to its own legs).
Textures: procedural, baked to images: the mesh unwrapped (smart UV project), each texel's place on the body found (its triangle in
  the UV map, its barycentric weights: its point, normal and skin weights at rest) and its colour computed there (noise, stripes,
  masks by bone and by place, the eyes' irises and pupils), the islands' edges padded; T_A25_<Shape>_<Coat>.png (512, the dogs 1024).
Clips (30 fps; in place: the root never moves, ARDSquareLife24 moves the component along the ground and through the pigeons' arc;
  loops end on their first key):
  every shape  Idle 4 s (breathing, a look round, ears, a tail's wag or swish), Walk (one stride), Run (one stride; the dogs' and the
               cat's a gallop), Flee (one stride, faster and low: ears back, tail tucked; the pigeon's a scurry with its wings half
               open), Sit 4 s (seated: the dogs and the cat on their haunches, solved so the rump rests on the ground with the front legs
               straight; the pigeon sunk onto its belly)
  Pigeon       Peck 4 s (four pecks to the ground), TakeOff 0.5 s (not a loop: a crouch, the wings opening, two strong beats, the legs
               drawn up), Fly 0.53 s (two wingbeats, the legs tucked)
  dogs         Sniff 4 s (the nose to the ground, swept left and right, quick sniffs)
Measured on the skinned mesh (written to animals25.json beside out_dir, and printed): size, triangles, bones; each planted foot's sole
  in every standing clip (its lowest point: 0 is on the ground; how far it slides), in the strides each sole's speed over its stance
  against the speed the stride was designed for (the clip's ground speed: the game plays it at the speed it moves the animal), the
  stride's length, the loop's seam, the edges' worst stretch; the feet bones' rest height (the game's test checks them over the
  ground); the sit's fit.
Writes into out_dir: SK_A25_<Shape>.fbx (mesh, armature named so Unreal takes root as the first bone, the clips as takes),
  T_A25_<Shape>_<Coat>.png; with --render <dir> into that folder: <shape>_<coat>_side.png and _front.png for every coat,
  <shape>_clips.png (a sheet of its clips, side views) and lineup.png (every shape beside a 180 cm figure). Then reads each FBX back
  and checks its bones, triangles and takes.
Blender: -b -P pipeline/blender_numpy/animals25.py -- claude_ue5/SourceArt/list25/animals25 [--render <dir>] [only=pigeon,dog,cat]"""
import json, math, os, sys, time
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector, Quaternion

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import farm_animals as FA                                    # (its main() runs only as Blender's own script)

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(argv[0]) if argv and not argv[0].startswith("-") else os.path.abspath("animals25")
RENDER = os.path.abspath(argv[argv.index("--render") + 1]) if "--render" in argv else None
ONLY = next((a.split("=", 1)[1].split(",") for a in argv if a.startswith("only=")), None)
JSON_OUT = os.path.join(os.path.dirname(OUT), "animals25.json")
FA.OUT = OUT
FA.IDLE_LEN = 4.0; FA.GRAZE_LEN = 4.0                         # (the farm's clip functions read these at call time)
FPS = FA.FPS
X, Y, Z = FA.X, FA.Y, FA.Z
SIDES = FA.SIDES
qrot, addrot, empty_pose, smooth = FA.qrot, FA.addrot, FA.empty_pose, FA.smooth
SIT_LEN, TAKEOFF_LEN = 4.0, 0.5
FLY_FLAP = 8                                                  # (frames a wingbeat)


def log(*a): print("A25", *a, flush=True)


def hexc(h): return np.array([int(h[i:i + 2], 16) / 255.0 for i in (1, 3, 5)])


def mix(a, b, t):
    t = np.clip(np.asarray(t, float), 0.0, 1.0)[:, None]
    return np.asarray(a, float) * (1.0 - t) + np.asarray(b, float) * t


def sstep(e0, e1, x):
    t = np.clip((np.asarray(x, float) - e0) / (e1 - e0), 0.0, 1.0); return t * t * (3.0 - 2.0 * t)


def V3(*a): return Vector(a)


# ================================================================================================ the pigeon
PIGEON_WING = dict(ys=[4.6, 6.3, 9.0, 11.5, 13.0, 16.0, 19.0, 21.5, 23.0],
                   le=[1.2, 2.8, 3.3, 3.5, 3.5, 2.3, 0.3, -1.7, -3.4],
                   te=[-1.6, -3.8, -4.3, -4.2, -4.0, -4.3, -4.2, -4.0, -3.6],
                   z=16.0, wrist=13.0)


def pigeon():
    S = FA.Spec("Pigeon", res=0.26, body_tris=1700, sole_band=0.2, rigid=(0.0, 0.0))
    S.family = "Pigeon"; S.tex_res = 512; S.eyes = []
    S.bone("root", None, (0, 0, 0), (0, 0, 5))
    S.bone("pelvis", "root", (-6, 0, 11), (0.5, 0, 11.5))
    S.bone("spine_01", "pelvis", (0.5, 0, 11.5), (6, 0, 13))
    S.bone("neck_01", "spine_01", (6.3, 0, 13.6), (8.6, 0, 17.0))
    S.bone("neck_02", "neck_01", (8.6, 0, 17.0), (10.0, 0, 19.6))
    S.bone("head", "neck_02", (10.0, 0, 19.6), (16.2, 0, 19.2))
    S.bone("tail_01", "pelvis", (-6, 0, 12.4), (-17.5, 0, 10.4))
    W = PIGEON_WING
    for sd, y in SIDES:
        S.bone(f"wing_{sd}", "spine_01", (3.2, W["ys"][0] * y, W["z"]), (3.7, W["wrist"] * y, W["z"]))
        S.bone(f"wing2_{sd}", f"wing_{sd}", (3.7, W["wrist"] * y, W["z"]), (-3.5, W["ys"][-1] * y, W["z"]))
    S.ell((0, 0, 11.6), (8.6, 5.5, 5.7), "spine_01", rot=(-8, 0, 0))
    S.ball((4.6, 0, 11.4), 5.3, "spine_01")                                  # the breast
    S.ell((-5.5, 0, 12.0), (5.6, 4.2, 4.3), "pelvis")                        # the rump
    S.ell((-0.8, 0, 8.3), (6.2, 4.2, 3.2), "pelvis")                         # the belly
    S.cap((6.4, 0, 14.0), (8.6, 0, 17.1), 3.25, "neck_01")
    S.cap((8.6, 0, 17.1), (10.0, 0, 19.3), 2.45, "neck_02")
    S.ell((11.1, 0, 20.0), (2.9, 2.25, 2.35), "head", rot=(10, 0, 0))
    S.ball((13.45, 0, 20.25), 0.72, "head", "cere", s=3.0)
    for sd, y in SIDES:
        S.ell((1.2, 2.6 * y, 6.9), (2.4, 1.8, 2.5), f"thigh_{sd}")
        S.leg("leg", sd, 2.3 * y, [(-0.5, 9.0), (2.2, 6.4), (0.0, 3.4), (1.0, 0.5), (3.8, 0.3)], "pelvis",
              ["thigh", "shin", "tarsus", "toes"], -1, follow=0.6)

    def parts(S):
        S.eyes = []
        S.loft("beak", [(13.1, 0, 19.95), (14.7, 0, 19.65), (16.2, 0, 19.2)], [0.72, 0.45, 0], [0.62, 0.38, 0], Z, "head", "beak", n=6)
        for sd, y in SIDES:
            d = Vector((0.2, y, 0.15)).normalized()
            c = S.snap((12.1, 2.0 * y, 20.6), d, 0.22)
            S.sphere("eye", c, 0.55, "head", "eye", axis=d, n=8, m=5); S.eyes.append((np.array(c), np.array(d), 0.55))
            yy = 2.3 * y
            S.loft("shin", [(2.2, yy, 6.4), (1.1, yy, 4.9), (0.0, yy, 3.4)], [0.95, 0.75, 0.5], [0.95, 0.75, 0.5], X,
                   [{f"shin_{sd}": 1.0}, {f"shin_{sd}": 1.0}, {f"shin_{sd}": 0.5, f"tarsus_{sd}": 0.5}], "coat", n=6)
            S.loft("tarsus", [(0.0, yy, 3.4), (0.5, yy, 1.9), (1.0, yy, 0.5)], [0.42, 0.4, 0.38], [0.42, 0.4, 0.38], X,
                   [{f"shin_{sd}": 0.4, f"tarsus_{sd}": 0.6}, {f"tarsus_{sd}": 1.0}, {f"tarsus_{sd}": 0.5, f"toes_{sd}": 0.5}], "leg", n=6)
            ball = Vector((1.0, yy, 0.3))
            for yaw, Lt in ((-26, 2.6), (0, 3.1), (26, 2.6)):
                dd = Quaternion(Z, math.radians(yaw)) @ X
                S.loft("toe", [ball, ball + dd * (Lt * 0.5), ball + dd * Lt], [0.3, 0.25, 0], [0.26, 0.22, 0], Z, f"toes_{sd}", "leg", n=5)
            S.loft("toe", [ball, ball + Vector((-0.9, 0, 0)), ball + Vector((-1.7, 0, 0))], [0.28, 0.22, 0], [0.25, 0.2, 0], Z, f"toes_{sd}", "leg", n=5)
            # the wing: a plate spread along its span (rest), its chord along X, two bones blended at the wrist
            ys = W["ys"]; pts, rx, ry, ws = [], [], [], []
            for i, yv in enumerate(ys):
                le, te = W["le"][i], W["te"][i]
                pts.append((0.5 * (le + te), yv * y, W["z"])); rx.append(max(0.5 * (le - te), 0.0) if i < len(ys) - 1 else 0.0)
                ry.append(0.42 if yv < 14 else 0.32 - 0.02 * i)
                a = sstep(W["wrist"] - 1.5, W["wrist"] + 1.5, np.array([yv]))[0]
                ws.append({f"wing_{sd}": 1.0 - a, f"wing2_{sd}": a} if 0 < a < 1 else ({f"wing_{sd}": 1.0} if a <= 0 else {f"wing2_{sd}": 1.0}))
            S.loft("wing", pts, rx, ry, Z, ws, "wing", n=8)
        tp = [(-5.4, 0, 12.4), (-9.0, 0, 11.9), (-13.2, 0, 11.2), (-17.6, 0, 10.4)]
        S.loft("tail", tp, [2.2, 3.0, 3.8, 4.4], [0.9, 0.55, 0.42, 0.35], Z,
               [{"pelvis": 0.5, "tail_01": 0.5}, {"tail_01": 1.0}, {"tail_01": 1.0}, {"tail_01": 1.0}], "tail", n=8)
    S.parts_fn = parts
    S.coats = {"Feral": paint_pigeon_feral, "White": paint_pigeon_white, "Chequer": paint_pigeon_chequer}
    S.anim = dict(neck=[("neck_01", 0.35), ("neck_02", 0.3), ("head", 0.35)], look=35, look_pitch=-3, look_ramp=0.1, tilt=18,
                  breaths=4, breath_z=0.08, breath_pitch=0.8, ears=[], ear_flick=0, tail=["tail_01"], tail_swish=3,
                  graze=dict(pre={"pelvis": 22, "spine_01": 8}, neck=[("neck_01", 0.6), ("neck_02", 0.4)], head_deg=70, between=0.55),
                  graze_z=0.3, peck=True, chew=0, chews=0, graze_yaw=0,
                  walk=dict(T=0.5, v=34, bob=0.3, nod=0, roll=2.0, tail=3, headbob=True, phase={"leg_l": 0.0, "leg_r": 0.5},
                            gait={"leg": dict(duty=0.6, height=1.6, tilt=45, fold=35)}),
                  run=dict(T=0.3, v=110, bob=0.5, nod=0, roll=3.0, tail=4, phase={"leg_l": 0.0, "leg_r": 0.5},
                           gait={"leg": dict(duty=0.45, height=2.2, tilt=55, fold=40)}),
                  flee=dict(T=0.26, v=140, bob=0.6, nod=0, roll=3.0, tail=4, phase={"leg_l": 0.0, "leg_r": 0.5},
                            gait={"leg": dict(duty=0.42, height=2.4, tilt=55, fold=40)}))
    S.wingdef = W
    return S


def wing_quats():
    """the wings folded along the sides (their reference pose is spread): the span back along the body, the plate hanging from the
    shoulder with its leading edge up and its top facing in, leaning out 9 degrees at its lower edge, its tip 9 degrees down"""
    out = {}
    for sd, y in SIDES:
        a = Vector((0.0, -math.sin(math.radians(9)) * y, math.cos(math.radians(9))))        # where the leading edge (+X) goes
        b = Vector((-math.cos(math.radians(9)), 0.0, -math.sin(math.radians(9)))) * y         # where the span (+Y) goes
        b = (b - a * a.dot(b)).normalized(); c = a.cross(b)
        out[sd] = Matrix((a, b, c)).transposed().to_quaternion()
    return out


WING_FOLD = wing_quats()


def wings_folded(rig, P):
    for sd, y in SIDES: addrot(rig, P, f"wing_{sd}", WING_FOLD[sd])


def wings_flap(rig, P, ang, hand, sweep=0.0, k=1.0):
    """the wings spread (k: 0 folded, 1 spread), raised by ang degrees (negative: down), the hand by hand more, swept back by sweep"""
    for sd, y in SIDES:
        q = Quaternion(X, math.radians(ang) * y)
        if k < 1.0: q = WING_FOLD[sd].slerp(q, k)
        addrot(rig, P, f"wing_{sd}", q)
        addrot(rig, P, f"wing2_{sd}", Quaternion(Z, math.radians(sweep) * y) @ Quaternion(X, math.radians(hand) * y))


def pigeon_tuck(rig, P, k):
    """the legs drawn up under the tail (k 0..1)"""
    for lg in rig.S.legs:
        E0 = rig.t0[lg["bones"][3]].copy()
        P["feet"][lg["id"]] = (E0 + Vector((-4.2 * k, 0, 5.4 * k)), 75.0 * k, 25.0 * k)


# ================================================================================================ the dogs and the cat
HOUND = dict(name="Hound", family="Dog", H=60.0, L=66.0, res=0.85, tris=3500, depth=0.52, cw=18.0, waist=0.6, tuck=0.2, hw=15.0,
             croup=0.99, neck_len=26.0, neck_ang=55.0, neck_r=6.2, skull=(15.0, 11.0, 10.5), muzzle_len=11.5, muzzle_r=3.9, muzzle_drop=1.5,
             r_up=5.2, r_fore=2.5, r_wrist=2.6, r_past=2.1, paw=(3.6, 2.4, 1.9), thigh=(6.0, 5.2, 12.0), r_gas=3.0, r_hock=2.4, r_meta=2.0,
             ear="drop", ear_len=12.0, ear_w=6.5, tail="sabre", tail_len=36.0, tail_r=(2.0, 0.6), tail_a=(25.0, 45.0),
             eye_r=1.35, tex=1024, coats=["Tricolour"])
MASTIFF = dict(name="Mastiff", family="Dog", H=72.0, L=80.0, res=1.0, tris=3800, depth=0.5, cw=32.0, waist=0.82, tuck=0.07, hw=26.0,
               croup=0.97, neck_len=25.0, neck_ang=50.0, neck_r=11.5, skull=(22.0, 25.0, 19.0), muzzle_len=8.0, muzzle_r=7.0, muzzle_drop=1.5,
               r_up=8.5, r_fore=4.4, r_wrist=4.4, r_past=3.7, paw=(5.0, 4.0, 2.6), thigh=(9.0, 8.5, 16.0), r_gas=5.2, r_hock=4.0, r_meta=3.5, front_y=0.37,
               ear="drop", ear_len=10.0, ear_w=8.0, tail="hang", tail_len=34.0, tail_r=(3.3, 1.2), tail_a=(-72.0, 14.0),
               eye_r=1.5, tex=1024, dewlap=True, muzzle_w=1.15, nose_r=0.4, coats=["Fawn"])
TERRIER = dict(name="Terrier", family="Dog", H=30.0, L=33.0, res=0.42, tris=3000, depth=0.48, cw=11.0, waist=0.72, tuck=0.12, hw=10.0,
               croup=1.0, neck_len=10.5, neck_ang=58.0, neck_r=3.8, skull=(9.0, 7.6, 7.2), muzzle_len=5.4, muzzle_r=2.4, muzzle_drop=0.6,
               r_up=2.8, r_fore=1.5, r_wrist=1.6, r_past=1.3, paw=(2.2, 1.5, 1.1), thigh=(3.2, 3.2, 6.2), r_gas=1.9, r_hock=1.5, r_meta=1.25,
               ear="fold", ear_len=4.8, ear_w=3.6, tail="carrot", tail_len=11.0, tail_r=(1.5, 0.7), tail_a=(65.0, 10.0),
               eye_r=0.85, tex=512, coats=["Patched"])
SHEEPDOG = dict(name="Sheepdog", family="Dog", H=56.0, L=60.0, res=0.8, tris=4200, depth=0.56, cw=27.0, waist=0.92, tuck=0.02, hw=25.0,
                croup=1.04, neck_len=18.0, neck_ang=52.0, neck_r=10.5, skull=(17.0, 16.0, 15.0), muzzle_len=8.0, muzzle_r=5.6, muzzle_drop=1.2,
                r_up=7.0, r_fore=4.6, r_wrist=4.6, r_past=4.2, paw=(4.4, 3.7, 2.4), thigh=(8.0, 8.0, 15.0), r_gas=5.5, r_hock=4.6, r_meta=4.2,
                ear="drop", ear_len=8.0, ear_w=6.5, tail="bob", tail_len=7.0, tail_r=(4.0, 2.5), tail_a=(10.0, 0.0),
                eye_r=1.0, tex=1024, shaggy=True, coats=["Grey"])
CAT = dict(name="Cat", family="Cat", H=25.0, L=33.0, res=0.3, tris=3000, depth=0.47, cw=11.5, waist=0.82, tuck=0.08, hw=10.5,
           croup=1.06, neck_len=7.0, neck_ang=52.0, neck_r=3.8, skull=(7.8, 8.4, 7.2), muzzle_len=2.2, muzzle_r=2.1, muzzle_drop=0.4,
           r_up=2.4, r_fore=1.3, r_wrist=1.3, r_past=1.1, paw=(1.7, 1.45, 1.0), thigh=(2.9, 3.0, 6.2), r_gas=1.8, r_hock=1.3, r_meta=1.1,
           ear="prick", ear_len=4.6, ear_w=5.6, tail="cat", tail_len=27.0, tail_r=(1.6, 1.0), tail_a=(-30.0, 75.0),
           eye_r=1.15, tex=512, coats=["Tabby", "Black", "Ginger"])
DOGS = [HOUND, MASTIFF, TERRIER, SHEEPDOG]


def front_names(): return ["upperarm", "forearm", "wrist", "paw_front"]


def rear_names(): return ["thigh", "shin", "hock", "paw_rear"]


def tail_curve(root, n, length, a0, bend):
    """points of a tail from its root: starting a0 degrees above straight back, turning up by bend degrees along it"""
    pts = [Vector(root)]; step = length / (n - 1)
    for i in range(1, n):
        a = math.radians(a0 + bend * (i - 0.5) / (n - 1))
        pts.append(pts[-1] + Vector((-math.cos(a), 0.0, math.sin(a))) * step)
    return pts


def quad(p):
    """a dog or a cat from its proportions: withers height H, body length L (point of the shoulder to the buttock)"""
    H, L = p["H"], p["L"]
    S = FA.Spec(p["name"], res=p["res"], body_tris=p["tris"], sole_band=max(0.15, 0.006 * H),
                rigid=(p["paw"][2] * 1.4, p["paw"][0] * 1.25))
    S.family = p["family"]; S.tex_res = p["tex"]; S.eyes = []; S.p = p
    cw, hw = p["cw"], p["hw"]
    sl, sw, sh = p["skull"]
    zbr = H * (1.0 - p["depth"])                                   # the brisket's underside
    top = 0.95 * H
    # ---- bones
    S.bone("root", None, (0, 0, 0), (0, 0, 0.25 * H))
    pel_h = Vector((-0.46 * L, 0, 0.9 * H * p["croup"])); pel_t = Vector((-0.08 * L, 0, 0.92 * H))
    S.bone("pelvis", "root", pel_h, pel_t)
    S.bone("spine_01", "pelvis", pel_t, (0.26 * L, 0, 0.93 * H))
    S.bone("spine_02", "spine_01", (0.26 * L, 0, 0.93 * H), (0.42 * L, 0, 0.95 * H))
    nb = Vector((0.37 * L, 0, 0.76 * H)); na = math.radians(p["neck_ang"])
    N = nb + Vector((math.cos(na), 0, math.sin(na))) * p["neck_len"]
    nm = (nb + N) * 0.5
    S.bone("neck_01", "spine_02", nb, nm); S.bone("neck_02", "neck_01", nm, N)
    Cs = N + Vector((0.36 * sl, 0, 0.1 * sh))
    stop = Cs + Vector((0.4 * sl, 0, -0.08 * sh))
    nose = stop + Vector((p["muzzle_len"], 0, -p["muzzle_drop"] - 0.12 * sh))
    mr = p["muzzle_r"]
    S.bone("head", "neck_02", N, nose)
    S.bone("jaw", "head", Cs + Vector((-0.05 * sl, 0, -0.22 * sh)), nose + Vector((-mr, 0, -0.85 * mr)))
    ear_roots = {}
    for sd, y in SIDES:
        if p["ear"] == "prick":
            r0 = Cs + Vector((-0.02 * sl, 0.28 * sw * y, 0.36 * sh)); tip = r0 + Vector((0.6, 0.18 * p["ear_len"] * y, p["ear_len"]))
        elif p["ear"] == "fold":
            r0 = Cs + Vector((-0.02 * sl, 0.33 * sw * y, 0.36 * sh)); tip = r0 + Vector((0.45 * p["ear_len"], 0.2 * p["ear_len"] * y, 0.15 * p["ear_len"]))
        else:
            r0 = Cs + Vector((-0.1 * sl, 0.47 * sw * y, 0.32 * sh)); tip = r0 + Vector((0.12 * p["ear_len"], 0.3 * p["ear_len"] * y, -p["ear_len"]))
        ear_roots[sd] = (r0, tip)
        S.bone(f"ear_{sd}", "head", r0, tip)
    tail_root = Vector((-0.5 * L, 0, 0.86 * H * p["croup"]))
    nt = 4 if S.family == "Cat" else 3
    tp = tail_curve(tail_root, nt * 2 + 1, p["tail_len"], p["tail_a"][0], p["tail_a"][1])
    tails = [f"tail_{i + 1:02d}" for i in range(nt)]
    for i, b in enumerate(tails): S.bone(b, "pelvis" if i == 0 else tails[i - 1], tp[2 * i], tp[2 * i + 2])
    # ---- the trunk
    S.ell((0.22 * L, 0, 0.5 * (top + zbr)), (0.27 * L, cw * 0.5, 0.5 * (top - zbr)), "spine_02", rot=(4, 0, 0))
    rw = min(cw * 0.4, 0.12 * H)
    S.ball((0.3 * L, 0, H - rw), rw, "spine_02")                                       # the withers
    S.ball((0.39 * L, 0, 0.72 * H), cw * 0.44, "spine_02")                              # the forechest
    zlb = zbr + p["tuck"] * H
    S.ell((-0.12 * L, 0, 0.5 * (0.93 * H + zlb)), (0.24 * L, cw * 0.5 * p["waist"], 0.5 * (0.93 * H - zlb)), "spine_01")
    zr_top = 0.93 * H * p["croup"]
    S.ell((-0.35 * L, 0, zr_top - 0.17 * H), (0.17 * L, hw * 0.5, 0.17 * H), "pelvis")
    # ---- the neck and head
    S.cap(nb + Vector((-0.02 * L, 0, -0.04 * H)), nm, p["neck_r"], "neck_01")
    S.cap(nm, N + Vector((0.1 * sl, 0, 0)), p["neck_r"] * 0.86, "neck_02")
    S.ell(Cs, (sl * 0.5, sw * 0.5, sh * 0.5), "head")
    S.cap(stop + Vector((-0.2 * sl, 0, -0.2 * sh)), nose + Vector((-mr * 0.95, 0, -0.1 * mr)), mr, "head")
    S.ell((stop + nose) * 0.5 + Vector((-0.1 * p["muzzle_len"], 0, -0.45 * mr)), (0.42 * p["muzzle_len"], p.get("muzzle_w", 0.82) * mr, 1.05 * mr), "head")
    S.ball(nose + Vector((-mr * 0.42, 0, 0.12 * mr)), mr * p.get("nose_r", 0.5), "head", "nose", s=3.0)
    S.cap(Cs + Vector((0.1 * sl, 0, -0.3 * sh)), nose + Vector((-mr * 0.95, 0, -0.85 * mr)), mr * 0.68, "jaw")
    for sd, y in SIDES:
        S.ball(Cs + Vector((0.08 * sl, 0.3 * sw * y, -0.16 * sh)), (0.36 if S.family == "Cat" else 0.22) * sw, "head")
    if p.get("dewlap"):
        S.ell(N + Vector((0.05 * sl, 0, -0.45 * sh)), (0.35 * sl, 0.3 * sw, 0.25 * sh), "neck_02")
    # ---- the legs
    yf, yr = cw * p.get("front_y", 0.3), hw * 0.33
    for sd, y in SIDES:
        toe = 0.075 * H if S.family == "Dog" else 0.07 * H
        Pf = S.leg("front", sd, yf * y, [(0.40 * L, 0.70 * H), (0.25 * L, 0.45 * H), (0.335 * L, 0.14 * H), (0.355 * L, 0.045 * H),
                                         (0.355 * L + toe, 0.0)], "spine_02", front_names(), 1)
        Pr = S.leg("rear", sd, yr * y, [(-0.34 * L, 0.8 * H), (-0.2 * L, 0.52 * H), (-0.42 * L, 0.23 * H), (-0.4 * L, 0.045 * H),
                                        (-0.4 * L + toe, 0.0)], "pelvis", rear_names(), -1)
        quad_leg_blobs(S, p, Pf, True, sd)
        quad_leg_blobs(S, p, Pr, False, sd)
    S.stop_x = float(stop.x)
    if p.get("shaggy"): shag(S, p)
    S.dims = dict(H=H, L=L, Cs=np.array(Cs), stop_x=float(stop.x), nose=np.array(nose), skull=(sl, sw, sh), zbr=zbr,
                  nose_c=np.array(nose + Vector((-mr * 0.42, 0, 0.12 * mr))), nose_r=mr * p.get("nose_r", 0.5),
                  tail_root=np.array(tail_root), tail_len=p["tail_len"])

    def parts(S):
        S.eyes = []
        for sd, y in SIDES:
            # the eyes: forward and out (a cat's more forward), set into the skin
            d = (Vector((0.8, 0.55 * y, 0.08)) if S.family == "Cat" else Vector((0.62, 0.75 * y, 0.12))).normalized()
            c0 = Cs + Vector((0.34 * sl, 0.25 * sw * y, 0.08 * sh)) if S.family == "Cat" else Cs + Vector((0.32 * sl, 0.3 * sw * y, 0.1 * sh))
            c = S.snap(c0, d, p["eye_r"] * 0.45)
            S.sphere("eye", c, p["eye_r"], "head", "eye", axis=d, n=10, m=6); S.eyes.append((np.array(c), np.array(d), p["eye_r"]))
            r0, tip = ear_roots[sd]; Le, We = p["ear_len"], p["ear_w"]
            if p["ear"] == "prick":
                pts = [r0 + Vector((0, 0, -0.6)), r0 + (tip - r0) * 0.45, tip]
                S.loft("ear", pts, [We * 0.5, We * 0.3, 0.0], [0.45, 0.32, 0.0], (1.0, 0.0, 0.0),
                       [{"head": 0.5, f"ear_{sd}": 0.5}, {f"ear_{sd}": 1.0}, {f"ear_{sd}": 1.0}], "ear", n=6)
            elif p["ear"] == "fold":
                pts = [r0 + Vector((0, 0, -0.4)), r0 + Vector((0.1 * Le, 0.1 * Le * y, 0.35 * Le)), r0 + Vector((0.42 * Le, 0.18 * Le * y, 0.38 * Le)), tip + Vector((0.12 * Le, 0.05 * Le * y, -0.1 * Le))]
                S.loft("ear", pts, [We * 0.5, We * 0.46, We * 0.36, 0.0], [0.38, 0.32, 0.3, 0.0], (0.0, float(y), 0.35),
                       [{"head": 0.5, f"ear_{sd}": 0.5}, {f"ear_{sd}": 1.0}, {f"ear_{sd}": 1.0}, {f"ear_{sd}": 1.0}], "ear", n=6)
            else:
                pts = [r0 + Vector((0, -0.05 * Le * y, 0.08 * Le)), r0 + Vector((0.04 * Le, 0.16 * Le * y, -0.08 * Le)),
                       r0 + Vector((0.08 * Le, 0.27 * Le * y, -0.5 * Le)), tip]
                S.loft("ear", pts, [We * 0.32, We * 0.5, We * 0.46, We * 0.18], [0.55, 0.5, 0.45, 0.3], (0.0, float(y), 0.0),
                       [{"head": 0.6, f"ear_{sd}": 0.4}, {f"ear_{sd}": 1.0}, {f"ear_{sd}": 1.0}, {f"ear_{sd}": 1.0}], "ear", n=7)
        r0, r1 = p["tail_r"]
        rr = [r0 + (r1 - r0) * i / (len(tp) - 1) for i in range(len(tp))]; rr[-1] = 0.0
        if p["tail"] == "bob": rr[-1] = r1 * 0.6
        S.loft("tail", tp, rr, rr, X, S.chain_w(tp, tails), "tail", n=8)
    S.parts_fn = parts
    S.coats = {c: PAINTERS[(p["name"], c)] for c in p["coats"]}
    fam_anim(S, p)
    return S


def quad_leg_blobs(S, p, P, front, sd):
    n = [f"{x}_{sd}" for x in (front_names() if front else rear_names())]
    pl, pw, ph = p["paw"]
    if front:
        d = P[1] - P[0]
        S.cap(P[0], P[1], p["r_up"], n[0])
        S.ball(P[1], p["r_fore"] * 1.2, n[1])                                       # the elbow
        S.cap(P[1], P[2], p["r_fore"], n[1], s=2.5)
        S.ball(P[2], p["r_wrist"], n[2], s=3.0)
        S.cap(P[2], P[3] + Vector((0, 0, ph * 0.5)), p["r_past"], n[2], s=3.0)
    else:
        d = P[0] - P[1]
        pitch = math.degrees(math.atan2(d.x, d.z))
        S.ell((P[0] + P[1]) * 0.5 + Vector((0.02 * p["L"], 0, 0)), p["thigh"], n[0], rot=(pitch, 0, 0))
        S.ball(P[1], p["r_gas"] * 1.15, n[1])                                       # the stifle
        S.cap(P[1], P[2], p["r_gas"], n[1], s=2.5)
        S.ball(P[2], p["r_hock"], n[2], s=3.0)                                      # the hock
        S.cap(P[2], P[3] + Vector((0, 0, ph * 0.5)), p["r_meta"], n[2], s=3.0)
    S.ell(Vector((P[3].x + pl * 0.45, P[3].y, ph)), (pl, pw, ph), n[3], s=3.0)      # the paw


def shag(S, p):
    """a shaggy coat: lumps of fur over the trunk, neck, head and legs (balls on the shapes' surfaces), and fringes hanging from the
    belly and the legs"""
    rng = np.random.default_rng(25)
    base = [b for b in S.blobs if b["mat"] == "coat" and not b["bone"].startswith("paw") and not (b["bone"] in ("head", "jaw") and b["co"].x > S.stop_x - 2.0)]
    H = p["H"]
    for b in base:
        k = 14 if b["bone"] in ("spine_01", "spine_02", "pelvis") else 6
        R = np.array(b["q"].to_matrix())
        for _ in range(k):
            u = rng.normal(size=3); u /= np.linalg.norm(u)
            if b["type"] == 'ELLIPSOID': loc = (np.array(b["size"]) * FA.K(b["s"]) * b["R"]) * u
            elif b["type"] == 'CAPSULE': loc = np.array([b["size"][0] * (rng.random() * 2 - 1), 0, 0]) + u * FA.K(b["s"]) * b["R"]
            else: loc = u * FA.K(b["s"]) * b["R"]
            c = np.array(b["co"]) + R @ loc * 0.92
            if c[2] < 0.12 * H: continue
            S.ball(tuple(c), H * rng.uniform(0.035, 0.06), b["bone"])
    for x in np.linspace(-0.32, 0.28, 9):                                            # the belly's fringe
        for y in (-0.25, 0.0, 0.25):
            S.ball((x * p["L"], y * p["cw"], H * (1.0 - p["depth"]) + 0.02 * H), H * 0.07, "spine_01" if x > -0.1 else "pelvis")


def fam_anim(S, p):
    H = p["H"]; cat = S.family == "Cat"
    tails = [f"tail_{i + 1:02d}" for i in range(4 if cat else 3)]
    walkT = {"Hound": 0.6, "Mastiff": 0.7, "Terrier": 0.42, "Sheepdog": 0.62, "Cat": 0.7}[p["name"]]
    walkV = {"Hound": 120, "Mastiff": 115, "Terrier": 72, "Sheepdog": 110, "Cat": 55}[p["name"]]
    runT = {"Hound": 0.4, "Mastiff": 0.5, "Terrier": 0.32, "Sheepdog": 0.46, "Cat": 0.34}[p["name"]]
    runV = {"Hound": 700, "Mastiff": 500, "Terrier": 330, "Sheepdog": 520, "Cat": 380}[p["name"]]
    lat = {"rear_l": 0.0, "front_l": 0.25, "rear_r": 0.5, "front_r": 0.75}
    gal = {"rear_l": 0.0, "rear_r": 0.12, "front_r": 0.55, "front_l": 0.67}
    S.anim = dict(neck=[("neck_01", 0.35), ("neck_02", 0.3), ("head", 0.35)], look=32, look_pitch=-5, breaths=3, breath_z=0.006 * H,
                  breath_pitch=0.6, ears=["ear_l", "ear_r"], ear_flick=12 if p["ear"] == "drop" else 22, tail=tails, tail_swish=0,
                  graze=dict(pre={"spine_02": 10}, neck=[("neck_01", 0.55), ("neck_02", 0.45)], head_deg=72), graze_z=0.04 * H,
                  chew=0, chews=0, graze_yaw=0,
                  walk=dict(T=walkT, v=walkV, bob=0.006 * H, nod=3, roll=1.2, tail=0, phase=lat,
                            gait={"front": dict(duty=0.56, height=0.1 * H, tilt=45, fold=35), "rear": dict(duty=0.56, height=0.09 * H, tilt=40, fold=30)}),
                  run=dict(T=runT, v=runV, bob=0.0, nod=0, roll=0.5, tail=0, phase=gal, flex=7.0, rise=0.03 * H,
                           gait={"front": dict(duty=0.3, height=0.2 * H, tilt=70, fold=70), "rear": dict(duty=0.3, height=0.18 * H, tilt=60, fold=55)}),
                  flee=dict(T=runT * 0.9, v=runV * 1.2, bob=0.0, nod=0, roll=0.5, tail=0, phase=gal, flex=8.0, rise=0.025 * H, crouch=0.05 * H,
                            gait={"front": dict(duty=0.28, height=0.2 * H, tilt=70, fold=70), "rear": dict(duty=0.28, height=0.18 * H, tilt=60, fold=55)}))
    S.anim["sniff_drop"] = 0.16 * H
    S.anim["ear_back"] = 50.0 if p["ear"] == "drop" else -55.0                     # (a hanging ear's tip goes back with +pitch, an upright one's with -)


# ================================================================================================ the coats (painters)
class Ctx:
    def __init__(self, S, P, N, W, names, tag, part):
        self.S, self.P, self.N, self.W, self.names, self.tag, self.part = S, P, N, W, names, tag, part
        self.bi = {n: i for i, n in enumerate(names)}
        self.n = len(P)

    def share(self, *bones):
        ix = [self.bi[b] for b in bones if b in self.bi]
        return self.W[:, ix].sum(1) if ix else np.zeros(self.n)

    def prefix(self, *pre):
        ix = [i for n, i in self.bi.items() if n.startswith(pre)]
        return self.W[:, ix].sum(1) if ix else np.zeros(self.n)

    def fill(self, h): return np.tile(hexc(h), (self.n, 1))


def paint_eyes(c, col, iris, pupil="round", pr=0.42, rim=None):
    m = c.tag == "eye"
    if not m.any() or not c.S.eyes: return col
    P = c.P[m]
    cs = np.array([e[0] for e in c.S.eyes]); ax = np.array([e[1] for e in c.S.eyes]); rs = np.array([e[2] for e in c.S.eyes])
    k = ((P[:, None, :] - cs[None]) ** 2).sum(2).argmin(1)
    d = (P - cs[k]) / rs[k][:, None]; a = ax[k]
    f = (d * a).sum(1)
    up = np.array([0.0, 0.0, 1.0])[None] - a * a[:, 2:3]; up /= np.linalg.norm(up, axis=1)[:, None]
    side = np.cross(a, up)
    u = (d * side).sum(1); v = (d * up).sum(1); rr = np.sqrt(u * u + v * v)
    out = np.tile(hexc(rim or "#15110F"), (len(P), 1))
    ir = (f > 0.25) & (rr < 0.88)
    irc = mix(np.tile(hexc(iris), (len(P), 1)), np.tile(hexc(iris) * 0.55, (len(P), 1)), sstep(0.55, 0.88, rr))
    out[ir] = irc[ir]
    pup = (f > 0.25) & ((np.abs(u) < 0.12) & (np.abs(v) < 0.78) if pupil == "slit" else (rr < pr))
    out[pup] = hexc("#050404")
    hl = (f > 0.25) & ((u - 0.28) ** 2 + (v - 0.3) ** 2 < 0.13 ** 2)
    out[hl] = hexc("#E8E8E8")
    col = col.copy(); col[m] = out
    return col


def fur(c, col, amt, freq=0.9, seed=3, aniso=(1.0, 1.0, 0.35)):
    """hair's streaks: brightness by a noise stretched along the hair (down the body)"""
    n = FA.noise3(c.P * np.array(aniso), freq, seed)
    return np.clip(col * (1.0 + amt * n)[:, None], 0, 1)


def pigeon_wing_f(c):
    """each wing texel's share of the chord from the leading edge (0) to the trailing (1), and its span |y| (rest)"""
    W = PIGEON_WING; ay = np.abs(c.P[:, 1])
    le = np.interp(ay, W["ys"], W["le"]); te = np.interp(ay, W["ys"], W["te"])
    return np.clip((le - c.P[:, 0]) / np.maximum(le - te, 0.3), 0, 1), ay


def paint_pigeon(c, body, head, irid, wing, bars, prim, tail, band, belly, beak="#3B3735", cere="#ECE8E0", eye="#D9781E",
                 chequer=None, irid_amt=1.0):
    col = c.fill(body)
    P, N = c.P, c.N
    col = mix(col, np.tile(hexc(belly), (c.n, 1)), sstep(-0.2, -0.7, N[:, 2]) * sstep(10.0, 7.0, P[:, 2]))
    col = mix(col, np.tile(hexc(head), (c.n, 1)), c.share("head"))
    neck = c.share("neck_01", "neck_02") * sstep(13.0, 15.0, P[:, 2]) * sstep(20.5, 19.0, P[:, 2])
    ph = 0.5 + 0.5 * np.sin(1.1 * P[:, 2] + 2.2 * np.arctan2(P[:, 1], P[:, 0] - 8.5) + 0.8 * FA.noise3(P, 0.9, 7))
    ir = mix(np.tile(hexc(irid[0]), (c.n, 1)), np.tile(hexc(irid[1]), (c.n, 1)), ph)
    col = mix(col, ir, neck * irid_amt)
    col = fur(c, col, 0.05, 1.2, 11, (1, 1, 1))
    # the wings: bars across the arm, the primaries dark
    m = c.tag == "wing"
    if m.any():
        f, ay = pigeon_wing_f(c)
        wc = np.tile(hexc(wing), (c.n, 1))
        arm = (ay > 6.0) & (ay < PIGEON_WING["wrist"] + 0.6)
        if chequer:
            # (the chequer: rows of dark, rounded marks, each row offset by half a mark, their edges broken by noise)
            row = np.floor(f * 6.0)
            u = (ay / 2.0 + 0.5 * row) % 1.0; v = (f * 6.0) % 1.0
            mk = sstep(0.36, 0.22, np.hypot(u - 0.5, (v - 0.5) * 0.8) + 0.06 * FA.noise3(c.P, 2.0, 17))
            wc = mix(wc, np.tile(hexc(chequer), (c.n, 1)), mk * arm * (f < 0.85) * 0.9)
        else:
            bar = arm & (((f > 0.44) & (f < 0.53)) | ((f > 0.66) & (f < 0.76)))
            wc[bar] = hexc(bars)
        wc = mix(wc, np.tile(hexc(prim), (c.n, 1)), sstep(PIGEON_WING["wrist"] + 0.5, PIGEON_WING["wrist"] + 3.0, ay))
        wc = mix(wc, wc * 0.8, sstep(0.82, 0.98, f))
        col[m] = fur(c, wc, 0.04, 1.6, 5, (1, 1, 1))[m]
    m = c.tag == "tail"
    if m.any():
        tc = mix(np.tile(hexc(tail), (c.n, 1)), np.tile(hexc(band), (c.n, 1)), sstep(-14.8, -15.6, P[:, 0]))
        col[m] = tc[m]
    for t, h in (("beak", beak), ("cere", cere), ("leg", "#C4544B")):
        col[c.tag == t] = hexc(h)
    # (the toes' claws dark)
    claw = (c.tag == "leg") & (P[:, 2] < 0.6) & ((P[:, 0] > 3.2) | (P[:, 0] < -0.4))
    col[claw] = hexc("#2A2422")
    return paint_eyes(c, col, eye, "round", 0.38, rim="#C9B8A0")


def paint_pigeon_feral(c):
    return paint_pigeon(c, "#8E97A5", "#5A6271", ("#3C7E62", "#7C4D8E"), "#9CA4B1", "#25282E", "#474C55", "#7F8897", "#2A2D33", "#A3AAB5")


def paint_pigeon_white(c):
    return paint_pigeon(c, "#EEECE6", "#F2F0EA", ("#E6E6DC", "#EAE4EA"), "#F1EFEA", "#F1EFEA", "#E4E2DC", "#EEECE6", "#E6E4DE", "#F4F2EE",
                        beak="#D8B9A8", cere="#F6F4EF", eye="#3A2216", irid_amt=0.35)


def paint_pigeon_chequer(c):
    return paint_pigeon(c, "#525966", "#3B414B", ("#2F7A5C", "#6E3E86"), "#6E7683", "#2C3038", "#2E323A", "#4B525E", "#1F2228", "#5F6774",
                        chequer="#2B2F37", eye="#D96A1A")


def quad_masks(c):
    """the places a coat's patterns are laid by: shares 0..1 at each texel"""
    S = c.S; d = S.dims; H, L = d["H"], d["L"]; P, N = c.P, c.N
    head = c.share("head", "jaw")
    legs = c.prefix("upperarm", "forearm", "wrist", "paw_front", "thigh", "shin", "hock", "paw_rear")
    lower_leg = c.prefix("forearm", "wrist", "paw_front", "shin", "hock", "paw_rear") * sstep(0.5 * H, 0.35 * H, P[:, 2])
    belly = sstep(-0.15, -0.6, N[:, 2]) * sstep(0.85 * H, 0.65 * H, P[:, 2]) * (1.0 - head)
    chest = sstep(0.3 * L, 0.42 * L, P[:, 0]) * sstep(0.1, 0.5, N[:, 0]) * sstep(0.85 * H, 0.7 * H, P[:, 2]) * (1 - head)
    muzzle = head * sstep(d["stop_x"] - 1.0, d["stop_x"] + 0.5, P[:, 0])
    top = sstep(0.0, 0.5, N[:, 2])
    tailm = (c.part == "tail").astype(float)
    tail_t = np.clip(np.linalg.norm(P - d["tail_root"], axis=1) / max(d["tail_len"], 1.0), 0, 1) * tailm
    pads = (sstep(0.9, 0.4, P[:, 2]) * sstep(-0.4, -0.8, N[:, 2]) * c.prefix("paw")).clip(0, 1)
    return dict(head=head, legs=legs, lower_leg=lower_leg, belly=belly, chest=chest, muzzle=muzzle, top=top, tail=tailm, tail_t=tail_t, pads=pads)


def finish_quad(c, col, nose="#191514", iris="#3A2414", pupil="round", pads="#2B2421", claws=True):
    m = quad_masks(c)
    col = mix(col, np.tile(hexc(pads), (c.n, 1)), m["pads"])
    col[c.tag == "nose"] = hexc(nose)
    # (the nose's ball where another shape's field outweighs it: the leather painted by its distance from the ball's middle)
    d = c.S.dims
    col[(np.linalg.norm(c.P - d["nose_c"], axis=1) < d["nose_r"] * 1.2) & (c.P[:, 0] > d["nose_c"][0] - 0.2 * d["nose_r"]) & (m["head"] > 0.5)] = hexc(nose)
    return paint_eyes(c, col, iris, pupil, 0.42 if pupil == "round" else 0.0)


def paint_hound(c):
    m = quad_masks(c); d = c.S.dims; H, L = d["H"], d["L"]; P = c.P
    col = c.fill("#B5753A")
    nz = FA.noise3(P, 0.08, 21)
    saddle = sstep(0.62 * H, 0.72 * H, P[:, 2] + 2.5 * nz) * sstep(0.3 * L, 0.22 * L, P[:, 0]) * sstep(-0.47 * L, -0.4 * L, P[:, 0]) * (1 - m["head"])
    saddle = np.maximum(saddle * (1 - m["legs"] * 0.7), m["tail"] * (1 - sstep(0.62, 0.72, m["tail_t"])) * 0.9)
    col = mix(col, np.tile(hexc("#1E1A17"), (c.n, 1)), saddle)
    white = np.maximum.reduce([m["lower_leg"] * sstep(0.36 * H, 0.3 * H, P[:, 2] + 2 * nz), m["belly"], m["chest"],
                               m["muzzle"] * sstep(0.35 * d["skull"][1], 0.2 * d["skull"][1], np.abs(P[:, 1]) + 3.0 * np.clip(c.N[:, 2], 0, 1) * 0),
                               c.share("jaw") * 0.9,
                               m["head"] * sstep(0.12 * d["skull"][1], 0.06 * d["skull"][1], np.abs(P[:, 1])) * sstep(d["Cs"][2], d["Cs"][2] + 2, P[:, 2]),
                               m["tail"] * sstep(0.72, 0.8, m["tail_t"])])
    col = mix(col, np.tile(hexc("#EEEAE0"), (c.n, 1)), white)
    col = mix(col, np.tile(hexc("#8A5226"), (c.n, 1)), (c.part == "ear").astype(float) * 0.8)
    col = fur(c, col, 0.05, 0.5, 2)
    return finish_quad(c, col, iris="#4A2A14")


def paint_mastiff(c):
    m = quad_masks(c); d = c.S.dims; P = c.P
    col = c.fill("#C9A26C")
    col = mix(col, np.tile(hexc("#A9824E"), (c.n, 1)), m["top"] * 0.45 * (1 - m["head"]))
    eye_ring = np.zeros(c.n)
    for e in c.S.eyes: eye_ring = np.maximum(eye_ring, sstep(4.2, 2.4, np.linalg.norm(P - e[0], axis=1)))
    mz = m["head"] * sstep(d["stop_x"] - 4.0, d["stop_x"] - 1.0, P[:, 0])
    mask = np.maximum.reduce([mz, eye_ring * m["head"], (c.part == "ear").astype(float), c.share("jaw")])
    col = mix(col, np.tile(hexc("#231D19"), (c.n, 1)), mask)
    col = fur(c, col, 0.04, 0.45, 4)
    return finish_quad(c, col, iris="#7A4E26")


def paint_terrier(c):
    m = quad_masks(c); d = c.S.dims; H, L = d["H"], d["L"]; P = c.P
    col = c.fill("#EEECE7")
    sw = d["skull"][1]
    tan_head = m["head"] * sstep(0.12 * sw, 0.2 * sw, np.abs(P[:, 1])) * sstep(d["Cs"][2] - 1.2, d["Cs"][2], P[:, 2]) * sstep(d["stop_x"] + 1, d["stop_x"] - 0.5, P[:, 0])
    tan = np.maximum.reduce([tan_head, (c.part == "ear").astype(float)])
    blob = np.linalg.norm((P - np.array([-0.28 * L, 0, 0.9 * H])) * np.array([1.0, 0.8, 1.2]), axis=1) + 1.6 * FA.noise3(P, 0.4, 8)
    tan = np.maximum(tan, sstep(0.24 * L, 0.18 * L, blob) * (1 - m["legs"]) * (1 - m["belly"]))
    col = mix(col, np.tile(hexc("#9C5E2C"), (c.n, 1)), tan)
    col = mix(col, np.tile(hexc("#2A1E16"), (c.n, 1)), (c.part == "ear").astype(float) * sstep(0.6, 1.0, np.linalg.norm(P - d["Cs"], axis=1) / (d["skull"][2] + 4)) * 0.5)
    col = fur(c, col, 0.06, 1.0, 6)
    return finish_quad(c, col, iris="#2E1C10")


def paint_sheepdog(c):
    m = quad_masks(c); d = c.S.dims; H, L = d["H"], d["L"]; P = c.P
    col = c.fill("#E9E6DF")
    nz = FA.noise3(P, 0.07, 31)
    grey = sstep(-0.02 * L, -0.12 * L, P[:, 0] + 4.0 * nz) * sstep(0.42 * H, 0.55 * H, P[:, 2]) * (1 - m["head"])
    col = mix(col, np.tile(hexc("#7A7F88"), (c.n, 1)), grey)
    col = fur(c, col, 0.08, 0.7, 14, (1.0, 1.0, 0.18))
    col = fur(c, col, 0.04, 2.2, 15, (1.0, 1.0, 0.3))
    return finish_quad(c, col, iris="#2E2218", pads="#3A3330")


def cat_stripes(c, col, dark, amt):
    m = quad_masks(c); d = c.S.dims; H, L = d["H"], d["L"]; P, N = c.P, c.N
    nz = FA.noise3(P, 0.35, 41)
    body = (1 - m["head"]) * (1 - m["legs"]) * (1 - m["tail"]) * sstep(-0.5, 0.0, N[:, 2])
    s_body = sstep(0.45, 0.85, np.sin(2 * math.pi * P[:, 0] / (0.085 * L) + 1.6 * nz + 0.18 * np.abs(P[:, 1])))
    spine = sstep(0.22 * c.S.p["cw"], 0.08 * c.S.p["cw"], np.abs(P[:, 1])) * sstep(0.85 * H, 0.95 * H, P[:, 2]) * (1 - m["head"])
    s_leg = 0.7 * sstep(0.5, 0.9, np.sin(2 * math.pi * P[:, 2] / (0.13 * H) + nz)) * m["legs"] * sstep(-0.3, 0.3, N[:, 0] * 0 + np.abs(N[:, 1]) + N[:, 0])
    s_tail = sstep(0.2, 0.7, np.sin(2 * math.pi * m["tail_t"] * 7.0)) * m["tail"]
    s_head = sstep(0.3, 0.8, np.sin(2 * math.pi * P[:, 1] / 1.1)) * m["head"] * sstep(d["Cs"][2] + 0.5, d["Cs"][2] + 2.0, P[:, 2]) * sstep(d["stop_x"], d["stop_x"] - 1.5, P[:, 0])
    s_cheek = sstep(0.4, 0.8, np.sin(2 * math.pi * P[:, 2] / 1.0 + 0.5 * P[:, 0])) * m["head"] * sstep(0.25 * d["skull"][1], 0.38 * d["skull"][1], np.abs(P[:, 1])) * sstep(d["Cs"][2] + 0.5, d["Cs"][2] - 0.5, P[:, 2])
    tip = m["tail"] * sstep(0.88, 0.95, m["tail_t"])
    st = np.maximum.reduce([s_body * body, spine, s_leg, s_tail, s_head, s_cheek * 0.8, tip])
    return mix(col, np.tile(hexc(dark), (c.n, 1)), st * amt)


def paint_cat_tabby(c):
    m = quad_masks(c); P = c.P
    col = c.fill("#8E7B62")
    col = mix(col, np.tile(hexc("#CDBB9E"), (c.n, 1)), np.maximum(m["belly"], m["muzzle"] * 0.8))
    col = cat_stripes(c, col, "#3E3329", 0.72)
    col = mix(col, np.tile(hexc("#C9938A"), (c.n, 1)), (c.part == "ear").astype(float) * sstep(0.2, 0.6, c.N[:, 0]) * 0.8)
    col = fur(c, col, 0.07, 1.4, 9, (1, 1, 1))
    return finish_quad(c, col, nose="#A8665C", iris="#A6AE3A", pupil="slit", pads="#3A2A28")


def paint_cat_black(c):
    col = c.fill("#1D1B1A")
    col = mix(col, np.tile(hexc("#3A2E2C"), (c.n, 1)), (c.part == "ear").astype(float) * sstep(0.2, 0.6, c.N[:, 0]) * 0.7)
    col = fur(c, col, 0.1, 1.4, 9, (1, 1, 1))
    return finish_quad(c, col, nose="#2A2020", iris="#D9A62A", pupil="slit", pads="#2A2222")


def paint_cat_ginger(c):
    m = quad_masks(c); d = c.S.dims; H = d["H"]; P = c.P
    col = c.fill("#D8843A")
    col = cat_stripes(c, col, "#A8571C", 0.7)
    white = np.maximum.reduce([m["belly"], m["chest"], m["muzzle"] * sstep(d["Cs"][2] + 0.5, d["Cs"][2] - 0.6, P[:, 2] + 0.6 * np.abs(P[:, 1])),
                               m["lower_leg"] * sstep(0.2 * H, 0.14 * H, P[:, 2]), c.share("jaw")])
    col = mix(col, np.tile(hexc("#F1EDE6"), (c.n, 1)), white)
    col = mix(col, np.tile(hexc("#E0A49A"), (c.n, 1)), (c.part == "ear").astype(float) * sstep(0.2, 0.6, c.N[:, 0]) * 0.8)
    col = fur(c, col, 0.06, 1.4, 9, (1, 1, 1))
    return finish_quad(c, col, nose="#D69486", iris="#8DAA48", pupil="slit", pads="#C98E86")


PAINTERS = {("Hound", "Tricolour"): paint_hound, ("Mastiff", "Fawn"): paint_mastiff, ("Terrier", "Patched"): paint_terrier,
            ("Sheepdog", "Grey"): paint_sheepdog, ("Cat", "Tabby"): paint_cat_tabby, ("Cat", "Black"): paint_cat_black,
            ("Cat", "Ginger"): paint_cat_ginger}


# ================================================================================================ the mesh, its UVs and the bake
def make_mesh(S, G, arm, sc):
    me = bpy.data.meshes.new("SK_A25_" + S.name)
    me.from_pydata([tuple(v) for v in G["V"]], [], [tuple(t) for t in G["T"]]); me.update()
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); bm.to_mesh(me); bm.free()
    me.polygons.foreach_set("use_smooth", [True] * len(me.polygons)); me.update()
    ob = bpy.data.objects.new(me.name, me); sc.collection.objects.link(ob)
    for o in sc.objects: o.select_set(False)
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    me.uv_layers.new(name="UVMap")
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(60.0), island_margin=0.006, area_weight=0.0, correct_aspect=True, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    names, W = G["names"], G["W"]
    for n in names: ob.vertex_groups.new(name=n)
    for j, n in enumerate(names):
        vg = ob.vertex_groups[n]
        for i in np.nonzero(W[:, j] > 0)[0]: vg.add([int(i)], float(W[i, j]), 'REPLACE')
    ob.parent = arm; md = ob.modifiers.new("Armature", 'ARMATURE'); md.object = arm
    return ob


def bake(S, G, ob, painter, res):
    """the coat's colours at every texel: each triangle rasterised in the UV map, its texels' points, normals and skin weights at rest
    interpolated, the painter asked once for all of them; the islands then padded by 6 texels"""
    me = ob.data
    nl = len(me.loops)
    uv = np.empty(nl * 2); me.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 3, 2)
    lv = np.empty(nl, np.int64); me.loops.foreach_get("vertex_index", lv); tv = lv.reshape(-1, 3)
    vn = np.empty(len(me.vertices) * 3); me.vertex_normals.foreach_get("vector", vn); vn = vn.reshape(-1, 3)
    V, W = G["V"], G["W"]
    idx_l, bary_l, tri_l = [], [], []
    for ti in range(len(tv)):
        q = uv[ti] * res - 0.5
        x0, y0 = np.floor(q.min(0)).astype(int) - 1; x1, y1 = np.ceil(q.max(0)).astype(int) + 1
        x0, y0 = max(x0, 0), max(y0, 0); x1, y1 = min(x1, res - 1), min(y1, res - 1)
        if x1 < x0 or y1 < y0: continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        px = np.stack([xs.ravel(), ys.ravel()], 1).astype(float)
        a, b, cc = q
        den = (b[1] - cc[1]) * (a[0] - cc[0]) + (cc[0] - b[0]) * (a[1] - cc[1])
        if abs(den) < 1e-12: continue
        l0 = ((b[1] - cc[1]) * (px[:, 0] - cc[0]) + (cc[0] - b[0]) * (px[:, 1] - cc[1])) / den
        l1 = ((cc[1] - a[1]) * (px[:, 0] - cc[0]) + (a[0] - cc[0]) * (px[:, 1] - cc[1])) / den
        l2 = 1.0 - l0 - l1
        L = np.stack([l0, l1, l2], 1)
        # (a texel whose middle is within half a texel outside the triangle is still its own: no hairline gaps along edges)
        e = 0.7 / max(np.sqrt(abs(den)), 1e-6)
        ins = (L >= -e).all(1)
        if not ins.any(): continue
        L = np.clip(L[ins], 0, None); L /= L.sum(1)[:, None]
        idx_l.append((px[ins, 1].astype(np.int64) * res + px[ins, 0].astype(np.int64))); bary_l.append(L); tri_l.append(np.full(len(L), ti))
    idx = np.concatenate(idx_l); Lb = np.concatenate(bary_l); tri = np.concatenate(tri_l)
    vv = tv[tri]
    Pt = (V[vv] * Lb[:, :, None]).sum(1)
    Nt = (vn[vv] * Lb[:, :, None]).sum(1); Nt /= np.maximum(np.linalg.norm(Nt, axis=1), 1e-9)[:, None]
    Wt = (W[vv] * Lb[:, :, None]).sum(1)
    c = Ctx(S, Pt, Nt, Wt, G["names"], G["tags"][tri], G["part"][tri])
    col = np.clip(painter(c), 0.0, 1.0)
    img = np.zeros((res * res, 3)); have = np.zeros(res * res, bool)
    img[idx] = col; have[idx] = True
    img = img.reshape(res, res, 3); have = have.reshape(res, res)
    for _ in range(6):                                            # the islands padded
        acc = np.zeros_like(img); cnt = np.zeros((res, res))
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            sh = np.roll(np.roll(img, dy, 0), dx, 1); hv = np.roll(np.roll(have, dy, 0), dx, 1)
            acc += sh * hv[:, :, None]; cnt += hv
        new = (~have) & (cnt > 0)
        img[new] = acc[new] / cnt[new][:, None]; have = have | new
    img[~have] = img[have].mean(0)
    return img, float(len(np.unique(idx))) / (res * res)


def save_png(img, path):
    res = img.shape[0]
    im = bpy.data.images.new(os.path.basename(path), res, res, alpha=True)
    px = np.ones((res, res, 4), np.float32); px[:, :, :3] = img
    im.pixels.foreach_set(px.ravel()); im.filepath_raw = path; im.file_format = 'PNG'; im.save()
    return im


def coat_material(S, coat, im):
    m = bpy.data.materials.new(f"M_A25_{S.name}_{coat}")
    try:
        if m.node_tree is None: m.use_nodes = True
    except Exception: pass
    nt = m.node_tree
    bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    tx = nt.nodes.new("ShaderNodeTexImage"); tx.image = im
    nt.links.new(tx.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = 0.75
    nt.nodes.active = tx
    return m


# ================================================================================================ the clips
def wag(rig, P, A, t, amp, hz, lift=0.0):
    for i, b in enumerate(A["tail"]):
        addrot(rig, P, b, qrot(pitch=lift if i == 0 else 0.0, yaw=amp * (0.6 + 0.25 * i) * math.sin(2 * math.pi * hz * t - 0.8 * i)))


def ears_back(rig, P, A, k):
    for b in A["ears"]: addrot(rig, P, b, qrot(pitch=A.get("ear_back", 0.0) * k))


def pant(rig, P, t, amt):
    addrot(rig, P, "jaw", qrot(pitch=-amt * (0.7 + 0.3 * math.sin(2 * math.pi * 3.0 * t))))


def idle25(rig, S, t):
    A = S.anim; P = FA.idle_pose(rig, A, t)
    if S.family == "Pigeon": wings_folded(rig, P)
    elif S.family == "Dog":
        wag(rig, P, A, t, 14.0, 1.5, 8.0); pant(rig, P, t, 7.0)
    else:
        wag(rig, P, A, t, 10.0, 0.5, 0.0)
    return P


def walk25(rig, S, t, key="walk"):
    A = S.anim; W = A[key]; P = FA.walk_pose(rig, A, t, key)
    if S.family == "Pigeon":
        if key == "flee": wings_flap(rig, P, 30.0 + 8.0 * math.sin(2 * math.pi * 2 * t / W["T"]), 10.0, 25.0, 0.62)
        else: wings_folded(rig, P)
        return P
    if key == "walk":
        wag(rig, P, A, t, 9.0 if S.family == "Dog" else 6.0, 1.0 / W["T"], 6.0 if S.family == "Dog" else 0.0)
        return P
    # a gallop: the back flexing and stretching once a stride, the body rising as it gathers
    w = 2 * math.pi * t / W["T"]
    P["off"]["pelvis"] = P["off"].get("pelvis", Vector()) + Vector((0, 0, W["rise"] * math.sin(w) - W.get("crouch", 0.0)))
    addrot(rig, P, "pelvis", qrot(pitch=W["flex"] * 0.6 * math.sin(w + 0.6)))
    addrot(rig, P, "spine_01", qrot(pitch=-W["flex"] * math.sin(w)))
    addrot(rig, P, "spine_02", qrot(pitch=W["flex"] * 0.5 * math.sin(w)))
    addrot(rig, P, "neck_01", qrot(pitch=(12.0 if key == "flee" else 4.0) + 5.0 * math.sin(w + 1.2)))
    addrot(rig, P, "head", qrot(pitch=-4.0 * math.sin(w + 1.2)))
    if key == "flee":
        ears_back(rig, P, A, 1.0)
        for i, b in enumerate(A["tail"]): addrot(rig, P, b, qrot(pitch=-38.0 if i == 0 else -8.0))
    else:
        ears_back(rig, P, A, 0.4)
        for i, b in enumerate(A["tail"]): addrot(rig, P, b, qrot(pitch=-10.0 if i == 0 else 0.0, yaw=6.0 * math.sin(w - 0.8 * i)))
    return P


def peck25(rig, S, t, g0):
    P = FA.graze_pose(rig, S.anim, t, g0); wings_folded(rig, P); return P


def sniff_base(rig, A, g):
    """the nose to the ground: the farm's grazing pose with the shoulders let down (the front legs bend to their paws)"""
    P = FA.graze_base(rig, A, g, A["graze"]["head_deg"])
    P["off"]["spine_02"] = Vector((0, 0, -A["sniff_drop"]))
    return P


def sniff_g(rig, A, base_z):
    """the neck's turn that brings the nose down to base_z (as farm_animals.graze_g, on the lowered shoulders)"""
    def mz(g): return FA.mouth_low(rig, rig.solve(sniff_base(rig, A, g)))
    gs = [i * 2.0 for i in range(80)]; zs = [mz(g) for g in gs]
    k = next((i for i, z in enumerate(zs) if z <= base_z), None)
    if k is None:
        k = int(np.argmin(zs)); return gs[k], zs[k]
    lo, hi = gs[max(k - 1, 0)], gs[k]
    for _ in range(24):
        m = 0.5 * (lo + hi)
        if mz(m) > base_z: lo = m
        else: hi = m
    return hi, mz(hi)


def sniff25(rig, S, t, g0):
    A = S.anim
    P = sniff_base(rig, A, g0 * (0.93 + 0.07 * math.sin(2 * math.pi * t / 2.0)))
    FA.look(rig, P, A, 22.0 * math.sin(2 * math.pi * t / 4.0), 0.0)
    sn = sum(FA.bump(t, t0, 0.5) for t0 in (0.3, 1.5, 2.6, 3.3))
    addrot(rig, P, "head", qrot(pitch=2.5 * sn * math.sin(2 * math.pi * 7.0 * t)))
    P["off"]["pelvis"] = Vector((0, 0, A["breath_z"] * math.sin(2 * math.pi * 2 * t / 4.0)))
    wag(rig, P, A, t, 16.0, 1.0, 10.0)
    FA.ears_tail(rig, P, A, t, 4.0, [("ear_r", 0.9, 1), ("ear_l", 2.4, 1)], 0.0, 1)
    return P


def sit_base(rig, S, fit):
    """the seated pose from the fit: the pelvis down and tipped up, the rear feet a little forward with the hocks laid down, the
    neck and head raised against the tip, the tail laid on the ground (the cat's curled round to its side)"""
    A = S.anim; P = empty_pose()
    if S.family == "Pigeon":
        P["off"]["pelvis"] = Vector((0, 0, -fit["drop"]))
        for lg in S.legs: P["feet"][lg["id"]] = (rig.t0[lg["bones"][3]].copy(), 0.0, 0.0)
        addrot(rig, P, "neck_01", qrot(pitch=-28)); addrot(rig, P, "neck_02", qrot(pitch=-10)); addrot(rig, P, "head", qrot(pitch=30))
        addrot(rig, P, "tail_01", qrot(pitch=6))
        wings_folded(rig, P)
        return P
    th = fit["theta"]; tt = th * 1.3 * 0.92
    P["off"]["pelvis"] = Vector((-fit["back"], 0, -fit["drop"]))
    addrot(rig, P, "pelvis", qrot(pitch=-th))
    addrot(rig, P, "spine_01", qrot(pitch=-th * 0.18)); addrot(rig, P, "spine_02", qrot(pitch=-th * 0.12))
    addrot(rig, P, "neck_01", qrot(pitch=tt * 0.5)); addrot(rig, P, "neck_02", qrot(pitch=tt * 0.2)); addrot(rig, P, "head", qrot(pitch=tt * 0.3))
    for lg in S.legs:
        if lg["kind"] == "rear":
            P["feet"][lg["id"]] = (rig.t0[lg["bones"][3]].copy() + Vector((fit["fwd"], 0, 0)), 0.0, fit["fold"])
        else:
            P["feet"][lg["id"]] = (rig.t0[lg["bones"][3]].copy() - Vector((fit.get("front_back", 0.0), 0, 0)), 0.0, 0.0)
    tl = S.anim["tail"]
    a0 = S.p["tail_a"][0]; bend = S.p["tail_a"][1]
    addrot(rig, P, tl[0], qrot(pitch=th - a0 - 8.0))
    for b in tl[1:]: addrot(rig, P, b, qrot(pitch=-bend / len(tl) * 1.2, yaw=(38.0 if S.family == "Cat" else 0.0)))
    return P


def sit25(rig, S, t, fit):
    A = S.anim; P = sit_base(rig, S, fit)
    br = math.sin(2 * math.pi * 3 * t / SIT_LEN)
    if S.family == "Pigeon":
        P["off"]["pelvis"] = P["off"]["pelvis"] + Vector((0, 0, 0.06 * br))
        FA.look(rig, P, A, 25.0 * (FA.hold(t, 0.8, 1.9, 0.15) - FA.hold(t, 2.4, 3.4, 0.15)), 0.0)
        return P
    P["off"]["pelvis"] = P["off"]["pelvis"] + Vector((0, 0, A["breath_z"] * br))
    yaw = A["look"] * (FA.hold(t, 0.4, 1.7, 0.4) - 0.8 * FA.hold(t, 2.2, 3.6, 0.4))
    FA.look(rig, P, A, yaw, 4.0 * FA.hold(t, 0.4, 1.7, 0.4))
    FA.ears_tail(rig, P, A, t, SIT_LEN, [("ear_l", 1.0, 1), ("ear_r", 3.0, 1)], 0.0, 1)
    if S.family == "Dog":
        pant(rig, P, t, 6.0)
        for i, b in enumerate(A["tail"][1:]): addrot(rig, P, b, qrot(yaw=10.0 * math.sin(2 * math.pi * 1.0 * t - 0.7 * i)))
    else:
        addrot(rig, P, A["tail"][-1], qrot(yaw=18.0 * math.sin(2 * math.pi * 0.5 * t)))
    return P


def bone_pts(G, bones, thr=0.5):
    bi = {n: i for i, n in enumerate(G["names"])}
    return {b: G["V"][G["W"][:, bi[b]] >= thr] for b in bones if b in bi and (G["W"][:, bi[b]] >= thr).any()}


def low_z(rig, T, pts):
    z = 1e9
    for b, p in pts.items():
        Q, h1 = T[b]; R = np.array(Q.to_matrix())
        z = min(z, float(((p - np.array(rig.h0[b])) @ R.T)[:, 2].min() + h1.z))
    return z


def fit_sit(rig, S, G):
    """the seat: for each tip of the pelvis (5 to 70 degrees), the drop that rests the rump's lowest point 0.6 cm over the ground;
    the largest tip whose front legs still reach their paws unstretched (straight front legs), less 3 degrees; then the rear feet's
    fold that lays each hock on the ground with the shin reaching it"""
    if S.family == "Pigeon":
        belly = bone_pts(G, ["pelvis", "spine_01"])
        T0 = rig.solve(empty_pose()); z0 = low_z(rig, T0, belly)
        return dict(drop=max(z0 - 0.4, 0.0), belly_rest_z=round(z0, 2))
    H, L = S.dims["H"], S.dims["L"]
    rump = bone_pts(G, ["pelvis", "thigh_l", "thigh_r"], 0.5)
    fronts = [lg["id"] for lg in S.legs if lg["kind"] == "front"]
    rears = [lg for lg in S.legs if lg["kind"] == "rear"]
    back = 0.04 * L

    up_b = next(lg for lg in S.legs if lg["kind"] == "front")["bones"][0]
    paw0 = rig.t0[next(lg for lg in S.legs if lg["kind"] == "front")["bones"][3]].x

    def pose(th, d, fold=0.0, fwd=0.0, fb=0.0):
        fit = dict(theta=th, drop=d, back=back, fwd=fwd, fold=fold, front_back=fb)
        return sit_base(rig, S, fit)

    def front_back(th, d):
        """the front paws brought back under the shoulders (their toes 0.06 L ahead of the shoulder joint)"""
        T = rig.solve(pose(th, d)); sx = T[up_b][1].x
        return max(0.0, paw0 - (sx + 0.06 * L))

    def drop_for(th):
        lo, hi = -0.2 * H, 1.2 * H
        for _ in range(30):
            m = 0.5 * (lo + hi)
            z = low_z(rig, rig.solve(pose(th, m)), rump)
            if z > 0.6: lo = m
            else: hi = m
        return 0.5 * (lo + hi)
    best = None; rows = []
    for th in np.arange(5.0, 62.5, 2.5):
        d = drop_for(th); fb = front_back(th, d); rig.stretch = {}
        rig.solve(pose(th, d, fb=fb))
        st = max(rig.stretch.get(k, 0.0) for k in fronts)
        rows.append((round(float(th), 1), round(d, 1), round(fb, 1), round(st, 2)))
        if st < 0.05: best = (float(th), d)
    if best is None: best = (rows[0][0], rows[0][1])
    th = max(best[0] - 3.0, 5.0); d = drop_for(th); fb = front_back(th, d)
    # the hocks laid on the ground: the rear feet's fold searched
    fwd = 0.07 * L; hock_r = S.p["r_hock"]
    hk = rears[0]["bones"][2]; sh_b = rears[0]["bones"][1]
    cand = []
    for fold in np.arange(-170.0, 40.0, 2.0):
        rig.stretch = {}
        T = rig.solve(pose(th, d, float(fold), fwd, fb))
        A = T[hk][1]
        shin_tail = rig.point(T, sh_b, rig.t0[sh_b])
        mis = (shin_tail - A).length
        cand.append((abs(A.z - hock_r * 0.9) + 3.0 * mis + 2.0 * rig.stretch.get(rears[0]["id"], 0.0), float(fold), A.z, mis))
    cand.sort()
    _, fold, hz, mis = cand[0]
    rig.stretch = {}
    return dict(theta=round(th, 2), drop=round(d, 2), back=round(back, 2), fwd=round(fwd, 2), fold=round(fold, 1), front_back=round(fb, 2),
                hock_z=round(hz, 2), hock_mismatch_cm=round(mis, 3), tip_search=rows)


def takeoff25(rig, S, t):
    """0.5 s: a crouch (0 to 0.12 s), the wings opening as the legs push (to 0.25 s, the body tipped up), two strong beats, the legs
    drawn up after the push (0.25 to 0.5 s): it ends where Fly starts"""
    A = S.anim; P = empty_pose()
    crouch = FA.hold(t, 0.0, 0.26, 0.12)
    push = smooth((t - 0.1) / 0.15)
    P["off"]["pelvis"] = Vector((0, 0, -1.4 * crouch + 1.6 * push * (1.0 - smooth((t - 0.3) / 0.2))))
    addrot(rig, P, "pelvis", qrot(pitch=-22.0 * push * (1.0 - 0.6 * smooth((t - 0.3) / 0.2))))
    addrot(rig, P, "neck_01", qrot(pitch=10.0 * push)); addrot(rig, P, "head", qrot(pitch=8.0 * push))
    k = smooth(t / 0.16)
    ph = 2 * math.pi * max(t - 0.08, 0.0) / (FLY_FLAP / FPS * 1.1)
    ang = 10.0 + 62.0 * math.cos(ph) * k
    wings_flap(rig, P, ang, 18.0 * math.cos(ph - 0.9), 18.0 * max(0.0, math.sin(ph)), k)
    pigeon_tuck(rig, P, smooth((t - 0.25) / 0.22))
    addrot(rig, P, "tail_01", qrot(pitch=10.0 * push))
    return P


def fly25(rig, S, t):
    A = S.anim; P = empty_pose()
    ph = 2 * math.pi * t / (FLY_FLAP / FPS)
    P["off"]["pelvis"] = Vector((0, 0, 0.5 * math.sin(ph)))
    addrot(rig, P, "pelvis", qrot(pitch=-6.0))
    wings_flap(rig, P, 8.0 + 52.0 * math.cos(ph), 16.0 * math.cos(ph - 0.9), 14.0 * max(0.0, math.sin(ph)))
    pigeon_tuck(rig, P, 1.0)
    addrot(rig, P, "neck_01", qrot(pitch=6.0)); addrot(rig, P, "tail_01", qrot(pitch=4.0 + 2.0 * math.sin(ph)))
    return P


def make_clips25(rig, S, G):
    A = S.anim; rig.stretch = {}
    info = {}
    gaits = [k for k in ("walk", "run", "flee") if k in A]
    lims = {k: FA.plan_stride(rig, A, k) for k in gaits}
    todo = [("Idle", FA.IDLE_LEN, True, lambda t: idle25(rig, S, t))]
    if S.family == "Pigeon":
        g0, mz = FA.graze_g(rig, A, A["graze_z"])
        todo.append(("Peck", FA.GRAZE_LEN, True, lambda t: peck25(rig, S, t, g0)))
        info["Peck"] = dict(neck_down_deg=round(g0, 2), beak_z_solved=round(mz, 2))
    elif S.family == "Dog":
        g0, mz = sniff_g(rig, A, A["graze_z"])
        todo.append(("Sniff", FA.GRAZE_LEN, True, lambda t: sniff25(rig, S, t, g0)))
        info["Sniff"] = dict(neck_down_deg=round(g0, 2), nose_z_solved=round(mz, 2))
    for k in gaits:
        nm = {"walk": "Walk", "run": "Run", "flee": "Flee"}[k]
        todo.append((nm, A[k]["T"], True, (lambda kk: (lambda t: walk25(rig, S, t, kk)))(k)))
    fit = fit_sit(rig, S, G)
    todo.append(("Sit", SIT_LEN, True, lambda t: sit25(rig, S, t, fit)))
    if S.family == "Pigeon":
        todo.append(("TakeOff", TAKEOFF_LEN, False, lambda t: takeoff25(rig, S, t)))
        todo.append(("Fly", 2 * FLY_FLAP / FPS, True, lambda t: fly25(rig, S, t)))
    clips = {}
    for name, Lc, loop, fn in todo:
        n = int(round(Lc * FPS)); rig.stretch = {}
        frames = [rig.basis(rig.solve(fn(i / FPS))) for i in range(n)]
        if loop: frames.append(frames[0])
        else: frames.append(rig.basis(rig.solve(fn(Lc))))
        clips[name] = frames
        info.setdefault(name, {}).update(length_s=round(Lc, 4), frames=n + 1, loops=loop,
                                         ik_overreach_cm={k: round(v, 3) for k, v in rig.stretch.items() if v > 0.001})
    for k in gaits:
        nm = {"walk": "Walk", "run": "Run", "flee": "Flee"}[k]
        info[nm].update(designed_speed_cm_s=round(A[k]["v_eff"], 1), wanted_speed_cm_s=A[k]["v"], cycle_s=A[k]["T"],
                        stance_sweep_cm={kk: round(v, 1) for kk, v in A[k]["stride"].items()}, half_sweep_limit_cm=lims[k])
    info["Sit"]["fit"] = fit
    return clips, info


# ================================================================================================ measures
def measure25(S, rig, arm, ob, G, clips):
    V0, W, names = G["V"], G["W"], G["names"]; bi = {n: i for i, n in enumerate(names)}
    soles = {}
    for lg in S.legs:
        pl = bi[lg["bones"][3]]
        idx = np.nonzero((W[:, pl] >= 0.99) & (V0[:, 2] < max(0.6, S.sole_band + 0.3)))[0]
        if len(idx) == 0:
            cand = np.nonzero(W[:, pl] > 0.5)[0]; idx = cand[np.argsort(V0[cand, 2])[:12]]
        soles[lg["id"]] = idx
    edges = np.unique(np.sort(np.concatenate([G["T"][:, [0, 1]], G["T"][:, [1, 2]], G["T"][:, [2, 0]]]), axis=1), axis=0)
    L0 = np.linalg.norm(V0[edges[:, 0]] - V0[edges[:, 1]], axis=1)
    gait_of = {"Walk": "walk", "Run": "run", "Flee": "flee"}
    rep = {}
    for name, frames in clips.items():
        rows = []
        for i, F in enumerate(frames):
            FA.set_basis(arm, F); C = FA.mesh_co(ob)
            row = {k: (C[ix, 2].min(), C[ix, :2].mean(0)) for k, ix in soles.items()}
            row["_low"] = C[:, 2].min()
            r = np.linalg.norm(C[edges[:, 0]] - C[edges[:, 1]], axis=1) / np.maximum(L0, 1e-6)
            row["_str"] = (float(r.max()), float(np.percentile(r, 99.5)))
            row["_C"] = C if i in (0, len(frames) - 1) else None
            rows.append(row)
        R = {"lowest_vertex_z": round(float(min(r["_low"] for r in rows)), 3), "edge_stretch_max": round(max(r["_str"][0] for r in rows), 3),
             "edge_stretch_p99_5": round(max(r["_str"][1] for r in rows), 3),
             "loop_seam_cm": round(float(np.abs(rows[0]["_C"] - rows[-1]["_C"]).max()), 4)}
        feet = {}
        if name in gait_of:
            Wk = S.anim[gait_of[name]]; speeds = []
            for k in soles:
                ts = [i / FPS for i in range(len(rows) - 1)]
                wt = [FA.walk_targets(rig, Wk, t) for t in ts]
                st = [i for i in range(len(ts)) if wt[i][1][k]]
                if len(st) < 2: continue
                x = np.array([rows[i][k][1][0] for i in st]); tt = np.array([wt[i][2][k] for i in st]); z = [rows[i][k][0] for i in st]
                a, b = np.polyfit(tt, x, 1); res = x - (a * tt + b)
                speeds.append(-a)
                feet[k] = {"stance_frames": len(st), "speed_cm_s": round(-a, 2), "off_steady_cm": round(float(np.abs(res).max()), 3),
                           "sole_z_min": round(float(min(z)), 3), "sole_z_max": round(float(max(z)), 3)}
            R["ground_speed_cm_s"] = round(float(np.mean(speeds)), 2) if speeds else None
            R["stride_cm"] = round(R["ground_speed_cm_s"] * Wk["T"], 1) if speeds else None
            R["designed_speed_cm_s"] = round(Wk["v_eff"], 1)
            R["speed_off_design_pct"] = round(100.0 * (R["ground_speed_cm_s"] - Wk["v_eff"]) / Wk["v_eff"], 2) if speeds else None
        elif name in ("Fly",):
            pass
        else:
            sel = rows if name != "TakeOff" else rows[:4]
            for k in soles:
                z = [r[k][0] for r in sel]; xy = np.array([r[k][1] for r in sel])
                feet[k] = {"sole_z_min": round(float(min(z)), 3), "sole_z_max": round(float(max(z)), 3),
                           "slide_cm": round(float(np.linalg.norm(xy - xy[0], axis=1).max()), 3)}
        R["feet"] = feet
        rep[name] = R
    FA.set_basis(arm, clips["Idle"][0])
    return rep


# ================================================================================================ pictures
def render_setup(sc):
    cam = FA.setup_render(sc)
    sc.display.shading.color_type = 'TEXTURE'
    sc.display.shading.show_cavity = False
    sc.view_settings.view_transform = 'Standard'
    return cam


def shoot(sc, cam, path, target, ang, elev, dist, lens=50, res=(800, 600)):
    FA.shoot(sc, cam, path, target, ang, elev, dist, lens, res)


def pictures(S, arm, ob, G, clips, cam, sc, mats):
    V = G["V"]; lo, hi = V.min(0), V.max(0); c = Vector(((lo + hi) / 2).tolist()); ext = float(max(hi[0] - lo[0], hi[2] - lo[2]))
    dist = ext * 2.4; files = []
    FA.set_basis(arm, clips["Idle"][0])
    for coat, m in mats.items():
        ob.data.materials.clear(); ob.data.materials.append(m)
        for tag, ang, elev in (("side", 0, 5), ("front", 90, 6), ("q", 35, 16)):
            p = os.path.join(RENDER, f"{S.name.lower()}_{coat.lower()}_{tag}.png")
            shoot(sc, cam, p, c, ang, elev, dist * (1.15 if tag == "front" else 1.0)); files.append(p)
    first = next(iter(mats.values())); ob.data.materials.clear(); ob.data.materials.append(first)
    shots = []
    pan = os.path.join(RENDER, "panels"); os.makedirs(pan, exist_ok=True)

    def go(tag, clip, fi, ang=0, elev=5, lift=0.0):
        FA.set_basis(arm, clips[clip][fi])
        p = os.path.join(pan, f"{S.name.lower()}_{len(shots):02d}_{tag}.png")
        shoot(sc, cam, p, c + Vector((0, 0, lift)), ang, elev, dist * 1.05, 50, (400, 300)); shots.append(p)
    n = lambda k: len(clips[k]) - 1
    go("idle", "Idle", 0, 35, 15); go("idle_look", "Idle", int(1.2 * FPS), 35, 15)
    go("walk0", "Walk", 0); go("walk_half", "Walk", n("Walk") // 2)
    go("run0", "Run", 0); go("run_third", "Run", n("Run") // 3); go("run_2third", "Run", 2 * n("Run") // 3)
    go("flee", "Flee", n("Flee") // 2, 30, 10)
    if "Peck" in clips: go("peck", "Peck", int(0.45 * FPS), 30, 10)
    if "Sniff" in clips: go("sniff", "Sniff", int(1.0 * FPS), 30, 10)
    go("sit", "Sit", 0); go("sit_q", "Sit", 0, 40, 15)
    if "TakeOff" in clips:
        go("takeoff_mid", "TakeOff", 7, 30, 12); go("takeoff_end", "TakeOff", n("TakeOff"), 30, 12)
        go("fly0", "Fly", 0, 60, 20, 4.0); go("fly_half", "Fly", FLY_FLAP // 2, 60, 20, 4.0)
    while len(shots) % 4: go("idle_back", "Idle", 0, 160, 15)
    FA.sheet(shots, 4, os.path.join(RENDER, f"{S.name.lower()}_clips.png"))
    FA.set_basis(arm, clips["Idle"][0])
    return files


def lineup25(sc, cam, built):
    person, ph = FA.stick_figure(sc)
    x = 0.0; person.location = (x, 0, 0); person.rotation_euler = (0, 0, math.radians(-90)); x += 45
    for b in built.values():
        lo, hi = b["G"]["V"].min(0), b["G"]["V"].max(0)
        x += -lo[0] + 15
        b["arm"].location = (x, 0, 0); FA.set_basis(b["arm"], b["clips"]["Idle"][0]); b["ob"].hide_render = False
        x += hi[0] + 15
    bpy.context.view_layer.update()
    mid = Vector((x / 2, 0, 60))
    FA.shoot(sc, cam, os.path.join(RENDER, "lineup.png"), mid, 6, 6, x * 1.5, 50, (1800, 600))
    for b in built.values(): b["arm"].location = (0, 0, 0)
    person.hide_render = True
    return ph


# ================================================================================================ export
def export25(S, arm, ob, clips, sc):
    old = arm.name; arm.name = "Armature"                     # (Unreal skips an armature named so: root is the first bone)
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    acts = [FA.key_action(arm, n, f) for n, f in clips.items()]
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    for o in sc.objects: o.select_set(False)
    arm.select_set(True); ob.select_set(True); bpy.context.view_layer.objects.active = arm
    fn = os.path.join(OUT, "SK_A25_" + S.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=fn, use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False,
                             bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_NONE', use_armature_deform_only=False, mesh_smooth_type='FACE',
                             use_tspace=False, path_mode='STRIP')
    for a in acts: bpy.data.actions.remove(a)
    arm.name = old
    log(S.name, "exported", fn, os.path.getsize(fn), "bytes")
    return os.path.basename(fn)


# ================================================================================================ the run
SHAPES = [("pigeon", pigeon)] + [("dog", (lambda p: (lambda: quad(p)))(p)) for p in DOGS] + [("cat", lambda: quad(CAT))]


def main():
    t_start = time.time()
    os.makedirs(OUT, exist_ok=True)
    if RENDER: os.makedirs(RENDER, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = 0.01
    sc.render.fps = FPS; sc.render.fps_base = 1.0
    cam = render_setup(sc) if RENDER else None
    old = json.load(open(JSON_OUT, encoding="utf-8")) if os.path.exists(JSON_OUT) else {}
    report = {"fps": FPS, "units": "cm", "faces": "+X", "root_motion": "none: every clip in place, the root still",
              "shapes": dict(old.get("shapes", {}))}
    built, files = {}, []
    for fam, fn in SHAPES:
        if ONLY and fam not in ONLY: continue
        S = fn()
        arm = FA.build_armature(S, sc)
        G = FA.build_geometry(S)
        ob = make_mesh(S, G, arm, sc)
        rig = FA.Rig(arm, S)
        bi = {n: i for i, n in enumerate(G["names"])}
        rig.mouth_pts = {b: G["V"][G["W"][:, bi[b]] >= 0.9] for b in ("head", "jaw") if b in bi}
        T = rig.solve(empty_pose()); rest_err = max((T[n][1] - rig.h0[n]).length for n in T)
        # the coats baked
        mats, tex = {}, {}
        for coat, painter in S.coats.items():
            img, cover = bake(S, G, ob, painter, S.tex_res)
            p = os.path.join(OUT, f"T_A25_{S.name}_{coat}.png")
            im = save_png(img, p); mats[coat] = coat_material(S, coat, im)
            tex[coat] = dict(file=os.path.basename(p), size=S.tex_res, uv_cover=round(cover, 3))
            log(S.name, coat, "baked", p, f"cover {cover:.2f}")
        ob.data.materials.append(next(iter(mats.values())))
        clips, cinfo = make_clips25(rig, S, G)
        meas = measure25(S, rig, arm, ob, G, clips)
        V = G["V"]; lo, hi = V.min(0), V.max(0)
        feet = {lg["bones"][3]: round(float(rig.h0[lg["bones"][3]].z), 3) for lg in S.legs}
        rec = {"family": S.family, "size_cm": {"length_x": round(float(hi[0] - lo[0]), 1), "width_y": round(float(hi[1] - lo[1]), 1),
                                               "height_z": round(float(hi[2] - lo[2]), 1), "min": [round(float(x), 1) for x in lo], "max": [round(float(x), 1) for x in hi]},
               "triangles": int(len(G["T"])), "vertices": int(len(V)), "body_triangles_before_decimation": G["body_tris_raw"],
               "bones": G["names"], "legs": {lg["id"]: [b for b in lg["bones"] if b] for lg in S.legs},
               "feet_bones_rest_z_cm": feet, "rest_pose_rebuilt_err_cm": round(rest_err, 5),
               "weights": FA.weight_check(S, G), "coats": tex, "clips": {k: {**cinfo.get(k, {}), **meas[k]} for k in clips}}
        for k in ("Walk", "Run", "Flee"):
            if k in meas: rec[k.lower() + "_speed_cm_s"] = meas[k].get("ground_speed_cm_s"); rec[k.lower() + "_cycle_s"] = S.anim[k.lower()]["T"]
        if S.family != "Pigeon": rec["dims"] = {k: (v if not isinstance(v, np.ndarray) else [round(float(x), 2) for x in v]) for k, v in S.dims.items()}
        log(S.name, json.dumps({k: rec[k] for k in ("size_cm", "triangles", "feet_bones_rest_z_cm", "walk_speed_cm_s")}))
        for k in clips: log(S.name, k, json.dumps({kk: vv for kk, vv in rec["clips"][k].items() if kk != "fit"}))
        log(S.name, "sit fit", json.dumps({k: v for k, v in cinfo["Sit"]["fit"].items() if k != "tip_search"}))
        if RENDER: rec["pictures"] = [os.path.basename(f) for f in pictures(S, arm, ob, G, clips, cam, sc, mats)]
        rec["fbx"] = export25(S, arm, ob, clips, sc); files.append(rec["fbx"])
        report["shapes"][S.name] = rec
        built[S.name] = dict(arm=arm, ob=ob, G=G, clips=clips)
        for b in built.values(): b["ob"].hide_render = True
    if RENDER and len(built) > 1: report["lineup_person_height_cm"] = round(lineup25(sc, cam, built), 1)
    json.dump(report, open(JSON_OUT, "w", encoding="utf-8"), indent=1)
    chk = FA.verify(files)
    for f, r in chk.items():
        for nm, rec in report["shapes"].items():
            if rec.get("fbx") == f: rec["fbx_check"] = {k: r[k] for k in ("bones", "root_bone", "triangles", "takes", "size_read_back_cm")}
    json.dump(report, open(JSON_OUT, "w", encoding="utf-8"), indent=1)
    log("DONE", JSON_OUT, f"{time.time() - t_start:.0f} s")


if __name__ == "__main__":
    main()
