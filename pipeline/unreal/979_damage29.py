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
- `resist` (PR 15, C++ RD/RDList29n.cpp: rd.Resist29, rd.Resist29Log): on every map of the game, the resistances:
  - the armour's: SourceArt/list29/armour_resist29.json (written with this stage's defaults when missing, else read): its kinds
    (plate, chain, scale, leather, padded: slash, pierce and blunt at the game's tier 1 and 30, a curve between) into the generator's
    ArmourResist29, every armour item's kind into ArmourKinds29 (its name less a quality's word; the caves' sets by name; the user's
    sets by key; a cave copy by its like; else its armour_type), the caps into Resist29Cap / Resist29HerWeakCap;
  - the monsters': every kind's FRDMonsterDef::Resists29, by the plan's rules, written with the reasons to
    SourceArt/list29/monster_resist29.json:
    - each magic type its blow, shot or beam deals (979 types' BlowType, ShotType, BeamType): Tier (10 % at the game's tier 1 rising to
      75 % at tier 30: Resist29TierLo, Resist29TierHi);
    - a fire kind by its name (fire, flame, ember, magma, lava, infernal, cinder, ash...) fire, an ice kind (ice, frost, frozen, snow,
      glacial, rime, yeti...) cold, by the same curve;
    - its second magic by its look at tiers 25-30 (HighTier, from Resist29HighFrom): demons fire and shadow, undead necrotic and cold,
      machines lightning and force;
    - its body by its nature (Fixed): skeletons pierce +30 %, blunt -30 %; machines' metal slash and pierce +20 %; shells slash +20 %,
      blunt -20 %; undead and demons radiant -25 % (a weakness at most 50 %: Resist29WeakCap);
  - the contracts' beasts' weakness's type by their words (CONTRACT_TYPES; else keywords) into ContractWeakTypes29.
  Each map is read back (GetResist29Table at tiers 1, 25 and 30): a share over 75 % or a weakness over 50 % is printed as a failure.
  It runs after 910 and 979 types (it reads the kinds' types 979 types wrote); run it again after any stage that writes a map's
  armour items or monster kinds anew (857, 910, 935, 945 items, 945 level, 947 monsters, 951 giants, 978 monsters). 910 and 935 copy
  the kinds' Resists29 with the structs once it has run before them.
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
- `potions` (PR 22, C++ RD/RDList29s.cpp: rd.Potions29): on every map of the game (SourceArt/list29/potions29.json's "maps"), the
  resistance potions:
  - the three families (the Ward Draught, the Twin Ward, the Volatile Ward) as one item each, copied from its like (a healing potion:
    kind Healing, amount 0, its seconds, weight 0, no tiers); a potion's roll is in its name ("Ward Draught#fire+12"), never an item of
    the table;
  - the twelve components (one a damage type) and the two volatile ones, copied from their like (Frostleaf, 943's; else any component),
    weight 0, no tiers;
  - each family's recipe item ("<family> Recipe", teaching it, weight 0) and its recipe (no station of its own: the alchemist's table where
    the map has tables, as every potion's; parts of any component, a Twin Ward two, a Volatile Ward one and a volatile one);
  - the generator's tables: Potions29Families, Potions29Components (a component's type, "volatile"), Potions29VolatileBiomes,
    Potions29Recipes, Potions29Terrain (each biome's types), Potions29Anywhere, Potions29Opposite and the numbers (the range at tiers 1
    and 30, the cap, the volatile raise, the seconds, the finds' chances).
  An earlier run's are taken out first, by name; each map is read back. Every one of them is out of every draw of the dungeons and towns
  by its name (CaveItemAllowed16, RecipeOfTier14), whatever their weights.
  Run order: after 910, 905, 911, 918, 925, 926, 927 tables, 928 items, 929 items, 937 items, 938 items, 943 items and 945 items (they
  write the maps' items; 943's Frostleaf is the components' like); run it again after any of them. 910 copies consumables band by band:
  run 979 potions after it, never before it.
- `potions_icons <dir>` (PR 22): the pictures of SourceArt/list29/art29_potions.json (rdm4_ui_gen.py / rdm4_ui_cut.py --export <dir>:
  potion29_<type>.png a bottle a type, potion29c_<name>.png a component) imported as T_RDM4_<key> and put in every map's UIArt; the
  components given theirs (a rolled potion takes its first type's bottle in the HUD, the families keep their like's picture as a
  fallback). Those not in the folder are said NOT DONE. Run after `potions`.
- `wards` (PR 23): SourceArt/list29/wards29.json on every map of the game (its "maps"):
  - the six families (Ward Rune, Twin Rune, Volatile Rune: set into a weapon or a set of armour; Ward Glyph, Twin Glyph, Volatile Glyph:
    bound to a learned spell), the Rune Blank and the twelve essences (one a type), each a component copied from its like (Frostleaf),
    weight 0, no tiers;
  - each family's recipe item ("<family> Recipe", teaching it, weight 0; the runes' the recipe_item picture, the glyphs' recipe_scroll)
    and its recipe: a blank and an essence, a Twin a second essence, a Volatile one of the potions' volatile herbs; the runes at the anvil,
    the glyphs at the librarian's table where the map has tables (bTables14), else at the anvil;
  - the generator's tables: Wards29Families, Wards29Essences (an essence's type), Wards29Blank, Wards29Recipes and the numbers (the range
    at tiers 1 and 30, the cap, the volatile raise, the finds' chances). The terrain's types, the anywhere types, the opposites and the
    volatile herbs are the potions' tables: run it after `potions` (it asserts them on each map).
  An earlier run's are taken out first, by name; each map is read back. Every one of them is out of every draw of the dungeons and towns
  by its name (CaveItemAllowed16, RecipeOfTier14), whatever their weights. Run order: after `979 potions` (the same chain).
- `wards_icons <dir>` (PR 23): the pictures of SourceArt/list29/art29_wards.json (rdm4_ui_gen.py / rdm4_ui_cut.py --export <dir>:
  ward29_<type>.png a rune stone a type, ward29c_<name>.png the blank and each essence) imported as T_RDM4_<key> and put in every map's
  UIArt; the blank and the essences given theirs (a rolled ward takes its first type's stone in the HUD, the families keep their like's
  picture as a fallback). Those not in the folder are said NOT DONE. Run after `wards`.
- `rewards` (PR 25, C++ RD/RDList29v.cpp: rd.Rewards29, rd.Rewards29Share): SourceArt/list29/rewards29.json on brokenspire (its "maps":
  the wilds are only there) as the generator's Rewards29 lines: the new things' worth by kind ("worth|potion=..,ward=..,..."), the
  terrain's and the tiers' factors ("mod|terrain=..,tier1=..,tier30=.."), and a line a source ("source|<quest|traveller|story|encounter|
  poi|place|contract>|share=..,replaces=gold|thing,keep=..,count=..,potions=..,wards=..,recipes=.."). It asserts the potions' and the
  wards' tables are on the map (it draws through their finds); saved, the map loaded again and its lines read back. Run order: after
  `979 potions` and `979 wards`; again after either.
- `lore` (PR 24): SourceArt/list29/lore29.json on every map of its "maps":
  - the books' kinds, items of kind Book (weight 0: drawn only by their own rules: the dungeons' shelves, the temples' alms shelf, the
    libraries, the stores; a book's name is "<kind>#<seed>"), their picture the json's (the first tome's where the map has none);
  - the generator's Lore29Books, Lore29Subjects, Lore29Text (each key's alternatives joined by "||") and Lore29Num;
  - where the map has role lines (brokenspire): the references, one RoleLines entry a role of the json's, its ExceptTown "lore29,Heaven"
    (the mark an earlier run's are taken out by; Heaven's people say none); each role checked against ERDTownRole.
  Each map is read back, then loaded again after its save and read back. It reads the potions' and the wards' tables (asserted on each
  map). Run order: after `979 potions` and `979 wards`, and after every stage that writes the role lines (`914 lines`, `882`, the cities'
  stages, `967 lines`), which would take the references out.
- `bluntclips` (PR 18): every hero's blunt clips (blender_numpy/blunt29_clips.py through tripo_build.py, one run a hero: its
  docstring) imported onto her skeleton and put on the blunt weapons' fits on random_dungeonmagic_level5 and every map of the game:
  - the clips: claude_ue5/SourceArt/list29/blunt29_clips/<tag>/ (the Warrior's, the Warlock's and the Mage's FBX as 855 and 918
    casts3 take theirs; the Rogue's, the Summoner's and the Martial Artist's GLB through Interchange at 24 a second, as their
    bodies came in) into /Game/RandomDungeon/Blunt29/Anims/<tag>/AS_<tag>_B29_<clip>, the root locked; the Rogue's and the
    Summoner's cloak hung in them (hero_rigs.hang_cloak); each clip's hit and keys from SourceArt/list29/blunt29_clips.json;
  - the fits: every blunt29 item's (a band's too) fit by her type: a mace, a hammer or a flail the one-handed set (B29_Smash,
    B29_Swing, B29_Thrust), a maul or a staff the two-handed set (B29_Smash2H, B29_Swing2H, B29_Thrust2H): its attacks, starts,
    ends (the follow-through held 0.15 s), hit times, its play rate again (979 blunt's rule) and its grip made again from her own
    reference pose where the clips hold it (855's two-handed hold: the frame's x along her thumb's way leaning 25 degrees toward
    the forearm, its y the fingers' way, at the palm point) and the weapon's measured frame (weapon_frames.json, kind "blunt");
  - the Mage's, the Summoner's and the Martial Artist's staff fits that 979 blunt deferred: the Warlock's fit of the item copied,
    her own flinch and death (her hero's first weapon with them), the two-handed set and her grip;
  - a hero with no clips in the json, a hero not on a map, a fit with no frame: said in the report.
  Run order: the six heroes' Blender runs first; then after 979 blunt (which copies the fits from their likes again: run bluntclips
  after every 979 blunt); then 858, 910, 905, 945 items and 979 types as for blunt (910 copies the fits into the bands).
C++ first (RDList29m.cpp: rd.Types29, rd.Types29Log; RDList29n.cpp: rd.Resist29, rd.Resist29Log; RDList29s.cpp: rd.Potions29;
RDList29t.cpp: rd.Wards29; RDList29u.cpp: rd.Lore29; RDList29v.cpp: rd.Rewards29).
- `balance` (PR 16): the balance check's ease, from SourceArt/list29/balance29.json's "trial" (written by 868 balance29: each hero against
  each sampled game tier's pack with list 29's damage switches off and on). A tier whose fights' summed length grew more than the trial's
  limit (1.25) is named; the share of her damage its resistances took is read from the lengths (s = 1 - 1 / ratio), and its kinds (the
  packs it fought) get a factor (1 - 1 / limit) / s, at least 0.1, on their positive Tier and HighTier resistances (the magic curve and
  the second magic; a body's Fixed shares and every weakness kept), the smallest where a kind was named at two tiers.
  - `979 balance` (dry, the default): the tiers named and each kind's factor printed; nothing written, no map touched.
  - `979 balance apply`: the factors into balance29.json's "ease" with "applied" true, then `resist` on every map (its kinds' Resists29
    eased, monster_resist29.json written again with "eased" in each reason). `resist` reads the ease while "applied" is true, so a later
    979 resist keeps it.
  - `979 balance undo`: "applied" false (the ease kept as a record), then `resist` on every map: the resistances as PR 15 made them.
  Then 868 balance29 again: the named tiers within the limit. Run order: after 979 resist and its chain (910, 935, 945 level copy the
  kinds' Resists29: run them after apply as after resist).
Args: [spells,types,resist,blunt,bluntclips,potions,potions_icons <dir>,wards,wards_icons <dir>,lore,rewards,balance [apply|undo]]
[<map> ...]   (no argument: spells,types on every map of the game; resist, blunt, bluntclips, potions, potions_icons, wards, wards_icons,
lore, rewards and balance only when named; blunt's and bluntclips' maps: random_dungeonmagic_level5 and the game's)"""
import os, sys, json, re, gc, unreal
MAPS = "/Game/RandomDungeon/Maps/"
GAME_MAPS = ["brokenspire", "mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "bunkers", "martial_arts"]
MENU = "mistward_castle_select"
SA = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary
ARGS = sys.argv[1:]
LEVEL5 = "random_dungeonmagic_level5"          # (979 blunt: the weapons table's own level besides the game's maps)
PARTS = [p for a in ARGS if a not in GAME_MAPS and a != LEVEL5 for p in a.split(",") if p] or ["spells", "types"]
ONLY = [a for a in ARGS if a in GAME_MAPS] or GAME_MAPS
# (979 potions_icons <dir>: the folder is the argument after it, not a part)
POTION_DIR = next((ARGS[i + 1] for i, a in enumerate(ARGS) if "potions_icons" in a.split(",") and i + 1 < len(ARGS)), None)
if POTION_DIR: PARTS = [p for p in PARTS if p != POTION_DIR]
# (979 balance apply / undo: words of the balance part)
BAL_APPLY, BAL_UNDO = "apply" in PARTS, "undo" in PARTS
PARTS = [p for p in PARTS if p not in ("apply", "undo")]
# (979 wards_icons <dir>: likewise)
WARD_DIR = next((ARGS[i + 1] for i, a in enumerate(ARGS) if "wards_icons" in a.split(",") and i + 1 < len(ARGS)), None)
if WARD_DIR: PARTS = [p for p in PARTS if p != WARD_DIR]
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


def own34():
    """the bunkers' weapons whose name would say another type (SourceArt/list34/bunker_loot34.json's types: a Fire Axe slashes)"""
    f = os.path.join(SA, "list34", "bunker_loot34.json")
    return json.load(open(f, encoding="utf-8")).get("types", {}) if os.path.exists(f) else {}


OWN34 = own34()


def weapon_type(w, spell_types):
    """(type name or None, why) of a weapon def; spell_types: the map's spells' types by index"""
    if w.get_editor_property("spell") and 0 <= int(w.get_editor_property("spell_index")) < len(spell_types):
        t = spell_types[int(w.get_editor_property("spell_index"))]
        if t: return t, "its spell"
        if w.get_editor_property("bolt_mesh") is None: return None, "its spell hurts nothing"
    n34 = str(w.get_editor_property("name"))
    for q in QUALITIES:
        if n34.startswith(q): n34 = n34[len(q):]; break
    if n34 in OWN34: return OWN34[n34], "the bunkers' own"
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


def own32():
    """the kinds of the list of 2026-12-25 (SourceArt/list32/*_game.json): their types and resistances are their own rows' (985 wrote them), by name"""
    out = {}; d = os.path.join(SA, "list32")
    for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if f.endswith("_game.json"):
            j = json.load(open(os.path.join(d, f), encoding="utf-8"))
            for k in j.get("kinds", []): out[k["name"]] = (k["blow"], (k.get("shot") or (j.get("shot") if k.get("car") else None) or {}).get("type"), k.get("resists", []))
    # (the list of 2026-12-28: the bunkers' own, 988 vehicles and foes)
    for f in ("bunker_cars34.json", "bunker_foes34.json"):
        p = os.path.join(SA, "list34", f)
        if not os.path.exists(p): continue
        j = json.load(open(p, encoding="utf-8"))
        for k in j.get("kinds", []): out[k["name"]] = (k["blow"], (k.get("shot") or (j.get("shot") if k.get("car") else None) or {}).get("type"), k.get("resists", []))
    return out


class Own32(dict):
    """a kind's looks (Raider_Axe32_1, Dino_Allosaurus32_B) are found under the kind's own name"""
    def base(self, n): return n if dict.__contains__(self, n) else n.rsplit("_", 1)[0]
    def __contains__(self, n): return dict.__contains__(self, self.base(n))
    def __getitem__(self, n): return dict.__getitem__(self, self.base(n))


OWN32 = Own32(own32())


def monster_types(d):
    """(blow, shot, beam, why) of a monster def"""
    n = str(d.get_editor_property("name"))
    if n in OWN32: return OWN32[n][0], OWN32[n][1], None, "985"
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


# ---------------------------------------------------------------- resist (PR 15)
ARMOUR_JSON = os.path.join(SA, "list29", "armour_resist29.json")
MONRES_JSON = os.path.join(SA, "list29", "monster_resist29.json")
PHYS = ["Slash", "Pierce", "Blunt"]
MAGIC = [t for t in TYPES if t not in PHYS]
QUALITIES = [q + " " for q in T25["qualities"]]          # (910's copies' words; 945's bands are the same)
# (written when the json is missing: the same table as SourceArt/list29/armour_resist29.json's first version)
ARMOUR_DEFAULT = {
    "_doc": "The list of 2026-12-17's PR 15: each armour set's resistance to slash, pierce and blunt by its kind and the game's tier "
            "(979 resist). See the committed file's _doc.",
    "tiers": 30, "cap": 0.75, "her_weak_cap": 0.75,
    "kinds": {"plate": {"slash": [0.20, 0.70], "pierce": [0.10, 0.45], "blunt": [0.05, 0.20], "curve": 1.0},
              "chain": {"slash": [0.20, 0.60], "pierce": [0.25, 0.60], "blunt": [0.03, 0.12], "curve": 1.0},
              "scale": {"slash": [0.20, 0.60], "pierce": [0.15, 0.55], "blunt": [0.05, 0.20], "curve": 1.0},
              "leather": {"slash": [0.05, 0.30], "pierce": [0.05, 0.25], "blunt": [0.10, 0.40], "curve": 1.0},
              "padded": {"slash": [0.05, 0.25], "pierce": [0.10, 0.30], "blunt": [0.15, 0.50], "curve": 1.0}},
    "type_kinds": {"full plate": "plate", "heavy": "plate", "partial": "plate", "medium": "scale", "light": "leather", "orc": "leather"},
    "sets": {}, "items": {}}
# (a monster's look: its nature by its name's words, or by name; its body)
FIRE_WORDS = ("fire", "flame", "ember", "magma", "lava", "infernal", "cinder", "pyre", "ash", "blaze", "molten")
ICE_WORDS = ("ice", "frost", "frozen", "snow", "glacial", "glacier", "rime", "yeti", "winter", "frigid")
NATURE_WORDS = {"demon": ("daemon", "demon", "devil", "imp", "infernal", "fiend", "hell"),
                "undead": ("skeleton", "zombie", "drowned", "lich", "ghoul", "ghost", "wraith", "undead", "mummy", "revenant", "vampire", "bone"),
                "machine": ("robot", "mech", "golem", "colossus", "drone", "tank", "turret", "automaton", "engine", "scrap")}
NATURE_NAMES = {"Hunter": "demon", "Horned": "demon", "Drinker": "undead", "Chicken": "undead", "Half_Creature_04": "undead",
                "Half_Creature_05": "undead", "Kratos_Flamer": "machine", "Kratos_Gunner": "machine", "Scrap_Mutant": None,
                "Flayed_Mechanic": None}          # (a mutant and a man with an axe, not machines: "scrap", "mech" in their names)
SECOND = {"demon": ["Fire", "Shadow"], "undead": ["Necrotic", "Cold"], "machine": ["Lightning", "Force"]}
BODY_WORDS = {"skeleton": ("skeleton",), "shell": ("shell", "shellclaw", "bug", "pangolin", "insect", "crab", "beetle", "scorpion", "chitin")}
BODY = {"skeleton": [("Pierce", 0.30, "bones: a point passes between them"), ("Blunt", -0.30, "bones shatter under a blow")],
        "metal": [("Slash", 0.20, "a metal body turns an edge"), ("Pierce", 0.20, "a metal body turns a point")],
        "shell": [("Slash", 0.20, "a shell turns an edge"), ("Blunt", -0.20, "a shell cracks under a blow")]}
NATURE_WEAK = {"undead": [("Radiant", -0.25, "the dead fear the light")], "demon": [("Radiant", -0.25, "a demon burns in holy light")]}
# (the contracts' beasts, contracts15.json: what their words' weakness takes)
CONTRACT_TYPES = {"The Gloamhound": ("Pierce", "an old spear wound never closed: a point finds it"),
                  "Old Quillmaw": ("Pierce", "its belly is soft under the scales: a point between them"),
                  "The Bog Troll of the Mere": ("Slash", "fresh cuts do not close on it"),
                  "Silkwidow": ("Slash", "its joints are thin: a blade takes the legs"),
                  "Redclaw": ("Slash", "its neck is open when it leaps: a blade across it"),
                  "The Carrion King": ("Blunt", "its shell is cracked: a blow breaks it open")}
# (the C++ fallback's keywords, RDL29nWordsType, for a beast not in the table: the same order and forms. Matched on whole
#  words only ("ice" not in "slice", "cut" not in "execute", "fall" not in "fallen"); a keyword's inflections are listed,
#  no prefix match: (keyword, type, its forms). A form of several words matches the same words in a row.)
WORD_TYPES = [("fire", "Fire", ("fire", "fires")), ("flame", "Fire", ("flame", "flames")),
              ("burn", "Fire", ("burn", "burns", "burned", "burnt", "burning")),
              ("frost", "Cold", ("frost",)), ("cold", "Cold", ("cold",)), ("ice", "Cold", ("ice",)),
              ("lightning", "Lightning", ("lightning",)), ("storm", "Lightning", ("storm", "storms")),
              ("silver", "Radiant", ("silver", "silvered")), ("holy", "Radiant", ("holy",)),
              ("crack", "Blunt", ("crack", "cracks", "cracked", "cracking")), ("crush", "Blunt", ("crush", "crushes", "crushed", "crushing")),
              ("shell", "Blunt", ("shell", "shells")), ("fall", "Blunt", ("fall", "falls")),
              ("spear", "Pierce", ("spear", "spears")), ("stab", "Pierce", ("stab", "stabs", "stabbed", "stabbing")),
              ("thrust", "Pierce", ("thrust", "thrusts", "thrusting")), ("pierc", "Pierce", ("pierce", "pierces", "pierced", "piercing")),
              ("arrow", "Pierce", ("arrow", "arrows")), ("belly", "Pierce", ("belly", "bellies")),
              ("cut", "Slash", ("cut", "cuts", "cutting")), ("slash", "Slash", ("slash", "slashes", "slashed", "slashing")),
              ("blade", "Slash", ("blade", "blades")), ("joint", "Slash", ("joint", "joints")), ("neck", "Slash", ("neck", "necks"))]
MONRES = {}          # (kind -> its entry for the json, the same on every map)
RES_FAIL = []
BAL29_JSON = os.path.join(SA, "list29", "balance29.json")


def ease29():
    """979 balance apply's ease (kind -> factor on its positive Tier and HighTier shares), while balance29.json has applied true"""
    if not os.path.exists(BAL29_JSON): return {}
    J = json.load(open(BAL29_JSON, encoding="utf-8"))
    return {k: float(v["factor"]) for k, v in J.get("ease", {}).items()} if J.get("applied") else {}


EASE29 = ease29()


def norm(s): return str(s).replace("\u2019", "'").strip()


def armour_table():
    """armour_resist29.json: read, or written with the defaults when missing; checked (no share over the cap)"""
    if not os.path.exists(ARMOUR_JSON):
        J = dict(ARMOUR_DEFAULT)
        J["bands"] = {m: [b + 1, b + 5] for m, (b, _) in T25["maps"].items() if m not in ("brokenspire",)}
        open(ARMOUR_JSON, "w", encoding="utf-8", newline="\r\n").write(json.dumps(J, indent=1, ensure_ascii=False) + "\n")
        REPORT.append(f"979 resist: wrote {ARMOUR_JSON}")
    J = json.load(open(ARMOUR_JSON, encoding="utf-8"))
    for k, v in J["kinds"].items():
        for t in ("slash", "pierce", "blunt"):
            lo, hi = v[t]
            if max(lo, hi) > J["cap"] + 1e-6 or min(lo, hi) < -0.5: RES_FAIL.append(f"armour {k} {t} {lo}..{hi} beyond the caps")
    return J


AJ = None
TITLE_KEY = {}
CAVE_LIKE = {}


def load_armour_refs():
    """the user's sets' titles -> keys (summoner3/armour.json), the caves' armour -> its like (caves/treasure16.json)"""
    global AJ
    AJ = armour_table()
    for s in json.load(open(os.path.join(SA, "summoner3", "armour.json"), encoding="utf-8"))["sets"]: TITLE_KEY[norm(s["title"])] = s["key"]
    def walk(x):
        if isinstance(x, dict):
            for a in x.get("armour", []) if isinstance(x.get("armour"), list) else []:
                if isinstance(a, dict) and a.get("name") and a.get("like"): CAVE_LIKE[norm(a["name"])] = norm(a["like"])
            for v in x.values(): walk(v)
        elif isinstance(x, list):
            for v in x: walk(v)
    p = os.path.join(SA, "caves", "treasure16.json")
    if os.path.exists(p): walk(json.load(open(p, encoding="utf-8")))


def armour_kind(name, armour_type, depth=0):
    """(kind, how) of an armour item by its name"""
    base = norm(name)
    for q in QUALITIES:
        if base.startswith(q): base = base[len(q):]; break
    items = {norm(k): v for k, v in AJ.get("items", {}).items()}
    if base in items: return items[base]["kind"], "items"
    key = TITLE_KEY.get(base)
    if key and key in AJ.get("sets", {}): return AJ["sets"][key]["kind"], "sets"
    if base in CAVE_LIKE and depth < 3: return armour_kind(CAVE_LIKE[base], armour_type, depth + 1)[0], "like"
    at = str(armour_type).lower()
    for w, k in AJ["type_kinds"].items():
        if w in at: return k, "type"
    return "leather", "default"


def nature_of(n):
    """(nature or None, body or None) of a monster kind by its name"""
    ws = words(n)
    nat = NATURE_NAMES.get(n, "")
    if nat == "":
        nat = next((k for k, keys in NATURE_WORDS.items() if any(w.startswith(x) for w in ws for x in keys)), None)
    body = next((k for k, keys in BODY_WORDS.items() if any(w.startswith(x) for w in ws for x in keys)), None)
    if body is None and nat == "machine": body = "metal"
    return nat, body


def monster_resists(d):
    """(nature, body, [(type, share, rule, why)]) of a monster def, by the plan's rules"""
    n = str(d.get_editor_property("name")); ws = words(n)
    if n in OWN32: return None, None, [(r[0], float(r[1]), r[2], r[3]) for r in OWN32[n][2]]
    ents = []; tiered = set()
    def add(t, s, rule, why):
        if rule != "Fixed":
            if t in tiered: return
            tiered.add(t)
        ents.append((t, float(s), rule, why))
    for which, prop in (("blow", "blow_type"), ("shot", "shot_type"), ("beam", "beam_type")):
        t = tname(d.get_editor_property(prop))
        if t in MAGIC: add(t, 1.0, "Tier", f"its {which} deals {t.lower()}")
    if any(w.startswith(x) for w in ws for x in FIRE_WORDS): add("Fire", 1.0, "Tier", "a fire kind by its name")
    if any(w.startswith(x) for w in ws for x in ICE_WORDS): add("Cold", 1.0, "Tier", "an ice kind by its name")
    nat, body = nature_of(n)
    for t in SECOND.get(nat, []): add(t, 1.0, "HighTier", f"a {nat}: its second magic at tiers 25-30")
    for t, s, why in BODY.get(body, []): add(t, s, "Fixed", why)
    for t, s, why in NATURE_WEAK.get(nat, []): add(t, s, "Fixed", why)
    # (PR 16: 979 balance apply's ease on its magic resistances, a body's nature and every weakness kept)
    f = EASE29.get(n)
    if f is not None and f < 1.0:
        ents = [(t, round(s * f, 3), rule, f"{why} (eased x{f:.2f} by 979 balance)") if rule != "Fixed" and s > 0 else (t, s, rule, why)
                for t, s, rule, why in ents]
    return nat, body, ents


def contract_type(name, weak):
    if name in CONTRACT_TYPES: return CONTRACT_TYPES[name]
    ws = re.findall(r"[a-z]+", str(weak).lower())          # (whole words: letters only, as RDL29nWordsType splits them)
    def has(form):
        fw = form.split()
        return any(ws[i:i + len(fw)] == fw for i in range(len(ws) - len(fw) + 1))
    return next(((t, f"keyword '{w}'") for w, t, forms in WORD_TYPES if any(has(f) for f in forms)), (None, "no keyword"))


def resist(g):
    lo, hi, high = 0.1, 0.75, 25
    g.set_editor_property("resist29_cap", float(AJ["cap"])); g.set_editor_property("resist29_her_weak_cap", float(AJ.get("her_weak_cap", 0.75)))
    g.set_editor_property("resist29_weak_cap", 0.5)
    g.set_editor_property("resist29_tier_lo", lo); g.set_editor_property("resist29_tier_hi", hi); g.set_editor_property("resist29_high_from", high)
    # the armour's kinds
    rows = []
    for k, v in AJ["kinds"].items():
        r = unreal.RDArmourResist29(); r.set_editor_property("kind", k)
        for t in ("slash", "pierce", "blunt"):
            r.set_editor_property(t + "1", float(v[t][0])); r.set_editor_property(t + "30", float(v[t][1]))
        r.set_editor_property("curve", float(v.get("curve", 1.0)))
        rows.append(r)
    g.set_editor_property("armour_resist29", rows)
    # every armour item's kind
    kinds = {}; how = {}
    for it in g.get_editor_property("items"):
        if it.get_editor_property("kind") != unreal.RDItemKind.ARMOUR: continue
        k, h = armour_kind(str(it.get_editor_property("name")), it.get_editor_property("armour_type"))
        kinds[unreal.Name(str(it.get_editor_property("name")))] = unreal.Name(k); how[h] = how.get(h, 0) + 1
    g.set_editor_property("armour_kinds29", kinds)
    # the monsters
    mons = list(g.get_editor_property("monsters")); nres = 0
    for d in mons:
        nat, body, ents = monster_resists(d)
        out = []
        for t, s, rule, why in ents:
            e = unreal.RDResist29(); e.set_editor_property("type", T(t)); e.set_editor_property("share", s)
            e.set_editor_property("rule", {"Fixed": unreal.RDResistRule29.FIXED, "Tier": unreal.RDResistRule29.TIER, "HighTier": unreal.RDResistRule29.HIGH_TIER}[rule])
            out.append(e)
        d.set_editor_property("resists29", out); nres += 1 if out else 0
        nm = str(d.get_editor_property("name"))
        MONRES[nm] = {"name": nm, "nature": nat, "body": body,
                      "resists": [{"type": t, "share": s, "rule": rule, "why": why} for t, s, rule, why in ents]}
    g.set_editor_property("monsters", mons)
    # the contracts' beasts
    cw = {}
    cj = os.path.join(SA, "wilderness", "contracts15.json")
    if os.path.exists(cj):
        for b in json.load(open(cj, encoding="utf-8")).get("beasts", []):
            t, _ = contract_type(b["name"], b.get("weakness", ""))
            if t: cw[b["name"]] = T(t)
    g.set_editor_property("contract_weak_types29", cw)
    # read back: what the map holds now, and the caps
    over = []
    for tier in (1, 10, 20, 25, 30):
        for l in g.get_resist29_table(tier):
            f = str(l).split("|")
            if f[0] == "armour" and max(float(x) for x in f[2:5]) > AJ["cap"] + 1e-4: over.append(f"t{tier} {l}")
            if f[0] == "monster" and (float(f[3]) > AJ["cap"] + 1e-4 or float(f[4]) > 0.5 + 1e-4): over.append(f"t{tier} {l}")
    RES_FAIL.extend(over)
    back = (len(g.get_editor_property("armour_resist29")), len(g.get_editor_property("armour_kinds29")),
            sum(1 for d in g.get_editor_property("monsters") if len(d.get_editor_property("resists29")) > 0))
    return f"armour kinds {back[0]}, items {back[1]} ({how}), monster kinds with resistances {back[2]}/{len(mons)}, contracts {len(cw)}, over the caps {over[:10]}"


def write_monres():
    """monster_resist29.json: every kind's resistances and their reasons (the maps' union), one kind a line. Merged: the kinds
    and contracts worked out now replace theirs by name, every other the file holds is kept (979 resist <map> sees only its maps)"""
    contracts = []
    cj = os.path.join(SA, "wilderness", "contracts15.json")
    if os.path.exists(cj):
        for b in json.load(open(cj, encoding="utf-8")).get("beasts", []):
            t, why = contract_type(b["name"], b.get("weakness", ""))
            contracts.append({"name": b["name"], "kind": b.get("kind"), "weakness": b.get("weakness"), "type": t, "why": why})
    old_ms, old_cs = [], []
    if os.path.exists(MONRES_JSON):
        try:
            old = json.load(open(MONRES_JSON, encoding="utf-8"))
            old_ms, old_cs = list(old.get("monsters", [])), list(old.get("contracts", []))
        except ValueError as e:
            RES_FAIL.append(f"{MONRES_JSON} unreadable, not written: {e}")
            return
    allm = {m["name"]: m for m in old_ms}
    m_new = sum(1 for k in MONRES if k not in allm); m_kept = sum(1 for k in allm if k not in MONRES)
    allm.update(MONRES)
    ms = [allm[k] for k in sorted(allm)]
    now_c = {c["name"]: c for c in contracts}
    c_kept = [c for c in old_cs if c["name"] not in now_c]
    seen = set(); merged_c = []
    for c in old_cs:          # (the file's order, each replaced by its new entry; the new ones after)
        if c["name"] in seen: continue
        seen.add(c["name"]); merged_c.append(now_c.get(c["name"], c))
    merged_c += [c for c in contracts if c["name"] not in seen]
    contracts = merged_c
    head = {"_doc": "The list of 2026-12-17's PR 15 (docs/improvements29_plan.md): each monster kind's resistances (share > 0) and weaknesses "
                    "(share < 0) by type, written by 979 resist onto FRDMonsterDef::Resists29 on every map of the game. rule Tier: the "
                    "curve from 10 % at the game's tier 1 to 75 % at tier 30, times share; HighTier: the same from tier 25 (the second "
                    "magic by its look); Fixed: share at every tier (a body's nature). A type's resistances are summed and capped at "
                    "75 %, its weaknesses at 50 %, applied after the cap. contracts: the contracts' beasts' weakness's type (their 75 % "
                    "of contracts15.json, now of that type).",
            "curve": {"lo": 0.1, "hi": 0.75, "high_from": 25, "cap": 0.75, "weak_cap": 0.5}}
    lines = ["{"] + [f' {json.dumps(k)}: {json.dumps(v, ensure_ascii=False)},' for k, v in head.items()]
    lines.append(' "monsters": [')
    lines += [f"  {json.dumps(m, ensure_ascii=False)}" + ("," if i < len(ms) - 1 else "") for i, m in enumerate(ms)]
    lines.append(" ],")
    lines.append(' "contracts": [')
    lines += [f"  {json.dumps(c, ensure_ascii=False)}" + ("," if i < len(contracts) - 1 else "") for i, c in enumerate(contracts)]
    lines.append(" ]")
    lines.append("}")
    out = "\r\n".join(lines) + "\r\n"
    json.loads(out)
    open(MONRES_JSON, "wb").write(out.encode("utf-8"))
    REPORT.append(f"979 resist: {MONRES_JSON}: {len(MONRES)} kinds updated ({m_new} new), {m_kept} kept from other maps, {len(ms)} in all; "
                  f"{len(now_c)} contracts updated, {len(c_kept)} kept, {len(contracts)} in all")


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


sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "blender_numpy"))
import blunt_profile30 as BP30                                 # noqa: E402
_P30 = os.path.join(SA, "list30", "blunt_profile30.json")
PROFILE30 = json.load(open(_P30, encoding="utf-8")) if os.path.exists(_P30) else {}


def blunt_frame(ns, P, share, mesh_name=None):
    """a blunt weapon's frame as 854's are read (its mesh's space, cm): the long axis the vertices' principal one; the head the end
    beyond the handle's run (PR 9 of list 30: blunt_profile30.py); the origin where the hand closes, `share` of the length up from the other end (the butt), on the handle's
    middle line there; x toward the head, y the head's spread across the axis (a hammer's face to its back), z square to both. Also the
    handle's two sizes across at the hand (792's rule: a handle is under 7.5 cm and not flat)"""
    c, (a, b, z) = ns["pca"](P)
    dot, sub, add, mul, norm, cross = ns["dot"], ns["sub"], ns["add"], ns["mul"], ns["norm"], ns["cross"]
    t = [dot(sub(q, c), a) for q in P]; t0, t1 = min(t), max(t)
    # (the list of 2026-12-19, PR 9: the head by the profile along the axis (blender_numpy/blunt_profile30.py, shared with the offline
    # measure): the handle the longest run of slices under 7.5 cm, the head the end beyond it. The old rule (the end wider over its
    # last 10 cm) took the Troll's Maul's pommel for its head and she held it by the head. A mesh the rule cannot read, or a haft
    # thicker than 7.5 cm at the hand, stops the stage unless SourceArt/list30/blunt_profile30.json's overrides name it)
    ov = (PROFILE30.get("overrides") or {}).get(mesh_name, {}) if mesh_name else {}
    pr = BP30.profile(P, c, (a, b, z), share, ov.get("head"))
    if "head_hi" not in pr: raise RuntimeError(f"979 blunt: {mesh_name}: {pr.get('why')}; give it an override in blunt_profile30.json")
    allow = float(ov.get("handle_max_cm", BP30.HANDLE_CM))
    if pr.get("grip_width_cm") is None or pr["grip_width_cm"] >= allow:
        raise RuntimeError(f"979 blunt: {mesh_name}: the handle at the hand {pr.get('grip_width_cm')} cm (over {allow}); its slices {pr['slices']}")
    head_hi = pr["head_hi"]
    X = a if head_hi else mul(a, -1.0)
    L = t1 - t0
    tg = pr["grip_t"]
    # (the haft's middle line and sizes from its own vertices: a haft's long faces leave slices with none, so the window round the hand
    # grows within the handle's run until it holds a ring; all of P's mean put the maul's origin toward its head)
    rlo, rhi = t0 + pr["handle_cm"][0], t0 + pr["handle_cm"][1]; win = 2.0; near = []
    while win <= 64.0:
        near = [q for q, tt in zip(P, t) if abs(tt - tg) < win and rlo - 0.5 <= tt <= rhi + 0.5]
        if len(near) >= 6: break
        win *= 2.0
    near = near or P
    ctr = ns["mean"](near)
    origin = add(c, add(mul(a, tg), add(mul(b, dot(sub(ctr, c), b)), mul(z, dot(sub(ctr, c), z)))))
    sizes = [max(dot(sub(q, c), b) for q in near) - min(dot(sub(q, c), b) for q in near), max(dot(sub(q, c), z) for q in near) - min(dot(sub(q, c), z) for q in near)]
    H = [sub(q, c) for q, tt in zip(P, t) if (tt > t1 - 12.0 if head_hi else tt < t0 + 12.0)]
    Hc = [sub(h, mul(a, dot(h, a))) for h in H]
    _, (hb, _, _) = ns["pca"]([tuple(h) for h in Hc]) if len(Hc) >= 3 else (None, (b, None, None))
    Y = norm(sub(hb, mul(X, dot(hb, X)))); Z = norm(cross(X, Y)); Y = norm(cross(Z, X))
    return {"origin": origin, "x": X, "y": Y, "z": Z, "length": L, "handle_size": sizes, "grip_share": pr["grip_from_butt"],
            "head30": pr.get("head_from"), "handle_run30": pr.get("handle_cm")}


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
            fr = blunt_frame(ns, P, float(B["grip_share"][w["type"]]), path.rsplit("/", 1)[-1])
        rec = {"mesh": path, "verts": len(P), "kind": "blunt", "type": w["type"]}
        for kk, v in fr.items(): rec[kk] = rnd(v)
        frames["weapons"][k] = rec; out[w["name"]] = (mesh, rec)
        hs = rec.get("handle_size") or [0, 0]
        REPORT.append(f"979 blunt frame {w['name']:26s} {w['type']:6s} {len(P):6d} verts, {rec['length']:.0f} cm | origin {rnd(list(fr['origin']))} x {rnd(list(fr['x']))} "
                      f"y {rnd(list(fr['y']))} | the handle at the hand {hs[0]:.1f} x {hs[1]:.1f} cm" + (" (NOT a handle by 792's rule)" if max(hs) >= 7.5 else "")
                      + (f" | head by {rec.get('head30')}, run {rec.get('handle_run30')} cm, grip {rec.get('grip_share')} up" if rec.get('head30') else ""))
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


# ---------------------------------------------------------------- PR 22: resistance potions
PJ = json.load(open(os.path.join(SA, "list29", "potions29.json"), encoding="utf-8")) if ("potions" in PARTS or "potions_icons" in PARTS or "wards" in PARTS) else None
PA = json.load(open(os.path.join(SA, "list29", "art29_potions.json"), encoding="utf-8")) if "potions_icons" in PARTS else None


def potion_names():
    fams = [f["name"] for f in PJ["families"]]
    typed = [c["name"] for c in PJ["components"]]
    vol = [v["name"] for v in PJ["volatile"]]
    recs = [f + PJ["recipe_item"]["suffix"] for f in fams]
    return fams, typed, vol, recs


def potions(g):
    fams, typed, vol, recs = potion_names()
    mine = set(fams) | set(typed) | set(vol) | set(recs)
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine]
    by = {str(i.get_editor_property("name")): i for i in its}
    def first_of(kind): return next((i for i in its if i.get_editor_property("kind") == kind), None)
    fb = {"heal": first_of(unreal.RDItemKind.HEALING), "comp": first_of(unreal.RDItemKind.COMPONENT)}
    borrowed = []
    def copy_of(like, fallback, what):
        src = by.get(like)
        if src is None: src = fb[fallback]; borrowed.append(f"{what} (no {like})")
        assert src is not None, ("979 potions: no item like", like, "nor any of its kind on this map")
        d = unreal.RDItemDef(); d.import_text(src.export_text()); return d
    def plain(d, name, kind, looks, seconds=0.0):
        for fld, v in (("name", name), ("kind", kind), ("amount", 0.0), ("seconds", float(seconds)), ("weight", 0.0), ("tiers", []),
                       ("looks", looks), ("buff_kind", unreal.Name("None")), ("buff_amount", 0.0), ("buff_seconds", 0.0),
                       ("teaches", unreal.Name("None")), ("spell", unreal.Name("None"))):
            d.set_editor_property(fld, v)
        return d
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    added = []
    for F in PJ["families"]:
        added.append(plain(copy_of(F["like"], "heal", F["name"]), F["name"], unreal.RDItemKind.HEALING, F["looks"], PJ["seconds"]))
    for X in PJ["components"] + PJ["volatile"]:
        d = plain(copy_of(X["like"], "comp", X["name"]), X["name"], unreal.RDItemKind.COMPONENT, X["looks"])
        k = "potion29c_" + X["name"].lower().replace(" ", "_")
        if k in art: d.set_editor_property("icon", unreal.Name(k))
        added.append(d)
    RI = PJ["recipe_item"]
    for f in fams:
        r = unreal.RDItemDef()
        for fld, v in (("name", f + RI["suffix"]), ("kind", unreal.RDItemKind.RECIPE), ("amount", 0.0), ("seconds", 0.0), ("weight", float(RI["weight"])),
                       ("tiers", []), ("icon", unreal.Name(RI["icon"])), ("teaches", unreal.Name(f)), ("looks", f"a recipe for the {f.lower()}: brewed at an alchemist's table")):
            r.set_editor_property(fld, v)
        added.append(r)
    g.set_editor_property("items", its + added)
    # (the recipes: an earlier run's taken out; parts of any component, the volatile ones apart)
    recs_ = [r for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) not in set(fams)]
    for X in PJ["recipes"]:
        rc = unreal.RDRecipe(); rc.set_editor_property("item", unreal.Name(X["item"])); rc.set_editor_property("tier", 0); rc.set_editor_property("station", unreal.Name("None"))
        ps = []
        for lb, any_of, n in X["parts"]:
            names = typed if any_of == "@components" else vol if any_of == "@volatile" else list(any_of)
            pt = unreal.RDRecipePart(); pt.set_editor_property("label", lb); pt.set_editor_property("any_of", [unreal.Name(a) for a in names]); pt.set_editor_property("count", int(n))
            ps.append(pt)
        rc.set_editor_property("parts", ps); recs_.append(rc)
    g.set_editor_property("recipes", recs_)
    # (the generator's tables)
    terrain = {}
    for ty, biomes in PJ["terrain"].items():
        for b in biomes: terrain.setdefault(b, []).append(ty)
    comps = {c["name"]: c["type"] for c in PJ["components"]}
    comps.update({v["name"]: "volatile" for v in PJ["volatile"]})
    fd = PJ["finds"]; rg = PJ["range"]
    for fld, v in (("potions29_families", [unreal.Name(f) for f in fams]), ("potions29_components", comps),
                   ("potions29_volatile_biomes", {v["name"]: ";".join(v["biomes"]) for v in PJ["volatile"]}),
                   ("potions29_recipes", [unreal.Name(r) for r in recs]), ("potions29_terrain", {b: ",".join(t) for b, t in terrain.items()}),
                   ("potions29_anywhere", ",".join(PJ["anywhere"])), ("potions29_opposite", dict(PJ["opposite"])),
                   ("potions29_lo1", float(rg["lo"][0])), ("potions29_lo30", float(rg["lo"][1])), ("potions29_hi1", float(rg["hi"][0])), ("potions29_hi30", float(rg["hi"][1])),
                   ("potions29_cap", float(PJ["cap"])), ("potions29_volatile_raise", float(PJ["volatile_raise"])), ("potions29_seconds", float(PJ["seconds"])),
                   ("potions29_box_chance", float(fd["box_chance"])), ("potions29_box_potion", float(fd["box_potion"])), ("potions29_recipe_chance", float(fd["recipe_chance"])),
                   ("potions29_herb_chance", float(fd["herb_chance"])), ("potions29_biome_bias", float(fd["biome_bias"])), ("potions29_volatile_bias", float(fd["volatile_bias"])),
                   ("potions29_family_weights", unreal.Vector(*[float(x) for x in fd["family_weights"]]))):
        g.set_editor_property(fld, v)
    # (read back)
    have = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}
    lost = sorted(n for n in mine if n not in have)
    rk = [str(r.get_editor_property("item")) for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) in set(fams)]
    assert not lost and sorted(rk) == sorted(fams), ("979 potions: read back", lost, rk)
    assert len(g.get_editor_property("potions29_components")) == len(comps) and len(g.get_editor_property("potions29_terrain")) == len(terrain)
    return (f"{len(fams)} families, {len(typed)} components, {len(vol)} volatile, {len(recs)} recipe items and recipes, {len(terrain)} biomes' terrain"
            + (f"; copied from another of their kind: {borrowed}" if borrowed else ""))


def potions_icons(folder):
    assert folder and os.path.isdir(folder), ("979 potions_icons <dir>: the folder of rdm4_ui_cut.py --export's pictures", folder)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from ui_tex import ui_texture
    keys = sorted({e["name"] for e in PA["elements"]})
    tex = {k: ui_texture(os.path.join(folder, f"{k}.png"), "/Game/RandomDungeon/UI", f"T_RDM4_{k}") for k in keys if os.path.exists(os.path.join(folder, f"{k}.png"))}
    not_done = [k for k in keys if k not in tex]
    def fn(g):
        ua = g.get_editor_property("ui_art")
        for k, t in tex.items():
            a = unreal.RDUIArt(); a.set_editor_property("texture", t)
            a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1))
            ua[unreal.Name(k)] = a
        g.set_editor_property("ui_art", ua)
        its = list(g.get_editor_property("items")); n = 0
        for i in its:
            k = PA["icons"].get(str(i.get_editor_property("name")))
            if k and k in tex: i.set_editor_property("icon", unreal.Name(k)); n += 1
        g.set_editor_property("items", its)
        return f"{len(tex)} pictures, {n} components given theirs"
    each(fn, "potions_icons", [m for m in ONLY if m in PJ["maps"]])
    REPORT.append("979 potions_icons: " + (f"NOT DONE for {len(not_done)}: {', '.join(not_done)}" if not_done else f"all {len(keys)} pictures"))

