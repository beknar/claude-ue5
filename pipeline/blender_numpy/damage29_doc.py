"""Writes docs/damage_types.md: the damage types and resistances of the list of 2026-12-17 (docs/improvements29_plan.md, PR 16), from the
data the game is built from. Run from the repository's root with any Python 3 (no packages): python pipeline/blender_numpy/damage29_doc.py

What it reads:
- the rules of pipeline/unreal/979_damage29.py (its tables of literal constants, read with ast: the script itself imports unreal), ported
  here function by function (weapon_type, spell_type, monster_resists, nature_of): a table here is what 979's rule gives the data, not
  what a map holds; a map's own (after 979 types and 979 resist) is read by 868 types29 and resist29;
- the C++ defaults of the formula (RDDungeonGenerator.h's Resist29*), and the formula's order checked in RDCombat.cpp, RDMonster.cpp and
  RDList29n.cpp (each check said in the document, CHECKED or NOT FOUND);
- SourceArt: random_dungeon_magic5/weapons_table.json, spells.json, monster_tiers.json, balance/list11_spells.json, tier25.json,
  martial_arts/martial_arts.json, the dungeons' monsters.json and heaven_fortress/defenders25.json, list29/monster_types29.json,
  wildfoes29.json, armour_resist29.json, potions29.json, wards29.json, rewards29.json, summoner3/armour.json, wilderness/contracts15.json,
  and list29/balance29.json when 868 balance29 has written it (its trial and 979 balance's ease).
Args: [--out <file>] (default docs/damage_types.md)"""
import ast
import json
import math
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SA = os.path.join(ROOT, "claude_ue5", "SourceArt")
RD = os.path.join(ROOT, "claude_ue5", "Source", "claude_ue5", "RD")
OUT = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else os.path.join(ROOT, "docs", "damage_types.md")


def J(*p):
    return json.load(open(os.path.join(SA, *p), encoding="utf-8"))


def J_or(*p):
    q = os.path.join(SA, *p)
    return json.load(open(q, encoding="utf-8")) if os.path.exists(q) else None


def src(*p):
    return open(os.path.join(*p), encoding="utf-8", errors="replace").read()


# ---------------------------------------------------------------- 979's rules, read from its source
S979 = src(ROOT, "pipeline", "unreal", "979_damage29.py")
WANT = {"TYPES", "SPELL_TYPES", "CURSE_TYPES", "CURSE_DEFAULT", "ELEM_TYPE", "NAME_ELEM", "NAME_BLUNT", "NAME_PIERCE", "NAME_SLASH",
        "TYPE_RULES", "ART_TYPES", "MON_NAME_RULES", "FIRE_WORDS", "ICE_WORDS", "NATURE_WORDS", "NATURE_NAMES", "SECOND", "BODY_WORDS",
        "BODY", "NATURE_WEAK", "CONTRACT_TYPES", "WORD_TYPES", "PHYS"}
C = {}
for node in ast.parse(S979).body:
    if isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name) and node.targets[0].id in WANT:
        try:
            C[node.targets[0].id] = ast.literal_eval(node.value)
        except ValueError:
            pass
missing = WANT - set(C)
assert not missing, f"979_damage29.py: these tables are no longer literals: {sorted(missing)}"
TYPES = C["TYPES"]; PHYS = C["PHYS"]; MAGIC = [t for t in TYPES if t not in PHYS]
SPELL_BY = {n: t for t, ns in C["SPELL_TYPES"].items() for n in ns}

L11 = J("balance", "list11_spells.json")
T25 = J("balance", "tier25.json")
MA = J("martial_arts", "martial_arts.json")
ELEM_WORD = {w.lower(): C["ELEM_TYPE"][e] for e, ws in L11["elements"].items() for w in ws if e in C["ELEM_TYPE"]}
CHI = {c["name"] for c in MA["chi"]} | {e["name"] for e in T25["later"].get("MartialArtist", [])}


def words(s):
    return [w for w in re.split(r"[^a-z]+", str(s).lower().replace("'s", "")) if w]


