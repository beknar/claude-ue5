"""Whole dungeons for the headless game (C++ RD/RDRunSim.cpp's -RDRun): the jobs written, the results read. python 3, no packages.
  one <file.json> [options]             one run (for a game started by hand: -RDRun=<file.json> -RDRunOut=<file>), the first hero and seed
  make <jobs.json> <build> [options]    ue_headless.py's jobs, one a hero and seed (its result: <out dir>/<id>/run.jsonl)
  collect <results...>                  a line a run: how it ended, tier reached, minutes a tier, deaths, rescues, bosses, crafts; then each
                                        hero's crafts, weapons and what no run of hers ever used; craft lists by hero: what does not come out;
                                        the heroes' crafts side by side; the trials: what each thing is worth beside nothing given;
                                        the wild runs as markdown tables (materials by hero, by land, what no run found);
                                        the long runs leg by leg: how each ended, the game's tier, deaths, crafts, what she had by then
  tail <run.jsonl> [n]                  the last n events of a run (40), a line each
options: heroes=Warrior+Mage seeds=1+2 mode=run|craft|trial|map|wild|campaign difficulty=0..3 max_tier=99 tier_minutes=240 wall_minutes=600 deaths=40 keep_items=0|1
         boss_band=6-10 (left out: the game's) tier_share=0.5 open_tiers=0 final_boss=0|1 (he is set at the start: a test of the end)
         trial_seconds=8 trial_pack=3 only=weapon+spell+... foe=<monster kind> (mode=trial; its tier: open_tiers)
         args=<more switches for the game, "+" between> (args=-csvCaptureFrames=9000: where a step's time goes, a .csv in the job's folder)
         mode=map: nobody plays; the whole dungeon of the seed built once and its rooms written ("map" lines): dashboard.py's maps
         at=<x>,<y> (begun there: a place of an earlier run of this seed tried again, with its tier by open_tiers)
         mode=wild: gathering out of doors (C++ RD/RDRunWild.cpp), a job a hero, seed and land; map=brokenspire and mem=12 unless given (12: not measured):
           land=1+2+3+4+5 (the tier's land; 0: any) biomes=<name+name> (left out: any; "_" for a space) minutes=60 (of game time) steal=0|1 (a lock
           opened though someone would notice) towns=0|1 (her recipes made at a town's stations half way and at the end); the seed is the world's too
         mode=campaign: the long run (C++ RD/RDRunCampaign35.cpp), a job a hero and seed; mem=10, land=5, wall_minutes=1440 unless given:
           legs=castle+wild+cave+bunker+walk+morrath (some of them, in the order wished; the castle only first) castle_hours=30 wild_minutes=90
           cave_minutes=60 bunker_minutes=60 walk_minutes=45 after_minutes=20 (a dungeon whose last boss is slain but not its
           share done, or the other way round, goes on that long) cave_tier=5 bunker_tier=5 (the game's tiers looked for) with land, biomes, steal, towns,
           deaths, tier_minutes, max_tier; from=<a leg's .sav> or from=<leg>@<results folder> (each hero's and seed's own leg_<leg>.sav there): the
           run begins with the leg after it, or goes on with that leg when it is the only one asked for. Without the castle and without from: kit=<file> and open_tiers=5 say what she begins with
         kit=<file.json: {"<hero>" or "all": {"<item>": count}}> dt=0.0333333 mem=6 map=mistward_castle commit=<hash>
(a job's time is wall_minutes and a quarter of an hour: the game ends itself first and says so. results: .jsonl files or folders, searched whole)"""
import base64, json, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
HEROES = ["Warrior", "Mage", "Warlock", "Rogue", "MartialArtist", "Summoner"]
LEGS = ["castle", "wild", "cave", "bunker", "walk", "morrath"]
EXE = "claude_ue5/Binaries/Linux/claude_ue5"


