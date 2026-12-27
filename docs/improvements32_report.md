# The list of 2026-12-25: the dinosaur steppes, the wasteland and three kinds of village (report)

The list ([improvements32.txt](improvements32.txt)) asked for two new biomes, one of the prehistoric past and one after the end of the world,
each taking the place of some of the old ones, and for three new kinds of small town after Ashenreach, Vel Morrath and Kethrys Spire;
whatever the asset folders lacked to be made in Blender and on the image server. The plan ([improvements32_plan.md](improvements32_plan.md)) has
18 pieces, which went in as nine pull requests. What each piece built is in [wilderness.md](levels/wilderness.md). This page gathers what
was shown, what was not, and the package.

## The pieces

| Piece (pull request) | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1, 2 (#344) | The plan; the dinosaur steppes and the wasteland in the world, the villages' three kinds; `rd.GoToVillage` | `rd.Biomes32` | `888 world32,gotobiome,travel,save14` |
| 3 (#346) | Eighteen Mesozoic plants | | `888 plants32` |
| 6 (#345) | What a monster can do: runs, blows with a way of their own, big bodies, sides, herds | `rd.BodyBones32`, `rd.SideFights32`, `rd.FarPose32` | `888 bodies32` |
| 10 (#348) | The wasteland's mutants and zombies | | `888 wastefoes32` |
| 11 (#349) | Its raiders with rusted guns and blades, who take cover and reload | `rd.Guns32` | `888 survivors32` |
| 12 (#347) | Four junk vehicles that cross the desert, ram, shoot, burn and blow up | `rd.JunkCars32` | `888 junkcars32` |
| 13 to 16 (#350) | The forge, holy and arcane villages with their people and walkers | `rd.Village32`, `rd.Walkers32` | `888 village32,walkers32` |
| 4, 5, 7 (#351) | Thirteen prehistoric animals, their herds, hunters and flyers | `rd.Herds32`, `rd.HerdBodies32`, `rd.Flyers32` | `888 dinos32,herds32` |
| 8, 9 (#351) | The two lands' 23 kinds of place, tumbleweeds, heat haze | `rd.Waste32`, `rd.HeatHaze32` | `888 steppes32,waste32,look32,scenery13` |
| 17 (#351) | Their things, music, travellers and contract beasts | | `888 regions32` |
| 18 | The Shipping package and its measures | | below |

## Getting there

In the game's console: `rd.GoToBiome dinosaur steppes`, `rd.GoToBiome wasteland`, `rd.GoToVillage forge`, `rd.GoToVillage holy`,
`rd.GoToVillage arcane`.

## The package

The Shipping package with a full cook is `builds\list32\Windows\claude_ue5.exe`: 40,797 MB, no cook error (list 31's was 40,002 MB). The runs of `package_mistward.ps1 -Test` were made one
after another, 42 with the list's five new ones; no run left a crash report, and the most memory a run took was 16.2 GB.

| New run | What it did | Frames a second over 15 s (drawn off screen at 1280 x 720) |
|---|---|---|
| `steppes` | put her in the dinosaur steppes | 128.5 |
| `wasteland` | put her in the wasteland | 123.2 |
| `village_forge` | put her in a forge village | 99.1 |
| `village_holy` | put her in a holy village | 93.2 |
| `village_arcane` | put her in an arcane village | 73.1 |

- **`display20f`**: failed, three times of three this evening: the game drew at 2560 x 1440 and Windows left the monitor at 3840 x 2160. List 31's package, run between them, failed the same way, so it is the
  state of the machine and not this build. It is not traced to a cause ([TODO](../TODO.md)). The other 41 runs passed the first time.
- **`wild`**, the 20-minute walk: 3.96 km, the committed memory level (13.1 to 13.4 GB); list 31's step of 1.6 GB was not met again and stays unexplained.
- **Measured on the Shipping package only**: the plan's two Development packages, after its pieces 8 and 14, were not made, so there is no profile by pass of the new lands or villages.

## The frame rate

The Shipping packages before (`builds\list31`) and after ([improvements32.txt](improvements32.txt), `builds\list32`), 3840 x 2160 on the RTX 3060, two games each, turn about
(`perf_mistward.ps1 -Upscaler 5 -SquareDynRes 0`, the same places in the same world; `SourceArt/perf16/perf_L32_old_a`, `old_b`, `new_a`, `new_b`):

| Place | Before (two games) | After | Change | GPU ms, before | after |
|---|---|---|---|---|---|
| Ashenreach, square, 12:00 | 34.3 / 35.3 | 34.5 / 34.6 | -1 % | 27.0 / 25.9 | 26.8 / 27.4 |
| Graymourne, square, 12:00 | 39.5 / 37.1 | 39.5 / 39.5 | +3 % | 24.1 / 25.3 | 24.1 / 24.1 |
| Vel Morrath, square, 12:00 | 34.4 / 34.2 | 34.3 / 35.2 | +1 % | 27.6 / 27.7 | 27.7 / 26.9 |
| Kethrys Spire, square, 12:00 | 33.7 / 32.8 | 33.3 / 31.8 | -2 % | 27.7 / 28.6 | 28.1 / 29.5 |
| grasslands, biome, 12:00 | 45.2 / 45.1 | 44.2 / 45.9 | -0 % | 21.1 / 21.2 | 21.6 / 20.8 |
| marshes, biome, 12:00 | 41.8 / 42.1 | 41.4 / 42.8 | +0 % | 23.0 / 22.8 | 23.1 / 22.4 |
| volcanoes, biome, 12:00 | 55.0 / 54.1 | 54.6 / 55.1 | +1 % | 17.1 / 17.3 | 17.2 / 17.1 |
| boreal pine forest, biome, 12:00 | 44.7 / 43.8 | 44.2 / 44.5 | +0 % | 21.4 / 21.7 | 21.6 / 21.5 |
| burned plain, biome, 12:00 | 42.9 / 43.4 | 43.3 / 43.0 | +0 % | 22.3 / 22.0 | 22.1 / 22.2 |
| geothermal caldera, biome, 12:00 | 41.4 / 41.5 | 40.8 / 41.6 | -1 % | 23.1 / 23.1 | 23.5 / 23.1 |
| dinosaur steppes, biome, 12:00 | - | 43.4 / 44.1 | new | - | 22.1 / 21.8 |
| dinosaur steppes, run, 12:00 | - | 43.1 / 43.1 | new | - | 22.2 / 22.2 |
| wasteland, biome, 12:00 | - | 42.4 / 45.4 | new | - | 21.9 / 21.1 |
| wasteland, run, 12:00 | - | 44.0 / 44.7 | new | - | 21.6 / 21.4 |

No old place moved by more than 3 % by its two games' mean, and one build's two readings differ by up to 7 % (the wasteland: 42.4 and 45.4), so no change is claimed. Every old place still lies in the biome it lay in before.
The dinosaur steppes and the wasteland run at 42 to 45 frames a second, as the grasslands and marshes do; there is no Development package's profile of them.

Each new kind of village against the same village in plain buildings (`rd.Village32` 1 and 0), in one fixed world, at the same 4K settings; each game counted 15 seconds
(`SourceArt/perf16/villages32_3840x2160.txt`):

| Village | Its own buildings, frames a second (games) | Plain buildings, the same place | Share |
|---|---|---|---|
| forge | 41.2 / 41.2 | 40.3 / 40.9 | 1.01 |
| holy | 40.2 / 38.8 / 40.7 / 40.4 | 43.2 / 42.8 / 39.9 / 42.4 | 0.95 |
| arcane | 38.0 / 38.6 / 39.3 / 38.0 | 41.7 / 40.8 / 41.3 / 41.3 | 0.93 |

All three are over the plan's limit of 0.9 by their means. The arcane village costs about 7 % and the holy one about 5 %; the holy one's plain buildings read 39.9 to 43.2, so its share is the less certain.
"no village" in the record's lines with the switch at 0 means that none of the new buildings were laid: the place is chosen from the world, whatever the switch.

More in [performance.md](performance.md).

## Not shown, or left

- **Contract beasts of the two lands** are on no board in the tested world: no city's contracts reach a lair there.
- **The dinosaurs' poses.** The dead Tyrannosaurus and Spinosaurus lie 25 to 27 cm over the ground at places, the Ankylosaurus's tail 17 to 27 cm;
  about 6 % of the Triceratops's limbs pass through its body as it dies. The Brachiosaurus's grazing is close to its standing still, and the
  pteranodon's folded wing is a broad sheet.
- **Four models are over the plan's 15,000 triangles** (a bus 18,300, a heap of cars 15,800, a van 15,200, a ruined house 15,050), and none
  of the places' models was given levels of detail of its own.
- **Pieces of the wasteland** with open edges or faces on one plane: the cars, the fort's wall, tower and gate, the plane's wing, the bunker's
  door. The fort's gate stands open and cannot be shut.
- **The mutants' clips** were judged by still pictures; up close their skin shows its facets.
- **Not done from the plan:** the forge village's pipe bridge, a use for the temple's pews and dais, a cart for the bone hunter; the convoy met
  on the road is one survivor. The packs of the library's `PostApocalypse` folder were not used.
- **Two of the wasteland's pieces collide off their drawn faces**: the tar pit by 9 cm, the fallen pole by 19 cm.
- **The wasteland's small rocks** are bluer than its sand.
- **Nobody here has heard its sounds or music**: they were chosen by name and measurement.
