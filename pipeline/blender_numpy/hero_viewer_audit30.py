"""The heroes' clips audited (the list of 2026-12-19, docs/improvements30.txt: "use the three.js viewer to inspect each stage ... and
correct each tick"). Runs anim30_measure.py on every hero of 922's export (or those named) and writes one record; with --shots it
pictures each failing clip's worst moment in the three.js viewer (hero_viewer.py's page, built into the shots' folder and served on
this machine only), from the front, her right and three-quarters, with headless Chrome (hero_viewer_shoot30.mjs, Node's own
WebSocket: nothing installed).
Python (numpy; the amv-maker venv or any with numpy):
  hero_viewer_audit30.py <export dir> <record.json> [--heroes Warrior,Rogue] [--clips B29,Roll] [--shots <dir>] [--views front,right,three]
      [--chrome <chrome.exe>] [--port 8930] [--max-shots 60] [--rejudge (the record's measures judged again)]"""
import argparse, json, os, re, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
# (past her own idle's worst by: cm in her body, % of the arm's thickness, degrees)
MARGIN = {"arms_in": 2.0, "string_in": 2.0, "pinch": 8.0, "wrist_swing": 10.0, "wrist_twist": 10.0, "elbow_back": 10.0,
          "elbow_off": 10.0, "knee_back": 10.0, "wrist_comfort": 5.0}
sys.path.insert(0, HERE)
import anim30_measure as M                                  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("export"); ap.add_argument("record")
ap.add_argument("--heroes", default=""); ap.add_argument("--clips", default="")
ap.add_argument("--fps", type=int, default=30)
ap.add_argument("--shots", default=""); ap.add_argument("--views", default="front,right,three")
ap.add_argument("--chrome", default=r"C:\Program Files\Google\Chrome\Application\chrome.exe")
ap.add_argument("--port", type=int, default=8930); ap.add_argument("--max-shots", type=int, default=60)
ap.add_argument("--rejudge", action="store_true")
A = ap.parse_args()

def judge(R):
    """each hero against her own idle, walk and run: the Mage's and the Summoner's arms hang inside their robe and coat (skinned to
    the spine, so torso), the Rogue's upper arm is thinner bent in every idle; a clip fails past her worst there plus a margin"""
    base = {}
    for n, r in R["clips"].items():
        if re.search(r"(^|_)(idle|walk|run)$", n.lower()) and not re.search(r"rider|swim", n.lower()):
            for k, v in r.items():
                if isinstance(v, list) and len(v) == 3: base[k] = max(base.get(k, 0.0), v[1])
    R["baseline"] = {k: round(v, 2) for k, v in base.items()}
    def fails(r):
        return {k: v for k, v in M.failing(r).items() if k == "grip" or v[1] > base.get(k, 0.0) + MARGIN.get(k, 0.0)}
    R["failing"] = {n: fails(r) for n, r in R["clips"].items() if fails(r) and not r.get("baseline_only")}
    R["baseline_missing"] = not base


if A.rejudge:
    # (the record measured before, judged again: no measuring)
    rec = json.load(open(A.record, encoding="utf-8"))
    rec.pop("shots", None)
    for h, R in rec["heroes"].items(): judge(R)
else:
    heroes = [h for h in A.heroes.split(",") if h] or sorted(d for d in os.listdir(A.export)
                                                            if os.path.exists(os.path.join(A.export, d, "mesh.glb")))
    rec = {"export": os.path.abspath(A.export), "made": time.strftime("%Y-%m-%d %H:%M"), "fps": A.fps, "heroes": {}}
    for h in heroes:
        t0 = time.time()
        R = M.audit_hero(A.export, h, A.clips.split(","), A.fps)
        R["seconds"] = round(time.time() - t0, 1)
        judge(R)
        rec["heroes"][h] = R
        print(f"{h}: {len(R['clips'])} clips, {len(R['failing'])} failing, {R['seconds']} s", flush=True)
rec["summary"] = {h: {"clips": len(R["clips"]), "failing": len(R["failing"]),
                      "by_measure": {k: sum(1 for f in R["failing"].values() if k in f)
                                     for k in sorted({k for f in R["failing"].values() for k in f})}}
                  for h, R in rec["heroes"].items()}
os.makedirs(os.path.dirname(os.path.abspath(A.record)), exist_ok=True)
json.dump(rec, open(A.record, "w", encoding="utf-8"), indent=1)
print("record", A.record, json.dumps(rec["summary"]))

if A.shots:
    os.makedirs(A.shots, exist_ok=True)
    site = os.path.join(A.shots, "site")
    subprocess.run([sys.executable, os.path.join(HERE, "hero_viewer.py"), A.export, site], check=True)
    jobs = []
    for h, R in rec["heroes"].items():
        for name, bad in R["failing"].items():
            # (the moment of the measure that fails the most frames; the grip at the clip's middle)
            k, v = max(bad.items(), key=lambda kv: (kv[1][0], kv[1][1]))
            t = v[2] if k != "grip" else R["clips"][name]["length"] / 2
            for view in A.views.split(","):
                safe = "".join(ch if ch.isalnum() or ch in "-_" else "_" for ch in name)
                jobs.append({"hero": h, "clip": R["clips"][name].get("asset", name), "t": t, "view": view, "measure": k,
                             "weapon": R["clips"][name].get("weapon"),
                             "out": os.path.abspath(os.path.join(A.shots, f"{h}_{safe}_{k}_{view}.png"))})
    jobs = jobs[:A.max_shots]
    srv = subprocess.Popen([sys.executable, os.path.join(HERE, "hero_viewer_serve.py"), site, "--port", str(A.port)],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        time.sleep(1.5)
        jp = os.path.join(A.shots, "jobs.json")
        json.dump({"url": f"http://127.0.0.1:{A.port}/", "size": [1280, 960], "jobs": jobs}, open(jp, "w", encoding="utf-8"))
        r = subprocess.run(["node", os.path.join(HERE, "hero_viewer_shoot30.mjs"), jp, A.chrome], capture_output=True, text=True,
                           timeout=3600)
        try: shot = json.loads(r.stdout.strip().splitlines()[-1])
        except Exception: shot = [{"error": (r.stdout + r.stderr)[-800:]}]
    finally:
        srv.terminate()
    rec["shots"] = shot
    json.dump(rec, open(A.record, "w", encoding="utf-8"), indent=1)
    errs = [s for s in shot if s.get("error")]
    print(f"shots: {len(shot) - len(errs)} taken into {A.shots}, {len(errs)} failed", errs[:3])
