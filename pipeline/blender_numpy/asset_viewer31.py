"""The list of 2026-12-24 (docs/improvements31.txt: "test how they look in the three.js server to see if they can match close to the
aesthetics guide"): a three.js page of the list's new Blender pieces, each GLB alone or several laid together as a small scene, beside the
picture they are made after.

    python asset_viewer31.py build <assets.json> <folder>
        writes <folder>/index.html, <folder>/assets.json and copies the GLBs (and the reference pictures: this machine only, the folder is
        under renders/, never committed) into it
    python hero_viewer_serve.py <folder> --port 8931                  serves it (http://127.0.0.1:8931/)
    python asset_viewer31.py shots <folder> <out_dir> [--only id,id] [--url http://127.0.0.1:8931/] [--size 1024x1024]
        every asset's views pictured by headless Chrome (hero_viewer_shoot30.mjs: the page answers to the same window.__heroview), and a
        sheet <out_dir>/<id>_sheet.png of the reference beside its views (needs Pillow)

assets.json: {"assets": [{"id", "title", "ref": <picture or null>, "light": "noon|dusk|night|forge|arcane|fog", "ground": "#rrggbb",
"parts": [{"glb": <path>, "at": [x, y, z] (metres, Blender's axes: +X, +Y, up +Z), "yaw": degrees, "scale": 1}], "clip": <name or null>,
"views": [{"name", "az": degrees, "el": degrees, "dist": metres, "look": [x, y, z], "fov": 45, "t": seconds into the clip}]}]}. Paths are relative to assets.json.
Page: ?id=<asset>; drag to turn, the wheel to zoom."""
import json, os, shutil, subprocess, sys

