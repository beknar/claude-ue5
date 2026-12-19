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
- `blunt` (PR 17, C++ RD/RDList29w.cpp: rd.Blunt29, rd.Flail29): the weapons table's blunt rows (types mace, hammer, maul, flail,
  staff; their heroes in each row's "who") on random_dungeonmagic_level5 and every map of the game, as SourceArt/list29/blunt29.json
  says:
  - its meshes: each gallery row's pack mesh (a skeletal one as 854's static copy, SM_W5_<key>), the two flails' haft, link and head
    from blender_numpy/flail29.py's FBX into /Game/RandomDungeon/Blunt29 with three colours of the engine's basic shape material;
    each measured on its own vertices as 854's (its frame: the hand `grip_share` up from the butt, x to the head) into
    weapon_frames.json (kind "blunt", which 854 keeps); a handle under 792's 7.5 cm is said, one over it named;
  - its items: a copy of its like (the Longsword for the one-handed kinds, the Plate Knight's Sword for the maul and the staffs, the
    Dagger for the Rogue) with the row's numbers (855's damage, play rate and durability; on the game's maps 880's damage by the first
    tier), the mesh put where the like's frame is in her hand, Blunt, the sound key Blunt, the reach of its kind, a flail's chain
    (flail_head29, flail_link29, flail_links29, flail_pitch29, flail_tip29) and the flag blunt29 (rd.Blunt29 0 draws none); the
    Mage's, the Summoner's and the Martial Artist's staffs' fits wait for their clips (PR 18) and are said so;
  - the anvil's breakdowns of loot_table.json's blunt rows, the sound Player.Hit.Blunt (convert first: rdc_sound_prep.py
    claude_ue5/SourceArt/list29/blunt29.json claude_ue5/SourceArt/list29/audio_blunt29), the rows' "damage_type" in the json.
  Run order: blender -b -P pipeline/blender_numpy/flail29.py -- claude_ue5/SourceArt/list29/flail29 and rdc_sound_prep.py first; C++
  first; 979 types, 855, then 979 blunt; then 858, 910, 905, 945 items and 979 types again (an earlier run's blunt items, their bands
  too, are replaced: 910 makes the bands again). Never part of the default.
C++ first (RDList29m.cpp: rd.Types29, rd.Types29Log).
Args: [spells,types,blunt] [<map> ...]   (no argument: spells,types on every map of the game; blunt's maps: random_dungeonmagic_level5
and the game's)"""
import os, sys, json, re, gc, unreal
MAPS = "/Game/RandomDungeon/Maps/"
GAME_MAPS = ["brokenspire", "mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "martial_arts"]
MENU = "mistward_castle_select"
SA = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
ARGS = sys.argv[1:]
LEVEL5 = "random_dungeonmagic_level5"          # (979 blunt: the weapons table's own level besides the game's maps)
PARTS = [p for a in ARGS if a not in GAME_MAPS and a != LEVEL5 for p in a.split(",") if p] or ["spells", "types"]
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
              (("unarmed", "club", "mace", "hammer", "maul", "flail", "staff", "blunt", "fist"), "Blunt")]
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


def write_table(only=None):
    """each table weapon's type into weapons_table.json (one line each, its layout kept: the key added or replaced at the line's end);
    only: those names alone (979 blunt: its rows)"""
    p = os.path.join(SA, "random_dungeon_magic5", "weapons_table.json")
    raw = open(p, "rb").read().decode("utf-8"); nl = "\r\n" if "\r\n" in raw else "\n"
    lines = raw.split(nl); n = 0; left = []
    for i, l in enumerate(lines):
        m = re.match(r'^(\s*\{"name":\s*"([^"]+)".*?)(,\s*"damage_type":\s*"[A-Za-z]+")?\}(,?)\s*$', l)
        if not m: continue
        nm = m.group(2)
        if only is not None and nm not in only: continue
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


# ---------------------------------------------------------------- blunt: the list of 2026-12-17, PR 17
BLUNT_TYPES = ("mace", "hammer", "maul", "flail", "staff")
BLUNT_ONLY = [a for a in ARGS if a in GAME_MAPS or a == LEVEL5] or [LEVEL5] + GAME_MAPS
WT_PATH = os.path.join(SA, "random_dungeon_magic5", "weapons_table.json")
FRAMES_PATH = os.path.join(SA, "random_dungeon_magic5", "weapon_frames.json")
ML = unreal.MathLibrary


def bkey(name): return "".join(c for c in name.title() if c.isalnum())          # (854's key)


def w854():
    """854's measuring functions (pca, verts, static_copy and the vector helpers), its module's definitions only (945's way)"""
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "854_rdm5_weapons_meshes.py"), encoding="utf-8").read()
    ns = {"__name__": "w854"}
    exec(src[:src.index("\nres = {")], ns)
    return ns


