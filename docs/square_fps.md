# Town squares under 30 frames a second

Written by `pipeline/blender_numpy/square_fps_doc.py` from the lines of `RD/RDSquareFps.cpp` (`pipeline/square_fps.ps1`); the plan is `docs/square_fps_plan.md`.

Each point was measured four ways (north, east, south, west); its frame rate here is its **worst way** (the mean of the four beside it). A point stands for a cell 6 m a side (36 sq m). A density is NPCs a 100 sq m.

## Runs

| file | screen | GPU | when | quality | screen % | groups | settings |
|---|---|---|---|---|---|---|---|
| squarefps_noon_4k.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 09:43 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |
| squarefps_noon_4k_fresh.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 12:54 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |
| squarefps_noon_4k_recheck_a.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 13:58 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |
| squarefps_noon_4k_recheck_b.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 14:23 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |
| squarefps_noon_4k_brokenspire.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 15:04 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |
| squarefps_noon_4k_brokenspire_recheck.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 15:37 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |
| squarefps_noon_4k_recheck_u20.txt | 3840x2160 | NVIDIA GeForce RTX 3060 | 2026-12-13 16:04 | -1 | 0 | res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 0,1,0,0.0,4,TSR, the engine's own | step 6.0 ring 12.0 settle 1.0 measure 2.5 frames 60 |

## Every city

| city | hour | points | in the square | under 30 (worst way) | area under 30 | share of the square | under 25 | under 20 | slowest | median | NPCs a 100 sq m, slow / rest (10 m) | in the slow regions | NPCs on screen, slow / rest | limited by |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Ashenreach | 12:00 | 125 | 51 | 124 | 4464 sq m | 100 % | 3024 sq m | 360 sq m | 16.4 | 23.6 | 3.13 / 0.64 | 3.01 | 58 / 62 | GPU 438 |
| Brokenspire | 12:00 | 130 | 51 | 129 | 4644 sq m | 100 % | 4068 sq m | 0 sq m | 21.6 | 23.9 | 2.71 / 0.00 | 2.71 | 56 / 53 | GPU 441 |
| Graymourne | 12:00 | 125 | 55 | 125 | 4500 sq m | 100 % | 4212 sq m | 144 sq m | 19.6 | 22.2 | 3.00 / - | 2.73 | 59 / - | GPU 482 |
| Heaven | 12:00 | 123 | 53 | 122 | 4392 sq m | 100 % | 144 sq m | 0 sq m | 24.6 | 26.7 | 3.22 / 0.00 | 3.22 | 61 / 58 | GPU 255 |
| Kethrys Spire | 12:00 | 123 | 52 | 121 | 4356 sq m | 100 % | 3816 sq m | 0 sq m | 20.5 | 23.6 | 2.96 / 0.16 | 2.90 | 58 / 55 | GPU 426 |
| Vel Morrath | 12:00 | 129 | 51 | 128 | 4608 sq m | 100 % | 2880 sq m | 0 sq m | 22.7 | 24.6 | 3.04 / 0.00 | 2.87 | 60 / 60 | GPU 406 |

## What the numbers say

- **Under 30 nearly everywhere**: 749 of the 755 points of the 6 cities' squares and the band round them are under 30 frames a second (their slowest way); a city's median point 22.2 to 26.7. Under 25: Ashenreach 3024 sq m, Brokenspire 4068 sq m, Graymourne 4212 sq m, Heaven 144 sq m, Kethrys Spire 3816 sq m, Vel Morrath 2880 sq m; under 20: Ashenreach 360 sq m, Brokenspire 0 sq m, Graymourne 144 sq m, Heaven 0 sq m, Kethrys Spire 0 sq m, Vel Morrath 0 sq m.
- **The GPU sets the rate, not the people near**: over every way of every point, r squared with the GPU's time 0.96 to 0.98 by city; with the NPCs within 10 m 0.01 to 0.09, within 20 m 0.02 to 0.12, on screen 0.31 to 0.64, drawn 0.38 to 0.72.
- **NPCs a 100 sq m within 10 m**, where a point is under 25 against where it is not: Ashenreach 3.19 / 2.96, Brokenspire 2.97 / 0.77, Graymourne 3.16 / 0.68, Heaven 4.70 / 3.14, Kethrys Spire 2.99 / 2.43, Vel Morrath 2.81 / 3.36; over the whole map 2.69 to 3.19. Denser where it is slow in 4 of 6 cities (by a fifth or more); the NPCs within 20 m explain at most 12 % of the frame rate's spread in any city. The NPCs drawn in the view explain up to 72 %, but a view into the square also takes in its stands and buildings: hidden, the crowd was worth 13 % at Brokenspire's square (27.5 to 31.2 fps in a Development game with DLSS Ultra Performance, `docs/performance.md`'s list 25 profile; the townsfolk and workers 11 %).

## How it was measured

- Each point: she stands there, settles 1 s, then each way (north, east, south, west) is measured for 2.5 s and 60 frames at least (8 s at most: a way short of its frames then is a stall); its frame rate is frames over time. The square's people were counted when its map began.
- **A long game slows the GPU**: the first run's fifth city, Kethrys Spire, read 9 fps four hours in against 26 in a fresh game, the GPU 99 % busy at 98 W against 159 W. A game maps three cities at most, and that city's lines were left out (`--drop`).
- **The GPU's slow spells**: from a few seconds at 2 to 3 times its usual time to minutes at a third more (Brokenspire's recheck: its GPU's median 42 to 45 ms over a third of the run, 33 to 36 before and after; its first map 33 to 36 throughout), at any place (the same place 25 fps or more in another game; the fast reading is the one another game repeats, and the one `-RDPerf` reads). The points near a threshold, under 15 or stalled were measured again in another game; two readings within 5 fps are averaged, two further apart give the faster. Each city's section says how far apart its two games were; a reading is good to about 2 fps.
- **Brokenspire's town is drawn anew each game**; a map's run takes the measuring runs' seed (16016, `-RDPerf`'s), so Brokenspire here is the town of `docs/performance.md`. The wild cities' plans are the same every game (their tiles alike line for line).

