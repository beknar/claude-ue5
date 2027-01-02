"""docs/recipe_sources.md: every recipe of the game, each thing it asks for, where that is found, and which heroes can make and use what comes out.

    python pipeline/headless/recipes_doc.py <results folder of a mode=craft list> [out.md]

Read: the crafting checks' lines (`recipe`: what each hero makes and can use; `parts` and `source`: the recipes and what the castle's chests, kills and anvil and the towns' stores and
stands give, asked of the game's own rules), and for what no dungeon gives the tables the wilds, the farms, the ports and the caves are made from (SourceArt). A thing no source is found
for is listed at the end: it is either made by nothing or given by code this script does not know."""
import collections
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(ROOT, "claude_ue5", "SourceArt")
HEROES = ["Warrior", "Mage", "Warlock", "Rogue", "MartialArtist", "Summoner"]
SHORT = {"Warrior": "Wa", "Mage": "Ma", "Warlock": "Wl", "Rogue": "Ro", "MartialArtist": "MA", "Summoner": "Su"}
LOOT = re.compile(r"(?:^|[;=\"|])([A-Z][^|;=\"@]*?)\|\d+\|\d+\|[\d.]+")
WILD = {"wilderness/sites12.json": "structures", "wilderness/ruins12.json": "ruins", "wilderness/poi.json": "small places", "wilderness/scenery13.json": "scenery",
        "wilderness/events11.json": "encounters", "wilderness/stories15.json": "stories", "wilderness/folk14.json": "people", "list29/place_loot29.json": "structures and ruins",
        "list32/places32.json": "steppes and wasteland", "list32/regions32.json": "steppes and wasteland", "list33/forts33_places.json": "forts and camps"}
FARM = {"wilderness/farm_animals14.json": "animals", "wilderness/farm_designs.json": "containers"}


def load(rel):
    with open(os.path.join(ART, rel), encoding="utf-8") as f:
        return json.load(f)


def strings(x):
    if isinstance(x, str):
        yield x
    elif isinstance(x, dict):
        for v in x.values():
            yield from strings(v)
    elif isinstance(x, list):
        for v in x:
            yield from strings(v)