def blunt_frame(ns, P, share):
    """a blunt weapon's frame as 854's are read (its mesh's space, cm): the long axis the vertices' principal one; the head the end
    wider over its last 10 cm; the origin where the hand closes, `share` of the length up from the other end (the butt), on the handle's
    middle line there; x toward the head, y the head's spread across the axis (a hammer's face to its back), z square to both. Also the
    handle's two sizes across at the hand (792's rule: a handle is under 7.5 cm and not flat)"""
    c, (a, b, z) = ns["pca"](P)
    dot, sub, add, mul, norm, cross = ns["dot"], ns["sub"], ns["add"], ns["mul"], ns["norm"], ns["cross"]
    t = [dot(sub(q, c), a) for q in P]; t0, t1 = min(t), max(t)
    def width(lo, hi):
        Q = [q for q, tt in zip(P, t) if lo <= tt <= hi]
        if len(Q) < 2: return 0.0
        return max(max(dot(sub(q, c), b) for q in Q) - min(dot(sub(q, c), b) for q in Q), max(dot(sub(q, c), z) for q in Q) - min(dot(sub(q, c), z) for q in Q))
    head_hi = width(t1 - 10.0, t1) >= width(t0, t0 + 10.0)
    X = a if head_hi else mul(a, -1.0)
    L = t1 - t0
    tg = t0 + share * L if head_hi else t1 - share * L
    near = [q for q, tt in zip(P, t) if abs(tt - tg) < 2.0] or P
    ctr = ns["mean"](near)
    origin = add(c, add(mul(a, tg), add(mul(b, dot(sub(ctr, c), b)), mul(z, dot(sub(ctr, c), z)))))
    sizes = [max(dot(sub(q, c), b) for q in near) - min(dot(sub(q, c), b) for q in near), max(dot(sub(q, c), z) for q in near) - min(dot(sub(q, c), z) for q in near)]
    H = [sub(q, c) for q, tt in zip(P, t) if (tt > t1 - 12.0 if head_hi else tt < t0 + 12.0)]
    Hc = [sub(h, mul(a, dot(h, a))) for h in H]
    _, (hb, _, _) = ns["pca"]([tuple(h) for h in Hc]) if len(Hc) >= 3 else (None, (b, None, None))
    Y = norm(sub(hb, mul(X, dot(hb, X)))); Z = norm(cross(X, Y)); Y = norm(cross(Z, X))
    return {"origin": origin, "x": X, "y": Y, "z": Z, "length": L, "handle_size": sizes, "grip_share": share}


def handle_at(ns, P, origin, X):
    """the handle's sizes across at origin along X (a flail's haft, its frame known)"""
    dot, sub, cross, norm = ns["dot"], ns["sub"], ns["cross"], ns["norm"]
    Y = norm(cross(X, (1.0, 0.0, 0.0) if abs(X[0]) < 0.9 else (0.0, 1.0, 0.0))); Z = norm(cross(X, Y))
    near = [q for q in P if abs(dot(sub(q, origin), X)) < 2.0] or P
    return [max(dot(sub(q, origin), Y) for q in near) - min(dot(sub(q, origin), Y) for q in near), max(dot(sub(q, origin), Z) for q in near) - min(dot(sub(q, origin), Z) for q in near)]