## Ashenreach at 12:00

![Ashenreach](images/square_fps/squarefps_Ashenreach_12.png)

- 125 points (51 in the square, the rest in the 12 m round it), 12 places with no room to stand.
- The square's people when its map began (`rd.SquareCount`): 125.
- Under 30: 124 points, 4464 sq m (100 % of the square's points); by the mean of the four ways 117 points.
- Frame rate against (r squared, every way of every point): NPCs within 10 m 0.02, within 20 m 0.04, on screen 0.31, drawn 0.38; the GPU's ms 0.96, the game thread's 0.53, the draw thread's 0.15.
- Measured in two games: 67 points (266 ways); the second game's reading against the first's +1.7 fps on average, 2.4 apart typically (standard deviation); 28 ways more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two: 25.8 / 31.9; 28.7 / 35.1; 19.4 / 27.9; 20.5 / 26.2; 22.8 / 29.7; 26.4 / 32.2; 19.2 / 10.6; 14.5 / 26.1 ....

| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |
|---|---|---|---|---|---|---|
| 30 | 124 | 4464 sq m | 100 % | 3.13 | 0.64 | 3.01 |
| 25 | 84 | 3024 sq m | 71 % | 3.19 | 2.96 | 2.91 |
| 20 | 10 | 360 sq m | 10 % | 2.36 | 3.18 | 2.64 |

Regions under 30 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 124 | 4464 sq m | 16.4 | 23.4 | 134.5 | 3.01 | -2, -1 | crowd 58.4, shoppers 23.4, wanderers 16.6, townsfolk 12.6, workers 7.5 | yes |

Regions under 25 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 83 | 2988 sq m | 16.4 | 22.3 | 88.0 | 2.94 | +1, +6 | crowd 39.0, shoppers 12.3, wanderers 11.9, townsfolk 11.2, workers 4.3 | yes |
| R2 | 1 | 36 sq m | 18.3 | 18.3 | 0.0 | 0.00 | -24, -22 |  |  |

Regions under 20 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 6 | 216 sq m | 16.4 | 17.1 | 9.5 | 4.40 | -22, +1 | crowd 5.5, wanderers 1.7, shoppers 1.0, figures 1.0, passers 0.3 |  |
| R2 | 3 | 108 sq m | 17.8 | 18.0 | 0.0 | 0.00 | -17, +26 |  | yes |
| R3 | 1 | 36 sq m | 18.3 | 18.3 | 0.0 | 0.00 | -24, -22 |  |  |

## Brokenspire at 12:00

![Brokenspire](images/square_fps/squarefps_Brokenspire_12.png)

- 130 points (51 in the square, the rest in the 12 m round it), 1 places with no room to stand.
- The square's people when its map began (`rd.SquareCount`): 131.
- Under 30: 129 points, 4644 sq m (100 % of the square's points); by the mean of the four ways 124 points.
- Frame rate against (r squared, every way of every point): NPCs within 10 m 0.09, within 20 m 0.12, on screen 0.56, drawn 0.67; the GPU's ms 0.98, the game thread's 0.63, the draw thread's 0.28.
- Measured in two games: 86 points (343 ways); the second game's reading against the first's -2.4 fps on average, 2.9 apart typically (standard deviation); 74 ways more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two: 29.5 / 24.1; 26.8 / 18.0; 26.9 / 20.4; 30.1 / 22.0; 24.1 / 18.6; 28.4 / 22.8; 28.2 / 22.7; 32.7 / 27.4 ....

| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |
|---|---|---|---|---|---|---|
| 30 | 129 | 4644 sq m | 100 % | 2.71 | 0.00 | 2.71 |
| 25 | 113 | 4068 sq m | 98 % | 2.97 | 0.77 | 2.88 |
| 20 | 0 | 0 sq m | 0 % | - | 2.69 | - |

Regions under 30 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 129 | 4644 sq m | 21.6 | 24.0 | 126.0 | 2.71 | -0, -2 | crowd 55.0, shoppers 29.0, wanderers 17.6, workers 6.5, townsfolk 5.2 | yes |

Regions under 25 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 113 | 4068 sq m | 21.6 | 23.7 | 117.2 | 2.88 | +0, -2 | crowd 49.3, shoppers 28.0, wanderers 16.5, workers 6.2, townsfolk 4.9 | yes |

## Graymourne at 12:00

![Graymourne](images/square_fps/squarefps_Graymourne_12.png)

- 125 points (55 in the square, the rest in the 12 m round it), 18 places with no room to stand.
- The square's people when its map began (`rd.SquareCount`): 122.
- Under 30: 125 points, 4500 sq m (100 % of the square's points); by the mean of the four ways 124 points.
- Frame rate against (r squared, every way of every point): NPCs within 10 m 0.01, within 20 m 0.02, on screen 0.41, drawn 0.54; the GPU's ms 0.98, the game thread's 0.41, the draw thread's 0.18.
- Measured in two games: 50 points (196 ways); the second game's reading against the first's +2.6 fps on average, 2.6 apart typically (standard deviation); 24 ways more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two: 21.5 / 27.2; 25.0 / 30.8; 19.9 / 29.8; 19.8 / 30.2; 15.6 / 24.3; 20.7 / 27.4; 16.6 / 25.3; 11.2 / 22.4 ....

| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |
|---|---|---|---|---|---|---|
| 30 | 125 | 4500 sq m | 100 % | 3.00 | - | 2.73 |
| 25 | 117 | 4212 sq m | 98 % | 3.16 | 0.68 | 2.92 |
| 20 | 4 | 144 sq m | 4 % | 3.10 | 3.00 | 4.17 |

Regions under 30 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 125 | 4500 sq m | 19.6 | 22.4 | 123.1 | 2.73 | -2, -1 | crowd 58.4, shoppers 24.4, wanderers 16.8, workers 5.2, townsfolk 5.1 | yes |

Regions under 25 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 117 | 4212 sq m | 19.6 | 22.1 | 122.9 | 2.92 | +0, -1 | crowd 58.4, shoppers 24.4, wanderers 16.8, workers 5.2, townsfolk 5.0 | yes |

Regions under 20 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 2 | 72 sq m | 19.9 | 19.9 | 0.0 | 0.00 | +4, +30 |  | yes |
| R2 | 1 | 36 sq m | 19.9 | 19.9 | 2.0 | 5.56 | +4, -21 | wanderers 2.0 |  |
| R3 | 1 | 36 sq m | 19.6 | 19.6 | 4.0 | 11.11 | +16, -3 | shoppers 2.0, crowd 1.0, keepers 1.0 |  |

## Heaven at 12:00

![Heaven](images/square_fps/squarefps_Heaven_12.png)

- 123 points (53 in the square, the rest in the 12 m round it), 12 places with no room to stand.
- The square's people when its map began (`rd.SquareCount`): 130.
- Under 30: 122 points, 4392 sq m (100 % of the square's points); by the mean of the four ways 58 points.
- Frame rate against (r squared, every way of every point): NPCs within 10 m 0.07, within 20 m 0.08, on screen 0.64, drawn 0.72; the GPU's ms 0.98, the game thread's 0.69, the draw thread's 0.05.
- Measured in two games: 39 points (156 ways); the second game's reading against the first's -0.4 fps on average, 1.4 apart typically (standard deviation); 4 ways more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two: 29.9 / 24.6; 25.7 / 30.9; 29.4 / 35.1; 28.7 / 34.8.

| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |
|---|---|---|---|---|---|---|
| 30 | 122 | 4392 sq m | 100 % | 3.22 | 0.00 | 3.22 |
| 25 | 4 | 144 sq m | 2 % | 4.70 | 3.14 | 9.72 |
| 20 | 0 | 0 sq m | 0 % | - | 3.19 | - |

Regions under 30 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 122 | 4392 sq m | 24.6 | 26.9 | 141.4 | 3.22 | -1, +0 | crowd 37.0, wanderers 34.9, townsfolk 30.5, shoppers 28.0, figures 3.6 | yes |

Regions under 25 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 1 | 36 sq m | 24.9 | 24.9 | 0.0 | 0.00 | -33, -8 |  |  |
| R2 | 1 | 36 sq m | 24.6 | 24.6 | 1.0 | 2.78 | -3, +28 | townsfolk 1.0 | yes |
| R3 | 1 | 36 sq m | 24.9 | 24.9 | 7.0 | 19.44 | +3, +16 | wanderers 2.0, crowd 2.0, townsfolk 2.0, shoppers 1.0 |  |
| R4 | 1 | 36 sq m | 25.0 | 25.0 | 6.0 | 16.67 | +9, -26 | wanderers 5.0, townsfolk 1.0 |  |

## Kethrys Spire at 12:00

![Kethrys Spire](images/square_fps/squarefps_KethrysSpire_12.png)

- 123 points (52 in the square, the rest in the 12 m round it), 15 places with no room to stand.
- The square's people when its map began (`rd.SquareCount`): 128.
- Under 30: 121 points, 4356 sq m (100 % of the square's points); by the mean of the four ways 116 points.
- Frame rate against (r squared, every way of every point): NPCs within 10 m 0.06, within 20 m 0.08, on screen 0.43, drawn 0.57; the GPU's ms 0.97, the game thread's 0.51, the draw thread's 0.30.
- Measured in two games: 46 points (184 ways); the second game's reading against the first's -1.2 fps on average, 3.2 apart typically (standard deviation); 13 ways more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two: 23.8 / 16.7; 30.3 / 23.9; 17.2 / 25.0; 31.9 / 25.7; 38.5 / 25.9; 36.7 / 26.2; 25.4 / 32.6; 27.8 / 16.1 ....

| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |
|---|---|---|---|---|---|---|
| 30 | 121 | 4356 sq m | 100 % | 2.96 | 0.16 | 2.90 |
| 25 | 106 | 3816 sq m | 90 % | 2.99 | 2.43 | 2.87 |
| 20 | 0 | 0 sq m | 0 % | - | 2.91 | - |

Regions under 30 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 121 | 4356 sq m | 20.5 | 23.8 | 126.4 | 2.90 | +0, +0 | crowd 59.0, shoppers 22.1, wanderers 15.0, townsfolk 9.9, workers 5.8 | yes |

Regions under 25 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 103 | 3708 sq m | 20.5 | 23.4 | 109.6 | 2.96 | -2, +3 | crowd 50.6, shoppers 20.5, wanderers 12.1, townsfolk 8.4, workers 5.3 | yes |
| R2 | 3 | 108 sq m | 23.3 | 23.8 | 0.0 | 0.00 | +15, -20 |  |  |

## Vel Morrath at 12:00

![Vel Morrath](images/square_fps/squarefps_VelMorrath_12.png)

- 129 points (51 in the square, the rest in the 12 m round it), 5 places with no room to stand.
- The square's people when its map began (`rd.SquareCount`): 129.
- Under 30: 128 points, 4608 sq m (100 % of the square's points); by the mean of the four ways 121 points.
- Frame rate against (r squared, every way of every point): NPCs within 10 m 0.05, within 20 m 0.04, on screen 0.54, drawn 0.66; the GPU's ms 0.98, the game thread's 0.53, the draw thread's 0.20.
- Measured in two games: 68 points (272 ways); the second game's reading against the first's +0.5 fps on average, 1.5 apart typically (standard deviation); 5 ways more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two: 25.5 / 31.3; 31.3 / 24.4; 26.2 / 31.5; 36.3 / 29.7; 24.7 / 32.0.

| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |
|---|---|---|---|---|---|---|
| 30 | 128 | 4608 sq m | 100 % | 3.04 | 0.00 | 2.87 |
| 25 | 80 | 2880 sq m | 63 % | 2.81 | 3.36 | 3.38 |
| 20 | 0 | 0 sq m | 0 % | - | 3.02 | - |

Regions under 30 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 128 | 4608 sq m | 22.7 | 24.8 | 132.3 | 2.87 | +0, -2 | crowd 36.8, shoppers 33.8, townsfolk 20.4, wanderers 20.2, workers 8.8 | yes |

Regions under 25 (R numbers on the picture are those under 30; "on the edge": the region reaches the mapped band's outer edge and goes on past it):

| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |
|---|---|---|---|---|---|---|---|---|---|
| R1 | 77 | 2772 sq m | 22.7 | 24.0 | 97.3 | 3.51 | +4, -11 | shoppers 28.4, crowd 27.1, wanderers 14.0, townsfolk 12.5, workers 6.3 | yes |
| R2 | 1 | 36 sq m | 24.7 | 24.7 | 0.0 | 0.00 | -27, +10 |  |  |
| R3 | 1 | 36 sq m | 25.0 | 25.0 | 0.0 | 0.00 | -3, +28 |  | yes |
| R4 | 1 | 36 sq m | 25.0 | 25.0 | 0.0 | 0.00 | +6, +20 |  |  |