# ---------------------------------------------------------------- bluntclips: the list of 2026-12-17, PR 18
BC_HEROES = {"Warrior": "Warrior3", "Warlock": "DarkCaster", "Rogue": "Rogue", "Mage": "Caster", "Summoner": "Summoner4", "MartialArtist": "MartialArtist"}
BC_GLB = ("Rogue", "Summoner4", "MartialArtist")          # (bodies that came in through the GLB: 917, 918)
BC_CLOAK = ("Rogue", "Summoner4")
BC_SET = {"1H": ["B29_Smash", "B29_Swing", "B29_Thrust"], "2H": ["B29_Smash2H", "B29_Swing2H", "B29_Thrust2H"]}
BC_AD = "/Game/RandomDungeon/Blunt29/Anims"
BC_DIR = os.path.join(SA, "list29", "blunt29_clips")
BC_JSON = os.path.join(SA, "list29", "blunt29_clips.json")
BC_HOLD = 0.15                                             # (seconds of the held follow-through played before the game blends to her idle)
APE = unreal.AnimPoseExtensions


def bc_skeleton(ch):
    m = unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{ch}") if eal.does_asset_exist(f"/Game/JRPG/Character/SK_JRPG_{ch}") else None
    sk = m.get_editor_property("skeleton") if m else None
    return sk.get_path_name().split(".")[0] if sk else f"/Game/JRPG/Character/SK_JRPG_{ch}_Skeleton"


