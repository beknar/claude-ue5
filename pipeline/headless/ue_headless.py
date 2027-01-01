"""Headless jobs on the Linux servers, from this machine over ssh (key login; uejob.sh is each server's side).
The servers are named in claude_ue5/Saved/headless/hosts.json (ignored: the repository is public), or the file in UE_HEADLESS_HOSTS:
  [{"ip", "root", "runs", "slots", "mem_gb", "reserve_gb", "cpu_pct", "swap_gb", "archive"}]   (root: the folder all of it lives in)
  setup                       the folders, uejob and host.conf on every server; safe to run again, jobs and builds kept
  status                      each server's room, builds and jobs
  deploy <folder> <name>      a build copied to every server that runs jobs (never over a build of that name, nor where it would leave less than 3 GB)
  program <folder> <from> <name>   a build <name> made on every server that has <from>: its files by links (no room taken), its program (Binaries/Linux) from
                              <folder>. For a change to the C++ alone: what was cooked must still fit (no property added, taken away or renamed)
  run <jobs.json> <out dir>   the list shared out, one job to whoever has room: [{"id", "build", "exe", "args", "timeout", "mem_gb", "inputs"}];
                              (inputs, if any: {"<name>": "<file here>"}, laid on the server beside the jobs, to be read only: @IN@ in an arg is their folder)
                              a job whose server fails goes back on the list (3 tries); its folder comes back to <out dir>/<id>,
                              a copy goes to the archive server, and <out dir>/summary.json says where each ran and what it used
python 3, no packages"""
import io, json, os, re, shlex, subprocess, sys, tarfile, time
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
HOSTS = os.environ.get("UE_HEADLESS_HOSTS") or os.path.join(HERE, "..", "..", "claude_ue5", "Saved", "headless", "hosts.json")
SSH = ["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=8", "-o", "ServerAliveInterval=10", "-o", "ServerAliveCountMax=3"]


def ssh(h, cmd, data=None, timeout=60):
    try:
        p = subprocess.run(SSH + ["root@" + h["ip"], cmd], input=data if data is not None else b"", capture_output=True, timeout=timeout)
        return p.returncode, p.stdout, p.stderr.decode("utf-8", "replace").strip()
    except subprocess.TimeoutExpired:
        return 255, b"", "no answer in time"


def job(h, *a, **k): return ssh(h, shlex.join([h["root"] + "/bin/uejob", *map(str, a)]), **k)


def setup(h):
    r = shlex.quote(h["root"]); sh = open(os.path.join(HERE, "uejob.sh"), "rb").read().replace(b"\r\n", b"\n")
    conf = "".join(f"{k.upper()}={int(h.get(k, 0))}\n" for k in ("runs", "slots", "mem_gb", "reserve_gb", "cpu_pct", "swap_gb"))
    # (the folder's parent must be the file system named, mounted: never a folder on the system disk by mistake)
    cmd = (f"set -e; mountpoint -q $(dirname {r}); umask 022; mkdir -p {r}/bin {r}/builds {r}/jobs {r}/archive; cat > {r}/bin/uejob.new; "
           f"chmod 755 {r}/bin/uejob.new; mv {r}/bin/uejob.new {r}/bin/uejob; printf %s {shlex.quote(conf)} > {r}/host.conf; {r}/bin/uejob status")
    return ssh(h, cmd, sh)


def state(h):
    c, o, e = job(h, "status")
    if c: return None
    s = {"builds": [], "jobs": {}}
    for ln in o.decode().splitlines():
        w = ln.split(" ", 3)
        if w[0] == "host": s["line"] = ln
        elif w[0] == "build": s["builds"].append(w[1])
        elif w[0] == "job": s["jobs"][w[1]] = (w[2], json.loads(w[3]) if len(w) > 3 else None)
    return s


SPARE_GB = 3