def weapon_rule(name, wtype):
    """979's weapon_type for a table weapon (no spell): its name's element, its name's kind, its table type"""
    ws = words(name)
    for w in ws:
        if w in C["NAME_ELEM"]: return C["NAME_ELEM"][w], "name (element)"
    for w in ws:
        if w in C["NAME_BLUNT"]: return "Blunt", "name"
        if w in C["NAME_PIERCE"]: return "Pierce", "name"
        if w in C["NAME_SLASH"]: return "Slash", "name"
    wt = str(wtype).lower()
    for keys, t in C["TYPE_RULES"]:
        if any(k in wt for k in keys): return t, "table type"
    return None, "no rule"


def spell_rule(name, stype, element=""):
    if stype in ("Protection", "Summon"): return None, "hurts nothing"
    if name in CHI: return "Force", "chi"
    if name in SPELL_BY: return SPELL_BY[name], "the plan"
    if stype == "Curse": return C["CURSE_TYPES"].get(name, C["CURSE_DEFAULT"]), "curse"
    for w in words(name):
        if w in ELEM_WORD: return ELEM_WORD[w], "element word"
    e = str(element).lower()
    if e in C["ELEM_TYPE"]: return C["ELEM_TYPE"][e], "element"
    return None, "no rule"


def nature_of(n):
    ws = words(n)
    nat = C["NATURE_NAMES"].get(n, "")
    if nat == "":
        nat = next((k for k, keys in C["NATURE_WORDS"].items() if any(w.startswith(x) for w in ws for x in keys)), None)
    body = next((k for k, keys in C["BODY_WORDS"].items() if any(w.startswith(x) for w in ws for x in keys)), None)
    if body is None and nat == "machine": body = "metal"
    return nat, body


def monster_resists(n, blow, shot, beam, ease=None):
    """979's monster_resists by name and types: (nature, body, [(type, share, rule, why)])"""
    ws = words(n); ents = []; tiered = set()

    def add(t, s, rule, why):
        if rule != "Fixed":
            if t in tiered: return
            tiered.add(t)
        ents.append((t, float(s), rule, why))
    for which, t in (("blow", blow), ("shot", shot), ("beam", beam)):
        if t in MAGIC: add(t, 1.0, "Tier", f"its {which} deals {t.lower()}")
    if any(w.startswith(x) for w in ws for x in C["FIRE_WORDS"]): add("Fire", 1.0, "Tier", "a fire kind by its name")
    if any(w.startswith(x) for w in ws for x in C["ICE_WORDS"]): add("Cold", 1.0, "Tier", "an ice kind by its name")
    nat, body = nature_of(n)
    for t in C["SECOND"].get(nat, []): add(t, 1.0, "HighTier", f"a {nat}: its second magic at tiers 25-30")
    for t, s, why in C["BODY"].get(body, []): add(t, s, "Fixed", why)
    for t, s, why in C["NATURE_WEAK"].get(nat, []): add(t, s, "Fixed", why)
    f = (ease or {}).get(n)
    if f is not None and f < 1.0:
        ents = [(t, round(s * f, 3), r, f"{w} (eased x{f:.2f})") if r != "Fixed" and s > 0 else (t, s, r, w) for t, s, r, w in ents]
    return nat, body, ents


# ---------------------------------------------------------------- the C++ constants and the formula's order
GH = src(RD, "RDDungeonGenerator.h")


def cdef(name, kind=float):
    m = re.search(r"\b(?:float|int32)\s+" + name + r"\s*=\s*([-\d.]+)f?;", GH)
    return kind(m.group(1)) if m else None


CAP, WEAK, HERWEAK = cdef("Resist29Cap"), cdef("Resist29WeakCap"), cdef("Resist29HerWeakCap")
TLO, THI, HIGH = cdef("Resist29TierLo"), cdef("Resist29TierHi"), cdef("Resist29HighFrom", int)
NT = int(re.search(r"RDGameTierMax\s*=\s*(\d+)", src(RD, "RDTypes.h") + src(RD, "RDDamage29.h") + GH).group(1)) \
    if re.search(r"RDGameTierMax\s*=\s*(\d+)", src(RD, "RDTypes.h") + src(RD, "RDDamage29.h") + GH) else 30
CHECKS = []


def check(what, ok):
    CHECKS.append((what, "CHECKED" if ok else "NOT FOUND"))