def frame_tf(fr):
    """a frame (origin, x, y) as a transform from the frame's space into the mesh's (945's)"""
    return unreal.Transform(unreal.Vector(*fr["origin"]), ML.make_rot_from_xy(unreal.Vector(*fr["x"]), unreal.Vector(*fr["y"])), unreal.Vector(1, 1, 1))


def rnd(v): return [round(x, 3) for x in v] if isinstance(v, (list, tuple)) else (round(v, 3) if isinstance(v, float) else v)


def blunt_assets(B, rows):
    """the flails' meshes (flail29.py's FBX) and their materials, the two skeletal meshes' static copies, every row's mesh and frame (kind
    "blunt" in weapon_frames.json, keyed as 854's); {name: (mesh, frame)} and the rows whose mesh was not found"""
    dest = B["dest"]
    if not eal.does_directory_exist(dest): eal.make_directory(dest)
    at = unreal.AssetToolsHelpers.get_asset_tools()
    FJ = json.load(open(os.path.join(SA, "list29", "flail29.json"), encoding="utf-8"))
    fdir = os.path.join(SA, "list29", "flail29")
    # (the materials: the engine's basic shape material in three colours)
    base = unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial")
    mics = {}
    for mn, col in B["colours"].items():
        nm = "MI" + mn[1:]; p = f"{dest}/{nm}"
        mi = unreal.load_asset(p) if eal.does_asset_exist(p) else at.create_asset(nm, dest, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        unreal.MaterialEditingLibrary.set_material_instance_parent(mi, base)
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(col[0], col[1], col[2], 1.0))
        eal.save_loaded_asset(mi, False); mics[mn.split("_")[-1]] = mi
    flails = {}
    for design, d in FJ["designs"].items():
        got = {}
        for part in ("handle", "link", "head"):
            f = os.path.join(fdir, d[part] + ".fbx")
            assert os.path.exists(f), f"979 blunt: no {f}: run blender -b -P pipeline/blender_numpy/flail29.py -- claude_ue5/SourceArt/list29/flail29 first"
            t = unreal.AssetImportTask(); t.set_editor_property("filename", f); t.set_editor_property("destination_path", dest)
            t.set_editor_property("destination_name", d[part]); t.set_editor_property("replace_existing", True)
            t.set_editor_property("automated", True); t.set_editor_property("save", False)
            at.import_asset_tasks([t])
            sm = unreal.load_asset(f"{dest}/{d[part]}")
            assert isinstance(sm, unreal.StaticMesh), f"979 blunt: {d[part]} not imported as a static mesh"
            for i, s in enumerate(sm.get_editor_property("static_materials")):
                sl = str(s.get_editor_property("material_slot_name"))
                sm.set_material(i, mics["Wood"] if "Wood" in sl else mics["Leather"] if "Leather" in sl else mics["Iron"])
            eal.save_loaded_asset(sm, False); got[part] = sm
        flails[design] = (got, d)
    ns = w854(); out = {}; missing = []
    frames = json.load(open(FRAMES_PATH, encoding="utf-8")) if os.path.exists(FRAMES_PATH) else {"_note": "", "weapons": {}}
    for w in rows:
        k = bkey(w["name"])
        if w["type"] == "flail":
            got, d = flails[w["flail"]]; mesh = got["handle"]
            P = ns["verts"](mesh)
            fr = {"origin": tuple(d["grip"]), "x": tuple(d["grip_x"]), "y": tuple(d["grip_y"]), "length": d["haft_cm"], "grip_share": None}
            fr["z"] = ns["norm"](ns["cross"](fr["x"], fr["y"])); fr["handle_size"] = handle_at(ns, P, fr["origin"], fr["x"])
            fr["flail"] = {"head": got["head"].get_path_name().split(".")[0], "link": got["link"].get_path_name().split(".")[0], "links": d["links"],
                           "pitch": d["pitch_cm"], "tip": d["tip"]}
            path = mesh.get_path_name().split(".")[0]
        else:
            o = OBJ.get(w.get("gallery"))
            if not o: missing.append(f"{w['name']}: no gallery entry {w.get('gallery')}"); continue
            path = o["meshes"][0].split(".")[0]
            if not eal.does_asset_exist(path): missing.append(f"{w['name']}: no mesh {path}"); continue
            if "/SK_" in path: path = ns["static_copy"](path, k)
            mesh = unreal.load_asset(path)
            if not isinstance(mesh, unreal.StaticMesh): missing.append(f"{w['name']}: {path} not a static mesh"); continue
            P = ns["verts"](mesh)
            fr = blunt_frame(ns, P, float(B["grip_share"][w["type"]]))
        rec = {"mesh": path, "verts": len(P), "kind": "blunt", "type": w["type"]}
        for kk, v in fr.items(): rec[kk] = rnd(v)
        frames["weapons"][k] = rec; out[w["name"]] = (mesh, rec)
        hs = rec.get("handle_size") or [0, 0]
        REPORT.append(f"979 blunt frame {w['name']:26s} {w['type']:6s} {len(P):6d} verts, {rec['length']:.0f} cm | origin {rnd(list(fr['origin']))} x {rnd(list(fr['x']))} "
                      f"y {rnd(list(fr['y']))} | the handle at the hand {hs[0]:.1f} x {hs[1]:.1f} cm" + (" (NOT a handle by 792's rule)" if max(hs) >= 7.5 else ""))
    json.dump(frames, open(FRAMES_PATH, "w", encoding="utf-8"), indent=1)
    return out, missing