def deploy(h, folder, name, old=None):
    """a build copied there; old: the cooked files of that build linked, folder's (the program's) laid in their place (their links taken away first: the old build keeps its own)"""
    r = f"{h['root']}/builds/{name}"; q = shlex.quote
    # (it must fit, with SPARE_GB left over: the file system is not this script's alone, and a copy that ran out of room had filled three of them)
    need = sum(os.path.getsize(os.path.join(a, f)) for a, _, b in os.walk(folder) for f in b) / 2 ** 30 + SPARE_GB
    c, o, e = ssh(h, f"rm -rf {q(r + '.part')}; df --output=avail -B1M {q(h['root'] + '/builds')} | tail -1")
    if c: return c, b"", e
    if int(o) / 1024 < need: return 1, b"", f"no room: {int(o) / 1024:.0f} GB free, {need:.0f} GB wanted ({SPARE_GB} GB of it to spare)"
    c, _, e = ssh(h, f"test ! -e {q(r)} && rm -rf {q(r + '.part')} && " + (f"cp -al {q(h['root'] + '/builds/' + old)} {q(r + '.part')}" if old else f"mkdir {q(r + '.part')}"))
    if c: return c, b"", e or f"{name} is there already"
    if old:
        fs = [os.path.relpath(os.path.join(a, f), folder).replace(os.sep, "/") for a, _, b in os.walk(folder) for f in b]
        c, _, e = ssh(h, f"cd {q(r + '.part/claude_ue5/Binaries/Linux')} && rm -f -- " + " ".join(q(f) for f in fs))
        if c: return c, b"", e
    p = subprocess.Popen(SSH + ["root@" + h["ip"], f"tar -xf - -C {q(r + '.part')} --no-same-owner && mv {q(r + '.part')} {q(r)}"], stdin=subprocess.PIPE, stderr=subprocess.PIPE)

    def mode(t):   # (Windows keeps no execute bit: every file may run, none may be written by a job)
        t.mode = 0o755; t.uid = t.gid = 0; t.uname = t.gname = ""; return t
    try:
        with tarfile.open(fileobj=p.stdin, mode="w|") as t: t.add(folder, arcname="claude_ue5/Binaries/Linux" if old else ".", filter=mode)
        p.stdin.close()
    except OSError: pass
    e = p.stderr.read().decode("utf-8", "replace").strip(); c = p.wait()
    if c: ssh(h, f"rm -rf {q(r + '.part')}")   # (half a build is no use to anybody, and holds the room)
    return c, b"", e


def fetch(h, rid, out, archive):
    c, o, e = ssh(h, f"tar -C {shlex.quote(h['root'] + '/jobs')} -czf - {shlex.quote(rid)}", timeout=600)
    if c: return False
    os.makedirs(out, exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(o)) as t: t.extractall(out, filter="data")
    if archive:
        c, _, e = ssh(archive, f"cat > {shlex.quote(archive['root'] + '/archive/' + rid + '.tgz')}", o, timeout=600)
        if c: print("  archive:", e)
    return job(h, "clean", rid)[0] == 0


def put(h, j, stamp):
    """a job's own files laid on the server (readable by it, not writable); their folder"""
    d = f"{h['root']}/inputs/{stamp}/{j['id']}"; b = io.BytesIO()
    def mode(t): t.mode = 0o644; t.uid = t.gid = 0; t.uname = t.gname = ""; return t
    with tarfile.open(fileobj=b, mode="w") as t:
        for n, f in j["inputs"].items(): t.add(f, arcname=n, filter=mode)
    c, _, e = ssh(h, f"umask 022; mkdir -p {shlex.quote(d)} && tar -xf - -C {shlex.quote(d)} --no-same-owner", b.getvalue(), timeout=300)
    return (d, "") if c == 0 else (None, e or "its files could not be laid there")


def written(j, folder):
    """does the job's own result (its -RD...Out=@JOB@/<file>) hold a line? A game whose map is not in the package ends at once and says 0"""
    want = [os.path.basename(a.split("=", 1)[1]) for a in j.get("args", []) if a.startswith("-RD") and "Out=@JOB@/" in a]
    have = {f for d, _, fs in os.walk(folder) for f in fs if os.path.getsize(os.path.join(d, f))}
    return all(w in have for w in want)


ROUNDS = os.path.join(os.path.dirname(os.path.abspath(HOSTS)), "rounds")


def run(hosts, jobs, out):
    stamp = time.strftime("%m%d%H%M%S"); laid = {}
    try: return play(hosts, jobs, out, stamp, laid)
    finally:          # (the files laid for its jobs, also when it is broken off)
        for h in hosts:
            if any(ip == h["ip"] for ip, _ in laid): ssh(h, f"rm -rf --one-file-system -- {shlex.quote(h['root'] + '/inputs/' + stamp)}")