COMBAT = src(RD, "RDCombat.cpp"); MONSTER = src(RD, "RDMonster.cpp"); L29N = src(RD, "RDList29n.cpp")
i_flat, i_res = COMBAT.find("GetFlatShare29()"), COMBAT.find("ResistMul29(")
check("her side (RDCombat.cpp): the flat share (GetFlatShare29) is taken before the type's multiplier (ResistMul29)", 0 <= i_flat < i_res)
check("her flat share: armour + iron skin + blessing + resistance buff + guard socket + guard charm, clamped 0 to 0.95 (RDList29n.cpp)",
      re.search(r"GetArmour\(\)\s*\+\s*GetSkinBonus\(\)\s*\+\s*GetBlessArmour\(\)\s*\+\s*GetResistBuff14\(\).*0\.95f", L29N) is not None)
check("her resistance: worn armour's kind at its tier (half when worn out) + timed terms + potions drunk + wards (ResistSum29)",
      all(k in L29N for k in ("ArmourResist29(InType)", "ResistTerms29", "PotionResist29(InType", "WardResist29(InType", "HalfR = 0.5f")))
check("the multiplier: (1 - min(resist, cap)) x (1 + min(weakness, weak cap)) (RDResistMul29)",
      re.search(r"1\.f\s*-\s*FMath::Clamp\(\s*\w+,\s*0\.f,\s*\w+\s*\)\)\s*\*\s*\(1\.f\s*\+\s*FMath::Clamp", src(RD, "RDDamage29.h") + L29N) is not None)
check("a monster's tier rules: Tier lerps TierLo..TierHi by (tier - 1) / 29; HighTier the same from HighFrom; Fixed as written",
      "Lerp(Resist29TierLo, Resist29TierHi" in L29N and "InGameTier >= Resist29HighFrom" in L29N)
check("the armour's table: lerp tier 1 .. tier 30 along ((t - 1) / 29) ^ curve; an item's tier the lowest of its Tiers",
      "FMath::Pow(RDL29nTierT(InGameTier)" in L29N and "Lo = FMath::Min(Lo, Tv)" in L29N)
i_mr = MONSTER.find("ResistMul29(")
check("a monster's side (RDMonster.cpp ApplyDamageEx): the type's multiplier is taken", i_mr >= 0)


def tier_t(t):
    return min(max((min(max(t, 1), NT) - 1) / max(NT - 1, 1), 0.0), 1.0)


def share_at(s, rule, t):
    if rule == "Fixed": return s
    if rule == "HighTier" and t < HIGH: return 0.0
    return s * (TLO + (THI - TLO) * tier_t(t))


def sums_at(ents, t):
    out = {}
    for ty, s, rule, _ in ents:
        v = share_at(s, rule, t)
        p, n = out.get(ty, (0.0, 0.0))
        out[ty] = (p + v, n) if v >= 0 else (p, n - v)
    return {k: (min(p, CAP), min(n, WEAK)) for k, (p, n) in out.items() if p or n}


def fmt_sums(ents, t):
    s = sums_at(ents, t)
    parts = []
    for ty in TYPES:
        if ty not in s: continue
        p, n = s[ty]
        if p > 1e-6: parts.append(f"{ty} {p * 100:.0f}%")
        if n > 1e-6: parts.append(f"{ty} -{n * 100:.0f}%")
    return ", ".join(parts) or "-"


def esc(s):
    return str(s).replace("|", "/").replace("\n", " ")


def table(head, rows):
    out = ["| " + " | ".join(head) + " |", "|" + "|".join("---" for _ in head) + "|"]
    out += ["| " + " | ".join(esc(c) for c in r) + " |" for r in rows]
    return out


# ---------------------------------------------------------------- data
WT = J("random_dungeon_magic5", "weapons_table.json")["weapons"]
SP = J("random_dungeon_magic5", "spells.json")["spells"]
MT = {m["name"]: m for m in J("list29", "monster_types29.json")["monsters"]}
WF = J("list29", "wildfoes29.json")
AR = J("list29", "armour_resist29.json")
AS = J("summoner3", "armour.json")["sets"]
PJ = J("list29", "potions29.json"); WJ = J("list29", "wards29.json"); RJ = J("list29", "rewards29.json")
CJ = J_or("wilderness", "contracts15.json") or {"beasts": []}
BJ = J_or("list29", "balance29.json") or {}
EASE = {k: float(v["factor"]) for k, v in BJ.get("ease", {}).items()} if BJ.get("applied") else {}
BANDS = T25["monsters"]["wild_bands"]

