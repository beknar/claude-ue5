// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 2: four faults.
//   "in every town square, there are these grey discs"
//     They were list 24's puddles (RDList24j.cpp), a flat dark plate each: none is drawn now. Their draws are still made, and what is laid
//     after them still keeps off their places, so everything else in a square stands where it stood. rd.Puddles34 1: the puddles again.
//   "when the player teleports to kethrys, the FPS is low and her movement is slowed by 15%"
//     The slow was the ice's thin air (RDWildScenery13.cpp), which did not ask whether she stood inside a town's walls; the mud the same. (The frame
//     rate is PR 5's.) rd.TownAir34 0: as before.
//   "the lava river, gully and pool do not hurt the character. they should do some damage."
//     The harm (RDList29l.cpp) read the world's shares of the rivers and pools, whose middle lines the drawn lava has not followed since
//     list 31 gave it an outline of its own, knew no gully, and spared her on the horse. It reads the drawn lava's edge now, for all three
//     kinds, on foot and on the horse. rd.LavaHurt34 0: as before.
//   The arch of Kethrys Spire's bridges is a mesh's fault (blender_numpy/kit31.py's ring), not the game's.
#include "RD/RDList34.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDPuddles34(TEXT("rd.Puddles34"), 0, TEXT("The puddles of the towns' squares, flat grey discs: none (0), or drawn as before (1); read as a square's clutter is laid"));
	TAutoConsoleVariable<int32> CVarRDTownAir34(TEXT("rd.TownAir34"), 1, TEXT("The wilds' thin air and mud slow no one inside a town's walls (1), or there too, as before (0)"));
	TAutoConsoleVariable<int32> CVarRDLavaHurt34(TEXT("rd.LavaHurt34"), 1, TEXT("Lava burns her wherever it is drawn: rivers, pools and gullies, on foot and on the horse (1), or by the world's shares of the rivers and pools alone, on foot (0)"));
}

bool RDPuddles34() { return CVarRDPuddles34.GetValueOnGameThread() != 0; }
bool RDTownAir34() { return CVarRDTownAir34.GetValueOnGameThread() != 0; }
bool RDLavaHurt34() { return CVarRDLavaHurt34.GetValueOnGameThread() != 0; }
