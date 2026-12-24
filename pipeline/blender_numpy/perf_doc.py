"""Write the packaged game's measured frame rates into docs/performance.md (the list of 2026-11-22).

Usage: python perf_doc.py <docs/performance.md> "<heading>" <perf file> [<perf file> ...]

Each perf file is RD/RDList16.cpp's -RDPerf output, one leg after another (the wilds', the castle's, a dungeon's): each leg's
"perf|info|<WxH>|<GPU>|<when>|<overall quality>|<screen %>|<map>|<quality groups>", its "place|..." lines (where each place stood, for
the later runs' replay), a line a place "perf|<kind>|<name>|<hour>|<fps>|<p95 ms>|<p99 ms>|<game ms>|<draw ms>|<rhi ms>|<gpu ms>|
<frames>|<x m>|<y m>|<biome there>|<metres run>" (or "perf|<kind>|<name>|<hour>|skipped|<why>"), then "perf|done". The section under <heading> is written anew (one table per resolution); the
rest of the page is kept. Under a MID or AFTER heading, each row also gives the change against the BEFORE section's row of the same place
and resolution, when the page has one.

Under the heading "Closed Structures" (the list of 2026-11-26, docs/improvements17.txt) the files are runs of the cities and biomes in
both of the Options page's modes, named by mode (`..._closed_<WxH>.txt`, `..._immersive_<WxH>.txt`): one table a resolution, each place's
row giving both modes side by side and the change from Immersive Interiors to Closed Structures.

Under the heading "DLSS Ultra Performance" (the list of 2026-12-01, docs/improvements21.txt) the files are the same places in Immersive
Interiors drawn by TSR (`..._immersive_<WxH>.txt`: the earlier run without DLSS, replayed) and by DLSS Ultra Performance (`..._dlss_<WxH>.txt`),
side by side in the same way; each run's upscaler as its perf|info line read it from the engine.

The list of 2026-12-07 (docs/improvements25.txt, PR 1, RD/RDList25a.cpp): a run's "perf25|run|build=..|crowd=..|hide=..|profilegpu=..|trace=..|cores=.."
line names it in its heading, and each place's "cpu25|<kind>|<name>|<hour>|<key>|<value>" and "gpu25|<kind>|<name>|<hour>|<key>|<value>"
lines give three more tables under its run's table (threads and cores, the game thread by system, the GPU by pass); several runs at one
resolution (crowd Low and High, people hidden) get the squares side by side. The baseline's heading is "Before list 25".

Under a heading starting "List 28" (the list of 2026-12-14, docs/improvements28.txt, PR 16) the two files are the run before the list
and the run after it at the same places: each dressed biome against its floor (90 %), the biomes measured only after apart.
Under a heading starting "List 29: before and after" (the list of 2026-12-17, docs/improvements29.txt, PR 26) the two files are the
run before the list (list 28's package) and the list 29 package's run at the same places: every place side by side, the biomes the list
changed first, the volcanoes against PR 10's 25 frames a second.
Under the heading "List 27: Lumen and shadows at High" (the list of 2026-12-11, docs/improvements27.txt, PR 1, RD/RDList27a.cpp) the files
are the same places run with rd.Quality27 off (`..._q27off_<WxH>.txt`: `perf_mistward.ps1 -Quality27 0`) and on (`..._q27on_<WxH>.txt`:
`-Quality27 1`), side by side in the same way, each row also giving the groups (GI / reflections / shadows) the place was measured at in the
run with the rule on, from its "q27|<kind>|<name>|<hour>|<mode>|<active>|<why>|<gi>|<refl>|<shadow>" line.
"""
import os
import re
import sys
from datetime import datetime


PASSES25 = ("shadows", "base_nanite", "lumen", "translucency", "hair_skin", "skinning", "post", "upscaler", "lights", "fog_sky", "raytracing", "other")
SYS25 = ("gen.tick", "town.tick", "crowd.step", "crowd.pass", "crowd.band", "square.gen", "square.actor", "square.life", "townsfolk", "traffic", "heaven.cars", "wander")
CROWD25 = {"0": "Low", "1": "Medium", "2": "High"}


def num(v):
    try:
        return float(v)
    except ValueError:
        return v


