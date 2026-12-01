# The list of 2026-11-30: the plan (`docs/improvements20.txt`)

> "on the choose your hero screen, there should be a Menu button to: Load a Game, Gameplay, an Options button that leads to an Options
> screen ... in the first town square, all of the tradesmen have the same name and the same 3d model ... when pressing escape to choose
> another hero, not all of the textures will appear on the characters for a few seconds ... for the display mode Windowed Fullscreen, the
> only resolution possible is the screen's own ... when choosing a Fullscreen display mode, you can never go back to a higher resolution
> than the one you've chosen ... break up these changes into appropriate pieces, formulate a plan ... create a PR for reasonably sized
> portions of the plan and execute each PR in an order that would be most efficient ... once the PR is merged, build the shipping binary."

The user's choice (asked once, 2026-11-30): in **Windowed Fullscreen** the window still covers the screen; the game **renders at the
chosen resolution and scales it up** to fill it. With a DLSS mode on the Options page's Upscaler, DLSS draws its share of the chosen
resolution.

## What the code does now

1. **The hero screen** (`ARDHeroSelect`, `RD/RDHeroSelect.cpp`, the map `mistward_castle_select`) has START, AUTOPLAY, QUIT GAME and
   CONTINUE (the newest save). It has no generator, so the Escape menu's pages (the generator's `MenuItems`, `GetMenuLines`,
   `StepMenuValue`, `ActivateMenuLine`, drawn by `ARDHUD::DrawMenu`) are not there. Every option those pages set is already kept in
   `GameUserSettings.ini` (`[RandomDungeon.Volume]`, `[RandomDungeon.Options]` ShowControls, ShowQuests, Structures, KeepItemsOnDeath,
   Difficulty, Upscaler) and the display in the engine's own user settings, so a page on the hero screen can read and write the same keys.
2. **The square's stand keepers** are posted by `ARDSection::PostStallKeepers17` (role `Trader`, `Index` 4000 + the trade) and spawned by
   `SpawnTownPeople`, which deals the role's defs in turn: Brokenspire has one `Trader` def, so all twelve keepers are the same body with the
   same name.
3. **The hero screen's figures** are drawn the moment the map is up; their textures stream in over the next seconds (the menu has no
   loading cover of its own; the Escape menu's "Choose another hero" opens the map by `OpenLevel`).
4. **The Resolution line** (`GetResolutionChoices`, `OpenOptionsPage`, `ApplyDisplaySettings`, `RD/RDMistward4.cpp`) says "the screen's
   own" in Windowed Fullscreen and takes no other choice.
5. **The Fullscreen choices** are the common sizes no larger than `UGameUserSettings::GetDesktopResolution()`. In exclusive fullscreen at
   2560 x 1440 that is the screen's current mode, 2560 x 1440: 4K drops out of the list, and the page never offers it again.

## The pieces, as PRs, in this order

### PR 1 ? the display choices (items 4 and 5)

- **The largest size is the screen's own, not its current mode** (`GetDesktopResolution` is the monitor's current `DisplayRect`,
  `GameUserSettings.cpp`): the primary monitor's `NativeWidth` / `NativeHeight` from its EDID (`FDisplayMetrics`), falling back to the
  largest mode of `RHIGetAvailableResolutions` (never `MaxResolution`: it is filled only outside the editor and takes in DSR modes above the
  native size; never the current rectangle, which is the fault itself). The Fullscreen list is the common sizes up to it that the screen
  really offers (`GetSupportedFullscreenResolutions`), so the driver never snaps a size to another.
- **Windowed Fullscreen takes a resolution**: "the screen's own" and the common sizes below it **of the screen's aspect** (1280 x 720,
  1600 x 900, 1920 x 1080, 2560 x 1440 on a 4K screen: the engine's secondary fraction is one for both axes). The window stays the screen's
  size; the chosen size is the view's **output** resolution, scaled up to the window by the engine (`r.SecondaryScreenPercentage.GameViewport`
  = chosen / screen x 100, `GameViewportClient.cpp`). "The screen's own", Windowed and Fullscreen set it to **0** (the engine's own: 1.0 in a
  packaged game), never 100. Set at the variable's own priority (as `RDUps31Set`), and only outside the editor (`GIsEditor`: the editor's
  play window keeps its own, as Apply does now). The temporal upscaler draws below the chosen size as before: TSR's own share follows the
  secondary size, and DLSS's output is the secondary size (`DLSSUpscalerPrivate.h`'s `GetSecondaryViewRectSize`), so a DLSS mode draws its
  share of the chosen size. Kept in `[RandomDungeon.Options] BorderlessRes`; applied by Apply, at every level's start and on the hero screen.
