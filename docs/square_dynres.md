# Dynamic resolution near the town squares, measured

Written by `pipeline/blender_numpy/square_dynres_doc.py` from the square map's A/B lines (`RD/RDSquareFps.cpp`, `-RDSquareMapAB`); the plan is [square_dynres_plan.md](square_dynres_plan.md).

"off" in these tables is the parked rule (`rd.SquareDynResAway 1`: dynamic resolution left Enabled with its least and most the static share, which draws as off does); the rule is not switched off between readings, since the switch slowed the GPU for up to 30 s (the plan's PR 2).

Each point stands for a cell of 12 m by 12 m (144 sq m). A point's frame rate is its worst way of four. "off" is the rule off (the static share TSR draws), "on" the rule on (`rd.SquareDynRes 1`: the engine's controller between `rd.SquareDynResMin` and the static share, aiming under `rd.SquareDynResBudget`), "s<n>" the rule held everywhere with its least and most pinned to n % (`rd.SquareDynRes 2`, `rd.SquareDynResFix <n>`; a share over the static one is drawn at the static one). Each way is read on, parked and then at each fixed share, in that order at every way. The drawn share is read on the render thread (the main view's scene colour before depth of field against its output). "rule held" is the share of ways where the mode held through its reading; an "on" way where it did not is the rule at that place (past its band) and is kept; a fixed share that never took is left out.

## Runs

| file | resolution | GPU | when | quality | screen % | groups |
|---|---|---|---|---|---|---|
| squarefps_dynres_full1.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-14 00:58 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own ab on,away settle 3.0 offwait 12.0 shots |
| squarefps_dynres_full2.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-14 02:37 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own ab on,away settle 3.0 offwait 12.0 shots |
| squarefps_dynres_shots_bs2.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-14 00:38 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own ab on,away,s50,s42,s35 settle 3.0 offwait 12.0 shots |
| squarefps_dynres_shots_a.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-14 04:14 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own ab on,away,s50,s42,s35 settle 3.0 offwait 12.0 shots |
| squarefps_dynres_shots_b.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-14 04:27 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own ab on,away,s50,s42,s35 settle 3.0 offwait 12.0 shots |

## In short

- **Ashenreach**: points at 30 fps or more 0 % -> 56 %, the median 25.6 -> 30.7 fps, the area under 30 4896 -> 2160 sq m.
- **Brokenspire**: points at 30 fps or more 8 % -> 69 %, the median 25.8 -> 30.6 fps, the area under 30 4752 -> 1584 sq m.
- **Graymourne**: points at 30 fps or more 0 % -> 23 %, the median 24.2 -> 29.0 fps, the area under 30 5040 -> 3888 sq m.
- **Heaven**: points at 30 fps or more 12 % -> 100 %, the median 27.7 -> 31.6 fps, the area under 30 4320 -> 0 sq m.
- **Kethrys Spire**: points at 30 fps or more 6 % -> 18 %, the median 24.8 -> 28.5 fps, the area under 30 4608 -> 4032 sq m.
- **Vel Morrath**: points at 30 fps or more 3 % -> 74 %, the median 25.9 -> 30.6 fps, the area under 30 4896 -> 1296 sq m.
- **All six together**: the area under 30 28512 -> 12960 sq m (55 % less).
- **How much softer**: the pictures' still crops at 0.85 of the parked rule's sharpness on average (0.66 to 1.14, 45 crops); the same share drawn twice (s50) reads 1.03 (0.97 to 1.23), the pictures' own noise. In the strips below the roofs' shingles, the cobbles and the needles on the ground lose their finest edges. Where the rule sits at its 35 % it can read softer than the fixed 35 % (Kethrys Spire's slow point, way 90: the needles blurred): the controller's share moves from frame to frame under TSR, which these pictures do not measure apart.

## By city

Points at 30 fps or more, the area under 30, and the frame rates (a point's worst way).

| city | hour | mode | points | at 30+ | area under 30 (sq m) | mean fps | median | slowest | drawn mean | drawn least | GPU ms | rule held |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Ashenreach | 12 | off | 34 | 0 % | 4896 | 25.7 | 25.6 | 23.0 | 50 % | 50 % | 33.2 | 100 % |
| Ashenreach | 12 | on | 34 | 56 % | 2160 | 30.3 | 30.7 | 27.6 | 42 % | 35 % | 29.9 | 94 % |
| Brokenspire | 12 | off | 36 | 8 % | 4752 | 26.1 | 25.8 | 23.5 | 50 % | 50 % | 32.9 | 100 % |
| Brokenspire | 12 | on | 36 | 69 % | 1584 | 30.5 | 30.6 | 28.8 | 42 % | 35 % | 29.8 | 94 % |
| Graymourne | 12 | off | 35 | 0 % | 5040 | 24.5 | 24.2 | 22.2 | 50 % | 50 % | 35.2 | 100 % |
| Graymourne | 12 | on | 35 | 23 % | 3888 | 28.9 | 29.0 | 26.4 | 40 % | 35 % | 30.6 | 94 % |
| Heaven | 12 | off | 34 | 12 % | 4320 | 28.0 | 27.7 | 25.8 | 50 % | 50 % | 30.5 | 100 % |
| Heaven | 12 | on | 34 | 100 % | 0 | 31.5 | 31.6 | 30.1 | 45 % | 35 % | 28.8 | 97 % |
| Kethrys Spire | 12 | off | 34 | 6 % | 4608 | 25.3 | 24.8 | 20.3 | 50 % | 50 % | 33.8 | 100 % |
| Kethrys Spire | 12 | on | 34 | 18 % | 4032 | 28.7 | 28.5 | 23.6 | 41 % | 35 % | 30.3 | 91 % |
| Vel Morrath | 12 | off | 35 | 3 % | 4896 | 26.4 | 25.9 | 24.5 | 50 % | 50 % | 32.6 | 100 % |
| Vel Morrath | 12 | on | 35 | 74 % | 1296 | 30.6 | 30.6 | 28.1 | 42 % | 35 % | 29.7 | 94 % |

## The gain, way by way

Each way's "on" against its own parked reading (one reading: no spread of its own).

| city | hour | ways | rule held | mean gain fps | median | spread (sd) | ways faster | mean ratio | ways off under 30 | of them 30+ on | mean off spread | GPU ms off | GPU ms on |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Ashenreach | 12 | 136 | 128 | 2.6 | 2.4 | 2.1 | 123 | 1.10 | 83 | 66 | 0.0 | 33.2 | 29.9 |
| Brokenspire | 12 | 144 | 136 | 2.5 | 2.4 | 2.0 | 129 | 1.09 | 89 | 78 | 0.0 | 32.9 | 29.8 |
| Graymourne | 12 | 139 | 131 | 3.5 | 4.2 | 1.9 | 128 | 1.13 | 112 | 78 | 0.0 | 35.2 | 30.6 |
| Heaven | 12 | 136 | 132 | 1.5 | 0.9 | 2.1 | 104 | 1.05 | 49 | 49 | 0.0 | 30.5 | 28.8 |
| Kethrys Spire | 12 | 136 | 124 | 2.6 | 2.9 | 2.1 | 124 | 1.10 | 97 | 63 | 0.0 | 33.8 | 30.3 |
| Vel Morrath | 12 | 140 | 132 | 2.3 | 2.4 | 2.2 | 119 | 1.09 | 82 | 72 | 0.0 | 32.6 | 29.7 |

## The fixed shares at a slow point

One of each city's slowest points read again in a game of its own, in every mode: the frame rate of its worst way and the mean of its four, the share drawn and the GPU's time. These readings are not in the tables above.

| city | hour | point (m) | mode | worst way fps | mean of ways | drawn mean | GPU ms |
|---|---|---|---|---|---|---|---|
| Ashenreach | 12 | 34992, -46 | off | 24.8 | 27.7 | 50 % | 34.8 |
| Ashenreach | 12 | 34992, -46 | on | 22.9 | 28.9 | 37 % | 32.6 |
| Ashenreach | 12 | 34992, -46 | s50 | 24.7 | 27.6 | 50 % | 35.0 |
| Ashenreach | 12 | 34992, -46 | s42 | 19.1 | 28.5 | 42 % | 35.2 |
| Ashenreach | 12 | 34992, -46 | s35 | 29.1 | 33.1 | 35 % | 29.0 |
| Brokenspire | 12 | 16, -94 | off | 25.3 | 26.8 | 50 % | 35.7 |
| Brokenspire | 12 | 16, -94 | on | 28.7 | 31.0 | 38 % | 30.4 |
| Brokenspire | 12 | 16, -94 | s50 | 25.5 | 26.7 | 50 % | 35.8 |
| Brokenspire | 12 | 16, -94 | s42 | 25.8 | 28.2 | 42 % | 33.9 |
| Brokenspire | 12 | 16, -94 | s35 | 28.6 | 32.6 | 35 % | 29.1 |
| Brokenspire | 12 | 20, -62 | off | 24.6 | 29.0 | 50 % | 33.0 |
| Brokenspire | 12 | 20, -62 | on | 30.4 | 31.4 | 44 % | 29.9 |
| Brokenspire | 12 | 20, -62 | s50 | 24.7 | 29.0 | 50 % | 32.9 |
| Brokenspire | 12 | 20, -62 | s42 | 27.3 | 32.4 | 42 % | 29.4 |
| Brokenspire | 12 | 20, -62 | s35 | 30.1 | 36.2 | 35 % | 26.1 |
| Graymourne | 12 | 99042, 2 | off | 23.1 | 27.2 | 50 % | 35.5 |
| Graymourne | 12 | 99042, 2 | on | 9.8 | 25.0 | 37 % | 49.1 |
| Graymourne | 12 | 99042, 2 | s50 | 22.8 | 27.1 | 50 % | 35.7 |
| Graymourne | 12 | 99042, 2 | s42 | 11.3 | 22.2 | 42 % | 52.7 |
| Graymourne | 12 | 99042, 2 | s35 | 26.6 | 31.7 | 35 % | 30.3 |
| Heaven | 12 | 57145, -55479 | off | 26.0 | 30.4 | 50 % | 31.6 |
| Heaven | 12 | 57145, -55479 | on | 31.0 | 32.1 | 45 % | 29.5 |
| Heaven | 12 | 57145, -55479 | s50 | 25.8 | 30.4 | 50 % | 31.6 |
| Heaven | 12 | 57145, -55479 | s42 | 26.3 | 31.2 | 42 % | 30.9 |
| Heaven | 12 | 57145, -55479 | s35 | 31.1 | 36.1 | 35 % | 26.0 |
| Kethrys Spire | 12 | 76304, -35080 | off | 21.2 | 25.4 | 50 % | 38.1 |
| Kethrys Spire | 12 | 76304, -35080 | on | 17.5 | 22.2 | 35 % | 44.3 |
| Kethrys Spire | 12 | 76304, -35080 | s50 | 20.9 | 25.5 | 50 % | 38.2 |
| Kethrys Spire | 12 | 76304, -35080 | s42 | 13.9 | 23.9 | 42 % | 44.4 |
| Kethrys Spire | 12 | 76304, -35080 | s35 | 26.6 | 32.5 | 35 % | 29.1 |
| Vel Morrath | 12 | 27520, 37556 | off | 18.3 | 25.3 | 50 % | 39.4 |
| Vel Morrath | 12 | 27520, 37556 | on | 20.4 | 28.3 | 39 % | 34.8 |
| Vel Morrath | 12 | 27520, 37556 | s50 | 18.3 | 25.2 | 50 % | 39.7 |
| Vel Morrath | 12 | 27520, 37556 | s42 | 25.4 | 29.5 | 42 % | 31.9 |
| Vel Morrath | 12 | 27520, 37556 | s35 | 27.6 | 33.5 | 35 % | 28.5 |

## Slow spells after a switch

Each reading's GPU time against its own way's parked reading, by the mode read just before it in the same game (a reading over 1.25 times the parked one at a share no larger is a slow spell, not the share's cost). The fixed shares change the rule's most share (the size the engine keeps its targets at): from 50 to 42 % and from a way's 35 % back to the next way's "on" at 50 %. In play the rule's most share is always the static one, on or parked.

| before | reading | readings | GPU over 1.25 x parked |
|---|---|---|---|
| parked | on | 829 | 0 |
| parked | s50 | 28 | 0 |
| s42 | s35 | 28 | 0 |
| s50 | s42 | 28 | 4 |
| s35 | on | 25 | 4 |
| - | on | 5 | 0 |
| on | on | 1 | 0 |

## Outside the band

After each city's points she is put on open ground 40 m beyond the band with `rd.SquareDynRes 1`.

| city | hour | x m | y m | engine | drawn | the rule holds | parked |
|---|---|---|---|---|---|---|---|
| Brokenspire | 12 | 88 | -88 | Enabled | 50 % | 0 | 1 |
| Ashenreach | 12 | 35092 | -64 | Enabled | 50 % | 0 | 1 |
| Graymourne | 12 | 99088 | -10 | Enabled | 50 % | 0 | 1 |
| Vel Morrath | 12 | 27568 | 37556 | Enabled | 50 % | 0 | 1 |
| Kethrys Spire | 12 | 76376 | -35056 | Enabled | 50 % | 0 | 1 |
| Heaven | 12 | 57223 | -55515 | Enabled | 50 % | 0 | 1 |
| Brokenspire | 12 | 88 | -88 | Enabled | 50 % | 0 | 1 |
| Ashenreach | 12 | 35092 | -64 | Enabled | 50 % | 0 | 1 |
| Heaven | 12 | 57223 | -55515 | Enabled | 50 % | 0 | 1 |
| Graymourne | 12 | 99088 | -10 | Enabled | 50 % | 0 | 1 |
| Vel Morrath | 12 | 27568 | 37556 | Enabled | 50 % | 0 | 1 |
| Kethrys Spire | 12 | 76376 | -35056 | Enabled | 50 % | 0 | 1 |

Left out, their parked picture plain (under 0.5: the camera against a wall or inside a piece): Heaven 12 180 (dynres_full2).

## How much softer

Pictures at the square's middle point, the HUD off, each mode after its settle; each strip is the same 360 px crop at 100 % (the busiest part of the picture's middle among the parts that stayed the same in every mode: the square's people walk between the pictures, so the whole picture's figure moves with them and the crop's is the one to read). Sharpness is the mean gradient magnitude of the luminance (lower is softer), of the whole picture and of the crop, and its ratio to "off". "crop moved" is how much the crop changed between the modes at 1/16 size (grey levels; under 4 is still).

| city | way | mode | drawn | sharpness, whole | to off | sharpness, crop | to off | crop moved |
|---|---|---|---|---|---|---|---|---|
| Ashenreach 12 (dynres_full1) | 0 | off | 50 % | 6.20 | 1.00 | 11.86 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_full1) | 0 | on | 44 % | 5.50 | 0.89 | 10.62 | 0.90 | 4.0 |
| Ashenreach 12 (dynres_full1) | 90 | off | 50 % | 8.19 | 1.00 | 11.11 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_full1) | 90 | on | 45 % | 7.03 | 0.86 | 9.16 | 0.82 | 3.9 |
| Ashenreach 12 (dynres_full1) | 180 | off | 50 % | 5.46 | 1.00 | 6.57 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_full1) | 180 | on | 35 % | 5.33 | 0.98 | 6.40 | 0.97 | 2.3 |
| Ashenreach 12 (dynres_full1) | 270 | off | 50 % | 7.28 | 1.00 | 15.52 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_full1) | 270 | on | 35 % | 6.34 | 0.87 | 14.06 | 0.91 | 1.4 |
| Brokenspire 12 (dynres_full1) | 0 | off | 50 % | 6.36 | 1.00 | 16.07 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_full1) | 0 | on | 41 % | 5.39 | 0.85 | 12.79 | 0.80 | 3.2 |
| Brokenspire 12 (dynres_full1) | 90 | off | 50 % | 7.98 | 1.00 | 22.76 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_full1) | 90 | on | 41 % | 7.10 | 0.89 | 20.94 | 0.92 | 1.7 |
| Brokenspire 12 (dynres_full1) | 180 | off | 50 % | 6.69 | 1.00 | 21.45 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_full1) | 180 | on | 35 % | 5.20 | 0.78 | 14.32 | 0.67 | 2.3 |
| Brokenspire 12 (dynres_full1) | 270 | off | 50 % | 6.17 | 1.00 | 12.41 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_full1) | 270 | on | 35 % | 6.47 | 1.05 | 10.43 | 0.84 | 1.3 |
| Graymourne 12 (dynres_full1) | 0 | off | 50 % | 5.41 | 1.00 | 10.51 | 1.00 | 0.0 |
| Graymourne 12 (dynres_full1) | 0 | on | 39 % | 3.89 | 0.72 | 6.97 | 0.66 | 1.2 |
| Graymourne 12 (dynres_full1) | 90 | off | 50 % | 5.04 | 1.00 | 2.70 | 1.00 | 0.0 |
| Graymourne 12 (dynres_full1) | 90 | on | 35 % | 4.70 | 0.93 | 2.96 | 1.10 | 1.4 |
| Graymourne 12 (dynres_full1) | 180 | off | 50 % | 5.03 | 1.00 | 6.59 | 1.00 | 0.0 |
| Graymourne 12 (dynres_full1) | 180 | on | 35 % | 3.08 | 0.61 | 6.09 | 0.92 | 2.3 |
| Graymourne 12 (dynres_full1) | 270 | off | 50 % | 4.99 | 1.00 | 3.72 | 1.00 | 0.0 |
| Graymourne 12 (dynres_full1) | 270 | on | 35 % | 5.44 | 1.09 | 4.24 | 1.14 | 3.9 |
| Heaven 12 (dynres_full2) | 0 | off | 50 % | 3.63 | 1.00 | 13.43 | 1.00 | 0.0 |
| Heaven 12 (dynres_full2) | 0 | on | 47 % | 3.85 | 1.06 | 13.53 | 1.01 | 2.2 |
| Heaven 12 (dynres_full2) | 90 | off | 50 % | 3.44 | 1.00 | 11.05 | 1.00 | 0.0 |
| Heaven 12 (dynres_full2) | 90 | on | 43 % | 2.74 | 0.80 | 8.46 | 0.77 | 51.7 |
| Heaven 12 (dynres_full2) | 270 | off | 50 % | 2.69 | 1.00 | 10.16 | 1.00 | 0.0 |
| Heaven 12 (dynres_full2) | 270 | on | 36 % | 2.95 | 1.10 | 9.55 | 0.94 | 31.5 |
| Kethrys Spire 12 (dynres_full2) | 0 | off | 50 % | 5.76 | 1.00 | 12.17 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_full2) | 0 | on | 41 % | 5.44 | 0.94 | 11.18 | 0.92 | 3.1 |
| Kethrys Spire 12 (dynres_full2) | 90 | off | 50 % | 6.60 | 1.00 | 12.71 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_full2) | 90 | on | 36 % | 5.93 | 0.90 | 10.37 | 0.82 | 2.3 |
| Kethrys Spire 12 (dynres_full2) | 180 | off | 50 % | 7.60 | 1.00 | 18.24 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_full2) | 180 | on | 36 % | 6.62 | 0.87 | 16.17 | 0.89 | 0.9 |
| Kethrys Spire 12 (dynres_full2) | 270 | off | 50 % | 7.86 | 1.00 | 12.75 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_full2) | 270 | on | 35 % | 5.75 | 0.73 | 9.74 | 0.76 | 3.7 |
| Vel Morrath 12 (dynres_full2) | 0 | off | 50 % | 7.86 | 1.00 | 16.73 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_full2) | 0 | on | 41 % | 6.65 | 0.85 | 15.53 | 0.93 | 3.8 |
| Vel Morrath 12 (dynres_full2) | 90 | off | 50 % | 7.22 | 1.00 | 14.58 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_full2) | 90 | on | 38 % | 6.74 | 0.93 | 12.34 | 0.85 | 1.5 |
| Vel Morrath 12 (dynres_full2) | 180 | off | 50 % | 7.91 | 1.00 | 13.70 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_full2) | 180 | on | 35 % | 6.60 | 0.83 | 12.12 | 0.88 | 0.7 |
| Vel Morrath 12 (dynres_full2) | 270 | off | 50 % | 7.70 | 1.00 | 14.01 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_full2) | 270 | on | 35 % | 6.69 | 0.87 | 10.64 | 0.76 | 2.6 |
| Ashenreach 12 (dynres_shots_a) | 0 | off | 50 % | 8.61 | 1.00 | 21.18 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_shots_a) | 0 | on | 35 % | 6.85 | 0.80 | 16.04 | 0.76 | 0.9 |
| Ashenreach 12 (dynres_shots_a) | 0 | s50 | 50 % | 8.76 | 1.02 | 21.74 | 1.03 | 0.4 |
| Ashenreach 12 (dynres_shots_a) | 0 | s42 | 42 % | 8.34 | 0.97 | 21.12 | 1.00 | 0.7 |
| Ashenreach 12 (dynres_shots_a) | 0 | s35 | 35 % | 7.87 | 0.91 | 20.53 | 0.97 | 1.1 |
| Ashenreach 12 (dynres_shots_a) | 90 | off | 50 % | 9.13 | 1.00 | 14.44 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_shots_a) | 90 | on | 35 % | 7.75 | 0.85 | 11.60 | 0.80 | 2.1 |
| Ashenreach 12 (dynres_shots_a) | 90 | s50 | 50 % | 9.79 | 1.07 | 15.18 | 1.05 | 2.5 |
| Ashenreach 12 (dynres_shots_a) | 90 | s42 | 42 % | 9.38 | 1.03 | 13.95 | 0.97 | 3.1 |
| Ashenreach 12 (dynres_shots_a) | 90 | s35 | 35 % | 9.01 | 0.99 | 12.78 | 0.89 | 3.8 |
| Ashenreach 12 (dynres_shots_a) | 180 | off | 50 % | 9.23 | 1.00 | 25.20 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_shots_a) | 180 | on | 35 % | 7.58 | 0.82 | 19.72 | 0.78 | 1.0 |
| Ashenreach 12 (dynres_shots_a) | 180 | s50 | 50 % | 9.37 | 1.02 | 25.54 | 1.01 | 1.1 |
| Ashenreach 12 (dynres_shots_a) | 180 | s42 | 42 % | 8.99 | 0.97 | 24.97 | 0.99 | 1.6 |
| Ashenreach 12 (dynres_shots_a) | 180 | s35 | 35 % | 8.62 | 0.93 | 24.35 | 0.97 | 1.9 |
| Ashenreach 12 (dynres_shots_a) | 270 | off | 50 % | 8.30 | 1.00 | 20.03 | 1.00 | 0.0 |
| Ashenreach 12 (dynres_shots_a) | 270 | on | 35 % | 6.79 | 0.82 | 15.42 | 0.77 | 1.2 |
| Ashenreach 12 (dynres_shots_a) | 270 | s50 | 50 % | 8.31 | 1.00 | 19.52 | 0.97 | 1.1 |
| Ashenreach 12 (dynres_shots_a) | 270 | s42 | 42 % | 7.91 | 0.95 | 19.58 | 0.98 | 1.3 |
| Ashenreach 12 (dynres_shots_a) | 270 | s35 | 35 % | 7.63 | 0.92 | 19.29 | 0.96 | 1.1 |
| Heaven 12 (dynres_shots_a) | 0 | off | 50 % | 3.20 | 1.00 | 18.67 | 1.00 | 0.0 |
| Heaven 12 (dynres_shots_a) | 0 | on | 50 % | 3.12 | 0.97 | 17.45 | 0.93 | 2.0 |
| Heaven 12 (dynres_shots_a) | 0 | s50 | 50 % | 3.27 | 1.02 | 18.71 | 1.00 | 0.8 |
| Heaven 12 (dynres_shots_a) | 0 | s42 | 42 % | 3.17 | 0.99 | 18.31 | 0.98 | 1.8 |
| Heaven 12 (dynres_shots_a) | 0 | s35 | 35 % | 3.19 | 1.00 | 18.27 | 0.98 | 2.7 |
| Heaven 12 (dynres_shots_a) | 90 | off | 50 % | 1.94 | 1.00 | 9.70 | 1.00 | 0.0 |
| Heaven 12 (dynres_shots_a) | 90 | on | 36 % | 1.86 | 0.96 | 7.61 | 0.78 | 1.0 |
| Heaven 12 (dynres_shots_a) | 90 | s50 | 50 % | 1.97 | 1.01 | 9.92 | 1.02 | 0.3 |
| Heaven 12 (dynres_shots_a) | 90 | s42 | 42 % | 1.98 | 1.02 | 9.01 | 0.93 | 0.9 |
| Heaven 12 (dynres_shots_a) | 90 | s35 | 35 % | 2.03 | 1.04 | 8.61 | 0.89 | 1.3 |
| Heaven 12 (dynres_shots_a) | 180 | off | 50 % | 2.43 | 1.00 | 6.47 | 1.00 | 0.0 |
| Heaven 12 (dynres_shots_a) | 180 | on | 48 % | 2.26 | 0.93 | 6.19 | 0.96 | 2.6 |
| Heaven 12 (dynres_shots_a) | 180 | s50 | 50 % | 2.36 | 0.97 | 6.60 | 1.02 | 2.9 |
| Heaven 12 (dynres_shots_a) | 180 | s42 | 42 % | 2.46 | 1.01 | 5.98 | 0.92 | 3.3 |
| Heaven 12 (dynres_shots_a) | 180 | s35 | 35 % | 2.47 | 1.02 | 5.89 | 0.91 | 3.4 |
| Heaven 12 (dynres_shots_a) | 270 | off | 50 % | 2.68 | 1.00 | 6.98 | 1.00 | 0.0 |
| Heaven 12 (dynres_shots_a) | 270 | on | 35 % | 2.51 | 0.94 | 6.27 | 0.90 | 2.1 |
| Heaven 12 (dynres_shots_a) | 270 | s50 | 50 % | 2.65 | 0.99 | 7.20 | 1.03 | 0.9 |
| Heaven 12 (dynres_shots_a) | 270 | s42 | 42 % | 2.70 | 1.01 | 7.21 | 1.03 | 2.1 |
| Heaven 12 (dynres_shots_a) | 270 | s35 | 35 % | 2.71 | 1.01 | 6.62 | 0.95 | 2.3 |
| Graymourne 12 (dynres_shots_b) | 0 | off | 50 % | 6.66 | 1.00 | 11.19 | 1.00 | 0.0 |
| Graymourne 12 (dynres_shots_b) | 0 | on | 43 % | 4.96 | 0.74 | 8.52 | 0.76 | 3.3 |
| Graymourne 12 (dynres_shots_b) | 0 | s50 | 50 % | 6.76 | 1.01 | 10.92 | 0.98 | 3.9 |
| Graymourne 12 (dynres_shots_b) | 0 | s42 | 42 % | 6.24 | 0.94 | 10.19 | 0.91 | 3.1 |
| Graymourne 12 (dynres_shots_b) | 0 | s35 | 35 % | 6.11 | 0.92 | 9.83 | 0.88 | 2.4 |
| Graymourne 12 (dynres_shots_b) | 90 | off | 50 % | 6.70 | 1.00 | 16.15 | 1.00 | 0.0 |
| Graymourne 12 (dynres_shots_b) | 90 | on | 35 % | 5.58 | 0.83 | 12.42 | 0.77 | 2.4 |
| Graymourne 12 (dynres_shots_b) | 90 | s50 | 50 % | 6.91 | 1.03 | 16.68 | 1.03 | 0.5 |
| Graymourne 12 (dynres_shots_b) | 90 | s42 | 42 % | 6.57 | 0.98 | 15.12 | 0.94 | 0.8 |
| Graymourne 12 (dynres_shots_b) | 90 | s35 | 35 % | 6.22 | 0.93 | 13.41 | 0.83 | 2.0 |
| Graymourne 12 (dynres_shots_b) | 180 | off | 50 % | 6.47 | 1.00 | 14.75 | 1.00 | 0.0 |
| Graymourne 12 (dynres_shots_b) | 180 | on | 35 % | 5.40 | 0.83 | 11.65 | 0.79 | 1.1 |
| Graymourne 12 (dynres_shots_b) | 180 | s50 | 50 % | 6.57 | 1.02 | 15.09 | 1.02 | 0.4 |
| Graymourne 12 (dynres_shots_b) | 180 | s42 | 42 % | 6.31 | 0.97 | 14.17 | 0.96 | 0.8 |
| Graymourne 12 (dynres_shots_b) | 180 | s35 | 35 % | 6.02 | 0.93 | 13.19 | 0.89 | 1.4 |
| Graymourne 12 (dynres_shots_b) | 270 | off | 50 % | 5.78 | 1.00 | 12.49 | 1.00 | 0.0 |
| Graymourne 12 (dynres_shots_b) | 270 | on | 35 % | 5.20 | 0.90 | 9.68 | 0.78 | 1.8 |
| Graymourne 12 (dynres_shots_b) | 270 | s50 | 50 % | 5.74 | 0.99 | 12.39 | 0.99 | 0.9 |
| Graymourne 12 (dynres_shots_b) | 270 | s42 | 42 % | 5.70 | 0.99 | 11.95 | 0.96 | 0.7 |
| Graymourne 12 (dynres_shots_b) | 270 | s35 | 35 % | 5.45 | 0.94 | 11.46 | 0.92 | 1.1 |
| Kethrys Spire 12 (dynres_shots_b) | 0 | off | 50 % | 11.59 | 1.00 | 29.69 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_shots_b) | 0 | on | 50 % | 9.71 | 0.84 | 24.43 | 0.82 | 0.6 |
| Kethrys Spire 12 (dynres_shots_b) | 0 | s50 | 50 % | 10.88 | 0.94 | 30.02 | 1.01 | 0.1 |
| Kethrys Spire 12 (dynres_shots_b) | 0 | s42 | 42 % | 9.65 | 0.83 | 22.78 | 0.77 | 2.7 |
| Kethrys Spire 12 (dynres_shots_b) | 0 | s35 | 35 % | 9.37 | 0.81 | 25.85 | 0.87 | 1.0 |
| Kethrys Spire 12 (dynres_shots_b) | 90 | off | 50 % | 8.38 | 1.00 | 21.46 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_shots_b) | 90 | on | 35 % | 6.55 | 0.78 | 14.73 | 0.69 | 1.9 |
| Kethrys Spire 12 (dynres_shots_b) | 90 | s50 | 50 % | 8.61 | 1.03 | 21.98 | 1.02 | 0.8 |
| Kethrys Spire 12 (dynres_shots_b) | 90 | s42 | 42 % | 8.78 | 1.05 | 23.92 | 1.11 | 1.4 |
| Kethrys Spire 12 (dynres_shots_b) | 90 | s35 | 35 % | 8.08 | 0.96 | 22.17 | 1.03 | 2.3 |
| Kethrys Spire 12 (dynres_shots_b) | 180 | off | 50 % | 10.57 | 1.00 | 27.23 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_shots_b) | 180 | on | 45 % | 8.72 | 0.83 | 23.07 | 0.85 | 2.3 |
| Kethrys Spire 12 (dynres_shots_b) | 180 | s50 | 50 % | 10.99 | 1.04 | 27.91 | 1.03 | 1.9 |
| Kethrys Spire 12 (dynres_shots_b) | 180 | s42 | 42 % | 9.52 | 0.90 | 22.47 | 0.83 | 2.5 |
| Kethrys Spire 12 (dynres_shots_b) | 180 | s35 | 35 % | 9.96 | 0.94 | 25.33 | 0.93 | 3.2 |
| Kethrys Spire 12 (dynres_shots_b) | 270 | off | 50 % | 9.63 | 1.00 | 21.69 | 1.00 | 0.0 |
| Kethrys Spire 12 (dynres_shots_b) | 270 | on | 35 % | 8.28 | 0.86 | 16.53 | 0.76 | 0.8 |
| Kethrys Spire 12 (dynres_shots_b) | 270 | s50 | 50 % | 10.12 | 1.05 | 22.38 | 1.03 | 0.6 |
| Kethrys Spire 12 (dynres_shots_b) | 270 | s42 | 42 % | 9.77 | 1.01 | 21.85 | 1.01 | 0.4 |
| Kethrys Spire 12 (dynres_shots_b) | 270 | s35 | 35 % | 9.51 | 0.99 | 21.23 | 0.98 | 0.4 |
| Vel Morrath 12 (dynres_shots_b) | 0 | off | 50 % | 12.47 | 1.00 | 21.93 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_shots_b) | 0 | on | 46 % | 9.77 | 0.78 | 14.92 | 0.68 | 3.0 |
| Vel Morrath 12 (dynres_shots_b) | 0 | s50 | 50 % | 12.57 | 1.01 | 22.21 | 1.01 | 0.8 |
| Vel Morrath 12 (dynres_shots_b) | 0 | s42 | 42 % | 12.69 | 1.02 | 22.05 | 1.01 | 0.8 |
| Vel Morrath 12 (dynres_shots_b) | 0 | s35 | 35 % | 12.32 | 0.99 | 21.59 | 0.98 | 0.7 |
| Vel Morrath 12 (dynres_shots_b) | 90 | off | 50 % | 10.21 | 1.00 | 21.57 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_shots_b) | 90 | on | 38 % | 8.65 | 0.85 | 17.57 | 0.81 | 1.1 |
| Vel Morrath 12 (dynres_shots_b) | 90 | s50 | 50 % | 10.61 | 1.04 | 22.32 | 1.03 | 0.6 |
| Vel Morrath 12 (dynres_shots_b) | 90 | s42 | 42 % | 10.30 | 1.01 | 21.73 | 1.01 | 1.0 |
| Vel Morrath 12 (dynres_shots_b) | 90 | s35 | 35 % | 9.94 | 0.97 | 21.32 | 0.99 | 1.2 |
| Vel Morrath 12 (dynres_shots_b) | 180 | off | 50 % | 9.18 | 1.00 | 20.68 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_shots_b) | 180 | on | 35 % | 7.44 | 0.81 | 15.46 | 0.75 | 1.3 |
| Vel Morrath 12 (dynres_shots_b) | 180 | s50 | 50 % | 9.52 | 1.04 | 21.29 | 1.03 | 0.9 |
| Vel Morrath 12 (dynres_shots_b) | 180 | s42 | 42 % | 9.11 | 0.99 | 21.02 | 1.02 | 1.0 |
| Vel Morrath 12 (dynres_shots_b) | 180 | s35 | 35 % | 8.89 | 0.97 | 20.77 | 1.00 | 1.1 |
| Vel Morrath 12 (dynres_shots_b) | 270 | off | 50 % | 10.40 | 1.00 | 20.52 | 1.00 | 0.0 |
| Vel Morrath 12 (dynres_shots_b) | 270 | on | 35 % | 8.96 | 0.86 | 16.38 | 0.80 | 1.2 |
| Vel Morrath 12 (dynres_shots_b) | 270 | s50 | 50 % | 10.44 | 1.00 | 21.04 | 1.03 | 1.0 |
| Vel Morrath 12 (dynres_shots_b) | 270 | s42 | 42 % | 10.58 | 1.02 | 21.02 | 1.02 | 1.0 |
| Vel Morrath 12 (dynres_shots_b) | 270 | s35 | 35 % | 10.29 | 0.99 | 20.60 | 1.00 | 2.0 |
| Brokenspire 12 (dynres_shots_bs2) | 0 | off | 50 % | 4.30 | 1.00 | 9.71 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_shots_bs2) | 0 | on | 39 % | 5.02 | 1.17 | 9.22 | 0.95 | 4.0 |
| Brokenspire 12 (dynres_shots_bs2) | 0 | s50 | 50 % | 0.73 | 0.17 | 0.72 | 0.07 | 47.4 |
| Brokenspire 12 (dynres_shots_bs2) | 0 | s42 | 42 % | 5.19 | 1.21 | 9.58 | 0.99 | 2.9 |
| Brokenspire 12 (dynres_shots_bs2) | 0 | s35 | 35 % | 4.80 | 1.12 | 9.60 | 0.99 | 2.8 |
| Brokenspire 12 (dynres_shots_bs2) | 90 | off | 50 % | 5.23 | 1.00 | 14.10 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_shots_bs2) | 90 | on | 35 % | 5.52 | 1.06 | 12.81 | 0.91 | 3.7 |
| Brokenspire 12 (dynres_shots_bs2) | 90 | s50 | 50 % | 6.46 | 1.24 | 17.32 | 1.23 | 2.0 |
| Brokenspire 12 (dynres_shots_bs2) | 90 | s42 | 42 % | 5.28 | 1.01 | 14.00 | 0.99 | 2.4 |
| Brokenspire 12 (dynres_shots_bs2) | 90 | s35 | 35 % | 5.69 | 1.09 | 15.30 | 1.09 | 2.9 |
| Brokenspire 12 (dynres_shots_bs2) | 180 | off | 50 % | 5.20 | 1.00 | 8.50 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_shots_bs2) | 180 | on | 37 % | 5.37 | 1.03 | 7.28 | 0.86 | 2.5 |
| Brokenspire 12 (dynres_shots_bs2) | 180 | s50 | 50 % | 6.14 | 1.18 | 9.02 | 1.06 | 2.0 |
| Brokenspire 12 (dynres_shots_bs2) | 180 | s42 | 42 % | 2.93 | 0.56 | 4.01 | 0.47 | 20.4 |
| Brokenspire 12 (dynres_shots_bs2) | 180 | s35 | 35 % | 4.17 | 0.80 | 5.88 | 0.69 | 3.9 |
| Brokenspire 12 (dynres_shots_bs2) | 270 | off | 50 % | 5.14 | 1.00 | 11.39 | 1.00 | 0.0 |
| Brokenspire 12 (dynres_shots_bs2) | 270 | on | 42 % | 5.10 | 0.99 | 10.93 | 0.96 | 1.2 |
| Brokenspire 12 (dynres_shots_bs2) | 270 | s50 | 50 % | 5.57 | 1.08 | 11.40 | 1.00 | 0.6 |
| Brokenspire 12 (dynres_shots_bs2) | 270 | s42 | 42 % | 3.58 | 0.70 | 5.35 | 0.47 | 21.5 |
| Brokenspire 12 (dynres_shots_bs2) | 270 | s35 | 35 % | 4.13 | 0.80 | 8.20 | 0.72 | 2.7 |