def read(path):
    info, rows = {}, []
    prof = {}          # (the list of 2026-12-07, PR 1: (kind, name, hour) -> {"cpu": {key: value}, "gpu": {key: value}})
    q27 = {}           # (the list of 2026-12-11, PR 1: (kind, name, hour) -> the light's groups over the measure)
    with open(path, encoding="utf-8-sig") as f:
        for line in f:
            p = line.rstrip("\n").split("|")
            if len(p) >= 2 and p[0] == "perf25" and p[1] == "run":
                if "run25" not in info:
                    info["run25"] = dict(x.split("=", 1) for x in p[2:] if "=" in x)
                continue
            if len(p) >= 6 and p[0] in ("cpu25", "gpu25"):
                d = prof.setdefault((p[1], p[2], float(p[3])), {"cpu": {}, "gpu": {}})
                d[p[0][:3]][p[4]] = num("|".join(p[5:]))
                continue
            if len(p) >= 10 and p[0] == "q27":
                q27[(p[1], p[2], float(p[3]))] = {"mode": p[4], "active": p[5] == "1", "why": p[6], "groups": "/".join(p[7:10])}
                continue
            # (the user's of 2026-11-29, piece 5: "home|<city>|<building>|<closed>|<entered>|<isolated share>" after a home's row: a Closed
            # home is filed only if she stood in its level, isolated throughout (the review: a plain stand would pass as Closed's))
            if len(p) >= 6 and p[0] == "home":
                for r in reversed(rows):
                    if r["kind"] == "home" and r["name"] == p[1]:
                        r["bld"] = p[2]
                        if p[3] == "1" and "skipped" not in r and (p[4] != "1" or float(p[5]) < 0.95):
                            for k in list(r):
                                if k not in ("kind", "name", "hour"):
                                    del r[k]
                            r["skipped"] = f"not in its level isolated (entered {p[4]}, isolated {float(p[5]):.0%} of its frames)"
                        break
                continue
            if len(p) < 2 or p[0] != "perf":
                continue
            if p[1] == "info":
                # (one info line a leg: the first one's resolution, GPU, time and quality are the run's)
                if not info:
                    info = {"res": p[2], "gpu": p[3] if len(p) > 3 else "", "when": p[4] if len(p) > 4 else "",
                            "quality": p[5] if len(p) > 5 else "?", "sp": p[6] if len(p) > 6 else "?", "groups": p[8] if len(p) > 8 else ""}
                info["legs"] = info.get("legs", 0) + 1
            elif p[1] == "done":
                info["done"] = info.get("done", 0) + 1
            elif len(p) >= 6 and p[4] == "skipped":
                rows.append({"kind": p[1], "name": p[2], "hour": float(p[3]), "skipped": p[5]})
            elif len(p) >= 16:
                rows.append({"kind": p[1], "name": p[2], "hour": float(p[3]), "fps": float(p[4]), "p95": float(p[5]), "p99": float(p[6]),
                             "game": float(p[7]), "draw": float(p[8]), "rhi": float(p[9]), "gpu": float(p[10]), "frames": int(p[11]),
                             "x": float(p[12]), "y": float(p[13]), "biome": p[14], "run": float(p[15])})
    for r in rows:
        r["prof"] = prof.get((r["kind"], r["name"], r["hour"]))
        r["q27"] = q27.get((r["kind"], r["name"], r["hour"]))
    return info, rows


def variant25(info):
    """a run's build, crowd and who was hidden (its perf25|run line), for the headings and the comparison"""
    v = info.get("run25")
    if not v:
        return ""
    parts = [v.get("build", "?"), "crowd " + CROWD25.get(v.get("crowd", ""), v.get("crowd", "?"))]
    if v.get("hide", "none") != "none":
        parts.append("hidden: " + v["hide"].replace(",", ", "))
    if v.get("trace") == "1":
        parts.append("traced")
    return ", ".join(parts)


def f25(d, k, fmt="{:.1f}"):
    v = d.get(k) if d else None
    return fmt.format(v) if isinstance(v, float) else "-"