def play(hosts, jobs, out, stamp, laid):
    ids = [j["id"] for j in jobs]; assert len(set(ids)) == len(ids), "two jobs of one id"
    # (uejob.sh's names: 64 of these letters, 13 of them the round's stamp and the try)
    odd = [i for i in ids if not re.fullmatch(r"[A-Za-z0-9._-]{1,50}", i)]; assert not odd, f"no names for jobs: {odd[:3]}"
    # (the game drops the end of a long command line without a word: 12,900 letters lost the -RDSimOut at their end, 22,500 too; 4,500 went whole)
    long = [j["id"] for j in jobs if sum(len(a) + 1 for a in j.get("args", [])) > 10000]; assert not long, f"command lines too long for the game: {long[:5]}: fewer fights a job"
    todo = [(j, 1) for j in jobs]; live = {}; done = {}; miss = {}; said = {}; bad = {}
    takes = lambda h, s, j: j["build"] in s["builds"] and j["mem_gb"] <= h["mem_gb"] and bad.get((h["ip"], j["id"]), 0) < 5          # (bad: her files could not be laid there)
    gone = [f for j in jobs for f in j.get("inputs", {}).values() if not os.path.isfile(f)]; assert not gone, f"no such file: {gone[:3]}"
    # (the round's name (its results folder's), its jobs and where they come back to: what dashboard.py shows)
    os.makedirs(ROUNDS, exist_ok=True); json.dump({"name": os.path.basename(os.path.abspath(out)), "stamp": stamp, "began": time.time(), "jobs": ids, "counts": {j["id"]: j["count"] for j in jobs if "count" in j}, "out": os.path.abspath(out)}, open(os.path.join(ROUNDS, stamp + ".json"), "w"), indent=1)
    arch = next((h for h in hosts if h.get("archive")), None); runs = [h for h in hosts if h["runs"]]
    while todo or live:
        with ThreadPoolExecutor(8) as ex: st = dict(zip([h["ip"] for h in runs], ex.map(state, runs)))
        for rid, (h, j, n) in list(live.items()):
            s = st[h["ip"]]; what, res = (s["jobs"].get(rid, ("lost", None)) if s else ("silent", None))
            if what == "silent":
                miss[rid] = miss.get(rid, 0) + 1
                if miss[rid] < 6: continue
            elif what == "running": miss[rid] = 0; continue
            del live[rid]
            if what == "done" and fetch(h, rid, os.path.join(out, j["id"]), arch):
                if res["status"] == "ok" and not written(j, os.path.join(out, j["id"])): res = dict(res, status="no_result")
                done[j["id"]] = dict(res, ip=h["ip"], tries=n); print(f"{j['id']}: {res['status']} on {h['ip']}, {res['seconds']} s, {res['peak_mb']} MB"); continue
            print(f"{j['id']}: {what} on {h['ip']}")
            if s: fetch(h, rid, os.path.join(out, "lost"), None)   # (what it wrote, and its folder there cleaned)
            if n < 3: todo.append((j, n + 1))
            else: done[j["id"]] = {"status": "gave_up", "ip": h["ip"], "tries": n}
        for h in runs:
            s = st[h["ip"]]
            if not s or sum(1 for x in live.values() if x[0] is h) >= h["slots"]: continue
            k = next((i for i, (j, n) in enumerate(todo) if takes(h, s, j)), None)
            if k is None: continue
            j, n = todo[k]; rid = f"{j['id']}.{stamp}.{n}"
            args = j.get("args", [])
            if j.get("inputs"):          # (once a server and job: a start refused is asked again every few seconds)
                at = laid.get((h["ip"], j["id"]))
                if not at:
                    at, e = put(h, j, stamp)
                    if not at:
                        bad[(h["ip"], j["id"])] = bad.get((h["ip"], j["id"]), 0) + 1
                        if said.get(h["ip"]) != e: said[h["ip"]] = e; print(f"  {h['ip']}: {e}")
                        continue
                    laid[(h["ip"], j["id"])] = at
                args = [a.replace("@IN@", at) for a in args]
            c, o, e = job(h, "start", rid, j["build"], j["timeout"], j["mem_gb"], j["exe"], *args)
            if c == 0 or c == 255: todo.pop(k); live[rid] = (h, j, n)   # (255: the line broke; the next status tells whether it started)
            elif said.get(h["ip"]) != e: said[h["ip"]] = e; print(f"  {h['ip']}: {e}")
        if todo and not live and all(not s or not any(takes(h, s, j) for j, _ in todo) for h, s in ((h, st[h["ip"]]) for h in runs)):
            for j, n in todo: done[j["id"]] = {"status": "no_server", "tries": n}
            print("no server can take what is left"); break
        time.sleep(3)
    os.makedirs(out, exist_ok=True); json.dump(done, open(os.path.join(out, "summary.json"), "w"), indent=1)
    return all(d["status"] == "ok" for d in done.values())


def main():
    hosts = json.load(open(HOSTS, encoding="utf-8")); a = sys.argv[1:]
    if not a: print(__doc__); return 2
    if a[0] == "run": return 0 if run(hosts, json.load(open(a[1], encoding="utf-8")), a[2]) else 1
    f = {"setup": setup, "status": lambda h: job(h, "status"), "deploy": lambda h: deploy(h, a[1], a[2]), "program": lambda h: deploy(h, a[1], a[3], a[2])}[a[0]]
    use = [h for h in hosts if a[0] not in ("deploy", "program") or h["runs"]]; bad = 0
    with ThreadPoolExecutor(8) as ex:
        for h, (c, o, e) in zip(use, ex.map(f, use)): bad += c != 0; print(f"{h['ip']} {'ok' if c == 0 else 'FAILED ' + e}\n" + o.decode("utf-8", "replace"), end="")
    return 1 if bad else 0


if __name__ == "__main__": sys.exit(main())