# a kind's home and its band of the game's tiers (910's rule: the castle's tier t is 2t-1..2t, another dungeon's base + t)
HOME = {}
for m in J("random_dungeon_magic5", "monster_tiers.json")["monsters"]:
    t = int(m.get("tier", 0))
    if t >= 1: HOME[m["name"]] = ("castle", t, tuple(BANDS["castle"][min(t, 5) - 1]))
for mp, fn in (("war_engine", "monsters.json"), ("sewers", "monsters.json"), ("kethrys_spire", "monsters.json"),
               ("heaven_fortress", "monsters.json"), ("heaven_fortress", "defenders25.json")):
    j = J_or(mp, fn)
    if not j: continue
    for m in j["monsters"]:
        t = int(m.get("tier", 1)); b = BANDS[mp]
        HOME[m["name"]] = (mp, t, tuple(b) if isinstance(b, list) else (b + t, b + t))
FOES = {f["name"]: f for f in WF["kinds"]}
for n in T25["monsters"].get("never_wild", []):
    if n in HOME: HOME[n] = (HOME[n][0], HOME[n][1], None)

L = []
w = L.append
w("# Damage types and resistances")
w("")
w("The list of 2026-12-17 (`docs/improvements29_plan.md`, PR 16). Written by `pipeline/blender_numpy/damage29_doc.py` from the data and")
w("from `979_damage29.py`'s rules; run it again after changing either. A table here is what 979's rule gives the data; what a map holds")
w("after `979 types` and `979 resist` is read in play by `868 types29` and `868 resist29`.")
w("")
w(f"Twelve types: {', '.join(TYPES)}. `rd.Types29 0` makes every hit untyped, `rd.Resist29 0` takes every resistance away (the game as")
w("before PR 15), `rd.Potions29 0` and `rd.Wards29 0` the ward potions and runes.")
w("")
# ---- the formula
w("## The formula")
w("")
w("What the code does (the plan's review, 17: one formula), on her (`URDCombatComponent::ApplyDamage`, `RDCombat.cpp`):")
w("")
w("1. a rune zone's share first (as before);")
w("2. times (1 - the flat share): her armour's rating, iron skin, a blessing, a resistance elixir or meal, a guard socket stone and a")
w("   guard charm, summed and clamped to 0..0.95 (`GetFlatShare29`);")
w(f"3. times the type's multiplier `(1 - min(R, {CAP:g})) x (1 + min(V, {HERWEAK:g}))`, where R sums the worn armour's resistance by")
w("   its kind at its tier (half while it is worn out), the timed terms, the potions drunk and the wards on her (`ResistSum29`) and V")
w("   their vulnerabilities (a Volatile potion's or rune's), the vulnerability after the cap so the cap never eats it;")
w("4. then the shield's share of what is left (a block).")
w("")
w("A trap's typed hurt is her maximum hit points times its share times the same multiplier; a fall is untyped.")
w("")
w("On a monster (`ARDMonster::ApplyDamageEx`, `RDMonster.cpp`): the type's multiplier first,")
w(f"`(1 - min(R, {CAP:g})) x (1 + min(V, {WEAK:g}))` from its kind's entries at its game tier, then the curse's share, the exposed share, her")
w("mark, a contract beast's weakness (only of its words' type while types and resistances are on) and the curse's damage taken.")
w("")
w(f"A monster's entries: **Tier** `share x lerp({TLO:g}, {THI:g}, (t - 1) / {NT - 1})`, **HighTier** the same from the game's tier {HIGH}")
w("(0 before), **Fixed** its share at every tier. A type's resistances are summed and capped, its weaknesses (negative shares) summed")
w("and capped apart. A monster's game tier is its level's tier mapped through the dungeon's base (`GlobalTier`).")
w("")
w("The C++ defaults read from `RDDungeonGenerator.h`: " + ", ".join(f"`{k}` {v}" for k, v in (
    ("Resist29Cap", CAP), ("Resist29WeakCap", WEAK), ("Resist29HerWeakCap", HERWEAK), ("Resist29TierLo", TLO),
    ("Resist29TierHi", THI), ("Resist29HighFrom", HIGH))) + f"; tiers 1 to {NT}.")
