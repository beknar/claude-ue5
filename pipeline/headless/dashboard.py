"""A live page about the headless servers and the dungeon runs on them: python dashboard.py [port] [lan=<network, as 10.0.0.0/24>]   (http://127.0.0.1:8923/)
One ssh connection a server (ue_headless.py's hosts.json and key login) feeds this program a line every 5 s: the processor, memory, disk and
network, the slots, and of each running job what its run.jsonl last said (hero, tier, rooms, monsters, chests, what she does). It only reads:
SAMPLER below runs on the server from its standard input, leaves no file there and ends when this program does. The page is dashboard.html,
answered to this machine only, or with lan= to the machines of that network too (no password: it can only be read). Ctrl+C ends it. python 3, no packages
The maps: a dungeon's rooms are the same for every hero of one seed. They are kept in claude_ue5/Saved/headless/maps, written from the runs' own "map" lines
(a set of rooms as she comes to it) or, the whole dungeon at once, from a run of run_jobs.py's mode=map; the way she went is their "trail" lines'. A run of a build
before 2026-12-28 22:00 has neither: its map shows the rooms she entered and the shortest walk between them. Out of doors (run_jobs.py's mode=wild) there are no
rooms: the map is the ground within 25 m of her way, with what she found, where she fell and the land's names; the land itself is not written by a run
A long run (mode=campaign) goes through several levels: its "world" line begins a new map, its "leg" lines are the strip of legs over it. Of a job that tries
things (mode=trial, mode=craft) or plays single fights (fight_jobs.py) the page shows what is being tried and how many are done"""
import re, collections, glob, http.server, ipaddress, json, os, socket, subprocess, sys, threading, time, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import ue_headless
EVERY, KEEP = 5, 120          # (seconds a sample; samples kept: ten minutes)