Each mode's crops against "off", the crops that stayed still only. "s50" draws the same share as "off": its ratios' spread is the pictures' own noise, and a mode within it is not shown softer.

| mode | crops still | of | mean crop to off | least | most |
|---|---|---|---|---|---|
| on | 45 | 47 | 0.85 | 0.66 | 1.14 |
| s50 | 23 | 24 | 1.03 | 0.97 | 1.23 |
| s42 | 22 | 24 | 0.97 | 0.77 | 1.11 |
| s35 | 24 | 24 | 0.93 | 0.69 | 1.09 |

![ashenreach_12_0_dynres_full1.jpg](images/square_dynres/ashenreach_12_0_dynres_full1.jpg)

![ashenreach_12_0_dynres_shots_a.jpg](images/square_dynres/ashenreach_12_0_dynres_shots_a.jpg)

![ashenreach_12_180_dynres_full1.jpg](images/square_dynres/ashenreach_12_180_dynres_full1.jpg)

![ashenreach_12_180_dynres_shots_a.jpg](images/square_dynres/ashenreach_12_180_dynres_shots_a.jpg)

![ashenreach_12_270_dynres_full1.jpg](images/square_dynres/ashenreach_12_270_dynres_full1.jpg)

![ashenreach_12_270_dynres_shots_a.jpg](images/square_dynres/ashenreach_12_270_dynres_shots_a.jpg)