w("")
L += table(["What the code is checked to do", ""], CHECKS)
w("")
# ---- weapons
w("## Weapons")
w("")
w("Each row of `weapons_table.json` (854's table and PR 17's blunt weapons) by 979's rule: an element's word in its name, then a")
w("blunt, piercing or cutting word, then the table's type (`TYPE_RULES`). The written type (`damage_type`, `979 types`) is shown when the")
w("table has it. Every quality copy (Fine to Divine, 910) keeps its weapon's type.")
w("")
rows = []
for x in WT:
    t, why = weapon_rule(x["name"], x["type"])
    rows.append([x["name"], x["type"], x.get("damage", ""), "+".join(str(v) for v in x.get("tiers", [])), x.get("damage_type") or "-",
                 t or "none", why])
L += table(["Weapon", "Table type", "Damage rating", "Tiers", "Written", "Rule", "By"], rows)
w("")
counts = {}
for r in rows: counts[r[5]] = counts.get(r[5], 0) + 1
w("By type: " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) + ".")
w("")
w("The heroes' own: a weapon fit by its name and type as above, a spell weapon by its spell; the Martial Artist's chi Force; the Rogue's")
w("arts: " + ", ".join(f"{k} {v}" for k, v in C["ART_TYPES"].items()) + ".")
w("")
# ---- spells
w("## Spells")
w("")
w("Every spell that hurts has a type (979's `spell_type`): the plan's table first, a curse by what it does (else Shadow), else an")
w("element's word in its name. Protections and summonings hurt nothing.")
w("")
rows = []
for s in SP:
    t, why = spell_rule(s["name"], s["type"])
    rows.append([s.get("n", ""), s["name"], s["type"], s.get("kind", ""), s.get("damage", "") or "-", t or "-", why])
for e in T25.get("new_spells", []):
    t, why = spell_rule(e["name"], "Offense")
    rows.append(["910", e["name"], "Offense", f"from {e['from']}", f"x{e['damage']}", t or "-", why])
for c in L11.get("curses", []):
    t, why = spell_rule(c["name"], "Curse")
    rows.append(["918", c["name"], "Curse", c.get("effect", ""), "-", t or "-", why])
ct = L11.get("cantrip", {})
if ct:
    nm = ct.get("label") or ct.get("weapon") or "Fire Bolt (cantrip)"
    rows.append(["918", nm, "Offense", "cantrip", "-", SPELL_BY.get("Fire Bolt (cantrip)", "Fire"), "the plan"])
for c in MA["chi"]:
    rows.append(["872", c["name"], "Chi", "", c.get("damage", "-"), "Force", "chi"])
L += table(["#", "Spell", "Kind", "Effect", "Damage", "Type", "By"], rows)
w("")
# ---- monsters
w("## Monsters")
w("")
w("Each kind of `monster_types29.json` with its blow, shot and beam types (PR 14), its home and band of the game's tiers (910: the")
w("castle's tier t at 2t-1 to 2t, another dungeon's base + t), and its resistances by 979's `monster_resists` (PR 15): the magic it")
w("uses (Tier), a fire or ice name (Tier), its nature's second magic (HighTier: demons Fire and Shadow, the undead Necrotic and Cold,")
w("machines Lightning and Force), its body (Fixed) and the light's weakness of the dead and demons (Fixed). Shown at the ends of its band")
w("(a kind with no band: at tiers 1, 15 and 30). A negative share is a weakness."
  + (f" Eased by `979 balance apply`: {', '.join(f'{k} x{v}' for k, v in sorted(EASE.items()))}." if EASE else ""))