SAMPLER = r'''
import collections, json, os, sys, time
ROOT, EVERY = @ROOT@, @EVERY@
os.nice(10); os.chdir(ROOT); CG = "/sys/fs/cgroup/uejobs.slice/"; HZ = os.sysconf("SC_CLK_TCK")
def text(p):
    try:
        with open(p, errors="replace") as f: return f.read()
    except OSError: return ""
def pairs(p, sep=None): return {w[0].rstrip(":"): w[1] for w in (l.split(sep) for l in text(p).splitlines()) if len(w) > 1}
DISKS = [d for d in os.listdir("/sys/block") if os.path.exists("/sys/block/%s/device" % d) and "boot" not in d and not d.startswith("sr")]
NETS = [n for n in os.listdir("/sys/class/net") if os.path.exists("/sys/class/net/%s/device" % n)]
def counters():
    c = [int(x) for x in text("/proc/stat").split("\n", 1)[0].split()[1:9]]; o = {"t": time.monotonic(), "all": sum(c), "idle": c[3] + c[4], "rd": 0, "wr": 0, "io": {}, "rx": 0, "tx": 0, "job": {}}
    for l in text("/proc/diskstats").splitlines():
        w = l.split()
        if w[2] in DISKS: o["rd"] += int(w[5]) * 512; o["wr"] += int(w[9]) * 512; o["io"][w[2]] = int(w[12])
    for n in NETS:
        for k in ("rx", "tx"): o[k] += int(text("/sys/class/net/%s/statistics/%s_bytes" % (n, k)) or 0)
    try: us = [d for d in os.listdir(CG) if d.startswith("uejob-") and d.endswith(".service")]
    except OSError: us = []
    for u in us: o["job"][u[6:-8]] = int(pairs(CG + u + "/cpu.stat").get("usage_usec", 0))
    return o
class Run:          # (what a job's run.jsonl has said so far: read on from where the last look ended)
    def __init__(s, i): s.i, s.at, s.rest, s.n, s.d, s.done, s.since, s.heard = i, 0, b"", collections.Counter(), {"id": i}, None, 0, None; s.sent, s.maps, s.path, s.rooms, s.in_, s.marks = 0, [], [], [], None, []
    def look(s):
        b = None
        for n in ("run", "fights"):
            try:
                with open("jobs/%s/%s.jsonl" % (s.i, n), "rb") as f: f.seek(s.at); b = f.read(8 << 20)
                break
            except OSError: pass
        if b is None: return s.d
        s.at += len(b); L = (s.rest + b).split(b"\n"); s.rest = L.pop(); d = s.d
        for l in L:
            try: e = json.loads(l)
            except ValueError: continue
            if "ev" not in e:          # (a single fight of fight_jobs.py's: a line each, written when it is over)
                if "id" in e: s.n["tried"] += 1; d.update(mode="fight", hero=e.get("hero"), tier=e.get("tier"), tried=s.n["tried"], trying=e["id"], failed=d.get("failed", 0) + ("error" in e), won=d.get("won", 0) + bool(e.get("won"))); s.heard = time.monotonic()
                continue
            k = e.get("ev"); s.n[k] += 1; d["t"], d["tier"] = e.get("t"), e.get("tier")
            if "gtier" in e: d["gtier"] = e["gtier"]
            if s.land(): s.wild(k, e)
            if k == "start": d.update({q: e.get(q) for q in ("hero", "seed", "mode", "map", "difficulty", "tiers", "tier_share", "wall_minutes", "open_tiers", "deaths_cap", "land", "biome", "minutes")}); d["legs"] = [{"name": n} for n in e.get("legs") or []]; d["layout"] = "%s_s%s" % (e.get("map"), e.get("seed"))
            elif k == "world": s.world(e)
            elif k == "leg":
                for g in d.get("legs") or []:
                    if g["name"] == e.get("name"): g.update({q: e.get(q) for q in ("what", "outcome", "minutes", "deaths", "gtier", "how", "given") if q in e}); g["at"] = e.get("t")
            elif k == "way": d["way"] = {q: e.get(q) for q in ("to", "how", "why")}
            elif k == "trials": d["of"] = e.get("trials"); d["foe"] = e.get("foe")
            elif k in ("trial", "recipe"): s.n["tried"] += 1; d["tried"] = s.n["tried"]; d["trying"] = ("%s (%s)" % (e.get("name"), e.get("group"))) if k == "trial" else e.get("item"); s.heard = time.monotonic()
            elif k == "at":
                d.update({q: e.get(q) for q in ("hp", "deaths", "done", "goal", "doing", "wall_s")})
                if s.land(): d.update({q: e.get(q) for q in ("biome", "finds", "materials", "walked_m")})          # (out of doors: no rooms; a find is what goes on)
                went = e.get("done") or e.get("finds")
                if went != s.done: s.done, s.since = went, e.get("wall_s") or 0
                d["still_s"] = (e.get("wall_s") or 0) - s.since; s.heard = time.monotonic()
            elif k == "room": d["room"] = e.get("kind"); s.go(e)
            elif k == "map": s.maps.append(dict({q: e.get(q) for q in ("set", "ring", "tile", "tile0", "rects", "doors")}, **({"of": d["layout"]} if d.get("layout") else {})))
            elif k == "trail": s.path += e.get("p") or []; d["to"] = e.get("to")
            elif k == "boss": d.setdefault("bosses", []).append(e.get("name"))
            elif k == "craft" and e.get("made"): s.n["made"] += 1
            elif k == "fight": s.n["kills"] += e.get("kills") or 0; s.go(e)
            elif k == "end": d["end"] = e.get("reason")
        d["quiet_s"] = time.monotonic() - s.heard if s.heard else 0; d.update(rescues=s.n["rescue"], crafts=s.n["made"], kills=s.n["kills"]); return d
    def land(s): return s.d.get("mode") == "wild" or s.d.get("kind") == "land"
    def world(s, e):          # (a long run on another map, or at another leg of the same: her way, rooms and finds begin anew there; the rooms read so far are kept for whom they belong to)
        d = s.d
        for q in ("room", "done", "goal", "doing", "to", "finds", "materials", "walked_m", "biome", "tiers", "title", "gfirst", "gtop", "bosses"): d.pop(q, None)
        d.update({q: e.get(q) for q in ("map", "kind", "tiers", "title", "biome", "gfirst", "gtop") if q in e}); d["places"] = d.get("places", 0) + 1
        w = "_" + "".join(c if c.isalnum() else "n" if c == "-" else "_" for c in e["key"]) if e.get("key") and e.get("map") in ("caves", "bunkers") else ""
        d["layout"] = "%s%s_s%s" % (e.get("map"), w, e.get("seed", d.get("seed"))); s.path, s.rooms, s.marks, s.in_, s.sent, s.done = [], [], [], None, 0, None; s.here = [None, None]
    def wild(s, k, e):          # (what the map of the wilds shows beside her way: [kind, seconds, x, y in metres, words]; a death is where her way had come to)
        t = round(e.get("t") or 0)
        if k in ("item", "at") and e.get("biome"): s.marks.append(["found" if k == "item" else "land", t, e.get("x"), e.get("y"), [e.get("got"), e.get("from")] if k == "item" else e["biome"]])
        elif k == "trail" and e.get("p"): s.here = [round(v / 100) for v in e["p"][-2:]]
        elif k == "death": s.marks.append(["fell", t] + getattr(s, "here", [None, None]) + [", ".join(e.get("foes") or [])])
        elif k == "travel": s.marks.append(["travel", t, None, None, [e.get("town"), e.get("km")]])
    def go(s, e):          # (a room she is in: a new one, or one she fought in)
        r = [e.get("set"), e.get("room"), round(e.get("t") or 0)]
        if (r[1] or 0) >= 0 and r[:2] != s.in_: s.in_ = r[:2]; s.rooms.append(r)
    def news(s):          # (what the map has not been told yet; part 0 begins it anew)
        o = {"part": s.sent, "maps": s.maps, "path": s.path, "rooms": s.rooms, "marks": s.marks}; s.maps, s.path, s.rooms, s.marks = [], [], [], []; s.sent += 1; return o
runs, last = {}, counters(); time.sleep(1.0)
while True:
    c = counters(); dt = max(0.2, c["t"] - last["t"]); m = {k: int(v) for k, v in pairs("/proc/meminfo").items()}; conf = pairs("host.conf", "="); v = os.statvfs("."); rate = lambda k: max(0, c[k] - last[k]) / dt / 1e6
    o = {"host": os.uname().nodename, "threads": os.cpu_count(), "load": [float(x) for x in text("/proc/loadavg").split()[:3]], "cpu": 100.0 * (1 - (c["idle"] - last["idle"]) / max(1, c["all"] - last["all"])),
         "mem": m["MemTotal"] / 1048576, "used": (m["MemTotal"] - m["MemAvailable"]) / 1048576, "swap": m["SwapTotal"] / 1048576, "swap_used": (m["SwapTotal"] - m["SwapFree"]) / 1048576,
         "disk_r": rate("rd"), "disk_w": rate("wr"), "disk_busy": min(100.0, max([(c["io"][d] - last["io"].get(d, c["io"][d])) / dt / 10.0 for d in c["io"]] or [0])), "disk_free": v.f_bavail * v.f_frsize / 1e9,
         "net_in": rate("rx"), "net_out": rate("tx"), "conf": {k.lower(): int(x) for k, x in conf.items() if x.strip().isdigit()}, "jobs": []}
    for i, u in sorted(c["job"].items()):
        s = pairs(CG + "uejob-%s.service/memory.stat" % i); R = runs.setdefault(i, Run(i)); d = dict(R.look()); d["news"] = R.news()
        d.update(ram=(int(s.get("anon", 0)) + int(s.get("shmem", 0))) / 1073741824, limit=int((text(CG + "uejob-%s.service/memory.max" % i).strip() or "0").replace("max", "0")) / 1073741824, cores=max(0, u - last["job"].get(i, u)) / dt / 1e6); o["jobs"].append(d)
    for i in list(runs):
        if i not in c["job"]: del runs[i]
    print(json.dumps(o), flush=True); last = c; time.sleep(EVERY)
'''