def tables25(rows):
    """the list of 2026-12-07, PR 1: the threads and cores, the game thread by system, the GPU by pass, for the places with a profile"""
    have = [r for r in rows if r.get("prof")]
    if not have:
        return []
    out = ["#### Threads and cores", "",
           "The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.", "",
           "| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |",
           "|" + "---|" * 16]
    for r in have:
        c = r["prof"]["cpu"]
        out.append(f"| {place(r)} | {f25(c, 'game_ms')} | {f25(c, 'render_ms')} | {f25(c, 'rhi_ms')} | {f25(c, 'gpu_ms')} | {f25(c, 'thread_game', '{:.0f}')} | {f25(c, 'thread_render', '{:.0f}')} | {f25(c, 'thread_rhi', '{:.0f}')} | {f25(c, 'workers_n', '{:.0f}')} | {f25(c, 'workers_busy', '{:.0f}')} | {f25(c, 'workers_max', '{:.0f}')} | {f25(c, 'process_cores', '{:.2f}')} | {f25(c, 'game_share', '{:.0f}')} | {f25(c, 'core_mean', '{:.0f}')} | {f25(c, 'core_min', '{:.0f}')}-{f25(c, 'core_max', '{:.0f}')} | {f25(c, 'core_sd', '{:.0f}')} |")
    out += ["", "#### The game thread by system", "",
            "Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.", "",
            "| Place | " + " | ".join(SYS25) + " |", "|" + "---|" * (len(SYS25) + 1)]
    for r in have:
        c = r["prof"]["cpu"]
        out.append(f"| {place(r)} | " + " | ".join(f25(c, 'sys:' + s, '{:.2f}') for s in SYS25) + " |")
    out += ["", "#### The GPU by pass", "",
            "The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.", "",
            "| Place | Frame ms | " + " | ".join(PASSES25) + " | Draw calls | Primitives (k) | Skeletal drawn / all |", "|" + "---|" * (len(PASSES25) + 5)]
    for r in have:
        g = r["prof"]["gpu"]
        why = "" if isinstance(g.get("captures"), float) and g["captures"] > 0 else (g.get("passes") if isinstance(g.get("passes"), str) else "no ProfileGPU capture")
        cells = [f25(g, k, "{:.2f}") for k in PASSES25] if not why else ["-"] * len(PASSES25)
        prims = f"{g['primitives'] / 1000:.0f}" if isinstance(g.get("primitives"), float) else "-"
        out.append(f"| {place(r)} | {f25(g, 'frame', '{:.1f}')} | " + " | ".join(cells) + f" | {f25(g, 'drawcalls', '{:.0f}')} | {prims} | {f25(g, 'skel_drawn', '{:.0f}')} / {f25(g, 'skel_total', '{:.0f}')} |")
    nopass = sorted({r["prof"]["gpu"]["passes"] for r in have if isinstance(r["prof"]["gpu"].get("passes"), str)})
    if nopass:
        out += ["", "No passes: " + "; ".join(nopass) + "."]
    out.append("")
    return out


def compare25(runs):
    """the squares in every run at one resolution side by side (crowd Low and High, the townsfolk, workers or crowd hidden, the animation
    frozen): who costs what"""
    by = {}
    for info, rows in runs:
        for r in rows:
            if r["kind"] != "square" or "skipped" in r:
                continue
            by.setdefault(place(r), []).append((variant25(info) or "-", r))
    if not by or len(runs) < 2:
        return []
    out = ["#### Who costs what", "", "The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).", "",
           "| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |",
           "|" + "---|" * 12]
    for k, lst in by.items():
        for v, r in lst:
            g = (r.get("prof") or {}).get("gpu", {}); c = (r.get("prof") or {}).get("cpu", {})
            if not (isinstance(g.get("captures"), float) and g["captures"] > 0):
                g = {}          # (no passes in this run: its build has no ProfileGPU)
            out.append(f"| {k} | {v} | {r['fps']:.1f} | {r['gpu']:.1f} | {r['game']:.1f} | {f25(g, 'shadows', '{:.2f}')} | {f25(g, 'base_nanite', '{:.2f}')} | {f25(g, 'skinning', '{:.2f}')} | {f25(g, 'hair_skin', '{:.2f}')} | {f25(g, 'translucency', '{:.2f}')} | {f25(c, 'sys:townsfolk', '{:.2f}')} | {f25(c, 'sys:crowd.step', '{:.2f}')} |")
    out.append("")
    return out


def place(r):
    h = "noon" if r["hour"] == 12 else "midnight" if r["hour"] == 0 else f"{r['hour']:.0f}:00"
    k = r["kind"]
    if k in ("square", "street"):
        return f"{r['name']}: {k}, {h}"
    if k == "home":
        return f"{r['name']}: inside a home, {h}"
    if k == "run":
        return f"{r['name']}: running"
    if k == "hall":
        return f"{r['name']}: first hall"
    return r["name"]


