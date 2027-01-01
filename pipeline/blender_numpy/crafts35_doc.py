"""Write docs/crafts35.md (the list of 2026-12-31, PRs 2 to 6) from SourceArt/list35's data.

    python pipeline/blender_numpy/crafts35_doc.py

Reads poisons35.json, traps35.json, forge35.json, forge35_works.json (written by `989 forge`; without it the works are not listed), wraps35.json and
spells35.json. The numbers that stand in C++ (RD/RDList35a.cpp to RDList35c.cpp) are
repeated below under "the code's own": change both. Run it again after changing one of them. No dependencies beyond the standard library.
"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
L35 = os.path.join(ROOT, "claude_ue5", "SourceArt", "list35")
# ---- the code's own (RDList35a.cpp, RDList35b.cpp, RDList35c.cpp)
HASTE, EVADE, ENERGY, POISON, DAGGER, EVADE_MOST, RANK_MOST = 1.5, 1, 5, 3, 0.5, 35, 16
MAT_SHARE, SET_SHARE, GROUP_MOST = 16, 1.2, 8
ARM_S, LIFE_S, MOST_TRAPS, COAT_BLOWS = 0.8, 240, 4, 3
QUALITY_ARMOUR, QUALITY_WEAR, QUALITY_ARMOUR_MOST = 4, 25, 85          # (tier25.json's: points of armour, % of wear, the cap)


def read(name, other=None):
    p = os.path.join(L35, name)
    return json.load(open(p, encoding="utf-8")) if os.path.exists(p) else other


def num(v): return f"{v:g}" if abs(v) < 100 else f"{v:.0f}"
def pct(v): return num(round(v * 100, 1)) + " %"
def at(F, key, g, other=0):
    v = F.get(key, other)
    return v[g - F["grades"][0]] if isinstance(v, list) else v


def row(F, key, fmt, scale=1.0):
    """a number by grade: '10 / 11 / 12'; one number when every grade has the same"""
    L = [fmt(at(F, key, g) * scale) for g in range(F["grades"][0], F["grades"][1] + 1)]
    L = L[:1] if len(set(L)) == 1 else L
    unit = " %" if all(x.endswith(" %") for x in L) else ""
    return " / ".join(x[:-2] if unit else x for x in L) + unit


def parts(J, F):
    out = []
    for label, any_of, n in F["parts"]:
        t = "the grade's essence" if any_of == "@essence" else "the grade's metal" if any_of == "@metal" else " or ".join(any_of)
        out.append(f"{n} {t}")
    return ", ".join(out)


def grades(J, F): a, b = F["grades"]; return J["roman"][a - 1] if a == b else f"{J['roman'][a - 1]} to {J['roman'][b - 1]}"


def venom(F):
    w = []
    if F.get("now"): w.append(f"{row(F, 'now', pct)} of the blow more, at once")
    if F.get("over"): w.append(f"each second {row(F, 'over', pct)} of her weapon's damage a second, for {row(F, 'seconds', num)} s, up to {F.get('stack', 1)} doses")
    if F.get("slow"): w.append(f"its step and blows {row(F, 'slow', pct)} slower" + (f" for {row(F, 'seconds', num)} s" if not F.get("over") else ""))
    if F.get("weaken"): w.append(f"its blows {row(F, 'weaken', pct)} weaker" + (f" for {row(F, 'seconds', num)} s" if not F.get("over") else ""))
    if F.get("expose"): w.append(f"it takes {row(F, 'expose', pct)} more from everyone")
    if F.get("confuse"): w.append(f"confused for {row(F, 'confuse', num)} s")
    if F.get("sleep"): w.append(f"asleep for {row(F, 'sleep', num)} s or until struck; the blow that wakes it lands {row(F, 'wake', num)} times as hard")
    if F.get("paralyse"): w.append(f"paralysed for {row(F, 'paralyse', num)} s")
    return "; ".join(w)


def trap(F):
    w = []
    if F.get("hold"): w.append(f"holds {'everyone on it' if F.get('hold_all') else 'the one that steps in it'} for {row(F, 'hold', num)} s")
    if F.get("now"): w.append(f"{row(F, 'now', num)} s of her damage to everyone on it" + (f", {row(F, 'delay', num)} s later" if F.get("delay") else ""))
    if F.get("stun"): w.append(f"stunned for {row(F, 'stun', num)} s")
    if F.get("burn"): w.append(f"burning at {row(F, 'burn', num)} times her damage a second, the ground for {row(F, 'ground', num)} s")
    if F.get("mist"): w.append(f"a cloud for {row(F, 'mist', num)} s of her coat's poison; without a coat its own ({venom(dict(F['own'], grades=F['grades']))})")
    if F.get("push"): w.append(f"throws them {row(F, 'push', num, 0.01)} m the way she faced; a wall on the way: {row(F, 'wall', num)} s of her damage more and stunned for {row(F, 'wall_stun', num)} s")
    if F.get("displace"): w.append(f"sets everyone on it down in another room (out of doors 25 to 40 m off); they have lost her for {row(F, 'lost', num)} s")
    return "; ".join(w)


P, T, F_, W, S = (read(n) for n in ("poisons35.json", "traps35.json", "forge35.json", "wraps35.json", "spells35.json"))
WORKS = read("forge35_works.json", {})
WORKS = WORKS.get("works", []) if isinstance(WORKS, dict) else WORKS
L = []
add = L.append
count = lambda J: sum(f["grades"][1] - f["grades"][0] + 1 for f in J["families"])

add(f"""# Poisons, traps, the forge, the wraps, later spells and the Dexterity Rings