def bc_import_glb(src, skel_path, tmp, pipe_name, fps=24):
    """918's import_clips: the GLB's clips onto an existing skeleton (Interchange, animations only, at the clips' own rate)"""
    at = unreal.AssetToolsHelpers.get_asset_tools(); PD = "/Game/JRPG/Pipelines"; pp = f"{PD}/{pipe_name}"
    if eal.does_asset_exist(pp): eal.delete_asset(pp)
    pipe = at.duplicate_asset(pipe_name, PD, unreal.load_asset("/Interchange/Pipelines/DefaultAssetsPipeline"))
    cs = pipe.get_editor_property("common_skeletal_meshes_and_animations_properties")
    cs.set_editor_property("skeleton", unreal.load_asset(skel_path)); cs.set_editor_property("import_only_animations", True)
    ap = pipe.get_editor_property("animation_pipeline")
    ap.set_editor_property("use30_hz_to_bake_bone_animation", False); ap.set_editor_property("custom_bone_animation_sample_rate", fps)
    eal.save_loaded_asset(pipe, only_if_is_dirty=False)
    params = unreal.ImportAssetParameters(); params.is_automated = True; params.override_pipelines = [unreal.SoftObjectPath(pipe.get_path_name())]
    mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
    mgr.import_asset(tmp, unreal.InterchangeManager.create_source_data(src), params)


