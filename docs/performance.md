# Performance

The packaged game's frame rate in every city and every biome, measured before and after the list of 2026-11-22 ([improvements16.txt](improvements16.txt)).

Notes on reading the tables:

- **Fixed seeds:** the runs use the world's and Brokenspire's seeds fixed for a measuring run (16016), and the later runs replay BEFORE's places exactly (`-RDPerfPlaces`), so each row is the same place, hour and view in every section.
- **One resolution:** the runs are at the desktop's own (3840 x 2160). The first BEFORE run also measured 1920 x 1080 and read nearly the same: the engine's default screen percentage (`r.ScreenPercentage` 0, chosen by the display's resolution) renders a 4K screen at about half its width and height, so both draw about 1920 x 1080 before the upscale.
- **Quality:** every group at Epic (3); the overall level reads -1 because the resolution quality is 0 (the screen percentage left to the engine). Vertical sync off and no frame cap, whatever the player's settings hold.
- **The first BEFORE run was measured again** (2026-11-22, 23:37) after PR #111's review fixed the measuring run: the hour now held, the run's turn at most once a second, the picture taken after the measure, a row never filed for another place.
- **A biome with no dry ground at its nearest site** is measured at its next. The glacial biome's next site is by Kethrys Spire.
- **The canyon networks' run is not measured:** she was moved 13 km in a frame during it (put back at Brokenspire), and the run refuses such a row.
- **After the changes** (AFTER, 2026-11-25, the final Shipping package with every phase's content in it): the two worst places gained the most: the temperate autumn forests 17.9 to 21.9 FPS (+22 %, the GPU 55 to 44.5 ms a frame) and the volcanoes 13.8 to 16.5 (+20 %). Brokenspire's square at noon and Heaven's square gained 6 to 8 %. Most other places are within ±5 % of BEFORE, a few below it (the table's own figures: the wetlands standing -11 %, running -0 %; the castle's first hall -7 %; the plains -5 to -6 %; the geothermal caldera -5 to -6 %). MID measured the level-of-detail work alone. The content of phases 8 to 27 came after it: the caves, Heaven's streets, people, traffic and storeys, and the fortress's new tiers. Against MID most places read the same or a few % lower (the volcanoes 17.4 to 16.5, the castle's first hall 36.8 to 34.7, the wetlands 26.2 to 24.7). The largest falls are Ashenreach at midnight (its street 32.1 to 27.9, -13 %; its square 32.6 to 29.4, -10 %). The fortress's first hall rose (33.6 to 36.3, +8 %), and the autumn forests kept their gain (21.6 to 21.9).
- **The worst places before the changes:** the temperate autumn forests (17.9 FPS, the GPU 55 ms a frame) and the volcanoes (13.8 FPS, the game thread 34 ms a frame). The cities read 23 to 32 FPS, the GPU 30 to 41 ms a frame; the castle's first hall 37.5, the fortress's 34.2.

## BEFORE LIST16 changes

Written 2026-11-22 23:37 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

### 3840x2160

Measured 2026-11-22 22:42 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3), screen percentage 0, vertical sync off and no frame cap.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 24.7 | 45.4 | 46.4 | 16.8 | 7.9 | 10.7 | 39.2 | 371 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 31.9 | 32.5 | 33.0 | 14.1 | 6.7 | 9.0 | 30.1 | 479 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 25.7 | 43.7 | 44.5 | 15.7 | 7.4 | 10.0 | 37.6 | 387 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 33.1 | 31.5 | 32.1 | 13.8 | 6.4 | 8.7 | 29.0 | 496 | 0.0, -0.2 | farms |
| Ashenreach: square, noon | 25.0 | 44.3 | 45.3 | 18.0 | 8.0 | 11.8 | 38.7 | 376 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 29.2 | 35.4 | 36.1 | 15.9 | 6.7 | 10.3 | 33.2 | 438 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 25.0 | 42.6 | 43.7 | 16.4 | 7.6 | 10.5 | 38.7 | 376 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 26.7 | 38.7 | 39.6 | 15.0 | 6.5 | 9.4 | 36.3 | 401 | 35.0, -0.2 | burned plain |
| Graymourne: square, noon | 25.6 | 44.2 | 45.5 | 13.2 | 7.1 | 10.2 | 37.9 | 384 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 28.8 | 36.0 | 36.7 | 11.5 | 6.1 | 9.0 | 33.5 | 432 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 27.8 | 40.2 | 40.6 | 12.1 | 6.6 | 9.8 | 34.8 | 418 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 30.5 | 34.1 | 34.9 | 10.8 | 5.8 | 8.5 | 31.6 | 459 | 98.9, -0.0 | coastal regions |
| Vel Morrath: square, noon | 25.1 | 44.5 | 45.3 | 16.6 | 7.3 | 11.4 | 38.8 | 377 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 28.1 | 36.9 | 37.9 | 14.7 | 6.3 | 10.3 | 34.5 | 421 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 26.7 | 41.7 | 42.4 | 17.8 | 7.8 | 11.9 | 36.1 | 401 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 31.9 | 32.6 | 33.6 | 14.7 | 6.7 | 10.4 | 30.1 | 479 | 27.5, 37.7 | mountains |
| Kethrys Spire: square, noon | 24.5 | 45.0 | 45.9 | 20.1 | 8.2 | 11.0 | 39.5 | 368 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 27.7 | 38.5 | 39.9 | 19.8 | 9.3 | 11.2 | 34.7 | 416 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 27.5 | 39.6 | 40.4 | 18.4 | 7.5 | 9.4 | 35.1 | 413 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 31.9 | 32.5 | 33.4 | 16.1 | 6.3 | 8.7 | 30.2 | 478 | 76.3, -35.1 | glacial |
| Heaven: square, noon | 23.9 | 50.1 | 54.1 | 20.9 | 8.4 | 13.3 | 40.7 | 360 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 26.5 | 41.9 | 53.7 | 19.0 | 7.0 | 12.1 | 36.7 | 398 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 26.9 | 43.8 | 49.2 | 19.0 | 7.9 | 11.9 | 36.1 | 404 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 30.4 | 36.0 | 45.2 | 18.2 | 7.2 | 11.5 | 31.7 | 456 | 57.1, -55.6 | volcanoes |
| grasslands | 28.0 | 37.7 | 38.7 | 9.3 | 5.2 | 6.8 | 35.0 | 420 | 4.5, -0.4 | grasslands |
| grasslands: running | 28.0 | 37.9 | 39.2 | 10.4 | 5.5 | 7.3 | 34.9 | 840 | 4.4, -0.3 (105 m run) | grasslands |
| meadows | 27.8 | 38.5 | 39.3 | 9.6 | 5.3 | 7.1 | 35.0 | 417 | 6.4, 5.9 | meadows |
| meadows: running | 31.2 | 36.2 | 38.0 | 9.5 | 5.3 | 6.8 | 31.2 | 936 | 6.4, 6.0 (104 m run) | meadows |
| farms | 27.6 | 38.3 | 39.2 | 10.0 | 5.4 | 7.8 | 35.2 | 414 | 1.5, -1.2 | farms |
| farms: running | 27.9 | 38.4 | 39.6 | 10.1 | 5.7 | 7.5 | 35.0 | 837 | 1.6, -1.1 (105 m run) | farms |
| savannahs | 32.9 | 32.2 | 32.8 | 8.0 | 5.0 | 6.2 | 29.4 | 494 | -6.8, -17.3 | savannahs |
| savannahs: running | 32.4 | 33.4 | 35.1 | 8.0 | 5.1 | 6.2 | 29.9 | 972 | -6.6, -17.3 (105 m run) | savannahs |
| hills | 29.5 | 35.7 | 36.6 | 8.4 | 5.0 | 6.8 | 33.1 | 444 | -9.7, 5.3 | hills |
| hills: running | 32.1 | 34.6 | 35.9 | 8.5 | 5.2 | 6.7 | 30.3 | 964 | -9.7, 5.3 (25 m run) | hills |
| mountains | 35.5 | 29.8 | 30.4 | 4.2 | 4.4 | 5.1 | 27.3 | 532 | 10.5, 0.4 | mountains |
| mountains: running | 33.3 | 32.7 | 33.7 | 4.2 | 4.5 | 5.2 | 29.2 | 999 | 10.5, 0.5 (104 m run) | mountains |
| tundras | 27.7 | 37.8 | 38.9 | 17.5 | 5.8 | 11.7 | 35.0 | 416 | 59.3, -10.2 | tundras |
| tundras: running | 27.2 | 39.5 | 44.3 | 19.3 | 6.5 | 13.1 | 35.5 | 815 | 59.4, -10.2 (105 m run) | tundras |
| plains | 28.6 | 37.0 | 37.9 | 14.5 | 6.1 | 9.6 | 34.0 | 429 | 0.7, -8.0 | plains |
| plains: running | 28.5 | 37.1 | 37.9 | 14.1 | 6.0 | 9.1 | 34.1 | 856 | 0.8, -8.0 (105 m run) | plains |
| pine forests | 28.7 | 36.7 | 37.2 | 10.1 | 5.4 | 7.3 | 33.9 | 431 | 31.2, -16.9 | pine forests |
| pine forests: running | 28.2 | 39.0 | 40.5 | 10.7 | 5.9 | 7.5 | 34.5 | 846 | 31.3, -17.0 (105 m run) | pine forests |
| temperate autumn forests | 17.9 | 63.7 | 64.5 | 11.7 | 5.6 | 7.0 | 55.2 | 300 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 17.7 | 65.7 | 68.9 | 13.2 | 5.8 | 7.5 | 55.6 | 531 | 13.3, -38.6 (105 m run) | temperate autumn forests |
| marshes | 27.9 | 37.9 | 39.0 | 7.8 | 5.1 | 7.0 | 35.0 | 419 | 24.6, 13.0 | marshes |
| marshes: running | 28.4 | 37.5 | 38.6 | 8.3 | 5.4 | 7.1 | 34.3 | 852 | 24.7, 13.0 (90 m run) | marshes |
| wetlands | 27.9 | 39.7 | 40.6 | 9.2 | 5.3 | 7.3 | 34.9 | 419 | 20.7, 18.4 | wetlands |
| wetlands: running | 27.5 | 39.8 | 41.3 | 9.4 | 5.5 | 7.3 | 35.5 | 824 | 20.7, 18.5 (90 m run) | wetlands |
| mountains and peaks | 36.8 | 29.0 | 29.9 | 3.7 | 4.5 | 5.1 | 26.2 | 552 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 37.4 | 28.5 | 29.5 | 4.1 | 4.7 | 5.2 | 25.7 | 1121 | -15.1, -17.8 (71 m run) | mountains and peaks |
| volcanoes | 13.8 | 78.7 | 82.7 | 34.3 | 17.2 | 18.8 | 25.5 | 300 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 14.5 | 81.3 | 89.9 | 31.4 | 14.9 | 17.1 | 26.1 | 436 | 61.5, -55.4 (106 m run) | volcanoes |
| coastal regions | 29.1 | 36.6 | 37.7 | 6.6 | 5.2 | 6.4 | 33.2 | 437 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 29.4 | 36.5 | 38.1 | 6.7 | 5.4 | 6.1 | 32.9 | 884 | -30.7, -1.2 (106 m run) | coastal regions |
| arctic regions | 27.8 | 38.1 | 38.7 | 8.0 | 5.0 | 8.0 | 35.0 | 418 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 27.4 | 38.8 | 39.7 | 7.9 | 5.0 | 7.8 | 35.5 | 823 | 83.9, 19.1 (105 m run) | arctic regions |
| canyons | 30.9 | 34.1 | 35.0 | 13.9 | 6.0 | 8.9 | 31.5 | 464 | -8.0, -8.7 | canyons |
| canyons: running | 31.7 | 33.5 | 34.5 | 13.9 | 6.0 | 8.6 | 30.7 | 951 | -8.1, -8.8 (105 m run) | canyons |
| mesas | 32.0 | 33.0 | 34.3 | 12.7 | 5.8 | 8.7 | 30.3 | 480 | -16.4, 4.6 | mesas |
| mesas: running | 31.4 | 34.7 | 36.1 | 13.7 | 5.9 | 9.1 | 30.9 | 943 | -16.3, 4.6 (104 m run) | mesas |
| canyon networks | 39.3 | 26.7 | 27.2 | 10.4 | 5.2 | 7.1 | 24.4 | 589 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 31.0 | 34.0 | 34.9 | 8.7 | 5.2 | 7.9 | 31.3 | 466 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 28.8 | 37.1 | 38.3 | 9.1 | 5.5 | 8.0 | 33.8 | 863 | 39.9, 34.7 (105 m run) | cold steppes |
| highland moorland | 32.1 | 32.9 | 33.4 | 10.9 | 5.7 | 9.9 | 30.1 | 483 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 32.0 | 33.2 | 34.2 | 11.7 | 5.9 | 9.4 | 30.3 | 961 | 26.7, 19.3 (105 m run) | highland moorland |
| boreal pine forest | 27.4 | 38.4 | 39.3 | 11.7 | 5.6 | 8.1 | 35.4 | 411 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 26.7 | 39.6 | 40.9 | 11.6 | 5.7 | 7.8 | 36.4 | 800 | 52.5, -23.5 (105 m run) | boreal pine forest |
| temperate aspen | 29.7 | 36.2 | 36.8 | 9.1 | 5.4 | 7.2 | 32.5 | 447 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 30.0 | 36.2 | 37.5 | 8.9 | 5.3 | 6.8 | 32.3 | 900 | 31.3, -10.2 (105 m run) | temperate aspen |
| volcanic tundra | 28.2 | 37.4 | 38.3 | 17.4 | 6.0 | 11.2 | 34.4 | 424 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 28.5 | 37.2 | 38.3 | 17.9 | 6.4 | 11.8 | 34.0 | 855 | 61.6, -0.8 (101 m run) | volcanic tundra |
| burned plain | 30.9 | 34.3 | 35.0 | 8.7 | 5.1 | 6.7 | 31.4 | 464 | 37.5, 0.0 | burned plain |
| burned plain: running | 31.3 | 34.4 | 35.4 | 8.8 | 5.2 | 6.9 | 31.0 | 939 | 37.5, 0.1 (105 m run) | burned plain |
| geothermal caldera | 29.2 | 35.8 | 36.5 | 9.5 | 5.1 | 7.4 | 33.4 | 439 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 27.7 | 39.6 | 40.5 | 10.3 | 5.5 | 7.5 | 35.3 | 830 | 27.9, -43.8 (105 m run) | geothermal caldera |
| glacial | 25.1 | 43.9 | 45.0 | 19.2 | 7.9 | 10.6 | 38.7 | 377 | 76.3, -35.0 | glacial |
| glacial: running | 25.9 | 43.6 | 45.0 | 19.3 | 7.8 | 10.3 | 37.4 | 778 | 76.3, -35.1 (68 m run) | glacial |
| taigas | 25.8 | 41.0 | 41.6 | 10.7 | 5.5 | 7.8 | 37.7 | 387 | 67.6, 20.8 | taigas |
| taigas: running | 25.6 | 42.1 | 43.3 | 13.5 | 6.7 | 9.7 | 37.9 | 768 | 67.7, 20.9 (105 m run) | taigas |
| rocky coastal | 40.0 | 26.7 | 27.4 | 6.9 | 4.6 | 6.0 | 24.0 | 601 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 38.7 | 27.8 | 28.9 | 6.9 | 4.7 | 6.0 | 24.8 | 1160 | -22.8, -13.1 (105 m run) | rocky coastal |
| mistward_castle: first hall | 37.5 | 27.8 | 28.5 | 5.0 | 4.8 | 5.9 | 25.8 | 563 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 34.2 | 30.4 | 30.8 | 4.9 | 4.8 | 5.8 | 28.3 | 513 | 0.0, 0.0 | - |

## MID LIST16 changes

Written 2026-11-23 04:10 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

### 3840x2160

Measured 2026-11-23 03:16 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3), screen percentage 0, vertical sync off and no frame cap.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 26.2 | 43.0 | 44.1 | 19.1 | 8.7 | 10.6 | 36.6 | 394 | 0.0, -0.1 | farms | +6 % |
| Brokenspire: square, midnight | 33.5 | 31.4 | 32.4 | 14.4 | 6.5 | 8.7 | 28.5 | 503 | 0.0, -0.1 | farms | +5 % |
| Brokenspire: street, noon | 27.8 | 41.1 | 41.8 | 13.2 | 6.4 | 8.2 | 34.8 | 417 | 0.0, -0.2 | farms | +8 % |
| Brokenspire: street, midnight | 34.8 | 30.4 | 31.4 | 12.6 | 6.1 | 8.0 | 27.4 | 523 | 0.0, -0.2 | farms | +5 % |
| Ashenreach: square, noon | 26.5 | 42.3 | 44.0 | 17.0 | 7.6 | 10.7 | 36.4 | 398 | 35.0, -0.1 | burned plain | +6 % |
| Ashenreach: square, midnight | 32.6 | 32.3 | 32.7 | 15.3 | 6.5 | 9.2 | 29.4 | 489 | 35.0, -0.1 | burned plain | +12 % |
| Ashenreach: street, noon | 26.1 | 41.5 | 42.1 | 15.8 | 6.9 | 9.1 | 37.0 | 392 | 35.0, -0.2 | burned plain | +4 % |
| Ashenreach: street, midnight | 32.1 | 32.3 | 33.0 | 14.1 | 6.4 | 8.2 | 29.9 | 482 | 35.0, -0.2 | burned plain | +20 % |
| Graymourne: square, noon | 25.2 | 45.1 | 46.3 | 11.3 | 6.3 | 8.9 | 38.3 | 378 | 99.0, -0.0 | coastal regions | -2 % |
| Graymourne: square, midnight | 29.6 | 35.1 | 35.7 | 10.2 | 5.5 | 7.8 | 32.5 | 444 | 99.0, -0.0 | coastal regions | +3 % |
| Graymourne: street, noon | 27.5 | 40.8 | 41.9 | 10.9 | 6.1 | 8.3 | 35.1 | 413 | 98.9, -0.0 | coastal regions | -1 % |
| Graymourne: street, midnight | 30.4 | 34.2 | 34.6 | 9.8 | 5.2 | 7.6 | 31.7 | 456 | 98.9, -0.0 | coastal regions | -0 % |
| Vel Morrath: square, noon | 25.4 | 44.2 | 45.1 | 15.5 | 6.5 | 10.4 | 38.0 | 382 | 27.5, 37.6 | mountains | +1 % |
| Vel Morrath: square, midnight | 28.5 | 36.5 | 37.5 | 13.6 | 6.1 | 9.3 | 33.8 | 427 | 27.5, 37.6 | mountains | +1 % |
| Vel Morrath: street, noon | 27.6 | 40.7 | 41.3 | 14.8 | 7.0 | 10.4 | 34.8 | 415 | 27.5, 37.7 | mountains | +3 % |
| Vel Morrath: street, midnight | 33.0 | 31.6 | 32.1 | 13.7 | 6.3 | 9.5 | 28.9 | 496 | 27.5, 37.7 | mountains | +3 % |
| Kethrys Spire: square, noon | 24.8 | 44.7 | 45.9 | 18.9 | 7.2 | 9.5 | 39.0 | 372 | 76.3, -35.0 | glacial | +1 % |
| Kethrys Spire: square, midnight | 29.1 | 35.7 | 36.4 | 16.3 | 6.6 | 8.4 | 33.1 | 437 | 76.3, -35.0 | glacial | +5 % |
| Kethrys Spire: street, noon | 27.7 | 39.5 | 40.0 | 16.4 | 6.6 | 8.1 | 34.8 | 416 | 76.3, -35.1 | glacial | +1 % |
| Kethrys Spire: street, midnight | 31.8 | 32.7 | 33.6 | 14.8 | 5.7 | 7.7 | 30.1 | 478 | 76.3, -35.1 | glacial | -0 % |
| Heaven: square, noon | 26.9 | 41.5 | 44.7 | 20.0 | 7.5 | 11.4 | 35.6 | 403 | 57.1, -55.5 | volcanoes | +13 % |
| Heaven: square, midnight | 29.5 | 37.7 | 39.7 | 18.5 | 6.5 | 10.8 | 32.5 | 442 | 57.1, -55.5 | volcanoes | +11 % |
| Heaven: street, noon | 29.0 | 37.7 | 39.9 | 18.3 | 7.2 | 10.6 | 32.9 | 436 | 57.1, -55.6 | volcanoes | +8 % |
| Heaven: street, midnight | 30.7 | 35.1 | 36.7 | 17.2 | 6.4 | 9.6 | 31.1 | 461 | 57.1, -55.6 | volcanoes | +1 % |
| grasslands | 28.1 | 37.6 | 38.1 | 9.4 | 5.2 | 6.6 | 34.5 | 422 | 4.5, -0.4 | grasslands | +0 % |
| grasslands: running | 28.3 | 37.3 | 38.4 | 10.4 | 5.7 | 7.4 | 34.2 | 851 | 4.4, -0.3 (105 m run) | grasslands | +1 % |
| meadows | 27.4 | 39.1 | 40.1 | 9.5 | 5.4 | 6.6 | 35.3 | 411 | 6.4, 5.9 | meadows | -1 % |
| meadows: running | 31.0 | 36.2 | 38.1 | 9.5 | 5.3 | 6.7 | 31.2 | 929 | 6.4, 6.0 (104 m run) | meadows | -1 % |
| farms | 28.0 | 38.1 | 39.0 | 9.9 | 5.5 | 7.4 | 34.6 | 421 | 1.5, -1.2 | farms | +1 % |
| farms: running | 28.3 | 37.9 | 39.0 | 9.9 | 5.4 | 7.2 | 34.2 | 849 | 1.6, -1.1 (105 m run) | farms | +1 % |
| savannahs | 31.8 | 33.2 | 33.8 | 7.6 | 5.1 | 6.2 | 30.3 | 477 | -6.8, -17.3 | savannahs | -3 % |
| savannahs: running | 31.3 | 34.4 | 36.4 | 7.7 | 4.9 | 6.0 | 30.8 | 940 | -6.6, -17.3 (105 m run) | savannahs | -3 % |
| hills | 29.7 | 35.6 | 36.5 | 8.1 | 4.8 | 6.2 | 32.6 | 447 | -9.7, 5.3 | hills | +1 % |
| hills: running | 31.0 | 35.3 | 36.3 | 8.2 | 5.1 | 6.1 | 31.2 | 931 | -9.7, 5.3 (25 m run) | hills | -3 % |
| mountains | 35.1 | 30.1 | 30.8 | 4.4 | 4.3 | 4.8 | 27.2 | 528 | 10.5, 0.4 | mountains | -1 % |
| mountains: running | 32.9 | 32.9 | 34.0 | 4.4 | 4.7 | 4.9 | 29.3 | 986 | 10.5, 0.5 (104 m run) | mountains | -1 % |
| tundras | 26.5 | 39.9 | 40.8 | 17.1 | 5.6 | 9.8 | 36.2 | 398 | 59.3, -10.2 | tundras | -4 % |
| tundras: running | 26.5 | 40.4 | 43.4 | 18.2 | 5.9 | 10.4 | 36.2 | 795 | 59.4, -10.2 (106 m run) | tundras | -3 % |
| plains | 28.5 | 37.3 | 38.5 | 13.6 | 5.9 | 9.3 | 34.0 | 428 | 0.7, -8.0 | plains | -0 % |
| plains: running | 28.4 | 37.3 | 38.0 | 13.2 | 5.8 | 8.5 | 34.1 | 852 | 0.8, -8.0 (106 m run) | plains | -0 % |
| pine forests | 28.0 | 37.9 | 38.8 | 9.5 | 5.4 | 6.5 | 34.5 | 420 | 31.2, -16.9 | pine forests | -2 % |
| pine forests: running | 27.7 | 39.4 | 40.7 | 9.7 | 5.5 | 6.6 | 34.9 | 831 | 31.3, -17.0 (105 m run) | pine forests | -2 % |
| temperate autumn forests | 21.6 | 55.6 | 56.7 | 10.6 | 5.5 | 6.8 | 45.1 | 324 | 13.3, -38.6 | temperate autumn forests | +21 % |
| temperate autumn forests: running | 22.1 | 55.3 | 57.8 | 11.3 | 5.5 | 6.6 | 43.9 | 664 | 13.3, -38.6 (105 m run) | temperate autumn forests | +25 % |
| marshes | 27.6 | 38.3 | 38.9 | 8.1 | 5.2 | 6.9 | 35.0 | 414 | 24.6, 13.0 | marshes | -1 % |
| marshes: running | 27.9 | 38.3 | 39.3 | 8.6 | 5.4 | 6.9 | 34.6 | 839 | 24.7, 13.0 (90 m run) | marshes | -2 % |
| wetlands | 26.2 | 42.4 | 43.6 | 9.1 | 5.4 | 6.6 | 36.9 | 394 | 20.7, 18.4 | wetlands | -6 % |
| wetlands: running | 27.7 | 41.7 | 44.4 | 9.5 | 5.6 | 7.0 | 34.8 | 832 | 20.7, 18.5 (90 m run) | wetlands | +1 % |
| mountains and peaks | 35.4 | 29.9 | 30.8 | 4.2 | 4.5 | 4.9 | 27.1 | 532 | -15.1, -17.9 | mountains and peaks | -4 % |
| mountains and peaks: running | 36.4 | 29.3 | 30.3 | 4.3 | 4.7 | 5.0 | 26.3 | 1091 | -15.1, -17.8 (71 m run) | mountains and peaks | -3 % |
| volcanoes | 17.4 | 61.9 | 64.8 | 25.6 | 10.2 | 14.5 | 25.6 | 300 | 61.6, -55.5 | volcanoes | +26 % |
| volcanoes: running | 16.4 | 69.9 | 76.6 | 27.8 | 11.8 | 14.8 | 26.5 | 491 | 61.5, -55.4 (105 m run) | volcanoes | +13 % |
| coastal regions | 29.2 | 36.6 | 37.2 | 6.4 | 5.0 | 5.5 | 33.0 | 439 | -30.8, -1.3 | coastal regions | +0 % |
| coastal regions: running | 29.7 | 36.1 | 37.6 | 6.4 | 5.0 | 5.5 | 32.5 | 890 | -30.7, -1.2 (105 m run) | coastal regions | +1 % |
| arctic regions | 27.6 | 38.2 | 38.7 | 7.3 | 5.0 | 7.1 | 35.0 | 414 | 84.0, 19.0 | arctic regions | -1 % |
| arctic regions: running | 27.2 | 38.9 | 39.8 | 7.4 | 4.8 | 7.1 | 35.5 | 817 | 83.9, 19.1 (106 m run) | arctic regions | -1 % |
| canyons | 31.2 | 33.7 | 34.7 | 12.1 | 5.6 | 8.1 | 30.8 | 469 | -8.0, -8.7 | canyons | +1 % |
| canyons: running | 31.5 | 34.0 | 34.7 | 12.2 | 5.8 | 7.8 | 30.6 | 946 | -8.1, -8.8 (106 m run) | canyons | -1 % |
| mesas | 31.9 | 33.2 | 34.5 | 11.5 | 5.9 | 7.8 | 30.2 | 478 | -16.4, 4.6 | mesas | -0 % |
| mesas: running | 31.3 | 34.4 | 35.7 | 12.2 | 5.9 | 7.9 | 30.6 | 940 | -16.3, 4.6 (104 m run) | mesas | -0 % |
| canyon networks | 39.4 | 26.6 | 27.4 | 9.3 | 5.0 | 6.4 | 24.1 | 591 | -13.0, -2.9 | canyon networks | +0 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 30.9 | 33.8 | 34.7 | 8.7 | 5.0 | 7.4 | 31.2 | 463 | 39.8, 34.8 | cold steppes | -0 % |
| cold steppes: running | 29.3 | 36.4 | 37.7 | 9.0 | 5.4 | 7.4 | 32.9 | 881 | 39.9, 34.7 (106 m run) | cold steppes | +2 % |
| highland moorland | 31.6 | 33.4 | 34.0 | 10.7 | 5.7 | 8.9 | 30.5 | 475 | 26.6, 19.2 | highland moorland | -2 % |
| highland moorland: running | 31.2 | 34.4 | 38.7 | 11.5 | 6.0 | 8.9 | 30.8 | 936 | 26.7, 19.3 (105 m run) | highland moorland | -3 % |
| boreal pine forest | 27.2 | 38.6 | 39.4 | 11.4 | 5.8 | 7.3 | 35.6 | 408 | 52.6, -23.5 | boreal pine forest | -1 % |
| boreal pine forest: running | 26.3 | 40.4 | 41.4 | 11.3 | 5.7 | 7.0 | 36.9 | 788 | 52.5, -23.5 (105 m run) | boreal pine forest | -1 % |
| temperate aspen | 29.9 | 36.0 | 36.8 | 9.2 | 5.5 | 6.6 | 32.2 | 450 | 31.2, -10.3 | temperate aspen | +1 % |
| temperate aspen: running | 29.6 | 36.7 | 38.1 | 9.0 | 5.5 | 6.4 | 32.6 | 889 | 31.3, -10.2 (106 m run) | temperate aspen | -1 % |
| volcanic tundra | 28.1 | 37.7 | 39.2 | 16.8 | 5.9 | 9.5 | 34.1 | 422 | 61.5, -0.8 | volcanic tundra | -0 % |
| volcanic tundra: running | 28.1 | 37.7 | 38.8 | 17.1 | 6.1 | 10.3 | 34.1 | 844 | 61.6, -0.8 (101 m run) | volcanic tundra | -1 % |
| burned plain | 32.5 | 32.4 | 33.4 | 8.4 | 5.1 | 6.7 | 29.6 | 488 | 37.5, 0.0 | burned plain | +5 % |
| burned plain: running | 32.3 | 32.8 | 33.8 | 8.5 | 5.2 | 6.7 | 29.8 | 969 | 37.5, 0.1 (106 m run) | burned plain | +3 % |
| geothermal caldera | 28.8 | 36.5 | 37.3 | 9.0 | 5.4 | 6.6 | 33.6 | 432 | 27.8, -43.8 | geothermal caldera | -1 % |
| geothermal caldera: running | 27.6 | 39.6 | 40.6 | 9.8 | 5.8 | 6.9 | 35.0 | 828 | 27.9, -43.8 (105 m run) | geothermal caldera | -0 % |
| glacial | 24.9 | 44.4 | 45.4 | 17.6 | 6.8 | 8.8 | 38.8 | 374 | 76.3, -35.0 | glacial | -1 % |
| glacial: running | 26.0 | 44.2 | 45.8 | 17.3 | 6.9 | 8.6 | 37.1 | 782 | 76.3, -35.1 (68 m run) | glacial | +0 % |
| taigas | 26.3 | 40.4 | 41.1 | 10.3 | 5.2 | 7.0 | 36.8 | 394 | 67.6, 20.8 | taigas | +2 % |
| taigas: running | 26.1 | 41.2 | 42.3 | 11.1 | 5.5 | 7.6 | 37.1 | 782 | 67.7, 20.9 (105 m run) | taigas | +2 % |
| rocky coastal | 40.0 | 26.8 | 27.5 | 6.9 | 4.5 | 5.8 | 23.8 | 601 | -22.9, -13.1 | rocky coastal | +0 % |
| rocky coastal: running | 38.6 | 28.0 | 29.2 | 6.8 | 4.6 | 5.9 | 24.7 | 1159 | -22.8, -13.1 (105 m run) | rocky coastal | -0 % |
| mistward_castle: first hall | 36.8 | 28.2 | 28.7 | 5.0 | 4.6 | 6.0 | 26.0 | 552 | 0.0, 0.0 | - | -2 % |
| heaven_fortress: first hall | 33.6 | 30.9 | 31.6 | 5.1 | 4.9 | 6.0 | 28.8 | 504 | 0.0, 0.0 | - | -2 % |

## AFTER LIST16 changes

Written 2026-11-25 22:32 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

### 3840x2160

Measured 2026-11-25 21:38 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3), screen percentage 0, vertical sync off and no frame cap.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 26.3 | 43.2 | 44.5 | 15.5 | 7.2 | 9.7 | 36.7 | 395 | 0.0, -0.1 | farms | +6 % |
| Brokenspire: square, midnight | 32.9 | 31.9 | 32.7 | 14.0 | 6.8 | 8.7 | 29.1 | 494 | 0.0, -0.1 | farms | +3 % |
| Brokenspire: street, noon | 26.3 | 42.9 | 44.2 | 14.3 | 7.2 | 9.1 | 36.7 | 395 | 0.0, -0.2 | farms | +2 % |
| Brokenspire: street, midnight | 33.8 | 31.3 | 32.3 | 13.2 | 6.6 | 8.8 | 28.2 | 508 | 0.0, -0.2 | farms | +2 % |
| Ashenreach: square, noon | 25.4 | 43.7 | 45.3 | 17.6 | 8.3 | 11.6 | 37.9 | 382 | 35.0, -0.1 | burned plain | +2 % |
| Ashenreach: square, midnight | 29.4 | 35.2 | 35.9 | 16.0 | 7.2 | 10.1 | 32.8 | 441 | 35.0, -0.1 | burned plain | +1 % |
| Ashenreach: street, noon | 25.2 | 42.9 | 44.5 | 15.9 | 7.8 | 9.8 | 38.4 | 378 | 35.0, -0.2 | burned plain | +1 % |
| Ashenreach: street, midnight | 27.9 | 37.3 | 38.1 | 14.6 | 6.5 | 9.3 | 34.5 | 419 | 35.0, -0.2 | burned plain | +4 % |
| Graymourne: square, noon | 25.7 | 44.0 | 45.1 | 12.0 | 7.2 | 9.5 | 37.6 | 386 | 99.0, -0.0 | coastal regions | +0 % |
| Graymourne: square, midnight | 29.2 | 35.8 | 36.7 | 10.9 | 6.3 | 8.7 | 32.9 | 439 | 99.0, -0.0 | coastal regions | +1 % |
| Graymourne: street, noon | 27.0 | 41.6 | 43.8 | 11.3 | 6.3 | 8.5 | 35.7 | 406 | 98.9, -0.0 | coastal regions | -3 % |
| Graymourne: street, midnight | 30.1 | 35.0 | 35.8 | 10.3 | 5.9 | 8.4 | 32.0 | 451 | 98.9, -0.0 | coastal regions | -1 % |
| Vel Morrath: square, noon | 24.9 | 45.0 | 46.6 | 17.2 | 8.0 | 12.3 | 38.7 | 374 | 27.5, 37.6 | mountains | -1 % |
| Vel Morrath: square, midnight | 28.0 | 37.7 | 39.0 | 14.7 | 6.7 | 10.4 | 34.3 | 420 | 27.5, 37.6 | mountains | -0 % |
| Vel Morrath: street, noon | 27.4 | 41.1 | 42.3 | 15.2 | 7.4 | 10.8 | 35.1 | 412 | 27.5, 37.7 | mountains | +3 % |
| Vel Morrath: street, midnight | 32.8 | 31.8 | 32.4 | 13.7 | 6.6 | 10.0 | 29.1 | 492 | 27.5, 37.7 | mountains | +3 % |
| Kethrys Spire: square, noon | 24.5 | 45.2 | 46.3 | 19.8 | 8.0 | 10.3 | 39.5 | 367 | 76.3, -35.0 | glacial | +0 % |
| Kethrys Spire: square, midnight | 28.6 | 36.5 | 37.5 | 16.8 | 7.1 | 9.2 | 33.6 | 429 | 76.3, -35.0 | glacial | +3 % |
| Kethrys Spire: street, noon | 27.1 | 41.0 | 42.2 | 18.6 | 7.6 | 9.3 | 35.5 | 407 | 76.3, -35.1 | glacial | -1 % |
| Kethrys Spire: street, midnight | 31.4 | 33.4 | 34.9 | 15.9 | 6.3 | 8.5 | 30.5 | 471 | 76.3, -35.1 | glacial | -2 % |
| Heaven: square, noon | 25.9 | 44.1 | 46.7 | 18.4 | 7.8 | 12.2 | 37.0 | 389 | 57.1, -55.5 | volcanoes | +8 % |
| Heaven: square, midnight | 28.7 | 37.7 | 40.5 | 17.0 | 7.0 | 11.3 | 33.4 | 432 | 57.1, -55.5 | volcanoes | +8 % |
| Heaven: street, noon | 27.9 | 39.5 | 41.8 | 16.4 | 7.2 | 11.5 | 34.4 | 419 | 57.1, -55.6 | volcanoes | +4 % |
| Heaven: street, midnight | 29.4 | 36.4 | 39.1 | 15.5 | 6.5 | 9.7 | 32.7 | 442 | 57.1, -55.6 | volcanoes | -3 % |
| grasslands | 27.6 | 38.1 | 39.2 | 10.4 | 6.1 | 7.7 | 35.0 | 415 | 4.5, -0.4 | grasslands | -1 % |
| grasslands: running | 27.7 | 38.5 | 40.0 | 11.2 | 6.3 | 8.1 | 35.0 | 830 | 4.4, -0.3 (105 m run) | grasslands | -1 % |
| meadows | 27.0 | 39.2 | 40.2 | 10.0 | 5.7 | 6.9 | 35.9 | 405 | 6.4, 5.9 | meadows | -3 % |
| meadows: running | 30.5 | 36.6 | 38.6 | 10.1 | 5.8 | 7.1 | 31.7 | 916 | 6.4, 6.0 (104 m run) | meadows | -2 % |
| farms | 28.4 | 37.5 | 38.6 | 11.2 | 6.0 | 8.3 | 34.1 | 426 | 1.5, -1.2 | farms | +3 % |
| farms: running | 27.9 | 38.3 | 39.5 | 11.3 | 6.3 | 8.2 | 34.6 | 838 | 1.6, -1.1 (105 m run) | farms | +0 % |
| savannahs | 31.3 | 33.8 | 34.8 | 8.3 | 5.8 | 6.7 | 30.7 | 471 | -6.8, -17.3 | savannahs | -5 % |
| savannahs: running | 30.8 | 35.1 | 36.6 | 8.4 | 5.8 | 6.7 | 31.2 | 925 | -6.6, -17.3 (106 m run) | savannahs | -5 % |
| hills | 28.2 | 37.6 | 39.0 | 9.0 | 5.7 | 7.2 | 34.1 | 423 | -9.7, 5.3 | hills | -4 % |
| hills: running | 30.7 | 36.6 | 38.0 | 8.9 | 5.7 | 7.0 | 31.5 | 920 | -9.7, 5.3 (26 m run) | hills | -4 % |
| mountains | 34.5 | 30.9 | 31.6 | 4.6 | 5.1 | 5.4 | 27.7 | 517 | 10.5, 0.4 | mountains | -3 % |
| mountains: running | 32.2 | 33.6 | 34.7 | 4.4 | 5.1 | 5.4 | 29.9 | 968 | 10.5, 0.5 (104 m run) | mountains | -3 % |
| tundras | 26.9 | 39.5 | 40.2 | 17.6 | 6.4 | 10.9 | 35.7 | 404 | 59.3, -10.2 | tundras | -3 % |
| tundras: running | 26.3 | 40.8 | 44.6 | 19.4 | 7.3 | 12.0 | 36.4 | 789 | 59.4, -10.2 (105 m run) | tundras | -3 % |
| plains | 27.1 | 39.1 | 40.0 | 14.8 | 6.6 | 9.6 | 35.8 | 406 | 0.7, -8.0 | plains | -5 % |
| plains: running | 26.8 | 39.5 | 40.5 | 14.8 | 6.6 | 9.1 | 36.1 | 806 | 0.8, -8.0 (106 m run) | plains | -6 % |
| pine forests | 27.5 | 38.5 | 39.4 | 10.3 | 6.0 | 7.3 | 35.1 | 413 | 31.2, -16.9 | pine forests | -4 % |
| pine forests: running | 27.2 | 40.2 | 41.6 | 10.7 | 6.3 | 7.4 | 35.5 | 815 | 31.3, -17.0 (105 m run) | pine forests | -4 % |
| temperate autumn forests | 21.9 | 55.6 | 56.6 | 13.1 | 6.5 | 9.6 | 44.5 | 328 | 13.3, -38.6 | temperate autumn forests | +22 % |
| temperate autumn forests: running | 22.2 | 55.1 | 57.9 | 13.6 | 6.2 | 9.1 | 43.8 | 667 | 13.3, -38.6 (106 m run) | temperate autumn forests | +25 % |
| marshes | 27.2 | 39.0 | 40.4 | 8.3 | 5.8 | 7.3 | 35.5 | 409 | 24.6, 13.0 | marshes | -3 % |
| marshes: running | 27.6 | 38.8 | 39.8 | 8.8 | 6.0 | 7.8 | 35.0 | 829 | 24.7, 13.0 (90 m run) | marshes | -3 % |
| wetlands | 24.7 | 42.8 | 43.7 | 9.7 | 6.0 | 7.6 | 39.1 | 372 | 20.7, 18.4 | wetlands | -11 % |
| wetlands: running | 27.4 | 42.3 | 44.6 | 9.8 | 6.0 | 7.5 | 35.2 | 822 | 20.7, 18.5 (90 m run) | wetlands | -0 % |
| mountains and peaks | 34.8 | 30.6 | 31.4 | 4.2 | 5.1 | 5.3 | 27.6 | 523 | -15.1, -17.9 | mountains and peaks | -5 % |
| mountains and peaks: running | 35.7 | 30.2 | 31.5 | 4.5 | 5.3 | 5.4 | 26.9 | 1071 | -15.1, -17.8 (71 m run) | mountains and peaks | -5 % |
| volcanoes | 16.5 | 66.5 | 70.0 | 27.3 | 14.8 | 16.3 | 26.1 | 300 | 61.6, -55.5 | volcanoes | +20 % |
| volcanoes: running | 16.0 | 68.8 | 75.4 | 28.5 | 13.4 | 16.1 | 26.9 | 480 | 61.5, -55.4 (105 m run) | volcanoes | +10 % |
| coastal regions | 28.8 | 37.1 | 37.8 | 6.5 | 5.7 | 6.2 | 33.5 | 432 | -30.8, -1.3 | coastal regions | -1 % |
| coastal regions: running | 29.2 | 36.8 | 38.4 | 6.5 | 5.5 | 5.9 | 32.9 | 878 | -30.7, -1.2 (106 m run) | coastal regions | -1 % |
| arctic regions | 27.2 | 39.0 | 40.4 | 7.9 | 5.4 | 7.3 | 35.6 | 408 | 84.0, 19.0 | arctic regions | -2 % |
| arctic regions: running | 26.9 | 39.5 | 40.6 | 8.1 | 5.4 | 7.4 | 36.0 | 807 | 83.9, 19.1 (106 m run) | arctic regions | -2 % |
| canyons | 30.7 | 34.7 | 36.0 | 13.7 | 6.4 | 9.3 | 31.4 | 460 | -8.0, -8.7 | canyons | -1 % |
| canyons: running | 31.0 | 34.6 | 35.8 | 13.9 | 6.6 | 9.2 | 31.0 | 932 | -8.1, -8.8 (106 m run) | canyons | -2 % |
| mesas | 31.2 | 33.9 | 35.0 | 12.9 | 6.5 | 8.7 | 30.7 | 469 | -16.4, 4.6 | mesas | -3 % |
| mesas: running | 30.8 | 35.4 | 36.8 | 13.9 | 6.5 | 9.3 | 31.2 | 924 | -16.3, 4.6 (104 m run) | mesas | -2 % |
| canyon networks | 38.9 | 27.3 | 28.1 | 11.0 | 6.1 | 7.7 | 24.4 | 583 | -13.0, -2.9 | canyon networks | -1 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 30.3 | 34.8 | 35.8 | 9.2 | 5.7 | 8.5 | 31.7 | 456 | 39.8, 34.8 | cold steppes | -2 % |
| cold steppes: running | 28.8 | 37.4 | 38.9 | 9.6 | 6.0 | 8.4 | 33.5 | 863 | 39.9, 34.7 (105 m run) | cold steppes | +0 % |
| highland moorland | 30.9 | 34.6 | 35.7 | 11.3 | 6.1 | 9.8 | 31.2 | 464 | 26.6, 19.2 | highland moorland | -4 % |
| highland moorland: running | 30.8 | 34.9 | 35.6 | 12.2 | 6.6 | 10.1 | 31.2 | 926 | 26.7, 19.3 (105 m run) | highland moorland | -4 % |
| boreal pine forest | 26.8 | 39.4 | 40.7 | 11.9 | 6.3 | 7.9 | 36.0 | 402 | 52.6, -23.5 | boreal pine forest | -2 % |
| boreal pine forest: running | 26.0 | 40.6 | 41.9 | 11.8 | 6.3 | 7.6 | 37.2 | 781 | 52.5, -23.5 (105 m run) | boreal pine forest | -3 % |
| temperate aspen | 29.5 | 36.8 | 37.8 | 9.5 | 6.1 | 7.3 | 32.6 | 443 | 31.2, -10.3 | temperate aspen | -1 % |
| temperate aspen: running | 29.3 | 37.3 | 38.5 | 9.4 | 6.0 | 7.0 | 32.9 | 879 | 31.3, -10.2 (105 m run) | temperate aspen | -2 % |
| volcanic tundra | 27.7 | 38.2 | 40.7 | 18.1 | 6.8 | 11.7 | 34.6 | 416 | 61.5, -0.8 | volcanic tundra | -2 % |
| volcanic tundra: running | 27.6 | 38.7 | 40.5 | 18.5 | 7.3 | 12.1 | 34.7 | 829 | 61.6, -0.8 (101 m run) | volcanic tundra | -3 % |
| burned plain | 32.0 | 32.9 | 33.7 | 9.0 | 5.6 | 7.5 | 30.0 | 481 | 37.5, 0.0 | burned plain | +4 % |
| burned plain: running | 31.6 | 33.9 | 35.1 | 9.2 | 5.8 | 7.5 | 30.3 | 950 | 37.5, 0.1 (106 m run) | burned plain | +1 % |
| geothermal caldera | 27.5 | 38.3 | 38.9 | 11.3 | 6.2 | 9.7 | 35.2 | 413 | 27.8, -43.8 | geothermal caldera | -6 % |
| geothermal caldera: running | 26.2 | 41.7 | 43.2 | 11.9 | 6.5 | 9.2 | 36.9 | 785 | 27.9, -43.8 (105 m run) | geothermal caldera | -5 % |
| glacial | 24.8 | 44.7 | 45.8 | 19.3 | 8.3 | 10.1 | 38.9 | 372 | 76.3, -35.0 | glacial | -1 % |
| glacial: running | 25.7 | 44.4 | 46.3 | 19.2 | 8.0 | 9.9 | 37.5 | 770 | 76.3, -35.1 (67 m run) | glacial | -1 % |
| taigas | 25.3 | 42.5 | 43.6 | 11.8 | 6.1 | 8.3 | 38.0 | 380 | 67.6, 20.8 | taigas | -2 % |
| taigas: running | 25.5 | 42.0 | 43.8 | 11.9 | 5.9 | 8.3 | 37.8 | 766 | 67.7, 20.9 (105 m run) | taigas | -0 % |
| rocky coastal | 39.2 | 27.4 | 28.4 | 7.2 | 5.0 | 6.2 | 24.3 | 588 | -22.9, -13.1 | rocky coastal | -2 % |
| rocky coastal: running | 37.2 | 30.2 | 33.4 | 8.1 | 6.1 | 6.9 | 25.5 | 1117 | -22.8, -13.1 (106 m run) | rocky coastal | -4 % |
| mistward_castle: first hall | 34.7 | 31.3 | 33.3 | 6.2 | 7.4 | 8.7 | 27.4 | 520 | 0.0, 0.0 | - | -7 % |
| heaven_fortress: first hall | 36.3 | 28.7 | 29.7 | 3.7 | 4.1 | 5.6 | 26.4 | 545 | 0.0, 0.0 | - | +6 % |

## Closed Structures

Written 2026-11-30 10:53 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Structures closed|immersive -WildsOnly`, `RD/RDList16.cpp`), the editor closed, full screen, once in each of the Options page's two modes for buildings ([game-modes.md](game-modes.md)): **Immersive Interiors** (every building built whole in the town) and **Closed Structures** (each building a shell, its furniture laid in a level of its own only while she is inside, its windows pictures). Each city's square and a street about 100 m off it at noon and at midnight, each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the same places in both modes and at both resolutions (replayed from one places file). Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time.

### 3840x2160

Measured (Closed Structures 2026-11-30 08:55 and Immersive Interiors 2026-11-30 09:53) on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3), screen percentage 0, vertical sync off and no frame cap.

| Place | Immersive FPS | Closed FPS | Change | Immersive p95 ms | Closed p95 ms | Immersive GPU ms | Closed GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.7 | 26.4 | +3 % | 43.1 | 44.8 | 37.6 | 36.4 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 31.4 | 32.7 | +4 % | 33.5 | 32.7 | 30.3 | 29.2 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 24.4 | 26.6 | +9 % | 77.6 | 41.9 | 36.4 | 36.2 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 25.9 | 33.3 | +29 % | 95.7 | 31.2 | 29.9 | 28.7 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 23.0 | skipped: not in its level isolated (entered 1, isolated 0% of its frames) | - | 94.2 | skipped | 34.5 | skipped | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 17.8 | 24.9 | +40 % | 107.8 | 53.4 | 38.6 | 38.5 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 31.1 | 29.9 | -4 % | 37.9 | 35.4 | 30.6 | 32.1 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 26.2 | 26.6 | +2 % | 41.6 | 40.1 | 36.7 | 36.1 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 32.8 | 30.6 | -7 % | 31.7 | 34.0 | 29.2 | 31.3 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 29.1 | 33.8 | +16 % | 38.7 | 34.3 | 33.0 | 28.3 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 25.2 | 25.8 | +2 % | 44.2 | 42.4 | 38.1 | 37.2 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 26.7 | 30.7 | +15 % | 39.2 | 33.6 | 36.2 | 31.3 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 25.9 | 27.5 | +6 % | 42.3 | 39.6 | 37.2 | 35.0 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 30.9 | 33.8 | +9 % | 33.8 | 30.6 | 31.0 | 28.2 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 27.7 | 33.2 | +20 % | 41.1 | 34.0 | 34.8 | 29.0 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 25.6 | 26.2 | +2 % | 43.1 | 41.5 | 37.7 | 36.9 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 30.2 | 30.5 | +1 % | 34.3 | 33.8 | 31.8 | 31.4 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 26.2 | 27.6 | +5 % | 42.4 | 39.9 | 36.8 | 34.8 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 33.8 | 34.8 | +3 % | 30.8 | 30.0 | 28.2 | 27.4 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 28.4 | 33.4 | +18 % | 39.8 | 33.4 | 33.8 | 28.8 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 24.5 | 25.3 | +3 % | 44.7 | 42.7 | 39.4 | 38.1 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 29.5 | 30.2 | +2 % | 35.3 | 34.2 | 32.6 | 31.8 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 26.1 | 26.9 | +3 % | 41.8 | 40.1 | 36.9 | 35.8 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 32.7 | 33.3 | +2 % | 31.8 | 31.1 | 29.2 | 28.7 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 28.6 | 36.1 | +26 % | 39.4 | 31.1 | 33.5 | 26.4 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 26.9 | 27.0 | +0 % | 42.2 | 43.4 | 35.7 | 35.4 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 31.2 | 29.4 | -6 % | 34.6 | 41.9 | 30.7 | 32.5 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 26.0 | 27.7 | +7 % | 42.1 | 42.9 | 36.9 | 34.4 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 30.6 | 29.4 | -4 % | 34.8 | 42.7 | 31.2 | 32.1 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 21.9 | 30.3 | +38 % | 86.7 | 42.8 | 30.1 | 24.8 | 57.1, -55.5 | volcanoes |
| grasslands | 27.8 | 27.5 | -1 % | 38.9 | 38.4 | 34.5 | 35.0 | 4.5, -0.4 | grasslands |
| grasslands: running | 28.7 | 28.2 | -2 % | 38.0 | 37.9 | 33.3 | 34.1 | 4.4, -0.3 | grasslands |
| meadows | 26.9 | 26.7 | -1 % | 39.8 | 39.8 | 35.8 | 36.1 | 6.4, 5.9 | meadows |
| meadows: running | 30.0 | 30.7 | +2 % | 38.6 | 36.5 | 31.6 | 31.2 | 6.4, 6.0 | meadows |
| farms | 27.0 | 29.0 | +7 % | 40.4 | 37.3 | 35.1 | 33.2 | 1.5, -1.2 | farms |
| farms: running | 27.2 | 28.3 | +4 % | 39.4 | 37.3 | 35.3 | 33.5 | 1.6, -1.1 | farms |
| savannahs | 28.2 | 28.0 | -1 % | 38.3 | 49.3 | 34.1 | 32.4 | -6.8, -17.3 | savannahs |
| savannahs: running | 27.7 | 29.0 | +5 % | 38.7 | 37.2 | 34.8 | 31.9 | -6.6, -17.3 | savannahs |
| hills | 28.0 | 28.6 | +2 % | 38.3 | 37.4 | 34.2 | 33.6 | -9.7, 5.3 | hills |
| hills: running | 30.1 | 31.3 | +4 % | 40.2 | 35.7 | 31.4 | 30.8 | -9.7, 5.3 | hills |
| mountains | 33.2 | 33.4 | +1 % | 39.0 | 36.7 | 28.1 | 26.1 | 10.5, 0.4 | mountains |
| mountains: running | 31.4 | 31.9 | +2 % | 35.4 | 35.4 | 30.5 | 28.5 | 10.5, 0.5 | mountains |
| tundras | 26.6 | 9.7 | -64 % | 40.2 | 132.4 | 36.1 | 36.0 | 59.3, -10.2 | tundras |
| tundras: running | 26.5 | 17.6 | -34 % | 40.6 | 111.9 | 36.3 | 35.3 | 59.4, -10.2 | tundras |
| plains | 27.1 | 24.4 | -10 % | 56.2 | 98.4 | 34.7 | 34.0 | 0.7, -8.0 | plains |
| plains: running | 26.7 | 25.1 | -6 % | 48.8 | 95.1 | 35.5 | 34.2 | 0.8, -8.0 | plains |
| pine forests | 27.6 | 26.8 | -3 % | 39.3 | 47.2 | 34.5 | 33.7 | 31.2, -16.9 | pine forests |
| pine forests: running | 26.7 | 27.2 | +2 % | 41.0 | 39.7 | 36.0 | 34.5 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 21.9 | 21.9 | +0 % | 54.8 | 54.3 | 44.0 | 44.0 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 21.0 | 22.1 | +5 % | 61.6 | 55.6 | 45.8 | 43.7 | 13.3, -38.6 | temperate autumn forests |
| marshes | 27.1 | 29.2 | +8 % | 59.0 | 36.8 | 34.2 | 33.0 | 24.6, 13.0 | marshes |
| marshes: running | 28.4 | 29.6 | +4 % | 51.6 | 36.1 | 33.4 | 32.5 | 24.7, 13.0 | marshes |
| wetlands | 24.5 | 25.0 | +2 % | 42.9 | 42.1 | 39.0 | 38.6 | 20.7, 18.4 | wetlands |
| wetlands: running | 27.2 | 27.8 | +2 % | 42.9 | 42.0 | 35.3 | 34.7 | 20.7, 18.5 | wetlands |
| mountains and peaks | 33.4 | 37.8 | +13 % | 31.9 | 28.1 | 28.6 | 25.3 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 34.4 | 36.6 | +6 % | 31.2 | 29.6 | 27.8 | 26.0 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 19.0 | 19.4 | +2 % | 56.6 | 54.8 | 25.4 | 24.9 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 18.3 | 18.8 | +3 % | 60.3 | 57.2 | 26.6 | 26.1 | 61.5, -55.4 | volcanoes |
| coastal regions | 26.6 | 28.1 | +6 % | 39.8 | 37.7 | 36.3 | 34.2 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 27.6 | 28.8 | +4 % | 39.0 | 37.2 | 35.0 | 33.4 | -30.7, -1.2 | coastal regions |
| arctic regions | 28.6 | 29.8 | +4 % | 37.1 | 35.6 | 33.8 | 32.3 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 27.4 | 28.6 | +4 % | 38.4 | 37.1 | 35.2 | 33.8 | 83.9, 19.1 | arctic regions |
| canyons | 31.5 | 32.5 | +3 % | 33.4 | 32.6 | 30.4 | 29.4 | -8.0, -8.7 | canyons |
| canyons: running | 30.8 | 32.7 | +6 % | 34.5 | 32.4 | 31.2 | 29.3 | -8.1, -8.8 | canyons |
| mesas | 29.9 | 31.7 | +6 % | 35.3 | 33.4 | 32.2 | 30.3 | -16.4, 4.6 | mesas |
| mesas: running | 29.7 | 31.2 | +5 % | 36.2 | 34.8 | 32.4 | 30.7 | -16.3, 4.6 | mesas |
| canyon networks | 38.8 | 40.0 | +3 % | 27.1 | 26.3 | 24.5 | 23.6 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both modes: not measured: she was moved 13323 m in a frame | | | | | | | | |
| cold steppes | 28.6 | 29.6 | +3 % | 36.9 | 35.5 | 33.7 | 32.5 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 28.2 | 29.6 | +5 % | 37.5 | 35.8 | 34.2 | 32.5 | 39.9, 34.7 | cold steppes |
| highland moorland | 28.6 | 31.3 | +9 % | 36.7 | 33.7 | 33.6 | 30.7 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 29.1 | 31.1 | +7 % | 36.7 | 34.3 | 33.2 | 30.9 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 26.7 | 27.5 | +3 % | 39.4 | 38.4 | 36.2 | 35.0 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 25.6 | 26.7 | +4 % | 41.3 | 40.0 | 37.7 | 36.2 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 29.5 | 31.1 | +5 % | 36.7 | 34.9 | 32.5 | 30.9 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 30.0 | 31.2 | +4 % | 36.5 | 35.1 | 32.1 | 30.8 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 28.1 | 29.5 | +5 % | 37.3 | 36.0 | 34.2 | 32.4 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 28.4 | 29.9 | +5 % | 37.4 | 35.7 | 33.9 | 32.0 | 61.6, -0.8 | volcanic tundra |
| burned plain | 29.0 | 31.5 | +9 % | 36.5 | 34.2 | 33.2 | 30.5 | 37.5, 0.0 | burned plain |
| burned plain: running | 28.0 | 30.3 | +8 % | 38.0 | 34.9 | 34.4 | 31.8 | 37.5, 0.1 | burned plain |
| geothermal caldera | 26.4 | 28.0 | +6 % | 39.7 | 37.4 | 36.8 | 34.6 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 25.1 | 26.6 | +6 % | 43.3 | 41.3 | 38.7 | 36.4 | 27.9, -43.8 | geothermal caldera |
| glacial | 24.1 | 25.5 | +6 % | 45.1 | 42.6 | 40.0 | 37.8 | 76.3, -35.0 | glacial |
| glacial: running | 26.4 | 28.0 | +6 % | 45.0 | 41.3 | 36.4 | 34.2 | 76.3, -35.1 | glacial |
| taigas | 26.5 | 27.3 | +3 % | 39.9 | 38.7 | 36.5 | 35.5 | 67.6, 20.8 | taigas |
| taigas: running | 25.9 | 26.6 | +3 % | 41.1 | 40.1 | 37.4 | 36.4 | 67.7, 20.9 | taigas |
| rocky coastal | 38.3 | 39.6 | +3 % | 27.9 | 27.1 | 24.9 | 24.1 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 37.3 | 38.0 | +2 % | 28.9 | 28.6 | 25.7 | 25.2 | -22.8, -13.1 | rocky coastal |

Over the 86 places measured in both modes: Immersive Interiors 28.0 FPS on average, Closed Structures 29.0 (+4 %). In the cities' squares and streets alone: 27.8 against 29.0 (+4 %). Inside a home in each city: 27.1 against 33.4 (+23 %).

### 1920x1080

Measured (Closed Structures 2026-11-30 07:02 and Immersive Interiors 2026-11-30 07:58) on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3), screen percentage 0, vertical sync off and no frame cap.

| Place | Immersive FPS | Closed FPS | Change | Immersive p95 ms | Closed p95 ms | Immersive GPU ms | Closed GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.0 | 26.8 | +7 % | 45.4 | 42.1 | 38.6 | 36.0 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 31.6 | 31.4 | -1 % | 32.9 | 33.2 | 30.2 | 30.5 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 25.8 | 27.4 | +6 % | 43.3 | 40.6 | 37.4 | 35.3 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 32.7 | 31.9 | -2 % | 31.9 | 32.5 | 29.2 | 30.1 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 27.5 | 35.0 | +27 % | 42.8 | 34.2 | 34.9 | 27.4 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 25.0 | 26.7 | +7 % | 43.9 | 40.8 | 38.7 | 36.0 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 30.0 | 27.9 | -7 % | 34.6 | 37.2 | 32.0 | 34.5 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 26.0 | 26.5 | +2 % | 41.5 | 40.4 | 37.0 | 36.5 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 32.2 | 30.4 | -6 % | 32.3 | 34.0 | 29.7 | 31.6 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 28.5 | 34.6 | +21 % | 39.7 | 32.3 | 33.7 | 27.7 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 25.0 | 26.6 | +6 % | 45.1 | 41.2 | 38.6 | 36.2 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 27.4 | 28.5 | +4 % | 38.1 | 36.7 | 35.1 | 33.8 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 26.7 | 28.1 | +5 % | 41.4 | 39.0 | 36.1 | 34.1 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 32.1 | 31.5 | -2 % | 32.3 | 33.0 | 29.7 | 30.4 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 26.5 | 33.6 | +27 % | 42.9 | 33.9 | 36.4 | 28.6 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 25.8 | 27.1 | +5 % | 43.1 | 40.2 | 37.3 | 35.3 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 30.3 | 29.7 | -2 % | 34.4 | 35.9 | 31.7 | 32.2 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 26.3 | 28.2 | +7 % | 42.1 | 39.3 | 36.6 | 33.9 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 33.4 | 33.9 | +1 % | 31.3 | 31.2 | 28.5 | 28.1 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 28.3 | 34.0 | +20 % | 40.0 | 32.9 | 34.0 | 28.3 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 24.6 | 24.9 | +1 % | 44.7 | 43.5 | 39.1 | 38.6 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 29.7 | 30.5 | +3 % | 35.1 | 34.0 | 32.2 | 31.3 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 26.5 | 26.4 | -0 % | 41.2 | 41.1 | 36.4 | 36.5 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 32.8 | 33.5 | +2 % | 31.5 | 31.2 | 29.2 | 28.5 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 29.6 | 36.2 | +22 % | 38.2 | 31.3 | 32.5 | 26.3 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 27.0 | 27.3 | +1 % | 41.7 | 41.1 | 35.6 | 35.1 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 31.5 | 31.7 | +1 % | 33.3 | 35.1 | 30.4 | 30.1 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 26.8 | 27.9 | +4 % | 41.3 | 39.2 | 35.9 | 34.3 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 29.6 | 31.9 | +8 % | 42.2 | 34.4 | 31.9 | 30.0 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 30.2 | 35.1 | +16 % | 41.8 | 33.3 | 30.3 | 25.1 | 57.1, -55.5 | volcanoes |
| grasslands | 26.1 | 27.2 | +4 % | 40.4 | 39.0 | 37.0 | 35.5 | 4.5, -0.4 | grasslands |
| grasslands: running | 26.7 | 28.0 | +5 % | 39.9 | 38.3 | 36.1 | 34.5 | 4.4, -0.3 | grasslands |
| meadows | 26.5 | 26.5 | +0 % | 40.3 | 40.0 | 36.5 | 36.4 | 6.4, 5.9 | meadows |
| meadows: running | 30.5 | 30.8 | +1 % | 37.2 | 37.4 | 31.6 | 31.2 | 6.4, 6.0 | meadows |
| farms | 28.2 | 28.5 | +1 % | 37.7 | 37.7 | 34.3 | 33.9 | 1.5, -1.2 | farms |
| farms: running | 27.7 | 28.0 | +1 % | 38.4 | 38.1 | 35.0 | 34.5 | 1.6, -1.1 | farms |
| savannahs | 29.3 | 29.3 | +0 % | 36.1 | 35.9 | 32.9 | 32.9 | -6.8, -17.3 | savannahs |
| savannahs: running | 27.7 | 28.0 | +1 % | 39.0 | 38.7 | 34.8 | 34.4 | -6.6, -17.3 | savannahs |
| hills | 27.2 | 27.5 | +1 % | 39.2 | 38.5 | 35.6 | 35.1 | -9.7, 5.3 | hills |
| hills: running | 30.0 | 30.3 | +1 % | 37.6 | 36.8 | 32.1 | 31.7 | -9.7, 5.3 | hills |
| mountains | 33.7 | 34.5 | +2 % | 31.6 | 30.8 | 28.4 | 27.7 | 10.5, 0.4 | mountains |
| mountains: running | 32.7 | 32.8 | +0 % | 33.2 | 33.4 | 29.4 | 29.2 | 10.5, 0.5 | mountains |
| tundras | 28.1 | 27.7 | -1 % | 38.0 | 38.5 | 34.2 | 34.8 | 59.3, -10.2 | tundras |
| tundras: running | 27.6 | 27.7 | +0 % | 38.9 | 38.8 | 34.7 | 34.7 | 59.4, -10.2 | tundras |
| plains | 26.2 | 26.6 | +2 % | 40.3 | 39.7 | 36.9 | 36.3 | 0.7, -8.0 | plains |
| plains: running | 25.6 | 26.5 | +4 % | 41.4 | 39.9 | 37.7 | 36.4 | 0.8, -8.0 | plains |
| pine forests | 27.5 | 28.2 | +3 % | 38.8 | 37.4 | 35.0 | 34.2 | 31.2, -16.9 | pine forests |
| pine forests: running | 26.7 | 27.1 | +1 % | 40.5 | 40.1 | 36.1 | 35.6 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 22.0 | 22.1 | +0 % | 53.8 | 54.0 | 44.1 | 43.9 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 22.1 | 22.2 | +0 % | 55.3 | 55.4 | 44.0 | 43.7 | 13.3, -38.6 | temperate autumn forests |
| marshes | 28.6 | 29.5 | +3 % | 36.9 | 36.1 | 33.6 | 32.6 | 24.6, 13.0 | marshes |
| marshes: running | 28.7 | 29.4 | +2 % | 37.0 | 36.2 | 33.5 | 32.7 | 24.7, 13.0 | marshes |
| wetlands | 26.1 | 26.6 | +2 % | 42.6 | 41.7 | 37.0 | 36.3 | 20.7, 18.4 | wetlands |
| wetlands: running | 27.2 | 27.8 | +2 % | 41.7 | 41.1 | 35.4 | 34.6 | 20.7, 18.5 | wetlands |
| mountains and peaks | 33.5 | 36.9 | +10 % | 31.7 | 28.9 | 28.5 | 25.8 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 34.7 | 36.3 | +5 % | 31.0 | 30.0 | 27.4 | 26.2 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 18.7 | 19.2 | +3 % | 70.5 | 55.7 | 25.2 | 25.4 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 8.3 | 18.6 | +124 % | 195.1 | 56.8 | 35.0 | 26.6 | 61.5, -55.4 | volcanoes |
| coastal regions | 27.9 | 28.2 | +1 % | 38.1 | 37.4 | 34.5 | 34.2 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 27.7 | 28.2 | +2 % | 38.6 | 38.0 | 34.7 | 34.1 | -30.7, -1.2 | coastal regions |
| arctic regions | 26.6 | 27.4 | +3 % | 39.7 | 38.4 | 36.2 | 35.2 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 26.7 | 27.4 | +3 % | 39.8 | 38.4 | 36.2 | 35.2 | 83.9, 19.1 | arctic regions |
| canyons | 30.2 | 30.8 | +2 % | 35.0 | 34.2 | 31.8 | 31.1 | -8.0, -8.7 | canyons |
| canyons: running | 30.6 | 31.0 | +1 % | 34.7 | 34.2 | 31.4 | 31.0 | -8.1, -8.8 | canyons |
| mesas | 30.5 | 30.5 | +0 % | 34.7 | 34.9 | 31.4 | 31.5 | -16.4, 4.6 | mesas |
| mesas: running | 31.0 | 31.1 | +0 % | 35.1 | 35.0 | 30.8 | 30.8 | -16.3, 4.6 | mesas |
| canyon networks | 39.4 | 40.0 | +2 % | 27.2 | 26.3 | 23.9 | 23.6 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both modes: not measured: she was moved 13323 m in a frame | | | | | | | | |
| cold steppes | 27.8 | 28.2 | +1 % | 37.8 | 37.4 | 34.7 | 34.2 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 27.3 | 27.4 | +0 % | 38.8 | 38.7 | 35.3 | 35.1 | 39.9, 34.7 | cold steppes |
| highland moorland | 28.1 | 29.6 | +5 % | 37.4 | 35.5 | 34.2 | 32.6 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 28.6 | 29.4 | +3 % | 41.9 | 36.2 | 33.1 | 32.7 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 26.6 | 26.7 | +0 % | 45.7 | 39.4 | 36.1 | 36.0 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 25.9 | 26.1 | +1 % | 41.9 | 40.8 | 37.1 | 37.1 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 29.6 | 30.1 | +2 % | 36.5 | 36.2 | 32.5 | 32.0 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 28.9 | 29.7 | +3 % | 38.1 | 37.2 | 33.4 | 32.5 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 27.3 | 28.2 | +3 % | 47.1 | 37.6 | 33.3 | 34.1 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 25.9 | 29.0 | +12 % | 51.2 | 36.9 | 31.8 | 33.1 | 61.6, -0.8 | volcanic tundra |
| burned plain | 30.9 | 31.4 | +2 % | 34.1 | 33.3 | 31.1 | 30.5 | 37.5, 0.0 | burned plain |
| burned plain: running | 29.7 | 30.2 | +2 % | 35.9 | 35.1 | 32.4 | 31.8 | 37.5, 0.1 | burned plain |
| geothermal caldera | 26.2 | 26.9 | +3 % | 39.9 | 39.0 | 36.9 | 36.0 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 25.2 | 25.1 | -0 % | 43.1 | 43.7 | 38.3 | 38.6 | 27.9, -43.8 | geothermal caldera |
| glacial | 25.2 | 25.9 | +3 % | 43.7 | 41.9 | 38.1 | 37.0 | 76.3, -35.0 | glacial |
| glacial: running | 26.8 | 28.3 | +6 % | 44.4 | 41.3 | 35.5 | 33.9 | 76.3, -35.1 | glacial |
| taigas | 26.4 | 26.6 | +1 % | 39.9 | 39.7 | 36.6 | 36.3 | 67.6, 20.8 | taigas |
| taigas: running | 25.8 | 26.0 | +1 % | 41.6 | 40.9 | 37.3 | 37.1 | 67.7, 20.9 | taigas |
| rocky coastal | 37.8 | 39.9 | +6 % | 28.3 | 27.0 | 25.1 | 23.9 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 36.4 | 37.8 | +4 % | 29.8 | 28.6 | 26.1 | 25.2 | -22.8, -13.1 | rocky coastal |

Over the 87 places measured in both modes: Immersive Interiors 28.2 FPS on average, Closed Structures 29.3 (+4 %). In the cities' squares and streets alone: 28.5 against 29.0 (+2 %). Inside a home in each city: 28.4 against 34.8 (+22 %).

## DLSS Ultra Performance

Written 2026-12-02 16:39 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Upscaler 5 -Structures immersive -WildsOnly -PlacesFrom <the earlier run>`, `RD/RDList16.cpp`), the editor closed, full screen, in Immersive Interiors (every building whole in the town: the crowded case), drawn by **DLSS Ultra Performance** (the Options page's Upscaler: it draws a third of the screen's width and height and NVIDIA's DLSS makes the full picture; under it Heaven's glass is see-through and no window is covered, the list of 2026-12-01's PR 5), against the same places drawn by **TSR** (the engine's own upscaler, the earlier run's file replayed). Each city's square and a street about 100 m off it at noon and at midnight, each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time. The upscaler of each run is in its groups' line, as the engine's variables read (the choice, DLSS supported, `r.NGX.DLSS.Enable`, `r.ScreenPercentage`, `r.AntiAliasingMethod`, its name); the earlier run predates that field.

### 3840x2160

Measured (DLSS Ultra Performance 2026-12-02 14:45 and TSR 2026-11-30 09:53) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap. TSR: overall quality level -1, screen percentage 0 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3); DLSS Ultra Performance: overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | TSR FPS | DLSS UP FPS | Change | TSR p95 ms | DLSS UP p95 ms | TSR GPU ms | DLSS UP GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.7 | 34.4 | +34 % | 43.1 | 32.5 | 37.6 | 28.1 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 31.4 | 40.8 | +30 % | 33.5 | 25.5 | 30.3 | 23.5 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 24.4 | 33.3 | +36 % | 77.6 | 33.6 | 36.4 | 28.9 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 25.9 | 40.7 | +57 % | 95.7 | 25.6 | 29.9 | 23.5 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 23.0 | 36.9 | +60 % | 94.2 | 31.9 | 34.5 | 25.9 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 17.8 | 33.5 | +88 % | 107.8 | 33.3 | 38.6 | 28.8 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 31.1 | 39.3 | +26 % | 37.9 | 26.6 | 30.6 | 24.4 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 26.2 | 34.7 | +32 % | 41.6 | 31.2 | 36.7 | 27.8 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 32.8 | 40.9 | +25 % | 31.7 | 25.5 | 29.2 | 23.4 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 29.1 | 38.3 | +32 % | 38.7 | 29.9 | 33.0 | 25.0 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 25.2 | 33.1 | +31 % | 44.2 | 33.8 | 38.1 | 29.1 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 26.7 | 35.2 | +32 % | 39.2 | 29.9 | 36.2 | 27.3 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 25.9 | 34.1 | +32 % | 42.3 | 32.4 | 37.2 | 28.2 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 30.9 | 37.9 | +23 % | 33.8 | 27.6 | 31.0 | 25.2 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 27.7 | 37.1 | +34 % | 41.1 | 30.6 | 34.8 | 25.9 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 25.6 | 33.8 | +32 % | 43.1 | 32.8 | 37.7 | 28.5 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 30.2 | 35.4 | +17 % | 34.3 | 29.4 | 31.8 | 27.1 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 26.2 | 35.0 | +34 % | 42.4 | 32.0 | 36.8 | 27.4 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 33.8 | 40.2 | +19 % | 30.8 | 26.0 | 28.2 | 23.8 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 28.4 | 37.9 | +33 % | 39.8 | 30.4 | 33.8 | 25.3 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 24.5 | 30.7 | +25 % | 44.7 | 35.8 | 39.4 | 31.4 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 29.5 | 36.4 | +23 % | 35.3 | 28.7 | 32.6 | 26.3 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 26.1 | 34.2 | +31 % | 41.8 | 31.9 | 36.9 | 28.2 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 32.7 | 38.3 | +17 % | 31.8 | 27.1 | 29.2 | 24.8 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 28.6 | 38.2 | +34 % | 39.4 | 29.8 | 33.5 | 25.1 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 26.9 | 32.9 | +22 % | 42.2 | 35.7 | 35.7 | 29.1 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 31.2 | 40.4 | +29 % | 34.6 | 28.5 | 30.7 | 23.4 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 26.0 | 34.5 | +33 % | 42.1 | 32.7 | 36.9 | 27.7 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 30.6 | 38.9 | +27 % | 34.8 | 28.9 | 31.2 | 24.5 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 21.9 | 36.9 | +68 % | 86.7 | 31.7 | 30.1 | 25.9 | 57.1, -55.5 | volcanoes |
| grasslands | 27.8 | 37.8 | +36 % | 38.9 | 27.8 | 34.5 | 25.4 | 4.5, -0.4 | grasslands |
| grasslands: running | 28.7 | 37.8 | +32 % | 38.0 | 28.0 | 33.3 | 25.3 | 4.4, -0.3 | grasslands |
| meadows | 26.9 | 37.3 | +39 % | 39.8 | 28.4 | 35.8 | 25.8 | 6.4, 5.9 | meadows |
| meadows: running | 30.0 | 40.8 | +36 % | 38.6 | 26.9 | 31.6 | 23.5 | 6.4, 6.0 | meadows |
| farms | 27.0 | 38.3 | +42 % | 40.4 | 27.7 | 35.1 | 25.2 | 1.5, -1.2 | farms |
| farms: running | 27.2 | 37.8 | +39 % | 39.4 | 27.8 | 35.3 | 25.4 | 1.6, -1.1 | farms |
| savannahs | 28.2 | 40.6 | +44 % | 38.3 | 26.2 | 34.1 | 23.6 | -6.8, -17.3 | savannahs |
| savannahs: running | 27.7 | 38.8 | +40 % | 38.7 | 27.7 | 34.8 | 24.7 | -6.6, -17.3 | savannahs |
| hills | 28.0 | 38.3 | +37 % | 38.3 | 27.6 | 34.2 | 25.2 | -9.7, 5.3 | hills |
| hills: running | 30.1 | 40.9 | +36 % | 40.2 | 26.7 | 31.4 | 23.6 | -9.7, 5.3 | hills |
| mountains | 33.2 | 46.0 | +39 % | 39.0 | 23.0 | 28.1 | 20.8 | 10.5, 0.4 | mountains |
| mountains: running | 31.4 | 44.8 | +43 % | 35.4 | 23.9 | 30.5 | 21.4 | 10.5, 0.5 | mountains |
| tundras | 26.6 | 37.0 | +39 % | 40.2 | 28.5 | 36.1 | 25.9 | 59.3, -10.2 | tundras |
| tundras: running | 26.5 | 36.0 | +36 % | 40.6 | 30.3 | 36.3 | 26.2 | 59.4, -10.2 | tundras |
| plains | 27.1 | 36.5 | +35 % | 56.2 | 29.0 | 34.7 | 26.5 | 0.7, -8.0 | plains |
| plains: running | 26.7 | 36.9 | +38 % | 48.8 | 28.8 | 35.5 | 26.2 | 0.8, -8.0 | plains |
| pine forests | 27.6 | 38.1 | +38 % | 39.3 | 27.7 | 34.5 | 25.3 | 31.2, -16.9 | pine forests |
| pine forests: running | 26.7 | 37.0 | +39 % | 41.0 | 29.0 | 36.0 | 26.1 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 21.9 | 31.5 | +44 % | 54.8 | 39.0 | 44.0 | 30.6 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 21.0 | 32.0 | +52 % | 61.6 | 38.9 | 45.8 | 30.2 | 13.3, -38.6 | temperate autumn forests |
| marshes | 27.1 | 40.0 | +48 % | 59.0 | 26.4 | 34.2 | 23.9 | 24.6, 13.0 | marshes |
| marshes: running | 28.4 | 40.1 | +41 % | 51.6 | 26.5 | 33.4 | 23.8 | 24.7, 13.0 | marshes |
| wetlands | 24.5 | 35.4 | +44 % | 42.9 | 29.8 | 39.0 | 27.3 | 20.7, 18.4 | wetlands |
| wetlands: running | 27.2 | 38.4 | +41 % | 42.9 | 29.2 | 35.3 | 25.0 | 20.7, 18.5 | wetlands |
| mountains and peaks | 33.4 | 45.9 | +37 % | 31.9 | 23.2 | 28.6 | 20.9 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 34.4 | 45.8 | +33 % | 31.2 | 23.4 | 27.8 | 20.8 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 19.0 | 18.9 | -1 % | 56.6 | 54.9 | 25.4 | 20.6 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 18.3 | 18.2 | -1 % | 60.3 | 58.1 | 26.6 | 21.2 | 61.5, -55.4 | volcanoes |
| coastal regions | 26.6 | 39.3 | +48 % | 39.8 | 26.9 | 36.3 | 24.4 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 27.6 | 39.2 | +42 % | 39.0 | 27.3 | 35.0 | 24.5 | -30.7, -1.2 | coastal regions |
| arctic regions | 28.6 | 35.8 | +25 % | 37.1 | 29.3 | 33.8 | 26.9 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 27.4 | 35.4 | +29 % | 38.4 | 29.7 | 35.2 | 27.2 | 83.9, 19.1 | arctic regions |
| canyons | 31.5 | 40.9 | +30 % | 33.4 | 25.9 | 30.4 | 23.5 | -8.0, -8.7 | canyons |
| canyons: running | 30.8 | 41.3 | +34 % | 34.5 | 25.8 | 31.2 | 23.3 | -8.1, -8.8 | canyons |
| mesas | 29.9 | 40.8 | +36 % | 35.3 | 25.9 | 32.2 | 23.5 | -16.4, 4.6 | mesas |
| mesas: running | 29.7 | 41.0 | +38 % | 36.2 | 26.4 | 32.4 | 23.3 | -16.3, 4.6 | mesas |
| canyon networks | 38.8 | 50.1 | +29 % | 27.1 | 21.2 | 24.5 | 18.9 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both: not measured: she was moved 13323 m in a frame | | | | | | | | |
| cold steppes | 28.6 | 39.1 | +37 % | 36.9 | 27.1 | 33.7 | 24.6 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 28.2 | 37.6 | +33 % | 37.5 | 28.2 | 34.2 | 25.6 | 39.9, 34.7 | cold steppes |
| highland moorland | 28.6 | 38.5 | +35 % | 36.7 | 27.2 | 33.6 | 24.8 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 29.1 | 38.4 | +32 % | 36.7 | 27.6 | 33.2 | 24.9 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 26.7 | 35.8 | +34 % | 39.4 | 29.4 | 36.2 | 26.9 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 25.6 | 35.1 | +37 % | 41.3 | 30.1 | 37.7 | 27.4 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 29.5 | 40.2 | +36 % | 36.7 | 26.9 | 32.5 | 23.9 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 30.0 | 40.3 | +34 % | 36.5 | 26.9 | 32.1 | 23.9 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 28.1 | 37.5 | +33 % | 37.3 | 28.0 | 34.2 | 25.6 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 28.4 | 38.0 | +34 % | 37.4 | 28.1 | 33.9 | 25.2 | 61.6, -0.8 | volcanic tundra |
| burned plain | 29.0 | 42.3 | +46 % | 36.5 | 25.0 | 33.2 | 22.7 | 37.5, 0.0 | burned plain |
| burned plain: running | 28.0 | 42.0 | +50 % | 38.0 | 25.4 | 34.4 | 22.9 | 37.5, 0.1 | burned plain |
| geothermal caldera | 26.4 | 35.8 | +36 % | 39.7 | 29.2 | 36.8 | 27.0 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 25.1 | 34.1 | +36 % | 43.3 | 32.1 | 38.7 | 28.3 | 27.9, -43.8 | geothermal caldera |
| glacial | 24.1 | 32.5 | +35 % | 45.1 | 33.9 | 40.0 | 29.5 | 76.3, -35.0 | glacial |
| glacial: running | 26.4 | 34.8 | +32 % | 45.0 | 32.9 | 36.4 | 27.6 | 76.3, -35.1 | glacial |
| taigas | 26.5 | 36.2 | +37 % | 39.9 | 29.3 | 36.5 | 26.6 | 67.6, 20.8 | taigas |
| taigas: running | 25.9 | 35.1 | +36 % | 41.1 | 30.7 | 37.4 | 27.4 | 67.7, 20.9 | taigas |
| rocky coastal | 38.3 | 49.2 | +28 % | 27.9 | 21.5 | 24.9 | 19.3 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 37.3 | 48.2 | +29 % | 28.9 | 22.1 | 25.7 | 19.7 | -22.8, -13.1 | rocky coastal |

Over the 87 places measured in both: TSR 27.9 FPS on average, DLSS Ultra Performance 37.6 (+35 %). In the cities' squares and streets alone: 27.8 against 36.2 (+30 %). Inside a home in each city: 26.4 against 37.6 (+42 %).

### 1920x1080

Measured (DLSS Ultra Performance 2026-12-02 15:40 and TSR 2026-11-30 07:58) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap. TSR: overall quality level -1, screen percentage 0 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3); DLSS Ultra Performance: overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | TSR FPS | DLSS UP FPS | Change | TSR p95 ms | DLSS UP p95 ms | TSR GPU ms | DLSS UP GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.0 | 32.4 | +30 % | 45.4 | 35.0 | 38.6 | 29.8 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 31.6 | 39.4 | +25 % | 32.9 | 26.6 | 30.2 | 24.3 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 25.8 | 33.7 | +31 % | 43.3 | 33.0 | 37.4 | 28.5 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 32.7 | 39.8 | +22 % | 31.9 | 26.4 | 29.2 | 24.0 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 27.5 | 34.7 | +26 % | 42.8 | 33.7 | 34.9 | 27.7 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 25.0 | 33.4 | +34 % | 43.9 | 33.3 | 38.7 | 28.8 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 30.0 | 37.5 | +25 % | 34.6 | 27.9 | 32.0 | 25.6 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 26.0 | 32.5 | +25 % | 41.5 | 33.2 | 37.0 | 29.7 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 32.2 | 39.7 | +23 % | 32.3 | 26.5 | 29.7 | 24.1 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 28.5 | 37.4 | +31 % | 39.7 | 30.5 | 33.7 | 25.6 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 25.0 | 32.4 | +30 % | 45.1 | 34.3 | 38.6 | 29.7 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 27.4 | 36.9 | +35 % | 38.1 | 28.3 | 35.1 | 25.9 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 26.7 | 33.6 | +26 % | 41.4 | 32.9 | 36.1 | 28.6 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 32.1 | 39.1 | +22 % | 32.3 | 26.8 | 29.7 | 24.5 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 26.5 | 36.4 | +37 % | 42.9 | 31.3 | 36.4 | 26.4 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 25.8 | 32.0 | +24 % | 43.1 | 34.9 | 37.3 | 30.1 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 30.3 | 38.8 | +28 % | 34.4 | 27.0 | 31.7 | 24.7 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 26.3 | 34.2 | +30 % | 42.1 | 31.9 | 36.6 | 28.2 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 33.4 | 40.8 | +22 % | 31.3 | 25.8 | 28.5 | 23.4 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 28.3 | 37.3 | +32 % | 40.0 | 30.8 | 34.0 | 25.7 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 24.6 | 31.1 | +26 % | 44.7 | 35.7 | 39.1 | 30.9 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 29.7 | 36.4 | +23 % | 35.1 | 28.6 | 32.2 | 26.3 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 26.5 | 32.4 | +22 % | 41.2 | 33.7 | 36.4 | 29.8 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 32.8 | 39.3 | +20 % | 31.5 | 26.7 | 29.2 | 24.3 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 29.6 | 37.4 | +26 % | 38.2 | 30.6 | 32.5 | 25.6 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 27.0 | 32.1 | +19 % | 41.7 | 37.0 | 35.6 | 29.8 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 31.5 | 36.8 | +17 % | 33.3 | 31.4 | 30.4 | 25.8 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 26.8 | 34.9 | +30 % | 41.3 | 32.5 | 35.9 | 27.4 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 29.6 | 38.5 | +30 % | 42.2 | 29.5 | 31.9 | 24.7 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 30.2 | 35.9 | +19 % | 41.8 | 32.5 | 30.3 | 26.6 | 57.1, -55.5 | volcanoes |
| grasslands | 26.1 | 37.4 | +43 % | 40.4 | 28.1 | 37.0 | 25.6 | 4.5, -0.4 | grasslands |
| grasslands: running | 26.7 | 37.4 | +40 % | 39.9 | 28.3 | 36.1 | 25.7 | 4.4, -0.3 | grasslands |
| meadows | 26.5 | 36.6 | +38 % | 40.3 | 29.1 | 36.5 | 26.2 | 6.4, 5.9 | meadows |
| meadows: running | 30.5 | 40.1 | +31 % | 37.2 | 27.4 | 31.6 | 23.9 | 6.4, 6.0 | meadows |
| farms | 28.2 | 37.6 | +33 % | 37.7 | 28.0 | 34.3 | 25.6 | 1.5, -1.2 | farms |
| farms: running | 27.7 | 36.9 | +33 % | 38.4 | 28.6 | 35.0 | 26.0 | 1.6, -1.1 | farms |
| savannahs | 29.3 | 39.2 | +34 % | 36.1 | 27.4 | 32.9 | 24.5 | -6.8, -17.3 | savannahs |
| savannahs: running | 27.7 | 37.5 | +35 % | 39.0 | 28.7 | 34.8 | 25.6 | -6.6, -17.3 | savannahs |
| hills | 27.2 | 37.4 | +38 % | 39.2 | 28.4 | 35.6 | 25.8 | -9.7, 5.3 | hills |
| hills: running | 30.0 | 39.8 | +33 % | 37.6 | 27.6 | 32.1 | 24.2 | -9.7, 5.3 | hills |
| mountains | 33.7 | 44.9 | +33 % | 31.6 | 23.7 | 28.4 | 21.3 | 10.5, 0.4 | mountains |
| mountains: running | 32.7 | 43.6 | +33 % | 33.2 | 24.9 | 29.4 | 22.0 | 10.5, 0.5 | mountains |
| tundras | 28.1 | 35.6 | +27 % | 38.0 | 29.7 | 34.2 | 26.9 | 59.3, -10.2 | tundras |
| tundras: running | 27.6 | 35.0 | +27 % | 38.9 | 30.5 | 34.7 | 26.9 | 59.4, -10.2 | tundras |
| plains | 26.2 | 35.5 | +35 % | 40.3 | 29.8 | 36.9 | 27.2 | 0.7, -8.0 | plains |
| plains: running | 25.6 | 36.0 | +41 % | 41.4 | 29.6 | 37.7 | 26.9 | 0.8, -8.0 | plains |
| pine forests | 27.5 | 36.8 | +34 % | 38.8 | 28.8 | 35.0 | 26.2 | 31.2, -16.9 | pine forests |
| pine forests: running | 26.7 | 35.7 | +34 % | 40.5 | 30.3 | 36.1 | 27.0 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 22.0 | 29.8 | +35 % | 53.8 | 40.3 | 44.1 | 32.3 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 22.1 | 30.0 | +36 % | 55.3 | 41.1 | 44.0 | 32.2 | 13.3, -38.6 | temperate autumn forests |
| marshes | 28.6 | 38.1 | +33 % | 36.9 | 27.9 | 33.6 | 25.1 | 24.6, 13.0 | marshes |
| marshes: running | 28.7 | 38.2 | +33 % | 37.0 | 27.8 | 33.5 | 25.0 | 24.7, 13.0 | marshes |
| wetlands | 26.1 | 34.1 | +31 % | 42.6 | 30.9 | 37.0 | 28.2 | 20.7, 18.4 | wetlands |
| wetlands: running | 27.2 | 37.0 | +36 % | 41.7 | 30.2 | 35.4 | 26.0 | 20.7, 18.5 | wetlands |
| mountains and peaks | 33.5 | 44.4 | +33 % | 31.7 | 24.0 | 28.5 | 21.6 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 34.7 | 44.6 | +29 % | 31.0 | 24.0 | 27.4 | 21.4 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 18.7 | 18.8 | +1 % | 70.5 | 55.3 | 25.2 | 20.9 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 8.3 | 18.0 | +117 % | 195.1 | 60.5 | 35.0 | 21.5 | 61.5, -55.4 | volcanoes |
| coastal regions | 27.9 | 38.1 | +37 % | 38.1 | 27.9 | 34.5 | 25.2 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 27.7 | 37.8 | +36 % | 38.6 | 28.3 | 34.7 | 25.4 | -30.7, -1.2 | coastal regions |
| arctic regions | 26.6 | 34.2 | +29 % | 39.7 | 30.9 | 36.2 | 28.2 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 26.7 | 34.0 | +27 % | 39.8 | 30.9 | 36.2 | 28.3 | 83.9, 19.1 | arctic regions |
| canyons | 30.2 | 40.1 | +33 % | 35.0 | 26.5 | 31.8 | 24.0 | -8.0, -8.7 | canyons |
| canyons: running | 30.6 | 40.5 | +32 % | 34.7 | 26.5 | 31.4 | 23.8 | -8.1, -8.8 | canyons |
| mesas | 30.5 | 39.4 | +29 % | 34.7 | 27.1 | 31.4 | 24.3 | -16.4, 4.6 | mesas |
| mesas: running | 31.0 | 39.8 | +28 % | 35.1 | 27.2 | 30.8 | 24.0 | -16.3, 4.6 | mesas |
| canyon networks | 39.4 | 49.1 | +25 % | 27.2 | 21.7 | 23.9 | 19.4 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both: not measured: she was moved 13323 m in a frame | | | | | | | | |
| cold steppes | 27.8 | 37.6 | +35 % | 37.8 | 28.1 | 34.7 | 25.5 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 27.3 | 36.3 | +33 % | 38.8 | 29.2 | 35.3 | 26.5 | 39.9, 34.7 | cold steppes |
| highland moorland | 28.1 | 38.9 | +38 % | 37.4 | 27.3 | 34.2 | 24.7 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 28.6 | 37.9 | +33 % | 41.9 | 28.1 | 33.1 | 25.3 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 26.6 | 34.7 | +30 % | 45.7 | 30.6 | 36.1 | 27.8 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 25.9 | 34.1 | +32 % | 41.9 | 31.0 | 37.1 | 28.3 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 29.6 | 39.1 | +32 % | 36.5 | 27.6 | 32.5 | 24.6 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 28.9 | 39.3 | +36 % | 38.1 | 27.7 | 33.4 | 24.5 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 27.3 | 36.3 | +33 % | 47.1 | 29.1 | 33.3 | 26.4 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 25.9 | 37.2 | +44 % | 51.2 | 28.8 | 31.8 | 25.8 | 61.6, -0.8 | volcanic tundra |
| burned plain | 30.9 | 41.4 | +34 % | 34.1 | 25.8 | 31.1 | 23.2 | 37.5, 0.0 | burned plain |
| burned plain: running | 29.7 | 40.9 | +38 % | 35.9 | 26.1 | 32.4 | 23.5 | 37.5, 0.1 | burned plain |
| geothermal caldera | 26.2 | 34.6 | +32 % | 39.9 | 30.4 | 36.9 | 27.9 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 25.2 | 33.0 | +31 % | 43.1 | 32.8 | 38.3 | 29.2 | 27.9, -43.8 | geothermal caldera |
| glacial | 25.2 | 31.7 | +26 % | 43.7 | 35.1 | 38.1 | 30.4 | 76.3, -35.0 | glacial |
| glacial: running | 26.8 | 34.2 | +28 % | 44.4 | 34.2 | 35.5 | 28.1 | 76.3, -35.1 | glacial |
| taigas | 26.4 | 34.9 | +32 % | 39.9 | 30.3 | 36.6 | 27.6 | 67.6, 20.8 | taigas |
| taigas: running | 25.8 | 34.0 | +32 % | 41.6 | 31.7 | 37.3 | 28.4 | 67.7, 20.9 | taigas |
| rocky coastal | 37.8 | 48.1 | +27 % | 28.3 | 22.0 | 25.1 | 19.7 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 36.4 | 46.9 | +29 % | 29.8 | 22.8 | 26.1 | 20.2 | -22.8, -13.1 | rocky coastal |

Over the 87 places measured in both: TSR 28.2 FPS on average, DLSS Ultra Performance 36.7 (+31 %). In the cities' squares and streets alone: 28.5 against 35.7 (+25 %). Inside a home in each city: 28.4 against 36.5 (+28 %).


## The squares' crowd (the list of 2026-12-05)
The packaged game of `builds\list24` (Shipping, 2026-12-06), at 3840 x 2160 with the upscaler saved in its settings (DLSS Ultra Performance), on an RTX 3060. It was run three times with the squares' crowd at Low, Medium and High (`perf_mistward.ps1 -Crowd 0|1|2`: 40, 60 and 80 members by day). Each run measured the same places, settled 20 s and measured 15 s each. Below are the cities' squares at noon (`claude_ue5/SourceArt/perf16/perf_LIST24_crowd_<Low|Medium|High>_3840x2160.txt`).

| City | FPS Low / Medium / High | GPU ms Low / Medium / High | Game thread ms Low / Medium / High |
|---|---|---|---|
| Brokenspire | 30.2 / 30.1 / 27.6 | 31.3 / 31.6 / 33.7 | 16.8 / 16.6 / 20.1 |
| Ashenreach | 31.3 / 29.4 / 30.1 | 30.7 / 32.7 / 31.9 | 17.6 / 18.2 / 19.3 |
| Graymourne | 30.1 / 29.3 / 29.4 | 31.7 / 32.6 / 32.4 | 12.7 / 13.3 / 13.2 |
| Vel Morrath | 30.5 / 31.0 / 29.9 | 31.6 / 30.9 / 32.1 | 15.8 / 16.6 / 17.4 |
| Kethrys Spire | 28.5 / 28.0 / 26.9 | 33.4 / 33.7 / 35.4 | 18.4 / 19.3 / 19.9 |
| Heaven | 30.8 / 29.2 / 29.7 | 30.9 / 32.7 / 32.2 | 17.5 / 17.9 / 18.4 |

**Means over the six squares:**

| Crowd | FPS | GPU ms | Game thread ms |
|---|---|---|---|
| Low | 30.2 | 31.6 | 16.5 |
| Medium | 29.5 | 32.4 | 17.0 |
| High | 28.9 | 33.0 | 18.0 |

**The noise:** the same cities' streets have no crowd in sight, and their means read 27.4, 28.5 and 28.1 GPU ms in the three runs, a spread of about 1 ms between runs.

**What the crowd costs:**
- 40 members more (Low to High) cost 1.4 ms of GPU and 1.6 ms of the game thread on average.
- At that rate the 60 members of Medium cost about 2 ms of GPU, inside the plan's bar of 3 ms. This is read from the slope; there is no run with the crowd off, because the game has no "off" on the Crowd line.
- **Not judged:** the slope is near the noise between runs, so the per-member cost is not measured more closely than that.

## Before list 25

Written 2026-12-09 12:36 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

The list of 2026-12-07's profile (`RD/RDList25a.cpp`): each run's heading names its build (a Development package for the GPU's passes, which a Shipping build compiles out), its crowd setting and who was hidden (`perf_mistward.ps1 -Hide`). Under each run's table: its threads and cores, the game thread by system and the GPU by pass, from the same places' `cpu25|` and `gpu25|` lines.

### 3840x2160 (Shipping, crowd Medium)

Measured 2026-12-08 23:10 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_shipping_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.1 | 38.2 | 90.1 | 19.6 | 8.5 | 15.1 | 31.9 | 437 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 29.7 | 52.1 | 61.8 | 15.6 | 8.3 | 10.7 | 25.3 | 445 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 31.5 | 43.0 | 46.6 | 16.4 | 9.1 | 10.9 | 29.9 | 473 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 36.6 | 40.0 | 46.0 | 15.0 | 7.7 | 10.1 | 25.1 | 550 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 30.5 | 42.6 | 48.3 | 17.3 | 10.1 | 10.7 | 25.7 | 458 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 28.5 | 38.5 | 40.9 | 20.9 | 8.0 | 15.0 | 33.8 | 428 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 35.1 | 31.7 | 35.6 | 17.6 | 7.2 | 12.2 | 26.7 | 527 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 28.0 | 39.8 | 41.8 | 15.2 | 6.1 | 9.5 | 34.3 | 420 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 31.5 | 34.3 | 35.6 | 14.0 | 5.9 | 9.6 | 30.1 | 473 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 33.0 | 37.8 | 41.4 | 17.9 | 7.3 | 10.8 | 29.0 | 495 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 29.1 | 38.2 | 40.5 | 12.3 | 6.3 | 10.3 | 33.2 | 437 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 34.6 | 30.9 | 36.0 | 10.6 | 5.6 | 9.4 | 27.8 | 519 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 33.4 | 32.9 | 33.4 | 9.4 | 5.3 | 7.4 | 28.9 | 502 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 40.8 | 25.5 | 26.0 | 8.1 | 4.9 | 7.0 | 23.6 | 613 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 37.4 | 30.3 | 31.0 | 10.0 | 5.3 | 7.8 | 25.7 | 561 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 29.8 | 36.8 | 38.2 | 15.8 | 6.5 | 11.9 | 32.5 | 447 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 35.1 | 34.1 | 43.4 | 14.1 | 6.4 | 10.6 | 26.7 | 527 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 31.4 | 45.2 | 59.1 | 17.3 | 9.5 | 11.5 | 28.9 | 471 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 37.6 | 36.4 | 50.3 | 14.7 | 8.4 | 10.1 | 23.7 | 564 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 39.5 | 27.8 | 29.9 | 14.1 | 6.3 | 10.0 | 24.2 | 594 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 27.6 | 41.2 | 45.8 | 20.2 | 8.6 | 15.1 | 34.9 | 415 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 38.5 | 29.5 | 31.6 | 14.7 | 7.3 | 10.9 | 24.7 | 578 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 33.6 | 32.5 | 33.5 | 14.2 | 6.2 | 8.9 | 28.6 | 505 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 40.1 | 26.5 | 27.6 | 13.1 | 6.3 | 8.8 | 23.8 | 602 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 38.5 | 30.2 | 41.9 | 15.0 | 7.0 | 9.3 | 24.5 | 578 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 29.1 | 39.7 | 41.9 | 17.1 | 6.6 | 12.5 | 33.1 | 437 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 36.0 | 30.0 | 31.0 | 14.2 | 5.4 | 10.3 | 26.6 | 540 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 34.1 | 32.7 | 33.3 | 13.9 | 5.5 | 9.2 | 28.2 | 512 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 38.4 | 27.9 | 29.1 | 13.2 | 5.2 | 9.1 | 25.0 | 576 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 38.1 | 29.2 | 30.5 | 13.9 | 5.7 | 9.3 | 25.1 | 572 | 57.1, -55.5 | volcanoes |
| grasslands | 37.4 | 27.8 | 28.6 | 8.6 | 4.3 | 6.6 | 25.6 | 562 | 4.5, -0.4 | grasslands |
| grasslands: running | 38.3 | 27.5 | 28.4 | 9.3 | 4.4 | 6.6 | 25.0 | 1150 | 4.4, -0.3 (106 m run) | grasslands |
| meadows | 37.1 | 28.3 | 29.0 | 8.8 | 4.4 | 6.3 | 25.8 | 558 | 6.4, 5.9 | meadows |
| meadows: running | 41.1 | 26.6 | 27.5 | 8.7 | 4.3 | 6.1 | 23.3 | 1233 | 6.4, 6.0 (104 m run) | meadows |
| farms | 38.0 | 27.6 | 28.5 | 8.9 | 4.2 | 6.6 | 25.2 | 571 | 1.5, -1.2 | farms |
| farms: running | 37.8 | 27.7 | 28.3 | 9.0 | 4.2 | 6.5 | 25.4 | 1136 | 1.6, -1.1 (106 m run) | farms |
| savannahs | 39.5 | 26.8 | 27.3 | 7.0 | 4.0 | 5.7 | 24.4 | 593 | -6.8, -17.3 | savannahs |
| savannahs: running | 38.3 | 27.9 | 28.9 | 7.3 | 4.2 | 5.9 | 25.1 | 1148 | -6.6, -17.3 (105 m run) | savannahs |
| hills | 38.2 | 27.5 | 28.2 | 7.7 | 4.0 | 5.8 | 25.2 | 573 | -9.7, 5.3 | hills |
| hills: running | 39.9 | 27.4 | 28.5 | 8.2 | 4.2 | 6.0 | 24.2 | 1196 | -9.7, 5.2 (62 m run) | hills |
| mountains | 46.3 | 22.8 | 23.4 | 3.8 | 3.8 | 4.9 | 20.4 | 696 | 10.5, 0.4 | mountains |
| mountains: running | 43.9 | 24.4 | 25.1 | 3.7 | 3.9 | 4.9 | 21.8 | 1318 | 10.5, 0.5 (104 m run) | mountains |
| tundras | 37.1 | 28.5 | 29.7 | 14.7 | 5.1 | 11.0 | 25.9 | 557 | 59.3, -10.2 | tundras |
| tundras: running | 35.6 | 29.5 | 32.2 | 15.6 | 5.6 | 11.2 | 26.9 | 1069 | 59.4, -10.2 (105 m run) | tundras |
| plains | 38.3 | 27.3 | 28.1 | 13.9 | 4.9 | 8.8 | 25.1 | 575 | 0.7, -8.0 | plains |
| plains: running | 42.0 | 26.4 | 27.1 | 14.5 | 5.0 | 8.3 | 22.8 | 1261 | 0.7, -7.9 (74 m run) | plains |
| pine forests | 38.3 | 27.4 | 28.0 | 9.6 | 4.4 | 7.3 | 25.2 | 575 | 31.2, -16.9 | pine forests |
| pine forests: running | 36.9 | 28.8 | 29.4 | 9.8 | 4.7 | 7.2 | 26.2 | 1107 | 31.3, -17.0 (105 m run) | pine forests |
| temperate autumn forests | 31.8 | 38.5 | 39.8 | 10.8 | 4.8 | 8.1 | 30.4 | 478 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 32.1 | 38.6 | 39.8 | 12.2 | 4.9 | 8.5 | 30.1 | 965 | 13.3, -38.6 (106 m run) | temperate autumn forests |
| marshes | 39.5 | 26.7 | 27.5 | 6.9 | 4.2 | 7.0 | 24.1 | 593 | 24.6, 13.0 | marshes |
| marshes: running | 38.9 | 27.1 | 28.0 | 7.2 | 4.3 | 6.9 | 24.5 | 1167 | 24.7, 13.0 (90 m run) | marshes |
| wetlands | 36.1 | 30.0 | 30.5 | 8.1 | 4.3 | 7.0 | 26.6 | 543 | 20.7, 18.4 | wetlands |
| wetlands: running | 37.7 | 29.5 | 30.9 | 8.2 | 4.5 | 7.1 | 25.5 | 1132 | 20.7, 18.5 (90 m run) | wetlands |
| mountains and peaks | 45.3 | 23.2 | 23.9 | 3.5 | 3.9 | 5.4 | 21.1 | 680 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 45.5 | 23.3 | 24.0 | 3.8 | 4.0 | 5.4 | 20.8 | 1367 | -15.1, -17.8 (71 m run) | mountains and peaks |
| volcanoes | 19.5 | 54.4 | 58.6 | 20.4 | 11.2 | 12.2 | 20.6 | 300 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 19.1 | 56.0 | 61.9 | 21.2 | 10.1 | 12.5 | 21.2 | 575 | 61.5, -55.4 (106 m run) | volcanoes |
| coastal regions | 38.9 | 27.1 | 27.6 | 5.7 | 4.0 | 6.1 | 24.5 | 584 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 39.2 | 27.3 | 28.2 | 5.8 | 4.3 | 6.1 | 24.3 | 1177 | -30.7, -1.2 (105 m run) | coastal regions |
| arctic regions | 35.7 | 29.2 | 29.7 | 7.0 | 4.0 | 7.3 | 27.0 | 536 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 35.6 | 29.3 | 30.1 | 6.8 | 3.9 | 7.2 | 27.2 | 1067 | 83.9, 19.1 (105 m run) | arctic regions |
| canyons | 41.7 | 25.3 | 25.9 | 12.9 | 4.7 | 7.9 | 23.1 | 626 | -8.0, -8.7 | canyons |
| canyons: running | 42.0 | 25.1 | 25.7 | 13.6 | 4.9 | 7.8 | 22.9 | 1261 | -8.1, -8.8 (106 m run) | canyons |
| mesas | 41.5 | 25.3 | 25.9 | 12.6 | 4.8 | 7.6 | 23.0 | 623 | -16.4, 4.6 | mesas |
| mesas: running | 41.9 | 25.5 | 26.5 | 13.0 | 4.8 | 8.1 | 22.8 | 1256 | -16.3, 4.6 (104 m run) | mesas |
| canyon networks | 49.9 | 21.0 | 21.5 | 11.4 | 4.4 | 6.4 | 19.1 | 749 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 37.5 | 27.8 | 28.7 | 8.1 | 4.3 | 7.8 | 25.6 | 563 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 37.2 | 28.2 | 28.9 | 8.0 | 4.3 | 7.4 | 25.8 | 1118 | 39.9, 34.7 (106 m run) | cold steppes |
| highland moorland | 38.8 | 26.8 | 27.7 | 9.5 | 4.4 | 8.5 | 24.6 | 583 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 38.8 | 27.2 | 28.0 | 10.2 | 4.7 | 8.7 | 24.7 | 1163 | 26.7, 19.3 (105 m run) | highland moorland |
| boreal pine forest | 35.7 | 29.2 | 29.8 | 10.0 | 4.6 | 7.3 | 27.0 | 537 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 35.2 | 29.9 | 30.6 | 10.0 | 4.6 | 7.2 | 27.4 | 1057 | 52.5, -23.5 (105 m run) | boreal pine forest |
| temperate aspen | 40.7 | 26.3 | 27.1 | 8.4 | 4.5 | 6.8 | 23.6 | 611 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 40.3 | 26.8 | 27.8 | 8.5 | 4.6 | 7.0 | 23.8 | 1211 | 31.3, -10.2 (105 m run) | temperate aspen |
| volcanic tundra | 37.8 | 27.7 | 28.8 | 15.3 | 5.7 | 10.6 | 25.5 | 567 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 38.2 | 28.0 | 29.7 | 15.9 | 6.5 | 10.6 | 25.0 | 1148 | 61.6, -0.8 (101 m run) | volcanic tundra |
| burned plain | 42.6 | 24.7 | 25.6 | 8.4 | 4.5 | 6.9 | 22.4 | 640 | 37.5, 0.0 | burned plain |
| burned plain: running | 41.6 | 25.3 | 26.0 | 8.3 | 4.5 | 6.8 | 23.1 | 1249 | 37.5, 0.1 (106 m run) | burned plain |
| geothermal caldera | 35.2 | 29.6 | 30.1 | 9.8 | 4.5 | 8.6 | 27.6 | 528 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 33.3 | 32.2 | 32.9 | 10.3 | 4.7 | 8.5 | 29.1 | 1000 | 27.9, -43.8 (105 m run) | geothermal caldera |
| glacial | 27.0 | 40.0 | 41.5 | 17.4 | 7.0 | 12.7 | 35.9 | 406 | 76.3, -35.0 | glacial |
| glacial: running | 29.1 | 40.1 | 42.1 | 17.1 | 7.4 | 11.9 | 33.1 | 873 | 76.3, -35.1 (22 m run) | glacial |
| taigas | 36.0 | 29.1 | 29.9 | 9.3 | 4.4 | 8.0 | 26.8 | 541 | 67.6, 20.8 | taigas |
| taigas: running | 35.1 | 30.3 | 32.6 | 10.0 | 4.5 | 8.0 | 27.6 | 1054 | 67.7, 20.9 (106 m run) | taigas |
| rocky coastal | 49.0 | 21.4 | 21.9 | 6.1 | 3.9 | 6.0 | 19.3 | 736 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 47.6 | 22.2 | 22.9 | 6.2 | 4.0 | 6.0 | 19.9 | 1427 | -22.8, -13.1 (105 m run) | rocky coastal |
| mistward_castle: first hall | 47.6 | 22.1 | 22.7 | 3.7 | 3.7 | 5.5 | 20.0 | 715 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 47.7 | 21.8 | 22.3 | 2.7 | 2.8 | 4.4 | 20.1 | 715 | 0.0, 0.0 | - |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 19.6 | 8.5 | 15.1 | 31.9 | 51 | 24 | 72 | 20 | 22 | 55 | 6.46 | 8 | 100 | 100-100 | 0 |
| Brokenspire: square, midnight | 15.6 | 8.3 | 10.7 | 25.3 | 42 | 19 | 58 | 20 | 14 | 42 | 4.80 | 9 | 100 | 100-100 | 0 |
| Brokenspire: street, noon | 16.4 | 9.1 | 10.9 | 29.9 | 49 | 21 | 70 | 20 | 16 | 40 | 4.68 | 11 | 100 | 100-100 | 0 |
| Brokenspire: street, midnight | 15.0 | 7.7 | 10.1 | 25.1 | 48 | 21 | 72 | 20 | 15 | 41 | 4.71 | 10 | 100 | 100-100 | 0 |
| Brokenspire: inside a home, noon | 17.3 | 10.1 | 10.7 | 25.7 | 48 | 21 | 62 | 20 | 16 | 43 | 4.97 | 10 | 100 | 100-100 | 0 |
| Ashenreach: square, noon | 20.9 | 8.0 | 15.0 | 33.8 | 56 | 22 | 70 | 20 | 23 | 55 | 7.26 | 8 | 85 | 76-96 | 6 |
| Ashenreach: square, midnight | 17.6 | 7.2 | 12.2 | 26.7 | 59 | 22 | 74 | 20 | 23 | 56 | 6.21 | 10 | 76 | 63-91 | 9 |
| Ashenreach: street, noon | 15.2 | 6.1 | 9.5 | 34.3 | 40 | 16 | 55 | 20 | 13 | 35 | 3.75 | 11 | 47 | 37-59 | 7 |
| Ashenreach: street, midnight | 14.0 | 5.9 | 9.6 | 30.1 | 42 | 16 | 53 | 20 | 14 | 36 | 3.93 | 11 | 49 | 40-68 | 8 |
| Ashenreach: inside a home, noon | 17.8 | 7.3 | 10.8 | 29.0 | 56 | 20 | 70 | 20 | 22 | 54 | 6.03 | 9 | 68 | 61-81 | 6 |
| Graymourne: square, noon | 12.4 | 6.3 | 10.3 | 33.2 | 36 | 18 | 61 | 20 | 20 | 45 | 5.24 | 7 | 52 | 40-68 | 9 |
| Graymourne: square, midnight | 10.6 | 5.6 | 9.4 | 27.8 | 37 | 18 | 62 | 20 | 20 | 45 | 5.22 | 7 | 50 | 36-67 | 9 |
| Graymourne: street, noon | 9.4 | 5.3 | 7.4 | 28.9 | 31 | 15 | 53 | 20 | 15 | 35 | 4.14 | 7 | 44 | 39-56 | 6 |
| Graymourne: street, midnight | 8.1 | 4.9 | 7.0 | 23.6 | 32 | 19 | 62 | 20 | 15 | 37 | 4.30 | 8 | 46 | 37-62 | 8 |
| Graymourne: inside a home, noon | 10.0 | 5.3 | 7.8 | 25.7 | 36 | 18 | 60 | 20 | 20 | 44 | 5.22 | 7 | 51 | 40-67 | 9 |
| Vel Morrath: square, noon | 15.8 | 6.5 | 11.9 | 32.5 | 46 | 20 | 66 | 20 | 23 | 55 | 6.02 | 8 | 59 | 43-76 | 10 |
| Vel Morrath: square, midnight | 14.1 | 6.4 | 10.6 | 26.7 | 47 | 19 | 63 | 20 | 20 | 51 | 5.33 | 9 | 70 | 62-82 | 6 |
| Vel Morrath: street, noon | 17.3 | 9.5 | 11.5 | 28.9 | 53 | 23 | 67 | 20 | 18 | 48 | 5.13 | 10 | 94 | 91-96 | 2 |
| Vel Morrath: street, midnight | 14.7 | 8.4 | 10.1 | 23.7 | 50 | 23 | 70 | 20 | 19 | 48 | 5.20 | 10 | 94 | 92-96 | 1 |
| Vel Morrath: inside a home, noon | 14.1 | 6.3 | 10.0 | 24.2 | 56 | 24 | 78 | 20 | 24 | 58 | 6.57 | 8 | 65 | 48-81 | 9 |
| Kethrys Spire: square, noon | 20.2 | 8.6 | 15.1 | 34.9 | 55 | 22 | 73 | 20 | 27 | 67 | 7.06 | 8 | 75 | 63-85 | 6 |
| Kethrys Spire: square, midnight | 14.7 | 7.3 | 10.9 | 24.7 | 53 | 23 | 75 | 20 | 26 | 64 | 6.83 | 8 | 70 | 56-82 | 7 |
| Kethrys Spire: street, noon | 14.2 | 6.2 | 8.9 | 28.6 | 47 | 19 | 62 | 20 | 21 | 49 | 5.52 | 9 | 56 | 43-72 | 9 |
| Kethrys Spire: street, midnight | 13.1 | 6.3 | 8.8 | 23.8 | 54 | 22 | 72 | 20 | 20 | 53 | 5.60 | 10 | 70 | 60-80 | 6 |
| Kethrys Spire: inside a home, noon | 15.0 | 7.0 | 9.3 | 24.5 | 55 | 26 | 74 | 20 | 24 | 57 | 6.42 | 9 | 78 | 69-86 | 5 |
| Heaven: square, noon | 17.2 | 6.6 | 12.5 | 33.1 | 46 | 18 | 70 | 20 | 27 | 56 | 6.83 | 7 | 74 | 64-83 | 6 |
| Heaven: square, midnight | 14.3 | 5.4 | 10.3 | 26.6 | 50 | 16 | 66 | 20 | 27 | 57 | 6.86 | 7 | 68 | 53-82 | 9 |
| Heaven: street, noon | 13.9 | 5.5 | 9.2 | 28.2 | 47 | 17 | 65 | 20 | 27 | 58 | 6.70 | 7 | 65 | 48-78 | 9 |
| Heaven: street, midnight | 13.2 | 5.2 | 9.1 | 25.0 | 47 | 16 | 65 | 20 | 30 | 62 | 7.28 | 6 | 69 | 50-84 | 10 |
| Heaven: inside a home, noon | 13.9 | 5.7 | 9.3 | 25.1 | 50 | 20 | 67 | 20 | 31 | 66 | 7.59 | 7 | 70 | 51-83 | 9 |
| grasslands | 8.6 | 4.3 | 6.6 | 25.6 | 33 | 15 | 49 | 20 | 9 | 27 | 2.78 | 12 | 31 | 21-47 | 8 |
| grasslands: running | 9.4 | 4.4 | 6.6 | 25.0 | 36 | 15 | 52 | 20 | 10 | 30 | 3.07 | 12 | 32 | 20-48 | 9 |
| meadows | 8.8 | 4.4 | 6.3 | 25.8 | 33 | 14 | 46 | 20 | 9 | 27 | 2.74 | 12 | 30 | 21-46 | 8 |
| meadows: running | 8.7 | 4.3 | 6.1 | 23.3 | 35 | 16 | 54 | 20 | 9 | 31 | 3.00 | 12 | 31 | 22-47 | 8 |
| farms | 8.9 | 4.2 | 6.6 | 25.2 | 33 | 14 | 50 | 20 | 9 | 27 | 2.83 | 12 | 30 | 20-45 | 7 |
| farms: running | 9.0 | 4.2 | 6.5 | 25.4 | 34 | 15 | 50 | 20 | 9 | 29 | 2.98 | 11 | 31 | 20-47 | 9 |
| savannahs | 7.0 | 4.0 | 5.7 | 24.4 | 28 | 15 | 45 | 20 | 7 | 23 | 2.29 | 12 | 25 | 17-38 | 7 |
| savannahs: running | 7.3 | 4.2 | 5.9 | 25.2 | 28 | 14 | 48 | 20 | 7 | 25 | 2.45 | 11 | 27 | 19-42 | 8 |
| hills | 7.6 | 4.0 | 5.8 | 25.2 | 29 | 15 | 46 | 20 | 7 | 25 | 2.42 | 12 | 26 | 18-40 | 7 |
| hills: running | 8.2 | 4.2 | 6.0 | 24.2 | 33 | 15 | 49 | 20 | 8 | 28 | 2.76 | 12 | 30 | 20-47 | 9 |
| mountains | 3.8 | 3.8 | 4.9 | 20.4 | 18 | 16 | 51 | 20 | 7 | 23 | 2.37 | 8 | 28 | 20-40 | 7 |
| mountains: running | 3.7 | 3.9 | 4.9 | 21.8 | 16 | 15 | 51 | 20 | 8 | 23 | 2.41 | 7 | 26 | 18-34 | 6 |
| tundras | 14.7 | 5.1 | 11.0 | 25.9 | 52 | 16 | 68 | 20 | 30 | 67 | 7.40 | 7 | 75 | 63-90 | 9 |
| tundras: running | 15.6 | 5.6 | 11.2 | 26.9 | 54 | 17 | 68 | 20 | 30 | 67 | 7.49 | 7 | 70 | 53-90 | 12 |
| plains | 13.9 | 4.9 | 8.8 | 25.1 | 53 | 17 | 61 | 20 | 10 | 32 | 3.35 | 16 | 35 | 19-63 | 15 |
| plains: running | 14.5 | 5.0 | 8.3 | 22.8 | 61 | 18 | 66 | 20 | 12 | 40 | 4.02 | 15 | 40 | 21-73 | 18 |
| pine forests | 9.6 | 4.4 | 7.3 | 25.2 | 36 | 14 | 55 | 20 | 8 | 25 | 2.70 | 13 | 29 | 16-51 | 12 |
| pine forests: running | 9.8 | 4.7 | 7.2 | 26.2 | 36 | 16 | 53 | 20 | 8 | 27 | 2.79 | 13 | 31 | 15-53 | 13 |
| temperate autumn forests | 10.9 | 4.8 | 8.1 | 30.4 | 33 | 14 | 48 | 20 | 11 | 30 | 3.11 | 11 | 32 | 18-54 | 12 |
| temperate autumn forests: running | 12.2 | 4.9 | 8.5 | 30.1 | 39 | 14 | 52 | 20 | 10 | 30 | 3.18 | 12 | 34 | 19-57 | 13 |
| marshes | 6.9 | 4.2 | 7.0 | 24.1 | 27 | 16 | 55 | 20 | 11 | 29 | 3.23 | 8 | 35 | 23-55 | 11 |
| marshes: running | 7.2 | 4.3 | 6.9 | 24.5 | 28 | 16 | 57 | 20 | 12 | 30 | 3.39 | 8 | 35 | 23-54 | 10 |
| wetlands | 8.1 | 4.3 | 7.0 | 26.7 | 29 | 14 | 50 | 20 | 10 | 28 | 2.98 | 10 | 32 | 20-49 | 10 |
| wetlands: running | 8.2 | 4.5 | 7.1 | 25.5 | 31 | 15 | 51 | 20 | 11 | 30 | 3.19 | 10 | 33 | 20-54 | 11 |
| mountains and peaks | 3.5 | 3.9 | 5.4 | 21.1 | 16 | 15 | 54 | 20 | 8 | 23 | 2.44 | 7 | 28 | 17-44 | 10 |
| mountains and peaks: running | 3.8 | 4.1 | 5.4 | 20.8 | 17 | 16 | 54 | 20 | 8 | 25 | 2.56 | 7 | 31 | 17-49 | 12 |
| volcanoes | 20.4 | 11.2 | 12.2 | 20.6 | 38 | 11 | 37 | 20 | 38 | 84 | 8.45 | 4 | 83 | 72-96 | 8 |
| volcanoes: running | 21.2 | 10.1 | 12.5 | 21.2 | 39 | 12 | 38 | 20 | 38 | 84 | 8.51 | 5 | 79 | 60-95 | 11 |
| coastal regions | 5.7 | 4.0 | 6.1 | 24.5 | 21 | 13 | 48 | 20 | 7 | 22 | 2.31 | 9 | 33 | 16-54 | 13 |
| coastal regions: running | 5.8 | 4.3 | 6.1 | 24.3 | 22 | 16 | 52 | 20 | 8 | 24 | 2.46 | 9 | 35 | 19-54 | 12 |
| arctic regions | 7.0 | 4.0 | 7.3 | 27.0 | 26 | 13 | 46 | 20 | 6 | 22 | 2.14 | 12 | 30 | 16-48 | 12 |
| arctic regions: running | 6.8 | 3.9 | 7.2 | 27.2 | 24 | 12 | 45 | 20 | 6 | 20 | 2.05 | 12 | 25 | 12-43 | 11 |
| canyons | 12.9 | 4.7 | 7.9 | 23.1 | 52 | 18 | 62 | 20 | 9 | 31 | 3.23 | 16 | 35 | 17-66 | 16 |
| canyons: running | 13.6 | 4.9 | 7.8 | 22.9 | 58 | 17 | 64 | 20 | 9 | 34 | 3.28 | 18 | 39 | 20-68 | 16 |
| mesas | 12.6 | 4.8 | 7.6 | 23.0 | 52 | 17 | 58 | 20 | 9 | 32 | 3.18 | 16 | 36 | 19-65 | 15 |
| mesas: running | 13.0 | 4.9 | 8.1 | 22.8 | 53 | 19 | 61 | 20 | 10 | 32 | 3.33 | 16 | 38 | 18-69 | 17 |
| canyon networks | 11.4 | 4.4 | 6.4 | 19.1 | 56 | 20 | 62 | 20 | 10 | 35 | 3.37 | 17 | 37 | 18-68 | 17 |
| cold steppes | 8.0 | 4.3 | 7.8 | 25.6 | 30 | 14 | 55 | 20 | 11 | 30 | 3.30 | 9 | 36 | 22-54 | 11 |
| cold steppes: running | 8.0 | 4.3 | 7.4 | 25.8 | 30 | 15 | 54 | 20 | 11 | 29 | 3.16 | 10 | 34 | 20-52 | 10 |
| highland moorland | 9.5 | 4.4 | 8.5 | 24.6 | 37 | 14 | 61 | 20 | 13 | 35 | 3.84 | 10 | 41 | 26-64 | 12 |
| highland moorland: running | 10.2 | 4.7 | 8.7 | 24.7 | 40 | 16 | 60 | 20 | 14 | 38 | 4.10 | 10 | 41 | 24-65 | 14 |
| boreal pine forest | 10.0 | 4.6 | 7.4 | 27.0 | 35 | 16 | 52 | 20 | 14 | 36 | 3.82 | 9 | 40 | 24-62 | 13 |
| boreal pine forest: running | 10.0 | 4.6 | 7.2 | 27.4 | 35 | 15 | 47 | 20 | 13 | 34 | 3.60 | 10 | 36 | 22-58 | 12 |
| temperate aspen | 8.4 | 4.5 | 6.8 | 23.6 | 35 | 17 | 59 | 20 | 9 | 29 | 2.96 | 12 | 38 | 22-62 | 14 |
| temperate aspen: running | 8.5 | 4.6 | 7.0 | 23.8 | 35 | 17 | 59 | 20 | 9 | 30 | 3.09 | 11 | 40 | 24-60 | 13 |
| volcanic tundra | 15.3 | 5.6 | 10.6 | 25.5 | 56 | 19 | 68 | 20 | 29 | 68 | 7.31 | 8 | 75 | 60-91 | 10 |
| volcanic tundra: running | 15.9 | 6.5 | 10.6 | 25.0 | 59 | 21 | 71 | 20 | 29 | 69 | 7.36 | 8 | 77 | 64-91 | 9 |
| burned plain | 8.4 | 4.5 | 6.9 | 22.4 | 38 | 16 | 53 | 20 | 8 | 26 | 2.64 | 14 | 37 | 20-64 | 14 |
| burned plain: running | 8.3 | 4.5 | 6.8 | 23.1 | 35 | 17 | 60 | 20 | 8 | 29 | 2.88 | 12 | 35 | 20-54 | 12 |
| geothermal caldera | 9.8 | 4.5 | 8.6 | 27.6 | 34 | 16 | 55 | 20 | 10 | 30 | 3.14 | 11 | 36 | 22-58 | 12 |
| geothermal caldera: running | 10.3 | 4.7 | 8.5 | 29.1 | 35 | 16 | 52 | 20 | 10 | 30 | 3.01 | 12 | 35 | 22-56 | 12 |
| glacial | 17.4 | 7.0 | 12.7 | 35.8 | 46 | 17 | 63 | 20 | 23 | 52 | 5.90 | 8 | 62 | 49-79 | 10 |
| glacial: running | 17.1 | 7.4 | 11.9 | 33.1 | 49 | 20 | 63 | 20 | 24 | 54 | 6.15 | 8 | 60 | 46-78 | 10 |
| taigas | 9.3 | 4.4 | 8.0 | 26.8 | 34 | 15 | 55 | 20 | 13 | 33 | 3.62 | 9 | 39 | 26-57 | 11 |
| taigas: running | 10.0 | 4.5 | 8.0 | 27.6 | 35 | 14 | 51 | 20 | 13 | 33 | 3.59 | 10 | 39 | 24-60 | 12 |
| rocky coastal | 6.1 | 3.9 | 6.0 | 19.3 | 30 | 18 | 59 | 20 | 9 | 28 | 2.87 | 11 | 34 | 21-54 | 11 |
| rocky coastal: running | 6.2 | 4.0 | 6.0 | 19.9 | 29 | 18 | 55 | 20 | 8 | 26 | 2.79 | 10 | 32 | 20-51 | 11 |
| mistward_castle: first hall | 3.7 | 3.7 | 5.5 | 20.0 | 17 | 16 | 58 | 16 | 11 | 26 | 2.74 | 6 | 31 | 20-48 | 8 |
| heaven_fortress: first hall | 2.7 | 2.8 | 4.4 | 20.1 | 14 | 13 | 43 | 16 | 9 | 19 | 2.10 | 7 | 24 | 16-37 | 6 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.01 | 0.24 | 0.60 | 0.16 | 0.03 | 0.00 | 0.07 | 0.08 | 0.62 | 0.00 | 0.00 | - |
| Brokenspire: square, midnight | 0.69 | 0.23 | 0.28 | 0.02 | 0.02 | 0.00 | 0.02 | 0.08 | 0.35 | 0.00 | 0.00 | - |
| Brokenspire: street, noon | 0.83 | 0.23 | 0.42 | 0.21 | 0.05 | 0.00 | 0.09 | 0.07 | 0.63 | 0.00 | 0.00 | - |
| Brokenspire: street, midnight | 0.52 | 0.22 | 0.15 | 0.01 | 0.04 | 0.00 | 0.02 | 0.07 | 0.30 | 0.00 | 0.00 | - |
| Brokenspire: inside a home, noon | 0.91 | 0.25 | 0.47 | 0.19 | 0.06 | 0.00 | 0.07 | 0.09 | 0.84 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 1.06 | 0.19 | 0.70 | 0.33 | 0.03 | 0.00 | 0.09 | 0.08 | 0.69 | 0.00 | 0.00 | - |
| Ashenreach: square, midnight | 0.55 | 0.17 | 0.23 | 0.02 | 0.02 | 0.00 | 0.01 | 0.07 | 0.38 | 0.00 | 0.00 | - |
| Ashenreach: street, noon | 0.90 | 0.20 | 0.56 | 0.37 | 0.04 | 0.00 | 0.06 | 0.07 | 0.65 | 0.00 | 0.00 | - |
| Ashenreach: street, midnight | 0.51 | 0.17 | 0.21 | 0.03 | 0.03 | 0.00 | 0.02 | 0.07 | 0.20 | 0.00 | 0.00 | - |
| Ashenreach: inside a home, noon | 1.32 | 0.19 | 0.94 | 0.62 | 0.03 | 0.00 | 0.05 | 0.08 | 0.72 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 0.84 | 0.21 | 0.45 | 0.06 | 0.03 | 0.00 | 0.07 | 0.09 | 0.71 | 0.00 | 0.00 | - |
| Graymourne: square, midnight | 0.53 | 0.16 | 0.21 | 0.02 | 0.01 | 0.00 | 0.01 | 0.08 | 0.40 | 0.00 | 0.00 | - |
| Graymourne: street, noon | 0.57 | 0.20 | 0.22 | 0.05 | 0.04 | 0.00 | 0.06 | 0.07 | 0.77 | 0.00 | 0.00 | - |
| Graymourne: street, midnight | 0.46 | 0.19 | 0.14 | 0.02 | 0.02 | 0.00 | 0.02 | 0.06 | 0.28 | 0.00 | 0.00 | - |
| Graymourne: inside a home, noon | 0.58 | 0.18 | 0.25 | 0.04 | 0.02 | 0.00 | 0.06 | 0.07 | 0.76 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.75 | 0.18 | 0.42 | 0.09 | 0.02 | 0.00 | 0.06 | 0.08 | 0.68 | 0.00 | 0.00 | - |
| Vel Morrath: square, midnight | 0.59 | 0.17 | 0.28 | 0.03 | 0.01 | 0.00 | 0.02 | 0.07 | 0.40 | 0.00 | 0.00 | - |
| Vel Morrath: street, noon | 1.22 | 0.24 | 0.79 | 0.50 | 0.06 | 0.00 | 0.05 | 0.09 | 0.99 | 0.00 | 0.00 | - |
| Vel Morrath: street, midnight | 0.64 | 0.22 | 0.27 | 0.04 | 0.03 | 0.00 | 0.02 | 0.07 | 0.32 | 0.00 | 0.00 | - |
| Vel Morrath: inside a home, noon | 0.70 | 0.18 | 0.38 | 0.21 | 0.02 | 0.00 | 0.07 | 0.07 | 0.67 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 0.96 | 0.24 | 0.55 | 0.16 | 0.03 | 0.00 | 0.10 | 0.08 | 0.92 | 0.00 | 0.00 | - |
| Kethrys Spire: square, midnight | 0.51 | 0.18 | 0.20 | 0.02 | 0.01 | 0.00 | 0.03 | 0.06 | 0.32 | 0.00 | 0.00 | - |
| Kethrys Spire: street, noon | 0.96 | 0.18 | 0.65 | 0.49 | 0.03 | 0.00 | 0.04 | 0.06 | 0.74 | 0.00 | 0.00 | - |
| Kethrys Spire: street, midnight | 0.46 | 0.20 | 0.12 | 0.02 | 0.02 | 0.00 | 0.02 | 0.06 | 0.27 | 0.00 | 0.00 | - |
| Kethrys Spire: inside a home, noon | 0.95 | 0.19 | 0.61 | 0.41 | 0.03 | 0.00 | 0.06 | 0.06 | 0.71 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.22 | 0.69 | 0.32 | 0.04 | 0.02 | 0.00 | 0.06 | 0.07 | 0.73 | 0.17 | 0.00 | - |
| Heaven: square, midnight | 0.80 | 0.52 | 0.16 | 0.01 | 0.01 | 0.00 | 0.02 | 0.06 | 0.26 | 0.46 | 0.00 | - |
| Heaven: street, noon | 0.74 | 0.39 | 0.20 | 0.07 | 0.02 | 0.00 | 0.03 | 0.06 | 0.59 | 0.11 | 0.00 | - |
| Heaven: street, midnight | 0.55 | 0.36 | 0.06 | 0.01 | 0.01 | 0.00 | 0.01 | 0.06 | 0.26 | 0.47 | 0.00 | - |
| Heaven: inside a home, noon | 0.84 | 0.48 | 0.21 | 0.06 | 0.02 | 0.00 | 0.04 | 0.06 | 0.59 | 0.16 | 0.00 | - |
| grasslands | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| grasslands: running | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows: running | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs | 0.13 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills: running | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains: running | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras: running | 0.23 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| plains | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.29 | 0.00 | 0.00 | - |
| plains: running | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.21 | 0.00 | 0.00 | - |
| pine forests | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| pine forests: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests: running | 0.37 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| marshes | 0.16 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| marshes: running | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks: running | 0.17 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.14 | 0.00 | 0.00 | - |
| volcanoes | 0.18 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanoes: running | 0.36 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions: running | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons | 0.13 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas: running | 0.17 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyon networks | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland: running | 0.19 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| boreal pine forest | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| boreal pine forest: running | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate aspen | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate aspen: running | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra: running | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera: running | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| glacial | 0.89 | 0.22 | 0.50 | 0.16 | 0.02 | 0.00 | 0.08 | 0.08 | 0.89 | 0.00 | 0.00 | - |
| glacial: running | 0.92 | 0.21 | 0.51 | 0.23 | 0.03 | 0.00 | 0.07 | 0.07 | 0.88 | 0.00 | 0.00 | - |
| taigas | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| taigas: running | 0.21 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal | 0.16 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal: running | 0.17 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mistward_castle: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| heaven_fortress: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.9 | - | - | - | - | - | - | - | - | - | - | - | 1570 | 6850 | 107 / 626 |
| Brokenspire: square, midnight | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 1597 | 4114 | 59 / 548 |
| Brokenspire: street, noon | 29.9 | - | - | - | - | - | - | - | - | - | - | - | 1925 | 6852 | 95 / 640 |
| Brokenspire: street, midnight | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 2018 | 4729 | 69 / 599 |
| Brokenspire: inside a home, noon | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 726 | 1383 | 50 / 668 |
| Ashenreach: square, noon | 33.8 | - | - | - | - | - | - | - | - | - | - | - | 1691 | 8578 | 151 / 659 |
| Ashenreach: square, midnight | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 1432 | 4296 | 72 / 603 |
| Ashenreach: street, noon | 34.3 | - | - | - | - | - | - | - | - | - | - | - | 878 | 3564 | 25 / 663 |
| Ashenreach: street, midnight | 30.1 | - | - | - | - | - | - | - | - | - | - | - | 1255 | 3657 | 24 / 626 |
| Ashenreach: inside a home, noon | 29.0 | - | - | - | - | - | - | - | - | - | - | - | 910 | 1290 | 47 / 681 |
| Graymourne: square, noon | 33.2 | - | - | - | - | - | - | - | - | - | - | - | 1416 | 6903 | 109 / 562 |
| Graymourne: square, midnight | 27.8 | - | - | - | - | - | - | - | - | - | - | - | 1577 | 6449 | 87 / 497 |
| Graymourne: street, noon | 28.9 | - | - | - | - | - | - | - | - | - | - | - | 861 | 5014 | 19 / 554 |
| Graymourne: street, midnight | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 1202 | 4896 | 18 / 511 |
| Graymourne: inside a home, noon | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 706 | 1386 | 35 / 560 |
| Vel Morrath: square, noon | 32.5 | - | - | - | - | - | - | - | - | - | - | - | 1280 | 6505 | 123 / 699 |
| Vel Morrath: square, midnight | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 1345 | 3693 | 73 / 612 |
| Vel Morrath: street, noon | 28.9 | - | - | - | - | - | - | - | - | - | - | - | 1838 | 6536 | 108 / 680 |
| Vel Morrath: street, midnight | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 1988 | 4638 | 74 / 638 |
| Vel Morrath: inside a home, noon | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 1311 | 1488 | 39 / 699 |
| Kethrys Spire: square, noon | 34.9 | - | - | - | - | - | - | - | - | - | - | - | 2437 | 8604 | 131 / 708 |
| Kethrys Spire: square, midnight | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 2338 | 4091 | 66 / 617 |
| Kethrys Spire: street, noon | 28.6 | - | - | - | - | - | - | - | - | - | - | - | 883 | 4227 | 29 / 673 |
| Kethrys Spire: street, midnight | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 1269 | 4231 | 26 / 633 |
| Kethrys Spire: inside a home, noon | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 838 | 1213 | 22 / 701 |
| Heaven: square, noon | 33.1 | - | - | - | - | - | - | - | - | - | - | - | 1820 | 5642 | 86 / 493 |
| Heaven: square, midnight | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 1689 | 3283 | 37 / 411 |
| Heaven: street, noon | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 1415 | 3334 | 27 / 469 |
| Heaven: street, midnight | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 1703 | 3492 | 29 / 399 |
| Heaven: inside a home, noon | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 1258 | 1525 | 30 / 472 |
| grasslands | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 688 | 666 | 1 / 274 |
| grasslands: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 714 | 601 | 1 / 299 |
| meadows | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 745 | 1266 | 24 / 248 |
| meadows: running | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 697 | 1141 | 16 / 248 |
| farms | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 812 | 1776 | 23 / 265 |
| farms: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 752 | 1474 | 22 / 265 |
| savannahs | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 699 | 1108 | 7 / 188 |
| savannahs: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 671 | 1027 | 7 / 188 |
| hills | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 640 | 1385 | 12 / 197 |
| hills: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 589 | 773 | 4 / 197 |
| mountains | 20.4 | - | - | - | - | - | - | - | - | - | - | - | 393 | 435 | 1 / 97 |
| mountains: running | 21.8 | - | - | - | - | - | - | - | - | - | - | - | 395 | 546 | 1 / 97 |
| tundras | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 787 | 5046 | 30 / 201 |
| tundras: running | 26.9 | - | - | - | - | - | - | - | - | - | - | - | 863 | 4963 | 34 / 215 |
| plains | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 919 | 1268 | 29 / 409 |
| plains: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 815 | 880 | 16 / 409 |
| pine forests | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 688 | 463 | 3 / 282 |
| pine forests: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 651 | 485 | 3 / 282 |
| temperate autumn forests | 30.4 | - | - | - | - | - | - | - | - | - | - | - | 575 | 680 | 4 / 244 |
| temperate autumn forests: running | 30.1 | - | - | - | - | - | - | - | - | - | - | - | 697 | 545 | 3 / 299 |
| marshes | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 790 | 1018 | 1 / 154 |
| marshes: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 806 | 826 | 1 / 160 |
| wetlands | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 706 | 755 | 6 / 226 |
| wetlands: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 699 | 831 | 5 / 226 |
| mountains and peaks | 21.1 | - | - | - | - | - | - | - | - | - | - | - | 450 | 1024 | 3 / 98 |
| mountains and peaks: running | 20.8 | - | - | - | - | - | - | - | - | - | - | - | 385 | 658 | 2 / 98 |
| volcanoes | 20.6 | - | - | - | - | - | - | - | - | - | - | - | 594 | 748 | 10 / 658 |
| volcanoes: running | 21.2 | - | - | - | - | - | - | - | - | - | - | - | 611 | 705 | 11 / 668 |
| coastal regions | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 756 | 2999 | 35 / 130 |
| coastal regions: running | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 721 | 3089 | 37 / 130 |
| arctic regions | 27.0 | - | - | - | - | - | - | - | - | - | - | - | 576 | 890 | 1 / 174 |
| arctic regions: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 603 | 2613 | 6 / 174 |
| canyons | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 895 | 1623 | 30 / 428 |
| canyons: running | 22.9 | - | - | - | - | - | - | - | - | - | - | - | 863 | 1396 | 29 / 428 |
| mesas | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 692 | 1049 | 15 / 361 |
| mesas: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 646 | 949 | 15 / 389 |
| canyon networks | 19.1 | - | - | - | - | - | - | - | - | - | - | - | 570 | 435 | 1 / 277 |
| cold steppes | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 625 | 683 | 1 / 194 |
| cold steppes: running | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 676 | 1417 | 9 / 194 |
| highland moorland | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 672 | 1717 | 6 / 233 |
| highland moorland: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 677 | 1525 | 6 / 244 |
| boreal pine forest | 27.0 | - | - | - | - | - | - | - | - | - | - | - | 663 | 534 | 2 / 299 |
| boreal pine forest: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 659 | 671 | 5 / 299 |
| temperate aspen | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 637 | 756 | 17 / 234 |
| temperate aspen: running | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 608 | 683 | 13 / 234 |
| volcanic tundra | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 829 | 4339 | 26 / 280 |
| volcanic tundra: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 709 | 3226 | 18 / 280 |
| burned plain | 22.4 | - | - | - | - | - | - | - | - | - | - | - | 653 | 907 | 3 / 210 |
| burned plain: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 619 | 828 | 6 / 210 |
| geothermal caldera | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 773 | 6101 | 19 / 287 |
| geothermal caldera: running | 29.1 | - | - | - | - | - | - | - | - | - | - | - | 845 | 7558 | 25 / 302 |
| glacial | 35.8 | - | - | - | - | - | - | - | - | - | - | - | 1514 | 7344 | 107 / 715 |
| glacial: running | 33.1 | - | - | - | - | - | - | - | - | - | - | - | 1516 | 4987 | 80 / 710 |
| taigas | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 602 | 1090 | 6 / 183 |
| taigas: running | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 622 | 1250 | 7 / 203 |
| rocky coastal | 19.3 | - | - | - | - | - | - | - | - | - | - | - | 447 | 1096 | 7 / 203 |
| rocky coastal: running | 19.9 | - | - | - | - | - | - | - | - | - | - | - | 437 | 1060 | 7 / 203 |
| mistward_castle: first hall | 20.0 | - | - | - | - | - | - | - | - | - | - | - | 376 | 112 | 4 / 31 |
| heaven_fortress: first hall | 20.1 | - | - | - | - | - | - | - | - | - | - | - | 237 | 105 | 3 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 1920x1080 (Shipping, crowd Medium)

Measured 2026-12-09 00:08 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_shipping_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.6 | 36.2 | 37.7 | 14.8 | 5.9 | 9.5 | 31.5 | 460 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 37.0 | 28.1 | 28.6 | 11.7 | 5.0 | 7.9 | 25.6 | 556 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 32.5 | 33.9 | 34.6 | 12.7 | 5.1 | 7.2 | 29.7 | 488 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 39.6 | 26.2 | 26.9 | 10.7 | 4.8 | 6.5 | 24.2 | 594 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 40.4 | 28.4 | 29.1 | 12.5 | 5.2 | 7.0 | 23.7 | 606 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 31.3 | 35.3 | 38.0 | 15.8 | 6.1 | 10.2 | 30.8 | 470 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 36.5 | 29.0 | 33.3 | 14.1 | 5.5 | 9.2 | 26.2 | 547 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 34.1 | 31.7 | 32.2 | 13.4 | 5.3 | 8.1 | 28.3 | 512 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 41.4 | 25.1 | 25.8 | 11.6 | 5.0 | 7.2 | 23.2 | 621 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 41.2 | 27.0 | 30.8 | 15.4 | 6.0 | 8.9 | 23.1 | 619 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 29.2 | 38.0 | 39.6 | 11.8 | 5.5 | 9.5 | 33.2 | 438 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 33.6 | 31.2 | 32.5 | 10.3 | 5.0 | 8.6 | 28.8 | 504 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 34.9 | 31.7 | 32.5 | 8.9 | 4.6 | 6.7 | 27.5 | 525 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 38.6 | 27.0 | 27.7 | 7.8 | 4.3 | 6.2 | 24.8 | 580 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 38.1 | 30.0 | 30.4 | 9.7 | 4.8 | 7.0 | 25.2 | 571 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 30.5 | 36.3 | 40.1 | 15.4 | 6.2 | 11.1 | 31.6 | 458 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 34.8 | 29.9 | 30.7 | 12.3 | 5.1 | 9.0 | 27.7 | 523 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 40.1 | 30.1 | 33.2 | 12.2 | 5.2 | 7.5 | 23.8 | 601 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 38.8 | 26.7 | 27.6 | 11.2 | 5.0 | 7.8 | 24.7 | 582 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 40.8 | 26.8 | 27.6 | 12.4 | 5.1 | 8.4 | 23.4 | 613 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 29.6 | 39.7 | 48.6 | 17.1 | 6.7 | 11.5 | 32.3 | 445 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 42.5 | 25.9 | 29.6 | 13.3 | 6.2 | 9.0 | 22.3 | 638 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 34.4 | 31.7 | 32.5 | 13.1 | 5.3 | 7.7 | 27.9 | 517 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 40.7 | 25.3 | 26.1 | 11.1 | 4.9 | 7.2 | 23.3 | 611 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 39.1 | 29.1 | 30.0 | 13.2 | 5.5 | 7.6 | 24.5 | 587 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 30.2 | 37.6 | 41.0 | 15.9 | 6.0 | 10.9 | 31.9 | 453 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 37.1 | 29.1 | 30.9 | 13.5 | 5.4 | 9.0 | 25.8 | 556 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 36.0 | 30.9 | 31.8 | 13.5 | 5.3 | 8.6 | 26.6 | 541 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 39.4 | 27.1 | 28.2 | 12.6 | 5.0 | 8.2 | 24.3 | 592 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 38.5 | 29.1 | 31.1 | 13.9 | 5.7 | 8.7 | 24.8 | 578 | 57.1, -55.5 | volcanoes |
| grasslands | 38.3 | 27.2 | 28.2 | 8.1 | 3.8 | 5.8 | 25.1 | 574 | 4.5, -0.4 | grasslands |
| grasslands: running | 38.5 | 27.3 | 28.0 | 8.9 | 4.0 | 6.0 | 24.8 | 1156 | 4.4, -0.3 (106 m run) | grasslands |
| meadows | 37.7 | 27.9 | 28.6 | 8.2 | 3.9 | 5.5 | 25.5 | 566 | 6.4, 5.9 | meadows |
| meadows: running | 41.4 | 26.3 | 27.3 | 8.4 | 3.9 | 5.5 | 23.2 | 1243 | 6.4, 6.0 (104 m run) | meadows |
| farms | 37.4 | 28.0 | 28.8 | 8.7 | 3.8 | 5.9 | 25.8 | 562 | 1.5, -1.2 | farms |
| farms: running | 38.0 | 27.7 | 28.4 | 8.5 | 3.8 | 5.7 | 25.3 | 1140 | 1.6, -1.1 (105 m run) | farms |
| savannahs | 40.5 | 26.0 | 26.7 | 6.7 | 3.7 | 5.1 | 23.7 | 608 | -6.8, -17.3 | savannahs |
| savannahs: running | 38.8 | 27.5 | 28.4 | 6.7 | 3.7 | 5.1 | 24.7 | 1164 | -6.6, -17.3 (105 m run) | savannahs |
| hills | 38.7 | 27.1 | 27.9 | 7.1 | 3.7 | 5.2 | 25.0 | 581 | -9.7, 5.3 | hills |
| hills: running | 39.5 | 27.7 | 28.7 | 7.6 | 3.8 | 5.4 | 24.4 | 1186 | -9.7, 5.2 (71 m run) | hills |
| mountains | 46.7 | 22.5 | 23.2 | 3.7 | 3.3 | 4.2 | 20.5 | 701 | 10.5, 0.4 | mountains |
| mountains: running | 45.4 | 23.5 | 24.4 | 3.6 | 3.5 | 4.3 | 21.1 | 1363 | 10.5, 0.5 (104 m run) | mountains |
| tundras | 36.8 | 28.7 | 29.4 | 14.1 | 4.4 | 9.2 | 26.1 | 552 | 59.3, -10.2 | tundras |
| tundras: running | 36.2 | 29.2 | 31.2 | 15.1 | 5.0 | 9.6 | 26.3 | 1087 | 59.4, -10.2 (105 m run) | tundras |
| plains | 38.2 | 27.4 | 28.6 | 12.6 | 4.6 | 7.7 | 25.3 | 573 | 0.7, -8.0 | plains |
| plains: running | 44.5 | 26.8 | 27.8 | 13.3 | 4.6 | 6.9 | 21.5 | 1335 | 0.7, -7.9 (59 m run) | plains |
| pine forests | 38.1 | 27.6 | 28.2 | 9.0 | 3.9 | 6.0 | 25.4 | 572 | 31.2, -16.9 | pine forests |
| pine forests: running | 36.9 | 28.9 | 29.8 | 9.1 | 4.2 | 6.0 | 26.2 | 1108 | 31.3, -17.0 (105 m run) | pine forests |
| temperate autumn forests | 30.8 | 39.0 | 40.1 | 10.2 | 4.4 | 7.4 | 31.4 | 462 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 31.9 | 38.9 | 40.1 | 11.1 | 4.4 | 7.5 | 30.4 | 957 | 13.3, -38.6 (105 m run) | temperate autumn forests |
| marshes | 39.5 | 26.5 | 27.0 | 6.6 | 3.7 | 5.8 | 24.2 | 593 | 24.6, 13.0 | marshes |
| marshes: running | 39.5 | 26.6 | 27.1 | 6.9 | 3.8 | 6.0 | 24.2 | 1186 | 24.7, 13.0 (90 m run) | marshes |
| wetlands | 35.1 | 29.9 | 30.5 | 7.6 | 3.8 | 5.9 | 27.5 | 527 | 20.7, 18.4 | wetlands |
| wetlands: running | 38.2 | 29.1 | 30.6 | 7.9 | 4.0 | 6.0 | 25.2 | 1146 | 20.7, 18.5 (90 m run) | wetlands |
| mountains and peaks | 45.3 | 23.1 | 23.7 | 3.4 | 3.4 | 4.5 | 21.2 | 680 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 45.7 | 23.2 | 24.1 | 3.7 | 3.5 | 4.5 | 20.9 | 1370 | -15.1, -17.8 (71 m run) | mountains and peaks |
| volcanoes | 20.7 | 50.7 | 52.7 | 18.9 | 9.9 | 10.6 | 20.7 | 310 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 19.9 | 54.6 | 60.5 | 20.2 | 8.1 | 10.9 | 21.4 | 597 | 61.5, -55.4 (105 m run) | volcanoes |
| coastal regions | 39.3 | 26.9 | 27.5 | 5.5 | 3.7 | 5.0 | 24.4 | 590 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 39.2 | 27.2 | 28.3 | 5.6 | 4.0 | 5.1 | 24.5 | 1175 | -30.7, -1.2 (105 m run) | coastal regions |
| arctic regions | 35.3 | 29.6 | 30.4 | 6.2 | 3.5 | 6.2 | 27.3 | 531 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 35.0 | 29.9 | 30.6 | 6.5 | 3.8 | 6.4 | 27.6 | 1051 | 83.9, 19.1 (106 m run) | arctic regions |
| canyons | 41.4 | 25.5 | 26.0 | 11.9 | 4.3 | 7.2 | 23.3 | 621 | -8.0, -8.7 | canyons |
| canyons: running | 41.7 | 25.4 | 26.2 | 12.6 | 4.4 | 7.0 | 23.1 | 1252 | -8.1, -8.8 (105 m run) | canyons |
| mesas | 41.4 | 25.2 | 25.9 | 11.7 | 4.3 | 6.8 | 23.1 | 622 | -16.4, 4.6 | mesas |
| mesas: running | 41.7 | 25.5 | 26.3 | 11.8 | 4.3 | 7.0 | 23.0 | 1252 | -16.3, 4.6 (104 m run) | mesas |
| canyon networks | 50.5 | 20.9 | 21.4 | 10.0 | 3.8 | 5.8 | 18.8 | 758 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 39.4 | 26.7 | 27.6 | 7.5 | 3.9 | 6.7 | 24.4 | 591 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 38.2 | 27.4 | 28.1 | 7.5 | 4.0 | 6.4 | 25.1 | 1146 | 39.9, 34.7 (106 m run) | cold steppes |
| highland moorland: running | 39.6 | 26.5 | 27.3 | 9.5 | 4.4 | 7.6 | 24.1 | 1187 | 26.7, 19.3 (105 m run) | highland moorland |
| boreal pine forest | 36.3 | 28.9 | 29.5 | 9.4 | 4.1 | 6.4 | 26.5 | 545 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 35.6 | 29.6 | 30.3 | 9.3 | 4.2 | 6.4 | 27.1 | 1068 | 52.5, -23.5 (105 m run) | boreal pine forest |
| temperate aspen | 40.8 | 26.3 | 26.9 | 7.8 | 4.0 | 6.1 | 23.5 | 613 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 41.0 | 26.3 | 27.0 | 7.8 | 4.0 | 5.9 | 23.5 | 1230 | 31.3, -10.2 (106 m run) | temperate aspen |
| volcanic tundra | 38.2 | 27.4 | 28.2 | 14.1 | 4.4 | 9.3 | 25.2 | 574 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 38.9 | 27.4 | 29.0 | 14.4 | 4.8 | 9.6 | 24.7 | 1167 | 61.6, -0.8 (101 m run) | volcanic tundra |
| burned plain | 43.2 | 24.3 | 25.1 | 7.4 | 3.9 | 5.7 | 22.1 | 649 | 37.5, 0.0 | burned plain |
| burned plain: running | 42.8 | 24.8 | 25.4 | 7.3 | 3.9 | 5.7 | 22.4 | 1285 | 37.5, 0.1 (106 m run) | burned plain |
| geothermal caldera | 36.5 | 28.6 | 29.4 | 8.9 | 4.1 | 7.0 | 26.6 | 548 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 34.8 | 31.1 | 31.8 | 9.3 | 4.3 | 7.2 | 27.8 | 1046 | 27.9, -43.8 (106 m run) | geothermal caldera |
| glacial | 28.2 | 38.7 | 41.0 | 16.1 | 6.1 | 11.2 | 34.2 | 423 | 76.3, -35.0 | glacial |
| glacial: running | 30.7 | 38.9 | 41.0 | 17.3 | 7.3 | 10.9 | 31.3 | 920 | 76.3, -35.1 (12 m run) | glacial |
| taigas | 36.5 | 28.8 | 29.4 | 9.1 | 4.1 | 6.9 | 26.2 | 548 | 67.6, 20.8 | taigas |
| taigas: running | 35.3 | 30.7 | 32.8 | 10.1 | 4.3 | 7.2 | 27.2 | 1060 | 67.7, 20.9 (105 m run) | taigas |
| rocky coastal | 49.9 | 21.1 | 21.8 | 6.0 | 3.8 | 5.3 | 19.1 | 750 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 48.8 | 21.7 | 22.4 | 5.7 | 3.6 | 5.0 | 19.4 | 1465 | -22.8, -13.1 (106 m run) | rocky coastal |
| mistward_castle: first hall | 47.8 | 21.9 | 22.3 | 3.6 | 3.5 | 5.2 | 20.0 | 717 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 47.6 | 21.9 | 22.6 | 2.7 | 2.8 | 4.3 | 20.1 | 715 | 0.0, 0.0 | - |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 14.8 | 5.9 | 9.5 | 31.5 | 40 | 18 | 54 | 16 | 25 | 48 | 5.43 | 7 | 53 | 38-73 | 9 |
| Brokenspire: square, midnight | 11.7 | 5.0 | 7.9 | 25.6 | 41 | 16 | 55 | 16 | 21 | 42 | 4.67 | 9 | 48 | 35-63 | 8 |
| Brokenspire: street, noon | 12.7 | 5.1 | 7.2 | 29.7 | 38 | 16 | 48 | 16 | 19 | 37 | 4.35 | 9 | 43 | 30-60 | 8 |
| Brokenspire: street, midnight | 10.7 | 4.8 | 6.5 | 24.2 | 40 | 17 | 53 | 17 | 19 | 40 | 4.52 | 9 | 43 | 31-58 | 8 |
| Brokenspire: inside a home, noon | 12.5 | 5.2 | 7.0 | 23.7 | 49 | 18 | 58 | 17 | 23 | 45 | 5.22 | 9 | 51 | 38-66 | 8 |
| Ashenreach: square, noon | 15.9 | 6.1 | 10.2 | 30.8 | 48 | 20 | 56 | 17 | 25 | 51 | 5.70 | 8 | 55 | 39-66 | 8 |
| Ashenreach: square, midnight | 14.1 | 5.5 | 9.2 | 26.2 | 50 | 16 | 57 | 17 | 24 | 47 | 5.44 | 9 | 52 | 37-66 | 9 |
| Ashenreach: street, noon | 13.4 | 5.3 | 8.0 | 28.3 | 45 | 17 | 56 | 17 | 18 | 38 | 4.35 | 10 | 43 | 31-55 | 8 |
| Ashenreach: street, midnight | 11.6 | 5.0 | 7.2 | 23.2 | 47 | 17 | 64 | 17 | 19 | 39 | 4.51 | 10 | 45 | 34-61 | 8 |
| Ashenreach: inside a home, noon | 15.4 | 6.0 | 8.9 | 23.1 | 60 | 23 | 70 | 17 | 28 | 54 | 6.47 | 9 | 63 | 50-77 | 8 |
| Graymourne: square, noon | 11.8 | 5.5 | 9.5 | 33.2 | 33 | 14 | 54 | 17 | 22 | 43 | 4.84 | 7 | 48 | 35-58 | 8 |
| Graymourne: square, midnight | 10.3 | 5.0 | 8.6 | 28.8 | 35 | 15 | 53 | 17 | 22 | 43 | 4.85 | 7 | 47 | 36-61 | 8 |
| Graymourne: street, noon | 8.9 | 4.6 | 6.7 | 27.5 | 30 | 14 | 52 | 17 | 18 | 34 | 4.07 | 7 | 43 | 34-52 | 6 |
| Graymourne: street, midnight | 7.8 | 4.4 | 6.2 | 24.8 | 29 | 14 | 53 | 17 | 17 | 33 | 4.00 | 7 | 40 | 30-52 | 7 |
| Graymourne: inside a home, noon | 9.7 | 4.8 | 7.0 | 25.2 | 38 | 17 | 54 | 17 | 22 | 41 | 4.95 | 8 | 49 | 38-62 | 7 |
| Vel Morrath: square, noon | 15.4 | 6.2 | 11.1 | 31.6 | 45 | 17 | 62 | 17 | 25 | 52 | 5.64 | 8 | 57 | 44-73 | 8 |
| Vel Morrath: square, midnight | 12.3 | 5.1 | 9.0 | 27.7 | 41 | 15 | 54 | 17 | 22 | 44 | 4.85 | 8 | 47 | 32-64 | 9 |
| Vel Morrath: street, noon | 12.2 | 5.2 | 7.5 | 23.8 | 47 | 16 | 63 | 17 | 23 | 45 | 5.27 | 9 | 51 | 39-68 | 8 |
| Vel Morrath: street, midnight | 11.2 | 5.0 | 7.8 | 24.7 | 41 | 17 | 62 | 17 | 22 | 44 | 5.03 | 8 | 51 | 40-68 | 8 |
| Vel Morrath: inside a home, noon | 12.4 | 5.1 | 8.4 | 23.4 | 48 | 19 | 67 | 17 | 23 | 47 | 5.43 | 9 | 52 | 39-69 | 9 |
| Kethrys Spire: square, noon | 17.1 | 6.7 | 11.5 | 32.3 | 46 | 19 | 61 | 17 | 31 | 58 | 6.62 | 7 | 66 | 51-77 | 7 |
| Kethrys Spire: square, midnight | 13.3 | 6.1 | 9.0 | 22.3 | 54 | 21 | 71 | 17 | 31 | 58 | 6.81 | 8 | 66 | 53-81 | 8 |
| Kethrys Spire: street, noon | 13.1 | 5.3 | 7.7 | 27.9 | 46 | 17 | 57 | 17 | 23 | 44 | 5.18 | 9 | 50 | 36-68 | 9 |
| Kethrys Spire: street, midnight | 11.1 | 4.9 | 7.2 | 23.3 | 45 | 19 | 60 | 17 | 22 | 45 | 5.07 | 9 | 50 | 38-66 | 8 |
| Kethrys Spire: inside a home, noon | 13.2 | 5.5 | 7.6 | 24.5 | 51 | 19 | 63 | 17 | 27 | 49 | 6.09 | 8 | 57 | 44-72 | 8 |
| Heaven: square, noon | 15.9 | 6.0 | 10.9 | 31.9 | 45 | 15 | 59 | 20 | 27 | 58 | 6.70 | 7 | 64 | 52-82 | 9 |
| Heaven: square, midnight | 13.5 | 5.4 | 9.0 | 25.8 | 46 | 16 | 58 | 20 | 27 | 57 | 6.66 | 7 | 65 | 49-80 | 9 |
| Heaven: street, noon | 13.5 | 5.4 | 8.6 | 26.6 | 43 | 17 | 65 | 20 | 26 | 58 | 6.63 | 7 | 64 | 50-80 | 9 |
| Heaven: street, midnight | 12.6 | 4.9 | 8.2 | 24.3 | 45 | 15 | 58 | 20 | 27 | 56 | 6.62 | 7 | 64 | 52-80 | 8 |
| Heaven: inside a home, noon | 13.9 | 5.7 | 8.7 | 24.8 | 48 | 20 | 64 | 20 | 29 | 63 | 7.28 | 7 | 69 | 56-85 | 8 |
| grasslands | 8.1 | 3.8 | 5.8 | 25.1 | 29 | 13 | 49 | 20 | 9 | 26 | 2.72 | 11 | 28 | 18-46 | 8 |
| grasslands: running | 8.9 | 4.0 | 6.0 | 24.8 | 33 | 12 | 47 | 20 | 8 | 26 | 2.73 | 12 | 31 | 19-46 | 8 |
| meadows | 8.2 | 3.9 | 5.5 | 25.5 | 28 | 13 | 42 | 20 | 8 | 24 | 2.52 | 11 | 28 | 18-48 | 8 |
| meadows: running | 8.4 | 3.9 | 5.5 | 23.2 | 31 | 14 | 47 | 20 | 9 | 26 | 2.82 | 11 | 31 | 19-47 | 8 |
| farms | 8.7 | 3.8 | 5.9 | 25.8 | 31 | 14 | 44 | 20 | 9 | 26 | 2.69 | 11 | 31 | 20-47 | 8 |
| farms: running | 8.5 | 3.8 | 5.7 | 25.3 | 31 | 12 | 46 | 20 | 8 | 24 | 2.56 | 12 | 28 | 17-42 | 7 |
| savannahs | 6.7 | 3.7 | 5.1 | 23.7 | 27 | 14 | 47 | 20 | 6 | 21 | 2.15 | 12 | 27 | 16-43 | 8 |
| savannahs: running | 6.7 | 3.7 | 5.1 | 24.7 | 25 | 13 | 42 | 20 | 7 | 21 | 2.23 | 11 | 25 | 16-39 | 7 |
| hills | 7.1 | 3.7 | 5.2 | 25.0 | 26 | 12 | 41 | 20 | 7 | 21 | 2.21 | 12 | 25 | 16-43 | 7 |
| hills: running | 7.6 | 3.8 | 5.4 | 24.5 | 28 | 14 | 45 | 20 | 8 | 23 | 2.50 | 11 | 27 | 17-43 | 7 |
| mountains | 3.7 | 3.3 | 4.2 | 20.5 | 16 | 14 | 49 | 20 | 7 | 21 | 2.25 | 7 | 25 | 16-39 | 6 |
| mountains: running | 3.6 | 3.5 | 4.3 | 21.1 | 16 | 14 | 47 | 20 | 7 | 21 | 2.32 | 7 | 27 | 19-42 | 7 |
| tundras | 14.1 | 4.4 | 9.2 | 26.1 | 50 | 14 | 62 | 20 | 28 | 65 | 7.07 | 7 | 67 | 50-80 | 9 |
| tundras: running | 15.1 | 5.0 | 9.6 | 26.3 | 52 | 15 | 62 | 20 | 30 | 67 | 7.41 | 7 | 70 | 54-83 | 9 |
| plains | 12.6 | 4.6 | 7.7 | 25.3 | 47 | 16 | 56 | 20 | 11 | 33 | 3.38 | 14 | 34 | 21-52 | 9 |
| plains: running | 13.3 | 4.6 | 6.9 | 21.5 | 55 | 19 | 61 | 20 | 12 | 36 | 3.93 | 14 | 40 | 26-65 | 11 |
| pine forests | 9.0 | 3.9 | 6.0 | 25.4 | 33 | 15 | 52 | 20 | 8 | 26 | 2.71 | 12 | 31 | 21-48 | 8 |
| pine forests: running | 9.1 | 4.2 | 6.0 | 26.2 | 32 | 14 | 48 | 20 | 7 | 25 | 2.51 | 13 | 28 | 17-45 | 8 |
| temperate autumn forests | 10.2 | 4.4 | 7.4 | 31.4 | 29 | 12 | 47 | 20 | 10 | 26 | 2.84 | 10 | 30 | 19-48 | 8 |
| temperate autumn forests: running | 11.1 | 4.4 | 7.5 | 30.4 | 34 | 13 | 45 | 20 | 10 | 27 | 3.01 | 11 | 32 | 21-50 | 8 |
| marshes | 6.6 | 3.7 | 5.8 | 24.2 | 25 | 13 | 49 | 20 | 11 | 28 | 3.14 | 8 | 32 | 24-43 | 6 |
| marshes: running | 6.9 | 3.8 | 6.0 | 24.2 | 27 | 15 | 51 | 20 | 11 | 29 | 3.13 | 9 | 33 | 24-48 | 7 |
| wetlands | 7.6 | 3.8 | 5.9 | 27.5 | 26 | 12 | 44 | 20 | 10 | 27 | 2.86 | 9 | 32 | 22-44 | 7 |
| wetlands: running | 7.9 | 4.0 | 6.1 | 25.2 | 29 | 14 | 50 | 20 | 11 | 28 | 3.18 | 9 | 34 | 23-49 | 7 |
| mountains and peaks | 3.4 | 3.4 | 4.5 | 21.2 | 14 | 13 | 47 | 20 | 7 | 20 | 2.14 | 7 | 24 | 15-41 | 7 |
| mountains and peaks: running | 3.7 | 3.5 | 4.5 | 20.9 | 16 | 14 | 48 | 20 | 8 | 21 | 2.38 | 7 | 27 | 17-39 | 7 |
| volcanoes | 18.9 | 9.9 | 10.6 | 20.7 | 37 | 10 | 34 | 20 | 39 | 86 | 8.69 | 4 | 81 | 66-91 | 9 |
| volcanoes: running | 20.2 | 8.1 | 10.9 | 21.4 | 38 | 11 | 34 | 20 | 38 | 83 | 8.48 | 4 | 78 | 62-90 | 10 |
| coastal regions | 5.5 | 3.7 | 5.0 | 24.4 | 21 | 12 | 40 | 20 | 7 | 20 | 2.12 | 10 | 28 | 17-42 | 8 |
| coastal regions: running | 5.6 | 4.0 | 5.1 | 24.5 | 21 | 14 | 45 | 20 | 7 | 22 | 2.27 | 9 | 34 | 20-53 | 11 |
| arctic regions | 6.2 | 3.5 | 6.3 | 27.3 | 20 | 10 | 40 | 20 | 5 | 18 | 1.80 | 11 | 21 | 12-37 | 7 |
| arctic regions: running | 6.5 | 3.8 | 6.4 | 27.6 | 23 | 11 | 43 | 20 | 6 | 19 | 1.98 | 12 | 30 | 15-49 | 12 |
| canyons | 11.9 | 4.3 | 7.2 | 23.3 | 45 | 17 | 54 | 20 | 8 | 28 | 2.85 | 16 | 38 | 22-60 | 13 |
| canyons: running | 12.6 | 4.4 | 7.0 | 23.1 | 51 | 16 | 54 | 20 | 9 | 29 | 3.08 | 16 | 37 | 23-55 | 11 |
| mesas | 11.7 | 4.3 | 6.8 | 23.1 | 47 | 16 | 55 | 20 | 8 | 25 | 2.83 | 17 | 30 | 17-48 | 9 |
| mesas: running | 11.8 | 4.3 | 6.9 | 23.0 | 48 | 16 | 57 | 20 | 9 | 30 | 3.14 | 15 | 33 | 21-51 | 10 |
| canyon networks | 10.0 | 3.8 | 5.8 | 18.8 | 50 | 17 | 57 | 20 | 9 | 30 | 3.10 | 16 | 33 | 20-52 | 9 |
| cold steppes | 7.5 | 3.9 | 6.7 | 24.4 | 28 | 13 | 54 | 20 | 11 | 30 | 3.12 | 9 | 34 | 24-50 | 8 |
| cold steppes: running | 7.5 | 4.0 | 6.4 | 25.1 | 28 | 14 | 50 | 20 | 10 | 28 | 2.91 | 10 | 31 | 21-45 | 7 |
| highland moorland: running | 9.5 | 4.4 | 7.6 | 24.1 | 36 | 15 | 55 | 20 | 14 | 36 | 3.90 | 9 | 39 | 28-56 | 8 |
| boreal pine forest | 9.4 | 4.1 | 6.4 | 26.5 | 32 | 13 | 51 | 20 | 13 | 31 | 3.54 | 9 | 35 | 22-52 | 9 |
| boreal pine forest: running | 9.3 | 4.2 | 6.4 | 27.1 | 32 | 13 | 48 | 20 | 13 | 31 | 3.50 | 9 | 36 | 24-51 | 8 |
| temperate aspen | 7.8 | 4.1 | 6.1 | 23.5 | 31 | 14 | 56 | 20 | 9 | 27 | 2.81 | 11 | 30 | 20-46 | 7 |
| temperate aspen: running | 7.8 | 4.0 | 5.9 | 23.5 | 31 | 15 | 54 | 20 | 9 | 29 | 2.88 | 11 | 30 | 20-45 | 8 |
| volcanic tundra | 14.1 | 4.4 | 9.3 | 25.2 | 50 | 14 | 60 | 20 | 28 | 64 | 6.87 | 7 | 66 | 47-80 | 10 |
| volcanic tundra: running | 14.4 | 4.8 | 9.6 | 24.7 | 53 | 18 | 66 | 20 | 28 | 65 | 6.96 | 8 | 68 | 51-81 | 9 |
| burned plain | 7.4 | 3.9 | 5.7 | 22.1 | 31 | 16 | 50 | 20 | 8 | 27 | 2.71 | 11 | 31 | 21-48 | 7 |
| burned plain: running | 7.3 | 3.8 | 5.7 | 22.4 | 31 | 15 | 53 | 20 | 8 | 26 | 2.67 | 12 | 29 | 19-45 | 8 |
| geothermal caldera | 8.9 | 4.1 | 7.0 | 26.6 | 33 | 13 | 54 | 20 | 10 | 28 | 3.05 | 11 | 34 | 22-49 | 8 |
| geothermal caldera: running | 9.3 | 4.3 | 7.2 | 27.8 | 32 | 14 | 47 | 20 | 10 | 27 | 2.89 | 11 | 31 | 20-43 | 8 |
| glacial | 16.1 | 6.1 | 11.2 | 34.2 | 45 | 14 | 60 | 20 | 23 | 52 | 5.88 | 8 | 57 | 44-68 | 7 |
| glacial: running | 17.3 | 7.3 | 10.9 | 31.3 | 51 | 19 | 65 | 20 | 25 | 58 | 6.47 | 8 | 70 | 58-81 | 7 |
| taigas | 9.1 | 4.1 | 6.9 | 26.2 | 32 | 12 | 50 | 20 | 13 | 33 | 3.60 | 9 | 45 | 32-61 | 11 |
| taigas: running | 10.1 | 4.3 | 7.2 | 27.2 | 34 | 13 | 49 | 20 | 13 | 34 | 3.67 | 9 | 47 | 33-64 | 11 |
| rocky coastal | 6.0 | 3.8 | 5.3 | 19.0 | 31 | 19 | 59 | 20 | 8 | 26 | 2.75 | 11 | 38 | 25-52 | 10 |
| rocky coastal: running | 5.7 | 3.6 | 5.0 | 19.4 | 28 | 16 | 54 | 20 | 8 | 23 | 2.64 | 10 | 30 | 19-44 | 7 |
| mistward_castle: first hall | 3.6 | 3.5 | 5.2 | 20.0 | 16 | 12 | 49 | 16 | 10 | 23 | 2.47 | 7 | 27 | 18-42 | 6 |
| heaven_fortress: first hall | 2.7 | 2.8 | 4.3 | 20.2 | 12 | 13 | 44 | 16 | 8 | 17 | 1.95 | 6 | 22 | 15-34 | 6 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 0.81 | 0.19 | 0.46 | 0.10 | 0.02 | 0.00 | 0.06 | 0.08 | 0.38 | 0.00 | 0.00 | - |
| Brokenspire: square, midnight | 0.45 | 0.16 | 0.17 | 0.01 | 0.01 | 0.00 | 0.01 | 0.06 | 0.20 | 0.00 | 0.00 | - |
| Brokenspire: street, noon | 0.58 | 0.16 | 0.29 | 0.15 | 0.03 | 0.00 | 0.04 | 0.06 | 0.39 | 0.00 | 0.00 | - |
| Brokenspire: street, midnight | 0.36 | 0.15 | 0.10 | 0.01 | 0.02 | 0.00 | 0.01 | 0.05 | 0.17 | 0.00 | 0.00 | - |
| Brokenspire: inside a home, noon | 0.56 | 0.15 | 0.29 | 0.09 | 0.03 | 0.00 | 0.04 | 0.05 | 0.43 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 0.73 | 0.17 | 0.41 | 0.08 | 0.02 | 0.00 | 0.05 | 0.08 | 0.41 | 0.00 | 0.00 | - |
| Ashenreach: square, midnight | 0.44 | 0.14 | 0.19 | 0.02 | 0.01 | 0.00 | 0.02 | 0.06 | 0.26 | 0.00 | 0.00 | - |
| Ashenreach: street, noon | 0.79 | 0.15 | 0.54 | 0.43 | 0.03 | 0.00 | 0.03 | 0.05 | 0.46 | 0.00 | 0.00 | - |
| Ashenreach: street, midnight | 0.32 | 0.14 | 0.08 | 0.01 | 0.02 | 0.00 | 0.01 | 0.05 | 0.16 | 0.00 | 0.00 | - |
| Ashenreach: inside a home, noon | 0.98 | 0.17 | 0.67 | 0.45 | 0.02 | 0.00 | 0.05 | 0.07 | 0.42 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 0.77 | 0.19 | 0.41 | 0.06 | 0.02 | 0.00 | 0.07 | 0.09 | 0.62 | 0.00 | 0.00 | - |
| Graymourne: square, midnight | 0.51 | 0.15 | 0.21 | 0.02 | 0.01 | 0.00 | 0.01 | 0.07 | 0.34 | 0.00 | 0.00 | - |
| Graymourne: street, noon | 0.53 | 0.19 | 0.20 | 0.04 | 0.04 | 0.00 | 0.06 | 0.07 | 0.67 | 0.00 | 0.00 | - |
| Graymourne: street, midnight | 0.45 | 0.18 | 0.15 | 0.02 | 0.02 | 0.00 | 0.01 | 0.06 | 0.24 | 0.00 | 0.00 | - |
| Graymourne: inside a home, noon | 0.56 | 0.16 | 0.27 | 0.04 | 0.02 | 0.00 | 0.06 | 0.07 | 0.67 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.75 | 0.17 | 0.44 | 0.11 | 0.02 | 0.00 | 0.05 | 0.08 | 0.54 | 0.00 | 0.00 | - |
| Vel Morrath: square, midnight | 0.47 | 0.14 | 0.21 | 0.02 | 0.01 | 0.00 | 0.01 | 0.06 | 0.28 | 0.00 | 0.00 | - |
| Vel Morrath: street, noon | 0.63 | 0.15 | 0.36 | 0.17 | 0.02 | 0.00 | 0.06 | 0.06 | 0.53 | 0.00 | 0.00 | - |
| Vel Morrath: street, midnight | 0.47 | 0.15 | 0.20 | 0.04 | 0.02 | 0.00 | 0.02 | 0.06 | 0.21 | 0.00 | 0.00 | - |
| Vel Morrath: inside a home, noon | 0.66 | 0.15 | 0.38 | 0.15 | 0.02 | 0.00 | 0.05 | 0.06 | 0.50 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 0.84 | 0.20 | 0.49 | 0.14 | 0.02 | 0.00 | 0.06 | 0.07 | 0.68 | 0.00 | 0.00 | - |
| Kethrys Spire: square, midnight | 0.46 | 0.15 | 0.20 | 0.02 | 0.01 | 0.00 | 0.02 | 0.05 | 0.25 | 0.00 | 0.00 | - |
| Kethrys Spire: street, noon | 0.72 | 0.16 | 0.45 | 0.31 | 0.03 | 0.00 | 0.05 | 0.05 | 0.61 | 0.00 | 0.00 | - |
| Kethrys Spire: street, midnight | 0.36 | 0.16 | 0.09 | 0.01 | 0.02 | 0.00 | 0.02 | 0.05 | 0.23 | 0.00 | 0.00 | - |
| Kethrys Spire: inside a home, noon | 0.68 | 0.16 | 0.40 | 0.22 | 0.03 | 0.00 | 0.05 | 0.05 | 0.57 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.04 | 0.57 | 0.28 | 0.04 | 0.01 | 0.00 | 0.05 | 0.07 | 0.53 | 0.14 | 0.00 | - |
| Heaven: square, midnight | 0.71 | 0.47 | 0.12 | 0.01 | 0.01 | 0.00 | 0.01 | 0.05 | 0.22 | 0.50 | 0.00 | - |
| Heaven: street, noon | 0.68 | 0.35 | 0.18 | 0.07 | 0.02 | 0.00 | 0.02 | 0.05 | 0.47 | 0.12 | 0.00 | - |
| Heaven: street, midnight | 0.48 | 0.32 | 0.05 | 0.01 | 0.01 | 0.00 | 0.01 | 0.04 | 0.20 | 0.53 | 0.00 | - |
| Heaven: inside a home, noon | 0.76 | 0.44 | 0.19 | 0.05 | 0.02 | 0.00 | 0.04 | 0.06 | 0.52 | 0.18 | 0.00 | - |
| grasslands | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| grasslands: running | 0.18 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs: running | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills: running | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains: running | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras: running | 0.22 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| plains | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.30 | 0.00 | 0.00 | - |
| plains: running | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.20 | 0.00 | 0.00 | - |
| pine forests | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| pine forests: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests: running | 0.35 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| marshes | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| marshes: running | 0.19 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands | 0.11 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks: running | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.12 | 0.00 | 0.00 | - |
| volcanoes | 0.16 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanoes: running | 0.33 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions: running | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas | 0.10 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas: running | 0.15 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyon networks | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland: running | 0.17 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| boreal pine forest | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| boreal pine forest: running | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| temperate aspen | 0.11 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate aspen: running | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain: running | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera | 0.13 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera: running | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| glacial | 0.75 | 0.21 | 0.39 | 0.11 | 0.02 | 0.00 | 0.04 | 0.08 | 0.75 | 0.00 | 0.00 | - |
| glacial: running | 0.96 | 0.22 | 0.55 | 0.25 | 0.03 | 0.00 | 0.07 | 0.07 | 0.88 | 0.00 | 0.00 | - |
| taigas | 0.12 | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| taigas: running | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal: running | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mistward_castle: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| heaven_fortress: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.5 | - | - | - | - | - | - | - | - | - | - | - | 1383 | 6937 | 103 / 621 |
| Brokenspire: square, midnight | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 1782 | 5842 | 77 / 547 |
| Brokenspire: street, noon | 29.7 | - | - | - | - | - | - | - | - | - | - | - | 1983 | 7359 | 98 / 639 |
| Brokenspire: street, midnight | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 1857 | 4995 | 69 / 594 |
| Brokenspire: inside a home, noon | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 731 | 1331 | 54 / 669 |
| Ashenreach: square, noon | 30.8 | - | - | - | - | - | - | - | - | - | - | - | 1144 | 4610 | 88 / 661 |
| Ashenreach: square, midnight | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 1694 | 5580 | 91 / 592 |
| Ashenreach: street, noon | 28.3 | - | - | - | - | - | - | - | - | - | - | - | 891 | 3514 | 30 / 653 |
| Ashenreach: street, midnight | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 1302 | 3918 | 23 / 608 |
| Ashenreach: inside a home, noon | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 919 | 1411 | 48 / 669 |
| Graymourne: square, noon | 33.2 | - | - | - | - | - | - | - | - | - | - | - | 1425 | 6921 | 109 / 562 |
| Graymourne: square, midnight | 28.8 | - | - | - | - | - | - | - | - | - | - | - | 1585 | 6377 | 87 / 499 |
| Graymourne: street, noon | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 858 | 5012 | 19 / 564 |
| Graymourne: street, midnight | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 1206 | 4880 | 18 / 507 |
| Graymourne: inside a home, noon | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 715 | 1379 | 34 / 556 |
| Vel Morrath: square, noon | 31.6 | - | - | - | - | - | - | - | - | - | - | - | 1432 | 6728 | 138 / 699 |
| Vel Morrath: square, midnight | 27.7 | - | - | - | - | - | - | - | - | - | - | - | 1349 | 3676 | 74 / 619 |
| Vel Morrath: street, noon | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 1296 | 1824 | 26 / 683 |
| Vel Morrath: street, midnight | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 2016 | 4987 | 73 / 642 |
| Vel Morrath: inside a home, noon | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 1230 | 1439 | 27 / 696 |
| Kethrys Spire: square, noon | 32.3 | - | - | - | - | - | - | - | - | - | - | - | 2021 | 6660 | 106 / 715 |
| Kethrys Spire: square, midnight | 22.3 | - | - | - | - | - | - | - | - | - | - | - | 2211 | 2621 | 49 / 626 |
| Kethrys Spire: street, noon | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 878 | 4221 | 28 / 687 |
| Kethrys Spire: street, midnight | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 1238 | 4217 | 26 / 632 |
| Kethrys Spire: inside a home, noon | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 860 | 1231 | 25 / 694 |
| Heaven: square, noon | 31.9 | - | - | - | - | - | - | - | - | - | - | - | 1838 | 5838 | 90 / 493 |
| Heaven: square, midnight | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 1708 | 3310 | 38 / 410 |
| Heaven: street, noon | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 1353 | 3016 | 30 / 469 |
| Heaven: street, midnight | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 1567 | 3422 | 29 / 402 |
| Heaven: inside a home, noon | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 1213 | 1524 | 33 / 475 |
| grasslands | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 694 | 687 | 3 / 274 |
| grasslands: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 717 | 620 | 2 / 299 |
| meadows | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 737 | 1255 | 24 / 248 |
| meadows: running | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 693 | 1141 | 16 / 248 |
| farms | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 817 | 1776 | 22 / 265 |
| farms: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 755 | 1471 | 22 / 265 |
| savannahs | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 702 | 1108 | 7 / 188 |
| savannahs: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 671 | 1032 | 7 / 188 |
| hills | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 644 | 1389 | 12 / 197 |
| hills: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 593 | 779 | 4 / 197 |
| mountains | 20.5 | - | - | - | - | - | - | - | - | - | - | - | 389 | 435 | 1 / 97 |
| mountains: running | 21.1 | - | - | - | - | - | - | - | - | - | - | - | 392 | 547 | 1 / 97 |
| tundras | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 786 | 5064 | 29 / 201 |
| tundras: running | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 857 | 4930 | 34 / 214 |
| plains | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 890 | 1277 | 30 / 409 |
| plains: running | 21.5 | - | - | - | - | - | - | - | - | - | - | - | 783 | 538 | 12 / 409 |
| pine forests | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 685 | 462 | 3 / 282 |
| pine forests: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 648 | 484 | 3 / 282 |
| temperate autumn forests | 31.4 | - | - | - | - | - | - | - | - | - | - | - | 582 | 670 | 3 / 244 |
| temperate autumn forests: running | 30.4 | - | - | - | - | - | - | - | - | - | - | - | 697 | 544 | 2 / 299 |
| marshes | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 790 | 1018 | 1 / 154 |
| marshes: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 805 | 825 | 1 / 160 |
| wetlands | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 733 | 935 | 7 / 226 |
| wetlands: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 703 | 840 | 6 / 226 |
| mountains and peaks | 21.2 | - | - | - | - | - | - | - | - | - | - | - | 456 | 1041 | 4 / 98 |
| mountains and peaks: running | 20.9 | - | - | - | - | - | - | - | - | - | - | - | 389 | 672 | 3 / 98 |
| volcanoes | 20.7 | - | - | - | - | - | - | - | - | - | - | - | 591 | 749 | 10 / 658 |
| volcanoes: running | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 609 | 705 | 11 / 668 |
| coastal regions | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 755 | 2969 | 34 / 130 |
| coastal regions: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 723 | 3084 | 36 / 130 |
| arctic regions | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 576 | 890 | 1 / 174 |
| arctic regions: running | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 600 | 2591 | 5 / 174 |
| canyons | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 897 | 1622 | 30 / 428 |
| canyons: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 863 | 1395 | 29 / 428 |
| mesas | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 709 | 1050 | 15 / 361 |
| mesas: running | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 650 | 950 | 15 / 389 |
| canyon networks | 18.8 | - | - | - | - | - | - | - | - | - | - | - | 568 | 435 | 1 / 277 |
| cold steppes | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 627 | 684 | 1 / 194 |
| cold steppes: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 675 | 1420 | 9 / 194 |
| highland moorland: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 689 | 1546 | 6 / 244 |
| boreal pine forest | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 665 | 534 | 2 / 299 |
| boreal pine forest: running | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 664 | 695 | 6 / 299 |
| temperate aspen | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 654 | 766 | 17 / 234 |
| temperate aspen: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 618 | 692 | 13 / 234 |
| volcanic tundra | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 839 | 4475 | 28 / 280 |
| volcanic tundra: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 719 | 3349 | 20 / 280 |
| burned plain | 22.1 | - | - | - | - | - | - | - | - | - | - | - | 651 | 907 | 3 / 210 |
| burned plain: running | 22.4 | - | - | - | - | - | - | - | - | - | - | - | 617 | 828 | 6 / 210 |
| geothermal caldera | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 770 | 6107 | 19 / 287 |
| geothermal caldera: running | 27.8 | - | - | - | - | - | - | - | - | - | - | - | 844 | 7559 | 25 / 302 |
| glacial | 34.2 | - | - | - | - | - | - | - | - | - | - | - | 1475 | 6845 | 103 / 711 |
| glacial: running | 31.3 | - | - | - | - | - | - | - | - | - | - | - | 1881 | 6526 | 102 / 712 |
| taigas | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 602 | 1094 | 7 / 184 |
| taigas: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 623 | 1270 | 7 / 204 |
| rocky coastal | 19.0 | - | - | - | - | - | - | - | - | - | - | - | 448 | 1096 | 7 / 204 |
| rocky coastal: running | 19.4 | - | - | - | - | - | - | - | - | - | - | - | 437 | 1061 | 7 / 204 |
| mistward_castle: first hall | 20.0 | - | - | - | - | - | - | - | - | - | - | - | 378 | 112 | 4 / 31 |
| heaven_fortress: first hall | 20.2 | - | - | - | - | - | - | - | - | - | - | - | 239 | 105 | 3 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 3840x2160 (Development, crowd Medium)

Measured 2026-12-09 01:06 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_dev_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.5 | 41.6 | 57.4 | 29.6 | 35.1 | 18.8 | 34.0 | 414 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 34.0 | 31.1 | 32.6 | 19.0 | 29.4 | 12.2 | 27.7 | 510 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 30.2 | 36.9 | 37.8 | 17.3 | 33.0 | 10.3 | 31.6 | 454 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 35.1 | 29.8 | 30.5 | 15.2 | 28.5 | 9.5 | 27.1 | 527 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 34.8 | 33.5 | 34.9 | 20.5 | 28.7 | 12.1 | 27.4 | 522 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 27.1 | 42.0 | 47.4 | 28.2 | 35.9 | 18.7 | 35.3 | 407 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 32.2 | 34.4 | 40.4 | 24.4 | 29.7 | 15.8 | 29.4 | 483 | 35.0, -0.0 | burned plain |
| Ashenreach: street, noon | 32.6 | 33.5 | 37.3 | 19.4 | 30.6 | 11.2 | 29.2 | 489 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 37.3 | 28.4 | 29.0 | 16.6 | 26.8 | 10.6 | 25.4 | 560 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 34.5 | 34.4 | 45.9 | 25.5 | 13.6 | 13.2 | 24.6 | 518 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 27.2 | 40.2 | 41.5 | 21.9 | 36.8 | 15.0 | 35.4 | 408 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 32.5 | 32.6 | 33.9 | 17.9 | 30.8 | 13.2 | 29.4 | 488 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 33.1 | 33.4 | 34.8 | 13.9 | 30.2 | 10.0 | 28.7 | 497 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 38.7 | 27.4 | 28.2 | 11.4 | 25.8 | 9.2 | 24.4 | 581 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 35.3 | 31.9 | 32.8 | 16.4 | 28.3 | 11.5 | 26.9 | 531 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 27.9 | 39.3 | 40.8 | 25.8 | 35.8 | 17.0 | 34.4 | 420 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 32.2 | 32.6 | 33.5 | 21.2 | 31.1 | 14.8 | 29.8 | 483 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 29.6 | 37.3 | 38.2 | 20.5 | 33.8 | 12.4 | 32.3 | 445 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 35.7 | 29.3 | 30.0 | 17.7 | 28.0 | 11.9 | 26.6 | 536 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 37.2 | 30.6 | 37.5 | 21.8 | 23.1 | 14.0 | 25.3 | 558 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 25.7 | 44.5 | 53.7 | 33.1 | 38.0 | 19.9 | 36.9 | 386 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 32.0 | 33.9 | 39.6 | 26.3 | 30.9 | 15.9 | 29.7 | 480 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 31.0 | 35.2 | 40.3 | 22.2 | 31.9 | 11.5 | 30.7 | 466 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 38.0 | 28.0 | 29.0 | 19.2 | 26.3 | 11.6 | 24.9 | 571 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 35.9 | 30.8 | 39.8 | 23.9 | 25.7 | 12.4 | 26.4 | 539 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 25.6 | 44.9 | 60.2 | 30.4 | 38.5 | 17.6 | 36.8 | 384 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 33.6 | 33.1 | 35.3 | 26.6 | 11.9 | 11.0 | 24.6 | 505 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 32.2 | 34.1 | 36.3 | 26.8 | 29.2 | 13.6 | 29.4 | 484 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 33.1 | 32.2 | 34.2 | 25.4 | 30.2 | 12.9 | 28.6 | 497 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 32.7 | 34.7 | 37.8 | 27.1 | 16.7 | 12.1 | 26.6 | 492 | 57.1, -55.5 | volcanoes |
| grasslands | 35.5 | 29.6 | 30.2 | 11.9 | 28.1 | 8.3 | 26.9 | 534 | 4.5, -0.4 | grasslands |
| grasslands: running | 34.9 | 30.3 | 31.8 | 13.3 | 28.4 | 8.4 | 27.3 | 1049 | 4.4, -0.3 (106 m run) | grasslands |
| meadows | 35.5 | 30.0 | 30.8 | 11.7 | 28.2 | 7.4 | 26.9 | 532 | 6.4, 5.9 | meadows |
| meadows: running | 38.7 | 28.1 | 29.3 | 11.6 | 25.9 | 7.5 | 24.6 | 1160 | 6.4, 6.0 (104 m run) | meadows |
| farms | 34.7 | 30.5 | 31.4 | 12.6 | 28.8 | 8.1 | 27.6 | 521 | 1.5, -1.2 | farms |
| farms: running | 34.0 | 31.3 | 32.0 | 12.3 | 29.4 | 8.4 | 28.1 | 1021 | 1.6, -1.1 (106 m run) | farms |
| savannahs | 37.6 | 28.1 | 28.9 | 9.7 | 26.6 | 7.8 | 25.5 | 565 | -6.8, -17.3 | savannahs |
| savannahs: running | 37.2 | 29.3 | 31.1 | 10.4 | 26.9 | 8.1 | 25.7 | 1117 | -6.6, -17.3 (105 m run) | savannahs |
| hills | 36.3 | 29.4 | 30.3 | 10.9 | 27.6 | 7.7 | 26.4 | 544 | -9.7, 5.3 | hills |
| hills: running | 37.8 | 28.7 | 29.6 | 11.1 | 26.5 | 7.5 | 25.4 | 1134 | -9.7, 5.3 (24 m run) | hills |
| mountains | 43.2 | 24.7 | 25.4 | 5.7 | 23.1 | 6.2 | 22.0 | 648 | 10.5, 0.4 | mountains |
| mountains: running | 40.6 | 26.7 | 27.6 | 5.7 | 24.6 | 6.2 | 23.5 | 1220 | 10.5, 0.5 (104 m run) | mountains |
| tundras | 31.6 | 34.3 | 35.4 | 31.5 | 14.1 | 12.7 | 29.3 | 474 | 59.3, -10.2 | tundras |
| tundras: running | 30.5 | 36.3 | 40.0 | 32.5 | 14.9 | 13.0 | 29.5 | 916 | 59.4, -10.2 (106 m run) | tundras |
| plains | 35.3 | 30.0 | 30.7 | 19.2 | 28.3 | 10.8 | 26.9 | 530 | 0.7, -8.0 | plains |
| plains: running | 37.5 | 30.3 | 33.8 | 22.7 | 22.3 | 11.5 | 25.0 | 1124 | 0.7, -7.9 (73 m run) | plains |
| pine forests | 35.6 | 29.8 | 30.5 | 12.8 | 28.1 | 8.0 | 27.0 | 534 | 31.2, -16.9 | pine forests |
| pine forests: running | 34.6 | 31.1 | 32.0 | 13.1 | 28.9 | 8.1 | 27.7 | 1039 | 31.3, -17.0 (105 m run) | pine forests |
| temperate autumn forests | 29.3 | 40.6 | 41.9 | 16.4 | 34.1 | 11.4 | 32.8 | 441 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 29.2 | 41.5 | 43.5 | 17.5 | 33.7 | 11.4 | 32.9 | 877 | 13.3, -38.6 (105 m run) | temperate autumn forests |
| marshes | 36.4 | 29.1 | 29.9 | 10.5 | 27.5 | 8.6 | 26.1 | 546 | 24.6, 13.0 | marshes |
| marshes: running | 36.5 | 29.1 | 30.2 | 11.2 | 27.4 | 8.2 | 26.0 | 1095 | 24.7, 13.0 (90 m run) | marshes |
| wetlands | 33.4 | 32.3 | 33.2 | 12.3 | 29.9 | 8.1 | 28.8 | 502 | 20.7, 18.4 | wetlands |
| wetlands: running | 35.5 | 31.8 | 33.3 | 12.7 | 28.2 | 8.2 | 27.0 | 1064 | 20.7, 18.5 (90 m run) | wetlands |
| mountains and peaks | 42.4 | 25.0 | 25.8 | 5.5 | 23.6 | 6.0 | 22.5 | 636 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 42.7 | 25.2 | 26.2 | 5.8 | 23.4 | 6.2 | 22.3 | 1282 | -15.1, -17.8 (71 m run) | mountains and peaks |
| volcanoes | 16.3 | 68.4 | 76.2 | 61.5 | 25.8 | 16.7 | 22.3 | 300 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 16.0 | 71.1 | 81.9 | 62.5 | 27.8 | 16.8 | 23.1 | 480 | 61.5, -55.4 (106 m run) | volcanoes |
| coastal regions | 35.4 | 30.4 | 31.0 | 8.0 | 28.2 | 6.8 | 27.0 | 532 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 36.2 | 29.4 | 30.6 | 7.9 | 27.6 | 6.6 | 26.4 | 1088 | -30.7, -1.2 (106 m run) | coastal regions |
| arctic regions | 34.4 | 31.0 | 31.7 | 9.3 | 29.1 | 9.1 | 28.1 | 516 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 33.6 | 31.6 | 32.3 | 9.5 | 29.8 | 9.2 | 28.7 | 1008 | 83.9, 19.1 (105 m run) | arctic regions |
| canyons | 38.9 | 27.1 | 28.0 | 17.0 | 25.7 | 9.3 | 24.5 | 584 | -8.0, -8.7 | canyons |
| canyons: running | 38.7 | 27.4 | 28.5 | 17.7 | 25.8 | 9.3 | 24.6 | 1161 | -8.1, -8.8 (105 m run) | canyons |
| mesas | 38.0 | 27.8 | 29.0 | 16.6 | 26.3 | 9.1 | 25.0 | 571 | -16.4, 4.6 | mesas |
| mesas: running | 37.5 | 29.5 | 32.3 | 18.1 | 26.4 | 9.6 | 25.3 | 1126 | -16.3, 4.6 (104 m run) | mesas |
| canyon networks | 46.2 | 23.3 | 24.6 | 15.8 | 21.6 | 7.9 | 20.5 | 693 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped: not measured: she was moved 13324 m in a frame | | | | | | | | | |
| cold steppes | 36.8 | 28.6 | 29.4 | 11.7 | 27.1 | 9.4 | 25.9 | 553 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 36.4 | 29.2 | 30.4 | 12.0 | 27.4 | 9.6 | 26.1 | 1094 | 39.9, 34.7 (106 m run) | cold steppes |
| highland moorland | 37.2 | 28.3 | 29.1 | 14.5 | 26.9 | 10.6 | 25.7 | 558 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 36.2 | 29.2 | 31.7 | 15.8 | 27.4 | 10.3 | 26.3 | 1086 | 26.7, 19.3 (105 m run) | highland moorland |
| boreal pine forest | 34.0 | 31.0 | 31.9 | 16.4 | 29.4 | 8.6 | 28.2 | 510 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 33.4 | 31.6 | 32.5 | 16.0 | 30.0 | 8.3 | 28.8 | 1001 | 52.5, -23.5 (105 m run) | boreal pine forest |
| temperate aspen | 38.4 | 28.2 | 29.1 | 11.0 | 26.1 | 8.1 | 24.9 | 576 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 38.2 | 28.3 | 29.5 | 10.9 | 26.2 | 8.1 | 25.0 | 1146 | 31.3, -10.2 (105 m run) | temperate aspen |
| volcanic tundra | 33.9 | 32.3 | 34.0 | 29.4 | 11.6 | 11.9 | 27.8 | 509 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 33.8 | 32.6 | 34.4 | 29.6 | 11.1 | 12.0 | 27.3 | 1014 | 61.6, -0.8 (100 m run) | volcanic tundra |
| burned plain | 38.0 | 27.8 | 28.6 | 10.7 | 26.3 | 7.6 | 25.2 | 571 | 37.5, 0.0 | burned plain |
| burned plain: running | 37.9 | 28.1 | 28.8 | 10.8 | 26.4 | 7.6 | 25.2 | 1137 | 37.5, 0.1 (105 m run) | burned plain |
| geothermal caldera | 32.8 | 32.2 | 33.1 | 13.9 | 30.5 | 10.5 | 29.4 | 493 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 31.7 | 34.4 | 36.3 | 15.3 | 31.5 | 10.9 | 30.3 | 951 | 27.9, -43.8 (105 m run) | geothermal caldera |
| glacial | 26.5 | 41.3 | 49.6 | 29.8 | 37.5 | 18.2 | 35.9 | 398 | 76.3, -35.0 | glacial |
| glacial: running | 26.9 | 45.6 | 51.9 | 30.3 | 34.9 | 17.6 | 35.3 | 807 | 76.3, -35.1 (9 m run) | glacial |
| taigas | 34.7 | 31.1 | 32.2 | 15.5 | 28.8 | 8.9 | 27.5 | 521 | 67.6, 20.8 | taigas |
| taigas: running | 33.3 | 33.2 | 35.4 | 17.6 | 29.8 | 10.2 | 28.7 | 999 | 67.7, 20.9 (105 m run) | taigas |
| rocky coastal | 46.3 | 23.5 | 24.7 | 8.8 | 21.6 | 7.1 | 20.5 | 695 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 45.4 | 24.1 | 25.7 | 9.1 | 22.0 | 7.2 | 20.9 | 1362 | -22.8, -13.1 (105 m run) | rocky coastal |
| mistward_castle: first hall | 45.4 | 23.0 | 23.5 | 7.6 | 22.0 | 7.3 | 21.0 | 681 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 45.3 | 23.0 | 23.6 | 4.5 | 22.1 | 6.0 | 21.1 | 680 | 0.0, 0.0 | - |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.6 | 35.1 | 18.8 | 34.0 | 60 | 39 | 89 | 16 | 32 | 61 | 9.52 | 6 | 89 | 81-95 | 4 |
| Brokenspire: square, midnight | 19.0 | 29.4 | 12.1 | 27.7 | 54 | 30 | 73 | 16 | 28 | 55 | 6.28 | 9 | 62 | 49-77 | 9 |
| Brokenspire: street, noon | 17.3 | 33.0 | 10.3 | 31.6 | 45 | 29 | 56 | 16 | 23 | 46 | 5.13 | 9 | 51 | 38-73 | 10 |
| Brokenspire: street, midnight | 15.2 | 28.5 | 9.5 | 27.1 | 48 | 30 | 65 | 16 | 22 | 45 | 4.99 | 10 | 51 | 38-70 | 9 |
| Brokenspire: inside a home, noon | 20.5 | 28.7 | 12.1 | 27.4 | 56 | 36 | 79 | 17 | 29 | 60 | 6.73 | 8 | 63 | 51-80 | 9 |
| Ashenreach: square, noon | 28.2 | 35.9 | 18.7 | 35.3 | 63 | 33 | 80 | 17 | 31 | 65 | 7.20 | 9 | 67 | 53-82 | 8 |
| Ashenreach: square, midnight | 24.4 | 29.7 | 15.8 | 29.4 | 61 | 34 | 83 | 17 | 31 | 61 | 7.27 | 8 | 71 | 60-86 | 8 |
| Ashenreach: street, noon | 19.4 | 30.6 | 11.2 | 29.2 | 60 | 33 | 71 | 17 | 23 | 51 | 5.65 | 11 | 55 | 41-76 | 10 |
| Ashenreach: street, midnight | 16.6 | 26.8 | 10.6 | 25.4 | 59 | 33 | 73 | 17 | 23 | 51 | 5.64 | 10 | 55 | 41-78 | 10 |
| Ashenreach: inside a home, noon | 25.5 | 13.6 | 13.3 | 24.6 | 72 | 42 | 87 | 17 | 31 | 68 | 7.29 | 10 | 72 | 59-87 | 8 |
| Graymourne: square, noon | 21.9 | 36.8 | 15.0 | 35.4 | 43 | 29 | 73 | 17 | 28 | 57 | 6.29 | 7 | 62 | 50-79 | 9 |
| Graymourne: square, midnight | 17.9 | 30.8 | 13.3 | 29.4 | 43 | 27 | 73 | 17 | 25 | 50 | 5.81 | 7 | 58 | 44-81 | 10 |
| Graymourne: street, noon | 13.9 | 30.2 | 10.0 | 28.7 | 42 | 32 | 64 | 17 | 23 | 47 | 5.37 | 8 | 58 | 45-75 | 10 |
| Graymourne: street, midnight | 11.4 | 25.8 | 9.2 | 24.5 | 41 | 32 | 71 | 17 | 22 | 47 | 5.35 | 8 | 54 | 42-74 | 10 |
| Graymourne: inside a home, noon | 16.4 | 28.3 | 11.5 | 26.9 | 45 | 34 | 76 | 17 | 27 | 56 | 6.41 | 7 | 65 | 54-81 | 8 |
| Vel Morrath: square, noon | 25.8 | 35.8 | 17.0 | 34.4 | 54 | 31 | 80 | 17 | 30 | 63 | 6.85 | 8 | 64 | 50-80 | 9 |
| Vel Morrath: square, midnight | 21.2 | 31.1 | 14.8 | 29.8 | 51 | 34 | 65 | 17 | 27 | 57 | 6.19 | 8 | 62 | 47-79 | 9 |
| Vel Morrath: street, noon | 20.5 | 33.8 | 12.4 | 32.3 | 49 | 31 | 68 | 17 | 24 | 51 | 5.78 | 9 | 56 | 42-77 | 10 |
| Vel Morrath: street, midnight | 17.7 | 28.0 | 11.9 | 26.6 | 51 | 32 | 83 | 17 | 26 | 55 | 6.29 | 8 | 61 | 47-78 | 9 |
| Vel Morrath: inside a home, noon | 21.8 | 23.2 | 14.0 | 25.3 | 64 | 44 | 92 | 17 | 31 | 67 | 7.37 | 9 | 71 | 59-87 | 8 |
| Kethrys Spire: square, noon | 33.1 | 38.0 | 19.9 | 36.9 | 65 | 36 | 89 | 17 | 35 | 68 | 7.93 | 8 | 78 | 67-91 | 7 |
| Kethrys Spire: square, midnight | 26.3 | 30.9 | 15.9 | 29.7 | 60 | 39 | 84 | 17 | 34 | 65 | 7.62 | 8 | 74 | 65-88 | 7 |
| Kethrys Spire: street, noon | 22.2 | 31.9 | 11.5 | 30.7 | 56 | 31 | 72 | 17 | 28 | 57 | 6.35 | 9 | 62 | 48-77 | 9 |
| Kethrys Spire: street, midnight | 19.2 | 26.3 | 11.6 | 24.9 | 56 | 35 | 78 | 17 | 28 | 58 | 6.56 | 8 | 66 | 52-83 | 9 |
| Kethrys Spire: inside a home, noon | 23.9 | 25.7 | 12.4 | 26.4 | 66 | 46 | 88 | 17 | 34 | 69 | 7.81 | 8 | 75 | 63-89 | 7 |
| Heaven: square, noon | 30.4 | 38.5 | 17.6 | 36.8 | 49 | 29 | 78 | 18 | 31 | 60 | 7.26 | 7 | 67 | 55-85 | 9 |
| Heaven: square, midnight | 26.6 | 11.9 | 11.0 | 24.6 | 55 | 32 | 64 | 18 | 31 | 67 | 7.15 | 8 | 68 | 53-85 | 10 |
| Heaven: street, noon | 26.8 | 29.2 | 13.6 | 29.4 | 55 | 34 | 89 | 18 | 35 | 68 | 8.17 | 7 | 77 | 67-89 | 6 |
| Heaven: street, midnight | 25.4 | 30.2 | 12.9 | 28.7 | 53 | 31 | 72 | 18 | 32 | 63 | 7.45 | 7 | 69 | 56-83 | 8 |
| Heaven: inside a home, noon | 27.1 | 16.7 | 12.1 | 26.6 | 55 | 39 | 72 | 18 | 33 | 71 | 7.72 | 7 | 74 | 60-89 | 8 |
| grasslands | 11.9 | 28.1 | 8.3 | 26.9 | 40 | 26 | 59 | 18 | 11 | 32 | 3.32 | 12 | 37 | 24-58 | 10 |
| grasslands: running | 13.3 | 28.4 | 8.4 | 27.3 | 44 | 28 | 59 | 18 | 12 | 35 | 3.83 | 11 | 42 | 28-65 | 11 |
| meadows | 11.7 | 28.2 | 7.4 | 26.9 | 40 | 28 | 53 | 18 | 11 | 31 | 3.26 | 12 | 35 | 23-60 | 11 |
| meadows: running | 11.6 | 25.9 | 7.5 | 24.6 | 42 | 29 | 61 | 18 | 12 | 35 | 3.57 | 12 | 38 | 26-60 | 10 |
| farms | 12.5 | 28.8 | 8.1 | 27.6 | 39 | 26 | 60 | 18 | 12 | 34 | 3.40 | 12 | 39 | 23-56 | 11 |
| farms: running | 12.3 | 29.4 | 8.4 | 28.2 | 40 | 26 | 60 | 18 | 12 | 33 | 3.49 | 11 | 38 | 24-59 | 11 |
| savannahs | 9.7 | 26.6 | 7.8 | 25.5 | 34 | 27 | 55 | 18 | 10 | 29 | 2.94 | 12 | 31 | 18-48 | 9 |
| savannahs: running | 10.4 | 26.9 | 8.1 | 25.7 | 37 | 28 | 60 | 18 | 9 | 30 | 3.62 | 10 | 41 | 26-59 | 10 |
| hills | 10.9 | 27.6 | 7.7 | 26.4 | 38 | 27 | 60 | 18 | 11 | 31 | 3.21 | 12 | 37 | 23-56 | 12 |
| hills: running | 11.1 | 26.5 | 7.5 | 25.4 | 38 | 28 | 60 | 18 | 11 | 31 | 3.25 | 12 | 38 | 24-57 | 10 |
| mountains | 5.7 | 23.1 | 6.2 | 22.0 | 23 | 31 | 65 | 18 | 10 | 28 | 3.04 | 7 | 37 | 24-53 | 10 |
| mountains: running | 5.7 | 24.6 | 6.2 | 23.5 | 21 | 30 | 54 | 18 | 10 | 27 | 2.91 | 7 | 33 | 21-53 | 10 |
| tundras | 31.5 | 14.1 | 12.7 | 29.3 | 62 | 32 | 74 | 18 | 32 | 71 | 7.52 | 8 | 78 | 67-90 | 7 |
| tundras: running | 32.5 | 14.9 | 13.0 | 29.5 | 59 | 31 | 70 | 18 | 33 | 72 | 7.57 | 8 | 73 | 56-88 | 9 |
| plains | 19.2 | 28.3 | 10.8 | 26.9 | 63 | 31 | 68 | 18 | 14 | 39 | 4.13 | 15 | 43 | 26-65 | 12 |
| plains: running | 22.7 | 22.3 | 11.5 | 25.0 | 77 | 36 | 80 | 18 | 16 | 47 | 5.38 | 14 | 56 | 40-77 | 11 |
| pine forests | 12.8 | 28.1 | 8.0 | 27.0 | 43 | 29 | 61 | 18 | 11 | 30 | 3.29 | 13 | 36 | 21-56 | 11 |
| pine forests: running | 13.1 | 28.9 | 8.1 | 27.7 | 43 | 29 | 61 | 18 | 10 | 29 | 3.26 | 13 | 37 | 22-59 | 11 |
| temperate autumn forests | 16.4 | 34.1 | 11.4 | 32.8 | 42 | 24 | 58 | 18 | 13 | 33 | 3.69 | 12 | 40 | 26-66 | 12 |
| temperate autumn forests: running | 17.5 | 33.7 | 11.4 | 32.9 | 43 | 25 | 53 | 18 | 14 | 35 | 3.75 | 12 | 37 | 22-63 | 11 |
| marshes | 10.5 | 27.5 | 8.6 | 26.1 | 32 | 26 | 64 | 18 | 14 | 34 | 3.72 | 9 | 38 | 25-60 | 10 |
| marshes: running | 11.2 | 27.4 | 8.2 | 26.0 | 34 | 28 | 59 | 18 | 15 | 36 | 3.92 | 9 | 40 | 28-60 | 9 |
| wetlands | 12.3 | 29.9 | 8.0 | 28.7 | 35 | 25 | 59 | 18 | 13 | 35 | 3.72 | 9 | 38 | 25-58 | 10 |
| wetlands: running | 12.7 | 28.2 | 8.2 | 27.0 | 39 | 28 | 62 | 18 | 14 | 39 | 4.03 | 10 | 41 | 27-62 | 10 |
| mountains and peaks | 5.5 | 23.6 | 6.0 | 22.5 | 21 | 30 | 60 | 18 | 10 | 27 | 2.98 | 7 | 32 | 20-56 | 10 |
| mountains and peaks: running | 5.8 | 23.4 | 6.2 | 22.3 | 22 | 32 | 61 | 18 | 10 | 28 | 3.02 | 7 | 34 | 23-55 | 9 |
| volcanoes | 61.4 | 25.8 | 16.7 | 22.3 | 40 | 19 | 45 | 18 | 41 | 83 | 8.50 | 5 | 80 | 60-92 | 10 |
| volcanoes: running | 62.5 | 27.8 | 16.8 | 23.1 | 40 | 20 | 42 | 18 | 41 | 82 | 8.45 | 5 | 78 | 61-91 | 9 |
| coastal regions | 8.0 | 28.2 | 6.8 | 27.0 | 24 | 26 | 58 | 18 | 10 | 27 | 2.83 | 9 | 37 | 22-62 | 12 |
| coastal regions: running | 7.9 | 27.6 | 6.6 | 26.4 | 27 | 26 | 52 | 18 | 10 | 27 | 2.89 | 9 | 31 | 19-49 | 9 |
| arctic regions | 9.3 | 29.1 | 9.1 | 28.1 | 30 | 24 | 56 | 18 | 8 | 26 | 2.62 | 11 | 35 | 19-59 | 14 |
| arctic regions: running | 9.5 | 29.8 | 9.2 | 28.7 | 29 | 24 | 56 | 18 | 8 | 26 | 2.50 | 12 | 35 | 19-60 | 14 |
| canyons | 17.0 | 25.7 | 9.3 | 24.5 | 61 | 32 | 72 | 18 | 13 | 38 | 4.07 | 15 | 43 | 28-64 | 11 |
| canyons: running | 17.7 | 25.8 | 9.3 | 24.6 | 64 | 31 | 66 | 18 | 13 | 36 | 3.91 | 16 | 40 | 24-63 | 12 |
| mesas | 16.6 | 26.3 | 9.1 | 25.0 | 60 | 32 | 63 | 18 | 12 | 35 | 3.70 | 16 | 40 | 24-64 | 12 |
| mesas: running | 18.1 | 26.4 | 9.6 | 25.3 | 63 | 33 | 66 | 18 | 12 | 38 | 4.44 | 14 | 45 | 30-67 | 11 |
| canyon networks | 15.8 | 21.6 | 7.9 | 20.5 | 67 | 36 | 76 | 18 | 12 | 37 | 4.02 | 17 | 42 | 26-68 | 12 |
| cold steppes | 11.6 | 27.1 | 9.4 | 25.9 | 37 | 26 | 62 | 18 | 14 | 34 | 3.80 | 10 | 38 | 24-63 | 11 |
| cold steppes: running | 12.0 | 27.4 | 9.6 | 26.1 | 37 | 27 | 65 | 18 | 15 | 38 | 4.06 | 9 | 42 | 29-65 | 10 |
| highland moorland | 14.5 | 26.9 | 10.6 | 25.7 | 43 | 30 | 66 | 18 | 18 | 46 | 4.63 | 9 | 44 | 28-72 | 12 |
| highland moorland: running | 15.8 | 27.4 | 10.3 | 26.3 | 45 | 30 | 68 | 18 | 18 | 45 | 4.77 | 10 | 47 | 33-72 | 11 |
| boreal pine forest | 16.4 | 29.4 | 8.6 | 28.2 | 43 | 28 | 62 | 18 | 18 | 43 | 4.53 | 9 | 46 | 29-67 | 10 |
| boreal pine forest: running | 16.0 | 30.0 | 8.3 | 28.7 | 40 | 27 | 58 | 18 | 18 | 43 | 4.50 | 9 | 44 | 27-63 | 11 |
| temperate aspen | 11.0 | 26.1 | 8.1 | 24.9 | 42 | 29 | 60 | 18 | 12 | 33 | 3.48 | 12 | 36 | 23-62 | 11 |
| temperate aspen: running | 10.9 | 26.2 | 8.1 | 25.0 | 39 | 29 | 64 | 18 | 12 | 37 | 3.57 | 11 | 36 | 23-58 | 10 |
| volcanic tundra | 29.4 | 11.6 | 11.9 | 27.8 | 62 | 34 | 70 | 18 | 33 | 74 | 7.59 | 8 | 70 | 52-87 | 10 |
| volcanic tundra: running | 29.6 | 11.1 | 12.0 | 27.3 | 61 | 33 | 70 | 18 | 32 | 71 | 7.40 | 8 | 71 | 56-87 | 9 |
| burned plain | 10.7 | 26.3 | 7.6 | 25.2 | 39 | 27 | 57 | 18 | 10 | 30 | 3.03 | 13 | 32 | 17-48 | 10 |
| burned plain: running | 10.8 | 26.4 | 7.6 | 25.2 | 39 | 29 | 63 | 18 | 11 | 32 | 3.31 | 12 | 35 | 21-56 | 10 |
| geothermal caldera | 13.9 | 30.5 | 10.5 | 29.3 | 42 | 26 | 60 | 18 | 13 | 36 | 3.67 | 11 | 37 | 23-64 | 12 |
| geothermal caldera: running | 15.3 | 31.5 | 10.9 | 30.3 | 42 | 29 | 61 | 18 | 14 | 36 | 4.47 | 9 | 45 | 29-67 | 11 |
| glacial | 29.8 | 37.5 | 18.2 | 35.9 | 59 | 33 | 81 | 18 | 32 | 66 | 7.49 | 8 | 70 | 57-85 | 8 |
| glacial: running | 30.3 | 34.9 | 17.6 | 35.3 | 61 | 37 | 83 | 18 | 32 | 69 | 7.79 | 8 | 75 | 64-90 | 7 |
| taigas | 15.5 | 28.8 | 8.9 | 27.5 | 42 | 28 | 62 | 18 | 18 | 45 | 4.53 | 9 | 52 | 37-80 | 12 |
| taigas: running | 17.6 | 29.8 | 10.2 | 28.7 | 47 | 27 | 67 | 18 | 17 | 43 | 4.49 | 10 | 56 | 41-77 | 10 |
| rocky coastal | 8.9 | 21.6 | 7.1 | 20.5 | 39 | 37 | 74 | 18 | 11 | 33 | 3.58 | 11 | 46 | 28-72 | 13 |
| rocky coastal: running | 9.1 | 22.0 | 7.2 | 20.9 | 38 | 37 | 71 | 18 | 12 | 33 | 3.64 | 11 | 48 | 33-74 | 12 |
| mistward_castle: first hall | 7.6 | 22.0 | 7.3 | 21.0 | 25 | 31 | 69 | 16 | 16 | 35 | 3.94 | 6 | 39 | 27-55 | 9 |
| heaven_fortress: first hall | 4.4 | 22.1 | 6.0 | 21.1 | 17 | 25 | 58 | 15 | 11 | 24 | 2.67 | 6 | 30 | 20-50 | 9 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.29 | 0.29 | 0.77 | 0.23 | 0.04 | 0.00 | 0.07 | 0.12 | 0.64 | 0.00 | 0.00 | - |
| Brokenspire: square, midnight | 0.59 | 0.18 | 0.25 | 0.02 | 0.01 | 0.00 | 0.01 | 0.08 | 0.26 | 0.00 | 0.00 | - |
| Brokenspire: street, noon | 0.68 | 0.18 | 0.34 | 0.18 | 0.04 | 0.00 | 0.05 | 0.08 | 0.43 | 0.00 | 0.00 | - |
| Brokenspire: street, midnight | 0.41 | 0.17 | 0.11 | 0.01 | 0.03 | 0.00 | 0.01 | 0.07 | 0.21 | 0.00 | 0.00 | - |
| Brokenspire: inside a home, noon | 0.81 | 0.20 | 0.45 | 0.26 | 0.05 | 0.00 | 0.04 | 0.08 | 0.58 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 0.96 | 0.22 | 0.56 | 0.15 | 0.03 | 0.00 | 0.10 | 0.10 | 0.56 | 0.00 | 0.00 | - |
| Ashenreach: square, midnight | 0.56 | 0.17 | 0.25 | 0.03 | 0.02 | 0.00 | 0.02 | 0.07 | 0.35 | 0.00 | 0.00 | - |
| Ashenreach: street, noon | 1.04 | 0.19 | 0.72 | 0.59 | 0.03 | 0.00 | 0.04 | 0.06 | 0.56 | 0.00 | 0.00 | - |
| Ashenreach: street, midnight | 0.41 | 0.19 | 0.10 | 0.02 | 0.02 | 0.00 | 0.01 | 0.06 | 0.21 | 0.00 | 0.00 | - |
| Ashenreach: inside a home, noon | 1.69 | 0.27 | 1.22 | 0.91 | 0.04 | 0.00 | 0.07 | 0.10 | 0.73 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 1.01 | 0.24 | 0.54 | 0.07 | 0.03 | 0.00 | 0.09 | 0.13 | 0.84 | 0.00 | 0.00 | - |
| Graymourne: square, midnight | 0.58 | 0.18 | 0.23 | 0.02 | 0.01 | 0.00 | 0.02 | 0.10 | 0.41 | 0.00 | 0.00 | - |
| Graymourne: street, noon | 0.67 | 0.22 | 0.27 | 0.06 | 0.04 | 0.00 | 0.07 | 0.10 | 0.94 | 0.00 | 0.00 | - |
| Graymourne: street, midnight | 0.49 | 0.21 | 0.12 | 0.02 | 0.02 | 0.00 | 0.02 | 0.08 | 0.36 | 0.00 | 0.00 | - |
| Graymourne: inside a home, noon | 0.70 | 0.20 | 0.33 | 0.08 | 0.03 | 0.00 | 0.06 | 0.09 | 0.93 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.91 | 0.21 | 0.53 | 0.16 | 0.03 | 0.00 | 0.05 | 0.10 | 0.67 | 0.00 | 0.00 | - |
| Vel Morrath: square, midnight | 0.60 | 0.17 | 0.28 | 0.03 | 0.01 | 0.00 | 0.01 | 0.08 | 0.37 | 0.00 | 0.00 | - |
| Vel Morrath: street, noon | 0.98 | 0.19 | 0.63 | 0.40 | 0.04 | 0.00 | 0.08 | 0.08 | 0.80 | 0.00 | 0.00 | - |
| Vel Morrath: street, midnight | 0.55 | 0.19 | 0.22 | 0.03 | 0.03 | 0.00 | 0.01 | 0.08 | 0.29 | 0.00 | 0.00 | - |
| Vel Morrath: inside a home, noon | 1.12 | 0.24 | 0.70 | 0.40 | 0.03 | 0.00 | 0.08 | 0.10 | 0.81 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 1.18 | 0.27 | 0.71 | 0.27 | 0.03 | 0.00 | 0.11 | 0.10 | 0.93 | 0.00 | 0.00 | - |
| Kethrys Spire: square, midnight | 0.66 | 0.22 | 0.28 | 0.04 | 0.02 | 0.00 | 0.02 | 0.08 | 0.37 | 0.00 | 0.00 | - |
| Kethrys Spire: street, noon | 0.96 | 0.20 | 0.63 | 0.49 | 0.04 | 0.00 | 0.05 | 0.07 | 0.73 | 0.00 | 0.00 | - |
| Kethrys Spire: street, midnight | 0.43 | 0.20 | 0.11 | 0.01 | 0.02 | 0.00 | 0.02 | 0.06 | 0.29 | 0.00 | 0.00 | - |
| Kethrys Spire: inside a home, noon | 1.06 | 0.24 | 0.65 | 0.41 | 0.05 | 0.00 | 0.05 | 0.08 | 0.84 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.43 | 0.79 | 0.37 | 0.06 | 0.02 | 0.00 | 0.04 | 0.10 | 0.78 | 0.18 | 0.00 | - |
| Heaven: square, midnight | 1.35 | 0.94 | 0.22 | 0.02 | 0.01 | 0.00 | 0.01 | 0.09 | 0.38 | 0.97 | 0.00 | - |
| Heaven: street, noon | 0.96 | 0.47 | 0.26 | 0.12 | 0.03 | 0.00 | 0.04 | 0.09 | 0.72 | 0.16 | 0.00 | - |
| Heaven: street, midnight | 0.60 | 0.41 | 0.06 | 0.01 | 0.02 | 0.00 | 0.01 | 0.06 | 0.28 | 0.68 | 0.00 | - |
| Heaven: inside a home, noon | 1.27 | 0.71 | 0.33 | 0.14 | 0.03 | 0.00 | 0.03 | 0.09 | 0.77 | 0.36 | 0.00 | - |
| grasslands | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| grasslands: running | 0.32 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms: running | 0.17 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs: running | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains: running | 0.18 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras | 0.17 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras: running | 0.35 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| plains | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.44 | 0.00 | 0.00 | - |
| plains: running | 0.18 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.40 | 0.00 | 0.00 | - |
| pine forests | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| pine forests: running | 0.16 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests: running | 0.51 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| marshes | 0.17 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| marshes: running | 0.27 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands: running | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks: running | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.18 | 0.00 | 0.00 | - |
| volcanoes | 0.24 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanoes: running | 0.58 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions | 0.15 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions: running | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions | 0.13 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions: running | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons: running | 0.19 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyon networks | 0.20 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland: running | 0.25 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| boreal pine forest | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| boreal pine forest: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| temperate aspen | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate aspen: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra | 0.19 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra: running | 0.20 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain: running | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera | 0.16 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera: running | 0.27 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| glacial | 1.01 | 0.24 | 0.58 | 0.20 | 0.03 | 0.00 | 0.12 | 0.10 | 0.93 | 0.00 | 0.00 | - |
| glacial: running | 1.18 | 0.26 | 0.66 | 0.33 | 0.04 | 0.00 | 0.07 | 0.10 | 0.99 | 0.00 | 0.00 | - |
| taigas | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| taigas: running | 0.30 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal | 0.17 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal: running | 0.19 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mistward_castle: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| heaven_fortress: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 34.0 | 7.68 | 7.40 | 10.03 | 0.17 | 0.13 | 1.85 | 1.81 | 8.23 | 1.53 | 1.78 | 4.66 | 1609 | 6702 | 108 / 624 |
| Brokenspire: square, midnight | 27.7 | 0.03 | 5.83 | 7.76 | 0.17 | 0.17 | 0.95 | 1.75 | 8.27 | 2.10 | 2.22 | 3.58 | 1708 | 5054 | 64 / 557 |
| Brokenspire: street, noon | 31.6 | 6.45 | 7.86 | 8.06 | 0.17 | 0.12 | 0.91 | 1.56 | 8.21 | 1.25 | 1.75 | 3.36 | 1895 | 6969 | 102 / 645 |
| Brokenspire: street, midnight | 27.1 | 0.02 | 6.84 | 5.39 | 0.17 | 0.18 | 0.67 | 1.62 | 8.34 | 1.92 | 2.67 | 3.09 | 2019 | 5081 | 71 / 603 |
| Brokenspire: inside a home, noon | 27.4 | 6.42 | 4.27 | 8.30 | 0.13 | 0.12 | 0.53 | 1.54 | 8.24 | 1.49 | 0.75 | 3.06 | 740 | 1412 | 54 / 653 |
| Ashenreach: square, noon | 35.3 | 6.85 | 6.69 | 9.94 | 0.19 | 0.25 | 2.25 | 1.73 | 8.25 | 1.67 | 2.47 | 5.23 | 1646 | 7892 | 142 / 660 |
| Ashenreach: square, midnight | 29.4 | 0.02 | 4.65 | 8.73 | 0.18 | 0.38 | 1.53 | 1.75 | 8.27 | 2.74 | 2.81 | 4.28 | 1451 | 4702 | 73 / 600 |
| Ashenreach: street, noon | 29.2 | 5.77 | 4.54 | 8.25 | 0.17 | 0.13 | 0.90 | 1.57 | 8.22 | 1.37 | 2.37 | 3.25 | 895 | 3730 | 32 / 642 |
| Ashenreach: street, midnight | 25.4 | 0.02 | 4.83 | 6.17 | 0.19 | 0.19 | 0.73 | 1.63 | 8.36 | 1.97 | 3.27 | 2.76 | 1292 | 3923 | 23 / 600 |
| Ashenreach: inside a home, noon | 24.6 | 3.80 | 2.64 | 6.78 | 0.07 | 0.18 | 1.29 | 1.58 | 8.22 | 1.70 | 0.33 | 3.47 | 910 | 1406 | 46 / 660 |
| Graymourne: square, noon | 35.4 | 6.04 | 7.40 | 8.88 | 0.18 | 0.12 | 3.60 | 1.75 | 8.50 | 1.44 | 1.59 | 5.03 | 1439 | 7196 | 111 / 558 |
| Graymourne: square, midnight | 29.4 | 0.03 | 5.37 | 7.27 | 0.19 | 0.21 | 3.08 | 1.70 | 8.25 | 2.10 | 2.29 | 3.97 | 1591 | 6598 | 87 / 495 |
| Graymourne: street, noon | 28.7 | 4.79 | 5.25 | 8.08 | 0.11 | 0.13 | 1.96 | 1.55 | 8.24 | 1.42 | 1.28 | 2.83 | 863 | 5085 | 20 / 543 |
| Graymourne: street, midnight | 24.5 | 0.02 | 4.86 | 6.13 | 0.15 | 0.18 | 1.79 | 1.58 | 8.23 | 1.91 | 1.44 | 2.59 | 1194 | 4801 | 19 / 489 |
| Graymourne: inside a home, noon | 26.9 | 4.21 | 3.41 | 7.67 | 0.07 | 0.28 | 2.40 | 1.57 | 8.28 | 1.95 | 0.22 | 3.35 | 708 | 1381 | 36 / 539 |
| Vel Morrath: square, noon | 34.4 | 5.78 | 5.91 | 8.77 | 0.20 | 0.12 | 2.72 | 1.68 | 8.22 | 1.45 | 2.68 | 4.85 | 1237 | 5720 | 121 / 699 |
| Vel Morrath: square, midnight | 29.8 | 0.02 | 5.09 | 7.38 | 0.19 | 0.17 | 2.09 | 1.65 | 8.26 | 2.12 | 3.90 | 4.03 | 1396 | 4121 | 82 / 628 |
| Vel Morrath: street, noon | 32.3 | 6.20 | 8.59 | 8.10 | 0.15 | 0.15 | 1.50 | 1.60 | 8.24 | 1.45 | 0.57 | 3.46 | 1871 | 7093 | 112 / 679 |
| Vel Morrath: street, midnight | 26.6 | 0.03 | 6.71 | 5.96 | 0.14 | 0.22 | 0.97 | 1.63 | 8.40 | 2.13 | 1.42 | 3.27 | 2022 | 5358 | 80 / 643 |
| Vel Morrath: inside a home, noon | 25.3 | 3.81 | 3.31 | 7.30 | 0.07 | 0.14 | 1.26 | 1.65 | 8.26 | 1.69 | 0.34 | 3.61 | 1233 | 1765 | 30 / 700 |
| Kethrys Spire: square, noon | 36.9 | 6.69 | 5.78 | 8.84 | 0.14 | 0.18 | 3.38 | 1.79 | 8.22 | 2.31 | 0.85 | 6.23 | 2166 | 7048 | 111 / 713 |
| Kethrys Spire: square, midnight | 29.7 | 0.02 | 5.40 | 8.45 | 0.17 | 0.24 | 1.58 | 1.79 | 8.36 | 3.26 | 1.87 | 6.09 | 2489 | 6204 | 96 / 631 |
| Kethrys Spire: street, noon | 30.7 | 5.81 | 5.71 | 9.43 | 0.13 | 0.13 | 0.84 | 1.59 | 8.21 | 1.39 | 1.24 | 4.62 | 888 | 4295 | 31 / 691 |
| Kethrys Spire: street, midnight | 24.9 | 0.02 | 5.06 | 6.65 | 0.16 | 0.19 | 0.63 | 1.65 | 8.25 | 1.90 | 1.46 | 3.40 | 1283 | 4228 | 25 / 648 |
| Kethrys Spire: inside a home, noon | 26.4 | 3.96 | 3.66 | 7.44 | 0.07 | 0.13 | 0.77 | 1.56 | 8.20 | 1.74 | 0.74 | 4.61 | 841 | 1209 | 26 / 716 |
| Heaven: square, noon | 36.8 | 5.81 | 6.46 | 9.20 | 1.52 | 2.24 | 4.28 | 1.58 | 8.31 | 1.23 | 2.97 | 4.10 | 1806 | 5445 | 87 / 493 |
| Heaven: square, midnight | 24.6 | 0.04 | 3.85 | 7.12 | 1.92 | 0.27 | 3.47 | 1.70 | 8.35 | 1.85 | 3.06 | 3.31 | 1485 | 1867 | 27 / 410 |
| Heaven: street, noon | 29.4 | 4.71 | 2.88 | 8.84 | 1.61 | 1.41 | 3.00 | 1.56 | 8.46 | 1.45 | 2.14 | 2.91 | 1417 | 3204 | 23 / 469 |
| Heaven: street, midnight | 28.7 | 0.04 | 2.81 | 9.36 | 1.26 | 0.44 | 3.00 | 1.55 | 8.31 | 2.10 | 3.81 | 2.87 | 1672 | 3409 | 27 / 400 |
| Heaven: inside a home, noon | 26.6 | 2.65 | 2.63 | 7.33 | 0.92 | 0.15 | 3.15 | 1.68 | 8.27 | 1.76 | 0.25 | 3.30 | 1209 | 1398 | 36 / 473 |
| grasslands | 26.9 | 3.98 | 4.22 | 8.91 | 0.23 | 0.00 | 0.42 | 1.61 | 8.43 | 0.52 | 4.34 | 2.70 | 692 | 686 | 2 / 274 |
| grasslands: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 717 | 618 | 2 / 299 |
| meadows | 26.9 | 6.86 | 4.16 | 11.01 | 0.12 | 0.00 | 0.44 | 1.65 | 8.43 | 0.58 | 1.48 | 2.38 | 731 | 1256 | 25 / 248 |
| meadows: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 694 | 1147 | 16 / 248 |
| farms | 27.6 | 3.58 | 4.71 | 9.56 | 0.23 | 0.00 | 0.54 | 1.63 | 8.24 | 0.51 | 4.53 | 2.68 | 822 | 1783 | 22 / 265 |
| farms: running | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 759 | 1462 | 22 / 265 |
| savannahs | 25.5 | 3.35 | 3.32 | 5.53 | 0.21 | 0.00 | 0.34 | 1.53 | 8.22 | 0.47 | 5.20 | 1.84 | 701 | 1110 | 7 / 188 |
| savannahs: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 671 | 1039 | 7 / 188 |
| hills | 26.4 | 4.15 | 4.26 | 10.76 | 0.18 | 0.00 | 0.36 | 1.60 | 8.26 | 0.53 | 3.82 | 1.98 | 643 | 1389 | 12 / 197 |
| hills: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 543 | 673 | 4 / 197 |
| mountains | 22.0 | 2.59 | 3.23 | 5.29 | 0.16 | 0.14 | 0.11 | 1.52 | 8.19 | 0.46 | 3.11 | 1.73 | 393 | 436 | 1 / 97 |
| mountains: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 395 | 547 | 1 / 97 |
| tundras | 29.3 | 3.46 | 4.62 | 7.99 | 0.17 | 0.00 | 3.48 | 1.66 | 8.26 | 0.46 | 4.32 | 2.40 | 787 | 5054 | 29 / 201 |
| tundras: running | 29.5 | - | - | - | - | - | - | - | - | - | - | - | 860 | 4967 | 33 / 214 |
| plains | 26.9 | 3.58 | 3.34 | 6.67 | 0.24 | 0.14 | 1.07 | 1.62 | 8.26 | 0.49 | 4.99 | 2.63 | 931 | 1275 | 29 / 409 |
| plains: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 823 | 880 | 15 / 409 |
| pine forests | 27.0 | 5.48 | 5.51 | 8.46 | 0.12 | 0.15 | 0.41 | 1.62 | 8.44 | 0.67 | 1.79 | 2.19 | 690 | 464 | 3 / 282 |
| pine forests: running | 27.7 | - | - | - | - | - | - | - | - | - | - | - | 652 | 490 | 4 / 282 |
| temperate autumn forests | 32.8 | 8.05 | 4.42 | 10.38 | 1.09 | 0.01 | 3.88 | 1.65 | 8.35 | 1.52 | 0.84 | 2.44 | 575 | 672 | 4 / 244 |
| temperate autumn forests: running | 32.9 | - | - | - | - | - | - | - | - | - | - | - | 697 | 541 | 2 / 299 |
| marshes | 26.1 | 3.87 | 2.99 | 7.65 | 0.20 | 0.00 | 0.80 | 1.59 | 8.30 | 0.52 | 4.99 | 2.12 | 788 | 1019 | 1 / 154 |
| marshes: running | 26.0 | - | - | - | - | - | - | - | - | - | - | - | 804 | 825 | 1 / 160 |
| wetlands | 28.7 | 7.15 | 3.29 | 7.52 | 0.14 | 0.00 | 0.57 | 1.83 | 8.19 | 1.40 | 3.10 | 2.23 | 707 | 771 | 7 / 226 |
| wetlands: running | 27.0 | - | - | - | - | - | - | - | - | - | - | - | 701 | 853 | 6 / 226 |
| mountains and peaks | 22.5 | 2.85 | 3.45 | 6.83 | 0.08 | 0.01 | 0.17 | 1.62 | 8.26 | 1.49 | 1.06 | 1.90 | 448 | 1025 | 3 / 98 |
| mountains and peaks: running | 22.3 | - | - | - | - | - | - | - | - | - | - | - | 384 | 659 | 2 / 98 |
| volcanoes | 22.3 | 3.05 | 2.69 | 5.89 | 0.08 | 0.00 | 2.21 | 1.57 | 8.08 | 0.48 | 0.60 | 2.64 | 591 | 749 | 10 / 658 |
| volcanoes: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 610 | 707 | 11 / 668 |
| coastal regions | 27.0 | 3.89 | 3.72 | 6.28 | 0.27 | 0.00 | 0.23 | 1.65 | 8.19 | 0.47 | 5.72 | 2.04 | 747 | 2965 | 33 / 130 |
| coastal regions: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 721 | 3096 | 37 / 130 |
| arctic regions | 28.1 | 2.90 | 2.36 | 5.80 | 0.19 | 0.00 | 6.03 | 1.57 | 8.30 | 0.54 | 4.55 | 1.76 | 573 | 892 | 1 / 174 |
| arctic regions: running | 28.7 | - | - | - | - | - | - | - | - | - | - | - | 600 | 2589 | 5 / 174 |
| canyons | 24.5 | 2.86 | 3.40 | 5.28 | 0.18 | 0.15 | 0.84 | 1.52 | 8.22 | 0.48 | 3.50 | 2.40 | 897 | 1623 | 30 / 428 |
| canyons: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 864 | 1394 | 29 / 428 |
| mesas | 25.0 | 2.85 | 3.13 | 7.17 | 0.19 | 0.00 | 0.78 | 1.62 | 8.22 | 0.48 | 4.38 | 2.16 | 722 | 1112 | 16 / 360 |
| mesas: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 658 | 1004 | 15 / 388 |
| canyon networks | 20.5 | 2.40 | 3.02 | 5.07 | 0.11 | 0.15 | 0.49 | 1.55 | 8.20 | 0.52 | 1.31 | 1.87 | 575 | 483 | 1 / 277 |
| cold steppes | 25.9 | 3.83 | 3.34 | 7.21 | 0.18 | 0.00 | 0.90 | 1.61 | 8.42 | 0.51 | 4.36 | 2.12 | 628 | 684 | 1 / 194 |
| cold steppes: running | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 678 | 1416 | 9 / 194 |
| highland moorland | 25.7 | 3.35 | 3.26 | 8.62 | 0.23 | 0.00 | 1.73 | 1.55 | 8.37 | 0.50 | 3.78 | 2.24 | 678 | 1724 | 6 / 233 |
| highland moorland: running | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 676 | 1533 | 5 / 244 |
| boreal pine forest | 28.2 | 6.43 | 4.68 | 8.82 | 0.13 | 0.12 | 1.56 | 1.74 | 8.50 | 0.52 | 2.27 | 2.11 | 660 | 534 | 2 / 299 |
| boreal pine forest: running | 28.7 | - | - | - | - | - | - | - | - | - | - | - | 656 | 652 | 4 / 299 |
| temperate aspen | 24.9 | 4.70 | 3.63 | 7.23 | 0.22 | 0.13 | 0.39 | 1.63 | 8.27 | 0.51 | 2.47 | 2.54 | 650 | 791 | 18 / 234 |
| temperate aspen: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 612 | 697 | 14 / 234 |
| volcanic tundra | 27.8 | 2.82 | 3.27 | 4.82 | 0.19 | 0.17 | 3.38 | 1.67 | 8.21 | 0.45 | 4.61 | 2.30 | 830 | 4343 | 26 / 280 |
| volcanic tundra: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 719 | 3295 | 18 / 280 |
| burned plain | 25.2 | 2.76 | 3.04 | 5.29 | 0.20 | 0.15 | 0.39 | 1.50 | 8.20 | 0.43 | 5.55 | 1.91 | 650 | 908 | 3 / 210 |
| burned plain: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 616 | 828 | 6 / 210 |
| geothermal caldera | 29.3 | 2.59 | 4.05 | 5.88 | 0.26 | 0.13 | 3.85 | 1.52 | 8.23 | 0.47 | 5.38 | 2.00 | 769 | 6088 | 18 / 287 |
| geothermal caldera: running | 30.3 | - | - | - | - | - | - | - | - | - | - | - | 844 | 7557 | 24 / 302 |
| glacial | 35.9 | 8.22 | 6.33 | 11.80 | 0.18 | 0.17 | 2.08 | 1.67 | 8.21 | 1.47 | 1.56 | 6.62 | 1550 | 7690 | 111 / 713 |
| glacial: running | 35.3 | - | - | - | - | - | - | - | - | - | - | - | 1885 | 6525 | 102 / 707 |
| taigas | 27.5 | 5.80 | 4.34 | 8.09 | 0.13 | 0.07 | 1.55 | 1.63 | 8.59 | 0.49 | 1.76 | 2.05 | 597 | 1077 | 5 / 183 |
| taigas: running | 28.7 | - | - | - | - | - | - | - | - | - | - | - | 619 | 1201 | 5 / 203 |
| rocky coastal | 20.5 | 2.68 | 3.67 | 5.55 | 0.09 | 0.00 | 0.24 | 1.51 | 8.20 | 0.50 | 0.64 | 1.92 | 446 | 1096 | 7 / 203 |
| rocky coastal: running | 20.9 | - | - | - | - | - | - | - | - | - | - | - | 435 | 1060 | 7 / 203 |
| mistward_castle: first hall | 21.0 | 0.02 | 2.18 | 7.88 | 0.05 | 0.28 | 0.16 | 1.78 | 8.29 | 3.87 | 0.22 | 2.62 | 378 | 112 | 4 / 31 |
| heaven_fortress: first hall | 21.1 | 0.02 | 1.99 | 8.56 | 0.05 | 0.28 | 0.27 | 1.70 | 8.49 | 3.16 | 0.22 | 2.21 | 242 | 105 | 3 / 31 |

### 1920x1080 (Development, crowd Medium)

Measured 2026-12-09 02:08 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_dev_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.3 | 40.4 | 44.6 | 30.0 | 33.6 | 19.1 | 33.6 | 425 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 35.0 | 29.9 | 31.3 | 19.5 | 28.6 | 12.8 | 26.7 | 525 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 29.9 | 37.3 | 38.7 | 18.3 | 33.4 | 10.8 | 32.0 | 449 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 36.5 | 28.6 | 29.2 | 15.3 | 27.4 | 9.7 | 26.0 | 548 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 37.3 | 30.5 | 35.0 | 21.5 | 26.0 | 12.2 | 25.4 | 560 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 28.6 | 40.1 | 47.2 | 27.2 | 34.4 | 17.9 | 33.1 | 430 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 28.9 | 36.2 | 37.3 | 24.8 | 34.6 | 16.5 | 33.1 | 434 | 35.0, -0.0 | burned plain |
| Ashenreach: street, noon | 32.6 | 34.0 | 35.6 | 20.3 | 30.6 | 12.3 | 29.2 | 489 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 37.3 | 28.2 | 29.1 | 17.2 | 26.8 | 11.1 | 25.4 | 560 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 34.7 | 33.0 | 41.9 | 25.8 | 13.3 | 13.8 | 24.6 | 521 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 27.2 | 40.5 | 42.4 | 21.6 | 36.8 | 14.8 | 35.4 | 408 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 33.0 | 32.1 | 33.5 | 17.7 | 30.3 | 13.0 | 29.0 | 495 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 33.1 | 33.6 | 34.6 | 13.6 | 30.2 | 9.7 | 28.8 | 497 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 38.8 | 27.2 | 27.8 | 11.4 | 25.7 | 9.1 | 24.3 | 583 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 35.3 | 31.8 | 32.7 | 16.8 | 28.3 | 11.6 | 27.0 | 531 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 27.6 | 40.2 | 41.5 | 28.2 | 36.0 | 19.3 | 34.9 | 415 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 34.6 | 33.4 | 37.6 | 23.6 | 25.9 | 16.9 | 27.5 | 519 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 32.5 | 33.6 | 35.0 | 19.4 | 30.6 | 11.4 | 29.3 | 489 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 36.8 | 28.8 | 29.9 | 17.4 | 27.1 | 11.1 | 25.7 | 553 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 36.2 | 30.6 | 35.2 | 21.8 | 27.2 | 14.8 | 26.2 | 543 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 25.6 | 44.3 | 48.2 | 33.5 | 35.4 | 20.3 | 37.4 | 384 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 32.9 | 33.5 | 35.0 | 26.4 | 26.2 | 15.6 | 27.9 | 495 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 32.1 | 34.7 | 42.8 | 23.6 | 30.5 | 12.8 | 29.7 | 481 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 38.2 | 27.7 | 28.7 | 19.3 | 26.2 | 11.6 | 24.8 | 573 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 36.3 | 31.6 | 38.6 | 24.4 | 21.6 | 12.7 | 25.8 | 546 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 27.0 | 41.6 | 45.1 | 31.4 | 34.4 | 18.0 | 35.0 | 406 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 31.8 | 35.2 | 36.8 | 27.7 | 25.0 | 14.1 | 29.6 | 477 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 32.1 | 34.3 | 39.9 | 26.9 | 28.1 | 13.7 | 29.6 | 482 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 34.1 | 32.5 | 34.3 | 25.7 | 18.2 | 11.7 | 27.6 | 512 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 32.8 | 34.1 | 36.5 | 26.8 | 17.5 | 12.5 | 27.2 | 492 | 57.1, -55.5 | volcanoes |
| grasslands | 35.4 | 29.5 | 30.1 | 12.0 | 28.2 | 8.3 | 27.0 | 532 | 4.5, -0.4 | grasslands |
| grasslands: running | 35.0 | 30.2 | 31.2 | 13.1 | 28.4 | 8.3 | 27.4 | 1052 | 4.4, -0.3 (106 m run) | grasslands |
| meadows | 35.3 | 30.0 | 30.8 | 11.9 | 28.3 | 7.9 | 27.0 | 530 | 6.4, 5.9 | meadows |
| meadows: running | 38.5 | 28.3 | 29.2 | 11.9 | 25.9 | 7.8 | 24.7 | 1156 | 6.4, 6.0 (104 m run) | meadows |
| farms | 34.7 | 30.1 | 30.6 | 12.4 | 28.8 | 8.2 | 27.5 | 521 | 1.5, -1.2 | farms |
| farms: running | 34.1 | 31.1 | 32.3 | 12.5 | 29.3 | 8.4 | 28.1 | 1025 | 1.6, -1.1 (106 m run) | farms |
| savannahs | 37.5 | 28.5 | 29.3 | 10.0 | 26.6 | 7.7 | 25.5 | 564 | -6.8, -17.3 | savannahs |
| savannahs: running | 37.2 | 29.2 | 31.0 | 10.4 | 26.9 | 7.8 | 25.6 | 1117 | -6.6, -17.3 (105 m run) | savannahs |
| hills | 36.2 | 29.1 | 29.9 | 11.2 | 27.6 | 8.0 | 26.5 | 543 | -9.7, 5.3 | hills |
| hills: running | 37.6 | 29.2 | 29.9 | 11.6 | 26.6 | 7.9 | 25.5 | 1128 | -9.7, 5.3 (22 m run) | hills |
| mountains | 43.2 | 24.9 | 25.8 | 6.0 | 23.1 | 6.4 | 22.0 | 648 | 10.5, 0.4 | mountains |
| mountains: running | 40.6 | 26.8 | 27.8 | 6.1 | 24.6 | 6.6 | 23.5 | 1217 | 10.5, 0.5 (104 m run) | mountains |
| tundras | 31.4 | 34.6 | 36.3 | 31.8 | 12.9 | 12.5 | 30.0 | 471 | 59.3, -10.2 | tundras |
| tundras: running | 29.4 | 37.0 | 46.6 | 33.9 | 13.0 | 13.2 | 29.5 | 882 | 59.4, -10.2 (105 m run) | tundras |
| plains | 34.6 | 30.5 | 31.6 | 21.0 | 28.9 | 11.6 | 27.5 | 520 | 0.7, -8.0 | plains |
| plains: running | 39.8 | 29.5 | 31.7 | 23.1 | 15.8 | 11.4 | 23.1 | 1194 | 0.7, -7.9 (59 m run) | plains |
| pine forests | 35.6 | 29.7 | 30.6 | 13.5 | 28.1 | 8.4 | 26.9 | 535 | 31.2, -16.9 | pine forests |
| pine forests: running | 34.7 | 31.0 | 32.0 | 14.0 | 28.8 | 8.8 | 27.6 | 1041 | 31.3, -17.0 (106 m run) | pine forests |
| temperate autumn forests | 28.6 | 41.6 | 43.0 | 17.1 | 35.0 | 11.6 | 33.5 | 430 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 28.6 | 42.2 | 45.2 | 19.4 | 34.5 | 12.4 | 33.6 | 857 | 13.3, -38.6 (105 m run) | temperate autumn forests |
| marshes | 36.8 | 28.7 | 29.5 | 11.3 | 27.1 | 8.8 | 25.8 | 553 | 24.6, 13.0 | marshes |
| marshes: running | 36.9 | 28.8 | 29.9 | 11.9 | 27.1 | 8.9 | 25.7 | 1107 | 24.7, 13.0 (90 m run) | marshes |
| wetlands | 33.6 | 32.5 | 33.1 | 13.2 | 29.8 | 8.7 | 28.6 | 504 | 20.7, 18.4 | wetlands |
| wetlands: running | 35.7 | 31.6 | 33.0 | 13.2 | 28.0 | 9.1 | 26.8 | 1073 | 20.7, 18.5 (90 m run) | wetlands |
| mountains and peaks | 42.3 | 25.0 | 25.7 | 5.8 | 23.7 | 6.8 | 22.5 | 634 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 42.6 | 25.4 | 26.9 | 6.2 | 23.5 | 6.8 | 22.2 | 1278 | -15.1, -17.8 (71 m run) | mountains and peaks |
| volcanoes | 15.4 | 68.7 | 70.1 | 65.0 | 30.1 | 17.3 | 23.4 | 300 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 14.8 | 74.6 | 86.6 | 67.4 | 29.8 | 17.9 | 23.8 | 445 | 61.5, -55.4 (105 m run) | volcanoes |
| coastal regions | 35.9 | 29.9 | 31.0 | 8.8 | 27.9 | 7.7 | 26.6 | 539 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 36.7 | 29.3 | 30.8 | 8.7 | 27.2 | 7.5 | 26.0 | 1102 | -30.7, -1.2 (106 m run) | coastal regions |
| arctic regions | 34.5 | 30.4 | 30.9 | 10.4 | 29.0 | 9.7 | 27.9 | 518 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 33.8 | 31.3 | 32.2 | 10.2 | 29.6 | 9.7 | 28.5 | 1015 | 83.9, 19.1 (105 m run) | arctic regions |
| canyons | 39.0 | 27.5 | 28.1 | 19.1 | 25.7 | 10.1 | 24.4 | 585 | -8.0, -8.7 | canyons |
| canyons: running | 38.7 | 27.8 | 29.2 | 20.2 | 25.1 | 10.1 | 24.6 | 1161 | -8.1, -8.8 (105 m run) | canyons |
| mesas | 38.1 | 28.1 | 29.1 | 18.4 | 26.2 | 9.8 | 25.0 | 573 | -16.4, 4.6 | mesas |
| mesas: running | 37.6 | 29.2 | 34.1 | 20.0 | 25.9 | 10.5 | 25.2 | 1129 | -16.3, 4.6 (104 m run) | mesas |
| canyon networks | 45.5 | 23.5 | 24.7 | 16.9 | 22.0 | 8.5 | 20.8 | 682 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 36.8 | 28.7 | 29.6 | 12.6 | 27.2 | 9.5 | 25.9 | 552 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 36.5 | 29.0 | 29.9 | 12.8 | 27.4 | 9.5 | 26.1 | 1095 | 39.9, 34.7 (105 m run) | cold steppes |
| highland moorland | 37.0 | 28.3 | 28.9 | 16.2 | 27.0 | 10.8 | 25.6 | 556 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 36.2 | 29.3 | 33.4 | 17.5 | 27.4 | 11.1 | 26.1 | 1086 | 26.7, 19.3 (105 m run) | highland moorland |
| boreal pine forest | 33.8 | 31.2 | 32.3 | 17.8 | 29.6 | 9.4 | 28.2 | 508 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 33.4 | 31.6 | 32.8 | 18.0 | 29.9 | 9.4 | 28.6 | 1002 | 52.5, -23.5 (105 m run) | boreal pine forest |
| temperate aspen | 38.4 | 28.1 | 29.3 | 11.8 | 26.0 | 9.0 | 24.8 | 577 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 38.2 | 28.5 | 29.7 | 11.9 | 26.2 | 8.6 | 25.0 | 1145 | 31.3, -10.2 (105 m run) | temperate aspen |
| volcanic tundra | 32.0 | 34.3 | 35.4 | 31.2 | 11.8 | 12.6 | 27.6 | 480 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 32.1 | 34.2 | 35.9 | 31.1 | 12.0 | 12.5 | 27.1 | 962 | 61.6, -0.8 (101 m run) | volcanic tundra |
| burned plain | 38.0 | 27.7 | 28.6 | 11.6 | 26.3 | 9.3 | 25.1 | 571 | 37.5, 0.0 | burned plain |
| burned plain: running | 37.9 | 28.3 | 29.2 | 11.7 | 26.4 | 8.8 | 25.2 | 1137 | 37.5, 0.1 (106 m run) | burned plain |
| geothermal caldera | 32.9 | 31.9 | 32.9 | 15.0 | 30.4 | 10.6 | 29.2 | 494 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 31.8 | 34.2 | 35.9 | 16.5 | 31.3 | 11.4 | 30.2 | 954 | 27.9, -43.8 (105 m run) | geothermal caldera |
| glacial | 27.0 | 41.0 | 48.9 | 31.5 | 35.6 | 18.6 | 35.0 | 406 | 76.3, -35.0 | glacial |
| glacial: running | 28.3 | 42.4 | 49.4 | 31.0 | 30.7 | 17.2 | 33.1 | 849 | 76.3, -35.1 (23 m run) | glacial |
| taigas | 34.7 | 30.5 | 31.4 | 15.7 | 28.8 | 9.4 | 27.5 | 520 | 67.6, 20.8 | taigas |
| taigas: running | 33.4 | 32.3 | 34.5 | 17.4 | 29.7 | 9.9 | 28.6 | 1003 | 67.7, 20.9 (105 m run) | taigas |
| rocky coastal | 46.3 | 23.2 | 24.7 | 9.6 | 21.6 | 7.8 | 20.4 | 694 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 45.3 | 24.0 | 25.4 | 9.6 | 22.1 | 7.8 | 20.8 | 1360 | -22.8, -13.1 (105 m run) | rocky coastal |
| mistward_castle: first hall | 45.3 | 23.9 | 25.7 | 8.6 | 22.1 | 8.3 | 20.9 | 681 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 45.6 | 23.0 | 23.6 | 4.6 | 21.9 | 6.1 | 21.1 | 684 | 0.0, 0.0 | - |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.0 | 33.6 | 19.1 | 33.6 | 62 | 41 | 90 | 16 | 33 | 66 | 9.69 | 6 | 89 | 82-94 | 4 |
| Brokenspire: square, midnight | 19.5 | 28.6 | 12.8 | 26.7 | 56 | 30 | 81 | 16 | 29 | 57 | 6.59 | 8 | 62 | 47-77 | 9 |
| Brokenspire: street, noon | 18.3 | 33.4 | 10.8 | 32.0 | 49 | 32 | 63 | 16 | 25 | 50 | 5.49 | 9 | 55 | 42-72 | 9 |
| Brokenspire: street, midnight | 15.3 | 27.4 | 9.7 | 26.0 | 53 | 32 | 71 | 16 | 24 | 48 | 5.48 | 10 | 53 | 39-68 | 9 |
| Brokenspire: inside a home, noon | 21.5 | 26.0 | 12.2 | 25.4 | 66 | 44 | 81 | 16 | 33 | 63 | 7.22 | 9 | 68 | 55-81 | 8 |
| Ashenreach: square, noon | 27.2 | 34.4 | 17.9 | 33.1 | 67 | 39 | 84 | 16 | 32 | 62 | 7.21 | 9 | 70 | 60-81 | 7 |
| Ashenreach: square, midnight | 24.8 | 34.6 | 16.5 | 33.1 | 60 | 28 | 75 | 17 | 28 | 60 | 6.49 | 9 | 63 | 50-78 | 8 |
| Ashenreach: street, noon | 20.3 | 30.6 | 12.3 | 29.2 | 60 | 35 | 69 | 17 | 25 | 55 | 6.03 | 10 | 60 | 47-76 | 9 |
| Ashenreach: street, midnight | 17.2 | 26.8 | 11.1 | 25.4 | 61 | 35 | 79 | 17 | 24 | 53 | 5.98 | 10 | 58 | 43-78 | 10 |
| Ashenreach: inside a home, noon | 25.7 | 13.3 | 13.7 | 24.6 | 72 | 45 | 84 | 17 | 33 | 71 | 7.67 | 9 | 73 | 59-88 | 8 |
| Graymourne: square, noon | 21.5 | 36.8 | 14.8 | 35.4 | 43 | 28 | 70 | 17 | 26 | 53 | 5.93 | 7 | 55 | 41-73 | 9 |
| Graymourne: square, midnight | 17.7 | 30.3 | 13.0 | 29.0 | 44 | 29 | 77 | 17 | 26 | 50 | 6.07 | 7 | 61 | 48-78 | 9 |
| Graymourne: street, noon | 13.6 | 30.2 | 9.7 | 28.8 | 40 | 32 | 64 | 17 | 23 | 48 | 5.35 | 8 | 52 | 41-67 | 8 |
| Graymourne: street, midnight | 11.4 | 25.7 | 9.1 | 24.3 | 41 | 32 | 69 | 17 | 22 | 42 | 5.23 | 8 | 51 | 39-71 | 9 |
| Graymourne: inside a home, noon | 16.8 | 28.3 | 11.6 | 27.0 | 48 | 34 | 83 | 17 | 27 | 54 | 6.44 | 7 | 60 | 47-77 | 9 |
| Vel Morrath: square, noon | 28.2 | 36.0 | 19.3 | 34.9 | 60 | 33 | 89 | 17 | 31 | 63 | 7.17 | 8 | 71 | 58-85 | 8 |
| Vel Morrath: square, midnight | 23.6 | 25.9 | 16.9 | 27.5 | 62 | 37 | 95 | 17 | 33 | 64 | 7.68 | 8 | 72 | 63-88 | 7 |
| Vel Morrath: street, noon | 19.4 | 30.7 | 11.4 | 29.3 | 51 | 34 | 65 | 17 | 25 | 54 | 5.91 | 9 | 57 | 42-72 | 10 |
| Vel Morrath: street, midnight | 17.4 | 27.1 | 11.1 | 25.7 | 51 | 33 | 78 | 17 | 26 | 54 | 6.11 | 8 | 59 | 44-76 | 9 |
| Vel Morrath: inside a home, noon | 21.8 | 27.2 | 14.8 | 26.3 | 60 | 41 | 92 | 17 | 30 | 65 | 7.24 | 8 | 71 | 60-85 | 7 |
| Kethrys Spire: square, noon | 33.5 | 35.4 | 20.3 | 37.4 | 63 | 37 | 89 | 17 | 34 | 70 | 7.76 | 8 | 79 | 70-89 | 6 |
| Kethrys Spire: square, midnight | 26.4 | 26.2 | 15.6 | 27.9 | 63 | 41 | 86 | 17 | 35 | 71 | 7.96 | 8 | 78 | 69-87 | 6 |
| Kethrys Spire: street, noon | 23.6 | 30.5 | 12.8 | 29.7 | 57 | 39 | 71 | 17 | 28 | 60 | 6.43 | 9 | 64 | 49-82 | 9 |
| Kethrys Spire: street, midnight | 19.3 | 26.2 | 11.6 | 24.8 | 58 | 36 | 80 | 17 | 29 | 59 | 6.70 | 9 | 65 | 53-80 | 7 |
| Kethrys Spire: inside a home, noon | 24.4 | 21.6 | 12.7 | 25.8 | 72 | 47 | 89 | 17 | 34 | 72 | 7.91 | 9 | 78 | 68-87 | 6 |
| Heaven: square, noon | 31.4 | 34.4 | 18.0 | 35.0 | 56 | 32 | 86 | 18 | 34 | 66 | 7.94 | 7 | 76 | 65-87 | 7 |
| Heaven: square, midnight | 27.7 | 25.0 | 14.1 | 29.6 | 56 | 30 | 80 | 19 | 31 | 67 | 7.71 | 7 | 74 | 62-85 | 7 |
| Heaven: street, noon | 26.9 | 28.1 | 13.7 | 29.6 | 49 | 39 | 88 | 19 | 33 | 70 | 8.16 | 6 | 76 | 66-89 | 6 |
| Heaven: street, midnight | 25.7 | 18.2 | 11.7 | 27.6 | 55 | 36 | 70 | 19 | 30 | 67 | 7.39 | 7 | 70 | 56-83 | 8 |
| Heaven: inside a home, noon | 26.8 | 17.5 | 12.5 | 27.2 | 55 | 40 | 71 | 19 | 32 | 72 | 7.70 | 7 | 74 | 62-86 | 7 |
| grasslands | 12.0 | 28.2 | 8.3 | 27.0 | 39 | 28 | 58 | 19 | 11 | 34 | 3.40 | 12 | 36 | 24-57 | 10 |
| grasslands: running | 13.1 | 28.4 | 8.3 | 27.4 | 43 | 29 | 59 | 19 | 12 | 35 | 3.62 | 12 | 38 | 23-57 | 10 |
| meadows | 11.9 | 28.3 | 7.9 | 27.0 | 41 | 28 | 54 | 19 | 11 | 34 | 3.45 | 12 | 35 | 23-59 | 11 |
| meadows: running | 11.9 | 25.9 | 7.8 | 24.7 | 43 | 31 | 64 | 19 | 12 | 39 | 3.77 | 11 | 39 | 26-58 | 10 |
| farms | 12.4 | 28.8 | 8.2 | 27.5 | 40 | 27 | 59 | 19 | 11 | 33 | 3.35 | 12 | 36 | 24-52 | 9 |
| farms: running | 12.5 | 29.3 | 8.4 | 28.1 | 42 | 26 | 60 | 19 | 11 | 34 | 3.47 | 12 | 35 | 21-57 | 10 |
| savannahs | 10.0 | 26.6 | 7.7 | 25.5 | 37 | 28 | 61 | 19 | 9 | 30 | 3.01 | 12 | 32 | 19-48 | 10 |
| savannahs: running | 10.4 | 26.9 | 7.8 | 25.6 | 37 | 30 | 61 | 19 | 9 | 31 | 3.71 | 10 | 38 | 23-54 | 10 |
| hills | 11.2 | 27.6 | 8.0 | 26.5 | 38 | 28 | 59 | 19 | 9 | 28 | 3.09 | 12 | 38 | 23-57 | 11 |
| hills: running | 11.6 | 26.6 | 7.9 | 25.5 | 41 | 31 | 61 | 19 | 11 | 33 | 3.41 | 12 | 44 | 28-65 | 12 |
| mountains | 6.0 | 23.2 | 6.4 | 22.0 | 22 | 32 | 65 | 19 | 11 | 33 | 3.31 | 7 | 40 | 26-61 | 12 |
| mountains: running | 6.1 | 24.7 | 6.6 | 23.5 | 23 | 31 | 59 | 19 | 9 | 29 | 3.01 | 8 | 41 | 26-61 | 12 |
| tundras | 31.8 | 12.9 | 12.5 | 30.0 | 58 | 32 | 74 | 19 | 31 | 74 | 7.50 | 8 | 77 | 62-89 | 8 |
| tundras: running | 33.9 | 13.0 | 13.2 | 29.5 | 59 | 30 | 69 | 19 | 32 | 74 | 7.66 | 8 | 77 | 64-88 | 8 |
| plains | 21.0 | 28.9 | 11.6 | 27.5 | 67 | 34 | 74 | 19 | 13 | 42 | 4.35 | 15 | 52 | 34-72 | 12 |
| plains: running | 23.1 | 15.8 | 11.4 | 23.1 | 83 | 40 | 84 | 19 | 15 | 49 | 5.13 | 16 | 58 | 43-76 | 11 |
| pine forests | 13.5 | 28.1 | 8.4 | 26.9 | 45 | 31 | 64 | 19 | 11 | 34 | 3.53 | 13 | 45 | 26-67 | 13 |
| pine forests: running | 14.0 | 28.8 | 8.8 | 27.6 | 46 | 32 | 64 | 19 | 11 | 33 | 3.68 | 12 | 46 | 28-66 | 13 |
| temperate autumn forests | 17.2 | 34.9 | 11.5 | 33.5 | 43 | 27 | 61 | 19 | 12 | 33 | 3.79 | 11 | 45 | 29-63 | 13 |
| temperate autumn forests: running | 19.4 | 34.5 | 12.4 | 33.6 | 47 | 28 | 66 | 19 | 13 | 36 | 3.99 | 12 | 48 | 33-67 | 12 |
| marshes | 11.3 | 27.1 | 8.8 | 25.8 | 36 | 29 | 67 | 19 | 13 | 38 | 3.94 | 9 | 47 | 31-68 | 12 |
| marshes: running | 11.9 | 27.1 | 8.9 | 25.7 | 36 | 30 | 65 | 19 | 14 | 39 | 4.09 | 9 | 49 | 34-67 | 11 |
| wetlands | 13.2 | 29.8 | 8.7 | 28.6 | 37 | 28 | 59 | 19 | 14 | 40 | 3.99 | 9 | 49 | 36-67 | 11 |
| wetlands: running | 13.2 | 28.0 | 9.1 | 26.8 | 41 | 30 | 67 | 19 | 14 | 39 | 4.05 | 10 | 48 | 33-65 | 11 |
| mountains and peaks | 5.8 | 23.7 | 6.8 | 22.5 | 22 | 33 | 61 | 19 | 10 | 29 | 3.05 | 7 | 40 | 25-66 | 12 |
| mountains and peaks: running | 6.2 | 23.5 | 6.7 | 22.2 | 24 | 34 | 66 | 19 | 11 | 31 | 3.37 | 7 | 43 | 29-63 | 12 |
| volcanoes | 65.0 | 30.1 | 17.3 | 23.4 | 39 | 19 | 44 | 19 | 39 | 82 | 8.42 | 5 | 87 | 76-93 | 5 |
| volcanoes: running | 67.4 | 29.8 | 17.9 | 23.8 | 40 | 19 | 42 | 19 | 38 | 81 | 8.33 | 5 | 87 | 79-94 | 5 |
| coastal regions | 8.8 | 27.9 | 7.7 | 26.6 | 29 | 29 | 58 | 19 | 10 | 31 | 3.06 | 9 | 49 | 34-66 | 12 |
| coastal regions: running | 8.7 | 27.2 | 7.5 | 26.0 | 30 | 30 | 60 | 19 | 10 | 31 | 3.23 | 9 | 48 | 29-66 | 14 |
| arctic regions | 10.4 | 29.0 | 9.7 | 27.9 | 33 | 28 | 61 | 19 | 9 | 31 | 2.92 | 11 | 45 | 26-64 | 14 |
| arctic regions: running | 10.2 | 29.6 | 9.6 | 28.5 | 33 | 27 | 57 | 19 | 8 | 28 | 2.78 | 12 | 39 | 23-61 | 14 |
| canyons | 19.1 | 25.7 | 10.1 | 24.4 | 68 | 35 | 78 | 19 | 12 | 40 | 4.25 | 16 | 49 | 31-70 | 12 |
| canyons: running | 20.2 | 25.1 | 10.1 | 24.6 | 71 | 37 | 77 | 19 | 12 | 40 | 4.30 | 17 | 52 | 33-68 | 12 |
| mesas | 18.4 | 26.2 | 9.7 | 25.0 | 65 | 35 | 74 | 19 | 12 | 40 | 4.12 | 16 | 48 | 30-70 | 13 |
| mesas: running | 20.0 | 25.9 | 10.5 | 25.2 | 69 | 36 | 74 | 19 | 12 | 41 | 4.51 | 15 | 53 | 36-71 | 12 |
| canyon networks | 16.9 | 22.0 | 8.5 | 20.8 | 67 | 39 | 79 | 19 | 12 | 40 | 4.26 | 16 | 52 | 34-72 | 12 |
| cold steppes | 12.6 | 27.2 | 9.5 | 25.9 | 40 | 29 | 64 | 19 | 14 | 40 | 4.11 | 10 | 50 | 35-64 | 11 |
| cold steppes: running | 12.8 | 27.4 | 9.5 | 26.1 | 41 | 29 | 63 | 19 | 15 | 40 | 4.21 | 10 | 49 | 35-66 | 11 |
| highland moorland | 16.2 | 27.0 | 10.8 | 25.6 | 49 | 32 | 71 | 19 | 17 | 44 | 4.88 | 10 | 55 | 40-70 | 11 |
| highland moorland: running | 17.5 | 27.4 | 11.1 | 26.1 | 51 | 33 | 73 | 19 | 18 | 47 | 4.97 | 10 | 56 | 41-71 | 11 |
| boreal pine forest | 17.8 | 29.6 | 9.4 | 28.2 | 48 | 30 | 70 | 19 | 18 | 46 | 4.99 | 10 | 57 | 42-72 | 10 |
| boreal pine forest: running | 18.0 | 29.9 | 9.4 | 28.6 | 47 | 29 | 65 | 19 | 18 | 46 | 4.83 | 10 | 55 | 41-71 | 11 |
| temperate aspen | 11.8 | 26.0 | 9.0 | 24.8 | 44 | 33 | 69 | 19 | 12 | 35 | 3.73 | 12 | 47 | 30-67 | 12 |
| temperate aspen: running | 11.9 | 26.2 | 8.6 | 25.0 | 43 | 33 | 72 | 19 | 12 | 39 | 4.27 | 10 | 50 | 34-67 | 12 |
| volcanic tundra | 31.2 | 11.9 | 12.6 | 27.6 | 63 | 34 | 70 | 19 | 30 | 71 | 7.41 | 9 | 77 | 65-90 | 8 |
| volcanic tundra: running | 31.1 | 12.0 | 12.5 | 27.1 | 61 | 31 | 75 | 19 | 31 | 73 | 7.64 | 8 | 78 | 68-88 | 6 |
| burned plain | 11.6 | 26.3 | 9.3 | 25.1 | 41 | 31 | 68 | 19 | 10 | 35 | 3.40 | 12 | 44 | 27-69 | 13 |
| burned plain: running | 11.7 | 26.4 | 8.8 | 25.2 | 42 | 31 | 66 | 19 | 10 | 34 | 3.43 | 12 | 44 | 27-63 | 13 |
| geothermal caldera | 15.0 | 30.4 | 10.6 | 29.3 | 42 | 27 | 62 | 19 | 13 | 37 | 3.77 | 11 | 46 | 29-63 | 12 |
| geothermal caldera: running | 16.5 | 31.3 | 11.4 | 30.2 | 45 | 28 | 67 | 19 | 13 | 37 | 4.23 | 11 | 49 | 33-69 | 12 |
| glacial | 31.5 | 35.6 | 18.6 | 35.0 | 60 | 39 | 83 | 19 | 31 | 72 | 7.84 | 8 | 81 | 73-89 | 5 |
| glacial: running | 31.0 | 30.7 | 17.2 | 33.1 | 64 | 42 | 85 | 19 | 31 | 71 | 8.02 | 8 | 80 | 72-89 | 5 |
| taigas | 15.7 | 28.8 | 9.4 | 27.5 | 42 | 29 | 63 | 19 | 17 | 44 | 4.54 | 9 | 52 | 37-70 | 12 |
| taigas: running | 17.4 | 29.7 | 9.9 | 28.6 | 46 | 28 | 66 | 19 | 17 | 45 | 4.66 | 10 | 54 | 38-70 | 11 |
| rocky coastal | 9.6 | 21.6 | 7.8 | 20.4 | 42 | 39 | 81 | 19 | 12 | 39 | 3.98 | 10 | 56 | 38-74 | 12 |
| rocky coastal: running | 9.6 | 22.1 | 7.8 | 20.8 | 42 | 37 | 77 | 19 | 11 | 35 | 3.75 | 11 | 54 | 37-72 | 12 |
| mistward_castle: first hall | 8.6 | 22.1 | 8.3 | 20.9 | 28 | 33 | 80 | 17 | 17 | 40 | 4.50 | 6 | 60 | 44-77 | 11 |
| heaven_fortress: first hall | 4.6 | 21.9 | 6.1 | 21.0 | 17 | 26 | 61 | 16 | 10 | 27 | 2.71 | 6 | 37 | 23-60 | 12 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.38 | 0.29 | 0.86 | 0.31 | 0.04 | 0.00 | 0.07 | 0.12 | 0.68 | 0.00 | 0.00 | - |
| Brokenspire: square, midnight | 0.59 | 0.19 | 0.23 | 0.02 | 0.01 | 0.00 | 0.01 | 0.08 | 0.25 | 0.00 | 0.00 | - |
| Brokenspire: street, noon | 0.74 | 0.19 | 0.39 | 0.21 | 0.04 | 0.00 | 0.05 | 0.08 | 0.47 | 0.00 | 0.00 | - |
| Brokenspire: street, midnight | 0.41 | 0.17 | 0.10 | 0.01 | 0.03 | 0.00 | 0.01 | 0.06 | 0.20 | 0.00 | 0.00 | - |
| Brokenspire: inside a home, noon | 0.99 | 0.23 | 0.58 | 0.34 | 0.05 | 0.00 | 0.07 | 0.09 | 0.61 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 0.98 | 0.24 | 0.54 | 0.11 | 0.03 | 0.00 | 0.07 | 0.11 | 0.59 | 0.00 | 0.00 | - |
| Ashenreach: square, midnight | 0.65 | 0.18 | 0.32 | 0.04 | 0.02 | 0.00 | 0.03 | 0.08 | 0.35 | 0.00 | 0.00 | - |
| Ashenreach: street, noon | 0.94 | 0.19 | 0.62 | 0.46 | 0.03 | 0.00 | 0.04 | 0.06 | 0.63 | 0.00 | 0.00 | - |
| Ashenreach: street, midnight | 0.45 | 0.19 | 0.13 | 0.03 | 0.02 | 0.00 | 0.01 | 0.06 | 0.22 | 0.00 | 0.00 | - |
| Ashenreach: inside a home, noon | 1.56 | 0.26 | 1.08 | 0.74 | 0.04 | 0.00 | 0.06 | 0.11 | 0.82 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 1.03 | 0.25 | 0.55 | 0.07 | 0.03 | 0.00 | 0.08 | 0.13 | 0.92 | 0.00 | 0.00 | - |
| Graymourne: square, midnight | 0.61 | 0.18 | 0.24 | 0.03 | 0.01 | 0.00 | 0.02 | 0.10 | 0.42 | 0.00 | 0.00 | - |
| Graymourne: street, noon | 0.66 | 0.21 | 0.27 | 0.06 | 0.04 | 0.00 | 0.07 | 0.10 | 0.97 | 0.00 | 0.00 | - |
| Graymourne: street, midnight | 0.49 | 0.23 | 0.11 | 0.01 | 0.03 | 0.00 | 0.01 | 0.08 | 0.34 | 0.00 | 0.00 | - |
| Graymourne: inside a home, noon | 0.72 | 0.21 | 0.33 | 0.09 | 0.03 | 0.00 | 0.07 | 0.09 | 0.95 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 1.07 | 0.23 | 0.63 | 0.22 | 0.03 | 0.00 | 0.06 | 0.11 | 0.77 | 0.00 | 0.00 | - |
| Vel Morrath: square, midnight | 0.70 | 0.20 | 0.33 | 0.03 | 0.02 | 0.00 | 0.02 | 0.09 | 0.43 | 0.00 | 0.00 | - |
| Vel Morrath: street, noon | 0.89 | 0.16 | 0.59 | 0.41 | 0.03 | 0.00 | 0.06 | 0.07 | 0.73 | 0.00 | 0.00 | - |
| Vel Morrath: street, midnight | 0.48 | 0.18 | 0.17 | 0.03 | 0.02 | 0.00 | 0.01 | 0.07 | 0.27 | 0.00 | 0.00 | - |
| Vel Morrath: inside a home, noon | 1.04 | 0.22 | 0.62 | 0.33 | 0.03 | 0.00 | 0.07 | 0.10 | 0.75 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 1.19 | 0.28 | 0.70 | 0.23 | 0.04 | 0.00 | 0.13 | 0.11 | 1.02 | 0.00 | 0.00 | - |
| Kethrys Spire: square, midnight | 0.69 | 0.23 | 0.28 | 0.04 | 0.02 | 0.00 | 0.02 | 0.08 | 0.44 | 0.00 | 0.00 | - |
| Kethrys Spire: street, noon | 1.03 | 0.23 | 0.66 | 0.48 | 0.04 | 0.00 | 0.05 | 0.07 | 0.79 | 0.00 | 0.00 | - |
| Kethrys Spire: street, midnight | 0.44 | 0.20 | 0.11 | 0.02 | 0.02 | 0.00 | 0.02 | 0.06 | 0.29 | 0.00 | 0.00 | - |
| Kethrys Spire: inside a home, noon | 1.07 | 0.23 | 0.66 | 0.43 | 0.05 | 0.00 | 0.06 | 0.08 | 0.87 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.54 | 0.85 | 0.41 | 0.07 | 0.02 | 0.00 | 0.04 | 0.11 | 0.80 | 0.18 | 0.00 | - |
| Heaven: square, midnight | 0.99 | 0.66 | 0.17 | 0.02 | 0.01 | 0.00 | 0.01 | 0.07 | 0.34 | 0.85 | 0.00 | - |
| Heaven: street, noon | 0.94 | 0.47 | 0.28 | 0.14 | 0.03 | 0.00 | 0.05 | 0.08 | 0.71 | 0.11 | 0.00 | - |
| Heaven: street, midnight | 0.79 | 0.53 | 0.08 | 0.01 | 0.02 | 0.00 | 0.02 | 0.08 | 0.38 | 0.72 | 0.00 | - |
| Heaven: inside a home, noon | 1.24 | 0.68 | 0.29 | 0.08 | 0.03 | 0.00 | 0.03 | 0.09 | 0.77 | 0.23 | 0.00 | - |
| grasslands | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| grasslands: running | 0.27 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| meadows: running | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| farms: running | 0.16 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| savannahs: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| hills: running | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains: running | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras | 0.18 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| tundras: running | 0.37 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| plains | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.47 | 0.00 | 0.00 | - |
| plains: running | 0.17 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.36 | 0.00 | 0.00 | - |
| pine forests | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| pine forests: running | 0.16 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate autumn forests: running | 0.56 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| marshes | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| marshes: running | 0.28 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| wetlands: running | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mountains and peaks: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.19 | 0.00 | 0.00 | - |
| volcanoes | 0.25 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanoes: running | 0.68 | 0.15 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions | 0.17 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| coastal regions: running | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions | 0.13 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| arctic regions: running | 0.14 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons | 0.21 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyons: running | 0.22 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mesas: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| canyon networks | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes | 0.12 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| cold steppes: running | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| highland moorland: running | 0.27 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| boreal pine forest | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | - |
| boreal pine forest: running | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate aspen | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| temperate aspen: running | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra | 0.20 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| volcanic tundra: running | 0.21 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain | 0.14 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| burned plain: running | 0.15 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| geothermal caldera: running | 0.29 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| glacial | 1.00 | 0.27 | 0.54 | 0.17 | 0.03 | 0.00 | 0.05 | 0.10 | 1.00 | 0.00 | 0.00 | - |
| glacial: running | 1.30 | 0.28 | 0.75 | 0.38 | 0.05 | 0.00 | 0.10 | 0.10 | 1.12 | 0.00 | 0.00 | - |
| taigas | 0.13 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| taigas: running | 0.30 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| rocky coastal: running | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| mistward_castle: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |
| heaven_fortress: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 33.6 | 5.48 | 6.44 | 9.30 | 0.16 | 0.13 | 1.87 | 1.76 | 8.21 | 1.56 | 1.88 | 4.27 | 1590 | 6299 | 103 / 624 |
| Brokenspire: square, midnight | 26.7 | 0.03 | 5.80 | 7.79 | 0.18 | 0.18 | 1.03 | 1.78 | 8.26 | 2.20 | 1.45 | 3.64 | 1734 | 5288 | 66 / 554 |
| Brokenspire: street, noon | 32.0 | 4.65 | 7.64 | 7.52 | 0.13 | 0.12 | 0.88 | 1.57 | 8.22 | 1.30 | 1.80 | 3.86 | 1959 | 7237 | 101 / 645 |
| Brokenspire: street, midnight | 26.0 | 0.03 | 6.95 | 5.43 | 0.18 | 0.16 | 0.68 | 1.63 | 8.22 | 1.81 | 1.51 | 2.96 | 2036 | 5199 | 76 / 602 |
| Brokenspire: inside a home, noon | 25.4 | 6.26 | 3.76 | 8.33 | 0.06 | 0.12 | 0.76 | 1.62 | 8.42 | 1.43 | 0.23 | 3.10 | 743 | 1442 | 55 / 659 |
| Ashenreach: square, noon | 33.1 | 5.92 | 5.48 | 9.31 | 0.20 | 0.12 | 1.80 | 1.68 | 8.22 | 1.60 | 2.01 | 5.15 | 1184 | 4848 | 92 / 660 |
| Ashenreach: square, midnight | 33.1 | 0.03 | 6.07 | 11.11 | 0.20 | 0.40 | 2.16 | 1.77 | 8.27 | 2.85 | 4.55 | 4.67 | 1920 | 7393 | 117 / 599 |
| Ashenreach: street, noon | 29.2 | 5.13 | 4.70 | 8.49 | 0.18 | 0.12 | 1.01 | 1.58 | 8.24 | 1.30 | 2.38 | 3.33 | 900 | 3694 | 32 / 652 |
| Ashenreach: street, midnight | 25.4 | 0.02 | 4.74 | 6.21 | 0.19 | 0.18 | 0.84 | 1.63 | 8.22 | 1.84 | 2.54 | 2.93 | 1088 | 3829 | 23 / 605 |
| Ashenreach: inside a home, noon | 24.6 | 3.57 | 3.08 | 7.18 | 0.11 | 0.15 | 1.09 | 1.60 | 8.20 | 1.68 | 0.25 | 3.75 | 925 | 1400 | 47 / 661 |
| Graymourne: square, noon | 35.4 | 5.88 | 6.79 | 9.98 | 0.16 | 0.12 | 3.17 | 1.62 | 8.22 | 1.52 | 1.43 | 4.55 | 1437 | 7132 | 116 / 561 |
| Graymourne: square, midnight | 29.0 | 0.03 | 5.78 | 6.89 | 0.19 | 0.23 | 3.04 | 1.71 | 8.24 | 2.11 | 2.19 | 3.96 | 1550 | 5733 | 77 / 499 |
| Graymourne: street, noon | 28.8 | 6.12 | 5.45 | 7.82 | 0.15 | 0.13 | 1.75 | 1.54 | 8.21 | 1.49 | 1.36 | 2.96 | 866 | 5091 | 19 / 554 |
| Graymourne: street, midnight | 24.3 | 0.02 | 4.82 | 5.83 | 0.16 | 0.20 | 1.68 | 1.58 | 8.23 | 1.88 | 1.43 | 2.45 | 1196 | 4804 | 18 / 509 |
| Graymourne: inside a home, noon | 27.0 | 3.17 | 3.32 | 6.79 | 0.08 | 0.24 | 2.26 | 1.56 | 8.22 | 1.98 | 0.50 | 3.15 | 725 | 1391 | 36 / 559 |
| Vel Morrath: square, noon | 34.9 | 6.62 | 6.75 | 11.32 | 0.23 | 0.19 | 2.62 | 1.72 | 8.23 | 1.67 | 1.94 | 5.04 | 1404 | 6393 | 126 / 696 |
| Vel Morrath: square, midnight | 27.5 | 0.03 | 5.31 | 7.89 | 0.18 | 0.23 | 1.58 | 1.67 | 8.23 | 2.07 | 1.43 | 4.19 | 1450 | 3694 | 88 / 629 |
| Vel Morrath: street, noon | 29.3 | 5.69 | 4.82 | 7.37 | 0.14 | 0.15 | 0.90 | 1.59 | 8.23 | 1.35 | 2.04 | 3.32 | 871 | 3708 | 21 / 682 |
| Vel Morrath: street, midnight | 25.7 | 0.02 | 4.59 | 6.70 | 0.17 | 0.21 | 0.85 | 1.63 | 8.22 | 1.93 | 2.89 | 3.10 | 1270 | 3593 | 16 / 646 |
| Vel Morrath: inside a home, noon | 26.3 | 3.33 | 3.28 | 7.32 | 0.07 | 0.18 | 1.41 | 1.61 | 8.23 | 1.80 | 0.22 | 3.66 | 1239 | 1787 | 29 / 704 |
| Kethrys Spire: square, noon | 37.4 | 6.24 | 7.10 | 10.72 | 0.19 | 0.16 | 2.29 | 1.81 | 8.23 | 2.42 | 1.17 | 7.03 | 2402 | 8407 | 123 / 717 |
| Kethrys Spire: square, midnight | 27.9 | 0.02 | 2.81 | 6.67 | 0.14 | 0.19 | 1.07 | 1.71 | 8.27 | 3.39 | 1.38 | 3.93 | 2365 | 5186 | 82 / 631 |
| Kethrys Spire: street, noon | 29.7 | 4.47 | 4.93 | 9.26 | 0.12 | 0.13 | 0.71 | 1.59 | 8.22 | 1.48 | 1.28 | 4.50 | 867 | 4103 | 29 / 698 |
| Kethrys Spire: street, midnight | 24.8 | 0.02 | 5.27 | 6.82 | 0.17 | 0.19 | 0.65 | 1.65 | 8.21 | 1.94 | 1.28 | 3.49 | 1278 | 4228 | 25 / 650 |
| Kethrys Spire: inside a home, noon | 25.8 | 5.63 | 3.19 | 8.19 | 0.08 | 0.13 | 0.72 | 1.56 | 8.35 | 1.56 | 0.68 | 4.63 | 845 | 1210 | 25 / 714 |
| Heaven: square, noon | 35.0 | 5.86 | 4.63 | 9.01 | 1.54 | 2.26 | 3.89 | 1.74 | 8.39 | 1.22 | 2.98 | 4.17 | 1759 | 5143 | 79 / 492 |
| Heaven: square, midnight | 29.6 | 0.04 | 3.66 | 7.74 | 2.88 | 0.19 | 3.34 | 1.61 | 8.28 | 1.82 | 4.10 | 3.06 | 1889 | 3404 | 38 / 409 |
| Heaven: street, noon | 29.6 | 3.88 | 2.90 | 8.27 | 1.39 | 1.62 | 3.10 | 1.56 | 8.64 | 1.64 | 2.11 | 2.89 | 1405 | 3231 | 29 / 468 |
| Heaven: street, midnight | 27.6 | 0.04 | 2.79 | 8.55 | 1.66 | 0.24 | 3.00 | 1.55 | 8.31 | 2.12 | 2.97 | 2.87 | 1650 | 3213 | 27 / 404 |
| Heaven: inside a home, noon | 27.2 | 3.78 | 2.96 | 7.39 | 1.07 | 0.16 | 3.16 | 1.54 | 8.26 | 1.65 | 0.33 | 3.23 | 1232 | 1523 | 34 / 472 |
| grasslands | 27.0 | 4.08 | 4.65 | 10.18 | 0.24 | 0.00 | 0.43 | 1.61 | 8.29 | 0.52 | 4.36 | 2.31 | 689 | 686 | 2 / 274 |
| grasslands: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 715 | 619 | 2 / 299 |
| meadows | 27.0 | 6.70 | 4.07 | 10.94 | 0.17 | 0.00 | 0.46 | 1.65 | 8.32 | 0.57 | 1.45 | 2.49 | 742 | 1272 | 24 / 248 |
| meadows: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 696 | 1151 | 17 / 248 |
| farms | 27.5 | 3.77 | 4.73 | 10.22 | 0.19 | 0.00 | 0.58 | 1.62 | 8.29 | 0.50 | 4.57 | 2.72 | 806 | 1768 | 22 / 265 |
| farms: running | 28.1 | - | - | - | - | - | - | - | - | - | - | - | 757 | 1462 | 22 / 265 |
| savannahs | 25.5 | 3.33 | 3.10 | 6.11 | 0.20 | 0.00 | 0.35 | 1.53 | 8.23 | 0.46 | 5.29 | 1.90 | 698 | 1109 | 7 / 188 |
| savannahs: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 667 | 1024 | 7 / 188 |
| hills | 26.5 | 4.57 | 4.24 | 10.15 | 0.18 | 0.00 | 0.36 | 1.60 | 8.26 | 0.52 | 3.92 | 2.08 | 641 | 1389 | 12 / 197 |
| hills: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 543 | 672 | 4 / 197 |
| mountains | 22.0 | 2.76 | 3.19 | 5.16 | 0.16 | 0.13 | 0.11 | 1.52 | 8.19 | 0.46 | 3.08 | 1.69 | 390 | 436 | 1 / 97 |
| mountains: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 393 | 548 | 1 / 97 |
| tundras | 30.0 | 3.75 | 5.28 | 8.86 | 0.17 | 0.00 | 3.46 | 1.66 | 8.30 | 0.45 | 4.17 | 2.59 | 785 | 5031 | 29 / 201 |
| tundras: running | 29.5 | - | - | - | - | - | - | - | - | - | - | - | 857 | 4922 | 32 / 214 |
| plains | 27.5 | 3.49 | 3.31 | 6.52 | 0.24 | 0.14 | 1.10 | 1.60 | 8.23 | 0.47 | 5.46 | 2.49 | 904 | 1290 | 31 / 409 |
| plains: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 787 | 543 | 13 / 409 |
| pine forests | 26.9 | 5.33 | 5.29 | 7.33 | 0.12 | 0.16 | 0.38 | 1.61 | 8.40 | 0.53 | 1.67 | 2.38 | 690 | 464 | 3 / 282 |
| pine forests: running | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 650 | 489 | 3 / 282 |
| temperate autumn forests | 33.5 | 10.58 | 5.52 | 12.88 | 1.18 | 0.04 | 3.75 | 1.65 | 8.34 | 1.47 | 0.75 | 2.51 | 576 | 674 | 4 / 244 |
| temperate autumn forests: running | 33.6 | - | - | - | - | - | - | - | - | - | - | - | 700 | 554 | 3 / 299 |
| marshes | 25.8 | 3.37 | 3.23 | 9.77 | 0.19 | 0.00 | 0.75 | 1.59 | 8.27 | 0.51 | 4.49 | 1.98 | 788 | 1019 | 1 / 154 |
| marshes: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 805 | 825 | 1 / 160 |
| wetlands | 28.6 | 6.42 | 3.22 | 7.03 | 0.14 | 0.00 | 0.54 | 1.97 | 8.23 | 1.25 | 2.76 | 2.18 | 708 | 777 | 7 / 226 |
| wetlands: running | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 699 | 844 | 6 / 226 |
| mountains and peaks | 22.5 | 3.19 | 3.60 | 7.09 | 0.09 | 0.00 | 0.17 | 1.62 | 8.22 | 1.40 | 1.05 | 1.92 | 450 | 1022 | 3 / 98 |
| mountains and peaks: running | 22.2 | - | - | - | - | - | - | - | - | - | - | - | 386 | 659 | 2 / 98 |
| volcanoes | 23.4 | 3.15 | 2.75 | 6.45 | 0.09 | 0.00 | 2.23 | 1.67 | 8.62 | 0.52 | 0.73 | 2.85 | 589 | 746 | 10 / 658 |
| volcanoes: running | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 608 | 706 | 11 / 668 |
| coastal regions | 26.6 | 3.95 | 3.73 | 6.67 | 0.28 | 0.00 | 0.23 | 1.52 | 8.20 | 0.47 | 5.37 | 2.08 | 757 | 2967 | 32 / 130 |
| coastal regions: running | 26.0 | - | - | - | - | - | - | - | - | - | - | - | 721 | 3085 | 36 / 130 |
| arctic regions | 27.9 | 2.47 | 2.37 | 5.78 | 0.19 | 0.00 | 6.05 | 1.50 | 8.19 | 0.46 | 3.99 | 1.62 | 579 | 903 | 2 / 174 |
| arctic regions: running | 28.5 | - | - | - | - | - | - | - | - | - | - | - | 603 | 2598 | 6 / 174 |
| canyons | 24.4 | 3.18 | 3.66 | 5.50 | 0.17 | 0.13 | 0.82 | 1.51 | 8.20 | 0.47 | 3.45 | 2.01 | 899 | 1624 | 30 / 428 |
| canyons: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 867 | 1393 | 29 / 428 |
| mesas | 25.0 | 2.96 | 3.43 | 7.06 | 0.19 | 0.00 | 0.75 | 1.57 | 8.31 | 0.48 | 4.39 | 1.90 | 723 | 1050 | 15 / 360 |
| mesas: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 652 | 953 | 15 / 388 |
| canyon networks | 20.8 | 2.21 | 2.64 | 4.88 | 0.12 | 0.16 | 0.51 | 1.55 | 8.23 | 0.51 | 1.93 | 1.86 | 569 | 437 | 1 / 277 |
| cold steppes | 25.9 | 3.76 | 3.58 | 8.51 | 0.19 | 0.00 | 0.74 | 1.62 | 8.37 | 0.49 | 4.06 | 2.01 | 626 | 684 | 1 / 194 |
| cold steppes: running | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 676 | 1416 | 9 / 194 |
| highland moorland | 25.6 | 3.64 | 3.11 | 6.77 | 0.23 | 0.00 | 1.75 | 1.55 | 8.53 | 0.49 | 4.19 | 2.26 | 682 | 1734 | 6 / 233 |
| highland moorland: running | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 674 | 1532 | 6 / 244 |
| boreal pine forest | 28.2 | 5.59 | 4.71 | 7.43 | 0.13 | 0.14 | 1.40 | 1.60 | 8.29 | 0.52 | 2.29 | 2.36 | 659 | 535 | 2 / 299 |
| boreal pine forest: running | 28.6 | - | - | - | - | - | - | - | - | - | - | - | 655 | 649 | 4 / 299 |
| temperate aspen | 24.8 | 4.64 | 4.01 | 6.62 | 0.22 | 0.13 | 0.37 | 1.63 | 8.23 | 0.48 | 2.35 | 2.36 | 647 | 738 | 15 / 234 |
| temperate aspen: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 612 | 667 | 12 / 234 |
| volcanic tundra | 27.6 | 2.88 | 3.21 | 4.90 | 0.18 | 0.14 | 3.31 | 1.65 | 8.20 | 0.45 | 4.52 | 2.23 | 827 | 4346 | 27 / 280 |
| volcanic tundra: running | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 713 | 3272 | 18 / 280 |
| burned plain | 25.1 | 2.69 | 3.15 | 5.32 | 0.20 | 0.13 | 0.38 | 1.51 | 8.22 | 0.44 | 5.38 | 1.94 | 653 | 907 | 3 / 210 |
| burned plain: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 618 | 828 | 6 / 210 |
| geothermal caldera | 29.3 | 2.69 | 4.05 | 5.90 | 0.27 | 0.13 | 4.07 | 1.53 | 8.20 | 0.47 | 5.16 | 1.85 | 773 | 6111 | 20 / 287 |
| geothermal caldera: running | 30.2 | - | - | - | - | - | - | - | - | - | - | - | 846 | 7569 | 25 / 302 |
| glacial | 35.0 | 7.48 | 6.04 | 10.57 | 0.16 | 0.18 | 2.33 | 1.70 | 8.20 | 1.50 | 1.41 | 5.95 | 1472 | 6937 | 103 / 708 |
| glacial: running | 33.1 | - | - | - | - | - | - | - | - | - | - | - | 1462 | 4928 | 78 / 710 |
| taigas | 27.5 | 5.77 | 4.29 | 7.86 | 0.13 | 0.05 | 1.58 | 1.63 | 8.28 | 0.48 | 1.67 | 2.48 | 606 | 1105 | 7 / 184 |
| taigas: running | 28.6 | - | - | - | - | - | - | - | - | - | - | - | 624 | 1215 | 7 / 204 |
| rocky coastal | 20.4 | 2.82 | 3.84 | 5.85 | 0.09 | 0.00 | 0.23 | 1.51 | 8.18 | 0.50 | 0.65 | 1.77 | 449 | 1097 | 7 / 204 |
| rocky coastal: running | 20.8 | - | - | - | - | - | - | - | - | - | - | - | 439 | 1061 | 7 / 204 |
| mistward_castle: first hall | 20.9 | 0.02 | 2.20 | 7.65 | 0.05 | 0.29 | 0.16 | 1.79 | 8.38 | 3.84 | 0.22 | 2.31 | 377 | 112 | 4 / 31 |
| heaven_fortress: first hall | 21.0 | 0.02 | 1.96 | 8.47 | 0.05 | 0.30 | 0.34 | 1.70 | 8.19 | 3.13 | 0.22 | 2.19 | 240 | 104 | 3 / 31 |

### 3840x2160 (Development, crowd Low)

Measured 2026-12-09 03:09 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_who_crowd_low_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.1 | 38.5 | 43.1 | 29.0 | 32.8 | 18.1 | 32.6 | 437 | 0.0, -0.1 | farms |
| Ashenreach: square, noon | 28.7 | 39.8 | 49.1 | 30.3 | 31.1 | 18.4 | 33.2 | 431 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 27.8 | 39.8 | 42.4 | 22.1 | 36.0 | 14.6 | 34.2 | 418 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 28.4 | 38.8 | 40.2 | 26.4 | 35.1 | 17.5 | 33.7 | 427 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 26.6 | 42.9 | 52.1 | 32.0 | 36.7 | 19.1 | 35.9 | 399 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 27.9 | 40.4 | 43.4 | 31.9 | 22.9 | 17.4 | 33.9 | 419 | 57.1, -55.5 | volcanoes |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.0 | 32.8 | 18.1 | 32.6 | 63 | 40 | 92 | 16 | 33 | 67 | 9.41 | 7 | 93 | 87-97 | 3 |
| Ashenreach: square, noon | 30.3 | 31.1 | 18.4 | 33.2 | 67 | 38 | 89 | 17 | 32 | 65 | 7.44 | 9 | 75 | 64-89 | 7 |
| Graymourne: square, noon | 22.0 | 36.0 | 14.6 | 34.2 | 42 | 31 | 72 | 17 | 28 | 56 | 6.22 | 7 | 68 | 56-84 | 8 |
| Vel Morrath: square, noon | 26.4 | 35.2 | 17.5 | 33.7 | 57 | 33 | 85 | 17 | 29 | 62 | 6.83 | 8 | 71 | 62-83 | 7 |
| Kethrys Spire: square, noon | 32.0 | 36.7 | 19.1 | 35.9 | 61 | 38 | 83 | 17 | 35 | 70 | 7.89 | 8 | 79 | 72-88 | 5 |
| Heaven: square, noon | 31.9 | 22.9 | 17.4 | 33.9 | 56 | 37 | 80 | 17 | 35 | 68 | 7.75 | 7 | 79 | 72-88 | 5 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.18 | 0.29 | 0.67 | 0.23 | 0.03 | 0.00 | 0.09 | 0.11 | 0.68 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 1.37 | 0.26 | 0.90 | 0.49 | 0.03 | 0.00 | 0.07 | 0.11 | 0.70 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 0.92 | 0.24 | 0.46 | 0.11 | 0.03 | 0.00 | 0.08 | 0.13 | 0.86 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.92 | 0.23 | 0.52 | 0.24 | 0.02 | 0.00 | 0.06 | 0.09 | 0.69 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 1.19 | 0.27 | 0.75 | 0.41 | 0.03 | 0.00 | 0.10 | 0.09 | 0.88 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.64 | 1.01 | 0.35 | 0.06 | 0.02 | 0.00 | 0.05 | 0.11 | 0.87 | 0.20 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 32.6 | 6.83 | 6.69 | 11.67 | 0.12 | 0.12 | 1.26 | 1.79 | 8.24 | 1.51 | 1.56 | 5.99 | 1490 | 5488 | 92 / 589 |
| Ashenreach: square, noon | 33.2 | 5.30 | 5.80 | 9.16 | 0.17 | 0.20 | 2.19 | 1.72 | 8.96 | 1.57 | 1.92 | 5.05 | 1519 | 6459 | 122 / 626 |
| Graymourne: square, noon | 34.2 | 5.12 | 7.29 | 8.73 | 0.17 | 0.12 | 2.77 | 1.69 | 8.19 | 1.54 | 1.43 | 4.14 | 1290 | 5744 | 96 / 532 |
| Vel Morrath: square, noon | 33.7 | 6.92 | 5.60 | 9.48 | 0.14 | 0.12 | 2.59 | 1.60 | 8.21 | 1.45 | 2.86 | 4.58 | 1155 | 5127 | 112 / 660 |
| Kethrys Spire: square, noon | 35.9 | 6.45 | 6.05 | 12.20 | 0.16 | 0.15 | 2.31 | 1.76 | 8.20 | 2.35 | 1.18 | 6.39 | 2250 | 7049 | 110 / 676 |
| Heaven: square, noon | 33.9 | 4.23 | 3.46 | 8.75 | 1.29 | 0.49 | 3.92 | 1.80 | 8.55 | 1.40 | 1.08 | 3.83 | 1794 | 5329 | 81 / 469 |

### 3840x2160 (Development, crowd High)

Measured 2026-12-09 03:15 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_who_crowd_high_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.3 | 41.6 | 45.2 | 31.6 | 24.7 | 19.6 | 33.1 | 425 | 0.0, -0.1 | farms |
| Ashenreach: square, noon | 26.1 | 44.2 | 50.8 | 34.7 | 21.0 | 20.5 | 35.0 | 392 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 26.9 | 41.8 | 45.3 | 24.2 | 37.2 | 17.3 | 35.7 | 404 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 26.6 | 41.3 | 44.4 | 29.0 | 37.6 | 19.5 | 36.2 | 399 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 24.5 | 47.0 | 61.5 | 37.5 | 33.8 | 21.8 | 38.5 | 368 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 26.1 | 46.3 | 57.3 | 34.7 | 28.8 | 19.6 | 35.8 | 393 | 57.1, -55.5 | volcanoes |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.6 | 24.7 | 19.6 | 33.1 | 66 | 42 | 94 | 16 | 33 | 69 | 9.38 | 7 | 94 | 91-97 | 2 |
| Ashenreach: square, noon | 34.7 | 21.0 | 20.5 | 35.0 | 74 | 41 | 84 | 16 | 35 | 70 | 7.74 | 9 | 83 | 77-92 | 4 |
| Graymourne: square, noon | 24.2 | 37.2 | 17.3 | 35.7 | 45 | 32 | 81 | 16 | 31 | 61 | 6.89 | 6 | 75 | 66-88 | 5 |
| Vel Morrath: square, noon | 29.0 | 37.6 | 19.5 | 36.3 | 56 | 33 | 83 | 16 | 32 | 63 | 6.93 | 8 | 72 | 63-85 | 6 |
| Kethrys Spire: square, noon | 37.5 | 33.8 | 21.8 | 38.5 | 65 | 43 | 84 | 16 | 39 | 72 | 8.18 | 8 | 85 | 80-93 | 4 |
| Heaven: square, noon | 34.7 | 28.8 | 19.7 | 35.8 | 58 | 35 | 85 | 19 | 31 | 68 | 7.90 | 7 | 80 | 72-89 | 5 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.49 | 0.29 | 0.95 | 0.30 | 0.04 | 0.00 | 0.07 | 0.12 | 0.71 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 1.46 | 0.28 | 0.94 | 0.34 | 0.04 | 0.00 | 0.10 | 0.12 | 0.87 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 1.15 | 0.27 | 0.63 | 0.09 | 0.05 | 0.00 | 0.09 | 0.14 | 0.93 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 1.14 | 0.23 | 0.71 | 0.30 | 0.04 | 0.00 | 0.06 | 0.11 | 0.73 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 1.53 | 0.30 | 1.00 | 0.41 | 0.05 | 0.00 | 0.10 | 0.13 | 1.05 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.91 | 1.01 | 0.55 | 0.08 | 0.03 | 0.00 | 0.05 | 0.13 | 0.95 | 0.21 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 33.1 | 5.30 | 5.95 | 9.57 | 0.15 | 0.13 | 1.53 | 1.76 | 8.24 | 1.70 | 1.58 | 5.00 | 1583 | 6437 | 115 / 649 |
| Ashenreach: square, noon | 35.0 | 5.17 | 6.57 | 7.60 | 0.17 | 0.17 | 2.36 | 1.85 | 8.34 | 1.62 | 1.86 | 5.14 | 1627 | 7718 | 147 / 701 |
| Graymourne: square, noon | 35.7 | 6.72 | 7.04 | 9.66 | 0.15 | 0.12 | 3.25 | 1.79 | 8.21 | 1.49 | 1.28 | 4.53 | 1450 | 7258 | 114 / 591 |
| Vel Morrath: square, noon | 36.3 | 5.35 | 6.88 | 8.65 | 0.20 | 0.12 | 2.80 | 1.73 | 8.22 | 1.46 | 2.80 | 4.75 | 1320 | 6307 | 135 / 732 |
| Kethrys Spire: square, noon | 38.5 | 6.34 | 7.37 | 10.68 | 0.17 | 0.25 | 2.70 | 1.82 | 8.21 | 2.45 | 1.61 | 6.70 | 2545 | 10216 | 158 / 746 |
| Heaven: square, noon | 35.8 | 5.45 | 5.38 | 10.32 | 1.31 | 1.45 | 4.42 | 1.97 | 8.27 | 1.27 | 1.96 | 4.40 | 1880 | 6011 | 93 / 513 |

### 3840x2160 (Development, crowd Medium, hidden: crowd)

Measured 2026-12-09 03:20 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_who_no_crowd_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.2 | 35.7 | 37.8 | 24.4 | 31.9 | 15.5 | 30.6 | 468 | 0.0, -0.1 | farms |
| Ashenreach: square, noon | 30.2 | 36.8 | 37.7 | 24.5 | 33.1 | 15.3 | 31.5 | 454 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 29.2 | 37.9 | 39.0 | 18.1 | 34.2 | 12.7 | 32.8 | 439 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 29.6 | 37.1 | 38.0 | 25.2 | 33.8 | 17.1 | 32.2 | 445 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 27.6 | 40.1 | 42.0 | 27.3 | 36.2 | 16.3 | 34.5 | 415 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 28.3 | 39.9 | 42.5 | 29.0 | 34.2 | 16.4 | 33.6 | 425 | 57.1, -55.5 | volcanoes |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 24.4 | 31.9 | 15.5 | 30.6 | 58 | 41 | 93 | 16 | 28 | 60 | 9.04 | 6 | 89 | 82-93 | 4 |
| Ashenreach: square, noon | 24.5 | 33.1 | 15.3 | 31.5 | 59 | 35 | 84 | 16 | 30 | 62 | 6.72 | 9 | 71 | 62-83 | 6 |
| Graymourne: square, noon | 18.1 | 34.2 | 12.7 | 32.8 | 41 | 30 | 75 | 16 | 27 | 50 | 5.89 | 7 | 63 | 53-75 | 6 |
| Vel Morrath: square, noon | 25.2 | 33.8 | 17.0 | 32.2 | 57 | 34 | 86 | 16 | 31 | 64 | 6.93 | 8 | 75 | 69-87 | 5 |
| Kethrys Spire: square, noon | 27.3 | 36.2 | 16.3 | 34.5 | 57 | 34 | 85 | 17 | 31 | 63 | 7.13 | 8 | 74 | 66-86 | 6 |
| Heaven: square, noon | 29.0 | 34.2 | 16.4 | 33.6 | 53 | 31 | 80 | 18 | 32 | 64 | 7.54 | 7 | 76 | 69-85 | 5 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 0.60 | 0.28 | 0.00 | 0.00 | 0.00 | 0.00 | 0.07 | 0.12 | 0.65 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 0.43 | 0.21 | 0.00 | 0.00 | 0.00 | 0.00 | 0.08 | 0.08 | 0.55 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 0.55 | 0.25 | 0.00 | 0.00 | 0.00 | 0.00 | 0.08 | 0.12 | 0.85 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.49 | 0.23 | 0.00 | 0.00 | 0.00 | 0.00 | 0.06 | 0.09 | 0.75 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 0.49 | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | 0.07 | 0.09 | 0.82 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.12 | 0.79 | 0.00 | 0.00 | 0.00 | 0.00 | 0.04 | 0.09 | 0.75 | 0.20 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.6 | 5.68 | 6.08 | 9.05 | 0.16 | 0.12 | 0.84 | 1.60 | 8.21 | 1.49 | 1.51 | 3.78 | 1204 | 2283 | 52 / 477 |
| Ashenreach: square, noon | 31.5 | 5.77 | 5.71 | 9.10 | 0.16 | 0.19 | 1.35 | 1.58 | 8.35 | 1.53 | 1.85 | 4.26 | 1209 | 3540 | 79 / 522 |
| Graymourne: square, noon | 32.8 | 5.03 | 6.65 | 8.03 | 0.16 | 0.12 | 3.03 | 1.54 | 8.22 | 1.52 | 1.56 | 3.92 | 1117 | 3658 | 71 / 435 |
| Vel Morrath: square, noon | 32.2 | 5.79 | 4.99 | 8.99 | 0.16 | 0.12 | 1.94 | 1.60 | 8.23 | 1.45 | 2.92 | 4.24 | 993 | 3215 | 79 / 538 |
| Kethrys Spire: square, noon | 34.5 | 6.19 | 5.95 | 10.21 | 0.20 | 0.16 | 1.58 | 1.66 | 8.33 | 2.33 | 1.23 | 6.30 | 2016 | 4426 | 71 / 556 |
| Heaven: square, noon | 33.6 | 4.09 | 4.83 | 8.54 | 1.25 | 1.76 | 3.95 | 1.53 | 8.39 | 1.26 | 2.10 | 3.81 | 1590 | 3581 | 63 / 389 |

### 3840x2160 (Development, crowd Medium, hidden: townsfolk, workers)

Measured 2026-12-09 03:26 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_who_no_people_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.4 | 36.9 | 41.2 | 19.2 | 32.9 | 13.1 | 31.3 | 457 | 0.0, -0.1 | farms |
| Ashenreach: square, noon | 28.8 | 39.0 | 40.9 | 21.6 | 34.7 | 14.8 | 33.0 | 433 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 29.6 | 37.7 | 38.7 | 14.5 | 33.8 | 12.7 | 32.4 | 445 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 30.0 | 37.2 | 38.4 | 20.8 | 33.3 | 13.9 | 31.7 | 451 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 28.6 | 38.9 | 40.9 | 25.0 | 35.0 | 15.8 | 33.3 | 429 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 28.9 | 40.5 | 51.1 | 28.1 | 34.1 | 15.2 | 32.3 | 435 | 57.1, -55.5 | volcanoes |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 19.2 | 32.9 | 13.1 | 31.3 | 51 | 35 | 78 | 16 | 25 | 53 | 6.13 | 8 | 68 | 57-80 | 6 |
| Ashenreach: square, noon | 21.6 | 34.7 | 14.8 | 33.0 | 55 | 33 | 77 | 16 | 27 | 51 | 6.05 | 9 | 67 | 57-81 | 7 |
| Graymourne: square, noon | 14.5 | 33.8 | 12.7 | 32.4 | 37 | 30 | 73 | 16 | 22 | 44 | 5.12 | 7 | 63 | 53-74 | 5 |
| Vel Morrath: square, noon | 20.7 | 33.3 | 13.9 | 31.7 | 50 | 33 | 74 | 16 | 27 | 56 | 5.93 | 8 | 68 | 59-81 | 6 |
| Kethrys Spire: square, noon | 25.0 | 35.0 | 15.8 | 33.3 | 57 | 35 | 81 | 16 | 30 | 60 | 6.69 | 8 | 73 | 66-88 | 6 |
| Heaven: square, noon | 28.0 | 34.1 | 15.2 | 32.3 | 50 | 34 | 78 | 17 | 36 | 65 | 7.83 | 6 | 79 | 74-89 | 4 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 0.93 | 0.18 | 0.52 | 0.17 | 0.02 | 0.00 | 0.07 | 0.08 | 0.00 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 0.96 | 0.18 | 0.51 | 0.13 | 0.03 | 0.00 | 0.07 | 0.10 | 0.00 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 1.11 | 0.24 | 0.55 | 0.08 | 0.03 | 0.00 | 0.07 | 0.12 | 0.00 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.93 | 0.18 | 0.51 | 0.17 | 0.02 | 0.00 | 0.06 | 0.08 | 0.00 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 1.13 | 0.24 | 0.60 | 0.22 | 0.03 | 0.00 | 0.07 | 0.09 | 0.00 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.54 | 0.77 | 0.41 | 0.05 | 0.03 | 0.00 | 0.04 | 0.10 | 0.00 | 0.21 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.3 | 5.59 | 6.29 | 9.70 | 0.17 | 0.12 | 0.85 | 1.71 | 8.35 | 1.59 | 1.66 | 3.63 | 1387 | 5667 | 61 / 628 |
| Ashenreach: square, noon | 33.0 | 5.01 | 6.21 | 8.42 | 0.20 | 0.29 | 1.26 | 1.72 | 8.21 | 1.74 | 2.08 | 3.99 | 1500 | 6705 | 93 / 660 |
| Graymourne: square, noon | 32.4 | 5.53 | 6.05 | 8.56 | 0.17 | 0.12 | 2.39 | 1.66 | 8.21 | 1.59 | 1.46 | 3.45 | 1130 | 5083 | 61 / 558 |
| Vel Morrath: square, noon | 31.7 | 4.99 | 5.71 | 8.19 | 0.14 | 0.12 | 1.39 | 1.64 | 8.26 | 1.55 | 2.96 | 3.44 | 1058 | 4804 | 62 / 700 |
| Kethrys Spire: square, noon | 33.3 | 5.15 | 5.78 | 10.42 | 0.17 | 0.17 | 1.26 | 1.87 | 8.26 | 2.40 | 1.17 | 5.67 | 2168 | 6452 | 69 / 714 |
| Heaven: square, noon | 32.3 | 6.86 | 4.46 | 8.70 | 1.22 | 1.71 | 3.04 | 1.68 | 8.42 | 1.22 | 2.25 | 3.25 | 1662 | 4797 | 36 / 494 |

### 3840x2160 (Development, crowd Medium, hidden: anim)

Measured 2026-12-09 03:31 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_who_anim_frozen_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.2 | 36.6 | 39.1 | 17.8 | 32.0 | 11.7 | 30.5 | 468 | 0.0, -0.1 | farms |
| Ashenreach: square, noon | 29.7 | 37.7 | 41.4 | 18.9 | 33.7 | 12.8 | 32.2 | 446 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 29.9 | 37.5 | 38.9 | 13.1 | 33.4 | 11.0 | 31.7 | 449 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 29.9 | 37.1 | 38.3 | 19.1 | 33.5 | 12.0 | 31.9 | 449 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 28.7 | 40.1 | 48.2 | 21.4 | 34.7 | 12.9 | 32.7 | 432 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 28.1 | 41.0 | 46.2 | 29.2 | 31.4 | 14.1 | 33.2 | 421 | 57.1, -55.5 | volcanoes |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 17.8 | 32.0 | 11.7 | 30.5 | 50 | 38 | 81 | 16 | 23 | 50 | 6.92 | 7 | 74 | 65-83 | 6 |
| Ashenreach: square, noon | 18.9 | 33.7 | 12.8 | 32.2 | 55 | 34 | 79 | 16 | 24 | 47 | 5.73 | 10 | 61 | 52-79 | 8 |
| Graymourne: square, noon | 13.1 | 33.4 | 11.0 | 31.7 | 35 | 32 | 72 | 16 | 21 | 45 | 4.80 | 7 | 60 | 52-70 | 5 |
| Vel Morrath: square, noon | 19.1 | 33.5 | 12.0 | 31.9 | 46 | 34 | 71 | 16 | 26 | 52 | 5.66 | 8 | 62 | 50-77 | 7 |
| Kethrys Spire: square, noon | 21.4 | 34.7 | 12.9 | 32.7 | 53 | 36 | 75 | 16 | 28 | 52 | 6.27 | 8 | 65 | 56-79 | 7 |
| Heaven: square, noon | 29.2 | 31.4 | 14.1 | 33.3 | 53 | 38 | 74 | 16 | 36 | 65 | 7.59 | 7 | 83 | 76-92 | 4 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 0.97 | 0.21 | 0.53 | 0.17 | 0.03 | 0.00 | 0.07 | 0.08 | 0.60 | 0.00 | 0.00 | - |
| Ashenreach: square, noon | 0.76 | 0.16 | 0.41 | 0.12 | 0.03 | 0.00 | 0.08 | 0.06 | 0.60 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 1.01 | 0.21 | 0.49 | 0.07 | 0.03 | 0.00 | 0.07 | 0.11 | 0.93 | 0.00 | 0.00 | - |
| Vel Morrath: square, noon | 0.85 | 0.17 | 0.46 | 0.18 | 0.03 | 0.00 | 0.06 | 0.07 | 0.73 | 0.00 | 0.00 | - |
| Kethrys Spire: square, noon | 1.00 | 0.21 | 0.55 | 0.22 | 0.03 | 0.00 | 0.09 | 0.07 | 0.89 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.59 | 0.91 | 0.39 | 0.07 | 0.03 | 0.00 | 0.09 | 0.08 | 0.88 | 0.23 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.5 | 6.36 | 7.29 | 9.69 | 0.17 | 0.12 | 0.41 | 1.66 | 8.20 | 1.57 | 2.03 | 2.85 | 1560 | 6086 | 99 / 625 |
| Ashenreach: square, noon | 32.2 | 5.38 | 7.08 | 8.01 | 0.20 | 0.28 | 0.80 | 1.70 | 8.21 | 1.84 | 2.17 | 3.36 | 1753 | 8857 | 154 / 660 |
| Graymourne: square, noon | 31.7 | 5.68 | 6.78 | 8.11 | 0.18 | 0.12 | 1.73 | 1.63 | 8.32 | 1.52 | 1.45 | 3.15 | 1440 | 6894 | 109 / 558 |
| Vel Morrath: square, noon | 31.9 | 6.49 | 6.40 | 8.10 | 0.19 | 0.12 | 0.98 | 1.67 | 8.16 | 1.39 | 2.83 | 3.12 | 1281 | 6113 | 127 / 699 |
| Kethrys Spire: square, noon | 32.7 | 6.76 | 6.29 | 10.41 | 0.17 | 0.14 | 0.59 | 1.80 | 8.19 | 2.28 | 1.08 | 5.23 | 2340 | 7939 | 119 / 710 |
| Heaven: square, noon | 33.3 | 6.94 | 6.05 | 8.91 | 1.42 | 1.21 | 2.55 | 1.74 | 8.47 | 1.23 | 2.03 | 3.01 | 1824 | 5513 | 87 / 493 |

### 3840x2160 (Development, crowd Medium, traced)

Measured 2026-12-09 03:37 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_before_trace_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.4 | 41.0 | 46.4 | 31.6 | 25.2 | 18.9 | 33.0 | 427 | 0.0, -0.1 | farms |
| Graymourne: square, noon | 27.4 | 40.4 | 42.5 | 25.5 | 36.5 | 17.2 | 35.0 | 412 | 99.0, 0.0 | coastal regions |
| Heaven: square, noon | 25.0 | 46.1 | 53.1 | 37.1 | 21.1 | 19.5 | 35.7 | 376 | 57.1, -55.5 | volcanoes |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.6 | 25.2 | 18.9 | 33.0 | 70 | 47 | 91 | 16 | 33 | 68 | 9.44 | 7 | 94 | 90-97 | 2 |
| Graymourne: square, noon | 25.5 | 36.5 | 17.2 | 35.0 | 51 | 36 | 83 | 17 | 29 | 59 | 7.00 | 7 | 78 | 71-86 | 5 |
| Heaven: square, noon | 37.1 | 21.1 | 19.5 | 35.7 | 60 | 39 | 84 | 17 | 34 | 68 | 7.65 | 8 | 86 | 81-93 | 3 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.35 | 0.30 | 0.83 | 0.28 | 0.04 | 0.00 | 0.07 | 0.12 | 0.73 | 0.00 | 0.00 | - |
| Graymourne: square, noon | 1.08 | 0.26 | 0.58 | 0.09 | 0.04 | 0.00 | 0.08 | 0.13 | 0.89 | 0.00 | 0.00 | - |
| Heaven: square, noon | 1.91 | 1.09 | 0.51 | 0.09 | 0.04 | 0.00 | 0.05 | 0.13 | 1.02 | 0.22 | 0.00 | - |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 33.0 | 5.99 | 6.03 | 8.66 | 0.17 | 0.13 | 1.60 | 1.82 | 8.21 | 1.54 | 1.62 | 4.49 | 1588 | 6384 | 105 / 624 |
| Graymourne: square, noon | 35.0 | 6.03 | 6.65 | 9.73 | 0.15 | 0.12 | 3.40 | 1.63 | 8.21 | 1.55 | 1.46 | 4.50 | 1425 | 7040 | 116 / 560 |
| Heaven: square, noon | 35.7 | 5.50 | 5.69 | 9.87 | 1.16 | 2.14 | 4.17 | 1.77 | 8.35 | 1.24 | 2.33 | 4.03 | 1875 | 5980 | 89 / 493 |

### 3840x2160: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 29.1 | 31.9 | 19.6 | - | - | - | - | - | 0.62 | 0.60 |
| Brokenspire: square, noon | Development, crowd Medium | 27.5 | 34.0 | 29.6 | 7.68 | 7.40 | 1.85 | 0.13 | 0.17 | 0.64 | 0.77 |
| Brokenspire: square, noon | Development, crowd Low | 29.1 | 32.6 | 29.0 | 6.83 | 6.69 | 1.26 | 0.12 | 0.12 | 0.68 | 0.67 |
| Brokenspire: square, noon | Development, crowd High | 28.3 | 33.1 | 31.6 | 5.30 | 5.95 | 1.53 | 0.13 | 0.15 | 0.71 | 0.95 |
| Brokenspire: square, noon | Development, crowd Medium, hidden: crowd | 31.2 | 30.6 | 24.4 | 5.68 | 6.08 | 0.84 | 0.12 | 0.16 | 0.65 | 0.00 |
| Brokenspire: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 30.4 | 31.3 | 19.2 | 5.59 | 6.29 | 0.85 | 0.12 | 0.17 | 0.00 | 0.52 |
| Brokenspire: square, noon | Development, crowd Medium, hidden: anim | 31.2 | 30.5 | 17.8 | 6.36 | 7.29 | 0.41 | 0.12 | 0.17 | 0.60 | 0.53 |
| Brokenspire: square, noon | Development, crowd Medium, traced | 28.4 | 33.0 | 31.6 | 5.99 | 6.03 | 1.60 | 0.13 | 0.17 | 0.73 | 0.83 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 29.7 | 25.3 | 15.6 | - | - | - | - | - | 0.35 | 0.28 |
| Brokenspire: square, midnight | Development, crowd Medium | 34.0 | 27.7 | 19.0 | 0.03 | 5.83 | 0.95 | 0.17 | 0.17 | 0.26 | 0.25 |
| Ashenreach: square, noon | Shipping, crowd Medium | 28.5 | 33.8 | 20.9 | - | - | - | - | - | 0.69 | 0.70 |
| Ashenreach: square, noon | Development, crowd Medium | 27.1 | 35.3 | 28.2 | 6.85 | 6.69 | 2.25 | 0.25 | 0.19 | 0.56 | 0.56 |
| Ashenreach: square, noon | Development, crowd Low | 28.7 | 33.2 | 30.3 | 5.30 | 5.80 | 2.19 | 0.20 | 0.17 | 0.70 | 0.90 |
| Ashenreach: square, noon | Development, crowd High | 26.1 | 35.0 | 34.7 | 5.17 | 6.57 | 2.36 | 0.17 | 0.17 | 0.87 | 0.94 |
| Ashenreach: square, noon | Development, crowd Medium, hidden: crowd | 30.2 | 31.5 | 24.5 | 5.77 | 5.71 | 1.35 | 0.19 | 0.16 | 0.55 | 0.00 |
| Ashenreach: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 28.8 | 33.0 | 21.6 | 5.01 | 6.21 | 1.26 | 0.29 | 0.20 | 0.00 | 0.51 |
| Ashenreach: square, noon | Development, crowd Medium, hidden: anim | 29.7 | 32.2 | 18.9 | 5.38 | 7.08 | 0.80 | 0.28 | 0.20 | 0.60 | 0.41 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 35.1 | 26.7 | 17.6 | - | - | - | - | - | 0.38 | 0.23 |
| Ashenreach: square, midnight | Development, crowd Medium | 32.2 | 29.4 | 24.4 | 0.02 | 4.65 | 1.53 | 0.38 | 0.18 | 0.35 | 0.25 |
| Graymourne: square, noon | Shipping, crowd Medium | 29.1 | 33.2 | 12.3 | - | - | - | - | - | 0.71 | 0.45 |
| Graymourne: square, noon | Development, crowd Medium | 27.2 | 35.4 | 21.9 | 6.04 | 7.40 | 3.60 | 0.12 | 0.18 | 0.84 | 0.54 |
| Graymourne: square, noon | Development, crowd Low | 27.8 | 34.2 | 22.1 | 5.12 | 7.29 | 2.77 | 0.12 | 0.17 | 0.86 | 0.46 |
| Graymourne: square, noon | Development, crowd High | 26.9 | 35.7 | 24.2 | 6.72 | 7.04 | 3.25 | 0.12 | 0.15 | 0.93 | 0.63 |
| Graymourne: square, noon | Development, crowd Medium, hidden: crowd | 29.2 | 32.8 | 18.1 | 5.03 | 6.65 | 3.03 | 0.12 | 0.16 | 0.85 | 0.00 |
| Graymourne: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 29.6 | 32.4 | 14.5 | 5.53 | 6.05 | 2.39 | 0.12 | 0.17 | 0.00 | 0.55 |
| Graymourne: square, noon | Development, crowd Medium, hidden: anim | 29.9 | 31.7 | 13.1 | 5.68 | 6.78 | 1.73 | 0.12 | 0.18 | 0.93 | 0.49 |
| Graymourne: square, noon | Development, crowd Medium, traced | 27.4 | 35.0 | 25.5 | 6.03 | 6.65 | 3.40 | 0.12 | 0.15 | 0.89 | 0.58 |
| Graymourne: square, midnight | Shipping, crowd Medium | 34.6 | 27.8 | 10.6 | - | - | - | - | - | 0.40 | 0.21 |
| Graymourne: square, midnight | Development, crowd Medium | 32.5 | 29.4 | 17.9 | 0.03 | 5.37 | 3.08 | 0.21 | 0.19 | 0.41 | 0.23 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 29.8 | 32.5 | 15.8 | - | - | - | - | - | 0.68 | 0.42 |
| Vel Morrath: square, noon | Development, crowd Medium | 27.9 | 34.4 | 25.8 | 5.78 | 5.91 | 2.72 | 0.12 | 0.20 | 0.67 | 0.53 |
| Vel Morrath: square, noon | Development, crowd Low | 28.4 | 33.7 | 26.4 | 6.92 | 5.60 | 2.59 | 0.12 | 0.14 | 0.69 | 0.52 |
| Vel Morrath: square, noon | Development, crowd High | 26.6 | 36.2 | 29.0 | 5.35 | 6.88 | 2.80 | 0.12 | 0.20 | 0.73 | 0.71 |
| Vel Morrath: square, noon | Development, crowd Medium, hidden: crowd | 29.6 | 32.2 | 25.2 | 5.79 | 4.99 | 1.94 | 0.12 | 0.16 | 0.75 | 0.00 |
| Vel Morrath: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 30.0 | 31.7 | 20.8 | 4.99 | 5.71 | 1.39 | 0.12 | 0.14 | 0.00 | 0.51 |
| Vel Morrath: square, noon | Development, crowd Medium, hidden: anim | 29.9 | 31.9 | 19.1 | 6.49 | 6.40 | 0.98 | 0.12 | 0.19 | 0.73 | 0.46 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 35.1 | 26.7 | 14.1 | - | - | - | - | - | 0.40 | 0.28 |
| Vel Morrath: square, midnight | Development, crowd Medium | 32.2 | 29.8 | 21.2 | 0.02 | 5.09 | 2.09 | 0.17 | 0.19 | 0.37 | 0.28 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 27.6 | 34.9 | 20.2 | - | - | - | - | - | 0.92 | 0.55 |
| Kethrys Spire: square, noon | Development, crowd Medium | 25.7 | 36.9 | 33.1 | 6.69 | 5.78 | 3.38 | 0.18 | 0.14 | 0.93 | 0.71 |
| Kethrys Spire: square, noon | Development, crowd Low | 26.6 | 35.9 | 32.0 | 6.45 | 6.05 | 2.31 | 0.15 | 0.16 | 0.88 | 0.75 |
| Kethrys Spire: square, noon | Development, crowd High | 24.5 | 38.5 | 37.5 | 6.34 | 7.37 | 2.70 | 0.25 | 0.17 | 1.05 | 1.00 |
| Kethrys Spire: square, noon | Development, crowd Medium, hidden: crowd | 27.6 | 34.5 | 27.3 | 6.19 | 5.95 | 1.58 | 0.16 | 0.20 | 0.82 | 0.00 |
| Kethrys Spire: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 28.6 | 33.3 | 25.0 | 5.15 | 5.78 | 1.26 | 0.17 | 0.17 | 0.00 | 0.60 |
| Kethrys Spire: square, noon | Development, crowd Medium, hidden: anim | 28.7 | 32.7 | 21.4 | 6.76 | 6.29 | 0.59 | 0.14 | 0.17 | 0.89 | 0.55 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 38.5 | 24.7 | 14.7 | - | - | - | - | - | 0.32 | 0.20 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 32.0 | 29.7 | 26.3 | 0.02 | 5.40 | 1.58 | 0.24 | 0.17 | 0.37 | 0.28 |
| Heaven: square, noon | Shipping, crowd Medium | 29.1 | 33.1 | 17.1 | - | - | - | - | - | 0.73 | 0.32 |
| Heaven: square, noon | Development, crowd Medium | 25.6 | 36.8 | 30.4 | 5.81 | 6.46 | 4.28 | 2.24 | 1.52 | 0.78 | 0.37 |
| Heaven: square, noon | Development, crowd Low | 27.9 | 33.9 | 31.9 | 4.23 | 3.46 | 3.92 | 0.49 | 1.29 | 0.87 | 0.35 |
| Heaven: square, noon | Development, crowd High | 26.1 | 35.8 | 34.7 | 5.45 | 5.38 | 4.42 | 1.45 | 1.31 | 0.95 | 0.55 |
| Heaven: square, noon | Development, crowd Medium, hidden: crowd | 28.3 | 33.6 | 29.0 | 4.09 | 4.83 | 3.95 | 1.76 | 1.25 | 0.75 | 0.00 |
| Heaven: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 28.9 | 32.3 | 28.1 | 6.86 | 4.46 | 3.04 | 1.71 | 1.22 | 0.00 | 0.41 |
| Heaven: square, noon | Development, crowd Medium, hidden: anim | 28.1 | 33.2 | 29.2 | 6.94 | 6.05 | 2.55 | 1.21 | 1.42 | 0.88 | 0.39 |
| Heaven: square, noon | Development, crowd Medium, traced | 25.0 | 35.7 | 37.1 | 5.50 | 5.69 | 4.17 | 2.14 | 1.16 | 1.02 | 0.51 |
| Heaven: square, midnight | Shipping, crowd Medium | 36.0 | 26.6 | 14.2 | - | - | - | - | - | 0.26 | 0.16 |
| Heaven: square, midnight | Development, crowd Medium | 33.6 | 24.6 | 26.6 | 0.04 | 3.85 | 3.47 | 0.27 | 1.92 | 0.38 | 0.22 |

### 1920x1080: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 30.6 | 31.5 | 14.8 | - | - | - | - | - | 0.38 | 0.46 |
| Brokenspire: square, noon | Development, crowd Medium | 28.3 | 33.6 | 30.0 | 5.48 | 6.44 | 1.87 | 0.13 | 0.16 | 0.68 | 0.86 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 37.0 | 25.6 | 11.7 | - | - | - | - | - | 0.20 | 0.17 |
| Brokenspire: square, midnight | Development, crowd Medium | 35.0 | 26.7 | 19.5 | 0.03 | 5.80 | 1.03 | 0.18 | 0.18 | 0.25 | 0.23 |
| Ashenreach: square, noon | Shipping, crowd Medium | 31.3 | 30.8 | 15.8 | - | - | - | - | - | 0.41 | 0.41 |
| Ashenreach: square, noon | Development, crowd Medium | 28.6 | 33.1 | 27.2 | 5.92 | 5.48 | 1.80 | 0.12 | 0.20 | 0.59 | 0.54 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 36.5 | 26.2 | 14.1 | - | - | - | - | - | 0.26 | 0.19 |
| Ashenreach: square, midnight | Development, crowd Medium | 28.9 | 33.1 | 24.8 | 0.03 | 6.07 | 2.16 | 0.40 | 0.20 | 0.35 | 0.32 |
| Graymourne: square, noon | Shipping, crowd Medium | 29.2 | 33.2 | 11.8 | - | - | - | - | - | 0.62 | 0.41 |
| Graymourne: square, noon | Development, crowd Medium | 27.2 | 35.4 | 21.6 | 5.88 | 6.79 | 3.17 | 0.12 | 0.16 | 0.92 | 0.55 |
| Graymourne: square, midnight | Shipping, crowd Medium | 33.6 | 28.8 | 10.3 | - | - | - | - | - | 0.34 | 0.21 |
| Graymourne: square, midnight | Development, crowd Medium | 33.0 | 29.0 | 17.7 | 0.03 | 5.78 | 3.04 | 0.23 | 0.19 | 0.42 | 0.24 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 30.5 | 31.6 | 15.4 | - | - | - | - | - | 0.54 | 0.44 |
| Vel Morrath: square, noon | Development, crowd Medium | 27.6 | 34.9 | 28.2 | 6.62 | 6.75 | 2.62 | 0.19 | 0.23 | 0.77 | 0.63 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 34.8 | 27.7 | 12.3 | - | - | - | - | - | 0.28 | 0.21 |
| Vel Morrath: square, midnight | Development, crowd Medium | 34.6 | 27.5 | 23.6 | 0.03 | 5.31 | 1.58 | 0.23 | 0.18 | 0.43 | 0.33 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 29.6 | 32.3 | 17.1 | - | - | - | - | - | 0.68 | 0.49 |
| Kethrys Spire: square, noon | Development, crowd Medium | 25.6 | 37.4 | 33.5 | 6.24 | 7.10 | 2.29 | 0.16 | 0.19 | 1.02 | 0.70 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 42.5 | 22.3 | 13.3 | - | - | - | - | - | 0.25 | 0.20 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 32.9 | 27.9 | 26.4 | 0.02 | 2.81 | 1.07 | 0.19 | 0.14 | 0.44 | 0.28 |
| Heaven: square, noon | Shipping, crowd Medium | 30.2 | 31.9 | 15.9 | - | - | - | - | - | 0.53 | 0.28 |
| Heaven: square, noon | Development, crowd Medium | 27.0 | 35.0 | 31.4 | 5.86 | 4.63 | 3.89 | 2.26 | 1.54 | 0.80 | 0.41 |
| Heaven: square, midnight | Shipping, crowd Medium | 37.1 | 25.8 | 13.5 | - | - | - | - | - | 0.22 | 0.12 |
| Heaven: square, midnight | Development, crowd Medium | 31.8 | 29.6 | 27.7 | 0.04 | 3.66 | 3.34 | 0.19 | 2.88 | 0.34 | 0.17 |

## After list 25

Written 2026-12-09 12:36 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

The list of 2026-12-07's profile (`RD/RDList25a.cpp`): each run's heading names its build (a Development package for the GPU's passes, which a Shipping build compiles out), its crowd setting and who was hidden (`perf_mistward.ps1 -Hide`). Under each run's table: its threads and cores, the game thread by system and the GPU by pass, from the same places' `cpu25|` and `gpu25|` lines.

### 3840x2160 (Shipping, crowd Medium)

Measured 2026-12-09 08:03 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_shipping_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 19.2 | 78.1 | 91.0 | 14.4 | 15.0 | 11.1 | 31.0 | 300 | 0.0, -0.1 | farms | -34 % |
| Brokenspire: square, midnight | 17.6 | 90.9 | 102.7 | 12.5 | 14.2 | 9.4 | 25.3 | 300 | 0.0, -0.1 | farms | -41 % |
| Brokenspire: street, noon | 24.5 | 54.2 | 64.5 | 15.3 | 15.7 | 9.0 | 30.4 | 367 | 0.0, -0.2 | farms | -22 % |
| Brokenspire: street, midnight | 26.3 | 56.7 | 69.2 | 12.7 | 16.6 | 7.8 | 24.7 | 395 | 0.0, -0.2 | farms | -28 % |
| Brokenspire: inside a home, noon | 39.9 | 29.0 | 30.0 | 11.1 | 6.6 | 8.8 | 23.9 | 600 | 0.0, -0.0 | farms | +31 % |
| Ashenreach: square, noon | 15.3 | 116.1 | 185.1 | 22.2 | 27.8 | 15.2 | 33.4 | 300 | 35.0, -0.1 | burned plain | -46 % |
| Ashenreach: square, midnight | 37.1 | 29.1 | 32.3 | 12.0 | 7.5 | 11.2 | 25.6 | 558 | 35.0, -0.1 | burned plain | +6 % |
| Ashenreach: street, noon | 34.0 | 32.1 | 32.9 | 11.3 | 6.5 | 8.7 | 28.4 | 510 | 35.0, -0.2 | burned plain | +21 % |
| Ashenreach: street, midnight | 40.1 | 26.1 | 26.7 | 9.3 | 5.5 | 7.6 | 23.9 | 602 | 35.0, -0.2 | burned plain | +27 % |
| Ashenreach: inside a home, noon | 39.5 | 28.4 | 29.6 | 12.2 | 6.3 | 9.6 | 24.2 | 594 | 35.0, -0.1 | burned plain | +20 % |
| Graymourne: square, noon | 28.2 | 39.2 | 41.9 | 10.2 | 6.2 | 10.5 | 34.3 | 424 | 99.0, -0.0 | coastal regions | -3 % |
| Graymourne: square, midnight | 31.7 | 33.3 | 35.0 | 9.9 | 5.4 | 9.5 | 30.6 | 476 | 99.0, -0.0 | coastal regions | -8 % |
| Graymourne: street, noon | 34.7 | 31.8 | 32.8 | 9.0 | 5.1 | 7.1 | 27.8 | 521 | 98.9, -0.0 | coastal regions | +4 % |
| Graymourne: street, midnight | 38.8 | 27.0 | 27.6 | 8.1 | 4.8 | 6.8 | 24.9 | 582 | 98.9, -0.0 | coastal regions | -5 % |
| Graymourne: inside a home, noon | 37.2 | 31.1 | 33.0 | 10.3 | 5.4 | 8.0 | 25.7 | 559 | 99.0, -0.0 | coastal regions | -1 % |
| Vel Morrath: square, noon | 29.6 | 36.9 | 38.1 | 11.2 | 6.2 | 10.4 | 32.6 | 444 | 27.5, 37.6 | mountains | -1 % |
| Vel Morrath: square, midnight | 35.5 | 30.7 | 35.1 | 9.0 | 5.5 | 9.4 | 26.9 | 533 | 27.5, 37.6 | mountains | +1 % |
| Vel Morrath: street, noon | 35.0 | 33.2 | 34.3 | 10.2 | 5.5 | 7.4 | 27.4 | 526 | 27.5, 37.7 | mountains | +11 % |
| Vel Morrath: street, midnight | 40.3 | 25.6 | 26.3 | 9.0 | 4.8 | 6.9 | 23.7 | 605 | 27.5, 37.7 | mountains | +7 % |
| Vel Morrath: inside a home, noon | 39.6 | 28.9 | 31.2 | 8.8 | 5.3 | 7.9 | 24.2 | 594 | 27.5, 37.6 | mountains | +0 % |
| Kethrys Spire: square, noon | 26.6 | 42.5 | 48.8 | 15.6 | 7.1 | 12.0 | 36.3 | 400 | 76.3, -35.0 | glacial | -4 % |
| Kethrys Spire: square, midnight | 34.6 | 31.2 | 35.7 | 11.9 | 6.6 | 9.6 | 27.6 | 519 | 76.3, -35.0 | glacial | -10 % |
| Kethrys Spire: street, noon | 33.9 | 32.2 | 33.1 | 11.6 | 5.7 | 8.1 | 28.4 | 509 | 76.3, -35.1 | glacial | +1 % |
| Kethrys Spire: street, midnight | 40.7 | 25.4 | 26.2 | 8.6 | 5.1 | 7.3 | 23.5 | 612 | 76.3, -35.1 | glacial | +1 % |
| Kethrys Spire: inside a home, noon | 38.2 | 29.0 | 30.4 | 10.4 | 5.7 | 8.0 | 25.1 | 573 | 76.3, -35.0 | glacial | -1 % |
| Heaven: square, noon | 30.5 | 38.2 | 44.9 | 8.7 | 5.8 | 9.8 | 31.4 | 458 | 57.1, -55.5 | volcanoes | +5 % |
| Heaven: square, midnight | 38.4 | 28.6 | 32.1 | 6.5 | 5.0 | 6.7 | 24.8 | 577 | 57.1, -55.5 | volcanoes | +7 % |
| Heaven: street, noon | 35.6 | 31.5 | 32.8 | 9.2 | 5.2 | 7.1 | 26.7 | 534 | 57.1, -55.6 | volcanoes | +4 % |
| Heaven: street, midnight | 40.5 | 26.3 | 27.5 | 8.6 | 5.0 | 7.0 | 23.4 | 608 | 57.1, -55.6 | volcanoes | +5 % |
| Heaven: inside a home, noon | 38.8 | 29.2 | 31.8 | 8.4 | 5.4 | 7.0 | 24.5 | 583 | 57.1, -55.5 | volcanoes | +2 % |
| grasslands | 37.4 | 27.9 | 28.9 | 4.4 | 4.0 | 5.3 | 25.5 | 562 | 4.5, -0.4 | grasslands | +0 % |
| grasslands: running | 38.5 | 27.3 | 28.0 | 4.8 | 4.1 | 5.3 | 24.9 | 1156 | 4.4, -0.3 (106 m run) | grasslands | +1 % |
| meadows | 37.7 | 27.8 | 28.7 | 4.1 | 3.8 | 4.8 | 25.5 | 566 | 6.4, 5.9 | meadows | +2 % |
| meadows: running | 41.3 | 26.3 | 27.2 | 4.0 | 3.7 | 4.6 | 23.3 | 1240 | 6.4, 6.0 (104 m run) | meadows | +0 % |
| farms | 38.3 | 27.4 | 28.0 | 5.1 | 3.7 | 5.3 | 25.1 | 575 | 1.5, -1.2 | farms | +1 % |
| farms: running | 37.9 | 27.6 | 28.4 | 5.1 | 3.9 | 5.3 | 25.4 | 1137 | 1.6, -1.1 (102 m run) | farms | +0 % |
| savannahs | 39.0 | 26.9 | 27.8 | 4.3 | 3.8 | 5.0 | 24.7 | 585 | -6.8, -17.3 | savannahs | -1 % |
| savannahs: running | 38.0 | 28.0 | 28.7 | 4.0 | 3.8 | 4.8 | 25.3 | 1141 | -6.6, -17.3 (106 m run) | savannahs | -1 % |
| hills | 37.1 | 28.3 | 28.9 | 4.0 | 3.7 | 4.7 | 26.0 | 557 | -9.7, 5.3 | hills | -3 % |
| hills: running | 39.3 | 27.7 | 28.7 | 4.0 | 3.8 | 4.8 | 24.6 | 1181 | -9.7, 5.2 (73 m run) | hills | -2 % |
| mountains | 46.2 | 22.9 | 23.6 | 2.2 | 3.6 | 4.3 | 20.6 | 693 | 10.5, 0.4 | mountains | -0 % |
| mountains: running | 43.3 | 24.7 | 25.4 | 2.1 | 3.7 | 4.3 | 22.1 | 1300 | 10.5, 0.5 (104 m run) | mountains | -1 % |
| tundras | 38.5 | 27.4 | 28.2 | 6.6 | 4.0 | 6.2 | 24.7 | 577 | 59.3, -10.2 | tundras | +4 % |
| tundras: running | 37.2 | 28.5 | 29.5 | 7.2 | 4.2 | 6.4 | 25.7 | 1115 | 59.4, -10.2 (105 m run) | tundras | +4 % |
| plains | 38.2 | 27.5 | 28.2 | 7.0 | 4.4 | 6.4 | 25.2 | 574 | 0.7, -8.0 | plains | -0 % |
| plains: running | 41.8 | 26.6 | 27.5 | 6.5 | 4.2 | 6.2 | 23.0 | 1254 | 0.7, -7.9 (74 m run) | plains | -0 % |
| pine forests | 38.2 | 27.7 | 28.2 | 4.6 | 4.2 | 5.8 | 25.3 | 573 | 31.2, -16.9 | pine forests | -0 % |
| pine forests: running | 36.7 | 29.4 | 30.7 | 4.9 | 4.9 | 5.8 | 26.2 | 1102 | 31.3, -17.0 (105 m run) | pine forests | -1 % |
| temperate autumn forests | 33.6 | 36.8 | 37.9 | 5.0 | 4.8 | 6.0 | 28.6 | 504 | 13.3, -38.6 | temperate autumn forests | +6 % |
| temperate autumn forests: running | 21.5 | 58.9 | 60.9 | 6.5 | 4.9 | 6.6 | 44.4 | 646 | 13.3, -38.6 (105 m run) | temperate autumn forests | -33 % |
| marshes | 32.2 | 40.7 | 42.2 | 4.0 | 4.2 | 6.0 | 29.6 | 484 | 24.6, 13.0 | marshes | -18 % |
| marshes: running | 38.3 | 27.7 | 28.6 | 3.7 | 4.0 | 5.4 | 25.0 | 1148 | 24.7, 13.0 (90 m run) | marshes | -2 % |
| wetlands | 27.5 | 40.4 | 41.4 | 4.7 | 4.5 | 5.7 | 34.7 | 412 | 20.7, 18.4 | wetlands | -24 % |
| wetlands: running | 25.2 | 45.0 | 47.2 | 4.7 | 4.7 | 5.9 | 37.7 | 756 | 20.7, 18.5 (90 m run) | wetlands | -33 % |
| mountains and peaks | 45.3 | 23.3 | 24.0 | 1.9 | 3.9 | 4.8 | 21.1 | 680 | -15.1, -17.9 | mountains and peaks | +0 % |
| mountains and peaks: running | 45.3 | 23.5 | 24.3 | 2.0 | 3.9 | 4.7 | 20.9 | 1361 | -15.1, -17.8 (71 m run) | mountains and peaks | -0 % |
| volcanoes | 21.7 | 50.2 | 55.7 | 15.0 | 34.8 | 8.2 | 19.6 | 326 | 61.6, -55.5 | volcanoes | +11 % |
| volcanoes: running | 21.0 | 50.2 | 62.1 | 15.7 | 36.2 | 8.4 | 20.4 | 631 | 61.5, -55.4 (105 m run) | volcanoes | +10 % |
| coastal regions | 37.3 | 28.4 | 28.9 | 3.7 | 4.2 | 5.2 | 25.8 | 560 | -30.8, -1.3 | coastal regions | -4 % |
| coastal regions: running | 37.9 | 27.9 | 28.7 | 3.5 | 4.1 | 5.0 | 25.4 | 1136 | -30.7, -1.2 (105 m run) | coastal regions | -3 % |
| arctic regions | 40.4 | 27.1 | 34.7 | 3.9 | 4.9 | 6.2 | 23.5 | 607 | 84.0, 19.0 | arctic regions | +13 % |
| arctic regions: running | 40.8 | 26.1 | 27.0 | 3.5 | 4.3 | 5.8 | 23.4 | 1223 | 83.9, 19.1 (105 m run) | arctic regions | +15 % |
| canyons | 41.9 | 25.4 | 34.0 | 6.3 | 5.1 | 6.5 | 22.8 | 629 | -8.0, -8.7 | canyons | +0 % |
| canyons: running | 36.2 | 33.7 | 35.1 | 6.0 | 4.8 | 6.4 | 26.5 | 1085 | -8.1, -8.8 (105 m run) | canyons | -14 % |
| mesas | 31.7 | 33.2 | 33.9 | 5.7 | 4.5 | 6.2 | 29.9 | 476 | -16.4, 4.6 | mesas | -24 % |
| mesas: running | 31.6 | 33.8 | 34.9 | 6.4 | 4.6 | 6.6 | 29.9 | 949 | -16.3, 4.6 (104 m run) | mesas | -25 % |
| canyon networks | 37.4 | 29.0 | 30.2 | 4.5 | 4.3 | 5.9 | 24.8 | 562 | -13.0, -2.9 | canyon networks | -25 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 38.0 | 27.7 | 28.3 | 3.7 | 4.0 | 5.6 | 25.3 | 570 | 39.8, 34.8 | cold steppes | +1 % |
| cold steppes: running | 37.5 | 28.2 | 29.1 | 3.7 | 4.1 | 5.3 | 25.6 | 1126 | 39.9, 34.7 (105 m run) | cold steppes | +1 % |
| highland moorland | 37.8 | 27.9 | 28.7 | 5.0 | 4.3 | 6.0 | 25.3 | 568 | 26.6, 19.2 | highland moorland | -3 % |
| highland moorland: running | 39.9 | 26.8 | 27.6 | 5.2 | 4.4 | 6.1 | 23.9 | 1197 | 26.7, 19.3 (105 m run) | highland moorland | +3 % |
| boreal pine forest | 35.9 | 29.3 | 30.0 | 6.7 | 4.5 | 6.3 | 26.8 | 539 | 52.6, -23.5 | boreal pine forest | +1 % |
| boreal pine forest: running | 35.1 | 30.4 | 31.5 | 6.3 | 4.4 | 6.0 | 27.4 | 1055 | 52.5, -23.5 (106 m run) | boreal pine forest | -0 % |
| temperate aspen | 38.9 | 27.9 | 29.1 | 5.0 | 4.6 | 6.0 | 24.6 | 584 | 31.2, -10.3 | temperate aspen | -4 % |
| temperate aspen: running | 38.7 | 28.2 | 29.1 | 4.9 | 4.7 | 5.9 | 24.9 | 1160 | 31.3, -10.2 (105 m run) | temperate aspen | -4 % |
| volcanic tundra | 38.6 | 27.8 | 28.4 | 8.7 | 5.2 | 7.6 | 24.8 | 579 | 61.5, -0.8 | volcanic tundra | +2 % |
| volcanic tundra: running | 40.7 | 26.4 | 27.3 | 8.1 | 5.1 | 7.3 | 23.5 | 1220 | 61.6, -0.8 (105 m run) | volcanic tundra | +7 % |
| burned plain | 41.4 | 25.6 | 26.1 | 4.0 | 4.0 | 5.1 | 23.2 | 621 | 37.5, 0.0 | burned plain | -3 % |
| burned plain: running | 40.4 | 26.3 | 27.0 | 3.9 | 4.1 | 5.2 | 23.8 | 1211 | 37.5, 0.1 (105 m run) | burned plain | -3 % |
| geothermal caldera | 36.3 | 29.0 | 29.7 | 4.7 | 4.2 | 6.3 | 26.6 | 544 | 27.8, -43.8 | geothermal caldera | +3 % |
| geothermal caldera: running | 34.9 | 31.0 | 31.9 | 5.1 | 4.6 | 6.6 | 27.5 | 1047 | 27.9, -43.8 (105 m run) | geothermal caldera | +5 % |
| glacial | 15.2 | 113.9 | 137.4 | 19.9 | 25.6 | 14.6 | 34.4 | 300 | 76.3, -35.1 | glacial | -44 % |
| glacial: running | 16.9 | 118.6 | 152.8 | 18.5 | 23.7 | 13.1 | 32.9 | 506 | 76.3, -35.0 (47 m run) | glacial | -42 % |
| taigas | 37.4 | 28.4 | 29.6 | 4.0 | 4.4 | 5.9 | 25.8 | 561 | 67.6, 20.8 | taigas | +4 % |
| taigas: running | 36.0 | 30.1 | 32.3 | 4.3 | 4.2 | 5.6 | 26.7 | 1081 | 67.7, 20.9 (106 m run) | taigas | +3 % |
| rocky coastal | 48.5 | 21.7 | 22.2 | 2.4 | 3.7 | 4.6 | 19.5 | 729 | -22.9, -13.1 | rocky coastal | -1 % |
| rocky coastal: running | 47.5 | 22.3 | 23.1 | 2.3 | 3.8 | 4.6 | 19.8 | 1427 | -22.8, -13.1 (105 m run) | rocky coastal | -0 % |
| mistward_castle: first hall | 47.5 | 22.0 | 22.5 | 3.3 | 4.1 | 5.8 | 20.2 | 713 | 0.0, 0.0 | - | -0 % |
| heaven_fortress: first hall | 47.6 | 21.9 | 22.4 | 2.2 | 3.1 | 4.7 | 19.9 | 715 | 0.0, 0.0 | - | -0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 14.4 | 15.0 | 11.1 | 31.0 | 28 | 19 | 38 | 15 | 17 | 54 | 3.41 | 8 | 100 | 100-100 | 0 |
| Brokenspire: square, midnight | 12.5 | 14.2 | 9.4 | 25.3 | 24 | 13 | 32 | 15 | 13 | 57 | 2.70 | 9 | 100 | 100-100 | 0 |
| Brokenspire: street, noon | 15.3 | 15.7 | 9.0 | 30.5 | 32 | 18 | 50 | 15 | 30 | 62 | 5.71 | 6 | 100 | 100-100 | 0 |
| Brokenspire: street, midnight | 12.6 | 16.6 | 7.8 | 24.7 | 30 | 18 | 43 | 16 | 22 | 52 | 4.76 | 6 | 100 | 100-100 | 0 |
| Brokenspire: inside a home, noon | 11.1 | 6.6 | 8.8 | 23.9 | 44 | 24 | 80 | 16 | 30 | 59 | 8.71 | 5 | 95 | 89-98 | 3 |
| Ashenreach: square, noon | 22.2 | 27.8 | 15.2 | 33.4 | 30 | 18 | 44 | 16 | 18 | 46 | 3.80 | 8 | 100 | 100-100 | 0 |
| Ashenreach: square, midnight | 12.0 | 7.5 | 11.2 | 25.5 | 45 | 23 | 78 | 16 | 31 | 58 | 6.99 | 6 | 89 | 85-93 | 3 |
| Ashenreach: street, noon | 11.3 | 6.5 | 8.7 | 28.3 | 40 | 23 | 67 | 16 | 29 | 56 | 6.05 | 7 | 71 | 65-80 | 5 |
| Ashenreach: street, midnight | 9.3 | 5.5 | 7.6 | 23.9 | 34 | 18 | 64 | 16 | 23 | 44 | 4.87 | 7 | 62 | 50-79 | 8 |
| Ashenreach: inside a home, noon | 12.2 | 6.3 | 9.6 | - | - | - | - | - | - | - | - | - | 49 | 40-60 | 6 |
| Graymourne: square, noon | 10.2 | 6.2 | 10.5 | 34.3 | 29 | 15 | 57 | 16 | 24 | 42 | 4.91 | 6 | 52 | 43-65 | 7 |
| Graymourne: square, midnight | 9.9 | 5.4 | 9.5 | 30.6 | 28 | 16 | 55 | 17 | 24 | 47 | 5.21 | 5 | 50 | 36-66 | 9 |
| Graymourne: street, noon | 9.0 | 5.1 | 7.1 | 27.8 | 32 | 17 | 58 | 17 | 26 | 51 | 5.59 | 6 | 54 | 43-66 | 7 |
| Graymourne: street, midnight | 8.1 | 4.8 | 6.8 | 24.9 | 31 | 16 | 55 | 17 | 27 | 49 | 5.74 | 5 | 54 | 38-66 | 8 |
| Graymourne: inside a home, noon | 10.3 | 5.4 | 7.9 | 25.7 | 39 | 20 | 62 | 17 | 31 | 59 | 6.72 | 6 | 67 | 53-78 | 7 |
| Vel Morrath: square, noon | 11.2 | 6.2 | 10.4 | 32.6 | 34 | 16 | 61 | 17 | 23 | 44 | 5.05 | 7 | 48 | 36-61 | 8 |
| Vel Morrath: square, midnight | 9.0 | 5.4 | 9.4 | 26.9 | 31 | 17 | 63 | 17 | 22 | 45 | 5.06 | 6 | 48 | 36-62 | 9 |
| Vel Morrath: street, noon | 10.2 | 5.5 | 7.4 | 27.4 | 33 | 18 | 57 | 17 | 31 | 56 | 6.44 | 5 | 63 | 50-75 | 7 |
| Vel Morrath: street, midnight | 9.0 | 4.8 | 6.9 | 23.7 | 35 | 17 | 59 | 17 | 28 | 55 | 5.93 | 6 | 58 | 42-68 | 8 |
| Vel Morrath: inside a home, noon | 8.8 | 5.3 | 7.9 | 24.2 | 38 | 19 | 71 | 17 | 24 | 49 | 5.50 | 7 | 53 | 41-67 | 8 |
| Kethrys Spire: square, noon | 15.6 | 7.1 | 12.0 | 36.3 | 41 | 17 | 61 | 17 | 33 | 62 | 6.96 | 6 | 68 | 54-80 | 8 |
| Kethrys Spire: square, midnight | 11.9 | 6.6 | 9.6 | 27.6 | 40 | 19 | 65 | 17 | 33 | 61 | 6.98 | 6 | 70 | 56-81 | 7 |
| Kethrys Spire: street, noon | 11.6 | 5.7 | 8.1 | 28.3 | 42 | 14 | 66 | 17 | 33 | 59 | 7.00 | 6 | 66 | 51-79 | 8 |
| Kethrys Spire: street, midnight | 8.6 | 5.1 | 7.3 | 23.5 | 34 | 19 | 70 | 17 | 26 | 54 | 5.75 | 6 | 57 | 46-70 | 8 |
| Kethrys Spire: inside a home, noon | 10.4 | 5.7 | 8.0 | 25.1 | 38 | 20 | 67 | 17 | 33 | 62 | 6.92 | 5 | 64 | 49-79 | 9 |
| Heaven: square, noon | 8.7 | 5.8 | 9.8 | 31.4 | 24 | 17 | 60 | 19 | 16 | 35 | 4.26 | 6 | 43 | 34-58 | 8 |
| Heaven: square, midnight | 6.6 | 5.0 | 6.7 | 24.8 | 25 | 17 | 55 | 19 | 15 | 33 | 3.82 | 7 | 40 | 32-52 | 7 |
| Heaven: street, noon | 9.2 | 5.2 | 7.1 | 26.7 | 33 | 19 | 64 | 19 | 22 | 47 | 5.45 | 6 | 58 | 47-71 | 7 |
| Heaven: street, midnight | 8.6 | 5.0 | 7.0 | 23.4 | 35 | 17 | 59 | 19 | 20 | 44 | 4.98 | 7 | 57 | 46-72 | 8 |
| Heaven: inside a home, noon | 8.4 | 5.4 | 7.0 | 24.5 | 33 | 20 | 62 | 19 | 18 | 42 | 4.68 | 7 | 54 | 42-68 | 8 |
| grasslands | 4.4 | 4.0 | 5.3 | 25.5 | 17 | 13 | 48 | 19 | 9 | 23 | 2.54 | 7 | 36 | 23-59 | 10 |
| grasslands: running | 4.8 | 4.1 | 5.3 | 24.9 | 18 | 15 | 50 | 19 | 9 | 25 | 2.74 | 7 | 36 | 24-52 | 9 |
| meadows | 4.1 | 3.8 | 4.8 | 25.5 | 16 | 14 | 40 | 19 | 8 | 21 | 2.28 | 7 | 26 | 20-34 | 4 |
| meadows: running | 4.0 | 3.7 | 4.6 | 23.3 | 16 | 15 | 47 | 19 | 9 | 24 | 2.55 | 6 | 29 | 21-42 | 7 |
| farms | 5.1 | 3.7 | 5.3 | 25.1 | 18 | 13 | 51 | 19 | 8 | 22 | 2.44 | 7 | 29 | 20-40 | 6 |
| farms: running | 5.1 | 3.9 | 5.3 | 25.4 | 19 | 14 | 44 | 19 | 9 | 24 | 2.53 | 8 | 27 | 19-40 | 6 |
| savannahs | 4.3 | 3.7 | 5.0 | 24.7 | 17 | 14 | 41 | 19 | 7 | 20 | 2.06 | 8 | 26 | 18-40 | 6 |
| savannahs: running | 4.0 | 3.8 | 4.8 | 25.3 | 16 | 13 | 41 | 19 | 7 | 20 | 2.09 | 7 | 23 | 16-37 | 6 |
| hills | 3.9 | 3.7 | 4.7 | 26.0 | 15 | 13 | 44 | 19 | 7 | 19 | 2.12 | 7 | 23 | 14-36 | 7 |
| hills: running | 4.0 | 3.8 | 4.8 | 24.6 | 16 | 13 | 44 | 19 | 8 | 22 | 2.37 | 7 | 27 | 18-43 | 8 |
| mountains | 2.2 | 3.6 | 4.3 | 20.6 | 10 | 16 | 50 | 19 | 8 | 24 | 2.25 | 5 | 25 | 19-39 | 6 |
| mountains: running | 2.1 | 3.7 | 4.3 | 22.1 | 10 | 16 | 44 | 19 | 7 | 22 | 2.14 | 5 | 25 | 18-35 | 6 |
| tundras | 6.6 | 4.0 | 6.2 | 24.7 | 26 | 15 | 57 | 19 | 17 | 39 | 4.22 | 6 | 42 | 32-58 | 8 |
| tundras: running | 7.2 | 4.2 | 6.4 | 25.7 | 26 | 14 | 56 | 19 | 17 | 40 | 4.40 | 6 | 44 | 36-59 | 7 |
| plains | 7.0 | 4.4 | 6.4 | 25.2 | 28 | 14 | 54 | 19 | 9 | 26 | 2.80 | 10 | 31 | 20-43 | 7 |
| plains: running | 6.5 | 4.2 | 6.2 | 23.0 | 28 | 15 | 59 | 19 | 11 | 30 | 3.30 | 8 | 34 | 25-48 | 7 |
| pine forests | 4.6 | 4.2 | 5.8 | 25.3 | 17 | 14 | 51 | 19 | 7 | 23 | 2.31 | 7 | 25 | 15-43 | 9 |
| pine forests: running | 4.9 | 4.9 | 5.9 | 26.2 | 17 | 15 | 50 | 19 | 8 | 23 | 2.45 | 7 | 44 | 33-60 | 9 |
| temperate autumn forests | 5.0 | 4.9 | 6.0 | 28.6 | 17 | 13 | 52 | 19 | 8 | 22 | 2.39 | 7 | 46 | 33-62 | 8 |
| temperate autumn forests: running | 6.5 | 4.9 | 6.6 | 44.4 | 13 | 9 | 31 | 19 | 6 | 16 | 1.74 | 7 | 31 | 21-47 | 7 |
| marshes | 4.0 | 4.2 | 6.0 | 29.5 | 13 | 11 | 45 | 19 | 7 | 20 | 2.18 | 6 | 33 | 24-49 | 9 |
| marshes: running | 3.7 | 4.0 | 5.4 | 25.0 | 15 | 14 | 48 | 19 | 9 | 23 | 2.50 | 6 | 31 | 24-44 | 5 |
| wetlands | 4.7 | 4.5 | 5.7 | 34.7 | 12 | 10 | 37 | 19 | 7 | 19 | 1.91 | 6 | 32 | 21-51 | 8 |
| wetlands: running | 4.7 | 4.7 | 5.9 | 37.7 | 12 | 10 | 36 | 19 | 6 | 17 | 1.81 | 7 | 31 | 20-45 | 9 |
| mountains and peaks | 1.9 | 3.9 | 4.8 | 21.1 | 8 | 16 | 51 | 19 | 8 | 24 | 2.25 | 4 | 27 | 17-47 | 9 |
| mountains and peaks: running | 2.0 | 3.9 | 4.6 | 20.9 | 8 | 16 | 49 | 19 | 8 | 22 | 2.29 | 4 | 27 | 18-45 | 8 |
| volcanoes | 15.0 | 34.8 | 8.2 | 19.5 | 29 | 16 | 33 | 19 | 43 | 88 | 8.98 | 3 | 86 | 71-95 | 8 |
| volcanoes: running | 15.7 | 36.2 | 8.4 | 20.3 | 31 | 13 | 34 | 19 | 43 | 87 | 8.99 | 3 | 83 | 58-96 | 12 |
| coastal regions | 3.7 | 4.1 | 5.2 | 25.8 | 14 | 12 | 43 | 19 | 7 | 21 | 2.14 | 7 | 30 | 22-44 | 6 |
| coastal regions: running | 3.5 | 4.1 | 5.0 | 25.4 | 14 | 15 | 47 | 19 | 8 | 22 | 2.25 | 6 | 30 | 18-45 | 8 |
| arctic regions | 3.9 | 4.9 | 6.2 | 23.5 | 13 | 15 | 55 | 19 | 7 | 22 | 2.18 | 6 | 69 | 52-87 | 12 |
| arctic regions: running | 3.5 | 4.3 | 5.8 | 23.4 | 14 | 15 | 50 | 19 | 7 | 22 | 2.19 | 6 | 41 | 27-68 | 12 |
| canyons | 6.3 | 5.1 | 6.5 | 22.8 | 26 | 19 | 64 | 19 | 9 | 26 | 2.84 | 9 | 65 | 54-76 | 8 |
| canyons: running | 6.0 | 4.8 | 6.4 | 26.5 | 20 | 17 | 51 | 19 | 8 | 24 | 2.40 | 8 | 42 | 30-56 | 9 |
| mesas | 5.7 | 4.5 | 6.2 | 29.9 | 18 | 12 | 43 | 19 | 6 | 18 | 1.97 | 9 | 32 | 21-48 | 8 |
| mesas: running | 6.4 | 4.6 | 6.6 | 29.9 | 19 | 11 | 42 | 19 | 7 | 20 | 2.06 | 9 | 32 | 21-51 | 9 |
| canyon networks | 4.5 | 4.3 | 5.9 | 24.8 | 15 | 14 | 42 | 19 | 7 | 24 | 2.13 | 7 | 33 | 20-54 | 10 |
| cold steppes | 3.7 | 4.0 | 5.6 | 25.3 | 14 | 15 | 46 | 19 | 8 | 22 | 2.25 | 6 | 33 | 21-54 | 11 |
| cold steppes: running | 3.7 | 4.1 | 5.3 | 25.6 | 14 | 13 | 43 | 19 | 8 | 21 | 2.25 | 6 | 25 | 18-46 | 8 |
| highland moorland | 5.0 | 4.3 | 6.0 | 25.3 | 17 | 16 | 47 | 19 | 10 | 27 | 2.66 | 6 | 40 | 25-65 | 12 |
| highland moorland: running | 5.2 | 4.4 | 6.1 | 23.9 | 20 | 16 | 53 | 19 | 11 | 27 | 2.95 | 7 | 40 | 25-63 | 13 |
| boreal pine forest | 6.7 | 4.5 | 6.3 | 26.8 | 23 | 14 | 56 | 19 | 13 | 32 | 3.48 | 7 | 48 | 37-64 | 8 |
| boreal pine forest: running | 6.3 | 4.4 | 6.0 | 27.4 | 22 | 15 | 52 | 19 | 13 | 32 | 3.51 | 6 | 41 | 33-52 | 6 |
| temperate aspen | 5.0 | 4.6 | 6.0 | 24.6 | 19 | 16 | 51 | 19 | 9 | 25 | 2.51 | 7 | 34 | 26-55 | 9 |
| temperate aspen: running | 4.9 | 4.6 | 5.9 | 24.9 | 18 | 16 | 53 | 19 | 9 | 25 | 2.66 | 7 | 44 | 36-61 | 7 |
| volcanic tundra | 8.7 | 5.2 | 7.6 | 24.8 | 31 | 18 | 62 | 19 | 18 | 43 | 4.53 | 7 | 88 | 85-94 | 3 |
| volcanic tundra: running | 8.1 | 5.1 | 7.3 | 23.5 | 32 | 17 | 65 | 19 | 16 | 39 | 4.32 | 7 | 85 | 79-94 | 4 |
| burned plain | 4.0 | 4.1 | 5.1 | 23.2 | 14 | 15 | 48 | 19 | 8 | 22 | 2.23 | 6 | 27 | 15-50 | 11 |
| burned plain: running | 3.9 | 4.1 | 5.2 | 23.8 | 14 | 15 | 46 | 19 | 7 | 23 | 2.19 | 6 | 26 | 15-48 | 11 |
| geothermal caldera | 4.7 | 4.2 | 6.3 | 26.6 | 17 | 14 | 45 | 19 | 9 | 23 | 2.44 | 7 | 27 | 16-50 | 10 |
| geothermal caldera: running | 5.1 | 4.6 | 6.6 | 27.5 | 17 | 14 | 47 | 19 | 9 | 23 | 2.47 | 7 | 29 | 17-52 | 10 |
| glacial | 19.9 | 25.6 | 14.6 | 34.4 | 25 | 18 | 40 | 19 | 14 | 35 | 3.42 | 7 | 100 | 100-100 | 0 |
| glacial: running | 18.5 | 23.7 | 13.1 | 32.9 | 28 | 18 | 41 | 19 | 13 | 37 | 3.45 | 8 | 99 | 99-100 | 0 |
| taigas | 4.0 | 4.4 | 5.9 | 25.8 | 15 | 13 | 47 | 19 | 7 | 20 | 2.18 | 7 | 33 | 19-56 | 12 |
| taigas: running | 4.3 | 4.2 | 5.6 | 26.7 | 15 | 13 | 44 | 19 | 7 | 21 | 2.16 | 7 | 25 | 14-49 | 10 |
| rocky coastal | 2.4 | 3.7 | 4.6 | 19.5 | 11 | 17 | 49 | 19 | 8 | 24 | 2.37 | 5 | 26 | 15-48 | 10 |
| rocky coastal: running | 2.3 | 3.8 | 4.6 | 19.8 | 11 | 16 | 49 | 19 | 8 | 22 | 2.28 | 5 | 26 | 15-50 | 10 |
| mistward_castle: first hall | 3.3 | 4.1 | 5.8 | 20.2 | 15 | 16 | 52 | 20 | 9 | 26 | 2.63 | 6 | 27 | 15-53 | 11 |
| heaven_fortress: first hall | 2.2 | 3.1 | 4.7 | 19.9 | 10 | 14 | 47 | 16 | 7 | 18 | 1.94 | 5 | 22 | 10-44 | 11 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.90 | 0.27 | 0.85 | 0.33 | 0.08 | 0.00 | 0.13 | 0.12 | 0.59 | 0.00 | 0.00 | 0.20 |
| Brokenspire: square, midnight | 1.20 | 0.26 | 0.40 | 0.06 | 0.04 | 0.00 | 0.02 | 0.11 | 0.54 | 0.00 | 0.00 | 0.10 |
| Brokenspire: street, noon | 1.93 | 0.36 | 0.45 | 0.20 | 0.13 | 0.00 | 0.12 | 0.07 | 0.29 | 0.00 | 0.00 | 0.28 |
| Brokenspire: street, midnight | 1.44 | 0.31 | 0.22 | 0.01 | 0.10 | 0.00 | 0.02 | 0.06 | 0.18 | 0.00 | 0.00 | 0.38 |
| Brokenspire: inside a home, noon | 1.04 | 0.26 | 0.17 | 0.11 | 0.07 | 0.00 | 0.03 | 0.04 | 0.18 | 0.00 | 0.00 | 0.18 |
| Ashenreach: square, noon | 2.74 | 0.41 | 1.10 | 0.48 | 0.09 | 0.00 | 0.14 | 0.16 | 0.53 | 0.00 | 0.00 | 0.20 |
| Ashenreach: square, midnight | 0.91 | 0.20 | 0.28 | 0.03 | 0.02 | 0.00 | 0.03 | 0.07 | 0.23 | 0.00 | 0.00 | 0.03 |
| Ashenreach: street, noon | 1.01 | 0.25 | 0.11 | 0.07 | 0.06 | 0.00 | 0.00 | 0.03 | 0.19 | 0.00 | 0.00 | 0.11 |
| Ashenreach: street, midnight | 0.70 | 0.24 | 0.04 | 0.01 | 0.03 | 0.00 | 0.00 | 0.03 | 0.11 | 0.00 | 0.00 | 0.02 |
| Ashenreach: inside a home, noon | 1.00 | 0.20 | 0.36 | 0.09 | 0.03 | 0.00 | 0.05 | 0.07 | 0.32 | 0.00 | 0.00 | 0.05 |
| Graymourne: square, noon | 1.39 | 0.20 | 0.57 | 0.18 | 0.04 | 0.00 | 0.07 | 0.09 | 0.28 | 0.00 | 0.00 | 0.18 |
| Graymourne: square, midnight | 0.88 | 0.17 | 0.28 | 0.03 | 0.02 | 0.00 | 0.01 | 0.08 | 0.25 | 0.00 | 0.00 | 0.05 |
| Graymourne: street, noon | 1.03 | 0.23 | 0.10 | 0.04 | 0.07 | 0.00 | 0.01 | 0.04 | 0.14 | 0.00 | 0.00 | 0.12 |
| Graymourne: street, midnight | 0.77 | 0.23 | 0.06 | 0.02 | 0.04 | 0.00 | 0.00 | 0.04 | 0.07 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.34 | 0.22 | 0.41 | 0.05 | 0.03 | 0.00 | 0.07 | 0.08 | 0.27 | 0.00 | 0.00 | 0.09 |
| Vel Morrath: square, noon | 1.28 | 0.19 | 0.55 | 0.17 | 0.04 | 0.00 | 0.05 | 0.08 | 0.36 | 0.00 | 0.00 | 0.13 |
| Vel Morrath: square, midnight | 0.74 | 0.16 | 0.26 | 0.02 | 0.01 | 0.00 | 0.02 | 0.07 | 0.30 | 0.00 | 0.00 | 0.03 |
| Vel Morrath: street, noon | 1.20 | 0.23 | 0.28 | 0.18 | 0.06 | 0.00 | 0.05 | 0.05 | 0.18 | 0.00 | 0.00 | 0.12 |
| Vel Morrath: street, midnight | 0.84 | 0.21 | 0.09 | 0.02 | 0.04 | 0.00 | 0.01 | 0.04 | 0.08 | 0.00 | 0.00 | 0.11 |
| Vel Morrath: inside a home, noon | 1.06 | 0.21 | 0.28 | 0.15 | 0.03 | 0.00 | 0.06 | 0.06 | 0.34 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: square, noon | 1.48 | 0.22 | 0.65 | 0.30 | 0.04 | 0.00 | 0.06 | 0.08 | 0.42 | 0.00 | 0.00 | 0.11 |
| Kethrys Spire: square, midnight | 0.91 | 0.20 | 0.31 | 0.04 | 0.02 | 0.00 | 0.02 | 0.07 | 0.65 | 0.00 | 0.00 | 0.04 |
| Kethrys Spire: street, noon | 0.94 | 0.23 | 0.11 | 0.06 | 0.05 | 0.00 | 0.01 | 0.03 | 0.20 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: street, midnight | 0.68 | 0.22 | 0.05 | 0.02 | 0.03 | 0.00 | 0.00 | 0.03 | 0.09 | 0.00 | 0.00 | 0.02 |
| Kethrys Spire: inside a home, noon | 1.16 | 0.21 | 0.24 | 0.09 | 0.04 | 0.00 | 0.06 | 0.05 | 0.20 | 0.00 | 0.00 | 0.11 |
| Heaven: square, noon | 1.65 | 0.74 | 0.34 | 0.04 | 0.03 | 0.00 | 0.03 | 0.07 | 0.36 | 0.14 | 0.00 | 0.10 |
| Heaven: square, midnight | 1.18 | 0.57 | 0.16 | 0.01 | 0.01 | 0.00 | 0.01 | 0.07 | 0.18 | 0.53 | 0.00 | 0.01 |
| Heaven: street, noon | 1.27 | 0.47 | 0.08 | 0.04 | 0.05 | 0.00 | 0.01 | 0.04 | 0.24 | 0.14 | 0.00 | 0.09 |
| Heaven: street, midnight | 0.82 | 0.40 | 0.03 | 0.01 | 0.03 | 0.00 | 0.01 | 0.03 | 0.10 | 0.57 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.44 | 0.60 | 0.22 | 0.03 | 0.03 | 0.00 | 0.03 | 0.07 | 0.24 | 0.25 | 0.00 | 0.06 |
| grasslands | 0.30 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.38 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.33 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.53 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.40 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.26 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.71 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.16 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.14 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.45 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.34 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.34 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.34 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.32 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.34 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 2.54 | 0.38 | 1.20 | 0.74 | 0.07 | 0.00 | 0.10 | 0.12 | 0.61 | 0.00 | 0.00 | 0.15 |
| glacial: running | 2.66 | 0.38 | 1.05 | 0.62 | 0.08 | 0.00 | 0.09 | 0.12 | 0.58 | 0.00 | 0.00 | 0.26 |
| taigas | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.30 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.0 | - | - | - | - | - | - | - | - | - | - | - | 1591 | 6296 | 111 / 748 |
| Brokenspire: square, midnight | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 1802 | 5832 | 84 / 752 |
| Brokenspire: street, noon | 30.5 | - | - | - | - | - | - | - | - | - | - | - | 2200 | 10170 | 132 / 788 |
| Brokenspire: street, midnight | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 2081 | 5134 | 68 / 783 |
| Brokenspire: inside a home, noon | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 696 | 1352 | 103 / 783 |
| Ashenreach: square, noon | 33.4 | - | - | - | - | - | - | - | - | - | - | - | 1802 | 10232 | 192 / 783 |
| Ashenreach: square, midnight | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 1438 | 4352 | 89 / 790 |
| Ashenreach: street, noon | 28.3 | - | - | - | - | - | - | - | - | - | - | - | 871 | 3639 | 36 / 790 |
| Ashenreach: street, midnight | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 1294 | 3926 | 33 / 785 |
| Ashenreach: inside a home, noon | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 885 | 1296 | 71 / 804 |
| Graymourne: square, noon | 34.3 | - | - | - | - | - | - | - | - | - | - | - | 1401 | 7615 | 129 / 662 |
| Graymourne: square, midnight | 30.6 | - | - | - | - | - | - | - | - | - | - | - | 1694 | 7895 | 105 / 669 |
| Graymourne: street, noon | 27.8 | - | - | - | - | - | - | - | - | - | - | - | 822 | 5053 | 20 / 684 |
| Graymourne: street, midnight | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 1197 | 4717 | 18 / 686 |
| Graymourne: inside a home, noon | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 709 | 1598 | 42 / 689 |
| Vel Morrath: square, noon | 32.6 | - | - | - | - | - | - | - | - | - | - | - | 1298 | 6857 | 164 / 806 |
| Vel Morrath: square, midnight | 26.9 | - | - | - | - | - | - | - | - | - | - | - | 1492 | 4740 | 115 / 805 |
| Vel Morrath: street, noon | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 1622 | 4658 | 83 / 809 |
| Vel Morrath: street, midnight | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 1755 | 4022 | 64 / 810 |
| Vel Morrath: inside a home, noon | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 1181 | 1640 | 46 / 809 |
| Kethrys Spire: square, noon | 36.3 | - | - | - | - | - | - | - | - | - | - | - | 2675 | 12053 | 182 / 794 |
| Kethrys Spire: square, midnight | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 2518 | 6477 | 107 / 796 |
| Kethrys Spire: street, noon | 28.3 | - | - | - | - | - | - | - | - | - | - | - | 850 | 4229 | 32 / 812 |
| Kethrys Spire: street, midnight | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 1181 | 4232 | 32 / 807 |
| Kethrys Spire: inside a home, noon | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 855 | 1228 | 40 / 816 |
| Heaven: square, noon | 31.4 | - | - | - | - | - | - | - | - | - | - | - | 1896 | 5995 | 96 / 555 |
| Heaven: square, midnight | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 1675 | 2933 | 41 / 534 |
| Heaven: street, noon | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 1315 | 3027 | 31 / 556 |
| Heaven: street, midnight | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 1658 | 3225 | 31 / 537 |
| Heaven: inside a home, noon | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 1233 | 1524 | 30 / 557 |
| grasslands | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 695 | 680 | 2 / 274 |
| grasslands: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 718 | 601 | 1 / 299 |
| meadows | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 739 | 1269 | 26 / 248 |
| meadows: running | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 698 | 1192 | 19 / 248 |
| farms | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 793 | 1608 | 21 / 265 |
| farms: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 750 | 1457 | 21 / 265 |
| savannahs | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 700 | 1128 | 9 / 188 |
| savannahs: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 670 | 1039 | 8 / 188 |
| hills | 26.0 | - | - | - | - | - | - | - | - | - | - | - | 645 | 1365 | 12 / 197 |
| hills: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 599 | 791 | 5 / 197 |
| mountains | 20.6 | - | - | - | - | - | - | - | - | - | - | - | 390 | 435 | 1 / 97 |
| mountains: running | 22.1 | - | - | - | - | - | - | - | - | - | - | - | 393 | 547 | 1 / 97 |
| tundras | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 785 | 5155 | 30 / 201 |
| tundras: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 857 | 4944 | 33 / 214 |
| plains | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 919 | 1267 | 30 / 409 |
| plains: running | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 814 | 873 | 16 / 409 |
| pine forests | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 691 | 469 | 4 / 282 |
| pine forests: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 650 | 493 | 4 / 282 |
| temperate autumn forests | 28.6 | - | - | - | - | - | - | - | - | - | - | - | 571 | 631 | 4 / 244 |
| temperate autumn forests: running | 44.4 | - | - | - | - | - | - | - | - | - | - | - | 695 | 552 | 3 / 299 |
| marshes | 29.5 | - | - | - | - | - | - | - | - | - | - | - | 787 | 1018 | 1 / 154 |
| marshes: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 806 | 825 | 1 / 160 |
| wetlands | 34.7 | - | - | - | - | - | - | - | - | - | - | - | 702 | 739 | 3 / 226 |
| wetlands: running | 37.7 | - | - | - | - | - | - | - | - | - | - | - | 699 | 820 | 4 / 226 |
| mountains and peaks | 21.1 | - | - | - | - | - | - | - | - | - | - | - | 457 | 926 | 3 / 98 |
| mountains and peaks: running | 20.9 | - | - | - | - | - | - | - | - | - | - | - | 383 | 666 | 2 / 98 |
| volcanoes | 19.5 | - | - | - | - | - | - | - | - | - | - | - | 585 | 724 | 8 / 658 |
| volcanoes: running | 20.3 | - | - | - | - | - | - | - | - | - | - | - | 608 | 705 | 11 / 668 |
| coastal regions | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 758 | 2989 | 34 / 130 |
| coastal regions: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 721 | 3104 | 37 / 130 |
| arctic regions | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 575 | 890 | 1 / 174 |
| arctic regions: running | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 601 | 2588 | 5 / 174 |
| canyons | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 890 | 1598 | 29 / 428 |
| canyons: running | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 861 | 1373 | 27 / 428 |
| mesas | 29.9 | - | - | - | - | - | - | - | - | - | - | - | 721 | 1087 | 17 / 361 |
| mesas: running | 29.9 | - | - | - | - | - | - | - | - | - | - | - | 649 | 964 | 14 / 389 |
| canyon networks | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 568 | 437 | 1 / 277 |
| cold steppes | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 630 | 715 | 3 / 194 |
| cold steppes: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 683 | 1466 | 11 / 194 |
| highland moorland | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 688 | 1729 | 6 / 233 |
| highland moorland: running | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 678 | 1543 | 5 / 244 |
| boreal pine forest | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 661 | 530 | 2 / 299 |
| boreal pine forest: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 656 | 642 | 3 / 299 |
| temperate aspen | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 642 | 700 | 15 / 234 |
| temperate aspen: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 611 | 684 | 14 / 234 |
| volcanic tundra | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 837 | 4501 | 27 / 280 |
| volcanic tundra: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 704 | 3249 | 20 / 280 |
| burned plain | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 645 | 907 | 3 / 210 |
| burned plain: running | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 613 | 832 | 6 / 210 |
| geothermal caldera | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 768 | 6078 | 19 / 287 |
| geothermal caldera: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 843 | 7534 | 25 / 302 |
| glacial | 34.4 | - | - | - | - | - | - | - | - | - | - | - | 1581 | 8707 | 154 / 779 |
| glacial: running | 32.9 | - | - | - | - | - | - | - | - | - | - | - | 1111 | 3799 | 89 / 812 |
| taigas | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 611 | 1298 | 7 / 183 |
| taigas: running | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 625 | 1296 | 8 / 203 |
| rocky coastal | 19.5 | - | - | - | - | - | - | - | - | - | - | - | 447 | 1099 | 7 / 203 |
| rocky coastal: running | 19.8 | - | - | - | - | - | - | - | - | - | - | - | 436 | 1060 | 7 / 203 |
| mistward_castle: first hall | 20.2 | - | - | - | - | - | - | - | - | - | - | - | 374 | 112 | 2 / 31 |
| heaven_fortress: first hall | 19.9 | - | - | - | - | - | - | - | - | - | - | - | 238 | 99 | 2 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 1920x1080 (Shipping, crowd Medium)

Measured 2026-12-09 09:03 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_shipping_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.0 | 38.4 | 43.9 | 12.4 | 7.4 | 10.6 | 33.1 | 436 | 0.0, -0.1 | farms | -5 % |
| Brokenspire: square, midnight | 37.1 | 28.2 | 29.3 | 9.5 | 5.5 | 8.4 | 25.6 | 557 | 0.0, -0.1 | farms | +0 % |
| Brokenspire: street, noon | 31.2 | 35.2 | 35.9 | 11.7 | 5.8 | 7.4 | 30.8 | 469 | 0.0, -0.2 | farms | -4 % |
| Brokenspire: street, midnight | 39.5 | 26.5 | 27.1 | 9.3 | 5.2 | 6.7 | 24.2 | 593 | 0.0, -0.2 | farms | -0 % |
| Brokenspire: inside a home, noon | 39.2 | 29.9 | 31.3 | 9.8 | 5.9 | 7.7 | 24.4 | 588 | 0.0, -0.0 | farms | -3 % |
| Ashenreach: square, noon | 31.2 | 35.9 | 37.1 | 11.9 | 7.1 | 10.4 | 30.8 | 468 | 35.0, -0.1 | burned plain | -0 % |
| Ashenreach: square, midnight | 35.7 | 29.9 | 32.5 | 11.9 | 6.0 | 9.8 | 26.7 | 537 | 35.0, -0.1 | burned plain | -2 % |
| Ashenreach: street, noon | 34.3 | 31.6 | 32.3 | 10.4 | 5.9 | 7.7 | 28.0 | 515 | 35.0, -0.2 | burned plain | +1 % |
| Ashenreach: street, midnight | 40.9 | 25.5 | 26.1 | 9.0 | 5.2 | 7.0 | 23.3 | 614 | 35.0, -0.2 | burned plain | -1 % |
| Ashenreach: inside a home, noon | 39.4 | 28.8 | 30.2 | 12.0 | 6.3 | 9.0 | 24.2 | 592 | 35.0, -0.1 | burned plain | -4 % |
| Graymourne: square, noon | 27.1 | 40.2 | 42.5 | 11.3 | 6.3 | 10.8 | 35.8 | 407 | 99.0, -0.0 | coastal regions | -7 % |
| Graymourne: square, midnight | 32.2 | 32.7 | 33.6 | 10.7 | 5.5 | 9.8 | 30.0 | 483 | 99.0, -0.0 | coastal regions | -4 % |
| Graymourne: street, noon | 34.7 | 32.0 | 32.7 | 9.3 | 5.5 | 7.0 | 27.8 | 521 | 98.9, -0.0 | coastal regions | -1 % |
| Graymourne: street, midnight | 38.7 | 27.1 | 27.8 | 7.8 | 4.7 | 6.6 | 24.8 | 581 | 98.9, -0.0 | coastal regions | +0 % |
| Graymourne: inside a home, noon | 36.2 | 30.5 | 32.3 | 12.2 | 6.0 | 8.3 | 25.1 | 544 | 99.0, -0.0 | coastal regions | -5 % |
| Vel Morrath: square, noon | 29.4 | 37.8 | 39.0 | 12.7 | 6.8 | 11.3 | 32.9 | 441 | 27.5, 37.6 | mountains | -4 % |
| Vel Morrath: square, midnight | 35.3 | 29.6 | 30.8 | 10.0 | 5.5 | 9.7 | 27.1 | 531 | 27.5, 37.6 | mountains | +1 % |
| Vel Morrath: street, noon | 33.7 | 32.2 | 33.0 | 9.8 | 5.5 | 7.3 | 28.5 | 507 | 27.5, 37.7 | mountains | -16 % |
| Vel Morrath: street, midnight | 39.3 | 26.6 | 27.4 | 9.2 | 4.8 | 7.1 | 24.3 | 590 | 27.5, 37.7 | mountains | +1 % |
| Vel Morrath: inside a home, noon | 40.4 | 28.3 | 29.1 | 8.9 | 5.6 | 7.7 | 23.6 | 607 | 27.5, 37.6 | mountains | -1 % |
| Kethrys Spire: square, noon | 25.6 | 47.6 | 53.7 | 15.5 | 7.3 | 12.6 | 37.9 | 385 | 76.3, -35.0 | glacial | -14 % |
| Kethrys Spire: square, midnight | 34.8 | 31.0 | 34.2 | 12.9 | 6.8 | 10.4 | 27.4 | 523 | 76.3, -35.0 | glacial | -18 % |
| Kethrys Spire: street, noon | 34.3 | 31.9 | 33.6 | 10.7 | 6.0 | 8.1 | 28.0 | 515 | 76.3, -35.1 | glacial | -0 % |
| Kethrys Spire: street, midnight | 40.3 | 26.0 | 27.1 | 9.0 | 5.2 | 7.4 | 23.7 | 604 | 76.3, -35.1 | glacial | -1 % |
| Kethrys Spire: inside a home, noon | 39.9 | 28.4 | 29.6 | 11.1 | 6.2 | 8.3 | 23.9 | 599 | 76.3, -35.0 | glacial | +2 % |
| Heaven: square, noon | 30.7 | 37.5 | 40.2 | 10.5 | 6.1 | 9.9 | 31.4 | 461 | 57.1, -55.5 | volcanoes | +2 % |
| Heaven: square, midnight | 35.7 | 31.9 | 34.2 | 10.4 | 5.5 | 8.6 | 26.9 | 536 | 57.1, -55.5 | volcanoes | -4 % |
| Heaven: street, noon | 35.7 | 31.5 | 32.8 | 9.1 | 5.5 | 7.2 | 26.6 | 536 | 57.1, -55.6 | volcanoes | -1 % |
| Heaven: street, midnight | 36.3 | 29.5 | 32.7 | 7.9 | 4.9 | 7.6 | 26.1 | 545 | 57.1, -55.6 | volcanoes | -8 % |
| Heaven: inside a home, noon | 38.8 | 29.3 | 31.8 | 8.7 | 5.4 | 7.3 | 24.5 | 582 | 57.1, -55.5 | volcanoes | +1 % |
| grasslands | 36.4 | 28.8 | 29.8 | 4.5 | 4.3 | 5.5 | 26.4 | 546 | 4.5, -0.4 | grasslands | -5 % |
| grasslands: running | 37.2 | 28.6 | 29.5 | 4.8 | 4.4 | 5.3 | 25.8 | 1117 | 4.4, -0.3 (106 m run) | grasslands | -3 % |
| meadows | 37.5 | 28.2 | 29.1 | 4.2 | 4.0 | 4.8 | 25.6 | 562 | 6.4, 5.9 | meadows | -1 % |
| meadows: running | 41.0 | 26.7 | 27.7 | 4.0 | 4.0 | 4.6 | 23.4 | 1231 | 6.4, 6.0 (104 m run) | meadows | -1 % |
| farms | 38.2 | 27.6 | 28.4 | 5.5 | 4.3 | 5.8 | 25.1 | 574 | 1.5, -1.2 | farms | +2 % |
| farms: running | 37.6 | 28.0 | 28.7 | 5.4 | 4.4 | 5.7 | 25.6 | 1129 | 1.6, -1.1 (104 m run) | farms | -1 % |
| savannahs | 40.0 | 26.6 | 27.5 | 4.5 | 4.3 | 5.5 | 24.0 | 600 | -6.8, -17.3 | savannahs | -1 % |
| savannahs: running | 38.4 | 28.0 | 29.0 | 4.4 | 4.3 | 5.3 | 25.0 | 1152 | -6.6, -17.3 (105 m run) | savannahs | -1 % |
| hills | 38.2 | 27.7 | 28.2 | 4.0 | 4.0 | 4.8 | 25.3 | 573 | -9.7, 5.3 | hills | -1 % |
| hills: running | 40.6 | 26.8 | 27.8 | 3.9 | 4.0 | 4.7 | 23.7 | 1219 | -9.7, 5.3 (23 m run) | hills | +3 % |
| mountains | 45.1 | 23.4 | 24.3 | 2.2 | 4.0 | 4.5 | 21.1 | 677 | 10.5, 0.4 | mountains | -3 % |
| mountains: running | 44.1 | 24.4 | 25.4 | 2.1 | 4.2 | 4.3 | 21.7 | 1323 | 10.5, 0.5 (104 m run) | mountains | -3 % |
| tundras | 38.7 | 27.7 | 28.3 | 6.8 | 4.2 | 6.5 | 24.6 | 581 | 59.3, -10.2 | tundras | +5 % |
| tundras: running | 38.2 | 27.9 | 28.8 | 7.3 | 4.5 | 6.7 | 24.9 | 1147 | 59.4, -10.2 (106 m run) | tundras | +6 % |
| plains | 37.6 | 28.1 | 28.7 | 7.1 | 4.6 | 6.5 | 25.6 | 565 | 0.7, -8.0 | plains | -2 % |
| plains: running | 45.1 | 27.1 | 28.0 | 7.0 | 4.7 | 6.1 | 21.2 | 1352 | 0.7, -7.9 (57 m run) | plains | +1 % |
| pine forests | 38.1 | 27.7 | 28.4 | 4.6 | 4.1 | 5.4 | 25.3 | 572 | 31.2, -16.9 | pine forests | +0 % |
| temperate autumn forests | 33.8 | 36.3 | 37.5 | 4.4 | 4.4 | 5.6 | 28.4 | 507 | 13.3, -38.6 | temperate autumn forests | +10 % |
| temperate autumn forests: running | 34.2 | 36.8 | 38.4 | 5.2 | 4.5 | 5.8 | 28.1 | 1027 | 13.3, -38.6 (106 m run) | temperate autumn forests | +7 % |
| marshes | 39.8 | 26.4 | 27.0 | 3.6 | 4.0 | 5.2 | 24.0 | 597 | 24.6, 13.0 | marshes | +1 % |
| marshes: running | 39.9 | 26.5 | 27.3 | 3.7 | 4.2 | 5.2 | 23.9 | 1196 | 24.7, 13.0 (90 m run) | marshes | +1 % |
| wetlands | 35.3 | 30.0 | 30.5 | 4.2 | 4.1 | 5.2 | 27.4 | 530 | 20.7, 18.4 | wetlands | +1 % |
| wetlands: running | 38.3 | 29.1 | 30.4 | 4.1 | 4.2 | 5.0 | 25.1 | 1150 | 20.7, 18.5 (90 m run) | wetlands | +0 % |
| mountains and peaks | 45.2 | 23.6 | 24.0 | 1.8 | 3.7 | 4.3 | 21.1 | 679 | -15.1, -17.9 | mountains and peaks | -0 % |
| mountains and peaks: running | 45.6 | 23.3 | 24.2 | 2.0 | 3.9 | 4.6 | 20.8 | 1368 | -15.1, -17.8 (71 m run) | mountains and peaks | -0 % |
| volcanoes | 22.1 | 48.0 | 48.8 | 14.8 | 32.6 | 7.8 | 19.6 | 332 | 61.6, -55.5 | volcanoes | +7 % |
| volcanoes: running | 21.5 | 49.2 | 59.2 | 15.6 | 34.9 | 8.1 | 20.1 | 645 | 61.5, -55.4 (105 m run) | volcanoes | +8 % |
| coastal regions | 39.0 | 27.2 | 27.8 | 3.7 | 4.1 | 5.0 | 24.6 | 585 | -30.8, -1.3 | coastal regions | -1 % |
| coastal regions: running | 38.6 | 27.6 | 28.5 | 3.4 | 4.2 | 4.8 | 24.9 | 1160 | -30.7, -1.2 (106 m run) | coastal regions | -2 % |
| arctic regions | 39.8 | 26.6 | 27.5 | 3.1 | 3.9 | 5.1 | 24.2 | 598 | 84.0, 19.0 | arctic regions | +13 % |
| arctic regions: running | 39.6 | 26.6 | 27.2 | 3.0 | 3.9 | 5.0 | 24.3 | 1188 | 83.9, 19.1 (105 m run) | arctic regions | +13 % |
| canyons | 40.9 | 25.9 | 26.6 | 5.3 | 4.3 | 5.8 | 23.6 | 613 | -8.0, -8.7 | canyons | -1 % |
| canyons: running | 41.3 | 25.7 | 26.5 | 5.1 | 4.3 | 5.7 | 23.3 | 1241 | -8.1, -8.8 (106 m run) | canyons | -1 % |
| mesas | 40.8 | 26.1 | 26.9 | 5.0 | 4.5 | 5.4 | 23.5 | 613 | -16.4, 4.6 | mesas | -1 % |
| mesas: running | 41.2 | 26.0 | 26.7 | 5.6 | 4.5 | 5.7 | 23.3 | 1236 | -16.3, 4.6 (104 m run) | mesas | -1 % |
| canyon networks | 50.3 | 21.2 | 22.0 | 3.9 | 4.2 | 4.8 | 18.9 | 755 | -13.0, -2.9 | canyon networks | -0 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 38.9 | 27.0 | 27.7 | 3.6 | 3.8 | 5.0 | 24.6 | 584 | 39.8, 34.8 | cold steppes | -1 % |
| cold steppes: running | 37.4 | 28.2 | 29.3 | 3.6 | 3.9 | 5.0 | 25.7 | 1123 | 39.9, 34.7 (106 m run) | cold steppes | -2 % |
| highland moorland | 40.4 | 26.1 | 26.8 | 4.8 | 4.3 | 5.7 | 23.6 | 606 | 26.6, 19.2 | highland moorland | - |
| highland moorland: running | 39.4 | 26.9 | 28.2 | 5.1 | 4.5 | 6.0 | 24.2 | 1182 | 26.7, 19.3 (105 m run) | highland moorland | -1 % |
| boreal pine forest | 36.4 | 29.0 | 29.7 | 6.1 | 4.2 | 5.8 | 26.4 | 547 | 52.6, -23.5 | boreal pine forest | +0 % |
| boreal pine forest: running | 35.7 | 29.6 | 30.3 | 6.0 | 4.4 | 5.9 | 26.9 | 1072 | 52.5, -23.5 (105 m run) | boreal pine forest | +0 % |
| temperate aspen | 39.8 | 27.0 | 27.6 | 4.8 | 4.6 | 5.7 | 24.2 | 597 | 31.2, -10.3 | temperate aspen | -2 % |
| temperate aspen: running | 40.1 | 27.1 | 28.0 | 4.7 | 4.6 | 5.5 | 24.1 | 1203 | 31.3, -10.2 (105 m run) | temperate aspen | -2 % |
| volcanic tundra | 38.8 | 27.3 | 28.1 | 7.4 | 4.7 | 7.1 | 24.6 | 582 | 61.5, -0.8 | volcanic tundra | +2 % |
| volcanic tundra: running | 39.9 | 26.8 | 27.7 | 7.2 | 4.6 | 7.0 | 23.9 | 1199 | 61.6, -0.8 (106 m run) | volcanic tundra | +3 % |
| burned plain | 42.4 | 25.1 | 26.1 | 3.9 | 4.2 | 5.0 | 22.6 | 637 | 37.5, 0.0 | burned plain | -2 % |
| burned plain: running | 42.0 | 25.5 | 26.3 | 3.9 | 4.3 | 5.0 | 22.8 | 1261 | 37.5, 0.1 (105 m run) | burned plain | -2 % |
| geothermal caldera | 37.3 | 28.2 | 28.9 | 4.6 | 4.2 | 6.2 | 25.9 | 559 | 27.8, -43.8 | geothermal caldera | +2 % |
| geothermal caldera: running | 35.8 | 30.3 | 31.2 | 4.9 | 4.5 | 6.2 | 26.9 | 1074 | 27.9, -43.8 (106 m run) | geothermal caldera | +3 % |
| glacial | 25.0 | 44.0 | 50.4 | 14.5 | 7.0 | 12.4 | 38.9 | 375 | 76.3, -35.0 | glacial | -11 % |
| glacial: running | 28.0 | 41.5 | 44.9 | 12.8 | 7.0 | 10.7 | 34.5 | 841 | 76.3, -35.1 (74 m run) | glacial | -9 % |
| taigas | 37.1 | 28.5 | 29.4 | 3.7 | 4.0 | 5.3 | 26.1 | 556 | 67.6, 20.8 | taigas | +2 % |
| taigas: running | 36.0 | 29.9 | 31.5 | 4.2 | 4.1 | 5.3 | 26.8 | 1080 | 67.7, 20.9 (105 m run) | taigas | +2 % |
| rocky coastal | 49.2 | 21.7 | 22.1 | 2.4 | 4.0 | 4.5 | 19.2 | 738 | -22.9, -13.1 | rocky coastal | -1 % |
| rocky coastal: running | 48.3 | 22.1 | 22.8 | 2.3 | 4.0 | 4.5 | 19.5 | 1451 | -22.8, -13.1 (106 m run) | rocky coastal | -1 % |
| mistward_castle: first hall | 47.7 | 21.9 | 22.4 | 3.3 | 4.1 | 5.8 | 20.1 | 715 | 0.0, 0.0 | - | -0 % |
| heaven_fortress: first hall | 47.6 | 21.8 | 22.3 | 2.3 | 3.2 | 4.9 | 19.9 | 715 | 0.0, 0.0 | - | +0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 12.4 | 7.4 | 10.6 | 33.1 | 34 | 18 | 63 | 16 | 26 | 47 | 7.60 | 5 | 71 | 54-92 | 13 |
| Brokenspire: square, midnight | 9.5 | 5.5 | 8.4 | 25.6 | 33 | 17 | 62 | 16 | 27 | 48 | 5.65 | 6 | 56 | 43-77 | 11 |
| Brokenspire: street, noon | 11.7 | 5.8 | 7.4 | 30.8 | 34 | 17 | 56 | 16 | 31 | 53 | 6.32 | 5 | 62 | 49-82 | 10 |
| Brokenspire: street, midnight | 9.3 | 5.2 | 6.7 | 24.2 | 37 | 16 | 64 | 16 | 30 | 53 | 6.07 | 6 | 58 | 43-81 | 12 |
| Brokenspire: inside a home, noon | 9.8 | 5.9 | 7.6 | 24.4 | 36 | 21 | 66 | 16 | 31 | 55 | 6.24 | 6 | 60 | 47-80 | 11 |
| Ashenreach: square, noon | 11.9 | 7.1 | 10.5 | 30.8 | 35 | 20 | 64 | 17 | 27 | 51 | 5.81 | 6 | 58 | 42-78 | 11 |
| Ashenreach: square, midnight | 11.9 | 6.0 | 9.8 | 26.7 | 42 | 18 | 65 | 17 | 30 | 56 | 6.62 | 6 | 61 | 46-83 | 13 |
| Ashenreach: street, noon | 10.4 | 5.9 | 7.7 | 28.0 | 34 | 18 | 61 | 17 | 26 | 50 | 5.64 | 6 | 53 | 38-74 | 12 |
| Ashenreach: street, midnight | 9.0 | 5.2 | 7.0 | 23.3 | 36 | 18 | 60 | 17 | 21 | 41 | 4.86 | 7 | 48 | 36-72 | 11 |
| Ashenreach: inside a home, noon | 12.0 | 6.3 | 9.0 | 24.2 | 45 | 21 | 71 | 17 | 32 | 60 | 6.92 | 6 | 64 | 48-86 | 13 |
| Graymourne: square, noon | 11.3 | 6.3 | 10.8 | 35.8 | 29 | 16 | 54 | 17 | 24 | 44 | 5.18 | 6 | 49 | 37-70 | 11 |
| Graymourne: square, midnight | 10.7 | 5.5 | 9.8 | 30.0 | 32 | 13 | 58 | 17 | 27 | 50 | 5.75 | 6 | 56 | 42-76 | 11 |
| Graymourne: street, noon | 9.3 | 5.5 | 7.0 | 27.8 | 30 | 17 | 53 | 17 | 28 | 49 | 5.75 | 5 | 55 | 43-75 | 11 |
| Graymourne: street, midnight | 7.8 | 4.7 | 6.6 | 24.8 | 29 | 15 | 56 | 17 | 24 | 42 | 5.14 | 6 | 52 | 39-74 | 11 |
| Graymourne: inside a home, noon | 12.2 | 6.0 | 8.3 | 25.1 | 37 | 18 | 62 | 17 | 30 | 54 | 6.42 | 6 | 65 | 53-83 | 10 |
| Vel Morrath: square, noon | 12.7 | 6.8 | 11.3 | 32.8 | 37 | 19 | 65 | 17 | 24 | 47 | 5.41 | 7 | 60 | 46-81 | 11 |
| Vel Morrath: square, midnight | 10.0 | 5.5 | 9.7 | 27.1 | 34 | 16 | 63 | 18 | 23 | 46 | 5.35 | 6 | 52 | 39-75 | 12 |
| Vel Morrath: street, noon | 9.8 | 5.5 | 7.3 | 28.5 | 31 | 15 | 60 | 18 | 25 | 47 | 5.58 | 6 | 54 | 41-76 | 11 |
| Vel Morrath: street, midnight | 9.2 | 4.8 | 7.1 | 24.3 | 34 | 16 | 59 | 18 | 28 | 55 | 6.20 | 5 | 61 | 47-80 | 11 |
| Vel Morrath: inside a home, noon | 8.9 | 5.6 | 7.7 | 23.6 | 36 | 17 | 67 | 18 | 21 | 45 | 5.03 | 7 | 48 | 34-73 | 12 |
| Kethrys Spire: square, noon | 15.5 | 7.3 | 12.6 | 37.9 | 37 | 18 | 56 | 18 | 26 | 52 | 5.92 | 6 | 58 | 45-78 | 10 |
| Kethrys Spire: square, midnight | 12.9 | 6.8 | 10.4 | 27.4 | 44 | 21 | 67 | 18 | 33 | 62 | 7.33 | 6 | 70 | 57-89 | 11 |
| Kethrys Spire: street, noon | 10.7 | 6.0 | 8.1 | 28.0 | 35 | 18 | 58 | 18 | 27 | 54 | 6.15 | 6 | 58 | 45-80 | 12 |
| Kethrys Spire: street, midnight | 9.0 | 5.2 | 7.4 | 23.7 | 34 | 17 | 58 | 18 | 24 | 49 | 5.66 | 6 | 55 | 41-79 | 12 |
| Kethrys Spire: inside a home, noon | 11.1 | 6.2 | 8.3 | 23.9 | 40 | 23 | 69 | 18 | 29 | 59 | 6.66 | 6 | 66 | 53-87 | 11 |
| Heaven: square, noon | 10.5 | 6.1 | 9.9 | 31.4 | 30 | 17 | 56 | 18 | 20 | 39 | 4.67 | 6 | 46 | 33-68 | 11 |
| Heaven: square, midnight | 10.4 | 5.5 | 8.6 | 26.9 | 36 | 16 | 54 | 18 | 24 | 46 | 5.38 | 7 | 53 | 39-75 | 12 |
| Heaven: street, noon | 9.1 | 5.5 | 7.2 | 26.6 | 32 | 17 | 55 | 18 | 22 | 46 | 5.00 | 6 | 52 | 40-73 | 10 |
| Heaven: street, midnight | 7.9 | 4.9 | 7.6 | 26.1 | 27 | 15 | 56 | 19 | 19 | 40 | 4.63 | 6 | 47 | 34-68 | 11 |
| Heaven: inside a home, noon | 8.7 | 5.4 | 7.3 | 24.5 | 32 | 18 | 60 | 20 | 19 | 43 | 4.91 | 6 | 47 | 35-71 | 11 |
| grasslands | 4.5 | 4.3 | 5.5 | 26.4 | 15 | 13 | 46 | 20 | 8 | 23 | 2.44 | 6 | 34 | 20-54 | 11 |
| grasslands: running | 4.8 | 4.4 | 5.3 | 25.8 | 17 | 13 | 46 | 20 | 8 | 24 | 2.55 | 7 | 31 | 18-57 | 11 |
| meadows | 4.2 | 4.0 | 4.8 | 25.6 | 15 | 11 | 40 | 20 | 7 | 21 | 2.17 | 7 | 25 | 15-44 | 9 |
| meadows: running | 4.0 | 4.0 | 4.6 | 23.4 | 16 | 14 | 47 | 20 | 8 | 22 | 2.43 | 7 | 26 | 16-49 | 9 |
| farms | 5.4 | 4.3 | 5.8 | 25.1 | 19 | 13 | 49 | 20 | 8 | 24 | 2.57 | 8 | 35 | 20-55 | 12 |
| farms: running | 5.4 | 4.4 | 5.7 | 25.5 | 19 | 14 | 47 | 20 | 9 | 24 | 2.64 | 7 | 37 | 22-60 | 12 |
| savannahs | 4.5 | 4.3 | 5.5 | 24.0 | 18 | 14 | 46 | 20 | 7 | 22 | 2.23 | 8 | 32 | 16-58 | 13 |
| savannahs: running | 4.4 | 4.3 | 5.3 | 25.0 | 17 | 14 | 45 | 20 | 7 | 22 | 2.26 | 8 | 34 | 19-58 | 12 |
| hills | 4.0 | 4.0 | 4.8 | 25.3 | 14 | 14 | 46 | 20 | 7 | 20 | 2.24 | 6 | 25 | 14-48 | 10 |
| hills: running | 3.9 | 4.0 | 4.7 | 23.7 | 15 | 13 | 44 | 20 | 7 | 21 | 2.25 | 7 | 27 | 16-48 | 10 |
| mountains | 2.2 | 4.0 | 4.5 | 21.0 | 10 | 14 | 47 | 20 | 7 | 22 | 2.21 | 5 | 27 | 15-49 | 10 |
| mountains: running | 2.1 | 4.2 | 4.3 | 21.7 | 9 | 15 | 44 | 20 | 7 | 21 | 2.18 | 4 | 24 | 14-47 | 10 |
| tundras | 6.8 | 4.2 | 6.5 | 24.6 | 26 | 13 | 54 | 20 | 17 | 38 | 4.28 | 6 | 44 | 31-65 | 11 |
| tundras: running | 7.3 | 4.5 | 6.7 | 24.9 | 27 | 16 | 58 | 20 | 17 | 39 | 4.59 | 6 | 46 | 32-70 | 12 |
| plains | 7.1 | 4.6 | 6.5 | 25.6 | 26 | 15 | 54 | 20 | 9 | 25 | 2.73 | 10 | 30 | 18-52 | 10 |
| plains: running | 7.0 | 4.7 | 6.1 | 21.2 | 30 | 19 | 60 | 20 | 12 | 34 | 3.50 | 9 | 37 | 23-62 | 12 |
| pine forests | 4.6 | 4.1 | 5.4 | 25.3 | 17 | 14 | 48 | 20 | 7 | 20 | 2.24 | 8 | 24 | 14-45 | 10 |
| temperate autumn forests | 4.4 | 4.4 | 5.6 | 28.4 | 14 | 12 | 43 | 20 | 7 | 20 | 2.13 | 7 | 25 | 15-44 | 9 |
| temperate autumn forests: running | 5.2 | 4.5 | 5.8 | 28.1 | 18 | 14 | 46 | 20 | 8 | 23 | 2.43 | 8 | 26 | 15-47 | 9 |
| marshes | 3.6 | 4.0 | 5.2 | 24.0 | 15 | 13 | 46 | 20 | 9 | 23 | 2.53 | 6 | 29 | 18-49 | 9 |
| marshes: running | 3.7 | 4.2 | 5.2 | 23.9 | 14 | 14 | 48 | 20 | 8 | 23 | 2.48 | 6 | 27 | 17-50 | 10 |
| wetlands | 4.2 | 4.1 | 5.2 | 27.3 | 14 | 13 | 43 | 20 | 8 | 21 | 2.27 | 6 | 25 | 15-46 | 9 |
| wetlands: running | 4.1 | 4.2 | 5.0 | 25.1 | 16 | 15 | 43 | 20 | 8 | 23 | 2.41 | 7 | 26 | 16-50 | 10 |
| mountains and peaks | 1.8 | 3.7 | 4.3 | 21.1 | 8 | 16 | 45 | 20 | 7 | 21 | 2.10 | 4 | 25 | 15-48 | 10 |
| mountains and peaks: running | 2.0 | 3.9 | 4.6 | 20.8 | 9 | 15 | 50 | 20 | 7 | 22 | 2.23 | 4 | 27 | 16-48 | 10 |
| volcanoes | 14.9 | 32.6 | 7.8 | 19.6 | 30 | 15 | 32 | 20 | 42 | 88 | 9.16 | 3 | 83 | 66-96 | 10 |
| volcanoes: running | 15.6 | 34.9 | 8.1 | 20.1 | 31 | 15 | 32 | 20 | 41 | 86 | 8.95 | 3 | 83 | 67-96 | 10 |
| coastal regions | 3.7 | 4.1 | 5.0 | 24.6 | 14 | 14 | 46 | 20 | 7 | 21 | 2.14 | 6 | 28 | 18-50 | 10 |
| coastal regions: running | 3.4 | 4.2 | 4.8 | 24.9 | 13 | 15 | 42 | 20 | 7 | 21 | 2.13 | 6 | 24 | 14-46 | 10 |
| arctic regions | 3.1 | 3.9 | 5.1 | 24.2 | 12 | 13 | 42 | 20 | 6 | 18 | 1.99 | 6 | 25 | 15-45 | 9 |
| arctic regions: running | 3.0 | 3.9 | 5.1 | 24.3 | 12 | 13 | 41 | 20 | 6 | 18 | 1.85 | 6 | 21 | 12-45 | 10 |
| canyons | 5.3 | 4.3 | 5.8 | 23.6 | 20 | 14 | 52 | 20 | 8 | 24 | 2.44 | 8 | 26 | 15-48 | 10 |
| canyons: running | 5.1 | 4.4 | 5.7 | 23.3 | 21 | 14 | 52 | 20 | 8 | 24 | 2.57 | 8 | 27 | 16-50 | 11 |
| mesas | 5.0 | 4.5 | 5.4 | 23.5 | 21 | 16 | 53 | 20 | 7 | 24 | 2.41 | 9 | 27 | 13-50 | 11 |
| mesas: running | 5.6 | 4.5 | 5.7 | 23.3 | 22 | 17 | 51 | 20 | 8 | 24 | 2.52 | 9 | 28 | 16-53 | 12 |
| canyon networks | 3.9 | 4.2 | 4.8 | 18.9 | 20 | 17 | 54 | 20 | 9 | 27 | 2.66 | 7 | 28 | 14-55 | 12 |
| cold steppes | 3.6 | 3.8 | 5.0 | 24.6 | 14 | 13 | 46 | 20 | 8 | 21 | 2.33 | 6 | 28 | 18-45 | 8 |
| cold steppes: running | 3.6 | 3.9 | 5.0 | 25.7 | 14 | 12 | 40 | 20 | 7 | 21 | 2.16 | 7 | 24 | 15-45 | 9 |
| highland moorland | 4.8 | 4.3 | 5.7 | 23.6 | 20 | 14 | 53 | 20 | 9 | 26 | 2.72 | 7 | 32 | 18-56 | 12 |
| highland moorland: running | 5.1 | 4.5 | 6.0 | 24.2 | 20 | 15 | 54 | 20 | 10 | 27 | 2.90 | 7 | 38 | 22-64 | 13 |
| boreal pine forest | 6.1 | 4.2 | 5.8 | 26.4 | 22 | 14 | 52 | 20 | 13 | 33 | 3.49 | 6 | 35 | 25-56 | 10 |
| boreal pine forest: running | 6.0 | 4.4 | 5.9 | 26.9 | 21 | 14 | 51 | 20 | 13 | 32 | 3.50 | 6 | 43 | 29-64 | 12 |
| temperate aspen | 4.8 | 4.6 | 5.7 | 24.2 | 20 | 14 | 54 | 20 | 8 | 24 | 2.61 | 8 | 35 | 20-56 | 13 |
| temperate aspen: running | 4.7 | 4.6 | 5.5 | 24.1 | 18 | 16 | 54 | 20 | 8 | 25 | 2.57 | 7 | 36 | 19-60 | 13 |
| volcanic tundra | 7.4 | 4.7 | 7.1 | 24.6 | 28 | 17 | 56 | 20 | 16 | 40 | 4.23 | 7 | 44 | 30-69 | 12 |
| volcanic tundra: running | 7.2 | 4.6 | 7.0 | 23.9 | 28 | 16 | 58 | 20 | 15 | 37 | 4.09 | 7 | 41 | 28-66 | 12 |
| burned plain | 3.9 | 4.2 | 5.0 | 22.6 | 17 | 14 | 50 | 20 | 7 | 21 | 2.26 | 8 | 25 | 12-45 | 11 |
| burned plain: running | 3.9 | 4.3 | 5.0 | 22.8 | 16 | 15 | 47 | 20 | 7 | 23 | 2.32 | 7 | 25 | 14-49 | 11 |
| geothermal caldera | 4.6 | 4.2 | 6.2 | 25.9 | 17 | 13 | 45 | 20 | 8 | 21 | 2.30 | 8 | 24 | 14-48 | 9 |
| geothermal caldera: running | 4.9 | 4.5 | 6.2 | 26.9 | 18 | 14 | 49 | 20 | 8 | 24 | 2.52 | 7 | 28 | 17-51 | 11 |
| glacial | 14.5 | 7.0 | 12.4 | 38.8 | 35 | 15 | 58 | 20 | 22 | 49 | 5.64 | 6 | 54 | 39-73 | 11 |
| glacial: running | 12.8 | 7.0 | 10.7 | 34.5 | 33 | 19 | 59 | 20 | 22 | 49 | 5.59 | 6 | 55 | 43-75 | 11 |
| taigas | 3.7 | 4.0 | 5.3 | 26.0 | 13 | 15 | 45 | 20 | 8 | 22 | 2.28 | 6 | 24 | 14-45 | 9 |
| taigas: running | 4.2 | 4.1 | 5.3 | 26.8 | 14 | 13 | 42 | 20 | 7 | 21 | 2.17 | 7 | 25 | 15-46 | 9 |
| rocky coastal | 2.4 | 4.0 | 4.5 | 19.2 | 11 | 17 | 55 | 20 | 8 | 24 | 2.43 | 4 | 29 | 16-53 | 11 |
| rocky coastal: running | 2.3 | 4.0 | 4.5 | 19.5 | 11 | 18 | 51 | 20 | 7 | 23 | 2.30 | 5 | 25 | 15-48 | 11 |
| mistward_castle: first hall | 3.3 | 4.1 | 5.8 | 20.1 | 15 | 17 | 51 | 16 | 11 | 25 | 2.54 | 6 | 27 | 15-52 | 11 |
| heaven_fortress: first hall | 2.3 | 3.2 | 4.9 | 19.9 | 13 | 11 | 51 | 17 | 9 | 20 | 2.27 | 6 | 26 | 14-49 | 10 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.55 | 0.23 | 0.69 | 0.25 | 0.05 | 0.00 | 0.08 | 0.08 | 0.18 | 0.00 | 0.00 | 0.22 |
| Brokenspire: square, midnight | 0.87 | 0.19 | 0.30 | 0.02 | 0.02 | 0.00 | 0.01 | 0.07 | 0.15 | 0.00 | 0.00 | 0.09 |
| Brokenspire: street, noon | 1.09 | 0.23 | 0.21 | 0.08 | 0.06 | 0.00 | 0.06 | 0.06 | 0.23 | 0.00 | 0.00 | 0.16 |
| Brokenspire: street, midnight | 0.75 | 0.20 | 0.07 | 0.01 | 0.03 | 0.00 | 0.00 | 0.04 | 0.12 | 0.00 | 0.00 | 0.16 |
| Brokenspire: inside a home, noon | 0.84 | 0.21 | 0.15 | 0.09 | 0.05 | 0.00 | 0.01 | 0.04 | 0.14 | 0.00 | 0.00 | 0.12 |
| Ashenreach: square, noon | 1.41 | 0.19 | 0.62 | 0.21 | 0.04 | 0.00 | 0.07 | 0.08 | 0.24 | 0.00 | 0.00 | 0.15 |
| Ashenreach: square, midnight | 0.94 | 0.20 | 0.30 | 0.03 | 0.02 | 0.00 | 0.02 | 0.07 | 0.14 | 0.00 | 0.00 | 0.05 |
| Ashenreach: street, noon | 0.98 | 0.23 | 0.16 | 0.12 | 0.05 | 0.00 | 0.00 | 0.04 | 0.17 | 0.00 | 0.00 | 0.14 |
| Ashenreach: street, midnight | 0.64 | 0.21 | 0.03 | 0.01 | 0.03 | 0.00 | 0.00 | 0.03 | 0.09 | 0.00 | 0.00 | 0.03 |
| Ashenreach: inside a home, noon | 1.24 | 0.20 | 0.54 | 0.23 | 0.03 | 0.00 | 0.05 | 0.07 | 0.31 | 0.00 | 0.00 | 0.11 |
| Graymourne: square, noon | 1.58 | 0.22 | 0.63 | 0.17 | 0.06 | 0.00 | 0.08 | 0.11 | 0.33 | 0.00 | 0.00 | 0.23 |
| Graymourne: square, midnight | 1.02 | 0.19 | 0.36 | 0.03 | 0.03 | 0.00 | 0.02 | 0.09 | 0.27 | 0.00 | 0.00 | 0.07 |
| Graymourne: street, noon | 1.16 | 0.25 | 0.13 | 0.07 | 0.07 | 0.00 | 0.02 | 0.04 | 0.15 | 0.00 | 0.00 | 0.17 |
| Graymourne: street, midnight | 0.81 | 0.24 | 0.05 | 0.02 | 0.04 | 0.00 | 0.00 | 0.04 | 0.06 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.42 | 0.23 | 0.46 | 0.04 | 0.03 | 0.00 | 0.06 | 0.09 | 0.22 | 0.00 | 0.00 | 0.09 |
| Vel Morrath: square, noon | 1.41 | 0.22 | 0.58 | 0.15 | 0.04 | 0.00 | 0.05 | 0.08 | 0.41 | 0.00 | 0.00 | 0.15 |
| Vel Morrath: square, midnight | 0.88 | 0.19 | 0.29 | 0.02 | 0.02 | 0.00 | 0.01 | 0.08 | 0.28 | 0.00 | 0.00 | 0.04 |
| Vel Morrath: street, noon | 1.12 | 0.21 | 0.23 | 0.19 | 0.05 | 0.00 | 0.02 | 0.04 | 0.15 | 0.00 | 0.00 | 0.10 |
| Vel Morrath: street, midnight | 0.86 | 0.21 | 0.11 | 0.02 | 0.03 | 0.00 | 0.01 | 0.05 | 0.09 | 0.00 | 0.00 | 0.06 |
| Vel Morrath: inside a home, noon | 1.13 | 0.21 | 0.30 | 0.16 | 0.02 | 0.00 | 0.04 | 0.06 | 0.29 | 0.00 | 0.00 | 0.10 |
| Kethrys Spire: square, noon | 1.60 | 0.20 | 0.73 | 0.33 | 0.05 | 0.00 | 0.07 | 0.09 | 0.42 | 0.00 | 0.00 | 0.16 |
| Kethrys Spire: square, midnight | 0.99 | 0.23 | 0.31 | 0.03 | 0.02 | 0.00 | 0.03 | 0.07 | 0.75 | 0.00 | 0.00 | 0.08 |
| Kethrys Spire: street, noon | 1.08 | 0.25 | 0.16 | 0.11 | 0.05 | 0.00 | 0.01 | 0.03 | 0.18 | 0.00 | 0.00 | 0.12 |
| Kethrys Spire: street, midnight | 0.72 | 0.23 | 0.06 | 0.02 | 0.03 | 0.00 | 0.00 | 0.03 | 0.12 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.13 | 0.20 | 0.27 | 0.10 | 0.04 | 0.00 | 0.04 | 0.05 | 0.21 | 0.00 | 0.00 | 0.07 |
| Heaven: square, noon | 1.76 | 0.71 | 0.37 | 0.04 | 0.03 | 0.00 | 0.04 | 0.08 | 0.53 | 0.17 | 0.00 | 0.12 |
| Heaven: square, midnight | 1.31 | 0.62 | 0.19 | 0.01 | 0.01 | 0.00 | 0.01 | 0.07 | 0.25 | 0.62 | 0.00 | 0.03 |
| Heaven: street, noon | 1.24 | 0.49 | 0.08 | 0.04 | 0.05 | 0.00 | 0.01 | 0.04 | 0.26 | 0.17 | 0.00 | 0.10 |
| Heaven: street, midnight | 1.00 | 0.46 | 0.04 | 0.01 | 0.03 | 0.00 | 0.01 | 0.04 | 0.14 | 0.54 | 0.00 | 0.07 |
| Heaven: inside a home, noon | 1.44 | 0.60 | 0.24 | 0.04 | 0.03 | 0.00 | 0.04 | 0.07 | 0.32 | 0.19 | 0.00 | 0.06 |
| grasslands | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.37 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.33 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.50 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.36 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.52 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.27 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.16 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.13 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.45 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.29 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.33 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.33 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.57 | 0.26 | 0.66 | 0.29 | 0.04 | 0.00 | 0.06 | 0.09 | 0.45 | 0.00 | 0.00 | 0.09 |
| glacial: running | 1.51 | 0.28 | 0.53 | 0.20 | 0.04 | 0.00 | 0.07 | 0.07 | 0.39 | 0.00 | 0.00 | 0.15 |
| taigas | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.29 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 33.1 | - | - | - | - | - | - | - | - | - | - | - | 1456 | 8148 | 127 / 744 |
| Brokenspire: square, midnight | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 1801 | 5722 | 82 / 742 |
| Brokenspire: street, noon | 30.8 | - | - | - | - | - | - | - | - | - | - | - | 2174 | 10363 | 141 / 775 |
| Brokenspire: street, midnight | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 1985 | 4277 | 57 / 770 |
| Brokenspire: inside a home, noon | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 704 | 1355 | 110 / 776 |
| Ashenreach: square, noon | 30.8 | - | - | - | - | - | - | - | - | - | - | - | 1149 | 5297 | 105 / 745 |
| Ashenreach: square, midnight | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 1761 | 5670 | 112 / 753 |
| Ashenreach: street, noon | 28.0 | - | - | - | - | - | - | - | - | - | - | - | 897 | 3724 | 38 / 766 |
| Ashenreach: street, midnight | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 1305 | 3989 | 31 / 767 |
| Ashenreach: inside a home, noon | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 892 | 1327 | 71 / 778 |
| Graymourne: square, noon | 35.8 | - | - | - | - | - | - | - | - | - | - | - | 1431 | 7763 | 128 / 661 |
| Graymourne: square, midnight | 30.0 | - | - | - | - | - | - | - | - | - | - | - | 1658 | 8473 | 108 / 667 |
| Graymourne: street, noon | 27.8 | - | - | - | - | - | - | - | - | - | - | - | 825 | 5101 | 22 / 690 |
| Graymourne: street, midnight | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 1198 | 4754 | 19 / 689 |
| Graymourne: inside a home, noon | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 689 | 1429 | 40 / 694 |
| Vel Morrath: square, noon | 32.8 | - | - | - | - | - | - | - | - | - | - | - | 1498 | 7770 | 164 / 788 |
| Vel Morrath: square, midnight | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 1657 | 4997 | 112 / 789 |
| Vel Morrath: street, noon | 28.5 | - | - | - | - | - | - | - | - | - | - | - | 865 | 3854 | 27 / 802 |
| Vel Morrath: street, midnight | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 1608 | 4302 | 71 / 803 |
| Vel Morrath: inside a home, noon | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 1109 | 1359 | 43 / 800 |
| Kethrys Spire: square, noon | 37.9 | - | - | - | - | - | - | - | - | - | - | - | 1650 | 8902 | 143 / 806 |
| Kethrys Spire: square, midnight | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 2609 | 6755 | 119 / 809 |
| Kethrys Spire: street, noon | 28.0 | - | - | - | - | - | - | - | - | - | - | - | 840 | 4106 | 32 / 812 |
| Kethrys Spire: street, midnight | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 1295 | 4500 | 32 / 810 |
| Kethrys Spire: inside a home, noon | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 822 | 1233 | 37 / 817 |
| Heaven: square, noon | 31.4 | - | - | - | - | - | - | - | - | - | - | - | 2097 | 5290 | 83 / 551 |
| Heaven: square, midnight | 26.9 | - | - | - | - | - | - | - | - | - | - | - | 2043 | 4670 | 58 / 530 |
| Heaven: street, noon | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 1329 | 3237 | 30 / 559 |
| Heaven: street, midnight | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 2068 | 3331 | 52 / 542 |
| Heaven: inside a home, noon | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 1237 | 1498 | 37 / 562 |
| grasslands | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 697 | 692 | 3 / 274 |
| grasslands: running | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 723 | 622 | 3 / 299 |
| meadows | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 741 | 1299 | 27 / 248 |
| meadows: running | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 700 | 1199 | 19 / 248 |
| farms | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 807 | 1615 | 21 / 265 |
| farms: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 756 | 1459 | 21 / 265 |
| savannahs | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 703 | 1128 | 9 / 188 |
| savannahs: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 673 | 1035 | 7 / 188 |
| hills | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 635 | 1342 | 11 / 197 |
| hills: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 538 | 671 | 4 / 197 |
| mountains | 21.0 | - | - | - | - | - | - | - | - | - | - | - | 393 | 435 | 1 / 97 |
| mountains: running | 21.7 | - | - | - | - | - | - | - | - | - | - | - | 397 | 555 | 2 / 97 |
| tundras | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 788 | 5180 | 31 / 201 |
| tundras: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 861 | 4988 | 33 / 215 |
| plains | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 878 | 1292 | 32 / 409 |
| plains: running | 21.2 | - | - | - | - | - | - | - | - | - | - | - | 771 | 480 | 11 / 409 |
| pine forests | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 691 | 479 | 4 / 282 |
| temperate autumn forests | 28.4 | - | - | - | - | - | - | - | - | - | - | - | 567 | 625 | 4 / 244 |
| temperate autumn forests: running | 28.1 | - | - | - | - | - | - | - | - | - | - | - | 695 | 551 | 3 / 299 |
| marshes | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 788 | 1018 | 1 / 154 |
| marshes: running | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 806 | 824 | 1 / 160 |
| wetlands | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 725 | 892 | 3 / 226 |
| wetlands: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 699 | 832 | 5 / 226 |
| mountains and peaks | 21.1 | - | - | - | - | - | - | - | - | - | - | - | 449 | 1051 | 3 / 98 |
| mountains and peaks: running | 20.8 | - | - | - | - | - | - | - | - | - | - | - | 384 | 668 | 2 / 98 |
| volcanoes | 19.6 | - | - | - | - | - | - | - | - | - | - | - | 586 | 725 | 8 / 658 |
| volcanoes: running | 20.1 | - | - | - | - | - | - | - | - | - | - | - | 608 | 705 | 11 / 668 |
| coastal regions | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 740 | 2984 | 35 / 130 |
| coastal regions: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 718 | 3109 | 37 / 130 |
| arctic regions | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 575 | 890 | 1 / 174 |
| arctic regions: running | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 601 | 2587 | 5 / 174 |
| canyons | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 894 | 1599 | 30 / 428 |
| canyons: running | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 862 | 1354 | 27 / 428 |
| mesas | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 715 | 1067 | 16 / 361 |
| mesas: running | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 650 | 957 | 15 / 389 |
| canyon networks | 18.9 | - | - | - | - | - | - | - | - | - | - | - | 573 | 436 | 1 / 277 |
| cold steppes | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 628 | 702 | 2 / 194 |
| cold steppes: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 678 | 1436 | 10 / 194 |
| highland moorland | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 687 | 1729 | 6 / 233 |
| highland moorland: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 677 | 1541 | 5 / 244 |
| boreal pine forest | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 667 | 553 | 3 / 299 |
| boreal pine forest: running | 26.9 | - | - | - | - | - | - | - | - | - | - | - | 662 | 681 | 5 / 299 |
| temperate aspen | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 644 | 700 | 15 / 234 |
| temperate aspen: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 608 | 680 | 13 / 234 |
| volcanic tundra | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 841 | 4496 | 27 / 280 |
| volcanic tundra: running | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 706 | 3256 | 19 / 280 |
| burned plain | 22.6 | - | - | - | - | - | - | - | - | - | - | - | 649 | 907 | 3 / 210 |
| burned plain: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 616 | 832 | 6 / 210 |
| geothermal caldera | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 771 | 6066 | 19 / 287 |
| geothermal caldera: running | 26.9 | - | - | - | - | - | - | - | - | - | - | - | 845 | 7531 | 24 / 302 |
| glacial | 38.8 | - | - | - | - | - | - | - | - | - | - | - | 1501 | 7483 | 128 / 746 |
| glacial: running | 34.5 | - | - | - | - | - | - | - | - | - | - | - | 907 | 2682 | 63 / 787 |
| taigas | 26.0 | - | - | - | - | - | - | - | - | - | - | - | 605 | 1271 | 6 / 184 |
| taigas: running | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 620 | 1268 | 6 / 204 |
| rocky coastal | 19.2 | - | - | - | - | - | - | - | - | - | - | - | 449 | 1099 | 7 / 204 |
| rocky coastal: running | 19.5 | - | - | - | - | - | - | - | - | - | - | - | 438 | 1061 | 7 / 204 |
| mistward_castle: first hall | 20.1 | - | - | - | - | - | - | - | - | - | - | - | 374 | 112 | 2 / 31 |
| heaven_fortress: first hall | 19.9 | - | - | - | - | - | - | - | - | - | - | - | 236 | 99 | 2 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 3840x2160 (Development, crowd Medium)

Measured 2026-12-09 10:01 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_dev_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.1 | 41.7 | 72.8 | 25.1 | 36.9 | 17.1 | 34.3 | 407 | 0.0, -0.1 | farms | -1 % |
| Brokenspire: square, midnight | 34.9 | 30.8 | 34.7 | 17.4 | 28.6 | 12.6 | 27.0 | 524 | 0.0, -0.1 | farms | +3 % |
| Brokenspire: street, noon | 29.2 | 37.9 | 39.0 | 21.4 | 34.2 | 11.0 | 32.8 | 439 | 0.0, -0.2 | farms | -3 % |
| Brokenspire: street, midnight | 35.1 | 30.2 | 31.2 | 20.5 | 28.5 | 10.5 | 27.2 | 527 | 0.0, -0.2 | farms | +0 % |
| Brokenspire: inside a home, noon | 35.5 | 32.6 | 33.8 | 19.2 | 28.1 | 11.2 | 26.7 | 533 | 0.0, -0.0 | farms | +2 % |
| Ashenreach: square, noon | 27.0 | 43.3 | 59.0 | 26.7 | 36.8 | 19.5 | 35.2 | 405 | 35.0, -0.1 | burned plain | -0 % |
| Ashenreach: square, midnight | 32.7 | 33.3 | 37.2 | 19.0 | 30.6 | 14.5 | 29.1 | 491 | 35.0, -0.1 | burned plain | +2 % |
| Ashenreach: street, noon | 32.9 | 33.5 | 34.7 | 18.8 | 30.4 | 12.1 | 29.0 | 494 | 35.0, -0.2 | burned plain | +1 % |
| Ashenreach: street, midnight | 37.5 | 28.6 | 29.8 | 15.6 | 26.7 | 10.8 | 25.4 | 562 | 35.0, -0.2 | burned plain | +1 % |
| Ashenreach: inside a home, noon | 36.7 | 30.5 | 31.7 | 22.5 | 25.5 | 14.0 | 25.2 | 551 | 35.0, -0.1 | burned plain | +6 % |
| Graymourne: square, noon | 27.7 | 40.3 | 47.7 | 21.8 | 36.0 | 15.7 | 34.4 | 415 | 99.0, 0.0 | coastal regions | +2 % |
| Graymourne: square, midnight | 29.7 | 35.6 | 37.3 | 21.9 | 33.6 | 15.1 | 32.3 | 446 | 99.0, -0.0 | coastal regions | -9 % |
| Graymourne: street, noon | 31.8 | 35.0 | 36.8 | 21.2 | 31.3 | 11.4 | 30.0 | 478 | 98.9, -0.0 | coastal regions | -4 % |
| Graymourne: street, midnight | 36.5 | 29.5 | 30.5 | 15.0 | 27.4 | 9.9 | 26.0 | 548 | 98.9, -0.0 | coastal regions | -6 % |
| Graymourne: inside a home, noon | 34.2 | 33.3 | 35.6 | 19.8 | 29.2 | 12.3 | 27.9 | 513 | 99.0, -0.0 | coastal regions | -3 % |
| Vel Morrath: square, noon | 27.4 | 40.5 | 41.8 | 20.4 | 36.4 | 16.0 | 35.1 | 412 | 27.5, 37.6 | mountains | -2 % |
| Vel Morrath: square, midnight | 31.8 | 33.8 | 35.6 | 16.5 | 31.4 | 13.9 | 30.1 | 478 | 27.5, 37.6 | mountains | -1 % |
| Vel Morrath: street, noon | 31.4 | 35.6 | 37.3 | 21.5 | 31.9 | 11.8 | 30.5 | 471 | 27.5, 37.7 | mountains | +6 % |
| Vel Morrath: street, midnight | 37.2 | 29.1 | 31.1 | 18.2 | 26.9 | 10.9 | 25.6 | 558 | 27.5, 37.7 | mountains | +4 % |
| Vel Morrath: inside a home, noon | 37.3 | 31.1 | 34.0 | 16.3 | 26.6 | 12.3 | 25.4 | 560 | 27.5, 37.6 | mountains | +0 % |
| Kethrys Spire: square, noon | 21.7 | 60.8 | 62.5 | 31.7 | 45.9 | 20.2 | 44.3 | 326 | 76.3, -35.0 | glacial | -16 % |
| Kethrys Spire: square, midnight | 31.5 | 35.5 | 40.0 | 25.7 | 31.6 | 15.4 | 28.9 | 473 | 76.3, -35.0 | glacial | -2 % |
| Kethrys Spire: street, noon | 32.2 | 34.4 | 38.1 | 22.9 | 30.9 | 11.6 | 29.6 | 483 | 76.3, -35.1 | glacial | +4 % |
| Kethrys Spire: street, midnight | 36.3 | 29.3 | 30.0 | 18.1 | 27.6 | 11.2 | 26.2 | 544 | 76.3, -35.1 | glacial | -4 % |
| Kethrys Spire: inside a home, noon | 37.2 | 29.4 | 32.3 | 19.7 | 26.6 | 11.7 | 25.2 | 559 | 76.3, -35.0 | glacial | +4 % |
| Heaven: square, noon | 27.8 | 41.7 | 44.9 | 15.4 | 35.9 | 14.4 | 34.1 | 418 | 57.1, -55.5 | volcanoes | +9 % |
| Heaven: square, midnight | 35.2 | 31.7 | 34.9 | 12.6 | 28.4 | 10.7 | 26.7 | 529 | 57.1, -55.5 | volcanoes | +5 % |
| Heaven: street, noon | 33.5 | 33.9 | 35.3 | 17.6 | 29.9 | 10.9 | 28.2 | 503 | 57.1, -55.6 | volcanoes | +4 % |
| Heaven: street, midnight | 34.6 | 31.3 | 33.1 | 17.1 | 28.9 | 10.4 | 27.3 | 520 | 57.1, -55.6 | volcanoes | +5 % |
| Heaven: inside a home, noon | 36.0 | 31.3 | 33.6 | 15.8 | 27.7 | 11.6 | 26.1 | 541 | 57.1, -55.5 | volcanoes | +10 % |
| grasslands | 35.7 | 29.9 | 30.8 | 6.8 | 28.0 | 6.9 | 26.8 | 535 | 4.5, -0.4 | grasslands | +1 % |
| grasslands: running | 35.3 | 30.4 | 31.6 | 7.2 | 28.3 | 7.0 | 27.1 | 1059 | 4.4, -0.3 (106 m run) | grasslands | +1 % |
| meadows | 35.3 | 30.2 | 30.8 | 6.4 | 28.3 | 7.0 | 26.9 | 531 | 6.4, 5.9 | meadows | -1 % |
| meadows: running | 38.7 | 28.4 | 29.6 | 6.1 | 25.8 | 6.6 | 24.5 | 1162 | 6.4, 6.0 (104 m run) | meadows | +0 % |
| farms | 35.0 | 30.6 | 31.8 | 7.8 | 28.6 | 7.1 | 27.3 | 525 | 1.5, -1.2 | farms | +1 % |
| farms: running | 34.2 | 31.6 | 32.5 | 7.9 | 29.2 | 7.2 | 28.0 | 1027 | 1.6, -1.1 (104 m run) | farms | +1 % |
| savannahs | 37.7 | 28.7 | 29.7 | 6.6 | 26.5 | 6.8 | 25.4 | 566 | -6.8, -17.3 | savannahs | +0 % |
| savannahs: running | 37.4 | 29.2 | 30.6 | 6.5 | 26.7 | 6.7 | 25.5 | 1123 | -6.6, -17.3 (105 m run) | savannahs | +1 % |
| hills | 35.1 | 30.6 | 32.3 | 6.8 | 28.5 | 7.4 | 27.3 | 526 | -9.7, 5.3 | hills | -3 % |
| hills: running | 37.6 | 30.1 | 31.3 | 6.5 | 26.6 | 7.0 | 25.4 | 1130 | -9.7, 5.3 (22 m run) | hills | -1 % |
| mountains | 42.7 | 25.7 | 27.1 | 3.9 | 23.4 | 6.1 | 22.2 | 641 | 10.5, 0.4 | mountains | -1 % |
| mountains: running | 40.2 | 27.4 | 28.5 | 3.7 | 24.9 | 6.0 | 23.7 | 1206 | 10.5, 0.5 (104 m run) | mountains | -1 % |
| tundras | 35.5 | 30.0 | 30.7 | 13.9 | 28.1 | 8.6 | 26.8 | 534 | 59.3, -10.2 | tundras | +12 % |
| tundras: running | 34.8 | 31.0 | 32.4 | 15.3 | 28.5 | 9.0 | 27.3 | 1044 | 59.4, -10.2 (106 m run) | tundras | +14 % |
| plains | 35.1 | 30.1 | 31.3 | 10.4 | 28.4 | 8.4 | 27.2 | 528 | 0.7, -8.0 | plains | -1 % |
| plains: running | 38.4 | 29.8 | 31.0 | 10.1 | 26.0 | 8.4 | 24.8 | 1154 | 0.7, -7.9 (74 m run) | plains | +2 % |
| pine forests | 35.9 | 29.8 | 30.6 | 7.2 | 27.9 | 7.1 | 26.7 | 539 | 31.2, -16.9 | pine forests | +1 % |
| pine forests: running | 34.9 | 31.0 | 32.4 | 7.1 | 28.6 | 7.1 | 27.5 | 1048 | 31.3, -17.0 (105 m run) | pine forests | +1 % |
| temperate autumn forests | 31.5 | 38.5 | 39.5 | 6.8 | 31.8 | 7.7 | 30.3 | 473 | 13.3, -38.6 | temperate autumn forests | +8 % |
| temperate autumn forests: running | 31.8 | 39.2 | 40.7 | 8.2 | 31.1 | 8.0 | 29.9 | 954 | 13.3, -38.6 (105 m run) | temperate autumn forests | +9 % |
| marshes | 36.8 | 29.1 | 30.1 | 6.2 | 27.1 | 6.8 | 25.9 | 553 | 24.6, 13.0 | marshes | +1 % |
| marshes: running | 37.0 | 29.2 | 30.2 | 6.6 | 27.0 | 6.9 | 25.7 | 1112 | 24.7, 13.0 (90 m run) | marshes | +1 % |
| wetlands | 32.8 | 32.6 | 33.6 | 7.2 | 30.5 | 7.1 | 29.3 | 492 | 20.7, 18.4 | wetlands | -2 % |
| wetlands: running | 35.9 | 31.7 | 33.7 | 6.8 | 27.8 | 6.7 | 26.6 | 1078 | 20.7, 18.5 (90 m run) | wetlands | +1 % |
| mountains and peaks | 42.2 | 25.5 | 26.4 | 3.2 | 23.7 | 5.9 | 22.6 | 633 | -15.1, -17.9 | mountains and peaks | -0 % |
| mountains and peaks: running | 42.5 | 25.5 | 26.6 | 3.5 | 23.5 | 5.8 | 22.3 | 1275 | -15.1, -17.8 (71 m run) | mountains and peaks | -0 % |
| volcanoes | 18.2 | 59.0 | 60.5 | 54.8 | 49.9 | 12.8 | 20.7 | 300 | 61.6, -55.5 | volcanoes | +12 % |
| volcanoes: running | 17.5 | 64.2 | 74.0 | 56.9 | 50.5 | 12.6 | 21.4 | 525 | 61.5, -55.4 (105 m run) | volcanoes | +9 % |
| coastal regions | 35.4 | 30.2 | 30.9 | 5.9 | 28.2 | 6.7 | 27.1 | 531 | -30.8, -1.3 | coastal regions | +0 % |
| coastal regions: running | 36.2 | 29.7 | 30.7 | 5.7 | 27.6 | 6.5 | 26.4 | 1087 | -30.7, -1.2 (105 m run) | coastal regions | +0 % |
| arctic regions | 39.3 | 27.2 | 28.3 | 5.1 | 25.4 | 6.9 | 24.2 | 591 | 84.0, 19.0 | arctic regions | +14 % |
| arctic regions: running | 38.6 | 27.8 | 29.0 | 5.0 | 25.9 | 6.8 | 24.7 | 1159 | 83.9, 19.1 (105 m run) | arctic regions | +15 % |
| canyons | 39.6 | 27.2 | 28.5 | 7.9 | 25.2 | 7.3 | 24.1 | 595 | -8.0, -8.7 | canyons | +2 % |
| canyons: running | 40.0 | 27.1 | 28.2 | 7.7 | 25.0 | 7.0 | 23.9 | 1199 | -8.1, -8.8 (105 m run) | canyons | +3 % |
| mesas | 38.4 | 28.2 | 29.2 | 7.5 | 26.0 | 7.0 | 24.8 | 577 | -16.4, 4.6 | mesas | +1 % |
| mesas: running | 38.2 | 28.7 | 30.1 | 8.5 | 26.2 | 7.7 | 25.0 | 1145 | -16.3, 4.6 (104 m run) | mesas | +2 % |
| canyon networks | 46.1 | 23.8 | 24.3 | 6.2 | 21.7 | 6.5 | 20.5 | 692 | -13.0, -2.9 | canyon networks | -0 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 37.2 | 28.7 | 29.6 | 5.8 | 26.9 | 6.6 | 25.7 | 559 | 39.8, 34.8 | cold steppes | +1 % |
| cold steppes: running | 36.8 | 29.5 | 30.7 | 6.0 | 27.1 | 6.9 | 25.9 | 1106 | 39.9, 34.7 (106 m run) | cold steppes | +1 % |
| highland moorland | 37.0 | 28.8 | 29.6 | 8.2 | 27.0 | 7.6 | 25.8 | 556 | 26.6, 19.2 | highland moorland | -1 % |
| highland moorland: running | 36.1 | 30.1 | 31.3 | 8.7 | 27.6 | 7.9 | 26.4 | 1083 | 26.7, 19.3 (105 m run) | highland moorland | -0 % |
| boreal pine forest | 34.2 | 31.5 | 32.0 | 12.4 | 29.2 | 7.9 | 27.8 | 514 | 52.6, -23.5 | boreal pine forest | +1 % |
| boreal pine forest: running | 33.9 | 31.7 | 32.7 | 12.4 | 29.5 | 7.7 | 28.2 | 1018 | 52.5, -23.5 (106 m run) | boreal pine forest | +1 % |
| temperate aspen | 38.5 | 28.4 | 29.8 | 7.1 | 26.0 | 7.3 | 24.8 | 578 | 31.2, -10.3 | temperate aspen | +0 % |
| temperate aspen: running | 38.3 | 28.6 | 29.8 | 6.9 | 26.1 | 7.0 | 24.9 | 1150 | 31.3, -10.2 (105 m run) | temperate aspen | +0 % |
| volcanic tundra | 36.6 | 29.4 | 30.6 | 14.6 | 27.3 | 9.1 | 26.1 | 550 | 61.5, -0.8 | volcanic tundra | +8 % |
| volcanic tundra: running | 37.6 | 29.1 | 30.5 | 14.6 | 26.6 | 9.4 | 25.2 | 1128 | 61.6, -0.8 (105 m run) | volcanic tundra | +11 % |
| burned plain | 38.2 | 28.2 | 29.2 | 6.2 | 26.1 | 6.5 | 24.9 | 574 | 37.5, 0.0 | burned plain | +1 % |
| burned plain: running | 38.1 | 28.4 | 29.3 | 6.2 | 26.2 | 6.6 | 25.0 | 1144 | 37.5, 0.1 (105 m run) | burned plain | +1 % |
| geothermal caldera | 35.2 | 30.9 | 31.7 | 7.9 | 28.4 | 8.0 | 27.2 | 528 | 27.8, -43.8 | geothermal caldera | +7 % |
| geothermal caldera: running | 34.3 | 32.0 | 33.2 | 8.2 | 29.2 | 8.1 | 27.9 | 1028 | 27.9, -43.8 (105 m run) | geothermal caldera | +8 % |
| glacial | 24.5 | 45.8 | 83.8 | 28.2 | 40.6 | 18.6 | 38.6 | 369 | 76.3, -35.1 | glacial | -8 % |
| glacial: running | 26.7 | 44.5 | 51.2 | 26.6 | 37.2 | 17.3 | 35.6 | 801 | 76.3, -35.1 (20 m run) | glacial | -1 % |
| taigas | 35.7 | 29.7 | 30.4 | 6.3 | 28.0 | 6.7 | 26.8 | 537 | 67.6, 20.8 | taigas | +3 % |
| taigas: running | 34.8 | 31.1 | 32.8 | 7.1 | 28.7 | 7.0 | 27.6 | 1043 | 67.7, 20.9 (105 m run) | taigas | +5 % |
| rocky coastal | 46.4 | 23.4 | 24.6 | 4.0 | 21.5 | 5.8 | 20.4 | 697 | -22.9, -13.1 | rocky coastal | +0 % |
| rocky coastal: running | 45.4 | 23.9 | 24.7 | 3.9 | 22.0 | 5.7 | 20.7 | 1364 | -22.8, -13.1 (106 m run) | rocky coastal | +0 % |
| mistward_castle: first hall | 45.5 | 23.4 | 24.2 | 7.7 | 22.0 | 8.0 | 20.9 | 682 | 0.0, 0.0 | - | +0 % |
| heaven_fortress: first hall | 45.5 | 23.2 | 24.0 | 3.9 | 21.9 | 6.4 | 21.0 | 684 | 0.0, 0.0 | - | +0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.1 | 36.9 | 17.1 | 34.3 | 43 | 37 | 85 | 16 | 34 | 63 | 8.78 | 5 | 81 | 69-94 | 9 |
| Brokenspire: square, midnight | 17.5 | 28.6 | 12.6 | 27.0 | 43 | 33 | 84 | 16 | 33 | 60 | 6.94 | 6 | 67 | 50-93 | 14 |
| Brokenspire: street, noon | 21.4 | 34.2 | 11.0 | 32.8 | 43 | 32 | 67 | 16 | 35 | 64 | 7.11 | 6 | 67 | 51-91 | 13 |
| Brokenspire: street, midnight | 20.5 | 28.5 | 10.5 | 27.2 | 47 | 33 | 78 | 16 | 40 | 67 | 7.96 | 6 | 74 | 60-94 | 12 |
| Brokenspire: inside a home, noon | 19.2 | 28.1 | 11.2 | 26.7 | 46 | 40 | 82 | 16 | 38 | 69 | 7.85 | 6 | 72 | 59-93 | 12 |
| Ashenreach: square, noon | 26.7 | 36.7 | 19.5 | 35.2 | 53 | 37 | 90 | 16 | 35 | 65 | 7.48 | 7 | 73 | 62-93 | 11 |
| Ashenreach: square, midnight | 19.0 | 30.6 | 14.5 | 29.1 | 48 | 34 | 84 | 17 | 29 | 58 | 6.74 | 7 | 66 | 49-92 | 14 |
| Ashenreach: street, noon | 18.8 | 30.4 | 12.1 | 29.0 | 46 | 37 | 77 | 17 | 32 | 65 | 7.15 | 6 | 69 | 54-94 | 14 |
| Ashenreach: street, midnight | 15.6 | 26.7 | 10.8 | 25.4 | 48 | 36 | 75 | 17 | 30 | 60 | 6.76 | 7 | 66 | 50-93 | 14 |
| Ashenreach: inside a home, noon | 22.5 | 25.5 | 14.0 | 25.2 | 61 | 54 | 98 | 17 | 39 | 77 | 8.77 | 7 | 81 | 67-96 | 10 |
| Graymourne: square, noon | 21.8 | 36.0 | 15.7 | 34.4 | 38 | 32 | 79 | 17 | 32 | 62 | 6.99 | 5 | 67 | 51-90 | 13 |
| Graymourne: square, midnight | 21.9 | 33.6 | 15.1 | 32.3 | 42 | 30 | 77 | 17 | 32 | 59 | 6.99 | 6 | 66 | 51-89 | 14 |
| Graymourne: street, noon | 21.2 | 31.3 | 11.4 | 30.0 | 38 | 37 | 71 | 17 | 33 | 62 | 7.05 | 5 | 72 | 58-92 | 12 |
| Graymourne: street, midnight | 15.0 | 27.4 | 9.9 | 26.0 | 38 | 31 | 70 | 17 | 29 | 54 | 6.39 | 6 | 61 | 47-91 | 14 |
| Graymourne: inside a home, noon | 19.8 | 29.2 | 12.3 | 28.0 | 45 | 38 | 83 | 17 | 34 | 65 | 7.52 | 6 | 71 | 56-93 | 12 |
| Vel Morrath: square, noon | 20.5 | 36.4 | 16.0 | 35.1 | 39 | 31 | 75 | 17 | 26 | 53 | 5.87 | 7 | 56 | 40-86 | 15 |
| Vel Morrath: square, midnight | 16.5 | 31.4 | 13.9 | 30.1 | 38 | 34 | 75 | 17 | 25 | 52 | 5.76 | 7 | 58 | 41-86 | 15 |
| Vel Morrath: street, noon | 21.5 | 31.9 | 11.8 | 30.5 | 42 | 36 | 77 | 17 | 34 | 64 | 7.36 | 6 | 74 | 60-94 | 12 |
| Vel Morrath: street, midnight | 18.2 | 26.9 | 10.9 | 25.6 | 44 | 36 | 82 | 17 | 34 | 65 | 7.51 | 6 | 73 | 59-95 | 12 |
| Vel Morrath: inside a home, noon | 16.3 | 26.6 | 12.3 | 25.4 | 46 | 41 | 88 | 17 | 30 | 62 | 6.92 | 7 | 69 | 55-94 | 13 |
| Kethrys Spire: square, noon | 31.7 | 45.9 | 20.2 | 44.3 | 47 | 31 | 79 | 17 | 31 | 59 | 6.96 | 7 | 69 | 55-90 | 12 |
| Kethrys Spire: square, midnight | 25.7 | 31.6 | 15.4 | 28.9 | 48 | 39 | 82 | 17 | 38 | 71 | 8.26 | 6 | 78 | 62-96 | 11 |
| Kethrys Spire: street, noon | 22.9 | 30.9 | 11.6 | 29.6 | 50 | 41 | 78 | 17 | 36 | 67 | 7.84 | 6 | 73 | 57-96 | 12 |
| Kethrys Spire: street, midnight | 18.1 | 27.6 | 11.2 | 26.2 | 44 | 35 | 85 | 17 | 32 | 60 | 7.06 | 6 | 69 | 53-93 | 13 |
| Kethrys Spire: inside a home, noon | 19.7 | 26.6 | 11.7 | 25.2 | 55 | 47 | 89 | 17 | 36 | 72 | 8.12 | 7 | 75 | 61-95 | 12 |
| Heaven: square, noon | 15.5 | 35.9 | 14.4 | 34.1 | 32 | 33 | 73 | 18 | 19 | 43 | 4.88 | 7 | 48 | 33-79 | 15 |
| Heaven: square, midnight | 12.6 | 28.4 | 10.7 | 26.7 | 33 | 32 | 74 | 18 | 18 | 41 | 4.73 | 7 | 49 | 34-78 | 15 |
| Heaven: street, noon | 17.6 | 29.9 | 10.9 | 28.2 | 41 | 36 | 75 | 18 | 27 | 55 | 6.36 | 6 | 61 | 46-88 | 13 |
| Heaven: street, midnight | 17.1 | 28.9 | 10.4 | 27.3 | 40 | 32 | 71 | 18 | 26 | 53 | 6.14 | 7 | 59 | 43-88 | 14 |
| Heaven: inside a home, noon | 15.8 | 27.7 | 11.6 | 26.1 | 40 | 38 | 82 | 18 | 24 | 52 | 6.03 | 7 | 57 | 40-89 | 16 |
| grasslands | 6.8 | 28.0 | 6.9 | 26.8 | 21 | 28 | 58 | 19 | 10 | 27 | 2.96 | 7 | 32 | 19-62 | 13 |
| grasslands: running | 7.2 | 28.3 | 7.0 | 27.2 | 23 | 29 | 59 | 19 | 10 | 30 | 3.18 | 7 | 33 | 19-64 | 14 |
| meadows | 6.4 | 28.3 | 7.0 | 26.9 | 21 | 27 | 54 | 19 | 10 | 28 | 2.95 | 7 | 31 | 18-62 | 14 |
| meadows: running | 6.1 | 25.8 | 6.6 | 24.5 | 21 | 29 | 60 | 19 | 10 | 31 | 3.17 | 7 | 33 | 19-66 | 15 |
| farms | 7.8 | 28.6 | 7.1 | 27.3 | 26 | 27 | 59 | 19 | 10 | 29 | 3.10 | 8 | 32 | 19-61 | 13 |
| farms: running | 7.9 | 29.2 | 7.2 | 28.0 | 24 | 27 | 55 | 19 | 10 | 30 | 3.12 | 8 | 33 | 20-63 | 14 |
| savannahs | 6.6 | 26.5 | 6.8 | 25.4 | 23 | 29 | 58 | 19 | 9 | 29 | 2.78 | 8 | 29 | 15-61 | 14 |
| savannahs: running | 6.5 | 26.7 | 6.7 | 25.5 | 21 | 30 | 56 | 19 | 9 | 27 | 3.18 | 7 | 34 | 17-67 | 16 |
| hills | 6.8 | 28.5 | 7.4 | 27.3 | 22 | 28 | 63 | 19 | 9 | 27 | 2.91 | 7 | 44 | 24-71 | 15 |
| hills: running | 6.5 | 26.6 | 7.0 | 25.4 | 22 | 30 | 63 | 19 | 10 | 28 | 3.08 | 7 | 43 | 26-69 | 14 |
| mountains | 3.9 | 23.4 | 6.1 | 22.2 | 15 | 36 | 66 | 19 | 9 | 29 | 2.98 | 5 | 41 | 20-76 | 17 |
| mountains: running | 3.7 | 24.9 | 6.0 | 23.7 | 13 | 33 | 61 | 19 | 9 | 28 | 2.89 | 5 | 38 | 20-70 | 15 |
| tundras | 13.9 | 28.1 | 8.6 | 26.8 | 31 | 27 | 72 | 19 | 19 | 46 | 5.07 | 6 | 49 | 33-80 | 15 |
| tundras: running | 15.3 | 28.5 | 9.0 | 27.3 | 33 | 28 | 68 | 19 | 21 | 48 | 5.39 | 6 | 54 | 40-83 | 14 |
| plains | 10.4 | 28.4 | 8.4 | 27.2 | 34 | 31 | 69 | 19 | 12 | 33 | 3.58 | 9 | 36 | 19-70 | 17 |
| plains: running | 10.1 | 26.0 | 8.4 | 24.8 | 36 | 34 | 74 | 19 | 14 | 40 | 4.89 | 7 | 48 | 28-84 | 19 |
| pine forests | 7.2 | 27.9 | 7.1 | 26.7 | 24 | 28 | 65 | 19 | 10 | 30 | 3.10 | 8 | 33 | 18-65 | 15 |
| pine forests: running | 7.1 | 28.6 | 7.1 | 27.5 | 22 | 30 | 60 | 19 | 10 | 30 | 3.25 | 7 | 34 | 18-67 | 15 |
| temperate autumn forests | 6.8 | 31.8 | 7.7 | 30.3 | 19 | 26 | 57 | 19 | 9 | 27 | 2.83 | 7 | 29 | 17-58 | 12 |
| temperate autumn forests: running | 8.2 | 31.1 | 8.0 | 29.9 | 22 | 28 | 62 | 19 | 10 | 27 | 3.14 | 7 | 34 | 20-65 | 14 |
| marshes | 6.2 | 27.1 | 6.8 | 25.9 | 18 | 28 | 58 | 19 | 10 | 29 | 3.07 | 6 | 32 | 18-64 | 14 |
| marshes: running | 6.6 | 27.0 | 6.9 | 25.7 | 19 | 30 | 61 | 19 | 11 | 32 | 3.35 | 6 | 35 | 22-68 | 14 |
| wetlands | 7.2 | 30.5 | 7.1 | 29.3 | 20 | 26 | 57 | 19 | 10 | 28 | 3.05 | 7 | 33 | 20-62 | 13 |
| wetlands: running | 6.8 | 27.8 | 6.7 | 26.6 | 20 | 30 | 57 | 19 | 11 | 30 | 3.18 | 6 | 33 | 19-67 | 15 |
| mountains and peaks | 3.2 | 23.7 | 5.9 | 22.6 | 12 | 31 | 62 | 19 | 9 | 30 | 2.83 | 4 | 32 | 17-66 | 16 |
| mountains and peaks: running | 3.5 | 23.5 | 5.8 | 22.3 | 14 | 33 | 62 | 19 | 10 | 31 | 3.10 | 5 | 33 | 18-66 | 15 |
| volcanoes | 54.8 | 49.9 | 12.8 | 20.7 | 33 | 24 | 45 | 19 | 43 | 85 | 9.12 | 4 | 82 | 60-97 | 12 |
| volcanoes: running | 56.8 | 50.5 | 12.6 | 21.4 | 34 | 23 | 42 | 19 | 42 | 84 | 8.94 | 4 | 82 | 65-97 | 11 |
| coastal regions | 5.9 | 28.2 | 6.7 | 27.1 | 19 | 28 | 55 | 19 | 9 | 27 | 2.86 | 7 | 31 | 18-60 | 13 |
| coastal regions: running | 5.7 | 27.6 | 6.5 | 26.4 | 19 | 28 | 58 | 19 | 10 | 29 | 2.93 | 7 | 31 | 16-63 | 15 |
| arctic regions | 5.1 | 25.4 | 6.9 | 24.2 | 17 | 30 | 56 | 19 | 9 | 27 | 2.73 | 6 | 29 | 15-61 | 14 |
| arctic regions: running | 5.0 | 25.9 | 6.8 | 24.7 | 16 | 29 | 54 | 19 | 8 | 26 | 2.54 | 6 | 28 | 15-60 | 14 |
| canyons | 7.9 | 25.2 | 7.3 | 24.1 | 28 | 34 | 65 | 19 | 10 | 33 | 3.28 | 9 | 35 | 19-68 | 16 |
| canyons: running | 7.7 | 25.0 | 7.0 | 23.9 | 28 | 33 | 64 | 19 | 11 | 32 | 3.42 | 8 | 36 | 21-71 | 15 |
| mesas | 7.5 | 26.0 | 7.0 | 24.8 | 27 | 32 | 65 | 19 | 11 | 34 | 3.30 | 8 | 35 | 19-69 | 16 |
| mesas: running | 8.5 | 26.2 | 7.7 | 25.0 | 30 | 32 | 65 | 19 | 10 | 32 | 3.43 | 9 | 36 | 19-71 | 17 |
| canyon networks | 6.2 | 21.7 | 6.5 | 20.5 | 27 | 38 | 71 | 19 | 11 | 36 | 3.45 | 8 | 38 | 20-74 | 16 |
| cold steppes | 5.8 | 26.8 | 6.6 | 25.7 | 18 | 28 | 60 | 19 | 10 | 28 | 3.00 | 6 | 31 | 17-60 | 14 |
| cold steppes: running | 6.0 | 27.1 | 6.9 | 25.9 | 19 | 29 | 61 | 19 | 10 | 30 | 3.06 | 6 | 39 | 20-69 | 16 |
| highland moorland | 8.2 | 27.0 | 7.6 | 25.8 | 26 | 29 | 64 | 19 | 12 | 35 | 3.55 | 7 | 36 | 22-70 | 14 |
| highland moorland: running | 8.7 | 27.7 | 7.9 | 26.4 | 25 | 31 | 69 | 19 | 12 | 34 | 3.62 | 7 | 46 | 27-73 | 15 |
| boreal pine forest | 12.4 | 29.2 | 7.9 | 27.8 | 32 | 29 | 62 | 19 | 16 | 41 | 4.40 | 7 | 52 | 33-79 | 14 |
| boreal pine forest: running | 12.4 | 29.5 | 7.7 | 28.2 | 28 | 29 | 64 | 19 | 17 | 40 | 4.47 | 6 | 52 | 35-77 | 13 |
| temperate aspen | 7.1 | 26.0 | 7.3 | 24.8 | 26 | 32 | 69 | 19 | 10 | 30 | 3.30 | 8 | 37 | 22-68 | 15 |
| temperate aspen: running | 6.9 | 26.1 | 7.0 | 24.9 | 23 | 33 | 62 | 19 | 11 | 32 | 3.41 | 7 | 35 | 21-70 | 15 |
| volcanic tundra | 14.6 | 27.3 | 9.1 | 26.1 | 36 | 32 | 68 | 19 | 20 | 50 | 5.29 | 7 | 51 | 34-85 | 16 |
| volcanic tundra: running | 14.6 | 26.6 | 9.5 | 25.2 | 37 | 34 | 72 | 19 | 20 | 49 | 5.25 | 7 | 55 | 39-87 | 16 |
| burned plain | 6.2 | 26.1 | 6.5 | 24.9 | 23 | 31 | 59 | 19 | 9 | 29 | 2.92 | 8 | 31 | 17-66 | 15 |
| burned plain: running | 6.2 | 26.2 | 6.6 | 25.0 | 21 | 31 | 57 | 19 | 9 | 29 | 2.94 | 7 | 32 | 18-65 | 15 |
| geothermal caldera | 7.9 | 28.4 | 8.0 | 27.2 | 24 | 28 | 63 | 19 | 10 | 29 | 3.11 | 8 | 35 | 20-66 | 14 |
| geothermal caldera: running | 8.2 | 29.2 | 8.1 | 27.9 | 23 | 30 | 59 | 19 | 10 | 29 | 3.18 | 7 | 33 | 18-64 | 15 |
| glacial | 28.2 | 40.6 | 18.6 | 38.6 | 44 | 30 | 79 | 19 | 30 | 64 | 7.38 | 6 | 69 | 54-91 | 12 |
| glacial: running | 26.6 | 37.2 | 17.3 | 35.6 | 51 | 37 | 87 | 19 | 30 | 65 | 7.50 | 7 | 72 | 56-93 | 12 |
| taigas | 6.3 | 28.0 | 6.7 | 26.8 | 20 | 28 | 55 | 19 | 9 | 28 | 2.80 | 7 | 30 | 17-64 | 14 |
| taigas: running | 7.1 | 28.7 | 7.0 | 27.6 | 20 | 28 | 58 | 19 | 9 | 26 | 2.90 | 7 | 30 | 16-61 | 14 |
| rocky coastal | 4.0 | 21.5 | 5.8 | 20.4 | 17 | 35 | 71 | 19 | 10 | 31 | 3.08 | 5 | 34 | 20-69 | 16 |
| rocky coastal: running | 3.9 | 22.0 | 5.7 | 20.7 | 16 | 35 | 64 | 19 | 10 | 30 | 3.05 | 5 | 32 | 18-68 | 15 |
| mistward_castle: first hall | 7.7 | 22.0 | 8.0 | 20.9 | 24 | 32 | 78 | 16 | 17 | 40 | 4.17 | 6 | 42 | 23-75 | 17 |
| heaven_fortress: first hall | 3.9 | 21.9 | 6.4 | 21.0 | 15 | 27 | 62 | 15 | 11 | 25 | 2.79 | 5 | 29 | 15-58 | 14 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.88 | 0.31 | 0.76 | 0.20 | 0.07 | 0.00 | 0.09 | 0.11 | 0.29 | 0.00 | 0.00 | 0.24 |
| Brokenspire: square, midnight | 1.08 | 0.23 | 0.38 | 0.03 | 0.03 | 0.00 | 0.02 | 0.09 | 0.20 | 0.00 | 0.00 | 0.10 |
| Brokenspire: street, noon | 1.40 | 0.28 | 0.30 | 0.15 | 0.10 | 0.00 | 0.07 | 0.07 | 0.33 | 0.00 | 0.00 | 0.23 |
| Brokenspire: street, midnight | 1.17 | 0.25 | 0.15 | 0.02 | 0.07 | 0.00 | 0.01 | 0.06 | 0.13 | 0.00 | 0.00 | 0.33 |
| Brokenspire: inside a home, noon | 1.21 | 0.27 | 0.26 | 0.14 | 0.07 | 0.00 | 0.01 | 0.06 | 0.25 | 0.00 | 0.00 | 0.19 |
| Ashenreach: square, noon | 1.90 | 0.29 | 0.84 | 0.27 | 0.06 | 0.00 | 0.19 | 0.12 | 0.39 | 0.00 | 0.00 | 0.17 |
| Ashenreach: square, midnight | 0.99 | 0.20 | 0.32 | 0.03 | 0.02 | 0.00 | 0.03 | 0.09 | 0.24 | 0.00 | 0.00 | 0.03 |
| Ashenreach: street, noon | 1.14 | 0.27 | 0.19 | 0.14 | 0.06 | 0.00 | 0.01 | 0.05 | 0.26 | 0.00 | 0.00 | 0.10 |
| Ashenreach: street, midnight | 0.78 | 0.27 | 0.04 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.14 | 0.00 | 0.00 | 0.03 |
| Ashenreach: inside a home, noon | 1.47 | 0.26 | 0.55 | 0.17 | 0.04 | 0.00 | 0.07 | 0.12 | 0.42 | 0.00 | 0.00 | 0.07 |
| Graymourne: square, noon | 1.97 | 0.26 | 0.77 | 0.24 | 0.06 | 0.00 | 0.07 | 0.14 | 0.38 | 0.00 | 0.00 | 0.31 |
| Graymourne: square, midnight | 1.27 | 0.25 | 0.41 | 0.05 | 0.03 | 0.00 | 0.02 | 0.14 | 0.34 | 0.00 | 0.00 | 0.09 |
| Graymourne: street, noon | 1.49 | 0.29 | 0.14 | 0.07 | 0.09 | 0.00 | 0.14 | 0.07 | 0.21 | 0.00 | 0.00 | 0.20 |
| Graymourne: street, midnight | 0.97 | 0.27 | 0.07 | 0.02 | 0.04 | 0.00 | 0.01 | 0.05 | 0.06 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.74 | 0.31 | 0.49 | 0.04 | 0.04 | 0.00 | 0.08 | 0.12 | 0.47 | 0.00 | 0.00 | 0.10 |
| Vel Morrath: square, noon | 1.87 | 0.26 | 0.82 | 0.28 | 0.06 | 0.00 | 0.07 | 0.12 | 0.55 | 0.00 | 0.00 | 0.20 |
| Vel Morrath: square, midnight | 0.98 | 0.21 | 0.33 | 0.04 | 0.02 | 0.00 | 0.02 | 0.10 | 0.43 | 0.00 | 0.00 | 0.03 |
| Vel Morrath: street, noon | 1.48 | 0.28 | 0.28 | 0.13 | 0.06 | 0.00 | 0.04 | 0.09 | 0.26 | 0.00 | 0.00 | 0.16 |
| Vel Morrath: street, midnight | 1.09 | 0.27 | 0.14 | 0.02 | 0.03 | 0.00 | 0.01 | 0.07 | 0.14 | 0.00 | 0.00 | 0.11 |
| Vel Morrath: inside a home, noon | 1.45 | 0.26 | 0.39 | 0.21 | 0.03 | 0.00 | 0.06 | 0.08 | 0.51 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: square, noon | 2.54 | 0.33 | 1.15 | 0.55 | 0.07 | 0.00 | 0.10 | 0.14 | 0.61 | 0.00 | 0.00 | 0.27 |
| Kethrys Spire: square, midnight | 1.41 | 0.29 | 0.52 | 0.06 | 0.03 | 0.00 | 0.02 | 0.12 | 0.99 | 0.00 | 0.00 | 0.04 |
| Kethrys Spire: street, noon | 1.49 | 0.30 | 0.24 | 0.18 | 0.06 | 0.00 | 0.04 | 0.05 | 0.27 | 0.00 | 0.00 | 0.10 |
| Kethrys Spire: street, midnight | 0.98 | 0.29 | 0.06 | 0.03 | 0.04 | 0.00 | 0.00 | 0.04 | 0.16 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.56 | 0.26 | 0.36 | 0.15 | 0.05 | 0.00 | 0.04 | 0.08 | 0.29 | 0.00 | 0.00 | 0.12 |
| Heaven: square, noon | 2.51 | 1.07 | 0.49 | 0.05 | 0.06 | 0.00 | 0.04 | 0.12 | 0.61 | 0.20 | 0.00 | 0.17 |
| Heaven: square, midnight | 1.60 | 0.71 | 0.23 | 0.02 | 0.02 | 0.00 | 0.04 | 0.10 | 0.28 | 1.25 | 0.00 | 0.03 |
| Heaven: street, noon | 1.65 | 0.57 | 0.09 | 0.04 | 0.06 | 0.00 | 0.00 | 0.06 | 0.34 | 0.21 | 0.00 | 0.11 |
| Heaven: street, midnight | 1.17 | 0.56 | 0.04 | 0.01 | 0.04 | 0.00 | 0.00 | 0.06 | 0.19 | 1.16 | 0.00 | 0.03 |
| Heaven: inside a home, noon | 1.83 | 0.71 | 0.27 | 0.05 | 0.04 | 0.00 | 0.05 | 0.10 | 0.42 | 0.36 | 0.00 | 0.08 |
| grasslands | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.45 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.32 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.26 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.26 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.26 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.45 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.66 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.50 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.73 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.38 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.23 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.23 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.34 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.73 | 0.14 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.33 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.36 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.38 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.28 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.45 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.28 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.33 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.46 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 2.11 | 0.30 | 0.97 | 0.41 | 0.05 | 0.00 | 0.10 | 0.12 | 0.53 | 0.00 | 0.00 | 0.12 |
| glacial: running | 2.14 | 0.32 | 0.82 | 0.36 | 0.06 | 0.00 | 0.10 | 0.12 | 0.64 | 0.00 | 0.00 | 0.20 |
| taigas | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.42 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 34.3 | 5.88 | 6.78 | 9.24 | 0.16 | 0.13 | 1.82 | 1.68 | 8.21 | 1.60 | 1.63 | 4.79 | 1617 | 7603 | 134 / 734 |
| Brokenspire: square, midnight | 27.0 | 0.03 | 6.13 | 7.47 | 0.17 | 0.17 | 0.93 | 1.67 | 8.23 | 2.22 | 1.54 | 3.86 | 1642 | 5386 | 80 / 737 |
| Brokenspire: street, noon | 32.8 | 6.37 | 8.85 | 8.45 | 0.18 | 0.17 | 0.88 | 1.63 | 8.23 | 1.36 | 1.89 | 3.66 | 2180 | 10894 | 151 / 775 |
| Brokenspire: street, midnight | 27.2 | 0.03 | 7.10 | 5.46 | 0.17 | 0.19 | 0.61 | 1.64 | 8.49 | 1.85 | 2.17 | 3.42 | 2227 | 6758 | 95 / 772 |
| Brokenspire: inside a home, noon | 26.7 | 5.82 | 4.11 | 8.12 | 0.11 | 0.12 | 0.46 | 1.57 | 8.24 | 1.54 | 0.98 | 3.44 | 711 | 1489 | 118 / 773 |
| Ashenreach: square, noon | 35.2 | 6.95 | 6.71 | 9.76 | 0.18 | 0.17 | 2.42 | 1.70 | 8.24 | 1.64 | 2.16 | 5.28 | 1733 | 8981 | 170 / 750 |
| Ashenreach: square, midnight | 29.1 | 0.02 | 4.77 | 8.74 | 0.18 | 0.30 | 1.13 | 1.76 | 8.25 | 2.57 | 2.73 | 4.44 | 1444 | 4557 | 92 / 763 |
| Ashenreach: street, noon | 29.0 | 4.25 | 4.63 | 7.68 | 0.19 | 0.14 | 0.47 | 1.61 | 8.45 | 1.35 | 2.43 | 3.77 | 881 | 3714 | 36 / 771 |
| Ashenreach: street, midnight | 25.4 | 0.02 | 4.81 | 6.63 | 0.19 | 0.19 | 0.40 | 1.63 | 8.25 | 1.84 | 2.58 | 3.24 | 1300 | 3960 | 31 / 766 |
| Ashenreach: inside a home, noon | 25.2 | 3.77 | 2.96 | 7.63 | 0.07 | 0.19 | 0.87 | 1.57 | 8.19 | 1.78 | 0.36 | 4.47 | 881 | 1285 | 67 / 775 |
| Graymourne: square, noon | 34.4 | 6.02 | 6.90 | 9.01 | 0.17 | 0.12 | 2.51 | 1.74 | 8.25 | 1.53 | 1.41 | 5.04 | 1330 | 6918 | 119 / 662 |
| Graymourne: square, midnight | 32.3 | 0.02 | 5.85 | 7.28 | 0.19 | 0.25 | 2.87 | 1.68 | 8.30 | 2.12 | 4.08 | 4.14 | 1698 | 7987 | 109 / 672 |
| Graymourne: street, noon | 30.0 | 5.20 | 6.14 | 7.11 | 0.11 | 0.12 | 1.93 | 1.57 | 8.23 | 1.50 | 1.23 | 3.11 | 827 | 5107 | 21 / 683 |
| Graymourne: street, midnight | 26.0 | 0.02 | 5.06 | 5.91 | 0.16 | 0.19 | 1.53 | 1.59 | 8.23 | 1.92 | 2.58 | 2.66 | 1202 | 4840 | 18 / 682 |
| Graymourne: inside a home, noon | 28.0 | 5.17 | 2.90 | 8.12 | 0.07 | 0.32 | 2.02 | 1.89 | 8.37 | 2.07 | 0.22 | 3.83 | 739 | 1937 | 43 / 684 |
| Vel Morrath: square, noon | 35.1 | 6.58 | 5.96 | 10.72 | 0.20 | 0.14 | 1.78 | 1.75 | 8.28 | 1.52 | 2.71 | 5.24 | 1341 | 7310 | 175 / 807 |
| Vel Morrath: square, midnight | 30.1 | 0.02 | 5.26 | 8.40 | 0.19 | 0.20 | 1.37 | 1.89 | 8.28 | 2.28 | 3.79 | 4.63 | 1542 | 5173 | 123 / 807 |
| Vel Morrath: street, noon | 30.5 | 5.75 | 7.57 | 8.44 | 0.14 | 0.16 | 0.63 | 1.64 | 8.43 | 1.54 | 0.59 | 4.00 | 1903 | 7180 | 118 / 811 |
| Vel Morrath: street, midnight | 25.6 | 0.03 | 6.11 | 6.84 | 0.14 | 0.24 | 0.44 | 1.67 | 8.44 | 2.00 | 1.87 | 3.16 | 1927 | 3342 | 55 / 808 |
| Vel Morrath: inside a home, noon | 25.4 | 3.25 | 3.19 | 6.87 | 0.07 | 0.18 | 0.49 | 1.58 | 8.24 | 1.76 | 0.34 | 3.94 | 1163 | 1651 | 44 / 812 |
| Kethrys Spire: square, noon | 44.3 | 8.09 | 8.75 | 10.54 | 0.15 | 0.17 | 1.99 | 1.74 | 8.24 | 2.42 | 1.07 | 6.98 | 2439 | 9977 | 158 / 789 |
| Kethrys Spire: square, midnight | 28.9 | 0.02 | 4.47 | 7.78 | 0.15 | 0.24 | 1.20 | 1.78 | 8.29 | 3.50 | 1.93 | 5.05 | 2477 | 6116 | 100 / 802 |
| Kethrys Spire: street, noon | 29.6 | 5.89 | 5.06 | 9.42 | 0.12 | 0.13 | 0.57 | 1.62 | 8.26 | 1.48 | 1.25 | 4.68 | 851 | 4192 | 35 / 814 |
| Kethrys Spire: street, midnight | 26.2 | 0.02 | 4.60 | 7.01 | 0.17 | 0.18 | 0.48 | 1.66 | 8.43 | 2.00 | 2.45 | 4.39 | 1282 | 4311 | 33 / 812 |
| Kethrys Spire: inside a home, noon | 25.2 | 3.81 | 2.85 | 7.08 | 0.06 | 0.13 | 0.54 | 1.57 | 8.21 | 1.65 | 0.58 | 4.60 | 823 | 1230 | 37 / 813 |
| Heaven: square, noon | 34.1 | 5.62 | 5.06 | 9.16 | 1.49 | 2.09 | 2.54 | 1.70 | 8.33 | 1.26 | 2.65 | 4.34 | 1849 | 6143 | 97 / 558 |
| Heaven: square, midnight | 26.7 | 0.04 | 3.92 | 8.00 | 1.39 | 0.17 | 0.92 | 1.70 | 8.53 | 1.84 | 3.03 | 3.14 | 1741 | 3347 | 45 / 539 |
| Heaven: street, noon | 28.2 | 4.20 | 3.16 | 9.32 | 1.33 | 1.50 | 1.16 | 1.52 | 8.42 | 1.50 | 2.16 | 3.04 | 1366 | 3436 | 32 / 560 |
| Heaven: street, midnight | 27.3 | 0.04 | 3.22 | 9.66 | 1.63 | 0.17 | 1.67 | 1.54 | 8.47 | 2.13 | 3.96 | 2.83 | 1729 | 3762 | 32 / 536 |
| Heaven: inside a home, noon | 26.1 | 2.36 | 2.93 | 7.52 | 0.86 | 0.13 | 1.45 | 1.52 | 8.29 | 1.61 | 0.34 | 3.66 | 1238 | 1408 | 34 / 564 |
| grasslands | 26.8 | 3.98 | 4.61 | 10.06 | 0.24 | 0.00 | 0.11 | 1.64 | 8.54 | 0.67 | 4.29 | 2.33 | 700 | 677 | 1 / 274 |
| grasslands: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 721 | 615 | 2 / 299 |
| meadows | 26.9 | 7.07 | 4.12 | 11.40 | 0.18 | 0.00 | 0.16 | 1.66 | 8.55 | 0.62 | 1.26 | 2.37 | 749 | 1285 | 26 / 248 |
| meadows: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 705 | 1209 | 19 / 248 |
| farms | 27.3 | 3.91 | 4.26 | 9.89 | 0.23 | 0.00 | 0.25 | 1.62 | 8.26 | 0.52 | 4.64 | 2.94 | 807 | 1628 | 21 / 265 |
| farms: running | 28.0 | - | - | - | - | - | - | - | - | - | - | - | 756 | 1461 | 21 / 265 |
| savannahs | 25.4 | 3.33 | 3.18 | 6.26 | 0.19 | 0.00 | 0.19 | 1.53 | 8.24 | 0.48 | 5.33 | 1.87 | 696 | 1111 | 8 / 188 |
| savannahs: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 666 | 1014 | 7 / 188 |
| hills | 27.3 | 4.65 | 5.07 | 10.98 | 0.17 | 0.00 | 0.27 | 1.60 | 8.60 | 0.56 | 4.29 | 1.93 | 642 | 1354 | 11 / 197 |
| hills: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 543 | 679 | 4 / 197 |
| mountains | 22.2 | 2.50 | 3.25 | 4.72 | 0.16 | 0.14 | 0.06 | 1.52 | 8.26 | 0.49 | 3.06 | 1.83 | 393 | 436 | 1 / 97 |
| mountains: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 397 | 557 | 2 / 97 |
| tundras | 26.8 | 2.98 | 4.25 | 9.64 | 0.17 | 0.00 | 1.35 | 1.66 | 8.44 | 0.50 | 4.27 | 2.04 | 792 | 5150 | 29 / 201 |
| tundras: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 865 | 4987 | 33 / 214 |
| plains | 27.2 | 3.42 | 4.17 | 6.57 | 0.24 | 0.14 | 0.36 | 1.82 | 8.51 | 0.51 | 5.11 | 2.75 | 925 | 1273 | 30 / 409 |
| plains: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 820 | 891 | 15 / 409 |
| pine forests | 26.7 | 5.99 | 4.85 | 8.16 | 0.12 | 0.14 | 0.14 | 1.62 | 8.31 | 0.57 | 1.90 | 2.40 | 694 | 466 | 4 / 282 |
| pine forests: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 653 | 487 | 3 / 282 |
| temperate autumn forests | 30.3 | 6.56 | 5.66 | 9.91 | 1.18 | 0.04 | 0.55 | 1.65 | 8.38 | 1.55 | 0.75 | 2.32 | 567 | 614 | 3 / 244 |
| temperate autumn forests: running | 29.9 | - | - | - | - | - | - | - | - | - | - | - | 692 | 535 | 2 / 299 |
| marshes | 25.9 | 3.38 | 3.29 | 9.90 | 0.20 | 0.00 | 0.31 | 1.61 | 8.40 | 0.56 | 4.73 | 2.35 | 790 | 1019 | 1 / 154 |
| marshes: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 807 | 825 | 1 / 160 |
| wetlands | 29.3 | 6.27 | 3.79 | 7.50 | 0.18 | 0.01 | 0.17 | 1.58 | 8.27 | 1.33 | 4.36 | 2.34 | 733 | 908 | 5 / 226 |
| wetlands: running | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 707 | 857 | 5 / 226 |
| mountains and peaks | 22.6 | 3.04 | 3.38 | 7.26 | 0.14 | 0.01 | 0.09 | 1.62 | 8.38 | 1.44 | 1.21 | 2.10 | 457 | 1071 | 4 / 98 |
| mountains and peaks: running | 22.3 | - | - | - | - | - | - | - | - | - | - | - | 391 | 681 | 3 / 98 |
| volcanoes | 20.7 | 2.96 | 2.67 | 5.88 | 0.08 | 0.00 | 0.85 | 1.58 | 8.11 | 0.51 | 0.70 | 2.68 | 591 | 743 | 9 / 658 |
| volcanoes: running | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 611 | 702 | 11 / 668 |
| coastal regions | 27.1 | 4.27 | 3.51 | 6.21 | 0.28 | 0.00 | 0.16 | 1.51 | 8.17 | 0.48 | 5.96 | 2.37 | 767 | 3030 | 36 / 130 |
| coastal regions: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 729 | 3145 | 39 / 130 |
| arctic regions | 24.2 | 3.26 | 2.48 | 7.50 | 0.19 | 0.00 | 1.95 | 1.49 | 8.90 | 0.47 | 4.18 | 1.61 | 578 | 891 | 1 / 174 |
| arctic regions: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 600 | 2586 | 5 / 174 |
| canyons | 24.1 | 3.11 | 3.75 | 5.31 | 0.17 | 0.15 | 0.21 | 1.53 | 8.24 | 0.50 | 3.67 | 2.01 | 892 | 1600 | 30 / 428 |
| canyons: running | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 866 | 1401 | 27 / 428 |
| mesas | 24.8 | 2.90 | 3.17 | 6.32 | 0.19 | 0.00 | 0.18 | 1.59 | 8.25 | 0.48 | 4.67 | 2.25 | 713 | 1088 | 17 / 360 |
| mesas: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 651 | 959 | 14 / 388 |
| canyon networks | 20.5 | 2.25 | 3.12 | 5.22 | 0.11 | 0.18 | 0.16 | 1.55 | 8.20 | 0.53 | 1.99 | 1.72 | 574 | 437 | 1 / 277 |
| cold steppes | 25.7 | 4.03 | 3.31 | 7.78 | 0.18 | 0.00 | 0.17 | 1.62 | 8.28 | 0.53 | 4.44 | 2.03 | 625 | 684 | 1 / 194 |
| cold steppes: running | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 677 | 1428 | 9 / 194 |
| highland moorland | 25.8 | 3.25 | 4.58 | 8.80 | 0.24 | 0.00 | 0.47 | 1.54 | 8.35 | 0.52 | 3.95 | 2.13 | 691 | 1748 | 7 / 233 |
| highland moorland: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 682 | 1546 | 6 / 244 |
| boreal pine forest | 27.8 | 5.74 | 5.18 | 8.15 | 0.25 | 0.14 | 0.77 | 1.60 | 8.27 | 0.56 | 2.49 | 2.00 | 667 | 532 | 1 / 299 |
| boreal pine forest: running | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 660 | 662 | 5 / 299 |
| temperate aspen | 24.8 | 4.99 | 3.86 | 7.35 | 0.31 | 0.14 | 0.15 | 1.64 | 8.43 | 0.53 | 2.62 | 2.56 | 646 | 703 | 15 / 234 |
| temperate aspen: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 611 | 682 | 13 / 234 |
| volcanic tundra | 26.1 | 2.82 | 3.33 | 5.16 | 0.19 | 0.13 | 1.14 | 1.62 | 8.36 | 0.48 | 4.83 | 2.37 | 826 | 4378 | 26 / 280 |
| volcanic tundra: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 697 | 3168 | 19 / 280 |
| burned plain | 24.9 | 2.82 | 3.12 | 5.36 | 0.20 | 0.13 | 0.14 | 1.50 | 8.23 | 0.46 | 5.53 | 2.12 | 648 | 907 | 3 / 210 |
| burned plain: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 616 | 831 | 6 / 210 |
| geothermal caldera | 27.2 | 2.52 | 3.98 | 5.68 | 0.27 | 0.11 | 1.78 | 1.53 | 8.30 | 0.49 | 5.39 | 1.80 | 779 | 6066 | 20 / 287 |
| geothermal caldera: running | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 850 | 7544 | 25 / 302 |
| glacial | 38.6 | 6.88 | 8.87 | 12.37 | 0.25 | 0.15 | 1.95 | 1.73 | 8.34 | 1.62 | 1.62 | 6.90 | 1601 | 8773 | 149 / 772 |
| glacial: running | 35.6 | - | - | - | - | - | - | - | - | - | - | - | 1518 | 5743 | 112 / 805 |
| taigas | 26.8 | 5.94 | 4.88 | 8.15 | 0.13 | 0.13 | 0.51 | 1.63 | 8.38 | 0.52 | 1.79 | 1.85 | 610 | 1306 | 7 / 183 |
| taigas: running | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 625 | 1309 | 8 / 203 |
| rocky coastal | 20.4 | 2.68 | 3.70 | 6.24 | 0.09 | 0.00 | 0.06 | 1.51 | 8.21 | 0.54 | 0.78 | 1.77 | 448 | 1100 | 7 / 203 |
| rocky coastal: running | 20.7 | - | - | - | - | - | - | - | - | - | - | - | 436 | 1061 | 7 / 203 |
| mistward_castle: first hall | 20.9 | 0.02 | 2.21 | 8.07 | 0.05 | 0.37 | 0.15 | 1.78 | 8.43 | 3.68 | 0.23 | 2.50 | 375 | 112 | 2 / 31 |
| heaven_fortress: first hall | 21.0 | 0.14 | 1.45 | 8.45 | 0.18 | 0.28 | 0.57 | 1.70 | 8.34 | 3.15 | 0.23 | 2.15 | 239 | 99 | 2 / 31 |

### 1920x1080 (Development, crowd Medium)

Measured 2026-12-09 11:02 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_dev_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.6 | 41.8 | 46.8 | 25.2 | 36.1 | 18.4 | 34.6 | 415 | 0.0, -0.1 | farms | -2 % |
| Brokenspire: square, midnight | 33.9 | 31.8 | 33.0 | 18.4 | 29.5 | 13.6 | 27.8 | 509 | 0.0, -0.1 | farms | -3 % |
| Brokenspire: street, noon | 28.1 | 39.4 | 40.6 | 22.5 | 35.5 | 11.4 | 34.1 | 422 | 0.0, -0.2 | farms | -6 % |
| Brokenspire: street, midnight | 34.8 | 30.4 | 32.0 | 20.6 | 28.7 | 11.1 | 27.4 | 522 | 0.0, -0.2 | farms | -5 % |
| Brokenspire: inside a home, noon | 35.7 | 30.8 | 32.4 | 20.8 | 27.7 | 12.3 | 25.4 | 536 | 0.0, -0.0 | farms | -4 % |
| Ashenreach: square, noon | 28.3 | 41.8 | 65.9 | 22.7 | 35.2 | 16.6 | 33.2 | 425 | 35.0, -0.1 | burned plain | -1 % |
| Ashenreach: square, midnight | 31.4 | 35.0 | 37.1 | 23.3 | 31.9 | 16.5 | 30.3 | 471 | 35.0, -0.1 | burned plain | +9 % |
| Ashenreach: street, noon | 33.1 | 33.2 | 34.2 | 17.8 | 30.2 | 11.9 | 28.9 | 497 | 35.0, -0.2 | burned plain | +2 % |
| Ashenreach: street, midnight | 37.4 | 28.6 | 29.3 | 15.0 | 26.7 | 11.0 | 25.5 | 561 | 35.0, -0.2 | burned plain | +0 % |
| Ashenreach: inside a home, noon | 35.6 | 31.1 | 33.5 | 22.5 | 26.8 | 14.6 | 26.0 | 535 | 35.0, -0.1 | burned plain | +3 % |
| Graymourne: square, noon | 27.4 | 40.5 | 42.5 | 22.7 | 36.3 | 17.0 | 35.0 | 412 | 99.0, -0.0 | coastal regions | +1 % |
| Graymourne: square, midnight | 29.2 | 37.9 | 41.2 | 23.9 | 34.2 | 17.4 | 32.7 | 439 | 99.0, -0.0 | coastal regions | -12 % |
| Graymourne: street, noon | 32.9 | 34.0 | 35.8 | 18.5 | 30.4 | 11.7 | 29.0 | 494 | 98.9, -0.0 | coastal regions | -1 % |
| Graymourne: street, midnight | 37.6 | 28.7 | 31.0 | 16.8 | 26.6 | 10.8 | 25.2 | 564 | 98.9, -0.0 | coastal regions | -3 % |
| Graymourne: inside a home, noon | 33.9 | 33.6 | 35.9 | 21.2 | 29.3 | 13.4 | 27.9 | 510 | 99.0, -0.0 | coastal regions | -4 % |
| Vel Morrath: square, noon | 26.2 | 42.8 | 54.5 | 21.6 | 38.1 | 17.1 | 36.7 | 394 | 27.5, 37.6 | mountains | -5 % |
| Vel Morrath: square, midnight | 32.5 | 34.0 | 35.7 | 20.7 | 30.7 | 17.1 | 29.2 | 488 | 27.5, 37.6 | mountains | -6 % |
| Vel Morrath: street, noon | 33.3 | 33.3 | 34.7 | 19.4 | 30.0 | 12.1 | 28.7 | 499 | 27.5, 37.7 | mountains | +2 % |
| Vel Morrath: street, midnight | 37.3 | 29.3 | 31.5 | 17.7 | 26.8 | 11.5 | 25.5 | 560 | 27.5, 37.7 | mountains | +1 % |
| Vel Morrath: inside a home, noon | 38.1 | 30.0 | 31.8 | 14.8 | 26.1 | 12.6 | 24.9 | 572 | 27.5, 37.6 | mountains | +5 % |
| Kethrys Spire: square, noon | 25.1 | 44.6 | 65.4 | 31.8 | 39.6 | 19.9 | 37.4 | 377 | 76.3, -35.0 | glacial | -2 % |
| Kethrys Spire: square, midnight | 29.9 | 38.7 | 41.1 | 26.0 | 33.5 | 16.5 | 30.2 | 448 | 76.3, -35.0 | glacial | -9 % |
| Kethrys Spire: street, noon | 32.0 | 34.6 | 36.2 | 21.0 | 31.1 | 12.3 | 29.7 | 481 | 76.3, -35.1 | glacial | -0 % |
| Kethrys Spire: street, midnight | 36.2 | 29.3 | 30.3 | 16.7 | 27.6 | 11.2 | 26.2 | 544 | 76.3, -35.1 | glacial | -5 % |
| Kethrys Spire: inside a home, noon | 36.7 | 30.0 | 32.0 | 20.2 | 27.1 | 12.1 | 25.3 | 551 | 76.3, -35.0 | glacial | +1 % |
| Heaven: square, noon | 27.3 | 41.8 | 48.7 | 15.2 | 36.7 | 14.3 | 34.8 | 410 | 57.1, -55.5 | volcanoes | +1 % |
| Heaven: square, midnight | 33.5 | 34.8 | 39.4 | 20.3 | 29.8 | 13.1 | 28.3 | 503 | 57.1, -55.5 | volcanoes | +5 % |
| Heaven: street, noon | 33.4 | 33.6 | 36.1 | 17.2 | 29.9 | 10.9 | 28.2 | 502 | 57.1, -55.6 | volcanoes | +4 % |
| Heaven: street, midnight | 34.0 | 33.1 | 37.0 | 15.1 | 29.4 | 9.9 | 27.5 | 510 | 57.1, -55.6 | volcanoes | -0 % |
| Heaven: inside a home, noon | 35.8 | 32.3 | 36.2 | 15.2 | 28.0 | 11.4 | 26.4 | 537 | 57.1, -55.5 | volcanoes | +9 % |
| grasslands | 34.8 | 30.5 | 31.4 | 6.9 | 28.8 | 7.5 | 27.6 | 522 | 4.5, -0.4 | grasslands | -2 % |
| grasslands: running | 34.3 | 31.3 | 32.7 | 7.3 | 29.1 | 7.1 | 27.9 | 1031 | 4.4, -0.3 (106 m run) | grasslands | -2 % |
| meadows | 35.5 | 29.9 | 30.9 | 6.5 | 28.1 | 7.1 | 26.8 | 533 | 6.4, 5.9 | meadows | +1 % |
| meadows: running | 38.8 | 28.2 | 29.3 | 6.2 | 25.7 | 6.9 | 24.4 | 1166 | 6.4, 6.0 (104 m run) | meadows | +1 % |
| farms | 36.6 | 29.0 | 30.1 | 7.9 | 27.3 | 7.5 | 26.1 | 549 | 1.5, -1.2 | farms | +5 % |
| farms: running | 35.7 | 29.9 | 31.1 | 7.9 | 28.0 | 7.5 | 26.8 | 1073 | 1.6, -1.1 (104 m run) | farms | +5 % |
| savannahs | 38.5 | 27.9 | 29.1 | 6.7 | 25.9 | 7.0 | 24.8 | 578 | -6.8, -17.3 | savannahs | +3 % |
| savannahs: running | 38.1 | 28.6 | 29.7 | 6.5 | 26.3 | 6.8 | 25.1 | 1142 | -6.6, -17.3 (105 m run) | savannahs | +2 % |
| hills | 36.5 | 29.2 | 30.3 | 6.4 | 27.4 | 6.8 | 26.2 | 548 | -9.7, 5.3 | hills | +1 % |
| hills: running | 38.4 | 29.3 | 30.8 | 6.7 | 26.0 | 7.6 | 24.9 | 1154 | -9.7, 5.2 (73 m run) | hills | +2 % |
| mountains | 43.8 | 24.9 | 26.0 | 3.8 | 22.8 | 6.4 | 21.6 | 658 | 10.5, 0.4 | mountains | +1 % |
| mountains: running | 41.4 | 26.5 | 27.7 | 3.7 | 24.1 | 6.4 | 22.9 | 1244 | 10.5, 0.5 (104 m run) | mountains | +2 % |
| tundras | 34.8 | 30.9 | 31.7 | 14.8 | 28.7 | 9.4 | 27.4 | 523 | 59.3, -10.2 | tundras | +11 % |
| tundras: running | 34.5 | 31.3 | 32.6 | 15.3 | 28.8 | 9.1 | 27.6 | 1035 | 59.4, -10.2 (106 m run) | tundras | +17 % |
| plains | 35.9 | 29.7 | 30.7 | 10.5 | 27.8 | 8.5 | 26.5 | 540 | 0.7, -8.0 | plains | +4 % |
| plains: running | 42.5 | 28.1 | 29.7 | 10.7 | 23.5 | 8.7 | 22.2 | 1277 | 0.7, -7.9 (57 m run) | plains | +7 % |
| pine forests | 36.3 | 29.4 | 29.8 | 7.2 | 27.6 | 7.3 | 26.4 | 545 | 31.2, -16.9 | pine forests | +2 % |
| pine forests: running | 35.3 | 31.1 | 32.5 | 7.3 | 28.3 | 7.6 | 27.1 | 1060 | 31.3, -17.0 (105 m run) | pine forests | +2 % |
| temperate autumn forests | 32.2 | 38.0 | 38.9 | 7.1 | 31.1 | 7.9 | 29.6 | 483 | 13.3, -38.6 | temperate autumn forests | +13 % |
| temperate autumn forests: running | 32.2 | 38.4 | 40.7 | 8.4 | 30.7 | 8.2 | 29.4 | 967 | 13.3, -38.6 (105 m run) | temperate autumn forests | +13 % |
| marshes | 37.9 | 27.8 | 28.4 | 6.3 | 26.4 | 6.8 | 25.2 | 569 | 24.6, 13.0 | marshes | +3 % |
| marshes: running | 38.0 | 27.6 | 28.3 | 6.5 | 26.3 | 6.9 | 25.1 | 1141 | 24.7, 13.0 (90 m run) | marshes | +3 % |
| wetlands | 33.2 | 31.6 | 32.4 | 7.2 | 30.1 | 6.9 | 28.9 | 498 | 20.7, 18.4 | wetlands | -1 % |
| wetlands: running | 36.5 | 31.3 | 33.0 | 6.9 | 27.4 | 6.8 | 26.2 | 1096 | 20.7, 18.5 (90 m run) | wetlands | +2 % |
| mountains and peaks | 42.9 | 24.6 | 25.2 | 3.1 | 23.3 | 5.9 | 22.2 | 644 | -15.1, -17.9 | mountains and peaks | +1 % |
| mountains and peaks: running | 43.1 | 24.6 | 25.7 | 3.4 | 23.2 | 5.8 | 22.0 | 1294 | -15.1, -17.8 (71 m run) | mountains and peaks | +1 % |
| volcanoes | 18.1 | 63.4 | 67.5 | 54.8 | 50.5 | 12.3 | 20.6 | 300 | 61.6, -55.5 | volcanoes | +18 % |
| volcanoes: running | 17.4 | 66.2 | 81.5 | 57.0 | 50.8 | 12.6 | 21.4 | 522 | 61.5, -55.4 (105 m run) | volcanoes | +18 % |
| coastal regions | 36.1 | 29.1 | 29.5 | 6.1 | 27.7 | 6.8 | 26.5 | 542 | -30.8, -1.3 | coastal regions | +1 % |
| coastal regions: running | 36.9 | 28.7 | 29.6 | 6.0 | 27.1 | 7.0 | 25.9 | 1109 | -30.7, -1.2 (106 m run) | coastal regions | +1 % |
| arctic regions | 40.1 | 26.1 | 26.8 | 5.1 | 24.9 | 6.6 | 23.7 | 603 | 84.0, 19.0 | arctic regions | +16 % |
| arctic regions: running | 39.5 | 26.7 | 27.6 | 5.1 | 25.3 | 6.6 | 24.2 | 1186 | 83.9, 19.1 (106 m run) | arctic regions | +17 % |
| canyons | 40.5 | 26.2 | 27.0 | 8.0 | 24.7 | 7.3 | 23.6 | 608 | -8.0, -8.7 | canyons | +4 % |
| canyons: running | 40.3 | 26.3 | 26.9 | 7.7 | 24.8 | 7.1 | 23.7 | 1209 | -8.1, -8.8 (105 m run) | canyons | +4 % |
| mesas | 39.4 | 26.6 | 26.9 | 7.6 | 25.4 | 7.0 | 24.2 | 592 | -16.4, 4.6 | mesas | +3 % |
| mesas: running | 38.8 | 27.4 | 28.3 | 8.4 | 25.8 | 7.4 | 24.6 | 1164 | -16.3, 4.6 (104 m run) | mesas | +3 % |
| canyon networks | 46.7 | 22.4 | 23.0 | 6.3 | 21.4 | 6.5 | 20.3 | 701 | -13.0, -2.9 | canyon networks | +3 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 38.1 | 27.4 | 28.0 | 5.9 | 26.2 | 6.5 | 25.1 | 573 | 39.8, 34.8 | cold steppes | +4 % |
| cold steppes: running | 37.9 | 28.0 | 29.0 | 6.2 | 26.4 | 6.9 | 25.3 | 1138 | 39.9, 34.7 (105 m run) | cold steppes | +4 % |
| highland moorland | 37.7 | 27.8 | 28.6 | 8.4 | 26.5 | 7.7 | 25.4 | 565 | 26.6, 19.2 | highland moorland | +2 % |
| highland moorland: running | 37.3 | 28.4 | 29.5 | 8.9 | 26.7 | 7.9 | 25.6 | 1120 | 26.7, 19.3 (105 m run) | highland moorland | +3 % |
| boreal pine forest | 34.8 | 30.0 | 31.0 | 12.0 | 28.7 | 7.7 | 27.5 | 523 | 52.6, -23.5 | boreal pine forest | +3 % |
| boreal pine forest: running | 34.4 | 30.5 | 31.5 | 11.8 | 29.1 | 7.5 | 27.9 | 1033 | 52.5, -23.5 (106 m run) | boreal pine forest | +3 % |
| temperate aspen | 39.0 | 27.6 | 28.3 | 6.9 | 25.7 | 7.1 | 24.5 | 585 | 31.2, -10.3 | temperate aspen | +2 % |
| temperate aspen: running | 38.7 | 27.7 | 28.6 | 6.8 | 25.8 | 7.1 | 24.7 | 1162 | 31.3, -10.2 (106 m run) | temperate aspen | +1 % |
| volcanic tundra | 37.3 | 28.1 | 28.7 | 14.3 | 26.8 | 8.8 | 25.6 | 559 | 61.5, -0.8 | volcanic tundra | +17 % |
| volcanic tundra: running | 38.0 | 28.0 | 28.7 | 14.1 | 26.3 | 8.8 | 25.1 | 1139 | 61.6, -0.8 (105 m run) | volcanic tundra | +18 % |
| burned plain | 39.0 | 26.8 | 27.2 | 6.3 | 25.6 | 6.5 | 24.5 | 586 | 37.5, 0.0 | burned plain | +3 % |
| burned plain: running | 38.9 | 27.0 | 27.8 | 6.2 | 25.7 | 6.5 | 24.6 | 1166 | 37.5, 0.1 (105 m run) | burned plain | +3 % |
| geothermal caldera | 35.8 | 29.1 | 29.7 | 7.8 | 27.9 | 7.7 | 26.8 | 538 | 27.8, -43.8 | geothermal caldera | +9 % |
| geothermal caldera: running | 34.8 | 30.9 | 31.8 | 8.2 | 28.7 | 7.8 | 27.5 | 1046 | 27.9, -43.8 (106 m run) | geothermal caldera | +9 % |
| glacial | 26.6 | 43.3 | 50.5 | 26.9 | 37.5 | 17.4 | 35.9 | 399 | 76.3, -35.0 | glacial | -1 % |
| glacial: running | 29.6 | 41.8 | 45.4 | 22.9 | 33.7 | 14.4 | 32.3 | 888 | 76.3, -35.1 (74 m run) | glacial | +5 % |
| taigas | 36.3 | 29.1 | 29.7 | 6.3 | 27.5 | 6.8 | 26.5 | 545 | 67.6, 20.8 | taigas | +5 % |
| taigas: running | 35.2 | 30.5 | 32.6 | 7.1 | 28.4 | 6.9 | 27.3 | 1057 | 67.7, 20.9 (106 m run) | taigas | +5 % |
| rocky coastal | 47.1 | 22.4 | 22.8 | 3.8 | 21.2 | 5.9 | 20.1 | 706 | -22.9, -13.1 | rocky coastal | +2 % |
| rocky coastal: running | 46.1 | 23.0 | 23.9 | 3.7 | 21.7 | 5.9 | 20.5 | 1382 | -22.8, -13.1 (105 m run) | rocky coastal | +2 % |
| mistward_castle: first hall | 45.3 | 22.9 | 23.3 | 7.6 | 22.1 | 7.8 | 21.1 | 680 | 0.0, 0.0 | - | +0 % |
| heaven_fortress: first hall | 45.6 | 22.8 | 23.3 | 4.0 | 21.9 | 6.4 | 21.1 | 684 | 0.0, 0.0 | - | +0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.2 | 36.1 | 18.4 | 34.6 | 45 | 37 | 91 | 18 | 31 | 64 | 7.71 | 6 | 76 | 63-94 | 11 |
| Brokenspire: square, midnight | 18.4 | 29.5 | 13.6 | 27.8 | 44 | 34 | 83 | 18 | 28 | 59 | 6.79 | 6 | 66 | 49-91 | 14 |
| Brokenspire: street, noon | 22.5 | 35.5 | 11.4 | 34.1 | 40 | 33 | 62 | 18 | 33 | 66 | 7.37 | 5 | 68 | 53-90 | 13 |
| Brokenspire: street, midnight | 20.6 | 28.7 | 11.1 | 27.3 | 45 | 36 | 78 | 18 | 34 | 64 | 7.79 | 6 | 75 | 61-95 | 11 |
| Brokenspire: inside a home, noon | 20.8 | 27.7 | 12.3 | 25.4 | 48 | 45 | 87 | 18 | 36 | 72 | 8.37 | 6 | 79 | 67-95 | 10 |
| Ashenreach: square, noon | 22.7 | 35.2 | 16.6 | 33.2 | 49 | 35 | 83 | 18 | 30 | 62 | 7.10 | 7 | 67 | 51-93 | 14 |
| Ashenreach: square, midnight | 23.3 | 31.9 | 16.5 | 30.3 | 55 | 33 | 86 | 18 | 31 | 66 | 7.52 | 7 | 74 | 60-94 | 12 |
| Ashenreach: street, noon | 17.8 | 30.2 | 11.9 | 28.8 | 49 | 36 | 80 | 18 | 29 | 61 | 6.90 | 7 | 66 | 51-91 | 13 |
| Ashenreach: street, midnight | 15.0 | 26.7 | 11.0 | 25.5 | 47 | 35 | 75 | 18 | 26 | 56 | 6.36 | 7 | 60 | 44-91 | 15 |
| Ashenreach: inside a home, noon | 22.5 | 26.8 | 14.6 | 26.0 | 58 | 49 | 95 | 18 | 34 | 70 | 8.15 | 7 | 77 | 64-94 | 11 |
| Graymourne: square, noon | 22.7 | 36.3 | 17.0 | 35.0 | 37 | 33 | 82 | 18 | 30 | 62 | 7.03 | 5 | 68 | 54-90 | 12 |
| Graymourne: square, midnight | 23.9 | 34.2 | 17.4 | 32.7 | 42 | 31 | 79 | 18 | 32 | 62 | 7.45 | 6 | 73 | 58-93 | 12 |
| Graymourne: street, noon | 18.5 | 30.4 | 11.7 | 29.0 | 41 | 35 | 78 | 18 | 30 | 61 | 7.08 | 6 | 71 | 57-90 | 11 |
| Graymourne: street, midnight | 16.8 | 26.6 | 10.8 | 25.2 | 44 | 32 | 80 | 18 | 30 | 57 | 7.02 | 6 | 68 | 54-91 | 13 |
| Graymourne: inside a home, noon | 21.2 | 29.3 | 13.5 | 27.9 | 46 | 40 | 87 | 18 | 34 | 70 | 7.96 | 6 | 78 | 63-95 | 11 |
| Vel Morrath: square, noon | 21.6 | 38.1 | 17.1 | 36.7 | 41 | 31 | 78 | 18 | 24 | 52 | 6.00 | 7 | 58 | 41-88 | 15 |
| Vel Morrath: square, midnight | 20.7 | 30.7 | 17.1 | 29.2 | 50 | 36 | 92 | 18 | 29 | 62 | 7.19 | 7 | 69 | 52-94 | 14 |
| Vel Morrath: street, noon | 19.4 | 30.0 | 12.1 | 28.7 | 42 | 34 | 80 | 18 | 30 | 60 | 7.09 | 6 | 71 | 57-92 | 12 |
| Vel Morrath: street, midnight | 17.7 | 26.8 | 11.5 | 25.5 | 46 | 36 | 88 | 18 | 31 | 62 | 7.34 | 6 | 71 | 56-94 | 13 |
| Vel Morrath: inside a home, noon | 14.8 | 26.1 | 12.6 | 24.9 | 45 | 41 | 95 | 18 | 28 | 63 | 6.83 | 7 | 64 | 48-90 | 14 |
| Kethrys Spire: square, noon | 31.8 | 39.6 | 19.9 | 37.4 | 51 | 39 | 83 | 18 | 36 | 71 | 8.25 | 6 | 78 | 63-95 | 11 |
| Kethrys Spire: square, midnight | 26.0 | 33.5 | 16.5 | 30.2 | 50 | 39 | 82 | 18 | 35 | 72 | 8.00 | 6 | 77 | 64-95 | 11 |
| Kethrys Spire: street, noon | 21.0 | 31.1 | 12.3 | 29.7 | 53 | 36 | 85 | 18 | 35 | 68 | 8.04 | 7 | 76 | 63-95 | 11 |
| Kethrys Spire: street, midnight | 16.7 | 27.6 | 11.2 | 26.2 | 43 | 34 | 78 | 18 | 29 | 58 | 6.77 | 6 | 64 | 49-89 | 13 |
| Kethrys Spire: inside a home, noon | 20.2 | 27.1 | 12.1 | 25.3 | 51 | 45 | 86 | 18 | 35 | 69 | 8.11 | 6 | 77 | 63-94 | 10 |
| Heaven: square, noon | 15.2 | 36.7 | 14.3 | 34.8 | 31 | 29 | 68 | 18 | 19 | 42 | 4.79 | 6 | 46 | 31-79 | 15 |
| Heaven: square, midnight | 20.3 | 29.8 | 13.1 | 28.3 | 43 | 34 | 73 | 18 | 28 | 56 | 6.50 | 7 | 63 | 47-89 | 14 |
| Heaven: street, noon | 17.2 | 29.9 | 10.9 | 28.2 | 40 | 34 | 74 | 18 | 25 | 52 | 6.02 | 7 | 58 | 41-88 | 15 |
| Heaven: street, midnight | 15.1 | 29.4 | 9.9 | 27.5 | 36 | 29 | 69 | 20 | 21 | 47 | 5.67 | 6 | 55 | 40-83 | 14 |
| Heaven: inside a home, noon | 15.2 | 28.0 | 11.4 | 26.4 | 41 | 36 | 80 | 20 | 20 | 50 | 5.68 | 7 | 54 | 37-88 | 16 |
| grasslands | 6.9 | 28.7 | 7.5 | 27.6 | 22 | 28 | 58 | 20 | 9 | 28 | 2.99 | 7 | 31 | 18-60 | 13 |
| grasslands: running | 7.3 | 29.1 | 7.1 | 27.9 | 23 | 28 | 54 | 20 | 10 | 28 | 3.14 | 7 | 34 | 20-64 | 14 |
| meadows | 6.5 | 28.2 | 7.1 | 26.8 | 21 | 28 | 58 | 20 | 9 | 26 | 2.94 | 7 | 32 | 19-60 | 13 |
| meadows: running | 6.2 | 25.7 | 6.9 | 24.4 | 21 | 29 | 64 | 20 | 10 | 30 | 3.22 | 7 | 34 | 20-64 | 14 |
| farms | 7.9 | 27.3 | 7.5 | 26.1 | 27 | 29 | 63 | 20 | 10 | 33 | 3.32 | 8 | 35 | 19-65 | 14 |
| farms: running | 7.9 | 28.0 | 7.5 | 26.8 | 25 | 27 | 60 | 20 | 10 | 30 | 3.23 | 8 | 34 | 18-67 | 15 |
| savannahs | 6.7 | 25.9 | 7.0 | 24.8 | 23 | 28 | 59 | 20 | 8 | 27 | 2.81 | 8 | 32 | 16-64 | 15 |
| savannahs: running | 6.5 | 26.3 | 6.8 | 25.1 | 23 | 31 | 57 | 20 | 9 | 31 | 3.34 | 7 | 35 | 19-67 | 15 |
| hills | 6.4 | 27.4 | 6.8 | 26.2 | 20 | 28 | 57 | 20 | 8 | 24 | 2.79 | 7 | 31 | 18-58 | 13 |
| hills: running | 6.7 | 26.0 | 7.6 | 24.9 | 24 | 33 | 68 | 20 | 10 | 31 | 3.96 | 6 | 50 | 29-74 | 15 |
| mountains | 3.8 | 22.8 | 6.4 | 21.6 | 14 | 37 | 66 | 20 | 10 | 34 | 3.32 | 4 | 43 | 24-75 | 16 |
| mountains: running | 3.7 | 24.1 | 6.4 | 22.9 | 15 | 35 | 62 | 20 | 9 | 31 | 3.06 | 5 | 42 | 23-74 | 16 |
| tundras | 14.8 | 28.7 | 9.4 | 27.3 | 31 | 29 | 71 | 20 | 19 | 47 | 5.20 | 6 | 55 | 38-82 | 14 |
| tundras: running | 15.3 | 28.8 | 9.1 | 27.6 | 34 | 29 | 67 | 20 | 19 | 47 | 5.28 | 6 | 52 | 36-81 | 14 |
| plains | 10.5 | 27.8 | 8.5 | 26.5 | 36 | 32 | 68 | 20 | 12 | 33 | 3.76 | 10 | 39 | 24-72 | 16 |
| plains: running | 10.7 | 23.5 | 8.7 | 22.2 | 41 | 38 | 80 | 20 | 14 | 43 | 4.53 | 9 | 46 | 26-81 | 18 |
| pine forests | 7.2 | 27.5 | 7.3 | 26.4 | 24 | 32 | 64 | 20 | 9 | 29 | 3.05 | 8 | 32 | 18-63 | 15 |
| pine forests: running | 7.3 | 28.3 | 7.6 | 27.1 | 23 | 33 | 63 | 20 | 9 | 29 | 3.69 | 6 | 38 | 20-70 | 16 |
| temperate autumn forests | 7.1 | 31.1 | 7.9 | 29.6 | 19 | 28 | 59 | 20 | 9 | 26 | 2.92 | 7 | 31 | 18-62 | 14 |
| temperate autumn forests: running | 8.4 | 30.7 | 8.2 | 29.4 | 23 | 26 | 57 | 20 | 10 | 27 | 3.04 | 8 | 33 | 19-63 | 14 |
| marshes | 6.3 | 26.4 | 6.9 | 25.2 | 19 | 30 | 64 | 20 | 10 | 31 | 3.24 | 6 | 36 | 22-56 | 11 |
| marshes: running | 6.5 | 26.3 | 6.9 | 25.1 | 22 | 31 | 66 | 20 | 11 | 35 | 3.49 | 6 | 37 | 22-59 | 13 |
| wetlands | 7.2 | 30.1 | 6.9 | 28.9 | 20 | 26 | 55 | 20 | 9 | 30 | 2.96 | 7 | 32 | 19-51 | 11 |
| wetlands: running | 6.9 | 27.4 | 6.8 | 26.2 | 22 | 30 | 63 | 20 | 10 | 32 | 3.37 | 6 | 36 | 22-58 | 12 |
| mountains and peaks | 3.1 | 23.3 | 5.9 | 22.2 | 13 | 34 | 60 | 20 | 8 | 31 | 2.77 | 5 | 33 | 18-55 | 13 |
| mountains and peaks: running | 3.4 | 23.2 | 5.8 | 22.0 | 14 | 33 | 62 | 20 | 9 | 31 | 3.05 | 5 | 33 | 17-54 | 13 |
| volcanoes | 54.8 | 50.5 | 12.3 | 20.6 | 34 | 24 | 41 | 20 | 41 | 86 | 9.18 | 4 | 85 | 70-97 | 10 |
| volcanoes: running | 57.0 | 50.8 | 12.6 | 21.4 | 34 | 23 | 39 | 20 | 41 | 86 | 9.11 | 4 | 84 | 69-96 | 10 |
| coastal regions | 6.1 | 27.7 | 6.8 | 26.5 | 20 | 29 | 56 | 20 | 9 | 29 | 2.87 | 7 | 36 | 20-54 | 12 |
| coastal regions: running | 6.0 | 27.1 | 7.0 | 25.9 | 21 | 30 | 67 | 20 | 9 | 31 | 3.08 | 7 | 47 | 29-65 | 13 |
| arctic regions | 5.1 | 24.9 | 6.6 | 23.7 | 18 | 30 | 56 | 20 | 9 | 29 | 2.83 | 6 | 30 | 16-51 | 12 |
| arctic regions: running | 5.1 | 25.3 | 6.6 | 24.2 | 19 | 30 | 58 | 20 | 8 | 26 | 2.69 | 7 | 29 | 15-50 | 12 |
| canyons | 8.0 | 24.7 | 7.3 | 23.6 | 30 | 35 | 71 | 20 | 11 | 34 | 3.60 | 8 | 37 | 21-60 | 13 |
| canyons: running | 7.7 | 24.8 | 7.1 | 23.7 | 30 | 35 | 68 | 20 | 10 | 34 | 3.40 | 9 | 36 | 20-58 | 13 |
| mesas | 7.6 | 25.4 | 7.0 | 24.2 | 29 | 33 | 64 | 20 | 9 | 33 | 3.19 | 9 | 35 | 19-58 | 13 |
| mesas: running | 8.4 | 25.8 | 7.4 | 24.6 | 31 | 33 | 66 | 20 | 10 | 34 | 3.57 | 9 | 36 | 19-60 | 14 |
| canyon networks | 6.3 | 21.4 | 6.5 | 20.3 | 26 | 38 | 72 | 20 | 11 | 37 | 3.61 | 7 | 42 | 23-63 | 13 |
| cold steppes | 5.9 | 26.2 | 6.5 | 25.1 | 19 | 30 | 65 | 20 | 10 | 32 | 3.16 | 6 | 32 | 19-54 | 12 |
| cold steppes: running | 6.2 | 26.4 | 6.9 | 25.3 | 21 | 29 | 62 | 20 | 11 | 32 | 3.32 | 6 | 41 | 22-59 | 13 |
| highland moorland | 8.4 | 26.5 | 7.7 | 25.4 | 27 | 31 | 70 | 20 | 11 | 33 | 3.59 | 7 | 45 | 26-63 | 12 |
| highland moorland: running | 8.9 | 26.7 | 7.9 | 25.6 | 27 | 32 | 71 | 20 | 12 | 35 | 3.83 | 7 | 46 | 29-64 | 12 |
| boreal pine forest | 12.0 | 28.7 | 7.7 | 27.5 | 32 | 29 | 70 | 20 | 15 | 39 | 4.32 | 7 | 45 | 31-66 | 12 |
| boreal pine forest: running | 11.8 | 29.1 | 7.5 | 27.9 | 28 | 29 | 63 | 20 | 16 | 40 | 4.41 | 6 | 45 | 32-66 | 11 |
| temperate aspen | 6.9 | 25.7 | 7.1 | 24.5 | 24 | 31 | 65 | 20 | 11 | 33 | 3.38 | 7 | 36 | 23-57 | 11 |
| temperate aspen: running | 6.8 | 25.8 | 7.1 | 24.7 | 25 | 33 | 67 | 20 | 11 | 33 | 3.47 | 7 | 36 | 22-57 | 12 |
| volcanic tundra | 14.3 | 26.8 | 8.8 | 25.6 | 37 | 33 | 70 | 20 | 20 | 51 | 5.51 | 7 | 51 | 34-78 | 15 |
| volcanic tundra: running | 14.1 | 26.3 | 8.8 | 25.1 | 36 | 33 | 67 | 20 | 20 | 51 | 5.44 | 7 | 54 | 36-78 | 14 |
| burned plain | 6.3 | 25.6 | 6.6 | 24.5 | 22 | 31 | 65 | 20 | 9 | 31 | 3.03 | 7 | 33 | 18-54 | 12 |
| burned plain: running | 6.2 | 25.7 | 6.5 | 24.6 | 22 | 32 | 58 | 20 | 9 | 30 | 2.99 | 7 | 31 | 16-55 | 13 |
| geothermal caldera | 7.8 | 27.9 | 7.7 | 26.8 | 24 | 29 | 61 | 20 | 10 | 31 | 3.23 | 8 | 33 | 20-54 | 12 |
| geothermal caldera: running | 8.2 | 28.7 | 7.8 | 27.5 | 24 | 30 | 63 | 20 | 11 | 32 | 3.44 | 7 | 36 | 22-57 | 12 |
| glacial | 26.9 | 37.4 | 17.4 | 35.9 | 51 | 36 | 87 | 20 | 29 | 66 | 7.61 | 7 | 74 | 59-89 | 11 |
| glacial: running | 22.9 | 33.7 | 14.4 | 32.3 | 51 | 38 | 85 | 20 | 30 | 69 | 7.83 | 6 | 75 | 61-91 | 11 |
| taigas | 6.4 | 27.5 | 6.9 | 26.5 | 18 | 26 | 57 | 20 | 8 | 26 | 2.75 | 7 | 28 | 17-49 | 11 |
| taigas: running | 7.1 | 28.4 | 6.9 | 27.3 | 21 | 27 | 59 | 20 | 9 | 28 | 3.05 | 7 | 33 | 19-53 | 12 |
| rocky coastal | 3.8 | 21.2 | 5.9 | 20.1 | 18 | 37 | 68 | 20 | 9 | 31 | 3.14 | 6 | 35 | 19-56 | 13 |
| rocky coastal: running | 3.7 | 21.7 | 5.9 | 20.5 | 16 | 35 | 67 | 20 | 9 | 32 | 3.13 | 5 | 34 | 20-55 | 12 |
| mistward_castle: first hall | 7.6 | 22.1 | 7.8 | 21.1 | 23 | 32 | 78 | 16 | 17 | 39 | 4.11 | 6 | 41 | 22-65 | 15 |
| heaven_fortress: first hall | 4.0 | 21.9 | 6.4 | 21.0 | 15 | 27 | 65 | 16 | 11 | 26 | 2.98 | 5 | 32 | 18-50 | 11 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.98 | 0.30 | 0.80 | 0.23 | 0.07 | 0.00 | 0.07 | 0.11 | 0.26 | 0.00 | 0.00 | 0.32 |
| Brokenspire: square, midnight | 1.02 | 0.23 | 0.35 | 0.02 | 0.03 | 0.00 | 0.02 | 0.09 | 0.19 | 0.00 | 0.00 | 0.08 |
| Brokenspire: street, noon | 1.40 | 0.29 | 0.31 | 0.14 | 0.07 | 0.00 | 0.06 | 0.08 | 0.35 | 0.00 | 0.00 | 0.22 |
| Brokenspire: street, midnight | 1.00 | 0.26 | 0.10 | 0.02 | 0.07 | 0.00 | 0.01 | 0.06 | 0.15 | 0.00 | 0.00 | 0.22 |
| Brokenspire: inside a home, noon | 1.20 | 0.27 | 0.26 | 0.16 | 0.08 | 0.00 | 0.01 | 0.06 | 0.28 | 0.00 | 0.00 | 0.17 |
| Ashenreach: square, noon | 1.93 | 0.27 | 0.87 | 0.35 | 0.05 | 0.00 | 0.10 | 0.11 | 0.36 | 0.00 | 0.00 | 0.19 |
| Ashenreach: square, midnight | 1.22 | 0.25 | 0.39 | 0.04 | 0.03 | 0.00 | 0.03 | 0.11 | 0.23 | 0.00 | 0.00 | 0.06 |
| Ashenreach: street, noon | 1.22 | 0.29 | 0.21 | 0.16 | 0.06 | 0.00 | 0.01 | 0.05 | 0.25 | 0.00 | 0.00 | 0.15 |
| Ashenreach: street, midnight | 0.82 | 0.27 | 0.04 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.13 | 0.00 | 0.00 | 0.03 |
| Ashenreach: inside a home, noon | 1.52 | 0.28 | 0.57 | 0.15 | 0.04 | 0.00 | 0.08 | 0.11 | 0.55 | 0.00 | 0.00 | 0.07 |
| Graymourne: square, noon | 1.91 | 0.26 | 0.78 | 0.24 | 0.07 | 0.00 | 0.09 | 0.14 | 0.34 | 0.00 | 0.00 | 0.23 |
| Graymourne: square, midnight | 1.36 | 0.27 | 0.48 | 0.04 | 0.04 | 0.00 | 0.02 | 0.13 | 0.33 | 0.00 | 0.00 | 0.10 |
| Graymourne: street, noon | 1.43 | 0.29 | 0.15 | 0.08 | 0.08 | 0.00 | 0.01 | 0.06 | 0.21 | 0.00 | 0.00 | 0.19 |
| Graymourne: street, midnight | 0.98 | 0.29 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.09 | 0.00 | 0.00 | 0.04 |
| Graymourne: inside a home, noon | 1.81 | 0.30 | 0.52 | 0.07 | 0.05 | 0.00 | 0.07 | 0.12 | 0.52 | 0.00 | 0.00 | 0.10 |
| Vel Morrath: square, noon | 1.85 | 0.26 | 0.74 | 0.21 | 0.06 | 0.00 | 0.07 | 0.12 | 0.55 | 0.00 | 0.00 | 0.26 |
| Vel Morrath: square, midnight | 1.17 | 0.23 | 0.41 | 0.03 | 0.03 | 0.00 | 0.02 | 0.10 | 0.42 | 0.00 | 0.00 | 0.09 |
| Vel Morrath: street, noon | 1.35 | 0.24 | 0.16 | 0.11 | 0.05 | 0.00 | 0.03 | 0.05 | 0.27 | 0.00 | 0.00 | 0.14 |
| Vel Morrath: street, midnight | 1.20 | 0.26 | 0.13 | 0.02 | 0.03 | 0.00 | 0.01 | 0.07 | 0.17 | 0.00 | 0.00 | 0.16 |
| Vel Morrath: inside a home, noon | 1.40 | 0.25 | 0.33 | 0.18 | 0.03 | 0.00 | 0.04 | 0.08 | 0.49 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: square, noon | 2.23 | 0.34 | 0.94 | 0.36 | 0.06 | 0.00 | 0.16 | 0.13 | 0.55 | 0.00 | 0.00 | 0.19 |
| Kethrys Spire: square, midnight | 1.33 | 0.31 | 0.41 | 0.06 | 0.03 | 0.00 | 0.03 | 0.11 | 0.93 | 0.00 | 0.00 | 0.06 |
| Kethrys Spire: street, noon | 1.43 | 0.28 | 0.33 | 0.25 | 0.07 | 0.00 | 0.01 | 0.04 | 0.26 | 0.00 | 0.00 | 0.16 |
| Kethrys Spire: street, midnight | 0.87 | 0.28 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.04 | 0.17 | 0.00 | 0.00 | 0.04 |
| Kethrys Spire: inside a home, noon | 1.62 | 0.27 | 0.39 | 0.18 | 0.05 | 0.00 | 0.06 | 0.08 | 0.30 | 0.00 | 0.00 | 0.11 |
| Heaven: square, noon | 2.48 | 1.07 | 0.47 | 0.05 | 0.05 | 0.00 | 0.04 | 0.12 | 0.58 | 0.20 | 0.00 | 0.16 |
| Heaven: square, midnight | 1.62 | 0.74 | 0.21 | 0.02 | 0.02 | 0.00 | 0.03 | 0.10 | 0.34 | 1.23 | 0.00 | 0.04 |
| Heaven: street, noon | 1.68 | 0.57 | 0.10 | 0.05 | 0.06 | 0.00 | 0.00 | 0.05 | 0.34 | 0.20 | 0.00 | 0.12 |
| Heaven: street, midnight | 1.35 | 0.65 | 0.05 | 0.01 | 0.04 | 0.00 | 0.01 | 0.07 | 0.22 | 1.27 | 0.00 | 0.07 |
| Heaven: inside a home, noon | 1.82 | 0.81 | 0.15 | 0.04 | 0.05 | 0.00 | 0.03 | 0.07 | 0.40 | 0.33 | 0.00 | 0.10 |
| grasslands | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.48 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.32 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.23 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.44 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.68 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.27 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.46 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.72 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.36 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.23 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.33 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.75 | 0.14 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.34 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.37 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.36 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.42 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.32 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.45 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.85 | 0.28 | 0.77 | 0.36 | 0.05 | 0.00 | 0.06 | 0.11 | 0.43 | 0.00 | 0.00 | 0.13 |
| glacial: running | 1.67 | 0.30 | 0.63 | 0.28 | 0.06 | 0.00 | 0.11 | 0.09 | 0.48 | 0.00 | 0.00 | 0.12 |
| taigas | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.41 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 34.6 | 6.31 | 6.46 | 9.51 | 0.20 | 0.13 | 1.90 | 1.73 | 8.23 | 1.45 | 2.56 | 4.86 | 1439 | 7509 | 128 / 735 |
| Brokenspire: square, midnight | 27.8 | 0.02 | 5.92 | 7.60 | 0.26 | 0.26 | 0.90 | 1.66 | 8.26 | 2.43 | 2.08 | 4.07 | 1790 | 5554 | 82 / 736 |
| Brokenspire: street, noon | 34.1 | 5.36 | 10.25 | 7.27 | 0.18 | 0.13 | 0.84 | 1.62 | 8.22 | 1.33 | 1.75 | 3.79 | 2241 | 10308 | 143 / 769 |
| Brokenspire: street, midnight | 27.3 | 0.03 | 6.44 | 5.50 | 0.17 | 0.18 | 0.55 | 1.66 | 8.25 | 1.97 | 2.65 | 3.46 | 2141 | 5608 | 79 / 766 |
| Brokenspire: inside a home, noon | 25.4 | 5.43 | 3.46 | 7.57 | 0.12 | 0.13 | 0.55 | 1.61 | 8.28 | 1.57 | 0.27 | 3.70 | 728 | 1517 | 137 / 771 |
| Ashenreach: square, noon | 33.2 | 4.98 | 5.72 | 9.52 | 0.19 | 0.12 | 1.57 | 1.65 | 8.44 | 1.65 | 2.21 | 5.26 | 1171 | 5589 | 114 / 745 |
| Ashenreach: square, midnight | 30.3 | 0.02 | 5.37 | 7.95 | 0.18 | 0.27 | 1.20 | 1.65 | 8.28 | 2.31 | 3.71 | 4.28 | 1777 | 5840 | 113 / 757 |
| Ashenreach: street, noon | 28.8 | 5.25 | 5.10 | 8.31 | 0.14 | 0.15 | 0.47 | 1.59 | 8.25 | 1.32 | 2.26 | 3.37 | 866 | 3677 | 36 / 770 |
| Ashenreach: street, midnight | 25.5 | 0.02 | 4.66 | 6.43 | 0.32 | 0.20 | 0.44 | 1.65 | 8.60 | 1.87 | 2.44 | 3.10 | 1300 | 3985 | 34 / 772 |
| Ashenreach: inside a home, noon | 26.0 | 4.60 | 2.92 | 7.78 | 0.07 | 0.19 | 0.96 | 1.59 | 8.20 | 1.74 | 0.47 | 4.64 | 907 | 1555 | 69 / 782 |
| Graymourne: square, noon | 35.0 | 6.33 | 7.24 | 10.18 | 0.17 | 0.13 | 2.17 | 1.77 | 8.26 | 1.57 | 1.61 | 5.46 | 1414 | 7557 | 129 / 661 |
| Graymourne: square, midnight | 32.7 | 0.03 | 6.10 | 6.99 | 0.19 | 0.25 | 3.05 | 1.75 | 8.27 | 2.20 | 2.29 | 4.48 | 1819 | 8998 | 133 / 665 |
| Graymourne: street, noon | 29.0 | 5.76 | 5.34 | 7.74 | 0.15 | 0.13 | 1.72 | 1.54 | 8.46 | 1.41 | 1.40 | 2.96 | 819 | 5072 | 21 / 674 |
| Graymourne: street, midnight | 25.2 | 0.02 | 5.00 | 6.13 | 0.16 | 0.20 | 1.66 | 1.60 | 8.39 | 1.96 | 1.40 | 2.73 | 981 | 4644 | 19 / 673 |
| Graymourne: inside a home, noon | 27.9 | 6.05 | 2.96 | 7.93 | 0.11 | 0.28 | 2.02 | 2.07 | 8.30 | 1.83 | 0.33 | 4.80 | 770 | 2082 | 43 / 676 |
| Vel Morrath: square, noon | 36.7 | 6.12 | 6.39 | 10.29 | 0.18 | 0.12 | 2.18 | 1.92 | 8.29 | 1.45 | 2.11 | 5.49 | 1326 | 7093 | 163 / 806 |
| Vel Morrath: square, midnight | 29.2 | 0.02 | 5.58 | 8.14 | 0.18 | 0.18 | 1.33 | 1.69 | 8.40 | 2.11 | 2.25 | 4.70 | 1584 | 6364 | 143 / 810 |
| Vel Morrath: street, noon | 28.7 | 5.59 | 3.37 | 7.87 | 0.12 | 0.16 | 0.53 | 1.68 | 8.59 | 1.40 | 1.44 | 3.47 | 843 | 3520 | 28 / 817 |
| Vel Morrath: street, midnight | 25.5 | 0.03 | 6.09 | 6.85 | 0.14 | 0.24 | 0.46 | 1.65 | 8.24 | 2.00 | 1.28 | 3.15 | 1936 | 3985 | 63 / 811 |
| Vel Morrath: inside a home, noon | 24.9 | 4.62 | 3.02 | 7.85 | 0.11 | 0.16 | 0.47 | 1.63 | 8.29 | 1.69 | 0.34 | 3.96 | 1160 | 1720 | 42 / 810 |
| Kethrys Spire: square, noon | 37.4 | 6.50 | 6.92 | 10.26 | 0.15 | 0.20 | 2.15 | 1.94 | 8.65 | 2.38 | 1.03 | 7.19 | 2497 | 9778 | 163 / 783 |
| Kethrys Spire: square, midnight | 30.2 | 0.02 | 5.58 | 8.50 | 0.15 | 0.24 | 1.86 | 1.97 | 8.45 | 3.53 | 1.46 | 5.68 | 2365 | 6637 | 119 / 791 |
| Kethrys Spire: street, noon | 29.7 | 4.95 | 4.90 | 9.33 | 0.17 | 0.13 | 0.52 | 1.61 | 8.30 | 1.50 | 1.30 | 5.09 | 856 | 4286 | 35 / 807 |
| Kethrys Spire: street, midnight | 26.2 | 0.02 | 4.70 | 6.92 | 0.17 | 0.20 | 0.43 | 1.67 | 8.44 | 1.94 | 2.43 | 3.94 | 1296 | 4552 | 39 / 806 |
| Kethrys Spire: inside a home, noon | 25.3 | 4.45 | 3.21 | 7.24 | 0.11 | 0.13 | 0.55 | 1.57 | 8.25 | 1.53 | 0.82 | 4.62 | 830 | 1232 | 37 / 822 |
| Heaven: square, noon | 34.8 | 5.85 | 6.21 | 10.18 | 1.40 | 2.02 | 2.12 | 1.76 | 8.30 | 1.28 | 2.55 | 4.24 | 1843 | 6203 | 89 / 557 |
| Heaven: square, midnight | 28.3 | 0.04 | 3.73 | 7.86 | 1.44 | 0.26 | 2.27 | 1.78 | 8.38 | 2.04 | 2.24 | 3.38 | 1972 | 3797 | 50 / 537 |
| Heaven: street, noon | 28.2 | 4.69 | 2.94 | 8.77 | 1.60 | 1.39 | 1.29 | 1.51 | 8.41 | 1.53 | 2.28 | 3.24 | 1357 | 3387 | 31 / 561 |
| Heaven: street, midnight | 27.5 | 0.03 | 5.39 | 8.85 | 1.37 | 0.20 | 1.51 | 1.57 | 8.34 | 2.14 | 1.55 | 2.81 | 1841 | 2490 | 28 / 539 |
| Heaven: inside a home, noon | 26.4 | 3.27 | 3.19 | 8.20 | 0.85 | 0.13 | 1.65 | 1.52 | 8.36 | 1.55 | 0.34 | 3.48 | 1186 | 1544 | 29 / 564 |
| grasslands | 27.6 | 4.16 | 5.22 | 10.75 | 0.23 | 0.00 | 0.11 | 1.63 | 8.32 | 0.55 | 4.34 | 2.30 | 695 | 671 | 1 / 274 |
| grasslands: running | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 715 | 602 | 1 / 299 |
| meadows | 26.8 | 6.81 | 4.01 | 10.73 | 0.17 | 0.00 | 0.16 | 1.66 | 8.35 | 0.62 | 1.30 | 2.57 | 749 | 1275 | 27 / 248 |
| meadows: running | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 706 | 1202 | 19 / 248 |
| farms | 26.1 | 3.72 | 3.47 | 9.99 | 0.23 | 0.00 | 0.25 | 1.71 | 8.49 | 0.54 | 4.24 | 3.07 | 814 | 1642 | 21 / 265 |
| farms: running | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 758 | 1470 | 22 / 265 |
| savannahs | 24.8 | 3.14 | 2.90 | 5.37 | 0.19 | 0.00 | 0.18 | 1.53 | 8.24 | 0.50 | 5.13 | 2.02 | 696 | 1111 | 8 / 188 |
| savannahs: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 666 | 1025 | 7 / 188 |
| hills | 26.2 | 4.62 | 4.39 | 11.03 | 0.17 | 0.00 | 0.14 | 1.61 | 8.31 | 0.60 | 3.52 | 2.04 | 638 | 1328 | 10 / 197 |
| hills: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 594 | 778 | 4 / 197 |
| mountains | 21.6 | 2.67 | 3.56 | 5.13 | 0.15 | 0.14 | 0.06 | 1.52 | 8.35 | 0.50 | 2.63 | 1.73 | 392 | 436 | 1 / 97 |
| mountains: running | 22.9 | - | - | - | - | - | - | - | - | - | - | - | 395 | 548 | 1 / 97 |
| tundras | 27.3 | 3.82 | 5.30 | 7.57 | 0.17 | 0.00 | 1.49 | 1.62 | 8.27 | 0.50 | 3.89 | 2.06 | 794 | 5170 | 31 / 201 |
| tundras: running | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 867 | 4984 | 34 / 215 |
| plains | 26.5 | 3.73 | 3.63 | 6.43 | 0.24 | 0.14 | 0.34 | 1.60 | 8.29 | 0.50 | 4.89 | 2.96 | 887 | 1307 | 34 / 409 |
| plains: running | 22.2 | - | - | - | - | - | - | - | - | - | - | - | 777 | 494 | 13 / 409 |
| pine forests | 26.4 | 5.81 | 5.33 | 7.27 | 0.12 | 0.12 | 0.14 | 1.62 | 8.28 | 0.56 | 1.45 | 2.24 | 698 | 486 | 4 / 282 |
| pine forests: running | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 657 | 504 | 4 / 282 |
| temperate autumn forests | 29.6 | 8.10 | 4.96 | 10.50 | 1.08 | 0.02 | 0.55 | 1.64 | 8.68 | 1.54 | 0.71 | 2.52 | 575 | 634 | 4 / 244 |
| temperate autumn forests: running | 29.4 | - | - | - | - | - | - | - | - | - | - | - | 700 | 556 | 3 / 299 |
| marshes | 25.2 | 3.74 | 3.33 | 8.37 | 0.20 | 0.00 | 0.31 | 1.58 | 8.28 | 0.54 | 4.22 | 2.09 | 791 | 1019 | 1 / 154 |
| marshes: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 809 | 825 | 1 / 160 |
| wetlands | 28.9 | 6.45 | 3.92 | 7.61 | 0.18 | 0.01 | 0.17 | 1.58 | 8.30 | 1.26 | 3.98 | 2.12 | 726 | 886 | 3 / 226 |
| wetlands: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 700 | 842 | 4 / 226 |
| mountains and peaks | 22.2 | 3.00 | 3.30 | 7.21 | 0.08 | 0.01 | 0.09 | 1.62 | 8.38 | 1.37 | 0.81 | 2.19 | 453 | 1054 | 3 / 98 |
| mountains and peaks: running | 22.0 | - | - | - | - | - | - | - | - | - | - | - | 387 | 671 | 2 / 98 |
| volcanoes | 20.6 | 2.86 | 2.66 | 5.58 | 0.08 | 0.00 | 0.73 | 1.57 | 8.12 | 0.51 | 0.73 | 2.67 | 589 | 733 | 9 / 658 |
| volcanoes: running | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 609 | 707 | 11 / 668 |
| coastal regions | 26.5 | 4.32 | 3.89 | 6.52 | 0.27 | 0.00 | 0.16 | 1.51 | 8.16 | 0.49 | 5.32 | 2.04 | 755 | 3025 | 37 / 130 |
| coastal regions: running | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 721 | 3121 | 38 / 130 |
| arctic regions | 23.7 | 2.63 | 2.39 | 6.79 | 0.19 | 0.00 | 2.04 | 1.49 | 8.33 | 0.48 | 3.93 | 1.92 | 579 | 891 | 1 / 174 |
| arctic regions: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 605 | 2588 | 5 / 174 |
| canyons | 23.6 | 3.39 | 3.37 | 5.66 | 0.17 | 0.16 | 0.20 | 1.52 | 8.23 | 0.50 | 3.22 | 2.02 | 892 | 1601 | 30 / 428 |
| canyons: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 859 | 1354 | 27 / 428 |
| mesas | 24.2 | 3.02 | 3.13 | 6.86 | 0.19 | 0.00 | 0.18 | 1.62 | 8.24 | 0.49 | 4.31 | 2.19 | 712 | 1089 | 17 / 360 |
| mesas: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 652 | 959 | 14 / 388 |
| canyon networks | 20.3 | 2.32 | 2.77 | 5.50 | 0.12 | 0.17 | 0.16 | 1.55 | 8.22 | 0.54 | 1.57 | 1.97 | 572 | 438 | 1 / 277 |
| cold steppes | 25.1 | 4.44 | 3.81 | 7.36 | 0.18 | 0.00 | 0.16 | 1.62 | 8.41 | 0.52 | 3.97 | 1.95 | 628 | 684 | 1 / 194 |
| cold steppes: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 681 | 1428 | 9 / 194 |
| highland moorland | 25.4 | 3.36 | 4.52 | 8.85 | 0.24 | 0.00 | 0.46 | 1.56 | 8.30 | 0.53 | 3.67 | 2.25 | 694 | 1730 | 6 / 233 |
| highland moorland: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 683 | 1554 | 6 / 244 |
| boreal pine forest | 27.5 | 5.68 | 5.14 | 7.96 | 0.13 | 0.12 | 0.63 | 1.60 | 8.29 | 0.56 | 2.09 | 2.25 | 666 | 551 | 3 / 299 |
| boreal pine forest: running | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 659 | 653 | 3 / 299 |
| temperate aspen | 24.5 | 3.98 | 3.73 | 6.94 | 0.23 | 0.15 | 0.15 | 1.64 | 8.30 | 0.54 | 2.25 | 2.47 | 637 | 679 | 14 / 234 |
| temperate aspen: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 608 | 672 | 13 / 234 |
| volcanic tundra | 25.6 | 3.18 | 3.31 | 5.24 | 0.19 | 0.13 | 1.14 | 1.70 | 8.22 | 0.49 | 4.32 | 2.21 | 844 | 4503 | 27 / 280 |
| volcanic tundra: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 717 | 3313 | 21 / 280 |
| burned plain | 24.5 | 2.78 | 2.90 | 5.55 | 0.19 | 0.14 | 0.14 | 1.52 | 8.24 | 0.47 | 5.22 | 2.12 | 649 | 907 | 3 / 210 |
| burned plain: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 616 | 831 | 6 / 210 |
| geothermal caldera | 26.8 | 2.73 | 4.02 | 5.57 | 0.26 | 0.11 | 1.89 | 1.53 | 8.27 | 0.48 | 4.78 | 1.97 | 772 | 6062 | 20 / 287 |
| geothermal caldera: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 845 | 7541 | 25 / 302 |
| glacial | 35.9 | 5.69 | 7.26 | 11.30 | 0.17 | 0.19 | 3.29 | 1.71 | 8.24 | 1.63 | 1.37 | 6.80 | 1501 | 7662 | 127 / 747 |
| glacial: running | 32.3 | - | - | - | - | - | - | - | - | - | - | - | 906 | 2705 | 64 / 797 |
| taigas | 26.5 | 5.78 | 4.88 | 8.14 | 0.13 | 0.13 | 0.41 | 1.62 | 8.25 | 0.52 | 1.39 | 1.94 | 608 | 1289 | 6 / 184 |
| taigas: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 623 | 1294 | 7 / 204 |
| rocky coastal | 20.1 | 2.89 | 3.75 | 6.03 | 0.09 | 0.00 | 0.06 | 1.51 | 8.21 | 0.53 | 0.71 | 1.77 | 451 | 1100 | 7 / 204 |
| rocky coastal: running | 20.5 | - | - | - | - | - | - | - | - | - | - | - | 439 | 1061 | 7 / 204 |
| mistward_castle: first hall | 21.1 | 0.02 | 2.17 | 7.56 | 0.05 | 0.30 | 0.15 | 1.78 | 8.17 | 3.77 | 0.23 | 2.37 | 378 | 112 | 2 / 31 |
| heaven_fortress: first hall | 21.0 | 0.02 | 2.16 | 8.57 | 0.05 | 0.27 | 0.33 | 1.70 | 8.41 | 3.24 | 0.22 | 2.29 | 240 | 99 | 2 / 31 |

### 3840x2160 (Development, crowd Low)

Measured 2026-12-09 12:04 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_who_crowd_low_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.1 | 37.9 | 39.1 | 21.0 | 34.4 | 13.4 | 32.9 | 437 | 0.0, -0.1 | farms | +0 % |
| Ashenreach: square, noon | 28.2 | 40.3 | 47.3 | 27.0 | 35.2 | 17.8 | 33.6 | 423 | 35.0, -0.1 | burned plain | -2 % |
| Graymourne: square, noon | 25.7 | 42.3 | 43.5 | 20.7 | 38.9 | 14.0 | 37.6 | 385 | 99.0, -0.0 | coastal regions | -8 % |
| Vel Morrath: square, noon | 27.8 | 39.4 | 39.9 | 19.9 | 35.9 | 14.9 | 34.5 | 418 | 27.5, 37.6 | mountains | -2 % |
| Kethrys Spire: square, noon | 26.2 | 41.8 | 45.4 | 28.5 | 38.1 | 17.5 | 36.2 | 393 | 76.3, -35.0 | glacial | -2 % |
| Heaven: square, noon | 29.4 | 38.8 | 41.0 | 13.9 | 34.0 | 12.1 | 32.5 | 442 | 57.1, -55.5 | volcanoes | +5 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 21.0 | 34.4 | 13.4 | 32.9 | 41 | 34 | 81 | 16 | 31 | 61 | 7.53 | 5 | 70 | 54-88 | 11 |
| Ashenreach: square, noon | 27.0 | 35.2 | 17.8 | 33.6 | 56 | 39 | 93 | 16 | 35 | 67 | 7.62 | 7 | 78 | 66-93 | 10 |
| Graymourne: square, noon | 20.7 | 38.9 | 14.0 | 37.6 | 36 | 30 | 76 | 16 | 30 | 55 | 6.48 | 6 | 61 | 48-79 | 11 |
| Vel Morrath: square, noon | 19.9 | 35.9 | 14.9 | 34.5 | 41 | 32 | 76 | 16 | 27 | 53 | 5.98 | 7 | 58 | 43-79 | 12 |
| Kethrys Spire: square, noon | 28.5 | 38.1 | 17.5 | 36.2 | 51 | 36 | 82 | 16 | 40 | 69 | 8.08 | 6 | 75 | 62-93 | 12 |
| Heaven: square, noon | 13.9 | 34.0 | 12.1 | 32.5 | 32 | 29 | 73 | 18 | 18 | 41 | 4.70 | 7 | 45 | 29-71 | 14 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.55 | 0.28 | 0.66 | 0.21 | 0.04 | 0.00 | 0.06 | 0.09 | 0.23 | 0.00 | 0.00 | 0.13 |
| Ashenreach: square, noon | 1.78 | 0.29 | 0.73 | 0.28 | 0.04 | 0.00 | 0.10 | 0.10 | 0.35 | 0.00 | 0.00 | 0.17 |
| Graymourne: square, noon | 1.68 | 0.26 | 0.67 | 0.26 | 0.05 | 0.00 | 0.08 | 0.13 | 0.27 | 0.00 | 0.00 | 0.10 |
| Vel Morrath: square, noon | 1.56 | 0.25 | 0.64 | 0.25 | 0.04 | 0.00 | 0.06 | 0.11 | 0.50 | 0.00 | 0.00 | 0.12 |
| Kethrys Spire: square, noon | 1.94 | 0.30 | 0.82 | 0.36 | 0.04 | 0.00 | 0.10 | 0.11 | 0.55 | 0.00 | 0.00 | 0.16 |
| Heaven: square, noon | 2.11 | 0.94 | 0.38 | 0.05 | 0.04 | 0.00 | 0.04 | 0.11 | 0.54 | 0.20 | 0.00 | 0.11 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 32.9 | 6.66 | 7.08 | 9.82 | 0.15 | 0.12 | 0.99 | 1.62 | 8.48 | 1.57 | 1.41 | 4.53 | 1483 | 6119 | 109 / 656 |
| Ashenreach: square, noon | 33.6 | 7.12 | 10.29 | 9.33 | 0.17 | 0.15 | 2.14 | 1.72 | 8.23 | 1.75 | 1.74 | 5.02 | 1576 | 7000 | 138 / 672 |
| Graymourne: square, noon | 37.6 | 5.28 | 8.83 | 8.66 | 0.20 | 0.28 | 2.52 | 1.64 | 8.23 | 1.55 | 2.29 | 4.82 | 1753 | 11817 | 167 / 601 |
| Vel Morrath: square, noon | 34.5 | 6.62 | 6.20 | 9.84 | 0.14 | 0.13 | 1.67 | 1.66 | 8.24 | 1.42 | 2.75 | 5.10 | 1247 | 6237 | 154 / 737 |
| Kethrys Spire: square, noon | 36.2 | 6.12 | 7.32 | 9.39 | 0.20 | 0.18 | 1.83 | 1.73 | 8.24 | 2.49 | 1.25 | 6.75 | 2390 | 8115 | 147 / 747 |
| Heaven: square, noon | 32.5 | 4.31 | 4.97 | 9.62 | 1.50 | 1.45 | 2.05 | 1.54 | 8.33 | 1.27 | 2.16 | 4.14 | 1865 | 6440 | 88 / 509 |

### 3840x2160 (Development, crowd High)

Measured 2026-12-09 12:10 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_who_crowd_high_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 26.5 | 42.6 | 46.8 | 24.4 | 37.7 | 17.1 | 36.2 | 399 | 0.0, -0.1 | farms | -6 % |
| Ashenreach: square, noon | 27.3 | 40.7 | 43.5 | 26.8 | 36.5 | 19.1 | 35.2 | 411 | 35.0, -0.1 | burned plain | +5 % |
| Graymourne: square, noon | 26.7 | 41.3 | 64.7 | 21.3 | 37.4 | 15.7 | 35.7 | 400 | 99.0, -0.0 | coastal regions | -1 % |
| Vel Morrath: square, noon | 26.8 | 42.0 | 47.5 | 21.5 | 37.3 | 16.7 | 35.7 | 403 | 27.5, 37.6 | mountains | +1 % |
| Kethrys Spire: square, noon | 23.7 | 47.6 | 52.0 | 32.7 | 42.1 | 20.9 | 40.0 | 356 | 76.3, -35.0 | glacial | -3 % |
| Heaven: square, noon | 28.1 | 40.1 | 42.8 | 16.3 | 35.5 | 14.8 | 33.9 | 422 | 57.1, -55.5 | volcanoes | +8 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 24.4 | 37.7 | 17.1 | 36.2 | 45 | 34 | 85 | 17 | 33 | 63 | 7.59 | 6 | 71 | 56-89 | 12 |
| Ashenreach: square, noon | 26.8 | 36.5 | 19.1 | 35.2 | 56 | 37 | 88 | 17 | 35 | 68 | 7.85 | 7 | 76 | 62-92 | 10 |
| Graymourne: square, noon | 21.3 | 37.4 | 15.7 | 35.7 | 38 | 31 | 81 | 17 | 30 | 58 | 6.73 | 6 | 64 | 48-83 | 12 |
| Vel Morrath: square, noon | 21.5 | 37.3 | 16.7 | 35.7 | 43 | 32 | 78 | 17 | 28 | 55 | 6.37 | 7 | 60 | 45-81 | 13 |
| Kethrys Spire: square, noon | 32.7 | 42.1 | 20.9 | 40.0 | 53 | 37 | 83 | 17 | 38 | 70 | 8.22 | 6 | 79 | 66-94 | 10 |
| Heaven: square, noon | 16.3 | 35.6 | 14.8 | 33.9 | 34 | 33 | 75 | 18 | 21 | 46 | 5.27 | 7 | 54 | 38-76 | 13 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.98 | 0.29 | 0.82 | 0.22 | 0.09 | 0.00 | 0.07 | 0.11 | 0.30 | 0.00 | 0.00 | 0.32 |
| Ashenreach: square, noon | 1.91 | 0.28 | 0.86 | 0.21 | 0.06 | 0.00 | 0.10 | 0.12 | 0.37 | 0.00 | 0.00 | 0.15 |
| Graymourne: square, noon | 2.06 | 0.26 | 0.84 | 0.23 | 0.09 | 0.00 | 0.07 | 0.14 | 0.32 | 0.00 | 0.00 | 0.28 |
| Vel Morrath: square, noon | 1.97 | 0.27 | 0.80 | 0.21 | 0.08 | 0.00 | 0.07 | 0.13 | 0.59 | 0.00 | 0.00 | 0.28 |
| Kethrys Spire: square, noon | 2.38 | 0.33 | 1.01 | 0.32 | 0.08 | 0.00 | 0.15 | 0.15 | 0.68 | 0.00 | 0.00 | 0.26 |
| Heaven: square, noon | 2.59 | 1.10 | 0.55 | 0.06 | 0.06 | 0.00 | 0.07 | 0.11 | 0.56 | 0.22 | 0.00 | 0.18 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 36.2 | 6.47 | 7.55 | 10.03 | 0.17 | 0.15 | 2.19 | 1.72 | 8.22 | 1.57 | 1.83 | 5.35 | 1859 | 9288 | 148 / 788 |
| Ashenreach: square, noon | 35.2 | 6.23 | 6.41 | 10.09 | 0.20 | 0.15 | 2.48 | 1.75 | 8.23 | 1.63 | 1.77 | 5.60 | 1643 | 8060 | 152 / 771 |
| Graymourne: square, noon | 35.7 | 6.30 | 7.47 | 9.74 | 0.16 | 0.12 | 2.43 | 1.82 | 8.21 | 1.53 | 1.44 | 5.17 | 1451 | 8615 | 126 / 721 |
| Vel Morrath: square, noon | 35.7 | 6.27 | 6.40 | 8.42 | 0.20 | 0.12 | 2.14 | 1.69 | 8.24 | 1.44 | 2.77 | 5.59 | 1323 | 7172 | 160 / 874 |
| Kethrys Spire: square, noon | 40.0 | 7.48 | 7.98 | 12.13 | 0.17 | 0.19 | 2.46 | 1.81 | 8.29 | 2.52 | 1.31 | 7.72 | 2670 | 12128 | 195 / 849 |
| Heaven: square, noon | 33.9 | 5.07 | 5.37 | 9.34 | 1.40 | 1.43 | 2.46 | 1.66 | 8.32 | 1.27 | 2.02 | 4.17 | 2019 | 7053 | 102 / 598 |

### 3840x2160 (Development, crowd Medium, hidden: crowd)

Measured 2026-12-09 12:15 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_who_no_crowd_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.5 | 35.3 | 36.1 | 15.7 | 31.7 | 10.5 | 30.3 | 474 | 0.0, -0.1 | farms | +1 % |
| Ashenreach: square, noon | 30.7 | 35.7 | 37.0 | 18.0 | 32.5 | 12.6 | 31.1 | 461 | 35.0, -0.1 | burned plain | +2 % |
| Graymourne: square, noon | 30.9 | 35.7 | 36.7 | 16.6 | 32.3 | 11.6 | 30.9 | 465 | 99.0, -0.0 | coastal regions | +6 % |
| Vel Morrath: square, noon | 30.1 | 36.7 | 37.9 | 16.0 | 33.2 | 12.8 | 31.8 | 452 | 27.5, 37.6 | mountains | +2 % |
| Kethrys Spire: square, noon | 29.2 | 37.7 | 38.7 | 21.5 | 34.3 | 13.6 | 32.8 | 438 | 76.3, -35.0 | glacial | +6 % |
| Heaven: square, noon | 31.6 | 36.1 | 37.8 | 12.4 | 31.7 | 10.7 | 30.2 | 474 | 57.1, -55.5 | volcanoes | +12 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 15.7 | 31.7 | 10.5 | 30.3 | 35 | 32 | 73 | 16 | 28 | 54 | 6.11 | 6 | 58 | 42-78 | 12 |
| Ashenreach: square, noon | 18.0 | 32.5 | 12.6 | 31.1 | 46 | 32 | 82 | 16 | 27 | 54 | 6.04 | 8 | 59 | 41-81 | 13 |
| Graymourne: square, noon | 16.6 | 32.3 | 11.6 | 30.9 | 34 | 31 | 79 | 16 | 27 | 53 | 5.91 | 6 | 61 | 47-78 | 10 |
| Vel Morrath: square, noon | 16.0 | 33.2 | 12.8 | 31.8 | 36 | 33 | 84 | 16 | 24 | 48 | 5.43 | 7 | 56 | 39-77 | 13 |
| Kethrys Spire: square, noon | 21.5 | 34.3 | 13.6 | 32.8 | 46 | 34 | 85 | 16 | 33 | 61 | 7.04 | 7 | 66 | 50-86 | 13 |
| Heaven: square, noon | 12.4 | 31.7 | 10.7 | 30.2 | 30 | 30 | 71 | 18 | 19 | 43 | 4.87 | 6 | 46 | 31-71 | 13 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 0.72 | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | 0.06 | 0.09 | 0.18 | 0.00 | 0.00 | 0.00 |
| Ashenreach: square, noon | 0.82 | 0.26 | 0.00 | 0.00 | 0.00 | 0.00 | 0.08 | 0.10 | 0.25 | 0.00 | 0.00 | 0.00 |
| Graymourne: square, noon | 0.83 | 0.23 | 0.00 | 0.00 | 0.00 | 0.00 | 0.07 | 0.12 | 0.26 | 0.00 | 0.00 | 0.00 |
| Vel Morrath: square, noon | 0.79 | 0.24 | 0.00 | 0.00 | 0.00 | 0.00 | 0.06 | 0.11 | 0.40 | 0.00 | 0.00 | 0.00 |
| Kethrys Spire: square, noon | 0.96 | 0.29 | 0.00 | 0.00 | 0.00 | 0.00 | 0.08 | 0.10 | 0.39 | 0.00 | 0.00 | 0.00 |
| Heaven: square, noon | 1.54 | 0.84 | 0.00 | 0.00 | 0.00 | 0.00 | 0.04 | 0.10 | 0.41 | 0.23 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.3 | 5.20 | 6.35 | 8.65 | 0.11 | 0.12 | 0.66 | 1.73 | 8.23 | 1.54 | 1.43 | 3.74 | 1165 | 2404 | 57 / 478 |
| Ashenreach: square, noon | 31.1 | 5.45 | 5.63 | 8.74 | 0.19 | 0.17 | 1.06 | 1.58 | 8.24 | 1.52 | 1.80 | 4.22 | 1217 | 3414 | 88 / 523 |
| Graymourne: square, noon | 30.9 | 6.06 | 5.86 | 8.21 | 0.17 | 0.12 | 1.47 | 1.55 | 8.24 | 1.47 | 1.44 | 4.17 | 1050 | 3796 | 85 / 437 |
| Vel Morrath: square, noon | 31.8 | 5.84 | 4.98 | 8.57 | 0.19 | 0.12 | 1.03 | 1.60 | 8.25 | 1.43 | 2.87 | 4.42 | 992 | 3478 | 104 / 543 |
| Kethrys Spire: square, noon | 32.8 | 5.62 | 5.26 | 8.87 | 0.22 | 0.17 | 0.82 | 1.67 | 8.23 | 2.48 | 1.21 | 6.35 | 2020 | 4471 | 79 / 557 |
| Heaven: square, noon | 30.2 | 4.18 | 3.94 | 7.66 | 1.36 | 1.42 | 1.76 | 1.53 | 8.41 | 1.25 | 1.99 | 3.56 | 1588 | 3617 | 62 / 390 |

### 3840x2160 (Development, crowd Medium, hidden: townsfolk, workers)

Measured 2026-12-09 12:21 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_who_no_people_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.8 | 37.2 | 39.5 | 19.6 | 33.5 | 12.9 | 32.0 | 447 | 0.0, -0.1 | farms | -2 % |
| Ashenreach: square, noon | 32.4 | 34.7 | 36.7 | 15.6 | 30.8 | 12.1 | 29.5 | 487 | 35.0, -0.1 | burned plain | +12 % |
| Graymourne: square, noon | 30.5 | 37.0 | 40.1 | 11.8 | 32.7 | 11.7 | 31.3 | 458 | 99.0, -0.0 | coastal regions | +3 % |
| Vel Morrath: square, noon | 29.7 | 37.6 | 38.5 | 15.7 | 33.7 | 13.0 | 32.3 | 446 | 27.5, 37.6 | mountains | -1 % |
| Kethrys Spire: square, noon | 27.3 | 40.9 | 43.4 | 25.7 | 36.5 | 16.4 | 34.8 | 410 | 76.3, -35.0 | glacial | -5 % |
| Heaven: square, noon | 33.3 | 35.8 | 39.2 | 12.5 | 30.0 | 10.1 | 28.1 | 501 | 57.1, -55.5 | volcanoes | +15 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 19.6 | 33.6 | 12.9 | 32.0 | 42 | 36 | 81 | 16 | 32 | 58 | 6.85 | 6 | 68 | 54-83 | 10 |
| Ashenreach: square, noon | 15.6 | 30.7 | 12.1 | 29.5 | 50 | 37 | 89 | 16 | 27 | 53 | 6.27 | 8 | 61 | 44-82 | 13 |
| Graymourne: square, noon | 11.8 | 32.7 | 11.7 | 31.3 | 29 | 35 | 79 | 16 | 23 | 46 | 5.30 | 5 | 52 | 36-73 | 13 |
| Vel Morrath: square, noon | 15.7 | 33.7 | 13.0 | 32.3 | 38 | 34 | 86 | 16 | 24 | 51 | 5.61 | 7 | 57 | 38-80 | 15 |
| Kethrys Spire: square, noon | 25.7 | 36.5 | 16.4 | 34.8 | 49 | 41 | 87 | 16 | 38 | 65 | 7.95 | 6 | 77 | 63-92 | 10 |
| Heaven: square, noon | 12.5 | 30.0 | 10.1 | 28.0 | 29 | 38 | 72 | 18 | 19 | 46 | 5.06 | 6 | 55 | 46-78 | 9 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.89 | 0.26 | 0.68 | 0.18 | 0.06 | 0.00 | 0.06 | 0.10 | 0.00 | 0.00 | 0.00 | 0.29 |
| Ashenreach: square, noon | 1.80 | 0.26 | 0.73 | 0.24 | 0.05 | 0.00 | 0.07 | 0.09 | 0.00 | 0.00 | 0.00 | 0.14 |
| Graymourne: square, noon | 1.76 | 0.23 | 0.68 | 0.20 | 0.05 | 0.00 | 0.08 | 0.11 | 0.00 | 0.00 | 0.00 | 0.16 |
| Vel Morrath: square, noon | 1.81 | 0.24 | 0.62 | 0.16 | 0.05 | 0.00 | 0.07 | 0.10 | 0.00 | 0.00 | 0.00 | 0.18 |
| Kethrys Spire: square, noon | 2.44 | 0.32 | 0.95 | 0.34 | 0.06 | 0.00 | 0.08 | 0.12 | 0.00 | 0.00 | 0.00 | 0.26 |
| Heaven: square, noon | 2.51 | 0.95 | 0.48 | 0.05 | 0.04 | 0.00 | 0.07 | 0.10 | 0.00 | 0.27 | 0.00 | 0.13 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 32.0 | 6.47 | 6.60 | 9.44 | 0.17 | 0.14 | 1.04 | 1.92 | 8.25 | 1.51 | 1.61 | 4.47 | 1616 | 7119 | 89 / 748 |
| Ashenreach: square, noon | 29.5 | 5.23 | 5.07 | 8.74 | 0.15 | 0.23 | 0.40 | 1.65 | 8.26 | 1.73 | 1.30 | 3.91 | 1146 | 3461 | 32 / 725 |
| Graymourne: square, noon | 31.3 | 5.72 | 6.30 | 8.65 | 0.17 | 0.12 | 1.13 | 1.66 | 8.34 | 1.49 | 1.38 | 4.11 | 1089 | 4733 | 56 / 663 |
| Vel Morrath: square, noon | 32.3 | 5.80 | 6.35 | 8.77 | 0.19 | 0.14 | 0.84 | 1.70 | 8.25 | 1.46 | 2.82 | 4.31 | 1232 | 6507 | 96 / 816 |
| Kethrys Spire: square, noon | 34.8 | 6.10 | 6.34 | 9.58 | 0.16 | 0.20 | 0.71 | 1.93 | 8.39 | 1.84 | 1.14 | 5.92 | 2334 | 8356 | 105 / 805 |
| Heaven: square, noon | 28.0 | 5.80 | 4.53 | 8.51 | 1.32 | 1.38 | 0.88 | 1.82 | 8.31 | 1.41 | 1.90 | 3.10 | 1471 | 3160 | 22 / 550 |

### 3840x2160 (Development, crowd Medium, hidden: anim)

Measured 2026-12-09 12:27 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_who_anim_frozen_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 30.2 | 37.9 | 43.3 | 17.1 | 33.0 | 10.5 | 31.6 | 454 | 0.0, -0.1 | farms | -3 % |
| Ashenreach: square, noon | 30.2 | 37.5 | 55.1 | 17.5 | 33.0 | 11.6 | 31.4 | 453 | 35.0, -0.1 | burned plain | +2 % |
| Graymourne: square, noon | 29.4 | 38.0 | 45.4 | 14.7 | 34.0 | 9.5 | 32.5 | 441 | 99.0, 0.0 | coastal regions | -2 % |
| Vel Morrath: square, noon | 30.9 | 36.2 | 37.3 | 14.8 | 32.4 | 9.8 | 31.1 | 463 | 27.5, 37.6 | mountains | +3 % |
| Kethrys Spire: square, noon | 27.7 | 42.1 | 57.5 | 22.9 | 36.0 | 11.8 | 34.3 | 416 | 76.3, -35.0 | glacial | -3 % |
| Heaven: square, noon | 29.8 | 39.3 | 42.9 | 12.2 | 33.6 | 8.8 | 31.9 | 447 | 57.1, -55.5 | volcanoes | +6 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 17.1 | 33.0 | 10.5 | 31.6 | 41 | 39 | 82 | 16 | 29 | 56 | 6.86 | 6 | 75 | 64-88 | 7 |
| Ashenreach: square, noon | 17.5 | 33.0 | 11.6 | 31.4 | 47 | 36 | 75 | 16 | 29 | 54 | 6.37 | 7 | 63 | 48-82 | 11 |
| Graymourne: square, noon | 14.7 | 34.0 | 9.5 | 32.5 | 30 | 34 | 70 | 16 | 26 | 50 | 5.66 | 5 | 57 | 45-71 | 8 |
| Vel Morrath: square, noon | 14.8 | 32.4 | 9.8 | 31.1 | 38 | 36 | 75 | 16 | 24 | 50 | 5.62 | 7 | 53 | 39-73 | 11 |
| Kethrys Spire: square, noon | 22.9 | 36.0 | 11.8 | 34.3 | 47 | 37 | 76 | 16 | 36 | 63 | 7.39 | 6 | 70 | 56-86 | 10 |
| Heaven: square, noon | 12.1 | 33.6 | 8.7 | 31.8 | 27 | 30 | 63 | 18 | 18 | 40 | 4.57 | 6 | 48 | 39-63 | 8 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 2.11 | 0.28 | 0.93 | 0.32 | 0.08 | 0.00 | 0.08 | 0.10 | 0.31 | 0.00 | 0.00 | 0.28 |
| Ashenreach: square, noon | 2.12 | 0.26 | 0.95 | 0.36 | 0.05 | 0.00 | 0.10 | 0.11 | 0.39 | 0.00 | 0.00 | 0.18 |
| Graymourne: square, noon | 1.98 | 0.24 | 0.79 | 0.23 | 0.06 | 0.00 | 0.07 | 0.12 | 0.33 | 0.00 | 0.00 | 0.26 |
| Vel Morrath: square, noon | 1.83 | 0.24 | 0.69 | 0.14 | 0.06 | 0.00 | 0.06 | 0.11 | 0.61 | 0.00 | 0.00 | 0.25 |
| Kethrys Spire: square, noon | 2.24 | 0.30 | 0.92 | 0.41 | 0.06 | 0.00 | 0.10 | 0.11 | 0.56 | 0.00 | 0.00 | 0.27 |
| Heaven: square, noon | 2.34 | 0.96 | 0.44 | 0.04 | 0.05 | 0.00 | 0.06 | 0.11 | 0.58 | 0.25 | 0.00 | 0.15 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.6 | 6.73 | 7.23 | 8.63 | 0.17 | 0.13 | 0.37 | 1.80 | 8.49 | 1.53 | 1.79 | 3.33 | 1686 | 8072 | 143 / 736 |
| Ashenreach: square, noon | 31.4 | 5.88 | 6.43 | 7.77 | 0.19 | 0.15 | 0.35 | 1.77 | 8.22 | 1.65 | 1.93 | 3.18 | 1658 | 7776 | 150 / 727 |
| Graymourne: square, noon | 32.5 | 6.32 | 8.36 | 7.98 | 0.16 | 0.12 | 0.50 | 1.66 | 8.24 | 1.50 | 1.41 | 2.96 | 1377 | 7809 | 121 / 662 |
| Vel Morrath: square, noon | 31.1 | 5.86 | 6.36 | 8.39 | 0.19 | 0.12 | 0.27 | 1.65 | 8.21 | 1.43 | 2.84 | 3.23 | 1290 | 6878 | 155 / 807 |
| Kethrys Spire: square, noon | 34.3 | 6.11 | 7.34 | 9.13 | 0.15 | 0.15 | 0.31 | 1.78 | 8.21 | 2.37 | 1.15 | 4.96 | 2438 | 9544 | 171 / 802 |
| Heaven: square, noon | 31.8 | 6.85 | 6.58 | 10.23 | 1.28 | 1.42 | 0.52 | 1.85 | 8.59 | 1.24 | 1.99 | 2.74 | 1898 | 6587 | 95 / 556 |

### 3840x2160 (Development, crowd Medium, traced)

Measured 2026-12-09 12:32 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST25_after_trace_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.0 | 42.7 | 46.1 | 26.2 | 37.0 | 17.2 | 35.4 | 406 | 0.0, -0.1 | farms | -5 % |
| Graymourne: square, noon | 26.1 | 43.0 | 47.6 | 24.6 | 38.2 | 18.3 | 36.6 | 392 | 99.0, -0.0 | coastal regions | -5 % |
| Heaven: square, noon | 28.2 | 40.4 | 43.8 | 16.8 | 35.4 | 15.2 | 33.6 | 424 | 57.1, -55.5 | volcanoes | +13 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 26.2 | 37.0 | 17.2 | 35.4 | 50 | 38 | 86 | 16 | 33 | 61 | 8.19 | 6 | 85 | 79-92 | 4 |
| Graymourne: square, noon | 24.6 | 38.2 | 18.3 | 36.6 | 42 | 35 | 86 | 16 | 34 | 62 | 7.19 | 6 | 81 | 73-88 | 4 |
| Heaven: square, noon | 16.8 | 35.4 | 15.2 | 33.6 | 38 | 33 | 84 | 18 | 21 | 48 | 5.42 | 7 | 64 | 55-76 | 7 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.95 | 0.30 | 0.75 | 0.19 | 0.08 | 0.00 | 0.08 | 0.13 | 0.31 | 0.00 | 0.00 | 0.31 |
| Graymourne: square, noon | 2.08 | 0.29 | 0.76 | 0.20 | 0.07 | 0.00 | 0.09 | 0.16 | 0.32 | 0.00 | 0.00 | 0.30 |
| Heaven: square, noon | 2.53 | 1.08 | 0.52 | 0.05 | 0.05 | 0.00 | 0.05 | 0.12 | 0.65 | 0.23 | 0.00 | 0.17 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 35.4 | 6.90 | 7.32 | 9.82 | 0.17 | 0.13 | 2.03 | 1.78 | 8.23 | 1.56 | 1.78 | 4.84 | 1706 | 8656 | 151 / 739 |
| Graymourne: square, noon | 36.6 | 7.38 | 8.37 | 10.55 | 0.18 | 0.28 | 3.81 | 1.68 | 8.24 | 1.64 | 1.63 | 5.38 | 1512 | 9151 | 142 / 663 |
| Heaven: square, noon | 33.6 | 4.76 | 5.45 | 9.29 | 1.26 | 1.78 | 2.31 | 1.67 | 8.30 | 1.26 | 2.15 | 4.05 | 1902 | 6739 | 97 / 554 |

### 3840x2160: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 19.2 | 31.0 | 14.4 | - | - | - | - | - | 0.59 | 0.85 |
| Brokenspire: square, noon | Development, crowd Medium | 27.1 | 34.3 | 25.1 | 5.88 | 6.78 | 1.82 | 0.13 | 0.16 | 0.29 | 0.76 |
| Brokenspire: square, noon | Development, crowd Low | 29.1 | 32.9 | 21.0 | 6.66 | 7.08 | 0.99 | 0.12 | 0.15 | 0.23 | 0.66 |
| Brokenspire: square, noon | Development, crowd High | 26.5 | 36.2 | 24.4 | 6.47 | 7.55 | 2.19 | 0.15 | 0.17 | 0.30 | 0.82 |
| Brokenspire: square, noon | Development, crowd Medium, hidden: crowd | 31.5 | 30.3 | 15.7 | 5.20 | 6.35 | 0.66 | 0.12 | 0.11 | 0.18 | 0.00 |
| Brokenspire: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 29.8 | 32.0 | 19.6 | 6.47 | 6.60 | 1.04 | 0.14 | 0.17 | 0.00 | 0.68 |
| Brokenspire: square, noon | Development, crowd Medium, hidden: anim | 30.2 | 31.6 | 17.1 | 6.73 | 7.23 | 0.37 | 0.13 | 0.17 | 0.31 | 0.93 |
| Brokenspire: square, noon | Development, crowd Medium, traced | 27.0 | 35.4 | 26.2 | 6.90 | 7.32 | 2.03 | 0.13 | 0.17 | 0.31 | 0.75 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 17.6 | 25.3 | 12.5 | - | - | - | - | - | 0.54 | 0.40 |
| Brokenspire: square, midnight | Development, crowd Medium | 34.9 | 27.0 | 17.4 | 0.03 | 6.13 | 0.93 | 0.17 | 0.17 | 0.20 | 0.38 |
| Ashenreach: square, noon | Shipping, crowd Medium | 15.3 | 33.4 | 22.2 | - | - | - | - | - | 0.53 | 1.10 |
| Ashenreach: square, noon | Development, crowd Medium | 27.0 | 35.2 | 26.7 | 6.95 | 6.71 | 2.42 | 0.17 | 0.18 | 0.39 | 0.84 |
| Ashenreach: square, noon | Development, crowd Low | 28.2 | 33.6 | 27.0 | 7.12 | 10.29 | 2.14 | 0.15 | 0.17 | 0.35 | 0.73 |
| Ashenreach: square, noon | Development, crowd High | 27.3 | 35.2 | 26.8 | 6.23 | 6.41 | 2.48 | 0.15 | 0.20 | 0.37 | 0.86 |
| Ashenreach: square, noon | Development, crowd Medium, hidden: crowd | 30.7 | 31.1 | 18.0 | 5.45 | 5.63 | 1.06 | 0.17 | 0.19 | 0.25 | 0.00 |
| Ashenreach: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 32.4 | 29.5 | 15.6 | 5.23 | 5.07 | 0.40 | 0.23 | 0.15 | 0.00 | 0.73 |
| Ashenreach: square, noon | Development, crowd Medium, hidden: anim | 30.2 | 31.4 | 17.5 | 5.88 | 6.43 | 0.35 | 0.15 | 0.19 | 0.39 | 0.95 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 37.1 | 25.6 | 12.0 | - | - | - | - | - | 0.23 | 0.28 |
| Ashenreach: square, midnight | Development, crowd Medium | 32.7 | 29.1 | 19.0 | 0.02 | 4.77 | 1.13 | 0.30 | 0.18 | 0.24 | 0.32 |
| Graymourne: square, noon | Shipping, crowd Medium | 28.2 | 34.3 | 10.2 | - | - | - | - | - | 0.28 | 0.57 |
| Graymourne: square, noon | Development, crowd Medium | 27.7 | 34.4 | 21.8 | 6.02 | 6.90 | 2.51 | 0.12 | 0.17 | 0.38 | 0.77 |
| Graymourne: square, noon | Development, crowd Low | 25.7 | 37.6 | 20.7 | 5.28 | 8.83 | 2.52 | 0.28 | 0.20 | 0.27 | 0.67 |
| Graymourne: square, noon | Development, crowd High | 26.7 | 35.7 | 21.3 | 6.30 | 7.47 | 2.43 | 0.12 | 0.16 | 0.32 | 0.84 |
| Graymourne: square, noon | Development, crowd Medium, hidden: crowd | 30.9 | 30.9 | 16.6 | 6.06 | 5.86 | 1.47 | 0.12 | 0.17 | 0.26 | 0.00 |
| Graymourne: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 30.5 | 31.3 | 11.8 | 5.72 | 6.30 | 1.13 | 0.12 | 0.17 | 0.00 | 0.68 |
| Graymourne: square, noon | Development, crowd Medium, hidden: anim | 29.4 | 32.5 | 14.7 | 6.32 | 8.36 | 0.50 | 0.12 | 0.16 | 0.33 | 0.79 |
| Graymourne: square, noon | Development, crowd Medium, traced | 26.1 | 36.6 | 24.6 | 7.38 | 8.37 | 3.81 | 0.28 | 0.18 | 0.32 | 0.76 |
| Graymourne: square, midnight | Shipping, crowd Medium | 31.7 | 30.6 | 9.9 | - | - | - | - | - | 0.25 | 0.28 |
| Graymourne: square, midnight | Development, crowd Medium | 29.7 | 32.3 | 21.9 | 0.02 | 5.85 | 2.87 | 0.25 | 0.19 | 0.34 | 0.41 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 29.6 | 32.6 | 11.2 | - | - | - | - | - | 0.36 | 0.55 |
| Vel Morrath: square, noon | Development, crowd Medium | 27.4 | 35.1 | 20.4 | 6.58 | 5.96 | 1.78 | 0.14 | 0.20 | 0.55 | 0.82 |
| Vel Morrath: square, noon | Development, crowd Low | 27.8 | 34.5 | 19.9 | 6.62 | 6.20 | 1.67 | 0.13 | 0.14 | 0.50 | 0.64 |
| Vel Morrath: square, noon | Development, crowd High | 26.8 | 35.7 | 21.5 | 6.27 | 6.40 | 2.14 | 0.12 | 0.20 | 0.59 | 0.80 |
| Vel Morrath: square, noon | Development, crowd Medium, hidden: crowd | 30.1 | 31.8 | 16.0 | 5.84 | 4.98 | 1.03 | 0.12 | 0.19 | 0.40 | 0.00 |
| Vel Morrath: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 29.7 | 32.3 | 15.7 | 5.80 | 6.35 | 0.84 | 0.14 | 0.19 | 0.00 | 0.62 |
| Vel Morrath: square, noon | Development, crowd Medium, hidden: anim | 30.9 | 31.1 | 14.8 | 5.86 | 6.36 | 0.27 | 0.12 | 0.19 | 0.61 | 0.69 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 35.5 | 26.9 | 9.0 | - | - | - | - | - | 0.30 | 0.26 |
| Vel Morrath: square, midnight | Development, crowd Medium | 31.8 | 30.1 | 16.5 | 0.02 | 5.26 | 1.37 | 0.20 | 0.19 | 0.43 | 0.33 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 26.6 | 36.3 | 15.6 | - | - | - | - | - | 0.42 | 0.65 |
| Kethrys Spire: square, noon | Development, crowd Medium | 21.7 | 44.3 | 31.7 | 8.09 | 8.75 | 1.99 | 0.17 | 0.15 | 0.61 | 1.15 |
| Kethrys Spire: square, noon | Development, crowd Low | 26.2 | 36.2 | 28.5 | 6.12 | 7.32 | 1.83 | 0.18 | 0.20 | 0.55 | 0.82 |
| Kethrys Spire: square, noon | Development, crowd High | 23.7 | 40.0 | 32.7 | 7.48 | 7.98 | 2.46 | 0.19 | 0.17 | 0.68 | 1.01 |
| Kethrys Spire: square, noon | Development, crowd Medium, hidden: crowd | 29.2 | 32.8 | 21.5 | 5.62 | 5.26 | 0.82 | 0.17 | 0.22 | 0.39 | 0.00 |
| Kethrys Spire: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 27.3 | 34.8 | 25.7 | 6.10 | 6.34 | 0.71 | 0.20 | 0.16 | 0.00 | 0.95 |
| Kethrys Spire: square, noon | Development, crowd Medium, hidden: anim | 27.7 | 34.3 | 22.9 | 6.11 | 7.34 | 0.31 | 0.15 | 0.15 | 0.56 | 0.92 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 34.6 | 27.6 | 11.9 | - | - | - | - | - | 0.65 | 0.31 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 31.5 | 28.9 | 25.7 | 0.02 | 4.47 | 1.20 | 0.24 | 0.15 | 0.99 | 0.52 |
| Heaven: square, noon | Shipping, crowd Medium | 30.5 | 31.4 | 8.7 | - | - | - | - | - | 0.36 | 0.34 |
| Heaven: square, noon | Development, crowd Medium | 27.8 | 34.1 | 15.4 | 5.62 | 5.06 | 2.54 | 2.09 | 1.49 | 0.61 | 0.49 |
| Heaven: square, noon | Development, crowd Low | 29.4 | 32.5 | 13.9 | 4.31 | 4.97 | 2.05 | 1.45 | 1.50 | 0.54 | 0.38 |
| Heaven: square, noon | Development, crowd High | 28.1 | 33.9 | 16.3 | 5.07 | 5.37 | 2.46 | 1.43 | 1.40 | 0.56 | 0.55 |
| Heaven: square, noon | Development, crowd Medium, hidden: crowd | 31.6 | 30.2 | 12.4 | 4.18 | 3.94 | 1.76 | 1.42 | 1.36 | 0.41 | 0.00 |
| Heaven: square, noon | Development, crowd Medium, hidden: townsfolk, workers | 33.3 | 28.1 | 12.5 | 5.80 | 4.53 | 0.88 | 1.38 | 1.32 | 0.00 | 0.48 |
| Heaven: square, noon | Development, crowd Medium, hidden: anim | 29.8 | 31.9 | 12.2 | 6.85 | 6.58 | 0.52 | 1.42 | 1.28 | 0.58 | 0.44 |
| Heaven: square, noon | Development, crowd Medium, traced | 28.2 | 33.6 | 16.8 | 4.76 | 5.45 | 2.31 | 1.78 | 1.26 | 0.65 | 0.52 |
| Heaven: square, midnight | Shipping, crowd Medium | 38.4 | 24.8 | 6.5 | - | - | - | - | - | 0.18 | 0.16 |
| Heaven: square, midnight | Development, crowd Medium | 35.2 | 26.7 | 12.6 | 0.04 | 3.92 | 0.92 | 0.17 | 1.39 | 0.28 | 0.23 |

### 1920x1080: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 29.0 | 33.1 | 12.4 | - | - | - | - | - | 0.18 | 0.69 |
| Brokenspire: square, noon | Development, crowd Medium | 27.6 | 34.6 | 25.2 | 6.31 | 6.46 | 1.90 | 0.13 | 0.20 | 0.26 | 0.80 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 37.1 | 25.6 | 9.5 | - | - | - | - | - | 0.15 | 0.30 |
| Brokenspire: square, midnight | Development, crowd Medium | 33.9 | 27.8 | 18.4 | 0.02 | 5.92 | 0.90 | 0.26 | 0.26 | 0.19 | 0.35 |
| Ashenreach: square, noon | Shipping, crowd Medium | 31.2 | 30.8 | 11.9 | - | - | - | - | - | 0.24 | 0.62 |
| Ashenreach: square, noon | Development, crowd Medium | 28.3 | 33.2 | 22.7 | 4.98 | 5.72 | 1.57 | 0.12 | 0.19 | 0.36 | 0.87 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 35.7 | 26.7 | 11.9 | - | - | - | - | - | 0.14 | 0.30 |
| Ashenreach: square, midnight | Development, crowd Medium | 31.4 | 30.3 | 23.3 | 0.02 | 5.37 | 1.20 | 0.27 | 0.18 | 0.23 | 0.39 |
| Graymourne: square, noon | Shipping, crowd Medium | 27.1 | 35.8 | 11.3 | - | - | - | - | - | 0.33 | 0.63 |
| Graymourne: square, noon | Development, crowd Medium | 27.4 | 35.0 | 22.7 | 6.33 | 7.24 | 2.17 | 0.13 | 0.17 | 0.34 | 0.78 |
| Graymourne: square, midnight | Shipping, crowd Medium | 32.2 | 30.0 | 10.7 | - | - | - | - | - | 0.27 | 0.36 |
| Graymourne: square, midnight | Development, crowd Medium | 29.2 | 32.7 | 23.9 | 0.03 | 6.10 | 3.05 | 0.25 | 0.19 | 0.33 | 0.48 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 29.4 | 32.9 | 12.7 | - | - | - | - | - | 0.41 | 0.58 |
| Vel Morrath: square, noon | Development, crowd Medium | 26.2 | 36.7 | 21.6 | 6.12 | 6.39 | 2.18 | 0.12 | 0.18 | 0.55 | 0.74 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 35.3 | 27.1 | 10.0 | - | - | - | - | - | 0.28 | 0.29 |
| Vel Morrath: square, midnight | Development, crowd Medium | 32.5 | 29.2 | 20.7 | 0.02 | 5.58 | 1.33 | 0.18 | 0.18 | 0.42 | 0.41 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 25.6 | 37.9 | 15.5 | - | - | - | - | - | 0.42 | 0.73 |
| Kethrys Spire: square, noon | Development, crowd Medium | 25.1 | 37.4 | 31.8 | 6.50 | 6.92 | 2.15 | 0.20 | 0.15 | 0.55 | 0.94 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 34.8 | 27.4 | 12.9 | - | - | - | - | - | 0.75 | 0.31 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 29.9 | 30.2 | 26.0 | 0.02 | 5.58 | 1.86 | 0.24 | 0.15 | 0.93 | 0.41 |
| Heaven: square, noon | Shipping, crowd Medium | 30.7 | 31.4 | 10.5 | - | - | - | - | - | 0.53 | 0.37 |
| Heaven: square, noon | Development, crowd Medium | 27.3 | 34.8 | 15.2 | 5.85 | 6.21 | 2.12 | 2.02 | 1.40 | 0.58 | 0.47 |
| Heaven: square, midnight | Shipping, crowd Medium | 35.7 | 26.9 | 10.4 | - | - | - | - | - | 0.25 | 0.19 |
| Heaven: square, midnight | Development, crowd Medium | 33.5 | 28.3 | 20.3 | 0.04 | 3.73 | 2.27 | 0.26 | 1.44 | 0.34 | 0.21 |

## What list 25 changed (read from the two sections above)

Measured 2026-12-08/09 on the same machine (RTX 3060, DLSS Ultra Performance, crowd Medium), from list 24's places replayed (`-PlacesFrom`), the Shipping and Development packages before (`builds\list25before`, main with PRs 1 and 12) and after (`builds\list25`, every PR). The before packages were cooked while the project's Content (not in git) already held list 25's animals and racks: the two differ by the code, not those assets.

- **The game thread is faster, the frame is not:** the cities' squares and streets took 12.7 ms of game thread a frame before and 10.5 after in the Shipping package at 1920 x 1080 (22.1 to 20.1 in the Development package at 4K; 32.0 to 23.8 with crowd High). The GPU's frame stayed at 30 to 32 ms, so the frame rate is the GPU's: the cities' mean FPS moved 31.8 to 31.8 (Development, 4K) and 35.6 to 34.3 (Shipping, 1080p).
- **By system** (Development, 4K, the squares and streets' mean): the townsfolk 0.51 to 0.33 ms (the significance and pooling); `gen.tick` 0.80 to 1.45 ms (the new carts, animals, wanderers and racks it now ticks); the wanderers 0.13 ms; the crowd's step unchanged (0.36 to 0.37).
- **The GPU in the squares** (Development, 4K, ProfileGPU): skinning 2.56 to 1.79 ms with 22 % more skeletal meshes registered (589 to 718; 92 to 117 drawn) (the budget allocator and the mesh settings); shadows (3.25 / 3.27), Nanite's base pass (5.82 / 5.88) and Lumen (8.53 / 8.84) unchanged; draw calls 1669 to 1738. The draw thread rose 1 to 2 ms (7 ms with crowd High), from the meshes added.
- **The wilds and the dungeons are unchanged** within a few per cent, except the arctic regions, tundras and volcanoes (+8 to +18 % in the Development runs) and the Shipping 4K run's slow places below.
- **The Shipping 4K run's drops were hitches, not the code:** Brokenspire's square (-34 %, -41 %), Ashenreach's square at noon (-46 %), glacial (-44 %), the wetlands, mesas and canyons (-18 to -25 %) had the GPU's time unchanged but the draw thread doubled and p95 frames of 80 to 116 ms, at the run's minimum of 300 frames; neither the Development run nor the 1080p run showed them. Measured again alone in the same package (`perf_LIST25_after_recheck_3840x2160.txt`): Brokenspire's square 29.7 at noon (before 29.1) and 35.8 at midnight (29.7), its street 31.3 (31.5), Ashenreach's square 29.2 (28.5), glacial 26.9 (27.0) and running 28.4 (29.1), mesas 41.6 (41.5), the wetlands 33.8 (36.1).

## After list 26

Written 2026-12-11 04:44 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

The list of 2026-12-07's profile (`RD/RDList25a.cpp`): each run's heading names its build (a Development package for the GPU's passes, which a Shipping build compiles out), its crowd setting and who was hidden (`perf_mistward.ps1 -Hide`). Under each run's table: its threads and cores, the game thread by system and the GPU by pass, from the same places' `cpu25|` and `gpu25|` lines.

### 3840x2160 (Shipping, crowd Medium)

Measured 2026-12-11 00:44 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST26_after_shipping_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.3 | 39.4 | 69.7 | 13.0 | 7.4 | 10.8 | 33.5 | 425 | 0.0, -0.1 | farms | +47 % |
| Brokenspire: square, midnight | 36.0 | 29.2 | 34.1 | 9.2 | 5.5 | 7.6 | 26.5 | 540 | 0.0, -0.1 | farms | +105 % |
| Brokenspire: street, noon | 30.9 | 35.8 | 37.6 | 13.0 | 5.7 | 7.7 | 31.1 | 464 | 0.0, -0.2 | farms | +26 % |
| Brokenspire: street, midnight | 37.9 | 27.6 | 28.2 | 9.7 | 5.1 | 6.4 | 25.3 | 569 | 0.0, -0.2 | farms | +44 % |
| Brokenspire: inside a home, noon | 34.1 | 34.1 | 35.5 | 10.7 | 5.6 | 7.3 | 28.2 | 513 | 0.0, -0.0 | farms | -15 % |
| Ashenreach: square, noon | 27.6 | 42.5 | 46.9 | 14.7 | 7.1 | 11.9 | 34.8 | 415 | 35.0, -0.1 | burned plain | +80 % |
| Ashenreach: square, midnight | 35.7 | 29.6 | 32.1 | 10.4 | 6.0 | 9.2 | 26.6 | 537 | 35.0, -0.1 | burned plain | -4 % |
| Ashenreach: street, noon | 33.9 | 32.2 | 32.9 | 11.1 | 5.8 | 7.8 | 28.3 | 509 | 35.0, -0.2 | burned plain | -0 % |
| Ashenreach: street, midnight | 40.1 | 26.2 | 26.8 | 9.8 | 5.5 | 7.3 | 23.8 | 602 | 35.0, -0.2 | burned plain | +0 % |
| Ashenreach: inside a home, noon | 35.3 | 32.7 | 34.6 | 12.5 | 6.8 | 9.5 | 27.1 | 530 | 35.0, -0.1 | burned plain | -11 % |
| Graymourne: square, noon | 26.8 | 41.4 | 44.6 | 10.8 | 6.3 | 10.4 | 36.1 | 402 | 99.0, -0.0 | coastal regions | -5 % |
| Graymourne: square, midnight | 28.2 | 38.0 | 43.8 | 11.5 | 5.7 | 10.5 | 34.1 | 423 | 99.0, -0.0 | coastal regions | -11 % |
| Graymourne: street, noon | 33.9 | 32.8 | 35.2 | 9.4 | 5.1 | 6.9 | 28.2 | 509 | 98.9, -0.0 | coastal regions | -2 % |
| Graymourne: street, midnight | 38.0 | 27.7 | 28.7 | 7.9 | 4.8 | 6.2 | 25.1 | 571 | 98.9, -0.0 | coastal regions | -2 % |
| Graymourne: inside a home, noon | 32.2 | 35.3 | 37.0 | 10.7 | 5.9 | 8.1 | 29.8 | 483 | 99.0, -0.0 | coastal regions | -13 % |
| Vel Morrath: square, noon | 27.9 | 44.5 | 50.1 | 11.4 | 6.5 | 10.8 | 34.4 | 420 | 27.5, 37.6 | mountains | -6 % |
| Vel Morrath: square, midnight | 32.1 | 36.7 | 42.6 | 9.3 | 5.5 | 9.3 | 29.7 | 482 | 27.5, 37.6 | mountains | -10 % |
| Vel Morrath: street, noon | 31.0 | 38.2 | 45.2 | 12.0 | 5.9 | 8.3 | 30.8 | 466 | 27.5, 37.7 | mountains | -11 % |
| Vel Morrath: street, midnight | 38.2 | 27.6 | 28.2 | 9.9 | 5.2 | 6.8 | 25.0 | 573 | 27.5, 37.7 | mountains | -5 % |
| Vel Morrath: inside a home, noon | 32.8 | 35.1 | 37.0 | 11.0 | 6.3 | 9.8 | 29.3 | 493 | 27.5, 37.6 | mountains | -17 % |
| Kethrys Spire: square, noon | 24.6 | 48.8 | 55.1 | 16.0 | 7.6 | 12.7 | 39.3 | 369 | 76.3, -35.0 | glacial | -8 % |
| Kethrys Spire: square, midnight | 31.1 | 34.4 | 38.5 | 12.7 | 7.3 | 10.8 | 30.9 | 467 | 76.3, -35.0 | glacial | -10 % |
| Kethrys Spire: street, noon | 30.9 | 35.1 | 36.4 | 12.5 | 6.2 | 8.7 | 31.1 | 465 | 76.3, -35.1 | glacial | -9 % |
| Kethrys Spire: street, midnight | 39.7 | 26.3 | 29.2 | 8.9 | 5.1 | 7.0 | 24.1 | 596 | 76.3, -35.1 | glacial | -2 % |
| Kethrys Spire: inside a home, noon | 36.3 | 30.7 | 31.4 | 11.5 | 6.1 | 8.3 | 26.4 | 545 | 76.3, -35.0 | glacial | -5 % |
| Heaven: square, noon | 18.3 | 79.7 | 83.2 | 10.3 | 6.5 | 9.8 | 53.2 | 300 | 57.1, -55.5 | volcanoes | -40 % |
| Heaven: square, midnight | 37.6 | 30.0 | 37.3 | 7.1 | 5.6 | 6.8 | 25.3 | 564 | 57.1, -55.5 | volcanoes | -2 % |
| Heaven: street, noon | 36.4 | 30.7 | 31.8 | 9.2 | 5.3 | 6.8 | 26.1 | 546 | 57.1, -55.6 | volcanoes | +2 % |
| Heaven: street, midnight | 40.4 | 26.6 | 28.1 | 8.4 | 5.0 | 6.6 | 23.4 | 607 | 57.1, -55.6 | volcanoes | -0 % |
| Heaven: inside a home, noon | 38.8 | 29.4 | 31.6 | 9.1 | 5.9 | 7.4 | 24.5 | 582 | 57.1, -55.5 | volcanoes | +0 % |
| grasslands | 37.4 | 28.1 | 28.6 | 4.4 | 3.9 | 5.2 | 25.6 | 562 | 4.5, -0.4 | grasslands | +0 % |
| grasslands: running | 37.8 | 28.0 | 28.7 | 4.7 | 4.2 | 5.0 | 25.4 | 1135 | 4.4, -0.3 (106 m run) | grasslands | -2 % |
| meadows | 37.0 | 28.5 | 29.1 | 4.2 | 3.9 | 4.6 | 25.9 | 556 | 6.4, 5.9 | meadows | -2 % |
| meadows: running | 40.8 | 26.9 | 28.3 | 4.1 | 4.0 | 4.5 | 23.5 | 1223 | 6.4, 6.0 (104 m run) | meadows | -1 % |
| farms | 38.1 | 27.7 | 28.4 | 5.2 | 4.0 | 5.2 | 25.2 | 572 | 1.5, -1.2 | farms | -1 % |
| farms: running | 37.6 | 28.2 | 28.7 | 5.2 | 4.1 | 5.2 | 25.6 | 1127 | 1.6, -1.1 (102 m run) | farms | -1 % |
| savannahs | 39.9 | 26.6 | 27.3 | 4.4 | 3.9 | 4.7 | 24.1 | 599 | -6.8, -17.3 | savannahs | +2 % |
| savannahs: running | 38.3 | 28.0 | 29.1 | 4.1 | 4.0 | 4.7 | 25.0 | 1151 | -6.6, -17.3 (106 m run) | savannahs | +1 % |
| hills | 37.9 | 28.0 | 28.9 | 4.1 | 3.9 | 4.7 | 25.4 | 569 | -9.7, 5.3 | hills | +2 % |
| hills: running | 38.8 | 28.3 | 29.5 | 4.2 | 4.0 | 4.7 | 24.9 | 1164 | -9.7, 5.2 (71 m run) | hills | -1 % |
| mountains | 45.2 | 23.4 | 24.1 | 2.3 | 3.8 | 4.3 | 21.2 | 678 | 10.5, 0.4 | mountains | -2 % |
| mountains: running | 44.0 | 24.5 | 25.2 | 2.2 | 4.0 | 4.2 | 21.8 | 1319 | 10.5, 0.5 (104 m run) | mountains | +2 % |
| tundras | 38.6 | 27.7 | 29.0 | 6.7 | 4.1 | 5.9 | 24.8 | 580 | 59.3, -10.2 | tundras | +0 % |
| tundras: running | 38.0 | 28.0 | 29.0 | 7.4 | 4.5 | 6.3 | 25.0 | 1142 | 59.4, -10.2 (106 m run) | tundras | +2 % |
| plains | 37.0 | 28.6 | 29.5 | 7.3 | 4.7 | 6.6 | 26.1 | 556 | 0.7, -8.0 | plains | -3 % |
| plains: running | 41.7 | 27.5 | 28.6 | 6.8 | 4.7 | 6.2 | 23.1 | 1250 | 0.7, -7.9 (74 m run) | plains | -0 % |
| pine forests | 37.8 | 27.9 | 28.7 | 4.8 | 4.3 | 5.4 | 25.5 | 567 | 31.2, -16.9 | pine forests | -1 % |
| pine forests: running | 36.6 | 29.4 | 30.1 | 4.7 | 4.6 | 5.4 | 26.3 | 1099 | 31.3, -17.0 (105 m run) | pine forests | -0 % |
| temperate autumn forests | 33.7 | 36.8 | 37.5 | 4.4 | 4.2 | 5.2 | 28.5 | 506 | 13.3, -38.6 | temperate autumn forests | +0 % |
| temperate autumn forests: running | 34.0 | 37.1 | 38.6 | 5.2 | 4.3 | 5.4 | 28.3 | 1019 | 13.3, -38.6 (105 m run) | temperate autumn forests | +58 % |
| marshes | 39.9 | 26.5 | 27.0 | 3.6 | 3.8 | 5.0 | 24.0 | 598 | 24.6, 13.0 | marshes | +24 % |
| marshes: running | 39.7 | 26.8 | 27.3 | 3.8 | 4.1 | 5.0 | 24.1 | 1192 | 24.7, 13.0 (90 m run) | marshes | +4 % |
| wetlands | 35.2 | 29.9 | 30.5 | 4.2 | 3.9 | 5.0 | 27.4 | 528 | 20.7, 18.4 | wetlands | +28 % |
| wetlands: running | 38.1 | 29.2 | 30.6 | 4.1 | 4.1 | 4.9 | 25.2 | 1143 | 20.7, 18.5 (90 m run) | wetlands | +51 % |
| mountains and peaks | 44.8 | 23.6 | 24.3 | 1.9 | 3.6 | 4.1 | 21.4 | 673 | -15.1, -17.9 | mountains and peaks | -1 % |
| mountains and peaks: running | 45.3 | 23.6 | 24.5 | 2.1 | 3.8 | 4.3 | 21.1 | 1359 | -15.1, -17.8 (70 m run) | mountains and peaks | +0 % |
| volcanoes | 22.5 | 47.3 | 48.1 | 14.5 | 32.4 | 7.5 | 19.7 | 338 | 61.6, -55.5 | volcanoes | +4 % |
| volcanoes: running | 21.8 | 50.4 | 55.3 | 15.4 | 34.6 | 7.9 | 20.2 | 656 | 61.5, -55.4 (106 m run) | volcanoes | +4 % |
| coastal regions | 39.0 | 27.4 | 28.4 | 3.7 | 4.0 | 4.8 | 24.6 | 585 | -30.8, -1.3 | coastal regions | +5 % |
| coastal regions: running | 38.6 | 27.7 | 28.7 | 3.5 | 4.2 | 4.7 | 24.9 | 1160 | -30.7, -1.2 (105 m run) | coastal regions | +2 % |
| arctic regions | 40.0 | 26.6 | 27.2 | 3.2 | 3.7 | 4.9 | 24.0 | 601 | 84.0, 19.0 | arctic regions | -1 % |
| arctic regions: running | 39.8 | 26.7 | 27.4 | 3.1 | 3.6 | 4.8 | 24.1 | 1195 | 83.9, 19.1 (106 m run) | arctic regions | -2 % |
| canyons | 40.7 | 26.0 | 26.8 | 5.2 | 4.1 | 5.5 | 23.7 | 611 | -8.0, -8.7 | canyons | -3 % |
| canyons: running | 41.6 | 25.7 | 26.4 | 5.0 | 4.2 | 5.4 | 23.1 | 1250 | -8.1, -8.8 (106 m run) | canyons | +15 % |
| mesas | 41.7 | 25.6 | 26.5 | 5.0 | 4.3 | 5.3 | 23.0 | 626 | -16.4, 4.6 | mesas | +32 % |
| mesas: running | 42.0 | 25.6 | 26.4 | 5.5 | 4.2 | 5.5 | 22.8 | 1261 | -16.3, 4.6 (104 m run) | mesas | +33 % |
| canyon networks | 50.4 | 21.0 | 21.7 | 3.9 | 3.9 | 4.7 | 18.8 | 756 | -13.0, -2.9 | canyon networks | +35 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 39.4 | 26.9 | 27.9 | 3.6 | 3.8 | 4.9 | 24.3 | 592 | 39.8, 34.8 | cold steppes | +4 % |
| cold steppes: running | 38.3 | 27.7 | 28.4 | 3.7 | 4.0 | 5.0 | 25.1 | 1148 | 39.9, 34.7 (105 m run) | cold steppes | +2 % |
| highland moorland | 40.9 | 25.7 | 26.5 | 4.8 | 4.2 | 5.4 | 23.4 | 613 | 26.6, 19.2 | highland moorland | +8 % |
| highland moorland: running | 40.2 | 26.4 | 27.1 | 5.0 | 4.3 | 5.4 | 23.8 | 1205 | 26.7, 19.3 (105 m run) | highland moorland | +1 % |
| boreal pine forest | 36.6 | 28.9 | 29.5 | 6.0 | 4.1 | 5.5 | 26.3 | 549 | 52.6, -23.5 | boreal pine forest | +2 % |
| boreal pine forest: running | 36.0 | 29.4 | 30.5 | 5.9 | 4.2 | 5.4 | 26.7 | 1082 | 52.5, -23.5 (106 m run) | boreal pine forest | +3 % |
| temperate aspen | 40.6 | 26.6 | 27.2 | 4.7 | 4.2 | 5.2 | 23.6 | 610 | 31.2, -10.3 | temperate aspen | +4 % |
| temperate aspen: running | 40.6 | 26.9 | 27.8 | 4.6 | 4.3 | 5.2 | 23.7 | 1218 | 31.3, -10.2 (105 m run) | temperate aspen | +5 % |
| volcanic tundra | 39.7 | 26.7 | 27.3 | 7.2 | 4.3 | 6.4 | 24.1 | 596 | 61.5, -0.8 | volcanic tundra | +3 % |
| volcanic tundra: running | 40.7 | 26.3 | 27.2 | 7.2 | 4.4 | 6.3 | 23.5 | 1220 | 61.6, -0.8 (105 m run) | volcanic tundra | +0 % |
| burned plain | 42.5 | 25.1 | 25.7 | 3.9 | 4.0 | 4.9 | 22.6 | 638 | 37.5, 0.0 | burned plain | +3 % |
| burned plain: running | 42.1 | 25.3 | 25.9 | 3.9 | 4.2 | 4.8 | 22.8 | 1263 | 37.5, 0.1 (106 m run) | burned plain | +4 % |
| geothermal caldera | 37.7 | 27.8 | 28.6 | 4.8 | 4.2 | 5.7 | 25.4 | 566 | 27.8, -43.8 | geothermal caldera | +4 % |
| glacial | 25.0 | 44.6 | 61.7 | 14.8 | 7.1 | 12.1 | 38.4 | 375 | 76.3, -35.0 | glacial | +64 % |
| glacial: running | 29.1 | 44.4 | 47.3 | 13.3 | 6.9 | 10.4 | 33.2 | 872 | 76.3, -35.1 (71 m run) | glacial | +72 % |
| taigas | 37.4 | 28.2 | 29.0 | 3.8 | 3.9 | 5.1 | 25.8 | 561 | 67.6, 20.8 | taigas | +0 % |
| taigas: running | 36.2 | 29.8 | 31.9 | 4.3 | 4.0 | 5.1 | 26.6 | 1086 | 67.7, 20.9 (105 m run) | taigas | +1 % |
| rocky coastal | 49.6 | 21.3 | 21.9 | 2.4 | 3.7 | 4.4 | 19.1 | 745 | -22.9, -13.1 | rocky coastal | +2 % |
| rocky coastal: running | 48.5 | 22.0 | 22.9 | 2.4 | 3.9 | 4.4 | 19.5 | 1455 | -22.8, -13.1 (105 m run) | rocky coastal | +2 % |
| mistward_castle: first hall | 47.5 | 21.9 | 22.5 | 3.4 | 3.8 | 5.4 | 20.1 | 713 | 0.0, 0.0 | - | +0 % |
| heaven_fortress: first hall | 47.5 | 21.9 | 22.5 | 2.2 | 2.9 | 4.5 | 20.2 | 713 | 0.0, 0.0 | - | -0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 13.0 | 7.4 | 10.8 | 33.5 | 32 | 18 | 56 | 16 | 27 | 48 | 6.36 | 5 | 63 | 53-77 | 7 |
| Brokenspire: square, midnight | 9.2 | 5.5 | 7.6 | 26.5 | 32 | 16 | 57 | 16 | 25 | 45 | 5.29 | 6 | 55 | 44-68 | 7 |
| Brokenspire: street, noon | 13.0 | 5.7 | 7.7 | 31.1 | 37 | 16 | 53 | 16 | 35 | 58 | 6.73 | 6 | 67 | 59-81 | 6 |
| Brokenspire: street, midnight | 9.6 | 5.1 | 6.4 | 25.3 | 34 | 14 | 55 | 16 | 30 | 51 | 5.91 | 6 | 58 | 48-71 | 7 |
| Brokenspire: inside a home, noon | 10.7 | 5.6 | 7.3 | 28.2 | 31 | 15 | 50 | 16 | 33 | 54 | 6.28 | 5 | 62 | 52-79 | 7 |
| Ashenreach: square, noon | 14.7 | 7.1 | 11.9 | 34.8 | 36 | 19 | 61 | 16 | 30 | 52 | 5.95 | 6 | 60 | 47-76 | 8 |
| Ashenreach: square, midnight | 10.4 | 6.0 | 9.2 | 26.6 | 35 | 18 | 64 | 16 | 28 | 51 | 5.77 | 6 | 61 | 50-73 | 7 |
| Ashenreach: street, noon | 11.0 | 5.8 | 7.8 | 28.3 | 35 | 14 | 60 | 16 | 30 | 53 | 6.00 | 6 | 59 | 51-71 | 6 |
| Ashenreach: street, midnight | 9.8 | 5.5 | 7.3 | 23.8 | 37 | 17 | 60 | 16 | 29 | 51 | 5.87 | 6 | 62 | 50-74 | 7 |
| Ashenreach: inside a home, noon | 12.5 | 6.8 | 9.5 | 27.1 | 40 | 20 | 68 | 16 | 33 | 59 | 6.73 | 6 | 67 | 57-80 | 7 |
| Graymourne: square, noon | 10.8 | 6.3 | 10.4 | 36.1 | 25 | 15 | 59 | 16 | 23 | 41 | 4.84 | 5 | 51 | 41-61 | 7 |
| Graymourne: square, midnight | 11.5 | 5.7 | 10.5 | 34.1 | 29 | 15 | 53 | 16 | 27 | 46 | 5.45 | 5 | 55 | 42-67 | 8 |
| Graymourne: street, noon | 9.4 | 5.1 | 6.9 | 28.2 | 29 | 14 | 54 | 16 | 28 | 50 | 5.57 | 5 | 55 | 44-68 | 7 |
| Graymourne: street, midnight | 7.9 | 4.8 | 6.2 | 25.1 | 29 | 16 | 53 | 16 | 25 | 43 | 5.16 | 6 | 54 | 45-69 | 7 |
| Graymourne: inside a home, noon | 10.7 | 5.9 | 8.1 | 29.8 | 34 | 18 | 58 | 16 | 28 | 48 | 5.75 | 6 | 57 | 47-72 | 8 |
| Vel Morrath: square, noon | 11.4 | 6.5 | 10.8 | 34.4 | 30 | 16 | 58 | 16 | 23 | 41 | 4.83 | 6 | 48 | 38-62 | 7 |
| Vel Morrath: square, midnight | 9.3 | 5.4 | 9.3 | 29.7 | 28 | 17 | 52 | 16 | 20 | 41 | 4.31 | 6 | 50 | 36-69 | 10 |
| Vel Morrath: street, noon | 12.0 | 5.9 | 8.3 | 30.8 | 31 | 16 | 55 | 16 | 32 | 53 | 6.21 | 5 | 69 | 59-79 | 7 |
| Vel Morrath: street, midnight | 9.9 | 5.2 | 6.8 | 25.0 | 35 | 16 | 58 | 17 | 32 | 57 | 6.68 | 5 | 65 | 55-79 | 7 |
| Vel Morrath: inside a home, noon | 11.0 | 6.3 | 9.8 | 29.3 | 36 | 19 | 66 | 17 | 24 | 50 | 5.43 | 7 | 63 | 51-78 | 8 |
| Kethrys Spire: square, noon | 16.0 | 7.6 | 12.7 | 39.3 | 36 | 18 | 56 | 17 | 29 | 55 | 6.09 | 6 | 67 | 56-80 | 7 |
| Kethrys Spire: square, midnight | 12.7 | 7.3 | 10.8 | 30.9 | 38 | 19 | 65 | 17 | 30 | 57 | 6.46 | 6 | 75 | 64-85 | 7 |
| Kethrys Spire: street, noon | 12.5 | 6.2 | 8.7 | 31.1 | 36 | 18 | 61 | 17 | 30 | 55 | 6.29 | 6 | 69 | 60-78 | 6 |
| Kethrys Spire: street, midnight | 8.9 | 5.1 | 7.0 | 24.1 | 35 | 18 | 62 | 17 | 27 | 52 | 5.83 | 6 | 58 | 49-70 | 7 |
| Kethrys Spire: inside a home, noon | 11.5 | 6.1 | 8.3 | 26.4 | 41 | 20 | 65 | 17 | 31 | 55 | 6.62 | 6 | 65 | 55-78 | 7 |
| Heaven: square, noon | 10.3 | 6.5 | 9.8 | 53.2 | 17 | 9 | 35 | 19 | 10 | 22 | 2.56 | 7 | 32 | 22-41 | 7 |
| Heaven: square, midnight | 7.1 | 5.6 | 6.8 | 25.3 | 25 | 16 | 57 | 19 | 15 | 34 | 3.84 | 7 | 51 | 36-70 | 11 |
| Heaven: street, noon | 9.2 | 5.3 | 6.9 | 26.1 | 30 | 18 | 55 | 19 | 21 | 47 | 5.11 | 6 | 52 | 42-69 | 8 |
| Heaven: street, midnight | 8.4 | 5.0 | 6.6 | 23.4 | 32 | 16 | 56 | 19 | 20 | 43 | 4.94 | 6 | 49 | 38-63 | 7 |
| Heaven: inside a home, noon | 9.0 | 5.9 | 7.4 | 24.5 | 36 | 19 | 62 | 19 | 20 | 43 | 5.13 | 7 | 58 | 46-75 | 8 |
| grasslands | 4.4 | 3.9 | 5.2 | 25.6 | 15 | 12 | 46 | 19 | 8 | 21 | 2.36 | 6 | 29 | 21-42 | 6 |
| grasslands: running | 4.7 | 4.2 | 5.0 | 25.4 | 17 | 13 | 43 | 19 | 9 | 23 | 2.53 | 7 | 30 | 20-42 | 7 |
| meadows | 4.2 | 3.9 | 4.6 | 25.9 | 14 | 12 | 41 | 19 | 8 | 20 | 2.23 | 6 | 27 | 19-38 | 6 |
| meadows: running | 4.1 | 4.0 | 4.5 | 23.5 | 17 | 12 | 45 | 19 | 9 | 23 | 2.48 | 7 | 30 | 23-45 | 7 |
| farms | 5.2 | 4.0 | 5.2 | 25.2 | 20 | 12 | 44 | 19 | 9 | 23 | 2.49 | 8 | 28 | 20-40 | 6 |
| farms: running | 5.2 | 4.1 | 5.2 | 25.6 | 19 | 13 | 46 | 19 | 9 | 22 | 2.51 | 8 | 31 | 22-46 | 8 |
| savannahs | 4.4 | 3.9 | 4.7 | 24.1 | 18 | 14 | 44 | 19 | 8 | 22 | 2.28 | 8 | 27 | 17-39 | 6 |
| savannahs: running | 4.1 | 4.0 | 4.7 | 25.0 | 16 | 13 | 44 | 19 | 7 | 20 | 2.06 | 8 | 26 | 17-40 | 7 |
| hills | 4.1 | 3.9 | 4.7 | 25.4 | 16 | 12 | 42 | 19 | 7 | 20 | 2.26 | 7 | 27 | 18-45 | 8 |
| hills: running | 4.1 | 4.0 | 4.7 | 24.9 | 15 | 13 | 40 | 19 | 8 | 22 | 2.35 | 6 | 28 | 19-42 | 7 |
| mountains | 2.3 | 3.8 | 4.4 | 21.2 | 11 | 15 | 46 | 19 | 8 | 22 | 2.30 | 5 | 28 | 20-44 | 7 |
| mountains: running | 2.2 | 4.0 | 4.2 | 21.8 | 9 | 13 | 47 | 19 | 8 | 22 | 2.25 | 4 | 26 | 18-40 | 7 |
| tundras | 6.7 | 4.1 | 5.9 | 24.7 | 25 | 14 | 53 | 19 | 18 | 41 | 4.39 | 6 | 47 | 37-58 | 7 |
| tundras: running | 7.4 | 4.5 | 6.3 | 25.0 | 28 | 14 | 54 | 19 | 18 | 41 | 4.46 | 6 | 51 | 40-69 | 8 |
| plains | 7.3 | 4.7 | 6.6 | 26.1 | 26 | 14 | 55 | 19 | 9 | 24 | 2.77 | 9 | 39 | 25-60 | 11 |
| plains: running | 6.8 | 4.7 | 6.2 | 23.1 | 28 | 16 | 60 | 19 | 12 | 32 | 3.34 | 8 | 44 | 32-64 | 10 |
| pine forests | 4.8 | 4.3 | 5.4 | 25.5 | 18 | 14 | 49 | 19 | 8 | 23 | 2.29 | 8 | 35 | 22-54 | 11 |
| pine forests: running | 4.7 | 4.6 | 5.4 | 26.3 | 18 | 16 | 48 | 19 | 8 | 22 | 2.39 | 7 | 37 | 25-58 | 11 |
| temperate autumn forests | 4.4 | 4.2 | 5.2 | 28.5 | 15 | 12 | 44 | 19 | 8 | 21 | 2.20 | 7 | 29 | 21-39 | 7 |
| temperate autumn forests: running | 5.1 | 4.3 | 5.4 | 28.3 | 17 | 12 | 44 | 19 | 8 | 22 | 2.40 | 7 | 27 | 19-40 | 7 |
| marshes | 3.6 | 3.8 | 5.0 | 24.0 | 15 | 13 | 46 | 19 | 9 | 24 | 2.42 | 6 | 30 | 23-44 | 6 |
| marshes: running | 3.7 | 4.1 | 5.0 | 24.0 | 14 | 14 | 49 | 19 | 9 | 24 | 2.50 | 6 | 30 | 22-45 | 7 |
| wetlands | 4.2 | 3.9 | 5.0 | 27.4 | 14 | 12 | 43 | 19 | 8 | 21 | 2.24 | 6 | 24 | 16-37 | 6 |
| wetlands: running | 4.1 | 4.1 | 4.9 | 25.3 | 16 | 14 | 48 | 19 | 9 | 23 | 2.54 | 6 | 28 | 20-41 | 6 |
| mountains and peaks | 1.9 | 3.6 | 4.1 | 21.4 | 7 | 14 | 46 | 19 | 7 | 20 | 2.14 | 3 | 25 | 18-41 | 6 |
| mountains and peaks: running | 2.1 | 3.8 | 4.3 | 21.1 | 9 | 15 | 49 | 19 | 8 | 22 | 2.26 | 4 | 29 | 21-44 | 7 |
| volcanoes | 14.5 | 32.4 | 7.4 | 19.7 | 31 | 15 | 31 | 19 | 43 | 87 | 9.04 | 3 | 84 | 65-93 | 9 |
| volcanoes: running | 15.4 | 34.6 | 7.9 | 20.2 | 31 | 16 | 32 | 19 | 43 | 87 | 9.06 | 3 | 86 | 72-95 | 8 |
| coastal regions | 3.7 | 4.0 | 4.8 | 24.6 | 14 | 12 | 47 | 19 | 7 | 20 | 2.16 | 7 | 28 | 18-44 | 7 |
| coastal regions: running | 3.5 | 4.2 | 4.7 | 24.9 | 13 | 14 | 43 | 19 | 8 | 21 | 2.19 | 6 | 25 | 18-36 | 6 |
| arctic regions | 3.2 | 3.7 | 4.9 | 24.0 | 13 | 12 | 39 | 19 | 6 | 18 | 1.83 | 7 | 24 | 16-39 | 7 |
| arctic regions: running | 3.1 | 3.6 | 4.8 | 24.1 | 12 | 13 | 41 | 19 | 6 | 17 | 1.85 | 7 | 23 | 16-37 | 6 |
| canyons | 5.2 | 4.1 | 5.5 | 23.7 | 21 | 15 | 50 | 19 | 8 | 22 | 2.35 | 9 | 27 | 20-46 | 7 |
| canyons: running | 5.0 | 4.2 | 5.4 | 23.1 | 20 | 15 | 51 | 19 | 8 | 24 | 2.50 | 8 | 29 | 21-44 | 7 |
| mesas | 5.0 | 4.3 | 5.3 | 23.0 | 18 | 14 | 50 | 19 | 8 | 22 | 2.43 | 8 | 29 | 22-48 | 8 |
| mesas: running | 5.5 | 4.2 | 5.5 | 22.8 | 22 | 15 | 52 | 19 | 8 | 25 | 2.57 | 9 | 31 | 23-48 | 7 |
| canyon networks | 3.9 | 3.9 | 4.7 | 18.8 | 19 | 18 | 54 | 19 | 9 | 26 | 2.70 | 7 | 30 | 22-47 | 7 |
| cold steppes | 3.6 | 3.8 | 4.9 | 24.3 | 14 | 12 | 46 | 19 | 7 | 19 | 2.18 | 6 | 27 | 20-41 | 6 |
| cold steppes: running | 3.7 | 4.0 | 5.0 | 25.1 | 13 | 14 | 48 | 19 | 8 | 22 | 2.32 | 6 | 30 | 22-44 | 7 |
| highland moorland | 4.8 | 4.1 | 5.4 | 23.4 | 20 | 14 | 48 | 19 | 10 | 28 | 2.86 | 7 | 33 | 24-52 | 8 |
| highland moorland: running | 5.0 | 4.3 | 5.4 | 23.8 | 20 | 14 | 49 | 19 | 10 | 27 | 2.83 | 7 | 31 | 23-48 | 7 |
| boreal pine forest | 5.9 | 4.1 | 5.4 | 26.3 | 22 | 13 | 48 | 19 | 14 | 32 | 3.46 | 6 | 36 | 29-52 | 7 |
| boreal pine forest: running | 5.9 | 4.2 | 5.4 | 26.7 | 21 | 12 | 51 | 19 | 13 | 30 | 3.33 | 6 | 37 | 29-54 | 7 |
| temperate aspen | 4.7 | 4.2 | 5.2 | 23.6 | 18 | 14 | 53 | 19 | 8 | 23 | 2.47 | 7 | 29 | 22-47 | 7 |
| temperate aspen: running | 4.6 | 4.3 | 5.2 | 23.7 | 18 | 14 | 50 | 19 | 9 | 24 | 2.52 | 7 | 31 | 22-49 | 7 |
| volcanic tundra | 7.2 | 4.3 | 6.4 | 24.1 | 28 | 13 | 56 | 19 | 17 | 39 | 4.27 | 7 | 45 | 36-61 | 7 |
| volcanic tundra: running | 7.1 | 4.4 | 6.3 | 23.5 | 29 | 15 | 58 | 19 | 16 | 36 | 4.10 | 7 | 43 | 34-58 | 8 |
| burned plain | 3.9 | 4.0 | 4.9 | 22.6 | 18 | 13 | 47 | 19 | 8 | 22 | 2.44 | 7 | 28 | 20-45 | 7 |
| burned plain: running | 3.9 | 4.2 | 4.8 | 22.8 | 16 | 15 | 45 | 19 | 8 | 22 | 2.34 | 7 | 28 | 20-47 | 8 |
| geothermal caldera | 4.8 | 4.2 | 5.7 | 25.4 | 19 | 13 | 47 | 19 | 8 | 23 | 2.45 | 8 | 30 | 22-45 | 7 |
| glacial | 14.8 | 7.1 | 12.1 | 38.4 | 36 | 17 | 59 | 19 | 24 | 50 | 5.70 | 6 | 58 | 48-72 | 7 |
| glacial: running | 13.3 | 6.9 | 10.4 | 33.2 | 36 | 17 | 59 | 19 | 25 | 50 | 5.98 | 6 | 61 | 53-74 | 6 |
| taigas | 3.8 | 3.9 | 5.1 | 25.8 | 14 | 12 | 43 | 19 | 8 | 21 | 2.18 | 6 | 27 | 20-42 | 6 |
| taigas: running | 4.3 | 4.0 | 5.1 | 26.6 | 16 | 13 | 43 | 19 | 8 | 21 | 2.24 | 7 | 26 | 17-42 | 7 |
| rocky coastal | 2.4 | 3.7 | 4.4 | 19.1 | 12 | 16 | 48 | 19 | 9 | 25 | 2.54 | 5 | 28 | 21-47 | 7 |
| rocky coastal: running | 2.4 | 3.9 | 4.4 | 19.5 | 11 | 17 | 49 | 19 | 8 | 22 | 2.36 | 5 | 28 | 20-48 | 8 |
| mistward_castle: first hall | 3.4 | 3.8 | 5.4 | 20.1 | 15 | 17 | 52 | 16 | 10 | 24 | 2.51 | 6 | 29 | 21-44 | 7 |
| heaven_fortress: first hall | 2.2 | 2.9 | 4.5 | 20.2 | 10 | 11 | 46 | 16 | 8 | 19 | 2.05 | 5 | 23 | 16-38 | 7 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.54 | 0.24 | 0.73 | 0.20 | 0.05 | 0.00 | 0.07 | 0.09 | 0.23 | 0.00 | 0.00 | 0.15 |
| Brokenspire: square, midnight | 0.84 | 0.21 | 0.29 | 0.02 | 0.02 | 0.00 | 0.01 | 0.07 | 0.25 | 0.00 | 0.00 | 0.04 |
| Brokenspire: street, noon | 1.26 | 0.27 | 0.26 | 0.11 | 0.07 | 0.00 | 0.06 | 0.08 | 0.34 | 0.00 | 0.00 | 0.23 |
| Brokenspire: street, midnight | 0.76 | 0.24 | 0.08 | 0.01 | 0.03 | 0.00 | 0.00 | 0.05 | 0.17 | 0.00 | 0.00 | 0.09 |
| Brokenspire: inside a home, noon | 0.88 | 0.23 | 0.15 | 0.08 | 0.06 | 0.00 | 0.02 | 0.05 | 0.18 | 0.00 | 0.00 | 0.10 |
| Ashenreach: square, noon | 1.54 | 0.24 | 0.67 | 0.24 | 0.05 | 0.00 | 0.07 | 0.09 | 0.26 | 0.00 | 0.00 | 0.13 |
| Ashenreach: square, midnight | 0.92 | 0.18 | 0.34 | 0.03 | 0.01 | 0.00 | 0.03 | 0.09 | 0.17 | 0.00 | 0.00 | 0.03 |
| Ashenreach: street, noon | 1.12 | 0.25 | 0.21 | 0.16 | 0.05 | 0.00 | 0.00 | 0.04 | 0.16 | 0.00 | 0.00 | 0.12 |
| Ashenreach: street, midnight | 0.76 | 0.25 | 0.06 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.08 | 0.00 | 0.00 | 0.02 |
| Ashenreach: inside a home, noon | 1.38 | 0.22 | 0.62 | 0.24 | 0.03 | 0.00 | 0.05 | 0.09 | 0.29 | 0.00 | 0.00 | 0.08 |
| Graymourne: square, noon | 1.63 | 0.24 | 0.64 | 0.20 | 0.05 | 0.00 | 0.09 | 0.14 | 0.32 | 0.00 | 0.00 | 0.16 |
| Graymourne: square, midnight | 1.19 | 0.24 | 0.41 | 0.04 | 0.03 | 0.00 | 0.02 | 0.13 | 0.29 | 0.00 | 0.00 | 0.08 |
| Graymourne: street, noon | 1.18 | 0.26 | 0.14 | 0.06 | 0.08 | 0.00 | 0.01 | 0.06 | 0.15 | 0.00 | 0.00 | 0.14 |
| Graymourne: street, midnight | 0.88 | 0.27 | 0.05 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.06 | 0.00 | 0.00 | 0.04 |
| Graymourne: inside a home, noon | 1.56 | 0.27 | 0.48 | 0.06 | 0.04 | 0.00 | 0.05 | 0.13 | 0.31 | 0.00 | 0.00 | 0.11 |
| Vel Morrath: square, noon | 1.31 | 0.20 | 0.54 | 0.14 | 0.04 | 0.00 | 0.05 | 0.08 | 0.34 | 0.00 | 0.00 | 0.18 |
| Vel Morrath: square, midnight | 0.81 | 0.19 | 0.24 | 0.02 | 0.01 | 0.00 | 0.02 | 0.08 | 0.30 | 0.00 | 0.00 | 0.02 |
| Vel Morrath: street, noon | 1.51 | 0.25 | 0.40 | 0.27 | 0.07 | 0.00 | 0.02 | 0.09 | 0.25 | 0.00 | 0.00 | 0.14 |
| Vel Morrath: street, midnight | 0.90 | 0.23 | 0.13 | 0.02 | 0.03 | 0.00 | 0.01 | 0.06 | 0.12 | 0.00 | 0.00 | 0.02 |
| Vel Morrath: inside a home, noon | 1.28 | 0.24 | 0.40 | 0.21 | 0.03 | 0.00 | 0.07 | 0.08 | 0.49 | 0.00 | 0.00 | 0.07 |
| Kethrys Spire: square, noon | 1.73 | 0.24 | 0.80 | 0.38 | 0.05 | 0.00 | 0.12 | 0.11 | 0.53 | 0.00 | 0.00 | 0.11 |
| Kethrys Spire: square, midnight | 1.07 | 0.24 | 0.35 | 0.04 | 0.02 | 0.00 | 0.02 | 0.10 | 0.73 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: street, noon | 1.31 | 0.27 | 0.21 | 0.15 | 0.06 | 0.00 | 0.01 | 0.04 | 0.25 | 0.00 | 0.00 | 0.17 |
| Kethrys Spire: street, midnight | 0.80 | 0.26 | 0.06 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.11 | 0.00 | 0.00 | 0.02 |
| Kethrys Spire: inside a home, noon | 1.32 | 0.22 | 0.41 | 0.23 | 0.04 | 0.00 | 0.04 | 0.07 | 0.24 | 0.00 | 0.00 | 0.09 |
| Heaven: square, noon | 2.33 | 1.01 | 0.48 | 0.07 | 0.05 | 0.00 | 0.04 | 0.11 | 0.58 | 0.16 | 0.00 | 0.13 |
| Heaven: square, midnight | 1.24 | 0.60 | 0.19 | 0.01 | 0.01 | 0.00 | 0.01 | 0.07 | 0.19 | 0.58 | 0.00 | 0.01 |
| Heaven: street, noon | 1.30 | 0.48 | 0.08 | 0.04 | 0.06 | 0.00 | 0.00 | 0.04 | 0.24 | 0.18 | 0.00 | 0.11 |
| Heaven: street, midnight | 0.84 | 0.42 | 0.03 | 0.01 | 0.02 | 0.00 | 0.00 | 0.03 | 0.11 | 0.53 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.53 | 0.60 | 0.30 | 0.03 | 0.03 | 0.00 | 0.04 | 0.07 | 0.29 | 0.20 | 0.00 | 0.06 |
| grasslands | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.35 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.19 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.33 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.24 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.55 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.27 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.41 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.49 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.26 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.16 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.14 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.43 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.17 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.17 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.17 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.28 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.29 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.19 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.24 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.51 | 0.23 | 0.67 | 0.27 | 0.04 | 0.00 | 0.09 | 0.10 | 0.42 | 0.00 | 0.00 | 0.13 |
| glacial: running | 1.42 | 0.26 | 0.45 | 0.20 | 0.04 | 0.00 | 0.06 | 0.08 | 0.42 | 0.00 | 0.00 | 0.15 |
| taigas | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.28 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 33.5 | - | - | - | - | - | - | - | - | - | - | - | 1680 | 6824 | 108 / 718 |
| Brokenspire: square, midnight | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 1844 | 5380 | 79 / 717 |
| Brokenspire: street, noon | 31.1 | - | - | - | - | - | - | - | - | - | - | - | 2217 | 9517 | 138 / 752 |
| Brokenspire: street, midnight | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 2251 | 7725 | 112 / 745 |
| Brokenspire: inside a home, noon | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 790 | 1375 | 89 / 754 |
| Ashenreach: square, noon | 34.8 | - | - | - | - | - | - | - | - | - | - | - | 1876 | 9205 | 181 / 740 |
| Ashenreach: square, midnight | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 1511 | 4451 | 95 / 750 |
| Ashenreach: street, noon | 28.3 | - | - | - | - | - | - | - | - | - | - | - | 939 | 3634 | 38 / 753 |
| Ashenreach: street, midnight | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 1341 | 3940 | 31 / 756 |
| Ashenreach: inside a home, noon | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 970 | 1355 | 63 / 766 |
| Graymourne: square, noon | 36.1 | - | - | - | - | - | - | - | - | - | - | - | 1401 | 6542 | 113 / 649 |
| Graymourne: square, midnight | 34.1 | - | - | - | - | - | - | - | - | - | - | - | 1834 | 7413 | 117 / 660 |
| Graymourne: street, noon | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 893 | 5055 | 21 / 664 |
| Graymourne: street, midnight | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 1236 | 4728 | 19 / 659 |
| Graymourne: inside a home, noon | 29.8 | - | - | - | - | - | - | - | - | - | - | - | 850 | 1983 | 42 / 669 |
| Vel Morrath: square, noon | 34.4 | - | - | - | - | - | - | - | - | - | - | - | 1468 | 7684 | 168 / 825 |
| Vel Morrath: square, midnight | 29.7 | - | - | - | - | - | - | - | - | - | - | - | 1580 | 5023 | 121 / 826 |
| Vel Morrath: street, noon | 30.8 | - | - | - | - | - | - | - | - | - | - | - | 1961 | 7702 | 128 / 826 |
| Vel Morrath: street, midnight | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 2180 | 6439 | 107 / 825 |
| Vel Morrath: inside a home, noon | 29.3 | - | - | - | - | - | - | - | - | - | - | - | 1396 | 2639 | 54 / 827 |
| Kethrys Spire: square, noon | 39.3 | - | - | - | - | - | - | - | - | - | - | - | 2617 | 10222 | 171 / 804 |
| Kethrys Spire: square, midnight | 30.9 | - | - | - | - | - | - | - | - | - | - | - | 2585 | 6031 | 104 / 807 |
| Kethrys Spire: street, noon | 31.1 | - | - | - | - | - | - | - | - | - | - | - | 933 | 4288 | 33 / 827 |
| Kethrys Spire: street, midnight | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 1325 | 4295 | 33 / 820 |
| Kethrys Spire: inside a home, noon | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 901 | 1218 | 45 / 834 |
| Heaven: square, noon | 53.2 | - | - | - | - | - | - | - | - | - | - | - | 1868 | 6592 | 88 / 556 |
| Heaven: square, midnight | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 1753 | 3399 | 43 / 534 |
| Heaven: street, noon | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 1358 | 3441 | 34 / 567 |
| Heaven: street, midnight | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 1704 | 3504 | 30 / 548 |
| Heaven: inside a home, noon | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 1221 | 1399 | 31 / 571 |
| grasslands | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 700 | 717 | 4 / 274 |
| grasslands: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 723 | 632 | 3 / 299 |
| meadows | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 731 | 1250 | 24 / 248 |
| meadows: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 695 | 1179 | 18 / 248 |
| farms | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 805 | 1631 | 22 / 265 |
| farms: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 757 | 1454 | 21 / 265 |
| savannahs | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 693 | 1110 | 8 / 188 |
| savannahs: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 665 | 1024 | 8 / 188 |
| hills | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 635 | 1323 | 9 / 197 |
| hills: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 595 | 786 | 4 / 197 |
| mountains | 21.2 | - | - | - | - | - | - | - | - | - | - | - | 397 | 435 | 1 / 97 |
| mountains: running | 21.8 | - | - | - | - | - | - | - | - | - | - | - | 399 | 555 | 2 / 97 |
| tundras | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 785 | 5157 | 30 / 201 |
| tundras: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 857 | 4947 | 33 / 215 |
| plains | 26.1 | - | - | - | - | - | - | - | - | - | - | - | 919 | 1270 | 30 / 409 |
| plains: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 814 | 876 | 15 / 409 |
| pine forests | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 693 | 485 | 5 / 282 |
| pine forests: running | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 651 | 496 | 4 / 282 |
| temperate autumn forests | 28.5 | - | - | - | - | - | - | - | - | - | - | - | 569 | 617 | 3 / 244 |
| temperate autumn forests: running | 28.3 | - | - | - | - | - | - | - | - | - | - | - | 695 | 533 | 2 / 299 |
| marshes | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 789 | 1018 | 1 / 154 |
| marshes: running | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 807 | 824 | 1 / 160 |
| wetlands | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 724 | 896 | 4 / 226 |
| wetlands: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 701 | 844 | 5 / 226 |
| mountains and peaks | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 459 | 1071 | 4 / 98 |
| mountains and peaks: running | 21.1 | - | - | - | - | - | - | - | - | - | - | - | 391 | 681 | 3 / 98 |
| volcanoes | 19.7 | - | - | - | - | - | - | - | - | - | - | - | 589 | 732 | 9 / 658 |
| volcanoes: running | 20.2 | - | - | - | - | - | - | - | - | - | - | - | 610 | 705 | 11 / 668 |
| coastal regions | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 748 | 2985 | 34 / 130 |
| coastal regions: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 725 | 3120 | 37 / 130 |
| arctic regions | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 578 | 901 | 2 / 174 |
| arctic regions: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 602 | 2594 | 5 / 174 |
| canyons | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 894 | 1599 | 30 / 428 |
| canyons: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 862 | 1351 | 27 / 428 |
| mesas | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 710 | 1087 | 17 / 361 |
| mesas: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 651 | 960 | 15 / 389 |
| canyon networks | 18.8 | - | - | - | - | - | - | - | - | - | - | - | 568 | 437 | 1 / 277 |
| cold steppes | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 625 | 684 | 1 / 194 |
| cold steppes: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 678 | 1427 | 9 / 194 |
| highland moorland | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 700 | 1724 | 6 / 233 |
| highland moorland: running | 23.8 | - | - | - | - | - | - | - | - | - | - | - | 681 | 1542 | 5 / 244 |
| boreal pine forest | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 661 | 531 | 2 / 299 |
| boreal pine forest: running | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 656 | 647 | 4 / 299 |
| temperate aspen | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 637 | 707 | 16 / 234 |
| temperate aspen: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 611 | 692 | 13 / 234 |
| volcanic tundra | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 844 | 4516 | 28 / 280 |
| volcanic tundra: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 708 | 3252 | 20 / 280 |
| burned plain | 22.6 | - | - | - | - | - | - | - | - | - | - | - | 651 | 906 | 3 / 210 |
| burned plain: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 617 | 832 | 6 / 210 |
| geothermal caldera | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 768 | 6062 | 19 / 287 |
| glacial | 38.4 | - | - | - | - | - | - | - | - | - | - | - | 1809 | 9379 | 158 / 786 |
| glacial: running | 33.2 | - | - | - | - | - | - | - | - | - | - | - | 1001 | 2711 | 72 / 815 |
| taigas | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 607 | 1291 | 7 / 183 |
| taigas: running | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 620 | 1280 | 7 / 203 |
| rocky coastal | 19.1 | - | - | - | - | - | - | - | - | - | - | - | 448 | 1099 | 7 / 203 |
| rocky coastal: running | 19.5 | - | - | - | - | - | - | - | - | - | - | - | 436 | 1060 | 7 / 203 |
| mistward_castle: first hall | 20.1 | - | - | - | - | - | - | - | - | - | - | - | 376 | 112 | 2 / 31 |
| heaven_fortress: first hall | 20.2 | - | - | - | - | - | - | - | - | - | - | - | 237 | 99 | 2 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 1920x1080 (Shipping, crowd Medium)

Measured 2026-12-11 01:42 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST26_after_shipping_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.4 | 41.5 | 43.3 | 13.3 | 7.5 | 11.2 | 35.2 | 412 | 0.0, -0.1 | farms | -6 % |
| Brokenspire: square, midnight | 35.4 | 30.0 | 30.8 | 9.5 | 5.4 | 8.0 | 27.0 | 531 | 0.0, -0.1 | farms | -5 % |
| Brokenspire: street, noon | 31.0 | 35.4 | 36.5 | 13.4 | 5.9 | 8.1 | 31.0 | 466 | 0.0, -0.2 | farms | -1 % |
| Brokenspire: street, midnight | 35.6 | 29.5 | 30.3 | 11.3 | 5.6 | 7.2 | 26.9 | 534 | 0.0, -0.2 | farms | -10 % |
| Brokenspire: inside a home, noon | 34.7 | 32.8 | 33.6 | 12.7 | 6.3 | 9.2 | 27.6 | 520 | 0.0, -0.0 | farms | -11 % |
| Ashenreach: square, noon | 29.9 | 37.5 | 68.8 | 12.2 | 7.1 | 11.1 | 31.4 | 449 | 35.0, -0.1 | burned plain | -4 % |
| Ashenreach: square, midnight | 33.0 | 31.7 | 33.5 | 12.8 | 6.0 | 10.2 | 28.7 | 496 | 35.0, -0.1 | burned plain | -8 % |
| Ashenreach: street, noon | 34.1 | 31.9 | 32.5 | 10.7 | 5.5 | 7.8 | 28.2 | 512 | 35.0, -0.2 | burned plain | -1 % |
| Ashenreach: street, midnight | 40.6 | 25.9 | 26.3 | 9.1 | 5.1 | 6.8 | 23.6 | 610 | 35.0, -0.2 | burned plain | -1 % |
| Ashenreach: inside a home, noon | 35.3 | 32.6 | 34.2 | 12.0 | 6.2 | 9.3 | 27.1 | 530 | 35.0, -0.1 | burned plain | -10 % |
| Graymourne: square, noon | 29.5 | 38.0 | 43.7 | 10.9 | 6.6 | 10.8 | 32.6 | 443 | 99.0, -0.0 | coastal regions | +9 % |
| Graymourne: square, midnight | 31.6 | 33.7 | 36.8 | 10.8 | 5.8 | 9.7 | 30.5 | 474 | 99.0, -0.0 | coastal regions | -2 % |
| Graymourne: street, noon | 34.0 | 32.7 | 36.2 | 9.6 | 5.4 | 7.5 | 28.1 | 510 | 98.9, -0.0 | coastal regions | -2 % |
| Graymourne: street, midnight | 37.9 | 27.7 | 28.5 | 8.0 | 4.9 | 6.5 | 25.2 | 569 | 98.9, -0.0 | coastal regions | -2 % |
| Graymourne: inside a home, noon | 33.0 | 34.9 | 37.7 | 10.9 | 6.2 | 8.6 | 29.0 | 495 | 99.0, -0.0 | coastal regions | -9 % |
| Vel Morrath: square, noon | 28.0 | 44.5 | 49.4 | 12.9 | 6.6 | 11.2 | 34.3 | 421 | 27.5, 37.6 | mountains | -5 % |
| Vel Morrath: square, midnight | 35.8 | 30.5 | 33.5 | 10.0 | 5.6 | 9.3 | 26.7 | 537 | 27.5, 37.6 | mountains | +1 % |
| Vel Morrath: street, noon | 34.4 | 31.6 | 32.4 | 9.6 | 5.2 | 7.4 | 27.9 | 517 | 27.5, 37.7 | mountains | +2 % |
| Vel Morrath: street, midnight | 38.5 | 27.2 | 28.3 | 9.3 | 5.3 | 7.1 | 24.9 | 578 | 27.5, 37.7 | mountains | -2 % |
| Vel Morrath: inside a home, noon | 33.7 | 34.4 | 38.3 | 10.3 | 5.8 | 9.5 | 28.4 | 506 | 27.5, 37.6 | mountains | -17 % |
| Kethrys Spire: square, noon | 27.0 | 42.0 | 47.9 | 15.9 | 7.9 | 13.1 | 35.6 | 406 | 76.3, -35.0 | glacial | +5 % |
| Kethrys Spire: square, midnight | 34.7 | 31.4 | 33.1 | 10.4 | 6.6 | 9.5 | 27.5 | 520 | 76.3, -35.0 | glacial | -0 % |
| Kethrys Spire: street, noon | 32.6 | 33.6 | 38.4 | 12.5 | 6.6 | 8.9 | 29.5 | 489 | 76.3, -35.1 | glacial | -5 % |
| Kethrys Spire: street, midnight | 39.9 | 26.3 | 26.9 | 9.4 | 5.4 | 7.4 | 23.9 | 598 | 76.3, -35.1 | glacial | -1 % |
| Kethrys Spire: inside a home, noon | 36.5 | 30.6 | 32.2 | 11.5 | 6.6 | 8.6 | 26.2 | 548 | 76.3, -35.0 | glacial | -9 % |
| Heaven: square, noon | 28.9 | 39.1 | 40.0 | 11.3 | 6.0 | 10.0 | 33.4 | 434 | 57.1, -55.5 | volcanoes | -6 % |
| Heaven: square, midnight | 36.7 | 30.6 | 32.7 | 8.8 | 5.6 | 7.6 | 25.9 | 551 | 57.1, -55.5 | volcanoes | +3 % |
| Heaven: street, noon | 36.5 | 31.9 | 35.0 | 9.3 | 5.4 | 7.2 | 26.0 | 548 | 57.1, -55.6 | volcanoes | +2 % |
| Heaven: street, midnight | 40.8 | 26.0 | 27.2 | 8.3 | 4.4 | 6.6 | 23.2 | 613 | 57.1, -55.6 | volcanoes | +12 % |
| Heaven: inside a home, noon | 38.9 | 29.0 | 31.7 | 8.7 | 5.6 | 7.0 | 24.4 | 585 | 57.1, -55.5 | volcanoes | +0 % |
| grasslands | 37.5 | 27.9 | 28.6 | 4.4 | 3.8 | 5.0 | 25.6 | 563 | 4.5, -0.4 | grasslands | +3 % |
| grasslands: running | 37.6 | 28.0 | 28.7 | 4.8 | 4.0 | 5.0 | 25.5 | 1128 | 4.4, -0.3 (105 m run) | grasslands | +1 % |
| meadows | 37.2 | 28.3 | 28.8 | 4.5 | 3.8 | 4.7 | 25.8 | 559 | 6.4, 5.9 | meadows | -1 % |
| meadows: running | 40.8 | 26.8 | 27.9 | 4.3 | 3.7 | 4.5 | 23.5 | 1224 | 6.4, 6.0 (104 m run) | meadows | -0 % |
| farms | 38.1 | 27.7 | 28.6 | 5.5 | 3.8 | 5.3 | 25.2 | 571 | 1.5, -1.2 | farms | -0 % |
| farms: running | 37.5 | 28.1 | 28.6 | 5.4 | 3.9 | 5.2 | 25.6 | 1125 | 1.6, -1.1 (104 m run) | farms | -0 % |
| savannahs | 39.8 | 26.6 | 27.0 | 4.5 | 3.7 | 4.8 | 24.1 | 597 | -6.8, -17.3 | savannahs | -1 % |
| savannahs: running | 38.4 | 27.8 | 28.8 | 4.2 | 3.8 | 4.7 | 25.0 | 1153 | -6.6, -17.3 (106 m run) | savannahs | +0 % |
| hills | 36.7 | 28.6 | 29.1 | 4.2 | 3.6 | 4.6 | 26.3 | 552 | -9.7, 5.3 | hills | -4 % |
| hills: running | 39.4 | 27.8 | 28.5 | 4.2 | 3.7 | 4.6 | 24.5 | 1183 | -9.7, 5.2 (72 m run) | hills | -3 % |
| mountains | 45.8 | 23.0 | 23.9 | 2.3 | 3.6 | 4.3 | 20.9 | 688 | 10.5, 0.4 | mountains | +2 % |
| mountains: running | 44.6 | 24.1 | 24.8 | 2.2 | 3.7 | 4.2 | 21.5 | 1340 | 10.5, 0.5 (104 m run) | mountains | +1 % |
| tundras | 37.2 | 28.5 | 29.3 | 6.8 | 3.8 | 5.9 | 25.6 | 558 | 59.3, -10.2 | tundras | -4 % |
| tundras: running | 37.6 | 28.3 | 29.2 | 7.3 | 4.2 | 6.1 | 25.3 | 1127 | 59.4, -10.2 (105 m run) | tundras | -2 % |
| plains | 38.0 | 27.8 | 28.6 | 7.0 | 4.4 | 6.4 | 25.4 | 570 | 0.7, -8.0 | plains | +1 % |
| plains: running | 44.6 | 26.9 | 27.9 | 7.0 | 4.2 | 6.0 | 21.5 | 1339 | 0.7, -7.9 (59 m run) | plains | -1 % |
| pine forests | 37.9 | 27.9 | 28.6 | 4.6 | 3.9 | 5.1 | 25.5 | 568 | 31.2, -16.9 | pine forests | -1 % |
| pine forests: running | 36.8 | 29.1 | 29.6 | 4.5 | 4.2 | 5.1 | 26.2 | 1103 | 31.3, -17.0 (105 m run) | pine forests | - |
| temperate autumn forests | 33.7 | 36.4 | 37.4 | 4.5 | 4.2 | 5.4 | 28.5 | 507 | 13.3, -38.6 | temperate autumn forests | -0 % |
| temperate autumn forests: running | 34.0 | 36.9 | 38.5 | 5.3 | 4.1 | 5.5 | 28.2 | 1022 | 13.3, -38.6 (106 m run) | temperate autumn forests | -1 % |
| marshes | 39.5 | 26.5 | 27.1 | 3.8 | 3.7 | 5.0 | 24.2 | 593 | 24.6, 13.0 | marshes | -1 % |
| marshes: running | 39.6 | 26.8 | 27.7 | 3.9 | 3.9 | 5.1 | 24.2 | 1188 | 24.7, 13.0 (90 m run) | marshes | -1 % |
| wetlands | 35.0 | 30.1 | 30.8 | 4.5 | 4.0 | 5.3 | 27.6 | 525 | 20.7, 18.4 | wetlands | -1 % |
| wetlands: running | 37.9 | 29.4 | 30.5 | 4.4 | 4.1 | 5.1 | 25.3 | 1138 | 20.7, 18.5 (90 m run) | wetlands | -1 % |
| mountains and peaks | 44.8 | 23.9 | 24.6 | 2.0 | 3.8 | 4.4 | 21.4 | 672 | -15.1, -17.9 | mountains and peaks | -1 % |
| mountains and peaks: running | 45.4 | 23.3 | 24.3 | 2.1 | 3.7 | 4.3 | 21.0 | 1363 | -15.1, -17.8 (71 m run) | mountains and peaks | -0 % |
| volcanoes | 22.6 | 46.4 | 48.0 | 14.3 | 33.2 | 7.5 | 19.7 | 340 | 61.6, -55.5 | volcanoes | +2 % |
| volcanoes: running | 21.9 | 49.6 | 56.0 | 15.3 | 35.0 | 7.8 | 20.2 | 658 | 61.5, -55.4 (106 m run) | volcanoes | +2 % |
| coastal regions | 39.4 | 26.9 | 27.7 | 3.7 | 3.8 | 4.8 | 24.4 | 591 | -30.8, -1.3 | coastal regions | +1 % |
| coastal regions: running | 39.3 | 27.2 | 28.0 | 3.6 | 4.0 | 4.7 | 24.5 | 1179 | -30.7, -1.2 (106 m run) | coastal regions | +2 % |
| arctic regions | 41.1 | 25.6 | 26.0 | 3.2 | 3.5 | 5.1 | 23.3 | 617 | 84.0, 19.0 | arctic regions | +3 % |
| arctic regions: running | 40.7 | 25.9 | 26.6 | 3.2 | 3.5 | 5.0 | 23.5 | 1223 | 83.9, 19.1 (106 m run) | arctic regions | +3 % |
| canyons | 41.5 | 25.5 | 26.1 | 5.3 | 3.9 | 5.5 | 23.2 | 624 | -8.0, -8.7 | canyons | +1 % |
| canyons: running | 41.9 | 25.4 | 26.0 | 5.0 | 4.0 | 5.4 | 23.0 | 1256 | -8.1, -8.8 (105 m run) | canyons | +1 % |
| mesas | 41.9 | 25.3 | 26.2 | 5.1 | 4.1 | 5.3 | 22.9 | 629 | -16.4, 4.6 | mesas | +3 % |
| mesas: running | 42.0 | 25.5 | 26.4 | 5.7 | 4.1 | 5.7 | 22.8 | 1261 | -16.3, 4.6 (104 m run) | mesas | +2 % |
| canyon networks | 50.7 | 20.7 | 21.4 | 4.0 | 3.7 | 4.8 | 18.7 | 761 | -13.0, -2.9 | canyon networks | +1 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 40.0 | 26.2 | 26.9 | 3.8 | 3.6 | 5.2 | 24.0 | 600 | 39.8, 34.8 | cold steppes | +3 % |
| cold steppes: running | 38.5 | 27.5 | 28.2 | 3.8 | 3.8 | 5.0 | 24.9 | 1155 | 39.9, 34.7 (105 m run) | cold steppes | +3 % |
| highland moorland | 39.6 | 26.5 | 27.3 | 4.9 | 3.9 | 5.4 | 24.1 | 594 | 26.6, 19.2 | highland moorland | -2 % |
| highland moorland: running | 39.7 | 26.6 | 27.3 | 5.1 | 4.1 | 5.5 | 24.1 | 1191 | 26.7, 19.3 (105 m run) | highland moorland | +1 % |
| boreal pine forest | 36.7 | 28.7 | 29.4 | 6.0 | 4.1 | 5.7 | 26.2 | 551 | 52.6, -23.5 | boreal pine forest | +1 % |
| boreal pine forest: running | 36.1 | 29.3 | 30.0 | 5.9 | 4.0 | 5.6 | 26.6 | 1084 | 52.5, -23.5 (105 m run) | boreal pine forest | +1 % |
| temperate aspen | 40.6 | 26.5 | 27.2 | 4.7 | 4.0 | 5.1 | 23.6 | 610 | 31.2, -10.3 | temperate aspen | +2 % |
| temperate aspen: running | 40.7 | 26.6 | 27.6 | 4.6 | 4.1 | 5.1 | 23.6 | 1222 | 31.3, -10.2 (105 m run) | temperate aspen | +1 % |
| volcanic tundra | 39.7 | 26.6 | 27.2 | 7.2 | 4.1 | 6.3 | 24.1 | 595 | 61.5, -0.8 | volcanic tundra | +2 % |
| volcanic tundra: running | 40.6 | 26.2 | 26.9 | 7.1 | 4.2 | 6.4 | 23.6 | 1219 | 61.6, -0.8 (105 m run) | volcanic tundra | +2 % |
| burned plain | 42.9 | 24.5 | 25.0 | 4.0 | 3.8 | 4.8 | 22.3 | 644 | 37.5, 0.0 | burned plain | +1 % |
| burned plain: running | 42.6 | 24.9 | 25.5 | 3.9 | 3.9 | 4.8 | 22.5 | 1279 | 37.5, 0.1 (105 m run) | burned plain | +1 % |
| geothermal caldera | 38.0 | 27.7 | 28.0 | 4.7 | 3.8 | 5.7 | 25.3 | 570 | 27.8, -43.8 | geothermal caldera | +2 % |
| geothermal caldera: running | 36.4 | 29.9 | 31.0 | 4.9 | 4.0 | 5.7 | 26.3 | 1094 | 27.9, -43.8 (106 m run) | geothermal caldera | +2 % |
| glacial | 26.8 | 42.6 | 56.5 | 12.9 | 6.8 | 11.8 | 35.6 | 402 | 76.3, -35.0 | glacial | +7 % |
| glacial: running | 30.2 | 40.6 | 43.6 | 13.5 | 7.3 | 11.3 | 31.7 | 908 | 76.3, -35.1 (33 m run) | glacial | +8 % |
| taigas | 37.4 | 28.2 | 29.1 | 3.8 | 3.7 | 5.0 | 25.8 | 562 | 67.6, 20.8 | taigas | +1 % |
| taigas: running | 36.4 | 29.6 | 31.4 | 4.2 | 3.8 | 5.0 | 26.5 | 1092 | 67.7, 20.9 (106 m run) | taigas | +1 % |
| rocky coastal | 49.7 | 21.2 | 21.9 | 2.5 | 3.6 | 4.4 | 19.1 | 746 | -22.9, -13.1 | rocky coastal | +1 % |
| rocky coastal: running | 48.6 | 21.8 | 22.5 | 2.3 | 3.7 | 4.4 | 19.4 | 1459 | -22.8, -13.1 (105 m run) | rocky coastal | +1 % |
| mistward_castle: first hall | 47.3 | 22.2 | 22.6 | 3.4 | 3.9 | 5.7 | 20.2 | 710 | 0.0, 0.0 | - | -1 % |
| heaven_fortress: first hall | 47.4 | 21.9 | 22.4 | 2.3 | 2.9 | 4.4 | 20.3 | 712 | 0.0, 0.0 | - | -0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 13.3 | 7.4 | 11.2 | 35.2 | 39 | 18 | 66 | 16 | 28 | 48 | 6.85 | 6 | 70 | 61-81 | 6 |
| Brokenspire: square, midnight | 9.5 | 5.4 | 8.0 | 27.0 | 32 | 16 | 59 | 17 | 26 | 48 | 5.80 | 5 | 57 | 49-70 | 7 |
| Brokenspire: street, noon | 13.4 | 5.9 | 8.1 | 31.0 | 37 | 17 | 55 | 17 | 32 | 57 | 6.72 | 6 | 69 | 64-79 | 5 |
| Brokenspire: street, midnight | 11.3 | 5.6 | 7.2 | 26.9 | 36 | 16 | 55 | 17 | 32 | 56 | 6.60 | 5 | 69 | 63-80 | 5 |
| Brokenspire: inside a home, noon | 12.7 | 6.3 | 9.2 | 27.6 | 40 | 19 | 65 | 17 | 37 | 66 | 7.57 | 5 | 79 | 73-88 | 5 |
| Ashenreach: square, noon | 12.2 | 7.1 | 11.1 | 31.4 | 35 | 23 | 64 | 17 | 26 | 50 | 5.76 | 6 | 58 | 50-71 | 7 |
| Ashenreach: square, midnight | 12.8 | 6.0 | 10.2 | 28.7 | 40 | 17 | 66 | 17 | 32 | 60 | 6.72 | 6 | 68 | 62-77 | 5 |
| Ashenreach: street, noon | 10.7 | 5.5 | 7.8 | 28.2 | 36 | 19 | 62 | 17 | 27 | 52 | 5.83 | 6 | 59 | 50-72 | 7 |
| Ashenreach: street, midnight | 9.1 | 5.1 | 6.9 | 23.6 | 34 | 16 | 59 | 17 | 21 | 42 | 4.80 | 7 | 48 | 40-61 | 7 |
| Ashenreach: inside a home, noon | 12.0 | 6.2 | 9.3 | 27.1 | 42 | 21 | 65 | 17 | 32 | 60 | 6.81 | 6 | 67 | 57-78 | 7 |
| Graymourne: square, noon | 10.9 | 6.6 | 10.8 | 32.6 | 32 | 18 | 65 | 17 | 26 | 47 | 5.62 | 6 | 63 | 55-72 | 5 |
| Graymourne: square, midnight | 10.8 | 5.8 | 9.7 | 30.5 | 28 | 18 | 52 | 17 | 30 | 55 | 6.24 | 4 | 65 | 58-75 | 6 |
| Graymourne: street, noon | 9.6 | 5.4 | 7.5 | 28.1 | 28 | 16 | 56 | 17 | 28 | 50 | 5.82 | 5 | 63 | 56-73 | 5 |
| Graymourne: street, midnight | 8.0 | 4.9 | 6.5 | 25.2 | 30 | 15 | 56 | 17 | 26 | 46 | 5.71 | 5 | 56 | 46-70 | 7 |
| Graymourne: inside a home, noon | 10.9 | 6.2 | 8.6 | 29.0 | 34 | 19 | 55 | 17 | 29 | 52 | 6.32 | 5 | 66 | 59-79 | 6 |
| Vel Morrath: square, noon | 12.9 | 6.6 | 11.2 | 34.3 | 34 | 16 | 63 | 17 | 25 | 48 | 5.52 | 6 | 57 | 47-71 | 7 |
| Vel Morrath: square, midnight | 10.0 | 5.6 | 9.3 | 26.7 | 33 | 18 | 65 | 17 | 26 | 47 | 5.65 | 6 | 57 | 47-70 | 7 |
| Vel Morrath: street, noon | 9.6 | 5.2 | 7.4 | 27.9 | 34 | 16 | 59 | 17 | 25 | 46 | 5.43 | 6 | 54 | 45-67 | 7 |
| Vel Morrath: street, midnight | 9.3 | 5.3 | 7.1 | 24.9 | 34 | 19 | 63 | 17 | 29 | 53 | 6.24 | 5 | 65 | 56-77 | 7 |
| Vel Morrath: inside a home, noon | 10.3 | 5.8 | 9.5 | 28.4 | 31 | 19 | 68 | 17 | 24 | 46 | 5.39 | 6 | 57 | 48-71 | 7 |
| Kethrys Spire: square, noon | 15.9 | 7.9 | 13.1 | 35.6 | 41 | 18 | 70 | 17 | 31 | 58 | 6.62 | 6 | 72 | 62-83 | 7 |
| Kethrys Spire: square, midnight | 10.4 | 6.6 | 9.5 | 27.5 | 36 | 19 | 62 | 17 | 30 | 55 | 6.37 | 6 | 64 | 54-78 | 7 |
| Kethrys Spire: street, noon | 12.5 | 6.6 | 8.9 | 29.5 | 37 | 19 | 62 | 17 | 31 | 56 | 6.46 | 6 | 76 | 69-85 | 5 |
| Kethrys Spire: street, midnight | 9.4 | 5.4 | 7.4 | 23.9 | 36 | 19 | 62 | 17 | 28 | 54 | 6.10 | 6 | 67 | 57-80 | 8 |
| Kethrys Spire: inside a home, noon | 11.5 | 6.6 | 8.6 | 26.2 | 42 | 20 | 72 | 20 | 27 | 57 | 6.72 | 6 | 75 | 66-86 | 6 |
| Heaven: square, noon | 11.3 | 6.0 | 10.0 | 33.4 | 30 | 14 | 56 | 20 | 18 | 39 | 4.68 | 6 | 50 | 43-63 | 7 |
| Heaven: square, midnight | 8.8 | 5.6 | 7.6 | 25.9 | 32 | 16 | 57 | 20 | 18 | 40 | 4.71 | 7 | 51 | 44-63 | 6 |
| Heaven: street, noon | 9.3 | 5.4 | 7.2 | 26.0 | 32 | 16 | 59 | 20 | 21 | 48 | 5.43 | 6 | 57 | 47-71 | 7 |
| Heaven: street, midnight | 8.3 | 4.4 | 6.6 | 23.2 | 33 | 16 | 58 | 20 | 19 | 43 | 4.98 | 7 | 51 | 41-65 | 7 |
| Heaven: inside a home, noon | 8.7 | 5.6 | 7.0 | 24.4 | 33 | 19 | 61 | 20 | 19 | 42 | 4.96 | 7 | 51 | 41-66 | 7 |
| grasslands | 4.4 | 3.8 | 5.0 | 25.6 | 16 | 13 | 45 | 20 | 8 | 22 | 2.46 | 6 | 27 | 20-43 | 7 |
| grasslands: running | 4.8 | 4.0 | 5.0 | 25.5 | 17 | 14 | 44 | 20 | 9 | 23 | 2.54 | 7 | 31 | 23-44 | 7 |
| meadows | 4.5 | 3.8 | 4.7 | 25.8 | 16 | 12 | 43 | 20 | 7 | 21 | 2.27 | 7 | 28 | 20-43 | 7 |
| meadows: running | 4.3 | 3.7 | 4.5 | 23.5 | 16 | 14 | 46 | 20 | 8 | 23 | 2.50 | 6 | 28 | 22-41 | 6 |
| farms | 5.5 | 3.8 | 5.3 | 25.3 | 19 | 12 | 43 | 20 | 8 | 25 | 2.42 | 8 | 29 | 21-46 | 7 |
| farms: running | 5.4 | 3.9 | 5.2 | 25.6 | 18 | 13 | 45 | 20 | 8 | 23 | 2.48 | 7 | 30 | 23-43 | 7 |
| savannahs | 4.5 | 3.7 | 4.8 | 24.1 | 17 | 13 | 43 | 20 | 6 | 22 | 2.06 | 8 | 24 | 16-36 | 7 |
| savannahs: running | 4.2 | 3.8 | 4.7 | 25.0 | 16 | 13 | 39 | 20 | 7 | 20 | 2.17 | 7 | 26 | 18-41 | 7 |
| hills | 4.2 | 3.6 | 4.6 | 26.3 | 16 | 10 | 39 | 20 | 7 | 18 | 2.16 | 7 | 27 | 21-45 | 7 |
| hills: running | 4.2 | 3.7 | 4.6 | 24.5 | 16 | 13 | 45 | 20 | 7 | 21 | 2.28 | 7 | 28 | 20-44 | 7 |
| mountains | 2.3 | 3.6 | 4.3 | 20.9 | 10 | 14 | 47 | 20 | 7 | 20 | 2.15 | 5 | 27 | 20-42 | 7 |
| mountains: running | 2.2 | 3.7 | 4.2 | 21.5 | 10 | 14 | 48 | 20 | 7 | 22 | 2.17 | 4 | 28 | 20-45 | 7 |
| tundras | 6.8 | 3.8 | 5.9 | 25.6 | 23 | 12 | 47 | 20 | 16 | 38 | 4.12 | 6 | 44 | 35-60 | 7 |
| tundras: running | 7.3 | 4.2 | 6.1 | 25.3 | 27 | 13 | 53 | 20 | 17 | 40 | 4.48 | 6 | 46 | 37-60 | 7 |
| plains | 7.0 | 4.4 | 6.4 | 25.4 | 27 | 15 | 57 | 20 | 8 | 24 | 2.76 | 10 | 33 | 22-52 | 8 |
| plains: running | 7.0 | 4.2 | 6.0 | 21.5 | 29 | 16 | 65 | 20 | 11 | 32 | 3.45 | 8 | 37 | 27-54 | 8 |
| pine forests | 4.6 | 3.9 | 5.1 | 25.5 | 18 | 14 | 45 | 20 | 8 | 23 | 2.31 | 8 | 27 | 20-45 | 7 |
| pine forests: running | 4.5 | 4.2 | 5.1 | 26.2 | 16 | 14 | 45 | 20 | 8 | 21 | 2.38 | 7 | 30 | 23-45 | 7 |
| temperate autumn forests | 4.5 | 4.2 | 5.4 | 28.5 | 14 | 13 | 44 | 20 | 7 | 20 | 2.25 | 6 | 27 | 20-43 | 7 |
| temperate autumn forests: running | 5.3 | 4.1 | 5.5 | 28.2 | 17 | 12 | 45 | 20 | 8 | 20 | 2.33 | 7 | 28 | 21-41 | 7 |
| marshes | 3.8 | 3.7 | 5.0 | 24.2 | 15 | 13 | 46 | 20 | 9 | 24 | 2.50 | 6 | 31 | 22-44 | 6 |
| marshes: running | 3.9 | 3.9 | 5.1 | 24.2 | 15 | 13 | 49 | 20 | 8 | 23 | 2.57 | 6 | 34 | 24-50 | 9 |
| wetlands | 4.5 | 4.0 | 5.3 | 27.6 | 15 | 12 | 46 | 20 | 8 | 23 | 2.42 | 6 | 37 | 26-55 | 11 |
| wetlands: running | 4.4 | 4.1 | 5.1 | 25.3 | 15 | 15 | 45 | 20 | 8 | 22 | 2.48 | 6 | 36 | 24-56 | 12 |
| mountains and peaks | 2.0 | 3.8 | 4.4 | 21.4 | 7 | 14 | 53 | 20 | 7 | 22 | 2.17 | 3 | 37 | 23-58 | 12 |
| mountains and peaks: running | 2.1 | 3.7 | 4.3 | 21.0 | 9 | 14 | 50 | 20 | 7 | 21 | 2.26 | 4 | 28 | 20-44 | 7 |
| volcanoes | 14.3 | 33.2 | 7.5 | 19.7 | 30 | 14 | 31 | 20 | 42 | 88 | 9.11 | 3 | 85 | 68-92 | 8 |
| volcanoes: running | 15.3 | 35.0 | 7.8 | 20.2 | 31 | 14 | 33 | 20 | 41 | 87 | 8.99 | 3 | 85 | 69-94 | 8 |
| coastal regions | 3.7 | 3.8 | 4.8 | 24.4 | 16 | 12 | 48 | 20 | 7 | 20 | 2.10 | 7 | 28 | 21-43 | 7 |
| coastal regions: running | 3.6 | 4.0 | 4.7 | 24.5 | 13 | 13 | 42 | 20 | 7 | 21 | 2.19 | 6 | 28 | 21-44 | 7 |
| arctic regions | 3.2 | 3.5 | 5.1 | 23.3 | 13 | 12 | 44 | 20 | 6 | 19 | 1.99 | 6 | 24 | 16-40 | 7 |
| arctic regions: running | 3.2 | 3.5 | 5.0 | 23.5 | 13 | 13 | 43 | 20 | 6 | 19 | 1.98 | 6 | 25 | 17-40 | 7 |
| canyons | 5.3 | 3.9 | 5.5 | 23.2 | 22 | 13 | 53 | 20 | 8 | 24 | 2.62 | 8 | 33 | 24-48 | 7 |
| canyons: running | 5.0 | 4.0 | 5.4 | 23.0 | 20 | 14 | 52 | 20 | 8 | 23 | 2.51 | 8 | 29 | 20-44 | 7 |
| mesas | 5.1 | 4.1 | 5.3 | 22.9 | 20 | 15 | 52 | 20 | 8 | 24 | 2.53 | 8 | 29 | 20-45 | 7 |
| mesas: running | 5.7 | 4.1 | 5.7 | 22.8 | 23 | 16 | 55 | 20 | 8 | 25 | 2.72 | 8 | 30 | 22-45 | 7 |
| canyon networks | 4.0 | 3.7 | 4.8 | 18.7 | 20 | 16 | 59 | 20 | 9 | 26 | 2.71 | 7 | 30 | 22-46 | 8 |
| cold steppes | 3.8 | 3.6 | 5.2 | 24.0 | 14 | 12 | 47 | 20 | 8 | 23 | 2.37 | 6 | 28 | 20-40 | 6 |
| cold steppes: running | 3.8 | 3.8 | 5.0 | 25.0 | 13 | 13 | 44 | 20 | 8 | 22 | 2.41 | 5 | 28 | 20-43 | 7 |
| highland moorland | 4.9 | 3.9 | 5.4 | 24.2 | 19 | 13 | 51 | 20 | 10 | 26 | 2.88 | 7 | 31 | 23-46 | 6 |
| highland moorland: running | 5.1 | 4.1 | 5.5 | 24.1 | 19 | 14 | 53 | 20 | 10 | 25 | 2.88 | 7 | 34 | 25-50 | 7 |
| boreal pine forest | 6.0 | 4.1 | 5.7 | 26.2 | 23 | 13 | 52 | 20 | 13 | 33 | 3.56 | 6 | 37 | 29-51 | 6 |
| boreal pine forest: running | 5.9 | 4.1 | 5.6 | 26.6 | 21 | 14 | 51 | 20 | 13 | 31 | 3.49 | 6 | 38 | 31-51 | 6 |
| temperate aspen | 4.7 | 4.1 | 5.1 | 23.6 | 18 | 14 | 49 | 20 | 8 | 24 | 2.47 | 7 | 31 | 23-47 | 7 |
| temperate aspen: running | 4.6 | 4.1 | 5.1 | 23.6 | 18 | 15 | 51 | 20 | 9 | 26 | 2.71 | 7 | 30 | 22-46 | 7 |
| volcanic tundra | 7.2 | 4.1 | 6.3 | 24.1 | 27 | 14 | 52 | 20 | 16 | 39 | 4.21 | 6 | 45 | 36-62 | 7 |
| volcanic tundra: running | 7.1 | 4.2 | 6.4 | 23.6 | 28 | 15 | 59 | 20 | 15 | 36 | 4.09 | 7 | 45 | 35-62 | 8 |
| burned plain | 4.0 | 3.8 | 4.8 | 22.3 | 17 | 13 | 50 | 20 | 7 | 22 | 2.25 | 8 | 27 | 19-40 | 7 |
| burned plain: running | 3.9 | 3.9 | 4.8 | 22.5 | 16 | 15 | 45 | 20 | 7 | 23 | 2.27 | 7 | 27 | 19-40 | 7 |
| geothermal caldera | 4.7 | 3.8 | 5.7 | 25.3 | 15 | 14 | 48 | 20 | 8 | 22 | 2.43 | 6 | 29 | 20-42 | 7 |
| geothermal caldera: running | 4.9 | 4.0 | 5.7 | 26.3 | 18 | 12 | 46 | 20 | 8 | 21 | 2.37 | 8 | 29 | 21-44 | 7 |
| glacial | 12.9 | 6.8 | 11.8 | 35.6 | 35 | 16 | 64 | 20 | 22 | 46 | 5.54 | 6 | 57 | 49-71 | 7 |
| glacial: running | 13.5 | 7.3 | 11.3 | 31.7 | 39 | 21 | 67 | 20 | 26 | 56 | 6.65 | 6 | 67 | 57-79 | 7 |
| taigas | 3.8 | 3.7 | 5.1 | 25.8 | 14 | 14 | 40 | 20 | 7 | 21 | 2.20 | 6 | 30 | 22-46 | 7 |
| taigas: running | 4.2 | 3.8 | 5.1 | 26.5 | 16 | 13 | 42 | 20 | 7 | 21 | 2.22 | 7 | 27 | 19-41 | 7 |
| rocky coastal | 2.4 | 3.6 | 4.4 | 19.1 | 13 | 16 | 53 | 20 | 8 | 25 | 2.39 | 5 | 28 | 21-45 | 7 |
| rocky coastal: running | 2.3 | 3.7 | 4.4 | 19.4 | 11 | 16 | 52 | 20 | 7 | 23 | 2.34 | 5 | 29 | 21-44 | 7 |
| mistward_castle: first hall | 3.4 | 3.9 | 5.7 | 20.2 | 16 | 15 | 54 | 16 | 11 | 25 | 2.59 | 6 | 30 | 20-48 | 8 |
| heaven_fortress: first hall | 2.3 | 2.9 | 4.4 | 20.3 | 12 | 12 | 44 | 16 | 8 | 18 | 2.09 | 6 | 24 | 15-43 | 8 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.58 | 0.27 | 0.69 | 0.17 | 0.06 | 0.00 | 0.07 | 0.09 | 0.19 | 0.00 | 0.00 | 0.17 |
| Brokenspire: square, midnight | 0.92 | 0.20 | 0.32 | 0.03 | 0.02 | 0.00 | 0.01 | 0.08 | 0.26 | 0.00 | 0.00 | 0.08 |
| Brokenspire: street, noon | 1.34 | 0.27 | 0.26 | 0.11 | 0.08 | 0.00 | 0.06 | 0.08 | 0.40 | 0.00 | 0.00 | 0.25 |
| Brokenspire: street, midnight | 0.97 | 0.24 | 0.12 | 0.01 | 0.08 | 0.00 | 0.00 | 0.05 | 0.15 | 0.00 | 0.00 | 0.20 |
| Brokenspire: inside a home, noon | 1.01 | 0.24 | 0.21 | 0.11 | 0.08 | 0.00 | 0.03 | 0.05 | 0.17 | 0.00 | 0.00 | 0.13 |
| Ashenreach: square, noon | 1.42 | 0.21 | 0.60 | 0.18 | 0.04 | 0.00 | 0.07 | 0.10 | 0.31 | 0.00 | 0.00 | 0.16 |
| Ashenreach: square, midnight | 1.05 | 0.20 | 0.35 | 0.04 | 0.02 | 0.00 | 0.03 | 0.09 | 0.12 | 0.00 | 0.00 | 0.06 |
| Ashenreach: street, noon | 0.97 | 0.26 | 0.12 | 0.08 | 0.05 | 0.00 | 0.00 | 0.04 | 0.17 | 0.00 | 0.00 | 0.11 |
| Ashenreach: street, midnight | 0.74 | 0.26 | 0.05 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.08 | 0.00 | 0.00 | 0.02 |
| Ashenreach: inside a home, noon | 1.20 | 0.22 | 0.46 | 0.12 | 0.03 | 0.00 | 0.05 | 0.09 | 0.30 | 0.00 | 0.00 | 0.07 |
| Graymourne: square, noon | 1.51 | 0.23 | 0.60 | 0.17 | 0.05 | 0.00 | 0.08 | 0.14 | 0.33 | 0.00 | 0.00 | 0.14 |
| Graymourne: square, midnight | 1.11 | 0.22 | 0.36 | 0.04 | 0.02 | 0.00 | 0.02 | 0.12 | 0.27 | 0.00 | 0.00 | 0.07 |
| Graymourne: street, noon | 1.15 | 0.26 | 0.13 | 0.06 | 0.08 | 0.00 | 0.01 | 0.06 | 0.17 | 0.00 | 0.00 | 0.14 |
| Graymourne: street, midnight | 0.81 | 0.25 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.08 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.48 | 0.26 | 0.47 | 0.05 | 0.04 | 0.00 | 0.06 | 0.12 | 0.34 | 0.00 | 0.00 | 0.08 |
| Vel Morrath: square, noon | 1.43 | 0.23 | 0.55 | 0.09 | 0.04 | 0.00 | 0.06 | 0.09 | 0.39 | 0.00 | 0.00 | 0.16 |
| Vel Morrath: square, midnight | 0.90 | 0.21 | 0.30 | 0.03 | 0.01 | 0.00 | 0.02 | 0.08 | 0.32 | 0.00 | 0.00 | 0.01 |
| Vel Morrath: street, noon | 1.11 | 0.24 | 0.21 | 0.16 | 0.05 | 0.00 | 0.01 | 0.04 | 0.17 | 0.00 | 0.00 | 0.11 |
| Vel Morrath: street, midnight | 0.86 | 0.23 | 0.09 | 0.01 | 0.03 | 0.00 | 0.01 | 0.06 | 0.09 | 0.00 | 0.00 | 0.05 |
| Vel Morrath: inside a home, noon | 1.25 | 0.24 | 0.34 | 0.19 | 0.03 | 0.00 | 0.05 | 0.07 | 0.43 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: square, noon | 1.68 | 0.25 | 0.81 | 0.38 | 0.04 | 0.00 | 0.09 | 0.09 | 0.37 | 0.00 | 0.00 | 0.12 |
| Kethrys Spire: square, midnight | 0.92 | 0.21 | 0.35 | 0.03 | 0.02 | 0.00 | 0.03 | 0.08 | 0.25 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: street, noon | 1.21 | 0.27 | 0.24 | 0.17 | 0.06 | 0.00 | 0.01 | 0.04 | 0.21 | 0.00 | 0.00 | 0.15 |
| Kethrys Spire: street, midnight | 0.77 | 0.26 | 0.06 | 0.02 | 0.03 | 0.00 | 0.00 | 0.03 | 0.07 | 0.00 | 0.00 | 0.02 |
| Kethrys Spire: inside a home, noon | 1.23 | 0.24 | 0.33 | 0.14 | 0.04 | 0.00 | 0.04 | 0.07 | 0.23 | 0.00 | 0.00 | 0.07 |
| Heaven: square, noon | 1.89 | 0.78 | 0.46 | 0.05 | 0.03 | 0.00 | 0.04 | 0.09 | 0.52 | 0.17 | 0.00 | 0.10 |
| Heaven: square, midnight | 1.26 | 0.59 | 0.21 | 0.01 | 0.01 | 0.00 | 0.02 | 0.07 | 0.26 | 0.58 | 0.00 | 0.02 |
| Heaven: street, noon | 1.34 | 0.50 | 0.09 | 0.04 | 0.05 | 0.00 | 0.00 | 0.04 | 0.22 | 0.13 | 0.00 | 0.11 |
| Heaven: street, midnight | 0.86 | 0.42 | 0.03 | 0.01 | 0.03 | 0.00 | 0.00 | 0.03 | 0.10 | 0.45 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.50 | 0.56 | 0.30 | 0.04 | 0.03 | 0.00 | 0.03 | 0.07 | 0.31 | 0.20 | 0.00 | 0.06 |
| grasslands | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.36 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.19 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.32 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.50 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.34 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.49 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.16 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.14 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.41 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.17 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.30 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.28 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.29 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.30 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.26 | 0.23 | 0.48 | 0.15 | 0.03 | 0.00 | 0.06 | 0.09 | 0.33 | 0.00 | 0.00 | 0.07 |
| glacial: running | 1.53 | 0.24 | 0.64 | 0.22 | 0.04 | 0.00 | 0.09 | 0.09 | 0.41 | 0.00 | 0.00 | 0.13 |
| taigas | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.28 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.04 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 35.2 | - | - | - | - | - | - | - | - | - | - | - | 1359 | 5172 | 108 / 746 |
| Brokenspire: square, midnight | 27.0 | - | - | - | - | - | - | - | - | - | - | - | 1856 | 5332 | 85 / 742 |
| Brokenspire: street, noon | 31.0 | - | - | - | - | - | - | - | - | - | - | - | 2244 | 9427 | 140 / 777 |
| Brokenspire: street, midnight | 26.9 | - | - | - | - | - | - | - | - | - | - | - | 2326 | 8461 | 116 / 775 |
| Brokenspire: inside a home, noon | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 804 | 1362 | 146 / 782 |
| Ashenreach: square, noon | 31.4 | - | - | - | - | - | - | - | - | - | - | - | 1268 | 5152 | 106 / 741 |
| Ashenreach: square, midnight | 28.7 | - | - | - | - | - | - | - | - | - | - | - | 2037 | 8347 | 144 / 752 |
| Ashenreach: street, noon | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 949 | 3637 | 37 / 762 |
| Ashenreach: street, midnight | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 1351 | 3989 | 30 / 762 |
| Ashenreach: inside a home, noon | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 1019 | 1452 | 68 / 772 |
| Graymourne: square, noon | 32.6 | - | - | - | - | - | - | - | - | - | - | - | 1439 | 6739 | 116 / 653 |
| Graymourne: square, midnight | 30.5 | - | - | - | - | - | - | - | - | - | - | - | 1794 | 8178 | 106 / 657 |
| Graymourne: street, noon | 28.1 | - | - | - | - | - | - | - | - | - | - | - | 900 | 5069 | 22 / 677 |
| Graymourne: street, midnight | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 1245 | 4719 | 19 / 677 |
| Graymourne: inside a home, noon | 29.0 | - | - | - | - | - | - | - | - | - | - | - | 819 | 1656 | 45 / 680 |
| Vel Morrath: square, noon | 34.3 | - | - | - | - | - | - | - | - | - | - | - | 1582 | 8112 | 173 / 779 |
| Vel Morrath: square, midnight | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 1540 | 4487 | 98 / 779 |
| Vel Morrath: street, noon | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 947 | 3807 | 28 / 789 |
| Vel Morrath: street, midnight | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 2092 | 6081 | 93 / 786 |
| Vel Morrath: inside a home, noon | 28.4 | - | - | - | - | - | - | - | - | - | - | - | 1298 | 1974 | 44 / 791 |
| Kethrys Spire: square, noon | 35.6 | - | - | - | - | - | - | - | - | - | - | - | 2605 | 9437 | 168 / 778 |
| Kethrys Spire: square, midnight | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 2244 | 4069 | 85 / 791 |
| Kethrys Spire: street, noon | 29.5 | - | - | - | - | - | - | - | - | - | - | - | 935 | 4321 | 32 / 798 |
| Kethrys Spire: street, midnight | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 1328 | 4332 | 34 / 794 |
| Kethrys Spire: inside a home, noon | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 891 | 1222 | 37 / 805 |
| Heaven: square, noon | 33.4 | - | - | - | - | - | - | - | - | - | - | - | 2310 | 6905 | 95 / 555 |
| Heaven: square, midnight | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 1978 | 3716 | 45 / 535 |
| Heaven: street, noon | 26.0 | - | - | - | - | - | - | - | - | - | - | - | 1316 | 3043 | 33 / 560 |
| Heaven: street, midnight | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 1083 | 2931 | 30 / 540 |
| Heaven: inside a home, noon | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 1246 | 1424 | 30 / 562 |
| grasslands | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 698 | 707 | 3 / 274 |
| grasslands: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 721 | 627 | 2 / 299 |
| meadows | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 734 | 1198 | 24 / 248 |
| meadows: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 698 | 1179 | 18 / 248 |
| farms | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 805 | 1644 | 22 / 265 |
| farms: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 760 | 1483 | 22 / 265 |
| savannahs | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 697 | 1110 | 8 / 188 |
| savannahs: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 668 | 1025 | 8 / 188 |
| hills | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 649 | 1367 | 12 / 197 |
| hills: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 596 | 783 | 6 / 197 |
| mountains | 20.9 | - | - | - | - | - | - | - | - | - | - | - | 395 | 454 | 2 / 97 |
| mountains: running | 21.5 | - | - | - | - | - | - | - | - | - | - | - | 395 | 556 | 2 / 97 |
| tundras | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 790 | 5162 | 30 / 201 |
| tundras: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 863 | 4953 | 33 / 214 |
| plains | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 890 | 1312 | 33 / 409 |
| plains: running | 21.5 | - | - | - | - | - | - | - | - | - | - | - | 779 | 536 | 13 / 409 |
| pine forests | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 689 | 465 | 3 / 282 |
| pine forests: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 649 | 487 | 3 / 282 |
| temperate autumn forests | 28.5 | - | - | - | - | - | - | - | - | - | - | - | 578 | 631 | 4 / 244 |
| temperate autumn forests: running | 28.2 | - | - | - | - | - | - | - | - | - | - | - | 697 | 552 | 3 / 299 |
| marshes | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 789 | 1018 | 1 / 154 |
| marshes: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 807 | 825 | 1 / 160 |
| wetlands | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 729 | 905 | 4 / 226 |
| wetlands: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 700 | 824 | 5 / 226 |
| mountains and peaks | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 457 | 1071 | 4 / 98 |
| mountains and peaks: running | 21.0 | - | - | - | - | - | - | - | - | - | - | - | 389 | 678 | 3 / 98 |
| volcanoes | 19.7 | - | - | - | - | - | - | - | - | - | - | - | 587 | 724 | 8 / 658 |
| volcanoes: running | 20.2 | - | - | - | - | - | - | - | - | - | - | - | 610 | 706 | 11 / 668 |
| coastal regions | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 757 | 2976 | 34 / 130 |
| coastal regions: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 724 | 3104 | 37 / 130 |
| arctic regions | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 576 | 890 | 1 / 174 |
| arctic regions: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 604 | 2603 | 6 / 174 |
| canyons | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 891 | 1600 | 30 / 428 |
| canyons: running | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 859 | 1354 | 27 / 428 |
| mesas | 22.9 | - | - | - | - | - | - | - | - | - | - | - | 705 | 1068 | 16 / 361 |
| mesas: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 653 | 956 | 14 / 389 |
| canyon networks | 18.7 | - | - | - | - | - | - | - | - | - | - | - | 570 | 436 | 1 / 277 |
| cold steppes | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 628 | 699 | 2 / 194 |
| cold steppes: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 678 | 1429 | 10 / 194 |
| highland moorland | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 711 | 1733 | 6 / 233 |
| highland moorland: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 687 | 1549 | 6 / 244 |
| boreal pine forest | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 665 | 534 | 2 / 299 |
| boreal pine forest: running | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 660 | 648 | 3 / 299 |
| temperate aspen | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 642 | 711 | 16 / 234 |
| temperate aspen: running | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 615 | 702 | 14 / 234 |
| volcanic tundra | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 846 | 4518 | 28 / 280 |
| volcanic tundra: running | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 709 | 3264 | 20 / 280 |
| burned plain | 22.3 | - | - | - | - | - | - | - | - | - | - | - | 652 | 907 | 3 / 210 |
| burned plain: running | 22.5 | - | - | - | - | - | - | - | - | - | - | - | 619 | 832 | 7 / 210 |
| geothermal caldera | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 772 | 6056 | 19 / 287 |
| geothermal caldera: running | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 847 | 7536 | 25 / 302 |
| glacial | 35.6 | - | - | - | - | - | - | - | - | - | - | - | 1585 | 7095 | 130 / 748 |
| glacial: running | 31.7 | - | - | - | - | - | - | - | - | - | - | - | 1356 | 4195 | 99 / 787 |
| taigas | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 615 | 1318 | 8 / 184 |
| taigas: running | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 628 | 1307 | 8 / 204 |
| rocky coastal | 19.1 | - | - | - | - | - | - | - | - | - | - | - | 449 | 1099 | 7 / 204 |
| rocky coastal: running | 19.4 | - | - | - | - | - | - | - | - | - | - | - | 438 | 1061 | 7 / 204 |
| mistward_castle: first hall | 20.2 | - | - | - | - | - | - | - | - | - | - | - | 376 | 112 | 2 / 31 |
| heaven_fortress: first hall | 20.3 | - | - | - | - | - | - | - | - | - | - | - | 236 | 99 | 2 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 3840x2160 (Development, crowd Medium)

Measured 2026-12-11 02:40 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST26_after_dev_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 24.6 | 47.7 | 100.5 | 27.6 | 40.6 | 18.6 | 37.4 | 369 | 0.0, -0.1 | farms | -9 % |
| Brokenspire: square, midnight | 32.9 | 33.3 | 39.2 | 17.9 | 30.4 | 12.8 | 28.7 | 494 | 0.0, -0.1 | farms | -6 % |
| Brokenspire: street, noon | 27.4 | 40.4 | 42.0 | 24.4 | 36.5 | 11.1 | 34.9 | 412 | 0.0, -0.2 | farms | -6 % |
| Brokenspire: street, midnight | 33.6 | 31.8 | 32.4 | 20.2 | 29.7 | 9.6 | 28.3 | 505 | 0.0, -0.2 | farms | -4 % |
| Brokenspire: inside a home, noon | 31.9 | 36.4 | 39.7 | 22.3 | 31.3 | 11.1 | 29.7 | 479 | 0.0, -0.0 | farms | -10 % |
| Ashenreach: square, noon | 26.0 | 42.7 | 47.4 | 27.5 | 38.3 | 17.9 | 36.7 | 390 | 35.0, -0.1 | burned plain | -4 % |
| Ashenreach: square, midnight | 33.0 | 34.1 | 37.3 | 18.9 | 30.3 | 13.4 | 28.7 | 496 | 35.0, -0.1 | burned plain | +1 % |
| Ashenreach: street, noon | 32.2 | 34.2 | 35.1 | 18.2 | 31.1 | 11.3 | 29.6 | 483 | 35.0, -0.2 | burned plain | -2 % |
| Ashenreach: street, midnight | 37.0 | 28.9 | 30.1 | 14.3 | 27.0 | 9.2 | 25.7 | 556 | 35.0, -0.2 | burned plain | -1 % |
| Ashenreach: inside a home, noon | 34.0 | 32.4 | 35.1 | 23.0 | 29.1 | 13.8 | 28.0 | 510 | 35.0, -0.1 | burned plain | -7 % |
| Graymourne: square, noon | 26.8 | 41.6 | 43.4 | 20.6 | 37.1 | 14.3 | 35.6 | 403 | 99.0, -0.0 | coastal regions | -3 % |
| Graymourne: square, midnight | 30.0 | 37.1 | 39.9 | 23.1 | 33.3 | 15.1 | 31.7 | 451 | 99.0, -0.0 | coastal regions | +1 % |
| Graymourne: street, noon | 32.4 | 34.2 | 35.2 | 18.8 | 30.9 | 10.5 | 29.3 | 486 | 98.9, -0.0 | coastal regions | +2 % |
| Graymourne: street, midnight | 38.1 | 28.0 | 28.6 | 13.3 | 26.2 | 8.7 | 24.7 | 573 | 98.9, -0.0 | coastal regions | +4 % |
| Graymourne: inside a home, noon | 31.7 | 36.2 | 43.0 | 20.5 | 31.5 | 11.9 | 29.8 | 476 | 99.0, -0.0 | coastal regions | -7 % |
| Vel Morrath: square, noon | 26.5 | 41.8 | 45.0 | 21.3 | 37.8 | 15.7 | 36.2 | 397 | 27.5, 37.6 | mountains | -3 % |
| Vel Morrath: square, midnight | 33.6 | 32.4 | 35.0 | 17.2 | 29.7 | 12.8 | 28.2 | 505 | 27.5, 37.6 | mountains | +6 % |
| Vel Morrath: street, noon | 30.0 | 37.6 | 45.7 | 23.7 | 33.1 | 12.4 | 31.4 | 451 | 27.5, 37.7 | mountains | -4 % |
| Vel Morrath: street, midnight | 36.1 | 29.5 | 33.6 | 18.8 | 27.7 | 10.1 | 26.3 | 543 | 27.5, 37.7 | mountains | -3 % |
| Vel Morrath: inside a home, noon | 32.1 | 36.3 | 42.9 | 19.1 | 30.9 | 12.9 | 29.4 | 482 | 27.5, 37.6 | mountains | -14 % |
| Kethrys Spire: square, noon | 23.7 | 49.4 | 57.8 | 31.1 | 42.0 | 19.8 | 39.9 | 356 | 76.3, -35.0 | glacial | +9 % |
| Kethrys Spire: square, midnight | 30.6 | 37.7 | 48.7 | 24.6 | 32.7 | 15.0 | 30.2 | 459 | 76.3, -35.0 | glacial | -3 % |
| Kethrys Spire: street, midnight | 37.5 | 28.8 | 30.2 | 17.8 | 26.6 | 9.9 | 25.2 | 564 | 76.3, -35.1 | glacial | +3 % |
| Kethrys Spire: inside a home, noon | 34.0 | 32.7 | 36.9 | 22.5 | 29.2 | 11.9 | 27.8 | 510 | 76.3, -35.0 | glacial | -9 % |
| Heaven: square, noon | 26.4 | 44.6 | 81.3 | 16.4 | 37.8 | 13.6 | 35.5 | 397 | 57.1, -55.5 | volcanoes | -5 % |
| Heaven: square, midnight | 35.3 | 32.8 | 36.8 | 12.9 | 28.3 | 9.7 | 26.7 | 530 | 57.1, -55.5 | volcanoes | +0 % |
| Heaven: street, noon | 33.2 | 33.5 | 35.3 | 17.0 | 30.1 | 9.7 | 28.5 | 498 | 57.1, -55.6 | volcanoes | -1 % |
| Heaven: street, midnight | 37.4 | 28.6 | 30.0 | 16.5 | 26.8 | 9.4 | 25.1 | 561 | 57.1, -55.6 | volcanoes | +8 % |
| Heaven: inside a home, noon | 36.0 | 31.5 | 32.6 | 15.5 | 27.8 | 9.8 | 26.2 | 541 | 57.1, -55.5 | volcanoes | +0 % |
| grasslands | 35.2 | 29.8 | 30.9 | 6.8 | 28.4 | 6.7 | 27.2 | 528 | 4.5, -0.4 | grasslands | -1 % |
| grasslands: running | 35.1 | 30.0 | 31.1 | 7.2 | 28.4 | 6.5 | 27.3 | 1055 | 4.4, -0.3 (106 m run) | grasslands | -1 % |
| meadows | 35.3 | 30.3 | 31.2 | 6.4 | 28.3 | 6.5 | 26.9 | 530 | 6.4, 5.9 | meadows | +0 % |
| meadows: running | 38.7 | 28.4 | 29.5 | 6.2 | 25.9 | 6.3 | 24.5 | 1160 | 6.4, 6.0 (104 m run) | meadows | +0 % |
| farms | 35.9 | 29.8 | 30.4 | 7.7 | 27.9 | 6.7 | 26.6 | 539 | 1.5, -1.2 | farms | +3 % |
| farms: running | 35.0 | 30.4 | 31.4 | 7.7 | 28.5 | 6.7 | 27.3 | 1051 | 1.6, -1.1 (104 m run) | farms | +2 % |
| savannahs | 37.6 | 28.5 | 29.4 | 6.7 | 26.6 | 6.2 | 25.5 | 565 | -6.8, -17.3 | savannahs | -0 % |
| savannahs: running | 37.3 | 29.0 | 29.8 | 6.4 | 26.8 | 6.2 | 25.6 | 1120 | -6.6, -17.3 (106 m run) | savannahs | -0 % |
| hills | 36.1 | 29.5 | 30.4 | 6.3 | 27.7 | 6.2 | 26.6 | 541 | -9.7, 5.3 | hills | +3 % |
| hills: running | 37.8 | 29.3 | 30.2 | 6.3 | 26.4 | 6.3 | 25.3 | 1136 | -9.7, 5.2 (73 m run) | hills | +1 % |
| mountains | 42.8 | 25.1 | 25.9 | 3.8 | 23.4 | 5.5 | 22.2 | 642 | 10.5, 0.4 | mountains | +0 % |
| mountains: running | 40.2 | 27.1 | 28.2 | 3.5 | 24.9 | 5.4 | 23.7 | 1207 | 10.5, 0.5 (104 m run) | mountains | +0 % |
| tundras | 34.0 | 31.2 | 32.5 | 14.0 | 29.4 | 7.8 | 28.0 | 511 | 59.3, -10.2 | tundras | -4 % |
| tundras: running | 33.5 | 32.1 | 33.6 | 15.0 | 29.7 | 8.2 | 28.4 | 1007 | 59.4, -10.2 (106 m run) | tundras | -4 % |
| plains | 35.9 | 29.6 | 30.4 | 10.1 | 27.8 | 8.0 | 26.6 | 539 | 0.7, -8.0 | plains | +2 % |
| plains: running | 38.5 | 29.5 | 30.8 | 10.2 | 25.9 | 8.0 | 24.7 | 1157 | 0.7, -7.9 (73 m run) | plains | +0 % |
| pine forests | 35.8 | 29.7 | 30.7 | 7.1 | 27.9 | 6.5 | 26.7 | 537 | 31.2, -16.9 | pine forests | -0 % |
| pine forests: running | 34.8 | 31.0 | 31.9 | 6.9 | 28.7 | 6.5 | 27.5 | 1045 | 31.3, -17.0 (105 m run) | pine forests | -0 % |
| temperate autumn forests | 31.7 | 38.5 | 39.4 | 7.0 | 31.5 | 7.1 | 30.1 | 476 | 13.3, -38.6 | temperate autumn forests | +1 % |
| temperate autumn forests: running | 31.9 | 38.8 | 40.6 | 8.1 | 31.0 | 7.2 | 29.9 | 958 | 13.3, -38.6 (106 m run) | temperate autumn forests | +0 % |
| marshes | 36.7 | 28.8 | 30.0 | 6.3 | 27.2 | 6.3 | 26.0 | 551 | 24.6, 13.0 | marshes | -0 % |
| marshes: running | 36.8 | 29.0 | 30.1 | 6.5 | 27.1 | 6.4 | 25.8 | 1106 | 24.7, 13.0 (90 m run) | marshes | -1 % |
| wetlands | 32.7 | 32.6 | 33.7 | 7.1 | 30.6 | 6.6 | 29.4 | 490 | 20.7, 18.4 | wetlands | -0 % |
| wetlands: running | 35.7 | 31.5 | 33.1 | 6.9 | 28.0 | 6.5 | 26.8 | 1072 | 20.7, 18.5 (90 m run) | wetlands | -1 % |
| mountains and peaks | 42.0 | 25.6 | 26.5 | 3.3 | 23.8 | 5.8 | 22.6 | 630 | -15.1, -17.9 | mountains and peaks | -0 % |
| mountains and peaks: running | 42.3 | 25.7 | 26.9 | 3.7 | 23.6 | 5.8 | 22.4 | 1271 | -15.1, -17.8 (71 m run) | mountains and peaks | -0 % |
| volcanoes | 17.1 | 62.9 | 65.5 | 58.4 | 51.4 | 11.9 | 20.6 | 300 | 61.6, -55.5 | volcanoes | -6 % |
| volcanoes: running | 16.3 | 67.7 | 76.8 | 61.2 | 52.5 | 12.2 | 21.4 | 488 | 61.5, -55.4 (105 m run) | volcanoes | -7 % |
| coastal regions | 35.4 | 30.2 | 31.6 | 5.8 | 28.2 | 6.0 | 27.0 | 531 | -30.8, -1.3 | coastal regions | +0 % |
| coastal regions: running | 36.2 | 29.7 | 30.6 | 5.6 | 27.6 | 6.1 | 26.4 | 1085 | -30.7, -1.2 (105 m run) | coastal regions | +0 % |
| arctic regions | 39.4 | 27.0 | 27.7 | 5.1 | 25.4 | 6.3 | 24.3 | 591 | 84.0, 19.0 | arctic regions | +0 % |
| arctic regions: running | 38.5 | 27.9 | 28.8 | 5.2 | 25.9 | 6.5 | 24.8 | 1156 | 83.9, 19.1 (105 m run) | arctic regions | -0 % |
| canyons | 39.4 | 27.3 | 28.3 | 7.9 | 25.4 | 6.8 | 24.3 | 592 | -8.0, -8.7 | canyons | -1 % |
| canyons: running | 39.2 | 27.3 | 28.4 | 7.8 | 25.5 | 6.8 | 24.4 | 1177 | -8.1, -8.8 (106 m run) | canyons | -2 % |
| mesas | 39.0 | 27.7 | 28.9 | 7.7 | 25.7 | 6.9 | 24.4 | 585 | -16.4, 4.6 | mesas | +2 % |
| mesas: running | 38.4 | 28.2 | 29.2 | 8.3 | 26.0 | 7.2 | 24.8 | 1154 | -16.3, 4.6 (104 m run) | mesas | +1 % |
| canyon networks | 46.2 | 23.5 | 24.3 | 6.3 | 21.6 | 6.2 | 20.5 | 693 | -13.0, -2.9 | canyon networks | +0 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 38.0 | 27.8 | 28.3 | 5.8 | 26.3 | 6.1 | 25.1 | 570 | 39.8, 34.8 | cold steppes | +2 % |
| cold steppes: running | 37.6 | 28.4 | 29.5 | 6.0 | 26.6 | 6.3 | 25.4 | 1127 | 39.9, 34.7 (105 m run) | cold steppes | +2 % |
| highland moorland | 38.9 | 27.3 | 28.1 | 8.0 | 25.7 | 7.0 | 24.4 | 584 | 26.6, 19.2 | highland moorland | +5 % |
| highland moorland: running | 38.0 | 28.0 | 29.1 | 8.4 | 26.2 | 7.0 | 25.0 | 1141 | 26.7, 19.3 (105 m run) | highland moorland | +5 % |
| boreal pine forest | 34.5 | 30.5 | 31.2 | 12.0 | 28.9 | 7.3 | 27.7 | 519 | 52.6, -23.5 | boreal pine forest | +1 % |
| boreal pine forest: running | 34.1 | 31.3 | 32.2 | 12.0 | 29.3 | 7.1 | 28.1 | 1025 | 52.5, -23.5 (106 m run) | boreal pine forest | +1 % |
| temperate aspen | 38.8 | 28.4 | 29.2 | 6.9 | 25.8 | 6.5 | 24.6 | 582 | 31.2, -10.3 | temperate aspen | +1 % |
| temperate aspen: running | 38.5 | 28.3 | 29.5 | 6.8 | 26.0 | 6.5 | 24.8 | 1156 | 31.3, -10.2 (105 m run) | temperate aspen | +1 % |
| volcanic tundra | 37.1 | 28.5 | 29.5 | 14.5 | 26.9 | 8.4 | 25.6 | 557 | 61.5, -0.8 | volcanic tundra | +1 % |
| volcanic tundra: running | 37.8 | 28.7 | 29.6 | 14.1 | 26.5 | 8.3 | 25.2 | 1134 | 61.6, -0.8 (105 m run) | volcanic tundra | +1 % |
| burned plain | 38.7 | 27.9 | 28.8 | 6.2 | 25.8 | 6.4 | 24.6 | 582 | 37.5, 0.0 | burned plain | +1 % |
| burned plain: running | 38.6 | 27.8 | 29.0 | 6.2 | 25.9 | 6.2 | 24.7 | 1159 | 37.5, 0.1 (105 m run) | burned plain | +1 % |
| geothermal caldera | 35.5 | 29.9 | 30.9 | 7.9 | 28.1 | 7.4 | 26.9 | 533 | 27.8, -43.8 | geothermal caldera | +1 % |
| geothermal caldera: running | 34.5 | 31.3 | 32.6 | 8.1 | 28.9 | 7.4 | 27.6 | 1037 | 27.9, -43.8 (106 m run) | geothermal caldera | +1 % |
| glacial | 24.4 | 46.6 | 55.2 | 28.9 | 40.9 | 17.6 | 39.1 | 366 | 76.3, -35.0 | glacial | -0 % |
| glacial: running | 25.2 | 47.9 | 78.9 | 27.4 | 39.7 | 17.0 | 37.1 | 756 | 76.4, -35.0 (61 m run) | glacial | -6 % |
| taigas | 36.0 | 29.4 | 30.2 | 6.2 | 27.8 | 6.1 | 26.6 | 541 | 67.6, 20.8 | taigas | +1 % |
| taigas: running | 34.9 | 31.0 | 33.0 | 7.1 | 28.6 | 6.5 | 27.5 | 1047 | 67.7, 20.9 (105 m run) | taigas | +0 % |
| rocky coastal | 46.7 | 23.0 | 23.7 | 4.0 | 21.4 | 5.5 | 20.3 | 701 | -22.9, -13.1 | rocky coastal | +1 % |
| rocky coastal: running | 45.8 | 23.6 | 24.4 | 4.0 | 21.8 | 5.5 | 20.6 | 1373 | -22.8, -13.1 (105 m run) | rocky coastal | +1 % |
| mistward_castle: first hall | 45.1 | 23.2 | 23.7 | 7.6 | 22.1 | 7.2 | 21.2 | 678 | 0.0, 0.0 | - | -1 % |
| heaven_fortress: first hall | 45.4 | 23.3 | 24.1 | 4.1 | 22.0 | 6.2 | 21.2 | 681 | 0.0, 0.0 | - | -0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.6 | 40.6 | 18.6 | 37.4 | 46 | 36 | 84 | 17 | 29 | 56 | 9.17 | 5 | 88 | 83-94 | 4 |
| Brokenspire: square, midnight | 17.9 | 30.4 | 12.8 | 28.7 | 43 | 31 | 82 | 17 | 31 | 62 | 6.99 | 6 | 70 | 64-84 | 6 |
| Brokenspire: street, noon | 24.4 | 36.5 | 11.1 | 34.9 | 44 | 29 | 68 | 17 | 34 | 63 | 7.27 | 6 | 73 | 63-84 | 6 |
| Brokenspire: street, midnight | 20.2 | 29.7 | 9.6 | 28.3 | 41 | 28 | 68 | 17 | 33 | 60 | 7.09 | 6 | 71 | 64-85 | 6 |
| Brokenspire: inside a home, noon | 22.3 | 31.3 | 11.1 | 29.7 | 41 | 35 | 74 | 17 | 36 | 68 | 7.83 | 5 | 78 | 70-89 | 6 |
| Ashenreach: square, noon | 27.5 | 38.3 | 17.9 | 36.7 | 52 | 33 | 82 | 17 | 32 | 63 | 7.25 | 7 | 73 | 65-86 | 7 |
| Ashenreach: square, midnight | 18.9 | 30.3 | 13.4 | 28.7 | 48 | 34 | 86 | 17 | 30 | 62 | 7.05 | 7 | 72 | 65-85 | 6 |
| Ashenreach: street, noon | 18.3 | 31.1 | 11.3 | 29.6 | 45 | 34 | 77 | 17 | 30 | 59 | 6.67 | 7 | 70 | 62-83 | 6 |
| Ashenreach: street, midnight | 14.3 | 27.0 | 9.2 | 25.7 | 45 | 32 | 74 | 17 | 27 | 52 | 6.20 | 7 | 64 | 53-81 | 8 |
| Ashenreach: inside a home, noon | 23.0 | 29.1 | 13.8 | 28.0 | 56 | 45 | 94 | 17 | 36 | 71 | 8.13 | 7 | 80 | 74-90 | 5 |
| Graymourne: square, noon | 20.6 | 37.1 | 14.3 | 35.6 | 35 | 30 | 74 | 17 | 27 | 52 | 6.07 | 6 | 64 | 56-78 | 6 |
| Graymourne: square, midnight | 23.1 | 33.3 | 15.1 | 31.7 | 41 | 29 | 78 | 17 | 34 | 62 | 7.38 | 6 | 73 | 64-85 | 6 |
| Graymourne: street, noon | 18.8 | 30.9 | 10.5 | 29.3 | 38 | 33 | 73 | 17 | 32 | 60 | 7.02 | 5 | 73 | 66-85 | 6 |
| Graymourne: street, midnight | 13.3 | 26.2 | 8.7 | 24.7 | 39 | 29 | 71 | 17 | 28 | 52 | 6.18 | 6 | 61 | 51-80 | 8 |
| Graymourne: inside a home, noon | 20.5 | 31.5 | 11.9 | 29.8 | 42 | 36 | 76 | 17 | 33 | 66 | 7.37 | 6 | 71 | 59-85 | 8 |
| Vel Morrath: square, noon | 21.3 | 37.8 | 15.7 | 36.2 | 41 | 30 | 76 | 17 | 26 | 50 | 6.02 | 7 | 58 | 47-76 | 9 |
| Vel Morrath: square, midnight | 17.2 | 29.7 | 12.8 | 28.2 | 44 | 32 | 80 | 17 | 27 | 52 | 6.20 | 7 | 66 | 59-78 | 6 |
| Vel Morrath: street, noon | 23.7 | 33.1 | 12.4 | 31.5 | 47 | 33 | 74 | 17 | 37 | 69 | 7.88 | 6 | 81 | 74-93 | 5 |
| Vel Morrath: street, midnight | 18.8 | 27.7 | 10.1 | 26.3 | 46 | 31 | 79 | 17 | 35 | 66 | 7.63 | 6 | 73 | 64-85 | 7 |
| Vel Morrath: inside a home, noon | 19.1 | 30.9 | 12.9 | 29.5 | 45 | 37 | 82 | 17 | 30 | 61 | 6.85 | 7 | 71 | 62-84 | 7 |
| Kethrys Spire: square, noon | 31.1 | 42.0 | 19.8 | 39.8 | 50 | 35 | 83 | 17 | 35 | 64 | 7.68 | 6 | 81 | 75-88 | 5 |
| Kethrys Spire: square, midnight | 24.5 | 32.7 | 15.0 | 30.2 | 49 | 36 | 82 | 17 | 38 | 71 | 8.17 | 6 | 85 | 79-93 | 4 |
| Kethrys Spire: street, midnight | 17.8 | 26.6 | 9.9 | 25.2 | 43 | 34 | 80 | 17 | 31 | 59 | 6.85 | 6 | 77 | 67-89 | 6 |
| Kethrys Spire: inside a home, noon | 22.5 | 29.2 | 11.9 | 27.8 | 53 | 41 | 88 | 20 | 30 | 70 | 7.93 | 7 | 85 | 80-91 | 4 |
| Heaven: square, noon | 16.4 | 37.8 | 13.6 | 35.5 | 31 | 31 | 65 | 20 | 18 | 43 | 5.04 | 6 | 58 | 44-78 | 10 |
| Heaven: square, midnight | 12.9 | 28.3 | 9.7 | 26.7 | 35 | 32 | 67 | 20 | 17 | 42 | 4.88 | 7 | 59 | 50-79 | 8 |
| Heaven: street, noon | 17.0 | 30.1 | 9.7 | 28.5 | 38 | 30 | 69 | 20 | 23 | 52 | 6.06 | 6 | 61 | 50-80 | 8 |
| Heaven: street, midnight | 16.5 | 26.8 | 9.4 | 25.1 | 42 | 30 | 72 | 20 | 24 | 55 | 6.38 | 7 | 63 | 52-80 | 8 |
| Heaven: inside a home, noon | 15.5 | 27.8 | 9.8 | 26.2 | 40 | 35 | 77 | 20 | 22 | 54 | 6.03 | 7 | 61 | 51-78 | 8 |
| grasslands | 6.8 | 28.4 | 6.7 | 27.2 | 21 | 26 | 60 | 20 | 10 | 27 | 3.03 | 7 | 32 | 23-49 | 8 |
| grasslands: running | 7.2 | 28.4 | 6.5 | 27.3 | 22 | 26 | 57 | 20 | 10 | 31 | 3.16 | 7 | 34 | 25-53 | 8 |
| meadows | 6.4 | 28.3 | 6.5 | 26.9 | 21 | 26 | 55 | 20 | 9 | 28 | 2.94 | 7 | 35 | 26-52 | 8 |
| meadows: running | 6.2 | 25.9 | 6.3 | 24.5 | 20 | 28 | 59 | 20 | 10 | 30 | 3.19 | 6 | 34 | 25-53 | 8 |
| farms | 7.7 | 27.9 | 6.7 | 26.6 | 24 | 23 | 52 | 20 | 9 | 27 | 2.97 | 8 | 33 | 24-52 | 8 |
| farms: running | 7.7 | 28.5 | 6.7 | 27.3 | 24 | 26 | 55 | 20 | 10 | 29 | 3.14 | 8 | 34 | 25-55 | 8 |
| savannahs | 6.7 | 26.6 | 6.2 | 25.5 | 23 | 27 | 55 | 20 | 9 | 28 | 2.80 | 8 | 30 | 21-49 | 8 |
| savannahs: running | 6.4 | 26.8 | 6.2 | 25.6 | 22 | 27 | 55 | 20 | 9 | 27 | 2.84 | 8 | 32 | 23-51 | 8 |
| hills | 6.3 | 27.7 | 6.2 | 26.5 | 20 | 26 | 52 | 20 | 9 | 27 | 2.74 | 7 | 30 | 21-49 | 8 |
| hills: running | 6.3 | 26.4 | 6.3 | 25.3 | 21 | 27 | 55 | 20 | 9 | 27 | 2.93 | 7 | 33 | 24-55 | 9 |
| mountains | 3.8 | 23.4 | 5.5 | 22.2 | 15 | 31 | 58 | 20 | 9 | 27 | 2.82 | 5 | 33 | 24-54 | 9 |
| mountains: running | 3.5 | 24.9 | 5.4 | 23.7 | 12 | 29 | 53 | 20 | 8 | 26 | 2.62 | 5 | 32 | 23-51 | 9 |
| tundras | 14.0 | 29.4 | 7.8 | 28.0 | 29 | 26 | 62 | 20 | 18 | 45 | 4.88 | 6 | 50 | 39-69 | 8 |
| tundras: running | 15.0 | 29.7 | 8.2 | 28.4 | 32 | 25 | 64 | 20 | 18 | 44 | 5.01 | 6 | 51 | 39-71 | 9 |
| plains | 10.1 | 27.8 | 8.0 | 26.6 | 33 | 29 | 60 | 20 | 11 | 33 | 3.56 | 9 | 37 | 25-58 | 10 |
| plains: running | 10.2 | 25.9 | 8.0 | 24.7 | 37 | 34 | 71 | 20 | 14 | 41 | 5.11 | 7 | 53 | 40-72 | 9 |
| pine forests | 7.1 | 27.9 | 6.5 | 26.7 | 22 | 27 | 58 | 20 | 9 | 27 | 2.91 | 8 | 31 | 22-52 | 9 |
| pine forests: running | 6.9 | 28.7 | 6.5 | 27.5 | 22 | 28 | 56 | 20 | 9 | 28 | 3.07 | 7 | 34 | 24-55 | 9 |
| temperate autumn forests | 7.0 | 31.5 | 7.1 | 30.1 | 19 | 25 | 54 | 20 | 9 | 24 | 2.86 | 7 | 33 | 26-53 | 8 |
| temperate autumn forests: running | 8.1 | 31.0 | 7.2 | 30.0 | 22 | 25 | 53 | 20 | 10 | 26 | 3.02 | 7 | 32 | 24-52 | 8 |
| marshes | 6.3 | 27.2 | 6.3 | 26.0 | 19 | 26 | 58 | 20 | 10 | 31 | 2.98 | 6 | 32 | 21-57 | 10 |
| marshes: running | 6.5 | 27.1 | 6.4 | 25.8 | 19 | 27 | 57 | 20 | 10 | 30 | 3.18 | 6 | 36 | 26-56 | 8 |
| wetlands | 7.1 | 30.6 | 6.6 | 29.4 | 19 | 25 | 50 | 20 | 9 | 24 | 2.71 | 7 | 32 | 22-54 | 9 |
| wetlands: running | 6.9 | 28.0 | 6.5 | 26.8 | 20 | 27 | 59 | 20 | 10 | 31 | 3.14 | 6 | 37 | 26-57 | 9 |
| mountains and peaks | 3.3 | 23.8 | 5.8 | 22.7 | 12 | 33 | 62 | 20 | 9 | 30 | 2.90 | 4 | 40 | 26-70 | 12 |
| mountains and peaks: running | 3.7 | 23.6 | 5.8 | 22.4 | 14 | 34 | 64 | 20 | 10 | 31 | 3.10 | 4 | 45 | 32-67 | 11 |
| volcanoes | 58.4 | 51.4 | 11.9 | 20.6 | 32 | 23 | 42 | 20 | 39 | 85 | 8.86 | 4 | 91 | 85-98 | 3 |
| volcanoes: running | 61.2 | 52.5 | 12.1 | 21.4 | 33 | 22 | 38 | 20 | 39 | 83 | 8.69 | 4 | 91 | 87-96 | 2 |
| coastal regions | 5.8 | 28.2 | 6.0 | 27.0 | 18 | 25 | 51 | 20 | 8 | 26 | 2.54 | 7 | 30 | 21-50 | 8 |
| coastal regions: running | 5.6 | 27.7 | 6.1 | 26.4 | 19 | 27 | 53 | 20 | 9 | 26 | 2.75 | 7 | 31 | 22-52 | 9 |
| arctic regions | 5.1 | 25.4 | 6.3 | 24.3 | 17 | 25 | 54 | 20 | 7 | 22 | 2.41 | 7 | 29 | 20-48 | 8 |
| arctic regions: running | 5.2 | 26.0 | 6.5 | 24.8 | 18 | 28 | 56 | 20 | 8 | 25 | 2.58 | 7 | 34 | 24-54 | 9 |
| canyons | 7.9 | 25.4 | 6.8 | 24.3 | 27 | 28 | 61 | 20 | 10 | 31 | 3.25 | 8 | 36 | 25-54 | 9 |
| canyons: running | 7.8 | 25.5 | 6.8 | 24.4 | 27 | 31 | 63 | 20 | 10 | 31 | 3.26 | 8 | 38 | 28-56 | 8 |
| mesas | 7.6 | 25.7 | 6.9 | 24.4 | 28 | 30 | 60 | 20 | 10 | 31 | 3.22 | 9 | 39 | 29-60 | 8 |
| mesas: running | 8.4 | 26.0 | 7.2 | 24.8 | 30 | 30 | 63 | 20 | 10 | 32 | 3.37 | 9 | 38 | 29-59 | 9 |
| canyon networks | 6.3 | 21.6 | 6.2 | 20.5 | 25 | 35 | 71 | 20 | 10 | 33 | 3.37 | 7 | 38 | 27-61 | 10 |
| cold steppes | 5.8 | 26.3 | 6.1 | 25.1 | 19 | 25 | 57 | 20 | 9 | 27 | 2.85 | 7 | 31 | 23-50 | 8 |
| cold steppes: running | 6.0 | 26.6 | 6.3 | 25.4 | 17 | 28 | 59 | 20 | 10 | 29 | 3.04 | 6 | 34 | 26-55 | 8 |
| highland moorland | 8.0 | 25.7 | 7.0 | 24.4 | 25 | 28 | 71 | 20 | 12 | 33 | 3.66 | 7 | 38 | 29-59 | 9 |
| highland moorland: running | 8.4 | 26.2 | 6.9 | 25.0 | 26 | 29 | 66 | 20 | 12 | 33 | 3.64 | 7 | 39 | 29-58 | 8 |
| boreal pine forest | 12.0 | 28.9 | 7.3 | 27.7 | 27 | 27 | 64 | 20 | 16 | 39 | 4.35 | 6 | 47 | 35-67 | 9 |
| boreal pine forest: running | 12.0 | 29.3 | 7.1 | 28.1 | 28 | 26 | 63 | 20 | 15 | 38 | 4.32 | 6 | 46 | 36-66 | 9 |
| temperate aspen | 6.9 | 25.8 | 6.5 | 24.6 | 24 | 30 | 62 | 20 | 10 | 30 | 3.12 | 8 | 35 | 27-58 | 9 |
| temperate aspen: running | 6.8 | 26.0 | 6.5 | 24.8 | 24 | 30 | 62 | 20 | 10 | 29 | 3.18 | 8 | 37 | 27-59 | 9 |
| volcanic tundra | 14.5 | 26.9 | 8.4 | 25.6 | 36 | 30 | 71 | 20 | 19 | 49 | 5.30 | 7 | 53 | 40-73 | 10 |
| volcanic tundra: running | 14.1 | 26.5 | 8.3 | 25.2 | 37 | 31 | 71 | 20 | 19 | 49 | 5.25 | 7 | 55 | 44-76 | 9 |
| burned plain | 6.2 | 25.8 | 6.4 | 24.6 | 19 | 28 | 59 | 20 | 9 | 28 | 2.84 | 7 | 34 | 25-56 | 9 |
| burned plain: running | 6.2 | 25.9 | 6.3 | 24.7 | 21 | 29 | 58 | 20 | 9 | 29 | 3.01 | 7 | 34 | 24-54 | 9 |
| geothermal caldera | 7.9 | 28.1 | 7.4 | 26.8 | 25 | 27 | 59 | 20 | 10 | 30 | 3.12 | 8 | 37 | 27-56 | 8 |
| geothermal caldera: running | 8.1 | 28.9 | 7.4 | 27.6 | 24 | 26 | 58 | 20 | 10 | 31 | 3.21 | 8 | 35 | 26-53 | 8 |
| glacial | 28.9 | 40.9 | 17.6 | 39.1 | 48 | 31 | 84 | 20 | 28 | 64 | 7.40 | 7 | 71 | 60-85 | 7 |
| glacial: running | 27.4 | 39.7 | 17.0 | 37.1 | 48 | 33 | 82 | 20 | 28 | 61 | 7.26 | 7 | 74 | 63-86 | 7 |
| taigas | 6.2 | 27.7 | 6.1 | 26.6 | 17 | 25 | 52 | 20 | 9 | 26 | 2.70 | 6 | 31 | 21-48 | 8 |
| taigas: running | 7.1 | 28.6 | 6.5 | 27.5 | 20 | 26 | 57 | 20 | 9 | 27 | 2.87 | 7 | 33 | 25-54 | 8 |
| rocky coastal | 3.9 | 21.4 | 5.5 | 20.3 | 16 | 32 | 62 | 20 | 10 | 30 | 3.09 | 5 | 34 | 25-57 | 9 |
| rocky coastal: running | 4.0 | 21.8 | 5.5 | 20.6 | 16 | 33 | 63 | 20 | 10 | 30 | 3.08 | 5 | 36 | 26-59 | 9 |
| mistward_castle: first hall | 7.6 | 22.1 | 7.2 | 21.2 | 23 | 29 | 71 | 16 | 16 | 37 | 3.90 | 6 | 40 | 27-61 | 10 |
| heaven_fortress: first hall | 4.1 | 22.0 | 6.2 | 21.2 | 15 | 26 | 56 | 15 | 12 | 25 | 2.79 | 5 | 31 | 22-48 | 8 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 2.35 | 0.36 | 1.00 | 0.25 | 0.09 | 0.00 | 0.10 | 0.14 | 0.37 | 0.00 | 0.00 | 0.30 |
| Brokenspire: square, midnight | 1.12 | 0.25 | 0.38 | 0.03 | 0.03 | 0.00 | 0.01 | 0.11 | 0.19 | 0.00 | 0.00 | 0.07 |
| Brokenspire: street, noon | 1.56 | 0.33 | 0.35 | 0.15 | 0.07 | 0.00 | 0.07 | 0.09 | 0.32 | 0.00 | 0.00 | 0.17 |
| Brokenspire: street, midnight | 1.05 | 0.29 | 0.10 | 0.01 | 0.08 | 0.00 | 0.01 | 0.07 | 0.16 | 0.00 | 0.00 | 0.14 |
| Brokenspire: inside a home, noon | 1.15 | 0.28 | 0.21 | 0.12 | 0.07 | 0.00 | 0.05 | 0.07 | 0.22 | 0.00 | 0.00 | 0.13 |
| Ashenreach: square, noon | 2.09 | 0.31 | 0.89 | 0.29 | 0.06 | 0.00 | 0.09 | 0.15 | 0.47 | 0.00 | 0.00 | 0.22 |
| Ashenreach: square, midnight | 1.09 | 0.22 | 0.37 | 0.03 | 0.02 | 0.00 | 0.03 | 0.12 | 0.22 | 0.00 | 0.00 | 0.05 |
| Ashenreach: street, noon | 1.35 | 0.29 | 0.24 | 0.17 | 0.07 | 0.00 | 0.01 | 0.06 | 0.25 | 0.00 | 0.00 | 0.17 |
| Ashenreach: street, midnight | 0.87 | 0.30 | 0.05 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.14 | 0.00 | 0.00 | 0.03 |
| Ashenreach: inside a home, noon | 1.66 | 0.29 | 0.66 | 0.24 | 0.05 | 0.00 | 0.05 | 0.14 | 0.49 | 0.00 | 0.00 | 0.11 |
| Graymourne: square, noon | 2.04 | 0.30 | 0.78 | 0.27 | 0.07 | 0.00 | 0.08 | 0.19 | 0.30 | 0.00 | 0.00 | 0.20 |
| Graymourne: square, midnight | 1.43 | 0.27 | 0.51 | 0.05 | 0.03 | 0.00 | 0.02 | 0.17 | 0.36 | 0.00 | 0.00 | 0.09 |
| Graymourne: street, noon | 1.51 | 0.32 | 0.16 | 0.07 | 0.09 | 0.00 | 0.01 | 0.09 | 0.22 | 0.00 | 0.00 | 0.17 |
| Graymourne: street, midnight | 1.06 | 0.31 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.07 | 0.07 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.98 | 0.30 | 0.62 | 0.10 | 0.05 | 0.00 | 0.07 | 0.16 | 0.43 | 0.00 | 0.00 | 0.12 |
| Vel Morrath: square, noon | 2.02 | 0.28 | 0.82 | 0.22 | 0.07 | 0.00 | 0.05 | 0.13 | 0.54 | 0.00 | 0.00 | 0.28 |
| Vel Morrath: square, midnight | 1.09 | 0.24 | 0.38 | 0.03 | 0.02 | 0.00 | 0.02 | 0.12 | 0.56 | 0.00 | 0.00 | 0.04 |
| Vel Morrath: street, noon | 1.79 | 0.29 | 0.43 | 0.28 | 0.08 | 0.00 | 0.05 | 0.10 | 0.27 | 0.00 | 0.00 | 0.21 |
| Vel Morrath: street, midnight | 1.09 | 0.25 | 0.09 | 0.01 | 0.06 | 0.00 | 0.01 | 0.08 | 0.15 | 0.00 | 0.00 | 0.15 |
| Vel Morrath: inside a home, noon | 1.88 | 0.30 | 0.66 | 0.40 | 0.04 | 0.00 | 0.05 | 0.11 | 0.51 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: square, noon | 2.26 | 0.33 | 0.89 | 0.30 | 0.07 | 0.00 | 0.12 | 0.16 | 0.71 | 0.00 | 0.00 | 0.20 |
| Kethrys Spire: square, midnight | 1.37 | 0.32 | 0.43 | 0.05 | 0.03 | 0.00 | 0.02 | 0.14 | 0.32 | 0.00 | 0.00 | 0.04 |
| Kethrys Spire: street, midnight | 0.91 | 0.30 | 0.06 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.18 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.75 | 0.30 | 0.46 | 0.24 | 0.05 | 0.00 | 0.05 | 0.10 | 0.31 | 0.00 | 0.00 | 0.15 |
| Heaven: square, noon | 2.71 | 1.10 | 0.60 | 0.05 | 0.06 | 0.00 | 0.07 | 0.13 | 0.76 | 0.23 | 0.00 | 0.15 |
| Heaven: square, midnight | 1.53 | 0.68 | 0.26 | 0.02 | 0.02 | 0.00 | 0.03 | 0.10 | 0.27 | 1.45 | 0.00 | 0.02 |
| Heaven: street, noon | 1.59 | 0.57 | 0.09 | 0.04 | 0.06 | 0.00 | 0.01 | 0.06 | 0.36 | 0.18 | 0.00 | 0.12 |
| Heaven: street, midnight | 1.10 | 0.52 | 0.04 | 0.01 | 0.03 | 0.00 | 0.00 | 0.05 | 0.13 | 1.22 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.88 | 0.68 | 0.34 | 0.04 | 0.04 | 0.00 | 0.07 | 0.10 | 0.40 | 0.31 | 0.00 | 0.08 |
| grasslands | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.47 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.32 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.44 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.49 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.30 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.68 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.35 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.24 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.22 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.37 | 0.14 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.78 | 0.15 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.33 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.36 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.35 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.30 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.41 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.33 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.43 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 2.27 | 0.31 | 1.01 | 0.48 | 0.06 | 0.00 | 0.09 | 0.15 | 0.54 | 0.00 | 0.00 | 0.18 |
| glacial: running | 2.16 | 0.33 | 0.79 | 0.30 | 0.08 | 0.00 | 0.08 | 0.14 | 0.63 | 0.00 | 0.00 | 0.24 |
| taigas | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.43 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 37.4 | 5.37 | 8.10 | 9.86 | 0.16 | 0.14 | 2.15 | 1.71 | 8.43 | 1.75 | 2.80 | 5.26 | 1721 | 6946 | 125 / 720 |
| Brokenspire: square, midnight | 28.7 | 0.03 | 6.54 | 9.85 | 0.28 | 0.25 | 0.98 | 1.77 | 8.44 | 4.33 | 2.24 | 4.30 | 1921 | 6155 | 90 / 730 |
| Brokenspire: street, noon | 34.9 | 7.28 | 10.10 | 8.72 | 0.14 | 0.12 | 1.07 | 1.59 | 8.34 | 1.37 | 1.75 | 3.93 | 2318 | 9968 | 144 / 769 |
| Brokenspire: street, midnight | 28.3 | 0.03 | 7.49 | 5.50 | 0.18 | 0.18 | 0.61 | 1.62 | 8.30 | 1.84 | 2.88 | 2.96 | 2263 | 7729 | 111 / 758 |
| Brokenspire: inside a home, noon | 29.7 | 7.51 | 4.03 | 8.77 | 0.06 | 0.11 | 0.97 | 1.58 | 8.23 | 1.48 | 0.72 | 4.35 | 776 | 1421 | 101 / 764 |
| Ashenreach: square, noon | 36.7 | 6.21 | 7.63 | 9.57 | 0.18 | 0.13 | 2.59 | 1.77 | 8.44 | 1.56 | 2.27 | 5.46 | 1825 | 8871 | 169 / 738 |
| Ashenreach: square, midnight | 28.7 | 0.02 | 5.84 | 7.75 | 0.18 | 0.18 | 0.75 | 1.66 | 8.23 | 2.31 | 2.65 | 4.46 | 1465 | 3864 | 82 / 747 |
| Ashenreach: street, noon | 29.6 | 5.19 | 4.71 | 9.15 | 0.19 | 0.14 | 0.51 | 1.67 | 8.29 | 1.38 | 2.45 | 4.01 | 941 | 3614 | 42 / 758 |
| Ashenreach: street, midnight | 25.7 | 0.02 | 4.76 | 6.91 | 0.19 | 0.19 | 0.38 | 1.68 | 8.32 | 2.05 | 2.67 | 3.35 | 1338 | 3840 | 30 / 759 |
| Ashenreach: inside a home, noon | 28.0 | 5.74 | 3.24 | 7.54 | 0.11 | 0.33 | 0.88 | 1.58 | 8.24 | 1.82 | 0.33 | 4.41 | 1006 | 1331 | 67 / 773 |
| Graymourne: square, noon | 35.6 | 6.43 | 8.73 | 10.96 | 0.17 | 0.12 | 2.23 | 1.75 | 8.36 | 1.60 | 1.42 | 5.36 | 1415 | 6717 | 110 / 659 |
| Graymourne: square, midnight | 31.7 | 0.02 | 6.52 | 7.46 | 0.20 | 0.21 | 2.67 | 1.69 | 8.31 | 2.35 | 2.37 | 4.32 | 1823 | 8109 | 112 / 666 |
| Graymourne: street, noon | 29.3 | 5.29 | 5.68 | 8.38 | 0.17 | 0.14 | 1.51 | 1.63 | 8.23 | 1.45 | 1.30 | 3.30 | 914 | 5143 | 24 / 670 |
| Graymourne: street, midnight | 24.7 | 0.02 | 5.24 | 6.51 | 0.16 | 0.20 | 1.32 | 1.60 | 8.32 | 1.88 | 1.91 | 2.65 | 1246 | 4761 | 18 / 662 |
| Graymourne: inside a home, noon | 29.8 | 7.89 | 2.87 | 9.48 | 0.06 | 0.34 | 1.81 | 1.60 | 8.26 | 1.85 | 0.35 | 3.57 | 814 | 1553 | 41 / 671 |
| Vel Morrath: square, noon | 36.2 | 6.88 | 6.85 | 10.51 | 0.19 | 0.12 | 1.84 | 1.81 | 8.30 | 1.46 | 2.52 | 5.91 | 1432 | 7419 | 170 / 815 |
| Vel Morrath: square, midnight | 28.2 | 0.02 | 5.86 | 8.94 | 0.30 | 0.21 | 1.14 | 1.81 | 8.28 | 2.42 | 2.02 | 4.65 | 1513 | 4779 | 108 / 817 |
| Vel Morrath: street, noon | 31.5 | 6.49 | 7.91 | 8.25 | 0.14 | 0.16 | 0.99 | 1.69 | 11.20 | 1.54 | 0.48 | 4.07 | 1980 | 7645 | 128 / 823 |
| Vel Morrath: street, midnight | 26.3 | 0.03 | 6.55 | 6.11 | 0.14 | 0.23 | 0.56 | 1.65 | 8.38 | 2.14 | 1.13 | 3.45 | 2140 | 6325 | 102 / 818 |
| Vel Morrath: inside a home, noon | 29.5 | 7.32 | 4.54 | 9.48 | 0.09 | 0.27 | 0.74 | 1.58 | 8.30 | 2.06 | 0.45 | 4.19 | 1331 | 2163 | 47 / 821 |
| Kethrys Spire: square, noon | 39.8 | 7.90 | 8.95 | 11.55 | 0.17 | 0.14 | 2.07 | 1.75 | 8.26 | 2.39 | 1.02 | 9.22 | 2582 | 9565 | 166 / 784 |
| Kethrys Spire: square, midnight | 30.2 | 0.02 | 5.66 | 13.71 | 0.18 | 0.31 | 0.99 | 1.81 | 8.36 | 3.72 | 1.61 | 10.95 | 2530 | 5580 | 115 / 793 |
| Kethrys Spire: street, midnight | 25.2 | 0.02 | 5.21 | 7.48 | 0.17 | 0.18 | 0.42 | 1.73 | 8.24 | 1.89 | 1.52 | 3.74 | 1342 | 4494 | 33 / 816 |
| Kethrys Spire: inside a home, noon | 27.8 | 6.09 | 2.74 | 7.59 | 0.06 | 0.12 | 0.57 | 1.64 | 8.27 | 1.49 | 0.58 | 5.51 | 919 | 1219 | 40 / 823 |
| Heaven: square, noon | 35.5 | 6.07 | 5.82 | 9.74 | 1.48 | 2.06 | 2.11 | 2.59 | 8.45 | 1.25 | 2.70 | 4.75 | 1879 | 5903 | 90 / 553 |
| Heaven: square, midnight | 26.7 | 0.03 | 4.13 | 8.10 | 1.17 | 0.17 | 0.91 | 1.55 | 8.48 | 1.85 | 1.96 | 3.12 | 1786 | 3448 | 45 / 535 |
| Heaven: street, noon | 28.5 | 3.52 | 3.06 | 8.90 | 1.53 | 1.34 | 1.40 | 1.58 | 8.41 | 1.61 | 2.31 | 2.88 | 1380 | 3520 | 34 / 556 |
| Heaven: street, midnight | 25.1 | 0.03 | 2.94 | 8.57 | 1.33 | 0.17 | 1.36 | 1.53 | 8.31 | 2.10 | 1.94 | 2.92 | 1707 | 3463 | 28 / 533 |
| Heaven: inside a home, noon | 26.2 | 4.08 | 3.11 | 8.16 | 0.79 | 0.14 | 1.26 | 1.51 | 8.30 | 1.56 | 0.32 | 3.27 | 1230 | 1532 | 33 / 557 |
| grasslands | 27.2 | 3.85 | 4.65 | 9.91 | 0.23 | 0.00 | 0.12 | 1.62 | 8.52 | 0.55 | 4.55 | 2.20 | 703 | 708 | 3 / 274 |
| grasslands: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 722 | 626 | 2 / 299 |
| meadows | 26.9 | 7.64 | 3.72 | 11.94 | 0.17 | 0.00 | 0.16 | 1.65 | 8.31 | 0.61 | 1.31 | 2.32 | 735 | 1198 | 23 / 248 |
| meadows: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 698 | 1186 | 18 / 248 |
| farms | 26.6 | 3.83 | 3.95 | 9.52 | 0.19 | 0.00 | 0.26 | 1.63 | 8.28 | 0.53 | 4.60 | 2.56 | 800 | 1624 | 21 / 265 |
| farms: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 755 | 1455 | 21 / 265 |
| savannahs | 25.5 | 2.99 | 3.17 | 5.09 | 0.26 | 0.00 | 0.19 | 1.53 | 8.42 | 0.49 | 5.37 | 1.87 | 697 | 1129 | 9 / 188 |
| savannahs: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 667 | 1034 | 8 / 188 |
| hills | 26.5 | 4.30 | 3.88 | 11.22 | 0.17 | 0.00 | 0.14 | 1.62 | 8.31 | 0.56 | 4.36 | 2.02 | 637 | 1328 | 10 / 197 |
| hills: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 596 | 786 | 5 / 197 |
| mountains | 22.2 | 2.56 | 3.01 | 5.78 | 0.16 | 0.14 | 0.07 | 1.53 | 8.67 | 0.55 | 3.32 | 1.75 | 395 | 436 | 1 / 97 |
| mountains: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 395 | 548 | 1 / 97 |
| tundras | 28.0 | 4.31 | 5.39 | 8.12 | 0.17 | 0.00 | 0.98 | 1.67 | 8.53 | 0.49 | 4.39 | 2.15 | 785 | 5146 | 30 / 201 |
| tundras: running | 28.4 | - | - | - | - | - | - | - | - | - | - | - | 861 | 4974 | 32 / 214 |
| plains | 26.6 | 3.22 | 3.73 | 6.57 | 0.24 | 0.13 | 0.36 | 1.59 | 8.26 | 0.50 | 4.96 | 2.38 | 924 | 1275 | 31 / 409 |
| plains: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 816 | 884 | 16 / 409 |
| pine forests | 26.7 | 5.63 | 5.19 | 7.44 | 0.12 | 0.14 | 0.14 | 1.63 | 8.43 | 0.57 | 1.70 | 2.15 | 694 | 485 | 5 / 282 |
| pine forests: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 654 | 497 | 4 / 282 |
| temperate autumn forests | 30.1 | 8.67 | 5.18 | 12.01 | 1.17 | 0.01 | 0.55 | 1.74 | 8.46 | 1.60 | 0.71 | 2.27 | 563 | 612 | 3 / 244 |
| temperate autumn forests: running | 30.0 | - | - | - | - | - | - | - | - | - | - | - | 692 | 535 | 2 / 299 |
| marshes | 26.0 | 4.14 | 2.92 | 7.98 | 0.20 | 0.00 | 0.31 | 1.66 | 8.27 | 0.58 | 4.69 | 1.95 | 790 | 1019 | 1 / 154 |
| marshes: running | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 807 | 825 | 1 / 160 |
| wetlands | 29.4 | 6.32 | 3.83 | 7.36 | 0.18 | 0.01 | 0.17 | 1.61 | 8.32 | 1.32 | 4.33 | 2.20 | 734 | 911 | 5 / 226 |
| wetlands: running | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 705 | 838 | 5 / 226 |
| mountains and peaks | 22.7 | 3.42 | 3.00 | 7.35 | 0.09 | 0.01 | 0.09 | 1.63 | 8.60 | 1.54 | 1.18 | 2.00 | 454 | 1052 | 3 / 98 |
| mountains and peaks: running | 22.4 | - | - | - | - | - | - | - | - | - | - | - | 389 | 670 | 2 / 98 |
| volcanoes | 20.6 | 2.82 | 2.66 | 5.72 | 0.08 | 0.00 | 0.61 | 1.61 | 8.23 | 0.51 | 0.60 | 2.62 | 588 | 740 | 9 / 658 |
| volcanoes: running | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 609 | 709 | 11 / 668 |
| coastal regions | 27.0 | 4.26 | 3.57 | 6.61 | 0.22 | 0.00 | 0.15 | 1.50 | 8.38 | 0.48 | 5.90 | 2.01 | 743 | 2971 | 34 / 130 |
| coastal regions: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 721 | 3119 | 37 / 130 |
| arctic regions | 24.3 | 3.48 | 2.36 | 6.42 | 0.19 | 0.00 | 1.43 | 1.49 | 8.26 | 0.58 | 4.35 | 1.63 | 581 | 909 | 2 / 174 |
| arctic regions: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 605 | 2606 | 6 / 174 |
| canyons | 24.3 | 3.40 | 3.53 | 5.76 | 0.18 | 0.14 | 0.21 | 1.52 | 8.31 | 0.48 | 3.56 | 1.99 | 892 | 1600 | 30 / 428 |
| canyons: running | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 861 | 1356 | 27 / 428 |
| mesas | 24.4 | 2.96 | 2.79 | 7.08 | 0.19 | 0.00 | 0.19 | 1.66 | 8.50 | 0.48 | 4.70 | 1.99 | 710 | 1082 | 16 / 360 |
| mesas: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 653 | 961 | 14 / 388 |
| canyon networks | 20.5 | 2.14 | 2.49 | 6.00 | 0.11 | 0.17 | 0.16 | 1.61 | 8.68 | 0.53 | 1.57 | 1.96 | 572 | 436 | 1 / 277 |
| cold steppes | 25.1 | 4.14 | 3.50 | 8.15 | 0.18 | 0.00 | 0.16 | 1.65 | 8.76 | 0.57 | 3.79 | 2.02 | 626 | 683 | 1 / 194 |
| cold steppes: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 679 | 1429 | 9 / 194 |
| highland moorland | 24.4 | 3.58 | 3.57 | 8.81 | 0.23 | 0.00 | 0.46 | 1.56 | 8.58 | 0.52 | 3.65 | 2.00 | 675 | 1724 | 6 / 233 |
| highland moorland: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 676 | 1541 | 6 / 244 |
| boreal pine forest | 27.7 | 5.88 | 5.04 | 7.58 | 0.13 | 0.12 | 0.63 | 1.59 | 8.53 | 0.55 | 2.23 | 2.02 | 666 | 533 | 2 / 299 |
| boreal pine forest: running | 28.1 | - | - | - | - | - | - | - | - | - | - | - | 662 | 692 | 5 / 299 |
| temperate aspen | 24.6 | 4.05 | 3.76 | 7.00 | 0.20 | 0.15 | 0.15 | 1.63 | 8.45 | 0.53 | 2.18 | 2.40 | 634 | 683 | 14 / 234 |
| temperate aspen: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 610 | 676 | 13 / 234 |
| volcanic tundra | 25.6 | 2.99 | 3.37 | 5.25 | 0.19 | 0.14 | 1.03 | 1.61 | 8.28 | 0.47 | 4.36 | 2.25 | 834 | 4378 | 26 / 280 |
| volcanic tundra: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 702 | 3171 | 19 / 280 |
| burned plain | 24.6 | 2.91 | 2.69 | 5.04 | 0.19 | 0.14 | 0.14 | 1.50 | 8.43 | 0.48 | 5.07 | 1.92 | 649 | 907 | 3 / 210 |
| burned plain: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 616 | 831 | 6 / 210 |
| geothermal caldera | 26.8 | 2.55 | 3.97 | 5.65 | 0.26 | 0.16 | 1.64 | 1.52 | 8.47 | 0.48 | 4.76 | 2.01 | 774 | 6066 | 21 / 287 |
| geothermal caldera: running | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 847 | 7521 | 25 / 302 |
| glacial | 39.1 | 7.26 | 10.04 | 12.39 | 0.19 | 0.12 | 2.15 | 1.67 | 8.28 | 1.55 | 1.25 | 7.44 | 1756 | 8984 | 154 / 779 |
| glacial: running | 37.1 | - | - | - | - | - | - | - | - | - | - | - | 1450 | 4892 | 104 / 811 |
| taigas | 26.6 | 5.70 | 4.85 | 8.34 | 0.13 | 0.13 | 0.41 | 1.62 | 8.41 | 0.52 | 1.71 | 1.87 | 609 | 1295 | 7 / 183 |
| taigas: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 620 | 1278 | 6 / 203 |
| rocky coastal | 20.3 | 2.98 | 3.18 | 6.05 | 0.10 | 0.00 | 0.06 | 1.63 | 8.68 | 0.51 | 0.70 | 1.79 | 451 | 1100 | 7 / 203 |
| rocky coastal: running | 20.6 | - | - | - | - | - | - | - | - | - | - | - | 440 | 1061 | 7 / 203 |
| mistward_castle: first hall | 21.2 | 0.03 | 1.95 | 7.81 | 0.18 | 0.27 | 0.16 | 1.85 | 8.28 | 3.75 | 0.23 | 2.59 | 378 | 112 | 2 / 31 |
| heaven_fortress: first hall | 21.2 | 0.03 | 1.61 | 8.78 | 0.05 | 0.30 | 0.33 | 1.79 | 8.57 | 3.28 | 0.22 | 2.47 | 239 | 99 | 2 / 31 |

### 1920x1080 (Development, crowd Medium)

Measured 2026-12-11 03:42 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST26_after_dev_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.3 | 46.0 | 48.9 | 27.9 | 39.3 | 21.2 | 37.4 | 380 | 0.0, -0.1 | farms | -8 % |
| Brokenspire: square, midnight | 32.2 | 35.0 | 38.9 | 19.6 | 31.0 | 14.8 | 29.2 | 484 | 0.0, -0.1 | farms | -5 % |
| Brokenspire: street, noon | 28.3 | 38.9 | 40.3 | 23.6 | 35.4 | 11.9 | 33.8 | 424 | 0.0, -0.2 | farms | +1 % |
| Brokenspire: street, midnight | 34.4 | 31.4 | 32.7 | 19.1 | 29.1 | 10.5 | 27.7 | 517 | 0.0, -0.2 | farms | -1 % |
| Brokenspire: inside a home, noon | 31.1 | 37.4 | 38.9 | 22.1 | 32.2 | 12.4 | 30.7 | 466 | 0.0, -0.0 | farms | -13 % |
| Ashenreach: square, noon | 26.7 | 42.0 | 75.4 | 23.1 | 37.3 | 16.4 | 35.2 | 402 | 35.0, -0.1 | burned plain | -6 % |
| Ashenreach: square, midnight | 30.4 | 37.0 | 40.9 | 23.6 | 32.9 | 16.7 | 31.2 | 456 | 35.0, -0.1 | burned plain | -3 % |
| Ashenreach: street, noon | 31.3 | 35.1 | 36.2 | 18.8 | 31.9 | 12.4 | 30.5 | 470 | 35.0, -0.2 | burned plain | -5 % |
| Ashenreach: street, midnight | 37.0 | 29.0 | 29.7 | 14.6 | 27.0 | 10.2 | 25.7 | 555 | 35.0, -0.2 | burned plain | -1 % |
| Ashenreach: inside a home, noon | 32.8 | 33.9 | 34.9 | 22.1 | 30.1 | 13.8 | 28.8 | 493 | 35.0, -0.1 | burned plain | -8 % |
| Graymourne: square, noon | 25.7 | 44.6 | 54.0 | 21.4 | 38.9 | 16.0 | 37.1 | 386 | 99.0, -0.0 | coastal regions | -6 % |
| Graymourne: square, midnight | 30.7 | 37.1 | 42.3 | 21.4 | 32.6 | 14.6 | 30.9 | 461 | 99.0, -0.0 | coastal regions | +5 % |
| Graymourne: street, noon | 32.2 | 34.6 | 36.6 | 18.7 | 31.0 | 11.2 | 29.5 | 483 | 98.9, -0.0 | coastal regions | -2 % |
| Graymourne: street, midnight | 37.9 | 28.3 | 31.6 | 14.1 | 26.3 | 9.3 | 24.9 | 570 | 98.9, -0.0 | coastal regions | +1 % |
| Graymourne: inside a home, noon | 32.0 | 35.3 | 36.5 | 19.4 | 31.2 | 12.5 | 29.8 | 480 | 99.0, -0.0 | coastal regions | -6 % |
| Vel Morrath: square, noon | 27.0 | 41.2 | 43.5 | 21.5 | 37.0 | 17.4 | 35.4 | 405 | 27.5, 37.6 | mountains | +3 % |
| Vel Morrath: square, midnight | 33.0 | 33.6 | 35.6 | 19.0 | 30.3 | 15.2 | 28.8 | 496 | 27.5, 37.6 | mountains | +2 % |
| Vel Morrath: street, noon | 32.9 | 34.0 | 37.9 | 18.9 | 30.3 | 11.8 | 28.9 | 494 | 27.5, 37.7 | mountains | -1 % |
| Vel Morrath: street, midnight | 35.8 | 30.1 | 32.6 | 17.8 | 27.9 | 10.7 | 26.5 | 538 | 27.5, 37.7 | mountains | -4 % |
| Vel Morrath: inside a home, noon | 32.3 | 35.6 | 39.3 | 19.0 | 30.8 | 13.5 | 29.3 | 486 | 27.5, 37.6 | mountains | -15 % |
| Kethrys Spire: square, noon | 22.1 | 57.9 | 63.3 | 31.0 | 45.0 | 19.9 | 43.2 | 333 | 76.3, -35.0 | glacial | -12 % |
| Kethrys Spire: square, midnight | 30.5 | 37.3 | 39.0 | 25.9 | 32.6 | 15.9 | 29.9 | 459 | 76.3, -35.0 | glacial | +2 % |
| Kethrys Spire: street, noon | 29.1 | 37.7 | 42.0 | 22.4 | 34.3 | 13.2 | 32.9 | 437 | 76.3, -35.1 | glacial | -9 % |
| Kethrys Spire: street, midnight | 37.5 | 28.8 | 29.7 | 16.7 | 26.7 | 10.5 | 25.3 | 562 | 76.3, -35.1 | glacial | +4 % |
| Kethrys Spire: inside a home, noon | 33.4 | 34.2 | 36.7 | 22.5 | 29.7 | 12.8 | 27.8 | 502 | 76.3, -35.0 | glacial | -9 % |
| Heaven: square, noon | 26.8 | 44.0 | 52.5 | 16.3 | 37.3 | 14.8 | 35.1 | 403 | 57.1, -55.5 | volcanoes | -2 % |
| Heaven: square, midnight | 33.6 | 33.4 | 35.4 | 16.6 | 29.8 | 11.7 | 28.2 | 504 | 57.1, -55.5 | volcanoes | +0 % |
| Heaven: street, noon | 33.1 | 34.0 | 37.9 | 18.4 | 30.2 | 11.3 | 28.4 | 497 | 57.1, -55.6 | volcanoes | -1 % |
| Heaven: street, midnight | 36.9 | 29.7 | 32.6 | 17.2 | 27.1 | 10.7 | 25.3 | 554 | 57.1, -55.6 | volcanoes | +9 % |
| Heaven: inside a home, noon | 36.0 | 31.5 | 33.0 | 16.1 | 27.8 | 11.2 | 26.2 | 540 | 57.1, -55.5 | volcanoes | +1 % |
| grasslands | 35.5 | 30.7 | 31.7 | 7.0 | 28.1 | 7.3 | 26.9 | 534 | 4.5, -0.4 | grasslands | +2 % |
| grasslands: running | 35.1 | 30.8 | 32.4 | 7.4 | 28.4 | 7.1 | 27.3 | 1054 | 4.4, -0.3 (106 m run) | grasslands | +2 % |
| meadows | 35.3 | 30.4 | 32.1 | 6.5 | 28.3 | 6.8 | 26.9 | 531 | 6.4, 5.9 | meadows | -1 % |
| meadows: running | 38.7 | 28.8 | 30.4 | 6.3 | 25.8 | 6.6 | 24.4 | 1163 | 6.4, 6.0 (104 m run) | meadows | -0 % |
| farms | 35.9 | 30.3 | 31.5 | 8.0 | 27.9 | 7.3 | 26.6 | 539 | 1.5, -1.2 | farms | -2 % |
| farms: running | 35.1 | 30.9 | 32.1 | 8.0 | 28.5 | 7.3 | 27.2 | 1053 | 1.6, -1.1 (104 m run) | farms | -2 % |
| savannahs | 37.5 | 29.0 | 30.2 | 6.6 | 26.7 | 6.6 | 25.5 | 563 | -6.8, -17.3 | savannahs | -3 % |
| savannahs: running | 37.2 | 29.1 | 30.5 | 6.5 | 26.9 | 6.6 | 25.7 | 1115 | -6.6, -17.3 (105 m run) | savannahs | -2 % |
| hills | 34.9 | 30.9 | 32.3 | 6.6 | 28.7 | 7.2 | 27.5 | 523 | -9.7, 5.3 | hills | -4 % |
| hills: running | 37.5 | 30.1 | 31.6 | 6.3 | 26.7 | 6.8 | 25.5 | 1125 | -9.7, 5.3 (24 m run) | hills | -2 % |
| mountains | 42.7 | 25.6 | 26.4 | 3.7 | 23.4 | 5.6 | 22.3 | 642 | 10.5, 0.4 | mountains | -3 % |
| mountains: running | 40.2 | 27.3 | 28.7 | 3.5 | 24.9 | 5.8 | 23.7 | 1206 | 10.5, 0.5 (104 m run) | mountains | -3 % |
| tundras | 35.4 | 30.3 | 31.4 | 14.2 | 28.3 | 8.3 | 26.9 | 531 | 59.3, -10.2 | tundras | +2 % |
| tundras: running | 34.7 | 31.3 | 34.5 | 15.4 | 28.6 | 8.8 | 27.4 | 1040 | 59.4, -10.2 (105 m run) | tundras | +1 % |
| plains | 34.1 | 31.7 | 32.9 | 10.2 | 29.4 | 8.1 | 28.1 | 511 | 0.7, -8.0 | plains | -5 % |
| plains: running | 40.8 | 29.7 | 31.2 | 10.3 | 24.5 | 8.3 | 23.2 | 1225 | 0.7, -7.9 (58 m run) | plains | -4 % |
| pine forests | 35.7 | 29.8 | 30.4 | 7.2 | 28.0 | 6.9 | 26.8 | 536 | 31.2, -16.9 | pine forests | -2 % |
| pine forests: running | 34.8 | 31.1 | 32.3 | 7.0 | 28.7 | 6.9 | 27.5 | 1046 | 31.3, -17.0 (105 m run) | pine forests | -1 % |
| temperate autumn forests | 31.5 | 38.8 | 40.4 | 7.0 | 31.7 | 7.3 | 30.3 | 474 | 13.3, -38.6 | temperate autumn forests | -2 % |
| temperate autumn forests: running | 31.9 | 39.0 | 40.8 | 8.3 | 31.0 | 7.6 | 29.9 | 959 | 13.3, -38.6 (106 m run) | temperate autumn forests | -1 % |
| marshes | 37.6 | 28.5 | 29.4 | 6.3 | 26.6 | 6.7 | 25.3 | 565 | 24.6, 13.0 | marshes | -1 % |
| marshes: running | 37.8 | 28.5 | 30.0 | 6.5 | 26.4 | 6.8 | 25.2 | 1135 | 24.7, 13.0 (90 m run) | marshes | -1 % |
| wetlands | 33.0 | 32.1 | 33.4 | 7.3 | 30.3 | 6.9 | 29.0 | 496 | 20.7, 18.4 | wetlands | -1 % |
| wetlands: running | 36.2 | 31.4 | 33.5 | 6.8 | 27.6 | 6.8 | 26.4 | 1088 | 20.7, 18.5 (90 m run) | wetlands | -1 % |
| mountains and peaks | 42.4 | 25.5 | 26.4 | 3.2 | 23.6 | 5.6 | 22.4 | 637 | -15.1, -17.9 | mountains and peaks | -1 % |
| mountains and peaks: running | 42.6 | 25.7 | 27.3 | 3.5 | 23.5 | 5.7 | 22.2 | 1277 | -15.1, -17.8 (71 m run) | mountains and peaks | -1 % |
| volcanoes | 17.1 | 62.4 | 65.2 | 58.3 | 52.1 | 13.1 | 20.6 | 300 | 61.6, -55.5 | volcanoes | -6 % |
| volcanoes: running | 16.3 | 68.0 | 79.2 | 61.0 | 53.1 | 13.5 | 21.4 | 489 | 61.5, -55.4 (105 m run) | volcanoes | -6 % |
| coastal regions | 35.9 | 30.4 | 32.3 | 5.8 | 27.8 | 6.8 | 26.6 | 539 | -30.8, -1.3 | coastal regions | -1 % |
| coastal regions: running | 36.8 | 30.0 | 31.6 | 5.8 | 27.2 | 6.9 | 25.9 | 1104 | -30.7, -1.2 (105 m run) | coastal regions | -0 % |
| arctic regions | 40.1 | 27.2 | 28.1 | 5.2 | 24.9 | 6.6 | 23.7 | 602 | 84.0, 19.0 | arctic regions | +0 % |
| arctic regions: running | 39.4 | 27.4 | 28.4 | 5.0 | 25.4 | 6.5 | 24.1 | 1182 | 83.9, 19.1 (106 m run) | arctic regions | -0 % |
| canyons | 40.0 | 26.7 | 27.9 | 7.9 | 25.0 | 7.2 | 23.8 | 601 | -8.0, -8.7 | canyons | -1 % |
| canyons: running | 39.9 | 27.1 | 28.6 | 7.7 | 25.1 | 7.1 | 23.9 | 1197 | -8.1, -8.8 (105 m run) | canyons | -1 % |
| mesas | 39.0 | 27.6 | 28.9 | 7.4 | 25.6 | 6.7 | 24.4 | 586 | -16.4, 4.6 | mesas | -1 % |
| mesas: running | 38.5 | 28.3 | 29.9 | 8.3 | 25.9 | 7.4 | 24.8 | 1156 | -16.3, 4.6 (104 m run) | mesas | -1 % |
| canyon networks | 46.4 | 23.5 | 24.4 | 6.0 | 21.5 | 6.2 | 20.4 | 697 | -13.0, -2.9 | canyon networks | -1 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes: running | 37.5 | 28.7 | 29.6 | 5.9 | 26.7 | 6.7 | 25.5 | 1124 | 39.9, 34.7 (105 m run) | cold steppes | -1 % |
| highland moorland | 38.2 | 28.1 | 29.3 | 8.3 | 26.2 | 7.7 | 24.9 | 573 | 26.6, 19.2 | highland moorland | +1 % |
| highland moorland: running | 38.0 | 28.6 | 29.9 | 8.6 | 26.3 | 7.6 | 25.0 | 1139 | 26.7, 19.3 (105 m run) | highland moorland | +2 % |
| boreal pine forest | 34.5 | 30.8 | 31.7 | 11.8 | 28.9 | 7.3 | 27.7 | 519 | 52.6, -23.5 | boreal pine forest | -1 % |
| boreal pine forest: running | 34.1 | 31.2 | 32.3 | 11.9 | 29.3 | 7.4 | 28.0 | 1024 | 52.5, -23.5 (105 m run) | boreal pine forest | -1 % |
| temperate aspen | 38.7 | 28.2 | 29.4 | 6.9 | 25.8 | 6.9 | 24.6 | 581 | 31.2, -10.3 | temperate aspen | -1 % |
| temperate aspen: running | 38.5 | 28.6 | 29.8 | 6.8 | 26.0 | 6.9 | 24.8 | 1155 | 31.3, -10.2 (106 m run) | temperate aspen | -1 % |
| volcanic tundra | 37.0 | 29.4 | 30.9 | 14.9 | 27.0 | 9.2 | 25.6 | 555 | 61.5, -0.8 | volcanic tundra | -1 % |
| volcanic tundra: running | 37.6 | 29.0 | 30.4 | 14.0 | 26.6 | 8.7 | 25.2 | 1128 | 61.6, -0.8 (105 m run) | volcanic tundra | -1 % |
| burned plain | 38.7 | 28.3 | 29.9 | 6.2 | 25.9 | 6.4 | 24.7 | 580 | 37.5, 0.0 | burned plain | -1 % |
| burned plain: running | 38.6 | 28.0 | 29.2 | 6.1 | 25.9 | 6.4 | 24.8 | 1157 | 37.5, 0.1 (105 m run) | burned plain | -1 % |
| geothermal caldera | 35.5 | 29.9 | 30.7 | 7.9 | 28.2 | 7.6 | 26.9 | 533 | 27.8, -43.8 | geothermal caldera | -1 % |
| geothermal caldera: running | 34.5 | 31.5 | 32.8 | 8.3 | 28.9 | 7.8 | 27.6 | 1037 | 27.9, -43.8 (106 m run) | geothermal caldera | -1 % |
| glacial | 26.7 | 42.4 | 46.4 | 26.7 | 37.5 | 18.9 | 35.7 | 400 | 76.3, -35.0 | glacial | +0 % |
| glacial: running | 25.7 | 47.4 | 54.3 | 29.1 | 38.8 | 19.0 | 36.7 | 770 | 76.3, -35.0 (6 m run) | glacial | -13 % |
| taigas | 35.9 | 29.4 | 30.2 | 6.3 | 27.8 | 6.6 | 26.7 | 540 | 67.6, 20.8 | taigas | -1 % |
| taigas: running | 34.8 | 31.4 | 33.3 | 7.1 | 28.7 | 6.8 | 27.5 | 1046 | 67.7, 20.9 (106 m run) | taigas | -1 % |
| rocky coastal | 46.6 | 23.6 | 24.7 | 3.9 | 21.4 | 5.8 | 20.3 | 700 | -22.9, -13.1 | rocky coastal | -1 % |
| rocky coastal: running | 45.8 | 23.8 | 24.7 | 3.8 | 21.8 | 5.8 | 20.6 | 1374 | -22.8, -13.1 (106 m run) | rocky coastal | -1 % |
| mistward_castle: first hall | 45.0 | 23.7 | 24.8 | 8.0 | 22.2 | 7.8 | 21.1 | 676 | 0.0, 0.0 | - | -1 % |
| heaven_fortress: first hall | 45.3 | 23.3 | 24.1 | 4.2 | 22.1 | 6.5 | 21.1 | 681 | 0.0, 0.0 | - | -1 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.9 | 39.3 | 21.2 | 37.4 | 51 | 43 | 96 | 16 | 33 | 62 | 8.92 | 6 | 95 | 92-98 | 2 |
| Brokenspire: square, midnight | 19.5 | 31.0 | 14.8 | 29.2 | 49 | 33 | 89 | 16 | 33 | 60 | 7.33 | 7 | 78 | 70-89 | 5 |
| Brokenspire: street, noon | 23.6 | 35.4 | 11.9 | 33.8 | 43 | 30 | 66 | 16 | 37 | 63 | 7.45 | 6 | 75 | 67-86 | 6 |
| Brokenspire: street, midnight | 19.1 | 29.1 | 10.5 | 27.7 | 46 | 33 | 74 | 16 | 35 | 62 | 7.24 | 6 | 74 | 66-87 | 6 |
| Brokenspire: inside a home, noon | 22.1 | 32.2 | 12.4 | 30.7 | 47 | 32 | 75 | 16 | 36 | 65 | 7.43 | 6 | 75 | 67-87 | 6 |
| Ashenreach: square, noon | 23.1 | 37.3 | 16.4 | 35.2 | 48 | 34 | 82 | 16 | 32 | 59 | 6.98 | 7 | 70 | 59-84 | 8 |
| Ashenreach: square, midnight | 23.6 | 32.9 | 16.7 | 31.2 | 49 | 34 | 81 | 16 | 36 | 65 | 7.44 | 7 | 75 | 68-90 | 6 |
| Ashenreach: street, noon | 18.8 | 31.9 | 12.4 | 30.5 | 45 | 35 | 73 | 16 | 32 | 60 | 6.89 | 7 | 71 | 63-85 | 7 |
| Ashenreach: street, midnight | 14.6 | 27.0 | 10.2 | 25.7 | 45 | 32 | 75 | 16 | 31 | 58 | 6.65 | 7 | 63 | 51-81 | 8 |
| Ashenreach: inside a home, noon | 22.1 | 30.1 | 13.8 | 28.8 | 58 | 41 | 90 | 16 | 38 | 69 | 8.01 | 7 | 79 | 71-90 | 6 |
| Graymourne: square, noon | 21.4 | 38.9 | 16.0 | 37.1 | 34 | 28 | 74 | 16 | 32 | 56 | 6.55 | 5 | 66 | 55-83 | 8 |
| Graymourne: square, midnight | 21.4 | 32.6 | 14.6 | 30.9 | 42 | 29 | 79 | 16 | 35 | 60 | 7.25 | 6 | 72 | 61-86 | 8 |
| Graymourne: street, noon | 18.7 | 31.0 | 11.2 | 29.5 | 38 | 35 | 70 | 16 | 34 | 58 | 6.86 | 6 | 69 | 60-87 | 7 |
| Graymourne: street, midnight | 14.1 | 26.3 | 9.3 | 24.9 | 40 | 30 | 71 | 16 | 31 | 56 | 6.57 | 6 | 67 | 57-83 | 8 |
| Graymourne: inside a home, noon | 19.4 | 31.2 | 12.5 | 29.7 | 45 | 33 | 81 | 18 | 30 | 61 | 7.10 | 6 | 69 | 59-85 | 8 |
| Vel Morrath: square, noon | 21.5 | 37.1 | 17.4 | 35.4 | 45 | 31 | 86 | 18 | 25 | 55 | 6.21 | 7 | 67 | 57-81 | 7 |
| Vel Morrath: square, midnight | 19.0 | 30.3 | 15.2 | 28.8 | 43 | 32 | 85 | 18 | 30 | 58 | 7.06 | 6 | 69 | 59-84 | 8 |
| Vel Morrath: street, noon | 19.0 | 30.3 | 11.8 | 28.9 | 43 | 36 | 80 | 18 | 30 | 63 | 7.10 | 6 | 77 | 71-88 | 5 |
| Vel Morrath: street, midnight | 17.8 | 27.9 | 10.7 | 26.5 | 45 | 32 | 75 | 18 | 31 | 61 | 7.09 | 6 | 72 | 62-88 | 7 |
| Vel Morrath: inside a home, noon | 19.0 | 30.8 | 13.5 | 29.3 | 47 | 34 | 87 | 18 | 29 | 61 | 7.01 | 7 | 74 | 65-88 | 7 |
| Kethrys Spire: square, noon | 31.0 | 45.0 | 19.9 | 43.2 | 45 | 32 | 76 | 18 | 31 | 62 | 7.09 | 6 | 75 | 69-88 | 6 |
| Kethrys Spire: square, midnight | 25.9 | 32.6 | 15.9 | 29.9 | 52 | 40 | 87 | 18 | 35 | 73 | 8.19 | 6 | 87 | 80-95 | 4 |
| Kethrys Spire: street, noon | 22.4 | 34.3 | 13.2 | 32.9 | 49 | 36 | 80 | 18 | 33 | 65 | 7.61 | 6 | 82 | 76-90 | 5 |
| Kethrys Spire: street, midnight | 16.7 | 26.7 | 10.5 | 25.3 | 42 | 34 | 78 | 18 | 29 | 61 | 6.85 | 6 | 73 | 61-88 | 8 |
| Kethrys Spire: inside a home, noon | 22.5 | 29.7 | 12.8 | 27.8 | 50 | 43 | 85 | 18 | 33 | 68 | 7.81 | 6 | 85 | 79-93 | 5 |
| Heaven: square, noon | 16.3 | 37.3 | 14.8 | 35.1 | 33 | 31 | 75 | 18 | 18 | 41 | 4.96 | 7 | 65 | 55-78 | 7 |
| Heaven: square, midnight | 16.6 | 29.8 | 11.7 | 28.2 | 42 | 30 | 79 | 18 | 22 | 49 | 5.60 | 8 | 64 | 52-79 | 8 |
| Heaven: street, noon | 18.4 | 30.2 | 11.3 | 28.4 | 42 | 35 | 83 | 18 | 26 | 55 | 6.36 | 7 | 73 | 63-86 | 7 |
| Heaven: street, midnight | 17.2 | 27.1 | 10.7 | 25.3 | 43 | 31 | 73 | 18 | 26 | 55 | 6.17 | 7 | 69 | 59-84 | 8 |
| Heaven: inside a home, noon | 16.1 | 27.8 | 11.2 | 26.2 | 41 | 38 | 84 | 19 | 23 | 51 | 6.02 | 7 | 70 | 61-84 | 7 |
| grasslands | 7.0 | 28.1 | 7.3 | 26.9 | 23 | 28 | 60 | 19 | 10 | 28 | 3.08 | 7 | 43 | 31-59 | 10 |
| grasslands: running | 7.4 | 28.4 | 7.1 | 27.3 | 23 | 27 | 59 | 19 | 11 | 30 | 3.21 | 7 | 43 | 31-62 | 10 |
| meadows | 6.5 | 28.3 | 6.8 | 26.9 | 20 | 26 | 53 | 19 | 10 | 27 | 2.86 | 7 | 42 | 28-61 | 10 |
| meadows: running | 6.3 | 25.8 | 6.6 | 24.4 | 22 | 30 | 59 | 19 | 10 | 30 | 3.16 | 7 | 46 | 35-69 | 10 |
| farms | 8.0 | 27.9 | 7.3 | 26.6 | 28 | 26 | 57 | 19 | 11 | 29 | 3.18 | 9 | 44 | 32-64 | 10 |
| farms: running | 8.0 | 28.5 | 7.3 | 27.2 | 26 | 27 | 59 | 19 | 10 | 30 | 3.19 | 8 | 45 | 33-64 | 10 |
| savannahs | 6.6 | 26.7 | 6.6 | 25.5 | 21 | 27 | 57 | 19 | 9 | 26 | 2.75 | 8 | 37 | 25-57 | 10 |
| savannahs: running | 6.5 | 26.9 | 6.6 | 25.7 | 22 | 28 | 56 | 19 | 9 | 27 | 2.77 | 8 | 39 | 30-55 | 8 |
| hills | 6.6 | 28.7 | 7.1 | 27.5 | 21 | 27 | 57 | 19 | 9 | 26 | 2.97 | 7 | 41 | 30-56 | 10 |
| hills: running | 6.4 | 26.7 | 6.8 | 25.5 | 22 | 28 | 61 | 19 | 10 | 28 | 2.99 | 7 | 41 | 30-59 | 8 |
| mountains | 3.7 | 23.4 | 5.6 | 22.3 | 15 | 31 | 55 | 19 | 10 | 29 | 2.90 | 5 | 35 | 24-63 | 11 |
| mountains: running | 3.6 | 24.9 | 5.8 | 23.7 | 13 | 31 | 56 | 19 | 9 | 27 | 2.81 | 5 | 37 | 26-58 | 9 |
| tundras | 14.2 | 28.3 | 8.3 | 26.9 | 32 | 27 | 64 | 19 | 19 | 44 | 5.00 | 6 | 57 | 48-72 | 8 |
| tundras: running | 15.4 | 28.7 | 8.8 | 27.4 | 33 | 28 | 68 | 19 | 21 | 48 | 5.41 | 6 | 61 | 51-77 | 8 |
| plains | 10.2 | 29.3 | 8.1 | 28.1 | 33 | 29 | 59 | 19 | 11 | 33 | 3.28 | 10 | 40 | 28-58 | 9 |
| plains: running | 10.3 | 24.5 | 8.3 | 23.2 | 39 | 34 | 76 | 19 | 14 | 40 | 4.35 | 9 | 49 | 37-69 | 10 |
| pine forests | 7.3 | 28.0 | 6.9 | 26.8 | 22 | 30 | 61 | 19 | 9 | 27 | 2.96 | 7 | 38 | 25-58 | 10 |
| pine forests: running | 7.0 | 28.7 | 6.9 | 27.5 | 22 | 30 | 61 | 19 | 10 | 28 | 3.08 | 7 | 37 | 24-61 | 10 |
| temperate autumn forests | 7.0 | 31.7 | 7.3 | 30.3 | 19 | 25 | 54 | 19 | 9 | 25 | 2.76 | 7 | 35 | 24-57 | 10 |
| temperate autumn forests: running | 8.3 | 31.0 | 7.6 | 29.9 | 23 | 26 | 57 | 19 | 10 | 27 | 2.98 | 8 | 39 | 27-58 | 10 |
| marshes | 6.3 | 26.6 | 6.7 | 25.3 | 19 | 27 | 64 | 19 | 11 | 30 | 3.18 | 6 | 38 | 26-60 | 10 |
| marshes: running | 6.5 | 26.4 | 6.8 | 25.2 | 19 | 26 | 60 | 19 | 11 | 29 | 3.15 | 6 | 39 | 28-59 | 10 |
| wetlands | 7.3 | 30.3 | 6.9 | 29.0 | 19 | 26 | 59 | 19 | 10 | 28 | 3.03 | 6 | 39 | 29-55 | 8 |
| wetlands: running | 6.8 | 27.6 | 6.7 | 26.4 | 21 | 27 | 56 | 19 | 10 | 29 | 3.09 | 7 | 36 | 25-60 | 9 |
| mountains and peaks | 3.2 | 23.6 | 5.6 | 22.4 | 11 | 30 | 56 | 19 | 8 | 26 | 2.54 | 5 | 32 | 20-55 | 10 |
| mountains and peaks: running | 3.5 | 23.5 | 5.7 | 22.3 | 13 | 32 | 65 | 19 | 9 | 28 | 2.90 | 5 | 37 | 25-61 | 11 |
| volcanoes | 58.3 | 52.1 | 13.1 | 20.6 | 33 | 23 | 44 | 19 | 42 | 84 | 8.96 | 4 | 93 | 88-97 | 3 |
| volcanoes: running | 61.0 | 53.1 | 13.5 | 21.5 | 33 | 23 | 38 | 19 | 41 | 83 | 8.73 | 4 | 94 | 90-98 | 2 |
| coastal regions | 5.9 | 27.8 | 6.8 | 26.6 | 21 | 27 | 56 | 19 | 9 | 27 | 2.80 | 7 | 42 | 29-67 | 12 |
| coastal regions: running | 5.7 | 27.2 | 6.9 | 25.9 | 20 | 29 | 62 | 19 | 9 | 28 | 2.96 | 7 | 46 | 32-67 | 12 |
| arctic regions | 5.2 | 24.9 | 6.6 | 23.7 | 18 | 28 | 58 | 19 | 8 | 25 | 2.65 | 7 | 35 | 23-59 | 10 |
| arctic regions: running | 5.0 | 25.4 | 6.4 | 24.2 | 17 | 26 | 55 | 19 | 8 | 24 | 2.50 | 7 | 32 | 20-52 | 10 |
| canyons | 7.9 | 25.0 | 7.2 | 23.8 | 28 | 29 | 63 | 19 | 11 | 31 | 3.29 | 9 | 37 | 25-56 | 10 |
| canyons: running | 7.7 | 25.1 | 7.1 | 23.9 | 27 | 32 | 66 | 19 | 11 | 31 | 3.33 | 8 | 38 | 27-61 | 10 |
| mesas | 7.4 | 25.6 | 6.7 | 24.4 | 27 | 31 | 63 | 19 | 10 | 31 | 3.13 | 9 | 37 | 22-57 | 10 |
| mesas: running | 8.3 | 25.9 | 7.4 | 24.7 | 30 | 29 | 65 | 19 | 10 | 32 | 3.33 | 9 | 40 | 28-62 | 10 |
| canyon networks | 6.0 | 21.5 | 6.2 | 20.4 | 26 | 34 | 66 | 19 | 10 | 32 | 3.12 | 8 | 39 | 27-65 | 10 |
| cold steppes: running | 5.9 | 26.7 | 6.7 | 25.5 | 18 | 27 | 60 | 19 | 10 | 30 | 3.08 | 6 | 38 | 27-56 | 9 |
| highland moorland | 8.3 | 26.2 | 7.7 | 24.8 | 27 | 32 | 74 | 19 | 13 | 35 | 3.95 | 7 | 47 | 39-66 | 8 |
| highland moorland: running | 8.6 | 26.3 | 7.6 | 25.0 | 27 | 30 | 68 | 19 | 13 | 34 | 3.82 | 7 | 44 | 34-64 | 9 |
| boreal pine forest | 11.8 | 28.9 | 7.3 | 27.7 | 28 | 27 | 66 | 19 | 16 | 38 | 4.30 | 6 | 47 | 35-69 | 9 |
| boreal pine forest: running | 11.9 | 29.3 | 7.4 | 28.0 | 27 | 27 | 62 | 19 | 16 | 38 | 4.32 | 6 | 49 | 38-71 | 9 |
| temperate aspen | 6.9 | 25.8 | 6.9 | 24.6 | 26 | 31 | 63 | 19 | 10 | 31 | 3.12 | 8 | 41 | 30-60 | 9 |
| temperate aspen: running | 6.8 | 26.0 | 6.9 | 24.8 | 24 | 32 | 62 | 19 | 11 | 34 | 3.41 | 7 | 40 | 29-61 | 9 |
| volcanic tundra | 14.9 | 27.0 | 9.2 | 25.6 | 36 | 33 | 69 | 19 | 21 | 49 | 5.38 | 7 | 60 | 48-78 | 9 |
| volcanic tundra: running | 14.0 | 26.6 | 8.7 | 25.2 | 36 | 31 | 73 | 19 | 20 | 47 | 5.26 | 7 | 58 | 46-76 | 9 |
| burned plain | 6.1 | 25.9 | 6.4 | 24.7 | 22 | 30 | 57 | 19 | 9 | 29 | 2.92 | 8 | 36 | 25-58 | 10 |
| burned plain: running | 6.1 | 25.9 | 6.4 | 24.8 | 21 | 30 | 57 | 19 | 9 | 28 | 2.86 | 7 | 36 | 26-57 | 9 |
| geothermal caldera | 7.9 | 28.2 | 7.6 | 26.9 | 22 | 26 | 60 | 19 | 11 | 29 | 3.19 | 7 | 37 | 27-57 | 9 |
| geothermal caldera: running | 8.3 | 28.9 | 7.8 | 27.5 | 24 | 27 | 58 | 19 | 11 | 30 | 3.22 | 8 | 39 | 27-60 | 10 |
| glacial | 26.7 | 37.5 | 18.9 | 35.7 | 53 | 36 | 92 | 19 | 30 | 64 | 7.55 | 7 | 82 | 76-91 | 4 |
| glacial: running | 29.0 | 38.8 | 19.0 | 36.7 | 49 | 38 | 82 | 19 | 32 | 68 | 7.90 | 6 | 79 | 71-89 | 6 |
| taigas | 6.3 | 27.8 | 6.6 | 26.7 | 20 | 29 | 59 | 19 | 8 | 26 | 2.68 | 7 | 34 | 24-54 | 9 |
| taigas: running | 7.1 | 28.7 | 6.8 | 27.5 | 21 | 25 | 56 | 19 | 9 | 27 | 2.87 | 7 | 35 | 24-57 | 10 |
| rocky coastal | 3.9 | 21.4 | 5.8 | 20.3 | 17 | 35 | 68 | 19 | 10 | 32 | 3.06 | 5 | 40 | 29-61 | 9 |
| rocky coastal: running | 3.8 | 21.8 | 5.8 | 20.6 | 16 | 33 | 63 | 19 | 9 | 28 | 2.92 | 6 | 38 | 28-60 | 9 |
| mistward_castle: first hall | 8.0 | 22.2 | 7.8 | 21.1 | 23 | 32 | 73 | 16 | 17 | 38 | 4.07 | 6 | 47 | 35-69 | 10 |
| heaven_fortress: first hall | 4.1 | 22.0 | 6.5 | 21.1 | 17 | 27 | 56 | 15 | 11 | 26 | 2.74 | 6 | 33 | 22-53 | 9 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 2.36 | 0.38 | 0.99 | 0.26 | 0.09 | 0.00 | 0.12 | 0.14 | 0.33 | 0.00 | 0.00 | 0.27 |
| Brokenspire: square, midnight | 1.17 | 0.27 | 0.38 | 0.03 | 0.03 | 0.00 | 0.02 | 0.12 | 0.22 | 0.00 | 0.00 | 0.11 |
| Brokenspire: street, noon | 1.62 | 0.30 | 0.35 | 0.17 | 0.07 | 0.00 | 0.07 | 0.09 | 0.25 | 0.00 | 0.00 | 0.27 |
| Brokenspire: street, midnight | 1.06 | 0.28 | 0.10 | 0.01 | 0.08 | 0.00 | 0.01 | 0.07 | 0.12 | 0.00 | 0.00 | 0.19 |
| Brokenspire: inside a home, noon | 1.17 | 0.27 | 0.22 | 0.13 | 0.07 | 0.00 | 0.02 | 0.08 | 0.30 | 0.00 | 0.00 | 0.14 |
| Ashenreach: square, noon | 1.95 | 0.30 | 0.82 | 0.30 | 0.06 | 0.00 | 0.08 | 0.14 | 0.37 | 0.00 | 0.00 | 0.20 |
| Ashenreach: square, midnight | 1.34 | 0.26 | 0.44 | 0.05 | 0.03 | 0.00 | 0.02 | 0.12 | 0.16 | 0.00 | 0.00 | 0.09 |
| Ashenreach: street, noon | 1.42 | 0.32 | 0.26 | 0.19 | 0.07 | 0.00 | 0.01 | 0.06 | 0.26 | 0.00 | 0.00 | 0.16 |
| Ashenreach: street, midnight | 0.94 | 0.30 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.13 | 0.00 | 0.00 | 0.04 |
| Ashenreach: inside a home, noon | 1.88 | 0.30 | 0.78 | 0.23 | 0.05 | 0.00 | 0.06 | 0.14 | 0.35 | 0.00 | 0.00 | 0.09 |
| Graymourne: square, noon | 1.99 | 0.29 | 0.75 | 0.21 | 0.07 | 0.00 | 0.08 | 0.19 | 0.40 | 0.00 | 0.00 | 0.17 |
| Graymourne: square, midnight | 1.29 | 0.26 | 0.39 | 0.04 | 0.03 | 0.00 | 0.02 | 0.16 | 0.30 | 0.00 | 0.00 | 0.06 |
| Graymourne: street, noon | 1.52 | 0.31 | 0.17 | 0.08 | 0.09 | 0.00 | 0.01 | 0.08 | 0.22 | 0.00 | 0.00 | 0.17 |
| Graymourne: street, midnight | 1.03 | 0.29 | 0.07 | 0.02 | 0.05 | 0.00 | 0.00 | 0.07 | 0.06 | 0.00 | 0.00 | 0.04 |
| Graymourne: inside a home, noon | 1.92 | 0.31 | 0.54 | 0.08 | 0.05 | 0.00 | 0.06 | 0.15 | 0.27 | 0.00 | 0.00 | 0.11 |
| Vel Morrath: square, noon | 1.78 | 0.27 | 0.62 | 0.14 | 0.06 | 0.00 | 0.07 | 0.13 | 0.53 | 0.00 | 0.00 | 0.23 |
| Vel Morrath: square, midnight | 1.18 | 0.23 | 0.40 | 0.03 | 0.03 | 0.00 | 0.02 | 0.11 | 0.33 | 0.00 | 0.00 | 0.09 |
| Vel Morrath: street, noon | 1.53 | 0.30 | 0.29 | 0.22 | 0.07 | 0.00 | 0.02 | 0.06 | 0.22 | 0.00 | 0.00 | 0.15 |
| Vel Morrath: street, midnight | 1.12 | 0.27 | 0.12 | 0.01 | 0.06 | 0.00 | 0.01 | 0.08 | 0.17 | 0.00 | 0.00 | 0.13 |
| Vel Morrath: inside a home, noon | 1.60 | 0.28 | 0.43 | 0.23 | 0.04 | 0.00 | 0.05 | 0.11 | 0.53 | 0.00 | 0.00 | 0.09 |
| Kethrys Spire: square, noon | 2.33 | 0.34 | 1.01 | 0.40 | 0.07 | 0.00 | 0.13 | 0.16 | 0.55 | 0.00 | 0.00 | 0.15 |
| Kethrys Spire: square, midnight | 1.46 | 0.32 | 0.51 | 0.04 | 0.03 | 0.00 | 0.03 | 0.14 | 1.03 | 0.00 | 0.00 | 0.04 |
| Kethrys Spire: street, noon | 1.70 | 0.34 | 0.42 | 0.35 | 0.07 | 0.00 | 0.01 | 0.07 | 0.36 | 0.00 | 0.00 | 0.16 |
| Kethrys Spire: street, midnight | 0.88 | 0.28 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.22 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.69 | 0.29 | 0.45 | 0.22 | 0.05 | 0.00 | 0.05 | 0.10 | 0.29 | 0.00 | 0.00 | 0.11 |
| Heaven: square, noon | 2.66 | 1.16 | 0.55 | 0.06 | 0.06 | 0.00 | 0.07 | 0.12 | 0.63 | 0.22 | 0.00 | 0.18 |
| Heaven: square, midnight | 1.57 | 0.68 | 0.25 | 0.02 | 0.02 | 0.00 | 0.03 | 0.10 | 0.34 | 1.21 | 0.00 | 0.02 |
| Heaven: street, noon | 1.81 | 0.61 | 0.10 | 0.04 | 0.07 | 0.00 | 0.01 | 0.06 | 0.34 | 0.19 | 0.00 | 0.13 |
| Heaven: street, midnight | 1.18 | 0.55 | 0.04 | 0.01 | 0.03 | 0.00 | 0.00 | 0.05 | 0.15 | 1.25 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 2.02 | 0.75 | 0.35 | 0.07 | 0.04 | 0.00 | 0.05 | 0.10 | 0.42 | 0.31 | 0.00 | 0.08 |
| grasslands | 0.32 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.48 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.30 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.34 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.26 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.21 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.45 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.27 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.60 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.28 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.44 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.30 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.71 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.36 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.19 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.38 | 0.15 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.79 | 0.15 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.36 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.37 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.38 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.40 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.32 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.26 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.44 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.81 | 0.32 | 0.65 | 0.20 | 0.05 | 0.00 | 0.07 | 0.14 | 0.43 | 0.00 | 0.00 | 0.09 |
| glacial: running | 2.32 | 0.34 | 0.88 | 0.31 | 0.07 | 0.00 | 0.11 | 0.15 | 0.69 | 0.00 | 0.00 | 0.25 |
| taigas | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.41 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 37.4 | 5.81 | 8.17 | 11.43 | 0.18 | 0.23 | 1.49 | 1.97 | 8.44 | 1.63 | 2.23 | 5.47 | 1443 | 6602 | 115 / 743 |
| Brokenspire: square, midnight | 29.2 | 0.02 | 6.58 | 7.73 | 0.16 | 0.20 | 0.81 | 1.67 | 8.71 | 2.37 | 2.28 | 3.92 | 1934 | 6002 | 90 / 743 |
| Brokenspire: street, noon | 33.8 | 5.69 | 9.80 | 7.88 | 0.17 | 0.12 | 1.01 | 1.63 | 8.28 | 1.33 | 1.72 | 3.53 | 2194 | 9224 | 130 / 782 |
| Brokenspire: street, midnight | 27.7 | 0.03 | 6.82 | 5.46 | 0.17 | 0.17 | 0.64 | 1.66 | 8.23 | 1.94 | 2.76 | 3.18 | 2169 | 7191 | 99 / 770 |
| Brokenspire: inside a home, noon | 30.7 | 7.01 | 4.54 | 7.40 | 0.07 | 0.12 | 0.94 | 1.58 | 8.25 | 1.56 | 0.70 | 4.13 | 773 | 1317 | 105 / 776 |
| Ashenreach: square, noon | 35.2 | 6.23 | 6.54 | 10.04 | 0.19 | 0.11 | 1.43 | 1.70 | 8.24 | 1.61 | 1.88 | 5.62 | 1313 | 6362 | 115 / 753 |
| Ashenreach: square, midnight | 31.2 | 0.02 | 5.60 | 8.46 | 0.19 | 0.28 | 1.26 | 1.77 | 8.26 | 2.42 | 3.54 | 4.79 | 1903 | 6557 | 125 / 766 |
| Ashenreach: street, noon | 30.5 | 5.71 | 6.01 | 8.97 | 0.19 | 0.13 | 0.49 | 1.63 | 8.23 | 1.29 | 2.51 | 3.60 | 966 | 3762 | 37 / 770 |
| Ashenreach: street, midnight | 25.7 | 0.02 | 4.95 | 6.58 | 0.19 | 0.19 | 0.38 | 1.64 | 8.59 | 1.86 | 2.55 | 3.06 | 1348 | 4005 | 30 / 772 |
| Ashenreach: inside a home, noon | 28.8 | 6.85 | 3.27 | 9.22 | 0.07 | 0.27 | 0.82 | 1.59 | 8.34 | 2.06 | 0.45 | 4.81 | 994 | 1480 | 51 / 783 |
| Graymourne: square, noon | 37.1 | 6.18 | 8.46 | 9.65 | 0.18 | 0.13 | 2.41 | 1.76 | 8.32 | 1.49 | 1.53 | 5.51 | 1511 | 7524 | 119 / 645 |
| Graymourne: square, midnight | 30.9 | 0.02 | 5.54 | 7.69 | 0.19 | 0.23 | 2.55 | 1.69 | 8.46 | 2.19 | 2.68 | 4.19 | 1685 | 5932 | 92 / 647 |
| Graymourne: street, noon | 29.5 | 5.21 | 5.82 | 7.76 | 0.17 | 0.14 | 1.49 | 1.56 | 8.39 | 1.42 | 1.36 | 3.21 | 887 | 4989 | 22 / 657 |
| Graymourne: street, midnight | 24.9 | 0.02 | 5.01 | 5.80 | 0.16 | 0.19 | 1.34 | 1.58 | 8.22 | 1.87 | 1.32 | 2.67 | 1233 | 4736 | 19 / 662 |
| Graymourne: inside a home, noon | 29.7 | 7.25 | 3.62 | 8.39 | 0.07 | 0.42 | 1.90 | 1.59 | 8.26 | 1.92 | 0.35 | 3.73 | 798 | 1468 | 43 / 674 |
| Vel Morrath: square, noon | 35.4 | 6.20 | 6.47 | 9.87 | 0.16 | 0.13 | 1.53 | 1.65 | 8.33 | 1.44 | 2.65 | 5.30 | 1426 | 7062 | 167 / 820 |
| Vel Morrath: square, midnight | 28.8 | 0.02 | 5.60 | 7.64 | 0.17 | 0.25 | 1.14 | 1.69 | 8.25 | 2.21 | 2.08 | 4.67 | 1748 | 5519 | 124 / 820 |
| Vel Morrath: street, noon | 28.9 | 5.04 | 4.71 | 8.02 | 0.14 | 0.15 | 0.51 | 1.64 | 8.23 | 1.41 | 2.18 | 3.32 | 917 | 3751 | 24 / 826 |
| Vel Morrath: street, midnight | 26.5 | 0.03 | 6.59 | 6.04 | 0.14 | 0.25 | 0.52 | 1.67 | 8.32 | 2.09 | 1.83 | 3.33 | 2125 | 6084 | 95 / 820 |
| Vel Morrath: inside a home, noon | 29.3 | 7.05 | 3.82 | 8.93 | 0.08 | 0.24 | 1.03 | 1.60 | 8.31 | 1.97 | 0.35 | 4.61 | 1325 | 2290 | 50 / 823 |
| Kethrys Spire: square, noon | 43.2 | 6.13 | 9.46 | 11.78 | 0.17 | 0.12 | 2.22 | 1.67 | 8.20 | 2.50 | 1.04 | 7.20 | 2581 | 10293 | 160 / 785 |
| Kethrys Spire: square, midnight | 29.9 | 0.02 | 5.04 | 7.79 | 0.15 | 0.20 | 1.04 | 2.13 | 8.36 | 3.48 | 1.45 | 4.91 | 2546 | 5870 | 107 / 789 |
| Kethrys Spire: street, noon | 32.9 | 6.83 | 8.15 | 13.18 | 0.12 | 0.13 | 0.56 | 1.64 | 8.32 | 1.34 | 1.30 | 5.29 | 927 | 4209 | 34 / 809 |
| Kethrys Spire: street, midnight | 25.3 | 0.02 | 5.17 | 6.78 | 0.17 | 0.19 | 0.42 | 1.64 | 8.41 | 1.89 | 1.60 | 3.91 | 1342 | 4625 | 33 / 814 |
| Kethrys Spire: inside a home, noon | 27.8 | 6.18 | 2.84 | 7.95 | 0.12 | 0.12 | 0.55 | 1.61 | 8.23 | 1.46 | 0.73 | 5.09 | 907 | 1229 | 38 / 822 |
| Heaven: square, noon | 35.1 | 4.70 | 6.72 | 9.69 | 1.14 | 2.33 | 2.27 | 1.84 | 8.34 | 1.30 | 2.67 | 4.63 | 1860 | 5532 | 88 / 558 |
| Heaven: square, midnight | 28.2 | 0.04 | 4.79 | 7.09 | 1.46 | 0.23 | 1.81 | 1.62 | 8.42 | 1.83 | 2.16 | 3.15 | 2084 | 4054 | 49 / 539 |
| Heaven: street, noon | 28.4 | 4.57 | 3.00 | 8.25 | 1.72 | 1.16 | 1.94 | 1.51 | 8.39 | 1.48 | 1.98 | 3.22 | 1405 | 3476 | 30 / 559 |
| Heaven: street, midnight | 25.3 | 0.04 | 3.00 | 8.50 | 1.19 | 0.23 | 1.34 | 1.55 | 8.29 | 2.20 | 1.78 | 2.87 | 1739 | 3798 | 32 / 535 |
| Heaven: inside a home, noon | 26.2 | 3.19 | 3.10 | 7.66 | 0.79 | 0.11 | 1.28 | 1.59 | 8.40 | 1.80 | 0.34 | 3.39 | 1221 | 1448 | 28 / 561 |
| grasslands | 26.9 | 3.95 | 4.58 | 9.99 | 0.23 | 0.00 | 0.11 | 1.69 | 8.70 | 0.56 | 4.49 | 2.19 | 693 | 666 | 1 / 274 |
| grasslands: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 717 | 605 | 1 / 299 |
| meadows | 26.9 | 7.39 | 3.81 | 11.97 | 0.17 | 0.00 | 0.16 | 1.65 | 8.38 | 0.64 | 1.44 | 2.24 | 740 | 1300 | 27 / 248 |
| meadows: running | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 697 | 1192 | 18 / 248 |
| farms | 26.6 | 3.87 | 3.40 | 8.50 | 0.24 | 0.00 | 0.25 | 1.64 | 8.41 | 0.66 | 4.69 | 2.44 | 808 | 1619 | 20 / 265 |
| farms: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 755 | 1455 | 21 / 265 |
| savannahs | 25.5 | 3.13 | 2.98 | 6.53 | 0.19 | 0.00 | 0.19 | 1.54 | 8.42 | 0.51 | 5.71 | 1.97 | 703 | 1140 | 10 / 188 |
| savannahs: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 671 | 1028 | 8 / 188 |
| hills | 27.5 | 4.54 | 5.25 | 9.14 | 0.17 | 0.00 | 0.15 | 1.61 | 8.44 | 0.55 | 4.12 | 1.90 | 646 | 1349 | 11 / 197 |
| hills: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 544 | 690 | 5 / 197 |
| mountains | 22.3 | 2.72 | 2.86 | 4.72 | 0.16 | 0.14 | 0.07 | 1.58 | 8.38 | 0.50 | 3.31 | 1.73 | 396 | 436 | 1 / 97 |
| mountains: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 398 | 557 | 2 / 97 |
| tundras | 26.9 | 3.36 | 4.42 | 8.13 | 0.18 | 0.00 | 0.98 | 1.67 | 8.34 | 0.51 | 4.30 | 2.26 | 786 | 5154 | 30 / 201 |
| tundras: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 859 | 4966 | 33 / 214 |
| plains | 28.1 | 3.50 | 4.73 | 6.49 | 0.29 | 0.14 | 0.35 | 1.61 | 8.31 | 0.51 | 5.47 | 2.42 | 899 | 1300 | 32 / 409 |
| plains: running | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 785 | 507 | 11 / 409 |
| pine forests | 26.8 | 5.58 | 5.17 | 8.34 | 0.12 | 0.14 | 0.14 | 1.62 | 8.38 | 0.58 | 1.66 | 2.24 | 695 | 486 | 5 / 282 |
| pine forests: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 652 | 500 | 4 / 282 |
| temperate autumn forests | 30.3 | 8.58 | 5.21 | 11.23 | 1.01 | 0.03 | 0.55 | 1.71 | 8.57 | 1.55 | 0.68 | 2.73 | 582 | 645 | 4 / 244 |
| temperate autumn forests: running | 29.9 | - | - | - | - | - | - | - | - | - | - | - | 697 | 548 | 3 / 299 |
| marshes | 25.3 | 3.59 | 3.13 | 8.12 | 0.20 | 0.00 | 0.31 | 1.59 | 8.48 | 0.54 | 4.63 | 2.09 | 788 | 1019 | 1 / 154 |
| marshes: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 806 | 824 | 1 / 160 |
| wetlands | 29.0 | 6.41 | 3.79 | 7.87 | 0.18 | 0.00 | 0.18 | 1.58 | 8.38 | 1.25 | 3.85 | 2.13 | 738 | 932 | 6 / 226 |
| wetlands: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 708 | 855 | 5 / 226 |
| mountains and peaks | 22.4 | 3.05 | 3.08 | 7.80 | 0.09 | 0.01 | 0.09 | 1.63 | 8.63 | 1.56 | 0.82 | 2.07 | 454 | 1052 | 3 / 98 |
| mountains and peaks: running | 22.3 | - | - | - | - | - | - | - | - | - | - | - | 387 | 667 | 2 / 98 |
| volcanoes | 20.6 | 3.04 | 2.68 | 5.57 | 0.08 | 0.00 | 0.61 | 1.58 | 8.16 | 0.50 | 0.62 | 2.65 | 589 | 721 | 8 / 658 |
| volcanoes: running | 21.5 | - | - | - | - | - | - | - | - | - | - | - | 611 | 707 | 11 / 668 |
| coastal regions | 26.6 | 4.22 | 3.81 | 6.13 | 0.27 | 0.00 | 0.16 | 1.51 | 8.33 | 0.49 | 5.10 | 2.05 | 756 | 3010 | 37 / 130 |
| coastal regions: running | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 724 | 3119 | 38 / 130 |
| arctic regions | 23.7 | 2.71 | 2.35 | 6.44 | 0.19 | 0.00 | 1.45 | 1.49 | 8.39 | 0.60 | 3.83 | 1.75 | 577 | 895 | 1 / 174 |
| arctic regions: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 602 | 2587 | 5 / 174 |
| canyons | 23.8 | 3.15 | 3.49 | 5.68 | 0.17 | 0.12 | 0.20 | 1.52 | 8.43 | 0.50 | 3.49 | 1.85 | 889 | 1601 | 30 / 428 |
| canyons: running | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 858 | 1356 | 27 / 428 |
| mesas | 24.4 | 3.19 | 3.22 | 5.93 | 0.19 | 0.00 | 0.19 | 1.57 | 8.40 | 0.50 | 4.45 | 1.93 | 723 | 1088 | 16 / 360 |
| mesas: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 652 | 967 | 15 / 388 |
| canyon networks | 20.4 | 2.33 | 2.69 | 5.69 | 0.11 | 0.17 | 0.16 | 1.55 | 8.62 | 0.54 | 1.65 | 1.68 | 569 | 436 | 1 / 277 |
| cold steppes: running | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 681 | 1437 | 10 / 194 |
| highland moorland | 24.8 | 3.75 | 4.06 | 8.29 | 0.19 | 0.00 | 0.47 | 1.58 | 8.52 | 0.53 | 3.83 | 2.07 | 677 | 1719 | 6 / 233 |
| highland moorland: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 679 | 1541 | 5 / 244 |
| boreal pine forest | 27.7 | 5.87 | 5.05 | 8.14 | 0.13 | 0.14 | 0.63 | 1.58 | 8.32 | 0.56 | 2.26 | 2.27 | 668 | 552 | 3 / 299 |
| boreal pine forest: running | 28.0 | - | - | - | - | - | - | - | - | - | - | - | 660 | 651 | 4 / 299 |
| temperate aspen | 24.6 | 4.69 | 3.66 | 6.69 | 0.23 | 0.13 | 0.15 | 1.63 | 8.40 | 0.69 | 2.33 | 2.21 | 638 | 692 | 15 / 234 |
| temperate aspen: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 610 | 687 | 14 / 234 |
| volcanic tundra | 25.6 | 2.69 | 3.45 | 5.16 | 0.19 | 0.14 | 1.01 | 1.59 | 8.64 | 0.49 | 4.22 | 2.39 | 828 | 4380 | 26 / 280 |
| volcanic tundra: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 698 | 3190 | 18 / 280 |
| burned plain | 24.7 | 2.85 | 2.67 | 5.17 | 0.20 | 0.14 | 0.14 | 1.50 | 8.39 | 0.47 | 5.21 | 2.11 | 651 | 907 | 3 / 210 |
| burned plain: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 618 | 832 | 6 / 210 |
| geothermal caldera | 26.9 | 2.61 | 4.29 | 5.88 | 0.26 | 0.12 | 1.51 | 1.57 | 8.24 | 0.50 | 4.88 | 1.92 | 775 | 6065 | 20 / 287 |
| geothermal caldera: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 848 | 7539 | 25 / 302 |
| glacial | 35.7 | 6.82 | 6.35 | 11.06 | 0.15 | 0.18 | 1.47 | 1.83 | 8.33 | 1.53 | 1.29 | 7.63 | 1548 | 6896 | 130 / 750 |
| glacial: running | 36.7 | - | - | - | - | - | - | - | - | - | - | - | 2082 | 7610 | 135 / 801 |
| taigas | 26.7 | 5.92 | 4.85 | 8.65 | 0.13 | 0.17 | 0.41 | 1.62 | 8.34 | 0.53 | 1.62 | 1.86 | 609 | 1277 | 6 / 184 |
| taigas: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 624 | 1271 | 6 / 204 |
| rocky coastal | 20.3 | 2.90 | 3.60 | 6.41 | 0.09 | 0.00 | 0.06 | 1.50 | 8.39 | 0.54 | 0.59 | 1.75 | 449 | 1100 | 7 / 204 |
| rocky coastal: running | 20.6 | - | - | - | - | - | - | - | - | - | - | - | 438 | 1062 | 7 / 204 |
| mistward_castle: first hall | 21.1 | 0.03 | 1.83 | 8.12 | 0.05 | 0.32 | 0.15 | 1.86 | 8.51 | 3.92 | 0.35 | 2.48 | 379 | 112 | 2 / 31 |
| heaven_fortress: first hall | 21.1 | 0.02 | 1.51 | 8.42 | 0.05 | 0.29 | 0.33 | 1.82 | 8.37 | 3.13 | 0.22 | 2.14 | 239 | 99 | 2 / 31 |

### 3840x2160: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 28.3 | 33.5 | 13.0 | - | - | - | - | - | 0.23 | 0.73 |
| Brokenspire: square, noon | Development, crowd Medium | 24.6 | 37.4 | 27.6 | 5.37 | 8.10 | 2.15 | 0.14 | 0.16 | 0.37 | 1.00 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 36.0 | 26.5 | 9.2 | - | - | - | - | - | 0.25 | 0.29 |
| Brokenspire: square, midnight | Development, crowd Medium | 32.9 | 28.7 | 17.9 | 0.03 | 6.54 | 0.98 | 0.25 | 0.28 | 0.19 | 0.38 |
| Ashenreach: square, noon | Shipping, crowd Medium | 27.6 | 34.8 | 14.7 | - | - | - | - | - | 0.26 | 0.67 |
| Ashenreach: square, noon | Development, crowd Medium | 26.0 | 36.7 | 27.5 | 6.21 | 7.63 | 2.59 | 0.13 | 0.18 | 0.47 | 0.89 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 35.7 | 26.6 | 10.4 | - | - | - | - | - | 0.17 | 0.34 |
| Ashenreach: square, midnight | Development, crowd Medium | 33.0 | 28.7 | 18.9 | 0.02 | 5.84 | 0.75 | 0.18 | 0.18 | 0.22 | 0.37 |
| Graymourne: square, noon | Shipping, crowd Medium | 26.8 | 36.1 | 10.8 | - | - | - | - | - | 0.32 | 0.64 |
| Graymourne: square, noon | Development, crowd Medium | 26.8 | 35.6 | 20.6 | 6.43 | 8.73 | 2.23 | 0.12 | 0.17 | 0.30 | 0.78 |
| Graymourne: square, midnight | Shipping, crowd Medium | 28.2 | 34.1 | 11.5 | - | - | - | - | - | 0.29 | 0.41 |
| Graymourne: square, midnight | Development, crowd Medium | 30.0 | 31.7 | 23.1 | 0.02 | 6.52 | 2.67 | 0.21 | 0.20 | 0.36 | 0.51 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 27.9 | 34.4 | 11.4 | - | - | - | - | - | 0.34 | 0.54 |
| Vel Morrath: square, noon | Development, crowd Medium | 26.5 | 36.2 | 21.3 | 6.88 | 6.85 | 1.84 | 0.12 | 0.19 | 0.54 | 0.82 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 32.1 | 29.7 | 9.3 | - | - | - | - | - | 0.30 | 0.24 |
| Vel Morrath: square, midnight | Development, crowd Medium | 33.6 | 28.2 | 17.2 | 0.02 | 5.86 | 1.14 | 0.21 | 0.30 | 0.56 | 0.38 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 24.6 | 39.3 | 16.0 | - | - | - | - | - | 0.53 | 0.80 |
| Kethrys Spire: square, noon | Development, crowd Medium | 23.7 | 39.9 | 31.1 | 7.90 | 8.95 | 2.07 | 0.14 | 0.17 | 0.71 | 0.89 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 31.1 | 30.9 | 12.7 | - | - | - | - | - | 0.73 | 0.35 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 30.6 | 30.2 | 24.6 | 0.02 | 5.66 | 0.99 | 0.31 | 0.18 | 0.32 | 0.43 |
| Heaven: square, noon | Shipping, crowd Medium | 18.3 | 53.2 | 10.3 | - | - | - | - | - | 0.58 | 0.48 |
| Heaven: square, noon | Development, crowd Medium | 26.4 | 35.5 | 16.4 | 6.07 | 5.82 | 2.11 | 2.06 | 1.48 | 0.76 | 0.60 |
| Heaven: square, midnight | Shipping, crowd Medium | 37.6 | 25.3 | 7.1 | - | - | - | - | - | 0.19 | 0.19 |
| Heaven: square, midnight | Development, crowd Medium | 35.3 | 26.7 | 12.9 | 0.03 | 4.13 | 0.91 | 0.17 | 1.17 | 0.27 | 0.26 |

### 1920x1080: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 27.4 | 35.2 | 13.3 | - | - | - | - | - | 0.19 | 0.69 |
| Brokenspire: square, noon | Development, crowd Medium | 25.3 | 37.4 | 27.9 | 5.81 | 8.17 | 1.49 | 0.23 | 0.18 | 0.33 | 0.99 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 35.4 | 27.0 | 9.5 | - | - | - | - | - | 0.26 | 0.32 |
| Brokenspire: square, midnight | Development, crowd Medium | 32.2 | 29.2 | 19.6 | 0.02 | 6.58 | 0.81 | 0.20 | 0.16 | 0.22 | 0.38 |
| Ashenreach: square, noon | Shipping, crowd Medium | 29.9 | 31.4 | 12.2 | - | - | - | - | - | 0.31 | 0.60 |
| Ashenreach: square, noon | Development, crowd Medium | 26.7 | 35.2 | 23.1 | 6.23 | 6.54 | 1.43 | 0.11 | 0.19 | 0.37 | 0.82 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 33.0 | 28.7 | 12.8 | - | - | - | - | - | 0.12 | 0.35 |
| Ashenreach: square, midnight | Development, crowd Medium | 30.4 | 31.2 | 23.6 | 0.02 | 5.60 | 1.26 | 0.28 | 0.19 | 0.16 | 0.44 |
| Graymourne: square, noon | Shipping, crowd Medium | 29.5 | 32.6 | 10.9 | - | - | - | - | - | 0.33 | 0.60 |
| Graymourne: square, noon | Development, crowd Medium | 25.7 | 37.1 | 21.4 | 6.18 | 8.46 | 2.41 | 0.13 | 0.18 | 0.40 | 0.75 |
| Graymourne: square, midnight | Shipping, crowd Medium | 31.6 | 30.5 | 10.8 | - | - | - | - | - | 0.27 | 0.36 |
| Graymourne: square, midnight | Development, crowd Medium | 30.7 | 30.9 | 21.4 | 0.02 | 5.54 | 2.55 | 0.23 | 0.19 | 0.30 | 0.39 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 28.0 | 34.3 | 12.9 | - | - | - | - | - | 0.39 | 0.55 |
| Vel Morrath: square, noon | Development, crowd Medium | 27.0 | 35.4 | 21.5 | 6.20 | 6.47 | 1.53 | 0.13 | 0.16 | 0.53 | 0.62 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 35.8 | 26.7 | 10.0 | - | - | - | - | - | 0.32 | 0.30 |
| Vel Morrath: square, midnight | Development, crowd Medium | 33.0 | 28.8 | 19.0 | 0.02 | 5.60 | 1.14 | 0.25 | 0.17 | 0.33 | 0.40 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 27.0 | 35.6 | 15.9 | - | - | - | - | - | 0.37 | 0.81 |
| Kethrys Spire: square, noon | Development, crowd Medium | 22.1 | 43.2 | 31.0 | 6.13 | 9.46 | 2.22 | 0.12 | 0.17 | 0.55 | 1.01 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 34.7 | 27.5 | 10.4 | - | - | - | - | - | 0.25 | 0.35 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 30.5 | 29.9 | 25.9 | 0.02 | 5.04 | 1.04 | 0.20 | 0.15 | 1.03 | 0.51 |
| Heaven: square, noon | Shipping, crowd Medium | 28.9 | 33.4 | 11.3 | - | - | - | - | - | 0.52 | 0.46 |
| Heaven: square, noon | Development, crowd Medium | 26.8 | 35.1 | 16.3 | 4.70 | 6.72 | 2.27 | 2.33 | 1.14 | 0.63 | 0.55 |
| Heaven: square, midnight | Shipping, crowd Medium | 36.7 | 25.9 | 8.8 | - | - | - | - | - | 0.26 | 0.21 |
| Heaven: square, midnight | Development, crowd Medium | 33.6 | 28.2 | 16.6 | 0.04 | 4.79 | 1.81 | 0.23 | 1.46 | 0.34 | 0.25 |

## What list 26 changed (read from the two sections above)

- **Homes:** 9 to 17 % fewer frames inside a home in every medieval city, in both packages and at both sizes; the GPU took 3 to 4 ms more there. The households' clutter (PR 8, `rd.Clutter26`) is the change inside homes; Heaven's homes, which take none, are unchanged.
- **Squares and streets:** within -10 % to +12 % at 1080p (Shipping), most within 6 %, with the docks, vendors' goods and streets' clutter laid. The 4K Shipping run's large changes are hitches of single runs (list 25's squares in Brokenspire and Ashenreach ran their minimum 300 frames; Heaven's square at noon read 18.3 here against 28.9 at 1080p and 26.4 in the Development package).
- **The far walkers** (PR 4) cost no frame: the game thread is unchanged within 1 ms and `townsfolk` reads 0.2 to 0.6 ms.
- **The biomes and the dungeons' first halls** are unchanged within 4 % at 1080p.

## List 27: Lumen and shadows at High

Written 2026-12-12 14:56 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Quality27 0|1 -WildsOnly -PlacesFrom <one places file>`, `RD/RDList16.cpp`), the editor closed, full screen, the same package run twice over the same places: **Epic** (`-RDQuality27=0`: the player's groups, every one at Epic) and **High** (`-RDQuality27=1`, the list of 2026-12-11's PR 1, `RD/RDList27a.cpp`: the scalability groups Global Illumination (Lumen's GI), Reflections (Lumen's reflections) and Shadows (the virtual shadow maps) lowered from Epic to High while she is in a city or in the wilds' worst biomes: the volcanoes, the glacial land, the temperate autumn forests). Each city's square and a street about 100 m off it at noon and at midnight, each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time. The groups column is what the engine read at the end of the place's measure in the run with the rule on (lowered: why the rule held them there); a place whose groups read 3/3/3 there was measured at Epic in both runs.

### 3840x2160

Measured (High where it costs (rd.Quality27 1) 2026-12-12 10:36 and Epic everywhere (rd.Quality27 0) 2026-12-12 12:33) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap (the Epic run did not finish: places after its last row not measured). Epic everywhere (rd.Quality27 0): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)); High where it costs (rd.Quality27 1): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | Epic FPS | High FPS | Change | Groups with the rule on (GI/refl/shadow) | Epic p95 ms | High p95 ms | Epic GPU ms | High GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.8 | 32.6 | +9 % | 2/2/2 (lowered: city Brokenspire) | 37.7 | 33.6 | 32.1 | 28.6 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 38.2 | 36.5 | -4 % | 2/2/2 (lowered: city Brokenspire) | 27.6 | 29.3 | 24.8 | 25.8 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 31.4 | 33.7 | +7 % | 2/2/2 (lowered: city Brokenspire) | 35.0 | 32.1 | 30.6 | 28.4 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 38.1 | 37.5 | -2 % | 2/2/2 (lowered: city Brokenspire) | 27.3 | 28.2 | 25.1 | 25.3 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 35.2 | 40.2 | +14 % | 2/2/2 (lowered: city Brokenspire) | 32.3 | 27.9 | 27.1 | 23.7 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 28.7 | 31.5 | +10 % | 2/2/2 (lowered: city Ashenreach) | 39.4 | 34.7 | 33.4 | 30.2 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 36.8 | 37.8 | +3 % | 2/2/2 (lowered: city Ashenreach) | 28.8 | 28.2 | 25.7 | 25.0 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 34.4 | 38.8 | +13 % | 2/2/2 (lowered: city Ashenreach) | 31.6 | 28.1 | 27.9 | 24.6 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 40.6 | 40.2 | -1 % | 2/2/2 (lowered: city Ashenreach) | 26.2 | 26.1 | 23.6 | 23.6 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 36.7 | 40.6 | +11 % | 2/2/2 (lowered: city Ashenreach) | 30.7 | 27.7 | 26.0 | 23.4 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 27.1 | 33.0 | +22 % | 2/2/2 (lowered: city Graymourne) | 42.3 | 33.3 | 34.9 | 29.1 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 32.0 | 31.2 | -3 % | 2/2/2 (lowered: city Graymourne) | 33.2 | 33.5 | 29.9 | 30.8 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 34.4 | 38.1 | +11 % | 2/2/2 (lowered: city Graymourne) | 32.2 | 28.3 | 27.8 | 25.1 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 39.1 | 40.7 | +4 % | 2/2/2 (lowered: city Graymourne) | 27.0 | 25.8 | 24.2 | 23.5 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 34.3 | 39.1 | +14 % | 2/2/2 (lowered: city Graymourne) | 33.0 | 28.8 | 27.8 | 24.4 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 27.4 | 32.4 | +18 % | 2/2/2 (lowered: city Vel Morrath) | 43.1 | 33.9 | 34.7 | 29.6 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 32.7 | 34.5 | +6 % | 2/2/2 (lowered: city Vel Morrath) | 31.8 | 30.8 | 29.2 | 27.6 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 32.3 | 36.7 | +14 % | 2/2/2 (lowered: city Vel Morrath) | 34.5 | 29.9 | 29.7 | 26.0 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 38.4 | 41.1 | +7 % | 2/2/2 (lowered: city Vel Morrath) | 27.1 | 25.6 | 24.9 | 23.2 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 35.1 | 41.1 | +17 % | 2/2/2 (lowered: city Vel Morrath) | 33.2 | 27.5 | 27.2 | 23.2 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 24.7 | 29.9 | +21 % | 2/2/2 (lowered: city Kethrys Spire) | 50.9 | 37.2 | 39.0 | 31.8 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 34.4 | 35.8 | +4 % | 2/2/2 (lowered: city Kethrys Spire) | 31.3 | 29.7 | 27.7 | 26.5 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 33.6 | 37.8 | +12 % | 2/2/2 (lowered: city Kethrys Spire) | 32.8 | 28.9 | 28.6 | 25.2 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 40.1 | 40.6 | +1 % | 2/2/2 (lowered: city Kethrys Spire) | 25.9 | 26.0 | 23.4 | 23.4 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 36.9 | 40.1 | +9 % | 2/2/2 (lowered: city Kethrys Spire) | 30.2 | 27.6 | 25.9 | 23.9 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 31.2 | 33.9 | +9 % | 2/2/2 (lowered: city Heaven) | 35.1 | 32.8 | 30.6 | 28.0 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 39.2 | 39.1 | -0 % | 2/2/2 (lowered: city Heaven) | 28.4 | 27.7 | 24.2 | 24.2 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 35.7 | 40.1 | +12 % | 2/2/2 (lowered: city Heaven) | 30.3 | 26.8 | 26.6 | 23.5 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 40.7 | 41.5 | +2 % | 2/2/2 (lowered: city Heaven) | 25.8 | 25.4 | 23.1 | 22.8 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 40.0 | 43.9 | +10 % | 2/2/2 (lowered: city Heaven) | 27.4 | 25.0 | 23.6 | 21.4 | 57.1, -55.5 | volcanoes |
| grasslands | 37.3 | 37.4 | +0 % | 3/3/3 | 28.2 | 27.9 | 25.6 | 25.7 | 4.5, -0.4 | grasslands |
| grasslands: running | 37.9 | 37.5 | -1 % | 3/3/3 | 28.0 | 28.0 | 25.2 | 25.6 | 4.4, -0.3 | grasslands |
| meadows | 37.6 | 37.1 | -1 % | 3/3/3 | 28.0 | 28.2 | 25.5 | 25.9 | 6.4, 5.9 | meadows |
| meadows: running | 41.2 | 40.7 | -1 % | 3/3/3 | 26.6 | 26.9 | 23.2 | 23.6 | 6.4, 6.0 | meadows |
| farms | 38.6 | 38.1 | -1 % | 3/3/3 | 27.4 | 27.7 | 24.8 | 25.2 | 1.5, -1.2 | farms |
| farms: running | - | 37.4 | - | 3/3/3 | - | 28.0 | - | 25.7 | 1.6, -1.1 | farms |
| savannahs | 40.7 | 39.7 | -2 % | 3/3/3 | 26.1 | 26.4 | 23.5 | 24.2 | -6.8, -17.3 | savannahs |
| savannahs: running | 39.1 | 38.2 | -2 % | 3/3/3 | 27.4 | 27.8 | 24.5 | 25.2 | -6.6, -17.3 | savannahs |
| hills | 37.1 | 37.9 | +2 % | 3/3/3 | 28.3 | 27.9 | 26.0 | 25.5 | -9.7, 5.3 | hills |
| hills: running | 39.5 | 40.8 | +3 % | 3/3/3 | 27.5 | 26.9 | 24.4 | 23.6 | -9.7, 5.3 | hills |
| mountains | 46.4 | 46.2 | -0 % | 3/3/3 | 22.8 | 22.7 | 20.6 | 20.6 | 10.5, 0.4 | mountains |
| mountains: running | 45.1 | 45.0 | -0 % | 3/3/3 | 23.8 | 23.7 | 21.2 | 21.3 | 10.5, 0.5 | mountains |
| tundras | 37.5 | 38.4 | +2 % | 3/3/3 | 28.1 | 27.5 | 25.2 | 24.8 | 59.3, -10.2 | tundras |
| tundras: running | 37.5 | 38.0 | +1 % | 3/3/3 | 28.4 | 27.8 | 25.3 | 25.0 | 59.4, -10.2 | tundras |
| plains | 39.1 | 38.9 | -1 % | 3/3/3 | 27.0 | 27.0 | 24.7 | 24.7 | 0.7, -8.0 | plains |
| plains: running | 42.6 | 42.2 | -1 % | 3/3/3 | 26.4 | 26.5 | 22.5 | 22.7 | 0.7, -7.9 | plains |
| pine forests | 38.0 | 37.9 | -0 % | 3/3/3 | 27.6 | 27.6 | 25.4 | 25.4 | 31.2, -16.9 | pine forests |
| pine forests: running | 37.0 | 36.8 | -1 % | 3/3/3 | 28.9 | 29.0 | 26.1 | 26.2 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 33.0 | 40.8 | +24 % | 2/2/2 (lowered: biome temperate autumn forests) | 37.3 | 26.8 | 29.1 | 23.3 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 34.2 | 41.3 | +21 % | 2/2/2 (lowered: biome temperate autumn forests) | 36.7 | 27.0 | 28.1 | 23.1 | 13.3, -38.6 | temperate autumn forests |
| marshes | 39.7 | 39.9 | +1 % | 3/3/3 | 26.4 | 26.6 | 24.1 | 23.9 | 24.6, 13.0 | marshes |
| marshes: running | 39.8 | 39.9 | +0 % | 3/3/3 | 26.5 | 26.6 | 24.0 | 23.9 | 24.7, 13.0 | marshes |
| wetlands | 35.2 | 36.2 | +3 % | 3/3/3 | 29.7 | 29.9 | 27.4 | 26.6 | 20.7, 18.4 | wetlands |
| wetlands: running | 38.3 | 38.3 | +0 % | 3/3/3 | 29.1 | 29.2 | 25.1 | 25.1 | 20.7, 18.5 | wetlands |
| mountains and peaks | 45.1 | 44.9 | -0 % | 3/3/3 | 23.4 | 23.2 | 21.2 | 21.3 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 45.6 | 45.6 | +0 % | 3/3/3 | 23.3 | 23.1 | 20.9 | 20.9 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 21.9 | 21.5 | -2 % | 2/2/2 (lowered: biome volcanoes) | 49.0 | 49.7 | 19.5 | 18.1 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 21.1 | 20.9 | -1 % | 2/2/2 (lowered: biome volcanoes) | 52.9 | 51.9 | 20.1 | 18.7 | 61.5, -55.4 | volcanoes |
| coastal regions | 39.6 | 39.8 | +1 % | 3/3/3 | 26.7 | 26.5 | 24.3 | 24.0 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 39.5 | 39.7 | +1 % | 3/3/3 | 26.8 | 26.7 | 24.3 | 24.2 | -30.7, -1.2 | coastal regions |
| arctic regions | 40.0 | 41.2 | +3 % | 3/3/3 | 26.2 | 25.4 | 23.9 | 23.3 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 39.8 | 41.0 | +3 % | 3/3/3 | 26.4 | 25.5 | 24.0 | 23.4 | 83.9, 19.1 | arctic regions |
| canyons | 42.6 | 41.5 | -3 % | 3/3/3 | 24.8 | 25.4 | 22.6 | 23.2 | -8.0, -8.7 | canyons |
| canyons: running | 43.4 | 42.1 | -3 % | 3/3/3 | 24.5 | 25.1 | 22.1 | 22.8 | -8.1, -8.8 | canyons |
| mesas | 41.7 | 41.8 | +0 % | 3/3/3 | 25.3 | 25.1 | 23.0 | 22.9 | -16.4, 4.6 | mesas |
| mesas: running | 41.9 | 42.1 | +0 % | 3/3/3 | 25.5 | 25.3 | 22.9 | 22.7 | -16.3, 4.6 | mesas |
| canyon networks | 50.6 | 50.7 | +0 % | 3/3/3 | 20.9 | 20.8 | 18.7 | 18.7 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 39.7 | 40.1 | +1 % | 3/3/3 | 26.5 | 26.0 | 24.1 | 23.9 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 38.2 | 38.5 | +1 % | 3/3/3 | 27.5 | 27.3 | 25.1 | 24.9 | 39.9, 34.7 | cold steppes |
| highland moorland | 39.8 | 41.5 | +4 % | 3/3/3 | 26.1 | 25.2 | 24.0 | 22.9 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 38.7 | 40.6 | +5 % | 3/3/3 | 27.2 | 26.0 | 24.7 | 23.5 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 36.7 | 36.5 | -1 % | 3/3/3 | 28.6 | 28.9 | 26.2 | 26.4 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 36.1 | 36.2 | +0 % | 3/3/3 | 29.2 | 29.3 | 26.6 | 26.6 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 40.6 | 40.6 | +0 % | 3/3/3 | 26.5 | 26.5 | 23.6 | 23.6 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 40.7 | 40.8 | +0 % | 3/3/3 | 26.6 | 26.6 | 23.6 | 23.6 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 39.7 | 39.9 | +1 % | 3/3/3 | 26.6 | 26.6 | 24.1 | 23.9 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 40.7 | 40.7 | +0 % | 3/3/3 | 26.3 | 26.2 | 23.5 | 23.4 | 61.6, -0.8 | volcanic tundra |
| burned plain | 42.8 | 43.1 | +1 % | 3/3/3 | 24.9 | 24.8 | 22.3 | 22.1 | 37.5, 0.0 | burned plain |
| burned plain: running | 42.5 | 42.7 | +0 % | 3/3/3 | 25.0 | 25.2 | 22.5 | 22.4 | 37.5, 0.1 | burned plain |
| geothermal caldera | 37.9 | 38.1 | +1 % | 3/3/3 | 27.6 | 27.5 | 25.2 | 25.3 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 36.3 | 36.5 | +1 % | 3/3/3 | 29.8 | 29.8 | 26.3 | 26.2 | 27.9, -43.8 | geothermal caldera |
| glacial | 26.1 | 31.2 | +20 % | 2/2/2 (lowered: city Kethrys Spire) | 42.2 | 34.5 | 36.2 | 30.5 | 76.3, -35.0 | glacial |
| glacial: running | 26.7 | 31.6 | +18 % | 2/2/2 (lowered: city Kethrys Spire) | 45.5 | 38.3 | 36.0 | 30.0 | 76.3, -35.1 | glacial |
| taigas | 37.6 | 37.6 | +0 % | 3/3/3 | 28.0 | 28.1 | 25.7 | 25.6 | 67.6, 20.8 | taigas |
| taigas: running | 36.5 | 36.4 | -0 % | 3/3/3 | 29.5 | 29.7 | 26.4 | 26.4 | 67.7, 20.9 | taigas |
| rocky coastal | 49.7 | 49.6 | -0 % | 3/3/3 | 21.4 | 21.3 | 19.0 | 19.0 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 48.7 | 48.4 | -1 % | 3/3/3 | 21.9 | 22.0 | 19.4 | 19.4 | -22.8, -13.1 | rocky coastal |
| mistward_castle: first hall | 47.7 | 47.9 | +0 % | 3/3/3 | 22.1 | 21.8 | 19.9 | 19.7 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 47.7 | 47.8 | +0 % | 3/3/3 | 21.8 | 21.8 | 20.1 | 20.0 | 0.0, 0.0 | - |

Over the 88 places measured in both: Epic everywhere (rd.Quality27 0) 37.7 FPS on average, High where it costs (rd.Quality27 1) 38.9 (+3 %). In the cities' squares and streets alone: 34.2 against 36.5 (+7 %). Inside a home in each city: 36.4 against 40.8 (+12 %).

### 1920x1080

Measured (High where it costs (rd.Quality27 1) 2026-12-12 11:35 and Epic everywhere (rd.Quality27 0) 2026-12-12 13:31) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap. Epic everywhere (rd.Quality27 0): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)); High where it costs (rd.Quality27 1): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | Epic FPS | High FPS | Change | Groups with the rule on (GI/refl/shadow) | Epic p95 ms | High p95 ms | Epic GPU ms | High GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.9 | 33.1 | +15 % | 2/2/2 (lowered: city Brokenspire) | 39.5 | 33.6 | 33.3 | 28.9 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 36.9 | 37.6 | +2 % | 2/2/2 (lowered: city Brokenspire) | 29.0 | 28.0 | 25.7 | 25.3 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 30.0 | 34.4 | +15 % | 2/2/2 (lowered: city Brokenspire) | 36.8 | 31.3 | 32.0 | 27.8 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 37.7 | 38.5 | +2 % | 2/2/2 (lowered: city Brokenspire) | 27.6 | 27.2 | 25.3 | 24.7 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 34.6 | 40.4 | +17 % | 2/2/2 (lowered: city Brokenspire) | 33.8 | 27.8 | 27.7 | 23.5 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 30.3 | 33.3 | +10 % | 2/2/2 (lowered: city Ashenreach) | 36.4 | 32.9 | 31.7 | 28.5 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 34.6 | 36.7 | +6 % | 2/2/2 (lowered: city Ashenreach) | 30.9 | 29.1 | 27.4 | 25.9 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 34.5 | 39.2 | +14 % | 2/2/2 (lowered: city Ashenreach) | 31.4 | 27.9 | 27.9 | 24.3 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 40.5 | 40.6 | +0 % | 2/2/2 (lowered: city Ashenreach) | 25.7 | 25.9 | 23.6 | 23.5 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 35.1 | 41.5 | +18 % | 2/2/2 (lowered: city Ashenreach) | 32.7 | 26.9 | 27.3 | 22.9 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 29.5 | 32.7 | +11 % | 2/2/2 (lowered: city Graymourne) | 37.6 | 33.7 | 32.6 | 29.2 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 31.7 | 34.6 | +9 % | 2/2/2 (lowered: city Graymourne) | 33.7 | 30.6 | 30.3 | 27.7 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 34.7 | 38.5 | +11 % | 2/2/2 (lowered: city Graymourne) | 31.9 | 28.1 | 27.4 | 24.7 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 38.2 | 43.3 | +13 % | 2/2/2 (lowered: city Graymourne) | 27.5 | 24.3 | 24.8 | 22.0 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 33.7 | 38.1 | +13 % | 2/2/2 (lowered: city Graymourne) | 34.5 | 30.0 | 28.2 | 24.9 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 29.4 | 33.2 | +13 % | 2/2/2 (lowered: city Vel Morrath) | 37.5 | 33.1 | 32.5 | 28.8 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 34.3 | 36.7 | +7 % | 2/2/2 (lowered: city Vel Morrath) | 31.0 | 28.9 | 27.7 | 25.9 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 35.0 | 39.3 | +12 % | 2/2/2 (lowered: city Vel Morrath) | 31.1 | 27.4 | 27.4 | 24.3 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 38.2 | 41.5 | +9 % | 2/2/2 (lowered: city Vel Morrath) | 27.3 | 25.5 | 25.0 | 22.9 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 32.6 | 41.1 | +26 % | 2/2/2 (lowered: city Vel Morrath) | 34.7 | 27.4 | 29.4 | 23.2 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 26.6 | 29.8 | +12 % | 2/2/2 (lowered: city Kethrys Spire) | 42.6 | 37.1 | 36.1 | 32.2 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 34.6 | 36.9 | +7 % | 2/2/2 (lowered: city Kethrys Spire) | 31.5 | 29.0 | 27.6 | 25.6 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 33.7 | 36.3 | +8 % | 2/2/2 (lowered: city Kethrys Spire) | 32.3 | 29.9 | 28.5 | 26.3 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 40.0 | 40.8 | +2 % | 2/2/2 (lowered: city Kethrys Spire) | 25.8 | 25.7 | 23.5 | 23.0 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 36.9 | 41.9 | +14 % | 2/2/2 (lowered: city Kethrys Spire) | 30.4 | 26.7 | 25.9 | 22.8 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 29.5 | 35.4 | +20 % | 2/2/2 (lowered: city Heaven) | 37.2 | 32.8 | 32.5 | 26.8 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 39.6 | 39.9 | +1 % | 2/2/2 (lowered: city Heaven) | 26.8 | 27.6 | 23.9 | 23.6 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 37.9 | 34.3 | -9 % | 2/2/2 (lowered: city Heaven) | 29.3 | 32.4 | 24.9 | 27.6 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 40.5 | 41.4 | +2 % | 2/2/2 (lowered: city Heaven) | 26.0 | 25.8 | 23.1 | 22.5 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 40.2 | 43.8 | +9 % | 2/2/2 (lowered: city Heaven) | 27.0 | 25.0 | 23.6 | 21.4 | 57.1, -55.5 | volcanoes |
| grasslands | 38.2 | 37.6 | -2 % | 3/3/3 | 27.4 | 27.6 | 25.1 | 25.5 | 4.5, -0.4 | grasslands |
| grasslands: running | 38.4 | 38.1 | -1 % | 3/3/3 | 27.5 | 27.7 | 25.0 | 25.2 | 4.4, -0.3 | grasslands |
| meadows | 37.9 | 37.7 | -1 % | 3/3/3 | 27.8 | 27.8 | 25.3 | 25.4 | 6.4, 5.9 | meadows |
| meadows: running | 41.5 | 41.3 | -0 % | 3/3/3 | 26.4 | 26.4 | 23.1 | 23.2 | 6.4, 6.0 | meadows |
| farms | 37.5 | 38.8 | +3 % | 3/3/3 | 28.0 | 27.2 | 25.7 | 24.8 | 1.5, -1.2 | farms |
| farms: running | 37.0 | 38.1 | +3 % | 3/3/3 | 28.5 | 27.5 | 26.0 | 25.2 | 1.6, -1.1 | farms |
| savannahs | 40.9 | 40.7 | -0 % | 3/3/3 | 26.0 | 26.1 | 23.4 | 23.5 | -6.8, -17.3 | savannahs |
| savannahs: running | 39.2 | 39.1 | -0 % | 3/3/3 | 27.3 | 27.3 | 24.4 | 24.5 | -6.6, -17.3 | savannahs |
| hills | 37.0 | 38.5 | +4 % | 3/3/3 | 28.3 | 27.4 | 26.0 | 25.1 | -9.7, 5.3 | hills |
| hills: running | 39.6 | 40.0 | +1 % | 3/3/3 | 27.9 | 27.2 | 24.3 | 24.1 | -9.7, 5.2 | hills |
| mountains | 46.1 | 46.0 | -0 % | 3/3/3 | 22.9 | 23.0 | 20.5 | 20.8 | 10.5, 0.4 | mountains |
| mountains: running | 44.7 | 44.8 | +0 % | 3/3/3 | 24.0 | 24.0 | 21.2 | 21.4 | 10.5, 0.5 | mountains |
| tundras | 37.5 | 38.4 | +2 % | 3/3/3 | 28.4 | 27.5 | 25.4 | 24.6 | 59.3, -10.2 | tundras |
| tundras: running | 37.8 | 38.1 | +1 % | 3/3/3 | 28.3 | 27.9 | 25.1 | 24.8 | 59.4, -10.2 | tundras |
| plains | 38.2 | 38.3 | +0 % | 3/3/3 | 27.7 | 27.4 | 25.2 | 25.2 | 0.7, -8.0 | plains |
| plains: running | 45.1 | 45.3 | +0 % | 3/3/3 | 26.6 | 26.6 | 21.2 | 21.1 | 0.7, -7.9 | plains |
| pine forests | 38.2 | 37.8 | -1 % | 3/3/3 | 27.9 | 27.9 | 25.2 | 25.5 | 31.2, -16.9 | pine forests |
| pine forests: running | 37.2 | 36.8 | -1 % | 3/3/3 | 28.9 | 29.0 | 25.9 | 26.2 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 32.9 | 41.0 | +25 % | 2/2/2 (lowered: biome temperate autumn forests) | 37.6 | 26.8 | 29.2 | 23.3 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 34.1 | 41.4 | +21 % | 2/2/2 (lowered: biome temperate autumn forests) | 37.0 | 27.0 | 28.1 | 23.1 | 13.3, -38.6 | temperate autumn forests |
| marshes | 40.5 | 39.7 | -2 % | 3/3/3 | 26.1 | 26.5 | 23.5 | 24.0 | 24.6, 13.0 | marshes |
| marshes: running | 40.6 | 39.8 | -2 % | 3/3/3 | 26.1 | 26.4 | 23.4 | 24.0 | 24.7, 13.0 | marshes |
| wetlands | 35.7 | 35.1 | -2 % | 3/3/3 | 29.7 | 30.1 | 27.1 | 27.5 | 20.7, 18.4 | wetlands |
| wetlands: running | 38.8 | 38.3 | -1 % | 3/3/3 | 28.7 | 29.2 | 24.7 | 25.1 | 20.7, 18.5 | wetlands |
| mountains and peaks | 45.6 | 45.0 | -1 % | 3/3/3 | 23.2 | 23.7 | 21.0 | 21.2 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 45.8 | 45.5 | -1 % | 3/3/3 | 23.3 | 23.4 | 20.7 | 21.0 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 21.2 | 21.8 | +3 % | 2/2/2 (lowered: biome volcanoes) | 51.2 | 48.8 | 19.6 | 18.0 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 21.0 | 21.1 | +0 % | 2/2/2 (lowered: biome volcanoes) | 52.2 | 52.2 | 20.2 | 18.6 | 61.5, -55.4 | volcanoes |
| coastal regions | 39.5 | 38.9 | -2 % | 3/3/3 | 26.9 | 27.1 | 24.3 | 24.6 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 39.3 | 38.7 | -2 % | 3/3/3 | 27.2 | 27.4 | 24.4 | 24.8 | -30.7, -1.2 | coastal regions |
| arctic regions | 41.3 | 39.9 | -3 % | 3/3/3 | 25.6 | 26.1 | 23.4 | 24.0 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 40.9 | 39.7 | -3 % | 3/3/3 | 25.9 | 26.6 | 23.5 | 24.1 | 83.9, 19.1 | arctic regions |
| canyons | 41.5 | 41.5 | +0 % | 3/3/3 | 25.6 | 25.4 | 23.2 | 23.2 | -8.0, -8.7 | canyons |
| canyons: running | 42.0 | 41.9 | -0 % | 3/3/3 | 25.4 | 25.2 | 22.9 | 22.9 | -8.1, -8.8 | canyons |
| mesas | 41.6 | 41.0 | -1 % | 3/3/3 | 25.5 | 25.7 | 23.0 | 23.2 | -16.4, 4.6 | mesas |
| mesas: running | 41.9 | 41.7 | -0 % | 3/3/3 | 25.7 | 25.6 | 22.8 | 22.9 | -16.3, 4.6 | mesas |
| canyon networks | 50.7 | 50.7 | +0 % | 3/3/3 | 21.1 | 21.0 | 18.7 | 18.5 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 39.7 | 39.6 | -0 % | 3/3/3 | 26.7 | 26.5 | 24.2 | 24.1 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 38.5 | 38.2 | -1 % | 3/3/3 | 27.6 | 27.6 | 25.0 | 25.1 | 39.9, 34.7 | cold steppes |
| highland moorland | 41.4 | 41.4 | +0 % | 3/3/3 | 25.6 | 25.3 | 23.0 | 23.0 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 40.3 | 40.3 | +0 % | 3/3/3 | 26.5 | 26.3 | 23.6 | 23.7 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 36.8 | 36.7 | -0 % | 3/3/3 | 28.8 | 28.4 | 26.2 | 26.2 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 36.3 | 36.1 | -1 % | 3/3/3 | 29.2 | 29.2 | 26.5 | 26.6 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 40.5 | 40.4 | -0 % | 3/3/3 | 26.6 | 26.6 | 23.7 | 23.7 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 40.6 | 40.6 | +0 % | 3/3/3 | 26.7 | 26.6 | 23.7 | 23.7 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 39.6 | 39.6 | +0 % | 3/3/3 | 26.6 | 26.5 | 24.0 | 23.9 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 40.6 | 40.6 | +0 % | 3/3/3 | 26.3 | 26.1 | 23.4 | 23.4 | 61.6, -0.8 | volcanic tundra |
| burned plain | 42.7 | 42.7 | +0 % | 3/3/3 | 25.0 | 24.8 | 22.3 | 22.3 | 37.5, 0.0 | burned plain |
| burned plain: running | 42.3 | 42.4 | +0 % | 3/3/3 | 25.2 | 25.1 | 22.6 | 22.6 | 37.5, 0.1 | burned plain |
| geothermal caldera | 37.9 | 37.9 | +0 % | 3/3/3 | 27.8 | 27.6 | 25.4 | 25.1 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 36.3 | 36.3 | +0 % | 3/3/3 | 30.0 | 29.9 | 26.4 | 26.2 | 27.9, -43.8 | geothermal caldera |
| glacial | 27.4 | 30.0 | +9 % | 2/2/2 (lowered: city Kethrys Spire) | 41.2 | 37.2 | 34.5 | 31.3 | 76.3, -35.0 | glacial |
| glacial: running | 28.3 | 31.4 | +11 % | 2/2/2 (lowered: city Kethrys Spire) | 41.2 | 37.7 | 33.4 | 30.3 | 76.3, -35.0 | glacial |
| taigas | 37.4 | 37.5 | +0 % | 3/3/3 | 28.4 | 28.0 | 25.8 | 25.7 | 67.6, 20.8 | taigas |
| taigas: running | 36.4 | 36.4 | +0 % | 3/3/3 | 29.7 | 29.5 | 26.4 | 26.5 | 67.7, 20.9 | taigas |
| rocky coastal | 50.1 | 49.8 | -1 % | 3/3/3 | 21.3 | 21.3 | 18.9 | 19.0 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 49.0 | 48.8 | -0 % | 3/3/3 | 21.9 | 21.9 | 19.3 | 19.4 | -22.8, -13.1 | rocky coastal |
| mistward_castle: first hall | 47.6 | 47.9 | +1 % | 3/3/3 | 22.1 | 21.9 | 19.9 | 19.8 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 47.6 | 47.7 | +0 % | 3/3/3 | 21.9 | 21.8 | 20.1 | 20.0 | 0.0, 0.0 | - |

Over the 89 places measured in both: Epic everywhere (rd.Quality27 0) 37.8 FPS on average, High where it costs (rd.Quality27 1) 39.0 (+3 %). In the cities' squares and streets alone: 34.4 against 37.0 (+7 %). Inside a home in each city: 35.5 against 41.1 (+16 %).

## List 27: Lumen and shadows at High (Development)

Written 2026-12-12 18:38 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Quality27 0|1 -WildsOnly -PlacesFrom <one places file>`, `RD/RDList16.cpp`), the editor closed, full screen, the same package run twice over the same places: **Epic** (`-RDQuality27=0`: the player's groups, every one at Epic) and **High** (`-RDQuality27=1`, the list of 2026-12-11's PR 1, `RD/RDList27a.cpp`: the scalability groups Global Illumination (Lumen's GI), Reflections (Lumen's reflections) and Shadows (the virtual shadow maps) lowered from Epic to High while she is in a city or in the wilds' worst biomes: the volcanoes, the glacial land, the temperate autumn forests). Each city's square and a street about 100 m off it at noon and at midnight, each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time. The groups column is what the engine read at the end of the place's measure in the run with the rule on (lowered: why the rule held them there); a place whose groups read 3/3/3 there was measured at Epic in both runs.

### 3840x2160

Measured (High where it costs (rd.Quality27 1) 2026-12-12 14:29 and Epic everywhere (rd.Quality27 0) 2026-12-12 16:33) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap. Epic everywhere (rd.Quality27 0): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)); High where it costs (rd.Quality27 1): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | Epic FPS | High FPS | Change | Groups with the rule on (GI/refl/shadow) | Epic p95 ms | High p95 ms | Epic GPU ms | High GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 27.3 | 29.0 | +6 % | 2/2/2 (lowered: city Brokenspire) | 41.3 | 39.6 | 34.1 | 31.3 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 34.7 | 36.0 | +4 % | 2/2/2 (lowered: city Brokenspire) | 32.7 | 30.9 | 27.1 | 25.7 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 29.2 | 31.1 | +7 % | 2/2/2 (lowered: city Brokenspire) | 38.0 | 34.8 | 32.6 | 30.7 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 34.3 | 36.6 | +7 % | 2/2/2 (lowered: city Brokenspire) | 31.4 | 29.1 | 27.7 | 26.0 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 31.5 | 34.3 | +9 % | 2/2/2 (lowered: city Brokenspire) | 36.4 | 34.4 | 30.1 | 25.1 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 26.5 | 27.7 | +5 % | 2/2/2 (lowered: city Ashenreach) | 42.1 | 41.9 | 36.1 | 33.6 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 33.5 | 34.6 | +3 % | 2/2/2 (lowered: city Ashenreach) | 33.4 | 33.2 | 28.2 | 27.3 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 32.6 | 36.5 | +12 % | 2/2/2 (lowered: city Ashenreach) | 33.3 | 30.4 | 29.2 | 25.9 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 37.4 | 39.5 | +6 % | 2/2/2 (lowered: city Ashenreach) | 28.6 | 27.5 | 25.4 | 24.0 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 33.7 | 36.2 | +7 % | 2/2/2 (lowered: city Ashenreach) | 33.9 | 30.9 | 27.6 | 24.4 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 24.8 | 29.5 | +19 % | 2/2/2 (lowered: city Graymourne) | 45.4 | 37.7 | 38.3 | 32.3 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 29.8 | 31.4 | +5 % | 2/2/2 (lowered: city Graymourne) | 38.2 | 36.0 | 32.0 | 30.3 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 32.2 | 35.6 | +11 % | 2/2/2 (lowered: city Graymourne) | 35.2 | 31.2 | 29.1 | 26.3 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 38.0 | 40.4 | +6 % | 2/2/2 (lowered: city Graymourne) | 28.4 | 26.8 | 24.7 | 23.2 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 30.7 | 34.7 | +13 % | 2/2/2 (lowered: city Graymourne) | 37.5 | 33.2 | 30.7 | 26.8 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 26.1 | 29.2 | +12 % | 2/2/2 (lowered: city Vel Morrath) | 45.1 | 38.0 | 36.4 | 32.6 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 34.0 | 34.3 | +1 % | 2/2/2 (lowered: city Vel Morrath) | 34.3 | 32.0 | 27.7 | 27.4 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 30.1 | 32.5 | +8 % | 2/2/2 (lowered: city Vel Morrath) | 37.7 | 34.8 | 31.2 | 28.8 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 36.0 | 37.6 | +4 % | 2/2/2 (lowered: city Vel Morrath) | 30.4 | 29.6 | 26.2 | 24.8 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 30.6 | 36.6 | +20 % | 2/2/2 (lowered: city Vel Morrath) | 37.5 | 30.9 | 31.1 | 25.4 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 22.5 | 24.2 | +8 % | 2/2/2 (lowered: city Kethrys Spire) | 51.6 | 47.4 | 40.9 | 35.5 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 28.6 | 30.7 | +7 % | 2/2/2 (lowered: city Kethrys Spire) | 39.8 | 36.5 | 30.3 | 28.8 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 31.7 | 33.2 | +5 % | 2/2/2 (lowered: city Kethrys Spire) | 35.4 | 34.0 | 30.0 | 27.0 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 36.1 | 38.7 | +7 % | 2/2/2 (lowered: city Kethrys Spire) | 29.6 | 28.0 | 26.3 | 24.4 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 33.4 | 34.4 | +3 % | 2/2/2 (lowered: city Kethrys Spire) | 33.1 | 32.8 | 28.2 | 24.6 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 29.1 | 30.4 | +4 % | 2/2/2 (lowered: city Heaven) | 38.8 | 36.8 | 32.5 | 31.1 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 36.2 | 40.3 | +11 % | 2/2/2 (lowered: city Heaven) | 31.5 | 27.7 | 25.7 | 23.0 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 34.5 | 35.4 | +3 % | 2/2/2 (lowered: city Heaven) | 32.2 | 31.2 | 27.1 | 26.4 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 37.9 | 39.9 | +5 % | 2/2/2 (lowered: city Heaven) | 29.0 | 27.5 | 24.4 | 23.1 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 36.7 | 40.9 | +11 % | 2/2/2 (lowered: city Heaven) | 30.0 | 27.4 | 25.5 | 22.6 | 57.1, -55.5 | volcanoes |
| grasslands | 34.5 | 35.8 | +4 % | 3/3/3 | 31.2 | 29.8 | 27.7 | 26.8 | 4.5, -0.4 | grasslands |
| grasslands: running | 34.8 | 35.4 | +2 % | 3/3/3 | 30.7 | 30.1 | 27.5 | 27.1 | 4.4, -0.3 | grasslands |
| meadows | 35.5 | 35.7 | +1 % | 3/3/3 | 30.1 | 29.8 | 26.7 | 26.7 | 6.4, 5.9 | meadows |
| meadows: running | 38.6 | 38.9 | +1 % | 3/3/3 | 28.6 | 28.2 | 24.5 | 24.4 | 6.4, 6.0 | meadows |
| farms | 35.8 | 36.2 | +1 % | 3/3/3 | 29.9 | 29.4 | 26.6 | 26.4 | 1.5, -1.2 | farms |
| farms: running | 35.1 | 35.2 | +0 % | 3/3/3 | 30.5 | 30.5 | 27.1 | 27.2 | 1.6, -1.1 | farms |
| savannahs | 37.7 | 37.6 | -0 % | 3/3/3 | 29.0 | 28.4 | 25.4 | 25.5 | -6.8, -17.3 | savannahs |
| savannahs: running | 37.4 | 37.1 | -1 % | 3/3/3 | 29.0 | 29.6 | 25.5 | 25.7 | -6.6, -17.3 | savannahs |
| hills | 36.1 | 36.2 | +0 % | 3/3/3 | 29.5 | 29.5 | 26.4 | 26.5 | -9.7, 5.3 | hills |
| hills: running | 37.6 | 37.9 | +1 % | 3/3/3 | 29.3 | 29.3 | 25.4 | 25.3 | -9.7, 5.2 | hills |
| mountains | 42.9 | 43.0 | +0 % | 3/3/3 | 26.0 | 25.0 | 22.1 | 22.1 | 10.5, 0.4 | mountains |
| mountains: running | 40.3 | 40.4 | +0 % | 3/3/3 | 27.6 | 27.1 | 23.6 | 23.6 | 10.5, 0.5 | mountains |
| tundras | 35.4 | 34.3 | -3 % | 3/3/3 | 30.8 | 31.3 | 26.8 | 27.9 | 59.3, -10.2 | tundras |
| tundras: running | 34.8 | 34.1 | -2 % | 3/3/3 | 31.1 | 31.6 | 27.1 | 28.0 | 59.4, -10.2 | tundras |
| plains | 36.9 | 36.2 | -2 % | 3/3/3 | 29.9 | 29.5 | 25.8 | 26.4 | 0.7, -8.0 | plains |
| plains: running | 39.0 | 38.9 | -0 % | 3/3/3 | 29.5 | 29.3 | 24.3 | 24.5 | 0.7, -7.9 | plains |
| pine forests | 35.9 | 36.0 | +0 % | 3/3/3 | 30.9 | 29.7 | 26.6 | 26.6 | 31.2, -16.9 | pine forests |
| pine forests: running | 34.9 | 35.0 | +0 % | 3/3/3 | 31.4 | 30.8 | 27.4 | 27.4 | 31.3, -17.0 | pine forests |
| temperate autumn forests | 31.8 | 37.8 | +19 % | 2/2/2 (lowered: biome temperate autumn forests) | 38.4 | 29.3 | 29.9 | 24.9 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 32.0 | 38.0 | +19 % | 2/2/2 (lowered: biome temperate autumn forests) | 39.1 | 29.5 | 29.7 | 24.9 | 13.3, -38.6 | temperate autumn forests |
| marshes | 37.1 | 37.2 | +0 % | 3/3/3 | 28.9 | 28.7 | 25.6 | 25.7 | 24.6, 13.0 | marshes |
| marshes: running | 37.2 | 37.3 | +0 % | 3/3/3 | 29.6 | 28.8 | 25.6 | 25.6 | 24.7, 13.0 | marshes |
| wetlands | 33.8 | 32.7 | -3 % | 3/3/3 | 32.6 | 32.5 | 28.4 | 29.4 | 20.7, 18.4 | wetlands |
| wetlands: running | 36.0 | 35.8 | -1 % | 3/3/3 | 31.5 | 31.8 | 26.5 | 26.7 | 20.7, 18.5 | wetlands |
| mountains and peaks | 42.2 | 42.3 | +0 % | 3/3/3 | 25.5 | 25.5 | 22.5 | 22.5 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 42.6 | 42.6 | +0 % | 3/3/3 | 25.8 | 25.5 | 22.2 | 22.2 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 17.6 | 18.0 | +2 % | 2/2/2 (lowered: biome volcanoes) | 60.6 | 60.2 | 20.5 | 19.2 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 17.0 | 17.4 | +2 % | 2/2/2 (lowered: biome volcanoes) | 64.6 | 64.0 | 21.3 | 20.1 | 61.5, -55.4 | volcanoes |
| coastal regions | 36.3 | 35.4 | -2 % | 3/3/3 | 29.9 | 30.1 | 26.3 | 27.0 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 37.2 | 36.2 | -3 % | 3/3/3 | 29.4 | 29.7 | 25.7 | 26.4 | -30.7, -1.2 | coastal regions |
| arctic regions | 40.5 | 39.7 | -2 % | 3/3/3 | 27.1 | 26.8 | 23.4 | 24.0 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 39.7 | 38.8 | -2 % | 3/3/3 | 26.9 | 27.5 | 23.9 | 24.5 | 83.9, 19.1 | arctic regions |
| canyons | 40.3 | 39.7 | -1 % | 3/3/3 | 26.4 | 26.9 | 23.7 | 24.0 | -8.0, -8.7 | canyons |
| canyons: running | 40.1 | 39.5 | -1 % | 3/3/3 | 26.7 | 27.4 | 23.8 | 24.1 | -8.1, -8.8 | canyons |
| mesas | 39.0 | 39.3 | +1 % | 3/3/3 | 27.7 | 27.5 | 24.3 | 24.2 | -16.4, 4.6 | mesas |
| mesas: running | 38.9 | 38.7 | -1 % | 3/3/3 | 28.1 | 28.2 | 24.4 | 24.6 | -16.3, 4.6 | mesas |
| canyon networks | 46.3 | 46.7 | +1 % | 3/3/3 | 23.5 | 23.2 | 20.4 | 20.2 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes: running | 34.6 | 37.9 | +10 % | 3/3/3 | 31.8 | 28.6 | 27.5 | 25.2 | 39.9, 34.7 | cold steppes |
| highland moorland | 36.2 | 39.1 | +8 % | 3/3/3 | 30.1 | 27.5 | 26.2 | 24.3 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 37.4 | 38.3 | +2 % | 3/3/3 | 29.4 | 28.0 | 25.3 | 24.8 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 34.1 | 34.8 | +2 % | 3/3/3 | 32.2 | 30.2 | 28.1 | 27.4 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 33.5 | 34.3 | +2 % | 3/3/3 | 32.6 | 31.1 | 28.6 | 27.9 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 37.4 | 39.1 | +5 % | 3/3/3 | 30.6 | 27.9 | 25.4 | 24.3 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 37.6 | 38.8 | +3 % | 3/3/3 | 29.9 | 28.4 | 25.2 | 24.6 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 37.1 | 37.3 | +1 % | 3/3/3 | 29.1 | 28.8 | 25.7 | 25.3 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 35.2 | 38.0 | +8 % | 3/3/3 | 31.4 | 28.5 | 26.6 | 24.9 | 61.6, -0.8 | volcanic tundra |
| burned plain | 38.4 | 39.0 | +2 % | 3/3/3 | 28.2 | 27.5 | 24.8 | 24.5 | 37.5, 0.0 | burned plain |
| burned plain: running | 38.5 | 38.9 | +1 % | 3/3/3 | 28.4 | 27.8 | 24.7 | 24.6 | 37.5, 0.1 | burned plain |
| geothermal caldera | 35.7 | 35.8 | +0 % | 3/3/3 | 30.2 | 29.9 | 26.7 | 26.7 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 34.7 | 34.7 | +0 % | 3/3/3 | 31.6 | 31.7 | 27.4 | 27.4 | 27.9, -43.8 | geothermal caldera |
| glacial | 21.8 | 25.6 | +17 % | 2/2/2 (lowered: city Kethrys Spire) | 52.2 | 46.7 | 43.6 | 35.4 | 76.3, -35.0 | glacial |
| glacial: running | 23.4 | 27.3 | +17 % | 2/2/2 (lowered: city Kethrys Spire) | 51.2 | 44.3 | 40.8 | 33.4 | 76.3, -35.1 | glacial |
| taigas | 36.0 | 36.2 | +1 % | 3/3/3 | 29.6 | 29.6 | 26.6 | 26.4 | 67.6, 20.8 | taigas |
| taigas: running | 34.8 | 35.1 | +1 % | 3/3/3 | 31.4 | 31.1 | 27.6 | 27.3 | 67.7, 20.9 | taigas |
| rocky coastal | 46.5 | 47.0 | +1 % | 3/3/3 | 23.4 | 22.9 | 20.3 | 20.1 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 45.0 | 46.0 | +2 % | 3/3/3 | 24.8 | 23.5 | 20.9 | 20.5 | -22.8, -13.1 | rocky coastal |
| mistward_castle: first hall | 39.5 | 45.6 | +15 % | 3/3/3 | 27.3 | 23.1 | 24.1 | 20.9 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 45.0 | 45.5 | +1 % | 3/3/3 | 24.3 | 23.3 | 21.2 | 21.0 | 0.0, 0.0 | - |
| cold steppes | 35.9 | - | - | - | 30.4 | - | 26.5 | - | 39.8, 34.8 | cold steppes |

Over the 88 places measured in both: Epic everywhere (rd.Quality27 0) 34.9 FPS on average, High where it costs (rd.Quality27 1) 36.2 (+4 %). In the cities' squares and streets alone: 31.8 against 33.9 (+7 %). Inside a home in each city: 32.8 against 36.2 (+10 %).

### 1920x1080

Measured (High where it costs (rd.Quality27 1) 2026-12-12 15:31 and Epic everywhere (rd.Quality27 0) 2026-12-12 17:35) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap. Epic everywhere (rd.Quality27 0): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)); High where it costs (rd.Quality27 1): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | Epic FPS | High FPS | Change | Groups with the rule on (GI/refl/shadow) | Epic p95 ms | High p95 ms | Epic GPU ms | High GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 23.9 | 29.3 | +23 % | 2/2/2 (lowered: city Brokenspire) | 48.1 | 39.1 | 39.3 | 32.0 | 0.0, -0.1 | farms |
| Brokenspire: square, midnight | 31.4 | 35.4 | +13 % | 2/2/2 (lowered: city Brokenspire) | 37.2 | 32.1 | 29.6 | 26.3 | 0.0, -0.1 | farms |
| Brokenspire: street, noon | 25.6 | 31.2 | +22 % | 2/2/2 (lowered: city Brokenspire) | 49.9 | 35.2 | 34.9 | 30.3 | 0.0, -0.2 | farms |
| Brokenspire: street, midnight | 32.8 | 35.2 | +7 % | 2/2/2 (lowered: city Brokenspire) | 37.0 | 30.9 | 28.3 | 26.6 | 0.0, -0.2 | farms |
| Brokenspire: inside a home, noon | 22.5 | 32.0 | +42 % | 2/2/2 (lowered: city Brokenspire) | 64.8 | 36.0 | 30.3 | 25.2 | 0.0, -0.0 | farms |
| Ashenreach: square, noon | 24.2 | 31.5 | +30 % | 2/2/2 (lowered: city Ashenreach) | 48.1 | 37.1 | 38.6 | 29.8 | 35.0, -0.1 | burned plain |
| Ashenreach: square, midnight | 29.9 | 32.6 | +9 % | 2/2/2 (lowered: city Ashenreach) | 38.2 | 35.5 | 31.3 | 28.1 | 35.0, -0.1 | burned plain |
| Ashenreach: street, noon | 31.5 | 36.2 | +15 % | 2/2/2 (lowered: city Ashenreach) | 38.9 | 30.6 | 29.9 | 26.1 | 35.0, -0.2 | burned plain |
| Ashenreach: street, midnight | 37.0 | 39.5 | +7 % | 2/2/2 (lowered: city Ashenreach) | 29.5 | 27.4 | 25.6 | 24.0 | 35.0, -0.2 | burned plain |
| Ashenreach: inside a home, noon | 31.0 | 34.8 | +12 % | 2/2/2 (lowered: city Ashenreach) | 36.4 | 32.4 | 29.1 | 25.0 | 35.0, -0.1 | burned plain |
| Graymourne: square, noon | 15.5 | 30.4 | +96 % | 2/2/2 (lowered: city Graymourne) | 76.8 | 36.9 | 62.8 | 31.3 | 99.0, -0.0 | coastal regions |
| Graymourne: square, midnight | 27.4 | 31.1 | +14 % | 2/2/2 (lowered: city Graymourne) | 45.7 | 36.2 | 33.9 | 30.7 | 99.0, -0.0 | coastal regions |
| Graymourne: street, noon | 30.3 | 35.9 | +18 % | 2/2/2 (lowered: city Graymourne) | 40.1 | 30.8 | 31.0 | 26.0 | 98.9, -0.0 | coastal regions |
| Graymourne: street, midnight | 34.6 | 38.8 | +12 % | 2/2/2 (lowered: city Graymourne) | 32.0 | 28.2 | 27.4 | 24.1 | 98.9, -0.0 | coastal regions |
| Graymourne: inside a home, noon | 30.2 | 34.0 | +13 % | 2/2/2 (lowered: city Graymourne) | 40.5 | 34.3 | 31.4 | 26.6 | 99.0, -0.0 | coastal regions |
| Vel Morrath: square, noon | 24.0 | 29.5 | +23 % | 2/2/2 (lowered: city Vel Morrath) | 52.4 | 39.1 | 39.7 | 31.4 | 27.5, 37.6 | mountains |
| Vel Morrath: square, midnight | 32.2 | 35.4 | +10 % | 2/2/2 (lowered: city Vel Morrath) | 36.4 | 32.6 | 29.2 | 26.4 | 27.5, 37.6 | mountains |
| Vel Morrath: street, noon | 32.0 | 36.9 | +15 % | 2/2/2 (lowered: city Vel Morrath) | 34.8 | 30.2 | 29.7 | 25.4 | 27.5, 37.7 | mountains |
| Vel Morrath: street, midnight | 35.2 | 38.5 | +9 % | 2/2/2 (lowered: city Vel Morrath) | 32.1 | 28.3 | 26.7 | 24.5 | 27.5, 37.7 | mountains |
| Vel Morrath: inside a home, noon | 27.1 | 35.1 | +30 % | 2/2/2 (lowered: city Vel Morrath) | 52.9 | 32.7 | 31.5 | 26.7 | 27.5, 37.6 | mountains |
| Kethrys Spire: square, noon | 21.0 | 26.3 | +25 % | 2/2/2 (lowered: city Kethrys Spire) | 61.7 | 44.7 | 42.4 | 35.3 | 76.3, -35.0 | glacial |
| Kethrys Spire: square, midnight | 30.1 | 31.0 | +3 % | 2/2/2 (lowered: city Kethrys Spire) | 37.8 | 36.6 | 31.4 | 28.0 | 76.3, -35.0 | glacial |
| Kethrys Spire: street, noon | 31.6 | 32.0 | +1 % | 2/2/2 (lowered: city Kethrys Spire) | 35.4 | 35.0 | 30.1 | 26.4 | 76.3, -35.1 | glacial |
| Kethrys Spire: street, midnight | 37.0 | 39.0 | +5 % | 2/2/2 (lowered: city Kethrys Spire) | 28.8 | 28.3 | 25.6 | 24.2 | 76.3, -35.1 | glacial |
| Kethrys Spire: inside a home, noon | 32.3 | 34.9 | +8 % | 2/2/2 (lowered: city Kethrys Spire) | 36.1 | 31.9 | 28.8 | 24.4 | 76.3, -35.0 | glacial |
| Heaven: square, noon | 26.1 | 30.7 | +18 % | 2/2/2 (lowered: city Heaven) | 45.7 | 37.0 | 35.8 | 30.7 | 57.1, -55.5 | volcanoes |
| Heaven: square, midnight | 31.8 | 37.3 | +17 % | 2/2/2 (lowered: city Heaven) | 35.9 | 30.8 | 29.7 | 24.7 | 57.1, -55.5 | volcanoes |
| Heaven: street, noon | 33.3 | 31.5 | -5 % | 2/2/2 (lowered: city Heaven) | 32.9 | 35.6 | 28.3 | 29.7 | 57.1, -55.6 | volcanoes |
| Heaven: street, midnight | 34.9 | 38.5 | +10 % | 2/2/2 (lowered: city Heaven) | 32.6 | 28.2 | 26.4 | 24.1 | 57.1, -55.6 | volcanoes |
| Heaven: inside a home, noon | 34.0 | 40.8 | +20 % | 2/2/2 (lowered: city Heaven) | 36.9 | 27.4 | 27.2 | 22.5 | 57.1, -55.5 | volcanoes |
| grasslands | 34.7 | 35.5 | +2 % | 3/3/3 | 30.6 | 30.2 | 27.6 | 26.9 | 4.5, -0.4 | grasslands |
| grasslands: running | 34.9 | 35.3 | +1 % | 3/3/3 | 30.8 | 30.6 | 27.4 | 27.1 | 4.4, -0.3 | grasslands |
| meadows | 35.0 | 35.5 | +1 % | 3/3/3 | 31.0 | 29.8 | 27.2 | 26.9 | 6.4, 5.9 | meadows |
| meadows: running | 38.5 | 38.9 | +1 % | 3/3/3 | 28.3 | 28.3 | 24.6 | 24.4 | 6.4, 6.0 | meadows |
| farms | 34.2 | 35.9 | +5 % | 3/3/3 | 32.2 | 29.7 | 27.9 | 26.5 | 1.5, -1.2 | farms |
| farms: running | 34.1 | 35.1 | +3 % | 3/3/3 | 32.0 | 30.6 | 27.9 | 27.2 | 1.6, -1.1 | farms |
| savannahs | 38.1 | 37.4 | -2 % | 3/3/3 | 28.6 | 28.8 | 25.1 | 25.5 | -6.8, -17.3 | savannahs |
| savannahs: running | 38.2 | 37.2 | -3 % | 3/3/3 | 28.3 | 29.2 | 24.9 | 25.6 | -6.6, -17.3 | savannahs |
| hills | 35.3 | 34.8 | -1 % | 3/3/3 | 30.0 | 31.0 | 27.1 | 27.6 | -9.7, 5.3 | hills |
| hills: running | 38.8 | 37.7 | -3 % | 3/3/3 | 28.7 | 30.1 | 24.6 | 25.4 | -9.7, 5.3 | hills |
| mountains | 43.5 | 42.9 | -1 % | 3/3/3 | 24.9 | 25.4 | 21.8 | 22.1 | 10.5, 0.4 | mountains |
| mountains: running | 39.2 | 40.4 | +3 % | 3/3/3 | 29.3 | 26.9 | 24.3 | 23.5 | 10.5, 0.5 | mountains |
| tundras | 34.4 | 35.6 | +3 % | 3/3/3 | 31.7 | 30.2 | 27.6 | 26.7 | 59.3, -10.2 | tundras |
| tundras: running | 31.5 | 35.0 | +11 % | 3/3/3 | 33.4 | 30.9 | 29.8 | 27.1 | 59.4, -10.2 | tundras |
| plains | 35.1 | 34.4 | -2 % | 3/3/3 | 29.3 | 30.8 | 27.0 | 27.9 | 0.7, -8.0 | plains |
| plains: running | 42.5 | 40.9 | -4 % | 3/3/3 | 28.1 | 29.7 | 22.3 | 23.2 | 0.7, -7.9 | plains |
| pine forests | 34.3 | 36.0 | +5 % | 3/3/3 | 29.8 | 30.1 | 28.0 | 26.6 | 31.2, -16.9 | pine forests |
| pine forests: running | 31.1 | 34.9 | +12 % | 3/3/3 | 31.9 | 31.0 | 30.6 | 27.4 | 31.3, -17.0 | pine forests |
| temperate autumn forests | - | 37.9 | - | 2/2/2 (lowered: biome temperate autumn forests) | - | 29.3 | - | 24.8 | 13.3, -38.6 | temperate autumn forests |
| temperate autumn forests: running | 31.5 | 38.0 | +21 % | 2/2/2 (lowered: biome temperate autumn forests) | 39.4 | 29.6 | 30.4 | 24.8 | 13.3, -38.6 | temperate autumn forests |
| marshes | 36.3 | 37.2 | +2 % | 3/3/3 | 30.0 | 29.0 | 26.2 | 25.7 | 24.6, 13.0 | marshes |
| marshes: running | 36.8 | 37.1 | +1 % | 3/3/3 | 29.2 | 29.1 | 25.9 | 25.7 | 24.7, 13.0 | marshes |
| wetlands | 33.2 | 33.6 | +1 % | 3/3/3 | 31.4 | 32.6 | 28.9 | 28.5 | 20.7, 18.4 | wetlands |
| wetlands: running | 36.5 | 36.0 | -1 % | 3/3/3 | 31.0 | 31.4 | 26.2 | 26.5 | 20.7, 18.5 | wetlands |
| mountains and peaks | 41.7 | 42.2 | +1 % | 3/3/3 | 26.7 | 26.0 | 22.8 | 22.5 | -15.1, -17.9 | mountains and peaks |
| mountains and peaks: running | 42.7 | 42.7 | +0 % | 3/3/3 | 25.9 | 25.6 | 22.2 | 22.2 | -15.1, -17.8 | mountains and peaks |
| volcanoes | 17.5 | 18.0 | +3 % | 2/2/2 (lowered: biome volcanoes) | 61.3 | 59.2 | 20.8 | 19.2 | 61.6, -55.5 | volcanoes |
| volcanoes: running | 16.3 | 17.2 | +6 % | 2/2/2 (lowered: biome volcanoes) | 73.9 | 65.2 | 21.9 | 20.1 | 61.5, -55.4 | volcanoes |
| coastal regions | 35.5 | 35.5 | +0 % | 3/3/3 | 29.7 | 30.2 | 26.8 | 26.9 | -30.8, -1.3 | coastal regions |
| coastal regions: running | 35.4 | 36.2 | +2 % | 3/3/3 | 31.2 | 30.0 | 26.8 | 26.3 | -30.7, -1.2 | coastal regions |
| arctic regions | 38.5 | 39.5 | +3 % | 3/3/3 | 28.6 | 26.9 | 24.7 | 24.1 | 84.0, 19.0 | arctic regions |
| arctic regions: running | 38.7 | 38.9 | +1 % | 3/3/3 | 28.2 | 27.7 | 24.6 | 24.4 | 83.9, 19.1 | arctic regions |
| canyons | 39.4 | 39.7 | +1 % | 3/3/3 | 27.9 | 27.3 | 24.1 | 24.1 | -8.0, -8.7 | canyons |
| canyons: running | 38.8 | 39.5 | +2 % | 3/3/3 | 27.9 | 27.4 | 24.5 | 24.1 | -8.1, -8.8 | canyons |
| mesas | 37.1 | 38.7 | +4 % | 3/3/3 | 29.5 | 27.4 | 25.5 | 24.6 | -16.4, 4.6 | mesas |
| mesas: running | 37.1 | 38.2 | +3 % | 3/3/3 | 29.9 | 28.6 | 25.5 | 24.9 | -16.3, 4.6 | mesas |
| canyon networks | 45.4 | 46.0 | +1 % | 3/3/3 | 24.3 | 24.0 | 20.8 | 20.5 | -13.0, -2.9 | canyon networks |
| canyon networks: running | skipped in both: not measured: she was moved 13323 m in a frame | | | | | | | | | |
| cold steppes | 37.0 | 37.3 | +1 % | 3/3/3 | 28.9 | 28.8 | 25.7 | 25.7 | 39.8, 34.8 | cold steppes |
| cold steppes: running | 36.5 | 36.9 | +1 % | 3/3/3 | 29.3 | 29.5 | 26.0 | 25.9 | 39.9, 34.7 | cold steppes |
| highland moorland | 37.7 | 38.2 | +1 % | 3/3/3 | 28.2 | 28.1 | 25.1 | 24.9 | 26.6, 19.2 | highland moorland |
| highland moorland: running | 37.4 | 37.5 | +0 % | 3/3/3 | 28.3 | 28.8 | 25.5 | 25.4 | 26.7, 19.3 | highland moorland |
| boreal pine forest | 34.4 | 34.5 | +0 % | 3/3/3 | 30.5 | 30.8 | 28.0 | 27.6 | 52.6, -23.5 | boreal pine forest |
| boreal pine forest: running | 33.7 | 34.3 | +2 % | 3/3/3 | 31.2 | 31.3 | 28.5 | 27.9 | 52.5, -23.5 | boreal pine forest |
| temperate aspen | 37.7 | 38.8 | +3 % | 3/3/3 | 29.4 | 28.2 | 25.3 | 24.5 | 31.2, -10.3 | temperate aspen |
| temperate aspen: running | 37.3 | 38.6 | +3 % | 3/3/3 | 29.6 | 28.4 | 25.5 | 24.7 | 31.3, -10.2 | temperate aspen |
| volcanic tundra | 35.5 | 37.5 | +6 % | 3/3/3 | 31.3 | 28.5 | 26.6 | 25.2 | 61.5, -0.8 | volcanic tundra |
| volcanic tundra: running | 36.3 | 38.1 | +5 % | 3/3/3 | 30.1 | 28.5 | 26.2 | 24.8 | 61.6, -0.8 | volcanic tundra |
| burned plain | 37.8 | 39.3 | +4 % | 3/3/3 | 28.9 | 27.6 | 25.2 | 24.2 | 37.5, 0.0 | burned plain |
| burned plain: running | 36.6 | 39.2 | +7 % | 3/3/3 | 29.8 | 27.9 | 26.1 | 24.3 | 37.5, 0.1 | burned plain |
| geothermal caldera | 33.9 | 36.0 | +6 % | 3/3/3 | 31.6 | 29.9 | 28.2 | 26.4 | 27.8, -43.8 | geothermal caldera |
| geothermal caldera: running | 33.0 | 35.0 | +6 % | 3/3/3 | 32.7 | 31.4 | 28.5 | 27.1 | 27.9, -43.8 | geothermal caldera |
| glacial | 24.1 | 28.3 | +17 % | 2/2/2 (lowered: city Kethrys Spire) | 52.7 | 40.3 | 38.7 | 32.0 | 76.3, -35.0 | glacial |
| glacial: running | 24.2 | 25.2 | +4 % | 2/2/2 (lowered: city Kethrys Spire) | 52.1 | 48.6 | 39.7 | 35.2 | 76.3, -35.0 | glacial |
| taigas | 35.5 | 36.2 | +2 % | 3/3/3 | 30.1 | 29.6 | 27.0 | 26.4 | 67.6, 20.8 | taigas |
| taigas: running | 34.5 | 35.0 | +1 % | 3/3/3 | 31.6 | 30.9 | 27.9 | 27.4 | 67.7, 20.9 | taigas |
| rocky coastal | 46.3 | 47.3 | +2 % | 3/3/3 | 23.6 | 23.0 | 20.4 | 20.0 | -22.9, -13.1 | rocky coastal |
| rocky coastal: running | 45.3 | 46.1 | +2 % | 3/3/3 | 24.2 | 23.8 | 20.9 | 20.4 | -22.8, -13.1 | rocky coastal |
| mistward_castle: first hall | 46.6 | 45.5 | -2 % | 3/3/3 | 22.7 | 23.2 | 20.4 | 20.9 | 0.0, 0.0 | - |
| heaven_fortress: first hall | 46.8 | 45.7 | -2 % | 3/3/3 | 22.7 | 23.2 | 20.5 | 20.9 | 0.0, 0.0 | - |

Over the 88 places measured in both: Epic everywhere (rd.Quality27 0) 34.0 FPS on average, High where it costs (rd.Quality27 1) 36.1 (+6 %). In the cities' squares and streets alone: 29.7 against 33.9 (+14 %). Inside a home in each city: 29.5 against 35.3 (+19 %).

### Lumen's and the shadows' passes, Epic against High

From the same Development runs' `gpu25|` lines (the engine's GPU passes, which a Shipping build compiles out), each place's standing measure. Read by kind of place, at 4K and at 1080p: in the cities at noon Lumen 9.1 / 9.6 ms at Epic against 4.4 at High, the shadows 6.3 / 6.5 against 3.9, the GPU's frame 31.7 / 34.5 against 28.2 / 28.0; at midnight Lumen 7.1 / 7.7 against 4.7 / 4.4 (no sun's shadows to lower); in the three lowered biomes Lumen 9.4 / 10.0 against 3.9 / 4.1, the shadows 6.3 / 6.1 against 3.4 / 3.7; in the 28 other biomes (at Epic in both runs) Lumen 7.6 / 7.5 against 6.8 / 7.3 and the shadows unchanged.

#### 3840x2160: Lumen's and the shadows' passes (Development, ms on the GPU)

| Place | Lumen Epic | Lumen High | Shadows Epic | Shadows High | Frame Epic | Frame High |
|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 9.7 | 5.3 | 8.5 | 4.1 | 34.1 | 31.3 |
| Brokenspire: square, midnight | 7.2 | 4.8 | 0.0 | 0.0 | 27.1 | 25.7 |
| Brokenspire: street, noon | 8.6 | 3.5 | 6.5 | 3.2 | 32.6 | 30.7 |
| Brokenspire: street, midnight | 5.5 | 3.5 | 0.0 | 0.0 | 27.7 | 26.0 |
| Brokenspire: inside a home, noon | 9.8 | 4.1 | 8.1 | 4.0 | 30.1 | 25.1 |
| Ashenreach: square, noon | 9.9 | 5.1 | 7.0 | 3.9 | 36.1 | 33.6 |
| Ashenreach: square, midnight | 9.3 | 5.7 | 0.0 | 0.0 | 28.2 | 27.3 |
| Ashenreach: street, noon | 8.6 | 4.8 | 5.0 | 3.7 | 29.2 | 25.9 |
| Ashenreach: street, midnight | 6.3 | 4.2 | 0.0 | 0.0 | 25.4 | 24.0 |
| Ashenreach: inside a home, noon | 8.4 | 3.6 | 6.6 | 4.0 | 27.6 | 24.4 |
| Graymourne: square, noon | 10.9 | 5.7 | 6.2 | 4.5 | 38.3 | 32.3 |
| Graymourne: square, midnight | 7.9 | 5.0 | 0.0 | 0.0 | 32.0 | 30.3 |
| Graymourne: street, noon | 7.8 | 3.7 | 6.4 | 3.5 | 29.1 | 26.3 |
| Graymourne: street, midnight | 6.0 | 3.5 | 0.0 | 0.0 | 24.7 | 23.2 |
| Graymourne: inside a home, noon | 9.2 | 4.3 | 7.5 | 4.9 | 30.7 | 26.8 |
| Vel Morrath: square, noon | 10.4 | 5.5 | 6.9 | 4.4 | 36.4 | 32.6 |
| Vel Morrath: square, midnight | 7.0 | 5.7 | 0.0 | 0.0 | 27.7 | 27.4 |
| Vel Morrath: street, noon | 8.6 | 3.6 | 6.2 | 3.7 | 31.2 | 28.8 |
| Vel Morrath: street, midnight | 6.0 | 3.7 | 0.0 | 0.0 | 26.2 | 24.8 |
| Vel Morrath: inside a home, noon | 8.7 | 4.2 | 6.7 | 4.4 | 31.1 | 25.4 |
| Kethrys Spire: square, noon | 10.7 | 5.8 | 6.9 | 4.7 | 40.9 | 35.5 |
| Kethrys Spire: square, midnight | 7.9 | 4.7 | 0.0 | 0.0 | 30.3 | 28.8 |
| Kethrys Spire: street, noon | 9.0 | 3.8 | 5.0 | 2.9 | 30.0 | 27.0 |
| Kethrys Spire: street, midnight | 7.3 | 5.0 | 0.0 | 0.0 | 26.3 | 24.4 |
| Kethrys Spire: inside a home, noon | 8.9 | 4.1 | 6.9 | 4.9 | 28.2 | 24.6 |
| Heaven: square, midnight | 7.6 | 4.7 | 0.0 | 0.0 | 25.7 | 23.0 |
| Heaven: street, noon | 8.6 | 4.1 | 3.5 | 2.5 | 27.1 | 26.4 |
| Heaven: street, midnight | 7.7 | 5.4 | 0.0 | 0.0 | 24.4 | 23.1 |
| Heaven: inside a home, noon | 7.7 | 4.2 | 3.3 | 2.4 | 25.5 | 22.6 |
| grasslands | 10.4 | 9.3 | 4.0 | 4.0 | 27.7 | 26.8 |
| meadows | 11.5 | 10.6 | 7.0 | 7.3 | 26.7 | 26.7 |
| farms | 10.3 | 7.2 | 4.4 | 4.4 | 26.6 | 26.4 |
| savannahs | 6.4 | 6.1 | 3.1 | 3.4 | 25.4 | 25.5 |
| hills | 10.4 | 8.8 | 4.7 | 4.6 | 26.4 | 26.5 |
| mountains | 4.6 | 5.4 | 2.4 | 2.8 | 22.2 | 22.1 |
| tundras | 8.9 | 6.2 | 3.4 | 3.5 | 26.8 | 27.9 |
| plains | 6.3 | 6.4 | 3.3 | 3.6 | 25.8 | 26.5 |
| pine forests | 8.3 | 8.0 | 5.4 | 5.9 | 26.6 | 26.6 |
| temperate autumn forests | 11.3 | 3.7 | 8.5 | 3.6 | 29.9 | 24.9 |
| marshes | 7.4 | 6.9 | 3.7 | 3.4 | 25.6 | 25.7 |
| wetlands | 7.6 | 7.1 | 7.2 | 6.6 | 28.4 | 29.4 |
| mountains and peaks | 7.6 | 7.0 | 3.2 | 3.1 | 22.5 | 22.5 |
| volcanoes | 6.1 | 3.6 | 2.9 | 1.8 | 20.5 | 19.2 |
| coastal regions | 6.3 | 5.8 | 3.7 | 3.9 | 26.3 | 27.0 |
| arctic regions | 5.2 | 4.9 | 2.4 | 2.6 | 23.4 | 24.0 |
| canyons | 6.1 | 5.7 | 2.9 | 3.1 | 23.7 | 24.0 |
| mesas | 8.0 | 6.7 | 3.3 | 3.1 | 24.3 | 24.2 |
| canyon networks | 5.9 | 5.3 | 2.4 | 2.3 | 20.4 | 20.2 |
| cold steppes | 7.0 | 5.7 | 4.0 | 3.9 | 26.5 | 25.0 |
| highland moorland | 8.5 | 6.1 | 3.3 | 3.1 | 26.3 | 24.3 |
| boreal pine forest | 8.1 | 8.1 | 6.1 | 6.0 | 28.1 | 27.4 |
| temperate aspen | 7.1 | 6.7 | 4.9 | 4.2 | 25.4 | 24.3 |
| volcanic tundra | 5.3 | 5.2 | 3.4 | 3.0 | 25.7 | 25.3 |
| burned plain | 5.7 | 5.2 | 3.0 | 2.8 | 24.8 | 24.5 |
| geothermal caldera | 5.8 | 5.8 | 2.6 | 2.6 | 26.7 | 26.7 |
| glacial | 10.8 | 4.5 | 7.6 | 4.8 | 43.6 | 35.4 |
| taigas | 8.1 | 8.0 | 5.8 | 5.8 | 26.6 | 26.5 |
| rocky coastal | 6.8 | 6.5 | 2.9 | 2.9 | 20.3 | 20.1 |
| hall mistward_castle (12) | 8.1 | 7.5 | 0.0 | 0.0 | 24.1 | 20.9 |
| hall heaven_fortress (12) | 9.9 | 8.6 | 0.0 | 0.0 | 21.2 | 21.0 |

Over the 60 places with passes in both runs: Lumen 8.0 ms at Epic against 5.6 at High, the shadows 3.8 against 3.0, the GPU's frame 27.7 against 26.1.

#### 1920x1080: Lumen's and the shadows' passes (Development, ms on the GPU)

| Place | Lumen Epic | Lumen High | Shadows Epic | Shadows High | Frame Epic | Frame High |
|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 13.0 | 4.8 | 6.6 | 4.1 | 39.3 | 32.0 |
| Brokenspire: square, midnight | 8.7 | 5.0 | 0.0 | 0.0 | 29.6 | 26.3 |
| Brokenspire: street, noon | 8.5 | 4.1 | 7.9 | 4.0 | 34.9 | 30.3 |
| Brokenspire: street, midnight | 5.6 | 3.4 | 0.0 | 0.0 | 28.3 | 26.6 |
| Brokenspire: inside a home, noon | 8.4 | 3.5 | 9.3 | 4.1 | 30.3 | 25.2 |
| Ashenreach: square, noon | 12.0 | 5.4 | 8.7 | 4.0 | 38.6 | 29.8 |
| Ashenreach: square, midnight | 9.4 | 5.1 | 0.0 | 0.0 | 31.3 | 28.1 |
| Ashenreach: street, noon | 9.7 | 4.0 | 5.3 | 2.8 | 29.9 | 26.1 |
| Ashenreach: street, midnight | 6.6 | 4.1 | 0.0 | 0.0 | 25.6 | 24.0 |
| Ashenreach: inside a home, noon | 7.6 | 3.9 | 8.1 | 4.4 | 29.1 | 25.0 |
| Graymourne: square, noon | 10.0 | 5.1 | 8.5 | 4.1 | 62.8 | 31.3 |
| Graymourne: square, midnight | 8.3 | 4.5 | 2.2 | 0.0 | 33.9 | 30.7 |
| Graymourne: street, noon | 9.5 | 3.9 | 4.8 | 3.5 | 31.0 | 26.0 |
| Graymourne: street, midnight | 6.3 | 3.5 | 0.0 | 0.0 | 27.4 | 24.0 |
| Graymourne: inside a home, noon | 10.1 | 4.6 | 7.9 | 5.1 | 31.4 | 26.6 |
| Vel Morrath: square, noon | 11.0 | 5.4 | 5.7 | 4.8 | 39.7 | 31.5 |
| Vel Morrath: square, midnight | 9.1 | 5.7 | 0.0 | 0.0 | 29.2 | 26.4 |
| Vel Morrath: street, noon | 6.7 | 4.2 | 5.1 | 3.5 | 29.7 | 25.4 |
| Vel Morrath: street, midnight | 5.9 | 3.9 | 0.0 | 0.2 | 26.7 | 24.5 |
| Vel Morrath: inside a home, noon | 9.2 | 4.7 | 6.8 | 4.1 | 31.5 | 26.7 |
| Kethrys Spire: square, noon | 11.6 | 5.8 | 7.3 | 5.2 | 42.4 | 35.3 |
| Kethrys Spire: square, midnight | 9.3 | 4.6 | 0.0 | 0.0 | 31.4 | 28.0 |
| Kethrys Spire: street, noon | 9.8 | 3.5 | 4.9 | 3.7 | 30.1 | 26.4 |
| Kethrys Spire: street, midnight | 7.7 | 4.3 | 0.0 | 0.0 | 25.6 | 24.2 |
| Kethrys Spire: inside a home, noon | 10.2 | 3.8 | 7.0 | 4.3 | 28.8 | 24.4 |
| Heaven: square, noon | 8.1 | 3.5 | 6.7 | 3.2 | 35.8 | 30.7 |
| Heaven: square, midnight | 7.7 | 4.3 | 0.0 | 0.0 | 29.7 | 24.7 |
| Heaven: street, noon | 9.0 | 4.6 | 4.3 | 3.8 | 28.3 | 29.7 |
| Heaven: street, midnight | 7.7 | 4.8 | 0.0 | 0.0 | 26.4 | 24.1 |
| Heaven: inside a home, noon | 9.0 | 4.2 | 2.4 | 2.4 | 27.2 | 22.5 |
| grasslands | 10.0 | 9.3 | 3.9 | 4.1 | 27.5 | 26.9 |
| meadows | 11.4 | 11.2 | 6.7 | 7.0 | 27.2 | 26.8 |
| farms | 8.5 | 10.6 | 3.8 | 3.7 | 27.9 | 26.5 |
| savannahs | 5.7 | 6.0 | 2.9 | 3.0 | 25.1 | 25.5 |
| hills | 11.3 | 10.8 | 4.5 | 4.7 | 27.1 | 27.6 |
| mountains | 5.5 | 4.8 | 2.6 | 2.6 | 21.8 | 22.1 |
| tundras | 9.5 | 6.9 | 3.5 | 3.1 | 27.6 | 26.7 |
| plains | 7.3 | 6.5 | 3.6 | 3.2 | 27.0 | 27.9 |
| pine forests | 8.0 | 7.7 | 5.7 | 5.6 | 28.0 | 26.6 |
| temperate autumn forests | 12.0 | 4.3 | 9.4 | 4.3 | 30.8 | 24.8 |
| marshes | 9.3 | 8.2 | 3.7 | 3.4 | 26.2 | 25.7 |
| wetlands | 8.2 | 7.7 | 6.5 | 6.7 | 28.9 | 28.5 |
| mountains and peaks | 7.2 | 6.8 | 3.2 | 2.9 | 22.8 | 22.5 |
| volcanoes | 5.3 | 3.6 | 3.0 | 2.1 | 20.8 | 19.2 |
| coastal regions | 6.2 | 6.1 | 3.9 | 3.8 | 26.8 | 27.0 |
| arctic regions | 5.0 | 6.0 | 3.1 | 2.5 | 24.7 | 24.0 |
| canyons | 5.8 | 6.2 | 3.2 | 3.8 | 24.1 | 24.1 |
| mesas | 6.7 | 7.8 | 3.3 | 3.1 | 25.5 | 24.6 |
| canyon networks | 5.2 | 5.0 | 2.5 | 2.3 | 20.8 | 20.5 |
| cold steppes | 8.4 | 8.7 | 4.0 | 3.9 | 25.7 | 25.7 |
| highland moorland | 8.5 | 7.5 | 3.5 | 3.5 | 25.2 | 24.9 |
| boreal pine forest | 8.1 | 7.9 | 6.3 | 6.3 | 28.0 | 27.6 |
| temperate aspen | 6.8 | 6.1 | 4.3 | 4.5 | 25.3 | 24.5 |
| volcanic tundra | 5.3 | 5.0 | 3.0 | 2.8 | 26.6 | 25.2 |
| burned plain | 5.9 | 5.8 | 2.8 | 3.1 | 25.2 | 24.2 |
| geothermal caldera | 5.9 | 5.7 | 2.7 | 2.7 | 28.2 | 26.4 |
| glacial | 12.7 | 4.5 | 6.0 | 4.6 | 38.7 | 32.0 |
| taigas | 8.0 | 8.2 | 5.8 | 5.8 | 27.0 | 26.4 |
| rocky coastal | 7.0 | 5.7 | 2.9 | 2.6 | 20.4 | 20.0 |
| hall mistward_castle (12) | 7.6 | 7.8 | 0.0 | 0.0 | 20.4 | 20.9 |
| hall heaven_fortress (12) | 8.5 | 8.7 | 0.0 | 0.0 | 20.5 | 20.9 |

Over the 61 places with passes in both runs: Lumen 8.3 ms at Epic against 5.7 at High, the shadows 3.9 against 3.0, the GPU's frame 29.0 against 26.1.

## After list 27

Written 2026-12-12 16:57 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1`, `RD/RDList16.cpp`), the editor closed, full screen: each city's square and a street about 100 m off it at noon and at midnight; each biome at its nearest site to Brokenspire at noon, standing, then running 30 s from there; the castle's and Heaven's fortress's first hall. Each standing place settled 20 s after the world round her was built, then measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden, facing the longest clear line from her eyes. FPS is the mean over the frames; p95 and p99 are the 95th and 99th percentile frame times in ms; the thread times are the engine's own (stat unit's game, draw, RHI and GPU) averaged over the frames (0 where the build does not keep them). A biome whose name differs from the one under her feet was measured where the put-down found ground.

The list of 2026-12-07's profile (`RD/RDList25a.cpp`): each run's heading names its build (a Development package for the GPU's passes, which a Shipping build compiles out), its crowd setting and who was hidden (`perf_mistward.ps1 -Hide`). Under each run's table: its threads and cores, the game thread by system and the GPU by pass, from the same places' `cpu25|` and `gpu25|` lines.

### 3840x2160 (Shipping, crowd Medium)

Measured 2026-12-12 10:36 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST27_after_shipping_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 32.6 | 33.6 | 67.7 | 15.2 | 7.7 | 10.8 | 28.6 | 489 | 0.0, -0.1 | farms | +15 % |
| Brokenspire: square, midnight | 36.5 | 29.3 | 35.8 | 11.6 | 5.9 | 8.8 | 25.8 | 548 | 0.0, -0.1 | farms | +1 % |
| Brokenspire: street, noon | 33.7 | 32.1 | 32.9 | 14.8 | 6.1 | 8.5 | 28.4 | 505 | 0.0, -0.2 | farms | +9 % |
| Brokenspire: street, midnight | 37.5 | 28.2 | 29.0 | 12.0 | 5.4 | 7.3 | 25.3 | 563 | 0.0, -0.2 | farms | -1 % |
| Brokenspire: inside a home, noon | 40.2 | 27.9 | 28.8 | 10.8 | 6.0 | 8.8 | 23.7 | 604 | 0.0, -0.0 | farms | +18 % |
| Ashenreach: square, noon | 31.5 | 34.7 | 36.1 | 14.3 | 7.5 | 13.1 | 30.2 | 473 | 35.0, -0.1 | burned plain | +14 % |
| Ashenreach: square, midnight | 37.8 | 28.2 | 29.2 | 9.6 | 6.0 | 9.3 | 25.0 | 568 | 35.0, -0.1 | burned plain | +6 % |
| Ashenreach: street, noon | 38.8 | 28.1 | 29.0 | 10.3 | 5.6 | 7.8 | 24.6 | 582 | 35.0, -0.2 | burned plain | +14 % |
| Ashenreach: street, midnight | 40.2 | 26.1 | 26.9 | 9.0 | 5.2 | 7.2 | 23.6 | 604 | 35.0, -0.2 | burned plain | +0 % |
| Ashenreach: inside a home, noon | 40.6 | 27.7 | 28.5 | 12.1 | 6.4 | 9.0 | 23.4 | 610 | 35.0, -0.1 | burned plain | +15 % |
| Graymourne: square, noon | 33.0 | 33.3 | 35.0 | 10.5 | 6.4 | 10.4 | 29.1 | 496 | 99.0, -0.0 | coastal regions | +23 % |
| Graymourne: square, midnight | 31.2 | 33.5 | 34.3 | 11.5 | 5.9 | 10.5 | 30.8 | 469 | 99.0, -0.0 | coastal regions | +11 % |
| Graymourne: street, noon | 38.1 | 28.3 | 29.4 | 9.5 | 5.3 | 7.1 | 25.1 | 573 | 98.9, -0.0 | coastal regions | +12 % |
| Graymourne: street, midnight | 40.7 | 25.8 | 26.4 | 8.1 | 4.8 | 6.6 | 23.5 | 610 | 98.9, -0.0 | coastal regions | +7 % |
| Graymourne: inside a home, noon | 39.1 | 28.8 | 30.5 | 11.2 | 6.2 | 8.7 | 24.4 | 587 | 99.0, -0.0 | coastal regions | +21 % |
| Vel Morrath: square, noon | 32.4 | 33.9 | 35.2 | 11.6 | 6.7 | 11.5 | 29.6 | 487 | 27.5, 37.6 | mountains | +16 % |
| Vel Morrath: square, midnight | 34.5 | 30.8 | 34.0 | 9.2 | 5.7 | 9.4 | 27.6 | 518 | 27.5, 37.6 | mountains | +7 % |
| Vel Morrath: street, noon | 36.7 | 29.9 | 33.2 | 11.1 | 5.9 | 8.9 | 26.0 | 551 | 27.5, 37.7 | mountains | +18 % |
| Vel Morrath: street, midnight | 41.1 | 25.6 | 26.6 | 9.4 | 5.3 | 7.2 | 23.2 | 616 | 27.5, 37.7 | mountains | +8 % |
| Vel Morrath: inside a home, noon | 41.1 | 27.5 | 29.9 | 9.6 | 5.7 | 8.6 | 23.2 | 617 | 27.5, 37.6 | mountains | +25 % |
| Kethrys Spire: square, noon | 29.9 | 37.2 | 44.4 | 15.7 | 8.4 | 13.8 | 31.8 | 449 | 76.3, -35.0 | glacial | +22 % |
| Kethrys Spire: square, midnight | 35.8 | 29.7 | 34.4 | 11.9 | 7.2 | 10.9 | 26.5 | 538 | 76.3, -35.0 | glacial | +15 % |
| Kethrys Spire: street, noon | 37.8 | 28.9 | 31.3 | 12.1 | 6.5 | 9.0 | 25.2 | 567 | 76.3, -35.1 | glacial | +22 % |
| Kethrys Spire: street, midnight | 40.6 | 26.0 | 26.7 | 9.2 | 5.4 | 7.8 | 23.4 | 609 | 76.3, -35.1 | glacial | +2 % |
| Kethrys Spire: inside a home, noon | 40.1 | 27.6 | 28.2 | 11.5 | 6.3 | 9.2 | 23.9 | 602 | 76.3, -35.0 | glacial | +10 % |
| Heaven: square, noon | 33.9 | 32.8 | 34.0 | 9.0 | 6.2 | 9.7 | 28.0 | 509 | 57.1, -55.5 | volcanoes | +85 % |
| Heaven: square, midnight | 39.1 | 27.7 | 30.4 | 7.0 | 5.4 | 7.7 | 24.2 | 587 | 57.1, -55.5 | volcanoes | +4 % |
| Heaven: street, noon | 40.1 | 26.8 | 27.8 | 9.1 | 5.4 | 7.4 | 23.5 | 603 | 57.1, -55.6 | volcanoes | +10 % |
| Heaven: street, midnight | 41.5 | 25.4 | 26.0 | 8.5 | 5.0 | 7.3 | 22.8 | 623 | 57.1, -55.6 | volcanoes | +3 % |
| Heaven: inside a home, noon | 43.9 | 25.0 | 25.8 | 8.5 | 5.5 | 7.6 | 21.4 | 659 | 57.1, -55.5 | volcanoes | +13 % |
| grasslands | 37.4 | 27.9 | 28.6 | 4.4 | 4.0 | 6.0 | 25.7 | 561 | 4.5, -0.4 | grasslands | +0 % |
| grasslands: running | 37.5 | 28.0 | 28.7 | 4.8 | 4.2 | 5.8 | 25.6 | 1126 | 4.4, -0.3 (105 m run) | grasslands | -1 % |
| meadows | 37.1 | 28.2 | 28.9 | 4.3 | 4.0 | 5.3 | 25.9 | 557 | 6.4, 5.9 | meadows | +0 % |
| meadows: running | 40.7 | 26.9 | 28.0 | 4.1 | 3.9 | 5.1 | 23.6 | 1223 | 6.4, 6.0 (104 m run) | meadows | -0 % |
| farms | 38.1 | 27.7 | 28.2 | 5.4 | 4.0 | 6.0 | 25.2 | 572 | 1.5, -1.2 | farms | +0 % |
| farms: running | 37.4 | 28.0 | 28.9 | 5.4 | 4.0 | 5.8 | 25.7 | 1124 | 1.6, -1.1 (104 m run) | farms | -1 % |
| savannahs | 39.7 | 26.4 | 27.0 | 4.5 | 3.9 | 5.5 | 24.2 | 597 | -6.8, -17.3 | savannahs | -1 % |
| savannahs: running | 38.2 | 27.8 | 28.6 | 4.3 | 3.9 | 5.4 | 25.2 | 1145 | -6.6, -17.3 (105 m run) | savannahs | -0 % |
| hills | 37.9 | 27.9 | 28.7 | 4.2 | 3.9 | 5.4 | 25.5 | 569 | -9.7, 5.3 | hills | +0 % |
| hills: running | 40.8 | 26.9 | 27.8 | 4.0 | 3.8 | 5.2 | 23.6 | 1225 | -9.7, 5.3 (21 m run) | hills | +5 % |
| mountains | 46.2 | 22.7 | 23.3 | 2.2 | 3.7 | 4.8 | 20.6 | 693 | 10.5, 0.4 | mountains | +2 % |
| mountains: running | 45.0 | 23.7 | 24.5 | 2.1 | 3.8 | 4.7 | 21.3 | 1349 | 10.5, 0.5 (104 m run) | mountains | +2 % |
| tundras | 38.4 | 27.5 | 28.4 | 6.8 | 4.0 | 6.4 | 24.8 | 577 | 59.3, -10.2 | tundras | -1 % |
| tundras: running | 38.0 | 27.8 | 28.7 | 7.4 | 4.3 | 6.7 | 25.0 | 1141 | 59.4, -10.2 (106 m run) | tundras | +0 % |
| plains | 38.9 | 27.0 | 27.6 | 7.5 | 4.6 | 7.3 | 24.7 | 584 | 0.7, -8.0 | plains | +5 % |
| plains: running | 42.2 | 26.5 | 27.2 | 6.8 | 4.5 | 6.7 | 22.7 | 1266 | 0.7, -7.9 (74 m run) | plains | +1 % |
| pine forests | 37.9 | 27.6 | 28.0 | 4.6 | 4.1 | 5.8 | 25.4 | 570 | 31.2, -16.9 | pine forests | +0 % |
| pine forests: running | 36.8 | 29.0 | 29.7 | 4.5 | 4.3 | 5.7 | 26.2 | 1104 | 31.3, -17.0 (105 m run) | pine forests | +1 % |
| temperate autumn forests | 40.8 | 26.8 | 27.7 | 4.2 | 4.3 | 5.6 | 23.3 | 613 | 13.3, -38.6 | temperate autumn forests | +21 % |
| temperate autumn forests: running | 41.3 | 27.0 | 28.1 | 5.1 | 4.3 | 5.9 | 23.1 | 1240 | 13.3, -38.6 (105 m run) | temperate autumn forests | +21 % |
| marshes | 39.9 | 26.6 | 28.7 | 3.6 | 4.2 | 5.6 | 23.9 | 599 | 24.6, 13.0 | marshes | +0 % |
| marshes: running | 39.9 | 26.6 | 27.3 | 3.9 | 4.1 | 5.5 | 23.9 | 1198 | 24.7, 13.0 (90 m run) | marshes | +1 % |
| wetlands | 36.2 | 29.9 | 30.9 | 4.5 | 4.1 | 5.5 | 26.6 | 543 | 20.7, 18.4 | wetlands | +3 % |
| wetlands: running | 38.3 | 29.2 | 30.6 | 4.3 | 4.2 | 5.4 | 25.1 | 1150 | 20.7, 18.5 (90 m run) | wetlands | +1 % |
| mountains and peaks | 44.9 | 23.2 | 23.7 | 1.8 | 3.7 | 4.8 | 21.3 | 674 | -15.1, -17.9 | mountains and peaks | +0 % |
| mountains and peaks: running | 45.6 | 23.1 | 23.7 | 2.0 | 3.9 | 4.8 | 20.9 | 1367 | -15.1, -17.8 (71 m run) | mountains and peaks | +1 % |
| volcanoes | 21.5 | 49.7 | 52.4 | 14.9 | 36.1 | 8.5 | 18.1 | 323 | 61.6, -55.5 | volcanoes | -4 % |
| volcanoes: running | 20.9 | 51.9 | 59.6 | 15.8 | 36.5 | 9.3 | 18.7 | 627 | 61.5, -55.4 (106 m run) | volcanoes | -4 % |
| coastal regions | 39.8 | 26.5 | 27.0 | 3.8 | 3.9 | 5.3 | 24.0 | 598 | -30.8, -1.3 | coastal regions | +2 % |
| coastal regions: running | 39.7 | 26.7 | 27.6 | 3.5 | 4.0 | 5.2 | 24.2 | 1190 | -30.7, -1.2 (105 m run) | coastal regions | +3 % |
| arctic regions | 41.2 | 25.4 | 26.0 | 3.4 | 3.5 | 5.4 | 23.3 | 619 | 84.0, 19.0 | arctic regions | +3 % |
| arctic regions: running | 41.0 | 25.5 | 26.2 | 3.2 | 3.5 | 5.4 | 23.4 | 1231 | 83.9, 19.1 (106 m run) | arctic regions | +3 % |
| canyons | 41.5 | 25.4 | 26.0 | 5.3 | 4.1 | 6.2 | 23.2 | 623 | -8.0, -8.7 | canyons | +2 % |
| canyons: running | 42.1 | 25.1 | 25.7 | 5.2 | 4.2 | 6.0 | 22.8 | 1263 | -8.1, -8.8 (105 m run) | canyons | +1 % |
| mesas | 41.8 | 25.1 | 25.8 | 5.0 | 4.1 | 5.7 | 22.9 | 627 | -16.4, 4.6 | mesas | +0 % |
| mesas: running | 42.1 | 25.3 | 26.1 | 5.8 | 4.2 | 6.3 | 22.7 | 1263 | -16.3, 4.6 (104 m run) | mesas | +0 % |
| canyon networks | 50.7 | 20.8 | 21.3 | 4.0 | 4.0 | 5.3 | 18.7 | 760 | -13.0, -2.9 | canyon networks | +1 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 40.1 | 26.0 | 26.6 | 3.6 | 3.8 | 5.8 | 23.9 | 602 | 39.8, 34.8 | cold steppes | +2 % |
| cold steppes: running | 38.5 | 27.3 | 28.0 | 3.7 | 3.9 | 5.4 | 24.9 | 1156 | 39.9, 34.7 (106 m run) | cold steppes | +1 % |
| highland moorland | 41.5 | 25.2 | 25.9 | 4.8 | 4.0 | 5.8 | 22.9 | 623 | 26.6, 19.2 | highland moorland | +1 % |
| highland moorland: running | 40.6 | 26.0 | 26.7 | 5.1 | 4.2 | 5.9 | 23.5 | 1218 | 26.7, 19.3 (105 m run) | highland moorland | +1 % |
| boreal pine forest | 36.5 | 28.9 | 29.6 | 6.6 | 4.4 | 6.0 | 26.4 | 547 | 52.6, -23.5 | boreal pine forest | -0 % |
| boreal pine forest: running | 36.2 | 29.3 | 30.0 | 6.3 | 4.5 | 6.1 | 26.6 | 1085 | 52.5, -23.5 (105 m run) | boreal pine forest | +1 % |
| temperate aspen | 40.6 | 26.5 | 27.2 | 4.9 | 4.5 | 5.9 | 23.6 | 610 | 31.2, -10.3 | temperate aspen | +0 % |
| temperate aspen: running | 40.8 | 26.6 | 27.4 | 4.7 | 4.5 | 5.7 | 23.6 | 1226 | 31.3, -10.2 (106 m run) | temperate aspen | +0 % |
| volcanic tundra | 39.9 | 26.6 | 27.5 | 7.6 | 4.6 | 7.0 | 23.9 | 599 | 61.5, -0.8 | volcanic tundra | +1 % |
| volcanic tundra: running | 40.7 | 26.2 | 27.0 | 7.4 | 4.8 | 7.0 | 23.4 | 1222 | 61.6, -0.8 (105 m run) | volcanic tundra | +0 % |
| burned plain | 43.1 | 24.8 | 25.9 | 4.1 | 4.3 | 5.4 | 22.1 | 647 | 37.5, 0.0 | burned plain | +1 % |
| burned plain: running | 42.7 | 25.2 | 26.0 | 4.0 | 4.4 | 5.4 | 22.4 | 1281 | 37.5, 0.1 (106 m run) | burned plain | +1 % |
| geothermal caldera | 38.1 | 27.5 | 28.4 | 4.9 | 4.3 | 6.5 | 25.3 | 572 | 27.8, -43.8 | geothermal caldera | +1 % |
| geothermal caldera: running | 36.5 | 29.8 | 30.9 | 5.3 | 4.5 | 6.6 | 26.2 | 1097 | 27.9, -43.8 (105 m run) | geothermal caldera | - |
| glacial | 31.2 | 34.5 | 39.8 | 14.8 | 7.6 | 13.0 | 30.5 | 469 | 76.3, -35.0 | glacial | +25 % |
| glacial: running | 31.6 | 38.3 | 43.5 | 16.0 | 8.6 | 13.6 | 30.0 | 947 | 76.3, -35.1 (6 m run) | glacial | +9 % |
| taigas | 37.6 | 28.1 | 29.0 | 4.0 | 4.1 | 5.7 | 25.6 | 565 | 67.6, 20.8 | taigas | +1 % |
| taigas: running | 36.4 | 29.7 | 31.8 | 4.5 | 4.2 | 5.8 | 26.4 | 1093 | 67.7, 20.9 (105 m run) | taigas | +1 % |
| rocky coastal | 49.6 | 21.3 | 22.1 | 2.5 | 3.7 | 4.9 | 19.0 | 745 | -22.9, -13.1 | rocky coastal | +0 % |
| rocky coastal: running | 48.4 | 22.0 | 23.2 | 2.4 | 3.8 | 4.9 | 19.4 | 1453 | -22.8, -13.1 (105 m run) | rocky coastal | -0 % |
| mistward_castle: first hall | 47.9 | 21.8 | 22.3 | 3.5 | 3.9 | 5.5 | 19.7 | 718 | 0.0, 0.0 | - | +1 % |
| heaven_fortress: first hall | 47.8 | 21.8 | 22.2 | 2.4 | 3.0 | 4.6 | 20.0 | 717 | 0.0, 0.0 | - | +1 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 15.2 | 7.7 | 10.8 | 28.6 | 37 | 23 | 71 | 17 | 29 | 56 | 8.00 | 5 | 79 | 69-93 | 8 |
| Brokenspire: square, midnight | 11.6 | 5.9 | 8.8 | 25.8 | 35 | 18 | 64 | 17 | 27 | 51 | 5.88 | 6 | 63 | 51-83 | 10 |
| Brokenspire: street, noon | 14.8 | 6.1 | 8.5 | 28.4 | 40 | 18 | 61 | 17 | 34 | 61 | 7.10 | 6 | 75 | 64-88 | 8 |
| Brokenspire: street, midnight | 12.0 | 5.4 | 7.3 | 25.3 | 35 | 17 | 64 | 17 | 28 | 53 | 6.07 | 6 | 65 | 53-83 | 9 |
| Brokenspire: inside a home, noon | 10.8 | 6.0 | 8.8 | 23.7 | 42 | 23 | 75 | 17 | 31 | 61 | 6.67 | 6 | 70 | 59-82 | 8 |
| Ashenreach: square, noon | 14.3 | 7.5 | 13.1 | 30.2 | 43 | 20 | 83 | 17 | 30 | 55 | 6.68 | 6 | 70 | 55-83 | 8 |
| Ashenreach: square, midnight | 9.6 | 6.0 | 9.3 | 25.0 | 35 | 20 | 73 | 17 | 27 | 51 | 6.05 | 6 | 63 | 49-76 | 8 |
| Ashenreach: street, noon | 10.3 | 5.6 | 7.8 | 24.6 | 39 | 20 | 76 | 17 | 27 | 52 | 6.04 | 7 | 62 | 49-75 | 8 |
| Ashenreach: street, midnight | 9.0 | 5.2 | 7.2 | 23.6 | 35 | 18 | 64 | 17 | 22 | 44 | 4.93 | 7 | 56 | 45-69 | 7 |
| Ashenreach: inside a home, noon | 12.1 | 6.4 | 9.0 | 23.4 | 46 | 23 | 75 | 17 | 32 | 60 | 6.87 | 7 | 71 | 58-82 | 7 |
| Graymourne: square, noon | 10.5 | 6.4 | 10.4 | 29.1 | 34 | 22 | 66 | 17 | 30 | 57 | 6.48 | 5 | 67 | 55-79 | 8 |
| Graymourne: square, midnight | 11.5 | 5.9 | 10.5 | 30.8 | 34 | 16 | 59 | 17 | 29 | 52 | 6.12 | 6 | 67 | 56-77 | 6 |
| Graymourne: street, noon | 9.5 | 5.3 | 7.1 | 25.1 | 35 | 16 | 62 | 17 | 30 | 54 | 6.23 | 6 | 65 | 53-77 | 7 |
| Graymourne: street, midnight | 8.1 | 4.8 | 6.6 | 23.5 | 32 | 16 | 60 | 17 | 23 | 44 | 5.02 | 6 | 58 | 46-68 | 7 |
| Graymourne: inside a home, noon | 11.2 | 6.2 | 8.7 | 24.4 | 41 | 22 | 71 | 17 | 35 | 65 | 7.35 | 6 | 76 | 64-87 | 8 |
| Vel Morrath: square, noon | 11.6 | 6.7 | 11.5 | 29.6 | 40 | 16 | 77 | 17 | 24 | 47 | 5.50 | 7 | 59 | 45-72 | 8 |
| Vel Morrath: square, midnight | 9.2 | 5.7 | 9.4 | 27.6 | 31 | 17 | 64 | 17 | 22 | 44 | 4.96 | 6 | 56 | 43-67 | 8 |
| Vel Morrath: street, noon | 11.1 | 5.9 | 8.9 | 26.0 | 41 | 19 | 71 | 17 | 34 | 60 | 7.13 | 6 | 75 | 64-85 | 7 |
| Vel Morrath: street, midnight | 9.4 | 5.3 | 7.3 | 23.2 | 39 | 19 | 63 | 17 | 28 | 54 | 6.12 | 6 | 63 | 51-76 | 8 |
| Vel Morrath: inside a home, noon | 9.6 | 5.7 | 8.6 | 23.2 | 40 | 21 | 75 | 17 | 25 | 49 | 5.61 | 7 | 60 | 47-72 | 8 |
| Kethrys Spire: square, noon | 15.7 | 8.4 | 13.8 | 31.8 | 44 | 22 | 78 | 17 | 35 | 63 | 7.43 | 6 | 80 | 71-91 | 6 |
| Kethrys Spire: square, midnight | 11.9 | 7.2 | 10.9 | 26.5 | 43 | 21 | 72 | 17 | 34 | 63 | 7.33 | 6 | 80 | 70-89 | 6 |
| Kethrys Spire: street, noon | 12.1 | 6.5 | 9.0 | 25.2 | 43 | 23 | 71 | 17 | 32 | 62 | 6.87 | 6 | 78 | 70-86 | 5 |
| Kethrys Spire: street, midnight | 9.2 | 5.4 | 7.8 | 23.4 | 36 | 17 | 68 | 17 | 25 | 51 | 5.61 | 6 | 63 | 52-75 | 7 |
| Kethrys Spire: inside a home, noon | 11.5 | 6.3 | 9.2 | 23.9 | 44 | 25 | 74 | 17 | 31 | 58 | 6.72 | 6 | 72 | 62-82 | 6 |
| Heaven: square, noon | 9.0 | 6.2 | 9.7 | 28.0 | 30 | 18 | 67 | 20 | 18 | 40 | 5.00 | 6 | 55 | 43-69 | 8 |
| Heaven: square, midnight | 7.0 | 5.4 | 7.7 | 24.2 | 26 | 17 | 58 | 20 | 15 | 36 | 4.18 | 6 | 47 | 33-59 | 8 |
| Heaven: street, noon | 9.1 | 5.4 | 7.4 | 23.5 | 35 | 20 | 65 | 20 | 22 | 50 | 5.62 | 6 | 60 | 46-74 | 8 |
| Heaven: street, midnight | 8.5 | 5.0 | 7.4 | 22.8 | 36 | 17 | 67 | 20 | 20 | 45 | 5.25 | 7 | 55 | 42-70 | 9 |
| Heaven: inside a home, noon | 8.5 | 5.5 | 7.6 | 21.4 | 36 | 23 | 73 | 20 | 20 | 47 | 5.42 | 7 | 58 | 46-69 | 8 |
| grasslands | 4.4 | 4.0 | 6.0 | 25.7 | 16 | 14 | 50 | 20 | 8 | 24 | 2.46 | 6 | 33 | 21-47 | 8 |
| grasslands: running | 4.8 | 4.2 | 5.8 | 25.6 | 18 | 14 | 51 | 20 | 8 | 25 | 2.69 | 7 | 36 | 23-47 | 7 |
| meadows | 4.3 | 4.0 | 5.3 | 25.9 | 16 | 13 | 46 | 20 | 8 | 22 | 2.38 | 7 | 32 | 20-45 | 7 |
| meadows: running | 4.1 | 3.9 | 5.1 | 23.6 | 15 | 15 | 49 | 20 | 8 | 23 | 2.58 | 6 | 33 | 22-50 | 8 |
| farms | 5.4 | 4.0 | 6.0 | 25.2 | 22 | 14 | 51 | 20 | 8 | 23 | 2.58 | 9 | 32 | 21-45 | 8 |
| farms: running | 5.4 | 4.0 | 5.8 | 25.7 | 20 | 14 | 49 | 20 | 8 | 24 | 2.58 | 8 | 32 | 20-46 | 8 |
| savannahs | 4.5 | 3.9 | 5.5 | 24.2 | 17 | 15 | 49 | 20 | 7 | 21 | 2.22 | 8 | 30 | 19-44 | 7 |
| savannahs: running | 4.3 | 3.9 | 5.4 | 25.2 | 16 | 14 | 45 | 20 | 7 | 21 | 2.21 | 7 | 30 | 17-42 | 7 |
| hills | 4.2 | 3.9 | 5.4 | 25.5 | 17 | 14 | 47 | 20 | 7 | 21 | 2.27 | 7 | 27 | 16-44 | 8 |
| hills: running | 4.0 | 3.8 | 5.2 | 23.6 | 17 | 15 | 50 | 20 | 7 | 23 | 2.35 | 7 | 29 | 17-44 | 8 |
| mountains | 2.2 | 3.7 | 4.8 | 20.6 | 10 | 16 | 53 | 20 | 7 | 23 | 2.26 | 4 | 30 | 18-45 | 8 |
| mountains: running | 2.1 | 3.8 | 4.7 | 21.3 | 10 | 16 | 50 | 20 | 8 | 23 | 2.41 | 4 | 31 | 20-48 | 8 |
| tundras | 6.8 | 4.0 | 6.4 | 24.8 | 26 | 13 | 55 | 20 | 17 | 41 | 4.34 | 6 | 47 | 34-60 | 8 |
| tundras: running | 7.4 | 4.3 | 6.7 | 25.0 | 27 | 16 | 56 | 20 | 17 | 42 | 4.57 | 6 | 51 | 39-63 | 8 |
| plains | 7.5 | 4.6 | 7.3 | 24.7 | 29 | 15 | 62 | 20 | 9 | 29 | 2.87 | 10 | 37 | 24-50 | 8 |
| plains: running | 6.8 | 4.4 | 6.7 | 22.7 | 30 | 18 | 64 | 20 | 11 | 32 | 3.49 | 8 | 40 | 27-55 | 9 |
| pine forests | 4.6 | 4.1 | 5.8 | 25.4 | 18 | 16 | 50 | 20 | 8 | 23 | 2.40 | 7 | 32 | 19-46 | 8 |
| pine forests: running | 4.5 | 4.3 | 5.7 | 26.2 | 17 | 15 | 48 | 20 | 7 | 22 | 2.32 | 7 | 29 | 16-46 | 8 |
| temperate autumn forests | 4.2 | 4.3 | 5.6 | 23.3 | 18 | 14 | 51 | 20 | 8 | 24 | 2.53 | 7 | 32 | 19-48 | 8 |
| temperate autumn forests: running | 5.1 | 4.3 | 5.9 | 23.1 | 21 | 16 | 55 | 20 | 9 | 26 | 2.80 | 8 | 34 | 23-49 | 8 |
| marshes | 3.6 | 4.2 | 5.6 | 23.9 | 14 | 15 | 51 | 20 | 9 | 25 | 2.59 | 5 | 39 | 32-50 | 7 |
| marshes: running | 3.9 | 4.1 | 5.5 | 23.9 | 14 | 15 | 51 | 20 | 9 | 26 | 2.68 | 5 | 36 | 24-52 | 10 |
| wetlands | 4.5 | 4.1 | 5.5 | 26.6 | 15 | 13 | 46 | 20 | 8 | 23 | 2.45 | 6 | 32 | 20-55 | 11 |
| wetlands: running | 4.3 | 4.2 | 5.4 | 25.1 | 15 | 15 | 48 | 20 | 8 | 24 | 2.56 | 6 | 31 | 20-51 | 11 |
| mountains and peaks | 1.8 | 3.7 | 4.8 | 21.3 | 7 | 14 | 51 | 20 | 7 | 22 | 2.23 | 3 | 29 | 19-43 | 7 |
| mountains and peaks: running | 2.0 | 3.9 | 4.8 | 20.8 | 10 | 16 | 50 | 20 | 7 | 23 | 2.25 | 4 | 28 | 16-42 | 8 |
| volcanoes | 14.9 | 36.1 | 8.5 | 18.1 | 31 | 15 | 32 | 20 | 41 | 87 | 9.07 | 3 | 87 | 73-95 | 8 |
| volcanoes: running | 15.8 | 36.5 | 9.3 | 18.7 | 33 | 14 | 35 | 20 | 41 | 87 | 9.05 | 4 | 88 | 77-96 | 7 |
| coastal regions | 3.8 | 3.9 | 5.3 | 24.0 | 15 | 14 | 48 | 20 | 7 | 21 | 2.17 | 7 | 29 | 16-42 | 7 |
| coastal regions: running | 3.5 | 4.0 | 5.1 | 24.2 | 13 | 15 | 47 | 20 | 7 | 22 | 2.31 | 6 | 30 | 19-45 | 8 |
| arctic regions | 3.4 | 3.5 | 5.4 | 23.3 | 13 | 13 | 49 | 20 | 6 | 19 | 1.96 | 6 | 29 | 19-39 | 7 |
| arctic regions: running | 3.2 | 3.5 | 5.4 | 23.4 | 12 | 13 | 47 | 20 | 6 | 20 | 2.02 | 6 | 26 | 16-42 | 7 |
| canyons | 5.3 | 4.1 | 6.2 | 23.2 | 21 | 15 | 55 | 20 | 8 | 24 | 2.51 | 8 | 32 | 21-44 | 8 |
| canyons: running | 5.2 | 4.2 | 6.0 | 22.8 | 22 | 17 | 58 | 20 | 8 | 24 | 2.68 | 8 | 33 | 21-46 | 8 |
| mesas | 5.0 | 4.1 | 5.7 | 22.8 | 21 | 17 | 53 | 20 | 8 | 23 | 2.57 | 8 | 33 | 22-46 | 7 |
| mesas: running | 5.8 | 4.2 | 6.3 | 22.7 | 22 | 16 | 59 | 20 | 9 | 26 | 2.93 | 8 | 36 | 24-51 | 9 |
| canyon networks | 4.1 | 4.0 | 5.3 | 18.7 | 20 | 19 | 61 | 20 | 9 | 27 | 2.87 | 7 | 34 | 22-48 | 8 |
| cold steppes | 3.6 | 3.8 | 5.8 | 23.9 | 14 | 14 | 53 | 20 | 7 | 21 | 2.24 | 6 | 31 | 18-44 | 8 |
| cold steppes: running | 3.7 | 3.9 | 5.4 | 24.9 | 14 | 14 | 47 | 20 | 8 | 22 | 2.36 | 6 | 31 | 20-43 | 7 |
| highland moorland | 4.8 | 4.0 | 5.8 | 22.9 | 19 | 17 | 56 | 20 | 9 | 28 | 2.84 | 7 | 35 | 24-47 | 7 |
| highland moorland: running | 5.1 | 4.2 | 5.9 | 23.5 | 21 | 16 | 55 | 20 | 10 | 28 | 2.91 | 7 | 36 | 26-49 | 7 |
| boreal pine forest | 6.6 | 4.4 | 6.1 | 26.4 | 24 | 15 | 52 | 20 | 13 | 34 | 3.60 | 7 | 44 | 36-60 | 7 |
| boreal pine forest: running | 6.3 | 4.5 | 6.1 | 26.6 | 23 | 14 | 56 | 20 | 13 | 34 | 3.66 | 6 | 43 | 33-60 | 9 |
| temperate aspen | 4.9 | 4.5 | 5.9 | 23.6 | 18 | 16 | 57 | 20 | 8 | 26 | 2.64 | 7 | 35 | 24-51 | 9 |
| temperate aspen: running | 4.7 | 4.5 | 5.7 | 23.6 | 18 | 17 | 55 | 20 | 8 | 26 | 2.66 | 7 | 35 | 24-54 | 9 |
| volcanic tundra | 7.6 | 4.6 | 7.0 | 23.9 | 31 | 15 | 61 | 20 | 16 | 39 | 4.31 | 7 | 47 | 31-72 | 11 |
| volcanic tundra: running | 7.4 | 4.8 | 7.0 | 23.4 | 30 | 17 | 60 | 20 | 16 | 38 | 4.27 | 7 | 47 | 31-72 | 12 |
| burned plain | 4.1 | 4.3 | 5.4 | 22.1 | 16 | 16 | 54 | 20 | 7 | 21 | 2.36 | 7 | 29 | 15-56 | 12 |
| burned plain: running | 4.0 | 4.4 | 5.4 | 22.4 | 17 | 15 | 51 | 20 | 7 | 22 | 2.43 | 7 | 31 | 17-55 | 11 |
| geothermal caldera | 4.9 | 4.3 | 6.5 | 25.3 | 17 | 16 | 52 | 20 | 8 | 24 | 2.56 | 7 | 35 | 22-56 | 9 |
| geothermal caldera: running | 5.3 | 4.5 | 6.6 | 26.3 | 19 | 15 | 50 | 20 | 8 | 25 | 2.58 | 7 | 32 | 18-56 | 11 |
| glacial | 14.8 | 7.6 | 13.0 | 30.5 | 44 | 20 | 79 | 20 | 26 | 58 | 6.91 | 6 | 72 | 58-89 | 9 |
| glacial: running | 16.0 | 8.6 | 13.6 | 30.0 | 45 | 24 | 78 | 20 | 29 | 63 | 7.41 | 6 | 79 | 66-92 | 9 |
| taigas | 4.0 | 4.1 | 5.7 | 25.6 | 15 | 13 | 44 | 20 | 7 | 20 | 2.10 | 7 | 32 | 16-53 | 11 |
| taigas: running | 4.5 | 4.2 | 5.8 | 26.4 | 16 | 14 | 48 | 20 | 7 | 21 | 2.32 | 7 | 33 | 18-53 | 12 |
| rocky coastal | 2.5 | 3.7 | 4.9 | 19.0 | 11 | 17 | 54 | 20 | 8 | 26 | 2.44 | 5 | 34 | 19-57 | 11 |
| rocky coastal: running | 2.4 | 3.8 | 4.9 | 19.4 | 10 | 18 | 53 | 20 | 8 | 24 | 2.40 | 4 | 34 | 19-60 | 12 |
| mistward_castle: first hall | 3.5 | 3.9 | 5.5 | 19.7 | 15 | 16 | 58 | 16 | 11 | 26 | 2.65 | 6 | 32 | 21-51 | 9 |
| heaven_fortress: first hall | 2.4 | 3.1 | 4.6 | 20.0 | 11 | 12 | 46 | 16 | 9 | 19 | 2.15 | 5 | 34 | 21-65 | 13 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.65 | 0.25 | 0.74 | 0.25 | 0.04 | 0.00 | 0.07 | 0.08 | 0.21 | 0.00 | 0.00 | 0.21 |
| Brokenspire: square, midnight | 0.90 | 0.21 | 0.31 | 0.03 | 0.02 | 0.00 | 0.01 | 0.08 | 0.15 | 0.00 | 0.00 | 0.05 |
| Brokenspire: street, noon | 1.35 | 0.27 | 0.37 | 0.22 | 0.09 | 0.00 | 0.05 | 0.05 | 0.23 | 0.00 | 0.00 | 0.18 |
| Brokenspire: street, midnight | 0.84 | 0.26 | 0.09 | 0.01 | 0.04 | 0.00 | 0.01 | 0.05 | 0.09 | 0.00 | 0.00 | 0.08 |
| Brokenspire: inside a home, noon | 0.83 | 0.23 | 0.12 | 0.04 | 0.06 | 0.00 | 0.01 | 0.04 | 0.15 | 0.00 | 0.00 | 0.12 |
| Ashenreach: square, noon | 1.40 | 0.22 | 0.60 | 0.18 | 0.04 | 0.00 | 0.06 | 0.09 | 0.25 | 0.00 | 0.00 | 0.11 |
| Ashenreach: square, midnight | 0.79 | 0.18 | 0.28 | 0.03 | 0.01 | 0.00 | 0.04 | 0.08 | 0.15 | 0.00 | 0.00 | 0.01 |
| Ashenreach: street, noon | 1.03 | 0.25 | 0.16 | 0.11 | 0.05 | 0.00 | 0.00 | 0.04 | 0.17 | 0.00 | 0.00 | 0.14 |
| Ashenreach: street, midnight | 0.72 | 0.24 | 0.05 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.08 | 0.00 | 0.00 | 0.02 |
| Ashenreach: inside a home, noon | 1.45 | 0.24 | 0.60 | 0.16 | 0.03 | 0.00 | 0.04 | 0.09 | 0.17 | 0.00 | 0.00 | 0.09 |
| Graymourne: square, noon | 1.41 | 0.21 | 0.57 | 0.15 | 0.04 | 0.00 | 0.08 | 0.12 | 0.24 | 0.00 | 0.00 | 0.15 |
| Graymourne: square, midnight | 1.16 | 0.22 | 0.39 | 0.03 | 0.03 | 0.00 | 0.01 | 0.12 | 0.24 | 0.00 | 0.00 | 0.08 |
| Graymourne: street, noon | 1.08 | 0.26 | 0.10 | 0.05 | 0.06 | 0.00 | 0.01 | 0.05 | 0.12 | 0.00 | 0.00 | 0.12 |
| Graymourne: street, midnight | 0.82 | 0.23 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.04 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.48 | 0.22 | 0.54 | 0.07 | 0.03 | 0.00 | 0.04 | 0.11 | 0.24 | 0.00 | 0.00 | 0.08 |
| Vel Morrath: square, noon | 1.30 | 0.19 | 0.49 | 0.07 | 0.04 | 0.00 | 0.04 | 0.08 | 0.37 | 0.00 | 0.00 | 0.19 |
| Vel Morrath: square, midnight | 0.80 | 0.19 | 0.27 | 0.03 | 0.01 | 0.00 | 0.01 | 0.08 | 0.28 | 0.00 | 0.00 | 0.01 |
| Vel Morrath: street, noon | 1.27 | 0.22 | 0.30 | 0.21 | 0.04 | 0.00 | 0.01 | 0.06 | 0.19 | 0.00 | 0.00 | 0.09 |
| Vel Morrath: street, midnight | 0.86 | 0.21 | 0.08 | 0.01 | 0.04 | 0.00 | 0.01 | 0.05 | 0.08 | 0.00 | 0.00 | 0.05 |
| Vel Morrath: inside a home, noon | 1.07 | 0.22 | 0.24 | 0.09 | 0.03 | 0.00 | 0.04 | 0.06 | 0.37 | 0.00 | 0.00 | 0.06 |
| Kethrys Spire: square, noon | 1.71 | 0.24 | 0.78 | 0.31 | 0.04 | 0.00 | 0.08 | 0.10 | 0.36 | 0.00 | 0.00 | 0.17 |
| Kethrys Spire: square, midnight | 1.00 | 0.24 | 0.35 | 0.05 | 0.02 | 0.00 | 0.03 | 0.09 | 0.22 | 0.00 | 0.00 | 0.01 |
| Kethrys Spire: street, noon | 1.05 | 0.26 | 0.14 | 0.09 | 0.05 | 0.00 | 0.01 | 0.04 | 0.18 | 0.00 | 0.00 | 0.10 |
| Kethrys Spire: street, midnight | 0.74 | 0.24 | 0.05 | 0.02 | 0.03 | 0.00 | 0.00 | 0.03 | 0.07 | 0.00 | 0.00 | 0.02 |
| Kethrys Spire: inside a home, noon | 1.13 | 0.22 | 0.27 | 0.09 | 0.04 | 0.00 | 0.05 | 0.06 | 0.17 | 0.00 | 0.00 | 0.08 |
| Heaven: square, noon | 1.69 | 0.74 | 0.37 | 0.03 | 0.03 | 0.00 | 0.03 | 0.07 | 0.41 | 0.17 | 0.00 | 0.10 |
| Heaven: square, midnight | 1.26 | 0.63 | 0.18 | 0.02 | 0.01 | 0.00 | 0.02 | 0.06 | 0.19 | 0.42 | 0.00 | 0.02 |
| Heaven: street, noon | 1.21 | 0.45 | 0.07 | 0.03 | 0.05 | 0.00 | 0.00 | 0.03 | 0.19 | 0.18 | 0.00 | 0.09 |
| Heaven: street, midnight | 0.90 | 0.42 | 0.03 | 0.01 | 0.03 | 0.00 | 0.00 | 0.03 | 0.10 | 0.42 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.42 | 0.51 | 0.29 | 0.04 | 0.03 | 0.00 | 0.03 | 0.07 | 0.26 | 0.15 | 0.00 | 0.06 |
| grasslands | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.40 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.19 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.18 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.35 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.25 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.58 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.43 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.47 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.27 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.15 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.13 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.48 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.30 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.30 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.31 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.32 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.22 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.36 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.27 | 0.22 | 0.44 | 0.08 | 0.03 | 0.00 | 0.08 | 0.10 | 0.33 | 0.00 | 0.00 | 0.12 |
| glacial: running | 1.70 | 0.24 | 0.64 | 0.18 | 0.04 | 0.00 | 0.09 | 0.09 | 0.41 | 0.00 | 0.00 | 0.22 |
| taigas | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.32 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.6 | - | - | - | - | - | - | - | - | - | - | - | 1483 | 5322 | 97 / 725 |
| Brokenspire: square, midnight | 25.8 | - | - | - | - | - | - | - | - | - | - | - | 1867 | 5669 | 87 / 725 |
| Brokenspire: street, noon | 28.4 | - | - | - | - | - | - | - | - | - | - | - | 2120 | 8520 | 121 / 759 |
| Brokenspire: street, midnight | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 2209 | 6878 | 96 / 753 |
| Brokenspire: inside a home, noon | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 776 | 1339 | 128 / 757 |
| Ashenreach: square, noon | 30.2 | - | - | - | - | - | - | - | - | - | - | - | 1897 | 9510 | 177 / 732 |
| Ashenreach: square, midnight | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 1463 | 3650 | 78 / 741 |
| Ashenreach: street, noon | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 927 | 3728 | 38 / 750 |
| Ashenreach: street, midnight | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 1338 | 3936 | 30 / 749 |
| Ashenreach: inside a home, noon | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 986 | 1408 | 53 / 766 |
| Graymourne: square, noon | 29.1 | - | - | - | - | - | - | - | - | - | - | - | 1396 | 6893 | 118 / 667 |
| Graymourne: square, midnight | 30.8 | - | - | - | - | - | - | - | - | - | - | - | 1940 | 9059 | 145 / 678 |
| Graymourne: street, noon | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 865 | 5082 | 20 / 683 |
| Graymourne: street, midnight | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 1238 | 4729 | 19 / 680 |
| Graymourne: inside a home, noon | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 799 | 1470 | 43 / 687 |
| Vel Morrath: square, noon | 29.6 | - | - | - | - | - | - | - | - | - | - | - | 1437 | 7470 | 168 / 821 |
| Vel Morrath: square, midnight | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 1569 | 4872 | 113 / 822 |
| Vel Morrath: street, noon | 26.0 | - | - | - | - | - | - | - | - | - | - | - | 1895 | 7429 | 112 / 828 |
| Vel Morrath: street, midnight | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 2122 | 6568 | 90 / 826 |
| Vel Morrath: inside a home, noon | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 1242 | 1651 | 44 / 827 |
| Kethrys Spire: square, noon | 31.8 | - | - | - | - | - | - | - | - | - | - | - | 2522 | 8954 | 152 / 794 |
| Kethrys Spire: square, midnight | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 2634 | 6404 | 119 / 808 |
| Kethrys Spire: street, noon | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 928 | 4111 | 35 / 817 |
| Kethrys Spire: street, midnight | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 1326 | 4317 | 32 / 814 |
| Kethrys Spire: inside a home, noon | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 854 | 1199 | 39 / 825 |
| Heaven: square, noon | 28.0 | - | - | - | - | - | - | - | - | - | - | - | 2328 | 6935 | 95 / 557 |
| Heaven: square, midnight | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 2098 | 3687 | 44 / 536 |
| Heaven: street, noon | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 1484 | 3334 | 34 / 558 |
| Heaven: street, midnight | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 1796 | 3378 | 30 / 535 |
| Heaven: inside a home, noon | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 1493 | 1410 | 37 / 562 |
| grasslands | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 691 | 686 | 2 / 274 |
| grasslands: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 722 | 623 | 2 / 299 |
| meadows | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 733 | 1201 | 26 / 248 |
| meadows: running | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 699 | 1201 | 19 / 248 |
| farms | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 811 | 1655 | 22 / 265 |
| farms: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 758 | 1490 | 23 / 265 |
| savannahs | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 707 | 1110 | 8 / 188 |
| savannahs: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 676 | 1033 | 8 / 188 |
| hills | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 645 | 1376 | 12 / 197 |
| hills: running | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 540 | 678 | 4 / 197 |
| mountains | 20.6 | - | - | - | - | - | - | - | - | - | - | - | 391 | 435 | 1 / 97 |
| mountains: running | 21.3 | - | - | - | - | - | - | - | - | - | - | - | 393 | 547 | 1 / 97 |
| tundras | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 784 | 5156 | 30 / 201 |
| tundras: running | 25.0 | - | - | - | - | - | - | - | - | - | - | - | 857 | 4923 | 33 / 215 |
| plains | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 925 | 1275 | 31 / 409 |
| plains: running | 22.7 | - | - | - | - | - | - | - | - | - | - | - | 817 | 879 | 15 / 409 |
| pine forests | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 691 | 465 | 4 / 282 |
| pine forests: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 652 | 490 | 4 / 282 |
| temperate autumn forests | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 574 | 639 | 5 / 244 |
| temperate autumn forests: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 693 | 556 | 3 / 299 |
| marshes | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 791 | 1018 | 1 / 154 |
| marshes: running | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 809 | 824 | 1 / 160 |
| wetlands | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 706 | 748 | 4 / 226 |
| wetlands: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 703 | 841 | 5 / 226 |
| mountains and peaks | 21.3 | - | - | - | - | - | - | - | - | - | - | - | 452 | 1050 | 3 / 98 |
| mountains and peaks: running | 20.8 | - | - | - | - | - | - | - | - | - | - | - | 386 | 668 | 2 / 98 |
| volcanoes | 18.1 | - | - | - | - | - | - | - | - | - | - | - | 584 | 762 | 9 / 658 |
| volcanoes: running | 18.7 | - | - | - | - | - | - | - | - | - | - | - | 606 | 722 | 11 / 668 |
| coastal regions | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 757 | 3004 | 35 / 130 |
| coastal regions: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 728 | 3126 | 38 / 130 |
| arctic regions | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 569 | 890 | 1 / 174 |
| arctic regions: running | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 596 | 2587 | 5 / 174 |
| canyons | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 894 | 1600 | 30 / 428 |
| canyons: running | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 862 | 1353 | 27 / 428 |
| mesas | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 713 | 1067 | 15 / 361 |
| mesas: running | 22.7 | - | - | - | - | - | - | - | - | - | - | - | 649 | 957 | 14 / 389 |
| canyon networks | 18.7 | - | - | - | - | - | - | - | - | - | - | - | 571 | 436 | 1 / 277 |
| cold steppes | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 626 | 684 | 1 / 194 |
| cold steppes: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 679 | 1437 | 10 / 194 |
| highland moorland | 22.9 | - | - | - | - | - | - | - | - | - | - | - | 691 | 1724 | 6 / 233 |
| highland moorland: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 681 | 1551 | 6 / 244 |
| boreal pine forest | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 662 | 531 | 2 / 299 |
| boreal pine forest: running | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 656 | 648 | 3 / 299 |
| temperate aspen | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 640 | 680 | 14 / 234 |
| temperate aspen: running | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 608 | 671 | 12 / 234 |
| volcanic tundra | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 842 | 4500 | 27 / 280 |
| volcanic tundra: running | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 709 | 3249 | 19 / 280 |
| burned plain | 22.1 | - | - | - | - | - | - | - | - | - | - | - | 648 | 907 | 3 / 210 |
| burned plain: running | 22.4 | - | - | - | - | - | - | - | - | - | - | - | 616 | 832 | 7 / 210 |
| geothermal caldera | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 771 | 6072 | 19 / 287 |
| geothermal caldera: running | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 844 | 7531 | 24 / 302 |
| glacial | 30.5 | - | - | - | - | - | - | - | - | - | - | - | 1638 | 7954 | 151 / 786 |
| glacial: running | 30.0 | - | - | - | - | - | - | - | - | - | - | - | 1986 | 7586 | 140 / 818 |
| taigas | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 594 | 1033 | 3 / 183 |
| taigas: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 617 | 1257 | 6 / 203 |
| rocky coastal | 19.0 | - | - | - | - | - | - | - | - | - | - | - | 445 | 1099 | 7 / 203 |
| rocky coastal: running | 19.4 | - | - | - | - | - | - | - | - | - | - | - | 435 | 1061 | 7 / 203 |
| mistward_castle: first hall | 19.7 | - | - | - | - | - | - | - | - | - | - | - | 376 | 112 | 2 / 31 |
| heaven_fortress: first hall | 20.0 | - | - | - | - | - | - | - | - | - | - | - | 240 | 99 | 2 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 1920x1080 (Shipping, crowd Medium)

Measured 2026-12-12 11:35 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST27_after_shipping_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 33.1 | 33.6 | 36.2 | 14.0 | 8.7 | 12.3 | 28.9 | 497 | 0.0, -0.1 | farms | +21 % |
| Brokenspire: square, midnight | 37.6 | 28.0 | 29.1 | 9.9 | 5.9 | 8.5 | 25.3 | 564 | 0.0, -0.1 | farms | +6 % |
| Brokenspire: street, noon | 34.4 | 31.3 | 32.3 | 13.1 | 5.8 | 8.0 | 27.8 | 517 | 0.0, -0.2 | farms | +11 % |
| Brokenspire: street, midnight | 38.5 | 27.2 | 27.9 | 9.7 | 5.3 | 6.8 | 24.7 | 578 | 0.0, -0.2 | farms | +8 % |
| Brokenspire: inside a home, noon | 40.4 | 27.8 | 29.1 | 11.8 | 6.1 | 8.4 | 23.5 | 607 | 0.0, -0.0 | farms | +16 % |
| Ashenreach: square, noon | 33.3 | 32.9 | 34.1 | 12.6 | 7.5 | 11.0 | 28.5 | 500 | 35.0, -0.1 | burned plain | +11 % |
| Ashenreach: square, midnight | 36.7 | 29.1 | 31.1 | 10.4 | 6.2 | 9.2 | 25.9 | 550 | 35.0, -0.1 | burned plain | +11 % |
| Ashenreach: street, noon | 39.2 | 27.9 | 28.8 | 10.7 | 6.0 | 7.7 | 24.3 | 589 | 35.0, -0.2 | burned plain | +15 % |
| Ashenreach: street, midnight | 40.6 | 25.9 | 26.4 | 9.1 | 5.1 | 6.9 | 23.5 | 610 | 35.0, -0.2 | burned plain | +0 % |
| Ashenreach: inside a home, noon | 41.5 | 26.9 | 27.7 | 12.9 | 7.0 | 9.7 | 22.9 | 624 | 35.0, -0.1 | burned plain | +18 % |
| Graymourne: square, noon | 32.7 | 33.7 | 35.1 | 11.0 | 6.8 | 10.6 | 29.2 | 491 | 99.0, -0.0 | coastal regions | +11 % |
| Graymourne: square, midnight | 34.6 | 30.6 | 32.1 | 10.6 | 5.9 | 9.3 | 27.7 | 519 | 99.0, -0.0 | coastal regions | +9 % |
| Graymourne: street, noon | 38.5 | 28.1 | 28.9 | 9.7 | 5.5 | 7.1 | 24.7 | 578 | 98.9, -0.0 | coastal regions | +13 % |
| Graymourne: street, midnight | 43.3 | 24.3 | 24.7 | 6.7 | 4.7 | 5.6 | 22.0 | 649 | 98.9, -0.0 | coastal regions | +14 % |
| Graymourne: inside a home, noon | 38.1 | 30.0 | 32.0 | 10.9 | 6.6 | 8.3 | 24.9 | 573 | 99.0, -0.0 | coastal regions | +15 % |
| Vel Morrath: square, noon | 33.2 | 33.1 | 35.1 | 11.9 | 7.3 | 11.5 | 28.8 | 499 | 27.5, 37.6 | mountains | +19 % |
| Vel Morrath: square, midnight | 36.7 | 28.9 | 31.7 | 10.3 | 5.9 | 9.7 | 25.9 | 551 | 27.5, 37.6 | mountains | +3 % |
| Vel Morrath: street, noon | 39.3 | 27.4 | 28.3 | 9.8 | 5.5 | 7.3 | 24.3 | 590 | 27.5, 37.7 | mountains | +14 % |
| Vel Morrath: street, midnight | 41.5 | 25.5 | 26.1 | 9.6 | 5.5 | 7.4 | 22.9 | 623 | 27.5, 37.7 | mountains | +8 % |
| Vel Morrath: inside a home, noon | 41.1 | 27.4 | 28.2 | 10.2 | 6.0 | 8.6 | 23.2 | 616 | 27.5, 37.6 | mountains | +22 % |
| Kethrys Spire: square, noon | 29.8 | 37.1 | 40.3 | 14.1 | 7.3 | 11.6 | 32.2 | 447 | 76.3, -35.0 | glacial | +10 % |
| Kethrys Spire: square, midnight | 36.9 | 29.0 | 30.5 | 10.6 | 7.1 | 9.8 | 25.6 | 555 | 76.3, -35.0 | glacial | +6 % |
| Kethrys Spire: street, noon | 36.3 | 29.9 | 30.6 | 11.5 | 6.1 | 8.4 | 26.3 | 546 | 76.3, -35.1 | glacial | +11 % |
| Kethrys Spire: street, midnight | 40.8 | 25.7 | 26.4 | 9.6 | 5.4 | 7.5 | 23.0 | 613 | 76.3, -35.1 | glacial | +2 % |
| Kethrys Spire: inside a home, noon | 41.9 | 26.7 | 27.7 | 11.3 | 6.3 | 8.3 | 22.8 | 628 | 76.3, -35.0 | glacial | +15 % |
| Heaven: square, noon | 35.4 | 32.8 | 34.5 | 9.2 | 6.8 | 9.1 | 26.8 | 531 | 57.1, -55.5 | volcanoes | +22 % |
| Heaven: square, midnight | 39.9 | 27.6 | 29.3 | 6.9 | 5.6 | 7.1 | 23.6 | 599 | 57.1, -55.5 | volcanoes | +9 % |
| Heaven: street, noon | 34.3 | 32.4 | 33.4 | 10.0 | 5.8 | 7.9 | 27.6 | 516 | 57.1, -55.6 | volcanoes | -6 % |
| Heaven: street, midnight | 41.4 | 25.8 | 26.7 | 9.0 | 5.3 | 7.2 | 22.5 | 622 | 57.1, -55.6 | volcanoes | +1 % |
| Heaven: inside a home, noon | 43.8 | 25.0 | 25.8 | 8.7 | 5.8 | 7.2 | 21.4 | 658 | 57.1, -55.5 | volcanoes | +13 % |
| grasslands | 37.6 | 27.6 | 28.3 | 4.5 | 3.9 | 5.5 | 25.5 | 565 | 4.5, -0.4 | grasslands | +0 % |
| grasslands: running | 38.1 | 27.7 | 28.5 | 4.9 | 4.1 | 5.5 | 25.2 | 1144 | 4.4, -0.3 (105 m run) | grasslands | +1 % |
| meadows | 37.7 | 27.8 | 28.5 | 4.4 | 4.0 | 5.1 | 25.4 | 567 | 6.4, 5.9 | meadows | +1 % |
| meadows: running | 41.3 | 26.4 | 27.4 | 4.2 | 3.9 | 4.9 | 23.2 | 1240 | 6.4, 6.0 (104 m run) | meadows | +1 % |
| farms | 38.8 | 27.2 | 27.7 | 5.5 | 3.8 | 5.6 | 24.8 | 582 | 1.5, -1.2 | farms | +2 % |
| farms: running | 38.1 | 27.5 | 28.1 | 5.5 | 3.9 | 5.5 | 25.2 | 1143 | 1.6, -1.1 (104 m run) | farms | +2 % |
| savannahs | 40.7 | 26.1 | 26.9 | 4.5 | 3.9 | 5.2 | 23.5 | 611 | -6.8, -17.3 | savannahs | +2 % |
| savannahs: running | 39.1 | 27.3 | 28.0 | 4.3 | 4.0 | 5.1 | 24.5 | 1172 | -6.6, -17.3 (105 m run) | savannahs | +2 % |
| hills | 38.5 | 27.4 | 27.9 | 4.2 | 3.9 | 5.1 | 25.1 | 577 | -9.7, 5.3 | hills | +5 % |
| hills: running | 40.0 | 27.2 | 27.9 | 4.2 | 3.9 | 5.0 | 24.1 | 1202 | -9.7, 5.2 (73 m run) | hills | +2 % |
| mountains | 46.0 | 23.0 | 23.6 | 2.3 | 3.6 | 4.3 | 20.8 | 691 | 10.5, 0.4 | mountains | +0 % |
| mountains: running | 44.8 | 24.0 | 24.8 | 2.2 | 3.8 | 4.4 | 21.4 | 1345 | 10.5, 0.5 (104 m run) | mountains | +0 % |
| tundras | 38.4 | 27.5 | 28.0 | 7.1 | 4.2 | 6.4 | 24.6 | 576 | 59.3, -10.2 | tundras | +3 % |
| tundras: running | 38.1 | 27.9 | 28.8 | 7.6 | 4.5 | 6.6 | 24.8 | 1143 | 59.4, -10.2 (105 m run) | tundras | +1 % |
| plains | 38.3 | 27.4 | 28.0 | 7.2 | 4.5 | 6.8 | 25.2 | 574 | 0.7, -8.0 | plains | +1 % |
| plains: running | 45.3 | 26.6 | 27.5 | 7.1 | 4.5 | 6.3 | 21.1 | 1360 | 0.7, -7.9 (57 m run) | plains | +2 % |
| pine forests | 37.8 | 27.9 | 28.5 | 4.7 | 4.1 | 5.3 | 25.5 | 568 | 31.2, -16.9 | pine forests | -0 % |
| pine forests: running | 36.8 | 29.0 | 29.9 | 4.6 | 4.4 | 5.5 | 26.2 | 1105 | 31.3, -17.0 (105 m run) | pine forests | +0 % |
| temperate autumn forests | 41.0 | 26.8 | 27.7 | 4.4 | 4.2 | 5.1 | 23.3 | 616 | 13.3, -38.6 | temperate autumn forests | +22 % |
| temperate autumn forests: running | 41.4 | 27.0 | 28.3 | 5.3 | 4.4 | 5.5 | 23.1 | 1244 | 13.3, -38.6 (106 m run) | temperate autumn forests | +22 % |
| marshes | 39.7 | 26.5 | 27.2 | 3.7 | 3.8 | 5.2 | 24.0 | 596 | 24.6, 13.0 | marshes | +1 % |
| marshes: running | 39.8 | 26.4 | 27.1 | 3.9 | 4.0 | 5.2 | 24.0 | 1195 | 24.7, 13.0 (90 m run) | marshes | +1 % |
| wetlands | 35.1 | 30.1 | 30.9 | 4.5 | 4.1 | 5.3 | 27.5 | 527 | 20.7, 18.4 | wetlands | +0 % |
| wetlands: running | 38.3 | 29.2 | 30.5 | 4.2 | 4.2 | 5.0 | 25.1 | 1148 | 20.7, 18.5 (90 m run) | wetlands | +1 % |
| mountains and peaks | 45.0 | 23.7 | 24.2 | 1.9 | 3.8 | 4.5 | 21.2 | 676 | -15.1, -17.9 | mountains and peaks | +0 % |
| mountains and peaks: running | 45.5 | 23.4 | 24.4 | 2.1 | 3.9 | 4.7 | 21.0 | 1366 | -15.1, -17.8 (71 m run) | mountains and peaks | +0 % |
| volcanoes | 21.8 | 48.8 | 50.3 | 15.1 | 34.0 | 8.0 | 18.0 | 327 | 61.6, -55.5 | volcanoes | -4 % |
| volcanoes: running | 21.1 | 52.2 | 56.7 | 15.9 | 35.7 | 8.4 | 18.6 | 633 | 61.5, -55.4 (106 m run) | volcanoes | -4 % |
| coastal regions | 38.9 | 27.1 | 27.8 | 3.8 | 4.0 | 5.0 | 24.6 | 585 | -30.8, -1.3 | coastal regions | -1 % |
| coastal regions: running | 38.7 | 27.4 | 28.3 | 3.6 | 4.0 | 4.9 | 24.8 | 1161 | -30.7, -1.2 (105 m run) | coastal regions | -2 % |
| arctic regions | 39.9 | 26.1 | 26.8 | 3.3 | 3.5 | 5.2 | 24.0 | 599 | 84.0, 19.0 | arctic regions | -3 % |
| arctic regions: running | 39.7 | 26.6 | 27.1 | 3.3 | 3.6 | 5.2 | 24.1 | 1191 | 83.9, 19.1 (105 m run) | arctic regions | -2 % |
| canyons | 41.5 | 25.4 | 26.0 | 5.4 | 4.1 | 5.7 | 23.2 | 623 | -8.0, -8.7 | canyons | +0 % |
| canyons: running | 41.9 | 25.2 | 26.0 | 5.2 | 4.2 | 5.6 | 22.9 | 1258 | -8.1, -8.8 (105 m run) | canyons | +0 % |
| mesas | 41.0 | 25.7 | 26.4 | 5.1 | 4.2 | 5.5 | 23.2 | 616 | -16.4, 4.6 | mesas | -2 % |
| mesas: running | 41.7 | 25.6 | 26.3 | 5.7 | 4.3 | 5.9 | 22.9 | 1252 | -16.3, 4.6 (104 m run) | mesas | -1 % |
| canyon networks | 50.7 | 21.0 | 21.7 | 4.1 | 4.0 | 4.9 | 18.5 | 761 | -13.0, -2.9 | canyon networks | +0 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 39.6 | 26.5 | 27.1 | 3.7 | 3.8 | 5.0 | 24.1 | 595 | 39.8, 34.8 | cold steppes | -1 % |
| cold steppes: running | 38.2 | 27.6 | 28.5 | 3.8 | 4.0 | 5.1 | 25.1 | 1147 | 39.9, 34.7 (105 m run) | cold steppes | -1 % |
| highland moorland | 41.4 | 25.3 | 25.8 | 4.9 | 4.1 | 5.8 | 23.0 | 621 | 26.6, 19.2 | highland moorland | +5 % |
| highland moorland: running | 40.3 | 26.3 | 27.0 | 5.2 | 4.3 | 5.8 | 23.7 | 1208 | 26.7, 19.3 (105 m run) | highland moorland | +2 % |
| boreal pine forest | 36.7 | 28.4 | 29.0 | 6.2 | 4.2 | 5.8 | 26.2 | 550 | 52.6, -23.5 | boreal pine forest | +0 % |
| boreal pine forest: running | 36.1 | 29.2 | 30.1 | 6.1 | 4.3 | 5.7 | 26.6 | 1083 | 52.5, -23.5 (105 m run) | boreal pine forest | +0 % |
| temperate aspen | 40.4 | 26.6 | 27.4 | 4.8 | 4.2 | 5.5 | 23.7 | 607 | 31.2, -10.3 | temperate aspen | -0 % |
| temperate aspen: running | 40.6 | 26.6 | 27.3 | 4.6 | 4.2 | 5.4 | 23.7 | 1219 | 31.3, -10.2 (106 m run) | temperate aspen | -0 % |
| volcanic tundra | 39.6 | 26.5 | 27.2 | 7.5 | 4.4 | 6.8 | 23.9 | 595 | 61.5, -0.8 | volcanic tundra | -0 % |
| volcanic tundra: running | 40.6 | 26.1 | 26.8 | 7.3 | 4.5 | 6.8 | 23.4 | 1219 | 61.6, -0.8 (105 m run) | volcanic tundra | +0 % |
| burned plain | 42.7 | 24.8 | 25.5 | 4.0 | 4.1 | 5.1 | 22.3 | 641 | 37.5, 0.0 | burned plain | -0 % |
| burned plain: running | 42.4 | 25.1 | 25.9 | 4.0 | 4.1 | 5.1 | 22.6 | 1273 | 37.5, 0.1 (106 m run) | burned plain | -0 % |
| geothermal caldera | 37.9 | 27.6 | 28.3 | 4.8 | 4.1 | 6.0 | 25.1 | 569 | 27.8, -43.8 | geothermal caldera | -0 % |
| geothermal caldera: running | 36.3 | 29.9 | 30.5 | 5.1 | 4.3 | 6.1 | 26.2 | 1090 | 27.9, -43.8 (105 m run) | geothermal caldera | -0 % |
| glacial | 30.0 | 37.2 | 63.7 | 15.3 | 8.9 | 13.7 | 31.3 | 450 | 76.3, -35.0 | glacial | +12 % |
| glacial: running | 31.4 | 37.7 | 42.4 | 14.5 | 8.3 | 11.9 | 30.3 | 941 | 76.3, -35.0 (5 m run) | glacial | +4 % |
| taigas | 37.5 | 28.0 | 28.9 | 4.0 | 4.0 | 5.7 | 25.7 | 563 | 67.6, 20.8 | taigas | +0 % |
| taigas: running | 36.4 | 29.5 | 32.0 | 4.5 | 4.1 | 5.6 | 26.5 | 1093 | 67.7, 20.9 (106 m run) | taigas | +0 % |
| rocky coastal | 49.8 | 21.3 | 21.8 | 2.5 | 3.7 | 4.7 | 19.0 | 747 | -22.9, -13.1 | rocky coastal | +0 % |
| rocky coastal: running | 48.8 | 21.9 | 22.6 | 2.4 | 3.9 | 4.7 | 19.4 | 1464 | -22.8, -13.1 (106 m run) | rocky coastal | +0 % |
| mistward_castle: first hall | 47.9 | 21.9 | 22.7 | 3.5 | 3.8 | 5.4 | 19.8 | 719 | 0.0, 0.0 | - | +1 % |
| heaven_fortress: first hall | 47.7 | 21.8 | 22.2 | 2.2 | 2.9 | 4.3 | 20.0 | 717 | 0.0, 0.0 | - | +1 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 14.0 | 8.7 | 12.3 | 28.9 | 39 | 24 | 76 | 16 | 30 | 57 | 8.43 | 5 | 92 | 87-95 | 3 |
| Brokenspire: square, midnight | 9.9 | 5.9 | 8.5 | 25.3 | 35 | 19 | 62 | 16 | 29 | 52 | 6.04 | 6 | 66 | 55-80 | 7 |
| Brokenspire: street, noon | 13.1 | 5.8 | 8.0 | 27.8 | 41 | 17 | 62 | 16 | 37 | 61 | 7.36 | 6 | 74 | 66-85 | 6 |
| Brokenspire: street, midnight | 9.7 | 5.3 | 6.8 | 24.7 | 35 | 17 | 60 | 16 | 30 | 53 | 6.05 | 6 | 62 | 51-74 | 7 |
| Brokenspire: inside a home, noon | 11.8 | 6.1 | 8.4 | 23.5 | 44 | 20 | 71 | 16 | 35 | 64 | 6.96 | 6 | 72 | 60-82 | 7 |
| Ashenreach: square, noon | 12.6 | 7.5 | 11.0 | 28.5 | 38 | 21 | 76 | 17 | 30 | 54 | 6.68 | 6 | 69 | 58-82 | 7 |
| Ashenreach: square, midnight | 10.4 | 6.2 | 9.2 | 25.9 | 38 | 19 | 63 | 17 | 27 | 49 | 5.99 | 6 | 65 | 54-80 | 7 |
| Ashenreach: street, noon | 10.7 | 6.0 | 7.7 | 24.3 | 40 | 22 | 73 | 17 | 28 | 54 | 6.08 | 7 | 66 | 56-79 | 7 |
| Ashenreach: street, midnight | 9.1 | 5.1 | 6.9 | 23.5 | 36 | 20 | 64 | 17 | 22 | 42 | 4.94 | 7 | 52 | 39-69 | 8 |
| Ashenreach: inside a home, noon | 12.9 | 7.0 | 9.7 | 22.8 | 51 | 27 | 85 | 17 | 31 | 64 | 7.07 | 7 | 74 | 65-84 | 7 |
| Graymourne: square, noon | 11.0 | 6.8 | 10.6 | 29.2 | 33 | 20 | 66 | 17 | 31 | 55 | 6.56 | 5 | 65 | 52-75 | 8 |
| Graymourne: square, midnight | 10.6 | 5.9 | 9.3 | 27.7 | 37 | 16 | 61 | 17 | 31 | 54 | 6.49 | 6 | 67 | 56-79 | 7 |
| Graymourne: street, noon | 9.7 | 5.5 | 7.1 | 24.7 | 33 | 18 | 64 | 17 | 30 | 57 | 6.39 | 5 | 66 | 55-79 | 7 |
| Graymourne: street, midnight | 6.7 | 4.7 | 5.6 | 22.0 | 28 | 17 | 54 | 17 | 23 | 44 | 4.86 | 6 | 54 | 43-71 | 7 |
| Graymourne: inside a home, noon | 10.9 | 6.6 | 8.3 | 24.9 | 37 | 21 | 69 | 17 | 31 | 57 | 6.67 | 6 | 66 | 55-77 | 7 |
| Vel Morrath: square, noon | 11.9 | 7.3 | 11.5 | 28.8 | 37 | 20 | 72 | 17 | 27 | 51 | 6.06 | 6 | 63 | 52-74 | 7 |
| Vel Morrath: square, midnight | 10.3 | 5.9 | 9.7 | 25.9 | 36 | 18 | 68 | 17 | 27 | 51 | 5.91 | 6 | 61 | 49-75 | 8 |
| Vel Morrath: street, noon | 9.8 | 5.5 | 7.3 | 24.3 | 35 | 20 | 66 | 17 | 28 | 54 | 6.01 | 6 | 63 | 51-77 | 7 |
| Vel Morrath: street, midnight | 9.6 | 5.5 | 7.4 | 23.0 | 39 | 19 | 68 | 17 | 27 | 53 | 5.97 | 6 | 64 | 55-78 | 7 |
| Vel Morrath: inside a home, noon | 10.2 | 6.0 | 8.6 | 23.3 | 42 | 21 | 77 | 17 | 25 | 50 | 5.61 | 7 | 58 | 47-74 | 8 |
| Kethrys Spire: square, noon | 14.1 | 7.4 | 11.6 | 32.2 | 40 | 21 | 64 | 17 | 29 | 54 | 6.29 | 6 | 65 | 55-78 | 6 |
| Kethrys Spire: square, midnight | 10.6 | 7.1 | 9.8 | 25.6 | 39 | 21 | 69 | 17 | 29 | 54 | 6.40 | 6 | 68 | 56-79 | 6 |
| Kethrys Spire: street, noon | 11.5 | 6.1 | 8.4 | 26.3 | 42 | 20 | 67 | 17 | 31 | 59 | 6.64 | 6 | 69 | 59-79 | 6 |
| Kethrys Spire: street, midnight | 9.6 | 5.4 | 7.5 | 23.0 | 39 | 18 | 67 | 17 | 27 | 52 | 5.86 | 7 | 61 | 51-77 | 7 |
| Kethrys Spire: inside a home, noon | 11.3 | 6.3 | 8.3 | 22.8 | 45 | 23 | 72 | 17 | 31 | 59 | 6.70 | 7 | 67 | 57-80 | 7 |
| Heaven: square, noon | 9.3 | 6.8 | 9.1 | 26.8 | 29 | 20 | 66 | 18 | 19 | 41 | 4.92 | 6 | 58 | 47-75 | 8 |
| Heaven: square, midnight | 6.9 | 5.6 | 7.1 | 23.6 | 25 | 17 | 57 | 20 | 16 | 35 | 4.43 | 6 | 51 | 41-70 | 8 |
| Heaven: street, noon | 10.0 | 5.8 | 7.9 | 27.6 | 32 | 18 | 61 | 20 | 21 | 47 | 5.54 | 6 | 59 | 49-73 | 7 |
| Heaven: street, midnight | 9.0 | 5.3 | 7.2 | 22.5 | 36 | 18 | 67 | 20 | 20 | 46 | 5.31 | 7 | 60 | 47-75 | 8 |
| Heaven: inside a home, noon | 8.7 | 5.8 | 7.2 | 21.4 | 37 | 21 | 68 | 20 | 20 | 49 | 5.42 | 7 | 58 | 47-77 | 8 |
| grasslands | 4.5 | 3.9 | 5.5 | 25.5 | 16 | 13 | 49 | 20 | 8 | 21 | 2.39 | 7 | 33 | 23-48 | 8 |
| grasslands: running | 4.9 | 4.1 | 5.5 | 25.2 | 18 | 14 | 53 | 20 | 9 | 24 | 2.68 | 7 | 32 | 22-48 | 8 |
| meadows | 4.4 | 4.0 | 5.1 | 25.4 | 17 | 13 | 48 | 20 | 8 | 22 | 2.50 | 7 | 33 | 21-55 | 9 |
| meadows: running | 4.2 | 3.9 | 4.9 | 23.2 | 17 | 15 | 46 | 20 | 9 | 24 | 2.57 | 7 | 32 | 22-49 | 7 |
| farms | 5.6 | 3.8 | 5.6 | 24.8 | 21 | 13 | 44 | 20 | 9 | 24 | 2.63 | 8 | 33 | 22-54 | 9 |
| farms: running | 5.5 | 3.9 | 5.5 | 25.2 | 20 | 14 | 47 | 20 | 8 | 23 | 2.56 | 8 | 32 | 21-53 | 8 |
| savannahs | 4.5 | 3.9 | 5.2 | 23.5 | 18 | 13 | 47 | 20 | 7 | 22 | 2.26 | 8 | 32 | 20-47 | 8 |
| savannahs: running | 4.3 | 4.0 | 5.1 | 24.5 | 16 | 13 | 43 | 20 | 7 | 19 | 2.15 | 8 | 28 | 19-48 | 8 |
| hills | 4.2 | 3.9 | 5.1 | 25.1 | 16 | 14 | 43 | 20 | 7 | 20 | 2.21 | 7 | 27 | 17-43 | 8 |
| hills: running | 4.2 | 3.9 | 5.0 | 24.1 | 16 | 14 | 46 | 20 | 8 | 22 | 2.38 | 7 | 30 | 19-47 | 8 |
| mountains | 2.3 | 3.6 | 4.3 | 20.8 | 11 | 15 | 47 | 20 | 7 | 24 | 2.28 | 5 | 28 | 19-46 | 8 |
| mountains: running | 2.2 | 3.8 | 4.4 | 21.4 | 9 | 15 | 45 | 20 | 7 | 22 | 2.24 | 4 | 29 | 19-49 | 9 |
| tundras | 7.1 | 4.2 | 6.4 | 24.6 | 26 | 14 | 56 | 20 | 17 | 40 | 4.52 | 6 | 48 | 37-62 | 7 |
| tundras: running | 7.6 | 4.5 | 6.6 | 24.8 | 28 | 14 | 58 | 20 | 18 | 41 | 4.61 | 6 | 51 | 40-66 | 8 |
| plains | 7.2 | 4.5 | 6.8 | 25.2 | 28 | 16 | 60 | 20 | 9 | 27 | 2.89 | 10 | 36 | 23-52 | 9 |
| plains: running | 7.1 | 4.5 | 6.4 | 21.1 | 32 | 18 | 64 | 20 | 12 | 34 | 3.66 | 9 | 41 | 29-59 | 9 |
| pine forests | 4.7 | 4.1 | 5.3 | 25.5 | 17 | 14 | 50 | 20 | 8 | 24 | 2.42 | 7 | 30 | 20-47 | 8 |
| pine forests: running | 4.6 | 4.4 | 5.5 | 26.2 | 16 | 14 | 46 | 20 | 8 | 22 | 2.36 | 7 | 32 | 21-49 | 9 |
| temperate autumn forests | 4.4 | 4.2 | 5.1 | 23.3 | 18 | 15 | 48 | 20 | 9 | 25 | 2.61 | 7 | 34 | 23-51 | 8 |
| temperate autumn forests: running | 5.3 | 4.4 | 5.5 | 23.1 | 21 | 16 | 53 | 20 | 8 | 25 | 2.65 | 8 | 34 | 23-52 | 8 |
| marshes | 3.7 | 3.8 | 5.2 | 24.0 | 15 | 15 | 49 | 20 | 9 | 24 | 2.56 | 6 | 32 | 23-52 | 8 |
| marshes: running | 3.9 | 4.0 | 5.2 | 24.0 | 15 | 14 | 49 | 20 | 9 | 25 | 2.62 | 6 | 33 | 22-53 | 8 |
| wetlands | 4.5 | 4.1 | 5.3 | 27.5 | 15 | 13 | 46 | 20 | 8 | 21 | 2.43 | 6 | 33 | 22-51 | 10 |
| wetlands: running | 4.2 | 4.2 | 5.0 | 25.1 | 15 | 14 | 47 | 20 | 8 | 23 | 2.52 | 6 | 31 | 21-50 | 8 |
| mountains and peaks | 1.9 | 3.8 | 4.5 | 21.2 | 8 | 14 | 48 | 20 | 7 | 22 | 2.19 | 4 | 30 | 18-48 | 9 |
| mountains and peaks: running | 2.1 | 3.9 | 4.6 | 21.0 | 10 | 16 | 51 | 20 | 8 | 23 | 2.32 | 4 | 30 | 19-51 | 9 |
| volcanoes | 15.1 | 34.0 | 8.0 | 18.0 | 29 | 17 | 35 | 20 | 41 | 87 | 9.03 | 3 | 87 | 73-95 | 7 |
| volcanoes: running | 15.9 | 35.7 | 8.4 | 18.6 | 32 | 15 | 33 | 20 | 41 | 87 | 9.04 | 4 | 88 | 75-95 | 6 |
| coastal regions | 3.8 | 4.0 | 5.0 | 24.6 | 14 | 13 | 48 | 20 | 7 | 23 | 2.27 | 6 | 30 | 19-53 | 9 |
| coastal regions: running | 3.6 | 4.0 | 4.9 | 24.8 | 14 | 14 | 45 | 20 | 7 | 21 | 2.19 | 6 | 29 | 18-51 | 9 |
| arctic regions | 3.3 | 3.5 | 5.2 | 24.0 | 13 | 13 | 42 | 20 | 6 | 21 | 1.98 | 7 | 25 | 15-44 | 8 |
| arctic regions: running | 3.3 | 3.6 | 5.2 | 24.1 | 12 | 12 | 43 | 20 | 6 | 19 | 1.98 | 6 | 26 | 16-49 | 9 |
| canyons | 5.4 | 4.1 | 5.7 | 23.2 | 21 | 16 | 52 | 20 | 8 | 25 | 2.67 | 8 | 32 | 21-49 | 8 |
| canyons: running | 5.2 | 4.2 | 5.6 | 22.9 | 22 | 15 | 52 | 20 | 8 | 24 | 2.58 | 8 | 32 | 21-50 | 9 |
| mesas | 5.1 | 4.2 | 5.5 | 23.2 | 21 | 15 | 51 | 20 | 7 | 25 | 2.47 | 8 | 30 | 20-50 | 8 |
| mesas: running | 5.7 | 4.3 | 5.9 | 22.9 | 24 | 16 | 54 | 20 | 8 | 24 | 2.73 | 9 | 34 | 22-53 | 9 |
| canyon networks | 4.1 | 4.0 | 4.9 | 18.5 | 21 | 18 | 60 | 20 | 9 | 26 | 2.78 | 8 | 35 | 23-55 | 9 |
| cold steppes | 3.7 | 3.8 | 5.0 | 24.1 | 14 | 14 | 48 | 20 | 8 | 22 | 2.30 | 6 | 31 | 20-50 | 8 |
| cold steppes: running | 3.8 | 4.0 | 5.1 | 25.1 | 15 | 13 | 46 | 20 | 8 | 22 | 2.46 | 6 | 32 | 22-50 | 8 |
| highland moorland | 4.9 | 4.1 | 5.8 | 23.0 | 21 | 15 | 53 | 20 | 9 | 26 | 2.81 | 7 | 34 | 24-53 | 8 |
| highland moorland: running | 5.2 | 4.3 | 5.8 | 23.7 | 20 | 17 | 56 | 20 | 10 | 27 | 3.05 | 7 | 36 | 25-55 | 8 |
| boreal pine forest | 6.2 | 4.2 | 5.8 | 26.3 | 22 | 14 | 47 | 20 | 13 | 30 | 3.50 | 6 | 38 | 28-57 | 8 |
| boreal pine forest: running | 6.1 | 4.3 | 5.7 | 26.6 | 22 | 14 | 53 | 20 | 13 | 31 | 3.58 | 6 | 42 | 32-58 | 8 |
| temperate aspen | 4.8 | 4.2 | 5.5 | 23.7 | 19 | 15 | 53 | 20 | 8 | 24 | 2.61 | 7 | 32 | 21-53 | 8 |
| temperate aspen: running | 4.6 | 4.2 | 5.4 | 23.7 | 18 | 16 | 53 | 20 | 9 | 24 | 2.72 | 7 | 33 | 23-53 | 8 |
| volcanic tundra | 7.5 | 4.4 | 6.8 | 23.9 | 31 | 16 | 59 | 20 | 17 | 40 | 4.54 | 7 | 49 | 36-62 | 8 |
| volcanic tundra: running | 7.3 | 4.5 | 6.8 | 23.4 | 29 | 16 | 61 | 20 | 16 | 38 | 4.33 | 7 | 47 | 34-65 | 9 |
| burned plain | 4.0 | 4.1 | 5.1 | 22.3 | 14 | 16 | 49 | 20 | 7 | 22 | 2.37 | 6 | 31 | 18-49 | 9 |
| burned plain: running | 4.0 | 4.1 | 5.1 | 22.6 | 15 | 16 | 50 | 20 | 8 | 23 | 2.42 | 6 | 31 | 20-51 | 9 |
| geothermal caldera | 4.8 | 4.1 | 6.0 | 25.1 | 18 | 14 | 49 | 20 | 8 | 22 | 2.36 | 8 | 31 | 20-52 | 9 |
| geothermal caldera: running | 5.1 | 4.3 | 6.1 | 26.2 | 18 | 14 | 49 | 20 | 9 | 24 | 2.59 | 7 | 34 | 23-50 | 8 |
| glacial | 15.3 | 8.9 | 13.7 | 31.3 | 42 | 24 | 80 | 20 | 26 | 57 | 8.65 | 5 | 87 | 79-92 | 4 |
| glacial: running | 14.5 | 8.3 | 11.9 | 30.3 | 41 | 22 | 68 | 20 | 29 | 61 | 7.29 | 6 | 75 | 65-85 | 6 |
| taigas | 4.0 | 4.0 | 5.7 | 25.7 | 14 | 13 | 47 | 20 | 7 | 22 | 2.23 | 6 | 34 | 20-52 | 9 |
| taigas: running | 4.5 | 4.1 | 5.6 | 26.5 | 16 | 14 | 48 | 20 | 8 | 21 | 2.36 | 7 | 32 | 21-52 | 9 |
| rocky coastal | 2.5 | 3.7 | 4.7 | 19.0 | 12 | 18 | 52 | 20 | 9 | 25 | 2.60 | 5 | 35 | 23-52 | 8 |
| rocky coastal: running | 2.4 | 3.9 | 4.7 | 19.4 | 12 | 17 | 54 | 20 | 8 | 24 | 2.45 | 5 | 33 | 21-53 | 9 |
| mistward_castle: first hall | 3.5 | 3.8 | 5.4 | 19.8 | 16 | 16 | 49 | 16 | 10 | 24 | 2.53 | 6 | 32 | 21-49 | 8 |
| heaven_fortress: first hall | 2.3 | 2.9 | 4.3 | 20.0 | 11 | 11 | 46 | 16 | 8 | 16 | 1.90 | 6 | 24 | 14-41 | 7 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 1.52 | 0.24 | 0.69 | 0.17 | 0.05 | 0.00 | 0.08 | 0.08 | 0.22 | 0.00 | 0.00 | 0.17 |
| Brokenspire: square, midnight | 0.96 | 0.22 | 0.34 | 0.02 | 0.02 | 0.00 | 0.01 | 0.08 | 0.17 | 0.00 | 0.00 | 0.07 |
| Brokenspire: street, noon | 1.24 | 0.25 | 0.25 | 0.11 | 0.10 | 0.00 | 0.05 | 0.06 | 0.22 | 0.00 | 0.00 | 0.25 |
| Brokenspire: street, midnight | 0.78 | 0.24 | 0.09 | 0.01 | 0.03 | 0.00 | 0.01 | 0.05 | 0.06 | 0.00 | 0.00 | 0.06 |
| Brokenspire: inside a home, noon | 0.90 | 0.23 | 0.15 | 0.08 | 0.07 | 0.00 | 0.01 | 0.04 | 0.22 | 0.00 | 0.00 | 0.12 |
| Ashenreach: square, noon | 1.48 | 0.21 | 0.68 | 0.21 | 0.04 | 0.00 | 0.06 | 0.09 | 0.27 | 0.00 | 0.00 | 0.13 |
| Ashenreach: square, midnight | 0.92 | 0.20 | 0.33 | 0.04 | 0.01 | 0.00 | 0.01 | 0.09 | 0.16 | 0.00 | 0.00 | 0.01 |
| Ashenreach: street, noon | 1.09 | 0.27 | 0.19 | 0.14 | 0.05 | 0.00 | 0.01 | 0.04 | 0.14 | 0.00 | 0.00 | 0.12 |
| Ashenreach: street, midnight | 0.75 | 0.27 | 0.04 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.07 | 0.00 | 0.00 | 0.02 |
| Ashenreach: inside a home, noon | 1.21 | 0.22 | 0.48 | 0.10 | 0.03 | 0.00 | 0.05 | 0.08 | 0.34 | 0.00 | 0.00 | 0.08 |
| Graymourne: square, noon | 1.49 | 0.20 | 0.66 | 0.17 | 0.05 | 0.00 | 0.07 | 0.12 | 0.26 | 0.00 | 0.00 | 0.15 |
| Graymourne: square, midnight | 1.13 | 0.22 | 0.39 | 0.03 | 0.02 | 0.00 | 0.03 | 0.12 | 0.25 | 0.00 | 0.00 | 0.07 |
| Graymourne: street, noon | 1.16 | 0.28 | 0.12 | 0.06 | 0.07 | 0.00 | 0.01 | 0.05 | 0.14 | 0.00 | 0.00 | 0.13 |
| Graymourne: street, midnight | 0.87 | 0.27 | 0.05 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.05 | 0.00 | 0.00 | 0.04 |
| Graymourne: inside a home, noon | 1.55 | 0.27 | 0.53 | 0.07 | 0.04 | 0.00 | 0.07 | 0.11 | 0.35 | 0.00 | 0.00 | 0.10 |
| Vel Morrath: square, noon | 1.29 | 0.18 | 0.54 | 0.07 | 0.04 | 0.00 | 0.05 | 0.09 | 0.38 | 0.00 | 0.00 | 0.15 |
| Vel Morrath: square, midnight | 0.94 | 0.22 | 0.29 | 0.02 | 0.02 | 0.00 | 0.01 | 0.08 | 0.26 | 0.00 | 0.00 | 0.05 |
| Vel Morrath: street, noon | 1.11 | 0.24 | 0.17 | 0.13 | 0.04 | 0.00 | 0.02 | 0.04 | 0.14 | 0.00 | 0.00 | 0.13 |
| Vel Morrath: street, midnight | 0.98 | 0.24 | 0.10 | 0.02 | 0.04 | 0.00 | 0.01 | 0.05 | 0.10 | 0.00 | 0.00 | 0.13 |
| Vel Morrath: inside a home, noon | 1.13 | 0.23 | 0.25 | 0.09 | 0.03 | 0.00 | 0.04 | 0.07 | 0.36 | 0.00 | 0.00 | 0.10 |
| Kethrys Spire: square, noon | 1.32 | 0.21 | 0.50 | 0.14 | 0.04 | 0.00 | 0.11 | 0.09 | 0.39 | 0.00 | 0.00 | 0.17 |
| Kethrys Spire: square, midnight | 0.86 | 0.21 | 0.26 | 0.02 | 0.02 | 0.00 | 0.03 | 0.09 | 0.60 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: street, noon | 1.07 | 0.27 | 0.11 | 0.07 | 0.05 | 0.00 | 0.01 | 0.04 | 0.23 | 0.00 | 0.00 | 0.15 |
| Kethrys Spire: street, midnight | 0.78 | 0.26 | 0.06 | 0.02 | 0.03 | 0.00 | 0.00 | 0.04 | 0.09 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.12 | 0.21 | 0.29 | 0.11 | 0.03 | 0.00 | 0.05 | 0.06 | 0.21 | 0.00 | 0.00 | 0.09 |
| Heaven: square, noon | 1.80 | 0.76 | 0.43 | 0.04 | 0.03 | 0.00 | 0.04 | 0.07 | 0.46 | 0.18 | 0.00 | 0.12 |
| Heaven: square, midnight | 1.24 | 0.58 | 0.20 | 0.01 | 0.01 | 0.00 | 0.01 | 0.06 | 0.18 | 0.45 | 0.00 | 0.01 |
| Heaven: street, noon | 1.43 | 0.49 | 0.13 | 0.06 | 0.07 | 0.00 | 0.04 | 0.05 | 0.29 | 0.18 | 0.00 | 0.10 |
| Heaven: street, midnight | 0.92 | 0.43 | 0.04 | 0.01 | 0.03 | 0.00 | 0.00 | 0.03 | 0.14 | 0.46 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.41 | 0.51 | 0.28 | 0.03 | 0.03 | 0.00 | 0.03 | 0.07 | 0.25 | 0.17 | 0.00 | 0.07 |
| grasslands | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.37 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.20 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.19 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.34 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.51 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.36 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.48 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.28 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.16 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.13 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.43 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.18 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.31 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.31 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.30 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.18 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.20 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.29 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.23 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.28 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.20 | 0.07 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.24 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.32 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.44 | 0.26 | 0.53 | 0.12 | 0.04 | 0.00 | 0.05 | 0.10 | 0.42 | 0.00 | 0.00 | 0.09 |
| glacial: running | 1.61 | 0.24 | 0.65 | 0.17 | 0.04 | 0.00 | 0.08 | 0.10 | 0.45 | 0.00 | 0.00 | 0.15 |
| taigas | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.30 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.05 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 28.9 | - | - | - | - | - | - | - | - | - | - | - | 1511 | 7761 | 103 / 743 |
| Brokenspire: square, midnight | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 1889 | 5999 | 82 / 739 |
| Brokenspire: street, noon | 27.8 | - | - | - | - | - | - | - | - | - | - | - | 2220 | 10200 | 136 / 777 |
| Brokenspire: street, midnight | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 2250 | 7382 | 101 / 767 |
| Brokenspire: inside a home, noon | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 772 | 1336 | 130 / 771 |
| Ashenreach: square, noon | 28.5 | - | - | - | - | - | - | - | - | - | - | - | 1240 | 5367 | 108 / 755 |
| Ashenreach: square, midnight | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 1453 | 3767 | 88 / 766 |
| Ashenreach: street, noon | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 914 | 3510 | 38 / 775 |
| Ashenreach: street, midnight | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 1146 | 3719 | 28 / 779 |
| Ashenreach: inside a home, noon | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 969 | 1305 | 71 / 787 |
| Graymourne: square, noon | 29.2 | - | - | - | - | - | - | - | - | - | - | - | 1453 | 7090 | 122 / 652 |
| Graymourne: square, midnight | 27.7 | - | - | - | - | - | - | - | - | - | - | - | 1688 | 6617 | 96 / 662 |
| Graymourne: street, noon | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 866 | 5053 | 21 / 675 |
| Graymourne: street, midnight | 22.0 | - | - | - | - | - | - | - | - | - | - | - | 1146 | 1723 | 8 / 668 |
| Graymourne: inside a home, noon | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 859 | 2017 | 43 / 678 |
| Vel Morrath: square, noon | 28.8 | - | - | - | - | - | - | - | - | - | - | - | 1402 | 6591 | 169 / 808 |
| Vel Morrath: square, midnight | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 1753 | 5659 | 119 / 814 |
| Vel Morrath: street, noon | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 921 | 3778 | 29 / 819 |
| Vel Morrath: street, midnight | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 2049 | 5991 | 88 / 817 |
| Vel Morrath: inside a home, noon | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 1207 | 1457 | 40 / 818 |
| Kethrys Spire: square, noon | 32.2 | - | - | - | - | - | - | - | - | - | - | - | - | - | - / - |
| Kethrys Spire: square, midnight | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 2269 | 3921 | 78 / 804 |
| Kethrys Spire: street, noon | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 954 | 4431 | 36 / 811 |
| Kethrys Spire: street, midnight | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 1334 | 4291 | 34 / 808 |
| Kethrys Spire: inside a home, noon | 22.8 | - | - | - | - | - | - | - | - | - | - | - | 875 | 1197 | 35 / 815 |
| Heaven: square, noon | 26.8 | - | - | - | - | - | - | - | - | - | - | - | 2032 | 4659 | 75 / 556 |
| Heaven: square, midnight | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 1906 | 2839 | 42 / 532 |
| Heaven: street, noon | 27.6 | - | - | - | - | - | - | - | - | - | - | - | 2901 | 8772 | 110 / 557 |
| Heaven: street, midnight | 22.5 | - | - | - | - | - | - | - | - | - | - | - | 1799 | 3403 | 32 / 535 |
| Heaven: inside a home, noon | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 1512 | 1532 | 41 / 558 |
| grasslands | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 684 | 678 | 2 / 274 |
| grasslands: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 715 | 602 | 1 / 299 |
| meadows | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 734 | 1216 | 24 / 248 |
| meadows: running | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 697 | 1181 | 18 / 248 |
| farms | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 802 | 1620 | 22 / 265 |
| farms: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 753 | 1464 | 21 / 265 |
| savannahs | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 700 | 1128 | 9 / 188 |
| savannahs: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 669 | 1031 | 8 / 188 |
| hills | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 638 | 1341 | 11 / 197 |
| hills: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 592 | 772 | 4 / 197 |
| mountains | 20.8 | - | - | - | - | - | - | - | - | - | - | - | 391 | 435 | 1 / 97 |
| mountains: running | 21.4 | - | - | - | - | - | - | - | - | - | - | - | 394 | 547 | 1 / 97 |
| tundras | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 791 | 5166 | 31 / 201 |
| tundras: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 860 | 4961 | 33 / 215 |
| plains | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 882 | 1298 | 33 / 409 |
| plains: running | 21.1 | - | - | - | - | - | - | - | - | - | - | - | 772 | 488 | 12 / 409 |
| pine forests | 25.5 | - | - | - | - | - | - | - | - | - | - | - | 702 | 501 | 5 / 282 |
| pine forests: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 660 | 514 | 5 / 282 |
| temperate autumn forests | 23.3 | - | - | - | - | - | - | - | - | - | - | - | 559 | 604 | 3 / 244 |
| temperate autumn forests: running | 23.1 | - | - | - | - | - | - | - | - | - | - | - | 692 | 540 | 2 / 299 |
| marshes | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 787 | 1018 | 1 / 154 |
| marshes: running | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 805 | 824 | 1 / 160 |
| wetlands | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 732 | 898 | 4 / 226 |
| wetlands: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 702 | 824 | 4 / 226 |
| mountains and peaks | 21.2 | - | - | - | - | - | - | - | - | - | - | - | 456 | 1051 | 3 / 98 |
| mountains and peaks: running | 21.0 | - | - | - | - | - | - | - | - | - | - | - | 389 | 671 | 3 / 98 |
| volcanoes | 18.0 | - | - | - | - | - | - | - | - | - | - | - | 581 | 759 | 9 / 658 |
| volcanoes: running | 18.6 | - | - | - | - | - | - | - | - | - | - | - | 607 | 721 | 11 / 668 |
| coastal regions | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 760 | 3010 | 37 / 130 |
| coastal regions: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 726 | 3128 | 38 / 130 |
| arctic regions | 24.0 | - | - | - | - | - | - | - | - | - | - | - | 572 | 890 | 1 / 174 |
| arctic regions: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 598 | 2588 | 5 / 174 |
| canyons | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 892 | 1600 | 30 / 428 |
| canyons: running | 22.9 | - | - | - | - | - | - | - | - | - | - | - | 860 | 1353 | 27 / 428 |
| mesas | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 713 | 1069 | 15 / 361 |
| mesas: running | 22.9 | - | - | - | - | - | - | - | - | - | - | - | 653 | 956 | 14 / 389 |
| canyon networks | 18.5 | - | - | - | - | - | - | - | - | - | - | - | 569 | 437 | 1 / 277 |
| cold steppes | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 628 | 684 | 1 / 194 |
| cold steppes: running | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 681 | 1436 | 10 / 194 |
| highland moorland | 23.0 | - | - | - | - | - | - | - | - | - | - | - | 695 | 1725 | 6 / 233 |
| highland moorland: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 682 | 1540 | 6 / 244 |
| boreal pine forest | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 663 | 533 | 2 / 299 |
| boreal pine forest: running | 26.6 | - | - | - | - | - | - | - | - | - | - | - | 658 | 663 | 4 / 299 |
| temperate aspen | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 631 | 672 | 14 / 234 |
| temperate aspen: running | 23.7 | - | - | - | - | - | - | - | - | - | - | - | 606 | 673 | 13 / 234 |
| volcanic tundra | 23.9 | - | - | - | - | - | - | - | - | - | - | - | 829 | 4377 | 26 / 280 |
| volcanic tundra: running | 23.4 | - | - | - | - | - | - | - | - | - | - | - | 696 | 3123 | 18 / 280 |
| burned plain | 22.3 | - | - | - | - | - | - | - | - | - | - | - | 650 | 907 | 3 / 210 |
| burned plain: running | 22.6 | - | - | - | - | - | - | - | - | - | - | - | 617 | 832 | 6 / 210 |
| geothermal caldera | 25.1 | - | - | - | - | - | - | - | - | - | - | - | 770 | 6051 | 19 / 287 |
| geothermal caldera: running | 26.2 | - | - | - | - | - | - | - | - | - | - | - | 844 | 7523 | 24 / 302 |
| glacial | 31.3 | - | - | - | - | - | - | - | - | - | - | - | 1570 | 6878 | 146 / 753 |
| glacial: running | 30.3 | - | - | - | - | - | - | - | - | - | - | - | 2041 | 7206 | 132 / 794 |
| taigas | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 612 | 1315 | 7 / 184 |
| taigas: running | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 625 | 1300 | 7 / 204 |
| rocky coastal | 19.0 | - | - | - | - | - | - | - | - | - | - | - | 450 | 1099 | 7 / 204 |
| rocky coastal: running | 19.4 | - | - | - | - | - | - | - | - | - | - | - | 439 | 1061 | 7 / 204 |
| mistward_castle: first hall | 19.8 | - | - | - | - | - | - | - | - | - | - | - | 376 | 112 | 2 / 31 |
| heaven_fortress: first hall | 20.0 | - | - | - | - | - | - | - | - | - | - | - | 241 | 99 | 2 / 31 |

No passes: unavailable in a Shipping build (WITH_PROFILEGPU 0: a Development package has them).

### 3840x2160 (Development, crowd Medium)

Measured 2026-12-12 14:29 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST27_after_dev_3840x2160.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.0 | 39.6 | 81.1 | 25.7 | 34.1 | 16.3 | 31.3 | 436 | 0.0, -0.1 | farms | +18 % |
| Brokenspire: square, midnight | 36.0 | 30.9 | 33.7 | 20.1 | 27.7 | 14.5 | 25.7 | 541 | 0.0, -0.1 | farms | +9 % |
| Brokenspire: street, noon | 31.1 | 34.8 | 35.7 | 22.5 | 32.2 | 11.6 | 30.7 | 466 | 0.0, -0.2 | farms | +14 % |
| Brokenspire: street, midnight | 36.6 | 29.1 | 29.9 | 18.4 | 27.3 | 9.9 | 26.0 | 549 | 0.0, -0.2 | farms | +9 % |
| Brokenspire: inside a home, noon | 34.3 | 34.4 | 38.0 | 22.1 | 28.6 | 12.3 | 25.1 | 515 | 0.0, -0.0 | farms | +8 % |
| Ashenreach: square, noon | 27.7 | 41.9 | 45.2 | 27.7 | 35.3 | 19.6 | 33.6 | 416 | 35.0, -0.1 | burned plain | +7 % |
| Ashenreach: square, midnight | 34.6 | 33.2 | 35.4 | 19.6 | 28.9 | 14.4 | 27.3 | 519 | 35.0, -0.1 | burned plain | +5 % |
| Ashenreach: street, noon | 36.5 | 30.4 | 32.0 | 17.7 | 27.3 | 11.7 | 25.9 | 548 | 35.0, -0.2 | burned plain | +13 % |
| Ashenreach: street, midnight | 39.5 | 27.5 | 28.4 | 15.2 | 25.3 | 11.1 | 24.0 | 592 | 35.0, -0.2 | burned plain | +7 % |
| Ashenreach: inside a home, noon | 36.2 | 30.9 | 34.3 | 22.6 | 25.7 | 14.2 | 24.4 | 543 | 35.0, -0.1 | burned plain | +6 % |
| Graymourne: square, noon | 29.5 | 37.7 | 40.6 | 21.6 | 33.8 | 16.4 | 32.3 | 443 | 99.0, -0.0 | coastal regions | +10 % |
| Graymourne: square, midnight | 31.4 | 36.0 | 39.1 | 22.5 | 31.9 | 15.6 | 30.3 | 471 | 99.0, -0.0 | coastal regions | +5 % |
| Graymourne: street, noon | 35.6 | 31.2 | 33.4 | 19.4 | 28.0 | 11.0 | 26.3 | 534 | 98.9, -0.0 | coastal regions | +10 % |
| Graymourne: street, midnight | 40.4 | 26.8 | 27.8 | 13.2 | 24.8 | 9.7 | 23.2 | 606 | 98.9, -0.0 | coastal regions | +6 % |
| Graymourne: inside a home, noon | 34.7 | 33.2 | 36.4 | 21.1 | 28.5 | 12.9 | 26.8 | 521 | 99.0, -0.0 | coastal regions | +9 % |
| Vel Morrath: square, noon | 29.2 | 38.0 | 40.2 | 22.1 | 34.3 | 17.9 | 32.6 | 438 | 27.5, 37.6 | mountains | +10 % |
| Vel Morrath: square, midnight | 34.3 | 32.0 | 34.5 | 16.3 | 29.1 | 13.4 | 27.4 | 516 | 27.5, 37.6 | mountains | +2 % |
| Vel Morrath: street, noon | 32.5 | 34.8 | 38.7 | 22.6 | 30.6 | 12.5 | 28.8 | 488 | 27.5, 37.7 | mountains | +8 % |
| Vel Morrath: street, midnight | 37.6 | 29.6 | 35.6 | 19.4 | 26.5 | 11.3 | 24.8 | 564 | 27.5, 37.7 | mountains | +4 % |
| Vel Morrath: inside a home, noon | 36.6 | 30.9 | 33.3 | 18.3 | 27.0 | 13.6 | 25.4 | 550 | 27.5, 37.6 | mountains | +14 % |
| Kethrys Spire: square, noon | 24.2 | 47.4 | 87.8 | 33.1 | 40.5 | 21.4 | 35.5 | 363 | 76.3, -35.0 | glacial | +2 % |
| Kethrys Spire: square, midnight | 30.7 | 36.5 | 39.2 | 25.3 | 32.5 | 16.2 | 28.8 | 461 | 76.3, -35.0 | glacial | +0 % |
| Kethrys Spire: street, noon | 33.2 | 34.0 | 38.0 | 22.9 | 28.9 | 12.7 | 27.0 | 498 | 76.3, -35.1 | glacial | - |
| Kethrys Spire: street, midnight | 38.7 | 28.0 | 29.3 | 17.1 | 25.8 | 11.1 | 24.4 | 581 | 76.3, -35.1 | glacial | +3 % |
| Kethrys Spire: inside a home, noon | 34.4 | 32.8 | 36.3 | 22.4 | 28.7 | 12.6 | 24.6 | 516 | 76.3, -35.0 | glacial | +1 % |
| Heaven: square, noon | 30.4 | 36.8 | 38.6 | 15.1 | 32.8 | 13.9 | 31.1 | 457 | 57.1, -55.5 | volcanoes | +15 % |
| Heaven: square, midnight | 40.3 | 27.7 | 30.0 | 11.1 | 24.8 | 9.6 | 23.0 | 605 | 57.1, -55.5 | volcanoes | +14 % |
| Heaven: street, noon | 35.4 | 31.2 | 32.5 | 18.4 | 28.2 | 11.5 | 26.4 | 532 | 57.1, -55.6 | volcanoes | +7 % |
| Heaven: street, midnight | 39.9 | 27.5 | 29.1 | 16.6 | 25.0 | 10.8 | 23.1 | 599 | 57.1, -55.6 | volcanoes | +7 % |
| Heaven: inside a home, noon | 40.9 | 27.4 | 28.3 | 14.2 | 24.4 | 11.0 | 22.6 | 614 | 57.1, -55.5 | volcanoes | +14 % |
| grasslands | 35.8 | 29.8 | 31.1 | 7.0 | 27.9 | 7.7 | 26.8 | 537 | 4.5, -0.4 | grasslands | +2 % |
| grasslands: running | 35.4 | 30.1 | 31.0 | 7.3 | 28.2 | 7.4 | 27.1 | 1061 | 4.4, -0.3 (105 m run) | grasslands | +1 % |
| meadows | 35.7 | 29.8 | 30.8 | 6.4 | 28.0 | 7.0 | 26.7 | 536 | 6.4, 5.9 | meadows | +1 % |
| meadows: running | 38.9 | 28.2 | 29.2 | 6.1 | 25.7 | 6.7 | 24.4 | 1168 | 6.4, 6.0 (104 m run) | meadows | +1 % |
| farms | 36.2 | 29.4 | 30.8 | 7.8 | 27.6 | 7.5 | 26.4 | 544 | 1.5, -1.2 | farms | +1 % |
| farms: running | 35.2 | 30.5 | 31.5 | 7.8 | 28.4 | 7.5 | 27.2 | 1057 | 1.6, -1.1 (104 m run) | farms | +1 % |
| savannahs | 37.6 | 28.4 | 29.0 | 6.5 | 26.6 | 7.1 | 25.5 | 564 | -6.8, -17.3 | savannahs | +0 % |
| savannahs: running | 37.1 | 29.6 | 30.7 | 6.5 | 26.9 | 7.1 | 25.7 | 1114 | -6.6, -17.3 (105 m run) | savannahs | -1 % |
| hills | 36.2 | 29.5 | 30.8 | 6.3 | 27.6 | 6.5 | 26.5 | 544 | -9.7, 5.3 | hills | +0 % |
| hills: running | 37.9 | 29.3 | 30.5 | 6.5 | 26.4 | 6.7 | 25.3 | 1137 | -9.7, 5.2 (73 m run) | hills | +0 % |
| mountains | 43.0 | 25.0 | 26.1 | 3.7 | 23.3 | 6.1 | 22.1 | 645 | 10.5, 0.4 | mountains | +0 % |
| mountains: running | 40.4 | 27.1 | 28.1 | 3.5 | 24.8 | 6.0 | 23.6 | 1212 | 10.5, 0.5 (104 m run) | mountains | +0 % |
| tundras | 34.3 | 31.3 | 32.2 | 14.0 | 29.2 | 8.5 | 27.9 | 515 | 59.3, -10.2 | tundras | +1 % |
| tundras: running | 34.1 | 31.6 | 32.7 | 15.2 | 29.2 | 8.8 | 28.0 | 1023 | 59.4, -10.2 (106 m run) | tundras | +2 % |
| plains | 36.2 | 29.5 | 30.6 | 10.1 | 27.6 | 8.3 | 26.4 | 543 | 0.7, -8.0 | plains | +1 % |
| plains: running | 38.9 | 29.3 | 30.6 | 10.1 | 25.7 | 8.7 | 24.5 | 1166 | 0.7, -7.9 (73 m run) | plains | +1 % |
| pine forests | 36.0 | 29.7 | 30.8 | 7.2 | 27.8 | 7.2 | 26.6 | 540 | 31.2, -16.9 | pine forests | +1 % |
| pine forests: running | 35.0 | 30.8 | 31.8 | 7.0 | 28.6 | 7.3 | 27.4 | 1051 | 31.3, -17.0 (106 m run) | pine forests | +1 % |
| temperate autumn forests | 37.8 | 29.3 | 30.2 | 7.0 | 26.4 | 7.4 | 24.9 | 568 | 13.3, -38.6 | temperate autumn forests | +19 % |
| temperate autumn forests: running | 38.0 | 29.5 | 31.4 | 8.2 | 26.1 | 7.8 | 24.9 | 1140 | 13.3, -38.6 (106 m run) | temperate autumn forests | +19 % |
| marshes | 37.2 | 28.7 | 29.6 | 6.1 | 26.9 | 6.6 | 25.7 | 558 | 24.6, 13.0 | marshes | +1 % |
| marshes: running | 37.3 | 28.8 | 29.9 | 6.4 | 26.8 | 6.8 | 25.6 | 1121 | 24.7, 13.0 (90 m run) | marshes | +1 % |
| wetlands | 32.7 | 32.5 | 33.5 | 7.3 | 30.6 | 6.9 | 29.4 | 490 | 20.7, 18.4 | wetlands | +0 % |
| wetlands: running | 35.8 | 31.8 | 33.2 | 6.8 | 27.9 | 6.8 | 26.7 | 1076 | 20.7, 18.5 (90 m run) | wetlands | +0 % |
| mountains and peaks | 42.3 | 25.5 | 26.4 | 3.1 | 23.6 | 6.0 | 22.5 | 636 | -15.1, -17.9 | mountains and peaks | +1 % |
| mountains and peaks: running | 42.6 | 25.5 | 26.5 | 3.5 | 23.4 | 6.0 | 22.2 | 1279 | -15.1, -17.8 (71 m run) | mountains and peaks | +1 % |
| volcanoes | 18.0 | 60.2 | 62.6 | 55.5 | 50.0 | 11.8 | 19.2 | 300 | 61.6, -55.5 | volcanoes | +5 % |
| volcanoes: running | 17.4 | 64.0 | 73.2 | 57.2 | 50.8 | 12.5 | 20.1 | 522 | 61.5, -55.4 (106 m run) | volcanoes | +7 % |
| coastal regions | 35.4 | 30.1 | 31.1 | 5.7 | 28.2 | 6.7 | 27.0 | 531 | -30.8, -1.3 | coastal regions | +0 % |
| coastal regions: running | 36.2 | 29.7 | 31.1 | 5.4 | 27.6 | 6.5 | 26.4 | 1088 | -30.7, -1.2 (106 m run) | coastal regions | +0 % |
| arctic regions | 39.7 | 26.8 | 27.5 | 5.1 | 25.2 | 7.0 | 24.0 | 596 | 84.0, 19.0 | arctic regions | +1 % |
| arctic regions: running | 38.8 | 27.5 | 28.6 | 5.1 | 25.8 | 7.0 | 24.5 | 1164 | 83.9, 19.1 (105 m run) | arctic regions | +1 % |
| canyons | 39.7 | 26.9 | 28.2 | 7.9 | 25.2 | 7.6 | 24.0 | 596 | -8.0, -8.7 | canyons | +1 % |
| canyons: running | 39.5 | 27.4 | 28.8 | 7.8 | 25.3 | 7.3 | 24.1 | 1185 | -8.1, -8.8 (106 m run) | canyons | +1 % |
| mesas | 39.3 | 27.5 | 28.8 | 7.4 | 25.4 | 7.2 | 24.2 | 591 | -16.4, 4.6 | mesas | +1 % |
| mesas: running | 38.7 | 28.2 | 29.3 | 8.3 | 25.8 | 7.6 | 24.6 | 1162 | -16.3, 4.6 (104 m run) | mesas | +1 % |
| canyon networks | 46.7 | 23.2 | 24.6 | 6.2 | 21.4 | 6.7 | 20.2 | 701 | -13.0, -2.9 | canyon networks | +1 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes: running | 37.9 | 28.6 | 30.0 | 6.1 | 26.4 | 7.0 | 25.2 | 1137 | 39.9, 34.7 (106 m run) | cold steppes | +1 % |
| highland moorland | 39.1 | 27.5 | 29.2 | 8.3 | 25.6 | 7.8 | 24.3 | 587 | 26.6, 19.2 | highland moorland | +1 % |
| highland moorland: running | 38.3 | 28.0 | 29.0 | 8.6 | 26.0 | 7.6 | 24.8 | 1150 | 26.7, 19.3 (105 m run) | highland moorland | +1 % |
| boreal pine forest | 34.8 | 30.2 | 31.0 | 11.9 | 28.7 | 7.7 | 27.4 | 523 | 52.6, -23.5 | boreal pine forest | +1 % |
| boreal pine forest: running | 34.3 | 31.1 | 32.1 | 12.1 | 29.1 | 7.6 | 27.9 | 1029 | 52.5, -23.5 (105 m run) | boreal pine forest | +1 % |
| temperate aspen | 39.1 | 27.9 | 29.5 | 7.0 | 25.6 | 7.1 | 24.3 | 587 | 31.2, -10.3 | temperate aspen | +1 % |
| temperate aspen: running | 38.8 | 28.4 | 29.6 | 6.9 | 25.8 | 7.2 | 24.6 | 1163 | 31.3, -10.2 (105 m run) | temperate aspen | +1 % |
| volcanic tundra | 37.3 | 28.8 | 29.6 | 15.0 | 26.8 | 9.2 | 25.3 | 561 | 61.5, -0.8 | volcanic tundra | +1 % |
| volcanic tundra: running | 38.0 | 28.5 | 30.0 | 14.2 | 26.3 | 9.0 | 24.9 | 1139 | 61.6, -0.8 (105 m run) | volcanic tundra | +1 % |
| burned plain | 39.0 | 27.5 | 28.3 | 6.2 | 25.7 | 7.3 | 24.5 | 585 | 37.5, 0.0 | burned plain | +1 % |
| burned plain: running | 38.9 | 27.8 | 28.9 | 6.1 | 25.7 | 7.2 | 24.6 | 1167 | 37.5, 0.1 (106 m run) | burned plain | +1 % |
| geothermal caldera | 35.8 | 29.9 | 30.7 | 7.8 | 27.9 | 8.2 | 26.7 | 537 | 27.8, -43.8 | geothermal caldera | +1 % |
| geothermal caldera: running | 34.7 | 31.7 | 33.0 | 8.3 | 28.8 | 8.3 | 27.4 | 1041 | 27.9, -43.8 (105 m run) | geothermal caldera | +1 % |
| glacial | 25.6 | 46.7 | 85.7 | 30.3 | 38.6 | 19.7 | 35.4 | 385 | 76.3, -35.0 | glacial | +5 % |
| glacial: running | 27.3 | 44.3 | 48.2 | 29.6 | 36.2 | 18.6 | 33.4 | 819 | 76.3, -35.1 (23 m run) | glacial | +8 % |
| taigas | 36.2 | 29.6 | 30.1 | 6.4 | 27.6 | 6.7 | 26.4 | 544 | 67.6, 20.8 | taigas | +1 % |
| taigas: running | 35.1 | 31.1 | 33.1 | 7.2 | 28.5 | 7.1 | 27.3 | 1053 | 67.7, 20.9 (105 m run) | taigas | +1 % |
| rocky coastal | 47.0 | 22.9 | 24.3 | 3.9 | 21.3 | 6.2 | 20.1 | 705 | -22.9, -13.1 | rocky coastal | +1 % |
| rocky coastal: running | 46.0 | 23.5 | 24.7 | 3.9 | 21.7 | 6.2 | 20.5 | 1382 | -22.8, -13.1 (105 m run) | rocky coastal | +0 % |
| mistward_castle: first hall | 45.6 | 23.1 | 23.8 | 7.6 | 21.9 | 7.3 | 20.9 | 684 | 0.0, 0.0 | - | +1 % |
| heaven_fortress: first hall | 45.5 | 23.3 | 24.8 | 4.2 | 22.0 | 6.5 | 21.0 | 683 | 0.0, 0.0 | - | +0 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.7 | 34.1 | 16.3 | 31.3 | 49 | 39 | 87 | 16 | 36 | 67 | 7.94 | 6 | 80 | 72-91 | 6 |
| Brokenspire: square, midnight | 20.1 | 27.7 | 14.5 | 25.7 | 50 | 42 | 92 | 16 | 35 | 66 | 9.01 | 6 | 93 | 89-97 | 3 |
| Brokenspire: street, noon | 22.5 | 32.2 | 11.6 | 30.7 | 44 | 32 | 66 | 16 | 38 | 66 | 7.63 | 6 | 74 | 63-88 | 7 |
| Brokenspire: street, midnight | 18.4 | 27.3 | 9.9 | 26.0 | 45 | 31 | 75 | 17 | 31 | 59 | 6.91 | 7 | 70 | 59-88 | 8 |
| Brokenspire: inside a home, noon | 22.1 | 28.6 | 12.3 | 25.1 | 47 | 45 | 89 | 17 | 37 | 72 | 8.21 | 6 | 87 | 81-95 | 4 |
| Ashenreach: square, noon | 27.7 | 35.3 | 19.6 | 33.6 | 54 | 38 | 89 | 17 | 36 | 69 | 7.95 | 7 | 82 | 75-91 | 5 |
| Ashenreach: square, midnight | 19.6 | 28.9 | 14.4 | 27.3 | 52 | 34 | 86 | 17 | 32 | 61 | 7.64 | 7 | 75 | 65-88 | 7 |
| Ashenreach: street, noon | 17.7 | 27.3 | 11.7 | 25.9 | 53 | 41 | 88 | 17 | 33 | 66 | 7.53 | 7 | 78 | 70-90 | 6 |
| Ashenreach: street, midnight | 15.2 | 25.3 | 11.1 | 24.0 | 51 | 36 | 86 | 17 | 32 | 63 | 7.23 | 7 | 76 | 70-89 | 6 |
| Ashenreach: inside a home, noon | 22.6 | 25.7 | 14.2 | 24.4 | 61 | 50 | 90 | 17 | 38 | 74 | 8.44 | 7 | 82 | 74-91 | 5 |
| Graymourne: square, noon | 21.6 | 33.8 | 16.4 | 32.3 | 44 | 33 | 91 | 17 | 33 | 63 | 7.31 | 6 | 71 | 60-88 | 8 |
| Graymourne: square, midnight | 22.5 | 31.9 | 15.6 | 30.3 | 43 | 34 | 81 | 17 | 35 | 65 | 7.61 | 6 | 80 | 74-91 | 5 |
| Graymourne: street, noon | 19.4 | 28.0 | 11.0 | 26.3 | 43 | 38 | 86 | 17 | 35 | 66 | 7.59 | 6 | 79 | 69-92 | 6 |
| Graymourne: street, midnight | 13.2 | 24.8 | 9.7 | 23.2 | 42 | 34 | 83 | 17 | 27 | 50 | 6.33 | 7 | 65 | 58-87 | 8 |
| Graymourne: inside a home, noon | 21.1 | 28.5 | 12.9 | 26.8 | 50 | 42 | 89 | 17 | 36 | 68 | 7.95 | 6 | 80 | 73-90 | 5 |
| Vel Morrath: square, noon | 22.1 | 34.3 | 17.9 | 32.6 | 46 | 36 | 89 | 17 | 27 | 56 | 6.41 | 7 | 70 | 62-86 | 7 |
| Vel Morrath: square, midnight | 16.3 | 29.1 | 13.4 | 27.4 | 41 | 33 | 82 | 17 | 26 | 53 | 6.15 | 7 | 65 | 55-82 | 8 |
| Vel Morrath: street, noon | 22.6 | 30.6 | 12.5 | 28.8 | 47 | 39 | 76 | 17 | 37 | 68 | 7.97 | 6 | 78 | 67-88 | 6 |
| Vel Morrath: street, midnight | 19.4 | 26.5 | 11.3 | 24.8 | 49 | 40 | 85 | 17 | 35 | 68 | 7.77 | 6 | 84 | 77-92 | 5 |
| Vel Morrath: inside a home, noon | 18.3 | 27.0 | 13.6 | 25.4 | 52 | 46 | 90 | 17 | 32 | 65 | 7.35 | 7 | 82 | 74-91 | 5 |
| Kethrys Spire: square, noon | 33.1 | 40.5 | 21.4 | 35.5 | 53 | 42 | 88 | 17 | 36 | 69 | 8.03 | 7 | 87 | 83-93 | 4 |
| Kethrys Spire: square, midnight | 25.3 | 32.5 | 16.2 | 28.8 | 51 | 43 | 82 | 17 | 36 | 70 | 7.90 | 6 | 89 | 84-95 | 4 |
| Kethrys Spire: street, noon | 22.9 | 28.9 | 12.7 | 27.0 | 55 | 49 | 79 | 17 | 39 | 76 | 8.47 | 6 | 87 | 81-94 | 4 |
| Kethrys Spire: street, midnight | 17.0 | 25.8 | 11.1 | 24.4 | 43 | 35 | 81 | 17 | 31 | 61 | 7.00 | 6 | 75 | 66-88 | 7 |
| Kethrys Spire: inside a home, noon | 22.4 | 28.7 | 12.6 | 24.6 | 56 | 47 | 83 | 17 | 36 | 69 | 7.94 | 7 | 86 | 82-92 | 4 |
| Heaven: square, noon | 15.1 | 32.8 | 13.9 | 31.1 | 36 | 33 | 80 | 18 | 21 | 45 | 5.58 | 6 | 60 | 50-80 | 9 |
| Heaven: square, midnight | 11.1 | 24.8 | 9.6 | 23.0 | 34 | 35 | 78 | 18 | 21 | 45 | 5.38 | 6 | 58 | 47-79 | 9 |
| Heaven: street, noon | 18.4 | 28.2 | 11.5 | 26.4 | 41 | 37 | 86 | 20 | 25 | 59 | 6.78 | 6 | 76 | 68-88 | 5 |
| Heaven: street, midnight | 16.6 | 25.0 | 10.8 | 23.1 | 44 | 34 | 82 | 20 | 25 | 56 | 6.59 | 7 | 69 | 60-86 | 7 |
| Heaven: inside a home, noon | 14.1 | 24.4 | 11.0 | 22.6 | 44 | 38 | 83 | 20 | 22 | 54 | 6.20 | 7 | 62 | 52-83 | 9 |
| grasslands | 7.0 | 28.0 | 7.7 | 26.8 | 22 | 27 | 61 | 20 | 10 | 28 | 3.18 | 7 | 39 | 29-61 | 10 |
| grasslands: running | 7.3 | 28.2 | 7.4 | 27.1 | 23 | 27 | 60 | 20 | 10 | 30 | 3.34 | 7 | 39 | 29-61 | 9 |
| meadows | 6.4 | 28.0 | 7.0 | 26.7 | 22 | 28 | 55 | 20 | 10 | 29 | 3.02 | 7 | 36 | 26-59 | 10 |
| meadows: running | 6.1 | 25.7 | 6.7 | 24.4 | 21 | 29 | 59 | 20 | 10 | 30 | 3.18 | 7 | 36 | 27-60 | 10 |
| farms | 7.8 | 27.6 | 7.5 | 26.4 | 27 | 27 | 62 | 20 | 10 | 30 | 3.22 | 8 | 37 | 25-63 | 11 |
| farms: running | 7.8 | 28.4 | 7.5 | 27.2 | 27 | 27 | 57 | 20 | 10 | 31 | 3.25 | 8 | 39 | 29-62 | 10 |
| savannahs | 6.5 | 26.6 | 7.1 | 25.5 | 22 | 26 | 58 | 20 | 8 | 26 | 2.70 | 8 | 32 | 22-57 | 10 |
| savannahs: running | 6.5 | 26.9 | 7.1 | 25.7 | 22 | 28 | 57 | 20 | 9 | 28 | 2.90 | 8 | 39 | 29-64 | 10 |
| hills | 6.3 | 27.6 | 6.5 | 26.5 | 21 | 26 | 51 | 20 | 9 | 24 | 2.73 | 8 | 31 | 21-55 | 10 |
| hills: running | 6.5 | 26.4 | 6.7 | 25.3 | 22 | 28 | 60 | 20 | 9 | 27 | 2.98 | 7 | 39 | 28-62 | 10 |
| mountains | 3.7 | 23.3 | 6.1 | 22.1 | 14 | 33 | 62 | 20 | 9 | 28 | 2.88 | 5 | 36 | 26-56 | 10 |
| mountains: running | 3.5 | 24.8 | 6.0 | 23.6 | 14 | 31 | 57 | 20 | 8 | 27 | 2.81 | 5 | 35 | 24-60 | 10 |
| tundras | 14.0 | 29.2 | 8.5 | 27.9 | 30 | 25 | 61 | 20 | 18 | 45 | 4.89 | 6 | 52 | 40-78 | 10 |
| tundras: running | 15.2 | 29.2 | 8.8 | 28.0 | 33 | 26 | 63 | 20 | 19 | 47 | 5.15 | 6 | 55 | 43-78 | 10 |
| plains | 10.1 | 27.6 | 8.3 | 26.5 | 33 | 29 | 61 | 20 | 10 | 33 | 3.34 | 10 | 40 | 29-64 | 10 |
| plains: running | 10.1 | 25.7 | 8.7 | 24.5 | 36 | 33 | 72 | 20 | 13 | 40 | 4.87 | 7 | 53 | 39-73 | 10 |
| pine forests | 7.2 | 27.8 | 7.2 | 26.6 | 24 | 30 | 64 | 20 | 9 | 27 | 2.97 | 8 | 39 | 29-65 | 11 |
| pine forests: running | 7.0 | 28.6 | 7.3 | 27.4 | 22 | 29 | 60 | 20 | 9 | 28 | 3.05 | 7 | 36 | 24-59 | 10 |
| temperate autumn forests | 7.0 | 26.4 | 7.4 | 24.9 | 23 | 31 | 63 | 20 | 11 | 31 | 3.37 | 7 | 40 | 29-64 | 10 |
| temperate autumn forests: running | 8.2 | 26.1 | 7.8 | 24.9 | 27 | 30 | 63 | 20 | 11 | 31 | 3.53 | 8 | 40 | 29-67 | 10 |
| marshes | 6.1 | 26.9 | 6.6 | 25.7 | 20 | 27 | 55 | 20 | 10 | 30 | 3.14 | 6 | 36 | 25-58 | 9 |
| marshes: running | 6.4 | 26.8 | 6.8 | 25.6 | 20 | 28 | 57 | 20 | 10 | 30 | 3.22 | 6 | 36 | 25-59 | 10 |
| wetlands | 7.3 | 30.6 | 6.9 | 29.4 | 20 | 26 | 55 | 20 | 9 | 26 | 2.82 | 7 | 36 | 26-58 | 9 |
| wetlands: running | 6.8 | 27.9 | 6.8 | 26.7 | 20 | 28 | 56 | 20 | 10 | 30 | 3.04 | 7 | 35 | 25-56 | 9 |
| mountains and peaks | 3.1 | 23.6 | 6.0 | 22.5 | 12 | 33 | 59 | 20 | 9 | 30 | 2.96 | 4 | 35 | 24-61 | 11 |
| mountains and peaks: running | 3.5 | 23.4 | 6.0 | 22.2 | 13 | 33 | 62 | 20 | 9 | 29 | 2.93 | 4 | 36 | 26-62 | 10 |
| volcanoes | 55.5 | 50.0 | 11.8 | 19.2 | 33 | 25 | 40 | 20 | 40 | 85 | 8.95 | 4 | 86 | 74-96 | 7 |
| volcanoes: running | 57.2 | 50.7 | 12.5 | 20.1 | 34 | 24 | 39 | 20 | 40 | 87 | 9.00 | 4 | 87 | 76-95 | 6 |
| coastal regions | 5.7 | 28.2 | 6.7 | 27.0 | 19 | 26 | 53 | 20 | 8 | 25 | 2.59 | 7 | 33 | 24-55 | 9 |
| coastal regions: running | 5.4 | 27.6 | 6.5 | 26.4 | 18 | 26 | 53 | 20 | 9 | 29 | 2.86 | 6 | 33 | 23-55 | 9 |
| arctic regions | 5.1 | 25.2 | 7.0 | 24.0 | 18 | 27 | 55 | 20 | 7 | 25 | 2.59 | 7 | 30 | 19-54 | 10 |
| arctic regions: running | 5.1 | 25.8 | 7.0 | 24.5 | 18 | 27 | 53 | 20 | 8 | 25 | 2.56 | 7 | 32 | 23-56 | 10 |
| canyons | 7.9 | 25.2 | 7.6 | 24.0 | 29 | 32 | 70 | 20 | 10 | 32 | 3.38 | 9 | 40 | 30-62 | 9 |
| canyons: running | 7.8 | 25.3 | 7.4 | 24.1 | 29 | 32 | 67 | 20 | 10 | 31 | 3.47 | 8 | 41 | 28-65 | 10 |
| mesas | 7.4 | 25.4 | 7.2 | 24.2 | 26 | 31 | 61 | 20 | 10 | 31 | 3.28 | 8 | 40 | 29-62 | 10 |
| mesas: running | 8.3 | 25.8 | 7.6 | 24.6 | 31 | 30 | 67 | 20 | 10 | 33 | 3.45 | 9 | 41 | 30-66 | 11 |
| canyon networks | 6.1 | 21.4 | 6.7 | 20.2 | 26 | 35 | 71 | 20 | 10 | 34 | 3.37 | 8 | 41 | 30-68 | 11 |
| cold steppes: running | 6.1 | 26.4 | 7.0 | 25.2 | 19 | 29 | 60 | 20 | 10 | 27 | 3.10 | 6 | 39 | 30-61 | 9 |
| highland moorland | 8.3 | 25.6 | 7.8 | 24.3 | 26 | 30 | 71 | 20 | 13 | 38 | 3.84 | 7 | 45 | 34-69 | 10 |
| highland moorland: running | 8.6 | 26.0 | 7.6 | 24.8 | 29 | 31 | 67 | 20 | 12 | 35 | 3.78 | 8 | 44 | 35-64 | 9 |
| boreal pine forest | 11.9 | 28.7 | 7.7 | 27.4 | 30 | 28 | 64 | 20 | 16 | 38 | 4.46 | 7 | 47 | 36-67 | 9 |
| boreal pine forest: running | 12.1 | 29.1 | 7.6 | 27.9 | 30 | 27 | 63 | 20 | 16 | 40 | 4.55 | 6 | 49 | 38-71 | 10 |
| temperate aspen | 7.0 | 25.6 | 7.1 | 24.3 | 24 | 30 | 62 | 20 | 10 | 31 | 3.27 | 7 | 38 | 27-63 | 11 |
| temperate aspen: running | 6.9 | 25.8 | 7.2 | 24.6 | 23 | 31 | 64 | 20 | 10 | 33 | 3.57 | 7 | 41 | 30-68 | 11 |
| volcanic tundra | 15.0 | 26.8 | 9.3 | 25.3 | 37 | 32 | 67 | 20 | 20 | 49 | 5.29 | 7 | 57 | 46-80 | 10 |
| volcanic tundra: running | 14.2 | 26.3 | 9.0 | 24.9 | 35 | 32 | 75 | 20 | 20 | 49 | 5.44 | 7 | 58 | 47-81 | 10 |
| burned plain | 6.2 | 25.7 | 7.3 | 24.5 | 22 | 30 | 62 | 20 | 9 | 30 | 3.01 | 7 | 37 | 26-63 | 10 |
| burned plain: running | 6.1 | 25.7 | 7.2 | 24.5 | 21 | 30 | 62 | 20 | 9 | 28 | 2.98 | 7 | 35 | 26-61 | 10 |
| geothermal caldera | 7.8 | 27.9 | 8.2 | 26.7 | 23 | 27 | 61 | 20 | 10 | 29 | 3.12 | 7 | 34 | 24-59 | 10 |
| geothermal caldera: running | 8.3 | 28.8 | 8.3 | 27.4 | 25 | 29 | 60 | 20 | 10 | 31 | 3.34 | 7 | 39 | 29-63 | 10 |
| glacial | 30.3 | 38.6 | 19.7 | 35.4 | 52 | 39 | 87 | 20 | 30 | 67 | 7.88 | 7 | 81 | 72-90 | 5 |
| glacial: running | 29.6 | 36.2 | 18.6 | 33.4 | 55 | 44 | 89 | 20 | 32 | 70 | 8.27 | 7 | 83 | 76-91 | 5 |
| taigas | 6.4 | 27.6 | 6.7 | 26.5 | 19 | 26 | 61 | 20 | 9 | 27 | 2.80 | 7 | 35 | 25-58 | 9 |
| taigas: running | 7.2 | 28.5 | 7.1 | 27.3 | 21 | 27 | 57 | 20 | 9 | 27 | 2.95 | 7 | 37 | 27-62 | 10 |
| rocky coastal | 3.9 | 21.3 | 6.2 | 20.1 | 17 | 36 | 70 | 20 | 10 | 31 | 3.19 | 5 | 40 | 29-65 | 10 |
| rocky coastal: running | 3.9 | 21.7 | 6.2 | 20.5 | 16 | 34 | 64 | 20 | 10 | 32 | 3.14 | 5 | 39 | 27-67 | 11 |
| mistward_castle: first hall | 7.6 | 21.9 | 7.3 | 20.9 | 24 | 30 | 74 | 16 | 17 | 37 | 4.00 | 6 | 43 | 32-64 | 9 |
| heaven_fortress: first hall | 4.2 | 22.0 | 6.5 | 21.0 | 15 | 26 | 62 | 16 | 11 | 26 | 2.93 | 5 | 34 | 25-55 | 9 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 2.04 | 0.28 | 0.77 | 0.19 | 0.06 | 0.00 | 0.08 | 0.12 | 0.29 | 0.00 | 0.00 | 0.45 |
| Brokenspire: square, midnight | 1.17 | 0.27 | 0.41 | 0.04 | 0.03 | 0.00 | 0.02 | 0.11 | 0.18 | 0.00 | 0.00 | 0.08 |
| Brokenspire: street, noon | 1.63 | 0.28 | 0.34 | 0.17 | 0.08 | 0.00 | 0.07 | 0.09 | 0.32 | 0.00 | 0.00 | 0.29 |
| Brokenspire: street, midnight | 1.12 | 0.27 | 0.10 | 0.01 | 0.06 | 0.00 | 0.00 | 0.07 | 0.09 | 0.00 | 0.00 | 0.22 |
| Brokenspire: inside a home, noon | 1.31 | 0.31 | 0.21 | 0.12 | 0.08 | 0.00 | 0.06 | 0.07 | 0.23 | 0.00 | 0.00 | 0.21 |
| Ashenreach: square, noon | 1.90 | 0.29 | 0.81 | 0.25 | 0.05 | 0.00 | 0.12 | 0.13 | 0.41 | 0.00 | 0.00 | 0.14 |
| Ashenreach: square, midnight | 1.08 | 0.22 | 0.39 | 0.03 | 0.02 | 0.00 | 0.03 | 0.10 | 0.18 | 0.00 | 0.00 | 0.03 |
| Ashenreach: street, noon | 1.26 | 0.30 | 0.20 | 0.15 | 0.06 | 0.00 | 0.01 | 0.06 | 0.21 | 0.00 | 0.00 | 0.15 |
| Ashenreach: street, midnight | 0.90 | 0.30 | 0.05 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.10 | 0.00 | 0.00 | 0.03 |
| Ashenreach: inside a home, noon | 1.61 | 0.28 | 0.63 | 0.19 | 0.05 | 0.00 | 0.07 | 0.13 | 0.50 | 0.00 | 0.00 | 0.09 |
| Graymourne: square, noon | 1.84 | 0.27 | 0.76 | 0.23 | 0.06 | 0.00 | 0.08 | 0.16 | 0.35 | 0.00 | 0.00 | 0.14 |
| Graymourne: square, midnight | 1.43 | 0.26 | 0.52 | 0.06 | 0.04 | 0.00 | 0.02 | 0.17 | 0.31 | 0.00 | 0.00 | 0.08 |
| Graymourne: street, noon | 1.41 | 0.31 | 0.13 | 0.06 | 0.08 | 0.00 | 0.03 | 0.07 | 0.20 | 0.00 | 0.00 | 0.15 |
| Graymourne: street, midnight | 0.99 | 0.28 | 0.07 | 0.02 | 0.04 | 0.00 | 0.00 | 0.07 | 0.07 | 0.00 | 0.00 | 0.03 |
| Graymourne: inside a home, noon | 1.93 | 0.35 | 0.52 | 0.06 | 0.05 | 0.00 | 0.08 | 0.17 | 0.52 | 0.00 | 0.00 | 0.12 |
| Vel Morrath: square, noon | 1.82 | 0.26 | 0.72 | 0.16 | 0.06 | 0.00 | 0.06 | 0.12 | 0.55 | 0.00 | 0.00 | 0.25 |
| Vel Morrath: square, midnight | 1.03 | 0.22 | 0.35 | 0.02 | 0.02 | 0.00 | 0.02 | 0.11 | 0.31 | 0.00 | 0.00 | 0.03 |
| Vel Morrath: street, noon | 1.94 | 0.29 | 0.49 | 0.34 | 0.09 | 0.00 | 0.03 | 0.09 | 0.28 | 0.00 | 0.00 | 0.23 |
| Vel Morrath: street, midnight | 1.32 | 0.28 | 0.17 | 0.01 | 0.04 | 0.00 | 0.00 | 0.08 | 0.14 | 0.00 | 0.00 | 0.13 |
| Vel Morrath: inside a home, noon | 1.64 | 0.28 | 0.47 | 0.28 | 0.04 | 0.00 | 0.05 | 0.11 | 0.52 | 0.00 | 0.00 | 0.08 |
| Kethrys Spire: square, noon | 2.71 | 0.35 | 1.19 | 0.55 | 0.07 | 0.00 | 0.15 | 0.17 | 0.72 | 0.00 | 0.00 | 0.24 |
| Kethrys Spire: square, midnight | 1.47 | 0.33 | 0.50 | 0.07 | 0.03 | 0.00 | 0.03 | 0.15 | 0.99 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: street, noon | 1.57 | 0.32 | 0.24 | 0.16 | 0.07 | 0.00 | 0.01 | 0.07 | 0.32 | 0.00 | 0.00 | 0.21 |
| Kethrys Spire: street, midnight | 0.96 | 0.30 | 0.05 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.16 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.74 | 0.31 | 0.47 | 0.24 | 0.05 | 0.00 | 0.07 | 0.10 | 0.36 | 0.00 | 0.00 | 0.13 |
| Heaven: square, noon | 2.26 | 0.94 | 0.48 | 0.04 | 0.05 | 0.00 | 0.04 | 0.10 | 0.45 | 0.22 | 0.00 | 0.13 |
| Heaven: square, midnight | 1.47 | 0.65 | 0.22 | 0.01 | 0.01 | 0.00 | 0.01 | 0.09 | 0.21 | 0.77 | 0.00 | 0.02 |
| Heaven: street, noon | 1.69 | 0.62 | 0.10 | 0.05 | 0.06 | 0.00 | 0.01 | 0.05 | 0.30 | 0.16 | 0.00 | 0.12 |
| Heaven: street, midnight | 1.12 | 0.52 | 0.04 | 0.01 | 0.03 | 0.00 | 0.00 | 0.05 | 0.19 | 0.78 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.71 | 0.60 | 0.33 | 0.04 | 0.04 | 0.00 | 0.03 | 0.09 | 0.29 | 0.35 | 0.00 | 0.07 |
| grasslands | 0.32 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.47 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.29 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.33 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.43 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.65 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.30 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.53 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.29 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.64 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.34 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.21 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.20 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.34 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.73 | 0.14 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.36 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.38 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.39 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.24 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.41 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.32 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.33 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.32 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.44 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 2.15 | 0.33 | 0.85 | 0.33 | 0.05 | 0.00 | 0.18 | 0.14 | 0.50 | 0.00 | 0.00 | 0.26 |
| glacial: running | 2.30 | 0.33 | 0.92 | 0.33 | 0.06 | 0.00 | 0.11 | 0.14 | 0.64 | 0.00 | 0.00 | 0.24 |
| taigas | 0.21 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.41 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 31.3 | 4.10 | 6.95 | 5.31 | 0.18 | 0.15 | 1.74 | 1.72 | 8.27 | 1.58 | 1.62 | 5.02 | 1688 | 7771 | 127 / 720 |
| Brokenspire: square, midnight | 25.7 | 0.03 | 5.66 | 4.83 | 0.15 | 0.14 | 0.78 | 1.72 | 8.26 | 2.21 | 1.99 | 3.75 | 1822 | 5034 | 77 / 729 |
| Brokenspire: street, noon | 30.7 | 3.24 | 9.21 | 3.53 | 0.18 | 0.13 | 1.00 | 1.60 | 8.21 | 1.31 | 1.65 | 3.44 | 2085 | 8802 | 117 / 763 |
| Brokenspire: street, midnight | 26.0 | 0.03 | 6.59 | 3.54 | 0.17 | 0.13 | 0.58 | 1.65 | 8.37 | 1.79 | 2.66 | 2.98 | 2176 | 6726 | 87 / 756 |
| Brokenspire: inside a home, noon | 25.1 | 4.02 | 2.77 | 4.15 | 0.13 | 0.12 | 1.03 | 1.58 | 8.22 | 1.64 | 0.81 | 4.37 | 779 | 1402 | 90 / 762 |
| Ashenreach: square, noon | 33.6 | 3.89 | 7.41 | 5.09 | 0.66 | 0.21 | 2.63 | 1.69 | 8.22 | 1.54 | 2.29 | 5.51 | 1865 | 9311 | 165 / 733 |
| Ashenreach: square, midnight | 27.3 | 0.03 | 4.90 | 5.65 | 0.19 | 0.23 | 0.98 | 1.77 | 8.24 | 2.30 | 3.09 | 4.62 | 1497 | 4534 | 94 / 743 |
| Ashenreach: street, noon | 25.9 | 3.74 | 4.51 | 4.84 | 0.18 | 0.13 | 0.43 | 1.64 | 8.26 | 1.27 | 2.35 | 3.49 | 938 | 3575 | 37 / 757 |
| Ashenreach: street, midnight | 24.0 | 0.02 | 4.59 | 4.18 | 0.18 | 0.15 | 0.37 | 1.63 | 8.24 | 1.88 | 2.78 | 2.94 | 1343 | 3962 | 30 / 764 |
| Ashenreach: inside a home, noon | 24.4 | 4.00 | 2.39 | 3.57 | 0.07 | 0.20 | 0.86 | 1.59 | 8.19 | 1.74 | 0.33 | 4.47 | 972 | 1301 | 65 / 775 |
| Graymourne: square, noon | 32.3 | 4.55 | 7.06 | 5.70 | 0.18 | 0.13 | 2.47 | 1.79 | 8.23 | 1.53 | 1.77 | 5.06 | 1562 | 8427 | 128 / 661 |
| Graymourne: square, midnight | 30.3 | 0.02 | 5.34 | 4.97 | 0.18 | 0.20 | 3.10 | 1.81 | 8.29 | 2.29 | 3.00 | 4.31 | 1812 | 6766 | 102 / 664 |
| Graymourne: street, noon | 26.3 | 3.47 | 5.00 | 3.70 | 0.16 | 0.13 | 1.35 | 1.60 | 8.24 | 1.35 | 1.27 | 3.02 | 866 | 4999 | 20 / 672 |
| Graymourne: street, midnight | 23.2 | 0.02 | 5.04 | 3.48 | 0.16 | 0.15 | 1.27 | 1.60 | 8.24 | 1.82 | 1.63 | 2.85 | 1240 | 4749 | 19 / 668 |
| Graymourne: inside a home, noon | 26.8 | 4.95 | 3.77 | 4.29 | 0.06 | 0.49 | 2.02 | 1.97 | 8.32 | 1.96 | 0.50 | 3.84 | 860 | 1890 | 43 / 677 |
| Vel Morrath: square, noon | 32.6 | 4.45 | 6.58 | 5.50 | 0.27 | 0.14 | 2.20 | 1.74 | 8.26 | 1.60 | 2.71 | 5.45 | 1431 | 7580 | 167 / 813 |
| Vel Morrath: square, midnight | 27.4 | 0.02 | 5.02 | 5.71 | 0.19 | 0.15 | 1.00 | 1.70 | 8.28 | 2.16 | 3.69 | 4.31 | 1524 | 4654 | 110 / 817 |
| Vel Morrath: street, noon | 28.8 | 3.73 | 8.23 | 3.59 | 0.15 | 0.16 | 0.93 | 1.65 | 8.24 | 1.40 | 0.60 | 3.77 | 1881 | 6968 | 123 / 821 |
| Vel Morrath: street, midnight | 24.8 | 0.03 | 6.60 | 3.70 | 0.14 | 0.17 | 0.53 | 1.66 | 8.25 | 1.99 | 1.25 | 2.98 | 2191 | 6621 | 113 / 816 |
| Vel Morrath: inside a home, noon | 25.4 | 4.41 | 3.04 | 4.18 | 0.10 | 0.20 | 0.73 | 1.61 | 8.26 | 1.76 | 0.35 | 3.68 | 1256 | 2659 | 50 / 821 |
| Kethrys Spire: square, noon | 35.5 | 4.68 | 8.02 | 5.81 | 0.17 | 0.19 | 2.05 | 1.79 | 8.21 | 2.36 | 1.16 | 7.92 | 2632 | 10270 | 173 / 791 |
| Kethrys Spire: square, midnight | 28.8 | 0.02 | 6.42 | 4.66 | 0.16 | 0.19 | 1.03 | 1.76 | 8.21 | 3.12 | 2.01 | 5.71 | 2522 | 5358 | 103 / 801 |
| Kethrys Spire: street, noon | 27.0 | 2.92 | 4.45 | 3.80 | 0.16 | 0.13 | 0.57 | 1.62 | 8.23 | 1.32 | 1.40 | 4.60 | 931 | 4220 | 32 / 808 |
| Kethrys Spire: street, midnight | 24.4 | 0.02 | 5.04 | 4.98 | 0.15 | 0.16 | 0.43 | 1.66 | 8.24 | 1.83 | 2.29 | 3.64 | 1124 | 4270 | 32 / 803 |
| Kethrys Spire: inside a home, noon | 24.6 | 4.86 | 2.31 | 4.08 | 0.11 | 0.11 | 0.56 | 1.57 | 8.21 | 1.45 | 0.58 | 4.93 | 861 | 1205 | 38 / 825 |
| Heaven: square, noon | 31.1 | 3.72 | 4.56 | 4.17 | 1.66 | 2.04 | 2.48 | 1.74 | 8.32 | 1.23 | 2.77 | 4.42 | 2339 | 7293 | 93 / 553 |
| Heaven: square, midnight | 23.0 | 0.04 | 3.13 | 4.66 | 1.19 | 1.11 | 1.08 | 1.92 | 8.32 | 1.79 | 1.84 | 2.97 | 1984 | 2727 | 34 / 530 |
| Heaven: street, noon | 26.4 | 2.52 | 3.46 | 4.09 | 1.54 | 1.39 | 1.40 | 1.52 | 8.34 | 1.26 | 2.06 | 2.82 | 1472 | 3093 | 32 / 556 |
| Heaven: street, midnight | 23.1 | 0.04 | 1.99 | 5.40 | 1.32 | 0.56 | 1.33 | 1.57 | 8.36 | 2.05 | 1.93 | 2.57 | 1814 | 3371 | 29 / 535 |
| Heaven: inside a home, noon | 22.6 | 2.43 | 2.35 | 4.16 | 1.00 | 0.13 | 1.28 | 1.51 | 8.32 | 1.37 | 0.22 | 3.12 | 1502 | 1407 | 31 / 559 |
| grasslands | 26.8 | 3.97 | 4.74 | 9.26 | 0.24 | 0.00 | 0.12 | 1.62 | 8.32 | 0.56 | 4.17 | 2.19 | 706 | 693 | 2 / 274 |
| grasslands: running | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 720 | 612 | 1 / 299 |
| meadows | 26.7 | 7.34 | 4.40 | 10.61 | 0.16 | 0.00 | 0.16 | 1.65 | 8.35 | 0.61 | 1.36 | 2.23 | 733 | 1205 | 23 / 248 |
| meadows: running | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 698 | 1183 | 17 / 248 |
| farms | 26.4 | 4.37 | 3.95 | 7.19 | 0.23 | 0.00 | 0.26 | 1.62 | 8.27 | 0.52 | 4.45 | 2.46 | 800 | 1611 | 20 / 265 |
| farms: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 756 | 1456 | 21 / 265 |
| savannahs | 25.5 | 3.43 | 2.98 | 6.11 | 0.19 | 0.00 | 0.19 | 1.53 | 8.25 | 0.49 | 5.63 | 2.01 | 698 | 1129 | 9 / 188 |
| savannahs: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 669 | 1036 | 8 / 188 |
| hills | 26.5 | 4.58 | 4.33 | 8.75 | 0.17 | 0.00 | 0.15 | 1.61 | 8.38 | 0.55 | 3.92 | 2.17 | 638 | 1345 | 12 / 197 |
| hills: running | 25.3 | - | - | - | - | - | - | - | - | - | - | - | 592 | 773 | 4 / 197 |
| mountains | 22.1 | 2.79 | 3.13 | 5.40 | 0.15 | 0.14 | 0.06 | 1.52 | 8.25 | 0.50 | 3.15 | 1.75 | 392 | 436 | 1 / 97 |
| mountains: running | 23.6 | - | - | - | - | - | - | - | - | - | - | - | 394 | 547 | 1 / 97 |
| tundras | 27.9 | 3.54 | 5.57 | 6.19 | 0.17 | 0.00 | 1.09 | 1.61 | 8.24 | 0.49 | 4.21 | 2.21 | 786 | 5163 | 29 / 201 |
| tundras: running | 28.0 | - | - | - | - | - | - | - | - | - | - | - | 861 | 4975 | 33 / 214 |
| plains | 26.5 | 3.56 | 3.59 | 6.40 | 0.24 | 0.12 | 0.37 | 1.62 | 8.32 | 0.50 | 5.18 | 2.34 | 923 | 1278 | 30 / 409 |
| plains: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 815 | 881 | 15 / 409 |
| pine forests | 26.6 | 5.86 | 5.29 | 8.03 | 0.12 | 0.13 | 0.14 | 1.62 | 8.33 | 0.56 | 1.66 | 2.12 | 692 | 474 | 4 / 282 |
| pine forests: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 652 | 489 | 3 / 282 |
| temperate autumn forests | 24.9 | 3.58 | 4.96 | 3.70 | 1.14 | 0.06 | 0.56 | 1.65 | 8.37 | 1.50 | 0.70 | 2.25 | 569 | 627 | 4 / 244 |
| temperate autumn forests: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 694 | 555 | 3 / 299 |
| marshes | 25.7 | 3.44 | 3.31 | 6.88 | 0.19 | 0.00 | 0.31 | 1.59 | 8.32 | 0.54 | 4.80 | 1.97 | 786 | 1019 | 1 / 154 |
| marshes: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 806 | 825 | 1 / 160 |
| wetlands | 29.4 | 6.56 | 3.74 | 7.10 | 0.18 | 0.00 | 0.17 | 1.59 | 8.30 | 1.28 | 4.31 | 2.20 | 733 | 920 | 5 / 226 |
| wetlands: running | 26.7 | - | - | - | - | - | - | - | - | - | - | - | 705 | 846 | 6 / 226 |
| mountains and peaks | 22.5 | 3.09 | 3.40 | 7.04 | 0.09 | 0.01 | 0.09 | 1.63 | 8.48 | 1.49 | 1.02 | 2.06 | 456 | 1052 | 3 / 98 |
| mountains and peaks: running | 22.2 | - | - | - | - | - | - | - | - | - | - | - | 389 | 669 | 2 / 98 |
| volcanoes | 19.2 | 1.83 | 2.68 | 3.56 | 0.08 | 0.00 | 0.61 | 1.58 | 8.12 | 0.50 | 0.61 | 2.66 | 582 | 761 | 9 / 658 |
| volcanoes: running | 20.1 | - | - | - | - | - | - | - | - | - | - | - | 607 | 723 | 11 / 668 |
| coastal regions | 27.0 | 3.94 | 3.74 | 5.77 | 0.27 | 0.00 | 0.16 | 1.52 | 8.21 | 0.47 | 5.96 | 2.04 | 763 | 3008 | 35 / 130 |
| coastal regions: running | 26.4 | - | - | - | - | - | - | - | - | - | - | - | 729 | 3130 | 38 / 130 |
| arctic regions | 24.0 | 2.62 | 2.38 | 4.88 | 0.19 | 0.00 | 1.82 | 1.49 | 8.30 | 0.48 | 4.36 | 1.72 | 578 | 909 | 2 / 174 |
| arctic regions: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 603 | 2609 | 6 / 174 |
| canyons | 24.0 | 3.11 | 3.59 | 5.65 | 0.17 | 0.15 | 0.20 | 1.52 | 8.25 | 0.49 | 3.59 | 2.05 | 894 | 1600 | 29 / 428 |
| canyons: running | 24.1 | - | - | - | - | - | - | - | - | - | - | - | 860 | 1354 | 27 / 428 |
| mesas | 24.2 | 3.14 | 3.13 | 6.70 | 0.19 | 0.00 | 0.18 | 1.58 | 8.24 | 0.48 | 4.36 | 2.29 | 727 | 1070 | 16 / 360 |
| mesas: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 654 | 957 | 14 / 388 |
| canyon networks | 20.2 | 2.33 | 2.91 | 5.27 | 0.11 | 0.17 | 0.16 | 1.55 | 8.24 | 0.54 | 1.78 | 1.70 | 569 | 437 | 1 / 277 |
| cold steppes: running | 25.2 | - | - | - | - | - | - | - | - | - | - | - | 677 | 1426 | 9 / 194 |
| highland moorland | 24.3 | 3.10 | 3.61 | 6.14 | 0.23 | 0.00 | 0.47 | 1.54 | 8.33 | 0.54 | 3.42 | 2.10 | 677 | 1742 | 7 / 233 |
| highland moorland: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 676 | 1549 | 6 / 244 |
| boreal pine forest | 27.4 | 6.02 | 4.93 | 8.05 | 0.13 | 0.12 | 0.63 | 1.60 | 8.32 | 0.55 | 1.95 | 2.26 | 663 | 533 | 1 / 299 |
| boreal pine forest: running | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 659 | 659 | 4 / 299 |
| temperate aspen | 24.3 | 4.16 | 3.92 | 6.68 | 0.17 | 0.14 | 0.15 | 1.65 | 8.32 | 0.53 | 2.23 | 2.23 | 634 | 674 | 14 / 234 |
| temperate aspen: running | 24.6 | - | - | - | - | - | - | - | - | - | - | - | 607 | 669 | 13 / 234 |
| volcanic tundra | 25.3 | 3.03 | 3.33 | 5.19 | 0.19 | 0.12 | 1.13 | 1.60 | 8.23 | 0.47 | 4.41 | 2.08 | 831 | 4380 | 26 / 280 |
| volcanic tundra: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 701 | 3182 | 19 / 280 |
| burned plain | 24.5 | 2.76 | 2.91 | 5.24 | 0.20 | 0.14 | 0.14 | 1.50 | 8.26 | 0.46 | 5.02 | 2.05 | 646 | 908 | 3 / 210 |
| burned plain: running | 24.5 | - | - | - | - | - | - | - | - | - | - | - | 613 | 831 | 6 / 210 |
| geothermal caldera | 26.7 | 2.63 | 4.14 | 5.80 | 0.27 | 0.12 | 1.53 | 1.53 | 8.27 | 0.49 | 4.81 | 1.82 | 775 | 6077 | 21 / 287 |
| geothermal caldera: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 847 | 7536 | 25 / 302 |
| glacial | 35.4 | 4.85 | 9.50 | 4.53 | 0.16 | 0.17 | 2.66 | 1.82 | 8.24 | 1.51 | 1.36 | 7.08 | 1820 | 9655 | 165 / 779 |
| glacial: running | 33.4 | - | - | - | - | - | - | - | - | - | - | - | 1839 | 6925 | 139 / 807 |
| taigas | 26.5 | 5.83 | 4.92 | 7.98 | 0.13 | 0.14 | 0.41 | 1.62 | 8.28 | 0.52 | 1.64 | 1.97 | 619 | 1342 | 9 / 183 |
| taigas: running | 27.3 | - | - | - | - | - | - | - | - | - | - | - | 625 | 1302 | 8 / 203 |
| rocky coastal | 20.1 | 2.86 | 3.45 | 6.48 | 0.09 | 0.00 | 0.06 | 1.51 | 8.50 | 0.52 | 0.70 | 1.77 | 448 | 1099 | 7 / 203 |
| rocky coastal: running | 20.5 | - | - | - | - | - | - | - | - | - | - | - | 437 | 1061 | 7 / 203 |
| mistward_castle: first hall | 20.9 | 0.02 | 2.34 | 7.55 | 0.05 | 0.42 | 0.15 | 1.78 | 8.19 | 3.59 | 0.23 | 2.35 | 375 | 112 | 2 / 31 |
| heaven_fortress: first hall | 21.0 | 0.02 | 1.77 | 8.56 | 0.05 | 0.29 | 0.33 | 1.70 | 8.50 | 3.11 | 0.22 | 2.32 | 243 | 99 | 2 / 31 |

### 1920x1080 (Development, crowd Medium)

Measured 2026-12-12 15:31 on NVIDIA GeForce RTX 3060, overall quality level -1 (0 low to 3 epic) (by group: res0 view3 aa3 shadow3 gi3 refl3 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)), screen percentage 33, vertical sync off and no frame cap. From `perf_LIST27_after_dev_1920x1080.txt`.

| Place | FPS | p95 ms | p99 ms | Game ms | Draw ms | RHI ms | GPU ms | Frames | Where (km) | Biome there | Change |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 29.3 | 39.1 | 42.9 | 25.0 | 33.8 | 18.7 | 32.0 | 440 | 0.0, -0.1 | farms | +16 % |
| Brokenspire: square, midnight | 35.4 | 32.1 | 34.3 | 19.9 | 28.2 | 15.0 | 26.3 | 532 | 0.0, -0.1 | farms | +10 % |
| Brokenspire: street, noon | 31.2 | 35.2 | 38.1 | 23.7 | 31.9 | 12.3 | 30.3 | 469 | 0.0, -0.2 | farms | +10 % |
| Brokenspire: street, midnight | 35.2 | 30.9 | 33.2 | 22.1 | 28.4 | 10.6 | 26.6 | 529 | 0.0, -0.2 | farms | +2 % |
| Brokenspire: inside a home, noon | 32.0 | 36.0 | 37.8 | 24.2 | 30.6 | 13.1 | 25.2 | 480 | 0.0, -0.0 | farms | +3 % |
| Ashenreach: square, noon | 31.5 | 37.1 | 40.0 | 22.6 | 31.5 | 16.2 | 29.8 | 474 | 35.0, -0.1 | burned plain | +18 % |
| Ashenreach: square, midnight | 32.6 | 35.5 | 40.7 | 23.7 | 30.4 | 16.7 | 28.1 | 490 | 35.0, -0.1 | burned plain | +7 % |
| Ashenreach: street, noon | 36.2 | 30.6 | 32.1 | 17.9 | 27.6 | 12.8 | 26.1 | 544 | 35.0, -0.2 | burned plain | +16 % |
| Ashenreach: street, midnight | 39.5 | 27.4 | 28.1 | 13.8 | 25.3 | 10.4 | 24.0 | 593 | 35.0, -0.2 | burned plain | +7 % |
| Ashenreach: inside a home, noon | 34.8 | 32.4 | 35.3 | 22.2 | 27.7 | 14.1 | 25.0 | 522 | 35.0, -0.1 | burned plain | +6 % |
| Graymourne: square, noon | 30.4 | 36.9 | 39.4 | 20.0 | 32.8 | 15.5 | 31.3 | 457 | 99.0, -0.0 | coastal regions | +18 % |
| Graymourne: square, midnight | 31.1 | 36.2 | 37.8 | 21.7 | 32.2 | 15.7 | 30.7 | 467 | 99.0, -0.0 | coastal regions | +1 % |
| Graymourne: street, noon | 35.9 | 30.8 | 32.6 | 17.7 | 27.8 | 10.7 | 26.0 | 540 | 98.9, -0.0 | coastal regions | +11 % |
| Graymourne: street, midnight | 38.8 | 28.2 | 30.2 | 14.9 | 25.8 | 10.6 | 24.1 | 582 | 98.9, -0.0 | coastal regions | +2 % |
| Graymourne: inside a home, noon | 34.0 | 34.3 | 38.4 | 20.9 | 29.0 | 13.8 | 26.6 | 511 | 99.0, -0.0 | coastal regions | +6 % |
| Vel Morrath: square, noon | 29.5 | 39.1 | 41.9 | 25.3 | 33.7 | 19.8 | 31.4 | 443 | 27.5, 37.6 | mountains | +9 % |
| Vel Morrath: square, midnight | 35.4 | 32.6 | 37.1 | 18.9 | 28.2 | 15.8 | 26.4 | 532 | 27.5, 37.6 | mountains | +7 % |
| Vel Morrath: street, noon | 36.9 | 30.2 | 33.7 | 18.4 | 26.8 | 11.1 | 25.4 | 555 | 27.5, 37.7 | mountains | +12 % |
| Vel Morrath: street, midnight | 38.5 | 28.3 | 29.8 | 18.0 | 25.9 | 10.9 | 24.5 | 578 | 27.5, 37.7 | mountains | +8 % |
| Vel Morrath: inside a home, noon | 35.1 | 32.7 | 35.9 | 17.7 | 28.4 | 13.7 | 26.7 | 527 | 27.5, 37.6 | mountains | +9 % |
| Kethrys Spire: square, noon | 26.3 | 44.7 | 51.7 | 30.0 | 37.7 | 19.4 | 35.3 | 395 | 76.3, -35.0 | glacial | +19 % |
| Kethrys Spire: square, midnight | 31.0 | 36.6 | 39.1 | 24.7 | 32.2 | 15.7 | 28.0 | 466 | 76.3, -35.0 | glacial | +2 % |
| Kethrys Spire: street, noon | 32.0 | 35.0 | 42.0 | 23.6 | 29.8 | 13.0 | 26.4 | 480 | 76.3, -35.1 | glacial | +10 % |
| Kethrys Spire: street, midnight | 39.0 | 28.3 | 29.2 | 17.5 | 25.7 | 11.2 | 24.2 | 585 | 76.3, -35.1 | glacial | +4 % |
| Kethrys Spire: inside a home, noon | 34.9 | 31.9 | 38.3 | 22.1 | 28.3 | 12.6 | 24.4 | 523 | 76.3, -35.0 | glacial | +4 % |
| Heaven: square, noon | 30.7 | 37.0 | 40.1 | 16.8 | 32.5 | 15.7 | 30.7 | 461 | 57.1, -55.5 | volcanoes | +15 % |
| Heaven: square, midnight | 37.3 | 30.8 | 32.3 | 13.5 | 26.8 | 11.7 | 24.7 | 560 | 57.1, -55.5 | volcanoes | +11 % |
| Heaven: street, noon | 31.5 | 35.6 | 36.9 | 17.2 | 31.8 | 11.4 | 29.7 | 472 | 57.1, -55.6 | volcanoes | -5 % |
| Heaven: street, midnight | 38.5 | 28.2 | 29.5 | 15.5 | 26.0 | 10.4 | 24.1 | 577 | 57.1, -55.6 | volcanoes | +4 % |
| Heaven: inside a home, noon | 40.8 | 27.4 | 29.0 | 14.8 | 24.5 | 11.3 | 22.5 | 613 | 57.1, -55.5 | volcanoes | +13 % |
| grasslands | 35.5 | 30.2 | 31.3 | 7.1 | 28.2 | 7.8 | 26.9 | 533 | 4.5, -0.4 | grasslands | +0 % |
| grasslands: running | 35.3 | 30.6 | 31.5 | 7.5 | 28.3 | 7.4 | 27.1 | 1058 | 4.4, -0.3 (105 m run) | grasslands | +1 % |
| meadows | 35.5 | 29.8 | 30.7 | 6.6 | 28.2 | 7.2 | 26.9 | 533 | 6.4, 5.9 | meadows | +1 % |
| meadows: running | 38.9 | 28.3 | 29.3 | 6.3 | 25.7 | 6.9 | 24.4 | 1167 | 6.4, 6.0 (104 m run) | meadows | +1 % |
| farms | 35.9 | 29.7 | 30.5 | 7.8 | 27.8 | 7.5 | 26.5 | 539 | 1.5, -1.2 | farms | +0 % |
| farms: running | 35.1 | 30.6 | 31.9 | 8.0 | 28.5 | 7.8 | 27.2 | 1053 | 1.6, -1.1 (104 m run) | farms | +0 % |
| savannahs | 37.4 | 28.8 | 30.5 | 7.0 | 26.7 | 7.2 | 25.5 | 562 | -6.8, -17.3 | savannahs | -0 % |
| savannahs: running | 37.2 | 29.2 | 30.3 | 6.6 | 26.9 | 6.9 | 25.6 | 1117 | -6.6, -17.3 (105 m run) | savannahs | +0 % |
| hills | 34.8 | 31.0 | 31.9 | 6.4 | 28.7 | 6.6 | 27.6 | 522 | -9.7, 5.3 | hills | -0 % |
| hills: running | 37.7 | 30.1 | 31.3 | 6.4 | 26.5 | 6.8 | 25.4 | 1131 | -9.7, 5.3 (22 m run) | hills | +1 % |
| mountains | 42.9 | 25.4 | 26.4 | 3.7 | 23.3 | 5.9 | 22.1 | 645 | 10.5, 0.4 | mountains | +0 % |
| mountains: running | 40.4 | 26.9 | 28.4 | 3.6 | 24.7 | 6.0 | 23.5 | 1214 | 10.5, 0.5 (104 m run) | mountains | +0 % |
| tundras | 35.6 | 30.2 | 31.1 | 14.4 | 28.1 | 8.8 | 26.7 | 535 | 59.3, -10.2 | tundras | +1 % |
| tundras: running | 35.0 | 30.9 | 32.6 | 15.5 | 28.4 | 9.1 | 27.1 | 1051 | 59.4, -10.2 (106 m run) | tundras | +1 % |
| plains | 34.4 | 30.8 | 32.3 | 10.3 | 29.1 | 8.2 | 27.9 | 516 | 0.7, -8.0 | plains | +1 % |
| plains: running | 40.9 | 29.7 | 30.9 | 10.5 | 24.5 | 8.4 | 23.2 | 1227 | 0.7, -7.9 (58 m run) | plains | +0 % |
| pine forests | 36.0 | 30.1 | 30.8 | 7.1 | 27.8 | 7.2 | 26.6 | 540 | 31.2, -16.9 | pine forests | +1 % |
| pine forests: running | 34.9 | 31.0 | 32.0 | 7.1 | 28.6 | 7.2 | 27.4 | 1048 | 31.3, -17.0 (106 m run) | pine forests | +0 % |
| temperate autumn forests | 37.9 | 29.3 | 30.8 | 7.2 | 26.4 | 7.5 | 24.8 | 569 | 13.3, -38.6 | temperate autumn forests | +20 % |
| temperate autumn forests: running | 38.0 | 29.6 | 31.5 | 8.2 | 26.0 | 7.8 | 24.8 | 1141 | 13.3, -38.6 (106 m run) | temperate autumn forests | +19 % |
| marshes | 37.2 | 29.0 | 30.3 | 6.1 | 26.9 | 6.8 | 25.7 | 558 | 24.6, 13.0 | marshes | -1 % |
| marshes: running | 37.1 | 29.1 | 30.4 | 6.5 | 26.9 | 6.9 | 25.7 | 1115 | 24.7, 13.0 (90 m run) | marshes | -2 % |
| wetlands | 33.6 | 32.6 | 33.8 | 7.2 | 29.8 | 7.0 | 28.5 | 504 | 20.7, 18.4 | wetlands | +2 % |
| wetlands: running | 36.0 | 31.4 | 34.2 | 6.9 | 27.8 | 7.0 | 26.5 | 1080 | 20.7, 18.5 (90 m run) | wetlands | -1 % |
| mountains and peaks | 42.2 | 26.0 | 27.1 | 3.2 | 23.7 | 6.0 | 22.5 | 633 | -15.1, -17.9 | mountains and peaks | -0 % |
| mountains and peaks: running | 42.7 | 25.6 | 27.2 | 3.6 | 23.4 | 6.0 | 22.2 | 1280 | -15.1, -17.8 (71 m run) | mountains and peaks | +0 % |
| volcanoes | 18.0 | 59.2 | 60.9 | 55.2 | 49.9 | 11.7 | 19.2 | 300 | 61.6, -55.5 | volcanoes | +5 % |
| volcanoes: running | 17.2 | 65.2 | 72.9 | 57.8 | 51.3 | 12.7 | 20.1 | 517 | 61.5, -55.4 (105 m run) | volcanoes | +6 % |
| coastal regions | 35.5 | 30.2 | 31.3 | 5.7 | 28.2 | 6.7 | 26.9 | 533 | -30.8, -1.3 | coastal regions | -1 % |
| coastal regions: running | 36.2 | 30.0 | 31.2 | 5.7 | 27.6 | 6.7 | 26.3 | 1087 | -30.7, -1.2 (106 m run) | coastal regions | -2 % |
| arctic regions | 39.5 | 26.9 | 27.9 | 5.2 | 25.3 | 7.0 | 24.1 | 594 | 84.0, 19.0 | arctic regions | -1 % |
| arctic regions: running | 38.9 | 27.7 | 28.8 | 5.2 | 25.7 | 6.9 | 24.4 | 1168 | 83.9, 19.1 (105 m run) | arctic regions | -1 % |
| canyons | 39.7 | 27.3 | 28.5 | 8.0 | 25.2 | 7.8 | 24.1 | 596 | -8.0, -8.7 | canyons | -1 % |
| canyons: running | 39.5 | 27.4 | 29.1 | 7.9 | 25.3 | 7.6 | 24.1 | 1185 | -8.1, -8.8 (105 m run) | canyons | -1 % |
| mesas | 38.7 | 27.4 | 28.3 | 7.6 | 25.9 | 7.2 | 24.6 | 580 | -16.4, 4.6 | mesas | -1 % |
| mesas: running | 38.2 | 28.6 | 29.8 | 8.6 | 26.2 | 7.9 | 24.9 | 1146 | -16.3, 4.6 (104 m run) | mesas | -1 % |
| canyon networks | 46.0 | 24.0 | 25.1 | 6.4 | 21.7 | 6.9 | 20.5 | 690 | -13.0, -2.9 | canyon networks | -1 % |
| canyon networks: running | skipped: not measured: she was moved 13323 m in a frame | | | | | | | | | | |
| cold steppes | 37.3 | 28.8 | 29.7 | 6.0 | 26.8 | 6.7 | 25.7 | 560 | 39.8, 34.8 | cold steppes | - |
| cold steppes: running | 36.9 | 29.5 | 30.5 | 6.2 | 27.1 | 7.0 | 25.9 | 1108 | 39.9, 34.7 (106 m run) | cold steppes | -2 % |
| highland moorland | 38.2 | 28.1 | 29.5 | 8.3 | 26.2 | 7.7 | 24.9 | 573 | 26.6, 19.2 | highland moorland | +0 % |
| highland moorland: running | 37.5 | 28.8 | 29.9 | 8.7 | 26.6 | 7.8 | 25.4 | 1127 | 26.7, 19.3 (105 m run) | highland moorland | -1 % |
| boreal pine forest | 34.5 | 30.8 | 32.4 | 12.7 | 29.0 | 8.2 | 27.6 | 518 | 52.6, -23.5 | boreal pine forest | +0 % |
| boreal pine forest: running | 34.3 | 31.3 | 32.2 | 12.3 | 29.2 | 7.9 | 27.9 | 1028 | 52.5, -23.5 (105 m run) | boreal pine forest | +1 % |
| temperate aspen | 38.8 | 28.2 | 29.0 | 7.0 | 25.8 | 7.3 | 24.5 | 583 | 31.2, -10.3 | temperate aspen | +0 % |
| temperate aspen: running | 38.6 | 28.4 | 29.8 | 6.9 | 25.9 | 7.3 | 24.7 | 1159 | 31.3, -10.2 (105 m run) | temperate aspen | +0 % |
| volcanic tundra | 37.5 | 28.5 | 29.2 | 14.9 | 26.6 | 9.2 | 25.2 | 563 | 61.5, -0.8 | volcanic tundra | +1 % |
| volcanic tundra: running | 38.1 | 28.5 | 30.0 | 14.6 | 26.2 | 9.3 | 24.8 | 1143 | 61.6, -0.8 (106 m run) | volcanic tundra | +1 % |
| burned plain | 39.3 | 27.6 | 29.3 | 6.4 | 25.4 | 7.1 | 24.2 | 591 | 37.5, 0.0 | burned plain | +2 % |
| burned plain: running | 39.2 | 27.9 | 29.2 | 6.2 | 25.5 | 7.1 | 24.3 | 1175 | 37.5, 0.1 (105 m run) | burned plain | +2 % |
| geothermal caldera | 36.0 | 29.9 | 31.1 | 7.9 | 27.8 | 8.0 | 26.4 | 540 | 27.8, -43.8 | geothermal caldera | +1 % |
| geothermal caldera: running | 35.0 | 31.4 | 33.1 | 8.3 | 28.6 | 8.2 | 27.1 | 1051 | 27.9, -43.8 (106 m run) | geothermal caldera | +1 % |
| glacial | 28.3 | 40.3 | 76.1 | 27.1 | 35.3 | 18.5 | 32.0 | 425 | 76.3, -35.0 | glacial | +6 % |
| glacial: running | 25.2 | 48.6 | 54.8 | 31.2 | 39.1 | 21.1 | 35.2 | 756 | 76.3, -35.0 (8 m run) | glacial | -2 % |
| taigas | 36.2 | 29.6 | 31.2 | 6.5 | 27.6 | 6.9 | 26.4 | 543 | 67.6, 20.8 | taigas | +1 % |
| taigas: running | 35.0 | 30.9 | 33.2 | 7.2 | 28.5 | 7.0 | 27.4 | 1051 | 67.7, 20.9 (105 m run) | taigas | +1 % |
| rocky coastal | 47.3 | 23.0 | 24.3 | 4.0 | 21.1 | 6.1 | 20.0 | 710 | -22.9, -13.1 | rocky coastal | +2 % |
| rocky coastal: running | 46.1 | 23.8 | 25.2 | 3.9 | 21.7 | 6.2 | 20.4 | 1383 | -22.8, -13.1 (105 m run) | rocky coastal | +1 % |
| mistward_castle: first hall | 45.5 | 23.2 | 24.7 | 7.7 | 22.0 | 7.4 | 20.9 | 683 | 0.0, 0.0 | - | +1 % |
| heaven_fortress: first hall | 45.7 | 23.2 | 24.3 | 4.1 | 21.9 | 6.3 | 20.9 | 686 | 0.0, 0.0 | - | +1 % |

#### Threads and cores

The engine's thread times (ms a frame); each thread's busy share of one core over the measure (the operating system's CPU time per thread); the task graph's workers' number, mean and largest share; the process's CPU in cores' worth; the game thread's share of all the game's CPU time (near 100 % is a game on one thread); the logical cores' load over the measure (the machine's) as mean, least, most and spread.

| Place | Game ms | Render ms | RHI ms | GPU ms | Game thread % | Render % | RHI % | Workers | Workers mean % | Workers max % | Process cores | Game share % | Cores mean % | Cores min-max % | Cores sd |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 25.0 | 33.8 | 18.7 | 32.0 | 50 | 43 | 97 | 16 | 36 | 66 | 9.32 | 5 | 91 | 86-97 | 3 |
| Brokenspire: square, midnight | 19.9 | 28.2 | 15.0 | 26.3 | 49 | 40 | 91 | 16 | 36 | 65 | 8.68 | 6 | 85 | 79-93 | 4 |
| Brokenspire: street, noon | 23.7 | 31.9 | 12.3 | 30.3 | 48 | 37 | 73 | 16 | 41 | 70 | 8.24 | 6 | 80 | 72-91 | 6 |
| Brokenspire: street, midnight | 22.1 | 28.4 | 10.6 | 26.6 | 51 | 36 | 77 | 16 | 42 | 74 | 8.40 | 6 | 84 | 76-92 | 5 |
| Brokenspire: inside a home, noon | 24.2 | 30.6 | 13.1 | 25.2 | 50 | 41 | 81 | 16 | 41 | 74 | 8.25 | 6 | 85 | 79-92 | 4 |
| Ashenreach: square, noon | 22.6 | 31.5 | 16.2 | 29.8 | 51 | 43 | 92 | 16 | 37 | 67 | 7.81 | 6 | 77 | 68-87 | 6 |
| Ashenreach: square, midnight | 23.7 | 30.4 | 16.7 | 28.1 | 57 | 39 | 94 | 17 | 36 | 69 | 8.68 | 7 | 84 | 76-93 | 5 |
| Ashenreach: street, noon | 17.9 | 27.6 | 12.8 | 26.1 | 51 | 44 | 84 | 17 | 32 | 64 | 7.51 | 7 | 81 | 74-94 | 6 |
| Ashenreach: street, midnight | 13.8 | 25.3 | 10.4 | 24.0 | 48 | 37 | 83 | 17 | 28 | 58 | 6.70 | 7 | 66 | 57-84 | 8 |
| Ashenreach: inside a home, noon | 22.3 | 27.7 | 14.1 | 25.0 | 56 | 50 | 85 | 17 | 36 | 72 | 8.04 | 7 | 82 | 74-92 | 5 |
| Graymourne: square, noon | 20.0 | 32.8 | 15.5 | 31.3 | 40 | 35 | 88 | 17 | 30 | 57 | 6.79 | 6 | 69 | 59-82 | 7 |
| Graymourne: square, midnight | 21.7 | 32.2 | 15.7 | 30.7 | 42 | 31 | 81 | 17 | 34 | 61 | 7.38 | 6 | 74 | 65-85 | 6 |
| Graymourne: street, noon | 17.7 | 27.8 | 10.7 | 26.0 | 43 | 41 | 83 | 17 | 35 | 66 | 7.64 | 6 | 79 | 70-91 | 6 |
| Graymourne: street, midnight | 14.9 | 25.8 | 10.6 | 24.0 | 41 | 36 | 79 | 17 | 32 | 58 | 6.99 | 6 | 78 | 73-88 | 5 |
| Graymourne: inside a home, noon | 20.9 | 29.0 | 13.8 | 26.6 | 50 | 46 | 91 | 17 | 35 | 66 | 7.90 | 6 | 85 | 79-92 | 4 |
| Vel Morrath: square, noon | 25.3 | 33.7 | 19.8 | 31.5 | 52 | 44 | 100 | 17 | 33 | 67 | 7.54 | 7 | 83 | 78-91 | 4 |
| Vel Morrath: square, midnight | 18.9 | 28.2 | 15.8 | 26.4 | 50 | 39 | 97 | 17 | 33 | 61 | 7.58 | 7 | 81 | 74-91 | 5 |
| Vel Morrath: street, noon | 18.4 | 26.8 | 11.1 | 25.4 | 48 | 38 | 83 | 17 | 35 | 67 | 7.76 | 6 | 77 | 69-90 | 6 |
| Vel Morrath: street, midnight | 18.0 | 26.0 | 10.9 | 24.5 | 43 | 37 | 80 | 17 | 35 | 66 | 7.61 | 6 | 77 | 68-89 | 6 |
| Vel Morrath: inside a home, noon | 17.7 | 28.4 | 13.7 | 26.7 | 46 | 40 | 91 | 17 | 32 | 63 | 7.20 | 6 | 71 | 61-86 | 8 |
| Kethrys Spire: square, noon | 30.0 | 37.7 | 19.4 | 35.3 | 56 | 38 | 88 | 17 | 37 | 72 | 8.15 | 7 | 82 | 74-92 | 5 |
| Kethrys Spire: square, midnight | 24.7 | 32.2 | 15.7 | 28.0 | 48 | 42 | 85 | 17 | 37 | 72 | 8.15 | 6 | 87 | 81-94 | 4 |
| Kethrys Spire: street, noon | 23.6 | 29.8 | 13.0 | 26.4 | 53 | 49 | 86 | 17 | 37 | 72 | 8.26 | 6 | 89 | 84-95 | 3 |
| Kethrys Spire: street, midnight | 17.5 | 25.7 | 11.1 | 24.2 | 45 | 36 | 83 | 17 | 31 | 61 | 6.99 | 6 | 77 | 70-89 | 6 |
| Kethrys Spire: inside a home, noon | 22.1 | 28.3 | 12.6 | 24.4 | 52 | 48 | 89 | 17 | 36 | 71 | 7.99 | 7 | 85 | 80-93 | 4 |
| Heaven: square, noon | 16.8 | 32.5 | 15.7 | 30.7 | 39 | 37 | 96 | 19 | 22 | 51 | 6.15 | 6 | 71 | 61-83 | 7 |
| Heaven: square, midnight | 13.5 | 26.8 | 11.7 | 24.7 | 38 | 34 | 81 | 19 | 21 | 45 | 5.51 | 7 | 70 | 60-86 | 8 |
| Heaven: street, noon | 17.2 | 31.8 | 11.4 | 29.7 | 41 | 27 | 73 | 19 | 24 | 52 | 6.05 | 7 | 62 | 53-76 | 8 |
| Heaven: street, midnight | 15.5 | 26.0 | 10.4 | 24.1 | 39 | 33 | 76 | 19 | 25 | 54 | 6.32 | 6 | 66 | 57-82 | 8 |
| Heaven: inside a home, noon | 14.8 | 24.5 | 11.3 | 22.5 | 43 | 43 | 85 | 19 | 25 | 55 | 6.45 | 7 | 69 | 61-83 | 7 |
| grasslands | 7.1 | 28.2 | 7.8 | 26.9 | 21 | 29 | 65 | 19 | 10 | 28 | 3.18 | 7 | 40 | 30-61 | 8 |
| grasslands: running | 7.5 | 28.3 | 7.4 | 27.2 | 24 | 29 | 58 | 19 | 11 | 32 | 3.37 | 7 | 42 | 32-61 | 9 |
| meadows | 6.6 | 28.2 | 7.2 | 26.8 | 21 | 26 | 57 | 19 | 11 | 29 | 3.13 | 7 | 37 | 27-54 | 9 |
| meadows: running | 6.3 | 25.7 | 6.9 | 24.4 | 22 | 29 | 61 | 19 | 11 | 30 | 3.21 | 7 | 39 | 29-59 | 9 |
| farms | 7.8 | 27.8 | 7.5 | 26.5 | 27 | 26 | 59 | 19 | 10 | 30 | 3.14 | 9 | 37 | 26-61 | 10 |
| farms: running | 8.0 | 28.5 | 7.8 | 27.2 | 27 | 28 | 62 | 19 | 11 | 31 | 3.32 | 8 | 42 | 31-63 | 10 |
| savannahs | 7.0 | 26.7 | 7.3 | 25.5 | 24 | 29 | 60 | 19 | 9 | 30 | 2.89 | 8 | 38 | 28-55 | 10 |
| savannahs: running | 6.6 | 26.8 | 6.9 | 25.6 | 23 | 29 | 59 | 19 | 10 | 29 | 3.01 | 8 | 37 | 25-58 | 10 |
| hills | 6.4 | 28.7 | 6.6 | 27.6 | 19 | 27 | 47 | 19 | 9 | 26 | 2.69 | 7 | 33 | 25-51 | 8 |
| hills: running | 6.4 | 26.5 | 6.8 | 25.4 | 22 | 28 | 59 | 19 | 9 | 28 | 2.97 | 7 | 37 | 28-59 | 9 |
| mountains | 3.7 | 23.3 | 5.9 | 22.1 | 14 | 31 | 64 | 19 | 10 | 29 | 2.97 | 5 | 35 | 24-56 | 10 |
| mountains: running | 3.6 | 24.7 | 6.0 | 23.5 | 14 | 30 | 59 | 19 | 9 | 30 | 2.89 | 5 | 37 | 28-58 | 9 |
| tundras | 14.4 | 28.1 | 8.8 | 26.7 | 33 | 27 | 68 | 19 | 21 | 49 | 5.32 | 6 | 57 | 45-76 | 9 |
| tundras: running | 15.5 | 28.4 | 9.1 | 27.1 | 34 | 28 | 73 | 19 | 21 | 48 | 5.39 | 6 | 58 | 46-78 | 9 |
| plains | 10.3 | 29.1 | 8.2 | 27.9 | 35 | 29 | 58 | 19 | 12 | 32 | 3.51 | 10 | 41 | 30-62 | 9 |
| plains: running | 10.5 | 24.5 | 8.4 | 23.2 | 40 | 35 | 76 | 19 | 15 | 42 | 4.42 | 9 | 52 | 39-73 | 10 |
| pine forests | 7.1 | 27.8 | 7.2 | 26.6 | 23 | 29 | 66 | 19 | 10 | 27 | 3.09 | 7 | 38 | 28-63 | 10 |
| pine forests: running | 7.1 | 28.6 | 7.2 | 27.5 | 22 | 29 | 61 | 19 | 10 | 29 | 3.09 | 7 | 38 | 27-58 | 10 |
| temperate autumn forests | 7.2 | 26.4 | 7.5 | 24.8 | 23 | 32 | 68 | 19 | 12 | 32 | 3.52 | 6 | 41 | 29-58 | 9 |
| temperate autumn forests: running | 8.2 | 26.0 | 7.8 | 24.8 | 27 | 32 | 66 | 19 | 12 | 33 | 3.63 | 8 | 42 | 32-65 | 10 |
| marshes | 6.1 | 26.9 | 6.8 | 25.7 | 19 | 27 | 60 | 19 | 10 | 30 | 3.10 | 6 | 38 | 29-56 | 8 |
| marshes: running | 6.5 | 26.9 | 6.9 | 25.7 | 20 | 28 | 63 | 19 | 11 | 31 | 3.32 | 6 | 40 | 30-60 | 9 |
| wetlands | 7.2 | 29.8 | 7.0 | 28.5 | 18 | 29 | 52 | 19 | 9 | 27 | 2.68 | 7 | 35 | 26-55 | 9 |
| wetlands: running | 6.9 | 27.8 | 7.0 | 26.5 | 21 | 26 | 61 | 19 | 11 | 30 | 3.23 | 7 | 39 | 28-59 | 10 |
| mountains and peaks | 3.2 | 23.7 | 6.1 | 22.5 | 12 | 34 | 60 | 19 | 9 | 30 | 2.88 | 4 | 36 | 25-59 | 10 |
| mountains and peaks: running | 3.6 | 23.4 | 6.0 | 22.2 | 13 | 33 | 61 | 19 | 9 | 29 | 2.95 | 5 | 37 | 25-58 | 10 |
| volcanoes | 55.2 | 49.9 | 11.7 | 19.2 | 31 | 24 | 38 | 19 | 43 | 87 | 9.11 | 3 | 86 | 72-94 | 7 |
| volcanoes: running | 57.7 | 51.3 | 12.7 | 20.1 | 34 | 24 | 41 | 19 | 42 | 84 | 8.93 | 4 | 88 | 76-95 | 6 |
| coastal regions | 5.6 | 28.2 | 6.7 | 27.0 | 19 | 26 | 55 | 19 | 9 | 27 | 2.79 | 7 | 36 | 27-57 | 9 |
| coastal regions: running | 5.7 | 27.6 | 6.7 | 26.3 | 20 | 27 | 56 | 19 | 9 | 28 | 2.92 | 7 | 36 | 26-59 | 9 |
| arctic regions | 5.2 | 25.3 | 7.0 | 24.0 | 18 | 26 | 58 | 19 | 9 | 26 | 2.76 | 6 | 33 | 22-52 | 9 |
| arctic regions: running | 5.2 | 25.7 | 6.9 | 24.4 | 18 | 27 | 56 | 19 | 8 | 26 | 2.63 | 7 | 33 | 22-55 | 10 |
| canyons | 8.0 | 25.2 | 7.8 | 24.1 | 30 | 33 | 70 | 19 | 11 | 33 | 3.47 | 9 | 43 | 31-67 | 11 |
| canyons: running | 7.9 | 25.3 | 7.6 | 24.2 | 28 | 32 | 68 | 19 | 11 | 33 | 3.58 | 8 | 41 | 29-60 | 10 |
| mesas | 7.6 | 25.9 | 7.2 | 24.6 | 27 | 31 | 61 | 19 | 10 | 31 | 3.22 | 9 | 37 | 25-59 | 11 |
| mesas: running | 8.6 | 26.2 | 7.9 | 24.9 | 31 | 32 | 67 | 19 | 10 | 32 | 3.42 | 9 | 43 | 30-67 | 11 |
| canyon networks | 6.4 | 21.7 | 6.9 | 20.5 | 27 | 35 | 72 | 19 | 11 | 33 | 3.50 | 8 | 44 | 32-64 | 10 |
| cold steppes | 6.1 | 26.8 | 6.7 | 25.7 | 19 | 28 | 57 | 19 | 10 | 28 | 2.96 | 6 | 37 | 25-60 | 9 |
| cold steppes: running | 6.2 | 27.1 | 7.0 | 25.9 | 18 | 28 | 57 | 19 | 10 | 30 | 3.10 | 6 | 40 | 30-61 | 9 |
| highland moorland | 8.3 | 26.2 | 7.7 | 24.9 | 25 | 30 | 63 | 19 | 13 | 33 | 3.65 | 7 | 44 | 34-61 | 8 |
| highland moorland: running | 8.7 | 26.6 | 7.8 | 25.4 | 26 | 30 | 65 | 19 | 13 | 35 | 3.77 | 7 | 44 | 32-64 | 9 |
| boreal pine forest | 12.7 | 29.0 | 8.2 | 27.6 | 32 | 29 | 70 | 19 | 17 | 42 | 4.57 | 7 | 54 | 45-70 | 8 |
| boreal pine forest: running | 12.3 | 29.2 | 7.9 | 27.9 | 29 | 28 | 68 | 19 | 17 | 41 | 4.59 | 6 | 51 | 39-69 | 9 |
| temperate aspen | 7.0 | 25.7 | 7.3 | 24.5 | 25 | 31 | 65 | 19 | 12 | 31 | 3.47 | 7 | 41 | 28-68 | 11 |
| temperate aspen: running | 6.9 | 25.9 | 7.3 | 24.7 | 25 | 31 | 64 | 19 | 11 | 32 | 3.43 | 7 | 41 | 29-65 | 11 |
| volcanic tundra | 14.9 | 26.6 | 9.2 | 25.2 | 37 | 33 | 76 | 19 | 21 | 52 | 5.53 | 7 | 58 | 45-75 | 10 |
| volcanic tundra: running | 14.6 | 26.2 | 9.3 | 24.8 | 37 | 33 | 76 | 19 | 21 | 52 | 5.53 | 7 | 60 | 48-79 | 9 |
| burned plain | 6.4 | 25.4 | 7.1 | 24.2 | 23 | 31 | 66 | 19 | 10 | 30 | 3.17 | 7 | 41 | 31-62 | 10 |
| burned plain: running | 6.2 | 25.5 | 7.1 | 24.3 | 22 | 31 | 66 | 19 | 9 | 29 | 3.06 | 7 | 38 | 28-59 | 10 |
| geothermal caldera | 7.9 | 27.8 | 8.0 | 26.4 | 23 | 28 | 61 | 19 | 10 | 30 | 3.16 | 7 | 36 | 25-60 | 10 |
| geothermal caldera: running | 8.3 | 28.5 | 8.2 | 27.1 | 25 | 29 | 63 | 19 | 11 | 31 | 3.41 | 7 | 39 | 28-60 | 10 |
| glacial | 27.1 | 35.3 | 18.5 | 32.0 | 53 | 41 | 90 | 19 | 32 | 70 | 8.12 | 7 | 82 | 75-91 | 5 |
| glacial: running | 31.2 | 39.1 | 21.0 | 35.2 | 54 | 44 | 90 | 19 | 31 | 67 | 8.60 | 6 | 89 | 85-94 | 3 |
| taigas | 6.5 | 27.6 | 6.9 | 26.4 | 20 | 27 | 58 | 19 | 10 | 29 | 2.95 | 7 | 41 | 30-66 | 10 |
| taigas: running | 7.2 | 28.5 | 7.0 | 27.4 | 22 | 27 | 59 | 19 | 10 | 28 | 2.93 | 7 | 37 | 27-57 | 9 |
| rocky coastal | 3.9 | 21.1 | 6.1 | 20.0 | 16 | 34 | 65 | 19 | 11 | 33 | 3.29 | 5 | 39 | 27-62 | 10 |
| rocky coastal: running | 3.9 | 21.7 | 6.2 | 20.4 | 16 | 35 | 66 | 19 | 10 | 32 | 3.19 | 5 | 41 | 32-65 | 10 |
| mistward_castle: first hall | 7.7 | 22.0 | 7.4 | 20.9 | 26 | 31 | 73 | 16 | 18 | 40 | 4.31 | 6 | 47 | 34-70 | 10 |
| heaven_fortress: first hall | 4.1 | 21.9 | 6.3 | 20.9 | 17 | 26 | 56 | 15 | 11 | 25 | 2.70 | 6 | 33 | 23-56 | 10 |

#### The game thread by system

Our own cycle counters round the town's systems, in ms a frame (inclusive: gen.tick holds town.tick, square.gen, square.life and crowd.step; crowd.step holds crowd.pass and crowd.band; the townsfolk and the square's actor tick by themselves). The engine's own work (the skeletal meshes' animation and bounds among it) is not timed here: a Shipping build has no stats; it is read by the `anim` run's difference and in the Development package's Insights traces.

| Place | gen.tick | town.tick | crowd.step | crowd.pass | crowd.band | square.gen | square.actor | square.life | townsfolk | traffic | heaven.cars | wander |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 2.19 | 0.32 | 0.92 | 0.23 | 0.08 | 0.00 | 0.10 | 0.12 | 0.29 | 0.00 | 0.00 | 0.31 |
| Brokenspire: square, midnight | 1.26 | 0.26 | 0.46 | 0.04 | 0.04 | 0.00 | 0.02 | 0.11 | 0.44 | 0.00 | 0.00 | 0.10 |
| Brokenspire: street, noon | 1.51 | 0.29 | 0.33 | 0.19 | 0.09 | 0.00 | 0.06 | 0.09 | 0.34 | 0.00 | 0.00 | 0.33 |
| Brokenspire: street, midnight | 1.02 | 0.26 | 0.12 | 0.01 | 0.08 | 0.00 | 0.01 | 0.07 | 0.14 | 0.00 | 0.00 | 0.21 |
| Brokenspire: inside a home, noon | 1.43 | 0.31 | 0.28 | 0.15 | 0.08 | 0.00 | 0.01 | 0.08 | 0.34 | 0.00 | 0.00 | 0.18 |
| Ashenreach: square, noon | 1.98 | 0.26 | 0.95 | 0.37 | 0.06 | 0.00 | 0.07 | 0.13 | 0.32 | 0.00 | 0.00 | 0.17 |
| Ashenreach: square, midnight | 1.45 | 0.28 | 0.51 | 0.04 | 0.03 | 0.00 | 0.03 | 0.13 | 0.17 | 0.00 | 0.00 | 0.07 |
| Ashenreach: street, noon | 1.31 | 0.33 | 0.19 | 0.12 | 0.07 | 0.00 | 0.01 | 0.06 | 0.19 | 0.00 | 0.00 | 0.15 |
| Ashenreach: street, midnight | 0.87 | 0.31 | 0.04 | 0.01 | 0.04 | 0.00 | 0.00 | 0.05 | 0.09 | 0.00 | 0.00 | 0.03 |
| Ashenreach: inside a home, noon | 1.79 | 0.31 | 0.74 | 0.24 | 0.05 | 0.00 | 0.06 | 0.13 | 0.31 | 0.00 | 0.00 | 0.10 |
| Graymourne: square, noon | 1.76 | 0.24 | 0.70 | 0.21 | 0.06 | 0.00 | 0.08 | 0.15 | 0.32 | 0.00 | 0.00 | 0.19 |
| Graymourne: square, midnight | 1.33 | 0.26 | 0.42 | 0.05 | 0.03 | 0.00 | 0.02 | 0.16 | 0.34 | 0.00 | 0.00 | 0.09 |
| Graymourne: street, noon | 1.33 | 0.30 | 0.12 | 0.05 | 0.08 | 0.00 | 0.01 | 0.07 | 0.19 | 0.00 | 0.00 | 0.15 |
| Graymourne: street, midnight | 1.03 | 0.29 | 0.08 | 0.02 | 0.05 | 0.00 | 0.01 | 0.07 | 0.06 | 0.00 | 0.00 | 0.04 |
| Graymourne: inside a home, noon | 1.99 | 0.33 | 0.60 | 0.06 | 0.05 | 0.00 | 0.07 | 0.16 | 0.60 | 0.00 | 0.00 | 0.11 |
| Vel Morrath: square, noon | 2.00 | 0.29 | 0.75 | 0.12 | 0.06 | 0.00 | 0.08 | 0.13 | 0.63 | 0.00 | 0.00 | 0.28 |
| Vel Morrath: square, midnight | 1.17 | 0.26 | 0.38 | 0.03 | 0.03 | 0.00 | 0.02 | 0.12 | 0.26 | 0.00 | 0.00 | 0.05 |
| Vel Morrath: street, noon | 1.42 | 0.28 | 0.25 | 0.20 | 0.05 | 0.00 | 0.01 | 0.06 | 0.21 | 0.00 | 0.00 | 0.16 |
| Vel Morrath: street, midnight | 1.10 | 0.28 | 0.10 | 0.02 | 0.03 | 0.00 | 0.00 | 0.08 | 0.14 | 0.00 | 0.00 | 0.10 |
| Vel Morrath: inside a home, noon | 1.53 | 0.28 | 0.44 | 0.25 | 0.04 | 0.00 | 0.06 | 0.10 | 0.45 | 0.00 | 0.00 | 0.06 |
| Kethrys Spire: square, noon | 2.19 | 0.33 | 0.90 | 0.35 | 0.06 | 0.00 | 0.09 | 0.15 | 0.59 | 0.00 | 0.00 | 0.18 |
| Kethrys Spire: square, midnight | 1.48 | 0.32 | 0.47 | 0.04 | 0.03 | 0.00 | 0.03 | 0.14 | 0.34 | 0.00 | 0.00 | 0.05 |
| Kethrys Spire: street, noon | 1.84 | 0.33 | 0.35 | 0.27 | 0.07 | 0.00 | 0.01 | 0.06 | 0.21 | 0.00 | 0.00 | 0.26 |
| Kethrys Spire: street, midnight | 0.95 | 0.30 | 0.06 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.10 | 0.00 | 0.00 | 0.03 |
| Kethrys Spire: inside a home, noon | 1.78 | 0.29 | 0.55 | 0.31 | 0.06 | 0.00 | 0.06 | 0.10 | 0.26 | 0.00 | 0.00 | 0.12 |
| Heaven: square, noon | 2.29 | 0.92 | 0.52 | 0.04 | 0.05 | 0.00 | 0.06 | 0.11 | 0.57 | 0.25 | 0.00 | 0.14 |
| Heaven: square, midnight | 1.65 | 0.74 | 0.25 | 0.02 | 0.02 | 0.00 | 0.03 | 0.10 | 0.25 | 0.87 | 0.00 | 0.02 |
| Heaven: street, noon | 1.89 | 0.53 | 0.18 | 0.09 | 0.06 | 0.00 | 0.03 | 0.09 | 0.35 | 0.18 | 0.00 | 0.09 |
| Heaven: street, midnight | 1.24 | 0.59 | 0.05 | 0.02 | 0.04 | 0.00 | 0.00 | 0.05 | 0.21 | 0.62 | 0.00 | 0.02 |
| Heaven: inside a home, noon | 1.75 | 0.59 | 0.35 | 0.06 | 0.03 | 0.00 | 0.04 | 0.09 | 0.32 | 0.34 | 0.00 | 0.07 |
| grasslands | 0.32 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| grasslands: running | 0.48 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows | 0.29 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| meadows: running | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms | 0.29 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| farms: running | 0.34 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| savannahs: running | 0.28 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| hills: running | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains: running | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras | 0.27 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| tundras: running | 0.44 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| plains | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.67 | 0.00 | 0.00 | 0.00 |
| plains: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.49 | 0.00 | 0.00 | 0.00 |
| pine forests | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| pine forests: running | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests | 0.29 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate autumn forests: running | 0.63 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| marshes | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| marshes: running | 0.38 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| wetlands: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks | 0.22 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mountains and peaks: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.22 | 0.00 | 0.00 | 0.00 |
| volcanoes | 0.34 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanoes: running | 0.72 | 0.14 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions | 0.19 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| coastal regions: running | 0.21 | 0.08 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions | 0.23 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| arctic regions: running | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons | 0.37 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyons: running | 0.40 | 0.13 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas | 0.29 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mesas: running | 0.38 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| canyon networks | 0.30 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes | 0.22 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| cold steppes: running | 0.24 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland | 0.29 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| highland moorland: running | 0.43 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| boreal pine forest | 0.30 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| boreal pine forest: running | 0.32 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.01 | 0.00 | 0.00 | 0.00 |
| temperate aspen | 0.26 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| temperate aspen: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra | 0.33 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| volcanic tundra: running | 0.34 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain | 0.26 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| burned plain: running | 0.25 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera | 0.31 | 0.11 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| geothermal caldera: running | 0.45 | 0.12 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| glacial | 1.84 | 0.31 | 0.64 | 0.16 | 0.04 | 0.00 | 0.07 | 0.14 | 0.46 | 0.00 | 0.00 | 0.14 |
| glacial: running | 2.56 | 0.34 | 1.00 | 0.37 | 0.07 | 0.00 | 0.12 | 0.15 | 0.71 | 0.00 | 0.00 | 0.37 |
| taigas | 0.23 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| taigas: running | 0.41 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal | 0.25 | 0.09 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| rocky coastal: running | 0.27 | 0.10 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| mistward_castle: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |
| heaven_fortress: first hall | 0.06 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 | 0.00 |

#### The GPU by pass

The GPU's frame (the engine's own), and its passes in ms: the mean of ProfileGPU's captured frames after the measure (a Development package only), each breadcrumb's time given to the pass its name or its nearest sorted ancestor's name falls in (the upscaler out of post-processing, hair and skin and skinning out of the passes round them, shadows out of the lights). Async compute runs beside the graphics queue, so the passes may add up to more than the frame. Skinning reads 0 when the skeletal meshes are skinned in their passes' vertex shaders (no skin cache). Draw calls and primitives a frame; the skeletal meshes drawn on screen of those registered.

| Place | Frame ms | shadows | base_nanite | lumen | translucency | hair_skin | skinning | post | upscaler | lights | fog_sky | other | Draw calls | Primitives (k) | Skeletal drawn / all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | 32.0 | 4.07 | 5.78 | 4.81 | 0.18 | 0.24 | 1.32 | 1.91 | 8.24 | 1.53 | 2.55 | 4.33 | 1485 | 8077 | 112 / 744 |
| Brokenspire: square, midnight | 26.3 | 0.04 | 5.68 | 5.03 | 0.15 | 0.23 | 0.92 | 1.78 | 8.25 | 2.24 | 1.60 | 3.82 | 1722 | 6433 | 97 / 743 |
| Brokenspire: street, noon | 30.3 | 3.99 | 8.63 | 4.09 | 0.18 | 0.13 | 1.30 | 1.79 | 8.28 | 1.30 | 1.87 | 3.76 | 2248 | 10829 | 140 / 782 |
| Brokenspire: street, midnight | 26.6 | 0.03 | 7.33 | 3.43 | 0.17 | 0.16 | 0.65 | 1.66 | 8.24 | 1.77 | 2.46 | 2.78 | 2367 | 8344 | 113 / 774 |
| Brokenspire: inside a home, noon | 25.2 | 4.05 | 2.73 | 3.53 | 0.11 | 0.11 | 0.91 | 1.59 | 8.32 | 1.46 | 0.90 | 4.07 | 775 | 1398 | 108 / 779 |
| Ashenreach: square, noon | 29.8 | 3.98 | 5.08 | 5.43 | 0.17 | 0.12 | 1.26 | 1.80 | 8.25 | 1.56 | 1.80 | 4.82 | 1267 | 5458 | 103 / 748 |
| Ashenreach: square, midnight | 28.1 | 0.02 | 5.05 | 5.14 | 0.17 | 0.18 | 1.21 | 1.75 | 8.25 | 2.22 | 3.48 | 4.29 | 1892 | 6377 | 123 / 766 |
| Ashenreach: street, noon | 26.1 | 2.85 | 4.63 | 4.05 | 0.26 | 0.14 | 0.43 | 1.62 | 8.26 | 1.44 | 2.34 | 3.21 | 947 | 3622 | 42 / 767 |
| Ashenreach: street, midnight | 24.0 | 0.01 | 4.66 | 4.07 | 0.19 | 0.15 | 0.36 | 1.64 | 8.22 | 1.87 | 2.76 | 2.98 | 1340 | 3797 | 29 / 767 |
| Ashenreach: inside a home, noon | 25.0 | 4.37 | 2.77 | 3.89 | 0.11 | 0.27 | 0.79 | 1.61 | 8.21 | 2.00 | 0.21 | 4.33 | 988 | 1416 | 58 / 777 |
| Graymourne: square, noon | 31.3 | 4.06 | 6.90 | 5.11 | 0.11 | 0.13 | 2.15 | 1.76 | 8.26 | 1.48 | 1.60 | 4.95 | 1436 | 6887 | 119 / 652 |
| Graymourne: square, midnight | 30.7 | 0.02 | 5.33 | 4.51 | 0.19 | 0.15 | 3.08 | 1.66 | 8.24 | 2.01 | 3.74 | 4.22 | 1765 | 7697 | 108 / 657 |
| Graymourne: street, noon | 26.0 | 3.54 | 5.19 | 3.85 | 0.19 | 0.13 | 1.38 | 1.61 | 8.38 | 1.39 | 1.36 | 3.27 | 847 | 4970 | 19 / 667 |
| Graymourne: street, midnight | 24.0 | 0.02 | 4.74 | 3.53 | 0.15 | 0.15 | 1.43 | 1.59 | 8.38 | 1.84 | 2.46 | 2.49 | 1239 | 4776 | 18 / 665 |
| Graymourne: inside a home, noon | 26.6 | 5.12 | 2.89 | 4.63 | 0.33 | 0.44 | 1.65 | 2.21 | 8.42 | 1.87 | 0.24 | 3.67 | 862 | 2096 | 39 / 672 |
| Vel Morrath: square, noon | 31.5 | 4.80 | 5.61 | 5.45 | 0.16 | 0.16 | 2.45 | 1.87 | 8.23 | 1.49 | 1.52 | 5.61 | 1620 | 8233 | 168 / 783 |
| Vel Morrath: square, midnight | 26.4 | 0.02 | 4.74 | 5.71 | 0.17 | 0.18 | 1.09 | 1.83 | 8.29 | 2.25 | 1.87 | 4.24 | 1730 | 4986 | 112 / 795 |
| Vel Morrath: street, noon | 25.4 | 3.46 | 3.88 | 4.16 | 0.17 | 0.16 | 0.50 | 1.81 | 8.24 | 1.35 | 1.74 | 3.22 | 925 | 3502 | 23 / 800 |
| Vel Morrath: street, midnight | 24.5 | 0.15 | 6.43 | 3.91 | 0.14 | 0.17 | 0.56 | 1.67 | 8.22 | 1.93 | 1.37 | 2.93 | 2113 | 6382 | 93 / 796 |
| Vel Morrath: inside a home, noon | 26.7 | 4.13 | 3.83 | 4.68 | 0.07 | 0.22 | 1.07 | 1.61 | 8.35 | 1.82 | 0.23 | 4.25 | 1259 | 1803 | 48 / 807 |
| Kethrys Spire: square, noon | 35.3 | 5.21 | 7.50 | 5.84 | 0.17 | 0.16 | 2.46 | 1.77 | 8.24 | 2.35 | 1.15 | 7.07 | 2602 | 10242 | 173 / 787 |
| Kethrys Spire: square, midnight | 28.0 | 0.02 | 5.07 | 4.61 | 0.15 | 0.19 | 1.06 | 1.80 | 8.27 | 3.04 | 1.91 | 5.64 | 2578 | 5784 | 112 / 795 |
| Kethrys Spire: street, noon | 26.4 | 3.74 | 4.42 | 3.52 | 0.12 | 0.13 | 0.58 | 1.62 | 8.23 | 1.34 | 1.24 | 4.50 | 929 | 4066 | 35 / 809 |
| Kethrys Spire: street, midnight | 24.2 | 0.02 | 4.75 | 4.33 | 0.15 | 0.16 | 0.42 | 1.68 | 8.25 | 1.91 | 2.42 | 3.47 | 1336 | 4190 | 32 / 807 |
| Kethrys Spire: inside a home, noon | 24.4 | 4.25 | 2.16 | 3.81 | 0.11 | 0.11 | 0.55 | 1.58 | 8.20 | 1.44 | 0.69 | 5.18 | 878 | 1204 | 37 / 818 |
| Heaven: square, noon | 30.7 | 3.16 | 4.55 | 3.45 | 1.50 | 2.06 | 2.39 | 1.62 | 8.31 | 1.21 | 2.70 | 3.90 | 2292 | 6530 | 91 / 554 |
| Heaven: square, midnight | 24.7 | 0.04 | 3.55 | 4.32 | 1.82 | 2.10 | 0.98 | 1.68 | 8.34 | 2.06 | 3.18 | 3.28 | 2059 | 3387 | 47 / 535 |
| Heaven: street, noon | 29.7 | 3.83 | 6.58 | 4.58 | 1.62 | 1.16 | 1.39 | 1.51 | 8.30 | 1.32 | 1.79 | 3.12 | 2896 | 7844 | 98 / 556 |
| Heaven: street, midnight | 24.1 | 0.03 | 2.48 | 4.81 | 1.63 | 2.41 | 0.94 | 1.59 | 8.35 | 1.96 | 3.23 | 2.68 | 1803 | 2171 | 28 / 536 |
| Heaven: inside a home, noon | 22.5 | 2.40 | 2.42 | 4.23 | 0.78 | 0.13 | 1.37 | 1.54 | 8.32 | 1.36 | 0.22 | 3.29 | 1482 | 1398 | 32 / 565 |
| grasslands | 26.9 | 4.08 | 4.31 | 9.34 | 0.23 | 0.00 | 0.11 | 1.62 | 8.56 | 0.56 | 4.46 | 2.16 | 688 | 666 | 1 / 274 |
| grasslands: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 714 | 602 | 1 / 299 |
| meadows | 26.8 | 7.03 | 4.48 | 11.20 | 0.18 | 0.00 | 0.16 | 1.66 | 8.41 | 0.61 | 1.41 | 2.23 | 752 | 1247 | 26 / 248 |
| meadows: running | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 702 | 1187 | 18 / 248 |
| farms | 26.5 | 3.70 | 3.96 | 10.60 | 0.19 | 0.00 | 0.26 | 1.63 | 8.27 | 0.53 | 4.59 | 2.43 | 808 | 1687 | 25 / 265 |
| farms: running | 27.2 | - | - | - | - | - | - | - | - | - | - | - | 759 | 1491 | 24 / 265 |
| savannahs | 25.5 | 2.96 | 3.21 | 5.96 | 0.20 | 0.00 | 0.19 | 1.52 | 8.31 | 0.49 | 5.37 | 1.99 | 700 | 1129 | 9 / 188 |
| savannahs: running | 25.6 | - | - | - | - | - | - | - | - | - | - | - | 668 | 1033 | 8 / 188 |
| hills | 27.6 | 4.72 | 5.41 | 10.79 | 0.18 | 0.00 | 0.14 | 1.63 | 8.34 | 0.56 | 4.17 | 1.95 | 643 | 1370 | 13 / 197 |
| hills: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 540 | 672 | 4 / 197 |
| mountains | 22.1 | 2.58 | 3.19 | 4.80 | 0.16 | 0.12 | 0.07 | 1.52 | 8.45 | 0.49 | 3.44 | 1.72 | 392 | 436 | 1 / 97 |
| mountains: running | 23.5 | - | - | - | - | - | - | - | - | - | - | - | 395 | 548 | 1 / 97 |
| tundras | 26.7 | 3.08 | 4.13 | 6.86 | 0.18 | 0.00 | 0.98 | 1.63 | 8.28 | 0.50 | 4.34 | 2.42 | 785 | 5159 | 30 / 201 |
| tundras: running | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 860 | 4986 | 33 / 214 |
| plains | 27.9 | 3.22 | 4.87 | 6.52 | 0.24 | 0.14 | 0.34 | 1.60 | 8.27 | 0.50 | 5.20 | 2.77 | 891 | 1299 | 33 / 409 |
| plains: running | 23.2 | - | - | - | - | - | - | - | - | - | - | - | 778 | 508 | 12 / 409 |
| pine forests | 26.6 | 5.57 | 5.46 | 7.67 | 0.12 | 0.13 | 0.13 | 1.63 | 8.38 | 0.57 | 1.80 | 2.14 | 691 | 466 | 4 / 282 |
| pine forests: running | 27.5 | - | - | - | - | - | - | - | - | - | - | - | 652 | 488 | 3 / 282 |
| temperate autumn forests | 24.8 | 4.25 | 4.70 | 4.28 | 1.15 | 0.03 | 0.56 | 1.65 | 8.36 | 1.49 | 0.83 | 2.36 | 565 | 613 | 3 / 244 |
| temperate autumn forests: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 690 | 530 | 2 / 299 |
| marshes | 25.7 | 3.40 | 3.39 | 8.16 | 0.20 | 0.00 | 0.31 | 1.60 | 8.29 | 0.55 | 4.67 | 2.02 | 792 | 1019 | 1 / 154 |
| marshes: running | 25.7 | - | - | - | - | - | - | - | - | - | - | - | 809 | 825 | 1 / 160 |
| wetlands | 28.5 | 6.71 | 3.34 | 7.72 | 0.14 | 0.01 | 0.17 | 1.95 | 8.27 | 1.30 | 2.72 | 2.18 | 707 | 779 | 4 / 226 |
| wetlands: running | 26.5 | - | - | - | - | - | - | - | - | - | - | - | 702 | 830 | 4 / 226 |
| mountains and peaks | 22.5 | 2.92 | 3.53 | 6.77 | 0.09 | 0.01 | 0.09 | 1.63 | 8.28 | 1.42 | 1.34 | 1.93 | 455 | 1074 | 4 / 98 |
| mountains and peaks: running | 22.2 | - | - | - | - | - | - | - | - | - | - | - | 388 | 683 | 3 / 98 |
| volcanoes | 19.2 | 2.06 | 2.69 | 3.60 | 0.08 | 0.00 | 0.63 | 1.65 | 8.44 | 0.53 | 0.77 | 2.65 | 582 | 772 | 10 / 658 |
| volcanoes: running | 20.1 | - | - | - | - | - | - | - | - | - | - | - | 606 | 724 | 11 / 668 |
| coastal regions | 27.0 | 3.82 | 3.65 | 6.09 | 0.27 | 0.00 | 0.15 | 1.51 | 8.22 | 0.48 | 5.88 | 2.22 | 763 | 2996 | 35 / 130 |
| coastal regions: running | 26.3 | - | - | - | - | - | - | - | - | - | - | - | 728 | 3112 | 38 / 130 |
| arctic regions | 24.0 | 2.46 | 2.45 | 6.02 | 0.19 | 0.00 | 1.57 | 1.49 | 8.24 | 0.48 | 4.45 | 1.71 | 573 | 891 | 1 / 174 |
| arctic regions: running | 24.4 | - | - | - | - | - | - | - | - | - | - | - | 599 | 2586 | 5 / 174 |
| canyons | 24.1 | 3.82 | 3.63 | 6.17 | 0.17 | 0.14 | 0.20 | 1.53 | 8.25 | 0.49 | 3.65 | 2.00 | 893 | 1600 | 30 / 428 |
| canyons: running | 24.2 | - | - | - | - | - | - | - | - | - | - | - | 865 | 1388 | 27 / 428 |
| mesas | 24.6 | 3.08 | 3.13 | 7.81 | 0.19 | 0.00 | 0.18 | 1.60 | 8.24 | 0.48 | 4.75 | 2.08 | 709 | 1071 | 16 / 360 |
| mesas: running | 24.9 | - | - | - | - | - | - | - | - | - | - | - | 652 | 954 | 14 / 388 |
| canyon networks | 20.5 | 2.29 | 2.93 | 4.99 | 0.12 | 0.17 | 0.16 | 1.55 | 8.22 | 0.53 | 1.93 | 1.70 | 574 | 437 | 1 / 277 |
| cold steppes | 25.7 | 3.92 | 3.44 | 8.71 | 0.18 | 0.00 | 0.16 | 1.62 | 8.30 | 0.53 | 4.39 | 2.19 | 630 | 683 | 1 / 194 |
| cold steppes: running | 25.9 | - | - | - | - | - | - | - | - | - | - | - | 679 | 1429 | 9 / 194 |
| highland moorland | 24.9 | 3.52 | 3.65 | 7.55 | 0.23 | 0.00 | 0.46 | 1.56 | 8.29 | 0.52 | 4.07 | 2.28 | 696 | 1730 | 6 / 233 |
| highland moorland: running | 25.4 | - | - | - | - | - | - | - | - | - | - | - | 683 | 1559 | 6 / 244 |
| boreal pine forest | 27.6 | 6.26 | 5.15 | 7.85 | 0.13 | 0.12 | 0.63 | 1.60 | 8.39 | 0.55 | 2.09 | 1.98 | 664 | 540 | 2 / 299 |
| boreal pine forest: running | 27.9 | - | - | - | - | - | - | - | - | - | - | - | 658 | 651 | 3 / 299 |
| temperate aspen | 24.5 | 4.49 | 4.06 | 6.08 | 0.23 | 0.13 | 0.15 | 1.65 | 8.30 | 0.52 | 2.25 | 2.56 | 652 | 706 | 15 / 234 |
| temperate aspen: running | 24.7 | - | - | - | - | - | - | - | - | - | - | - | 610 | 674 | 13 / 234 |
| volcanic tundra | 25.2 | 2.75 | 3.57 | 5.01 | 0.19 | 0.13 | 0.97 | 1.63 | 8.36 | 0.47 | 4.07 | 2.09 | 831 | 4380 | 26 / 280 |
| volcanic tundra: running | 24.8 | - | - | - | - | - | - | - | - | - | - | - | 701 | 3179 | 19 / 280 |
| burned plain | 24.2 | 3.12 | 2.65 | 5.78 | 0.20 | 0.13 | 0.14 | 1.50 | 8.26 | 0.46 | 5.17 | 1.86 | 646 | 908 | 3 / 210 |
| burned plain: running | 24.3 | - | - | - | - | - | - | - | - | - | - | - | 614 | 832 | 6 / 210 |
| geothermal caldera | 26.4 | 2.68 | 4.25 | 5.73 | 0.26 | 0.11 | 1.64 | 1.54 | 8.26 | 0.48 | 4.55 | 1.82 | 775 | 6079 | 20 / 287 |
| geothermal caldera: running | 27.1 | - | - | - | - | - | - | - | - | - | - | - | 848 | 7537 | 25 / 302 |
| glacial | 32.0 | 4.60 | 6.92 | 4.55 | 0.16 | 0.13 | 1.55 | 1.76 | 8.21 | 1.50 | 1.37 | 6.71 | 1573 | 7261 | 139 / 757 |
| glacial: running | 35.2 | - | - | - | - | - | - | - | - | - | - | - | 2110 | 8204 | 138 / 798 |
| taigas | 26.4 | 5.76 | 4.99 | 8.16 | 0.13 | 0.13 | 0.41 | 1.64 | 8.30 | 0.52 | 1.77 | 1.84 | 609 | 1287 | 7 / 184 |
| taigas: running | 27.4 | - | - | - | - | - | - | - | - | - | - | - | 620 | 1280 | 6 / 204 |
| rocky coastal | 20.0 | 2.63 | 3.41 | 5.72 | 0.09 | 0.00 | 0.07 | 1.51 | 8.23 | 0.53 | 0.52 | 1.95 | 447 | 1099 | 7 / 204 |
| rocky coastal: running | 20.4 | - | - | - | - | - | - | - | - | - | - | - | 437 | 1063 | 7 / 204 |
| mistward_castle: first hall | 20.9 | 0.02 | 2.09 | 7.76 | 0.05 | 0.30 | 0.16 | 1.78 | 8.19 | 3.85 | 0.22 | 2.58 | 377 | 112 | 2 / 31 |
| heaven_fortress: first hall | 20.9 | 0.02 | 1.93 | 8.74 | 0.05 | 0.30 | 0.33 | 1.90 | 8.19 | 3.12 | 0.22 | 2.40 | 238 | 99 | 2 / 31 |

### 3840x2160: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 32.6 | 28.6 | 15.2 | - | - | - | - | - | 0.21 | 0.74 |
| Brokenspire: square, noon | Development, crowd Medium | 29.0 | 31.3 | 25.7 | 4.10 | 6.95 | 1.74 | 0.15 | 0.18 | 0.29 | 0.77 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 36.5 | 25.8 | 11.6 | - | - | - | - | - | 0.15 | 0.31 |
| Brokenspire: square, midnight | Development, crowd Medium | 36.0 | 25.7 | 20.1 | 0.03 | 5.66 | 0.78 | 0.14 | 0.15 | 0.18 | 0.41 |
| Ashenreach: square, noon | Shipping, crowd Medium | 31.5 | 30.2 | 14.3 | - | - | - | - | - | 0.25 | 0.60 |
| Ashenreach: square, noon | Development, crowd Medium | 27.7 | 33.6 | 27.7 | 3.89 | 7.41 | 2.63 | 0.21 | 0.66 | 0.41 | 0.81 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 37.8 | 25.0 | 9.6 | - | - | - | - | - | 0.15 | 0.28 |
| Ashenreach: square, midnight | Development, crowd Medium | 34.6 | 27.3 | 19.6 | 0.03 | 4.90 | 0.98 | 0.23 | 0.19 | 0.18 | 0.39 |
| Graymourne: square, noon | Shipping, crowd Medium | 33.0 | 29.1 | 10.5 | - | - | - | - | - | 0.24 | 0.57 |
| Graymourne: square, noon | Development, crowd Medium | 29.5 | 32.3 | 21.6 | 4.55 | 7.06 | 2.47 | 0.13 | 0.18 | 0.35 | 0.76 |
| Graymourne: square, midnight | Shipping, crowd Medium | 31.2 | 30.8 | 11.5 | - | - | - | - | - | 0.24 | 0.39 |
| Graymourne: square, midnight | Development, crowd Medium | 31.4 | 30.3 | 22.5 | 0.02 | 5.34 | 3.10 | 0.20 | 0.18 | 0.31 | 0.52 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 32.4 | 29.6 | 11.6 | - | - | - | - | - | 0.37 | 0.49 |
| Vel Morrath: square, noon | Development, crowd Medium | 29.2 | 32.6 | 22.1 | 4.45 | 6.58 | 2.20 | 0.14 | 0.27 | 0.55 | 0.72 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 34.5 | 27.6 | 9.2 | - | - | - | - | - | 0.28 | 0.27 |
| Vel Morrath: square, midnight | Development, crowd Medium | 34.3 | 27.4 | 16.3 | 0.02 | 5.02 | 1.00 | 0.15 | 0.19 | 0.31 | 0.35 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 29.9 | 31.8 | 15.7 | - | - | - | - | - | 0.36 | 0.78 |
| Kethrys Spire: square, noon | Development, crowd Medium | 24.2 | 35.5 | 33.1 | 4.68 | 8.02 | 2.05 | 0.19 | 0.17 | 0.72 | 1.19 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 35.8 | 26.5 | 11.9 | - | - | - | - | - | 0.22 | 0.35 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 30.7 | 28.8 | 25.3 | 0.02 | 6.42 | 1.03 | 0.19 | 0.16 | 0.99 | 0.50 |
| Heaven: square, noon | Shipping, crowd Medium | 33.9 | 28.0 | 9.0 | - | - | - | - | - | 0.41 | 0.37 |
| Heaven: square, noon | Development, crowd Medium | 30.4 | 31.1 | 15.1 | 3.72 | 4.56 | 2.48 | 2.04 | 1.66 | 0.45 | 0.48 |
| Heaven: square, midnight | Shipping, crowd Medium | 39.1 | 24.2 | 7.0 | - | - | - | - | - | 0.19 | 0.18 |
| Heaven: square, midnight | Development, crowd Medium | 40.3 | 23.0 | 11.1 | 0.04 | 3.13 | 1.08 | 1.11 | 1.19 | 0.21 | 0.22 |

### 1920x1080: the runs side by side

#### Who costs what

The squares in each run at this resolution (the runs' builds, crowd settings and what was hidden).

| Place | Run | FPS | GPU ms | Game ms | shadows | base_nanite | skinning | hair_skin | translucency | townsfolk ms | crowd.step ms |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, noon | Shipping, crowd Medium | 33.1 | 28.9 | 14.0 | - | - | - | - | - | 0.22 | 0.69 |
| Brokenspire: square, noon | Development, crowd Medium | 29.3 | 32.0 | 25.0 | 4.07 | 5.78 | 1.32 | 0.24 | 0.18 | 0.29 | 0.92 |
| Brokenspire: square, midnight | Shipping, crowd Medium | 37.6 | 25.3 | 9.9 | - | - | - | - | - | 0.17 | 0.34 |
| Brokenspire: square, midnight | Development, crowd Medium | 35.4 | 26.3 | 19.9 | 0.04 | 5.68 | 0.92 | 0.23 | 0.15 | 0.44 | 0.46 |
| Ashenreach: square, noon | Shipping, crowd Medium | 33.3 | 28.5 | 12.6 | - | - | - | - | - | 0.27 | 0.68 |
| Ashenreach: square, noon | Development, crowd Medium | 31.5 | 29.8 | 22.6 | 3.98 | 5.08 | 1.26 | 0.12 | 0.17 | 0.32 | 0.95 |
| Ashenreach: square, midnight | Shipping, crowd Medium | 36.7 | 25.9 | 10.4 | - | - | - | - | - | 0.16 | 0.33 |
| Ashenreach: square, midnight | Development, crowd Medium | 32.6 | 28.1 | 23.7 | 0.02 | 5.05 | 1.21 | 0.18 | 0.17 | 0.17 | 0.51 |
| Graymourne: square, noon | Shipping, crowd Medium | 32.7 | 29.2 | 11.0 | - | - | - | - | - | 0.26 | 0.66 |
| Graymourne: square, noon | Development, crowd Medium | 30.4 | 31.3 | 20.0 | 4.06 | 6.90 | 2.15 | 0.13 | 0.11 | 0.32 | 0.70 |
| Graymourne: square, midnight | Shipping, crowd Medium | 34.6 | 27.7 | 10.6 | - | - | - | - | - | 0.25 | 0.39 |
| Graymourne: square, midnight | Development, crowd Medium | 31.1 | 30.7 | 21.7 | 0.02 | 5.33 | 3.08 | 0.15 | 0.19 | 0.34 | 0.42 |
| Vel Morrath: square, noon | Shipping, crowd Medium | 33.2 | 28.8 | 11.9 | - | - | - | - | - | 0.38 | 0.54 |
| Vel Morrath: square, noon | Development, crowd Medium | 29.5 | 31.4 | 25.3 | 4.80 | 5.61 | 2.45 | 0.16 | 0.16 | 0.63 | 0.75 |
| Vel Morrath: square, midnight | Shipping, crowd Medium | 36.7 | 25.9 | 10.3 | - | - | - | - | - | 0.26 | 0.29 |
| Vel Morrath: square, midnight | Development, crowd Medium | 35.4 | 26.4 | 18.9 | 0.02 | 4.74 | 1.09 | 0.18 | 0.17 | 0.26 | 0.38 |
| Kethrys Spire: square, noon | Shipping, crowd Medium | 29.8 | 32.2 | 14.1 | - | - | - | - | - | 0.39 | 0.50 |
| Kethrys Spire: square, noon | Development, crowd Medium | 26.3 | 35.3 | 30.0 | 5.21 | 7.50 | 2.46 | 0.16 | 0.17 | 0.59 | 0.90 |
| Kethrys Spire: square, midnight | Shipping, crowd Medium | 36.9 | 25.6 | 10.6 | - | - | - | - | - | 0.60 | 0.26 |
| Kethrys Spire: square, midnight | Development, crowd Medium | 31.0 | 28.0 | 24.7 | 0.02 | 5.07 | 1.06 | 0.19 | 0.15 | 0.34 | 0.47 |
| Heaven: square, noon | Shipping, crowd Medium | 35.4 | 26.8 | 9.2 | - | - | - | - | - | 0.46 | 0.43 |
| Heaven: square, noon | Development, crowd Medium | 30.7 | 30.7 | 16.8 | 3.16 | 4.55 | 2.39 | 2.06 | 1.50 | 0.57 | 0.52 |
| Heaven: square, midnight | Shipping, crowd Medium | 39.9 | 23.6 | 6.9 | - | - | - | - | - | 0.18 | 0.20 |
| Heaven: square, midnight | Development, crowd Medium | 37.3 | 24.7 | 13.5 | 0.04 | 3.55 | 0.98 | 2.10 | 1.82 | 0.25 | 0.25 |

## What list 27 changed (read from the sections above)

- **Lumen and the shadows at High** (PR 1, `rd.Quality27`): in the same package over the same places, the cities' squares at noon run 9 to 22 % faster (Shipping, 4K) and their homes 9 to 14 %; the glacial land and the autumn forests 18 to 24 %. The GPU's passes say why: at noon in a city Lumen takes 4.4 ms instead of 9.1 to 9.6 and the shadows 3.9 instead of 6.3 to 6.5. At midnight Lumen still saves 2.4 to 3.3 ms, but the frame rate is unchanged: the night's frames wait on something else.
- **The volcanoes** are lowered too and do not gain (21 FPS either way): their GPU takes 18 to 20 ms of a 48 ms frame. They are bound elsewhere (the game thread or the drawing thread), and lowering the light cannot help there.
- **Against list 26** (each package's run at High): the squares at noon +16 to +26 % (Shipping) and +10 to +16 % (Development), homes +7 to +17 %, streets at noon +9 to +14 %, the worst biomes +10 to +13 %, midnight +3 to +7 %; the other 52 biomes and the dungeons' first halls 0 to +1 %. The 4K Shipping square of Heaven read +85 %: list 26's run had a hitch there (18.3 FPS against 28.9 at 1080p). Midnight's gain is not PR 1's (Epic and High read alike at midnight in one package): it is the rest of list 27's changes or the runs' spread.
- **What the other PRs cost** (the docks' boxes, the products, the shove, the thatch's far shadows): no place lost more than 6 % against list 26 (Heaven's street at noon, -5 to -6 % at 1080p in both packages, and a gain at 4K in both).

## Town squares under 30 fps (4K, TSR; the user's of 2026-12-13)

Each city's square and the 12 m round it mapped point by point, every 6 m, four ways a point, at noon, full screen at 3840 x 2160 with the
game's defaults (TSR, the default quality and crowd) in the Shipping package (`-RDSquareMap`, `pipeline/square_fps.ps1`). The points,
the maps, the regions and their NPCs are in `docs/square_fps.md`; the raw lines in `SourceArt/perf16/squarefps_noon_4k*.txt`.

| City | Points | Under 30 | Under 25 | Under 20 | Slowest | Median | NPCs a 100 sq m within 10 m (under 25 / the rest) |
|---|---|---|---|---|---|---|---|
| Ashenreach | 125 | 4464 sq m (all but 1) | 3024 sq m | 360 sq m | 16.4 | 23.6 | 3.19 / 2.96 |
| Brokenspire | 130 | 4644 sq m (all but 1) | 4068 sq m | 0 | 21.6 | 23.9 | 2.97 / 0.77 |
| Graymourne | 125 | 4500 sq m (all) | 4212 sq m | 144 sq m | 19.6 | 22.2 | 3.16 / 0.68 |
| Heaven | 123 | 4392 sq m (all but 1) | 144 sq m | 0 | 24.6 | 26.7 | 4.70 / 3.14 |
| Kethrys Spire | 123 | 4356 sq m (all but 2) | 3816 sq m | 0 | 20.5 | 23.6 | 2.99 / 2.43 |
| Vel Morrath | 129 | 4608 sq m (all but 1) | 2880 sq m | 0 | 22.7 | 24.6 | 2.81 / 3.36 |

- **At 4K with TSR no square reaches 30**: 749 of 755 points are under it at their slowest way. Each square's middle point (the mean of its four
  ways) is within about a frame of list 16's 4K TSR `-RDPerf` square at noon: Brokenspire 25.4 against 26.3, Ashenreach 26.5 / 25.4,
  Graymourne 26.5 / 25.7, Kethrys Spire 25.5 / 24.5. Every `-RDPerf` run since 2026-12-08 is DLSS Ultra Performance
  (its info line "draws 33 %"), so this section is the only 4K TSR reading after lists 24 to 27.
- **The GPU sets the rate**: r squared 0.96 to 0.98 with the GPU's time in every city, 0.01 to 0.12 with the NPCs within 10 or 20 m. The
  NPCs drawn in the view go with it more (0.38 to 0.72), along with the stands and buildings a view into the square takes in; hidden
  outright, the crowd was worth 13 % at Brokenspire's square (the list 25 profile above).
- **Where it is under 20**: Ashenreach's is a 6 m strip along the square's west edge (17 to 19 facing north and west, the same in two
  games within a fps); Graymourne's four points read 19.6 to 19.9.
- **What the runs taught** (`docs/square_fps.md`'s "How it was measured"): a game maps three cities at most (the fifth city of a 4-hour
  game read 9 fps against 26 in a fresh one); the GPU has slow spells of seconds to minutes, so the points near a threshold or under 20
  were measured in a second game (averaged within 5 fps, the faster beyond); Brokenspire is drawn anew each game and is mapped in
  `-RDPerf`'s town (seed 16016).

## Dynamic resolution near the squares (4K, TSR; the user's of 2026-12-13, PR 3)

`rd.SquareDynRes` 1, on by default since PR 3 of `docs/square_dynres_plan.md`: within 12 m of a city's square the engine's dynamic
resolution draws between 35 % and the static share (50 % at 4K) under a 33.3 ms budget; elsewhere the static share as before. Measured
in the Shipping package at 3840 x 2160 with the game's defaults at noon, every point of every square (12 m apart, four ways), the rule on
against the rule parked (Enabled at the static share, which draws as off does) a few seconds apart at the same way. The report is
`docs/square_dynres.md`; the lines `SourceArt/perf16/squarefps_dynres_full1.txt`, `_full2.txt` and the fixed shares' `_shots_*.txt`.

| City | Points | At 30+ parked | At 30+ on | Median parked | Median on | Under 30 parked | Under 30 on | Drawn on (mean) |
|---|---|---|---|---|---|---|---|---|
| Ashenreach | 34 | 0 % | 56 % | 25.6 | 30.7 | 4896 sq m | 2160 sq m | 42 % |
| Brokenspire | 36 | 8 % | 69 % | 25.8 | 30.6 | 4752 sq m | 1584 sq m | 42 % |
| Graymourne | 35 | 0 % | 23 % | 24.2 | 29.0 | 5040 sq m | 3888 sq m | 40 % |
| Heaven | 34 | 12 % | 100 % | 27.7 | 31.6 | 4320 sq m | 0 | 45 % |
| Kethrys Spire | 34 | 6 % | 18 % | 24.8 | 28.5 | 4608 sq m | 4032 sq m | 41 % |
| Vel Morrath | 35 | 3 % | 74 % | 25.9 | 30.6 | 4896 sq m | 1296 sq m | 42 % |

- **The squares**: the area under 30 fps falls from 28512 to 12960 sq m (55 %); way by way the rule is faster in 727 of 831 ways (mean
  +1.5 to +3.5 fps a city, the GPU 1.7 to 4.6 ms a frame less). Graymourne and Kethrys Spire stay mostly under 30: the rule stops at its
  35 % floor there, and the fixed 35 % at their slowest points read 26.6 fps.
- **How much softer**: the pictures' still crops at 0.85 of the static share's sharpness (the mean gradient of the luminance, 45 crops;
  the same share drawn twice reads 0.97 to 1.23 of itself). Strips side by side in the report.
- **Everywhere else**: 40 m beyond each square's band the rule reads parked, drawn at the static share (12 readings of 12). A Development
  package's `-RDPerf` run (Brokenspire's square, street and home, the plains, pine forests and volcanoes, the castle's and fortress's
  first halls) logged the rule on in the square only, parked from the street on, and nothing at all in the two dungeons.
- **Every `-RDPerf` run after this one** draws the squares with the rule on unless run with `perf_mistward.ps1 -SquareDynRes 0`; the
  earlier squares' readings (including the TSR map above) are the static share's.
- **A switch of the most share is a slow spell**: the A/B's fixed shares change the rule's most share (50 to 42 %, 35 back to 50), and
  4 readings in 28 after each read the GPU at 1.3 to 2.9 times the parked one; play's own switch (parked to on and back, the most share
  always the static one) read none in 829.

## List 28: the biomes dressed

The Shipping package at 3840x2160 on NVIDIA GeForce RTX 3060, the game's defaults (DLSS Ultra Performance), noon, each place settled 20 s and measured 15 s: before the list (perf_LIST28_before_3840x2160.txt, 2026-12-14 08:47) and after it (perf_LIST28_after_3840x2160.txt, 2026-12-15 23:20), the same places (`perf_mistward.ps1 -PlacesFrom`; where the ground stands at another height the world's change of PR 4 moved it). A dressed biome's floor is 90% of its frame rate before the list ([the plan](improvements28_plan.md)).

| Biome | FPS before | FPS after | After / before | Floor | p99 ms before | p99 ms after | GPU ms before | GPU ms after |
|---|---|---|---|---|---|---|---|---|
| boreal pine forest | 41.3 | 43.5 | 105% | held | 26.2 | 24.9 | 23.2 | 22.0 |
| farms | 40.4 | 41.3 | 102% | held | 26.4 | 25.9 | 23.8 | 23.2 |
| grasslands | 41.6 | 41.9 | 101% | held | 26.4 | 25.2 | 23.1 | 22.8 |
| meadows | 44.0 | 46.6 | 106% | held | 24.6 | 22.7 | 21.7 | 20.5 |
| pine forests | 42.3 | 46.0 | 109% | held | 25.7 | 24.1 | 22.7 | 20.7 |
| plains | 41.6 | 41.3 | 99% | held | 26.0 | 26.0 | 23.1 | 23.3 |
| savannahs | 42.5 | 40.6 | 96% | held | 25.4 | 26.1 | 22.7 | 23.7 |
| taigas | 41.4 | 37.5 | 91% | held | 26.2 | 29.3 | 23.3 | 25.7 |
| temperate aspen | 45.0 | 44.3 | 98% | held | 24.6 | 24.3 | 21.3 | 21.5 |
| temperate autumn forests | 40.0 | 39.2 | 98% | held | 28.9 | 28.5 | 23.9 | 24.3 |

10 of 10 dressed biomes hold their floor.

The biomes the run before did not measure, after only (the jungles are new with the list's PR 4):

| Biome | FPS after | p99 ms | GPU ms |
|---|---|---|---|
| arctic regions | 41.4 | 25.6 | 23.2 |
| burned plain | 44.0 | 24.4 | 21.6 |
| canyon networks | 50.7 | 21.3 | 18.5 |
| canyons | 43.3 | 24.6 | 22.2 |
| coastal regions | 42.1 | 25.3 | 22.7 |
| cold steppes | 42.4 | 24.8 | 22.7 |
| geothermal caldera | 38.3 | 27.6 | 25.0 |
| glacial | 31.3 | 36.1 | 30.7 |
| highland moorland | 41.9 | 25.6 | 22.9 |
| hills | 40.5 | 26.1 | 23.8 |
| jungles (new) | 42.1 | 27.7 | 22.5 |
| marshes | 43.7 | 24.4 | 21.9 |
| mesas | 43.4 | 24.6 | 22.1 |
| mountains | 47.2 | 22.7 | 20.1 |
| mountains and peaks | 47.3 | 22.4 | 20.1 |
| rocky coastal | 53.9 | 20.1 | 17.6 |
| tundras | 41.0 | 26.1 | 23.2 |
| volcanic tundra | 41.1 | 25.7 | 23.2 |
| volcanoes | 22.6 | 49.2 | 18.8 |
| wetlands | 40.6 | 26.5 | 23.6 |

## List 29: the square at dawn and dusk

Written 2026-12-19 04:59 from the Shipping package's `-RDPerf` run (`pipeline/perf_mistward.ps1 -Dusk29 0|1 -Hours 7,11,17,18 -Clock -Only square:Brokenspire -PlacesFrom <one places file>`, `RD/RDList16.cpp`, `RD/RDList29h.cpp`), the editor closed, full screen, the same package run twice over the same places: **before** (`-RDDusk29=0`) and with **the dusk's rule** (`-RDDusk29=1`, the list of 2026-12-17's PR 9: the low sun's virtual shadow cache kept steady while the day's clock turns it, the still clutter cached as static shadow casters). Each square at 07:00, 11:00, 17:00 and 18:00 with the clock running while it is measured (the sun turning four times a second, as in play), settled 20 s and measured until 15 s and 300 frames had passed (at most 45 s), clear weather, her HUD hidden. FPS is the mean over the frames; p95 is the 95th percentile frame time in ms; GPU ms the engine's own GPU time. Each place's `dusk29|` line says the sun's height, its turns and the frames the rule held.

### 3840x2160

Measured (rd.Dusk29 1 2026-12-19 04:41 and rd.Dusk29 0 (as before) 2026-12-19 04:38) on NVIDIA GeForce RTX 3060, vertical sync off and no frame cap. rd.Dusk29 0 (as before): overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)); rd.Dusk29 1: overall quality level -1, screen percentage 33 (by group: res0 view3 aa3 shadow2 gi2 refl2 pp3 tex3 fx3 foliage3 shading3 upscaler 5,1,1,33.3,4,DLSS Ultra Performance (draws 33 %)).

| Place | Before FPS | Dusk29 FPS | Change | Before p95 ms | Dusk29 p95 ms | Before GPU ms | Dusk29 GPU ms | Where (km) | Biome there |
|---|---|---|---|---|---|---|---|---|---|
| Brokenspire: square, 7:00 | 31.9 | 30.4 | -5 % | 35.5 | 35.4 | 30.1 | 31.7 | 0.0, -0.1 | farms |
| Brokenspire: square, 11:00 | 28.6 | 33.2 | +16 % | 38.7 | 33.5 | 33.6 | 28.8 | 0.0, -0.1 | farms |
| Brokenspire: square, 17:00 | 26.4 | 27.8 | +5 % | 42.3 | 38.8 | 36.5 | 34.7 | 0.0, -0.1 | farms |
| Brokenspire: square, 18:00 | 24.9 | 25.8 | +4 % | 45.3 | 41.1 | 38.7 | 37.3 | 0.0, -0.1 | farms |

Over the 4 places measured in both: rd.Dusk29 0 (as before) 27.9 FPS on average, rd.Dusk29 1 29.3 (+5 %). In the cities' squares and streets alone: 27.9 against 29.3 (+5 %).

## List 29: before and after

The Shipping package at 3840x2160 on NVIDIA GeForce RTX 3060, the game's defaults (DLSS Ultra Performance), each place settled 20 s and measured 15 s: before the list (perf_LIST28_after_3840x2160.txt, 2026-12-15 23:20: list 28's package) and after it (perf_LIST29_after_3840x2160.txt, 2026-12-19 04:45), the same places (`perf_mistward.ps1 -PlacesFrom`; where the ground stands at another height the world's change of PRs 11 and 13 moved it). The volcanoes are NOT FAST under 25 frames a second ([the plan](improvements29_plan.md), PR 10).

The biomes the list changed:

| Place | Hour | FPS before | FPS after | After / before | p99 ms before | p99 ms after | game ms before | game ms after | GPU ms before | GPU ms after |
|---|---|---|---|---|---|---|---|---|---|---|
| biome burned plain | 12 | 44.0 | 41.9 | 95% | 24.4 | 25.3 | 4.1 | 4.8 | 21.6 | 22.8 |
| biome geothermal caldera | 12 | 38.3 | 39.2 | 102% | 27.6 | 27.0 | 4.7 | 4.5 | 25.0 | 24.5 |
| biome marshes | 12 | 43.7 | 44.0 | 101% | 24.4 | 24.3 | 3.9 | 3.4 | 21.9 | 21.8 |
| biome mountains and peaks | 12 | 47.3 | 44.6 | 94% | 22.4 | 24.1 | 2.0 | 2.2 | 20.1 | 21.4 |
| biome volcanic tundra | 12 | 41.1 | 41.8 | 102% | 25.7 | 25.6 | 7.2 | 4.8 | 23.2 | 22.9 |
| biome volcanoes | 12 | 22.6 | 51.3 | 227% | 49.2 | 21.0 | 14.2 | 3.8 | 18.8 | 18.4 |
| biome wetlands | 12 | 40.6 | 36.9 | 91% | 26.5 | 29.2 | 4.4 | 4.0 | 23.6 | 26.2 |
| run burned plain | 12 | 43.7 | 41.3 | 95% | 24.7 | 26.3 | 4.1 | 4.8 | 21.7 | 23.2 |
| run geothermal caldera | 12 | 36.6 | 37.7 | 103% | 30.0 | 29.5 | 4.8 | 4.8 | 26.1 | 25.4 |
| run marshes | 12 | 42.8 | 43.4 | 101% | 25.0 | 29.4 | 4.0 | 3.5 | 22.4 | 22.0 |
| run mountains and peaks | 12 | 48.9 | 46.3 | 95% | 22.4 | 24.3 | 2.2 | 2.4 | 19.4 | 20.6 |
| run volcanic tundra | 12 | 42.1 | 42.0 | 100% | 25.9 | 25.7 | 7.2 | 4.7 | 22.6 | 22.8 |
| run volcanoes | 12 | 22.2 | 49.2 | 222% | 58.0 | 22.0 | 14.9 | 4.0 | 19.4 | 19.2 |
| run wetlands | 12 | 41.3 | 40.7 | 99% | 26.2 | 28.7 | 4.3 | 3.7 | 23.2 | 23.6 |

The volcanoes after the list: 49.2 frames a second at the slowest of their places: FAST.

Every other place:

| Place | Hour | FPS before | FPS after | After / before | p99 ms before | p99 ms after | game ms before | game ms after | GPU ms before | GPU ms after |
|---|---|---|---|---|---|---|---|---|---|---|
| biome arctic regions | 12 | 41.4 |  | not measured after | 25.6 |  | 3.2 |  | 23.2 |  |
| biome boreal pine forest | 12 | 43.5 | 43.7 | 100% | 24.9 | 24.6 | 6.0 | 6.7 | 22.0 | 21.9 |
| biome canyon networks | 12 | 50.7 | 50.4 | 99% | 21.3 | 21.4 | 4.0 | 4.4 | 18.5 | 18.7 |
| biome canyons | 12 | 43.3 | 43.4 | 100% | 24.6 | 24.9 | 5.1 | 5.6 | 22.2 | 22.1 |
| biome coastal regions | 12 | 42.1 | 42.4 | 101% | 25.3 | 25.2 | 3.7 | 4.0 | 22.7 | 22.6 |
| biome cold steppes | 12 | 42.4 | 42.4 | 100% | 24.8 | 25.2 | 3.9 | 3.7 | 22.7 | 22.6 |
| biome farms | 12 | 41.3 | 41.5 | 100% | 25.9 | 25.5 | 5.8 | 5.6 | 23.2 | 23.1 |
| biome glacial | 12 | 31.3 | 28.1 | 90% | 36.1 | 83.2 | 13.3 | 16.4 | 30.7 | 33.4 |
| biome grasslands | 12 | 41.9 | 42.5 | 101% | 25.2 | 25.1 | 4.7 | 4.4 | 22.8 | 22.5 |
| biome highland moorland | 12 | 41.9 | 43.9 | 105% | 25.6 | 24.4 | 4.7 | 5.4 | 22.9 | 21.8 |
| biome hills | 12 | 40.5 | 42.1 | 104% | 26.1 | 25.8 | 4.1 | 4.4 | 23.8 | 22.9 |
| biome jungles | 12 | 42.1 | 42.0 | 100% | 27.7 | 27.9 | 5.1 | 4.8 | 22.5 | 22.7 |
| biome meadows | 12 | 46.6 | 46.4 | 100% | 22.7 | 23.6 | 4.8 | 4.7 | 20.5 | 20.6 |
| biome mesas | 12 | 43.4 | 43.6 | 100% | 24.6 | 24.6 | 5.2 | 5.6 | 22.1 | 21.9 |
| biome mountains | 12 | 47.2 | 45.8 | 97% | 22.7 | 23.4 | 2.4 | 2.6 | 20.1 | 20.8 |
| biome pine forests | 12 | 46.0 |  | not measured after | 24.1 |  | 4.7 |  | 20.7 |  |
| biome plains | 12 | 41.3 | 41.3 | 100% | 26.0 | 26.0 | 6.7 | 7.5 | 23.3 | 23.2 |
| biome rocky coastal | 12 | 53.9 | 54.1 | 100% | 20.1 | 19.9 | 2.4 | 2.6 | 17.6 | 17.5 |
| biome savannahs | 12 | 40.6 | 40.4 | 100% | 26.1 | 26.3 | 4.9 | 4.9 | 23.7 | 23.8 |
| biome taigas | 12 | 37.5 | 36.1 | 96% | 29.3 | 29.8 | 3.8 | 4.1 | 25.7 | 26.8 |
| biome temperate aspen | 12 | 44.3 | 45.2 | 102% | 24.3 | 23.9 | 4.5 | 4.9 | 21.5 | 21.1 |
| biome temperate autumn forests | 12 | 39.2 | 39.1 | 100% | 28.5 | 29.2 | 4.7 | 4.8 | 24.3 | 24.4 |
| biome tundras | 12 | 41.0 | 41.1 | 100% | 26.1 | 26.2 | 6.9 | 7.3 | 23.2 | 23.3 |
| hall heaven_fortress | 12 | 55.4 | 55.2 | 100% | 19.4 | 19.4 | 2.3 | 2.3 | 17.2 | 17.2 |
| hall mistward_castle | 12 | 54.6 | 54.3 | 99% | 19.8 | 19.9 | 3.5 | 3.5 | 17.3 | 17.5 |
| home Ashenreach | 12 | 40.4 | 41.3 | 102% | 28.7 | 27.6 | 11.5 | 12.9 | 23.6 | 23.0 |
| home Brokenspire | 12 | 40.6 | 40.3 | 99% | 28.3 | 29.2 | 10.7 | 10.8 | 23.4 | 23.7 |
| home Graymourne | 12 | 39.4 | 39.8 | 101% | 29.3 | 31.1 | 10.0 | 11.2 | 24.3 | 23.9 |
| home Heaven | 12 | 44.6 | 42.4 | 95% | 25.6 | 28.8 | 8.0 | 8.3 | 21.0 | 22.3 |
| home Kethrys Spire | 12 | 41.6 | 43.5 | 105% | 27.3 | 29.2 | 10.7 | 12.7 | 22.9 | 21.8 |
| home Vel Morrath | 12 | 42.2 | 38.5 | 91% | 27.2 | 29.8 | 8.8 | 9.9 | 22.6 | 24.6 |
| run arctic regions | 12 | 41.1 | 41.5 | 101% | 25.7 | 25.9 | 3.1 | 3.4 | 23.3 | 23.1 |
| run boreal pine forest | 12 | 43.0 | 42.3 | 98% | 25.3 | 25.7 | 5.8 | 6.6 | 22.1 | 22.6 |
| run canyons | 12 | 44.0 | 44.2 | 100% | 24.4 | 24.6 | 4.8 | 5.3 | 21.8 | 21.6 |
| run coastal regions | 12 | 40.8 | 40.9 | 100% | 26.1 | 26.3 | 3.5 | 3.9 | 23.5 | 23.5 |
| run cold steppes | 12 | 40.4 | 40.5 | 100% | 26.7 | 26.6 | 3.8 | 3.8 | 23.8 | 23.7 |
| run farms | 12 | 40.6 | 40.7 | 100% | 26.3 | 26.4 | 5.8 | 5.5 | 23.6 | 23.6 |
| run glacial | 12 | 32.0 | 30.3 | 95% | 39.1 | 42.9 | 13.9 | 15.5 | 29.9 | 31.6 |
| run grasslands | 12 | 42.0 | 41.9 | 100% | 25.5 | 25.7 | 5.0 | 4.8 | 22.8 | 22.9 |
| run highland moorland | 12 | 41.2 | 43.0 | 104% | 26.3 | 24.9 | 5.1 | 5.5 | 23.2 | 22.3 |
| run hills | 12 | 42.7 | 43.3 | 101% | 26.3 | 26.2 | 4.2 | 4.3 | 22.5 | 22.1 |
| run jungles | 12 | 39.6 | 39.6 | 100% | 30.2 | 30.2 | 5.1 | 4.9 | 24.0 | 24.1 |
| run meadows | 12 | 46.4 | 46.3 | 100% | 23.4 | 23.4 | 4.6 | 4.5 | 20.6 | 20.6 |
| run mesas | 12 | 43.2 | 43.5 | 101% | 25.2 | 25.0 | 5.6 | 6.2 | 22.1 | 21.9 |
| run mountains | 12 | 48.6 | 48.0 | 99% | 22.9 | 23.2 | 2.3 | 2.4 | 19.6 | 19.7 |
| run pine forests | 12 | 43.0 | 43.3 | 101% | 26.0 | 25.4 | 4.6 | 4.5 | 22.2 | 22.1 |
| run plains | 12 | 45.5 | 45.5 | 100% | 25.6 | 25.6 | 6.5 | 7.0 | 21.0 | 21.0 |
| run rocky coastal | 12 | 51.7 | 51.4 | 99% | 20.8 | 21.1 | 2.3 | 2.5 | 18.4 | 18.4 |
| run savannahs | 12 | 38.8 | 38.6 | 99% | 28.0 | 28.3 | 4.5 | 4.7 | 24.8 | 24.9 |
| run taigas | 12 | 42.7 | 42.7 | 100% | 26.9 | 28.3 | 4.9 | 5.3 | 22.4 | 22.5 |
| run temperate aspen | 12 | 43.1 | 43.5 | 101% | 25.4 | 25.2 | 4.5 | 4.8 | 22.2 | 22.0 |
| run temperate autumn forests | 12 | 39.3 | 39.2 | 100% | 28.8 | 29.4 | 5.5 | 5.6 | 24.2 | 24.3 |
| run tundras | 12 | 40.9 | 40.8 | 100% | 26.4 | 26.6 | 7.3 | 7.8 | 23.3 | 23.4 |
| square Ashenreach | 0 | 39.4 | 39.0 | 99% | 28.4 | 31.8 | 9.8 | 9.9 | 23.9 | 24.0 |
| square Ashenreach | 12 | 29.0 | 28.5 | 98% | 38.8 | 54.4 | 14.5 | 15.5 | 33.0 | 33.2 |
| square Brokenspire | 0 | 39.8 | 39.8 | 100% | 27.8 | 29.5 | 9.1 | 9.4 | 23.8 | 23.9 |
| square Brokenspire | 12 | 33.3 | 33.5 | 101% | 35.3 | 35.9 | 13.2 | 13.4 | 28.6 | 28.6 |
| square Graymourne | 0 | 32.9 | 34.2 | 104% | 33.6 | 33.5 | 10.5 | 11.1 | 29.1 | 28.1 |
| square Graymourne | 12 | 33.6 | 31.4 | 93% | 33.8 | 36.3 | 9.9 | 10.9 | 28.5 | 30.4 |
| square Heaven | 0 | 42.9 | 38.1 | 89% | 26.1 | 34.4 | 6.1 | 7.0 | 21.9 | 24.8 |
| square Heaven | 12 | 33.6 | 33.9 | 101% | 34.8 | 36.9 | 8.8 | 8.9 | 28.3 | 27.9 |
| square Kethrys Spire | 0 | 37.8 | 36.1 | 96% | 30.7 | 34.2 | 12.4 | 12.6 | 25.0 | 26.3 |
| square Kethrys Spire | 12 | 30.4 | 27.9 | 92% | 38.7 | 44.1 | 15.7 | 16.9 | 31.5 | 34.4 |
| square Vel Morrath | 0 | 36.4 | 33.0 | 91% | 29.4 | 40.0 | 8.3 | 9.9 | 26.2 | 28.8 |
| square Vel Morrath | 12 | 32.8 | 30.6 | 93% | 34.9 | 40.7 | 11.8 | 12.6 | 29.3 | 31.0 |
| street Ashenreach | 0 | 43.4 | 40.8 | 94% | 25.0 | 26.8 | 8.8 | 9.6 | 21.9 | 23.5 |
| street Ashenreach | 12 | 38.9 | 37.1 | 95% | 28.2 | 30.0 | 10.5 | 11.0 | 24.6 | 25.8 |
| street Brokenspire | 0 | 40.7 | 39.9 | 98% | 26.2 | 27.1 | 9.3 | 9.9 | 23.4 | 24.0 |
| street Brokenspire | 12 | 34.8 | 34.3 | 99% | 32.0 | 32.7 | 12.3 | 13.1 | 27.5 | 27.9 |
| street Graymourne | 0 | 41.2 | 41.6 | 101% | 26.0 | 25.9 | 7.9 | 8.3 | 23.1 | 22.9 |
| street Graymourne | 12 | 38.6 | 38.7 | 100% | 29.2 | 29.0 | 9.4 | 9.6 | 24.7 | 24.6 |
| street Heaven | 0 | 44.5 | 41.0 | 92% | 24.2 | 26.4 | 7.8 | 7.3 | 20.8 | 23.0 |
| street Heaven | 12 | 40.8 | 40.4 | 99% | 27.2 | 27.9 | 8.7 | 7.9 | 23.0 | 23.5 |
| street Kethrys Spire | 0 | 42.6 | 41.1 | 96% | 25.4 | 26.3 | 8.5 | 9.5 | 21.9 | 23.1 |
| street Kethrys Spire | 12 | 38.2 | 36.4 | 95% | 29.7 | 31.9 | 10.8 | 12.1 | 25.0 | 26.2 |
| street Vel Morrath | 0 | 41.1 | 39.6 | 96% | 26.1 | 27.4 | 8.7 | 9.8 | 23.1 | 24.1 |
| street Vel Morrath | 12 | 34.7 | 33.3 | 96% | 32.8 | 39.9 | 10.7 | 12.0 | 27.5 | 28.6 |

89 places measured in both: after / before from 89% to 227%, the median 100%.

## List 30: the squares measured again (4K, DLSS Ultra Performance; the list of 2026-12-19, PR 8)

The user's list asked why Graymourne's square was under 10 frames a second, why Vel Morrath's was slower from 17:00 to 17:16, and why Brokenspire's and Heaven's read 24 from 12:00 to 13:00. Every run below is a Shipping package at 3840 x 2160 with `-Upscaler 5` and list 28's after-run's places (`-PlacesFrom perf_LIST28_after_3840x2160.txt`), the raw lines in `claude_ue5/SourceArt/perf16/perf_L30_*.txt`.

**Graymourne: list 27's, gone by list 29.** The three packages, each at its fixed seed, the squares at noon, one game each:

| Square | list 27 | list 28 | list 29 |
|---|---|---|---|
| Brokenspire | 23.3 | 21.4 | 25.9 |
| Graymourne | **9.7** (its 95th percentile frame 152 ms) | 15.6 | 26.6 |
| Vel Morrath | 26.6 | 27.7 | 26.1 |
| Heaven | 31.0 | 32.6 | 31.0 |

**Vel Morrath at 17:00: not slower in a fresh game.** list 29's run of the four squares at 12, 13 and 17 with the clock running read Vel Morrath at 10.0, 12.7 and 8.8 (its render thread 42 to 56 ms), but it was the third city of that game; Brokenspire and Graymourne before it read 22.6 to 24.6 and Heaven after it 29.7 to 30.3. Measured first in a game, the square at 12 and 17 (the clock running unless said; `SquareDynRes 0` in these eight, list 30's Development package):

| Run | 12:00 | 17:00 |
|---|---|---|
| the hour held | 30.6 | 28.0 |
| the clock running | 28.9 | 30.3 |
| no procession (`rd.Procession25 0`) | 28.2 | 28.8 |
| no events (`rd.Events24 0`) | 30.5 | 30.2 |
| no square director (`rd.Director24 0`) | 28.4 | 28.7 |
| `rd.Dusk29 1` | 29.8 | 27.0 |
| the sun's shadow cache off | 28.3 | 27.6 |
| the same, the hour held | 27.9 | 26.8 |

No switch moves it past the runs' own spread, and 17:00 is no slower than noon. The holy city's schedule at 17:00 (its procession and crier) was among the switches: NOT SHOWN to cost.

**Brokenspire and Heaven at noon: 30 to 35 when first in a game.** One game a package, Brokenspire then Vel Morrath, the clock running:

| Package | Brokenspire 12 / 17 | Vel Morrath 12 / 17 |
|---|---|---|
| list 29, `rd.SquareDynRes 1` (the default) | 30.0 / 30.9 | 29.7 / 28.7 |
| list 29, `rd.SquareDynRes 0` | 34.3 / 30.0 | 31.6 / 29.8 |
| list 30's Development package, `rd.SquareDynRes 1` | 31.3 / 29.4 | 30.6 / 28.8 |

The 24 the user saw is within what one package reads from one game to another (Brokenspire's noon 23.3 to 34.9 over this PR's runs of list 27's and list 29's packages, 21.4 in list 28's); the hour is not what moves it.

**The long game.** `docs/square_fps.md` had seen a game slow the GPU (9 fps four hours in at 98 W, against 26 fresh at 159 W). An hour's game of every city and biome on list 29's package (2026-12-20, 14:53 to 15:52, `perf_L30_long_3840x2160.txt`) with nvidia-smi every 2 s did not slow: the squares read 28.9 to 34.9 at noon in the order they came (Brokenspire 34.9 first, Heaven 33.7 sixth), the busy samples drew 159 to 166 W in every tenth of the hour (peak 170, throttled by the power cap alone), the SM clock 1.9 GHz, the video memory 9.6 to 11.5 of 12 GB with no climb, and no sample run of 10 s was 90 % busy under 70 % of the peak power. The slow spells are NOT REPRODUCED; `perf_mistward.ps1 -GpuLog` now logs the GPU beside any run, so the next one says whether it was memory, clocks or power.

**Fixes:** none. No switch, hour or list was shown to cost in a fresh game. The squares' frame rate the user saw is the game's state (a long or slowed game), not a list's change.

## The TODO's performance work (4K, DLSS Ultra Performance; 2026-12-23)

The performance entries of [TODO.md](../TODO.md) worked through. Every run is a Development package at 3840 x 2160 on the RTX 3060 (`perf_mistward.ps1 -Upscaler 5 -SquareDynRes 0 -Cvars ...`), old and new behaviour by switch in the same package, games one after another in the order old, new, old, new; the raw lines are in `claude_ue5/SourceArt/perf16/perf_P31_*_3840x2160.txt`. A Development package is a little slower than a Shipping one: read the differences.

**The squares at noon** (`rd.NpcRT31`: people more than 12 m away left out of the ray tracing scene; the two games each way):

| Square | Old | New | Change |
|---|---|---|---|
| Ashenreach | 27.6 / 28.1 | 31.6 / 31.4 | +13 % |
| Graymourne | 29.3 / 31.0 | 32.9 / 32.8 | +9 % |
| Kethrys Spire | 27.9 / 26.0 | 31.5 / 29.5 | +13 % |

The GPU's frame is 2.3 to 2.6 ms shorter, the game thread's 3 ms, the render thread's 3 to 4.5 ms.

**The squares at 18:00** (`rd.SunLow31`: the sun lets go of the ground as it sinks and casts no shadow at the horizon) **and the wetlands at noon** (`rd.WaterFxEnd31`: a splash told to end):

| Place | Old | New | Change | GPU ms, old | GPU ms, new | What went |
|---|---|---|---|---|---|---|
| Brokenspire's square, 18:00 | 28.3 / 28.0 | 35.3 / 36.0 | +27 % | 33.4 / 33.1 | 26.2 / 26.2 | the shadows 7.3 ms to 0.03 |
| Kethrys Spire's square, 18:00 | 25.8 / 26.0 | 28.9 / 30.5 | +15 % | 35.9 / 35.7 | 29.5 / 28.7 | the shadows 8.9 ms to 0.06 |
| Wetlands, noon | 33.5 / 31.9 | 39.1 / 39.1 | +20 % | 28.6 / 30.1 | 24.4 / 24.4 | the translucency 4.4 ms to 0.2 |

The wetlands' gain is the splash she makes as she is put down in the water: ground she has not splashed in was never that slow.

**The hitches:**

- **The light's quality changed at a city's gate** (`rd.QualityQuiet31`): the call on the game thread took 104 to 186 ms and takes 0.4 to 0.8. The walk through a gate itself was not filmed in the package; the change was read as she left a city for the wetlands, among the frames of the journey.
- **A city's clutter laid as it comes** (`rd.ClutterFast31`, `rd.ClutterSliceMs31`): its longest frame's share went from 2043 to 55 ms in Graymourne, 621 to 59 in Brokenspire, 417 to 39 in Ashenreach, 419 to 41 in Kethrys Spire (29 to 56 ms in the four games above).

**Measured and found to cost nothing that shows:** Heaven's textured gondolas (35.4 / 34.6 with, 34.5 / 34.8 without), the thatch's far light (35.9 / 34.2 with, 34.1 / 35.1 without at noon), the marshes' wet ground (35.6 with and without). Two wild villages with TSR: 26.5 and 29.1 in Immersive Interiors, 28.9 and 30.2 in Closed Structures.

**What is left at 18:00:** the clouds, about 3 ms of the frame (without them 29.9 against 26.5 in Brokenspire, 28.7 against 25.5 in Kethrys Spire, one game each).

**A correction to the sections above:** until this day `perf_mistward.ps1`'s `-PlacesFrom` was overwritten by the first run's places for every place that run had (PowerShell's variables ignore case, and the script's own `$placesFrom` was the parameter). The runs of the lists of 2026-12-17 and 2026-12-19 that say they stood at list 28's places stood at that first run's instead, both sides of each comparison alike.

## List 31: the four cities' new looks (4K, DLSS Ultra Performance; 2026-12-25)

The Shipping packages before ([TODO's performance work](#the-todos-performance-work-4k-dlss-ultra-performance-2026-12-23), `builds\perf31`) and after ([improvements31.txt](improvements31.txt), `builds\list31`),
3840 x 2160 on the RTX 3060, two games each (`perf_mistward.ps1 -Upscaler 5 -SquareDynRes 0`, the same places; `SourceArt/perf16/perf_L31_old_a`, `old_b`, `new_c`, `new_d`):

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

No place is slower by its two games' mean; the list's budget was 5 % a city. Two readings of one build differ by up to 10 % (Ashenreach's square at noon: 36.3 and 32.9), so the small gains are not claimed;
Graymourne's 8 to 9 % stands over both of its earlier readings at every place. It comes with the new looks: with them switched off in the first cook of `builds\list31` (`perf_L31_new_off_a`) Graymourne reads like the old build (35.7, 39.3 and 42.2). Which part of them brings it (the thinner fog, the new fronts) was not measured.

**Six wild places** (the lava, the volcanoes' plants and the rest of the wilds; asked because the package's repeated walk ran at 60 to 88 frames a second against 118 to 142 in list 30's, by another way and weather):

| Place at noon | Before (two games) | After | Change | GPU ms, before | after |
|---|---|---|---|---|---|
| grasslands | 44.9 / 45.0 | 44.0 / 45.2 | -1 % | 21.22 / 21.18 | 21.62 / 21.07 |
| marshes | 39.6 / 41.4 | 41.7 / 40.9 | +2 % | 24.19 / 23.19 | 23.05 / 23.54 |
| volcanoes | 56.8 / 56.3 | 56.0 / 55.4 | -2 % | 16.46 / 16.59 | 16.71 / 16.93 |
| boreal pine forest | 44.3 / 45.1 | 45.4 / 44.4 | +0 % | 21.42 / 21.15 | 20.96 / 21.30 |
| burned plain | 41.5 / 44.0 | 44.1 / 43.0 | +2 % | 22.94 / 21.65 | 21.67 / 22.19 |
| geothermal caldera | 40.8 / 42.4 | 42.3 / 41.4 | +1 % | 23.39 / 22.58 | 22.66 / 23.13 |

All within 2 %. The volcanoes' two readings after are both under the two before, by 0.3 to 1.4 frames a second.

## List 32: the two new lands and the villages (4K, DLSS Ultra Performance; 2026-12-26)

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

## List 33: the wasteland's forts, camps and villages, the forge windows (4K, DLSS Ultra Performance; 2026-12-27)

The Shipping packages before (`builds\list32`) and after ([improvements33.txt](improvements33.txt), `builds\list33`), 3840 x 2160 on the RTX 3060, two games each, turn about
(`perf_mistward.ps1 -Upscaler 5 -SquareDynRes 0`, the same places in the same world; `SourceArt/perf16/perf_L33_old_a`, `old_b`, `new_a`, `new_b`):

| Place | Before (two games) | After | Change | GPU ms, before | after |
|---|---|---|---|---|---|
| Ashenreach, square, 12:00 | 37.0 / 37.3 | 35.3 / 38.1 | -1 % | 25.8 / 25.6 | 26.9 / 25.0 |
| Graymourne, square, 12:00 | 40.2 / 41.2 | 39.7 / 37.8 | -5 % | 23.8 / 23.2 | 24.1 / 25.1 |
| Vel Morrath, square, 12:00 | 35.2 / 35.9 | 35.1 / 36.1 | +0 % | 26.9 / 26.5 | 27.1 / 26.2 |
| Kethrys Spire, square, 12:00 | 35.4 / 35.5 | 34.7 / 35.3 | -1 % | 26.7 / 26.8 | 27.4 / 26.8 |
| grasslands, biome, 12:00 | 46.1 / 45.3 | 46.0 / 44.2 | -1 % | 20.7 / 21.2 | 20.7 / 21.6 |
| marshes, biome, 12:00 | 43.3 / 43.8 | 43.3 / 44.2 | +0 % | 22.2 / 22.0 | 22.2 / 21.7 |
| dinosaur steppes, biome, 12:00 | 43.6 / 44.4 | 43.6 / 44.4 | +0 % | 22.1 / 21.7 | 22.0 / 21.7 |
| wasteland, biome, 12:00 | 45.6 / 45.9 | 45.5 / 46.5 | +1 % | 21.1 / 20.9 | 21.1 / 20.6 |
| wasteland, run, 12:00 | 44.5 / 44.8 | 44.5 / 45.4 | +1 % | 21.5 / 21.5 | 21.6 / 21.1 |

No change is claimed. Nothing of this list is in Graymourne, and the builds before it read 37.1 to 41.2 there over two days, so its -5 % is within what one place reads from game to game.

The new places at the same 4K settings, each game counted for 15 seconds (`SourceArt/perf16/wasteland33_3840x2160.txt`):

| Place | Frames a second (two games) | With its switch at 0 |
|---|---|---|
| before a raiders' fort | 45.8 / 45.7 | 37.4 / 35.3 (a small fort) |
| before a scavengers' camp | 46.2 / 46.3 | 48.2 / 48.3 (a small camp) |
| a wasteland village | 41.8 / 43.9 | not measured (the command finds no such village then) |
| the wasteland while the game records itself | 40.7 / 40.7 | 43.3 / 43.2 (not recording): recording costs about 6 % |

The switch at 0 puts her before the nearest small one, which may be another place with another view, so the two columns are not the cost of the size alone.

## List 34: Kethrys Spire, Heaven and the graphics card's memory (4K, DLSS Ultra Performance; 2026-12-29)

The user's: "the performance in kethrys town square has dropped to 20fps"; "in heaven, after pressing escape and waiting a few minutes, the performance drops to below 20fps, when going back to the game". Measured with a Shipping
game off screen at 3840 x 2160 with the user's settings (RTX 3060, 12 GB; the desktop itself holds 1.4 GB of it), `-RDPauseTest`.

| What | Frames a second |
|---|---|
| Kethrys Spire's square, a fresh game | 35 to 37 |
| the same without one feature of the square at a time (performers, director, walkers, lights, list 31's looks, the crowd) | 34 to 39 |
| Heaven before the Escape menu, in it for 300 s, after it | 50 to 51, 51 to 54, 48 to 50 |
| three rounds of Ashenreach, Kethrys Spire and Heaven, 14 minutes | 42 to 47, 36 to 41, 46 to 53: no fall from round to round |
| Kethrys Spire while another program holds 1 / 2 / 3 GB of the card | 35 / 34 / 32, then 21 to 22 |
| Heaven while another program holds 1 / 2 / 3 GB | 48 / 49 / 43 |

**What fills the card** (Kethrys Spire, `rhi.DumpResourceMemory`): 9.0 to 9.8 GB in all. Streamed textures 2.4 GB (the pool a town is given, `rd.HvPoolMB23`), the bodies' and pieces' meshes and skinned positions 2.1, ray tracing's
structures 0.8, Nanite's pool 0.7, render targets and what DLSS keeps 0.7, textures that never leave 0.4, Lumen 0.4, shadows 0.35. Windows gives the game about 10.5 GB while nothing else wants any, 7.0 to 7.7 GB while another
program holds 3.3.

**The cure** (`rd.Vram34`), another program holding 3.3 GB, Kethrys Spire:

| | Frames a second |
|---|---|
| before the other program came | 35.5 |
| as it came: the pool 2400 to 900 MB within five seconds | 10, then 15 to 17 for a minute |
| from 70 seconds on, the memory still held | 35 to 37 |
| `rd.Vram34 0` (the pool 2400 again) | 27, then 19 |
| `rd.Vram34 1` again | 18 to 22 for 50 seconds, 24 to 29 after that (the measure ended at 80) |

In the package's checks of that day (its own small window; the check counts the card as 6 GB smaller now, 4 GB was no shortage in the last package): Heaven 74.1 before two minutes of the Escape menu and 73.0 after; with the card counted as 4 GB smaller (`rd.Vram34Less 4000`) the pool gave up 1500 MB and had it all back 90 seconds after.

The other program took its 3.3 GB at once, which is the worst that can happen. The textures are softer while the pool is small. `987 texsize` holds the townsfolk's 252 textures to 2048 pixels, so that less is asked for (its gain is measured
in the list's package).

**Arriving** (`rd.Cover34`; one journey each): 5 to 10 seconds after the cover lifts, before and after: Kethrys Spire 32 / 35, Ashenreach 28 / 27, Heaven 15 / 40.

### The squares in long games, and the room kept on the card (2026-12-31)

`-RDPerf`, six squares in one game, 3840 x 2160, frames a second. "As first built" is this list's package before `rd.Vram34HeadMB`; four of its eight games had `rd.Vram34`'s numbers written beside them, two with it on and two off.

| Square at noon | List 33's build (6 games) | This list's, as first built (8 games) | This list's, with the room kept (4 games) |
|---|---|---|---|
| Brokenspire | 33.1 to 38.8 | 33.7 to 38.6 | 37.6 to 39.3 |
| Ashenreach | 25.7 to 36.9 | 29.3 to 37.9 | 38.7 to 40.1 |
| Graymourne | 37.5 to 41.0 | **25.5** to 41.0 | 39.5 to 41.1 |
| Vel Morrath | 26.1 to 33.8 | **10.7** to 35.2 | 35.7 to 36.5 |
| Kethrys Spire | 27.6 to 35.3 | **23.2** to 35.1 | 34.0 to 35.1 |
| Heaven | 34.6 to 37.4 | **10.5** to 34.9 | 33.8 to 34.8 |
| Games with a square under 25 | 0 of 6 | 7 of 8 | 0 of 4 |

**What a slow spell is.** It begins as she comes to a city, stays while she is there and was gone at the next. Draws, triangles and bodies are the same as in a normal spell; the GPU's frame takes 42 to 134 ms against 27 to 28. The card's clock stays at 1.95 GHz.
The game used 8.8 to 9.6 GB, Windows said it might have 10.4, and 50 to 80 MB more than usual lay outside the card: under the 150 MB at which `rd.Vram34` acts. In fresh games of two to four squares it was not seen.

| | Games with a square under 25 | Lowest square |
|---|---|---|
| As first built, `rd.Vram34` on or off | 7 of 8 | 10.5 |
| The card counted as 2.5 GB smaller (`rd.Vram34Less 2500`: the pool 900 MB, 8.1 GB used) | 0 of 3 | 34.1 |
| `rd.Vram34HeadMB` 2400, the default now (the same pool, 8.1 GB used) | 0 of 4 | 33.8 |
| List 33's build | 0 of 6 | 25.7 |

The textures asked for no more than the 900 MB pool held (0 MB short in every reading), and the pictures' sharpness was the same within the spread between games. The room is taken only while that is so: a texture short of its place gets the memory back.
The likely reason, not proved: while one city goes and the next comes the game needs more than the card has for a moment, and something every frame reads is put into the computer's memory and left there.

| Region at noon | List 33's build (1 game) | This list's (2 games) |
|---|---|---|
| Grasslands | 44.9 | 45.6, 44.2 |
| Pine forests | 47.0 | 48.0, 47.0 |
| Marshes | 43.8 | 44.7, 43.1 |
| Volcanoes | 54.5 | 55.5, 52.1 |
| Dinosaur steppes | 45.4 | 42.4, 43.4 |
| Wasteland | 45.1 | 45.7, 46.3 |
