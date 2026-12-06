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