def before_rows(text, heading=""):
    """the BEFORE section's fps per (resolution, place), from its tables; for "After <x>" the section "Before <x>" if the page has one
    (the list of 2026-12-07: "After list 25" against "Before list 25", not list 16's BEFORE), its rows also keyed by the run's variant
    (its heading's build and crowd: several runs a resolution), and only its runs' own tables read (not the threads' or the GPU's)"""
    out = {}
    m = None
    rest = re.sub(r"^(after|mid)\s+", "", heading, flags=re.I)
    if rest != heading:
        m = re.search(r"^## Before " + re.escape(rest) + r"[ \t]*\n(.*?)(?=^## |\Z)", text, re.S | re.M | re.I)
        n = re.match(r"^list (\d+)$", rest, re.I)
        if not m and n:
            # the list of 2026-12-09: "After list 26" against the list before's "After list 25" when it has no "Before" of its own
            m = re.search(r"^## After list " + str(int(n.group(1)) - 1) + r"[ \t]*\n(.*?)(?=^## |\Z)", text, re.S | re.M | re.I)
    if not m:
        m = re.search(r"^## BEFORE[^\n]*\n(.*?)(?=^## |\Z)", text, re.S | re.M)
    if not m:
        return out
    res, var, intable = None, "", False
    for line in m.group(1).splitlines():
        h = re.match(r"^### (\d+x\d+)(?: \((.*)\))?\s*$", line)
        if h:
            res, var, intable = h.group(1), h.group(2) or "", False
            continue
        if line.startswith("#"):
            intable = False
            continue
        if line.startswith("| Place |"):
            intable = line.startswith("| Place | FPS |")
            continue
        c = [x.strip() for x in line.strip().strip("|").split("|")]
        if intable and res and len(c) >= 3 and re.match(r"^[\d.]+$", c[1]):
            out.setdefault((res, c[0]), float(c[1]))
            out[(res, var, c[0])] = float(c[1])
    return out


def section(heading, files, before):
    lines = [f"## {heading}", ""]
    stamp = datetime.now().strftime("%Y-%m-%d %H:%M")
    lines += [f"Written {stamp} from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.", ""]
    by_res = {}
    for path in files:
        info, rows = read(path)
        res = info.get("res", "?")
        by_res.setdefault(res, []).append((info, rows))
        unfinished = "" if info.get("done", 0) >= info.get("legs", 1) else " (a leg did not finish: the places after its last row were not measured)"
        grp = f" (by group: {info['groups']})" if info.get("groups") else ""
        var = variant25(info)
        lines += [f"### {res}" + (f" ({var})" if var else ""), "", f"Measured {info.get('when', '?')} on {info.get('gpu', '?')}, overall quality level {info.get('quality', '?')} (0 low to 3 epic){grp}, screen percentage {info.get('sp', '?')}, vertical sync off and no frame cap{unfinished}. From `{os.path.basename(path)}`.", ""]
        after = bool(before)
        head = "| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |" + (" Change |" if after else "")
        lines += [head, "|" + "---|" * (head.count("|") - 1)]
        for r in rows:
            if "skipped" in r:
                lines.append(f"| {place(r)} | skipped: {r['skipped']} |" + " |" * (10 if after else 9))
                continue
            ch = ""
            if after:
                b = before.get((res, var, place(r))) if var else before.get((res, place(r)))
                ch = f" {100.0 * (r['fps'] - b) / b:+.0f} % |" if b else " - |"
            where = f"{r['x'] / 1000:.1f}, {r['y'] / 1000:.1f}" + (f" ({r['run']:.0f} m run)" if r["kind"] == "run" else "")
            lines.append(f"| {place(r)} | {r['fps']:.1f} | {r['p95']:.1f} | {r['p99']:.1f} | {r['game']:.1f} | {r['draw']:.1f} | {r['rhi']:.1f} | {r['gpu']:.1f} | {r['frames']} | {where} | {r['biome']} |{ch}")
        lines.append("")
        lines += tables25([r for r in rows if "skipped" not in r])
    if any(info.get("run25") for runs in by_res.values() for info, _ in runs):
        # (the list of 2026-12-07, PR 1: the runs carry their own build in their headings: a Development package's numbers are its own)
        lines.insert(3, "\nThe list of 2026-12-07's profile (`RD/RDList25a.cpp`): each run's heading names its build (a Development package for the GPU's passes, which a Shipping build compiles out), its crowd setting and who was hidden (`perf_mistward.ps1 -Hide`). Under each run's table: its threads and cores, the game thread by system and the GPU by pass, from the same places' `cpu25|` and `gpu25|` lines.")
    for res, runs in by_res.items():
        cmp_ = compare25(runs)
        if cmp_:
            lines += [f"### {res}: the runs side by side", ""] + cmp_
    return "\n".join(lines)


CLOSED_PAIR = ("immersive", "Immersive", "Immersive Interiors", "closed", "Closed", "Closed Structures")
DLSS_PAIR = ("immersive", "TSR", "TSR", "dlss", "DLSS UP", "DLSS Ultra Performance")
QUALITY_PAIR = ("q27off", "Epic", "Epic everywhere (rd.Quality27 0)", "q27on", "High", "High where it costs (rd.Quality27 1)")


