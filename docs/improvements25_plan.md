# The list of 2026-12-07: plan (`docs/improvements25.txt`)

The list has 45 items. Five areas are covered below:

- **Speed:** where the town squares' frame time goes, and the engine's tools for many characters.
- **Fixes:** in the squares and the dungeon.
- **New animals and a wagon:** modelled in Blender.
- **Heaven:** its towers, hotel and streets.
- **The cities and the hero menu.**

The plan follows the lists before it:

- **Work:** a PR a piece, each written in a worktree of its own (`E:\code\claude-ue5-l25<x>`), tested on an integration branch in the main tree (one editor at a time), then merged by itself.
- **Code:** C++ goes in `RD/RDList25*.cpp`. Stages are `968_improvements25.py <part>` (fixes and Heaven), `969_animals25.py <part>` (the Blender animals and the wagon) and `970_perf25.py <part>` (the speed work's assets).
- **Blender:** the scripts are `pipeline/blender_numpy/*25*.py`.
- **Tests:** `884 ... -Light` and `868` steps, each listing its false conditions by name (`failed`), as list 24's do.

## What the code does now (read before the plan was written)

1. **Two kinds of people walk the squares.** Neither is a Character:
   - **The crowd (`ARDCrowd24`):** members are skeletal mesh components on one actor. It already does four things:
     - decides bands by distance on the CPU every 0.25 s;
     - animates at a lower rate in the middle band;
     - freezes the far band and draws members past 45 m as instanced pre-posed meshes;
     - gives shadows to the nearest 10 only.
   - **Townsfolk (`ARDTownsfolk`):** each is an `AActor` with its own movement, with no CharacterMovement, AI controller, behaviour tree or perception. So "AI / behaviour tree update frequency", "perception traces" and "character movement updates" apply only to the monsters (`ARDMonster : ACharacter`), which are seldom in a town.
2. **No engine tool for many characters is on.** The code names none of the animation budget allocator, the significance manager, update-rate optimisation (URO), the animation sharing plugin, fixed skeletal bounds, Detour crowd or Mass Entity. Leader pose is used for parts (clothes, hair) in 16 files.
3. **What the squares measured (`docs/performance.md`, "The squares' crowd", the list 24 package at 3840 x 2160 with DLSS Ultra Performance on an RTX 3060):**
   - 28.9 to 30.2 FPS in the squares at noon, GPU 31.6 to 33.0 ms, game thread 16.5 to 18.0 ms;
   - 40 more crowd members cost 1.4 ms of GPU and 1.6 ms of the game thread.

   The GPU is the larger share. The game thread's share is what threading can help.
4. **The crowd is made and taken away with the town.** Members fade in and out but are new components each time (`AddMember`). That is the pooling item.

## The plan's PRs

The PRs are ordered by what touches what. PRs that change the same files go one after the other.

### PR 1: profile the game (no stage; C++ `RDList25a.cpp`; `perf_mistward.ps1`): merged, #220
This PR profiles where the time goes, on the CPU and the GPU, before anything is changed. Its tests are `884 perf25`, the package runs, and `docs/performance.md`'s "Before list 25".

- **The GPU frame by pass.** In the squares the GPU is the larger share (about 32 ms against a game thread of about 17 ms in list 24's package), so the GPU is profiled first.
  - **Per-pass times:** the engine's GPU timings in the package, from `stat gpu`'s counters, a `ProfileGPU` dump per place, and the GPU track of the Insights trace (`-trace=gpu`).
  - **What they break down into:**
    - shadow depths (virtual shadow maps' pages);
    - the base pass and Nanite's raster;
    - Lumen's lighting and reflections;
    - translucency;
    - the hair and skin of the NPCs;
    - skinning (skeletal meshes' compute);
    - post-processing;
    - the upscaler.
  - **Who costs what:** the same places are profiled with the crowd at Low and High, and with the townsfolk and workers hidden (`rd.*` switches), so each pass's share of the people is read.
  - **Where it lands:** written as a `gpu25|<place>|<pass>|<ms>` line, kept beside the `perf|` lines, and tabulated by `perf_doc.py`.
  - **Driver counters:** `-RDPerf` records the draw calls and primitives drawn per frame (`stat rhi`'s counters) and the skeletal meshes drawn.

- **Threads.** `-RDPerf` records the game, render and RHI thread times, the worker threads' busy share, and the task graph's per-core load.
  - It takes `stat threading`-style counters through `FTaskGraphInterface` and `FPlatformTime` and a short Unreal Insights trace (`-trace=cpu,frame,task`) in the squares of Brokenspire, Heaven and Graymourne.
  - It answers the list's questions: is the work single threaded, and how evenly is it spread over the cores.
- **The game thread's frame.** It is split by system:
  - the crowd's `Pass` and `Step`;
  - the squares' life and events;
  - the townsfolk's ticks;
  - the traffic;
  - the skeletal meshes' animation evaluation;
  - bounds and transforms.

  This uses `SCOPE_CYCLE_COUNTER`s in the town's code, written out as a `perf25|` line.
- **A baseline.** The package is run with list 24's places (cities and biomes) at 3840 x 2160 and 1920 x 1080.

### PR 2: animation and mesh settings (stage `970 bounds,meshes,animbp`; C++ `RDList25b.cpp`): merged, #221
This PR depends on PR 1's baseline, and its GPU passes say which of these settings to try first (skinning and shadows if the people's share is there). Its tests are `884 anim25,anim25h -Light`, plus the cost again in the package (PR 13).

- **The animation budget allocator.** The `AnimationBudgetAllocator` plugin is enabled. Every crowd member's, townsperson's and worker's skeletal mesh is a `USkeletalMeshComponentBudgeted` registered with it, so that:
  - the nearest keep full rate;
  - farther ones update less often and interpolate;
  - the budget follows the graphics settings (`a.Budget.BudgetMs`).

  The crowd's own bands stay as they are, and the allocator works inside them.
- **Update-rate optimisation (URO)** is on for every NPC mesh (`bEnableUpdateRateOptimizations`, with the distance factors set).
- **Visibility-based ticking:** `VisibilityBasedAnimTickOption` is `OnlyTickPoseWhenRendered` for NPCs. The heads PR of list 24 already relies on it.
- **Fixed skeletal bounds** (`bComponentUseFixedSkelBounds`) on the NPC meshes, with bounds measured by a stage to cover their clips.
- **Multi-threaded animation update:** `a.ParallelAnimUpdate`, `a.ParallelAnimEvaluation` and `a.ForceParallelAnimUpdate` checked on. Each NPC anim instance must be thread-safe: a C++ `NativeThreadSafeUpdateAnimation` where the AnimBP's event graph reads the actor.
- **Fewer materials:** the crowd's looks and the workers' with more than two material slots are merged into one atlas material each (`970 meshes`), as far as their dyes allow. A look that cannot merge is listed.
- **Shadows by distance.** The crowd's "nearest 10 cast" is kept. Townsfolk and workers past 25 m stop casting dynamic shadows, and contact shadows are on for the near ones.
- **The animation sharing plugin, or leader pose.** The plugin is tried for the crowd, which shares one skeleton and a handful of clips (members on the same clip and phase driven by one master). It is kept only if it measures faster than the bands.

### PR 3: the significance manager, ticks and pooling (C++ `RDList25c.cpp`): merged, #229
This PR needs PR 2's component types. Its tests are `884 sig25,pool25 -Light`, plus the package.

- **The significance manager.** `USignificanceManager` scores every townsperson, worker, crowd actor, square actor, horse and monster by distance and screen size. The score sets three things:
  - **Tick intervals:** full rate near, 0.1 to 0.5 s far, tick off past the town's far band.
  - **The monsters' controllers:** behaviour-tree and perception intervals (sight traces less often far away), and `CharacterMovementComponent` rate (movement off when unseen and far).
  - **Townsfolk movement:** their own movement is stepped less often far away.
- **Pooling.** Crowd members, wanderers (PR 10), passers and workers come from a pool of components and actors per town, instead of being spawned and destroyed. A member who fades out returns to the pool. A town left keeps its pool for the next town's crowd, up to the High crowd's size.

### PR 4: Detour crowd avoidance, stuck walkers and the solid cart (C++ `RDList25d.cpp`): merged, #227
Its tests are `884 stuck25,through25,cart25 -Light`.

- **The horse and cart she walked through:** the ox, its cart and the rider's horse block her capsule. They are list 24's PR 7 passers, and the crowd's capsules near her stay as they are.
- **Stuck walkers** ("some walkers get stuck on each other"):
  - Townsfolk and workers avoid one another by Detour crowd-style velocity avoidance. The engine's `UCrowdManager` / `UCrowdFollowingComponent` work only with AI controllers on the nav mesh, and the town has its own tile paths, so the plan is either the engine's `dtCrowd` on a nav mesh of the square, or the same reciprocal velocity rule on the town's tiles. PR 1's measure and a spike decide.
  - A walker held for 2 s steps aside and plans again.
- **"A line of identical NPCs walk to the temple and disappear":**
  - Find which system makes them (probably the procession of list 24's PR 8, or a pool's repeat). Give each walker a look of its own, and make it solid to her.
  - People pass through each other only where she cannot see them. The test counts overlaps seen from her camera.

### PR 5: the Blender animals (stage `969 pigeons,dogs,cats`; `blender_numpy/animals25.py`; C++ `RDList25j.cpp`): merged, #222
Its tests are `884 animals25 -Light` and the pictures.

- **The animals:**
  - pigeons: 3 or more variants;
  - dogs: 4 or more breeds and sizes;
  - cats: 3 or more coats.
- **How they are made:** modelled and textured in Blender by script, as the ships and the farm animals were. Each animal has a rig and clips (idle, walk, run, peck or sniff, flee, take-off and fly for the pigeons, sit), exported as FBX.
- **In the game:** they replace list 24's stand-ins (tinted hens, a scaled wolf, squirrels) in `ARDSquareLife24`.
- **Checks:** each variant is pictured from the front and side before import. Its feet are measured on the ground and its clips' speeds against its movement.

### PR 6: the covered wagon (stage `969 wagon`; `blender_numpy/wagon25.py`; C++ `RDList25e.cpp`): merged, #223
It comes after PR 5, sharing the import path. Its tests are `884 wagon25 -Light`.

- **The wagon** (`wagon25.py`): a covered wagon modelled, textured and rigged in Blender, with turning wheels and a shaft for two horses.
- **The horses:** the Ultimate Horse Pack's, harnessed, with their walk clips.
- **The driver:** a seated drive clip holding the reins, made with `town_work_clips.py` as the cart driver's was, the reins solved to the hands as `927 reins` does.
- **Its place in the game:** it replaces the ox cart's role in PR 7 of list 24.
- **Collision:** the wagon and the horses are solid to her and the crowd. The current ox cart is made solid in PR 4 ("the player can walk right through the horse with the cart"), and the wagon keeps that rule.

### PR 7: datacentre racks (stage `971 racks`, a file of its own beside `969`'s animals; `blender_numpy/racks25.py`; C++ `RDList25k.cpp`): merged, #228
Its tests are `884 racks25 -Light` and the pictures.

- **The racks:** four or more rack designs modelled and textured in Blender from reference pictures of real datacentre racks:
  - a server rack with 1U and 2U servers;
  - a storage array;
  - a network rack with patch panels and cables;
  - a cooling or power unit.

  They replace list 24's one mesh with four light patterns.
- **Their lights:** the blinking LED material (`M_RackBlink24`) is kept on each design's light faces.
- **As made:** six designs (ServerA, ServerB, Storage, Network, Power, Cooling) at SM_server's measured size, one texture atlas, every light a
  quad of its own on the slot `Rack25_LED` in `M_RackLed25` (list 24's blink on each light's own UV cell); eight slots a level
  (`Heaven.ServerRack25_<n>`, `Tower.ServerRack25_<n>`), the rack's row hash stepped one slot a rack along it; `rd.Racks25 0` lays list 24's.

### PR 8: Heaven's towers (stage `972 tower,town`, the plan's `968 tower`: PR 12 took `968`; C++ `RDList25f.cpp`, `RDTower24.cpp`, `RDList23f.cpp`): merged, #224
This is one PR, because every item changes the tower floors' plan and pieces (list 23's lesson: change every footprint in one PR). Its tests are `884 tower25_*,towerplan23,tower24_* -Light`.

- **Look and light:**
  - **Bare, blinding upper floors.** These floors are untextured and the light is blinding: they get the floor, wall and ceiling surfaces of list 23 (`960 surfaces`), and the light measured with the exposure held. The owner's picture of 2026-12-06 is the reference.
  - **Brick walls on the 5th floor** use the building's wall, except where a mural or notice wall is meant.
  - **Lights in mid-air** inside buildings (Heaven-wide) hang from the ceiling at its height, or are left out.
- **Layout:**
  - **The 5th floor's conference room** is blocked by its table: the table is kept clear of the doorway.
  - **The lobby is one floor above the street:** it is put level with the street.
  - **The towers grow** if people do not fit.
- **Furnishing:**
  - Every office gets a desk, a chair and storage, and none is left empty.
  - The offices have doors.
  - The bathrooms have doors, signed Men and Women, or All-Gender where there is one.
  - The conference rooms have doors, glass with a handle where the walls are glass, and a name sign.
- **Signs:**
  - an exit sign over the lobby's way out;
  - the tower's name beside its entrance outside.
- **People by day** (the tower level is never empty): office workers wander, sit at desks and sit in conference rooms, and technicians work in the datacentres. They use the townsfolk's seated and work clips.
- **`rd.GoTo brokenspire` from inside a tower** puts her on the pavement by that tower: the tower level is left by the game's own way first.

### PR 9: Heaven's hotel, roofs, streets and kiosks (stage `973 spiral,doors,stop,kiosk`, the plan's `968 hotel`; C++ `RDList25g.cpp`): merged, #225
It comes after PR 8. Its tests are `884 hotel25,roof25,stop25,kiosk25 -Light`.

- **Hotel:**
  - **The sleeper in the lobby:** keepers sleep in a room, or fade away until morning.
  - **Spiral stairs** replace the straight ones in the hotel. They are a piece made by `968 hotel`.
  - **Doors:** every room has a door and a room number, the ground floor too, and every bathroom has a door.
- **Roofs:** a roof reached by stairs or by a lift gets a stair or lift housing with a door and a roof.
- **Streets and the square:**
  - **Stop signs:** red with STOP on both faces, the post ending at the sign's bottom.
  - **Kiosks:** each in the square has a sign or label of what it sells, using list 18's stall sign words.

### PR 10: the cities' wanderers (C++ `RDList25h.cpp`): merged, #230
It comes after PR 3's pooling. Its tests are `884 wander25,wander25h -Light`.

- **Who:** 20 to 30 wanderers in every city, plus 0 to 30 each way. They walk the main streets north, south, east and west to the wall and back to the square.
- **Out of sight:** they appear and disappear only where she cannot see them.
- **At night:** they fade away one by one.
- **How they are drawn:** they are light members like the crowd's, from the pool, with the crowd's bands and the significance manager.

### PR 11: the cities' fixes and the dungeon (C++ `RDList25i.cpp`): merged, #226
It is independent and can run in parallel with PRs 5 to 7. Its tests are `884 heads25,lines25,blink25,chapel25,wall25,tier25 -Light` and `868 tier25`.

- **The squares and the townsfolk:**
  - **Heads missing or see-through on some NPCs:** find which looks (likely list 24's fade copies left on, or a look's head part missing a material), fix them, and test every look's head drawn opaque.
  - **Two reflective grey lines through the square:** find the pieces (likely a road or gutter strip, or list 24's gutters) and fix their material or placement.
- **Buildings in every city:**
  - **Pin-point lights blinking on buildings' dark sides:** most likely specular sparkle, which list 23's shimmer work names. Measured by list 23's pan.
  - **A dark chapel that lights up when entered** (Immersive): the interior lights show from the door's opening.
  - **The wall beside a door vanishing as she enters:** the see-through rule takes only walls that block the camera.
- **The dungeon from Brokenspire:**
  - **Room names on the Tier 2 dungeon when revealed:** a revealed room shows no name until visited.
  - **The Tier 1 teleporter no longer reaching Tier 2** after a round trip through the town: the teleporter pair is kept in the kept dungeon (`FRDDungeonSave`).

### PR 12: the hero menu's sound and music (stage `968 menu`; C++ in `RDHeroSelect.cpp`, `RDHeroMenu20.cpp`): merged, #219
It is small and independent. Its test is `868 menu25 -lv mistward_castle_select`.

- **Sound:** a sound when moving between options, from the library's UI sounds.
- **Music:** the menu's music loop, from the library's music, chosen by name and measured by a recording.

### PR 13 (this PR, with the docs): the package and the measure after (no stage; `869`, the full cook, `package_mistward.ps1 -Test` into `builds\list25`)
- **The frame rate after.** The cities and the heavy wild places (the volcano, glacial, the autumn forest) are profiled again with PR 1's places and settings, CPU and GPU, against the baseline and list 24's.
- **`docs/performance.md`'s "After list 25":** a table per place of FPS, GPU, game thread and the threads' spread, and the GPU's passes before and after.
- **Docs:** CLAUDE.md, the level documents, the rules files and TODO.md.

## The engine's large-crowd systems (investigated in PR 1, decided in PR 2)

Mass Entity with representation switching, and animation-to-texture (vertex animation textures) for far crowds, are investigated:

- **The plugins in 5.9:** MassEntity, MassCrowd and AnimToTexture.
- **What they would replace:** the crowd's far bands (the frozen and instanced members).
- **The cost:** measured in a prototype square.

They are adopted only if the prototype is faster than list 24's instanced far band at the same look. The plan does not assume either.

## The order and what runs at once

1. **First:** PR 1 (the baseline), PR 11 (independent fixes) and PR 12 (the menu). Their agents run together.
2. **Next:**
   - **Speed chain:** PR 2, then PR 3, then PR 4. These are the PRs that change the town's people.
   - **Blender chain:** in parallel with the speed chain, PR 5 then PR 6 (one import path) and PR 7. These are Blender work in their own worktrees.
3. **Heaven:** PR 8, then PR 9.
4. **Then:** PR 10, after PR 3's pooling.
5. **Last:** PR 13.

Tests run one editor at a time on the integration branch. Each PR merges main in first.

## The plan's review

- **The speed items assume Characters.** The list's AI, behaviour-tree, perception and movement items assume Characters. The towns' people are actors with their own movement, so those items apply to monsters, and the townsfolk get the significance manager's tick and step instead (PR 3).
- **The animation budget allocator** needs the budgeted component class. The crowd's members are components made in code, so they can be made budgeted, and the townsfolk's meshes are made in code too.
- **Multi-threaded animation** is only a gain if the anim instances are thread-safe. PR 2 checks the AnimBPs for game-thread reads.
- **Detour crowd** is tied to the engine's AI and nav mesh. PR 4 decides between it and the same rule on the town's tiles by a spike, not by assumption.
- **The Blender models** are the largest risk of time: rigging and animating several animals and a wagon. Each is pictured and measured before import, and each animal kind is its own PR commit, so one can be merged without the others.
- **PR 8 is large.** It is kept as one PR because every item changes the tower's floor plan, and a later PR would re-plan what an earlier one tested.
- **The GPU is profiled.** The first version of this plan profiled only the CPU's threads while the GPU is the larger share of the squares' frame. PR 1 now breaks the GPU frame down by pass and by who is drawn (the owner's question of 2026-12-07).
- **Coverage.** Every item of the list is placed in one PR. The review read the list against the PRs, item by item; the horse and cart was in two PRs and is now PR 4's alone.
- **"Without sacrificing graphical quality."** Each speed change is measured with and without it in one session (`rd.*25` switches), and pictured near and far. A change that shows in the near pictures is kept off.

## The test rounds

Each PR was written in a worktree of its own; PRs 1 to 11 were tested together on the integration branch in the main tree (each PR's branch
merged into it, one editor at a time), with `-Light`, on 2026-12-08 and 2026-12-09; PR 12 alone (round m25a). Each step lists its false
conditions by name (`failed`). Round R25 (R25a to R25i) was the full regression: every list 25 step with the squares', Heaven's and the
towers' steps of the lists before.

| Round | What failed | What fixed it |
|---|---|---|
| m25a | PR 12 passed (`868 menu25`) | merged #219 |
| n25a | PR 5: `animals25` and `animals24` began 23 s after a 270 s load, before the generator had ticked (the loading cover up the whole run) | both wait for the town's frame, as the crowd's steps (ae86d2b6) |
| p25 | PR 2: `970 bounds` posed each body and copied each pose with Geometry Script: stalled after 10 of 92 bodies, the editor down in D3D12 seven hours later | the bodies boxed from the skeleton on the CPU, in batches (47d91fde) |
| r25 | PR 2: no body driven by the budget (a world's allocator is made disabled), the boxes up to 257 cm past the meshes (one margin on every side, the death clip in the fallback box). PR 1: the render thread read 0.000 ms. PR 4: `cart25` found two carts already going; walkers "held 2.0 s, 0 near" stepped aside. PR 5: the cats and the walking dog off screen read still. PR 6: `969 wagon` stopped on `KismetProceduralMeshLibrary`. PR 7: a rack matched on another storey. PR 8 (r25f): the 12-cell towers' rooms unfurnished, empty cubicle rooms. PR 9 (r25e): the spiral's treads as wide at the post as at the rail, the kiosk boards under the roofs. PR 11: `heads25`, `lines25`, `blink25` (no view), `wall25` (the trace met the hidden piece's copy), `roomnames25` (a Junction walked into) | the allocator enabled with `rd.AnimBudget25`; a margin per side, a fall's box out of the fallback; the render thread by its own CPU time; a cart going counts as made; a held walker with nothing near plans again, a door stops the clock; clips read on drawn bodies; `ProceduralMeshLibrary`; racks matched in z; a doorway's lane 140 x 130 cm; wedge treads, raised boards; the gutter's instances lowered one by one, the views searched, the camera's channel, a named room |
| s25 | PR 6: `969 wagon` stopped on `math`. PR 3 (s25b): every far walker took its whole interval in one step. PR 10 (s25c): the crowd made again took the wanderers with it | the file read for every name it uses; a step a quarter second at most; the wanderers kept and taken over (`WanderKeep25`, `WanderAdopt25`) |
| t25 | PR 2 (t25a): URO's thresholds compared as screen sizes with a radius squared (every near body every 3rd or 4th frame), bodies walking in during the probe. PR 11 (t25b): `lines25`'s gutter colour. PR 9 (t25d): she stopped on the roof's flight a tread up; the SAFETY board's picture a passer-by. PR 8 (t25e): 22 meeting rooms with fewer than two chairs; an office 9 % clipped at 0.45 | thresholds in its units; near and far at both ends of the probe; the gutter 0.14; the tread under her or the next one up; the board pictured by the test's camera; the table where the most chairs fit; `rd.TowerLight25` 0.15 |
| u25 | PR 6 (u25a): `shoppers24` read no animal before the wagon. PR 3 (u25b): `sig25` read slower at the editor's 4 to 13 frames a second; `dist16` found 10 of Ashenreach's lights casting past 20 m (two rules set one flag). PR 10 (u25c): 86 wanderers gone at once when their lanes were made again, crowd numbers among theirs, the short streets unfilled | the cart line names `HorsePair`; "slower" read at 1.3 frames or more; one owner for the lights' shadows (`rd.ForgeShadow25`); the streets taken over, numbered after the wanderers, filled in turn |
| w25 | PR 2 (w25a): no townsperson near at both ends of the probe. PR 11 (w25b): the blink measured mode by mode, none helping | the near set read before the nearest workers; `rd.Blink25` 0 by default, modes 5 to 9 added |
| x25 | PR 3 (x25a): the shadow passes stamped a monster behind the camera as drawn; an interval set anew every pass; a walk's end seen late. PR 10 (x25b): `crowd24`'s middle band under the budget; a wanderer's trace met an awning | on screen by the render time on screen, then the view's cone; intervals in steps of 1/30 s; a walk's end read inside its steps; `crowd24` reads the middle band under the budget; the trace from 60 cm |
| y25a | PR 2: every townsperson's body is named Body, and the probe's start distances were keyed by name | keyed by owner and name |
| z25a | PR 10: a wanderer on a point the town called pavement with something solid at body height | the ground measured: a cell refused where anything static stands 50 to 170 cm up (`WanderSolid25`) |
| B25 | PR 10 (B25a): a wanderer made out of sight stepped into view 0.2 s later. PR 3 (B25b): townsfolk about the 110 m line ticked between off and on | made only where its next 3 m are out of sight; off stays off until 5 m inside the band |
| R25 | PR 4 (R25a): `through25`, she saw the door's point through the doorway (only the leader came out). PR 6 (R25a): `wagon25` stopped 2.1 m short behind the wagon by a crowd member. PR 7 (R25a): `racks25`'s floor changed as much as the lights. PR 2 (R25b): a near townsperson at URO's rate 4 (the renderer's factor held from a frame it was not drawn). PR 3 (R25b, R25c): `sig25h` read "off" against an older game, `events24` read the doomsayer's ring outside his preaching (the tests'). PR 10 (R25c): a wanderer taken the moment it left the view. PR 11 (R25e): `blink25`'s views read 0.4 to 5.5 grey levels. PR 9's five steps passed (R25h), PR 8's 14 (R25i); PR 5's `animals25`, PR 3's `pool25` and the squares' steps passed | points out of her sight inside the building; a blocked way walked again beside it; the blink against the same rack dark; each body's own URO factor (`rd.UROOwn25`); a wanderer goes after a second out of sight, watched every frame; the tests' windows fixed; every building a candidate view, the brightest by day |
| F25 | F25a: PR 7's dark control did not darken the drawn racks; PR 2's `anim25`, `anim25h` and PR 6's `wagon25` passed. F25b: PR 4's `cart25` found the wagon, not the ox cart; `stuck25`'s scribe stood behind Gerda; PR 10's `wander25` turned a walker back short of its street's end (a lane cut short); PR 3's doomsayer ring; PR 11's `blink25` passed | the lights put out by dynamic instances; `cart25` with `rd.Wagon25 0`, an aside passes one standing, a townsperson's capsule passes the crowd's; only lanes reaching their street's end; a ring's member that never arrives let go (`rd.RingStale25`) |
| G25 | G25a: `racks25` FAILED (the test: TSR's history faded the 1-pixel lights over the dark pictures); `wagon25`, `through25`, `cart25`, `stuck25` ok. G25b: `events24` FAILED (the game: two carts held still re-held the doomsayer's ring every frame, 95 to 440 cm off for 70 s); `wander25`, `wander25h`, `events24off25`, `sig25`, `sig25h` ok | the blink read on the lights' own pixels with TSR off (e7e63690); a cart held past `rd.CartStall25` (3 s) holds nobody (e6cee059) |
| H25a | `racks25` ok (ServerA 0.66 / 0, Storage 0.54 / 0, ServerB 0.23 / 0.005 of the lights' pixels changed lit / dark; Network set aside, its view moved) | merged #228 |
| I25a | `events24` (3 watching the doomsayer at once, a heckler), `events24off25`, `sig25`, `sig25h` ok | merged #229 |

PRs 1 to 12 merged in the order #219 (PR 12), #220 (PR 1), #221 (PR 2), #222 (PR 5), #223 (PR 6), #224 (PR 8), #225 (PR 9), #226 (PR 11),
#227 (PR 4), #228 (PR 7), #229 (PR 3), #230 (PR 10); PR 10's `sys:wander` row in PR 1's profile went with #230 (88186808).

PR 13: the Shipping package `builds\list25` (0 cook errors) and the Development package `builds\list25_dev`, from main ab081441. Of the Shipping package's 30 runs every one passed (no crash reports; the wilds' 20-minute walk 3.9 km, 10.9 GB at most) but `display20f`: the game reported Fullscreen at 2560 x 1440 with the screen's own size offered, and Windows kept the monitor at 3840 x 2160; it failed alone twice too (TODO's flake since list 22; no PR of this list touched the display). The after profile (`docs/performance.md`'s "After list 25" and "What list 25 changed"): the game thread 12.7 to 10.5 ms in the cities (Shipping, 1080p; 32.0 to 23.8 with crowd High), the townsfolk 0.51 to 0.33 ms, the GPU's skinning 2.56 to 1.79 ms with 22 % more skeletal meshes; the frame is the GPU's (30 to 32 ms), so the cities' frame rates are unchanged. The Shipping 4K run's drops were hitches, measured again alone.
