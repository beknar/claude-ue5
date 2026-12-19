# The list of 2026-12-17: plan (`docs/improvements29.txt`)

The list has 31 items in six areas:

- **Things that float or pass through each other:**
  - an awning on posts in mid-air in Brokenspire's square (lines 2 and 14: one piece);
  - thatch over Tobin's croft;
  - bushes in the plains, arctic regions and grasslands;
  - villagers walking through the abandoned village's steps;
  - the hills' logs and branches, which have no collision.
- **Small fixes:**
  - a straight line where Brokenspire's ground meets the farms;
  - a warning before a lock is picked or broken near farmers;
  - villagers noticing a theft through walls;
  - the map teleporting to any place, a Broken Tower included;
  - the console's long lines wrapping, and `help <command>`;
  - a line of NPCs that stutters.
- **Looks and speed in the towns:**
  - the shimmer on dark wooden walls lit from inside, at a distance, in every city;
  - Brokenspire's square slowing at 07:00, 17:00 and 18:00 near the fires.
- **Biomes:**
  - the marshes made wet;
  - Nature Water FX in every water and wet place;
  - the peaks given life;
  - the volcanoes made fast, then given rivers and pools of lava that hurt, falling ash, and burned trees, grass, ruins and burning houses.
- **Wilderness encounters:**
  - loot tied to each place (with new items and their pictures);
  - one special mechanic per structure kind (lever puzzle, trap gauntlet seen when it springs, waves, climbing, timed escape);
  - wilds-only enemies and behaviours from unused models (made in Blender if too few), giants at most four at a time.
- **Damage types:**
  - slash, pierce and blunt on every weapon (blunt weapons new, with clips for every hero);
  - the nine magic types on every attack spell;
  - types on every monster's attack;
  - resistances on armour by kind and tier, and on monsters by their magic and tier, at most 75 %;
  - resistance potions and resistance enhancements (with vulnerabilities), rolled by rule, found by terrain in the wilds only;
  - quests, books and references to them in the dungeons and cities, with exact places on the map;
  - the new things varied through the wilds' rewards.

The plan follows the lists before it:

- **Work:** a PR a piece.
  - Each PR is written in a worktree of its own (`E:\code\claude-ue5-l29<x>`) when PRs can be written side by side.
  - Each PR is tested in the main tree (one editor at a time), then merged by itself.
  - Writer agents write code in the worktrees; only I build, run the editor and test.
- **Code:**
  - C++ goes in `RD/RDList29*.cpp`.
  - The stage is `978_improvements29.py <part>`, plus `979_damage29.py <part>` for the damage types and their items.
  - Blender scripts are `pipeline/blender_numpy/*29*.py`.
  - Data goes in `SourceArt/list29/*.json`.
- **Tests:**
  - Test steps are `884 ...29 -Light` (the towns), `888 ...29 -Light` (the wilds) and `868 ...29` (the dungeons).
  - Each step lists its false conditions by name (`failed`).
  - Every fix is first shown failing with its switch off (`rd.<Name>29 0` puts back the rule before).
- **The cost:**
  - Measured in the Shipping package at 4K with `perf_mistward.ps1`.
  - It covers the volcanoes and the square at dusk before and after, and every biome a PR dresses.
  - The results go in `docs/performance.md` as "List 29".

## How the list was read

- **Lines 2 and 14** are one piece. The picture `weird-struct1.png` is the square's wall awning: list 24's `Town.Clutter24.Awning`, the shack pack's `SM_Awning_01` with its own posts, laid 250 cm up a wall. Both lines are fixed by one rule (PR 2).
- **"Damage resistance to every weapon by Tier" (line 53)** means armour. Its example is chain mail. The user confirmed this on 2026-12-17.
- **"Every permutation" (lines 57 and 59)** is rolled by rule. The user chose this on 2026-12-17.
  - A potion or an enhancement is one item kind per family. It rolls its own mix of types and strengths, as resistances and vulnerabilities, from its tier and the terrain it was found or made in. So every mix can occur.
  - Each piece carries its roll the way a socket stone's bonus is carried (`FRDCarry`).
  - Each damage type has one painted picture. A mixed piece is drawn as its first type's picture with small badges for the others.
- **Damage types:** twelve, in two groups.
  - Physical: slash, pierce, blunt.
  - Magic: fire, cold, lightning, wind, shadow, necrotic, radiant, force, psychic.
  - Today's spell elements map onto them: frost → cold, shock → lightning. Today's "shadow" spells are split between shadow and necrotic by what they do: life drain, bone and corpse spells are necrotic.
  - Poison stays what it is: a damage over time with its own guard, `PoisonGuard`.
  - The climate's bite stays as it is.
- **Line 59's "applied to a weapon, armor and spell"** reads as a socket. Each weapon, each armour set and each learned spell has one enhancement slot, as list 16's socket stones are one stone a gear.
  - On a weapon or armour, the enhancement gives its resistances while that gear is held or worn.
  - On a spell, it gives them while that spell is the one readied.
  - Only one enhancement per piece.
- **"Blunt weapons ... create animations for every character for their use" (line 53):**
  - The Warrior, Warlock and Rogue get maces, hammers, mauls and flails.
  - The Mage, the Summoner and the Martial Artist get staffs, so every hero has a blunt weapon. Today the Mage and the Summoner wield none of the table's weapons. Their staffs are melee weapons beside their spells, not casting foci.
  - Flails: no pack has a ball and chain. The one flail-like mesh is MartialArtWeapons' three-section staff (library only). A flail is built in Blender (handle, chain links, spiked head), its chain hanging from a bone the clip swings.
- **"Use the image server" (lines 49, 57, 59):**
  - The image server is the user's InvokeAI on the LAN (`ui_art.json`'s `invoke.host`), driven by `rdm4_ui_gen.py` / `rdm4_ui_cut.py`.
  - Every new item kind gets a picture. Prompts are in positive terms only (`dungeon-heroes.md`), and every picture is looked at for marks.
- **"Wilds-only enemies ... use blender to modify bodies ... if there are not enough models" (line 51):**
  - The survey found enough unused models with clips. In Content these are Creatures_10, Fantasy_Enemies' demon, devil, befouler and executioner, Humanoid_Creatures, Creatures_Insects, the werewolf, the Fantasy dragon and InfernalSkeletons' Death Knight. In the library there are ten SculptiqStudios packs with their own clips.
  - Blender is used only for ranged and cast clips, which are scarce: only the dragon's fire, Alfa's and the Nun's scream exist.
  - The M.S Creature parts in `I:\game assets\3d blender assets addons` are for personal, non-commercial use: not used.
- **Nature Water FX (line 36):**
  - It holds fountains, geysers, splashes, streams, wakes and waterfalls. It has no ripples or drips.
  - It goes where water meets something: her entering water and swimming (wakes, splashes), the rivers' falls and steep runs (streams, waterfalls), the harbour's and lakes' edges, and the volcanoes' geysers (steam).
  - The marshes' still water and wet spots are PR 11's.

## What the code does now (read before the plan was written)

1. **The square's wall clutter:** `RD/RDList24j.cpp:671-721` (`ARDSquareLife24::LayClutter`'s wall pass) lays `Highs[0]` "Awning" at `Ground + 250 cm` against a wall, refused over doors and ruins.
   - Its pieces (`SourceArt/list24/clutter24.json:17`) are `SM_Awning_01` (with posts) and `SM_Canopy_01`. Neither has a height scale.
   - Test: `884 clutter24` requires an awning (`884_brokenspire_test.py:17744`).
2. **The town's ground:**
   - `ARDSection::TownGround` (`RD/RDTownPlan.cpp:2949-3130`) is a procedural mesh with `TownGroundMaterial` or `TownGroundMat26`, drawing the town's grass outside the wall.
   - The wild chunks sink under the section's square (`RD/RDWildChunk.cpp:172-187`, `RDWildTown.cpp:41-47`).
   - Easing is `EaseM` 1150 (`RD/RDWild.h:355`, `RDWildWorld.cpp:809-844`).
   - Two materials meet on the square's straight edge with no blend.
3. **Locks** (`RD/RDList14i.cpp`):
   - The prompt (`:45-51`) says only "pick the lock" / "break the lock". A break is at once (`:53-83`); a pick takes 2 s (`:85-105`).
   - `AlertWildFolk14` (`:107-134`) hears within 30 m by distance alone: through walls, from a closed house, for a quiet pick.
   - Seeing needs a line (`WildSeesHer14`, `:136-169`).
   - The hotel's rule (`RDList27g.cpp`) hears only a break, only on her storey.
4. **The map's teleport** (`RD/RDList12.cpp:70-157`, `rd.MapTeleport`): the hover picks only `WildFound` places (`RDWildHUD.cpp:143-153`).
   - Landmark towers (`TowersFound22`), lookouts and quest places are drawn but not clickable.
   - Plain travel (`WildFastTravel`, `RDWildMap.cpp:382-411`) refuses unknown places.
5. **The abandoned village** (`sites12.json` "village", `L=ring;p=house;n=4`): the house steps are colliding cubes (`RD/RDWild10.cpp:154-173`).
   - Its folk and list 22's villagers move by `SetActorLocation` with no sweep. Their way ends at `DoorOut15` at ground height, under the flight (`RDList14f.cpp:55-99`, `RDList22g.cpp:236-285`, `:1108-1117`).
   - Its guards move the same way (`RDMonster.cpp:743, 757, 1121`).
6. **Farmstead buildings** (`RD/RDWildFarm11.cpp:246-414`, `WildKitBuilding`): styles Timber, Stone, Thatch.
   - The gables are wall pieces at `Top + Lv*M`; the hay is laid by its box bottom (`:734-744`, `:999-1006`).
   - 46 of 60 designs' parts are thatch (`farm_designs.json`).
   - The floating thatch is not yet seen: the PR pictures Tobin's croft first.
7. **Plants on slopes:**
   - `RD/RDList18.cpp:52-68` sinks a "bush" by its footprint, at most a third of its height, and lays mats along the slope.
   - List 28's per-entry scale (`RDWildChunk.cpp:496`) and lean (`:500`) apply after the sink. Clumped entries ("k") are not special-cased.
   - Far chunks drawn at 4 or 8 m lay plants on the 2 m ground's height (`RDList18.cpp:7-8`).
8. **Debris collision:**
   - Foliage collides only by its entry's `bCollision` (`RD/RDWild.h:182`, default false), switched on near her (`RDWildGame.cpp:484-499`).
   - The meadows' branches and leaf piles are "litter" (no collision). The POI props' branches are `collide 0`.
   - Logs on the pack's mesh rather than list 14's Solid copy may have no simple collision.
9. **Interior lights and the shimmer** (`RD/RDList26c.cpp`, `RD/RDList27i.cpp`):
   - Lights inside shadow within 18 m (`rd.TorchShadow26`).
   - Only thatched buildings get shadows to 45 m (`RDL27iThatched`, `:39-44`).
   - Timber and stone buildings lit inside leak light through their walls' thin gaps between 18 and 45 m.
10. **The square at dusk:**
    - `ApplyDayNight` (`RD/RDTownDay.cpp:105-156`) reapplies sky, fog and exposure 4 times a second.
    - At 07:00 and 17:00-18:00, three things coincide: the crowd fades in and out (`rd.CrowdStep24`), building lights switch on (`TickTownLights`, `rd.LitWhenIn`), and the low sun casts long shadows.
    - Fire lights shadow within 18 m (`rd.TorchShadow26`, `rd.ForgeShadow25`).
    - Not yet measured by hour.
11. **The stutter:**
    - Townsfolk past 15 m step at their significance interval (`rd.SigFolk25`, `RD/RDList25c.cpp:62-75`) and animate at 1/15 s (`rd.CrowdMidRate24`).
    - A queue waits on its leader (`rd.Unstick25`, `RD/RDList25d.cpp:44-47`).
12. **The console** (`RD/RDConsole.cpp`):
    - Rows are `STextBlock`s without wrap (`:72-79`).
    - `help` / `?` lists every `rd.*` by its first sentence (`:356-371`). `help X` goes to the engine.
13. **The volcanoes:** 14 to 19 fps whatever the upscaler (`TODO.md:110`; `docs/performance.md`).
    - One 53 ms frame against game 21, draw 8, RHI 12 and GPU 21 ms: a wait, cause not found.
    - Lava is a ground kind (`RDWildWorld.cpp:1111`, `M_RD_WildLava`); nothing hurts.
14. **Marshes:** `biomes.json` marshes (mud 0.4, ponds 3) and wetlands (mud 0.3, ponds 4).
    - Pools are noise below -0.12 and water below -0.16 (`RDWildWorld.cpp:1031-1043`).
    - The wet layer is only within 2.5-9 m of fresh water (`RDList28d.cpp:35-45`).
15. **Peaks:** "mountains and peaks" has three foliage entries.
    - Its fauna is the wolf. Its swarms are the bird flock.
    - No wind sway (`wind28.json` leaves it out) and no effects.