def tables():
    """what the wilds, the farms, the ports and the caves give, by thing: {name: {place: set of words}}"""
    out = collections.defaultdict(lambda: collections.defaultdict(set))
    for place, files in (("wilds", WILD), ("farms", FARM)):
        for rel, word in files.items():
            if not os.path.exists(os.path.join(ART, rel)):
                continue
            for s in strings(load(rel)):
                for n in LOOT.findall(s):
                    out[n.strip()][place].add(word)
    for h in load("wilderness/climate15.json")["herbs"]:
        out[h["item"]]["wilds"].add("herb spots: " + ", ".join(h["biomes"][:3]))
    p = load("list29/potions29.json")
    for c in p["components"]:
        t = c["type"]
        where = "anywhere" if t in p["anywhere"] else ", ".join(p["terrain"].get(t, [])[:3])
        out[c["name"]]["wilds"].add("chests and herb spots: " + where)
    for c in p["volatile"]:
        out[c["name"]]["wilds"].add("chests and herb spots: " + ", ".join(c["biomes"][:3]))
    w = load("list29/wards29.json")
    out[w["blank"]["name"]]["wilds"].add("chests and herb spots")
    for c in w["essences"]:
        t = c["type"]
        where = "anywhere" if t in p["anywhere"] else ", ".join(p["terrain"].get(t, [])[:3])
        out[c["name"]]["wilds"].add("chests and herb spots: " + where)
    # ---- the towns' own
    sea = load("list21/sea21.json")
    for n in sea["stall"]["sells"]:
        out[n]["towns"].add(sea["stall"]["town"] + "'s fishmonger")
    for s in load("list31/port_goods31.json")["stands"]:
        for n in s["sells"]:
            out[n if isinstance(n, str) else n[0]]["towns"].add(s["town"] + "'s stands")
    # ---- Heaven's stores sell the modern twins; what the steppes' herds and the wasteland's foes leave ("<thing>|<share>")
    def goods(x):
        for v in x.values() if isinstance(x, dict) else x if isinstance(x, list) else ():
            if isinstance(v, dict) and "like" in v and "name" in v:
                yield v["name"]
            else:
                yield from goods(v)
    for n in goods(load("heaven/goods22.json")):
        out[n]["towns"].add("Heaven's stores")

    def kills(x):
        if isinstance(x, dict):
            yield from x.get("loot", []) if isinstance(x.get("loot"), list) else ()
        for v in x.values() if isinstance(x, dict) else x if isinstance(x, list) else ():
            yield from kills(v)
    for rel, word in (("list32/dinos_game.json", "dinosaurs"), ("list32/waste_game.json", "wasteland mutants"), ("list32/raiders_game.json", "raiders"), ("list32/junkcars32_game.json", "junk vehicles")):
        for t in kills(load(rel)):
            if isinstance(t, str):
                out[t.split("|")[0].strip()]["wilds"].add(word)
    # ---- the caves' own (a recipe's result is made, not found)
    cave = load("caves/treasure16.json")
    region = collections.defaultdict(list)
    for r in cave["phase10"]["regions"]:
        for n in r["items"]:
            region[n].append(r["name"])
    for k, names in cave["phase15"]["region_items"].items():
        for n in names:
            region[n].append(k)
    nodes = {n["item"] for n in cave["phase10"]["nodes"]}
    for ph in cave.values():
        for it in ph.get("items", []) if isinstance(ph, dict) else []:
            if not it.get("recipe") or it.get("weight", 0) > 0:
                word = "veins and growths" if it["name"] in nodes else "containers"
                if it["name"] in region:
                    word += " (" + ", ".join(region[it["name"]]) + ")"
                if it.get("weight", 0) > 0 or it["name"] in nodes or it["name"] in region or it["name"] in cave["phase17"]["besides"] or it["name"] in cave["phase13"]["drowned_pieces"]:
                    out[it["name"]]["caves"].add(word)
    # ---- the bunkers' own and what lies there of the wasteland's
    b = load("list34/bunker_loot34.json")
    for it in b["things"]:
        if it.get("weight", 0) > 0:
            out[it["name"]]["bunkers"].add("containers")
    for n in b["stock"]:
        out[n]["bunkers"].add("containers")
    # ---- the materials of the Martial Artist's wraps, one a tier, found by her alone (ARDDungeonGenerator::AddWraps35)
    for i, m in enumerate(load("list35/wraps35.json")["materials"]):
        hers = f"the Martial Artist alone: containers of tier {i + 1}"
        for place in ("dungeons", "caves", "bunkers"):
            out[m["name"]][place].add(hers)
        out[m["name"]]["wilds"].add(f"the Martial Artist alone: chests of tier {i + 1}")
        out[m["name"]]["towns"].add("the Martial Artist alone: store")
    return out


def read(folder):
    use, parts, src = collections.defaultdict(dict), {}, {}
    for f in glob.glob(os.path.join(folder, "**", "run.jsonl"), recursive=True):
        hero = next((h for h in HEROES if f"_{h}_" in f), None)
        for line in open(f, encoding="utf-8", errors="replace"):
            if not line.startswith('{"ev":"'):
                continue
            ev = line[7:line.index('"', 7)]
            if ev not in ("recipe", "parts", "source"):
                continue
            d = json.loads(line)
            if ev == "recipe" and d.get("pass") == "granted":
                use[d["item"]][hero] = d
            elif ev == "parts":
                parts[d["item"]] = d
            elif ev == "source":
                src[d["item"]] = d
    return use, parts, src


def where(name, src, tab):
    """{dungeons, towns, caves, wilds, farms, made: words} of one thing"""
    out, s = {}, src.get(name, {})
    d = []
    if s.get("chest_tiers"):
        t = [int(x) for x in s["chest_tiers"]]
        d.append("chests" + ("" if len(t) == 5 else f" of tier {t[0]}" if len(t) == 1 else f" of tiers {t[0]} to {t[-1]}"))
    if s.get("kills"):
        d.append("kills")
    if s.get("essence"):
        d.append(f"kills from tier {s['essence']}")
    if s.get("any_kill"):
        d.append("any kill")
    if s.get("broken_down"):
        d.append("gear broken down")
    d += sorted(tab[name]["dungeons"])
    if d:
        out["dungeons"] = ", ".join(d)
    t = (["store"] if s.get("store") else []) + (["stands"] if s.get("stands") else []) + sorted(tab[name]["towns"])
    if t:
        out["towns"] = ", ".join(t)
    for p in ("caves", "bunkers", "wilds", "farms"):
        if tab[name][p]:
            out[p] = "; ".join(sorted(tab[name][p]))
    if s.get("made"):
        out["made"] = "a recipe of its own"
    return out