LOCK = threading.Lock(); HOSTS, ENDED = [], {}
MAPS = os.path.join(os.path.dirname(os.path.abspath(ue_headless.HOSTS)), "maps"); LAYOUTS, TRACKS = {}, {}          # ("<map>_s<seed>" -> its sets; a job -> her way)


def layout(key):
    if key not in LAYOUTS:
        LAYOUTS[key] = {}
        if re.fullmatch(r"\w+", key) and os.path.isfile(os.path.join(MAPS, key + ".json")):
            with open(os.path.join(MAPS, key + ".json"), encoding="utf-8") as f: LAYOUTS[key] = json.load(f)
    return LAYOUTS[key]


def learn(key, maps):          # (under LOCK: sets of rooms not known yet, kept)
    L = layout(key); new = [m for m in maps if m["set"] not in L] if re.fullmatch(r"\w+", key) else []
    for m in new: L[m["set"]] = m
    if new:
        os.makedirs(MAPS, exist_ok=True); p = os.path.join(MAPS, key + ".json")
        with open(p + ".new", "w", encoding="utf-8") as f: json.dump(L, f, separators=(",", ":"))
        os.replace(p + ".new", p)


def take(j):          # (under LOCK: a job's news put with what is known of it)
    n = j.pop("news", None); key = j.get("layout") or f"{j.get('map')}_s{j.get('seed')}"; j["layout"] = key
    if n is None: return
    if n["part"] == 0 or j["id"] not in TRACKS: TRACKS[j["id"]] = {"born": time.time(), "path": [], "rooms": [], "marks": []}
    t = TRACKS[j["id"]]; t["path"] += n["path"]; t["rooms"] += n["rooms"]; t["marks"] += n["marks"]
    if j.get("seed") is None or j.get("mode") == "wild": return
    of = {}
    for m in n["maps"]: of.setdefault(m.pop("of", key), []).append(m)
    for k, v in of.items(): learn(k, v)


