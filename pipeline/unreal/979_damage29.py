"""damage29: the user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 14: damage types
(C++ RD/RDDamage29.h, RD/RDList29m.cpp). The data's part of the frame PRs 15, 16, 22 and 23 build on:
- `spells`: on every map of the game, the Mage's and the Warlock's two new spells and their tomes:
  - Gale (wind), copied as text from Frost Shard's;
  - Mind Spike (psychic), copied from Bone Spear's.
  Each takes its name, number (501, 502), damage type, colours and line. It is kept to the two heroes (OnlyHeroes) and has a place of
  its own (Slot): 910 keeps a hero's own spell where it is. Its tome is copied from its source's, in the game's tier of its place. An
  earlier run's are replaced where they stand (a weapon points at its spell by place, FRDWeaponDef::SpellIndex: taken out and
  appended again after a stage that appended spells, every later spell's weapons would point at another; PR #287's review), and
  appended only when absent.
- `types`: on every map of the game and the hero menu's, every weapon's, spell's, Rogue art's and monster kind's damage type, by
  the plan's rules:
  - weapons: her heroes' (weapons, locked, later), the level's (her runtime list) and every item's weapon fits:
    - a spell weapon takes its spell's type;
    - then a word of its name: an element (incendiary fire, storm lightning, shadow...), a blunt one (club, mace, hammer, staff,
      fist), a piercing one (pick, rapier, dagger, knife, spear, bow, bolt) or a slashing one (sword, axe, sabre...);
    - then its type: swords and axes slash; short blades, bows and crossbows pierce; unarmed (the Martial Artist's fists) and the
      blunt types blunt;
  - spells: by the plan's names (fire Fire Bolt, Fireball, Hellfire Pillar, Meteor Storm, Apocalypse; Frost Shard, Blizzard
    cold; Chain Lightning lightning; Shadow Lash, Dark Fire, Void Rift shadow; Bone Spear, Life Drain, Plague Cloud, Blood Nova,
    Corpse Explosion, Soul Rend necrotic; Singularity force; Starfall radiant; Gale wind; Mind Spike psychic):
    - the Martial Artist's chi attacks force;
    - the curses by what they do (rot and leeching necrotic, fear, silence and lethargy psychic, the rest shadow);
    - any other offense spell its element's; a protection or a summoning none;
  - the Rogue's arts: SourceArt/list29/art_types29 below (her blade's and bolt's pierce, cuts slash, the acid necrotic, her double's
    burst force);
  - monsters: SourceArt/list29/monster_types29.json (blow, shot, beam and why); a kind not in it typed by its name and shot's
    effect, and named in the report.
  It writes each weapon's type into SourceArt/random_dungeon_magic5/weapons_table.json too ("damage_type", one line each), which
  855 reads (finish()).
Each map's untyped leftovers are printed ("979 ... missing") as the game's GetTypes29Missing lists them.
Run order:
- run it after 910 and 905, and after 918 (918's spells3 gives every spell an element again: Gale and Mind Spike have none);
- run it again, last, after any stage that writes a map's weapons, spells, items, arts or monsters anew: 855, 858, 872, 876, 880,
  910, 918, 925, 928, 934 summons, 937 items, 938 items, 945 items, 945 level, 947 monsters, 951 giants, 935. Its types are copied
  with the structs, so 935 (the caves copy brokenspire's monsters as text) and 910 (every dungeon's kinds on every map) carry them
  once 979 has run before them; the monsters' chain is 979 types, then 910, 935 and 945 level.
- the weapons' chain from the table: 979 types (the json), then 855, 858, 910, 905 and 945 items; then 979 again.
C++ first (RDList29m.cpp: rd.Types29, rd.Types29Log).
Args: [spells,types] [<map> ...]   (no argument: spells,types on every map of the game)"""
import os, sys, json, re, gc, unreal
MAPS = "/Game/RandomDungeon/Maps/"
GAME_MAPS = ["brokenspire", "mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "martial_arts"]
MENU = "mistward_castle_select"
SA = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
ARGS = sys.argv[1:]
PARTS = [p for a in ARGS if a not in GAME_MAPS for p in a.split(",") if p] or ["spells", "types"]
ONLY = [a for a in ARGS if a in GAME_MAPS] or GAME_MAPS
REPORT = []
TYPES = ["Slash", "Pierce", "Blunt", "Fire", "Cold", "Lightning", "Wind", "Shadow", "Necrotic", "Radiant", "Force", "Psychic"]


def T(name):
    """a type's name as the engine's enum (None: none)"""
    return getattr(unreal.RDDamageType, name.upper()) if name else unreal.RDDamageType.NONE


def tname(e):
    """an engine enum value's type name ("Fire"; "None")
    (PR 21a's test: str() of an unreal enum value is "<RDDamageType.FIRE: 4>", so the last part after a dot was "FIRE: 4>" and no
    blow, shot or beam type was ever in MAGIC: no kind on any map was given the Tier resistance of the magic it deals; its entry's name)"""
    n = getattr(e, "name", None)
    s = str(n) if n is not None else str(e).strip("<>").split(":")[0].split(".")[-1].strip()
    return s[:1] + s[1:].lower() if s else "None"


# ---------------------------------------------------------------- the rules
SPELL_TYPES = {
    "Fire": ["Fire Bolt", "Fire Bolt (cantrip)", "Fireball", "Hellfire Pillar", "Meteor Storm", "Apocalypse"],
    "Cold": ["Frost Shard", "Blizzard"],
    "Lightning": ["Chain Lightning"],
    "Shadow": ["Shadow Lash", "Dark Fire", "Void Rift"],
    "Necrotic": ["Bone Spear", "Life Drain", "Plague Cloud", "Blood Nova", "Corpse Explosion", "Soul Rend"],
    "Force": ["Singularity"],
    "Radiant": ["Starfall"],
    "Wind": ["Gale"],
    "Psychic": ["Mind Spike"],
}
SPELL_BY = {n: t for t, ns in SPELL_TYPES.items() for n in ns}
# (the Warlock's thirteen curses by what they do: their hurt, where they hurt, goes through a burn's tick, untyped; the type is the data
# PR 15's resistances read)
CURSE_TYPES = {"Curse of Rot": "Necrotic", "Withering Brand": "Necrotic", "Leech Hex": "Necrotic", "Contagion": "Necrotic",
               "Curse of Dread": "Psychic", "Curse of Silence": "Psychic", "Hex of Lethargy": "Psychic"}
CURSE_DEFAULT = "Shadow"
L11 = json.load(open(os.path.join(SA, "balance", "list11_spells.json"), encoding="utf-8"))
ELEM_TYPE = {"fire": "Fire", "frost": "Cold", "shock": "Lightning", "shadow": "Shadow"}
ELEM_WORD = {w.lower(): ELEM_TYPE[e] for e, ws in L11["elements"].items() for w in ws if e in ELEM_TYPE}
MA = json.load(open(os.path.join(SA, "martial_arts", "martial_arts.json"), encoding="utf-8"))
T25 = json.load(open(os.path.join(SA, "balance", "tier25.json"), encoding="utf-8"))
CHI = {c["name"] for c in MA["chi"]} | {e["name"] for e in T25["later"].get("MartialArtist", [])}
# (a weapon's name: an element's word first, then a blunt, a piercing or a slashing one)
# (a torch, a road flare and the ankh held: their fits strike with fire and light (g29d))
NAME_ELEM = {"torch": "Fire", "flare": "Fire", "ankh": "Radiant", "incendiary": "Fire", "fire": "Fire", "flame": "Fire", "flaming": "Fire", "storm": "Lightning", "thunder": "Lightning",
             "frost": "Cold", "ice": "Cold", "shadow": "Shadow", "void": "Shadow"}
NAME_BLUNT = {"club", "mace", "hammer", "warhammer", "maul", "flail", "staff", "cudgel", "fist", "fists", "knuckles", "morningstar",
              # (a shield held strikes as a bash (g29d: 132 shields' fits had no type))
              "shield", "scutum", "buckler", "aegis", "pavise", "targe"}
NAME_PIERCE = {"pick", "rapier", "dagger", "daggers", "knife", "spear", "javelin", "bow", "longbow", "crossbow", "bolt", "arrow",
               "stiletto", "dart", "trident", "fangs", "kiss"}
NAME_SLASH = {"sword", "shortsword", "longsword", "sabre", "saber", "axe", "cleaver", "katana", "wakizashi", "falchion", "khopesh",
              "scythe", "glaive"}
# (a weapon's type, 854's table and the stages': short sword, one handed sword, two handed sword, curved and eastern sword, short
# blades, bow, crossbow, ranged, unarmed; list 29's PR 17 the blunt types)
TYPE_RULES = [(("sword", "axe", "sabre"), "Slash"), (("short blade", "dagger", "knife", "bow", "crossbow", "ranged", "spear"), "Pierce"),
              (("unarmed", "club", "mace", "hammer", "flail", "staff", "blunt", "fist"), "Blunt")]
# (the Rogue's sixteen arts, rogue12.json: what their hits deal, or what the thing thrown would)
ART_TYPES = {"Caltrops": "Pierce", "SmokeBomb": "Blunt", "Hamstring": "Slash", "MarkedForDeath": "Pierce", "GrapplingHook": "Pierce",
             "AcidFlask": "Necrotic", "RicochetBolt": "Pierce", "ShadowDouble": "Force", "NetShot": "Pierce", "FanOfKnives": "Pierce",
             "Flashbang": "Blunt", "Shadowstep": "Pierce", "GildedLure": "Blunt", "VanishingAct": "Pierce", "DeathLotus": "Slash",
             "ThousandCuts": "Slash"}
MT = json.load(open(os.path.join(SA, "list29", "monster_types29.json"), encoding="utf-8"))
MON = {m["name"]: m for m in MT["monsters"]}
for m in MT["monsters"]:
    for k in ("blow", "shot", "beam"):
        assert m.get(k) is None or m[k] in TYPES, (m["name"], k, m.get(k))
# (a kind not in the table: its name's words, its shot's effect)
MON_NAME_RULES = [(("spider", "rat", "hound", "dog", "wasp", "insect", "bug", "snout", "maw"), "Pierce"),
                  (("claw", "shellclaw", "daemon", "demon", "raptor", "alfa", "horned", "leopard", "butcher"), "Slash")]
FX_RULES = [(("fireball", "sun", "rocket", "explosive", "flame", "fire"), "Fire"), (("lightning", "plasma"), "Lightning"),
            (("ghostly", "spiral", "shadow", "dark"), "Shadow"), (("poison", "acid", "venom", "bile"), "Necrotic"),
            (("arrow", "bullet", "shard", "quill", "dart"), "Pierce"), (("rock", "boulder"), "Blunt"), (("axe",), "Slash"), (("orb",), "Force")]


def words(s): return [w for w in re.split(r"[^a-z]+", str(s).lower().replace("'s", "")) if w]


def spell_type(s):
    """(type name or None, why)"""
    n = str(s.get_editor_property("name")); st = s.get_editor_property("type")
    if st in (unreal.RDSpellType.PROTECTION, unreal.RDSpellType.SUMMON): return None, "hurts nothing"
    if n in CHI: return "Force", "chi"
    if n in SPELL_BY: return SPELL_BY[n], "the plan"
    if st == unreal.RDSpellType.CURSE: return CURSE_TYPES.get(n, CURSE_DEFAULT), "curse"
    num = int(s.get_editor_property("number"))
    if 101 <= num <= 199 or 311 <= num <= 330: return "Force", "chi by number"
    for w in words(n):
        if w in ELEM_WORD: return ELEM_WORD[w], "element word"
    e = str(s.get_editor_property("element")).lower()
    if e in ELEM_TYPE: return ELEM_TYPE[e], "element"
    return None, "no rule"


def weapon_type(w, spell_types):
    """(type name or None, why) of a weapon def; spell_types: the map's spells' types by index"""
    if w.get_editor_property("spell") and 0 <= int(w.get_editor_property("spell_index")) < len(spell_types):
        t = spell_types[int(w.get_editor_property("spell_index"))]
        if t: return t, "its spell"
        if w.get_editor_property("bolt_mesh") is None: return None, "its spell hurts nothing"
    ws = words(w.get_editor_property("name"))
    for w_ in ws:
        if w_ in NAME_ELEM: return NAME_ELEM[w_], "name (element)"
    for w_ in ws:
        if w_ in NAME_BLUNT: return "Blunt", "name"
        if w_ in NAME_PIERCE: return "Pierce", "name"
        if w_ in NAME_SLASH: return "Slash", "name"
    wt = str(w.get_editor_property("weapon_type")).lower()
    for keys, t in TYPE_RULES:
        if any(k in wt for k in keys): return t, "type"
    if w.get_editor_property("spell") and w.get_editor_property("bolt_mesh") is not None: return "Pierce", "a bolt"
    return None, "no rule"


def weapon_hurts(w, spells):
    if w.get_editor_property("unarmed15") or float(w.get_editor_property("damage")) <= 0.0: return False
    si = int(w.get_editor_property("spell_index"))
    if w.get_editor_property("spell") and 0 <= si < len(spells):
        if spells[si].get_editor_property("type") in (unreal.RDSpellType.PROTECTION, unreal.RDSpellType.SUMMON): return False
    return True


def monster_types(d):
    """(blow, shot, beam, why) of a monster def"""
    n = str(d.get_editor_property("name"))
    if n in MON:
        m = MON[n]; return m["blow"], m["shot"], m.get("beam"), "table"
    ws = words(n); blow = "Blunt"
    for keys, t in MON_NAME_RULES:
        if any(k in w for w in ws for k in keys): blow = t; break
    shot = None
    if d.get_editor_property("shoots"):
        fx = d.get_editor_property("ranged_fx"); txt = (fx.get_name() if fx else "") + " " + str(d.get_editor_property("ranged_theme"))
        txt = txt.lower(); shot = "Force"
        for keys, t in FX_RULES:
            if any(k in txt for k in keys): shot = t; break
    beam = "Radiant" if d.get_editor_property("sky_beam") else None
    return blow, shot, beam, "fallback"


# ---------------------------------------------------------------- the map loop
def each(fn, label, maps):
    for m in maps:
        if not eal.does_asset_exist(MAPS + m): REPORT.append(f"979 {label}: no map {m}"); continue
        les.load_level(MAPS + m, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        g = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)
        if g is None: REPORT.append(f"979 {label} {m}: no generator"); continue
        what = fn(g)
        g.modify(); les.save_current_level()
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"979 {label} {m}: {what}")