def bc_import_fbx(src, skel_path, tmp):
    """the clips' FBX onto an existing skeleton (855's and 918 casts3's way)"""
    o = unreal.FbxImportUI()
    o.set_editor_property("import_mesh", False); o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    o.set_editor_property("skeleton", unreal.load_asset(skel_path)); o.set_editor_property("import_animations", True)
    o.set_editor_property("import_materials", False); o.set_editor_property("import_textures", False)
    t = unreal.AssetImportTask(); t.filename = src; t.destination_path = tmp; t.automated = True; t.replace_existing = True; t.save = True; t.options = o
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])


def bc_clips():
    """every hero's blunt clips imported: {tag: {"1H"/"2H": [(clip asset, hit s, end s), ...]}}; the json's record per tag"""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import hero_rigs
    assert os.path.exists(BC_JSON), f"979 bluntclips: no {BC_JSON}: run blender_numpy/blunt29_clips.py through tripo_build.py for every hero first"
    rec = json.load(open(BC_JSON, encoding="utf-8"))["heroes"]; out = {}
    for hero, ch in BC_HEROES.items():
        r = rec.get(ch)
        if not r: REPORT.append(f"979 bluntclips {hero} ({ch}): NO CLIPS in blunt29_clips.json"); continue
        d = os.path.join(BC_DIR, ch); skel = bc_skeleton(ch); tmp = f"{BC_AD}/_import_{ch}"
        if eal.does_directory_exist(tmp): eal.delete_directory(tmp)
        if ch in BC_GLB:
            src = os.path.join(d, f"SK_JRPG_{ch}.glb"); assert os.path.exists(src), f"979 bluntclips: no {src}"
            bc_import_glb(src, skel, tmp, f"PL_{ch}_Blunt29", 24)
        else:
            src = os.path.join(d, f"SK_JRPG_{ch}_Clips.fbx"); assert os.path.exists(src), f"979 bluntclips: no {src}"
            bc_import_fbx(src, skel, tmp)
        imported = {}
        for q in eal.list_assets(tmp, recursive=True):
            x = unreal.load_asset(q.split(".")[0])
            if isinstance(x, unreal.AnimSequence): imported[x.get_name()] = x
        got = {}; lines = []
        for hand, names in BC_SET.items():
            if not all(n in r["clips"] for n in names): continue
            row = []
            for n in names:
                src_a = next((a for k, a in imported.items() if k.endswith(n)), None)
                dst = f"{BC_AD}/{ch}/AS_{ch}_{n}"
                kept = False
                if src_a is None:
                    # (round j29: a re-solve of some of a hero's clips (B29_CLIPS) writes a file holding only those; the others keep
                    # their earlier import, said in the report; none earlier is a failure)
                    assert eal.does_asset_exist(dst), (ch, n, "not in the file and never imported", sorted(imported)[:12])
                    a = unreal.load_asset(dst); kept = True; cloak = 0
                else:
                    if eal.does_asset_exist(dst): eal.delete_asset(dst)
                    eal.rename_asset(src_a.get_path_name().split(".")[0], dst); a = unreal.load_asset(dst)
                    a.set_editor_property("enable_root_motion", False); a.set_editor_property("force_root_lock", True)
                    cloak = hero_rigs.hang_cloak(a, unreal.load_asset(skel), "979 bluntclips") if ch in BC_CLOAK else 0
                    eal.save_loaded_asset(a, False)
                m = r["clips"][n]; L = round(a.get_play_length(), 3)
                end = min(L, float(m["keys"]["follow"]) + BC_HOLD)
                row.append((a, float(m["hit_s"]), end))
                lines.append(f"{n} {L} s (Blender {m['length_s']}), hit {m['hit_s']}, end {round(end, 3)}" + (f", cloak {cloak} bones" if cloak else "")
                             + (" (kept from its earlier import)" if kept else ""))
                if abs(L - float(m["length_s"])) > 0.05: REPORT.append(f"979 bluntclips {ch} {n}: LENGTH {L} s against Blender's {m['length_s']}")
            got[hand] = row
        imported = None
        for q in eal.list_assets(tmp, recursive=True): eal.delete_asset(q.split(".")[0])
        eal.delete_directory(tmp)
        out[ch] = got
        REPORT.append(f"979 bluntclips {hero} ({ch}): " + "; ".join(lines))
    return out