![ashenreach_12_90_dynres_full1.jpg](images/square_dynres/ashenreach_12_90_dynres_full1.jpg)

![ashenreach_12_90_dynres_shots_a.jpg](images/square_dynres/ashenreach_12_90_dynres_shots_a.jpg)

![brokenspire_12_0_dynres_full1.jpg](images/square_dynres/brokenspire_12_0_dynres_full1.jpg)

![brokenspire_12_0_dynres_shots_bs2.jpg](images/square_dynres/brokenspire_12_0_dynres_shots_bs2.jpg)

![brokenspire_12_180_dynres_full1.jpg](images/square_dynres/brokenspire_12_180_dynres_full1.jpg)

![brokenspire_12_180_dynres_shots_bs2.jpg](images/square_dynres/brokenspire_12_180_dynres_shots_bs2.jpg)

![brokenspire_12_270_dynres_full1.jpg](images/square_dynres/brokenspire_12_270_dynres_full1.jpg)

![brokenspire_12_270_dynres_shots_bs2.jpg](images/square_dynres/brokenspire_12_270_dynres_shots_bs2.jpg)

![brokenspire_12_90_dynres_full1.jpg](images/square_dynres/brokenspire_12_90_dynres_full1.jpg)

![brokenspire_12_90_dynres_shots_bs2.jpg](images/square_dynres/brokenspire_12_90_dynres_shots_bs2.jpg)

