"""The heroes' animations in one three.js page (the user's of 2026-11-12: "put all of the heroes into the three.js viewer so their
animations can be viewed ... there should be a choice as to which hero to view"). Reads 922_hero_viewer.py's export (each
hero's mesh.glb and her clips, one glTF each, from the game) and writes one page:
  - each hero's clips merged onto her mesh as one GLB (a clip's channels found on the mesh by their bones' names; a channel
    whose values stay the same over the clip folded to one key: most bones' translations and every scale), kept in the page as
    base64 and decoded only when she is chosen;
  - a choice of hero, her clips by kind (locomotion, combat, spells and casts, the rider's, swimming, the rest) with the one
    before and after, whole loops of the chosen clip, pause, speed, a slider that scrubs it, rewind, and a camera to drag; her
    real size (the game's, in metres), the floor and the camera kept with her pelvis.
The user's of 2026-12-19 (the shipping game's heroes, every animation they use, a slider that slows the action or slides
anywhere in it, the weapon shown with an animation that uses one): with 922's --cooked and --weapons export,
  - the weapons each clip attacks with (922's weapons.json), the one chosen held as the game holds it: its mesh on her hand bone
    by the game's grip, its off-hand mesh (a shield) on the off-hand bone, a flail's links and head hung straight on from the
    haft's tip (the game's rd.Flail29 0 look: the swinging chain is the game's physics, not a clip's);
  - a speed slider (0.05x to 2x) beside the slider that scrubs, and a frame's step either way;
  - window.__heroview.check(): 922's check.json measured in the page (where the weapon's origin and far corner stand at a
    blow's hit time against where the game puts them), in cm.
An out path ending in .html is one file that opens from the disk (every GLB in it as base64); any other out path is a folder
for a server (index.html, heroes/<id>.glb, weapons/<name>.glb: hero_viewer_serve.py). three.js is loaded from cdn.jsdelivr.net.
Python: hero_viewer.py <922's export dir> <out.html | out dir> [--heroes Warrior,Mage,...]"""
import argparse, base64, json, os, re, shutil, struct
ap = argparse.ArgumentParser()
ap.add_argument("src"); ap.add_argument("out")
ap.add_argument("--heroes", default="Warrior,Mage,Warlock,Rogue,MartialArtist,Summoner")
ap.add_argument("--overlay", default="", help="a folder of fixes made in Blender, each taken in place of the export's: <Hero>/clips/<file>.glb (anim_elbow_fix.py), <Hero>/mesh.glb (skin_elbow_fix.py); <Hero>/weapon_clips.json: clips of their own for some of a clip's weapons (anim_two_hand_fix.py --as); <Hero>/weapon_also.json: clips a weapon is held in besides the game's (a clip the game no longer attacks with: the Warlock's Slash1 to 3 with her sword), written by hand; <Hero>/strings.json: a bow's string at each key, drawn in place of the mesh's own (anim_aim_fix.py); <Hero>/clip_grips.json: how a clip's hands hold their weapons where it is not the game's grip (anim_stab_fix.py)")
A = ap.parse_args()
ONE_FILE = A.out.lower().endswith(".html")
TITLES = {"Warrior": "Warrior", "Mage": "Mage", "Warlock": "Warlock", "Rogue": "Rogue", "MartialArtist": "Martial Artist", "Summoner": "Summoner"}
NC = {"SCALAR": 1, "VEC3": 3, "VEC4": 4}


def read_glb(path):
    raw = open(path, "rb").read()
    n = struct.unpack("<I", raw[12:16])[0]; J = json.loads(raw[20:20 + n])
    o = 20 + n; B = b""
    if o + 8 <= len(raw):
        bn = struct.unpack("<I", raw[o:o + 4])[0]; B = raw[o + 8:o + 8 + bn]
    return J, B


def accessor(J, B, i):
    a = J["accessors"][i]; v = J["bufferViews"][a["bufferView"]]
    assert a["componentType"] == 5126, "float accessors only"
    k = NC[a["type"]]; off = v.get("byteOffset", 0) + a.get("byteOffset", 0); stride = v.get("byteStride", 4 * k)
    out = []
    for e in range(a["count"]):
        out.append(struct.unpack_from(f"<{k}f", B, off + e * stride))
    return out


def write_glb(J, B):
    js = json.dumps(J, separators=(",", ":")).encode("utf-8")
    js += b" " * ((4 - len(js) % 4) % 4); B += b"\0" * ((4 - len(B) % 4) % 4)
    J_len, B_len = len(js), len(B)
    return (struct.pack("<III", 0x46546C67, 2, 12 + 8 + J_len + 8 + B_len) + struct.pack("<II", J_len, 0x4E4F534A) + js
            + struct.pack("<II", B_len, 0x004E4942) + B)


IMG_MAX = 1024                                    # (a weapon's pictures at most this wide: the packs' 4K ones made 1.8 GB)
PAINT = json.load(open(os.path.join(A.src, "weapons", "_paint.json"), encoding="utf-8")) if os.path.exists(os.path.join(A.src, "weapons", "_paint.json")) else {}
TEX_JPG = {}