- **Tests**: the editor cannot show item 5 (its desktop stays 4K: the old code would pass), so a seam: `rd.Display20Current <w>x<h>` takes
  the place of the screen's current mode for the list (`868 display20` on the castle: with 2560 x 1440 given, 4K still listed; the
  Windowed Fullscreen choices; Apply's line and the ini read back). The package: the `display` run gets a second part started in
  Fullscreen 2560 x 1440 that writes the Options page's choices into its mark (4K among them), and a third in Windowed Fullscreen at
  1920 x 1080 that writes the window's size (the screen's) and the view's output size (1920 x 1080). The Development package's NGX line
  (DLSS's `DestRect` 1920 x 1080 with `-RDUpscaler=4`) is read by the final check. `868 options` first has its stale assertion fixed (it
  wants 4 choices; the page has had Structures, its note and the Upscaler since).

### PR 2 ? the hero textures there when the screen shows (item 3)

- **Measure first**, in a Development package staged on the existing cook (`-SkipCook`: allowed until a PR adds a property to a saved
  map's class, which PR 3 does): the hero screen opened from Brokenspire's Escape menu; for each figure (its body, armour and held weapons)
  every texture its materials use, read every 0.1 s from the first drawn frame (`GetNumResidentMips` against the mips wanted,
  `IsFullyStreamedIn`), written to the log: which textures arrive late and by how much.
- **The fix**, by what the measure shows (switchable, `rd.HeroPrestream20`, so one package measures both):
  - the figures' textures asked for in full as the screen's map starts (`PrestreamTextures(8, true)` on their mesh components, mips forced
    while the screen stands), and the screen held behind the loading board until they are in (the movie player's cover kept up for this map
    only: `bAutoCompleteWhenLoadingCompletes` off, `RDList16b.cpp`, stopped once they are in), 8 s at most;
  - never-stream is not used: it would keep every hero's set resident in every level (about 21 MB a 4K texture).
- **Tests**: the same measure in the Development package with the fix on: every figure texture fully in at the first frame the heroes are
  seen, and the time the board waited. `868 menulook` again.

### PR 3 ? the hero screen's Menu (item 1)

- **One menu for both screens** (as built): the hero screen spawns a generator that runs only its menu (`bMenuOnly20`, a plain member
  set before the spawn finishes: it builds nothing, its main page is Load a Game, Gameplay, Options, Back, Escape never opens it, it does
  not pause or take the pointer). Its items, lines, keys, mouse, Load page and the options' settings are the Escape menu's own code; the
  drawing moves out of `ARDHUD::DrawMenu` into `RD/RDMenuDraw20.cpp`, which any HUD calls with its canvas and painted interface, so the
  hero screen draws the same pages. No copy of the menu's code, and no property on a saved map.
- **A MENU button** on the hero screen below CONTINUE; also M and the pad's View. **Escape** shuts an open page and, with none open, arms
  QUIT as now (`868 menu`'s two Escapes still quit); the pad's **Start** stays START. While a page is open the screen's own keys (A D,
  arrows, wheel, Enter, P, C, [ ]) and the board's clicks go to the page. Pages:
  - **Menu**: Load a Game, Gameplay, Options, Back.
  - **Load a Game**: the saves as the Escape menu's cards; choosing one loads it (`URDSaveGame::LoadAndOpen`, as CONTINUE).
  - **Gameplay**: When you die, Difficulty.
  - **Options**: overall volume, action sounds, environment sounds, music, controls hint, quest window, structures and its words,
    resolution, display mode, upscaler (PR #164's line, so both pages match), apply display settings, back. **Structures** sets the game
    instance's choice (`Structures17`, clearing a command line's) as well as the ini (the ini alone is not read again).
  - The menu music follows Overall and Music as they move. The select map's painted interface is checked for the menu's pieces
    (`panel_wide`, `button`); a missing one is drawn plain.
- **Tests**: `868 heromenu20 -lv mistward_castle_select`: each page's lines; a volume, the controls hint, structures (the game instance's
  too) and difficulty changed and read back, then put back; Escape on a page goes back, with none open arms QUIT; the Load page lists the
  saves and loads one (the level opened is the save's); pictures of every page at 1080 lines (the boards fit); `868 menu` and `868 options`
  on the castle again.

### PR 4 ? the square's vendors (item 2)

- **Twelve keepers, each a different peasant**: `953 vendors` adds twelve defs for Brokenspire's stands, role `Trader` with a town of
  their own (`Brokenspire.Stalls`: so no other town's trader or keeper is dealt one), one per trade, its `Calling` naming the trade. Bodies
  from the NPC packs already on the townsfolk's skeletons (NPC_Characters' five, the Beggars' unused variants, the Servant, the Kids' young
  woman, the Sailor's sixth), each different from the others and from the town's own trader, picked from a base-colour lineup of the
  candidates (peasant clothes: no armour, crown or modern dress; a body whose head is a separate part gets its head and hair as `Parts`).
  Each has a name and an occupation matching its stand: the weaponsmith, the armourer, the shieldmaker, the jeweller, the apothecary
  (potions), the cook (food), the scribe, the bookseller, the herbalist, the tinker, the chandler, the enchanter, with lines of its trade
  (its own lines only, not the 34 every trader shares). `869` after it (the new meshes' material usages).
- **The keeper by its trade**: `SpawnTownPeople` gives a stand's keeper (`Index` 4000 + trade) the def of its trade in Brokenspire; the
  keepers are posted last and the pick draws no random number, and `Used[Trader]` counts as before, so no other post changes. The store
  panel names its keeper ("Brannoc Hale, the weaponsmith"). The other cities keep their keepers as they are.
- **Tests**: `884 vendors20 -Light`: twelve keepers, twelve different meshes, names and occupations against their stands' trades, F at
  each opens its stand's store naming its keeper, a base-colour lineup picture; `884 stalls17,stalls18` again (they find keepers by
  `Stall17`).

### Then: the Shipping package

`package_mistward.ps1 -Test` (a full cook and its runs, the display run's new parts among them), then a Development package from the same
cook for the logs (the display's sizes, DLSS's `DestRect`, the hero screen's textures). The binary's place is reported.

### PR 5 (found by the package's Development log): the hero textures gathered at the game's material quality

The Development log showed a handled ensure each time the hero screen began: `GetUsedTextures(..., EMaterialQualityLevel::Num)` is
refused by 5.9's `UMaterialInterface::BuildQualityLevelRange` (which then falls back to the current level, so the 37 textures were the
same). PR 2's gather asks at `GetCachedScalabilityCVars().MaterialQualityLevel` now. A second ensure in the same log came from its "in"
test: `IsFullyStreamedIn` ensures in a cooked game when a texture holds every mip but its optional ones (StreamableRenderAsset.cpp 400);
the test reads the same rule from the texture's streaming state instead of calling it. Checked by a Development package on the same cook (no
ensure, `RDHEROTEX20` unchanged) and a Shipping package with the hero screen's and the wild walk's runs.

With it, the package's wild run: the 45-minute memory walk died 503 s in, struck by lightning three times (49 each) in the mountains'
storm, and failed (a death ends the walk, which would otherwise measure the town she comes back in). The walk is quiet for the monsters
already (`WildTest.AggroWas`); lightning now spares her while it is (`RDList14j.cpp`), and strikes everyone else as before. Play and the
editor's `888 storm14` are unchanged (the flag holds a value only during the packaged walk).

## Order and what runs side by side

- **PR 1 first** (the display, no property on a saved map). **PR 2 next**: its measure is a Development package on the existing cook,
  possible only before PR 3 adds a property; one package stages PR 1's and PR 2's code and measures both. **PR 3 after PR 2** (both change
  the hero screen; it reuses PR 1's lines). **PR 4** is independent: its lineup of candidate bodies is taken while PR 3 is reviewed.
- **One editor at a time** (the project's rule): tests and stages run one after another. What runs beside them: writing the next PR's code
  while a test plays (never while a package or build compiles the source), the reviews (an agent that did not write the code).
- **Each PR**: a branch, the code, its tests passing, a review by an agent, the review's fixes, merged. The Shipping package once, after
  the last PR (one package with every change).
- **Docs with each PR**: `CLAUDE.md`'s stage list and `docs/pipeline.md` (953), `docs/game-guide.md` and its `.html` (the hero screen's
  keys and pages, the Options), `docs/game-modes.md`'s neighbour pages for the display, `docs/levels/mistward_castle.md` and
  `docs/levels/brokenspire.md`, the README's level table, `docs/capabilities.md`, `TODO.md`, the `display` run's comment in
  `package_mistward.ps1`.

The plan was reviewed by an agent that did not write it; its points are taken in above.

## Risks

- **A screen without an EDID**: its native size falls back to the largest mode the adapter offers.
- **The hero screen's input**: Escape keeps QUIT when no page is open; the pad's Start keeps START.
- **Textures that stream slowly whatever is asked** (the packs' 4K textures): the board waits at most 8 s, and the measure says what is
  left.