![graymourne_12_0_dynres_full1.jpg](images/square_dynres/graymourne_12_0_dynres_full1.jpg)

![graymourne_12_0_dynres_shots_b.jpg](images/square_dynres/graymourne_12_0_dynres_shots_b.jpg)

![graymourne_12_180_dynres_full1.jpg](images/square_dynres/graymourne_12_180_dynres_full1.jpg)

![graymourne_12_180_dynres_shots_b.jpg](images/square_dynres/graymourne_12_180_dynres_shots_b.jpg)

![graymourne_12_270_dynres_full1.jpg](images/square_dynres/graymourne_12_270_dynres_full1.jpg)

![graymourne_12_270_dynres_shots_b.jpg](images/square_dynres/graymourne_12_270_dynres_shots_b.jpg)

![graymourne_12_90_dynres_full1.jpg](images/square_dynres/graymourne_12_90_dynres_full1.jpg)

![graymourne_12_90_dynres_shots_b.jpg](images/square_dynres/graymourne_12_90_dynres_shots_b.jpg)

![heaven_12_0_dynres_full2.jpg](images/square_dynres/heaven_12_0_dynres_full2.jpg)

![heaven_12_0_dynres_shots_a.jpg](images/square_dynres/heaven_12_0_dynres_shots_a.jpg)

