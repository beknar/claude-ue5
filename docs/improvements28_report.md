# The list of 2026-12-14: the wilds dressed by biome (report)

The list ([improvements28.txt](improvements28.txt)) asked for the wilds' plants, ground, paths, decals and wind dressed
biome by biome. The plan ([improvements28_plan.md](improvements28_plan.md)) split it into 16 PRs. Each one's own record,
lessons and limits are under its "Done" in the plan and in
[the wilderness's document](levels/wilderness.md); this page gathers what was shown, what was not, and the package.

## The PRs

| PR | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 2 | The scatter's local rules: density by noise, height and slope bands with soft edges; scale and colour by noise; a cull of its own; the tall grasses' far form | `rd.WildLayers28` | `888 layers28` |
| 3 | The neighbourhood rules: hollows and rises, near water and trees, away from roads and trails, least distance by priority thinning, the fields' and patches' edges; no seam at a chunk's edge in any order | `rd.WildLayers28` | `888 layers28b`, `RDWildProbe -Layers28` |
| 4 | The world's one change: the jungle biome (hot and wet cells), the meadows softer, the savannahs flatter with shallow drainage lines; the save's `WorldVersion` 7 | none (a version 6 save loads at Brokenspire) | `888 world28`, `RDWildProbe -Biomes28` |
| 5 | Trails: a farmstead's footpaths, animal trails, forest paths and their clearings, drawn as ribbons within 120 m | `rd.Trails28` | `888 trails28` |
| 6 | The ground's new layers: leaf litter under canopy, wet soil and moss by water and in the jungles, tilled soil in the fields | `rd.Ground28` | `888 ground28` |
| 7 | Decals: wheel tracks, road shoulders, worn gates, leaves and moss, animal tracks, water stains, wet hollows | `rd.WildDecals28` | `888 decals28` |
| 8 | Wind in the trees and tall grass, its offset off past 80 m and its shadows cached | `rd.WildWind28` | `888 wind28` |
| 9 | The farms: each crop's layout (rows, broadcast, patches), the fields' edges, the farmyard's groups, fences leaning or missing | `rd.Farms28` | `888 farms28` |
| 10 | Grasslands and meadows: the grass at three heights, leaning down the wind on the rises, flowers in patches, detail by water and the landmarks, outcrops and lone trees | `rd.Grass28`, `rd.Meadows28` | `888 grass28,meadow28` |
| 11 | The forests: trees by slope and hollow, the undergrowth near the trees, debris along the slope, clearings with grass | `rd.Forests28` | `888 forest28` |
| 12 | The savannahs: near-continuous grass varied in height and colour, the acacias 16 m apart on flat ground, shrubs and rocks by the trees and trails | `rd.Savannah28` | `888 savannah28` |
| 13 | The jungle dressed: canopy, understorey, ferns, vines, ground cover, rocks and logs, its swarms, low mist, light shafts | `rd.Jungle28` | `888 jungle28` |
| 14 | The grass's colour from the ground at its root | `rd.Blend28` | `888 blend28` |
| 15 | PCG at run time for the grass and flowers | `rd.WildPcg28` (0 by default: NOT FAST) | `888 pcg28`, the package's gate |

Every switch above is on by default except `rd.WildPcg28`.

## The package

The Shipping package with a full cook (`869` first) built with no cook errors: 37,234 MB in `builds\list28`. All 29 of
`package_mistward.ps1 -Test`'s runs passed with no crash report, peak memory 7.0 to 14.0 GB. The runs:
- the menu, the town, the castle, every city and dungeon, the open fortress, the caves and the cave tower;
- the horse ride, the village, the tower level and Closed Structures;
- the display modes, the hero menu's textures and the console;
- the 20-minute walk in the wilds: 3.73 km, memory in use 10,819 then 10,771 MB, no hit points taken.

The PCG gate (`pcg28`) runs only in a Development package; it ran in `builds\list28pcg` (PR 15).

## The frame rates

[performance.md's "List 28: the biomes dressed"](performance.md#list-28-the-biomes-dressed): 4K, DLSS Ultra
Performance, noon, the same places before the list (`builds\squarefps`, 2026-12-14) and after it. All ten biomes the plan
dressed and measured before hold their floor of 90 %. Nothing had to be cut to keep a floor.

| Biome | Before (fps) | After (fps) | After / before |
|---|---|---|---|
| pine forests | 42.3 | 46.0 | 109 % |
| meadows | 44.0 | 46.6 | 106 % |
| boreal pine forest | 41.3 | 43.5 | 105 % |
| farms | 40.4 | 41.3 | 102 % |
| grasslands | 41.6 | 41.9 | 101 % |
| plains | 41.6 | 41.3 | 99 % |
| temperate aspen | 45.0 | 44.3 | 98 % |
| temperate autumn forests | 40.0 | 39.2 | 98 % |
| savannahs | 42.5 | 40.6 | 96 % |
| taigas | 41.4 | 37.5 | 91 % |

The jungles, new with PR 4, have no "before": 42.1 fps after, against 46.0 in the pine forest of the same run.

The rise in the pine forests and meadows is one run each. The pictures below show why it is not only the dressing's
cost: the forest's trees stand elsewhere at that spot now, and the meadow's groves are sparser.

## Before and after

The game's own frames at each place: before the list on the left, after on the right. They are taken where each biome's
measure stood, the camera behind her.

| Biome | Before | After |
|---|---|---|
| grasslands | ![](images/list28/grasslands_before.jpg) | ![](images/list28/grasslands_after.jpg) |
| meadows | ![](images/list28/meadows_before.jpg) | ![](images/list28/meadows_after.jpg) |
| farms | ![](images/list28/farms_before.jpg) | ![](images/list28/farms_after.jpg) |
| savannahs | ![](images/list28/savannahs_before.jpg) | ![](images/list28/savannahs_after.jpg) |
| plains | ![](images/list28/plains_before.jpg) | ![](images/list28/plains_after.jpg) |
| pine forests | ![](images/list28/pine_forests_before.jpg) | ![](images/list28/pine_forests_after.jpg) |
| temperate autumn forests | ![](images/list28/temperate_autumn_forests_before.jpg) | ![](images/list28/temperate_autumn_forests_after.jpg) |
| boreal pine forest | ![](images/list28/boreal_pine_forest_before.jpg) | ![](images/list28/boreal_pine_forest_after.jpg) |
| temperate aspen | ![](images/list28/temperate_aspen_before.jpg) | ![](images/list28/temperate_aspen_after.jpg) |
| taigas | ![](images/list28/taigas_before.jpg) | ![](images/list28/taigas_after.jpg) |
| jungles (new) | | ![](images/list28/jungles_after.jpg) |

What the pictures show, looked at pair by pair (one view each, so a judgement of a spot, not of the biome):

- **Savannahs:** acacias near her and on the skyline, the grass in clumps of several heights and colours, shrubs.
- **Pine forests:** big trunks by the camera, undergrowth, shade on the ground. The trees moved by PR 11's rules, so this
  is another stand of the same forest.
- **Temperate autumn forests:** leaves lying on the ground by her.
- **Farms:** the field at this spot is sown broadcast now (PR 9), so no rows; the furrows of before are gone with them.
- **Plains:** blue wildflowers in patches.
- **Grasslands, meadows and plains read sparser near her than before:** short grass on the rises and fewer tall clumps
  (PR 10's three heights), and the meadow's groves very sparse. This is what the rules ask. Whether it is the look wanted
  is the user's call: `layers28.json` and `meadows28.json` hold the densities.
- **Jungles:** dense overhead with ferns and shade; the ground near her is mostly bare. A bright green object at the
  middle distance is still unidentified (it was in PR 13's pictures too).

## Not shown, not done, not fast

- **The jungle's mist: NOT SHOWN.** It lives on 8 spots by day and 10 at night. Its boxes on the screen changed by 1.83
  grey levels against 1.23 of noise between two pictures with nothing changed (`test_j28l.json`). The pictures show
  leaves and water, not mist ([TODO.md](../TODO.md)).
- **RVT for the grass's colour: NOT DONE.** PR 14 stores each plant's root colour per instance. The plan's comparison
  with a runtime virtual texture needs a virtual texture asset and volume and the ground material writing to it; not
  attempted.
- **PCG at run time: NOT FAST.** In the Development package the graphs doubled the worst frames (1035 against 531 ms in
  the grasslands, 1007 against 511 in the pine forest), so `rd.WildPcg28` stays 0. The packaged game also counted none
  of the graphs' plants, which the editor did. The cause is not found; the gate now logs what it needs ([TODO.md](../TODO.md)).
- **Not measured:** that each switch at 0 lays exactly what `main` laid before the list. The tests compare the switch at
  0 with itself.
- **The engine's warnings:** an origin out of range and a matrix it could not invert are still logged in the editor
  from a source the scan for broken transforms (`rd.Degen28`) did not find. One editor run crashed on Lumen's bounds
  assertion after `888 layers28` switched its rules off; the run after it did not.