[README](../README.md) · [The tiers](tiers.md) · [Mistward Castle](levels/mistward_castle.md) · [Lessons from the combat simulations](combat_simulation_lessons.md) · [The plan](improvements35_plan.md)

The user's list of 2026-12-31 ([improvements35.txt](improvements35.txt)), its second to sixth pieces. This page is written by `pipeline/blender_numpy/crafts35_doc.py` from `claude_ue5/SourceArt/list35/`: change the data, not the page.

- **Where:** on every map of the game and on `martial_arts`, by stage `989`.
- **Nothing that was there moves:** every new thing weighs 0 in the old draws of containers, stores and armories.
- **Strength follows the weapon:** a poison's and a trap's numbers are shares of her own weapon's damage, so they grow with her weapons past tier 5 too.

## The Rogue's poisons

{count(P)} vials in {len(P['families'])} families, a vial a grade. Grades I to V are made in tiers 1 to 5. Only the Rogue brews and uses them.

- **Made** at the alchemist's table, {P['makes']} vials a making.
- **Used** from the inventory or the quick bar. A vial coats the weapon in her hand: so many of its blows or bolts that land carry the poison. It takes a blade or a bolt, no gun and no bare hands.
- **One blow through several foes** takes one of the coat's blows and poisons them all.
- **The coat** stays on its weapon through a save and the way between levels, and is gone with a broken weapon. The badge by her panel names it with the blows left; a new vial takes the old one's place.
- **On the foe** its name line says POISONED, PARALYSED, ASLEEP or CONFUSED.
- **Confused:** it goes for the nearest of its own, or wanders. What it kills so is her kill.
- **Holds** (confusion, sleep, paralysis, a trap's hold or stun): a boss is held for a third of the time, and each hold within 20 s of the one before lasts half as long. One under 0.35 s does not take.
- **Machines** neither sleep nor are confused.
- **Autoplay** coats her weapon when a foe is within 12 m: of each family the highest grade she has, the family used least so far first; against a boss those that hurt or weaken.

| Poison | Grades | Blows | What it does, by grade | Parts |
|---|---|---|---|---|""")
for f in P["families"]: add(f"| {f['name']} | {grades(P, f)} | {row(f, 'hits', num)} | {venom(f)} | {parts(P, f)} |")
add(f"""
The essences by grade: {', '.join(P['essence'])}.

## The Rogue's traps

{count(T)} traps in {len(T['families'])} families. Only the Rogue makes and lays them.

- **Made** at the anvil, {T['makes']} a making.
- **Laid** from the inventory or the quick bar, 1.3 m before her feet (at her feet with something in the way), not in the middle of a blow, a roll or a ride.
- **Set** after {ARM_S:g} s and sprung by the first foe on it. Up to {MOST_TRAPS} wait at a time; one not sprung is gone after {LIFE_S // 60} minutes.
- **Her damage** in the table is that of her best weapon, as she laid the trap.
- **A coated weapon** in her hand puts {COAT_BLOWS} of the coat's blows into the trap: everyone it catches is poisoned with it.
- **Bosses** are not moved by a Displacer and are thrown a third as far. In an arena or a guarded room a displaced foe stays in that room.
- **Autoplay** lays one when three foes or more, or a boss, come at her from 1.2 to 10 m and no trap of hers waits within 5 m.

| Trap | Grades | Reach (m) | What it does, by grade | Parts |
|---|---|---|---|---|""")
for f in T["families"]: add(f"| {f['name']} | {grades(T, f)} | {row(f, 'radius', num, 0.01)} | {trap(f)} | {parts(T, f)} |")
add(f"""
The metals by grade: {'; '.join(f"{T['roman'][i]} {' or '.join(m)}" for i, m in enumerate(T['metal']))}.

## The Warrior's forge

Works of her own ("Forged ...") for tiers 2 to 5. They are made at the forge, and none needs to have been found first. Tier 1's are the things she could already make there.

- **Each is made after a found thing** she can wield or wear: blows x {F_['better']['damage']:g}, {F_['better']['armour'] * 100:.0f} points more off a blow (at most {F_['better']['armour_most'] * 100:.0f} %), and it lasts {F_['better']['durability']:g} times as long.
- **Master-Forged:** tier 5 has one found weapon of hers, so the best of each other kind of tier 4 weapon is forged again there, at tier 5's strength.
- **Never found or sold.** No other hero makes them.
- **Broken down** at the anvil a work gives back half of what it took, and not its essence.
- **Parts:** what breaking its like down gives at tier 1, times {' / '.join(num(x) for x in F_['cost'])} for tiers 1 to 5, and the tier's essence ({', '.join(f'{n} {e}' for n, e in zip(F_['essence_count'][1:], F_['essence'][1:]))}).
- **From tier 6 on** the best works of each tier come again in the tier's quality (Fine, Masterwork, Exalted, Celestial, Divine): up to {F_['deep_most']['weapon']} weapons, {F_['deep_most']['shield']} shield and {F_['deep_most']['armour']} armour a tier.
- **The forge's list** leaves out the works more than four tiers under the tier she has reached.
""")
if WORKS:
    add("| Tier | Weapons | Shields | Armour |\n|---|---|---|---|")
    for t in range(2, 6):
        c = {k: ", ".join(f"{w['name']} ({num(w['damage_or_armour']) if k == 'weapon' else pct(w['damage_or_armour'])})" for w in WORKS if w["tier"] == t and str(w["kind"]).lower() == k) or "none" for k in ("weapon", "shield", "armour")}
        add(f"| {t} | {c['weapon']} | {c['shield']} | {c['armour']} |")
    add("\nIn brackets a weapon's damage, and what a shield or armour takes off a blow.\n")
else:
    add("The works by name are not listed here: `989 forge` has not written `forge35_works.json` yet.\n")
add(f"""## The Martial Artist's own armour

Five sets, one a tier, that only she can wear. They slow her by nothing. Each also makes some blows miss her and brings her chi back sooner.

| Tier | Set | Off each blow | Blows that miss | Chi back sooner | Lasts (blows) | Made of |
|---|---|---|---|---|---|---|""")
for i, s in enumerate(W["sets"]):
    made = ", ".join([f"{W['count'][i]} {W['materials'][i]['name']}", f"1 {W['essence'][i]}"] + [f"{n} {' or '.join(a)}" for _, a, n in s["with"]])
    add(f"| {i + 1} | {s['name']} | {pct(s['armour'])} | {pct(s['evade'])} | {pct(s['chi'])} | {s['durability']} | {made} |")
add(f"""
- **Made** at the anvil.
- **The materials** ({', '.join(m['name'] for m in W['materials'])}, one a tier) are found by her alone: {MAT_SHARE} % of the containers of the dungeons, caves and bunkers and of the wilds' chests hold one of the place's tier besides their own things. Her towns' stores sell them, at a high price.
- **A whole set** lies in {SET_SHARE:g} % of them.
- **From tier 6 on** the same five come again in the tiers' qualities. Each quality takes {QUALITY_ARMOUR} points more off a blow (at most {QUALITY_ARMOUR_MOST} %), lasts {QUALITY_WEAR} % longer, makes {W['evade_step'] * 100:.0f} point more of the blows miss and brings chi back {W['chi_step'] * 100:.0f} points sooner; it costs one more of the material and of the essence. The materials are the same five.
- **The fit:** the sets are on meshes already fitted to her (the light sets {', '.join(s['like'] for s in W['sets'])}) in cloths of their own.

## The later spells against groups

A spell with a group strength deals more for every further foe it reaches, up to {GROUP_MOST}. Against one foe nothing changes.

- **A burst, a cloud, a ring:** everyone it reaches is hurt by the number reached.
- **One after the other** (a spell that pierces or leaps): each is hurt by its place in the row, twice the share a place, so the sum over the row is the same.
- **A piercing bolt** with a burst of its own also gives half its damage to those close round the first foe it goes through.
- **A bolt that struck one foe alone** ({'; '.join(f'{n} {num(r / 100)} m' for n, r in S['near'].items())}) also gives half its damage to those within that distance of the first foe it strikes.
- **A leaping spell** leaps further: {'; '.join(f'{n} {k} times more' for n, k in S['leaps'].items())}.
- **Life Drain** instead draws its share of the drain from each other foe close to the one it drains.
- **Shadow Lash**'s whip reaches about three of eight foes round her, so its share is the greatest of all (three foes: x 2.2 each); more than three count as three.

| Spell | More for each further foe | Each of eight is hurt, on average |
|---|---|---|""")
for n, g in S["group"].items():
    if "drain" in n.lower(): add(f"| {n} | {pct(g)} of the drain from each other foe | (see above) |"); continue
    c = 1 + S["set"][n]["count"] + S["leaps"].get(n, 0) if "count" in S["set"].get(n, {}) else GROUP_MOST
    if n == "Shadow Lash": add(f"| {n} | {pct(g)}, for three foes at most | x {1 + g * 2:.2f} |"); continue
    add(f"| {n} | {pct(g)} | x {1 + g * (min(c, GROUP_MOST) - 1):.2f}" + (f" (it reaches {c})" if c < GROUP_MOST else "") + " |")
add(f"""
## The Dexterity Rings

Beside the damage with ranged weapons that each ring had, by its rank. A ring in a quality counts for more, up to rank {RANK_MOST}.

| Rank | Blows and shots faster | Blows on her that miss | The Rogue: energy back sooner | The Rogue: poisons and traps stronger | The Rogue: damage with daggers |
|---|---|---|---|---|---|""")
for r in range(1, 11): add(f"| {r} | {num(r * HASTE)} % | {r * EVADE} % | {r * ENERGY} % | {r * POISON} % | +{num(r * 10 * DAGGER)} % |")
add(f"""
- A ring and the wraps together make at most {EVADE_MOST} % of the blows miss.
- The Martial Artist's fists and knives already had the whole of a ring's damage.

## Switches, stage and tests

| Piece | Switch (0: as before) | Stage | Code | Test |
|---|---|---|---|---|
| Poisons | `rd.Poisons35` | `989 poisons` | `RD/RDList35a.cpp` | `868 poison35` |
| Traps | `rd.Traps35` | `989 traps` | `RD/RDList35b.cpp`, `RDTrap35.h` | `868 traps35` |
| The forge | `rd.Forge35` | `989 forge` | `RD/RDList35c.cpp` | `868 forge35` |
| The wraps | `rd.Wraps35` | `989 wraps` | `RD/RDList35c.cpp` | `868 wraps35` |
| Group strength | `rd.Group35` | `989 spells` | `RD/RDList35c.cpp`, `RDSpells.cpp` | `868 group35` |
| Dexterity Rings | `rd.DexRings35` | none | `RD/RDList35c.cpp` | `868 dexring35` |

- **Order:** run `989` last, after `910`, `905`, `918`, `979`, `935`, `945` and `988`: those write the items, recipes or spells anew, and `910` would copy the forge's works.
- **The pictures:** `989 icons icons=<dir>` from `art35.json`.
- **What the tests read:** the foe's health, place, state and blows, and her own damage, health and bag, against the numbers above, each with its switch on and off. How these pieces change whole fights and dungeons is measured apart, by the headless runs ([dungeon_runs.md](dungeon_runs.md)).""")
open(os.path.join(ROOT, "docs", "crafts35.md"), "w", encoding="utf-8", newline="\n").write("\n".join(L).rstrip() + "\n")
print("docs/crafts35.md", len(L), "blocks;", "works listed" if WORKS else "no works file")