![heaven_12_180_dynres_shots_a.jpg](images/square_dynres/heaven_12_180_dynres_shots_a.jpg)

![heaven_12_270_dynres_full2.jpg](images/square_dynres/heaven_12_270_dynres_full2.jpg)

![heaven_12_270_dynres_shots_a.jpg](images/square_dynres/heaven_12_270_dynres_shots_a.jpg)

![heaven_12_90_dynres_full2.jpg](images/square_dynres/heaven_12_90_dynres_full2.jpg)

![heaven_12_90_dynres_shots_a.jpg](images/square_dynres/heaven_12_90_dynres_shots_a.jpg)

![kethrys_spire_12_0_dynres_full2.jpg](images/square_dynres/kethrys_spire_12_0_dynres_full2.jpg)

![kethrys_spire_12_0_dynres_shots_b.jpg](images/square_dynres/kethrys_spire_12_0_dynres_shots_b.jpg)

![kethrys_spire_12_180_dynres_full2.jpg](images/square_dynres/kethrys_spire_12_180_dynres_full2.jpg)

![kethrys_spire_12_180_dynres_shots_b.jpg](images/square_dynres/kethrys_spire_12_180_dynres_shots_b.jpg)

![kethrys_spire_12_270_dynres_full2.jpg](images/square_dynres/kethrys_spire_12_270_dynres_full2.jpg)