w("")
rows = []
for n in sorted(MT, key=lambda k: (HOME.get(k, ("~", 99, None))[0], HOME.get(k, ("~", 99, None))[1], k)):
    m = MT[n]
    if n in FOES: continue
    home = HOME.get(n)
    nat, body, ents = monster_resists(n, m.get("blow"), m.get("shot"), m.get("beam"), EASE)
    if home and home[2]:
        lo, hi = home[2]; at = f"t{lo}: {fmt_sums(ents, lo)}" + (f"; t{hi}: {fmt_sums(ents, hi)}" if hi != lo else "")
        hs = f"{home[0]} {home[1]}"; band = f"{lo}-{hi}" if hi != lo else str(lo)
    else:
        at = f"t1: {fmt_sums(ents, 1)}; t15: {fmt_sums(ents, 15)}; t30: {fmt_sums(ents, 30)}"
        hs = f"{home[0]} {home[1]}" if home else "-"; band = "never" if home else "-"
    rules = "; ".join(f"{t} {s:+g} {r}" for t, s, r, _ in ents) or "-"
    rows.append([n, hs, band, m.get("blow") or "-", m.get("shot") or "-", m.get("beam") or "-", nat or "-", body or "-", rules, at])
L += table(["Kind", "Home", "Band", "Blow", "Shot", "Beam", "Nature", "Body", "Entries", "At its band"], rows)
w("")
nres = sum(1 for r in rows if r[8] != "-")
w(f"{len(rows)} kinds, {nres} with an entry. The contracts' beasts' weaknesses (75 % of the type their words name, 979's table first, else")
w("the keywords the C++ shares):")
w("")
rows = []
for b in CJ.get("beasts", []):
    if b["name"] in C["CONTRACT_TYPES"]: t, why = C["CONTRACT_TYPES"][b["name"]]
    else:
        # (PR #300's review: 979's WORD_TYPES are (keyword, type, forms), matched as whole words as 979's contract_type and the C++ do)
        ws = re.findall(r"[a-z]+", str(b.get("weakness", "")).lower())
        def has(form, ws=ws):
            fw = form.split(); return any(ws[i:i + len(fw)] == fw for i in range(len(ws) - len(fw) + 1))
        t, why = next(((t, f"keyword '{k}'") for k, t, forms in C["WORD_TYPES"] if any(has(f) for f in forms)), (None, "no keyword"))
    rows.append([b["name"], b.get("kind", ""), b.get("weakness", ""), t or "none", why])
L += table(["Beast", "Kind", "Its weakness", "Type", "By"], rows)
w("")
# ---- wild foes
w("## The wild foes")
w("")
w("PR 18's foes of the regions (`wildfoes29.json`): their own entries as the json writes them, at the ends of their band.")
w("")
rows = []
for f in WF["kinds"]:
    ents = [(r[0], float(r[1]), r[2], "") for r in f.get("resists", [])]
    lo, hi = f.get("band", [1, 30])
    rows.append([f.get("title", f["name"]), f["name"], f.get("group", ""), f"{lo}-{hi}", ", ".join(f.get("biomes", [])) or "-",
                 f.get("blow") or "-", f.get("shot") or "-", "; ".join(f"{t} {s:+g} {r}" for t, s, r, _ in ents) or "-",
                 f"t{lo}: {fmt_sums(ents, lo)}; t{hi}: {fmt_sums(ents, hi)}"])
L += table(["Foe", "Kind", "Group", "Band", "Biomes", "Blow", "Shot", "Entries", "At its band"], rows)
w("")
# ---- armour
w("## Armour")
w("")
w("Each armour item has a kind (`armour_resist29.json`: a set's own, a cave armour's, else by its type's words), each kind its slash,")
w("pierce and blunt share at the game's tier 1 and tier 30, between them along `((t - 1) / 29) ^ curve`. Of what the flat share leaves.")
w("")
TS = [1, 5, 10, 15, 20, 25, 30]


def arm_at(k, t):
    v = AR["kinds"][k]; a = tier_t(t) ** max(v.get("curve", 1.0), 0.05)
    return [v[x][0] + (v[x][1] - v[x][0]) * a for x in ("slash", "pierce", "blunt")]


rows = []
for k in AR["kinds"]:
    rows.append([k] + [" / ".join(f"{s * 100:.0f}" for s in arm_at(k, t)) for t in TS])