def closed_section(heading, files, pair=CLOSED_PAIR, intro=None):
    """two runs side by side, a table a resolution (the files named by their mode: `_<key>_` in the name)"""
    ka, sa, la, kb, sb, lb = pair
    q27 = pair is QUALITY_PAIR          # (the list of 2026-12-11, PR 1: the groups each place was measured at with the rule on)
    runs = {}
    for path in files:
        base = os.path.basename(path).lower()
        mode = "closed" if f"_{kb}_" in base else "immersive" if f"_{ka}_" in base else None
        if not mode:
            continue
        info, rows = read(path)
        runs.setdefault(info.get("res", "?"), {})[mode] = (info, rows)
    stamp = datetime.now().strftime("%Y-%m-%d %H:%M")
    lines = [f"## {heading}", "",
             intro.format(stamp=stamp) if intro else f"Written {stamp} from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Structures closed|immersive -WildsOnly`, `RD/RDList16.cpp`), the editor closed, full screen, once in each of the Options page's two modes for buildings ([game-modes.md](game-modes.md)): **Immersive Interiors** (every building built whole in the town) and **Closed Structures** (each building a shell, its furniture laid in a level of its own only while she is inside, its windows pictures). Each city's square and a street about 100 m off it at noon and at midnight, each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the same places in both modes and at both resolutions (replayed from one places file). Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time.", ""]
    for res in sorted(runs, key=lambda r: -int(r.split("x")[0]) if "x" in r else 0):
        im, cl = runs[res].get("immersive"), runs[res].get("closed")
        ref = cl or im
        info = ref[0]
        unfinished = [m for m, v in ((sa, im), (sb, cl)) if v and v[0].get("done", 0) < v[0].get("legs", 1)]
        note = f" (the {' and '.join(unfinished)} run did not finish: places after its last row not measured)" if unfinished else ""
        missing = [m for m, v in ((la, im), (lb, cl)) if not v]
        note += f" ({' and '.join(missing)} not measured at this resolution)" if missing else ""
        grp = f" (by group: {info['groups']})" if info.get("groups") else ""
        when = " and ".join(f"{m} {v[0].get('when', '?')}" for m, v in ((lb, cl), (la, im)) if v)
        if pair is CLOSED_PAIR:
            lines += [f"### {res}", "", f"Measured ({when}) on {info.get('gpu', '?')}, overall quality level {info.get('quality', '?')} (0 low to 3 epic){grp}, screen percentage {info.get('sp', '?')}, vertical sync off and no frame cap{note}.", ""]
        else:
            # (each run's own settings: the two differ in their upscaler and screen percentage)
            each = "; ".join(f"{m}: overall quality level {v[0].get('quality', '?')}, screen percentage {v[0].get('sp', '?')}" + (f" (by group: {v[0]['groups']})" if v[0].get("groups") else "")
                             for m, v in ((la, im), (lb, cl)) if v)
            lines += [f"### {res}", "", f"Measured ({when}) on {info.get('gpu', '?')}, vertical sync off and no frame cap{note}. {each}.", ""]
        head = f"| Place | {sa} FPS | {sb} FPS | Change |" + (" Groups with the rule on (GI/refl/shadow) |" if q27 else "") + f" {sa} p95 ms | {sb} p95 ms | {sa} GPU ms | {sb} GPU ms | Where (km) | Biome there |"
        lines += [head, "|" + "---|" * (head.count("|") - 1)]
        rows_i = {place(r): r for r in (im[1] if im else [])}
        rows_c = {place(r): r for r in (cl[1] if cl else [])}
        order = list(dict.fromkeys([place(r) for r in ref[1]] + ([k for k in rows_i if k not in rows_c] if cl else [])))
        means = {"immersive": [], "closed": []}
        for k in order:
            a, b = rows_i.get(k), rows_c.get(k)
            if (not a or "skipped" in a) and (not b or "skipped" in b):
                why = (b or a)["skipped"]
                lines.append(f"| {k} | skipped in both{' modes' if pair is CLOSED_PAIR else ''}: {why} |" + " |" * (9 if q27 else 8))
                continue
            def f(r, key, fmt="{:.1f}"):
                return "-" if not r else ("skipped" if key != "fps" else f"skipped: {r['skipped']}") if "skipped" in r else fmt.format(r[key])
            ch = "-"
            if a and b and "skipped" not in a and "skipped" not in b and a["fps"] > 0:
                ch = f"{100.0 * (b['fps'] - a['fps']) / a['fps']:+.0f} %"
                means["immersive"].append(a["fps"]); means["closed"].append(b["fps"])
            r0 = b if b and "skipped" not in b else a
            where = f"{r0['x'] / 1000:.1f}, {r0['y'] / 1000:.1f}" if r0 and "skipped" not in r0 else "-"
            biome = r0["biome"] if r0 and "skipped" not in r0 else "-"
            grp_on = ""
            if q27:
                qd = b.get("q27") if b and "skipped" not in b else None
                grp_on = f" {qd['groups']}{' (lowered: ' + qd['why'] + ')' if qd['active'] else ''} |" if qd else " - |"
            lines.append(f"| {k} | {f(a, 'fps')} | {f(b, 'fps')} | {ch} |{grp_on} {f(a, 'p95')} | {f(b, 'p95')} | {f(a, 'gpu')} | {f(b, 'gpu')} | {where} | {biome} |")
        if means["closed"]:
            mi, mc = sum(means["immersive"]) / len(means["immersive"]), sum(means["closed"]) / len(means["closed"])
            cities = [(rows_i[k]["fps"], rows_c[k]["fps"]) for k in rows_c if rows_c[k].get("kind") in ("square", "street") and k in rows_i and "skipped" not in rows_i[k] and "skipped" not in rows_c[k]]
            lines += ["", f"Over the {len(means['closed'])} places measured in both{' modes' if pair is CLOSED_PAIR else ''}: {la} {mi:.1f} FPS on average, {lb} {mc:.1f} ({100.0 * (mc - mi) / mi:+.0f} %)."
                      + (f" In the cities' squares and streets alone: {sum(x for x, _ in cities) / len(cities):.1f} against {sum(y for _, y in cities) / len(cities):.1f} ({100.0 * (sum(y for _, y in cities) - sum(x for x, _ in cities)) / sum(x for x, _ in cities):+.0f} %)." if cities else "")]
            # (the user's of 2026-11-29, piece 5: inside a home in each city)
            homes = [(rows_i[k]["fps"], rows_c[k]["fps"]) for k in rows_c if rows_c[k].get("kind") == "home" and k in rows_i and "skipped" not in rows_i[k] and "skipped" not in rows_c[k]
                     and rows_i[k].get("bld") == rows_c[k].get("bld")]          # (the same home in both)
            if homes:
                hi, hc = sum(x for x, _ in homes) / len(homes), sum(y for _, y in homes) / len(homes)
                lines[-1] += f" Inside a home in each city: {hi:.1f} against {hc:.1f} ({100.0 * (hc - hi) / hi:+.0f} %)."
        lines.append("")
    return "\n".join(lines)