def bc_hand_frame(ch):
    """where a weapon's frame goes in her right hand (hand-bone space), as the clips hold it: 855's two-handed hold from her reference
    pose (x her thumb's way leaning 25 degrees toward the forearm, y the fingers' way, at the palm point)"""
    ref = APE.get_reference_pose(unreal.load_asset(bc_skeleton(ch)))
    bone = lambda n: APE.get_bone_pose(ref, n, unreal.AnimPoseSpaces.WORLD)
    hand = bone("hand_r"); h = hand.translation; V = unreal.Vector
    fore = (h - bone("lowerarm_r").translation).normal()
    th = bone("thumb_01_r").translation - h; along = (bone("middle_01_r").translation - h).normal()
    th = th - along * th.dot(along); th = (th - fore * th.dot(fore)).normal()
    import math
    g = math.radians(25.0); x = (th * math.cos(g) + fore * math.sin(g)).normal(); y = (along - x * along.dot(x)).normal()
    comp = unreal.Transform(h + fore * 6.5 + V(0, 0, -2.5), ML.make_rot_from_xy(x, y), V(1, 1, 1))
    return ML.make_relative_transform(comp, hand)


def bluntclips_items(B, rows, clips, hand_frames, m):
    """one map's blunt fits on the clips (bands too), the deferred heroes' fits made"""
    frames = json.load(open(FRAMES_PATH, encoding="utf-8"))["weapons"]
    by_mesh = {}
    for w in rows:
        fr = frames.get(bkey(w["name"]))
        if fr and fr.get("kind") == "blunt": by_mesh[fr["mesh"]] = (w, fr)
    def go(g):
        heroes = {str(h.get_editor_property("name")): h for h in g.get_editor_property("heroes")}
        items = list(g.get_editor_property("items")); n_set = n_new = 0; miss = set(); per_hero = {}
        def fit_to(wd, hero, hand, fr):
            ch = BC_HEROES.get(hero); cs = clips.get(ch, {}).get(hand)
            if not cs: miss.add(f"{hero}: no {hand} clips"); return False
            wd.set_editor_property("attacks", [c[0] for c in cs]); wd.set_editor_property("attack_starts", [0.0] * len(cs))
            wd.set_editor_property("attack_ends", [c[2] for c in cs]); wd.set_editor_property("hit_times", [c[1] for c in cs])
            wd.set_editor_property("grip", ML.compose_transforms(ML.invert_transform(frame_tf(fr)), hand_frames[ch]))
            wd.set_editor_property("hand_bone", "hand_r"); wd.set_editor_property("off_hand_mesh", None)
            wd.set_editor_property("play_rate", play_rate(wd, max(1, int(wd.get_editor_property("speed_rating")))))
            per_hero[hero] = per_hero.get(hero, 0) + 1
            return True
        for i, it in enumerate(items):
            if not it.get_editor_property("blunt29"): continue
            fits = list(it.get_editor_property("weapon_fits"))
            if not fits: continue
            mesh = fits[0].get_editor_property("weapon").get_editor_property("mesh")
            wr = by_mesh.get(mesh.get_path_name().split(".")[0] if mesh else "")
            if wr is None: miss.add(f"{it.get_editor_property('name')}: no frame for its mesh"); continue
            w, fr = wr; hand = "1H" if w["type"] in B["one_handed"] else "2H"
            for f in fits:
                wd = f.get_editor_property("weapon")
                if fit_to(wd, str(f.get_editor_property("hero")), hand, fr): f.set_editor_property("weapon", wd); n_set += 1
            have = {str(f.get_editor_property("hero")) for f in fits}
            src = next((f for f in fits if str(f.get_editor_property("hero")) == "Warlock"), fits[0])
            for hero in w.get("who", []):
                if hero in have or hero not in BC_HEROES: continue
                h = heroes.get(hero)
                if h is None: miss.add(f"{hero}: not on the map"); continue
                wd = unreal.RDWeaponDef(); wd.import_text(src.get_editor_property("weapon").export_text())
                own = next((x for x in h.get_editor_property("weapons") if x.get_editor_property("get_hit")), None)
                if own is not None:
                    wd.set_editor_property("get_hit", own.get_editor_property("get_hit")); wd.set_editor_property("death", own.get_editor_property("death"))
                else: miss.add(f"{hero}: no weapon of hers with a flinch")
                wd.set_editor_property("holster_bone", "None"); wd.set_editor_property("off_hand_holster_bone", "None")
                if not fit_to(wd, hero, hand, fr): continue
                nf = unreal.RDWeaponFit(); nf.set_editor_property("hero", hero); nf.set_editor_property("weapon", wd); fits.append(nf); n_new += 1
            it.set_editor_property("weapon_fits", fits); items[i] = it
        g.set_editor_property("items", items)
        return f"{n_set} fits on the clips, {n_new} fits made; by hero {dict(sorted(per_hero.items()))}" + (f", MISSING {sorted(miss)}" if miss else "")
    return go


