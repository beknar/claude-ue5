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

> Each building an empty shell; its door takes her into a place of its own. Its windows are glass, or boarded up.

- **In the town every building is an empty shell** (the user's of 2026-11-30, `RD/RDList30.cpp`): its walls, roof, door and windows, and
  nothing inside them. That is every building she can go into, and the burned and boarded houses too; the castle, the cities' halls (the
  dungeons' ways in) and Heaven's skyscrapers keep their insides. The town is planned and furnished as in Immersive Interiors, every draw in
  its place, so the buildings, containers, places of work, beds and stalls are the same; then everything inside a building is lifted
  20 km straight up, over the clouds: its containers and inner doors, lights, fires, food, beds, stations, its service's counter, its floor's
  and storeys' collision, and the places the game keeps for them. Its furniture is recorded, never drawn in the town (`RD/RDBuilding17.cpp`).
  Up there nothing stands round it. Through a window or an open door the street sees an empty shell, and nothing inside can be reached
  through a wall (F reached a container behind a wall before).
- **Its people are inside it, up there.** A building's keeper, its residents and its sleepers stand up there while they are within its
  walls, and in the town outside them: a step through its door takes them up or down. In the town nobody is inside a shell.
- **Its door takes her there.** F at a building's door, or walking in at a door left open, puts her up there inside its door (or where she
  walked in), and the building level (`town_building`) lays its recorded inside round her: furniture, floor, storeys and a copy of its shell,
  solid, every window boarded on its inside (glass too), a hidden box in each window and a copy of its door that follows the town's door.
  Nothing outside is drawn for her, whatever the door does. The camera is held as in Immersive Interiors: the copy's pieces between her and
  the camera are seen through as the town's are (`docs/improvements19_plan.md`'s piece 4).
- **Leaving.** F at the door from inside puts her outside it in the town; walking out through the door when it is open puts her down where
  she steps out (40 cm past its walls). Heaven's roofs, reached by the stair core or the lift, are the building's up there: nothing stands
  round them. A save made inside a building is a save at its door's outside, facing out of it.
- **The same place on the map.** Up there is straight over the building, so the minimap, the maps, the town's loading, the lights' and the
  people's rules and everything that goes by a building's rectangle go on as they did.
- **Its windows are glass or boarded up** (the list of 2026-11-27: `RD/RDList18b.cpp`, `951 windows`). From the street a building with
  glass, Heaven's, keeps its glass: dark, metallic and opaque, reflecting the street. Every other window is boarded over its whole opening,
  outside: rows of planks and a board across, sized to the opening measured on the window piece's own faces. Inside, up there, every
  window is boarded.
- **The wilds' houses and farm buildings** (the list of 2026-11-26's eighth phase, `RD/RDList17f.cpp`; the user's of 2026-11-30) are
  emptied the same way: a village house's or a farmstead's building's containers, hearth, floor, beds, oven and its folk's places inside
  are lifted up there once its household and folk are laid; walking in at its door puts her up there, its furniture, lamp and inside
  boards laid round her with its walls (a farm building's shell copied, a village house's own mesh copied) and copies of its doors that
  follow the chunk's; walking out through a door puts her down outside it. Its farm folk and households go up and down with their door.
- **Why choose it.** There is less to draw in a town: no furniture, lights or people of rooms she is not in. The frame rates in every
  city and biome, at 1080p and 4K, are in `docs/performance.md`'s "Closed Structures" section (measured with the insides in place, 2026-11-30).
- **`rd.Far30 0`** keeps the insides in place (Closed Structures as it was on 2026-11-29): the furniture recorded, the containers, lights
  and people where they stand, hidden unless she is in the building's level, and her view isolated while its door is shut.

## In either mode: the room she is in (the user's of 2026-11-29, `docs/improvements19_plan.md`'s piece 2)

- **Lit.** A town building's lights burn while she stands in it, as they do for one of its people awake there (`RD/RDList19.cpp`,
  `RDTownGame.cpp`'s town lights, looked at once a second). Before, a home with nobody awake in it was dark round her, black in Closed
  Structures in Heaven at night. The wild houses' lamps burn always. `rd.LitWhenIn 0`: only its people light it.
- **Clear.** Inside a building (a town's under its roof and not burned, or a wild building within its turned walls, from its floor to
  4 m over it) the fog the world thickens round her eases out within half a second: the fog weather's, the rain's, the port's (Graymourne)
  and the scenery's mist. It comes back as she goes out. There is one fog for the world, so through an open door the street is seen
  through the lighter fog too. `rd.ClearIndoors 0`: the fog stays.
