# The cities' kits and their data (the list of 2026-12-24, PRs 6 to 15)

Each city has a Blender kit (`pipeline/blender_numpy/<kit>31.py`, on `kit31.py`; `holy31.py` is the first) and a data file here,
`city_<name>31.json`, which `pipeline/unreal/984_cities31.py <name>` reads: it imports the kit's meshes and writes the generator's pieces and the tables
of `RD/RDCity31.h` (`FRDCitySet31`, `FRDCityDress31`, `FRDCityFacing31`; what each field means is written there).

Units are cm and degrees **in Unreal's frame**: +X the piece's front, +Z up; Blender's Y is Unreal's -Y.

```json
{
 "plan": 2, "prefix": "Forge31", "kit": "forge31", "dir": "kits/forge",
 "pieces":  {"Forge31F.Wall": {"mesh": "F_Wall", "collision": true}},
 "facings": [{"kinds": ["workshop"], "names": ["Forge31F"]}],
 "dress":   [{"kinds": ["workshop"], "pieces": ["Forge31.Stack"], "at": "ridge", "share": 0.8, "fill": 1, "z": 0, "from_top": false, "out": 0,
              "scale": 1, "fit_width": 0, "fit_share": 0.62, "collision": false, "min_storeys": 0, "boarded": false,
              "candelas": 0, "color": [1, 0.6, 0.28], "light_at": [0, 0, 0], "radius": 700}],
 "sets":    [{"id": "giant_forge", "pieces": ["Forge31.GiantA"], "where": "behind", "count": 1, "size": [2100, 1800], "apart": 3000, "collision": true,
              "parts": [{"piece": "Forge31.Ladle", "at": [0, 0, 900], "rot": [0, 0, 0], "scale": 1, "motion": "pour", "axis": [1, 0, 0], "speed": 3, "amp": 65,
                         "candelas": 0, "color": [1, 0.45, 0.15], "radius": 900, "fx": "", "fx_reach": 6000}]}]
}
```

- **A facing's pieces** are the house's wall modules under the facing's name: `Wall`, `WallWindow`, `WallWindow2`, `Doorway`, `Pillar`, `Roof`,
  `RoofTrim`, `RoofEndL`, `RoofEndR`, `GableNeg`, `GablePos`, `Floor`, and, for a flat roof in place of the gable, `FlatRoof` (a 3 m tile at the walls' top),
  `Parapet` (a 3 m bay) and `ParapetCorner`. What a facing leaves out stays the town's own piece. A module is 3 m wide and 3 m a storey: its line
  at x 0, the outside +X, its middle at y 0, its foot at z 0, its inner face 20 cm in; what stands out of the wall 20 to 50 cm. A window's hole goes
  through (the stage `951 windows` fills it); `WallUp`, `WallWindowUp`, `WallWindow2Up` and `PillarUp`, where a facing has them, are the storeys over the
  ground's (and a gable's middle); `RoofRidge` (both slopes in
  one tile, its ridge along Y) and `GableTop` an odd span's middle row and the triangle under it, `RidgeCap` and `RidgeCapEnd` an even span's ridge tiles; a doorway's hole is 116 cm wide and 218 cm high about y 0, for the town's own door.
- **`rot`** is [roll, pitch, yaw] in degrees. A piece may carry its own `at`, `rot`, `scale` (its mesh put into the piece's frame) and `cull` (cm).
- **A dress piece's back**: what hangs on a wall starts at x -20: the walls' mouldings stand up to 20 cm out of the face the game measures.
- **Building kinds** (`kinds`): the words of `KINDS` in `984_cities31.py` (home, smithy, workshop, temple, chapel, tavern, library, laboratory...).
- **Footprints** (`size`) are whole tiles of 300 cm where they can be; a set piece's foundation goes 60 cm below z 0 (the ground rises and falls).