DLSS_INTRO = ("Written {stamp} from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Upscaler 5 -Structures immersive -WildsOnly "
              "-PlacesFrom <the earlier run>`, `RD/RDList16.cpp`), the editor closed, full screen, in Immersive Interiors (every building whole in "
              "the town: the crowded case), drawn by **DLSS Ultra Performance** (the Options page's Upscaler: it draws a third of the screen's "
              "width and height and NVIDIA's DLSS makes the full picture; under it Heaven's glass is see-through and no window is covered, the list "
              "of 2026-12-01's PR 5), against the same places drawn by **TSR** (the engine's own upscaler, the earlier run's file replayed). "
              "Each city's square and a street about 100 m off it at noon and at midnight, each biome at its nearest site to Brokenspire at noon, "
              "standing, then running 30 s from there. Each standing place settled 20 s after the world round her was built, then measured until "
              "15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th "
              "percentile frame time in ms; GPU ms the engine's own GPU time. The upscaler of each run is in its groups' line, as the engine's "
              "variables read (the choice, DLSS supported, `r.NGX.DLSS.Enable`, `r.ScreenPercentage`, `r.AntiAliasingMethod`, its name); the "
              "earlier run predates that field.")


QUALITY_INTRO = ("Written {stamp} from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Quality27 0|1 -WildsOnly -PlacesFrom "
                 "<one places file>`, `RD/RDList16.cpp`), the editor closed, full screen, the same package run twice over the same places: "
                 "**Epic** (`-RDQuality27=0`: the player's groups, every one at Epic) and **High** (`-RDQuality27=1`, the list of 2026-12-11's "
                 "PR 1, `RD/RDList27a.cpp`: the scalability groups Global Illumination (Lumen's GI), Reflections (Lumen's reflections) and "
                 "Shadows (the virtual shadow maps) lowered from Epic to High while she is in a city or in the wilds' worst biomes: the volcanoes, "
                 "the glacial land, the temperate autumn forests). Each city's square and a street about 100 m off it at noon and at midnight, "
                 "each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there. Each standing place settled 20 s "
                 "after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD "
                 "hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time. The "
                 "groups column is what the engine read at the end of the place's measure in the run with the rule on (lowered: why the rule held "
                 "them there); a place whose groups read 3/3/3 there was measured at Epic in both runs.")


