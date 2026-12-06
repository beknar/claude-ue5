# The list of 2026-12-05: the plan (`docs/improvements24.txt`)

> "the town square in Brokenspire and other towns look and feel empty, lifeless. there should be more chaos in a city's town square,
> more activity, and more things filling up the square ... A similar solution from the above should apply to the other cities, they
> should match with the theme and look of the city ... some of the lighting inside the buildings is causing the faces and fronts of NPCs
> to look washed out ... when prisoners are freed, they should fade away instead of shrinking ... the doors in dungeons are not rounded
> at the top ... the blue lights from teleporters will show up through solid walls and doors ... items in the quick bar should not be
> able to be broken down at an anvil ... block with two handed swords ... the tier teleport ... doesn't do anything after the first boss
> is killed ... two tier bosses sometimes appears when tier 2 opens ... the tables with food on them don't have a collision layer ... in
> heaven, the sidewalk textures look like they are moving ... in some of the towers, the player cannot leave the elevator ... office
> workers appear with sleeping bags ... a panel is going through the player ... the racks are facing the wrong way ... no way to get from
> the datacenter floor to the stairs ... some lights will blink ... break up these changes into appropriate pieces, formulate a plan ...
> create a PR for reasonably sized portions ... once the PR is merged, build the shipping binary."

My readings, stated here (the list asks for no choices):
- **"The square"** is every city's market square: Brokenspire's, the wild towns' built by its code, Vel Morrath's plaza before the
  cathedral, Ashenreach's before the foundry, Graymourne's, Kethrys Spire's and Heaven's. Each city's crowd, work, clutter and sound take
  its theme (Heaven: the modern bodies, shoppers with bags, a street musician and a busker instead of a fire-breather, a newspaper seller
  for the crier, its own clutter; Ashenreach: soot, smiths' apprentices; Graymourne: fishmongers, nets, gulls; Vel Morrath: pilgrims, the
  procession; Kethrys Spire: scholars, a conjurer for the juggler).