def options(a):
    o = {"heroes": "+".join(HEROES), "seeds": "1", "mode": "run", "difficulty": "1", "max_tier": "99", "tier_minutes": "240", "wall_minutes": "600", "deaths": "40", "keep_items": "0", "boss_band": "",
         "tier_share": "0.5", "open_tiers": "0", "final_boss": "0", "kit": "", "dt": "0.0333333", "mem": "6", "map": "mistward_castle", "commit": "",
         "at": "", "trial_seconds": "8", "trial_pack": "3", "only": "", "foe": "", "args": "", "land": "1", "biomes": "", "minutes": "60", "steal": "0", "towns": "1",
         "legs": "+".join(LEGS), "castle_hours": "30", "wild_minutes": "90", "cave_minutes": "60", "bunker_minutes": "60", "walk_minutes": "45", "after_minutes": "20", "cave_tier": "5", "bunker_tier": "5", "from": ""}
    if "mode=wild" in a: o.update(map="brokenspire", mem="12")
    if "mode=campaign" in a: o.update(mem="10", land="5", wall_minutes="1440")
    for x in a:
        k, eq, v = x.partition("="); assert eq and k in o, f"no such option: {x}"; o[k] = v
    assert o["mode"] in ("run", "craft", "trial", "map", "wild", "campaign"), o["mode"]
    if o["mode"] == "campaign":
        ls = o["legs"].split("+"); assert ls and len(set(ls)) == len(ls) and all(x in LEGS for x in ls) and "castle" not in ls[1:], f"legs: {o['legs']}"
        assert "+" not in o["land"] + o["biomes"], "a long run has one land"; assert o["map"] == "mistward_castle", "a long run begins on the castle's map"
    if not o["commit"]:
        try: o["commit"] = subprocess.run(["git", "-C", HERE, "rev-parse", "--short", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
        except (OSError, subprocess.CalledProcessError): o["commit"] = "unknown"
    return o


def runs(o):
    kits = json.load(open(o["kit"], encoding="utf-8")) if o["kit"] else {}; out = []
    for h in o["heroes"].split("+"):
        assert h in HEROES, h
        for s in map(int, o["seeds"].split("+")):
            r = {"hero": h, "seed": s, "mode": o["mode"], "difficulty": int(o["difficulty"]), "max_tier": int(o["max_tier"]), "tier_minutes": float(o["tier_minutes"]), "wall_minutes": float(o["wall_minutes"]),
                 "deaths": int(o["deaths"]), "keep_items": o["keep_items"] == "1", "tier_share": float(o["tier_share"]), "open_tiers": int(o["open_tiers"]), "final_boss": o["final_boss"] == "1",
                 "dt": float(o["dt"]), "commit": o["commit"], "kit": {**kits.get("all", {}), **kits.get(h, {})}}
            if o["boss_band"]: r["boss_band"] = [int(x) for x in o["boss_band"].split("-")]; assert len(r["boss_band"]) == 2, o["boss_band"]
            if o["at"]: r["start_at"] = [float(x) for x in o["at"].split(",")]; assert len(r["start_at"]) == 2, o["at"]
            if o["mode"] == "trial":
                r.update(trial_seconds=float(o["trial_seconds"]), trial_pack=int(o["trial_pack"]))
                if o["only"]: r["only"] = o["only"].split("+")
                if o["foe"]: r["foe"] = o["foe"]
            if o["mode"] == "campaign":
                r.update({k: float(o[k]) for k in ("castle_hours", "wild_minutes", "cave_minutes", "bunker_minutes", "walk_minutes", "after_minutes")}, legs=o["legs"], land=int(o["land"]), biome=o["biomes"].replace("_", " "), cave_tier=int(o["cave_tier"]),
                         bunker_tier=int(o["bunker_tier"]), steal=o["steal"] == "1", towns=o["towns"] == "1", **({"from": leg_file(o["from"], h, s)} if o["from"] else {}))
            if o["mode"] == "wild":
                for t in map(int, o["land"].split("+")):
                    for b in o["biomes"].split("+"): out.append({**r, "land": t, "biome": b.replace("_", " "), "minutes": float(o["minutes"]), "steal": o["steal"] == "1", "towns": o["towns"] == "1"})
                continue
            out.append(r)
    return out


def leg_file(w, h, s):
    """a leg's file by its own name, or the hero's and seed's of a results folder (ue_headless.py's: <folder>/campaign_<hero>..._s<seed>/<job>/leg_<leg>.sav)"""
    if os.path.isfile(w): return os.path.abspath(w)
    leg, at, d = w.partition("@"); assert at and os.path.isdir(d), f"no such file, nor <leg>@<folder>: {w}"
    fs = [os.path.join(a, f) for a, _, b in os.walk(d) for f in b if f == f"leg_{leg}.sav" and re.search(rf"campaign_{h}(_[A-Za-z0-9-]+)?_s{s}([\\/.]|$)", os.path.relpath(a, d))]
    assert fs, f"no leg_{leg}.sav of {h}, seed {s}, in {d}"; return os.path.abspath(max(fs, key=os.path.getmtime))


def job_id(r): return f"{r['mode']}_{r['hero']}" + (f"_t{r['land']}" + (f"_{re.sub(r'[^A-Za-z0-9]+', '-', r['biome'])}" if r["biome"] else "") if r["mode"] == "wild" else "") + ("_from-" + re.sub(r"[^A-Za-z0-9]+", "-", re.sub(r"^leg_|\.sav$", "", os.path.basename(r["from"])))[:16] if r.get("from") else "") + f"_s{r['seed']}"


def read(paths):
    """each run file's events (a line cut off by a killed game is left out)"""
    fs = []
    for p in paths: fs += [p] if os.path.isfile(p) else [os.path.join(d, f) for d, _, n in os.walk(p) for f in n if f.endswith(".jsonl")]
    out = []
    for f in sorted(set(fs)):
        ev = []
        for ln in open(f, encoding="utf-8"):
            try: x = json.loads(ln)
            except ValueError: continue
            if isinstance(x, dict) and "ev" in x: ev.append(x)
        if ev: out.append((f, ev))
    return out


def of(ev, kind): return [x for x in ev if x["ev"] == kind]


def run_line(f, ev):
    st, end, done = of(ev, "start"), of(ev, "end"), of(ev, "done"); s = st[0] if st else {}
    why = end[0]["reason"] if end else done[0]["why"] if done else f"cut short at {ev[-1]['t'] / 60:.0f} min"
    opened = [x for x in of(ev, "tier") if "opened" in x]; waits = [x for x in of(ev, "tier") if "what" in x]
    mins = [f"{x['minutes']:.0f}" for x in opened + waits]; last = ev[-1]["t"] / 60 - sum(x["minutes"] for x in opened + waits)
    bosses = [f"{x['name']}({x['what'][0]}{x['of_tier']})" for x in of(ev, "boss")]; crafts = [x for x in of(ev, "craft") if x["does"] == "recipe" and x["made"]]
    return {"file": f, "hero": s.get("hero", "?"), "seed": s.get("seed", 0), "why": why, "tier": max(x["tier"] for x in ev), "mins": "/".join(mins + [f"{last:.0f}"]), "total": ev[-1]["t"] / 60, "deaths": len(of(ev, "death")),
            "rescues": len(of(ev, "rescue")), "asides": len(of(ev, "aside")), "fights": len(of(ev, "fight")), "bosses": bosses, "crafts": len(crafts), "kinds": len({x["item"] for x in crafts}),
            "speed": done[0]["game_s"] / max(done[0]["wall_s"], 1) if done else 0.0, "mb": done[0]["peak_mb"] if done else 0, "end": end[0] if end else {}, "settings": tuple(str(s.get(k)) for k in ("difficulty", "keep_items", "boss_band", "tier_share", "commit", "map"))}


def plain(text, item):
    """a refusal without the item's own name and its tier, so that all of one reason are one line"""
    s = re.sub(r"tier \d+", "tier N", text or "(nothing said)")
    for n in sorted({item, item.replace("Scroll of ", "")}, key=len, reverse=True):
        i = s.lower().find(n.lower())
        while n and i >= 0: s = s[:i] + "<it>" + s[i + len(n):]; i = s.lower().find(n.lower(), i + 4)
    return s


def table(head, rows, first=26, wide=11):
    print(" " * first + "".join(f"{h[:wide - 1]:>{wide}}" for h in head))
    for name, cells in rows: print(f"{name[:first - 1]:{first}}" + "".join(f"{c:>{wide}}" for c in cells))


def side_by_side(cs):
    """the heroes' crafts beside one another: how many things she can make and use, by kind, by tier; the best of each; which only some have"""
    by = {}          # hero -> item -> its granted line (the first recipe of an item)
    for _, ev in cs:
        h = of(ev, "start")[0]["hero"]
        for x in of(ev, "recipe"):
            if x["pass"] == "granted" and (x["item"] not in by.setdefault(h, {}) or x["made"]): by[h][x["item"]] = x
    hs = [h for h in HEROES if h in by]
    if len(hs) < 2: return
    ok = {h: {i for i, x in by[h].items() if x["made"] and x.get("usable")} for h in hs}; items = {}
    for h in hs:
        for i, x in by[h].items(): items.setdefault(i, x)

    def what(x):
        """(the game's kind of a thing says how it is used, not what it is: a socket stone, a cave's draught and a potion are all Healing)"""
        n = x["item"]
        if n.endswith("Socket Stone"): return "Socket stone"
        if x["kind"] == "Component": return "Rune" if n.endswith(" Rune") else "Glyph" if n.endswith(" Glyph") else "Material"
        if x["kind"] == "Healing" and x["of_tier"] == 0 and x["station"] == "Alchemist" and not n.endswith("Potion") and not n.startswith(("Elixir", "Greater")): return "Draught, ward"
        return ("Potion" if x["kind"] in ("Healing", "Mana", "Speed") else x["kind"]) + (f" {x['slot']}" if x.get("slot") else "")
    print(f"\nThe heroes' crafts side by side ({len(items)} things; everything granted; what she can make and use)")
    print(" by kind"); table(hs + ["of"], [(k, [sum(what(items[i]) == k for i in ok[h]) for h in hs] + [sum(what(x) == k for x in items.values())]) for k in sorted({what(x) for x in items.values()})])
    kt = sorted({(what(x), x["of_tier"]) for x in items.values()}); rows = [(f"{k} t{n}", [sum(what(items[i]) == k and items[i]["of_tier"] == n for i in ok[h]) for h in hs] + [sum(what(x) == k and x["of_tier"] == n for x in items.values())]) for k, n in kt]
    print(f" by kind and tier (0: any): only the {sum(len(set(c[:-1])) > 1 for _, c in rows)} of {len(rows)} rows where the heroes differ"); table(hs + ["of"], [r for r in rows if len(set(r[1][:-1])) > 1])
    print(" by the tier a recipe asks for (0: any)"); table(hs + ["of"], [(f"tier {n}", [sum(items[i]["of_tier"] == n for i in ok[h]) for h in hs] + [sum(x["of_tier"] == n for x in items.values())]) for n in sorted({x["of_tier"] for x in items.values()})])
    print(" all"); table(hs + ["of"], [("usable", [len(ok[h]) for h in hs] + [len(items)])])
    if any("amount" in x for x in items.values()):
        rows = []; uneven = 0
        for k in sorted({what(x) for x in items.values() if x.get("amount")}):
            for n in range(0, 6):
                if not any(what(x) == k and x["of_tier"] == n for x in items.values()): continue
                best = [max([items[i]["amount"] for i in ok[h] if what(items[i]) == k and items[i]["of_tier"] <= n] or [0]) for h in hs]
                if len(set(best)) > 1: uneven += 1
                rows.append((f"{k} t{n}" + (" *" if len(set(best)) > 1 else ""), [f"{v:g}" for v in best]))
        print(f" the best of each kind she can have by a tier (its amount; * the heroes differ: {uneven} of {len(rows)} rows)"); table(hs, rows, 40)
    print(" had by some heroes only"); some = {}
    for i in items:
        w = tuple(h for h in hs if i in ok[h])
        if len(w) < len(hs): some.setdefault(w, []).append(i)
    for w, v in sorted(some.items(), key=lambda x: -len(x[1])): print(f"  {', '.join(w) or 'nobody'} ({len(v)}): {', '.join(sorted(v))}")


SHARES = {"Curse of Rot"}          # (it takes a share of its target's hit points: the trials' foes have 2,000 times theirs)
def trials(ts):
    """each thing beside the same fight with nothing given; more than one seed: the mean, and the spread of the plain ones says what a difference is worth"""
    top = {}
    for h in [h for h in HEROES if any(of(ev, "start")[0]["hero"] == h for _, ev in ts)]:
        by = {}; mine = [ev for _, ev in ts if of(ev, "start")[0]["hero"] == h]
        for ev in mine:
            for x in of(ev, "trial"):
                x["dealt"] = x.get("lost", x["dealt"])          # (what the foes lost: with marks, curses and allies)
                by.setdefault((x["group"], x["name"]), []).append(x)
        head = of(mine[0], "trials")[0] if of(mine[0], "trials") else {}; mean = lambda xs, k: sum(x[k] for x in xs) / max(len(xs), 1)
        base = {k: by.get(("plain", k), []) for k in ("plain", "armour")}
        if not base["plain"]: print(f"\n{h}, trials: no plain one is in the file"); continue
        lo, hi, d0 = min(x["dealt"] for x in base["plain"]), max(x["dealt"] for x in base["plain"]), mean(base["plain"], "dealt")
        tl, th, t0 = min(x["taken"] for x in base["plain"]), max(x["taken"] for x in base["plain"]), mean(base["plain"], "taken")
        cut = "" if all(of(ev, "done") and of(ev, "done")[0]["done"] for ev in mine) else "  (NOT FINISHED)"
        print(f"\n{h}, each thing tried for {head.get('seconds')} s at {head.get('pack')} of {head.get('foe')}, tier {mine[0][-1]['tier']}, {len(mine)} seed(s){cut}")
        print(f"  nothing given ({len(base['plain'])} times, {base['plain'][0]['with']}): {d0:.0f} dealt ({lo:.0f} to {hi:.0f}), {t0:.0f} taken ({tl:.0f} to {th:.0f})")
        none, never = [], []
        for g in ("weapon", "spell", "poison", "trap", "scroll", "ability", "slash", "socket", "ring", "armour", "shield", "item"):
            rows = []; nothing = by.get(("item", "nothing"), [])
            for (g2, n), xs in by.items():
                if g2 != g or n == "nothing": continue
                used = [x for x in xs if x["used"]]
                if not used: never.append(f"{g} {n}: {plain(xs[0]['says'], n)}"); continue
                b = base.get(used[0]["beside"]) or base["plain"]; d, tk = mean(used, "dealt"), mean(used, "taken"); bd, bt = mean(b, "dealt"), mean(b, "taken")
                more = [f"{k} {mean(used, k) - mean(b, k):+.0f}" for k in ("max_hp", "max_mana", "speed", "allies") if abs(mean(used, k) - mean(b, k)) >= 0.5]
                for k, lab in (("hp_back", "hp back"), ("mana_back", "mana back")):
                    if g == "item" and (v := mean(used, k) - (mean(nothing, k) if nothing else 0.0)) >= 0.5: more.append(f"{lab} {v:.0f}")
                same = lambda k, m: min(x[k] for x in b) <= m <= max(x[k] for x in b)
                if g == "scroll": quiet = d < 0.5 and not more
                else: quiet = same("dealt", d) and same("taken", tk) and not more
                if quiet: none.append(f"{g} {n}")
                if n in SHARES: never.append(f"{g} {n}: not to be compared here (a share of its target's hit points)"); continue
                rows.append((d, n, used[0]["of_tier"], d / bd if bd and g != "scroll" else None, tk / bt if bt else None, mean(used, "blows"), mean(used, "mana"), ", ".join(more), len(used)))
                if g in ("weapon", "spell"): top.setdefault(h, []).append((d / max(mean(used, "secs"), 0.1), n, g, used[0]["of_tier"]))
            if rows:
                print(f"  {g}: {len(rows)} used{'' if g != 'scroll' else ' (its own harm: she does not strike beside it)'}")
                for d, n, ti, r, k, bl, mn, more, c in sorted(rows, key=lambda x: -x[0]):
                    print(f"    {n[:34]:34} t{ti:<2} {d:8.0f} dealt" + (f" x{r:4.2f}" if r is not None else "      ") + (f"  taken x{k:4.2f}" if k is not None else "             ") + f"  {bl:4.0f} blows {mn:6.0f} mana  {more}")
        if none: print(f"  used, no effect seen ({len(none)}): {', '.join(sorted(none))}")
        if never: print(f"  not used ({len(never)}):"); [print("    " + x) for x in sorted(never)]
    if len(top) > 1:
        print("\nThe heroes beside one another: harm a second by the best weapon or spell found up to a tier (spells one on their own: their mana is given back)")
        rows = []
        for n in sorted({x[3] for v in top.values() for x in v}):
            if n > 5: continue
            best = [max([x for x in top.get(h, []) if x[3] <= n] or [(0, "", "", 0)]) for h in HEROES if h in top]; rows.append((f"tier {n}", [f"{b[0]:.0f}" for b in best])); rows.append(("", [b[1][:10] for b in best]))
        table([h for h in HEROES if h in top], rows, 10, 12)


def doc_parts():
    """the things docs/recipe_sources.md says recipes ask for -> (where in the wilds, on the farms)"""
    out = {}; f = os.path.join(HERE, "..", "..", "docs", "recipe_sources.md")
    if not os.path.isfile(f): return out
    here = False
    for ln in open(f, encoding="utf-8"):
        c = [x.strip() for x in ln.strip().strip("|").split("|")] if ln.startswith("|") else []
        if ln.startswith("| Thing |"): here = True; continue
        if here and not c: break
        if here and len(c) >= 6 and not c[0].startswith("---"): out[c[0]] = (c[4], c[5])
    return out


def wilds(ws):
    """the wild runs: markdown, to be pasted into docs/dungeon_runs.md"""
    row = lambda c: print("| " + " | ".join(str(x) for x in c) + " |")
    def head(c): print(); row(c); print("|" + "---|" * len(c))
    rs = []
    for f, ev in ws:
        s = of(ev, "start")[0]; w, e, d = of(ev, "wild"), of(ev, "end"), of(ev, "done"); got = {}; kinds = {}
        for x in of(ev, "item"):          # (from the events, so that a run cut short counts too; her own things taken up again are no find)
            kinds.update(x.get("kinds", {}))
            if x.get("from") == "her own": continue
            for n, c in x["got"].items(): t = got.setdefault(n, {}); t[x.get("from", "?")] = t.get(x.get("from", "?"), 0) + c
        rs.append({"f": f, "ev": ev, "s": s, "w": w[0] if w else {}, "got": got, "kinds": kinds, "could": {x["item"]: x for x in of(ev, "could")}, "made": {x["item"] for x in of(ev, "craft") if x["does"] == "recipe" and x["made"]},
                   "learned": [x["item"] for x in of(ev, "learned")], "why": e[0]["reason"] if e else d[0]["why"] if d else "cut short", "t": ev[-1]["t"] / 60, "land": f"tier {s['land']}" + (f", {s['asked_biome']}" if s.get("asked_biome") else "")})
    rs.sort(key=lambda r: (r["s"]["land"], r["s"].get("asked_biome", ""), HEROES.index(r["s"]["hero"]) if r["s"]["hero"] in HEROES else 99, r["s"]["seed"]))
    hs = [h for h in HEROES if any(r["s"]["hero"] == h for r in rs)]; lands = list(dict.fromkeys(r["land"] for r in rs)); mats = lambda r: {n for n in r["got"] if r["kinds"].get(n) == "Component"}
    print("## Gathering in the wilds: the runs"); head(["Land asked for", "Hero", "Seed", "Put in", "Ended", "Minutes", "km walked", "Finds", "Materials", "Recipes learned", "could be made", "made", "Deaths", "Rescues", "Travels", "Given up"])
    for r in rs:
        ev = r["ev"]; at = of(ev, "at"); m = r["w"].get("walked_m", at[-1]["walked_m"] if at else 0)
        row([r["land"], r["s"]["hero"], r["s"]["seed"], r["s"].get("biome", "?"), r["why"], f"{r['t']:.0f}", f"{m / 1000:.1f}", len(of(ev, "item")), len(mats(r)), len(r["learned"]), len(r["could"]), len(r["made"]), len(of(ev, "death")), len(of(ev, "rescue")), len(of(ev, "travel")), len(of(ev, "aside"))])
    print("\n### Kinds of material found, by hero and land (the number of different ones, all seeds together)"); head(["Land"] + hs + ["any hero"])
    for l in lands:
        by = {h: set().union(*[mats(r) for r in rs if r["land"] == l and r["s"]["hero"] == h]) if any(r["land"] == l and r["s"]["hero"] == h for r in rs) else None for h in hs}
        row([l] + ["-" if by[h] is None else len(by[h]) for h in hs] + [len(set().union(*[v for v in by.values() if v]))])
    allm = sorted(set().union(*[mats(r) for r in rs])); print("\n### Each material: how many, by hero, and from what"); head(["Material"] + hs + ["Lands", "From"])
    for n in allm:
        src = {}
        for r in rs:
            for k, c in r["got"].get(n, {}).items(): src[k] = src.get(k, 0) + c
        row([n] + [sum(sum(r["got"].get(n, {}).values()) for r in rs if r["s"]["hero"] == h) or "" for h in hs] + ["; ".join(l for l in lands if any(r["land"] == l and n in r["got"] for r in rs)), ", ".join(f"{k} {c}" for k, c in sorted(src.items(), key=lambda i: -i[1])[:5])])
    print("\n### Recipes that could be made with what she had, at what minute first (every recipe she knew counts; made ones with *)"); head(["Recipe", "Station"] + hs)
    for n in sorted({n for r in rs for n in r["could"]}):
        c = [min([r["could"][n]["t"] / 60 for r in rs if r["s"]["hero"] == h and n in r["could"]] or [-1]) for h in hs]; st = next(r["could"][n]["station"] for r in rs if n in r["could"])
        row([n, st] + ["" if v < 0 else f"{v:.0f}" + ("*" if any(n in r["made"] for r in rs if r["s"]["hero"] == h) else "") for h, v in zip(hs, c)])
    found = {n for r in rs for n in r["got"]}; parts = doc_parts()
    if parts:
        print("\n### Parts of recipes (docs/recipe_sources.md) no run found"); head(["Thing", "Said to be in the wilds", "On the farms"]); miss = [n for n in parts if n not in found and any(parts[n])]
        for n in miss: row([n, *parts[n]])
        print(f"\n{len(miss)} of the {sum(any(v) for v in parts.values())} parts the table gives the wilds or the farms were not found; found though the table gives them neither: {', '.join(sorted(n for n in found if n in parts and not any(parts[n]))) or 'none'}.")
        for h in hs:
            if len(hs) > 1: print(f"\n{h} did not find, another did: {', '.join(sorted(n for n in found if n in parts and not any(n in r['got'] for r in rs if r['s']['hero'] == h))) or 'nothing'}.")
    for t, k in (("Boxes", "boxes"), ("Places come to", "places"), ("Given up", "given_up"), ("What F did", "f")):
        n = {}
        for r in rs:
            for a, c in r["w"].get(k, {}).items(): n[a] = n.get(a, 0) + c
        if n: print(f"\n{t}: {', '.join(f'{a} {c}' for a, c in sorted(n.items(), key=lambda i: -i[1]))}.")
    for t, k in (("Rescues", "rescue"), ("Asides", "aside"), ("Travels", "travel")):
        n = {}
        for r in rs:
            for x in of(r["ev"], k): n[x["why"]] = n.get(x["why"], 0) + 1
        if n: print(f"\n{t}, why: {', '.join(f'{a} {c}' for a, c in sorted(n.items(), key=lambda i: -i[1]))}.")


def camps(ks):
    """the long runs: markdown, to be pasted into docs/dungeon_runs.md"""
    row = lambda c: print("| " + " | ".join(str(x) for x in c) + " |")
    def head(c): print(); row(c); print("|" + "---|" * len(c))
    num = lambda v: f"{v:g}" if isinstance(v, (int, float)) else str(v if v is not None else "")
    rs = []
    for f, ev in ks:
        s = of(ev, "start")[0]; e, d = of(ev, "end"), of(ev, "done"); legs = {}
        for x in of(ev, "leg"): legs.setdefault(x["name"], {})[x["what"]] = x
        for i, x in legs.items():          # (a leg begun and never ended: the game was cut off in it)
            if "end" not in x: t = x["start"]["t"]; x["end"] = {"outcome": "cut short", "minutes": (ev[-1]["t"] - t) / 60, "deaths": sum(y["t"] >= t for y in of(ev, "death")), "gtier": ev[-1].get("gtier", "?"), "crafts": {}, "cut": True}
        rs.append({"f": f, "ev": ev, "s": s, "hero": s["hero"], "seed": s["seed"], "legs": legs, "asked": s.get("legs", []), "why": e[0]["reason"] if e else d[0]["why"] if d else "cut short", "wall": d[0]["wall_s"] / 3600 if d else 0})
    rs.sort(key=lambda r: (HEROES.index(r["hero"]) if r["hero"] in HEROES else 99, r["seed"])); order = list(dict.fromkeys(x for r in rs for x in r["asked"]))
    made = lambda x: sum(x["crafts"].values())
    print("## The long run: leg by leg"); head(["Hero", "Seed", "Begun from", *[x.capitalize() for x in order], "Ended", "Hours of game", "of the servers'", "Deaths", "Crafts"])
    for r in rs:
        c = []
        for n in order:
            x = r["legs"].get(n, {}).get("end"); c.append("-" if n not in r["asked"] else "not reached" if not x else f"{x['outcome']}; tier {x['gtier']}, {x['minutes']:.0f} min, {x['deaths']} {'death' if x['deaths'] == 1 else 'deaths'}" + (f", {x['how']}" if x.get("how") else ""))
        es = [x["end"] for x in r["legs"].values()]
        row([r["hero"], r["seed"], r["s"].get("from", "the start"), *c, r["why"], f"{r['ev'][-1]['t'] / 3600:.1f}", f"{r['wall']:.1f}", sum(x["deaths"] for x in es), sum(made(x) for x in es)])
    print("\n### What she had at each leg's end"); head(["Hero", "Seed", "Leg", "Health", "Armour", "Mana", "Wears", "Shield", "Best weapon", "a blow", "Best spell", "a cast", "Spells", "Rings", "Recipes known", "Crafted in it", "Kinds of material", "could make", "Gold"])
    for r in rs:
        for n in order:
            x = r["legs"].get(n, {}).get("end")
            if not x or x.get("cut"): continue
            row([r["hero"], r["seed"], n, *[num(x.get(k)) for k in ("max_hp", "armour", "max_mana", "wears", "shield", "weapon", "weapon_damage", "spell", "spell_damage")], len(x.get("spells", [])), ", ".join(x.get("rings", [])), num(x.get("recipes_known")), made(x), len(x.get("materials", {})), num(x.get("could_make")), num(x.get("gold"))])
    print("\n### The last dungeon, tier by tier (the game's tiers)"); head(["Hero", "Seed", "Tiers opened: minutes, deaths", "Bosses slain", "Ended", "The key"])
    for r in rs:
        x = r["legs"].get("morrath", {}).get("end")
        if not x: continue
        mine = [y for y in r["ev"] if y.get("leg") == "morrath"]; ts = [y for y in mine if y["ev"] == "tier" and "minutes" in y]
        row([r["hero"], r["seed"], "; ".join(f"{y['gtier'] - (1 if 'opened' in y else 0)}: {y['minutes']:.0f} min, {y.get('deaths', '?')}" for y in ts) or "none", ", ".join(y["name"] for y in mine if y["ev"] == "boss") or "none", x["outcome"], "given" if x.get("given") else "her own"])
    for h in [h for h in HEROES if any(r["hero"] == h for r in rs)]:
        by = {}
        for r in rs:
            if r["hero"] == h:
                for n, x in r["legs"].items():
                    for i, c in x["end"]["crafts"].items(): by.setdefault(n, {}); by[n][i] = by[n].get(i, 0) + c
        if by: print(f"\n{h} crafted: " + "; ".join(f"in the {n} leg {', '.join(f'{i} {c}' if c > 1 else i for i, c in sorted(by[n].items()))}" for n in order if n in by) + ".")
    far = [(r, x) for r in rs for x in of(r["ev"], "way")]
    if far: head(["Hero", "Seed", "Down to", "How", "Why", "Minutes", "km walked", "km by the map", "Guards left"]); [row([r["hero"], r["seed"], x["to"], x["how"], x.get("why", ""), num(x["minutes"]), num(x["km_walked"]), num(x["km_map"]), x.get("guards_left", "")]) for r, x in far]
    walks = [(r, r["legs"]["walk"]["end"]) for r in rs if "walk" in r["legs"] and not r["legs"]["walk"]["end"].get("cut")]
    for r, x in walks: print(f"\n{r['hero']}, seed {r['seed']}, toward Vel Morrath: {num(x.get('km_walked'))} km on foot, {num(x.get('km_road'))} of the road's {num(x.get('km_road_all'))} km behind her, {num(x.get('km_map', 0))} km by the map.")
    for t, k in (("Rescues", "rescue"), ("Asides", "aside")):
        n = {}
        for r in rs:
            for x in of(r["ev"], k): w = f"{x.get('leg', '?')}: {x['why']}"; n[w] = n.get(w, 0) + 1
        if n: print(f"\n{t}, by leg and why: {', '.join(f'{a} {c}' for a, c in sorted(n.items(), key=lambda i: -i[1]))}.")


def collect(paths):
    all_ = read(paths); rs, cs, ts, ws, ks = [], [], [], [], []
    for f, ev in all_:
        m = of(ev, "start")[0].get("mode") if of(ev, "start") else "run"; (cs if m == "craft" else ts if m == "trial" else ws if m == "wild" else ks if m == "campaign" else rs if m == "run" else []).append((f, ev))
    if rs:
        ls = sorted((run_line(f, ev) for f, ev in rs), key=lambda x: (HEROES.index(x["hero"]) if x["hero"] in HEROES else 99, x["seed"]))
        for st in sorted({x["settings"] for x in ls}): print("settings: difficulty %s, keep items %s, boss's band %s, share a tier %s, commit %s, %s" % st)
        print(f"{'hero':14} {'seed':>5} {'ended':30} {'tier':>4} {'minutes a tier (the last to the end)':38} {'total':>6} {'deaths':>6} {'rescues':>7} {'aside':>5} {'fights':>6} {'crafts':>10} {'x real':>6} {'GB':>4}")
        for x in ls:
            print(f"{x['hero']:14} {x['seed']:5} {x['why'][:30]:30} {x['tier']:4} {x['mins']:38} {x['total']:6.0f} {x['deaths']:6} {x['rescues']:7} {x['asides']:5} {x['fights']:6} {x['crafts']:4} ({x['kinds']:3}) {x['speed']:6.1f} {x['mb'] / 1024:4.1f}")
            if x["bosses"]: print(f"{'':20} slain: {', '.join(x['bosses'])}")
        for h in [h for h in HEROES if any(x["hero"] == h for x in ls)]:
            ends = [x["end"] for x in ls if x["hero"] == h and x["end"]]
            if not ends: continue
            print(f"\n{h}: {sum(e['reason'] == 'won' for e in ends)} won of {sum(x['hero'] == h for x in ls)}")
            w = {}
            for e in ends:
                for n, v in e["weapons"].items(): t = w.setdefault(n, [0.0, 0]); t[0] += v["damage"]; t[1] += v["attacks"]
            tot = sum(v[0] for v in w.values()) or 1.0
            print("  damage by weapon:", ", ".join(f"{n} {v[0] / tot:.0%} ({v[0] / max(v[1], 1):.0f} a blow)" for n, v in sorted(w.items(), key=lambda i: -i[1][0])[:8]))
            made = sorted({n for e in ends for n in e["crafts"]}); print(f"  crafted ({len(made)}):", ", ".join(made))
            could = {}
            for e in ends:
                for n, v in e.get("could_make", {}).items(): could[n] = min(v, could.get(n, 99))
            if could: print(f"  could have made with what she found ({len(could)}):", "; ".join(f"from tier {k}: {', '.join(sorted(n for n, v in could.items() if v == k))}" for k in sorted(set(could.values()))))
            never = {}
            for g in {g for e in ends for g in list(e["used"]) + list(e["never_used"])}:
                used = {n for e in ends for n in e["used"].get(g, [])}; left = {n for e in ends for n in e["never_used"].get(g, [])} - used
                if left: never[g] = (len(used), sorted(left))
            for g, (n, left) in sorted(never.items()): print(f"  {g}: {n} used, never: {', '.join(left)}")
        why = {}
        for f, ev in rs:
            for x in of(ev, "rescue"): why[x["why"]] = why.get(x["why"], 0) + 1
        ways = [x for f, ev in rs for x in of(ev, "pocket") if not x["out"]]
        if ways: print("\nshut in by furniture:", len(ways), "times;", ", ".join(f"{k} {sum(x['way'] == k for x in ways)}" for k in ("walk", "jump", "none")), "(none: a player would be shut in too:", "; ".join(sorted({f"set {x.get('set', '?')} room {x['room']} at {x['at']}, round her {', '.join(x['round_her'])}" for x in ways if x["way"] == "none"})) or "nowhere", ")")
        bad = [f"{x['who']}: {', '.join(x['bad'])} ({x['doing']})" for f, ev in rs for x in of(ev, "nan")]
        if bad: print("\nno numbers:", "; ".join(bad))
        if why: print("\nrescues:", ", ".join(f"{k} {v}" for k, v in sorted(why.items(), key=lambda i: -i[1])))
    for f, ev in sorted(cs, key=lambda x: HEROES.index(of(x[1], "start")[0]["hero"])):
        h = of(ev, "start")[0]["hero"]; r = of(ev, "recipe"); g = [x for x in r if x["pass"] == "granted"]; s = [x for x in r if x["pass"] == "start"]
        made = [x for x in g if x["made"]]; done = of(ev, "done")
        print(f"\n{h}, every recipe: {len(g)}; as she begins {sum(x['made'] for x in s)} come out; with everything granted {len(made)}, of those she can use {sum(x.get('usable', False) for x in made)}" + ("" if done and done[0]["done"] else "  (THE LIST WAS NOT FINISHED)"))
        print("  stations that open with F:", ", ".join(f"{x['station']}{'' if x['opens'] else ' NO'}" for x in of(ev, "station")))
        for title, xs, key in (("does not come out", [x for x in g if not x["made"]], "says"), ("made, not usable", [x for x in made if not x.get("usable")], "use_says")):
            by = {}
            for x in xs: by.setdefault(plain(x.get(key), x["item"]), []).append(x["item"])
            for k, v in sorted(by.items(), key=lambda i: -len(i[1])): print(f"  {title}: {len(v)}: {k}\n      {', '.join(v)}")
        short = [x for x in g if x.get("parts_not_given")]
        if short: print("  parts the test could not give:", "; ".join(f"{x['item']}: {', '.join(x['parts_not_given'])}" for x in short))
    if cs: side_by_side(cs)
    if ts: trials(ts)
    if ws: wilds(ws)
    if ks: camps(ks)
    left = [f for f, ev in all_ if of(ev, "done") and "level was left" in of(ev, "done")[0]["why"]]
    if left: print("\nTHE LEVEL WAS LEFT:", ", ".join(left))
    if not all_: print("no runs there"); return 1
    return 0 if all(of(ev, "done") and of(ev, "done")[0]["done"] for _, ev in all_) else 1


def tail(path, n):
    for x in read([path])[0][1][-n:]:
        print(f"{x['t'] / 60:7.1f} t{x['tier']} {x['ev']:8} " + " ".join(f"{k}={json.dumps(v, ensure_ascii=False) if isinstance(v, (dict, list)) else v}" for k, v in x.items() if k not in ("ev", "t", "tier"))[:300])
    return 0


def main():
    a = sys.argv[1:]
    if len(a) < 2: print(__doc__); return 2
    if a[0] == "collect": return collect(a[1:])
    if a[0] == "tail": return tail(a[1], int(a[2]) if len(a) > 2 else 40)
    if a[0] not in ("one", "make") or (a[0] == "make" and len(a) < 3): print(__doc__); return 2
    o = options(a[3 if a[0] == "make" else 2:]); rs = runs(o)
    if a[0] == "one": json.dump(rs[0], open(a[1], "w", encoding="utf-8"), ensure_ascii=False, indent=1); print(f"{rs[0]['hero']}, seed {rs[0]['seed']}, {rs[0]['mode']}"); return 0
    jobs = []
    for r in rs:
        src = r.pop("from", None); jid = job_id({**r, "from": src})          # (the file goes with the job: ue_headless.py lays it on the server)
        b = base64.b64encode(json.dumps(r, ensure_ascii=False, separators=(",", ":")).encode()).decode()
        jobs.append({"id": jid, **({"inputs": {"from.sav": src}} if src else {}), "build": a[2], "exe": EXE, "timeout": int(r["wall_minutes"] * 60) + 900, "mem_gb": int(o["mem"]),
                     "args": ["claude_ue5", f"/Game/RandomDungeon/Maps/{o['map']}?Hero={r['hero']}", "-nullrhi", "-nosound", "-unattended", "-RDNoCover", "-SaveToUserDir",
                              "-abslog=@JOB@/game.log", f"-RDRunB64={b}", "-RDRunOut=@JOB@/run.jsonl", *(["-RDStructures=immersive"] if r["mode"] in ("wild", "campaign") else []), *(["-RDRunFrom=@IN@/from.sav"] if src else []), *(o["args"].split("+") if o["args"] else [])]})
    json.dump(jobs, open(a[1], "w", encoding="utf-8"), indent=1); print(f"{len(jobs)} jobs"); return 0


if __name__ == "__main__": sys.exit(main())