DUSK_PAIR = ("dusk29off", "Before", "rd.Dusk29 0 (as before)", "dusk29on", "Dusk29", "rd.Dusk29 1")
DUSK_INTRO = ("Written {stamp} from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Dusk29 0|1 -Hours 7,11,17,18 -Clock "
              "-Only square:Brokenspire -PlacesFrom <one places file>`, `RD/RDList16.cpp`, `RD/RDList29h.cpp`), the editor closed, full screen, "
              "the same package run twice over the same places: **before** (`-RDDusk29=0`) and with **the dusk's rule** (`-RDDusk29=1`, the list "
              "of 2026-12-17's PR 9: the low sun's virtual shadow cache kept steady while the day's clock turns it, the still clutter cached as "
              "static shadow casters). Each square at 07:00, 11:00, 17:00 and 18:00 with the clock running while it is measured (the sun "
              "turning four times a second, as in play), settled 20 s and measured until 15 s and 300 frames had passed (at most 45 s), clear "
              "weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own "
              "GPU time. Each place's `dusk29|` line says the sun's height, its turns and the frames the rule held.")


LIST28_FLOOR = 0.9          # (docs/improvements28_plan.md: a dressed biome keeps 90 % of its frame rate before the list)


def list28_section(heading, files):
    """the list of 2026-12-14 (docs/improvements28.txt, PR 16): the files are the run before the list (its biomes the dressed ones
    measured at the plan's start) and the run after it, the same places replayed (-PlacesFrom). Each biome of the first against its
    floor; the biomes the first did not measure (the jungles new with PR 4) after only"""
    (ib, rb), (ia, ra) = read(files[0]), read(files[1])
    key = lambda r: (r["kind"], r["name"], r["hour"])
    before = {key(r): r for r in rb if r["kind"] == "biome" and "fps" in r}
    after = {key(r): r for r in ra if r["kind"] == "biome" and "fps" in r}
    out = [f"## {heading}", "",
           f"The Shipping package at {ia.get('res', '?')} on {ia.get('gpu', '?')}, the game's defaults (DLSS Ultra Performance), noon, "
           f"each place settled 20 s and measured 15 s: before the list ({os.path.basename(files[0])}, {ib.get('when', '?')}) and after it "
           f"({os.path.basename(files[1])}, {ia.get('when', '?')}), the same places (`perf_mistward.ps1 -PlacesFrom`; where the ground "
           f"stands at another height the world's change of PR 4 moved it). A dressed biome's floor is {LIST28_FLOOR:.0%} of its frame rate "
           "before the list ([the plan](improvements28_plan.md)).", "",
           "| Biome | FPS before | FPS after | After / before | Floor | p99 ms before | p99 ms after | GPU ms before | GPU ms after |",
           "|---|---|---|---|---|---|---|---|---|"]
    held = 0
    for k in sorted(before, key=lambda k: k[1]):
        b_, a_ = before[k], after.get(k)
        if not a_:
            out.append(f"| {k[1]} | {b_['fps']:.1f} | not measured | | | {b_['p99']:.1f} | | {b_['gpu']:.1f} | |")
            continue
        s = a_["fps"] / b_["fps"]; ok = s >= LIST28_FLOOR; held += ok
        out.append(f"| {k[1]} | {b_['fps']:.1f} | {a_['fps']:.1f} | {s:.0%} | {'held' if ok else '**missed**'} | {b_['p99']:.1f} | "
                   f"{a_['p99']:.1f} | {b_['gpu']:.1f} | {a_['gpu']:.1f} |")
    out += ["", f"{held} of {len(before)} dressed biomes hold their floor.", "",
            "The biomes the run before did not measure, after only (the jungles are new with the list's PR 4):", "",
            "| Biome | FPS after | p99 ms | GPU ms |", "|---|---|---|---|"]
    for k in sorted(after, key=lambda k: k[1]):
        if k in before:
            continue
        a_ = after[k]
        out.append(f"| {k[1]}{' (new)' if k[1] == 'jungles' else ''} | {a_['fps']:.1f} | {a_['p99']:.1f} | {a_['gpu']:.1f} |")
    return "\n".join(out) + "\n"


LIST29_FAST = 25.0          # (docs/improvements29_plan.md, PR 10: the volcanoes NOT FAST under 25 frames a second)
LIST29_BIOMES = ("volcanoes", "marshes", "wetlands", "mountains and peaks", "burned plain", "volcanic tundra", "geothermal caldera")