- **The crowd is no townsfolk**: "should not involve the typical FSM or goal trees". A crowd member is a body that walks a line laid out
  ahead of time across the square (stall to stall, gate road to cross road) and stands, talks or browses on a timer; no rounds, no homes,
  no F, no beds. Night thins them one by one (each fades out where it stands, one every few seconds from dusk), morning fills them
  again (each fades in at the square's edge).
- **"Spoken aloud"**: no townsfolk voice exists (the library's human vocals are wordless). The overheard barks and the hawkers' calls are
  spoken by Piper (installed 2026-11-18, `en_US-ryan-high`, pitch and speed varied per voice); the barks also show as a short line over
  the speaker's head within 12 m. No new voice is downloaded (a download needs the user's go-ahead).
- **"A cap tied to the graphics settings"**: the Options page has no quality setting. A new line, **Crowd: Low / Medium / High** (kept in
  `GameUserSettings.ini` as Structures and Upscaler are), sets the crowd's number (40 / 60 / 80 by day) and the clutter's share.
- **"The action button"** for the quick bar's D-pad: the attack button (left mouse / RB; X or RT on the old layout).
- **"A way to remove items from the quick bar"**: a key in the inventory that takes the chosen line off the bar (Delete, and a pad
  button the inventory does not use yet), besides the existing "its own slot takes it off", named on the inventory's key line.
- **"Block with two handed swords ... with a stance"**: a two-handed guard of her own (the blade held across her body, both hands on the
  hilt), the block's share without a shield's wear; the Warrior only, as the shield block (`BlockHeroes`).
- **The two bosses** are the throne room's usurper drawn as a tier's boss (below): the usurper keeps its fight, its title and map mark
  become its own.

## What the code does now (from reading it; each PR measures before it changes)

1. **Freed prisoners** (`ARDPrisoner`, `RDMistward.cpp:236-312`): state 3 scales the whole actor to 0.02 over 1.2 s, then hides it;
   the cave's lost traveller reuses the class (`RDCave16h.cpp:165`). No character in the game fades.
2. **Dungeon doors** (`ARDSection::AddDoor`, `RDSection.cpp:836-865`): two leaves of `DoorLeaf` (HallowedDepths `SM_Door_Crypt_leftdoor`,
   70 x 208 cm each) in `Doorway` (MysticDungeon `SM_Wall_Entrance_A`) on every dungeon level but the fortress's office and alien tiers;
   no theme has its own. Arched leaves are in the packs and unused (HouseForge `SM_Reinforced_Door_Arc` / `SM_Wood_Door_Arc`, HallowedDepths
   `SM_Door_Crypt_Var_basedoor`, `SM_Door_Chamber_Var_01`); the doorway's arch has never been measured.
3. **The pads' light** (`ARDTeleporter::Init`, `RDMistward.cpp:200-205`): a 60 cd point light, 7 m, no shadows: it lights through walls.
   The same class is the town's Mistgate, circle and way-back arch.
4. **The tier pad** (`Pads[1]` in the great hall, `UsePadNear` / `GetPadDestinations`, `RDMistward.cpp:675-739`): it goes only to tiers
   whose teleport ring she carries, and is dark until she has one, boss or no boss; the boss's pad (`BossPorts`, `RDList10b.cpp:36-52`)
   goes one way, to the first room or the town (`BossPortUse`), and is never among the hall pad's destinations.
5. **Two bosses**, two causes to measure:
   - a throne room's usurper is an encounter with `bBoss` and `bThrone` (`RDMistward2.cpp:1510-1524`), spawned when its set is built
     (tier 2's sets are built when tier 2 opens); `RespawnEncounters` titles it "BOSS <name>", the map marks it 7, "a tier's boss"
     (`RDMistward.cpp:579`, `RDHUD.cpp:1138`), and the boss's gold, the `boss` counters and a slash count it (`RDTownGame.cpp:1744-1775`,
     `RDDungeonGenerator.cpp:1519`); it is already left out of `bossdone`, the key, the Angel Token and the chi unlocks;
   - `PlaceBoss` (`RDMistward.cpp:481-510`) never asks whether its tier has a boss already (its pad's placing does), and is reached from
     `CheckTierOpenings`, from `RestoredBossTiers` (`RDTownGame.cpp:775`) and from `DebugOpenTiers`; two of them for one tier would lay
     two bosses in the same room from the same seed.
6. **Food tables** (`890`'s `SM_Kit_PrepTableBare`, made by Geometry Script with collision on but never complex-as-simple): the likely
   cause (the kit's own table is complex-as-simple from its import). To be read on the asset first.
7. **The quick bar and the anvil**: the anvil's break-down lines (`GetCraftLines`, `RDCombat.cpp:1488-1589`) check no quick slot; the
   inventory tags a weapon's row with its slot but no item's; a broken-down item's entry stays (an item's entry is kept at 0, a weapon's
   home slot is remembered in `QuickHome22`); the one way off the bar is putting an entry in its own slot (`AssignQuickEntry`), said only
   on a weapon's detail pane; the D-pad draws a weapon or spell at once (`CycleQuickSlot` -> `SelectWeapon`, `RDMistward2.cpp:384-386`)
   and only items and abilities wait for the attack button; a ready ability under caster controls is never made by it (falls to
   `StartAttack`, while the HUD says "the attack button makes it").
8. **The block** (`SetBlocking`, `TickBlockLayer`, `RDMistward2.cpp:477-569`; the share in `RDCombat.cpp:613-622`): needs
   `IsShieldInHand()`, false for "two handed" weapons; the pose is `AS_Warrior3_BlockLunge` in `ABP_Unarmed_Warrior3`'s upper-body layer
   (`914 block`); a two-handed sword is told only by its `WeaponType` containing "two handed".
9. **Heaven's sidewalks** (`Heaven.Paving`, `MI_HV_Paving` on `M_HV_Surface22`): the pack's dirty sidewalk tiles with their sharpened
   normal mips, roughness straight from the packed map (`RoughMin` 0), specular 0.5, normal strength 1: only the asphalt got list 23's
   plain-mip normal, roughness floor and lower specular.
10. **Heaven's walls** (`MI_HV_Plaster22` ... `Facade22`, the same master): triplanar by world position (less the town origin), the packs'
   normal maps with their own mips, specular 0.5, normal strength 1; nothing depends on time. The glass facings reflect at roughness 0.06.
11. **The tower lifts** (`RDTower24.cpp:478-503`, `1270-1281`): the reception room stands before the lifts, its desk at its north end
   over lift A's row when 130 cm wide or more, checked against no lift door; the planter by the break room's doorway.
12. **Office workers on bedrolls** (`IsNightKeeper23`, `RDList23k.cpp:33-45`): only stores, shops, storehouses, smithies and healers send
   their keepers home; an office's `Worker` sleeps where it works: a bed added in the office if one fits, else a bedroll at its post
   (`AssignTownBeds`, `RDList10d.cpp:182-196`); research workers and the barracks' soldiers too.
13. **The lift's panel** (`FurnishPlan23`, `RDList23f.cpp:693-712`): a `Heaven.CeilingPanel20` on every second tile of each room,
   the core's shaft tile (2, 0) included, at every storey: the car's roof passes through one at each floor.
14. **The racks** (`RDList23f.cpp:554-563`): two a tile facing the tile's own middle, so the kept walkways see their backs (the tower
   level's face the room's middle, `RDTower24.cpp:1249-1268`); one mesh (`SM_server`, a steady emissive texture).
15. **The datacentre's stairs** (`RDHeaven20.cpp:132-164`): on an even storey the flight's top and the next flight's foot touch only the
   shaft's glass, the rails' opening and the flight: the floor cannot reach them (a datacentre falls on any storey).
16. **The square**: 14 x 15 tiles (42 x 45 m) at `Us`, the main road (3 tiles) through it and the cross road at `Us+6`; twelve stalls
   with keepers 2 m behind their counters and a buyer's spot before each; the well, board, circle, four lamps; the elder, the preacher
   (Brother Kelm), three children and the town's fool; holy pilgrims (6), Kethrys pilgrims (5), Heaven's townsfolk (6) and its pavement
   walkers (30 by day, 8 by night, `TickPeds22`). Townsfolk are `ARDTownsfolk` actors (a `BlockAllDynamic` capsule, a skeletal mesh on a
   single-node clip with URO and `OnlyTickPoseWhenRendered`, a tile path swept each tick, shadows on), 99 to 177 a city, with list 16's
   bands (full under 15 m, slower to 110 m, hidden past). Clips: walk, idle, run, Talk, SitTalk, SitDrink, CarryWalk / CarryIdle (a tray), Stir, Crank, Tend, Scatter, Sleep,
   Drive; no sack carry, sweep, haggle, clap (the arena's Clap and Cheer are on the UE4 skeleton). Props: ladle, tray, mug, bowl, hammer,
   lantern. No horse leading. No medieval town plays any ambience (music and fires only); Heaven has a crowd loop by distance to its
   square. No barks are heard or shown over heads (F only). The library has crowd loops, walla, dog barks, a bell, hammer clanks, pigs,
   roosters, cats (some in a zip); no hawker, cart wheels or a baby.
17. **Performance**: the cities' squares at noon read 25 to 27 frames a second at 1080p in the package (TSR, `docs/performance.md`),
   GPU-bound (GPU 36 to 39 ms, the game thread 17 to 19 ms).

## The PRs

Every change is behind a switch (`rd.<Name>24`, on by default) so a test can measure with and without, and each PR's test is a step of
`884` (towns), `868` (dungeons) or `888` (the wilds). C++ in `RD/RDList24*.cpp`; stages `962_improvements24.py <part>` (the dungeon's
assets), `963_squares24.py <part>` (the squares' assets), `964_block24.py` (the two-handed guard) and `965_heaven24.py` (Heaven's surfaces).

### PR 1: the dungeon's fixes (stage `962 doors`; C++ `RDList24a.cpp`): merged, #207
- **A fade for bodies, shared** (the crowd of PR 6 uses it too): `962 fade` makes a faded copy of each master a faded body uses (a masked
  dither, `DitherTemporalAA`, on a `Fade` scalar into the opacity mask; the prisoners' and travellers' packs' masters, the `M_P21_*` dyed
  peasants' parents, list 23's modern bodies), each checked compiled (Substrate: the log's "Failed to compile ... Default Material"),
  its instances pointed at the copy only while fading (`RDFade24`: the body's slots swapped for dynamic instances of the copies).
- **Freed prisoners fade** over 1.5 s where they stand, no scale. The cave's traveller the same. Test `868 prison24`: the body's scale
  stays 1, its drawn pixels in a picture fall from all to none.
- **Arched doors**: measure `SM_Wall_Entrance_A`'s opening (its faces laid flat on the wall's plane, as `951 windows`), pick the pack's
  arched leaf that fills it (pictured in the doorway), and lay it as `DoorLeaf` on every dungeon level whose doorway is the arch (the
  saved start sections built again). Test `868 doors24`: the leaf's top follows the arch (traces through the shut doorway at five heights
  across it meet the leaf, none the void), it opens and shuts, monsters pass.
- **The pads' light behind walls**: in the dungeons the pad's light casts shadows within the room (its radius held to its room) and is
  drawn to 30 m; the towns' Mistgate, circle and arch (the same class) keep theirs. Test `868 pad24`: a picture of the wall between a pad
  and her, lit as before and now: the blue on the wall's face against the room's; `884 pad24` the town's arch unchanged.
- **The tier pad after the first boss**: a boss's pad is a destination of the hall's pad once its boss is slain ("teleporter: to the
  boss of tier N"), as the ring's tiers are; G cycles them. Test `868 bossport24`.
- **One tier boss**: `PlaceBoss` lays no boss for a tier that has one (an encounter `bBoss`, not `bThrone`, of that tier), logged; the
  usurper titled "USURPER <name>", its own map mark (a crown) and key line, no boss's gold, hoard, quest count or slash. Test
  `868 usurper24`: tier 2 opened on a seed with a throne room, by the tier's share, by a restore and by the debug open: one "a tier's
  boss" mark and one usurper mark.
- **Food tables collide**: the bare prep table's collision set complex-as-simple (or its boxes) where `890` makes it; the towns and the
  castle's start section built again. Test `884 table24` and `868 table24`: she is pushed at a table and stops.

### PR 2: the quick bar and the anvil (no stage; C++ `RDList24b.cpp`): merged, #205
- Nothing on the quick bar is offered for break-down (the anvil's line says "ON THE QUICK BAR (slot N)" and refuses with that message);
  the inventory tags items' rows with their slot as it tags weapons'.
- What is broken down (or sold) leaves the bar, its home slot forgotten.
- A key takes the chosen line off the bar in the inventory (Delete or Backspace; the pad's R3, free there: X takes a weapon's slash off),
  said on the inventory's key line and on every detail pane of a thing on the bar.
- The D-pad moves the bar's selection only (a cursor of its own, drawn on the bar); the attack button draws the chosen weapon or uses the
  chosen thing, and the cursor is cleared once it has (built on the ready-item path, `QuickItemAttack`, with its press-held guard); a
  ready ability under caster controls is made by the attack button (the HUD's promise). Number keys stay as they are.
- Test `868 quick24`.

### PR 3: the two-handed block (stage `964_block24.py`; C++ `RDList24c.cpp`): merged, #208
- Every hero who wields a two-handed sword: the Warrior and the Warlock (the Warlock gets the block for the two-handed guard only; her
  hold is her `BlockClip`, a paused clip, as level 5's way). `blender_numpy/warrior3_block2h.py` (after `warrior3_block.py`), and the
  Warlock's on her rig: the guard with the hilt in both hands (the right palm on the grip, the
  left below it), the blade across her body rising to her left, the arms clear of her body (`weapon5_clips`' measures: wrists within
  their comfort, forearms apart, no arm in the torso); through `tripo_build.py`; `964_block24.py` imports it and adds its evaluator to the
  upper-body layer (a blend by bool, `Block2H`), `BlockClip2H` on every map.
- With a two-handed sword drawn the block holds the guard: the share without a shield's (`BlockShare2H`, 0.45), the sword wears a little
  (`BlockWear2H`), the same slow walk. Test `868 block24`: blocked and unblocked blows from the front, the guard's pose measured (both
  hands on the hilt within 4 cm, the blade between her and the foe).

### PR 4: Heaven's surfaces and the faces indoors (stage `965_heaven24.py`; C++ `RDList24d.cpp`): merged, #206
- **Sidewalks grey concrete**: `MI_HV_Paving` on a plain grey concrete (the packs' concrete slab textures, their normal re-mipped plain
  as list 23's asphalt), roughness floor 0.8, specular 0.25, normal strength 0.4, the slabs' joints by its tile; measured by a slow pan's
  sparkle (`884 shimmer23`'s measure) and by its colour (grey, saturation under 0.08) and its brightness against the asphalt's.
- **Walls that swim**: every wall surface's normal re-mipped plain, its normal strength 0.5, specular 0.3; the glass facings' roughness
  0.15. The pan's sparkle along each facing before and after, the unfixed case seen first.
- **Faces washed out indoors**: measured first (a keeper and a resident under their room's lights, the face's box in a picture with the
  exposure held: its clipped share and its contrast). The likely levers, in order: the light's specular (a lamp's `SpecularScale` 0.4
  indoors), the lights' height (the ceiling, not a head's height), the townsfolk materials' specular. Applied to every town. Test
  `884 faces24` in Brokenspire's buildings (a keeper and a resident) and in Heaven's.

### PR 5: Heaven's buildings (stage `966_heaven24b.py racks`; C++ `RDList24e.cpp`): merged, #209
- **The lift's panel**: no ceiling panel over the core (the shaft, the stair openings).
- **Office workers sleep at home**: offices', research's and the tower's workers go home at night as the keepers do (an apartment, a
  house or the hotel; their offices shut at night); the barracks' soldiers keep their bunks.
- **The towers' lifts**: no furniture on a lift's landing or its row before the doors (the reception desk set off the lifts' rows);
  every lift door on every floor of each design walked out of.
- **The datacentre**: the racks in rows facing the aisles she walks (fronts to the walkway on both sides), checked against the lit face
  in a picture; the floor's plan keeps a way to the stairs on every storey (the even storeys' flight joined to the floor, or the
  datacentre kept to odd storeys); the racks' lights blink (a copy of `MI_server` whose emissive is driven by per-instance random rate and
  phase, no tick) and three or more machine fills (the rack's mesh with other fronts: `SM_Computer01/02`, cases, blank panels) by a hash.
- Tests `884 lift24,office24,towerlift24,datacenter24`.

### PR 6: the crowd (stage `963 crowd`; C++ `RDCrowd24.cpp`, `RDList24f.cpp`): merged, #210
- **A crowd actor of its own** (`ARDCrowd24`): one manager per city square holding light members, no capsule, no controller, no
  townsfolk rules. A member is a skeletal mesh (a look: a body and its dye) on a clip, moving along a line laid ahead of time across the
  square's walkable tiles (stall to stall, the roads' mouths, the well), standing to browse or talk on a timer; its decisions made a few
  times a second, off the game thread where they need no actor (lines, timers, who goes next).
- **Bands by distance and sight, picked on the CPU each 0.25 s**: near (under 15 m) full rate, shadows for the nearest 10 only; middle
  (15 to 30 m) animated at 1/15 s, no shadows; far (past 30 m) frozen (the pose held, no tick) and, past 45 m, hidden behind the town's
  buildings by the interiors' sight rule. Collision: a small capsule (blocking pawns, ignoring the camera) on the members within 6 m
  of her, none on the rest (she brushes them aside, PR 11); their lines keep off the townsfolk's walked tiles and the doors, and
  Heaven's pavement walkers (`TickPeds22`) stay as they are beside them.
- **Number**: 40 / 60 / 80 by day by the Options page's new Crowd line, from the morning (6:30 to 8:30, one in at a time at the square's
  edges) to dusk (19:00 to 21:00, one out at a time where it stands, faded); none in the night.
- **Looks by city**: the medieval cities' from the 60 dyed peasants plus 40 more dyes (`963 crowd` writes `crowd24.json`'s looks, the
  bodies' clips compatible), Heaven's from the modern bodies and dyes of list 23, Vel Morrath's pilgrims, Kethrys's robes; every look
  pictured in a lineup first.
- Test `884 crowd24`: the count by hour (fade in and out one by one), the bands (ticks, shadows, hidden), the cost: the square's frames
  with the crowd off, at 40 and at 80 (same session, read with, without, with), and every member on walkable ground. Its pass bar: no
  more than 3 ms of GPU at Medium, measured again in the package (PR 12).

### PR 7: shoppers and passers-through (stage `963 shop`; C++ `RDList24g.cpp`): merged, #213
- Shoppers queue 1 to 3 at each stall's front (a line from the counter out), the first haggling (the Talk clip, a raised call now and
  then: PR 10's voice), each leaving with a sack or a basket in hand (the props from `963 carry`: the packs' sacks and baskets; a sack
  carry clip made in Blender, `town_work_clips.py`'s `SackCarry`).
- Passers-through: porters with sacks on their shoulders along the gate-castle road and from the cross road to the trades, one or two
  carts drawn slowly through the crowd (the town's `Town.Cart` on a mover with a horse or an ox walking before it, the crowd parting), a
  rider leading a horse (a crowd member walking beside the Tripo horse, its walk clip). Heaven: shoppers with bags, a delivery trolley.
- Test `884 shoppers24`.

### PR 8: things happening (stage `963 events`; C++ `RDList24h.cpp`): merged, #212
- **Performers** in the square by day: a juggler, a lute player, a fire-breather, a puppet show (clips made in Blender:
  `town_work_clips.py`'s `Juggle`, `Lute`, `Breathe`; the puppet show a booth from the packs with puppets moving on it), each with a ring of
  onlookers (crowd members drawn to it, clapping: the Clap clip made for the NPC skeleton, drifting away after 30 to 90 s).
- **The town crier** on the hour (9:00 to 18:00): walks to the well, rings his bell (sound), calls the news: her deeds from the game's
  counters (quests done, bosses slain, tiers opened, the last named roamer killed), else the town's.
- **The square's director**: once every 40 to 90 s while she is in the square, one event from a table: a pickpocket chased by a guard, a
  brawl before the tavern (two townsfolk, a guard breaking it up), a runaway pig or a loose hen chased by its owner, a dropped crate of
  apples (the apples rolling, picked up), a drunk singing at dusk, a guard dragging someone to the stocks.
- **The stocks, a pillory, a gallows** at the square's edge (the packs' pieces), someone in the stocks by day, passers-by throwing produce
  (a thrown mesh in an arc).
- **The procession** from the chapel (or the cathedral in Vel Morrath) on its days (a hash of the day), and the doomsayer's ring of
  listeners and hecklers.
- Heaven's own: a street musician, a busker, a newspaper seller for the crier, a street preacher.
- Test `884 events24`.

### PR 9: work in sight (stage `967_work24.py`; C++ `RDList24i.cpp`): merged, #211
- The square's places of work added to the town's works (`TownWorks`): women at the well with buckets, laundry beaten at a trough, a
  butcher's block, a fishmonger crying fish (every city), a baker carrying loaves on a board, apprentices running between the
  smithy and the stalls, beggars by the temple's steps, a scribe at a table; with the props (buckets, a trough, a block and cleaver, a
  board of loaves, a writing desk) and their clips (`Scrub`, `Chop`, `CarryBoard`, `Write`, `Beg` made in Blender). These are townsfolk
  with work (the list 22 village's clip table reused), not crowd members.
- Test `884 work24`.

### PR 10: clutter, animals and sound (stage `963 clutter,sounds`; C++ `RDList24j.cpp`): merged, #214
- **Clutter**, instanced, a hash of the square's tiles: barrels, crates, sacks, broken baskets, straw, dung, cabbage leaves under the
  stalls, puddles, a gutter down the middle of the main road through the square; awnings and bunting strung between the square's
  buildings, laundry lines, hanging signs over doors, market-day banners (on the market's days). Every piece off the walked lines and
  the doors (the square's paths measured walkable).
- **Loose animals**: hens and pigeons that scatter when she runs through, a dog sniffing at the stalls, a goat tied to a post, cats on
  the walls (the farm animals' clips; the pigeons and cats from the packs or made).
- **Sound**: a crowd bed whose loudness follows the members near her (the library's crowd loops and walla), hawkers' calls from each
  stall by its trade in 3D (Piper lines, `963 sounds` voices them), and the square's one-shots: the smith's hammer, the bell, cart
  wheels (made from wood and gravel rolls), dogs, a baby (made from the library's vocals if any can be measured as one; if none can, the
  final report says so and asks), laughter and arguing (the vocals).
- **Voices** (barks, hawkers, the crier): Piper's `en_US-ryan-high` has one speaker; the installed Windows voices (David, Mark, Zira)
  give a woman's; pitch and rate varied per look (a child's from Zira raised). No voice is downloaded.
- Test `884 clutter24,sound24` (sound by recording the output, as `799`).

### PR 11: people reacting (stage `963 barks`; C++ `RDList24k.cpp`): merged, #215
- Crowd members and townsfolk step aside from her path (a look ahead along her velocity), one bumped when she runs into them (a stagger,
  a mutter: a Piper line), heads turned to her when she is armed and near (an aim offset on the head and spine, eased).
- People stop in pairs to talk, the role lines spoken aloud as overheard barks (Piper, a voice per look) and shown over their heads.
- Children chase each other and her, then run off.
- Test `884 react24`.

### PR 12 (done; this PR with the docs): the Shipping package (no stage: `869`, the full cook, `package_mistward.ps1 -Test` into `builds\list24`), and the squares'
frame rates with the crowd on (`perf_mistward.ps1`, `perf_doc.py`'s "Living squares" against list 23's)

## The crowd's cost: each of the list's ways decided

- **The level of detail picked on the CPU**: yes (PR 6): each member's band every 0.25 s by distance and whether it is on screen, and its
  mesh's LOD forced (`SetForcedLOD`) by band, so far figures send their lowest LOD.
- **Shadows for the nearest 10**: yes (PR 6).
- **Far figures frozen, pre-posed and instanced**: yes in two steps: past 30 m the pose is held (no tick); past 45 m a member is drawn as
  an instance of a pre-posed static mesh of its look (a few poses a look, baked by `963 crowd` from its clips with Geometry Script:
  no skinning, one draw for many), its skeletal mesh hidden.
- **Culled behind buildings by the town's knowledge**: yes (PR 6): the interiors' sight rule's boxes (list 16) hide members past 45 m
  with no clear line from the camera.
- **Simple materials**: yes (PR 6): crowd looks are the dyed copies with no subsurface (their masters' shading model checked), no hair
  cards (the bodies with hair as a mesh part only), the slots merged where a body allows.
- **No full Characters**: yes: no capsule's movement, no controller (`ARDCrowd24`'s members are components of one actor per square).
- **Update far ones less often (URO, the animation budget allocator)**: URO on every member with the bands' rates; the Animation Budget
  Allocator plugin is not used (its components are its own skeletal class, and the bands already cap the work: measured in the
  test's game-thread time).
- **Animation on worker threads**: on (the project's `a.ParallelAnimUpdate` is the engine's default; checked in the test).
- **Decisions off the game thread**: the members' next lines and timers are made a few times a second in one pass; on a worker only if
  the test measures that pass over 0.5 ms.
- **Mass**: not used: the game builds its towns at run time in its own sections and paths, and Mass's crowd needs its zone graph and
  processors laid in the level; one light actor per square gives the same costs measured.
- **Vertex animation textures**: not used: the GPU is the scarce side here (the list says so too), and the instanced pre-posed meshes
  give the far band its single draw without them.

## The order and what runs at once

PRs 1 to 5 are written in five worktrees at once (one editor for every test), then merged, built and tested one after another: PRs 1,
2 and 3 share `RDDungeonGenerator.h`, PRs 2 and 3 `RDCombat.cpp` and `RDMistward2.cpp`, PRs 1 and 2 `RDHUD.cpp`, PRs 4 and 5 Heaven's
furnishing and materials. PR 6 (the crowd and the Options line) is the base of PRs 7, 8, 10 and 11. PR 9 changes the town's works and
plan, so it goes one after another with PRs 7, 8 and 10. Every PR that lays something in a town draws from hashes after the furnishing,
and its test compares the town's containers with its switch off and on. PR 12 last, with a full cook (new properties on the generator).

## The plan's review

An agent read the plan against the code. What it changed:
- **Two causes for the two bosses**: `PlaceBoss` has no guard for a tier that has its boss (three paths reach it); both are fixed and
  measured, not only the usurper's look.
- **The tier pad** is dark until a ring, whatever the boss: the cause stated so.
- **One fade for every body**, made once in PR 1 for the prisoners and the crowd alike.
- **The pads' light** changed in the dungeons only (the towns' arch is the same class).
- **The pad's button for "off the bar"** is R3 (X takes a slash off in the inventory).
- **The two-handed block** for the Warlock too (she wields them).
- **The crowd's collision** by small capsules near her, not a mesh's switched on and off; Heaven's walkers stay.
- **Voices**: Piper has one male speaker; the Windows voices give a woman's.
- **The list's performance ways** each decided (above); the fishmonger in every city; a baby asked about if it cannot be made; the
  faces' test outside Heaven too; a GPU bar for the crowd.
- **The order**: the shared files named; PR 9 after PR 6, not beside it.

## The test rounds

PRs 1 to 5 were tested on their own branches (rounds a24 to n24) and merged; PRs 6 to 11 were tested together on the integration branch
`l24-int` (each PR's branch merged into it), first in rounds o24 to u24, then in rounds v24 to v35. Each step lists its false conditions
by name (`failed`) since v25.

| Round | What failed | What fixed it |
|---|---|---|
| v24 | PR 7: `shoppers24` read "want 0" in a fresh session; Heaven's trolley count stopped on `get_static_mesh()`. PR 8: the apples bounced for ever; the doomsayer's ring empty; the performers read idle (the editor's first frames took a minute). PR 9 (v24a): an apprentice reached the smithy as the watch ran out. PR 10: every clutter place "not the open ground"; `963 clutter` stopped on Geometry Script's name; no recording. PR 11: no crowd for 60 s; mutters shown, not heard; heads read across two moments | the steps wait for the town's frame (`crowd24_world`); `static_mesh`; a thing on the ground no longer bounces; the ring searched all round; the waits on game time; errands shorter; the open ground is the hallway (Type 2); `append_simple_extrude_polygon`; the file waited for by yielding; mutters said at once; heads read in one moment |
| v25 | PR 7: queues at blocked fronts; the cart's rules. PR 8: the crier read the wrong well (the step began off the square); no ring place round Brother Kelm. PR 9 (v25a): two apprentices shared one place. PR 10: the square life's own tick did not come (Low and the market day never laid again, pigeons rose 0). PR 11: the side step blocked by a stand; a chase ended on a child fading in | queues tried further out; she put in the square first, the ring's fallback to the free tiles; a place each; the square life stepped by the generator; the side step tried slanted and both sides; only a target fading out ends a chase |
| v26 | PR 7: no queue place at a stand whose front is blocked. PR 8: 123 ways to the ring refused, one try a call. PR 9 passed (v26a). PR 10: 5.9 wrote no recording outside `BouncedWavFiles`; her walk read as a run at 4 frames a second; the pigeon's rise read 0; no hawker in 30 s. PR 11: two children 21 m apart stood still in the far band | queues beside the stand; eight tries a call; the recordings in the bounce folder, her speed by real time, `PeakRise` kept, a long wait drawn again; a child plays in any band |
| v27 | PR 7: porters beside a cart's way stood still; a member 0 cm inside a cart's box. PR 8: the same unreachable place offered every try (342 refusals). PR 10: 40 of Low's 102 pieces not among High's; a dung heap's extras on blocked tiles; the hawker under a -26 dB floor. PR 11: a child stood 18 m off her for its chase; a forced chase began 1.3 m apart | held still only when walking onto the way, a member in the box put out at once; a refused place set aside a minute (`RingBad24`); the clutter laid from the town alone, each heap piece asked; the fires' loops off; a child off the free ground steps back onto it; the chase forced between two 3 to 25 m apart |
| v28 | PR 7: porters and the trolley not made on the seed. PR 8: the ring's places off the tile grid, listeners gone before three stood. PR 10: no bunting (no facing walls); Low not fewer; the re-lay late; the bell 7.1 dB over -26.8. PR 11: the side step's one target was behind a stand | passers' ways tried both ways and at three distances, forced until made; ring places on the free tiles, listeners stay 25 to 45 s; bunting on poles; the re-lay asked every step; the bell measured 3 m off; up to 12 targets in open ground |
| v29 | PR 8: 81 to 342 ways refused (the tile search and its pulling disagreed); v28's ring places emptied Heaven's performers' rings. PR 10: the floor near -27 dB from loops whose volume is set at their start; the hawker 6.7 m off | the search takes a step only when the pulling would (`CrowdEdge24`), the places searched all round again; every other playing sound paused for a recording, she put at the chosen hawker's buyers' place |
| v30 | PR 7: a member 46 cm from a cart (moved by another rule after the cart's push). PR 11: the side step had one candidate; the bump ran at 353 cm/s, under a run; Heaven's forced chase read one already ending. PR 8 and PR 9 passed (v30b) | the cart's clearing after everything has moved; candidates from any band over a minute, `rd.RunSpeed 2`; the force ends the chases under way |
| v31 | PR 10: `sound24` run first in a fresh session: the square not stepped, the listener at the world's origin (the bell at -57 dB) | the step waits for the town's frame, the crowd at its number and the listener within 3 m of her |
| v32 | PR 11: Heaven's heads showed no turn on members behind the camera (a body not drawn is not posed). PR 10 passed (v32d) | heads read only on bodies drawn; steps aside and children's runs kept off a cart's way |
| v33 | PR 7 passed (v33c) | |
| v34 | PR 11: the child sent after her stood 10 m off for the chase; Heaven's heads read none ("drawn" was the body alone, Heaven's looks draw as their parts) | a child that comes no nearer takes a way over the free tiles; "drawn" is the body or a part in the last second, read at three moments a spot |
| v35 | PR 11: both cities pass (`react24`, `react24h`) after the children's way to her over the free tiles and the drawn members read for the heads | merged #215 |
| p24 | PR 12: `869`, the full cook and `package_mistward.ps1 -Test` into `builds\list24`: no cook errors, all 29 runs ok, no crash reports; the squares measured at Low, Medium and High (`docs/performance.md`'s "The squares' crowd") | |

PRs 1 to 10 merged in the order #205 (PR 2), #206 (PR 4), #207 (PR 1), #208 (PR 3), #209 (PR 5), #210 (PR 6), #211 (PR 9), #212 (PR 8),
#213 (PR 7), #214 (PR 10).