![kethrys_spire_12_270_dynres_shots_b.jpg](images/square_dynres/kethrys_spire_12_270_dynres_shots_b.jpg)

![kethrys_spire_12_90_dynres_full2.jpg](images/square_dynres/kethrys_spire_12_90_dynres_full2.jpg)

![kethrys_spire_12_90_dynres_shots_b.jpg](images/square_dynres/kethrys_spire_12_90_dynres_shots_b.jpg)

![vel_morrath_12_0_dynres_full2.jpg](images/square_dynres/vel_morrath_12_0_dynres_full2.jpg)

![vel_morrath_12_0_dynres_shots_b.jpg](images/square_dynres/vel_morrath_12_0_dynres_shots_b.jpg)

![vel_morrath_12_180_dynres_full2.jpg](images/square_dynres/vel_morrath_12_180_dynres_full2.jpg)

![vel_morrath_12_180_dynres_shots_b.jpg](images/square_dynres/vel_morrath_12_180_dynres_shots_b.jpg)

![vel_morrath_12_270_dynres_full2.jpg](images/square_dynres/vel_morrath_12_270_dynres_full2.jpg)

![vel_morrath_12_270_dynres_shots_b.jpg](images/square_dynres/vel_morrath_12_270_dynres_shots_b.jpg)

![vel_morrath_12_90_dynres_full2.jpg](images/square_dynres/vel_morrath_12_90_dynres_full2.jpg)

![vel_morrath_12_90_dynres_shots_b.jpg](images/square_dynres/vel_morrath_12_90_dynres_shots_b.jpg)