16. **Damage** (the third survey; `docs` of the answer of 2026-12-17):
    - Hits on monsters: every hit goes through `ARDMonster::ApplyDamageEx` (`RD/RDMonster.cpp:276-287`). Only raising factors apply; there are no resistances.
    - Hit tags: the generator's `HitElement` (`RDDungeonGenerator.h:234`) tags a hit "weapon", a spell's element (fire, frost, shock, shadow) or "magic" (`RDCombat.h:54-67`), and is set at about 15 places (`RDCombat.cpp:516, 2733`, `RDSpells.cpp:307-314`, `RDMistward2.cpp:804, 960`, ...).
    - Hits on her: `URDCombatComponent::ApplyDamage` (`RDCombat.cpp:553`) cuts every blow by one share (`:609`): armour, skin, blessing, the resist buff (capped 0.5, `RDList14e.cpp:149-155`), the guard stones and charms, capped at 0.95.
    - Monster attacks:
      - `FRDMonsterDef` (`RDTypes.h:210-342`) has blows, shots (`bShoots`, `RangedFx`, `RangedTheme`), Aurorim's beam and fists, medics' heals, and abilities (Poison, Weaken, Slow).
      - Casters are shooters with a magic effect (the five Kethrys kinds, `V5:Lightning01`, `V5:Orb02`).
      - Defs come from `791`, `859` (`monster_gallery/monsters.json`), `879`, `889`, `895`, `897`, `907`, `909`, `947`, `951 giants`, copied to every map by `910`.
    - Weapons:
      - `FRDWeaponDef` is at `RDTypes.h:383-502`.
      - `weapons_table.json` has 29 weapons with no blunt type: short blades, one-handed, short and two-handed swords, curved and eastern swords, ranged. Three of them are blunt meshes named as blades.
      - `855` builds them; `910` copies the Fine to Divine bands; the caves' five weapons come from `945`.
    - Spells: `FRDSpellDef::Element` (`RDTypes.h:768`) is set by `918` from `list11_spells.json`. There are 19 attack spells: fire 6, frost 2, shock 1, shadow 10.
    - Armour:
      - The 27 sets of `summoner3/armour.json` have one share each, 0.05 to 0.5.
      - `910` raises it by band; `GetArmour()` is at `RDCombat.cpp:1318`.
      - The caves' armour perks are `FRDArmourPerk16`.
    - Items and buffs:
      - `ERDItemKind` is at `RDTypes.h:884-930`, with its effect-only kinds appended last.
      - Effects (`FEffect`) are carried between levels by `FRDCarry`.
      - Recipes are `FRDRecipe`, at the tables' stations (`RDList14c.cpp`).
      - Sockets are `FRDSocket16`, one stone per gear (`RDCave16c.cpp:36-52`; spells excluded at `:31`).
    - Wild loot:
      - Loot is a string per ruin, site or scenery kind, opened by `OpenWildBox` (`RDWildFarm11.cpp:164-196`) through `ResolveWildLoot14` and `RollWildThings`.
      - The structures' named rings are `AddPlaceItem15`.
      - Region draws exist for collectibles, the climate's herbs and the caves' regions (`CaveRegion16`).
    - Quests:
      - `quests12.json` has 25 with a stage DSL (talk, goto, kill, collect, defend, survive...), in `RDWildQuest12.cpp`.
      - Town quests are `FRDQuestDef`; contracts are list 15's.
      - The wilds' map marks named things (`RDWildHUD.cpp:176`), but a quest's target has no mark.
      - No readable book item exists. The bookshelves' searches, the story letters and the tomes are the precedents.
    - Structures (`RDWildSite12.cpp`):
      - Guards; prisoners in cages (F frees them); traps that are spikes laid 6-12 m out, springing within 90 cm with no warning or effect; the beastback.
      - The dungeons have 14 trap kinds (`RDTraps.cpp`), the trap gauntlet, arena and vault rooms, and Brokenspire's portcullis lever (`RDTown7.cpp:244`).
      - The quest DSL has `defend` with waves and `survive` with a time.
    - Wild enemies:
      - Drawn by tier band alone (`WildKindsForTier`, `RDWildPlaces.cpp:72-84`). There is no per-biome choice.
      - Roamers, giants (`giants18.json`) and contracts are list 15's and 18's.
17. **Assets** (the asset survey):
    - **Lava:**
      - Full lava is in the library only: VolcanoLand (`BP_LavaRiver` from a spline, `MI_SimpleLavaFlow`, `MI_StaticLava` for pools, `NS_LavaFountain`, smoke, heat distortion) and PureNature_Volcano (`MM_LavaStream`, cooled lava, burned trees `SM_Burntree1-8`, dead bushes, volcanic grass, rubble).
      - In Content there is only part of VolcanoLand (rocks), LiquidSurfaceFX's `M_Lava` and MysticDungeon's `M_Lava`.
    - **Ash and embers:** WW2City's `NS_Ash` and `NS_Ambient_Embers` (library); DwarvenCitadel's `NS_Embers` (Content).
    - **Burning houses:** only VDB packs (sparse volume textures: heavy). VolcanoLand's `NS_Fire` and `NS_FireLoop` are plain Niagara.
    - **Water:** Nature Water FX is in the library (`WaterNat36fd89902f26V1`). Puddle decals in Content: Medieval_Lake_Village `MI_Decal_Dirt_Puddle_01-03`, the game's `M_D26_Puddle` and `M_D26_WetPatch`, MERIDIAN's ripple.
    - **Blunt meshes in Content:** maces, warhammers, clubs and staffs from Medieval_Weapons, Vikings, Fantasy_Pack, Dwarf_Pack, Orcs_Pack, Primitive_Characters, Aliens_Warrior and HouseForge (15 blunt, 4 staffs).
    - **Peaks:** no skeletal birds, ibex or bears anywhere. Crow flocks (`NS_Crows_01`) and blowing snow are in the library; the project's own goat (`SK_Tripo_Goat`) and wolf can be used.

## The plan's PRs

The PRs are ordered by what touches what. PRs that change the same files go one after the other.

### PR 0: this plan (docs only)

### PR 1: the console wraps its lines, and `help <command>` (C++ `RDConsole.cpp`)

Its test is `884 console29 -Light`.

**Done** (2026-12-17): the rows wrapped at the width the console's mono font measures (a continuation indented under its line), PageUp counting wrapped rows; `help <name>` / `? <name>` the whole help of an `rd.*` or engine variable or command, an unknown name with up to ten names that contain it. `884 console29` (`test_a29c.json`): with `rd.ConsoleWrap29 0` the biomes' line drew 3708 px in a console 1883 px wide, on its widest row 1827 px over 9 rows, every word kept; `help rd.GoTo` printed its help; `console` (its self-test with the new `help_name` and `wraps` checks) ok.

- **What:**
  - The console's rows wrap at its width (`AutoWrapText`), and the scroll counts wrapped lines.
  - `help <name>` (and `? <name>`) prints the full help of a console variable or command: the game's `rd.*` and the engine's. It is read from `IConsoleManager`'s `GetHelp`, and its lines are wrapped.
  - A name that is not found says so, and lists up to ten names that contain it.