PAGE = r"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>List 31 pieces</title>
<style>
  html, body { margin: 0; height: 100%; background: #14171c; color: #e8e6e1; font: 14px/1.4 system-ui, "Segoe UI", sans-serif; overflow: hidden; }
  #bar { position: fixed; left: 12px; top: 12px; z-index: 2; display: flex; gap: 8px; align-items: center; background: #0b0d11cc; padding: 8px 10px; border-radius: 8px; }
  #bar select { background: #20242c; color: inherit; border: 1px solid #3a404c; border-radius: 6px; padding: 4px 6px; font: inherit; }
  #ref { position: fixed; right: 12px; top: 12px; width: 34vw; max-height: 90vh; object-fit: contain; border-radius: 8px; z-index: 1; }
  body.shoot #bar, body.shoot #ref { display: none; }
</style>
<script type="importmap">{ "imports": { "three": "https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.module.js", "three/addons/": "https://cdn.jsdelivr.net/npm/three@0.160.0/examples/jsm/" } }</script>
</head><body>
<div id="bar"><select id="which" aria-label="Piece"></select><select id="view" aria-label="View"></select><select id="light" aria-label="Light"></select><span id="info"></span></div>
<img id="ref" alt="The reference picture">
<script type="module">
import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';
const api = window.__heroview = { ready: false, error: null };
const $ = id => document.getElementById(id);
const renderer = new THREE.WebGLRenderer({ antialias: true, preserveDrawingBuffer: true });
renderer.setSize(innerWidth, innerHeight); renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap;
renderer.toneMapping = THREE.ACESFilmicToneMapping; document.body.appendChild(renderer.domElement);
const scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(45, innerWidth / innerHeight, 0.05, 2000);
const controls = new OrbitControls(camera, renderer.domElement);
const pmrem = new THREE.PMREMGenerator(renderer);
// (what metal reflects: the light's own sky over its ground, paler at the horizon, with its sun)
function surroundings(L) {
  const w = new THREE.Scene(), g = new THREE.SphereGeometry(50, 32, 24), p = g.attributes.position, c = new Float32Array(p.count * 3);
  const sky = new THREE.Color(L.sky), gr = new THREE.Color(L.hemi[1]), hz = sky.clone().lerp(new THREE.Color(0xffffff), 0.45), q = new THREE.Color();
  for (let i = 0; i < p.count; i++) { const h = p.getY(i) / 50; if (h >= 0) q.copy(hz).lerp(sky, Math.min(1, h * 1.6)); else q.copy(hz).lerp(gr, Math.min(1, -h * 6)); q.toArray(c, i * 3); }
  g.setAttribute('color', new THREE.BufferAttribute(c, 3)); w.add(new THREE.Mesh(g, new THREE.MeshBasicMaterial({ vertexColors: true, side: THREE.BackSide })));
  const a = L.sun[2] * Math.PI / 180, e = L.sun[3] * Math.PI / 180, s = new THREE.Mesh(new THREE.SphereGeometry(4), new THREE.MeshBasicMaterial({ color: new THREE.Color(L.sun[0]).multiplyScalar(L.sun[1] * 6) }));
  s.position.set(Math.cos(a) * Math.cos(e) * 40, Math.sin(e) * 40, Math.sin(a) * Math.cos(e) * 40); w.add(s); return pmrem.fromScene(w, 0.02).texture;
}
const hemi = new THREE.HemisphereLight(0xffffff, 0x444444, 1), sun = new THREE.DirectionalLight(0xffffff, 1);
sun.castShadow = true; sun.shadow.mapSize.set(4096, 4096); sun.shadow.bias = -0.0004; sun.shadow.normalBias = 0.05; scene.add(hemi, sun, sun.target);
const ground = new THREE.Mesh(new THREE.PlaneGeometry(600, 600), new THREE.MeshStandardMaterial({ color: 0x77736b, roughness: 0.95 }));
ground.rotation.x = -Math.PI / 2; ground.receiveShadow = true; scene.add(ground);
const composer = new EffectComposer(renderer); composer.addPass(new RenderPass(scene, camera));
const bloom = new UnrealBloomPass(new THREE.Vector2(innerWidth, innerHeight), 0.35, 0.5, 1.0); composer.addPass(bloom); composer.addPass(new OutputPass());
// (sky, fog colour and distance, the sun's colour, strength and direction (azimuth, height), the sky light, the environment, exposure, bloom)
const LIGHTS = {
  noon:   { sky: 0x86b4e6, fog: [120, 700], sun: [0xfff2dc, 3.6, 35, 52], hemi: [0xcfe2ff, 0x8a8070, 1.1], env: 0.45, ex: 1.0, bloom: 0.15 },
  dusk:   { sky: 0xc98a62, fog: [60, 420], sun: [0xffb070, 2.8, 70, 14], hemi: [0x8fa0c8, 0x5a4638, 0.8], env: 0.3, ex: 1.0, bloom: 0.35 },
  night:  { sky: 0x10151f, fog: [40, 320], sun: [0x9db8ff, 0.5, -40, 55], hemi: [0x41527a, 0x1c1c22, 0.7], env: 0.08, ex: 1.2, bloom: 0.6 },
  forge:  { sky: 0x4a443f, fog: [25, 220], sun: [0xffc48a, 1.2, 60, 32], hemi: [0x8a8078, 0x5a2f18, 0.7], env: 0.2, ex: 1.1, bloom: 0.6 },
  arcane: { sky: 0x3b4666, fog: [35, 300], sun: [0xbfcaff, 1.3, -50, 40], hemi: [0x8a8fd0, 0x4a3a4a, 0.8], env: 0.2, ex: 1.1, bloom: 0.6 },
  fog:    { sky: 0xaab4c2, fog: [30, 260], sun: [0xfff2e0, 2.0, 40, 40], hemi: [0xc8d2e2, 0x807a70, 1.0], env: 0.4, ex: 1.0, bloom: 0.15 } };
let cur = null, group = new THREE.Group(), mixers = [], sunOff = new THREE.Vector3(), radius = 10; scene.add(group);
const loader = new GLTFLoader(), cache = new Map();
const D = await (await fetch('assets.json')).json();
const load = u => { if (!cache.has(u)) cache.set(u, loader.loadAsync(u)); return cache.get(u); };
function setLight(n) {
  const L = LIGHTS[n] || LIGHTS.noon; scene.background = new THREE.Color(L.sky); scene.fog = new THREE.Fog(L.sky, L.fog[0], L.fog[1]);
  sun.color.set(L.sun[0]); sun.intensity = L.sun[1]; const a = L.sun[2] * Math.PI / 180, e = L.sun[3] * Math.PI / 180;
  sunOff.set(Math.cos(a) * Math.cos(e), Math.sin(e), Math.sin(a) * Math.cos(e)); hemi.color.set(L.hemi[0]); hemi.groundColor.set(L.hemi[1]); hemi.intensity = L.hemi[2];
  if (scene.environment) scene.environment.dispose(); scene.environment = surroundings(L); scene.environmentIntensity = Math.min(1, L.env * 1.6);
  renderer.toneMappingExposure = L.ex; bloom.strength = L.bloom; aimSun();
}
function aimSun() {
  const box = new THREE.Box3().setFromObject(group), c = box.isEmpty() ? new THREE.Vector3() : box.getCenter(new THREE.Vector3());
  radius = box.isEmpty() ? 10 : box.getSize(new THREE.Vector3()).length() / 2; sun.target.position.copy(c); sun.position.copy(c).addScaledVector(sunOff, radius * 2.5 + 5);
  const s = sun.shadow.camera; s.left = s.bottom = -radius; s.right = s.top = radius; s.near = 0.1; s.far = radius * 5 + 20; s.updateProjectionMatrix();
}
// (Blender's axes to three.js's as the GLTF exporter writes them: x, z, -y)
const at = p => new THREE.Vector3(p[0], p[2], -p[1]);
async function show(id) {
  const A = D.assets.find(a => a.id === id) || D.assets[0]; cur = A; group.clear(); mixers = []; let tris = 0;
  for (const p of A.parts) {
    const g = await load(p.glb); const o = A.parts.filter(q => q.glb === p.glb).length > 1 ? g.scene.clone(true) : g.scene;
    const h = new THREE.Group(); h.add(o); h.position.copy(at(p.at || [0, 0, 0])); h.rotation.y = (p.yaw || 0) * Math.PI / 180; h.scale.setScalar(p.scale || 1); group.add(h);
    o.traverse(m => { if (m.isMesh) { m.castShadow = m.receiveShadow = true; m.frustumCulled = false; const n = m.geometry; tris += (n.index ? n.index.count : n.attributes.position.count) / 3; } });
    if (g.animations.length && A.clip !== null) { const mx = new THREE.AnimationMixer(o), c = g.animations.find(q => q.name === A.clip) || g.animations[0]; mx.clipAction(c).play(); mixers.push(mx); }
  }
  ground.material.color.set(A.ground || '#77736b'); ground.visible = A.ground !== 'none';
  setLight(A.light || 'noon'); $('light').value = A.light || 'noon';
  $('ref').src = A.ref || ''; $('ref').style.display = A.ref ? '' : 'none';
  $('view').innerHTML = A.views.map((v, i) => `<option value="${i}">${v.name}</option>`).join(''); setView(A.views[0]);
  $('which').value = A.id; $('info').textContent = `${Math.round(tris).toLocaleString()} triangles`; return Math.round(tris);
}
function setView(v) {
  const a = v.az * Math.PI / 180, e = v.el * Math.PI / 180, l = at(v.look || [0, 0, 0]);
  camera.fov = v.fov || 45; camera.updateProjectionMatrix(); controls.target.copy(l);
  camera.position.copy(l).add(new THREE.Vector3(Math.cos(a) * Math.cos(e), Math.sin(e), -Math.sin(a) * Math.cos(e)).multiplyScalar(v.dist)); controls.update();
}
api.shoot = async j => {
  try {
    document.body.classList.add('shoot'); const tris = await show(j.id); if (j.light) setLight(j.light); setView(cur.views[j.view || 0]);
    for (const m of mixers) m.setTime(j.t || 0);
    composer.render(); await new Promise(r => setTimeout(r, 60)); composer.render(); return { tris };
  } catch (e) { return { error: String(e) }; }
};
$('which').innerHTML = D.assets.map(a => `<option value="${a.id}">${a.title || a.id}</option>`).join('');
$('light').innerHTML = Object.keys(LIGHTS).map(n => `<option>${n}</option>`).join('');
$('which').onchange = e => show(e.target.value); $('view').onchange = e => setView(cur.views[+e.target.value]); $('light').onchange = e => setLight(e.target.value);
addEventListener('resize', () => { renderer.setSize(innerWidth, innerHeight); composer.setSize(innerWidth, innerHeight); camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix(); });
const clock = new THREE.Clock();
renderer.setAnimationLoop(() => { const dt = clock.getDelta(); if (!document.body.classList.contains('shoot')) { for (const m of mixers) m.update(dt); controls.update(); composer.render(); } });
try { await show(new URLSearchParams(location.search).get('id')); api.ready = true; } catch (e) { api.error = String(e); $('info').textContent = String(e); }
</script></body></html>
"""


def opt(args, name, default):
    if name in args:
        i = args.index(name); v = args[i + 1]; del args[i:i + 2]; return v
    return default


def build(src, folder):
    base = os.path.dirname(os.path.abspath(src)); D = json.load(open(src, encoding="utf-8"))
    os.makedirs(os.path.join(folder, "glb"), exist_ok=True); os.makedirs(os.path.join(folder, "ref"), exist_ok=True)

    def take(p, sub):
        full = p if os.path.isabs(p) else os.path.join(base, p)
        if not os.path.exists(full): raise SystemExit(f"missing: {full}")
        to = os.path.join(folder, sub, os.path.basename(full))
        if not os.path.exists(to) or os.path.getmtime(to) < os.path.getmtime(full): shutil.copy2(full, to)
        return f"{sub}/{os.path.basename(full)}"
    for a in D["assets"]:
        for p in a["parts"]: p["glb"] = take(p["glb"], "glb")
        if a.get("ref"): a["ref"] = take(a["ref"], "ref")
        a.setdefault("views", [{"name": "front", "az": -70, "el": 12, "dist": 20, "look": [0, 0, 3]}])
    with open(os.path.join(folder, "assets.json"), "w", encoding="utf-8", newline="\n") as f: json.dump(D, f, indent=1)
    with open(os.path.join(folder, "index.html"), "w", encoding="utf-8", newline="\n") as f: f.write(PAGE)
    print(f"{len(D['assets'])} assets in {folder}")


def shots(folder, out, only, url, size):
    from PIL import Image
    D = json.load(open(os.path.join(folder, "assets.json"), encoding="utf-8")); os.makedirs(out, exist_ok=True)
    W, H = (int(v) for v in size.split("x")); jobs = []
    for a in D["assets"]:
        if only and a["id"] not in only: continue
        for i, v in enumerate(a["views"]): jobs.append(dict(id=a["id"], view=i, t=v.get("t", 0), out=os.path.abspath(os.path.join(out, f"{a['id']}_{v['name']}.png"))))
    jf = os.path.join(out, "_jobs.json"); json.dump(dict(url=url, size=[W, H], jobs=jobs), open(jf, "w", encoding="utf-8"))
    chrome = os.environ.get("CHROME", r"C:\Program Files\Google\Chrome\Application\chrome.exe")
    r = subprocess.run(["node", os.path.join(os.path.dirname(os.path.abspath(__file__)), "hero_viewer_shoot30.mjs"), jf, chrome], capture_output=True, text=True, timeout=600)
    done = json.loads(r.stdout.strip().splitlines()[-1]) if r.stdout.strip() else [dict(error=r.stderr[-400:])]
    bad = [d for d in done if d.get("error")]
    for d in bad: print("FAILED", d.get("id"), d.get("view"), d["error"][:300])
    for a in D["assets"]:
        mine = [d for d in done if d.get("id") == a["id"] and not d.get("error")]
        if not mine: continue
        pics = ([Image.open(os.path.join(folder, a["ref"])).convert("RGB")] if a.get("ref") else []) + [Image.open(d["out"]).convert("RGB") for d in mine]
        h = 720; pics = [p.resize((round(p.width * h / p.height), h)) for p in pics]
        sheet = Image.new("RGB", (sum(p.width for p in pics) + 8 * (len(pics) - 1), h), (20, 23, 28)); x = 0
        for p in pics: sheet.paste(p, (x, 0)); x += p.width + 8
        sheet.save(os.path.join(out, f"{a['id']}_sheet.png")); print(a["id"], mine[0].get("tris"), "triangles,", len(mine), "views")
    return 1 if bad else 0


if __name__ == "__main__":
    A = sys.argv[1:]
    only = opt(A, "--only", ""); url = opt(A, "--url", "http://127.0.0.1:8931/"); size = opt(A, "--size", "1024x1024")
    if A[0] == "build": build(A[1], A[2])
    elif A[0] == "shots": sys.exit(shots(A[1], A[2], [x for x in only.split(",") if x], url, size))
    else: raise SystemExit(__doc__)
