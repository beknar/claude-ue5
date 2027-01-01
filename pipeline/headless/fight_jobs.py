"""Fights for the headless game (C++ RD/RDFightSim.cpp's -RDSim): the lists written, the results read. python 3, no packages.
  list <file.json> [options]            one list of fights (for a game started by hand: -RDSim=<file.json> -RDSimOut=<file>)
  jobs <jobs.json> <build> [options]    the same fights as ue_headless.py's jobs, one a hero and tier (its result: <out dir>/<id>/fights.jsonl)
  bunkers <jobs.json> <build> [options] the bunkers' own (tiers=3+12+25 reps=20): `reps` packs of three drawn from each floor's kinds
                                        (bunker_foes34.json's lists), and each kind of its own one, two and three at a time, four times
  table <results...>                    by hero and tier: fights, won, seconds, hit points left, dealt and taken
  same <results a> <results b>          the fights of one id and seed in both: how many ended alike to the last number
  compare <results a> <results b>       the two by hero and tier: won, seconds and damage taken, with the spread each has by chance
options: heroes=Warrior+Mage tiers=1+3+5 reps=10 seed=1000 pack=3 seconds=75 dt=0.0333 boss=0|1 mem=4 timeout=1800 map=mistward_castle kinds=
(kinds=A+B: a fight against each of these alone, `pack` of them; map=bunkers: a game a tier, started at that depth, so `list` takes one tier.
 (a tier's kit is balance6.json's; past tier 5 the kit of 5, the hero and her armour raised to the tier, as 868's balance29, her weapon not:
  that is less than a player wears there. gear=quality, always so for `bunkers`: the gear in its tier's quality (Masterwork at 11 to 15...).
 gear=crafts: the same with what list 35 lets her make: the Warrior's forged blade, armour and shield, the Martial Artist's wraps, two each of six
 of the Rogue's vials and traps.
 map=bunkers without kinds= lays the castle's first tier at every depth: use `bunkers`.
 results: a .jsonl file or a folder, searched whole)"""
import base64, json, math, os, random, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
BAL = json.load(open(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "mistward", "balance6.json"), encoding="utf-8"))
HEROES = ["Warrior", "Mage", "Warlock", "Rogue", "MartialArtist", "Summoner"]
EXE = "claude_ue5/Binaries/Linux/claude_ue5"
ART = os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt")


def options(a):
    o = {"heroes": "+".join(HEROES), "tiers": "1+2+3+4+5", "reps": "10", "seed": "1000", "pack": "3", "seconds": None, "dt": "0.0333333", "boss": "0", "mem": "4", "timeout": "1800", "map": "mistward_castle", "kinds": "", "gear": "plain"}
    for x in a:
        k, eq, v = x.partition("="); assert eq and k in o, f"no such option: {x}"; o[k] = v
    return o


def quality_kit(h, t):
    """what she would wear at the game's tier t: the kit of the castle's tier it repeats, each thing in its quality, every tome she has learned by then"""
    q, k, K = (t - 1) // 5, (t - 1) % 5 + 1, BAL["kits"].get(h, {}); a = dict(K.get(str(k), {}))
    if q:
        w = json.load(open(os.path.join(ART, "balance", "tier25.json"), encoding="utf-8"))["qualities"][q - 1] + " "
        a.update({f: w + a[f] for f in ("weapon", "armour", "shield") if a.get(f)}); a["rings"] = [w + x for x in a.get("rings", [])]
        a["tomes"] = list(dict.fromkeys(x for i in "12345" for x in K.get(i, {}).get("tomes", [])))
        if K.get("5", {}).get("slash"): a["slash"] = K["5"]["slash"]
    return {f: v for f, v in a.items() if v and (f != "slash" or h == "Warrior")}



