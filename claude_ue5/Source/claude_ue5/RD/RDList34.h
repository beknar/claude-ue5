// The user's list of 2026-12-28 (docs/improvements34_plan.md): what its files ask of one another.
#pragma once

#include "CoreMinimal.h"

/** rd.Puddles34: the squares' puddles drawn (false by default: none) */
bool RDPuddles34();
/** rd.TownAir34: the wilds' thin air and mud leave her alone inside a town's walls */
bool RDTownAir34();
/** rd.LavaHurt34: the harm by the drawn lava's own edge, of every kind, on the horse too */
bool RDLavaHurt34();
/** rd.WayOut34: a way out of every room (a vault from the inside, no trap into a locked room, a hallway's crusher stepped over) */
bool RDWayOut34();