def bluntclips():
    B = json.load(open(os.path.join(SA, "list29", "blunt29.json"), encoding="utf-8"))
    rows = [w for w in json.load(open(WT_PATH, encoding="utf-8"))["weapons"] if w["type"] in BLUNT_TYPES]
    clips = bc_clips()
    hand_frames = {ch: bc_hand_frame(ch) for ch in clips}
    for m in BLUNT_ONLY: each(bluntclips_items(B, rows, clips, hand_frames, m), "bluntclips", [m])


# ---- PR 23: the wards
WJ = json.load(open(os.path.join(SA, "list29", "wards29.json"), encoding="utf-8")) if ("wards" in PARTS or "wards_icons" in PARTS) else None
WA = json.load(open(os.path.join(SA, "list29", "art29_wards.json"), encoding="utf-8")) if "wards_icons" in PARTS else None


def ward_names():
    fams = [f["name"] for f in WJ["families"]]
    ess = [e["name"] for e in WJ["essences"]]
    blank = WJ["blank"]["name"]
    recs = [f + WJ["recipe_item"]["suffix"] for f in fams]
    return fams, ess, blank, recs


def wards(g):
    fams, ess, blank, recs = ward_names()
    assert len(fams) == 6 and [f["slot"] for f in WJ["families"]] == ["gear"] * 3 + ["spell"] * 3, ("979 wards: six families, the runes first", fams)
    assert sorted(e["type"] for e in WJ["essences"]) == sorted(TYPES), ("979 wards: one essence a type", [e["type"] for e in WJ["essences"]])
    # (the potions' tables it reads: the terrain, the anywhere types, the opposites and the volatile herbs)
    vol = [str(k) for k, v in g.get_editor_property("potions29_components").items() if str(v).lower() == "volatile"]
    assert vol and len(g.get_editor_property("potions29_terrain")) > 0 and str(g.get_editor_property("potions29_anywhere")), \
        ("979 wards: run 979 potions on this map first (its terrain, anywhere types and volatile herbs)", vol)
    mine = set(fams) | set(ess) | {blank} | set(recs)
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine]
    by = {str(i.get_editor_property("name")): i for i in its}
    comp = next((i for i in its if i.get_editor_property("kind") == unreal.RDItemKind.COMPONENT), None)
    borrowed = []
    def copy_of(like, what):
        src = by.get(like)
        if src is None: src = comp; borrowed.append(f"{what} (no {like})")
        assert src is not None, ("979 wards: no item like", like, "nor any component on this map")
        d = unreal.RDItemDef(); d.import_text(src.export_text()); return d
    def plain(d, name, looks):
        for fld, v in (("name", name), ("kind", unreal.RDItemKind.COMPONENT), ("amount", 0.0), ("seconds", 0.0), ("weight", 0.0), ("tiers", []),
                       ("looks", looks), ("buff_kind", unreal.Name("None")), ("buff_amount", 0.0), ("buff_seconds", 0.0),
                       ("teaches", unreal.Name("None")), ("spell", unreal.Name("None"))):
            d.set_editor_property(fld, v)
        return d
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    added = []
    for Fm in WJ["families"]:
        added.append(plain(copy_of(Fm["like"], Fm["name"]), Fm["name"], Fm["looks"]))
    for X in [WJ["blank"]] + WJ["essences"]:
        d = plain(copy_of(X["like"], X["name"]), X["name"], X["looks"])
        k = "ward29c_" + X["name"].lower().replace(" ", "_")
        if k in art: d.set_editor_property("icon", unreal.Name(k))
        added.append(d)
    RI = WJ["recipe_item"]
    for Fm in WJ["families"]:
        f = Fm["name"]; spell = Fm["slot"] == "spell"
        r = unreal.RDItemDef()
        for fld, v in (("name", f + RI["suffix"]), ("kind", unreal.RDItemKind.RECIPE), ("amount", 0.0), ("seconds", 0.0), ("weight", float(RI["weight"])),
                       ("tiers", []), ("icon", unreal.Name(RI["icons"][Fm["slot"]])), ("teaches", unreal.Name(f)),
                       ("looks", f"a recipe for the {f.lower()}: " + ("inked at a librarian's table" if spell else "cut at an anvil"))):
            r.set_editor_property(fld, v)
        added.append(r)
    g.set_editor_property("items", its + added)
    # (the recipes: an earlier run's taken out; the glyphs at the librarian's table where the map has tables)
    tables = bool(g.get_editor_property("tables14"))
    slot = {Fm["name"]: Fm["slot"] for Fm in WJ["families"]}
    recs_ = [r for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) not in set(fams)]
    for X in WJ["recipes"]:
        rc = unreal.RDRecipe(); rc.set_editor_property("item", unreal.Name(X["item"])); rc.set_editor_property("tier", 0)
        rc.set_editor_property("station", unreal.Name("Librarian" if tables and slot[X["item"]] == "spell" else "None"))
        ps = []
        for lb, any_of, n in X["parts"]:
            names = ess if any_of == "@essences" else [blank] if any_of == "@blank" else vol if any_of == "@volatile" else list(any_of)
            pt = unreal.RDRecipePart(); pt.set_editor_property("label", lb); pt.set_editor_property("any_of", [unreal.Name(a) for a in names]); pt.set_editor_property("count", int(n))
            ps.append(pt)
        rc.set_editor_property("parts", ps); recs_.append(rc)
    g.set_editor_property("recipes", recs_)
    fd = WJ["finds"]; rg = WJ["range"]
    for fld, v in (("wards29_families", [unreal.Name(f) for f in fams]), ("wards29_essences", {e["name"]: e["type"] for e in WJ["essences"]}),
                   ("wards29_blank", unreal.Name(blank)), ("wards29_recipes", [unreal.Name(r) for r in recs]),
                   ("wards29_lo1", float(rg["lo"][0])), ("wards29_lo30", float(rg["lo"][1])), ("wards29_hi1", float(rg["hi"][0])), ("wards29_hi30", float(rg["hi"][1])),
                   ("wards29_cap", float(WJ["cap"])), ("wards29_volatile_raise", float(WJ["volatile_raise"])),
                   ("wards29_box_chance", float(fd["box_chance"])), ("wards29_box_ward", float(fd["box_ward"])), ("wards29_spell_share", float(fd["spell_share"])),
                   ("wards29_blank_share", float(fd["blank_share"])), ("wards29_recipe_chance", float(fd["recipe_chance"])),
                   ("wards29_herb_chance", float(fd["herb_chance"])), ("wards29_biome_bias", float(fd["biome_bias"])),
                   ("wards29_family_weights", unreal.Vector(*[float(x) for x in fd["family_weights"]]))):
        g.set_editor_property(fld, v)
    # (read back)
    have = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}
    lost = sorted(n for n in mine if n not in have)
    rk = {str(r.get_editor_property("item")): str(r.get_editor_property("station")) for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) in set(fams)}
    assert not lost and sorted(rk) == sorted(fams), ("979 wards: read back", lost, rk)
    assert [str(x) for x in g.get_editor_property("wards29_families")] == fams and len(g.get_editor_property("wards29_essences")) == len(ess)
    assert str(g.get_editor_property("wards29_blank")) == blank and len(g.get_editor_property("wards29_recipes")) == len(recs)
    return (f"{len(fams)} families, the blank, {len(ess)} essences, {len(recs)} recipe items and recipes (glyphs at "
            + ("the librarian's table" if tables else "the anvil") + f"), {len(vol)} volatile herbs of the potions'"
            + (f"; copied from another of their kind: {borrowed}" if borrowed else ""))