def ended(folder):          # (what a finished run says at its end: the last lines of its run.jsonl, read once; of a run that only wrote the dungeon's map, all of it)
    if folder in ENDED: return ENDED[folder]
    if os.path.basename(folder).startswith("map_"):
        ms, key = [], None
        for p in glob.glob(os.path.join(folder, "*", "run.jsonl"))[:1]:
            with open(p, encoding="utf-8") as f:
                for l in f:
                    try: e = json.loads(l)
                    except ValueError: continue
                    if e.get("ev") == "start": key = f"{e.get('map')}_s{e.get('seed')}"
                    if e.get("ev") == "map": ms.append({q: e.get(q) for q in ("set", "ring", "tile", "tile0", "rects", "doors")})
        if key:
            with LOCK: learn(key, ms)
    d = {}; last = None; legs = {}
    if os.path.basename(folder).startswith("campaign_"):          # (its legs: the lines of their ends, all through the file)
        for p in glob.glob(os.path.join(folder, "*", "run.jsonl"))[:1]:
            with open(p, encoding="utf-8", errors="replace") as f:
                for l in f:
                    if '"leg"' not in l or '"what"' not in l: continue
                    try: e = json.loads(l)
                    except ValueError: continue
                    if e.get("ev") == "leg":
                        for n in e.get("legs") or []: legs.setdefault(n, {"name": n})
                        legs.setdefault(e.get("name"), {"name": e.get("name")}).update({q: e.get(q) for q in ("what", "outcome", "minutes", "deaths", "gtier", "how", "given") if q in e})
    if legs: d["legs"] = list(legs.values())
    for p in glob.glob(os.path.join(folder, "*", "run.jsonl"))[:1]:
        with open(p, "rb") as f:
            f.seek(max(0, os.path.getsize(p) - 200000)); d["over"] = os.path.getmtime(p)
            for l in f.read().decode("utf-8", "replace").splitlines():
                try: e = json.loads(l)
                except ValueError: continue
                if e.get("ev") == "at": d.update({k: e[k] for k in ("done", "finds", "materials", "walked_m") if k in e}); last = e; d.update({"gtier": e["gtier"]} if "gtier" in e else {})
                if e.get("ev") == "end": d.update({k: e.get(k) for k in ("hero", "seed", "tier", "reason", "deaths", "rescues")}, bosses=len(e.get("bosses") or []))
                if e.get("ev") == "done": d.update(wall_s=e.get("wall_s"), t=e.get("t"), why=e.get("why"))
    if "wall_s" not in d and last:          # (stopped by hand: it wrote no end; its last line says how far she was)
        m = re.match(r"(?:run|campaign)_([A-Za-z]+)(?:_.+)?_s(\d+)$", os.path.basename(folder))
        d.update(hero=m and m[1], seed=m and int(m[2]), tier=last.get("tier"), deaths=last.get("deaths"), wall_s=last.get("wall_s"), t=last.get("t"), reason="stopped by hand", why="stopped by hand")
    if "wall_s" in d: ENDED[folder] = d
    return d


def rounds(live):          # (the newest three and those with a job playing (their stamps): ue_headless.py writes one file each)
    out = []; ps = sorted(glob.glob(os.path.join(ue_headless.ROUNDS, "*.json")), key=os.path.getmtime)
    for p in [p for p in ps if p in ps[-3:] or os.path.basename(p)[:-5] in live]:
        try:
            with open(p, encoding="utf-8") as f: r = json.load(f)
        except (OSError, ValueError): continue
        r["done"] = [dict(ended(os.path.join(r["out"], i)), id=i) for i in r["jobs"] if os.path.isdir(os.path.join(r["out"], i))]; del r["out"]; out.append(r)
    return sorted(out, key=lambda r: -r["began"])


