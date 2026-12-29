// The list of 2026-12-28, PR 5 (RDVram34.cpp): the graphics card's memory as Windows gives it to the game
#pragma once
#include "CoreMinimal.h"

/** what the game may have of the card (MB), what it uses of it, and what of its own lies in the computer's memory instead */
struct FRDVram34 { double BudgetMB = 0.0, UsedMB = 0.0, OutsideMB = 0.0; };
/** false where it cannot be asked (no Windows, no card) */
bool RDReadVram34(FRDVram34& Out);
/** once a second: the texture pool made smaller while the game is over its share (rd.Vram34) */
void RDTickVram34();
/** what is taken off the pool now (MB) */
int32 RDVramCut34();