def crafts_kit(h, t):
    """quality_kit's with what list 35's crafts give her at the game's tier t, and what she carries besides its potions"""
    k, L = quality_kit(h, t), os.path.join(ART, "list35"); J = lambda n: json.load(open(os.path.join(L, n), encoding="utf-8")); g = min(t, 5); base = (t - 1) % 5 + 1
    Q = [""] + [q + " " for q in json.load(open(os.path.join(ART, "balance", "tier25.json"), encoding="utf-8"))["qualities"]]; q = Q[(t - 1) // 5]
    if h == "Warrior":
        W = [w for w in J("forge35_works.json")["works"] if w["tier"] == base]
        for f in ("weapon", "armour", "shield"):
            X = [w for w in W if w["kind"] == f and (f != "weapon" or any(s in w["name"] for s in ("Sword", "Blade", "Wakizashi")))]          # (a blade: as quick as her kit's)
            if X and (f != "shield" or k.get("shield")): k[f] = q + max(X, key=lambda w: w["damage_or_armour"])["name"]
    if h == "MartialArtist": k["armour"] = q + J("wraps35.json")["sets"][base - 1]["name"]
    more = []
    if h == "Rogue":
        for n, names in (("poisons35.json", ("Adder Venom", "Creeping Nightshade", "Drowsing Poppy")), ("traps35.json", ("Spike Trap", "Fire Pot", "Deadfall"))):
            D = J(n); more += [f"{f['name']} {D['roman'][g - 1]}" for f in D["families"] if f["name"] in names and f["grades"][0] <= g <= f["grades"][1]]
    return k, more


def bunkers(o):
    F = json.load(open(os.path.join(ART, "list34", "bunker_foes34.json"), encoding="utf-8")); own = [k["name"] for k in F["kinds"]]
    raiders = sorted(set(re.findall(r'"(Raider_\w+32_\d)"', open(os.path.join(ART, "list32", "raiders_measured.json"), encoding="utf-8").read()))); out = []
    for h in o["heroes"].split("+"):
        assert h in HEROES, h
        for t in map(int, o["tiers"].split("+")):
            one = lambda n, ks, p, s, r: {"id": f"{h}_t{t}_{n}", "kinds": ks, "hero": h, "tier": t, "pack": p, "boss": False, "seconds": float(o["seconds"] or BAL["trial"]["seconds"]),
                                          "spawn_m": BAL["trial"]["spawn_m"], "seed": s, "reps": r, "kit": quality_kit(h, t), "potions": BAL["potions"][str(min(t, 5))]}
            for floor, key in (("upper", "kinds_first"), ("lower", "kinds_deep")):
                ns = [x for a, b, n in (ln.split("|")[:3] for ln in F[key]) if int(a) <= t <= int(b) for y in n.split(",") for x in ([r for r in raiders if r.startswith(y[:-1])] if y.endswith("*") else [y])]
                R = random.Random(f"{floor}{t}"); out += [one(floor, [R.choice(ns) for _ in range(3)], 3, int(o["seed"]) + i, 1) for i in range(int(o["reps"]))]
            out += [one(f"{k}_x{p}", [k], p, int(o["seed"]), 4) for k in own for p in (1, 2, 3)]
    return out


def fights(o):
    boss = o["boss"] == "1"; secs = float(o["seconds"] or BAL["trial"]["boss_seconds" if boss else "seconds"]); out = []
    for h in o["heroes"].split("+"):
        assert h in HEROES, h
        for t in map(int, o["tiers"].split("+")):
            k = str(min(t, 5)); kit = {a: b for a, b in BAL["kits"].get(h, {}).get(k, {}).items() if a != "slash" or h == "Warrior"}   # (only she takes slashes: 870)
            for n in (o["kinds"].split("+") if o["kinds"] else [""]): out.append({"id": f"{h}_t{t}{'_' + n if n else ''}{'_boss' if boss else ''}", **({"kinds": [n]} if n else {}), "hero": h, "tier": t, "pack": int(o["pack"]), "boss": boss, "seconds": secs, "spawn_m": BAL["trial"]["spawn_m"],
                        "seed": int(o["seed"]), "reps": int(o["reps"]), "kit": crafts_kit(h, t)[0] if o["gear"] == "crafts" else quality_kit(h, t) if o["gear"] == "quality" else kit, "potions": BAL["potions"][k] + (crafts_kit(h, t)[1] if o["gear"] == "crafts" else [])})
    return out


def rows(path):
    fs = [path] if os.path.isfile(path) else [os.path.join(d, f) for d, _, n in os.walk(path) for f in n if f.endswith(".jsonl")]
    r = [json.loads(ln) for f in sorted(fs) for ln in open(f, encoding="utf-8") if ln.strip()]
    return [x for x in r if "id" in x and "error" not in x], [x for x in r if "error" in x], [x for x in r if "done" in x]


def by(rs):
    g = {}
    for x in rs: g.setdefault((HEROES.index(x["hero"]), x["tier"], x["id"]), []).append(x)
    return dict(sorted(g.items()))


def ms(v): m = sum(v) / len(v); return m, math.sqrt(sum((x - m) ** 2 for x in v) / max(len(v) - 1, 1))


def table(path):
    ok, bad, done = rows(path)
    print(f"{'fight':22} {'n':>4} {'won':>5} {'secs':>12} {'hp left':>8} {'dealt':>7} {'taken':>12}")
    for (_, _, i), v in by(ok).items():
        s, sd = ms([x["secs"] for x in v]); t, td = ms([x["taken"] for x in v])
        print(f"{i:22} {len(v):4} {sum(x['won'] for x in v) / len(v):5.0%} {s:6.1f} +-{sd:4.1f} {ms([x['hp_left'] for x in v])[0]:8.0%} {ms([x['dealt'] for x in v])[0]:7.0f} {t:6.0f} +-{td:4.0f}")
    g, w = sum(x["secs"] for x in ok), sum(x["wall_s"] for x in ok)
    print(f"{len(ok)} fights, {len(bad)} not fought; {g:.0f} s of fighting played in {w:.0f} s ({g / max(w, .001):.1f} x); notes: {sorted({n for x in ok for n in x.get('notes', [])})}")
    for d in done: print("  game:", json.dumps(d))
    for b in bad[:10]: print("  not fought:", json.dumps(b))
    return 0 if ok and not bad and all(d["done"] for d in done) else 1


def same(a, b):
    skip = {"wall_s"}; A, B = ({(x["id"], x["seed"]): {k: v for k, v in x.items() if k not in skip} for x in rows(p)[0]} for p in (a, b))
    both = sorted(set(A) & set(B)); alike = [k for k in both if A[k] == B[k]]
    print(f"{len(both)} fights in both, {len(alike)} alike to the last number")
    for k in [k for k in both if A[k] != B[k]][:8]: print("  ", k, {f: (A[k].get(f), B[k].get(f)) for f in A[k] if A[k].get(f) != B[k].get(f)})
    return 0 if both and len(alike) == len(both) else 1


def compare(a, b):
    """each measure's difference over the difference chance alone gives (its standard error): over 3 somewhere, the two are not the same game"""
    A, B = by(rows(a)[0]), by(rows(b)[0]); worst = 0.0; zs = []
    print(f"{'fight':22} {'n':>9} {'won':>11} {'secs':>13} {'taken':>13}   z(won) z(secs) z(taken)")
    for k in A:
        if k not in B: continue
        x, y = A[k], B[k]; z = []; cells = []
        p, q = sum(i["won"] for i in x) / len(x), sum(i["won"] for i in y) / len(y); c = (p * len(x) + q * len(y)) / (len(x) + len(y))
        se = math.sqrt(c * (1 - c) * (1 / len(x) + 1 / len(y))); z.append((q - p) / se if se > 0 else 0.0)
        for f in ("secs", "taken"):
            (m, s), (n, t) = ms([i[f] for i in x]), ms([i[f] for i in y]); se = math.sqrt(s * s / len(x) + t * t / len(y)); z.append((n - m) / se if se > 0 else 0.0); cells.append(f"{m:6.1f}/{n:6.1f}")
        zs += z; worst = max(worst, *map(abs, z))
        print(f"{k[2]:22} {len(x):4}/{len(y):4} {p:5.0%}/{q:5.0%} {cells[0]} {cells[1]}   {z[0]:6.1f} {z[1]:7.1f} {z[2]:8.1f}")
    over = sum(abs(z) > 2 for z in zs)
    print(f"{len(zs)} measures: the farthest {worst:.1f} standard errors apart; {over} over 2 (chance alone: about {0.046 * len(zs):.1f})")
    return 0 if zs else 1


def main():
    a = sys.argv[1:]
    if len(a) < 2: print(__doc__); return 2
    if a[0] == "table": return table(a[1])
    if a[0] in ("same", "compare"): return {"same": same, "compare": compare}[a[0]](a[1], a[2])
    if a[0] == "bunkers": o = options(["tiers=3+12+25", "reps=20", "map=bunkers", *a[3:]]); fs = bunkers(o)
    else: o = options(a[3 if a[0] == "jobs" else 2:]); fs = fights(o)
    if a[0] == "list": assert o["map"] != "bunkers" or "+" not in o["tiers"], "map=bunkers: one tier a list (the game is started with -RDBunkerTier34=<it>)"; json.dump({"dt": float(o["dt"]), "fights": fs}, open(a[1], "w", encoding="utf-8"), ensure_ascii=False, indent=1); print(f"{sum(f['reps'] for f in fs)} fights"); return 0
    jobs = []; lots = [[f] for f in fs]
    if a[0] == "bunkers":   # (six to a job: a list too long for a command line loses its end)
        by_t = {}
        for f in fs: by_t.setdefault((f["hero"], f["tier"]), []).append(f)
        lots = [v[i:i + 6] for v in by_t.values() for i in range(0, len(v), 6)]
    for n, lot in enumerate(lots):
        f = lot[0]
        b = base64.b64encode(json.dumps({"dt": float(o["dt"]), "fights": lot}, ensure_ascii=False, separators=(",", ":")).encode()).decode()
        jobs.append({"id": f["id"] if len(lot) == 1 else f"{f['hero']}_t{f['tier']}_{n}", "build": a[2], "exe": EXE, "timeout": int(o["timeout"]), "mem_gb": int(o["mem"]), "count": sum(x["reps"] for x in lot),
                     "args": ["claude_ue5", f"/Game/RandomDungeon/Maps/{o['map']}?Hero={f['hero']}", "-nullrhi", "-nosound", "-unattended", "-RDNoCover", "-SaveToUserDir",
                              "-abslog=@JOB@/game.log", *([f"-RDBunkerTier34={f['tier']}"] if o["map"] == "bunkers" else []), f"-RDSimB64={b}", "-RDSimOut=@JOB@/fights.jsonl"]})
    json.dump(jobs, open(a[1], "w", encoding="utf-8"), indent=1); print(f"{len(jobs)} jobs, {sum(f['reps'] for f in fs)} fights"); return 0


if __name__ == "__main__": sys.exit(main())