def blunt_sound(B):
    """Player.Hit.Blunt's files (rdc_sound_prep.py's conversion of SourceArt/list29/blunt29.json) imported once (934's way)"""
    aud = os.path.join(SA, "list29", "audio_blunt29"); idx = os.path.join(aud, "index.json")
    assert os.path.exists(idx), "979 blunt: run rdc_sound_prep.py claude_ue5/SourceArt/list29/blunt29.json claude_ue5/SourceArt/list29/audio_blunt29 first"
    I = json.load(open(idx, encoding="utf-8")); dest = B["audio_dest"]
    if not eal.does_directory_exist(dest): eal.make_directory(dest)
    at = unreal.AssetToolsHelpers.get_asset_tools(); made = {}
    for key, spec in B["sets"].items():
        waves = []
        for f in I.get(key, {}).get("files", []):
            t = unreal.AssetImportTask(); t.set_editor_property("filename", os.path.join(aud, f)); t.set_editor_property("destination_path", dest)
            t.set_editor_property("destination_name", "SW_" + f[:-4]); t.set_editor_property("replace_existing", True); t.set_editor_property("automated", True)
            at.import_asset_tasks([t])
            w = unreal.load_asset(f"{dest}/SW_{f[:-4]}")
            if w: w.set_editor_property("looping", False); eal.save_loaded_asset(w, False); waves.append(w)
        assert waves, f"979 blunt: no files for {key}"
        s = unreal.RDSoundSet(); s.set_editor_property("sounds", waves)
        s.set_editor_property("volume", float(spec.get("volume", 1.0))); s.set_editor_property("pitch_variation", float(spec.get("pitch_var", 0.05)))
        s.set_editor_property("inner_radius", float(spec.get("inner", 200.0))); s.set_editor_property("falloff_distance", float(spec.get("falloff", 2500.0)))
        s.set_editor_property("b2d", bool(spec.get("flat", False)))
        made[key] = s
        REPORT.append(f"979 blunt sound {key}: {len(waves)} files")
    return made