def wards_reread(g):
    """each map loaded again after its save: the families, essences, recipes and tables are there"""
    fams, ess, blank, recs = ward_names()
    have = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}
    lost = sorted(n for n in set(fams) | set(ess) | {blank} | set(recs) if n not in have)
    rk = sorted(str(r.get_editor_property("item")) for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) in set(fams))
    ok = not lost and rk == sorted(fams) and [str(x) for x in g.get_editor_property("wards29_families")] == fams
    WARD_REREAD.append(ok)
    return "kept" if ok else f"LOST after its save: {lost}, recipes {rk}"


WARD_REREAD = []


def wards_icons(folder):
    assert folder and os.path.isdir(folder), ("979 wards_icons <dir>: the folder of rdm4_ui_cut.py --export's pictures", folder)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from ui_tex import ui_texture
    keys = sorted({e["name"] for e in WA["elements"]})
    assert sorted(WA["types"]) == sorted(TYPES) and all(k in keys for k in list(WA["types"].values()) + list(WA["icons"].values())), "979 wards_icons: the json's keys"
    tex = {k: ui_texture(os.path.join(folder, f"{k}.png"), "/Game/RandomDungeon/UI", f"T_RDM4_{k}") for k in keys if os.path.exists(os.path.join(folder, f"{k}.png"))}
    not_done = [k for k in keys if k not in tex]
    def fn(g):
        ua = g.get_editor_property("ui_art")
        for k, t in tex.items():
            a = unreal.RDUIArt(); a.set_editor_property("texture", t)
            a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1))
            ua[unreal.Name(k)] = a
        g.set_editor_property("ui_art", ua)
        its = list(g.get_editor_property("items")); n = 0
        for i in its:
            k = WA["icons"].get(str(i.get_editor_property("name")))
            if k and k in tex: i.set_editor_property("icon", unreal.Name(k)); n += 1
        g.set_editor_property("items", its)
        # (read back: the pictures in the UIArt)
        got = {str(k) for k in g.get_editor_property("ui_art").keys()}
        assert all(k in got for k in tex), ("979 wards_icons: read back", [k for k in tex if k not in got])
        return f"{len(tex)} pictures, {n} of the blank and essences given theirs"
    each(fn, "wards_icons", [m for m in ONLY if m in WJ["maps"]])
    REPORT.append("979 wards_icons: " + (f"NOT DONE for {len(not_done)}: {', '.join(not_done)}" if not_done else f"all {len(keys)} pictures"))


# ---------------------------------------------------------------- PR 25: the wilds' rewards varied with the new things
RWJ = json.load(open(os.path.join(SA, "list29", "rewards29.json"), encoding="utf-8")) if "rewards" in PARTS else None
REWARD_SOURCES = ["quest", "traveller", "story", "encounter", "poi", "place", "contract"]
REWARD_KINDS = ["potion", "ward", "component", "essence", "blank", "recipe"]
REWARD_REREAD = []


def reward_lines():
    """the json as the generator's Rewards29 lines (RDList29v.cpp's RDL29vParse reads them)"""
    def n(v): return f"{float(v):g}"
    out = ["worth|" + ",".join(f"{k}={n(RWJ['worth'][k])}" for k in REWARD_KINDS),
           f"mod|terrain={n(RWJ['terrain_mul'])},tier1={n(RWJ['tier_mul'][0])},tier30={n(RWJ['tier_mul'][1])}"]
    for s in RWJ["sources"]:
        m = s["mix"]
        out.append(f"source|{s['source']}|share={n(s['share'])},replaces={s['replaces']},keep={n(s['keep'])},count={int(s['count'])},"
                   f"potions={n(m['potions'])},wards={n(m['wards'])},recipes={n(m['recipes'])}")
    return out


def rewards(g):
    srcs = [s["source"] for s in RWJ["sources"]]
    assert sorted(srcs) == sorted(REWARD_SOURCES), ("979 rewards: one line a source", srcs)
    assert sorted(RWJ["worth"]) == sorted(REWARD_KINDS), ("979 rewards: a worth a kind", sorted(RWJ["worth"]))
    for s in RWJ["sources"]:
        assert s["replaces"] in ("gold", "thing") and 0.0 <= float(s["share"]) <= 1.0 and 0.0 <= float(s["keep"]) <= 1.0 and 1 <= int(s["count"]) <= 4, ("979 rewards: a source's numbers", s)
        assert sum(float(v) for v in s["mix"].values()) > 0 and sorted(s["mix"]) == ["potions", "recipes", "wards"], ("979 rewards: a source's mix", s)
    # (it draws through the potions' and the wards' finds: their tables must be on the map)
    assert [str(x) for x in g.get_editor_property("potions29_families")] and len(g.get_editor_property("potions29_terrain")) > 0, \
        "979 rewards: run 979 potions on this map first"
    assert [str(x) for x in g.get_editor_property("wards29_families")] and str(g.get_editor_property("wards29_blank")) not in ("", "None"), \
        "979 rewards: run 979 wards on this map first"
    L = reward_lines()
    g.set_editor_property("rewards29", L)
    got = [str(x) for x in g.get_editor_property("rewards29")]
    assert got == L, ("979 rewards: read back", got)
    top = max(float(s["share"]) for s in RWJ["sources"]) * float(RWJ["terrain_mul"]) * max(float(x) for x in RWJ["tier_mul"])
    return (f"{len(srcs)} sources ({', '.join(srcs)}), the worth of {len(RWJ['worth'])} kinds, the terrain x{RWJ['terrain_mul']}, the tiers "
            f"x{RWJ['tier_mul'][0]} to x{RWJ['tier_mul'][1]}; the largest share {min(top, 1.0):.3f}")


def rewards_reread(g):
    """the map loaded again after its save: its lines are the json's"""
    ok = [str(x) for x in g.get_editor_property("rewards29")] == reward_lines()
    REWARD_REREAD.append(ok)
    return "kept" if ok else "LOST after its save: " + str([str(x) for x in g.get_editor_property("rewards29")][:3])
# ---- PR 24: books, quests and references to the potions and the wards
LJ = json.load(open(os.path.join(SA, "list29", "lore29.json"), encoding="utf-8")) if "lore" in PARTS else None
LORE_MARK = "lore29"
LORE_REREAD = []


def lore_check():
    """the json against itself and the engine: the roles ERDTownRole has, every word key the C++ asks for, the numbers"""
    known = {n for n in dir(unreal.RDTownRole) if n.isupper()}
    bad = [r["role"] for r in LJ["role_lines"] if re.sub(r"(?<!^)(?=[A-Z])", "_", r["role"]).upper() not in known]
    assert not bad, ("979 lore: roles the game does not have", bad)
    want = ["page.potion.open", "page.ward.open", "page.terrain", "page.anywhere", "page.place", "page.noplace", "page.recipe", "page.close",
            "place.site", "place.point", "read.wild", "read.dungeon", "read.again", "read.off", "quest.find.title", "quest.find.text",
            "quest.bring.title", "quest.bring.text", "quest.taken", "giver.offer", "board.label", "temple.label", "temple.detail",
            "library.label", "library.detail", "shop.detail", "cache.describe", "cache.open", "cache.done"]
    want += ["title." + b["name"] for b in LJ["books"]]
    missing = [k for k in want if not LJ["text"].get(k)]
    assert not missing, ("979 lore: words missing", missing)
    assert all(b["subject"] in ("potion", "ward", "any") for b in LJ["books"]), "979 lore: a book's subject is potion, ward or any"
    assert all("|" not in s for v in LJ["text"].values() for s in v), "979 lore: no '|' in the words (the panels' and tests' lines split on it)"