def main():
    folder = sys.argv[1]
    to = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "docs", "recipe_sources.md")
    use, parts, src = read(folder)
    if not parts:
        sys.exit("no `parts` lines in that folder: the build is older than they are")
    tab = tables()
    things = sorted({n for p in parts.values() for q in p["parts"] for n in q["any_of"]})
    w = {n: where(n, src, tab) for n in things}
    cols = ["dungeons", "towns", "caves", "bunkers", "wilds", "farms", "made"]
    out = ["# Recipes and where their parts are found", "",
           "Written by `pipeline/headless/recipes_doc.py` from the crafting checks of the game itself (`mode=craft`, all six heroes) and the tables the wilds, the farms and the caves are "
           "made from; not by hand.", "",
           f"{len(parts)} recipes, {len(things)} things they ask for. *Dungeons* are the castle's five tiers; its chests' draw is every dungeon's of the same tiers.", ""]
    # ---- can a hero of the dungeon alone make it?
    count = collections.Counter()
    for p in parts.values():
        need = [[set(w[n]) - {"made"} for n in q["any_of"]] for q in p["parts"]]
        made = [any("made" in w[n] for n in q["any_of"]) for q in p["parts"]]
        for name, ok in (("dungeons alone", {"dungeons"}), ("dungeons and towns", {"dungeons", "towns"}), ("dungeons, towns, caves and bunkers", {"dungeons", "towns", "caves", "bunkers"}),
                         ("everything", set(cols))):
            if all(m or any(s & ok for s in q) for q, m in zip(need, made)):
                count[name] += 1
    out += ["| With what is found in | Recipes whose parts can all be had |", "|---|---|"] + [f"| {k} | {v} of {len(parts)} |" for k, v in count.items()] + ["",
            "(A part that is itself made counts as had.)", ""]
    out += ["## The things", "", "| Thing | Dungeons | Towns | Caves | Bunkers | Wilds | Farms | Made |", "|---|---|---|---|---|---|---|---|"]
    out += [f"| {n} | " + " | ".join(w[n].get(c, "") for c in cols) + " |" for n in things]
    out += ["", "## The recipes", "", "Heroes: " + ", ".join(f"{SHORT[h]} {h if h != 'MartialArtist' else 'Martial Artist'}" for h in HEROES)
            + ". Only those who can make it **and** use it are named. A part's *or* takes any of the things named.", ""]
    by = collections.defaultdict(list)
    for item, p in parts.items():
        any_use = next(iter(use[item].values()), {})
        by[any_use.get("station", "Anvil")].append((p.get("of_tier", 0), item, p))
    for st in sorted(by):
        out += [f"### {st}", "", "| Made | Tier | Parts | Heroes |", "|---|---|---|---|"]
        for tier, item, p in sorted(by[st], key=lambda z: (z[0], z[1])):
            ps = []
            for q in p["parts"]:
                a = q["any_of"]
                ps.append(f"{int(q['n'])} " + (" or ".join(a) if len(a) <= 4 else f"{q['label']} (any of {len(a)})"))
            ps = ", ".join(ps)
            hs = [SHORT[h] for h in HEROES if use[item].get(h, {}).get("usable")]
            out.append(f"| {item}{' (its recipe must be found)' if p.get('recipe_found') else ''} | {tier or 'any'} | {ps} | {'all' if len(hs) == 6 else ', '.join(hs) or 'nobody in the castle'} |")
        out.append("")
    none = [n for n in things if not w[n]]
    out += ["## No source found", "", (", ".join(none) + ".") if none else "None: every thing a recipe asks for has a source.", ""]
    with open(to, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print("written", to, "recipes", len(parts), "things", len(things), "without a source", none, dict(count))


if __name__ == "__main__":
    main()
