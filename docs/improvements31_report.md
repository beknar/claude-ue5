# The list of 2026-12-24: the cities' looks, their night, the lava and the volcanoes' plants (report)

The list ([improvements31.txt](improvements31.txt)) asked for the floating things on Graymourne's docks, the invisible beggars and
a wall seen through to be mended; for the volcanoes' plants to stay on the ground and their trees not to sway in step; for lava
that looks like lava; for some light in the cities at midnight without the old sparkle; and for four cities brought to their
pictures: Vel Morrath's temples in white and gold, Ashenreach's forges and steam machines, Graymourne's port and what a port
sells, Kethrys Spire's spires and creatures. The plan ([improvements31_plan.md](improvements31_plan.md)) has 16 pieces, which went
in as ten pull requests. What each piece built is in its level's document, named in the table. This page gathers what was shown,
what was not, and the package.

## The pieces

| Piece (pull request) | What it did | Switch (0: as before) | Shown by |
|---|---|---|---|
| 1 (#333) | The plan, the pictures' tools | | |
| 2 (#334) | Nothing hangs over Graymourne's docks; a beggar gone for the night stays gone; 25 of the wilds' pieces that were seen through from outside solid from every side, and 47 of our own scenery's turned the right way out | `rd.PileFoot31`, `rd.NightGone31` | `884 float31,night31`, `888 shell31` |
| 3 (#335) | The volcanoes' low plants held to the ground; each dead tree sways by itself | `rd.Clump31`, `rd.DeadTrees31` | `888 plants31,trees31,plantlook31` |
| 4 (#336) | Lava with a glowing core under a moving crust, banks, rocks and smoke; `rd.GoToLava` | `rd.LavaLook31` | `888 lava31` |
| 5 (#337) | The cities' night about twice as bright in the open streets | `rd.NightLight31` | `884 nightlight31,daynight` |
| 6, 7 (#338) | [Vel Morrath](levels/vel_morrath.md): temples, chapels and the cathedral in white marble and gold | `rd.City31` (a sum of the cities) | `884 city31@vel,holy31,holy31b` |
| 8 to 10 (#339) | [Ashenreach](levels/ashenreach.md): three giant steam forges, factories, streets, eight steam automatons | `rd.City31`, `rd.CityHaze31`, `rd.Walkers31` | `884 forge31,rail31,clankers31` |
| 11 to 13 (#340) | [Graymourne](levels/graymourne.md): the port's look, its goods, the fog-cough, the ships' logs | `rd.City31`, `rd.PortFog31`, `rd.PortGoods31`, `rd.FogCough31` | `884 port31look,goods31,cough31`, `888 log31`, `868 breath31` |
| 14, 15 (#341) | [Kethrys Spire](levels/kethrys_spire.md): spires, buildings, sky, eight creatures of light | `rd.City31`, `rd.Walkers31` | `884 mage31,creatures31` |
| 16 | The Shipping package, its measures; no cobbles through the cities' paving at night and no gutter lying on it; no sparkle from the new looks; in Closed Structures no plank tilted past what its row overlaps | `rd.CityHazeNight31` (1), `rd.NightRays31`, `rd.DressLights31` (2) | below, `884 pave31,nightlight31,windows18` |

## The night and the sparkle

(n31u) at midnight and 2:00, off the lamps, the ground is lit 1.98 times as before (1.91 to 2.09 by city) and a person standing there 2.17 times (1.72 to 2.42); noon stays 1.8 times midnight's brightness or more; all of it inside the walls, none 250 m out; a dark room, a lit room and an open door as before in both Structures. The sparkle, by list 30's burst at 22:00, 0:00 and 3:00 with DLSS Ultra Performance (n31v, n31w; the share of pixels sparking, before and after): Vel Morrath 0.0023 to 0.0015, 0.0025 to 0.0013, 0.0003 to 0.0003; Ashenreach 0.0065 to 0.0051, 0.0047 to 0.0044, 0.0079 to 0.0057; Kethrys Spire 0.017 to 0.016, 0.018 to 0.010, 0.029 to 0.024; Heaven 0.0045 to 0.0057, 0.0067 to 0.0046, 0.0087 to 0.0069; Graymourne 0.0016 to 0.0019, 0.0014 to 0.0017, 0.0015 to 0.0019; Brokenspire 0.0004 to 0.0004, 0.0004 to 0.0005, 0.0003 to 0.0005. Where it rises it stays under half of the fault list 30 fixed (0.0060 to 0.0077 of the dark pixels) but for Heaven at 22:00, 1.28 times as many and none more among its dark pixels, within what two readings differ by. Three times the sky (n31r) showed dark walls better and brought Heaven's to 1.6 times, so it stays at two: walls that face away from the moon are still dark.

**The new looks sparkled too, and were found last.** Those readings compared the night's light on and off with the new looks there both
times. With the looks off and on (piece 16, `test_n31x.json`, `test_n31y.json`) Ashenreach's dark pixels sparked 0.004 to 0.009 against
0.0003 to 0.0016, and one view of Vel Morrath 0.004 to 0.009 against 0.0005: the fault the list asked not to bring back. Two causes were
named by switching one thing at a time from one place (`test_n32a.json`):

- **Ashenreach's brown haze**, lit at night behind a dark building, shone through the hairline joints of its walls: 0.0044 and 0.0057 of the
  dark pixels in two views, 0.0007 and 0.0022 without it. A seventh of the haze is left at midnight (`rd.CityHazeNight31`): 0.0008 to 0.0010 and
  0.0003 to 0.0005 (`test_n32b.json`).
- **Vel Morrath's lit windows**, met by one of Lumen's rays in many: 0.0081 to 0.0090, and 0.0005 with a ray's most capped, the picture as
  bright. The cap holds in a city's open streets at night only (`rd.NightRays31`): 0.0006 to 0.0010. In a second session the same place
  read no more without it, so its gain is shown in one session of two.

All six cities passed with both in place at 22:00, 0:00 and 3:00 (`test_n32c.json`). The dark pixels sparked 0.0005 to 0.0035 in Vel
Morrath, Brokenspire, Ashenreach and Graymourne. Heaven read 0.017 to 0.024 against 0.007 to 0.012 without the night's light, of far
fewer dark pixels: of all its pixels 0.0054 to 0.0061 against 0.0043 to 0.0081. Kethrys Spire's 0.018 to 0.020 is mist drifting over
a wall, there before the list and higher without the night's light (0.021 to 0.033).

## Both modes for buildings

`884 windows18 -Light` (`test_c31k.json`, `test_c31l.json`) walked the six cities in Closed Structures with their new fronts: 7,640
boarded windows, 259,000 lines traced through them from outside, every one met by a board but two in Kethrys Spire; two rows of a
wide, low opening could tilt apart at their ends. A row now tilts no more than its overlap allows, and all of Kethrys Spire's met a
board. Heaven's 1,521 windows are glass, as before.

## The package

The Shipping package with a full cook is `builds\list31\Windows\claude_ue5.exe`: 40,002 MB, no cook error. Of the 37 runs of `package_mistward.ps1 -Test`, with a lava
bank and the four cities at midnight new, 34 passed in the full run and the other three when run again; no run left a crash report.

- **`lavabank`**: she stood on a lava's bank in a geothermal caldera, a biome with lava that the run's check did not name. The check was put right, not the game.
- **`display20f`**: Windows left the monitor at 3840 x 2160 with the game drawing at 2560 x 1440; the second time the monitor changed. It has failed now and then in older packages too ([TODO](../TODO.md)).
- **`wild`**, the 20-minute walk: 11 minutes in, its committed memory rose by 1.6 GB in one step and its frames fell from 101 to 73 a second, and both stayed there, over the walk's limit of 1.5 GB. Walked
  again with the game's video memory read every 15 seconds it stayed level (13.0 to 13.2 GB committed, 7.1 to 7.4 GB of video memory, no step). What the step was is **not known**.

## The frame rate

| Place | Before (two games) | After | Change | GPU ms, before | after |
|---|---|---|---|---|---|
| Vel Morrath, square, 12:00 | 34.4 / 34.8 | 35.0 / 34.7 | +1 % | 27.6 / 27.2 | 27.1 / 27.2 |
| Vel Morrath, square, 0:00 | 37.3 / 39.5 | 37.7 / 40.7 | +2 % | 25.5 / 24.0 | 25.1 / 23.1 |
| Vel Morrath, street, 12:00 | 36.2 / 36.7 | 37.4 / 39.7 | +6 % | 25.9 / 25.7 | 25.1 / 23.6 |
| Ashenreach, square, 12:00 | 33.9 / 34.0 | 36.3 / 32.9 | +2 % | 27.1 / 27.5 | 25.5 / 26.3 |
| Ashenreach, square, 0:00 | 41.8 / 43.0 | 44.0 / 44.1 | +4 % | 22.6 / 21.9 | 21.2 / 21.3 |
| Ashenreach, street, 12:00 | 42.2 / 42.0 | 44.3 / 44.2 | +5 % | 22.6 / 22.7 | 21.5 / 21.6 |
| Graymourne, square, 12:00 | 36.2 / 36.3 | 40.0 / 38.6 | +8 % | 26.3 / 26.2 | 23.6 / 24.6 |
| Graymourne, square, 0:00 | 39.1 / 39.4 | 42.8 / 43.1 | +9 % | 23.8 / 23.8 | 21.9 / 22.0 |
| Graymourne, street, 12:00 | 41.4 / 41.9 | 44.7 / 45.1 | +8 % | 22.9 / 22.6 | 21.2 / 21.0 |
| Kethrys Spire, square, 12:00 | 32.4 / 30.4 | 33.0 / 31.0 | +2 % | 28.4 / 29.7 | 27.5 / 30.1 |
| Kethrys Spire, square, 0:00 | 39.4 / 42.3 | 41.9 / 41.3 | +2 % | 24.0 / 22.3 | 22.6 / 23.0 |
| Kethrys Spire, street, 12:00 | 39.3 / 41.2 | 40.5 / 43.1 | +4 % | 24.2 / 23.1 | 23.3 / 22.1 |

Both builds are Shipping packages at 3840 x 2160 with DLSS Ultra Performance on the RTX 3060, two games each. No place is slower by its mean, against a budget of 5 % a city. One build's two readings differ by up to 10 %, so the small gains are not claimed; Graymourne's is over both earlier readings at every place. Six wild places at noon, three of them with lava and the volcanoes' plants, are within 2 %. More in [performance.md](performance.md).

## Pictures from the package

The squares from the same places, before (`builds\perf31`) and after:

| | Before | After |
|---|---|---|
| Vel Morrath, noon | ![Vel Morrath at noon before](images/list31/vel_morrath_12_before.jpg) | ![Vel Morrath at noon after](images/list31/vel_morrath_12_after.jpg) |
| Vel Morrath, midnight | ![Vel Morrath at midnight before](images/list31/vel_morrath_00_before.jpg) | ![Vel Morrath at midnight after](images/list31/vel_morrath_00_after.jpg) |
| Ashenreach, noon | ![Ashenreach at noon before](images/list31/ashenreach_12_before.jpg) | ![Ashenreach at noon after](images/list31/ashenreach_12_after.jpg) |
| Ashenreach, midnight | ![Ashenreach at midnight before](images/list31/ashenreach_00_before.jpg) | ![Ashenreach at midnight after](images/list31/ashenreach_00_after.jpg) |
| Graymourne, noon | ![Graymourne at noon before](images/list31/graymourne_12_before.jpg) | ![Graymourne at noon after](images/list31/graymourne_12_after.jpg) |
| Graymourne, midnight | ![Graymourne at midnight before](images/list31/graymourne_00_before.jpg) | ![Graymourne at midnight after](images/list31/graymourne_00_after.jpg) |
| Kethrys Spire, noon | ![Kethrys Spire at noon before](images/list31/kethrys_spire_12_before.jpg) | ![Kethrys Spire at noon after](images/list31/kethrys_spire_12_after.jpg) |
| Kethrys Spire, midnight | ![Kethrys Spire at midnight before](images/list31/kethrys_spire_00_before.jpg) | ![Kethrys Spire at midnight after](images/list31/kethrys_spire_00_after.jpg) |

## Not shown, or left

- **The new looks' lamps drawn outside MegaLights** (`rd.DressLights31`) were not shown to lessen the sparkle; kept, behind their switch.
- **Walls that face away from the moon are still dark** at midnight. Three times the night's sky showed them better and brought
  Heaven's sparkle to 1.6 times at 22:00, so it stays at two.
- **One Walker's foot slid 12 cm in mid-walk** in one run (k31h); not explained, not met again.
- **Three bone sculptures of the wilds are still seen through** from outside (piece 2).
- **`888 nanite16` fails in the editor**: its comparison picture of the autumn forest with Nanite off is never written (2 frames a
  second right after the switch), and its first picture is of Brokenspire's square: the step's travel has not happened yet. Every
  plant's materials have the usages they need, which is what the step was run for.
- **Not watched in motion**: the automatons, the creatures, the lava and the forges were measured and judged in stills.
- **The sounds** (the cough, the forges' steam) are chosen by name and measure, not heard.