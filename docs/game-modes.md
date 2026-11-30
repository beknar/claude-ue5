# The game's two modes for buildings

Chosen on the Escape menu's Options page, the **Structures** line (the user's list of 2026-11-26, `docs/improvements17.txt`; its plan
`docs/improvements17_plan.md`). The line below it says what the chosen mode is. The choice is kept with the other options
(`GameUserSettings.ini`, `[RandomDungeon.Options] Structures`); `-RDStructures=closed|immersive` on the command line sets it for one
session. Changed in a town, it is applied at once: the game is saved and loaded where she stands, and the town is built again round her
in the new mode. Everything else stays as it was: the town's seed, its buildings, containers and people, what she has looted.

## Immersive Interiors (the default)

> Every building has its rooms in the town: walk in at its door, see in at its windows.

- Every building is built whole in the town: its walls, rooms, furniture, lights and people, all part of one level.
- Her doors open onto the rooms behind them. Walking in or out is just walking.
- Seen from the street, a window shows the room behind it, lit by the room's own lamps.
- The town hides the inside of a building unless she is in it or can see into it, by its door or a window (list 16's seventh phase:
  `rd.InteriorHide`).

## Closed Structures

> Each building a closed shell; its door opens a level of its own. Its windows are glass, or boarded up.

- The town draws each building as a closed shell: its walls, roof, door and windows, and nothing of its inside. Its furniture, floor,
  storeys and the sconce by its door are recorded when the town is built, not drawn in the town (`RD/RDBuilding17.cpp`); its floor and
  storeys stay in the town as hidden collision, so its people still walk them. The buildings, their containers and the places of work,
  beds and stalls are the same as in Immersive Interiors.
- **Its door opens a level of its own.** F at a building's door streams in the building level (`town_building`) at the building's place,
  lays its recorded inside in it (floor, storeys, furniture) with its lights and containers, and puts her inside the door. The town's
  people who live or work there are inside with her: the innkeeper behind the bar, the trader at the counter, sleepers in their beds.
  Containers looted inside stay looted in either mode.
- **Inside is its own space** (the user's of 2026-11-29). While she is in a building with its door shut, nothing outside it is drawn
  for her: the town, the wilds, the people outside. The building's level then lays a copy of its shell round her. The game outside goes
  on as before; only her view changes. From the moment the door starts to open until it has shut again she sees the street through it,
  and the copy is hidden; on Heaven's roofs (above the building's top storey) the city is drawn. The camera is held as in Immersive
  Interiors: the copy's pieces between her and the camera are seen through as the town's are (`docs/improvements19_plan.md`'s piece 4),
  so where the town's wall lets the camera out the copy does too, and outside the copy she is seen through its wall. Before it, in one
  of the smallest homes the copy held the camera 1.2 m from her head toward a side wall where Immersive's stood at its full 3.2 m
  (`884 camera19`); toward the door both stop on the door's own leaf.
  `rd.Isolate17 0` draws the town round her as before. A known limit: the flame and light of the sconce by a building's door stay the
  town's, while the sconce is drawn by the level, so from the street, through an open door, that flame has no sconce under it.
- **Its windows are glass or boarded up** (the list of 2026-11-27: `RD/RDList18b.cpp`, `951 windows`). A building with glass, Heaven's,
  keeps its glass: dark, metallic and opaque, reflecting the street, from outside and from inside. Every other window is boarded over its
  whole opening, outside and inside: rows of planks and a board across, sized to the opening measured on the window piece's own faces.
  The boards stop sight, not her (the window's own collider holds her). `rd.Windows18 0` brings back list 17's windows: a picture of a
  room of its kind from outside, glowing at night, and a picture of the street from inside.
- **In the wilds.** A village or lone house and a farmstead's farmhouse, barn, shed, coop or granary are closed the same way: their furniture and lamp are laid in the building level as she walks in through the door F opens, and let go as she walks out (`RD/RDList17f.cpp`). A farmhouse's windows are boarded outside and in; the village houses' windows are painted on the packs' own meshes (no opening to see through), and only the dormers of the two houses that have open ones are boarded. Inside is its own space there too (the user's of
  2026-11-29, `docs/improvements19_plan.md`'s piece 3: `RD/RDList19b.cpp`): within its walls with every door of it shut and still, nothing
  outside is drawn for her (the chunks, the people, the animals and the sky; judged within the building's turned walls, 60 cm out). A
  farm building's walls and roof are its farm's shared pieces, hidden with the yard, so its level lays a copy of its shell round her,
  stopping only the camera; a village house is the pack's one mesh standing within its own walls and stays drawn as it is. Within 50 cm
  of its walls (its doorway) she is not shut in. `rd.Isolate17` as in the towns.
- **Leaving.** She walks out through the door, or F at the door, and the building's level is let go. A save made inside a building is
  a save at its door's outside, facing out of it.
- **Why choose it.** There is less to draw in a town: no furniture, lights or people of hidden rooms. The
  frame rates in every city and biome, at 1080p and 4K, are in `docs/performance.md`'s "Closed Structures" section.

## In either mode: the room she is in (the user's of 2026-11-29, `docs/improvements19_plan.md`'s piece 2)

- **Lit.** A town building's lights burn while she stands in it, as they do for one of its people awake there (`RD/RDList19.cpp`,
  `RDTownGame.cpp`'s town lights, looked at once a second). Before, a home with nobody awake in it was dark round her, black in Closed
  Structures in Heaven at night. The wild houses' lamps burn always. `rd.LitWhenIn 0`: only its people light it.
- **Clear.** Inside a building (a town's under its roof and not burned, or a wild building within its turned walls, from its floor to
  4 m over it) the fog the world thickens round her eases out within half a second: the fog weather's, the rain's, the port's (Graymourne)
  and the scenery's mist. It comes back as she goes out. There is one fog for the world, so through an open door the street is seen
  through the lighter fog too. `rd.ClearIndoors 0`: the fog stays.