def lore(g):
    assert len(g.get_editor_property("potions29_components")) > 0 and len(g.get_editor_property("potions29_terrain")) > 0, \
        "979 lore: run 979 potions on this map first (the components and their regions it names)"
    assert len(g.get_editor_property("wards29_essences")) > 0, "979 lore: run 979 wards on this map first (the essences it names)"
    books = [b["name"] for b in LJ["books"]]
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in set(books)]
    art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    tome = next((i for i in its if i.get_editor_property("kind") == unreal.RDItemKind.TOME), None)
    added = []; borrowed = []
    for B in LJ["books"]:
        d = unreal.RDItemDef(); icon = B["icon"]
        if icon not in art and tome is not None: icon = str(tome.get_editor_property("icon")); borrowed.append(B["name"])
        for fld, v in (("name", B["name"]), ("kind", unreal.RDItemKind.BOOK), ("amount", 0.0), ("seconds", 0.0), ("weight", 0.0), ("tiers", []),
                       ("icon", unreal.Name(icon)), ("looks", B["looks"]), ("found_max", 0)):
            d.set_editor_property(fld, v)
        added.append(d)
    g.set_editor_property("items", its + added)
    g.set_editor_property("lore29_books", [unreal.Name(b) for b in books])
    g.set_editor_property("lore29_subjects", [b["subject"] for b in LJ["books"]])
    g.set_editor_property("lore29_text", {k: "||".join(v) for k, v in LJ["text"].items()})
    g.set_editor_property("lore29_num", {k: float(v) for k, v in LJ["numbers"].items()})
    # (the references: an earlier run's taken out by their mark; only where the map has role lines (its towns))
    rl0 = list(g.get_editor_property("role_lines"))
    rl = [r for r in rl0 if LORE_MARK not in str(r.get_editor_property("except_town")).split(",")]
    gone = len(rl0) - len(rl)
    lines = 0
    if rl:
        for R in LJ["role_lines"]:
            e = unreal.RDRoleLines()
            e.set_editor_property("role", unreal.Name(R["role"])); e.set_editor_property("town", ""); e.set_editor_property("only", False)
            e.set_editor_property("except_town", LORE_MARK + ",Heaven"); e.set_editor_property("lines", list(R["lines"]))
            rl.append(e); lines += len(R["lines"])
        g.set_editor_property("role_lines", rl)
    # (read back)
    have = {str(i.get_editor_property("name")): i for i in g.get_editor_property("items")}
    lost = [b for b in books if b not in have or have[b].get_editor_property("kind") != unreal.RDItemKind.BOOK]
    assert not lost, ("979 lore: read back", lost)
    assert [str(x) for x in g.get_editor_property("lore29_books")] == books and len(g.get_editor_property("lore29_text")) == len(LJ["text"])
    assert len(g.get_editor_property("lore29_num")) == len(LJ["numbers"])
    if rl:
        marked = [r for r in g.get_editor_property("role_lines") if LORE_MARK in str(r.get_editor_property("except_town")).split(",")]
        assert len(marked) == len(LJ["role_lines"]), ("979 lore: the references read back", len(marked))
    return (f"{len(books)} books, {len(LJ['text'])} word keys, {len(LJ['numbers'])} numbers, "
            + (f"{len(LJ['role_lines'])} roles' references ({lines} lines; {gone} of an earlier run's taken out)" if rl else "no role lines on this map: no references")
            + (f"; the first tome's picture for {borrowed}" if borrowed else ""))


def lore_reread(g):
    """each map loaded again after its save: the books, the tables and the references are there"""
    books = [b["name"] for b in LJ["books"]]
    have = {str(i.get_editor_property("name")) for i in g.get_editor_property("items") if i.get_editor_property("kind") == unreal.RDItemKind.BOOK}
    rl = list(g.get_editor_property("role_lines"))
    marked = sum(1 for r in rl if LORE_MARK in str(r.get_editor_property("except_town")).split(","))
    ok = all(b in have for b in books) and [str(x) for x in g.get_editor_property("lore29_books")] == books and len(g.get_editor_property("lore29_text")) == len(LJ["text"]) \
        and (not rl or marked == len(LJ["role_lines"]))
    LORE_REREAD.append(ok)
    return "kept" if ok else f"LOST after its save: books {sorted(have)}, references {marked}"


OBJ = {o["id"]: o for o in json.load(open(os.path.join(SA, "object_gallery", "objects.json"), encoding="utf-8"))["objects"]} if "blunt" in PARTS else {}


# ---------------------------------------------------------------- balance: the list of 2026-12-17, PR 16
def balance_plan():
    """(balance29.json, the ease, the lines to say) from its trial: each named tier's kinds and their factor"""
    if not os.path.exists(BAL29_JSON): raise RuntimeError(f"979 balance: no {BAL29_JSON}: run 868 balance29 first")
    J = json.load(open(BAL29_JSON, encoding="utf-8")); tr = J.get("trial") or {}
    if not tr.get("by_tier"): raise RuntimeError("979 balance: balance29.json holds no trial: run 868 balance29 first")
    lim = float(tr.get("limit", 1.25)); ease = {}; lines = []
    for tk, v in sorted(tr["by_tier"].items(), key=lambda x: int(x[0])):
        r = v.get("ratio")
        if r is None:
            lines.append(f"tier {tk}: NOT MEASURED (no fight with both switches)"); continue
        if r <= lim:
            lines.append(f"tier {tk}: x{r:.3f} (within x{lim})"); continue
        s_eff = 1.0 - 1.0 / r          # (the share of her damage the tier's resistances took, as the lengths say)
        f = max(0.1, min(1.0, (1.0 - 1.0 / lim) / s_eff))
        for k in v.get("kinds", []):
            e = ease.setdefault(k, {"factor": 1.0, "tiers": [], "why": []})
            e["factor"] = round(min(e["factor"], f), 2); e["tiers"].append(int(tk)); e["why"].append(f"tier {tk}'s fights x{r:.2f} longer")
        lines.append(f"tier {tk}: x{r:.3f} longer (over x{lim}): its kinds' magic resistances x{f:.2f}: {v.get('kinds', [])}")
    for e in ease.values(): e["why"] = "; ".join(e["why"])
    return J, ease, lines


def balance():
    global EASE29
    J, ease, lines = balance_plan()
    REPORT.extend("979 balance: " + l for l in lines)
    if BAL_UNDO:
        J["applied"] = False
    elif BAL_APPLY:
        if not ease:
            REPORT.append("979 balance apply: no tier named, nothing eased, nothing written"); return
        # (PR #300's review: a trial run with an ease applied measured the eased kinds: its factors go on top of the ease before, and a kind
        # not named again keeps its ease)
        if J.get("applied") and J.get("ease"):
            merged = {k: dict(v) for k, v in J["ease"].items()}
            for k, v in ease.items():
                if k in merged:
                    merged[k]["factor"] = round(max(0.1, float(merged[k]["factor"]) * float(v["factor"])), 2)
                    merged[k]["tiers"] = sorted(set(merged[k].get("tiers", [])) | set(v["tiers"])); merged[k]["why"] = merged[k].get("why", "") + "; then " + v["why"]
                else: merged[k] = v
            ease = merged
        J["ease"] = ease; J["applied"] = True
    else:
        REPORT.append("979 balance (dry): " + (", ".join(f"{k} x{v['factor']}" for k, v in sorted(ease.items())) or "nothing to ease")
                      + "; nothing written (979 balance apply writes it)")
        return
    open(BAL29_JSON, "w", encoding="utf-8", newline="\r\n").write(json.dumps(J, indent=1, ensure_ascii=False) + "\n")
    EASE29 = ease29()
    REPORT.append(f"979 balance {'undo' if BAL_UNDO else 'apply'}: balance29.json applied={J['applied']}, {len(EASE29)} kinds eased; resist again on every map")
    load_armour_refs()
    each(resist, "balance resist", ONLY)
    write_monres()
    REPORT.append(f"979 balance resist: {'FAILED ' + str(RES_FAIL[:30]) if RES_FAIL else 'no share over 75 %, no weakness over 50 %'}")
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)

if "spells" in PARTS: each(add_spells, "spells", ONLY)
if "types" in PARTS:
    each(types, "types", ONLY)
    menu_types()
    write_table()
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "resist" in PARTS:
    load_armour_refs()
    each(resist, "resist", ONLY)
    write_monres()
    REPORT.append(f"979 resist: {'FAILED ' + str(RES_FAIL[:30]) if RES_FAIL else 'no share over 75 %, no weakness over 50 %'}")
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "blunt" in PARTS:
    blunt()
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "bluntclips" in PARTS:
    bluntclips()
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "potions" in PARTS:
    each(potions, "potions", [m for m in ONLY if m in PJ["maps"]])
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "potions_icons" in PARTS:
    potions_icons(POTION_DIR)
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "balance" in PARTS:
    balance()
if "wards" in PARTS:
    each(wards, "wards", [m for m in ONLY if m in WJ["maps"]])
    each(wards_reread, "wards reread", [m for m in ONLY if m in WJ["maps"]])
    REPORT.append("979 wards reread: " + ("every map kept them" if WARD_REREAD and all(WARD_REREAD) else "FAILED on " + str(WARD_REREAD.count(False)) + " maps"))
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "wards_icons" in PARTS:
    wards_icons(WARD_DIR)
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
if "rewards" in PARTS:
    each(rewards, "rewards", [m for m in ONLY if m in RWJ["maps"]])
    each(rewards_reread, "rewards reread", [m for m in ONLY if m in RWJ["maps"]])
    REPORT.append("979 rewards reread: " + ("every map kept them" if REWARD_REREAD and all(REWARD_REREAD) else "FAILED on " + str(REWARD_REREAD.count(False)) + " maps"))
if "lore" in PARTS:
    lore_check()
    each(lore, "lore", [m for m in ONLY if m in LJ["maps"]])
    each(lore_reread, "lore reread", [m for m in ONLY if m in LJ["maps"]])
    REPORT.append("979 lore reread: " + ("every map kept them" if LORE_REREAD and all(LORE_REREAD) else "FAILED on " + str(LORE_REREAD.count(False)) + " maps"))
    les.load_level(MAPS + "mistward_castle", unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD)
for r in REPORT: print(r)
del REPORT
gc.collect()