def list29_section(heading, files):
    """the list of 2026-12-17 (docs/improvements29.txt, PR 26): the files are the run before the list (list 28's package's run after
    its own list) and the list 29 package's run at the same places (-PlacesFrom the first). Every place measured in both, side by side;
    the biomes the list changed (the volcanoes, marshes and peaks, and their kin) first, the volcanoes against PR 10's 25 frames a second"""
    (ib, rb), (ia, ra) = read(files[0]), read(files[1])
    key = lambda r: (r["kind"], r["name"], r["hour"])
    before = {key(r): r for r in rb if "fps" in r}
    after = {key(r): r for r in ra if "fps" in r}
    out = [f"## {heading}", "",
           f"The Shipping package at {ia.get('res', '?')} on {ia.get('gpu', '?')}, the game's defaults (DLSS Ultra Performance), "
           f"each place settled 20 s and measured 15 s: before the list ({os.path.basename(files[0])}, {ib.get('when', '?')}: list 28's "
           f"package) and after it ({os.path.basename(files[1])}, {ia.get('when', '?')}), the same places (`perf_mistward.ps1 -PlacesFrom`; "
           "where the ground stands at another height the world's change of PRs 11 and 13 moved it). The volcanoes are NOT FAST under "
           f"{LIST29_FAST:.0f} frames a second ([the plan](improvements29_plan.md), PR 10).", ""]
    head = ("| Place | Hour | FPS before | FPS after | After / before | p99 ms before | p99 ms after | game ms before | game ms after "
            "| GPU ms before | GPU ms after |")
    def row(k):
        b_, a_ = before.get(k), after.get(k)
        f = lambda r, n: f"{r[n]:.1f}" if r else ""
        s = f"{a_['fps'] / b_['fps']:.0%}" if a_ and b_ else ("not measured after" if b_ else "new")
        return (f"| {k[0]} {k[1]} | {k[2]:g} | {f(b_, 'fps')} | {f(a_, 'fps')} | {s} | {f(b_, 'p99')} | {f(a_, 'p99')} | "
                f"{f(b_, 'game')} | {f(a_, 'game')} | {f(b_, 'gpu')} | {f(a_, 'gpu')} |")
    keys = sorted(set(before) | set(after), key=lambda k: (k[0], k[1], k[2]))
    mine = [k for k in keys if k[1] in LIST29_BIOMES or any(x in k[1] for x in LIST29_BIOMES)]
    out += ["The biomes the list changed:", "", head, "|" + "---|" * 11] + [row(k) for k in mine]
    vol = [after[k]["fps"] for k in mine if k[1] == "volcanoes" and k in after]
    if vol:
        v = min(vol)
        out += ["", f"The volcanoes after the list: {v:.1f} frames a second at the slowest of their places: "
                + ("FAST." if v >= LIST29_FAST else f"**NOT FAST** (under {LIST29_FAST:.0f}).")]
    out += ["", "Every other place:", "", head, "|" + "---|" * 11] + [row(k) for k in keys if k not in mine]
    both = [after[k]["fps"] / before[k]["fps"] for k in keys if k in before and k in after]
    if both:
        both.sort()
        out += ["", f"{len(both)} places measured in both: after / before from {both[0]:.0%} to {both[-1]:.0%}, the median {both[len(both) // 2]:.0%}."]
    return "\n".join(out) + "\n"


def main():
    doc, heading, files = sys.argv[1], sys.argv[2], sys.argv[3:]
    text = open(doc, encoding="utf-8").read() if os.path.exists(doc) else "# Performance\n\nThe packaged game's frame rate in every city and every biome, measured before and after the list of 2026-11-22 ([improvements16.txt](improvements16.txt)).\n\n"
    before = before_rows(text, heading) if heading.upper().startswith(("AFTER", "MID")) else {}
    if heading.lower().startswith("closed structures"):
        new = closed_section(heading, files)
    elif heading.lower().startswith("dlss"):
        new = closed_section(heading, files, DLSS_PAIR, DLSS_INTRO)
    elif heading.lower().startswith("list 27: lumen"):
        new = closed_section(heading, files, QUALITY_PAIR, QUALITY_INTRO)
    elif heading.lower().startswith("list 29: the square at dawn"):
        new = closed_section(heading, files, DUSK_PAIR, DUSK_INTRO)
    elif heading.lower().startswith("list 29: before and after"):
        new = list29_section(heading, files)
    elif heading.lower().startswith("list 28"):
        new = list28_section(heading, files)
    else:
        new = section(heading, files, before)
    # (the section of exactly this heading (not one that only starts with it); the new text put in as it is, not as a pattern)
    pat = re.compile(r"^## " + re.escape(heading) + r"[ \t]*\n.*?(?=^## |\Z)", re.S | re.M)
    text = pat.sub(lambda m: new + "\n", text) if pat.search(text) else text.rstrip("\n") + "\n\n" + new + "\n"
    with open(doc, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("perf_doc: wrote", heading, "into", doc)


if __name__ == "__main__":
    main()