def copy_struct(cls, s):
    x = cls(); x.import_text(s.export_text()); return x


# ---------------------------------------------------------------- spells: Gale and Mind Spike
NEW_SPELLS = [
    {"name": "Gale", "from": "Frost Shard", "number": 501, "slot": 4, "type": "Wind", "damage": 1.0, "mana": 1.0,
     "effect": "a cutting gust that strikes one enemy and the air round it",
     "colors": [[0.75, 1.0, 0.85], [0.35, 0.85, 0.6], [0.9, 1.0, 0.95]], "light": [0.6, 1.0, 0.8, 6.0]},
    {"name": "Mind Spike", "from": "Bone Spear", "number": 502, "slot": 9, "type": "Psychic", "damage": 1.0, "mana": 1.0,
     "effect": "a spike of will driven into one enemy's mind",
     "colors": [[1.0, 0.45, 0.85], [0.6, 0.2, 0.9], [1.0, 0.8, 1.0]], "light": [1.0, 0.5, 0.9, 6.0]},
]
NT = int(T25["tiers"]["count"])


def first_at(xs):
    """{name: the place of its first entry} of a list of structs"""
    at = {}
    for i, x in enumerate(xs): at.setdefault(str(x.get_editor_property("name")), i)
    return at


def add_spells(g):
    # (replaced where they stand, never taken out and appended again: the weapons, the heroes' weapons, locked and later, and the
    # items' fits point at their spells by place (spell_index), and rd_spell_index.repoint_spell_weapons repoints only the weapons
    # named as their spell on the heroes' weapons, locked weapons and the level's)
    spells = list(g.get_editor_property("spells"))
    at = first_at(spells)
    by = {n: spells[i] for n, i in at.items()}
    made, miss, kept = [], [], []
    for e in NEW_SPELLS:
        src = by.get(e["from"])
        if src is None: miss.append(f"no {e['from']}"); continue
        s = copy_struct(unreal.RDSpellDef, src)
        slot = int(e["slot"])
        for fld, v in (("name", e["name"]), ("number", e["number"]), ("type", unreal.RDSpellType.OFFENSE), ("effect", e["effect"]),
                       ("slot", slot), ("tier", (slot - 1) % 5 + 1), ("only_heroes", ["Mage", "Warlock"]), ("element", "None"),
                       ("damage_type", T(e["type"])), ("use_colors", True),
                       ("colors", [unreal.LinearColor(c[0], c[1], c[2], 1.0) for c in e["colors"]]),
                       ("light_color", unreal.LinearColor(e["light"][0], e["light"][1], e["light"][2], 1.0)), ("light_intensity", float(e["light"][3]))):
            s.set_editor_property(fld, v)
        s.set_editor_property("slow", 0.0); s.set_editor_property("burn", 0.0); s.set_editor_property("drain", 0.0)          # (no frost's slow, no bone's drain: its own hurt only)
        s.set_editor_property("damage", float(src.get_editor_property("damage")) * e["damage"])
        s.set_editor_property("mana", float(src.get_editor_property("mana")) * e["mana"])
        if e["name"] in at: spells[at[e["name"]]] = s; kept.append(e["name"])
        else: at[e["name"]] = len(spells); spells.append(s)
        made.append(e["name"])
    g.set_editor_property("spells", spells)
    # (their tomes: the source's tome copied, in the game's tier of its place; an earlier run's replaced where it stands too)
    items = list(g.get_editor_property("items"))
    iat = first_at(items)
    tomes = {}
    for it in items:
        if it.get_editor_property("kind") == unreal.RDItemKind.TOME: tomes.setdefault(str(it.get_editor_property("spell")), it)
    nt = 0
    for e in NEW_SPELLS:
        if e["name"] not in made: continue
        src = tomes.get(e["from"])
        if src is None: miss.append(f"no Tome of {e['from']}"); continue
        t = copy_struct(unreal.RDItemDef, src)
        t.set_editor_property("name", "Tome of " + e["name"]); t.set_editor_property("spell", e["name"])
        t.set_editor_property("tiers", [min(int(e["slot"]), NT)])
        tn = "Tome of " + e["name"]
        if tn in iat: items[iat[tn]] = t
        else: iat[tn] = len(items); items.append(t)
        nt += 1
    g.set_editor_property("items", items)
    return f"spells {made} (in place {kept}), tomes {nt}" + (f", MISSING {miss}" if miss else "")


