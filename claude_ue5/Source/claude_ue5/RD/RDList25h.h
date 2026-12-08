// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 10: the cities' wanderers (RDList25h.cpp).
//   "in the cities, there should be 20-30 wanderers walking up and down the main streets that go north, south, east and west ... going to
//   the north wall and then back to the town square where they disappear when out of sight of the player ... these wanderers should fade
//   away one by one when night comes"
// The wanderers are members of the square's crowd (ARDCrowd24, kind RDWanderKind25): its looks by city, its bodies from PR 3's pool, its
// bands, fade, capsules and the animation budget; their streets, counts, comings and goings are this file's. rd.Wander25 0 (or
// -RDWander=0) none.
#pragma once

#include "CoreMinimal.h"

class ARDDungeonGenerator;

/** a member of the crowd that is a wanderer (the crowd's kinds: 0 the crowd, 1-4 PR 7's shoppers and passers, 6 a child at play) */
constexpr uint8 RDWanderKind25 = 7;

/** a main street a wanderer walks: from the square's edge out along the town's streets to near the wall (or the gate), and back */
struct FRDWanderWay25
{
	/** its way out from the square: 0 +X (north), 1 -X (south), 2 +Y (east), 3 -Y (west) */
	int32 Dir = 0;
	/** the main road's (the gate's way and the way opposite it): 20 to 30 by day; the others 0 to 30 */
	bool bMain = false;
	FString Name;
	/** the street's middle, a tile's middle a point, from the square's last tile out to the far end (world, on the ground) */
	TArray<FVector> Centre;
	/** its lanes: the middle moved aside (medieval: across the cobbles; Heaven: along the pavement), each smoothed by the one test of the
	 *  street's ground (ARDSection::WanderWhy25); its length (cm) and its offset (cm, + to the left going out) */
	TArray<TArray<FVector>> Lanes;
	TArray<float> LaneLen, LaneOff;
	/** its number by day at the Crowd line's Medium (drawn from the town's seed), and the number it wants now */
	int32 Base = 0, Want = 0;
	/** why it has no wanderers ("" it has) */
	FString Why;
};

/** the wanderers' frame timed on the game thread (cycles and calls since the game started, read as differences): the profile's sys:wander */
struct FRDWanderSys25
{
	static uint64 Cycles;
	static uint32 Calls;
};

/** rd.Wander25 (and -RDWander=, read once) */
bool RDWanderOn25();
/** the most wanderers a town can hold at the Crowd line's High (the pool's cap keeps that many idle bodies besides the crowd's) */
int32 RDWanderCap25(const ARDDungeonGenerator* G);