L += table(["Kind (slash / pierce / blunt %)"] + [f"Tier {t}" for t in TS], rows)
w("")
Q = T25["qualities"]
rows = []
for s in AS:
    k = AR["sets"].get(s["key"], {}).get("kind")
    if not k:
        at = str(s.get("type", "")).lower(); k = next((v for kw, v in AR["type_kinds"].items() if kw in at), "leather")
    t0 = min(s.get("tiers", [1]) or [1])
    top = t0 + 5 * len(Q)
    rows.append([s["title"], s.get("type", ""), k, t0, " / ".join(f"{x * 100:.0f}" for x in arm_at(k, t0)),
                 f"{Q[-1]} (t{min(top, NT)})" if top <= NT else "-", " / ".join(f"{x * 100:.0f}" for x in arm_at(k, min(top, NT))) if top <= NT else "-"])
for n, v in AR.get("items", {}).items():
    rows.append([n, "cave armour", v["kind"], "its band", "-", "-", "-"])
L += table(["Set", "Type", "Kind", "Tier", "At its tier %", "Last quality", "At that tier %"], rows)
w("")
# ---- potions and wards
w("## Ward potions and runes")
w("")


def pct_range(rng, t):
    a = tier_t(t)
    lo = rng["lo"][0] + (rng["lo"][1] - rng["lo"][0]) * a; hi = rng["hi"][0] + (rng["hi"][1] - rng["hi"][0]) * a
    return int(round(lo * 100)), int(round(hi * 100))


def perms(fams, rng, cap, raise_, t):
    lo, hi = pct_range(rng, t); n = hi - lo + 1; out = []
    raised = len({min(int(math.floor(v * raise_ + 0.5)), int(round(cap * 100))) for v in range(lo, hi + 1)})
    for f in fams:
        nm = f["name"]
        if nm.startswith("Twin"): out.append((nm, 12 * 11 * n * n))
        elif nm.startswith("Volatile"): out.append((nm, 12 * raised * n))
        else: out.append((nm, 12 * n))
    return lo, hi, out


w("Each potion or rune is a family and its terms: a type and a whole percent drawn from the tier's range (its low end lerped from tier 1")
w("to tier 30, its high end too); a Twin has two types, the second not the first; a Volatile its type raised x"
  f"{PJ['volatile_raise']} (capped {PJ['cap']}) and the opposite type's vulnerability drawn from the same range. A found one draws its")
w(f"type from the biome's types {PJ['finds']['biome_bias']} of the time (else any). The names carry the terms (`Twin Ward#fire+12,cold-15`).")
w("Brewed from components or cut from essences, it takes their types (two of one type: the larger plus half the smaller).")
w("")
rows = []
for t in (1, 10, 20, 30):
    lo, hi, ps = perms(PJ["families"], PJ["range"], PJ["cap"], PJ["volatile_raise"], t)
    lo2, hi2, ws_ = perms(WJ["families"], WJ["range"], WJ["cap"], WJ["volatile_raise"], t)
    rows.append([t, f"{lo}-{hi} %", "; ".join(f"{a} {b:,}" for a, b in ps), f"{lo2}-{hi2} %", "; ".join(f"{a} {b:,}" for a, b in ws_)])
L += table(["Tier", "Potion range", "Potions (permutations)", "Ward range", "Runes and glyphs (permutations)"], rows)
w("")
w("By terrain (`potions29.json`, the wards the same):")
w("")
L += table(["Type", "Biomes", "Opposite"], [[t, ", ".join(PJ["terrain"].get(t, [])) or ("anywhere" if t in PJ["anywhere"] else "-"),
                                            PJ["opposite"].get(t, "-")] for t in TYPES])
w("")
L += table(["Component", "Type"], [[c["name"], c.get("type", "volatile")] for c in PJ["components"] + PJ.get("volatile", [])])
w("")
L += table(["Essence", "Type"], [[c["name"], c.get("type", "-")] for c in WJ["essences"]])
w("")
pf, wf = PJ["finds"], WJ["finds"]
p_none = (1 - pf["box_chance"]) * (1 - pf["recipe_chance"]) * (1 - wf["box_chance"]) * (1 - wf["recipe_chance"])
w(f"A wild chest: a potion find {pf['box_chance']:.0%} (a potion {pf['box_potion']:.0%} of those, else a component) and a potion recipe "
  f"{pf['recipe_chance']:.0%}; a ward find {wf['box_chance']:.0%} (a finished ward {wf['box_ward']:.0%} of those, a glyph "
  f"{wf['spell_share']:.0%} of the wards; else a blank {wf['blank_share']:.0%}, else an essence) and a ward recipe {wf['recipe_chance']:.0%}, "
  f"each on its own stream: **{1 - p_none:.0%} of wild chests give at least one of them**. A herb spot a component "
  f"{pf['herb_chance']:.0%}, a resource spot an essence {wf['herb_chance']:.0%}.")