- **Switch:** none (a console's text); `rd.ConsoleWrap29 0` keeps the rows unwrapped for the old test.
- **The test:**
  - Run `rd.GoToBiome nowhere` (its "could be ..." list is long). The step reads the console's laid-out rows: no row's text is wider than the console (each row's desired width read from Slate), and the whole message is there.
  - `help rd.GoTo` prints the variable's help text, compared with `IConsoleManager`'s.

### PR 2: the square's awning stands on the ground or hangs from the wall (C++ `RDList29a.cpp`; `978 awning`)

Its test is `884 awning29 -Light`.

- **What:**
  - Measure the awning pieces' meshes (`978 awning`): `SM_Awning_01`'s posts reach its bottom; `SM_Canopy_01` has none. Record each piece's post foot.
  - A piece with posts is laid with its foot on the ground (the posts reach the ground before the wall), its roof under the eaves.
  - A piece without posts hangs on the wall at 250 cm as before.
  - The other roofed pieces laid in the towns (the stalls' lean-tos, list 26's clutter) are checked by the same rule: a piece whose lowest vertices are posts must stand on the ground.
- **Switch:** `rd.Awning29` (0: list 24's height).
- **The test:**
  - Every awning-like piece in the square: each post's foot is traced to the ground below it. The gap must be under 10 cm (`post_gap_cm`).
  - It must be shown failing with `rd.Awning29 0` (250 cm).
  - A picture of each from the square.

**Done** (2026-12-18): the floating structure was list 24's awning (the shack pack's `SM_Awning_01`, a roof on four posts of its own), which the square's wall pass hung 250 cm up a wall like the other wall pieces: its posts' feet stood 2.5 m over the cobbles. `978 awning` measures the wall pieces on their own vertices (`SourceArt/list29/awning29.json`, the generator's `Awnings29`): the awning's posts are 16 clusters of 10 to 20 cm in the lowest quarter of its height, 0.8 % of its footprint, each reaching 30 % of its height or more; the banners are hung by design and the sign has no posts. A posted piece now stands on its feet traced down where they stand, set on the lowest, its height squeezed (to 75 % at most) to keep its top under the eaves, a foot refused only by what it would stand on or in; a piece without posts hangs as before. `884 awning29` (`test_h29i.json`) measured every piece of the five medieval cities' squares where it is drawn (359 to 485 a city: the review's item 29): none more than 10 cm over what is traced under it with nothing holding it up, and the awnings laid (1 to 3 a city) on their posts. With `rd.Awning29 0` Brokenspire's 5 awnings were the square's only floating pieces, 250 cm over the ground; laid again with it on, none floated. The rule lays fewer awnings (Brokenspire 1 against 5 off). Heaven's square (`884 awning29h`) was not run. The review of PR #284: a post's foot is also refused on a building's tile, beside a door, with no ground, outside the wall or off the town (`Clutter24Why`'s post mode asks no way's rule, so none hides these), and on anything traced more than 15 cm over the walked ground; a piece still over the eaves at 75 % is refused; each laid post is a footprint and a record (`AwningPost`, place 6) that the poles and list 26's clutter keep off; a mesh not yet compiled is measured again at the next lay, not kept as "none". These fixes have not been built or run yet.

### PR 3: the wilds' floating plants and thatch, and colliding logs (C++ `RDList29b.cpp`; `978 debris`)

Its tests are `888 float29,logs29,croft29 -Light`.

- **What:**
  - **Bushes:**
    - List 28's scale and lean are applied before list 18's sink, and the sink is taken from the scaled footprint.
    - Clumped bushes ("k") are sunk as bushes.
    - In far chunks drawn at 4 or 8 m, a plant's height is the drawn triangle's (list 18's rule extended to every chunk level), so no plant stands on the finer ground's height over a coarse chord.
    - The picture's red bushes (bearberry and its like in the plains, arctic and grasslands) are found by mesh name and measured.
  - **Logs and branches:** every lying log, branch and fallen tree that is longer than 1 m and stands over 25 cm collides.
    - It uses list 14's Solid copy or its own simple collision, measured by `927 collide`.
    - Leaf litter and twigs stay without.
    - In the hills, the meadows' debris kinds "litter" whose mesh is a branch over 1 m become "c".
  - **Tobin's croft:**
    - The step finds the farmstead named Tobin's croft (any farmstead whose name has "Tobin") and pictures it.
    - Each thatch piece is checked against the walls under it. The floating ones are found by measure: a roof or gable piece whose bottom stands over 30 cm above every wall top under it.
    - The rule that lays them is fixed (the gable fill at the croft's own wall height, the hay on its lowest corner).
- **Switch:** `rd.Float29` (0: the plants as list 28 laid them); `rd.Logs29` (0: no new collision); `rd.Croft29` (0: the old gables).
- **The test:**
  - In plains, arctic and grasslands chunks near her and far, every bush and clump instance's lowest corner is traced to the drawn ground under it. The gap is counted over 15 cm (`floating`), and must be 0.
  - The logs: walk into five logs and five branches over 1 m in the hills (blocked) and into litter (not blocked).
  - The croft: no thatch piece floats; pictures before and after.

**Done** (2026-12-18): no stage. The floating bushes had two causes, each behind its own switch under `rd.Float29`: the plants whose material's base is `MM_Foliage` (the bearberry's master: Pivot Painter 2 wind with no pivot textures set on its instances, driven by a collection nothing sets, outside `977 wind`'s list, so `rd.WildWind28 0` never stilled it; its offset bounded at 2 m by `944`) are drawn without their world position offset (`rd.Float29Wpo`); a chunk drawn every 2nd or 4th vertex (list 16's levels of detail) had its plants on the 2 m ground they were laid on, over the coarse chord of every convex slope, and they are moved onto the ground as it is drawn, and back when it is drawn at every vertex (`rd.Float29Seat`). The logs (`rd.Logs29`): the tables' plants whose mesh is a log, a trunk or a branch by its name, lying, 1 m long and 20 cm high or more, solid on the Pawn channel only while their chunk is near (their own simple shape, or hidden boxes 0.85 of the mesh across), and the places' pieces laid without collision through `LayWildPiece` and `LayRuinPiece` the same, a branch always by a box (its own hulls let her through). The croft (`rd.Croft29`, farms laid after the change): a kit building's roof brought down onto its style's wall's measured top, its gables' fill walls stretched to the gable's storey, the yard's hay, woodpiles and troughs on the lowest ground under their footprint. `888 float29` (`test_g29a.json`): in the plains and the grasslands (no arctic point found), with the seats on no bush of 1852 and 2732 within 700 m stood over 15 cm off the ground drawn under it (the highest 3.4 and 3.9 cm under it); with them off the grasslands had 3 over 15 cm, all on chunks drawn every 4th vertex, the worst 58.1 cm (shown), the plains none (the worst 10.0 cm: NOT SHOWN there). NOT SHOWN: the offset's cause (no `MM_Foliage` plant component was loaded in either biome) and the green specks (the plains' sky 3 with the offset and 3 without, the grasslands' 60 and 62, 59 with the leaves' effect hidden: within each case's two pictures' spread). `888 logs29` (`test_g29a.json`): in the hills' abandoned camps and bandit caches 10 big branches, all solid by their boxes, no small one boxed; of the five walked into she climbed over four (25 and 50 cm high) and one held her, none walked through; with `rd.Logs29` 0 the tallest (`SM_Branch_medium2`, 50 cm) was not solid and she walked through it. No plant of the tables' logs stood near the points visited: their rule is not tested in play. `888 croft29` (`test_i29a.json`, round i29): two Tobin's Crofts found and laid (ell-03 at (237, 1543) m, compact-35 at (1978, -1750) m), each laid again with the switch 0 and 1: with 1 nothing floating, no thatch outside a building, no pile hanging and nothing unheld (184 and 217 kit pieces). With 0 neither showed the fault either: both stand on flat ground. NOT SHOWN: the user's floating thatch was not reproduced here, and the fix is judged on the fixed case alone; the step records NOT SHOWN instead of failing. NOT DONE: the plan's sink changes (the scale and lean before list 18's sink, the clumped bushes sunk as bushes) and `978 debris` (the hills' litter made "c"): the causes measured were the offset and the seat, and the logs are told by their mesh's name in play.

### PR 4: locks, witnesses and the villagers' steps (C++ `RDList29c.cpp`)

Its tests are `888 lockwarn29,witness29,steps29 -Light`.

- **What:**
  - **A warning before a lock:**
    - The prompt names the risk: "break the lock: loud, the farmers will hear" / "pick the lock: quiet, X can see you".
    - Picking or breaking with someone in reach needs F held (or F twice within 2 s) after a warning line naming who would notice.
    - With nobody in reach the warning says "nobody near".
  - **Hearing:** a pick is quiet, heard within 3 m only. A break is loud.
    - Hearing is cut by walls: a closed house's door between her and the listener halves the reach, and two walls stop it (traced on the town and wild pieces' collision, as the hotel's storey rule).
    - Seeing keeps its line of sight.
    - The villagers' and farmers' own rule asks the same.
  - **The steps:**
    - The villagers', farm folk's and guards' way to a house ends at the stair's foot (`DoorOut15` moved out past the flight, measured from the step cubes).
    - Walkers climb the flight along its middle, their height from the step under them.
    - The step cubes are blocked cells in list 22's grid.
- **Switch:** `rd.LockWarn29`, `rd.Hear29`, `rd.Steps29` (each 0: the rule before).
- **The test:**
  - The warning line names a farmer standing 10 m off, and no lock is opened by one F press.
  - A farmer inside a closed house 8 m off does not hear a pick and does not hear a break through two walls. A farmer in the open 20 m off hears the break.
  - A villager's walk to each house door: the walker's feet never pass inside a step cube's box (sampled every tick).

**Done** (2026-12-18): the warning: at a locked box the prompt names the risk ("loud" for a break, "quiet" for a pick) and who would notice it, heard or seen (two by name, then "and n more"), or "nobody near"; with someone who would, the first F only warns, its line naming them, and a second F within 2 s picks or breaks. F held is not taken: F twice is. The hearing: the cause was `RDList14i.cpp`'s `AlertWildFolk14`, where every person within 30 m of the box heard a pick or a break by a plain 3D distance, through any wall and shut door, in bed too. Now a pick is heard within 3 m and a break within 30 m, traced from the lock to the listener's ear on the wild pieces' collision: one wall or shut door between halves the reach, two stop it; a point in a Closed Structures building's lifted inside is traced at its shell on the ground. Seeing keeps its line of sight. The steps: the households' door point (`DoorOut15`, 1.4 m out of a house's doorway, the farmhouse's 1.8 m out of its wall) lay on the flight before the door, and every walk home ended there at the ground's height. It is moved past the flight's foot, measured from the step cubes, now recorded on their chunk; a walker home climbs the flight's middle to its top step and goes in from there, its height the highest step top within its feet's reach. The cubes were already blocked cells of list 22's grid (placed props with collision). `888 lockwarn29` (`test_g29b.json`) passed: a farmer put 10 m from her (11.1 m from the box, one wall between, his reach halved to 15 m) was named in the prompt and in the warning; the first F broke nothing, the second broke the lock; with everyone moved 150 m off the prompt said "nobody near" and one F broke it; with `rd.LockWarn29 0` one F broke it at once (the fault SHOWN). `888 witness29` (`test_h29a.json`) passed in Immersive Interiors and in Closed Structures: a farmer asleep 26.8 m from a locked crate with two walls between stayed calm through the Rogue's pick and the Warrior's break; with `rd.Hear29 0` he heard both and turned on her (SHOWN); by day, the crate's building's door open, a grown-up 8.0 m off (8.9 m in Closed Structures) with no wall between heard the break and turned on her. `888 steps29` (`test_i29a.json`, Wynne's Holding: one flight of six steps) with `rd.Steps29 1`: no sample's feet inside a step cube (2044 samples in the evening, 1401 at dawn), the flight climbed (three climbs begun, two gone in from the top), all three of the household indoors at the end, and at dawn they came out 0 to 57 cm from the flight's foot. With `rd.Steps29 0` nobody's way crossed a step cube either (24659 samples in the evening, 3318 at dawn, the household out 86 cm from the foot): the walk home is swept against the cubes, so a walker stopped at the flight and was put in after three tries. The fault is NOT SHOWN; the step records NOT SHOWN instead of failing (5ef9f2bf). The user's own case, an abandoned village, was not reproduced: the nearest five had flights but one person each with no home, who never came near them (`test_g29b.json`).

### PR 5: the map teleports to any place on it (C++ `RDList29d.cpp`)

Its test is `888 maptp29 -Light`.

- **What:**
  - With `rd.MapTeleport` on, every mark the map draws is a target: found places, landmark towers (the Broken Tower is one: `TowersFound22` and the landmarks' own marks), lookouts, cave mouths, waystones, quest places, roamers' and giants' marks, and any point of ground.
  - The hover names the nearest mark within its pick radius.
  - A tower's target is its foot's door side (`WildTowerSite13`), or its cave mouth when one stands there.
- **Switch:** `rd.MapAnyTp29` (0: found places only).
- **The test:**
  - For each mark kind on the map near her, the step clicks on it with teleport on: she lands within 30 m of it on dry walkable ground.
  - A Broken Tower is among them, its name read from the hover.

**Done** (2026-12-18): every mark of the wilds' map named by the hover and taken by a click with `rd.MapTeleport` on, revealed or not; a tower's target its foot by its cave's mouth; every other a stand toward where she was, clear of the thing, put down as the map's teleport puts her and her capsule tested there; where no stand within the rings is dry ground she can stand on, the search goes out to 200, 500 and 1000 m and says how far (`GetLastMapTp29`'s ninth field). `888 maptp29` (`test_d29b.json`): fourteen kinds clicked, a Broken Tower among them ("teleported to tower Broken Tower", landed 26.8 m from its middle, outside its foot); the cave, waystone, village, camp, body, nest, wall, grave, house, herb patch and spawn within 22 m; the lair 44.9 m off (its search went to 45 m); the lookout "Grey Lookout" and the landmark "Beacon Stone" 268 and 313 m off: nothing within 200 m of them was ground she can stand on (the first round, d29a, refused both with "nothing to stand on"). The two far landings are in `TODO.md`.

### PR 6: Brokenspire's ground blends into the farms (C++ `RDList29e.cpp`; `887 materials`)

Its test is `884 edge29 -Light`.

- **What:**
  - Past the town wall, the town's ground mesh fades over a 30 m band to the wilds' ground colour and layers.
    - At the section's edge, the town ground's vertex colour carries the wild ground's sample: biome tint, grass and earth, and the fields' rows.
    - The material blends to the wild ground's look by a fade weight in the vertex alpha.
  - The wild chunks under the section's edge are no longer sunk within the blend band: their own ground shows, and the town's ground is cut short of it.
- **Switch:** `rd.EdgeBlend29` (0: the hard edge).
- **The test:**
  - Pictures across the edge from the farms' side, at the four sides of Brokenspire's wall.
  - The colour step at the section's edge is read on a line of pixels across it (the step against the gradient either side): with the switch off the step shows; on, it is within the band's gradient.

**Done** (2026-12-18): the line was two materials meeting on the section's straight edge: the town's ground (`M_IV_Ground`, its grass in its own olive) drawn on outside the wall to the edge of the town's square, the wilds' (`M_RD_WildGround`, the farms' green) from there; the heights already met. Not as the plan had it: the chunks stay sunk under the whole square, and the town ground's triangles outside the wall are drawn instead by a band in the wilds' material on the same vertices (no seam in height, nothing to fight in depth), eased from the town's look at the wall's foot to the world's own sample 30 m out (`rd.EdgeBlend29BandM`); `887 edge29` is a measure (the town's grass and earth as the wilds' material draws them, `EdgeTownTint29` and `EdgeEarthTint29`), no material changed. The second round's line (g29f) was the chunks' rim lit by the sunk heights inside the town's hole; outside the hole and on its rim they take the land's own (`Edge29Rim`). `884 edge29` (`test_h29i.json`), Brokenspire's four sides at noon, off and on from one place 12 m out on the farms' side: the colour's jump across the edge 70.7, 38.8, 52.5 and 21.9 off (-X, +X, -Y, +Y), 9.8, 11.1, 3.0 and 13.1 on; the edge's step against the steps either side 10.2 and 6.7 off where the line showed most (+X, -Y), 2.0 and 0.8 on. The wilds' plants still stop 6 m past the edge, a line of plants the band does not touch (recorded, not judged); the other wild towns' edges were not measured. The review of PR #285: the band tells a sunk vertex by the town ground's own flags (`TownGroundSunk29`; told by depth, the ruts' lows and the hollows outside the wall had left specks of the town's look in it) and finds the ground by the section's pointer, else by its name's start as the clutter does; `887 edge29` waits for its probes' shaders (`RDEditorPlay.finish_asset_compiles`, a C++ build first), checks every wire, and refuses means outside the textures' plausible colours before it sets or saves anything.

### PR 7: no shimmer on dark walls lit from inside (C++ `RDList29f.cpp`)

Its tests are `884 shimmer29,shimmer29v -Light` (Brokenspire, Vel Morrath).

- **What:** list 27's far shadows for thatched buildings are extended to every building lit inside: timber, stone, and every city's style.
  - Lights inside a building cast shadows out to 45 m.
  - Beyond that, a building's inside lights are off when she cannot see in (no open door, no window toward her), as `rd.LitWhenIn`.
  - The walls' own material is checked for MegaLights' noise: `rd.TorchMega26`'s rule is extended to the interiors' lights.
  - Measured by the pan probe of list 23 (`sparkle_hf`) on the user's two spots (Brokenspire's apothecary side, Vel Morrath's street at 05:16) at 20, 30 and 40 m.
- **Switch:** `rd.Shimmer29` (0: list 27's rule).
- **The test:**
  - A slow pan at night across a lit timber house at 30 m, the sparkle read on the wall's box with the switch off and on.
  - It must be shown failing off. NOT SHOWN is written if no difference is measured.

**Done** (2026-12-18): list 27's far rule (`rd.ThatchFar27`) took a building by its style alone, thatch; inside every other building a light cast no shadow from 18 m (`rd.TownLod`'s near rule) to the 45 m it is drawn, and its light passed the walls. `rd.Shimmer29` 1 takes every building lit inside but Heaven's, the castle and the skyscrapers (2: Heaven's too; 0: list 27's rule): its lights cast their shadows as far as they are drawn, through MegaLights with their own shadow (`rd.Shimmer29Mega` 0), and `rd.ThatchFar27` stands down while it is on. `884 shimmer29` (Brokenspire's apothecary, a timber store, at 22:00) and `shimmer29v` (a home in Vel Morrath's street at 05:16), round h29j (`test_h29j.json`): five settings at 20, 30 and 40 m, twice each in one session, read by the leak (the lit wall's mean brightness less the same wall dark) and the specks (small clusters of pixels brighter lit than dark, net, as a share of the wall's box). Off: Brokenspire 1.2, 0.95 and 0.0 grey levels and 0.71, 0.43 and 0.02 %; Vel Morrath 10.25, 6.8 and 1.35 and 3.47, 3.67 and 2.65 %. MegaLights' own shadow: Brokenspire 0.3, 0.2 and 0.0 and 0.18, 0.11 and 0.00 % at 24.6 frames a second against 24.0 off; Vel Morrath 1.3, 1.05 and 0.1 and 0.07, 0.24 and 0.14 % at 22.2 against 22.0. Out of MegaLights (list 26's rule for a casting torch, the default when the run was made) fixed Brokenspire at 19.7 (-18 %) and not Vel Morrath (2.6 grey levels and 2.27 % at 20 m) at 12.4 (-44 %); MegaLights with virtual shadow maps fixed both, at 19.8 and 12.3; the lights cut past 20 m while she cannot see in (`rd.Shimmer29ShadowM` 2000) fixed Brokenspire alone, at 19.8 and 12.5. So the default is MegaLights' own shadow (e67a7226, set after h29j: the step has not run on a build with it, TODO.md). NOT SHOWN: list 23's pan sparkle (`sparkle_hf`), the plan's measure: in round g29g (`test_g29g.json`) the lit pans with the switch off sparkled no more than 1.2 times the dark ones at every distance while the leak read 3.7, 1.6 and 0.4 grey levels (Brokenspire) and 14.4, 10.4 and 2.2 (Vel Morrath); the step records it and does not judge by it. Heaven's buildings (`rd.Shimmer29 2`) were not measured. The review of PR #286: with `rd.TownLod` off a light built with no draw distance (0, unlimited) never cast and was never cut, so a draw distance of 0 is read as `rd.TownLod`'s 45 m for the shadow and the cut, as list 27's rule reads it; and `884 dist16`, which wants no light casting beyond 20 m in the six cities, runs with `rd.Shimmer29 0` and `rd.ThatchFar27 0` (`with_shimmer29_off`, recorded in its `switches`), since both rules cast the lit buildings' lights to 45 m by design; no other step counts casting lights by distance (neither has run since).

### PR 8: no stutter in a walking line (C++ `RDList29g.cpp`)

Its test is `884 stutter29 -Light`.

- **What:**
  - Townsfolk and the square's shoppers on screen within 40 m move every frame along their path (their significance interval keeps their thinking, not their steps), with the step's speed spread over the interval.
  - A walker behind another keeps the leader's speed and a gap, not stop-and-go (`rd.Unstick25`'s wait eased).
- **Switch:** `rd.Smooth29` (0: steps at the interval).
- **The test:**
  - In Brokenspire's square at 11:00, the step records the positions of every walker on screen within 40 m for 10 s.
  - The jerk is each walker's frame-to-frame speed change over its mean speed. The 95th percentile is read with the switch off and on: on, under 0.5 of off.
  - A short picture series.

**Done** (2026-12-18): the stuttering line was the procession's file: its leader's distance grew in 20 cm steps of his trail, each walker behind caught up at 110 cm/s and stood, and a walker's step under 3 cm a frame played its stand clip and restarted its walk from its first frame. Now the leader's distance is continuous, each walker keeps the one before's speed and eases its gap at a bounded rate, and a walker's clip follows its distance's speed (walk from 12 cm/s, stand under 4); the townsfolk and the square's crowd drawn within 40 m (`rd.Smooth29Reach`) step every frame, their thinking still at the significance interval. `884 stutter29` (`test_b29b.json`), three runs in one session at 11:00 (off, on, off): the 95th percentile of the jerk 0.84 and 0.60 off against 0.21 on; the procession's walkers stood still in 23 % and 27 % of their frames off (5 of 6 stuttering) and in none on.

### PR 9: the square at dawn and dusk (C++ `RDList29h.cpp`)

Its test is `884 dusk29 -Light`; the measure is a packaged run at 4K.

- **What:** first measured by hour.
  - Brokenspire's square at 07:00, 11:00, 17:00 and 18:00, at the fire baskets.
  - Read with `-RDPerf`'s `gpu25|` passes and `cpu25|` systems (a Development package), and with `rd.Hide25`'s parts.
  - The cause named by the measure is fixed without lowering the look. The likely ones:
    - the fire lights' shadows recast every frame as they flicker: shadows cached, the flicker in the intensity only;
    - shadow-casting lights switching on together at dusk;
    - the crowd's churn.
- **Switch:** `rd.Dusk29` (0: as before).
- **The measure:** fps by hour before and after in the Shipping package (`perf_mistward.ps1 -Hours 7,11,17,18`, a new option). The pictures at each hour are compared for the look.

**Done** (2026-12-18), the cause read from the code, its gain NOT SHOWN: what differs in the square at 07:00, 17:00 and 18:00 from 11:00 is the sun, low (16 degrees at 07:00 and 17:00, at the horizon at 18:00, still casting) and turned by the day's clock four times a second; every turn of a directional light is a new key of its virtual shadow map's cache, so the frame after it is drawn uncached and the next one caches again, and with the light near level each page's column runs through the whole town. `-RDPerf` never saw it: it set the hour every frame, so its sun stood still. The fire baskets' flicker sets their intensity alone (their shadows stay cached), and no light switches on at 17:00 or 18:00. The rule (`rd.Dusk29` 1; 0 by default since PR #282's review: its gain NOT SHOWN, the Shipping package's by-hour measure decides): while the low sun (under `rd.Dusk29SunLow`, 30 degrees) turns inside a town's walls, `r.Shadow.Virtual.Cache.ForceInvalidateDirectional` 1, the engine's own setting for a directional light that moves often (every frame drawn one way, not two heavy frames a turn), put back when the sun is high or still, she leaves the walls, the switch goes to 0 or play ends (`rd.Dusk29Sun`); the clutter's movable instanced pieces with no world position offset cached as static shadow casters once their count has held 3 s (`rd.Dusk29Clutter`). The look is the same: the same sun, the same shadows. `884 dusk29 -Light` (`test_g29h.json`): she 4.5 m from the square's middle fire basket, the clock running, at each hour turns of 4 s off, on, off, on (the order swapped every other hour), then the sun's rule off, the clutter's rule off, the sun in 1 s steps and the clock stopped. The rule held at 07:00, 17:00 and 18:00 and not at 11:00 or with the switch off; 69 of the clutter's 114 components were cached as static (5 with world position offset left); of the square's 43 lights (4 fire baskets, 10 torches, 29 others; 23 casting) none moved and none was cast again in every frame, only a few 33 to 51 m off 1 to 5 times in 4 s (the near rule's distance). The editor drew 7 frames a second, its GPU 80 to 100 ms a frame, and its frame times did not move with the rule: the medians off and on at 11:00 139.8 / 127.3 and 136.3 / 125.3 ms, at 17:00 126.8 / 126.4 and 123.8 / 149.9, at 18:00 145.8 / 151.4 and 149.3 / 150.8, at 07:00 130.3 and 132.3 / 134.8; the p95s 148 to 187 ms both ways; two turns of one setting differed by up to 26 ms. The clock stopped read within the same spread as the clock running (135.8, 125.8, 135.3 and 147.8 ms at 07:00, 11:00, 17:00 and 18:00). Only 18:00 was slower than 11:00 in the editor (148.6 against 133.5 ms, the GPU 95.3 against 86.4). Two turns were not drawn and are left out: 07:00's first off turn (GPU median 2.3 ms) and 17:00's sun rule off (0.6 ms). The pictures off and on at each hour show the same light and shadows by eye (the walkers moved between them). The plan's packaged measure by hour (`perf_mistward.ps1 -Only square:Brokenspire -Hours 7,11,17,18 -Clock -Dusk29 0|1`, `perf_doc.py`'s "List 29: the square at dawn and dusk") is written and not run: left to PR 26.

### PR 10: the volcanoes' frame rate (C++ `RDList29i.cpp`)

Its test is `888 volcano29 -Light`; the measure is the Shipping package at 4K.

- **What:**
  - First found: a trace (`-RDTrace25`) of the volcanoes' frame against the hills'.
    - The frame is longer than every thread: a wait. The candidates are the lava's emissive ground, steam and ember Niagara, the cone's chunk streaming and its far land, and `rd.QualityBiomes27`.
  - The cause the trace names is fixed without lowering the look.
- **Switch:** `rd.Volcano29` (0: as before).
- **The measure:** fps at the volcanoes' places of `-RDPerf` before and after (13.8 to 22.6 now). Written in `docs/performance.md`, NOT FAST if under 25.

**Done** (2026-12-18), the trace's part read from the census: the volcanoes' frame was bound on the game thread (47 to 52 ms read at 1280 x 720, the GPU 12 to 16 ms), and the cause was the monsters' bodies: 348 skeletal meshes round her, 11 drawn, 228 of the unseen ticking their poses every frame (`VisibilityBasedAnimTickOption` always). `rd.Volcano29Anim` ticks a far body's pose only while it is drawn (a montage and its notifies still tick). The far effects (3 paused) and the far lights' shadows (none were casting) gained nothing measurable, and the lava's lights, ribbons, ash and fires cost 0.5 to 2.3 % each (their own switches, not changed: they are the look). `888 volcano29` (round i29's i29k, `test_i29k.json`; a volcano at (61.6, -55.5) km, three views a turn apart, 1280 x 720 in the editor): 21.3 fps off against 40.6 with the fixes (x1.90; the anim fix alone x1.89), the game thread 47 to 52 ms against 22 to 27, the hills' 38 to 49 fps unchanged in mode 1; the look kept (each view's pictures with and without within their noise: the floor 0.73 to 0.90 of 3 grey levels, the far edges 0.004 of 0.08). The volcano against the hills: x0.53 off, x0.94 with. FAST in the editor; the Shipping package's 4K measure is PR 26's. After PR #302's review (the generator's own effects left alone; only a looping, unpooled effect already showing particles paused) `volcano29` passed again (round r29's r29k, `test_r29k.json`): 26.3 frames a second off, 56.9 with the fixes, the volcano against the hills x0.58 off and x1.15 with, FAST.

### PR 11: the marshes wet, and Nature Water FX (stage `978 water`; C++ `RDList29j.cpp`)

Its tests are `888 marsh29,waterfx29 -Light`.

- **What:**
  - **Marshes and wetlands:**
    - More still water: pools where the noise is under -0.02, sizes 4 to 30 m, the water at the pool's rim height.
    - Wet ground over the whole biome: list 28's wet layer by the marsh's share, wetter in hollows.
    - Puddle and wet patch decals in 32 m cells (list 28's decal pool, `M_D26_Puddle` and Medieval_Lake_Village's puddles).
    - Reeds at the pools' edges.
  - **Nature Water FX:**
    - `978 water` imports the pack (from the library, `WaterNat36fd89902f26V1`) and compiles its systems (`952`).
    - The game plays:
      - its splash where she or a monster enters water;
      - its wake behind her while she swims or wades, and behind the horse;
      - its streams on the rivers' steep runs and its waterfalls where a river drops over 2 m;
      - its small geysers' steam in the hot springs of the geothermal caldera;
      - an impact splash where rain falls on the harbour and the lakes near her.
    - Every system is screened on the water it plays on, by day (`graymourne.md`'s rule).
- **Switch:** `rd.Marsh29` (0: list 28's marshes), `rd.WaterFx29` (0: no pack effects).
- **The test:**
  - A marsh chunk's share of water and of wet ground, against the switch off.
  - Pictures.
  - The effects: each kind counted alive where its rule puts it (her splash on entering, the wake while swimming, a fall's stream). Each kind's picture on the water.
- **The measure:** fps in the marshes and the harbour, with and without.

**Done** (2026-12-18): list 28's marsh pools dipped the drawn ground only, from 0.45 of the marsh shapes' blend, so the few there were stood under the walked ground. The pools (`FRDWildWorld::MarshPools29`) are in the walked ground (`LandHeight`: the roads, rivers and collision follow them) and the drawn (`Sample`): a 120 m noise with a ragged 26 m edge, from 0.3 of the blend, still water where it is low, its face 10 cm under the land round it, its floor 1.1 m down at most (she wades, never swims); wet spots between them (a 14 m noise's highs) and the pools' rims go into the ground's wet layer (`FRDWSample::Marsh29`) and the decals' new placement `marsh` (`marsh_wet29`, `WetPatch`, 60 a hectare); the reeds and lilies come from the chunks' own near-water rule. `rd.Marsh29` is read as the world is made, and the save's `WorldVersion` is 8 (a save of 7 or less loads at Brokenspire). `978 water` copies Nature Water FX in from the vault cache and puts ten of its systems on the generator; in play (`rd.WaterFx29`) they play near her from a pool of components, capped by kind. `888 marsh29` (`test_g29c.json`): the marsh `rd.GoToBiome marshes` found, the ground within 120 m sampled every 2 m (11289 points, all marsh): with the rule 36.5 % water and 52.8 % wet (its mean 0.27), the deepest pool 0.49 m, the walked ground the drawn (0.0 m); the world of before had no pool there (0 %, 0 % wet) and its walked ground stood 0.10 m over the drawn. With the world made again each way by the pool: on, water there (its floor walked 34.7 cm under its face), its rim's wet layer 0.95, a marsh decal among the 9 within 40 m, she waded 25.1 cm deep and did not swim; off, no water, the rim 0.0, no marsh decal. `888 waterfx29`: dropped into the pool her splash was made at her (0.0 m) and her wake followed her in the water (0.07 m); the rain's three impacts near her all lay on water; a river's fall (a 2.73 m drop, 2 live within 0.1 m) was seen in its pictures (3.07 grey levels in its box against 0.4 of noise); with `rd.WaterFx29` 0 none of them. NOT SHOWN: the river's stream (2 live) and the hot spring's steam (1 live) were alive at their places and not seen in their pictures (1.91 against 1.04 of noise, 0.85 against 0.61); the monsters' and the horse's splashes and the cities' fountains (nothing in the step drives them); the rain's impacts were pictured, not screened. NOT DONE (the plan's review, item 8): the wells, the dungeons' fountain rooms, the sewers' channels and the caves' flooded tunnels. The frame rate in the marshes and the harbour with and without is left to PR 26. The review of PR #283 (not built or run yet): a save records the world it was made in, version 8 with the pools and 7 without (`URDSaveGame::WorldVersionFor29`), and a load where the world will be made the other way drops its wild state as an older save's does; the rain's impacts are each Niagara's own (its pool, auto release), played to their end, `WaterRainMax29` a second (24), where every 0.35 s look had let all of them go and cut each ring off; a fall, stream, steam or fountain no longer wanted is deactivated and its particles die out (it was hidden at once), a component is taken again only once its system has ended, and one playing keeps its place until a newcomer is 15 % nearer or it is 15 % past the reach (two at the cap's edge swapped every look); the fountains are capped too (`rd.WaterFountainMax29`, 4); a river's last run shorter than half a run is merged into the one before it (a few metres' leftover passed the slope test); the test's `SetMarsh29World` flips the flag only once no chunk, regrid or far land job is in flight (`TryFlipMarsh29`: no chunk, regrid or far ring asked meanwhile, then every chunk dropped and those round her made again; `888 marsh29` waits for it and records that what Init made keeps the world's own setting); `888 waterfx29` puts her feet 2 m over the pool's face (her middle was put 1 m over its face: 2 m less her half height) and records their height as she is put.

### PR 12: the peaks alive (stage `978 peaks`; C++ `RDList29k.cpp`)

Its test is `888 peaks29 -Light`.

- **What:** in the "mountains and peaks" (and the plain "mountains"), near her and where she looks:
  - **Wind:** blowing snow off the ridges (a Niagara from the library's snow packs or our own), the pines swaying (`wind28.json` takes the peaks), gusts heard.
  - **Birds:** crow flocks (`NS_Crows_01`, imported) circling the crags, and a lone soaring bird.
    - The soaring bird is a skeletal eagle made in Blender (`blender_numpy/eagle29.py`: a body, wings and a glide-and-flap clip) if no pack has one.
  - **Animals:** mountain goats on the ledges (the project's Tripo goat, its herd rule from list 13) and wolves.
  - These spawn only within sight: in the cone of her view within 400 m, and none behind her.
- **Switch:** `rd.Peaks29` (0: as before).
- **The test:** standing on a peak for 30 s: blowing snow, a flock and a herd within her view, counted. A picture.
- **The measure:** fps on the peaks with and without.

**Done** (2026-12-18): in the peaks' biomes ("mountains and peaks", "mountains"), near her and in her view only (a cone of 50 degrees either side of the camera's way within 400 m, nothing behind her; a thing laid goes once it is 30 degrees more out of it), the ground read in 50 m cells classified on a worker from the world's own functions (ridges, crags, ledges, gentle ground): plumes of blown snow of our own off the ridges along the sky's high wind (camera-facing puffs of one instanced component; no pack of the project has a blown-snow Niagara system), flocks over the crags by day (Volstok District's `NS_Flying_Birds_01a` as a stand-in: `NS_Crows_01` is not in the project), a lone soaring eagle made in Blender (`eagle29.py`: 400 triangles, a 2.12 m span, nine bones, its Glide looped and its Flap played now and then; no pack has an eagle, hawk or vulture), herds of 3 to 5 goats on the ledges and a pair of wolves on gentle ground (wild animals of a herd of their own), gusts every 6 to 14 s cut from the library's mountain wind (it has no short gust: its gust files are steady loops), and the mountains' pines in `wind28.json`'s biomes. `888 peaks29` (round i29c, on the list's test build): at a stand of 2 ridges, 194 crags and 8 ledges within 400 m, in her view at most a plume (14 puffs drawn), 2 flocks, 3 goats and the eagle; nothing live beyond 54.5 degrees of her view's way; turned round, none of the first view's 7 things stayed; 3 gusts in 30 s; none with `rd.Peaks29` 0; in the editor's window 66.5 frames a second with, 68.0 without, 65.7 with again. The round failed on its screening alone: the near flock showed in the pictures as 4 to 6 dark specks, but the step had averaged its box with two boxes of bare slope; it screens a thing only where it stands clear on the screen and reads a flock by its dark specks now (24, 20 and 20 with it on i29c's pictures, 0 without), and ran again in rounds p29, q29 and r29: in q29c a flock 81 m off showed 33 and 20 dark specks with it and 2 without (judged against the open sky beside it after that round); r29c (`test_r29c.json`) passed every count and condition, with no flock or plume clear on its screen (the near flock's box over the ground, the rest past 150 and 300 m), so its pictures were said, not judged. Not measured: the wolves (none laid in the view), the pines' sway, the frame rate at 4K (`TODO.md`).

### PR 13: lava, ash and burned land in the volcanoes (stage `978 volcano`; C++ `RDList29l.cpp`)

Its test is `888 lava29 -Light`; after PR 10.

- **What:**
  - **Import:** `978 volcano` imports VolcanoLand's lava (`M_LavaMaster`, `MI_SimpleLavaFlow`, `MI_StaticLava`, `NS_LavaFountain`, smoke) and PureNature_Volcano's burned trees, dead bushes, volcanic grass and cooled lava from the library. Then `869`.
  - **Rivers and pools:**
    - Lava rivers follow the world's own drainage in the volcanoes (the rivers' model with lava in place of water): long ribbons on the ground, made per chunk with the flow material laid along them.
    - Lava pools are the volcanic biome's ponds.
    - Both glow and light the ground near.
  - **Harm:**
    - Standing in lava burns her (fire damage once PR 14's types exist; until then a burn), at a rate by tier. It counts with her fire resistance.
    - The glowing ground near lava (2 m) heats her.
    - Monsters keep out of it.
  - **Ash:** ash flakes fall round her in most of the volcanoes (one Niagara on her, its density by the biome's share), embers near the lava.
  - **Burned land:**
    - Burned trees and dead bushes replace the volcanoes' trees.
    - Burned grass covers the ground.
    - The ruins and houses in the volcanoes are the burned kinds (list 18's burned cottage, charred beams).
    - Some houses are burning: plain Niagara fires in their windows and on their roofs (VolcanoLand's `NS_FireLoop`, not the VDB packs).
- **Switch:** `rd.Lava29` (0: list 28's volcanoes).
- **The test:**
  - Lava rivers and pools counted near her (length and area).
  - She stands in lava and loses hit points at the rate; with a fire resistance of 50 %, at half.
  - A monster's path round a pool.
  - Ash particles alive.
  - Burned meshes counted against the green ones.
  - Pictures by day and by night.
- **The measure:** fps in the volcanoes after PR 10, with and without this PR, at 4K. It must hold PR 10's gain within 10 %.

**Done, its first part** (2026-12-18, PR 13a: the lava; the ash, the burned land and the burning houses are PR 13b): lava rivers start on a cone's flank or a caldera's or lava field's ground and are traced down the land in 30 m steps, stopping short of the biome's edge, fresh water, the sea and the towns (a river with no lower ground ends in a pool); 2 to 4 pools a volcanic region, 7 to 20 m across, dug to their level. Both are made with the world at Init on salts of their own, so the rivers, lakes, ponds, channels and roads are as they were; the save's `WorldVersion` stays 7. In play the rivers are ribbons on the drawn ground within 300 m (`MI_SimpleLavaFlow`, its V along the flow), the pools and the cones' gullies the chunks' lava sheet in `MI_StaticLava`, with up to four point lights within 60 m. Standing in lava burns her `Lava29BurnShare` of her health a second by the area's tier (8 to 13 %), within 2 m of it the heat 1.5 to 2.5 %, both typed Fire through `HurtByTrap`, an entry counted once; the wild monsters turn off a lava line ahead and draw no wander point in it. `978 volcano` puts the two materials on the generator. `888 lava29` (`test_i29b.json`, a world of 8 rivers, 3.4 km in all, and 43 pools): at a pool 50 km out in the geothermal caldera (tier 30), 171.7 sq m of lava and one light within 500 m of her; in it 3.2 s she burned 3 times, 54.6 of 140 hit points (18.2 a burn: 0.13, the band's), typed Fire, one entry, and one more after 2.6 s out; 1.3 m past the lava's own edge on her side (6.7 m from the middle, the found radius 7.39 m) the heat twice, 7.0 hit points, no burn; a Rat laid across the pool hunting her never stepped in it in 86 samples over 20 s (261 turns). With `rd.Lava29` 0 no ribbon, light or burn, and the Rat ran straight through (44 of 83 samples in the lava): the fault SHOWN. Not measured: the ribbons (no river within 500 m of the test's pool), a fire resistance (none until PR 15, which is to read `HitType29` in `HurtByTrap`), the frame rate at 4K, the pictures by day and night taken and looked at only (`TODO.md`).

**Done, its second part** (2026-12-18, PR 13b: the ash, the burned land and the burning houses; on PR 13a's lava): `978 volcanopacks` copies PureNature_Volcano and VolcanoLand from the launcher's vault cache into Content; `978 ash` puts PureNature_Volcano's `FXS_Hanging` (the ash), DwarvenCitadel's `NS_Embers`, VolcanoLand's `NS_FireLoop` and House Forge's `MI_Wood_Burnt` on the generator from `ash29.json`; `978 burned` appends `burned29.json`'s burned trees, dead bushes, burned grass, death bells and branches to the three volcanic biomes (laid only with `rd.Lava29` on) and marks the green entries of those kinds to keep 15 to 50 % of their plants. In play the ash is laid on 18 m cells within 40 m of her, a cell kept by the volcanic share eased from 0.3 to 0.8 (8 at most, 7 m up), the embers at the nearest lava within 30 m (4 at most); a wild place whose middle is volcanic has its wooden slots charred, 4 to 8 charred beams strewn 3 to 14 m from its middle, and `rd.Lava29Burning` (0.35) of its houses burning, two windows and the roof each, the nearest 12 fires within 60 m laid and 3 lights. `888 ash29,burned29` (round i29c, on the list's test build): at `rd.GoToBiome volcanoes`' point (the biome's edge, share 0.484) the ash's 8 components shown with 2000 particles and none with `rd.Ash29` 0 or `rd.Lava29` 0; by a pool 12.2 m off one ember component with 39 particles; none in the plains. Within 150 m 259 burned plants with the switch on, none off; the green 1442 on against 1445 off. The village Grayholt with every house burning: 142 of 158 wooden slots charred, 8 houses burning, 24 fire spots, 12 fires shown with 453 particles and 3 lights, none with the switch 0. The round failed on two things: no beam laid (every terrace refused, and a village's beams fall on its square's pad: refused only on a terrace's ramps and wall bands now) and she not inside a volcano (the command's point is the biome's edge: the step walks in to a share of 0.75 now); neither step has run since. Round h29c had crashed on the renderer's place and scale ensures before the steps moved her: every spot, light and ribbon is checked by `RDLaySane23` before it is laid and the steps run with `rd.Degen28` 0.5. Not shown: the green plants thinned (3 fewer of 1445), the effects in the pictures (taken, not screened), the frame rate at 4K (`TODO.md`).

### PR 14: damage types (C++ `RDList29m.cpp`; stage `979_damage29.py types`)

Its test is `868 types29`, `888 types29 -Light`.

- **What:** the frame for everything after it.
  - `ERDDamageType` holds: None, Slash, Pierce, Blunt, Fire, Cold, Lightning, Wind, Shadow, Necrotic, Radiant, Force, Psychic.
  - A hit carries its type. The generator's `HitElement` becomes the type, set at every place a hit is made. "weapon" becomes the weapon's own type, so Brittle Bones still takes every weapon type.
  - Elemental Ruin's elements map onto the new types.
  - **Weapons:** `FRDWeaponDef::DamageType`, written by `979 types` from the weapon's type:
    - swords, curved swords and axes slash;
    - daggers, short blades, spears, bows and crossbows pierce;
    - the blunt types (PR 17) are blunt;
    - the Martial Artist's fists are blunt and her chi attacks force.
  - **Spells:** `FRDSpellDef::DamageType`. Every attack spell, curse and Rogue art with damage has one:
    - fire spells fire;
    - Frost Shard and Blizzard cold;
    - Chain Lightning lightning;
    - Shadow Lash, Dark Fire and Void Rift shadow;
    - Bone Spear, Life Drain, Plague Cloud, Blood Nova, Corpse Explosion and Soul Rend necrotic;
    - Singularity force;
    - Starfall radiant;
    - a wind and a psychic spell where one exists (the list's "every attack spell": none of today's is wind or psychic, so `979` also adds a wind spell (Gale) and a psychic one (Mind Spike) to the Mage's and Warlock's tomes).
  - **Monster attacks** (`FRDMonsterDef::BlowType`, `ShotType`):
    - each kind's blow by its weapon or body: claws and blades slash, fangs, spears and stings pierce, fists, clubs and bodies blunt;
    - each shot by its effect: an arrow pierce, a fireball fire, a lightning bolt lightning, an orb force, a dark bolt shadow;
    - Aurorim's beam radiant and his fists wind;
    - written by `979 types` from the kinds' weapon meshes, clips and `RangedFx`, a table in `SourceArt/list29/monster_types29.json` (each kind's reason written beside it).
  - **The HUD:** a weapon's and a spell's type in its line, and the damage numbers' colour by type.
- **Switch:** `rd.Types29` (0: every hit untyped, as before).
- **The test:**
  - Every weapon, spell and monster kind on every map has a type (none missing).
  - A hit of each kind's attack logs its type at `ApplyDamageEx` and her `ApplyDamage`.
  - Elemental Ruin and Brittle Bones still work (`868 spells11`).

**Done** (2026-12-18): `ERDDamageType` (None and the twelve) in `RDDamage29.h`. A hit's type is set round the call that makes it (her swing and bolts, a spell's hurt, a Rogue art, her secondary's blow, a monster's shot, Aurorim's beam, the town guards' and the militia's swords, lightning), else resolved from `HitElement`: "weapon" her weapon's type, a monster's blow its kind's `BlowType`, a spell's element its type; the wilds' people's blows on her are blunt; traps, a burn's tick, a slash's lingering area and a fall untyped. Elemental Ruin targets the type of the last offense spell she cast as well as its element; Brittle Bones still takes every weapon type ("weapon" unchanged). `979 types` types every weapon, spell, art and kind by the plan's rules; `monster_types29.json` holds 113 kinds with each one's reason (blows: 66 blunt, 29 slash, 14 pierce, 3 fire, Aurorim's fists wind; shots: 24 pierce, 10 fire, 7 necrotic, 6 lightning, 5 shadow, 4 blunt, 3 slash, 1 force; Aurorim's beam radiant). `979 spells` adds Gale and Mind Spike (no spell was wind or psychic). The status panel's weapon rows and the inventory read "12 Fire damage", a tome's line its spell's type, and a typed hit's number takes its type's colour. Rounds g29d and g29e failed on 147 untyped item fits: 132 shields', 5 torches', 5 road flares' and 5 ankhs'; a shield held bashes (blunt), a torch and a flare burn (fire), the ankh shines (radiant). `868 types29` (round h29h, `test_h29h.json`, `mistward_castle`) and `888 types29` (round h29b, `test_h29b.json`, the wilds), both on the list's test build: nothing untyped on either map; her dagger on a Rat logged Pierce (14.3) and the Rat kept it; the Rat's bite on her Pierce; the Medic's dart at her Pierce; the Mage's fire spell Fire, Gale Wind and Mind Spike Psychic, learned from their tomes; the two receivers fed directly logged their types (Cold and Necrotic; in the wilds Lightning and Wind); with `rd.Types29 0` every line None and no typed one. Round h29f (PR 21's) found `979`'s `tname` reading `str()` of an engine enum ("<RDDamageType.FIRE: 4>"): no blow, shot or beam type matched a magic type, so no monster would have been given its own magic's Tier resistance (PR 15); it reads the entry's name now (55dad8f3). The review of PR #287: Elemental Ruin's element and type are taken from the same spell (the type its own, else its element's), and while hits are typed the type alone is compared (Fireball, then Gale, then Ruin had boosted fire unnamed beside the wind it named, and Contagion spread both); `979 spells` replaces Gale, Mind Spike and their tomes where they stand and appends them only when absent (taken out and appended again after a stage that appended spells (910, 918, 934 summons), they moved every later spell's place and every weapon's `SpellIndex` pointed at another; `rd_spell_index.repoint_spell_weapons` repoints by name only weapons named as their spell on the heroes' weapons, locked weapons and the level's, not later weapons or item fits); not built or run. Not tested: the other seven maps and the hero menu's, the kinds' and arts' other attacks, Elemental Ruin and Brittle Bones (`868 spells11`), the HUD's colours and lines in a picture (TODO.md).

### PR 15: resistances on armour and monsters (C++ `RDList29n.cpp`; `979 resist`)

Its tests are `868 resist29`, `888 resist29 -Light`; after PR 14.

- **What:**
  - **Armour:** each set's resistance to slash, pierce and blunt, by its kind, rising by tier to at most 75 %, kept beside its flat share. For example:
    - chain: pierce 25 % at tier 1 rising to 60 %, blunt little;
    - plate: slash high, pierce middle, blunt low;
    - padded and leather: blunt better than slash;
    - scale: slash and pierce.
  - Written to `SourceArt/list29/armour_resist29.json` (the kinds, the curve by tier, `910`'s bands).
  - On her, the flat share and the type's resistance multiply: (1 - share) × (1 - resist).
  - **Monsters:** each kind that uses a magic type resists it, by tier:
    - 10 % at tier 1, rising to 75 % at tier 30;
    - a fire elemental, the Infernal kinds and Ashenreach's fire beasts resist fire;
    - an ice kind resists cold.
  - Very high tiers (25 to 30) have a second magic resistance, by their look:
    - demons: fire and shadow;
    - undead: necrotic and cold;
    - machines: lightning and force.
  - Bodies resist by their nature: skeletons resist pierce, are weak to blunt.
  - Weakness is a negative resistance, at most 50 %.
  - Contract beasts keep their 75 % weakness, now given a type by their words.
  - **The HUD:** a monster's resistance and weakness are shown in its name line once she has hit it with that type.
- **Switch:** `rd.Resist29` (0: no resistances).
- **The test:**
  - For each armour kind at tiers 1, 10, 20 and 30, a blow of each physical type: her loss read against the expected.
  - For a fire resister and a skeleton: her fire, blunt and pierce hits read against the expected.
  - No resistance over 75 %.

**Done** (2026-12-18): `979 resist` writes `SourceArt/list29/armour_resist29.json`'s five kinds (slash, pierce and blunt at the game's tier 1 and 30, a line between: plate 20-70 / 10-45 / 5-20 %, chain 20-60 / 25-60 / 3-12, scale 20-60 / 15-55 / 5-20, leather 5-30 / 5-25 / 10-40, padded 5-25 / 10-30 / 15-50) and every armour item's kind onto every map, every monster kind's `Resists29` (the magic it deals and a fire or ice kind by its name 10 % to 75 % by tier, a second magic by its look from tier 25, a body's nature fixed) with their reasons into `monster_resist29.json`, and each contract beast's weakness type by its words. On her (`RD/RDList29n.cpp`) the flat share (capped 0.95), then times (1 - the type's resistance: her set's and her timed terms', capped 75 %), then times (1 + her vulnerabilities, after the cap); on a monster its entries summed by type, capped 75 % and 50 %, before every other factor; the name line shows what she has hit it with. `rd.Resist29 0` is the game before. `868 resist29` (round h29h, `test_h29h.json`, `mistward_castle`): nothing over 75 % in the tables (36 kinds with resistances), the 60 blows of 20 (five kinds at tiers 1, 10, 20 and 30, each physical type) every one as worked out from the tables (plate's slash 16.0, 12.9, 9.45, 6.0; chain's pierce 15.0 to 8.0; padded's blunt 17.0 to 10.0), a real set of each kind worn as expected (Plate Armour, tier 4, flat 0.40: 8.98, 10.37, 11.21), fire terms of +60, +50 and -20 % taking 6.0 (20 x 0.25 x 1.2: the weakness after the cap); Kratos_Flamer fire 90 at tier 1 and 25 at tier 30, Skeleton_Mage blunt 130 and pierce 70 from hits of 100, both 1.75 times on the contract's type only; with the switch at 0 every blow 20 and every hit 100. `888 resist29 -Light` (round i29b, `test_i29b.json`, `brokenspire`): 81 kinds with resistances, the same 60 blows, Daemon fire 90 and 25, Infernal_Skeleton_King29 blunt 130, pierce 70, the six contracts typed (pierce, pierce, slash, slash, slash, blunt) and a pierce hit of 12 on a beast weak to it 21. Round h29b failed on the wild ambusher alone: its hit of 100 killed the tier-1 Rat (40 hit points) and every later hit read 0; the step heals before each hit and hits with at most 0.3 of its health.

### PR 16: the damage numbers on the cards and the balance check (stage `979 balance`; `docs/damage_types.md`)

Its test is `868 balance29`; after PR 15.

- **What:**
  - The tables of every weapon's, spell's and monster's type and every armour's and monster's resistance, written by `blender_numpy/damage29_doc.py`.
  - A balance run (list 12's trials, `880`): each hero against each tier's monsters with and without types. A tier whose fights grow over 25 % longer has its resistances eased.
- **Switch:** none.
- **The test:** the trials' times with and without.

**Done** (2026-12-18): `docs/damage_types.md` (written by `blender_numpy/damage29_doc.py`) holds every weapon's, spell's and monster's type and every armour's and monster's resistance; the cards name the type ("A blow: 20 Slash damage", a scroll's "Its hurt is Fire damage"), nothing with `rd.Cards29 0` or `rd.Types29 0` (`868 cards29`, round j29's j29m; the hero menu's card is on its own level, NOT MEASURED there). The balance check (`868 balance29`, j29m, 35 minutes on `mistward_castle`): the six heroes each against a pack of three of tiers 1, 5, 10, 15, 20, 25 and 30, with list 29's switches (`rd.Types29`, `rd.Resist29`, `rd.Potions29`, `rd.Wards29`) off and on: every fight won both ways but one of the Warrior's at tier 20 off; the fights' summed length with them on against off x1.007, 1.049, 1.011, 1.090, 0.861, 0.876 and 1.038 by tier, none over the 1.25 limit, so no tier was named and nothing was eased (`979 balance` dry says so; `balance29.json` keeps the trial). Tiers 20 and 25 shorter with the switches on: the heroes' own resistances from armour took more off the monsters' blows (taken x0.71 and x0.88) than the monsters' resistances added to the fights.

### PR 17: blunt weapons (stage `979 blunt`; Blender `blender_numpy/flail29.py`; C++ for the flail's chain)

Its test is `868 blunt29`.

- **What:**
  - **New rows in `weapons_table.json`** from the meshes in Content:
    - Mace, Viking Club, Spiked Mace, Troll's Maul (two-handed), Warhammer (Bedvar's), Orc Warhammer, Bone Club, Alien Mace, Scrap Club;
    - Staffs: the Wizard's Staff, the Shaman's Totem Staff, the Primitive Shaman's Staff;
    - two Flails built in Blender.
  - Today's three blunt meshes named as blades (Toothed Bone Sword, Obsidian Knife, Bone Blade) get blunt types and names.
  - Types: mace, hammer, maul (two-handed), flail, staff (two-handed).
  - `who`: the Warrior all; the Warlock maces, hammers and staffs; the Rogue clubs and the flail; the Mage, the Summoner and the Martial Artist staffs.
  - Their grips are measured on their meshes (`854`), their bands copied by `910`, and their sounds the blunt thud (list 15's `items15.json` thud and the pack's hits).
  - **The flail's chain:** a skeletal mesh whose head swings on its chain by its bone (AnimDynamics, or a physics constraint in play), measured so the head follows the swing.
- **Switch:** `rd.Blunt29` (0: the new rows have weight 0 in every draw).
- **The test:** each new weapon is found, held (its grip under her palm, `792`'s rule) and swung by each hero who can wield it; its hit's type is blunt.

**Done** (2026-12-18): fourteen blunt rows in `weapons_table.json`: the Mace, Viking Club, Bone Club, Spiked Mace, Scrap Club and Alien Mace (mace), Bedvar's and the Orc Warhammer (hammer), Troll's Maul (maul, two-handed), the Primitive Shaman's, Wizard's and Shaman's Totem Staffs (staff, two-handed), the Footman's and Knight's Flails (flail), each row naming its heroes (the Warrior and the Warlock all; the Rogue the three clubs and the Footman's Flail; the Mage, the Summoner and the Martial Artist the staffs). `979 blunt` makes them on level 5 and every map: copies of a like's fit (the Longsword for the one-handed kinds, the Plate Knight's Sword for the maul and the staffs, the Dagger for the Rogue: her clips, flinch, death and grip) with the mesh measured on its own vertices and put where the like's frame is in her hand, typed Blunt, sounding `Player.Hit.Blunt` (chosen by name), broken down at the anvil into iron or timber. Per the plan's review the flail is a static haft in her hand (gripped, holstered, dropped and broken down as every found weapon) with its chain and spiked head swung in code (`URDFlail29Component`: Verlet steps under gravity from the haft's tip after her animation), not a skeletal mesh. `868 blunt29` (round i29h, `mistward_castle`, on the list's test build): every row found, flagged and framed with its heroes' fits; held by the Warrior (14), the Warlock (14) and the Rogue (4) with her palm on the handle's line; the Warrior's blows on a Rat logged Blunt (the Mace 33.8, Bedvar's Warhammer 68.9, Troll's Maul 101.4, the Footman's Flail 49.4, the Primitive Shaman's Staff 33.8 hit points); the Footman's Flail hung its head 21.0 cm under the chain's top at rest, swung it 41.9 cm off the rigid line with no link stretched (the chain from 9.4 to 174.2 degrees off the haft), and with `rd.Flail29` 0 never moved it; 4000 draws of tier 2: 229 blunt weapons with `rd.Blunt29` 1, none with 0. Round h29h had failed on a link stretched 2.75 cm in a fast swing (fixed by a last pass at the links' length). Not done: the three blade rows on blunt meshes (Toothed Bone Sword, Obsidian Knife, Bone Blade) keep their names and types. Not tested: the other heroes' swings, the other maps, the sound heard (`TODO.md`).

### PR 18: blunt clips for every hero (Blender `blender_numpy/blunt29_clips.py` through `tripo_build.py`; `979 bluntclips`)

Its test is `868 bluntclips29`; after PR 17.

- **What:**
  - Three clips per hero: an overhead smash, a side swing, a thrust or jab.
  - The two-handed maul and the staffs use two-handed versions (`weapon5_clips.py`'s `solve2`, the long arms of list 10, the wrists within limits, the arms clear of the body).
  - Made for the Warrior (Warrior3), Warlock, Rogue (Rogue2), Mage, Summoner (Summoner5) and the Martial Artist (MartialArtist3).
  - The heroes' clip maps take them by the weapon's type.
- **Switch:** none (the clips are taken by type).
- **The test:**
  - Each hero swings each kind: her palm on the grip during the swing (the in-between measure of `dungeon-heroes.md`), and the wrists' strain under the limits.
  - Pictures at the blow, side and three-quarter.

**Done** (2026-12-18): as planned: six clips a hero (a smash, a swing and a thrust, one-handed for the maces, hammers and flails and two-handed for the maul and the staffs), made in Blender on each hero's own rig with `weapon5_clips.py`'s solver (the Summoner's two-handed wind-ups her own keys), imported by `979 bluntclips` and put on the blunt weapons' fits by type; a clip the hero's file does not hold keeps its earlier import. `868 bluntclips29` (round j29's j29m, `test_j29m.json`): each of the six heroes swung each blunt kind she wields (45 swings: the Warrior and the Warlock every kind, the Rogue the club and the flail, the Mage, the Summoner and the Martial Artist the staff), every clip played and its blow seen; the right palm on the grip throughout, the left within 3.8 cm of it on the two-handed ones; no wrist more than 22.1 degrees past its limits (25 allowed, `BC29_WRIST_MAX`: the solver's own measure of each clip is in the json beside it). Not measured: the pictures at the blow were looked at, not judged by a number.

### PR 19: loot tied to each place (stage `978 placeloot`; C++ `RDList29o.cpp`; icons)

Its test is `888 placeloot29 -Light`.

- **What:** each of the 34 structure kinds and 20 ruin kinds gets a loot list of its own (`SourceArt/list29/place_loot29.json`). For example:
  - the mine: ores, ingots, a miner's pick, tools;
  - the witch's hut: reagents, curse scrolls, hexed charms;
  - the shipwreck: sea goods (list 21's sea foods, salt, rope, a captain's compass);
  - the temple, shrine and abbey: scrolls, holy water, blessed rune stones;
  - the smugglers' den: coins and contraband;
  - the logging camp: lumber, axes;
  - the tomb: grave goods.

  Every kind's list is written, from the items that exist and new ones. The new items are pictured on the image server (`rdm4_ui_gen.py`, its prompts in `SourceArt/list29/art29.json`) and looked at.
- **Switch:** `rd.PlaceLoot29` (0: the old strings).
- **The test:** each kind's chests opened (a kind a batch): every draw is one of its list's.

**Done** (2026-12-18): every structure (the 34 kinds of `sites12.json`) and ruin (the 20 of `ruins12.json`) has a list of its own in `place_loot29.json`, written by `978 placeloot` into brokenspire's `PlaceLoot29`; a chest laid by a place's parts is noted with its group and kind, and opened it gives a roll of that list on a stream of its own (the old roll's stream is the box's alone, so nothing else moves). 26 new things the lists name are made on every map as trade goods (components of weight 0, never drawn by a dungeon's or a cave's chest, worth 4 to 60 when sold), Ship's Rope and Fur Pelt taken wherever Straw Rope and Coarse Hide are asked for; their 26 pictures painted on the LAN's FLUX and picked (`art29.json`). The lairs', scenery's and tents' chests are noted too and keep their old strings (no lines yet). `888 placeloot29` (round h29d, its first batch of nine structures): 300 rolls of each line gave every thing on it and nothing off it; with the switch on, seven chests opened by F gave only things of their place's list, a found recipe or the structure's named ring, the canyon's second chest with the switch 0 only its old string's. Its three failures were the step's: PR 23's ward finds (a Rune Blank, on a stream of their own after the place's part) read as off the list in two chests, and no stand from which F reached the glacier's chest; the step now turns the potions', wards' and rewards' finds off and tries eight stands within F's reach. Run again (round l29's m29d, `test_m29d.json`, the same batch) it passed: the nine chests opened by F, the glacier's too, gave only their lists' things, and two chests with the switch 0 their old strings. With PR #295's review's fixes built (the place things kept out of every store and stand, the chests and piles the steps opened put back) and `978 placeloot` run again, `888 placeloot29,tables14` passed again (round o29's o29e, `test_o29e.json`). `888 tables14` was changed for a pile of a place's loot lying nearer than the alchemist's or librarian's table (F names the pile first: "take the hallowed stone" at the Ruins of Briarholt) and passed in round n29. Not tested: the other five batches (45 kinds), the pictures in the game (`TODO.md`).

### PR 20: one special mechanic per structure kind (C++ `RDList29p.cpp`, `RDList29q.cpp`; stage `978 mechanics`)

Its tests are `888 lever29,gauntlet29,waves29,climb29,escape29 -Light`.

- **What:** each of the 34 kinds gets one of five mechanics, by what it is (`SourceArt/list29/mechanics29.json`):
  - **Lever puzzle:** three to five levers (Brokenspire's lever piece) open a sealed door or cage, in an order told by marks on the walls; a wrong pull resets them and springs a dart.
    - For the fortress, dam, mine, tomb, watchtower and bridge.
  - **Trap gauntlet:** a lane of the dungeons' traps (darts, blades, fire jets, crushers: `RDTraps.cpp`) to the treasure.
    - Each trap, when it springs, flashes its outline and plays its effect, so it is seen.
    - For the cave, canyon, sinkhole and catacomb-like kinds.
  - **Waves:** the treasure is held by a ward; defend it while three waves come (the quest DSL's `defend`).
    - For the village, palisade, outpost, waystation and logging camp.
  - **Climbing:** the treasure is on a height reached by ledges and ladders she climbs (the scenery's climb use, extended to laid ledge pieces).
    - For the aerie, spire, great tree, glacier, waterfall and titan.
  - **Timed escape:** taking the treasure sets off a collapse or flood; she must get out in a time, the way marked.
    - For the shipwreck, sea cave, caldera, swamp, rift and floating ruin.
- **Switch:** `rd.Mechanics29` (0: none).
- **The test:** a step per mechanic, played by the test:
  - the levers in the right order open the door, and a wrong order springs the dart;
  - each gauntlet trap's flash is counted when it springs;
  - three waves come and the ward holds;
  - she climbs and reaches the chest;
  - the timer runs, and leaving in time is a success while staying hurts.

  Pictures of each.

**Done** (2026-12-18): as planned, every one of the 34 kinds given one (`mechanics29.json`): the levers for the fortress, dam, mine, tomb, watchtower, bridge, fairy ring, lake island and shrine; the gauntlet for the cave, canyon, sinkhole, pass and den; the waves for the village, palisade, waystation, logging camp, cabin and witch's hut; the climb for the aerie, spire, great tree, glacier, waterfall, titan and beast's back; the escape for the shipwreck, sea cave, swamp (floods) and the caldera, rift, floating ruin and smugglers' den (collapses). A mechanic's chest says what holds it ("the chest is caged: pull the levers in the order their marks show", "the ward holds the chest: wave 1 of 3"). Measured in play: `lever29` (round l29's m29d, a watchtower's three levers): a wrong pull sprang a dart that hit her (11.2) and reset the levers, the right order lifted the cage 3.2 m and left it passable, the chest opened by F and looted; `waves29` (round i29's i29e, an abandoned village): waves of 2, 3 and 4 came, the ward held at 100, then the chest opened; `climb29` (i29e, an ice cave): 15 ledges walked and jumped to 6 m, her feet 1.5 cm over the top, the chest opened; `escape29` (round l29's m29e): a caldera's collapse (rocks falling) and a shipwreck's flood (the water rising 27 cm in 3 s), each walked out through its 7 lights in 7 s for an escape, and staying hurt her four times (50.4 and 33.6) until the time ran out; `gauntlet29` (round p29's p29d, a cave's lane of a fire jet, a crusher, a dart and a blade trap: walked, each sprang once; standing on the blade it hit her (16.8); by day and by night the first three each outlined, ringed, lit and seen in the pictures from a stand of its own; the blade's had no stand clear of the other traps with a clear line to it, said NOT SHOWN). After PR #298's review (a lever chest looted first leaves its levers solved; a wave nobody came to is not fought) `lever29` and `waves29` passed again (round r29's r29e, `test_r29e.json`).

### PR 21: wilds-only enemies (stage `978 monsters`; Blender for cast clips; C++ `RDList29r.cpp`)

Its test is `888 wildfoes29 -Light`; after PR 15.

- **What:**
  - **Import and make kinds** of the unused models, judged on a contact sheet for a dark fantasy world with sci-fi:
    - from Content: Creatures_10's ten fiends, Fantasy_Enemies' demon, devil, befouler and executioner, Humanoid_Creatures (its clips from the library), the insect men, the werewolf, the Fantasy dragon (ground and flying fire), the Death Knight;
    - from the library: the Infernal King, Archmage, Destroyer and Voidheart, the Hellborn Warlord, the Possessed Nun, the Swine Brute and the Hell Brute.
  - **Ranged and cast attacks:** caster clips borrowed from the casters (the Kethrys kinds' Mystic Dungeon clips), or made in Blender on their rigs (`blender_numpy/cast29_clips.py`: a two-hand cast and a throw).
  - **Each kind is wild-only** (weight 0 in the dungeons), has its damage types and resistances (PR 14 and 15), and is placed by biome (`SourceArt/list29/wildfoes29.json`):
    - demons in the volcanoes;
    - insect men in the jungles and savannahs;
    - the werewolf in the forests at night;
    - the Nun in the ruins;
    - the dragon in the peaks;
    - the Death Knight at the tombs.
  - **Behaviours of the wilds:**
    - pack hunters that circle and flank (wolves, werewolves);
    - ambushers that rise from the ground or drop from trees;
    - casters that keep distance and teleport back;
    - chargers that knock her down;
    - fliers that swoop (the dragon).
  - **Giants:** the new large kinds scaled as giants (list 18's rule); a giant's encounter is at most four giants at a time.
- **Switch:** `rd.WildFoes29` (0: the tier draw alone).
- **The test:**
  - Each kind is spawned in its biome: it walks, strikes or casts at her (her loss read), and dies.
  - Each behaviour is measured: the circle's angle round her, the ambusher rising, the caster's distance kept, the knock-down, the swoop's height.
  - Giant encounters counted: at most four.

**Done, its first part** (2026-12-18, PR 21a: the kinds, their places and the giants' cap; the behaviours are PR 21b). The stage is `980_wildfoes29.py packs,monsters`, not the plan's `978 monsters`, and makes no cast clips: a shot plays on one of the kind's own attack clips (the Nun's on her scream). 33 kinds in `SourceArt/list29/wildfoes29.json`: Creatures_10's ten fiends, the Fantasy_Enemies pack's demon, devil, befouler and executioner, the Hellborn Warlord and the four Infernal skeletons (the volcanic biomes), five insect men (the jungles and savannahs), five of Humanoid_Creatures (the marshes and wetlands), the werewolf (the forests, by night), the Possessed Nun (at ruins), the Death Knight (at tombs, barrows and catacombs) and the Fire Dragon (the peaks); the Swine Brute and the Hell Brute are not downloaded (only their manifests are in the vault cache). `980 packs` copies the six library packs into `Content` (missing files only); `980 monsters` makes the kinds on `brokenspire` with tier 0, weight 0 and the wild band 99, their clips (the Fantasy Pack's made compatible once 80 % of their bones are on the mesh's skeleton), heights, types, resistances and shots, the `WildFoes29` table and the dragon and the demon lord in `GiantKinds18`. In play (`RD/RDList29r.cpp`) a place's guards, a roamer, an ambush and a scenery's guardians are one of the table's kinds half the time where its biome, place, band and hour fit, on streams of their own; the table's giants take a cell only in their biomes and band; at most `rd.Giants29Max` (4) giants stand at a time. `888 wildfoes29` (`test_j29f.json`): the 33 kinds in the table and in no tier draw; each laid in its biome walked 5.1 to 10.9 m at her, logged a blow or shot of its type on her and died with its death clip; 400 draws at tier 15 gave 196 of a biome's own kinds in each of the eight biomes with kinds by day, none of another biome's and none in four biomes without any; the werewolf 196 times at 23:00 as an ambush, never at noon and never for a place's guards at 23:00 (after PR #301's review, round r29's r29fr); the Nun at a ruin and the Death Knight at a tomb or a barrow, neither at a plain place; with `rd.WildFoes29` 0 none; six dragons asked, four laid (six with the cap off); every cell a giant within 20 km, at most four standing (seven with the cap off). Not measured: the hooks laying the kinds in play, a giant of the table laid by its cell (none drawn round the test's point), the shooters' blows and the dragon's fire, the pictures judged, the sounds by a recording, the frame rate (`TODO.md`).

**Done, its second part** (2026-12-18, PR 21b: the behaviours; `980 behave`, C++ `RD/RDList29y.cpp`, `rd.WildBehave29`). `888 behave29` (round o29's o29i, `test_o29i.json`; the Warrior on open grassland, each behaviour with the switch on and off, 1280 x 720 in the editor): a pack of four Ripper dogs closed the widest gap of their bearings round her from 333 degrees to 109 (none with the switch off), one at her and the others holding; a Mantis Man hidden 2.6 m under the ground and the Possessed Nun hidden 5.9 m over her sprang as she came near (0.15 and 0.19 s) and landed in 1.4 and 1.3 s, neither hidden with the switch off; an Infernal Archmage put 3 m off blinked back to its 11 m (with it off it closed to 1.2 m); a Bull Warrior charged from 14 m and knocked her down (thrown 1.6 m and 0.7 m up, held), none with it off; the Fire Dragon rose to 12 m and dived to her, none with it off. Not measured: the behaviours of every kind of the table (one of each behaviour was), the pictures judged. After PR #305's review (a charge knocks her down only on a blow that reached her; a buried ambusher is no target and makes no sound) `behave29` passed again (round s29's s29g, `test_s29g.json`): the pack's widest gap 107 degrees settled, the Mantis Man out at 0.31 s, the Nun at 0.26 s, the Archmage back at 11 m, the Bull Warrior's knock-down, the dragon's dive from 12 m.

### PR 22: resistance potions (stage `979 potions`; C++ `RDList29s.cpp`; icons)

Its test is `888 potions29 -Light`; after PR 15.

- **What:**
  - **A resistance potion** is one item kind per family:
    - Ward Draught: one type;
    - Twin Ward: two types;
    - Volatile Ward: resistances with a vulnerability.
  - Each carries its roll: a list of (type, share), the share -75 to +75 %, rolled from the potion's tier (the land's tier where it was found or brewed) and the terrain's types.
    - The roll's range by tier: tier 1 5-15 %, rising to 40-75 % at tier 30.
    - A potion's types come from where it was found or brewed:
      - volcanoes: fire;
      - arctic regions, tundras and glacial: cold;
      - peaks and highland moorland: wind and lightning;
      - marshes and wetlands: necrotic and poison;
      - burned plain: fire and radiant;
      - the jungles: pierce (thorns) and psychic;
      - the forests: slash;
      - the mesas and canyons: blunt;
      - the ruins: shadow;
      - the shrines: radiant;
      - the rifts: force.
    - Types with no terrain are found anywhere.
  - **Components:**
    - one per type: an ash root in the volcanoes, frost lichen in the arctic, storm moss on the peaks, bog lily in the marshes...;
    - gathered from their biome's scenery and herb spots, or found in its chests;
    - only in the wilds (weight 0 in every dungeon's and town's draw).
  - **Recipes:** found only in the wilds, at the alchemist's table.
    - A recipe's types are its components' types.
    - Its strengths come from the tier where it is brewed.
    - Mixing two components makes a Twin Ward; mixing with a "volatile" component (sulfur, nightshade) adds a vulnerability and raises the resistances.
  - **On her:** the potion's resistances are effects (`FEffect` with the roll), carried between levels. Several potions' resistances add up, capped at 75 % per type.
  - **Pictures:** one per type (12) and the component pictures, painted on the image server.
    - A mixed potion's picture is its first type's with small badges of the others, drawn by the HUD.
- **Switch:** `rd.Potions29` (0: no potions drawn).
- **The test:**
  - Potions found in the volcanoes carry fire. One found at tier 25 rolls within its range.
  - Brewing with two components makes a Twin Ward of both types.
  - Drunk, it reduces a fire hit by its share; with a vulnerability, a cold hit grows.
  - No potion or component is drawn in a dungeon or town over 200 draws.

**Done** (2026-12-18): as planned, with the types by terrain as the game's biomes and damage types made them: fire in the volcanoes, the burned plain, the geothermal caldera and the volcanic tundra; cold in the arctic regions, tundras, glacial, cold steppes, volcanic tundra and taigas; lightning and wind on the mountains and peaks and the highland moorland; necrotic in the marshes and wetlands; radiant in the canyons, mesas and canyon networks; shadow under the jungles' and forests' canopy; slash, pierce, blunt, force and psychic anywhere (the game has no poison type, and the ruins, shrines and rifts are places, not biomes). The twelve components (Ash Root, Frost Lichen, Storm Moss, Windbell, Bog Lily, Sunpetal, Shadecap, Razor Grass, Thornwood Bark, Ironcap, Lodestone Dust, Dreamroot) and the two volatile ones (Sulfur Bloom, Nightshade) are found in the wilds' chests and herb spots; the families' recipes in the wilds' chests only. `888 potions29` (round h29's h29g, `test_h29g.json`, after `979 potions` on every map): 400 finds in a tier-25 volcano gave 187 potions, every one fire first, and 318 things carrying fire; an untagged type in the volcanoes, the marshes, the grasslands and the arctic; tier 25's range 34-65 % as the json says, its 120 rolls in it; 10,000 rolls over the tiers (12 types, 66 pairs, 3330 vulnerabilities) none out of range nor over 75 %; a Twin Ward brewed through the alchemist's table of Ash Root and Frost Lichen (fire 46 %, cold 45 %) and a Volatile Ward of Ash Root and Nightshade (fire 49 %, cold -34 %); drunk, a 20-point fire blow took 10.8 and a cold one 11.0 (expected 10.8, 11.0), with `rd.Potions29` 0 20; the volatile's cold blow 26.8; 200 draws each of a dungeon's and town's loot and recipes, the stores and stands, none of them. The 26 pictures imported (round i29, `979 potions_icons`). Not measured: a dungeon's or town's containers opened (the step counted none laid there), the HUD's badges in a picture. After PR #297's review a Twin Ward's two parts are herbs of two types (a second herb of a type already taken is skipped): round q29's q29g (`test_q29g.json`) brewed one from two Ash Roots and a Frost Lichen, fire 51 % and cold 28 %, both Ash Roots and the Lichen used.

### PR 23: resistance enhancements (stage `979 wards`; C++ `RDList29t.cpp`; icons)

Its test is `888 wards29 -Light`; after PR 22.

- **What:**
  - **An enhancement** (a "ward rune") is set into a weapon, an armour set or a learned spell, one per piece.
    - It replaces a socket stone's place on gear.
    - Spells get a slot of their own.
  - **Its roll** is the same rule as the potions': its types, resistances and vulnerabilities by tier and terrain. Its strengths are a little lower than a potion's at the same tier (it lasts).
  - **Components:** a rune blank and a type's essence (by terrain). Found only in the wilds, and made at the anvil (weapons, armour) or the librarian's table (spells).
  - **While active:** while the gear is held or worn, or the spell is readied, its resistances count, with the potions', capped at 75 % per type.
  - **The inventory:** the piece's enhancement and its roll in the piece's line, the slot's set and taken out as the sockets'.
- **Switch:** `rd.Wards29` (0: none drawn).
- **The test:**
  - Set a ward into a sword, an armour and a spell. Each counts only while held, worn or readied.
  - Only one per piece (a second is refused).
  - Its resistances add with a potion's and stop at 75 %.

**Done** (2026-12-18), as planned: the runes and glyphs (`979 wards`, C++ `RD/RDList29t.cpp`, `rd.Wards29`) found only in the wilds' chests and herb spots, the runes made at the anvil and the glyphs at the librarian's table (the anvil where a map has no tables); the 25 pictures imported on every map (`979 wards_icons`, round i29). `888 wards29` (round i29's i29g, `test_i29g.json`, 1280 x 720 in the editor): a Ward Rune#fire+30 in the Warrior's sword took a 20-point fire blow to 14.0 while the sword was drawn and to 20.0 with another weapon drawn; a second rune into the sword refused (the first kept); a Volatile Rune#cold+25,shadow-20 in a worn armour took a cold blow to 10.5 and raised a shadow blow to 16.8, both 20.0 with the armour off; a Ward Glyph#lightning+40 on the Mage's Fire Bolt took 40 % off while it was readied, alongside too, and none with Dark Fire readied; with a fire potion the sword's 30 % and a potion's 20 % made 50 %, and 30 % with 60 % stopped at 75 %; 200 draws each of a dungeon's and town's loot and recipes, their stores and stands and 565 containers, none; 53 of the wilds' finds held wards, blanks, essences and recipes; 300 finds in a volcano 84 wards, all fire first; a Twin Rune (fire 33 %, cold 29 %) made at the anvil and a Ward Glyph (radiant 22 %) at the librarian's table; the three set wards kept through a save and a load; `rd.Wards29 0` counted none and laid none. Not measured: the inventory's line in a picture, nor the wards carried through a level-changing teleporter (`FRDCarry`).

After PR #303's review (a Twin Rune's or Twin Glyph's essences of two types and two of one type the better roll inside the range; a wild box's own one-at-least before the potions' and wards' finds) `wards29` passed again (round t29's t29g, `test_t29g.json`), with its new step: a Twin Rune from two Cinder and a Rime Essence came out fire and cold within the range, one Cinder left.

### PR 24: quests, books and references (C++ `RDList29u.cpp`; stage `979 lore`)

Its tests are `884 lore29 -Light`, `868 lore29`, `888 questmark29 -Light`; after PR 23.

- **What:**
  - **Books:** a readable item kind with a page of text (`ERDItemKind::Book`, its text in the item's `Looks`, read from the inventory with F).
    - Found on the dungeons' bookshelves (the shelves' search) and in the cities' libraries, shops and temples.
    - Each names a potion's or a ward's type, its components and the terrain they grow in, and one exact place in the wilds where a component or a recipe is (a structure or a point, by the world's seed).
    - Reading it marks that place on the wilds' map.
  - **Quests:** the cities' boards and the wilds' quest givers offer "bring me" and "find" quests whose reward is a recipe, a potion or a ward.
    - The goal is an exact place, marked on the map with a quest mark (new: a target mark beside list 15's named marks), drawn on the minimap's edge when far.
  - **References:** the townsfolk's lines (list 10's 34 a role) gain lines about the potions and wards and where their components grow.
- **Switch:** `rd.Lore29` (0: none).
- **The test:**
  - A book found and read marks its place: the mark's place is the book's, and the component is there.
  - A board quest taken: its mark is drawn; going there finds the reward's place; handing in gives the reward.
**Done** (2026-12-19, PR 24: `979 lore`, C++ `RD/RDList29u.cpp`, `rd.Lore29`). Nothing is handed in: a quest's reward and a book's find are a cache laid at the marked place (a chest buried to its lid, a glow over it), opened with F; the books in towns and dungeons only point. Round s29, 1280 x 720 in the editor: `888 questmark29` (`test_s29g.json`) read a Herbalist's Notebook that marked a Lodestone Dust cache beside a titan's carcass in the grasslands 7.4 km south-west of Brokenspire, on the map, on the minimap's edge far and inside it near; its cache lay 0.5 cm off the ground at the place and gave three Lodestone Dust and a Twin Ward Recipe; the board's find quest's cache gave its Ward Draught Recipe; a farmer of Windholt offered a quest; all 270 texts filled; with the switch off no mark, cache or line. `884 lore29` (`test_s29i.json`): a book every day of ten at the temple and the library, the store selling one, the read book's place marked, the board's two notices offered and taken, the innkeeper's and guard's lore lines, none with the switch off. `868 lore29` (`test_s29h.json`): 35 books on 400 shelves (12 %), none with the switch off; a book read in the castle recorded with no mark (shown once she is out under the sky), kept in the inventory's third tab. Not measured: the pictures of the cache and the notices judged, a book read in a dungeon then marked in the wilds. After PR #306's review (the library's book not in Heaven, the giver named with a capital, a book read in the wilds with no place found saying so) `questmark29` and `lore29` passed again (round u29's u29g and u29i, `test_u29g.json`, `test_u29i.json`): the giver's line "A farmer of Windholt: ...".

### PR 25: the wilds' rewards varied with the new things (stage `979 rewards`; C++ `RDList29v.cpp`)

Its test is `888 rewards29 -Light`; after PRs 19, 22 and 23.

- **What:**
  - The wild quests' rewards (`quests12.json` `things`), the encounters' gifts (the director's travellers, the stories), the POIs' loot and the structures' place loot gain the potions, wards, components and recipes, by the place's terrain and tier.
  - A share of every reward is drawn from them (`rewards29` table).
- **Switch:** `rd.Rewards29` (0: the rewards before).
- **The test:** 200 rewards drawn per source: the share of new things in each against its table, by terrain.

**Done** (2026-12-18), as planned, the seven sources (the wild quests, the travellers, the stories, the encounters, the POIs, the places' chests, the contracts) each a share of its own from `rewards29.json`, raised by the terrain's types and the tier (`979 rewards`, C++ `RD/RDList29v.cpp`, `rd.Rewards29`). `888 rewards29` (round i29's i29g, `test_i29g.json`, 1280 x 720 in the editor): 200 rewards drawn in each of 42 cells (7 sources, the volcanoes, the arctic regions and the marshes, tiers 3 and 25), every share within three sigma of the game's and the json's (the contracts' 0.52 to 0.71, the POIs' 0.20 to 0.37); a drawn thing's worth kept, the undrawn rewards unchanged; the types by terrain (the volcanoes' 764 of 944 fire, the arctic's 789 cold, the marshes' 809 necrotic); none drawn in a town's or dungeon's sources, Brokenspire's walls or 539 containers; with `rd.Rewards29 0` none drawn and none changed; and a real cave's chest opened in play gave its place's new thing (a Twin Ward of blunt and psychic) into her pack.

### PR 26: the Shipping package and the measures

- **What:**
  - `869`, the full cook, `package_mistward.ps1 -Test` into `builds\list29`, its runs (and the list's new: `lava`, `marsh`, `peaks`).
  - The measures at 4K: the volcanoes, the square at 07, 11, 17 and 18, the marshes, the peaks, before and after.
  - `docs/improvements29_report.md` with the game's pictures.

**Done** (2026-12-19): the Shipping package (`builds\list29`, 39,829 MB, the cook's ten default-material warnings list 28's own) passed 31 of its 32 runs in the full run and the 32nd alone, with no crash report, the list's `lava`, `marsh` and `peaks` (`-RDTownGo=biome:<name>`, C++ `RD/RDPackage29.cpp`) at 95.4, 118.3 and 144.1 frames a second in the test's window; `display20f` failed once (Windows left the monitor at 3840 x 2160) and passed alone. At 4K against list 28's package at the same places (`perf_doc.py`'s "List 29: before and after"): the volcanoes 22.6 -> 51.3 frames a second, FAST (the game thread 14.2 -> 3.8 ms), the marshes 101 %, the peaks 94 %, the wetlands' place now in a pool 91 %, the median of all places 100 %. The square by the hour ("List 29: the square at dawn and dusk"): 31.9 at 07:00 down to 24.9 at 18:00 with `rd.Dusk29` 0, and its gain NOT SHOWN with 1 (11:00, where it does nothing, moved most); it stays 0. `docs/improvements29_report.md` with the game's pictures (`docs/images/list29`).

## The order

1. PR 0 (this plan).
2. PRs 1, 2, 5 side by side: the console, the awning, the map. No shared files.
3. PRs 3, 4: the wilds' floating pieces, then the locks and steps. They share `RDWild10.cpp` and the villages' code.
4. PRs 6, 7, 8 side by side: the edge, the shimmer, the stutter. They touch different files; `884` steps are appended.
5. PR 9, then PR 10 (both measured in a package; one package can serve both).
6. PRs 11, 12 side by side (the marshes and water, the peaks: different biome rules), then PR 13 (the volcanoes, after PR 10).
7. PR 14, then PR 15, then PR 16 (damage types, resistances, balance).
8. PR 17, then PR 18 (the blunt weapons, then their clips). PR 17 may be written beside PR 15.
9. PR 19 (place loot), then PR 20 (mechanics), then PR 21 (wild foes, after PR 15).
10. PR 22, then PR 23, then PR 24, then PR 25.
11. PR 26.

The order puts the plain fixes first (small and quick), then the biomes' looks and speed, then the damage types, which everything after them reads.

## The review

A review agent read the list, this plan, the process skill, CLAUDE.md, the rules files and the code the plan names. It looked at three of the user's pictures and edited nothing. Its 29 findings and what each changed are below. Where a finding changes a PR above, this section is the one that holds.

### What the list asks that the plan had left out

1. **PR 20 gives every kind a mechanic.**
   - The plan gave mechanics to 25 of `sites12.json`'s 34 kinds and named two that are not kinds ("outpost", "catacomb-like").
   - The nine left out now get one as well:
     - pass and den: the gauntlet;
     - fairyring, lakeisland and shrine: the lever puzzle;
     - cabin and witchhut: waves;
     - smugglers: the timed escape;
     - beastback: climbing.
   - `mechanics29.json` names all 34, and the test goes through every kind.
2. **PR 20's gauntlet is judged by being seen, not by its flash counted.**
   - Each trap's spring is pictured from the gauntlet's start, by day and at night.
   - The change is read in the trap's projected screen box against the same box unsprung.
3. **PR 20's climbing is walked, never teleported.**
   - She has no climb today: scenery13's `do=climb` puts her on the top.
   - A climbing site is a route of ledges, steps, ramps and ladders, each within her step and jump heights. The test walks and jumps it with no teleport.
4. **PR 19 covers every place that drops something:** the 34 structures, the 20 ruins, the POIs (`poi.json`), the lairs, the tent caches (`tents18.json`) and the scenery kinds with a `loot=`.
   - The test checks that every listed item shows its own picture, not a placeholder.
5. **PR 24's quests give their rewards in the wilds** (the list's "can only be found in the Wilderness").
   - A town quest's reward is a cache laid at its exact wild place and marked on the map. Nothing is handed over in a town or dungeon.
   - Books in towns and dungeons only point to places.
6. **PR 22: a potion rolls from its components.**
   - Each component carries its own type and tier, from where it was found.
   - A potion brewed at any table rolls from its components, not from the table's town.
7. **PR 22: only the elements the list ties to a land get a terrain.**
   - Fire: volcanoes and the burned plain.
   - Cold: the arctic, tundras and glacial.
   - Lightning and wind: peaks and the highland moorland.
   - Necrotic: marshes and wetlands.
   - Radiant: the deserts' sun.
   - Shadow: the jungles' and forests' deep shade.
   - Slash, pierce, blunt, force and psychic have none and are found anywhere in the wilds.
   - Places (ruins, shrines, rifts) are no terrain, and poison stays out.
   - The test finds an untagged type in at least three biomes.
8. **PR 11: Nature Water FX at every water and wet place.** Besides the wilds' water, it also goes at:
   - the towns' fountains and wells;
   - the dungeons' fountain (list 26);
   - the sewers' channels;
   - the caves' flooded tunnels;
   - rain on the marsh pools.

   Any place left out is written NOT DONE with the reason.
9. **PR 13 starts from list 13's volcanoes.**
   - `lava_flow` and `lava_lake` scenery already exist with `kind=heat` hazards, and the eruption has its ash and smouldering ground.
   - The PR first measures why the user's glowing ground did no harm: the lava ground kind (`RDWildWorld.cpp:1111`) has no hazard, while the heat hazards are scenery's.
   - It extends those hazards to the ground and the new rivers. It adds no second set.

### Tests that would have measured something else

10. **PR 3's bushes float metres up, not centimetres.**
    - `plains1.png` shows the red bearberry tilted, metres above the ground, and the user says the bushes move from the ground into the air.
    - That is no sink of 15 cm. It points to the material moving the vertices (list 28's sway copies, `944`'s bound) or to Nanite foliage.
    - The test finds the bush's red pixels above the ground line in still base-colour pictures at 10, 30 and 80 m, with and without each of: `rd.WildWind28 0`, `977 wind_off`, `r.Nanite.Foliage 0`, `rd.WildLod 0`.
    - The green specks in the sky in both pictures are found the same way.
    - The trace of each instance against the ground stays as a second check.
11. **PR 4's witnesses are tested in both modes.**
    - In Closed Structures the inside stands 20 km up (`rd.Far30`), so a sight line from the ground meets no wall. A 2D distance would also fail across storeys (list 27's hotel).
    - `witness29` runs in Immersive and in Closed, and its distances are 3D.
12. **PR 11's pools and PR 13's lava rivers are world changes.**
    - They move `Sample` and `Height`, places shift, and a save's wild state is keyed by place ids.
    - As list 28's PR 4 did:
      - the world's `WorldVersion` becomes 8, and a version 7 save loads at Brokenspire;
      - `RDWildProbe -NoWorld29` and `wild_seams.py` check the seams;
      - the run-time switches cover only what is drawn (the wetness, the effects, the decals).
13. **PRs 12 and 13's effects are judged on the screen.** The snow, the flocks and the ash are each boxed where they project, and compared shown against hidden.
14. **PR 14's test is the hits' own logs.** The data "every kind has a type" is read only to list what is missing.

### Items and their rolls

15. **A roll is carried in the item's name.**
    - Every path keys items by name: `FRDCarry.Things`, the storage, the quick bar's `#item`, the stores, death piles, the anvil and the saves.
    - So a rolled potion or ward is the name `<base>#<type><+/-share>,...`, for example `Ward Draught#fire+12,cold-5`. It resolves to its base definition for its picture, kind and weight. The roll is read from the name.
    - A new PR 22a comes before PR 22. It adds:
      - the name's parse;
      - the resolve at every lookup (`FindItemDef`);
      - the HUD's line;
      - the save and the carry with the wards on spells (`TMap<FName, FName>`), empty in an old save, which loads.
16. **PR 22 tests every permutation offline.**
    - 10,000 rolls must give all 12 types and all 66 pairs, with vulnerabilities.
    - The strengths are checked at tiers 1, 10, 20 and 30.
    - None may exceed 75 %.
17. **One damage formula, written in PR 15:**
    - the flat share, capped at 0.95 as now;
    - times (1 - the type's resistance);
    - the type's resistance is the sum of the armour's, the potions' and the wards' for that type, capped at 75 %;
    - a vulnerability is a negative share applied after the cap, so it is never eaten by it;
    - list 14's resist buff stays in the flat share, as now.
18. **PR 23's ward has a slot of its own**, beside the socket stone, on weapons and armour. The sockets are left as they are.

### PR sizes

19. **Split:**
    - PR 13 into 13a (lava, its rivers and pools, its harm) and 13b (ash, burned land, burning houses);
    - PR 18 into 18a (the Warrior, Warlock and Rogue) and 18b (the staffs for the Mage, Summoner and Martial Artist, whose skeletons and cloaks differ);
    - PR 20 into 20a (levers, the gauntlet) and 20b (waves, climbing, the timed escape);
    - PR 21 into 21a (the kinds, imports, biome placement, giants at most four) and 21b (the behaviours: pack circling, ambush, the caster's distance, the charge's knock-down, the swoop).
20. **PR 17's swing test moves to PR 18.** PR 17 tests the weapons found, held under the palm and their hits blunt, by the heroes whose clips exist (the Warrior's and Warlock's one-handed). The rest come in PR 18.

### Order

21. **PR 13a comes after PR 14** (fire damage). The halving by fire resistance is tested in PR 22.
22. **PR 16's balance comes after PR 21.** It measures her damage taken as well as the fights' length.
23. **PRs 11 and 12 run one after the other.**
    - Both edit `biomes.json` and `978`, both need `887 data`, and `887 data` asks for `916`, `924`, `926` and `951` again.
    - Each PR's last stage run is listed with its re-run chain.
24. **The re-run chains:**
    - **Weapons:** `979 types` and `979 blunt` write their fields into `weapons_table.json` and `armour.json` themselves, then `855` → `858` → `910` → `905` → `945 items` (`855` wipes what `858` set).
    - **Monsters:** after `978 monsters` and `979 types`, run `910`, `935` and `945 level`.
    - **Spells:** the two added spells (Gale, Mind Spike) run after `910` and `905`, as `918`'s rule. They are additions of this plan, for the list's "wind" and "psychic", which no spell had: the report says so.
    - **Packs:** each import (PRs 11, 12, 13, 21) is followed by `952` and `869`.
25. **PR 7's cost is measured in the package**, at dusk too. Any far light switched off is a change of look, kept behind `rd.Shimmer29` and shown in pictures.

### The engine

26. **Packs from the library:**
    - Under Substrate a material may fall back to the default: each import's log is read for "Default Material will be used". Decals need a Substrate blend mode.
    - Their Niagara is compiled by `952` and screened in play.
    - The flail is a static head on a static handle, its chain a separate component swung in code. This keeps the static weapon path (grip measure, holster, drops, the anvil).
    - The lava's light is its emissive through Lumen, not point lights.
    - PR 10 does not touch `rd.QualityBiomes27` (that lowers the look). Its "before" numbers are `builds\list28`'s.
27. **The image server:**
    - If InvokeAI cannot be reached, the pictures are written NOT DONE, not filled with placeholders.
    - The badges are drawn by the HUD (`FRDUIDraw`) and by `rdm4_ui_draw.py` alike.

### The project's rules

28. **Who wields the blunt weapons.** The list says "create animations for every character for their use". That reads as every hero wielding one, which changes `dungeon-heroes.md`'s rules for the Mage, the Summoner and the Rogue.
    - The plan follows the list's words:
      - the Warrior and the Warlock wield every blunt weapon (the Warlock "wields all weapons");
      - the Rogue gets the light club and the flail;
      - the Mage, the Summoner and the Martial Artist get staffs only.
    - `heroes.json`, `summoner_hero.json`, `weapons_table.json`'s `who`, `rdm5_tables_doc.py` and `dungeon-heroes.md` change together in PR 17.
    - The pictures and converted sounds are ignored (rules first).
    - Each PR's docs are CLAUDE.md's `978` / `979` ranges, its level document, the rules file, `TODO.md` and this plan's "Done".
29. **PR 2 checks every piece in the square, not only the awning.** Line 2's "floating wooden platform" may be another piece. Every piece in every city's square whose lowest face stands over 20 cm above the ground with nothing under it is listed and fixed by the same rule.

### The order after the review

1. PR 0.
2. PRs 1, 2, 5.
3. PR 3, then PR 4.
4. PRs 6, 7, 8.
5. PR 9, then PR 10.
6. PR 11, then PR 12.
7. PR 14, then PR 13a, then PR 13b.
8. PR 15.
9. PR 17, then PR 18a, then PR 18b.
10. PR 19, then PR 20a, then PR 20b, then PR 21a, then PR 21b.
11. PR 16.
12. PR 22a, then PR 22, then PR 23, then PR 24, then PR 25.
13. PR 26.