# ---------------------------------------------------------------- types
TABLE_TYPES = {}          # (the weapons table's names: their types, for the json)


def type_weapons(ws, spell_types, spells, where, unknown, counts):
    out = []
    for w in ws:
        t, why = weapon_type(w, spell_types)
        w.set_editor_property("damage_type", T(t))
        nm = str(w.get_editor_property("name"))
        if t: counts[t] = counts.get(t, 0) + 1
        elif weapon_hurts(w, spells): unknown.append(f"{where}:{nm} ({why})")
        if t and not w.get_editor_property("spell") or (t and w.get_editor_property("bolt_mesh") is not None): TABLE_TYPES.setdefault(nm, t)
        out.append(w)
    return out


def types(g):
    unknown = []; counts = {}
    # spells
    spells = list(g.get_editor_property("spells")); st = []
    for s in spells:
        t, why = spell_type(s)
        s.set_editor_property("damage_type", T(t)); st.append(t)
        if t is None and why == "no rule": unknown.append(f"spell:{s.get_editor_property('name')}")
    g.set_editor_property("spells", spells)
    # weapons: the level's (her runtime list), the heroes', the items' fits
    g.set_editor_property("weapons", type_weapons(list(g.get_editor_property("weapons")), st, spells, "level", unknown, counts))
    heroes = list(g.get_editor_property("heroes"))
    for h in heroes:
        for prop in ("weapons", "locked_weapons", "later_weapons"):
            h.set_editor_property(prop, type_weapons(list(h.get_editor_property(prop)), st, spells, f"{h.get_editor_property('name')}.{prop}", unknown, counts))
    g.set_editor_property("heroes", heroes)
    items = list(g.get_editor_property("items")); nfit = 0
    for it in items:
        fits = list(it.get_editor_property("weapon_fits"))
        if not fits: continue
        for f in fits:
            w = type_weapons([f.get_editor_property("weapon")], st, spells, f"item {it.get_editor_property('name')}", unknown, counts)[0]
            f.set_editor_property("weapon", w); nfit += 1
        it.set_editor_property("weapon_fits", fits)
    g.set_editor_property("items", items)
    # the Rogue's arts
    secs = list(g.get_editor_property("secondaries")); na = 0
    for d in secs:
        n = str(d.get_editor_property("name"))
        if n in ART_TYPES: d.set_editor_property("damage_type", T(ART_TYPES[n])); na += 1
    g.set_editor_property("secondaries", secs)
    # monsters
    mons = list(g.get_editor_property("monsters")); fb = []
    for d in mons:
        b, s_, bm, why = monster_types(d)
        d.set_editor_property("blow_type", T(b)); d.set_editor_property("shot_type", T(s_)); d.set_editor_property("beam_type", T(bm))
        if why == "fallback": fb.append(f"{d.get_editor_property('name')}={b}/{s_}")
    g.set_editor_property("monsters", mons)
    miss = [str(x) for x in g.get_types29_missing()]
    if miss: print("979 missing", g.get_world().get_name() if g.get_world() else "?", miss[:60])
    return (f"spells {sum(1 for t in st if t)}/{len(st)}, weapons {counts}, fits {nfit}, arts {na}, monsters {len(mons)} "
            f"(fallback {fb}), no rule {unknown[:40]}, missing {len(miss)}")