def hdr_to_jpg(name):
    """922's texture (the engine's export of its top mip: Radiance RGBE, flat, linear) as an sRGB JPEG at IMG_MAX"""
    if name in TEX_JPG: return TEX_JPG[name]
    import io, numpy as np
    from PIL import Image
    raw = open(os.path.join(A.src, "weapons", "_tex", name + ".hdr"), "rb").read()
    i = raw.index(b"\n\n") + 2; j = raw.index(b"\n", i); d = raw[i:j].split(); h, w = int(d[1]), int(d[3])
    assert len(raw) - j - 1 == w * h * 4, f"{name}: a run-length coded HDR (not read)"
    a = np.frombuffer(raw[j + 1:j + 1 + w * h * 4], np.uint8).reshape(h, w, 4).astype(np.float32)
    lin = np.clip(a[..., :3] * np.ldexp(1.0, a[..., 3].astype(np.int32) - 136)[..., None], 0, 1)
    srgb = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * np.power(lin, 1 / 2.4) - 0.055)
    im = Image.fromarray((srgb * 255 + 0.5).astype(np.uint8))
    if max(im.size) > IMG_MAX: im = im.resize((IMG_MAX, IMG_MAX * im.size[1] // im.size[0]), Image.LANCZOS)
    b = io.BytesIO(); im.save(b, "JPEG", quality=88); TEX_JPG[name] = b.getvalue()
    return TEX_JPG[name]


def weapon_glb(stem):
    """a weapon's GLB for the page: its pictures shrunk to IMG_MAX (JPEG unless they have alpha), and, where 922 found no
    picture in it (_paint.json), each material's base colour put on it by name: its texture, or its colour"""
    import io
    from PIL import Image
    J, B = read_glb(os.path.join(A.src, "weapons", stem + ".glb"))
    views = [bytearray(B[v.get("byteOffset", 0):v.get("byteOffset", 0) + v["byteLength"]]) for v in J.get("bufferViews", [])]
    for img in J.get("images", []):
        if "bufferView" not in img: continue
        im = Image.open(io.BytesIO(bytes(views[img["bufferView"]])))
        if max(im.size) <= IMG_MAX and len(views[img["bufferView"]]) < 1_500_000: continue
        if max(im.size) > IMG_MAX: im = im.resize((IMG_MAX, max(1, IMG_MAX * im.size[1] // im.size[0])) if im.size[0] >= im.size[1]
                                                 else (max(1, IMG_MAX * im.size[0] // im.size[1]), IMG_MAX), Image.LANCZOS)
        b = io.BytesIO()
        if im.mode in ("RGBA", "LA") and im.getchannel("A").getextrema()[0] < 255: im.save(b, "PNG", optimize=True); img["mimeType"] = "image/png"
        else: im.convert("RGB").save(b, "JPEG", quality=88); img["mimeType"] = "image/jpeg"
        views[img["bufferView"]] = bytearray(b.getvalue())
    for key, p in (PAINT.get(stem) or {}).items():
        for m in J.get("materials", []):
            if m.get("name") not in (key, p.get("slot")): continue
            pbr = m.setdefault("pbrMetallicRoughness", {})
            if "color" in p: pbr["baseColorFactor"] = p["color"] + [1.0]
            elif "tex" in p:
                views.append(bytearray(hdr_to_jpg(p["tex"]))); J.setdefault("bufferViews", []).append({"buffer": 0, "byteLength": 0})
                J.setdefault("images", []).append({"bufferView": len(views) - 1, "mimeType": "image/jpeg", "name": p["tex"]})
                J.setdefault("samplers", [{"magFilter": 9729, "minFilter": 9987, "wrapS": 10497, "wrapT": 10497}])
                J.setdefault("textures", []).append({"source": len(J["images"]) - 1, "sampler": 0})
                pbr["baseColorTexture"] = {"index": len(J["textures"]) - 1}; pbr.pop("baseColorFactor", None)
    out = bytearray()
    for v, data in zip(J.get("bufferViews", []), views):
        out += b"\0" * ((4 - len(out) % 4) % 4); v["byteOffset"] = len(out); v["byteLength"] = len(data); out += data
    if J.get("buffers"): J["buffers"][0]["byteLength"] = len(out)
    elif out: J["buffers"] = [{"byteLength": len(out)}]
    return write_glb(J, bytes(out))


def kind(c):
    f, n = c.get("folder", ""), c["name"].lower()
    if "/Swim/" in f: return "Swimming"
    if "/Horse/" in f: return "On horseback"
    if "Locomotion" in f: return "Locomotion"
    if "/Spells11/" in f or "/Magic" in f or "cast" in n or "spell" in n: return "Spells and casts"
    if "Anims" in f or "/Martial/" in f or "/Summoner4/" in f: return "Combat and moves"
    return "Other"


ORDER = ["Locomotion", "Combat and moves", "Spells and casts", "Swimming", "On horseback", "Other"]


def shown(name, rig):
    s = re.sub(r"^(AS|A|Anim|ANIM)_", "", name)
    s = re.sub(rf"(^{rig}_|_{rig}$)", "", s)
    s = re.sub(r"^(JRPG_)", "", s).replace("_", " ").strip()
    s = re.sub(r"([a-z])([A-Z])", r"\1 \2", s)
    return (s[:1].upper() + s[1:]) or name


HEROES, WEAPON_FILES = [], set()
ROOT_BONE = "root"
for hero in [h for h in A.heroes.split(",") if h]:
    d = os.path.join(A.src, hero)
    meta = json.load(open(os.path.join(d, "clips.json"), encoding="utf-8"))
    pm = os.path.join(A.overlay, hero, "mesh.glb") if A.overlay else ""
    mesh_over = bool(pm) and os.path.exists(pm)                    # (her mesh weighted again: skin_elbow_fix.py)
    J, B = read_glb(pm if mesh_over else os.path.join(d, "mesh.glb"))
    B = bytearray(B)
    names = {nd.get("name"): i for i, nd in enumerate(J["nodes"]) if nd.get("name")}
    J.setdefault("animations", [])
    if not J.get("buffers"): J["buffers"] = [{"byteLength": 0}]
    # (a clip of its own for some of a clip's weapons, by their meshes: an entry beside it, and those weapons attack with it instead)
    own = os.path.join(A.overlay, hero, "weapon_clips.json") if A.overlay else ""
    own = json.load(open(own, encoding="utf-8")) if own and os.path.exists(own) else []
    moved = {}
    for e in own:
        c0 = next((c for c in meta["clips"] if c.get("file", c["name"]) == e["clip"]), None)
        assert c0, f"{hero}: weapon_clips.json names {e['clip']}, not among the export's clips"
        assert os.path.exists(os.path.join(A.overlay, hero, "clips", e["file"] + ".glb")), f"{hero}: weapon_clips.json names {e['file']}, not in the overlay"
        c1 = dict(c0, name=e["file"], file=e["file"], asset=c0["asset"].rsplit("/", 1)[0] + "/" + e["file"])
        meta["clips"].append(c1)
        for m in e["meshes"]: moved[(m, c0["asset"])] = c1["asset"]
    # (a bow's string bent round her, key by key: anim_aim_fix.py's; drawn in place of the bow mesh's own straight one)
    ps = os.path.join(A.overlay, hero, "strings.json") if A.overlay else ""
    strings = json.load(open(ps, encoding="utf-8")) if ps and os.path.exists(ps) else []
    # (a weapon of hers held in clips the game does not attack with it in: [{"weapon": its name, "source": where she has it from, "clips": [...]}])
    also = os.path.join(A.overlay, hero, "weapon_also.json") if A.overlay else ""
    also = json.load(open(also, encoding="utf-8")) if also and os.path.exists(also) else []
    for e in also:
        e["assets"] = [next((c["asset"] for c in meta["clips"] if c.get("file", c["name"]) == f), None) for f in e["clips"]]
        assert all(e["assets"]), f"{hero}: weapon_also.json names a clip not among the export's: {e['clips']}"
        e["n"] = 0
    # (a clip whose hands hold their weapons another way than the game's grip: anim_stab_fix.py's turn of the hand's frame, put before the grip)
    pg = os.path.join(A.overlay, hero, "clip_grips.json") if A.overlay else ""
    grips = json.load(open(pg, encoding="utf-8")) if pg and os.path.exists(pg) else []
    clips, kept, folded, missing, locked = [], 0, 0, set(), 0
    used = set(); overlaid = []
    for c in meta["clips"]:
        p = os.path.join(d, "clips", c.get("file", c["name"]) + ".glb")
        po = os.path.join(A.overlay, hero, "clips", c.get("file", c["name"]) + ".glb") if A.overlay else ""
        if po and os.path.exists(po): p = po; overlaid.append(c["name"])
        if not os.path.exists(p): continue
        CJ, CB = read_glb(p)
        if not CJ.get("animations"): continue
        an = CJ["animations"][0]
        label = shown(c["name"], meta["rig"])
        if label in used: label = f"{label} ({c.get('folder', '').rsplit('/', 1)[-1]})"
        used.add(label)
        chans, samps = [], []
        for ch in an["channels"]:
            tn = CJ["nodes"][ch["target"]["node"]].get("name")
            if tn not in names: missing.add(tn); continue
            # (a clip the game plays with its root held (922's root_lock: Force Root Lock or root motion): the root at its rest)
            if c.get("root_lock") and tn == ROOT_BONE: locked += 1; continue
            s = an["samplers"][ch["sampler"]]
            t = [v[0] for v in accessor(CJ, CB, s["input"])]; vals = accessor(CJ, CB, s["output"])
            if not t: continue
            # (one key when the value stays the same over the clip: within 1e-5 of the first, every component)
            if all(max(abs(a - b) for a, b in zip(v, vals[0])) < 1e-5 for v in vals): t, vals = [t[0]], [vals[0]]; folded += 1
            else: kept += 1
            k = len(vals[0]); typ = {3: "VEC3", 4: "VEC4"}[k]
            for arr, ty, mn in ((t, "SCALAR", True), (vals, typ, False)):
                flat = arr if ty == "SCALAR" else [x for v in arr for x in v]
                while len(B) % 4: B.append(0)
                off = len(B); B += struct.pack(f"<{len(flat)}f", *flat)
                J["bufferViews"].append({"buffer": 0, "byteOffset": off, "byteLength": 4 * len(flat)})
                acc = {"bufferView": len(J["bufferViews"]) - 1, "componentType": 5126, "count": len(arr), "type": ty}
                if mn: acc["min"] = [min(arr)]; acc["max"] = [max(arr)]
                J["accessors"].append(acc)
            samps.append({"input": len(J["accessors"]) - 2, "output": len(J["accessors"]) - 1, "interpolation": s.get("interpolation", "LINEAR")})
            chans.append({"sampler": len(samps) - 1, "target": {"node": names[tn], "path": ch["target"]["path"]}})
        if not chans: continue
        J["animations"].append({"name": label, "channels": chans, "samplers": samps})
        clips.append({"name": label, "kind": kind(c), "length": c["length"], "asset": c["asset"]})
    J["buffers"][0]["byteLength"] = len(B)
    glb = write_glb(J, bytes(B))
    # (her weapons: one entry per distinct weapon (a found sword fitted the same way on every map is one), each clip's list of
    # the weapons that attack with it, held ones (a mesh) first)
    weapons, seen = [], {}
    wpath = os.path.join(d, "weapons.json")
    for w in (json.load(open(wpath, encoding="utf-8"))["weapons"] if os.path.exists(wpath) else []):
        if w.get("attacks"): w["attacks"] = [moved.get((w.get("mesh"), a), a) for a in w["attacks"]]
        for e in also:
            if w.get("mesh") and w["name"] == e["weapon"] and w["source"] == e["source"]: w["attacks"] = list(w.get("attacks") or []) + e["assets"]; e["n"] += 1
        key = json.dumps({k: w.get(k) for k in ("name", "mesh", "bone", "grip", "off", "flail", "attacks")}, sort_keys=True)
        if key in seen: continue
        seen[key] = len(weapons)
        weapons.append({k: w.get(k) for k in ("name", "label", "type", "source", "spell", "scroll", "damage_type", "mesh", "bone", "grip", "off", "flail", "attacks")})
    for e in also: assert e["n"], f"{hero}: weapon_also.json names {e['weapon']} ({e['source']}), not among her weapons with a mesh"
    for c in clips:
        c["weapons"] = sorted((i for i, w in enumerate(weapons) if c["asset"] in (w["attacks"] or [])),
                              key=lambda i: (not weapons[i]["mesh"], weapons[i]["source"] != "start", i))
    files = set()
    for w in weapons:
        for f in (w["mesh"], (w.get("off") or {}).get("mesh"), (w.get("flail") or {}).get("head"), (w.get("flail") or {}).get("link")):
            if f: files.add(f)
    WEAPON_FILES.update(files)
    cpath = os.path.join(d, "check.json")
    checks = json.load(open(cpath, encoding="utf-8")) if os.path.exists(cpath) else []
    clips.sort(key=lambda x: (ORDER.index(x["kind"]), x["name"].lower()))
    HEROES.append({"id": hero, "title": TITLES.get(hero, hero), "clips": clips, "weapons": weapons, "checks": checks, "strings": strings, "grips": grips, "glb": glb})
    print(f"hero {hero}: {len(clips)} clips ({sum(1 for c in clips if c['weapons'])} with a weapon), {len(weapons)} weapons, "
          f"{kept} channels kept, {folded} folded to one key, {locked} root channels held, {len(glb) / 1e6:.1f} MB"
          + (f", bones not on the mesh: {sorted(missing)[:6]}" if missing else "") + (f", from the overlay: {overlaid}" if overlaid else "")
          + (", her mesh from the overlay" if mesh_over else "") + (f", {len(strings)} bow strings" if strings else ""))

META = [{"id": h["id"], "title": h["title"], "clips": h["clips"], "weapons": h["weapons"], "checks": h["checks"], "strings": h["strings"], "grips": h["grips"]} for h in HEROES]
PAGE = r"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Hero animations</title>
<style>
  html, body { margin: 0; height: 100%; background: #14171c; color: #e8e6e1; font: 14px/1.4 system-ui, "Segoe UI", sans-serif; overflow: hidden; }
  canvas { display: block; }
  #top { position: fixed; left: 16px; top: 14px; right: 16px; display: flex; gap: 14px; align-items: center; flex-wrap: wrap; }
  #top label, #keys label { color: #a7adb8; display: flex; gap: 8px; align-items: center; }
  #cap { position: fixed; left: 16px; top: 64px; max-width: min(46vw, 520px); }
  #cap b { display: block; font-size: 22px; font-weight: 600; }
  #cap span { color: #a7adb8; display: block; }
  #bar { position: fixed; left: 0; right: 0; bottom: 0; padding: 18px 12px 10px; background: linear-gradient(transparent, rgba(10, 12, 15, .9) 45%); }
  #scrub { display: flex; gap: 12px; align-items: center; max-width: 920px; margin: 0 auto 10px; }
  #seek { flex: 1; min-width: 0; height: 22px; accent-color: #c8553d; cursor: pointer; }
  #speed { width: 180px; accent-color: #f0b35a; cursor: pointer; }
  #speedv { min-width: 3.6em; font-variant-numeric: tabular-nums; color: #e8e6e1; }
  #time { color: #a7adb8; font-variant-numeric: tabular-nums; white-space: nowrap; min-width: 9.5em; text-align: right; }
  #keys { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; justify-content: center; }
  button, select { font: inherit; color: #e8e6e1; background: #262b33; border: 1px solid #3a414c; border-radius: 6px; padding: 7px 12px; cursor: pointer; }
  button:hover { background: #30363f; }
  button.on { background: #c8553d; border-color: #c8553d; color: #fff; }
  button:focus-visible, select:focus-visible, input:focus-visible { outline: 2px solid #f0b35a; outline-offset: 2px; }
  #clip { max-width: min(48vw, 380px); } #weapon { max-width: min(40vw, 300px); }
  #msg { position: fixed; inset: 0; display: flex; align-items: center; justify-content: center; color: #a7adb8; pointer-events: none; }
  .sep { width: 1px; height: 22px; background: #3a414c; }
</style></head><body>
<div id="top">
  <label>Hero <select id="hero"></select></label>
  <label>Animation <select id="clip"></select></label>
  <button id="prev" title="The animation before (Left arrow)">&larr;</button><button id="next" title="The animation after (Right arrow)">&rarr;</button>
  <label>Weapon <select id="weapon"></select></label>
</div>
<div id="cap"><b id="name">&nbsp;</b><span id="info"></span><span id="uses"></span></div>
<div id="msg">Loading ...</div>
<div id="bar">
  <div id="scrub"><input id="seek" type="range" min="0" max="1000" step="1" value="0" aria-label="Place in the animation"><span id="time">0.00 / 0.00 s</span></div>
  <div id="keys">
    <button id="rewind" title="Back to the start">Rewind</button>
    <button id="back" title="A frame back (,)">&#9664; Frame</button><button id="pause">Pause</button><button id="fwd" title="A frame on (.)">Frame &#9654;</button>
    <span class="sep"></span>
    <label>Speed <input id="speed" type="range" min="0.05" max="2" step="0.05" value="1" aria-label="Speed"><span id="speedv">1.00x</span></label>
    <button id="s1" title="Back to normal speed">1x</button>
    <span class="sep"></span>
    <button id="all" title="Each animation in turn">Play all</button>
  </div>
</div>
__DATA__
<script type="importmap">{ "imports": { "three": "https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.module.js", "three/addons/": "https://cdn.jsdelivr.net/npm/three@0.160.0/examples/jsm/" } }</script>
<script type="module">
import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';

const HEROES = __META__;
const $ = id => document.getElementById(id);
const state = { ready: false, hero: null, clip: null, weapon: null, error: null, frames: 0, clips: 0, height: 0 };
window.__heroview = state;
for (const h of HEROES) { const o = document.createElement('option'); o.value = h.id; o.textContent = h.title; $('hero').append(o); }

const renderer = new THREE.WebGLRenderer({ antialias: true });
renderer.setPixelRatio(Math.min(devicePixelRatio, 2)); renderer.setSize(innerWidth, innerHeight);
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap;
renderer.outputColorSpace = THREE.SRGBColorSpace; renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.toneMappingExposure = 1.1;
document.body.prepend(renderer.domElement);
const scene = new THREE.Scene(); scene.background = new THREE.Color(0x14171c); scene.fog = new THREE.Fog(0x14171c, 9, 24);
const camera = new THREE.PerspectiveCamera(35, innerWidth / innerHeight, 0.05, 100);
const controls = new OrbitControls(camera, renderer.domElement); controls.enableDamping = true; controls.minDistance = 0.6; controls.maxDistance = 12;
controls.maxPolarAngle = Math.PI * 0.495;
scene.add(new THREE.HemisphereLight(0xdfe6f2, 0x30343c, 1.5));
const sun = new THREE.DirectionalLight(0xfff1dc, 2.6); sun.castShadow = true; sun.shadow.mapSize.set(2048, 2048);
Object.assign(sun.shadow.camera, { left: -3, right: 3, top: 3, bottom: -3, near: 0.5, far: 20 }); sun.shadow.bias = -0.0005;
scene.add(sun, sun.target);
const rim = new THREE.DirectionalLight(0x8fb4ff, 1.2); scene.add(rim, rim.target);
const tile = document.createElement('canvas'); tile.width = tile.height = 256;
{ const g = tile.getContext('2d'); g.fillStyle = '#2a2f37'; g.fillRect(0, 0, 256, 256); g.strokeStyle = '#48505c'; g.lineWidth = 4; g.strokeRect(0, 0, 256, 256);
  g.strokeStyle = '#343a44'; g.lineWidth = 2; g.beginPath(); g.moveTo(128, 0); g.lineTo(128, 256); g.moveTo(0, 128); g.lineTo(256, 128); g.stroke(); }
const tex = new THREE.CanvasTexture(tile); tex.wrapS = tex.wrapT = THREE.RepeatWrapping; tex.repeat.set(60, 60); tex.colorSpace = THREE.SRGBColorSpace;
const floor = new THREE.Mesh(new THREE.PlaneGeometry(60, 60), new THREE.MeshStandardMaterial({ map: tex, roughness: 0.95 }));
floor.rotation.x = -Math.PI / 2; floor.receiveShadow = true; scene.add(floor);

// (a GLB from the page (one file) or the server (a folder))
async function bufferOf(kind, name) {
  const el = $('glb-' + kind + '-' + name);
  if (el) { const s = atob(el.textContent.trim()), a = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) a[i] = s.charCodeAt(i); return a.buffer; }
  const r = await fetch(kind + '/' + encodeURIComponent(name) + '.glb'); if (!r.ok) throw new Error(kind + '/' + name + '.glb: ' + r.status);
  return r.arrayBuffer();
}
const parse = buf => new Promise((ok, no) => new GLTFLoader().parse(buf, '', ok, no));

// (Unreal's axes and cm to glTF's: the exporter's own (x, z, y), its 0.01, and the quaternion's (-x, -z, -y, w))
const ueT = t => new THREE.Vector3(t[0] * 0.01, t[2] * 0.01, t[1] * 0.01);
const ueQ = q => new THREE.Quaternion(-q[0], -q[2], -q[1], q[3]);
const ueS = s => new THREE.Vector3(s[0], s[2], s[1]);
const meshes = {};                                                      // (each weapon GLB parsed once)
function weaponMesh(name) {
  if (!meshes[name]) meshes[name] = bufferOf('weapons', name).then(parse).then(g => {
    g.scene.traverse(o => { if (o.isMesh) { o.castShadow = true; if (o.material) o.material.metalness = Math.min(o.material.metalness, 0.6); } });
    return g.scene;
  });
  return meshes[name].then(s => s.clone(true));
}

const loaded = {};                                                       // (each hero parsed once, when first chosen)
let H = null, META = null, model = null, mixer = null, acts = {}, list = [], idx = 0, T = 0, paused = false, playAll = false, scrubbing = false, pelvis = null;
let held = [], heldFor = '', wantWeapon = '';
function fillClips() {
  const sel = $('clip'); sel.innerHTML = '';
  let group = null, k = '';
  list.forEach((c, i) => {
    if (c.kind !== k) { group = document.createElement('optgroup'); group.label = c.kind; sel.append(group); k = c.kind; }
    const o = document.createElement('option'); o.value = i; o.textContent = c.name + (c.weapons.some(w => META.weapons[w].mesh) ? '  \u2694' : ''); group.append(o);
  });
}
function pickHero(id) {
  const meta = HEROES.find(h => h.id === id); if (!meta) return;
  META = meta; wantWeapon = ''; state.error = '';
  state.ready = false; $('msg').textContent = 'Loading the ' + meta.title + ' ...'; $('msg').style.display = 'flex';
  const show = gltf => {
    if (H) scene.remove(H.root);
    H = gltf; model = gltf.model; mixer = gltf.mixer; acts = gltf.acts; pelvis = gltf.pelvis;
    scene.add(H.root); list = meta.clips.filter(c => acts[c.name]); fillClips();
    $('msg').style.display = 'none'; Object.assign(state, { ready: true, hero: id, clips: list.length, height: gltf.height });
    // (?clip=<part of an animation's name> opens on it, the first time; else her idle)
    const ask = (new URLSearchParams(location.search).get('clip') || '').toLowerCase();
    let want = ask && !state.asked ? list.findIndex(c => c.name.toLowerCase().includes(ask)) : -1; state.asked = true;
    if (want < 0) want = list.findIndex(c => /^idle$/i.test(c.name));
    play(want >= 0 ? want : 0);
    // (&t=<s>: that moment of it; &paused: held there (the list of 2026-12-19's audit))
    const qs = new URLSearchParams(location.search);
    if (qs.has('t') && !state.timed) { state.timed = true; T = Math.min(Math.max(0, +qs.get('t') || 0), dur() - 1e-4); pose(); }
    if (qs.has('paused')) setPaused(true);
    controls.target.set(0, gltf.height * 0.55, 0); camera.position.set(gltf.height * 1.5, gltf.height * 0.85, gltf.height * 2.3); controls.update();
    follow.set(0, 0, 0);
  };
  if (loaded[id]) return show(loaded[id]);
  bufferOf('heroes', id).then(parse).then(gltf => {
    const root = new THREE.Group(), m = gltf.scene; root.add(m);
    m.updateMatrixWorld(true);
    const box = new THREE.Box3().setFromObject(m, true);
    m.position.y = -box.min.y;                                           // (her feet on the floor, her own size)
    m.traverse(o => { if (o.isMesh) { o.castShadow = true; o.frustumCulled = false; if (o.material) { o.material.metalness = 0; o.material.roughness = Math.max(o.material.roughness, 0.6); } } });
    const mx = new THREE.AnimationMixer(m), a = {};
    for (const c of gltf.animations) { const x = mx.clipAction(c); x.play(); x.setEffectiveWeight(0); a[c.name] = x; }
    const pel = m.getObjectByName('pelvis') || m;
    // (each clip set down so its lowest body bone is where hers is at rest: a rider's clip carries its mount's seat)
    const bones = []; m.traverse(o => { if (o.isBone && !/^(root|ik_)/i.test(o.name)) bones.push(o); });
    const lowest = () => { m.updateMatrixWorld(true); let y = Infinity; const v = new THREE.Vector3(); for (const b of bones) { b.getWorldPosition(v); y = Math.min(y, v.y); } return y; };
    loaded[id] = { root, model: m, mixer: mx, acts: a, pelvis: pel, height: +(box.max.y - box.min.y).toFixed(3), bones, lowest, rest: lowest(), baseY: m.position.y, ground: {} };
    if (META === meta) show(loaded[id]);   // (another hero picked while this one loaded: keep it, show the one picked; PR #308's review)
  }).catch(e => { if (META !== meta) return; state.error = String(e); $('msg').textContent = 'The model did not load: ' + e; });
}
const dur = () => acts[list[idx].name].getClip().duration;
let loopsDone = 0;

// ---- the weapon in her hand
function dropHeld() { for (const g of held) g.parent && g.parent.remove(g); held = []; heldFor = ''; bow = null; }
// ---- a bow's string bent round her (anim_aim_fix.py's points, in the bow's own frame, tenths of a millimetre, key by key): the mesh's own
// straight string hidden and a cord drawn through them; what is wound on the string's middle goes with it
let bow = null;
const CORD = 6;
function stringOf(mesh) { const f = list[idx] && list[idx].asset.split('/').pop().split('.')[0]; return (META.strings || []).find(s => s.mesh === mesh && s.clip === f); }
function readyString(g, m, mesh) {
  const s = (META.strings || []).find(x => x.mesh === mesh); if (!s) return;
  const n = s.points[0].length / 3, inBox = (b, x, y, z, e) => b && x > b.lo[0] - e && x < b.hi[0] + e && y > b.lo[1] - e && y < b.hi[1] + e && z > b.lo[2] - e && z < b.hi[2] + e;
  const parts = []; let look = null;
  m.updateMatrixWorld(true);
  m.traverse(o => { if (!o.isMesh || !o.geometry.index) return;
    const own = o.geometry, geo = own.clone(), P = own.attributes.position, I = own.index, keep = [], wrap = [];
    const isStr = new Uint8Array(P.count);
    for (let i = 0; i < P.count; i++) { const x = P.getX(i), y = P.getY(i), z = P.getZ(i);
      if (inBox(s.box, x, y, z, 1e-4)) isStr[i] = 1; else if (inBox(s.wrap, x, y, z, 1e-4)) wrap.push(i); }
    for (let i = 0; i < I.count; i += 3) { const a = I.getX(i), b = I.getX(i + 1), c = I.getX(i + 2);
      if (isStr[a] && isStr[b] && isStr[c]) { look = o.material; continue; } keep.push(a, b, c); }
    geo.setIndex(keep); parts.push({ o, own, geo, wrap }); });
  if (!look) { state.error = 'no string found on ' + mesh; return; }
  const geo = new THREE.BufferGeometry(), ix = [];
  geo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(n * CORD * 3), 3)); geo.setAttribute('normal', new THREE.BufferAttribute(new Float32Array(n * CORD * 3), 3));
  for (let i = 0; i + 1 < n; i++) for (let k = 0; k < CORD; k++) { const a = i * CORD + k, b = i * CORD + (k + 1) % CORD; ix.push(a, b, a + CORD, b, b + CORD, a + CORD); }
  geo.setIndex(ix);
  const cord = new THREE.Mesh(geo, new THREE.MeshStandardMaterial({ color: 0xcfc4aa, roughness: 0.8, side: THREE.DoubleSide })); cord.castShadow = true; cord.frustumCulled = false; g.add(cord);
  bow = { mesh, parts, cord, n };
}
function poseString() {
  if (!bow) return;
  const s = stringOf(bow.mesh); bow.cord.visible = !!s;
  for (const p of bow.parts) p.o.geometry = s ? p.geo : p.own;
  if (!s) return;
  const t = Math.min(T, s.t[s.t.length - 1]); let k = 0; while (k + 2 < s.t.length && s.t[k + 1] <= t) k++;
  const u = Math.min(1, Math.max(0, (t - s.t[k]) / Math.max(1e-6, s.t[k + 1] - s.t[k]))), A = s.points[k], B = s.points[k + 1], n = bow.n, p = [];
  for (let i = 0; i < n; i++) p.push(new THREE.Vector3(...[0, 1, 2].map(c => (A[3 * i + c] * (1 - u) + B[3 * i + c] * u) * 1e-4)));
  const P = bow.cord.geometry.attributes.position, N = bow.cord.geometry.attributes.normal, d = new THREE.Vector3(), a = new THREE.Vector3(), b = new THREE.Vector3(), v = new THREE.Vector3();
  for (let i = 0; i < n; i++) { d.copy(p[Math.min(n - 1, i + 1)]).sub(p[Math.max(0, i - 1)]).normalize(); a.set(0, 0, 1).addScaledVector(d, -d.z).normalize(); b.crossVectors(d, a);
    for (let c = 0; c < CORD; c++) { const h = 2 * Math.PI * c / CORD; v.set(0, 0, 0).addScaledVector(a, Math.cos(h)).addScaledVector(b, Math.sin(h));
      N.setXYZ(i * CORD + c, v.x, v.y, v.z); P.setXYZ(i * CORD + c, p[i].x + v.x * s.r, p[i].y + v.y * s.r, p[i].z + v.z * s.r); } }
  P.needsUpdate = N.needsUpdate = true;
  // (the string's own place at a height, and how far the bent one is from it)
  const x0 = (s.box.lo[0] + s.box.hi[0]) / 2, z0 = (s.box.lo[2] + s.box.hi[2]) / 2, y0 = s.box.lo[1], y1 = s.box.hi[1];
  for (const q of bow.parts) if (q.wrap.length) { const O = q.own.attributes.position, G = q.geo.attributes.position;
    for (const i of q.wrap) { const f = (O.getY(i) - y0) / (y1 - y0) * (n - 1), j = Math.min(n - 2, Math.max(0, Math.floor(f))), w = f - j, c = v.copy(p[j]).lerp(p[j + 1], w);
      G.setXYZ(i, O.getX(i) + c.x - x0, c.y, O.getZ(i) + c.z - z0); } G.needsUpdate = true; }
}
// (a clip that holds its weapons another way than the game: clip_grips.json's turn of the hand's frame, before the grip)
function clipGrip(bone) { const f = list[idx] && list[idx].asset.split('/').pop().split('.')[0]; return (META.grips || []).find(x => x.clip === f && x.bone === bone); }
function frameOn(bone, grip, plain) {
  const g = new THREE.Group(); g.position.copy(ueT(grip.t)); g.quaternion.copy(ueQ(grip.q)); g.scale.copy(ueS(grip.s));
  const b = model.getObjectByName(bone); if (!b) return null; const t = plain ? null : clipGrip(bone);
  if (t) { const o = new THREE.Group(); new THREE.Matrix4().fromArray(t.turn).decompose(o.position, o.quaternion, o.scale); o.add(g); b.add(o); held.push(o); } else b.add(g);
  held.push(g); return g;
}
async function hold(wi, plain) {
  const own = !plain && (clipGrip('hand_r') || clipGrip('hand_l')), key = META.id + ':' + wi + (own ? ':' + own.clip : '');
  if (heldFor === key) return; dropHeld(); heldFor = key; state.weapon = null;
  if (wi === '' || wi < 0) return;
  const w = META.weapons[wi]; if (!w || !w.mesh) return;
  const g = frameOn(w.bone, w.grip, plain); if (!g) { state.error = 'no bone ' + w.bone; return; }
  g.name = 'weapon'; const m = await weaponMesh(w.mesh); if (heldFor !== key) return; g.add(m); readyString(g, m, w.mesh);
  if (w.off && w.off.mesh) { const o = frameOn(w.off.bone, w.off.grip, plain); if (o) { const om = await weaponMesh(w.off.mesh); if (heldFor === key) o.add(om); } }
  if (w.flail && w.flail.head) {
    // (the chain straight on from the haft: each link FlailPitch29 cm on from the tip, the head after the last; +X along the way)
    const tip = new THREE.Vector3(...w.flail.tip), way = tip.clone().normalize(), turn = new THREE.Quaternion().setFromUnitVectors(new THREE.Vector3(1, 0, 0), way);
    const q = [turn.x, turn.y, turn.z, turn.w];
    const put = async (name, d) => { const p = tip.clone().addScaledVector(way, d), n = new THREE.Group(); n.position.copy(ueT([p.x, p.y, p.z])); n.quaternion.copy(ueQ(q)); n.add(await weaponMesh(name)); if (heldFor === key) g.add(n); };
    for (let i = 0; i < w.flail.links && w.flail.link; i++) await put(w.flail.link, w.flail.pitch * (i + 0.5));
    await put(w.flail.head, w.flail.pitch * w.flail.links);
  }
  state.weapon = w.name; pose();
}
function fillWeapons(c) {
  const sel = $('weapon'); sel.innerHTML = '';
  const withMesh = c.weapons.filter(i => META.weapons[i].mesh);
  const none = document.createElement('option'); none.value = ''; none.textContent = withMesh.length ? 'none (bare hands)' : 'none used'; sel.append(none);
  for (const i of withMesh) { const w = META.weapons[i]; const o = document.createElement('option'); o.value = i;
    o.textContent = (w.label || w.name) + (w.source === 'start' ? ' (starts with)' : ''); sel.append(o); }
  sel.disabled = !withMesh.length;
  // (the weapon chosen last if this clip is used with it, else the first: her own before found ones)
  const again = withMesh.find(i => (META.weapons[i].label || META.weapons[i].name) === wantWeapon);
  sel.value = again !== undefined ? String(again) : withMesh.length ? String(withMesh[0]) : '';
  const others = c.weapons.filter(i => !META.weapons[i].mesh).map(i => META.weapons[i].label || META.weapons[i].name);
  const names = c.weapons.map(i => META.weapons[i].label || META.weapons[i].name);
  $('uses').textContent = names.length ? 'Used by ' + names.length + ': ' + [...new Set(names)].slice(0, 6).join(', ') + (new Set(names).size > 6 ? ' ...' : '')
    : (others.length ? '' : 'No weapon attacks with this animation');
  hold(sel.value === '' ? '' : +sel.value);
}

function play(i) {
  if (!list.length) { $('name').textContent = 'No animations'; $('info').textContent = 'none of her clips matched her bones'; state.clip = null; return; }
  idx = (i + list.length) % list.length; T = 0; loopsDone = 0;
  for (const n in acts) acts[n].setEffectiveWeight(0);
  const c = list[idx]; $('clip').value = String(idx); $('name').textContent = c.name;
  if (H.ground[c.name] === undefined) {
    const a = acts[c.name], d = a.getClip().duration; let low = Infinity;
    model.position.y = H.baseY; a.setEffectiveWeight(1);
    for (let k = 0; k < 12; k++) { a.time = d * k / 12; mixer.update(0); low = Math.min(low, H.lowest()); }
    a.setEffectiveWeight(0); H.ground[c.name] = H.rest - low;
  }
  model.position.y = H.baseY + H.ground[c.name];
  $('info').textContent = c.kind + ' \u00b7 ' + dur().toFixed(2) + ' s \u00b7 ' + c.asset.split('/').pop();
  state.clip = c.name; fillWeapons(c); pose();
}
const follow = new THREE.Vector3();
function pose() {
  if (!list.length) return;
  for (const n in acts) acts[n].setEffectiveWeight(0);
  const a = acts[list[idx].name]; a.time = Math.min(T, dur() - 1e-4); a.setEffectiveWeight(1); mixer.update(0); poseString();
  model.updateMatrixWorld(true);
  const f = pelvis.getWorldPosition(new THREE.Vector3()); f.y = 0;
  const d = f.clone().sub(follow); follow.copy(f); camera.position.add(d); controls.target.add(d);
  floor.position.set(Math.round(f.x), 0, Math.round(f.z));
  sun.target.position.copy(f); sun.position.copy(f).add(new THREE.Vector3(3, 6, 4));
  rim.target.position.copy(f); rim.position.copy(f).add(new THREE.Vector3(-4, 3, -5));
  if (!scrubbing) $('seek').value = Math.round(1000 * T / dur());
  $('time').textContent = T.toFixed(2) + ' / ' + dur().toFixed(2) + ' s';
}
function setPaused(p) { paused = p; $('pause').textContent = p ? 'Play' : 'Pause'; $('pause').classList.toggle('on', p); }
const step = k => { if (!state.ready || !list.length) return; setPaused(true); T = Math.min(Math.max(0, T + k / 30), dur() - 1e-3); pose(); };
const setSpeed = v => { $('speed').value = v; $('speedv').textContent = (+v).toFixed(2) + 'x'; };
$('hero').onchange = () => { dropHeld(); pickHero($('hero').value); };
$('clip').onchange = () => { playAll = false; $('all').classList.remove('on'); play(+$('clip').value); };
$('weapon').onchange = () => { const v = $('weapon').value; wantWeapon = v === '' ? '' : (META.weapons[+v].label || META.weapons[+v].name); hold(v === '' ? '' : +v); };
$('prev').onclick = () => { if (state.ready) play(idx - 1); };
$('next').onclick = () => { if (state.ready) play(idx + 1); };
$('pause').onclick = () => setPaused(!paused);
$('rewind').onclick = () => { T = 0; pose(); };
$('back').onclick = () => step(-1); $('fwd').onclick = () => step(1);
$('speed').oninput = () => setSpeed($('speed').value); $('s1').onclick = () => setSpeed(1);
$('all').onclick = () => { playAll = !playAll; $('all').classList.toggle('on', playAll); if (playAll) { setPaused(false); play(0); } };
const seek = $('seek');
seek.addEventListener('pointerdown', () => { scrubbing = true; }); addEventListener('pointerup', () => { scrubbing = false; });
seek.addEventListener('input', () => { if (!state.ready) return; T = Math.min(dur() - 1e-3, dur() * seek.value / 1000); pose(); });
addEventListener('keydown', e => { if (e.target.tagName === 'SELECT' || e.target.type === 'range') return;
  if (e.key === 'ArrowRight') $('next').click(); if (e.key === 'ArrowLeft') $('prev').click(); if (e.key === ',') step(-1); if (e.key === '.') step(1);
  if (e.key === ' ') { e.preventDefault(); setPaused(!paused); } });
addEventListener('resize', () => { camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix(); renderer.setSize(innerWidth, innerHeight); });
const clock = new THREE.Clock();
renderer.setAnimationLoop(() => {
  const dt = Math.min(clock.getDelta(), 0.1);
  if (state.ready && !paused && !scrubbing && list.length) {
    T += dt * +$('speed').value;
    if (T >= dur()) { T -= dur(); loopsDone++; if (playAll && loopsDone >= (dur() > 2.5 ? 1 : 2)) play(idx + 1); }
    pose();
  }
  controls.update(); renderer.render(scene, camera); state.frames++;
});

// ---- the test: 922's check.json against the page (cm between where the game and the page put the weapon's two points)
// (a bone where the page has it, in her model's frame, cm: for comparing a clip with the game's pose)
state.bone = name => { const b = model && model.getObjectByName(name); if (!b) return null; model.updateMatrixWorld(true);
  const p = model.worldToLocal(b.getWorldPosition(new THREE.Vector3())); return { x: +(p.x * 100).toFixed(2), y: +(p.y * 100).toFixed(2), z: +(p.z * 100).toFixed(2), clip: state.clip, t: +T.toFixed(4) }; };
state.check = async () => {
  const out = [], was = paused; setPaused(true);
  for (const h of HEROES) {
    if (!h.checks.length) continue;
    pickHero(h.id); const t0 = performance.now();
    while ((!state.ready || state.hero !== h.id) && !state.error && performance.now() - t0 < 120000) await new Promise(r => setTimeout(r, 50));
    if (!state.ready || state.hero !== h.id) { out.push({ hero: h.id, error: 'the model did not load: ' + (state.error || 'timed out') }); continue; }
    for (const c of h.checks) {
      const ci = list.findIndex(x => x.asset === c.clip), wi = META.weapons.findIndex(w => w.name === c.weapon && w.attacks.includes(c.clip) && w.mesh);
      if (ci < 0 || wi < 0) { out.push({ hero: h.id, weapon: c.weapon, error: ci < 0 ? 'clip not in the page' : 'weapon not in the page' }); continue; }
      play(ci); await hold(wi, true); T = c.time; pose();
      const g = held.find(x => x.name === 'weapon'); g.updateMatrixWorld(true); model.updateMatrixWorld(true);
      const at = p => model.worldToLocal(g.localToWorld(new THREE.Vector3(...p)));
      const o = at([0, 0, 0]), f = at(c.far_local);
      out.push({ hero: h.id, weapon: c.weapon, clip: c.clip.split('/').pop(), t: c.time,
        origin_cm: +(o.distanceTo(new THREE.Vector3(...c.origin)) * 100).toFixed(2), far_cm: +(f.distanceTo(new THREE.Vector3(...c.far)) * 100).toFixed(2),
        bones: { root: state.bone('root'), pelvis: state.bone('pelvis'), [c.bone]: state.bone(c.bone) } });
    }
  }
  setPaused(was); state.checked = out; return out;
};
// ---- the list of 2026-12-19 (hero_viewer_audit30.py): one frame of a clip held, seen from a named side, the panels hidden
// view: front (glTF +Z, the way she faces), back, left, right (her right: glTF -X), three (front and right), top, or the camera's
// way from her as [x, y, z]; dist in her heights; at: a bone's name to aim at instead of her pelvis (a close picture of a joint)
state.view = (v, dist, at) => {
  // (aimed at her pelvis where it is: a roll or a fall keeps her near the floor)
  const h = H ? H.height : 1.7, d = (dist || 1.6) * h, b = at && model ? model.getObjectByName(at) : null;
  const c = b ? b.getWorldPosition(new THREE.Vector3()) : pelvis ? pelvis.getWorldPosition(new THREE.Vector3()) : follow.clone(); if (!b && !pelvis) c.y = h * 0.55;
  const dirs = { front: [0, 0.15, 1], back: [0, 0.15, -1], right: [-1, 0.15, 0], left: [1, 0.15, 0], three: [-0.75, 0.3, 0.75], top: [0.05, 1, 0.15] };
  const w = new THREE.Vector3(...(Array.isArray(v) ? v : dirs[v] || dirs.three)).normalize();
  controls.target.copy(c); camera.position.copy(c).addScaledVector(w, d); camera.lookAt(c); controls.update();
};
state.shoot = async o => {
  if (o.hero && (!META || META.id !== o.hero)) { pickHero(o.hero); const t0 = performance.now();
    while ((!state.ready || state.hero !== o.hero) && !state.error && performance.now() - t0 < 120000) await new Promise(r => setTimeout(r, 50)); }
  if (!state.ready || state.hero !== o.hero) return { error: state.error || ('not ready: ' + o.hero) };
  const short = a => a.split('/').pop().split('.')[0];      // (922's export names a clip by its asset)
  const ci = list.findIndex(c => c.name === o.clip || c.asset === o.clip || short(c.asset) === o.clip); if (ci < 0) return { error: 'no clip ' + o.clip };
  setPaused(true); play(ci);
  if (o.weapon !== undefined && o.weapon !== null) {
    // (play() starts its own hold of the clip's weapon without waiting: wait for the asked one to be in her hand)
    const wi = META.weapons.findIndex(w => w.name === o.weapon && w.mesh); await hold(wi < 0 ? '' : wi);
    const want = wi < 0 ? null : META.weapons[wi].name, t0 = performance.now();
    while (state.weapon !== want && !state.error && performance.now() - t0 < 60000) await new Promise(r => setTimeout(r, 50));
    if (state.weapon !== want) return { error: 'weapon not held: ' + o.weapon };
  }
  T = Math.min(Math.max(0, +o.t || 0), dur() - 1e-4); pose(); state.view(o.view, o.dist, o.at);
  for (const el of document.querySelectorAll('body > div')) el.style.visibility = o.panels ? '' : 'hidden';
  await new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)));
  return { hero: META.id, clip: list[idx].name, t: +T.toFixed(4), weapon: state.weapon };
};
const asked = new URLSearchParams(location.search).get('hero');
const first = HEROES.find(h => asked && h.id.toLowerCase() === asked.toLowerCase()) || HEROES[0];
$('hero').value = first.id; pickHero(first.id);
</script></body></html>
"""
if ONE_FILE:
    data = "\n".join([f'<script type="application/octet-stream" id="glb-heroes-{h["id"]}">{base64.b64encode(h["glb"]).decode("ascii")}</script>' for h in HEROES]
                     + [f'<script type="application/octet-stream" id="glb-weapons-{f}">{base64.b64encode(weapon_glb(f)).decode("ascii")}</script>'
                        for f in sorted(WEAPON_FILES)])
    page = PAGE.replace("__META__", json.dumps(META)).replace("__DATA__", data)
    open(A.out, "w", encoding="utf-8", newline="\n").write(page)
    print("hero viewer", A.out, f"{len(page) / 1e6:.1f} MB", {h["id"]: len(h["clips"]) for h in HEROES})
else:
    # (a folder made anew: the page, each hero's merged GLB, the weapons her clips use)
    for sub in ("heroes", "weapons"):
        p = os.path.join(A.out, sub)
        if os.path.isdir(p): shutil.rmtree(p)
        os.makedirs(p)
    for h in HEROES: open(os.path.join(A.out, "heroes", h["id"] + ".glb"), "wb").write(h["glb"])
    for f in sorted(WEAPON_FILES): open(os.path.join(A.out, "weapons", f + ".glb"), "wb").write(weapon_glb(f))
    page = PAGE.replace("__META__", json.dumps(META)).replace("__DATA__", "")
    open(os.path.join(A.out, "index.html"), "w", encoding="utf-8", newline="\n").write(page)
    size = sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(A.out) for f in fs)
    print("hero viewer", A.out, f"{size / 1e6:.1f} MB", {h["id"]: len(h["clips"]) for h in HEROES}, f"{len(WEAPON_FILES)} weapon meshes")