w("")
# ---- rewards
w("## The wilds' rewards")
w("")
w(f"PR 25's sources (`rewards29.json`): a source's share times x{RJ['terrain_mul']} in a biome with a ward type, times x{RJ['tier_mul'][0]}")
w(f"at tier 1 to x{RJ['tier_mul'][1]} at tier 30 (lerped), capped at 1. Its worth: its count times its mix's worths "
  f"({', '.join(f'{k} {v}' for k, v in RJ['worth'].items())}).")
w("")
rows = []
for s in RJ["sources"]:
    mix = s.get("mix", {}); wk = {"potions": "potion", "wards": "ward", "recipes": "recipe"}
    worth = s.get("count", 1) * sum(v * RJ["worth"].get(wk.get(k, k), 0) for k, v in mix.items())
    def sh(t, ter):
        return min(1.0, s["share"] * (RJ["terrain_mul"] if ter else 1.0) * (RJ["tier_mul"][0] + (RJ["tier_mul"][1] - RJ["tier_mul"][0]) * tier_t(t)))
    rows.append([s["source"], s.get("what", ""), f"{s['share']:.2f}", s.get("replaces") or "-", s.get("count", 1),
                 ", ".join(f"{k} {v:g}" for k, v in mix.items()), f"{worth:.1f}",
                 f"{sh(1, False):.2f} / {sh(30, False):.2f}", f"{sh(1, True):.2f} / {sh(30, True):.2f}",
                 f"{sh(30, True) * worth:.1f}"])
L += table(["Source", "What", "Share", "Replaces", "Count", "Mix", "Worth", "Share t1 / t30", "In terrain t1 / t30", "Expected worth t30 terrain"], rows)
w("")
# ---- the balance check
w("## The balance check")
w("")
tr = BJ.get("trial")
if not tr:
    w("NOT MEASURED: `868 balance29` has not written `SourceArt/list29/balance29.json` yet. It fights each hero against a pack of each")
    w("sampled game tier's kinds (1, 5, 10, 15, 20, 25, 30) with list 29's damage switches off and on; a tier whose fights grow more")
    w("than 25 % longer is named, and `979 balance` eases its kinds' resistances.")
else:
    w(f"`868 balance29` ({tr.get('tag')}, {tr.get('minutes')} min, heroes {', '.join(tr.get('heroes', []))}, {tr.get('reps')} fight(s) each way): a")
    w(f"tier's ratio is its fights' summed length with {', '.join(tr.get('switches', []))} on over off; over x{tr.get('limit')} it is named.")
    w("")
    rows = []
    for t, v in sorted(tr["by_tier"].items(), key=lambda x: int(x[0])):
        rows.append([t, v.get("ratio") if v.get("ratio") is not None else "NOT MEASURED", v.get("taken_ratio") if v.get("taken_ratio") is not None else "-",
                     f"{v.get('wins_off')}/{v.get('wins_on')}", ", ".join(f"{h} {r}" for h, r in v.get("heroes", {}).items()),
                     v.get("resisted_hits", 0), "named" if v.get("named") else "-"])
    L += table(["Tier", "Length on / off", "Damage taken on / off", "Wins off / on", "By hero", "Hits resisted", ""], rows)
    w("")
    w(("Eased (`979 balance apply`): " + ", ".join(f"{k} x{v}" for k, v in sorted(EASE.items()))) if EASE
      else ("Named, not yet eased: " + ", ".join(str(t) for t in tr.get("named", [])) if tr.get("named") else "No tier named."))
w("")
open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
print(f"wrote {OUT}: {len(L)} lines; checks {sum(1 for _, s in CHECKS if s == 'CHECKED')}/{len(CHECKS)}")
for what, s in CHECKS:
    if s != "CHECKED": print("NOT FOUND:", what)