def follow(s):
    h = s["h"]; src = SAMPLER.replace("@ROOT@", repr(h["root"])).replace("@EVERY@", str(EVERY)).encode()
    while True:
        p = None
        try:
            p = subprocess.Popen(ue_headless.SSH + ["root@" + h["ip"], "exec python3 -u -"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            p.stdin.write(src); p.stdin.close()
            for l in p.stdout:
                o = json.loads(l); now = time.time()
                with LOCK:
                    for j in o["jobs"]: take(j)
                    s["now"], s["seen"], s["why"] = o, now, ""
                    s["hist"].append([round(now), round(o["cpu"], 1), round(o["used"], 2), round(sum(j["ram"] for j in o["jobs"]), 2), round(o["disk_busy"], 1), round(o["disk_r"] + o["disk_w"], 2), round(o["net_in"], 3), round(o["net_out"], 3)])
            s["why"] = p.stderr.read().decode("utf-8", "replace").strip().splitlines()[-1:] or ["the connection ended"]; s["why"] = s["why"][0][:200]
        except Exception as e: s["why"] = str(e)[:200]
        finally:
            if p and p.poll() is None: p.kill()
        time.sleep(10)


def state():
    now = time.time()
    with LOCK: live = {j["id"].split(".")[-2] for s in HOSTS if s["now"] for j in s["now"]["jobs"] if j["id"].count(".") > 1}
    rs = rounds(live)
    with LOCK:
        return {"now": now, "every": EVERY, "rounds": rs, "hosts": [{"ip": s["h"]["ip"], "storage": not s["h"].get("runs"), "ok": now - s["seen"] < 4 * EVERY, "age": now - s["seen"] if s["seen"] else None,
                                                                          "why": s["why"], "hist": list(s["hist"]), "s": s["now"]} for s in HOSTS]}


def track(q):          # (?id=<job>&born=<of what the page has>&p=<numbers of her way it has>&r=<rooms it has>&m=<marks it has>: the rest)
    with LOCK:
        t = TRACKS.get(q.get("id"))
        if not t: return {}
        same = q.get("born") == str(t["born"]); p, r, m = (int(q.get(k) or 0) if same else 0 for k in ("p", "r", "m"))
        return {"born": str(t["born"]), "p": p, "r": r, "m": m, "path": t["path"][p:], "rooms": t["rooms"][r:], "marks": t["marks"][m:]}


def sets(q):          # (?key=<layout>&n=<sets the page has>: all of them once there are more)
    with LOCK: L = layout(q.get("key") or ""); return {"n": len(L), "sets": list(L.values()) if len(L) != int(q.get("n") or 0) else None}


NETS_IN = [ipaddress.ip_network("127.0.0.0/8")]          # (who is answered)


class Page(http.server.BaseHTTPRequestHandler):
    timeout = 20

    def log_message(self, *a): pass

    def do_GET(self):
        # (the page asked for by this machine's own address or name: another site's page in a browser here cannot read it under a name of its own)
        host = (self.headers.get("Host") or "").split(":")[0].lower(); mine = ("127.0.0.1", "localhost", self.connection.getsockname()[0], socket.gethostname().lower())
        if not any(ipaddress.ip_address(self.client_address[0]) in n for n in NETS_IN) or (host not in mine and host.split(".")[0] != mine[3]): return self.send_error(403)
        path, _, q = self.path.partition("?"); f = {"/data": lambda q: state(), "/track": track, "/layout": sets}.get(path)
        if f:
            try: b, t = json.dumps(f(dict(urllib.parse.parse_qsl(q)))).encode(), "application/json"
            except ValueError: return self.send_error(400)
        elif self.path.split("?")[0] == "/": b, t = open(os.path.join(HERE, "dashboard.html"), "rb").read(), "text/html; charset=utf-8"
        else: return self.send_error(404)
        self.send_response(200); self.send_header("Content-Type", t); self.send_header("Content-Length", str(len(b))); self.send_header("Cache-Control", "no-store"); self.end_headers()
        try: self.wfile.write(b)
        except OSError: pass


class Server(http.server.ThreadingHTTPServer):
    allow_reuse_address = False; daemon_threads = True          # (a second one on the port says so instead of sharing it)


def main():
    lan = [a[4:] for a in sys.argv[1:] if a.startswith("lan=")]; port = int(next((a for a in sys.argv[1:] if a.isdigit()), 8923)); NETS_IN.extend(ipaddress.ip_network(a) for a in lan)
    with open(ue_headless.HOSTS, encoding="utf-8") as f: hs = json.load(f)
    srv = Server(("0.0.0.0" if lan else "127.0.0.1", port), Page)
    for h in sorted(hs, key=lambda h: (not h.get("runs"), h["ip"])): HOSTS.append({"h": h, "now": None, "seen": 0, "why": "connecting", "hist": collections.deque(maxlen=KEEP)})
    for s in HOSTS: threading.Thread(target=follow, args=(s,), daemon=True).start()
    print(f"http://127.0.0.1:{port}/", flush=True)
    try: srv.serve_forever()
    except KeyboardInterrupt: pass


if __name__ == "__main__": main()