def play_rate(wd, speed):
    """855's: the clips' mean part played over the table's cycle (1.6 s at speed 1 to 0.55 s at 10)"""
    starts = list(wd.attack_starts) or [0.0] * len(wd.attacks); ends = list(wd.attack_ends)
    seg = [(ends[i] if i < len(ends) and ends[i] > 0 else unreal.AnimationLibrary.get_sequence_length(wd.attacks[i])) - (starts[i] if i < len(starts) else 0.0)
           for i in range(len(wd.attacks))]
    if not seg: return float(wd.play_rate)
    return max(0.35, min(2.6, (sum(seg) / len(seg)) / (1.6 - (speed - 1) * 1.05 / 9.0)))


def blunt_items(B, rows, assets, sounds, LT, WP, m):
    """one map's blunt weapons (their quality bands are 910's): each a copy of its like item with the row's numbers and fits"""
    def go(g):
        names = {w["name"] for w in rows}
        its = [it for it in g.get_editor_property("items") if not it.get_editor_property("blunt29") and str(it.get_editor_property("name")) not in names]
        by = {str(it.get_editor_property("name")): it for it in its}
        made, miss, fits_n, deferred = [], [], 0, set()
        frames = json.load(open(FRAMES_PATH, encoding="utf-8"))["weapons"]
        for w in rows:
            if w["name"] not in assets: miss.append(f"{w['name']}: no mesh"); continue
            mesh, fr_new = assets[w["name"]]
            hand = "one_handed" if w["type"] in B["one_handed"] else "two_handed"
            t1 = max(1, min(min(w["tiers"]), len(WP) if WP else 5))
            fits = []; like_item = None
            for hero in w.get("who", ["Warrior", "Warlock"]):
                ln = B["likes"][hand].get(hero)
                if not ln: deferred.add(hero); continue
                like = by.get(ln)
                if like is None: miss.append(f"{w['name']}: no {ln} on the map for {hero}"); continue
                lf = next((f for f in like.get_editor_property("weapon_fits") if str(f.get_editor_property("hero")) == hero), None)
                fr_like = frames.get(bkey(ln))
                if lf is None or fr_like is None: miss.append(f"{w['name']}: {ln} has no fit of {hero} or no frame"); continue
                like_item = like_item or like
                wd = unreal.RDWeaponDef(); wd.import_text(lf.get_editor_property("weapon").export_text())
                # (the new mesh's frame where the like's was in her hand: grip' = inverse(F') x F x grip, 945's)
                g1 = ML.compose_transforms(ML.compose_transforms(ML.invert_transform(frame_tf(fr_new)), frame_tf(fr_like)), wd.get_editor_property("grip"))
                wd.set_editor_property("mesh", mesh); wd.set_editor_property("grip", g1)
                if hero == "Rogue" or hand == "two_handed": wd.set_editor_property("off_hand_mesh", None)
                base = 8.0 + 3.0 * w["damage"]
                for fld, v in (("name", w["name"]), ("item", w["name"]), ("damage", float(round(base * WP[t1 - 1])) if WP else base),
                               ("play_rate", play_rate(wd, w["speed"])), ("durability", float(w["durability"])), ("speed_rating", int(w["speed"])),
                               ("damage_rating", int(w["damage"])), ("weapon_type", w["type"]), ("sound_key", B["sound_key"]), ("mana_cost", 0.0),
                               ("alongside", False), ("icon", "None"), ("holster_bone", "None"), ("off_hand_holster_bone", "None"), ("slash", "None"),
                               ("damage_type", unreal.RDDamageType.BLUNT)):
                    wd.set_editor_property(fld, v)
                r_ = B["reach"]["Rogue"] if hero == "Rogue" else B["reach"][w["type"]]
                wd.set_editor_property("reach", float(r_[0])); wd.set_editor_property("arc", float(r_[1]))
                fl = fr_new.get("flail")
                if fl:
                    wd.set_editor_property("flail_head29", unreal.load_asset(fl["head"])); wd.set_editor_property("flail_link29", unreal.load_asset(fl["link"]))
                    wd.set_editor_property("flail_links29", int(fl["links"])); wd.set_editor_property("flail_pitch29", float(fl["pitch"]))
                    wd.set_editor_property("flail_tip29", unreal.Vector(*fl["tip"]))
                f = unreal.RDWeaponFit(); f.set_editor_property("hero", hero); f.set_editor_property("weapon", wd); fits.append(f)
            if not fits: miss.append(f"{w['name']}: no fit"); continue
            it = unreal.RDItemDef(); it.import_text(like_item.export_text())
            for fld, v in (("name", w["name"]), ("kind", unreal.RDItemKind.WEAPON), ("amount", float(w["durability"])), ("weight", float(w["rarity"])),
                           ("tiers", list(w["tiers"])), ("looks", f"{w['type']}  ·  speed {w['speed']} / 10  ·  damage {w['damage']} / 10"),
                           ("weapon_fits", fits), ("weapon_type", w["type"]), ("icon", "None"), ("blunt29", True)):
                it.set_editor_property(fld, v)
            if float(like_item.get_editor_property("durability")) > 0: it.set_editor_property("durability", float(w["durability"]))
            its.append(it); made.append(w["name"]); fits_n += len(fits)
        g.set_editor_property("items", its)
        # (breaking them down: the blunt rows of loot_table.json's breakdowns, an earlier run's taken off)
        bds = [b for b in g.get_editor_property("breakdowns") if not set(str(x) for x in b.get_editor_property("types")) & set(BLUNT_TYPES)]
        nb = 0
        for b in LT["breakdown"]["types"]:
            if not set(b["types"]) & set(BLUNT_TYPES): continue
            bd = unreal.RDBreakdown(); bd.set_editor_property("types", list(b["types"])); bd.set_editor_property("gives", list(b["gives"].keys()))
            bd.set_editor_property("per_tier", [int(v) for v in b["gives"].values()]); bds.append(bd); nb += 1
        g.set_editor_property("breakdowns", bds)
        snd = g.get_editor_property("sounds")
        for key, s in sounds.items(): snd[unreal.Name(key)] = s
        g.set_editor_property("sounds", snd)
        for n in made: TABLE_TYPES[n] = "Blunt"
        return (f"{len(made)} weapons ({fits_n} fits), breakdowns {nb}, sound {list(sounds)}" + (f", fits deferred to PR 18 for {sorted(deferred)}" if deferred else "")
                + (f", MISSING {miss}" if miss else ""))
    return go