def menu_types():
    """the hero menu's heroes (their weapons as the menu shows them): the same rules, the castle's spells read for their types"""
    if not eal.does_asset_exist(MAPS + MENU): REPORT.append("979 types: no menu"); return
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
    g = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)
    spells = list(g.get_editor_property("spells")) if g else []
    st = [spell_type(s)[0] for s in spells]; g = None
    les.load_level(MAPS + MENU, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
    sel = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDHeroSelect)), None)
    if sel is None: REPORT.append("979 types menu: no hero select"); return
    hs = list(sel.get_editor_property("heroes")); unknown = []; counts = {}
    for h in hs:
        for prop in ("weapons", "locked_weapons", "later_weapons"):
            h.set_editor_property(prop, type_weapons(list(h.get_editor_property(prop)), st, spells, f"menu {h.get_editor_property('name')}.{prop}", unknown, counts))
    sel.set_editor_property("heroes", hs); sel.modify(); les.save_current_level(); sel = None
    gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
    REPORT.append(f"979 types {MENU}: {counts}, no rule {unknown[:20]}")


def write_table():
    """each table weapon's type into weapons_table.json (one line each, its layout kept: the key added or replaced at the line's end)"""
    p = os.path.join(SA, "random_dungeon_magic5", "weapons_table.json")
    raw = open(p, "rb").read().decode("utf-8"); nl = "\r\n" if "\r\n" in raw else "\n"
    lines = raw.split(nl); n = 0; left = []
    for i, l in enumerate(lines):
        m = re.match(r'^(\s*\{"name":\s*"([^"]+)".*?)(,\s*"damage_type":\s*"[A-Za-z]+")?\}(,?)\s*$', l)
        if not m: continue
        nm = m.group(2)
        t = TABLE_TYPES.get(nm)
        if t is None:
            # (the table's own rule when no map had it: its name and type)
            tm = re.search(r'"type":\s*"([^"]+)"', l)
            wt = tm.group(1).lower() if tm else ""
            t = next((tt for keys, tt in TYPE_RULES if any(k in wt for k in keys)), None)
            for w_ in words(nm):
                if w_ in NAME_BLUNT: t = "Blunt"; break
                if w_ in NAME_PIERCE: t = "Pierce"; break
        if t is None: left.append(nm); continue
        lines[i] = f'{m.group(1)}, "damage_type": "{t}"}}{m.group(4)}'; n += 1
    out = nl.join(lines)
    json.loads(out)
    open(p, "wb").write(out.encode("utf-8"))
    REPORT.append(f"979 types weapons_table.json: {n} lines" + (f", untyped {left}" if left else ""))


if "spells" in PARTS: each(add_spells, "spells", ONLY)
if "types" in PARTS:
    each(types, "types", ONLY)
    menu_types()
    write_table()
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
for r in REPORT: print(r)
del REPORT
gc.collect()
