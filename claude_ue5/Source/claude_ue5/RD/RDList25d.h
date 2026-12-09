// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 4: the towns' walkers (RDList25d.cpp).
//   rd.Solid25       the squares' ox and horse carts, their draught animals and the led horses block her (a box on each: pawns only, never the
//                    camera); the crowd keeps the carts' push and clear band as before
//   rd.Avoid25       the townsfolk and the squares' workers turn their step round the walkers near them (the townsfolk, the crowd's members,
//                    the square's figures, her): a reciprocal velocity rule sampled as Detour's crowd samples it, on the town's own tiles
//   rd.Unstick25     a walker held more than 2 s on its way (no 25 cm of headway) steps aside to a free tile and plans its way again from it
//   rd.Procession25  the procession from the chapel: each walker a look of its own, solid to her near her, kept apart along its way (they turn
//                    back in their own order instead of walking through each other), shown and taken away only where she cannot see them
// The decision on Detour (the plan's PR 4): the engine's crowd (UCrowdManager, dtCrowd) runs on a Recast nav mesh with agents that are AI
// controllers' path followers; the project has neither (no NavigationSystem or AIModule in its modules, every town walked on its own tile
// grid and its own doors), so the same sampled reciprocal velocity rule is run here on the town's tiles: a candidate step is taken only where
// the town's own path search would walk (the lesson of list 24's CrowdTilePath24: the search and what moves along it use one test).
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList25d.generated.h"

class ARDDungeonGenerator;
class ARDCrowd24;

bool RDSolid25On();
bool RDAvoid25On();
bool RDUnstick25On();
bool RDProcession25On();

/** the crowd's carts, their animals and its led horses given their blockers where they stand after the frame's moves (ARDCrowd24::Step) */
void RDL25dSolids(ARDCrowd24* Crowd);

/** the tests' side (884 cart25, stuck25, through25) */
UCLASS()
class CLAUDE_UE5_API URDList25dLib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** "solid|<kind: cart, animal, horse>|<owner id>|<cx>|<cy>|<cz>|<yaw>|<ex>|<ey>|<ez>|<on 0/1>|<camera response: 0 ignore, 2 block>|<pawn response>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static TArray<FString> GetSolids25(ARDDungeonGenerator* Gen);
	/** the carts and the led horses held still (true) or let go (false); how many held */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static int32 HoldPassers25(ARDDungeonGenerator* Gen, bool bHold);
	/** a narrow place of the town near Near (a lane of five walkable tiles, walled at its sides where one is) and N (2 or 3) townsfolk put into
	 *  it walking into each other (the third started inside the second); "" or why not */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static FString ForceStuck25(ARDDungeonGenerator* Gen, FVector Near, int32 N);
	/** the forced walkers let go to their own day */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static int32 ReleaseStuck25(ARDDungeonGenerator* Gen);
	/** "walker|<i>|<title>|<x>|<y>|<goal x>|<goal y>|<reached at (s, -1)>|<forced at>|<held now s>|<held max s>|<asides>|<turned frames>|<path n>|<forced 0/1>"
	 *  for the forced ones (All: every walking townsperson's), then "lane|<ax>|<ay>|<bx>|<by>|<sides walled>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static TArray<FString> GetWalkers25(ARDDungeonGenerator* Gen, bool bAll);
	/** the procession's state: "proc|<event state>|<door x>|<door y>|<in x>|<in y>|<holds>|<vanished>|<vanished while seen>|<revealed while seen>"
	 *  and each walker "pw|<k>|<fig id>|<0 inside, 1 out, 2 at its end, 3 gone>|<s cm>|<x>|<y>|<z>|<fade>|<drawn>|<seen>|<look key>|<def>|<capsule>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static TArray<FString> GetProcession25(ARDDungeonGenerator* Gen);
	/** the procession's walkers held where they stand (true) or let go */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static bool HoldProcession25(ARDDungeonGenerator* Gen, bool bHold);
};