def blunt():
    B = json.load(open(os.path.join(SA, "list29", "blunt29.json"), encoding="utf-8"))
    WTJ = json.load(open(WT_PATH, encoding="utf-8"))
    rows = [w for w in WTJ["weapons"] if w["type"] in BLUNT_TYPES]
    LT = json.load(open(os.path.join(SA, "random_dungeon_magic5", "loot_table.json"), encoding="utf-8"))
    WP = json.load(open(os.path.join(SA, "mistward", "balance6.json"), encoding="utf-8"))["weapon_tier_power"]
    assets, missing = blunt_assets(B, rows)
    if missing: REPORT.append(f"979 blunt MESHES NOT FOUND: {missing}")
    sounds = blunt_sound(B)
    for m in BLUNT_ONLY:
        # (level 5's found weapons are 855's plain table numbers; the game's maps take 880's damage by the first tier)
        each(blunt_items(B, rows, assets, sounds, LT, None if m == LEVEL5 else WP, m), "blunt", [m])
    write_table(only={w["name"] for w in rows})


OBJ = {o["id"]: o for o in json.load(open(os.path.join(SA, "object_gallery", "objects.json"), encoding="utf-8"))["objects"]} if "blunt" in PARTS else {}

if "spells" in PARTS: each(add_spells, "spells", ONLY)
if "types" in PARTS:
    each(types, "types", ONLY)
    menu_types()
    write_table()
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "blunt" in PARTS:
    blunt()
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
for r in REPORT: print(r)
del REPORT
gc.collect()
