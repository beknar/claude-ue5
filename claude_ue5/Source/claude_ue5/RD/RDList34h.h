#pragma once
// The user's list of 2026-12-28 (docs/improvements34.txt, item 13: "the dinosaur steppes should be more lush"; the plan docs/improvements34_plan.md),
// PR 15: the dinosaur steppes made lush. What the chunks' workers, the scatter and the game read of it: see RDList34h.cpp's head.
#include "CoreMinimal.h"
#include "RD/RDWild.h"

class ARDDungeonGenerator;
struct FRDWChunkData;

/** a pool (or a lake, bLake) of the steppes: still water in a hollow of the land, its outline a noise round its middle. A pure function of the
 *  world's seed and its cell: a late layer, not part of the world's Sample (no save, no place and no road knows of it) */
struct FRDWPool34
{
	FVector2D C = FVector2D::ZeroVector;          // its middle, world metres
	float R = 0.f;                                // its radius (its edge is 0.72 to 1.17 of it, then stretched)
	float Level = 0.f;                            // the water's face, metres above the sea
	float Depth = 0.f;                            // how far its bed lies under the face at its middle, m
	float Ax = 1.f, Ay = 0.f;                     // its long way
	float Sx = 1.f, Sy = 1.f;                     // its stretch along it and across
	float Reach = 0.f;                            // nothing of it (its bank too) past this from its middle
	float OpenAng = 0.f;                          // the way its open side looks (no wood stands there: the view over the water)
	uint32 Shape = 0;
	bool bLake = false;
	// (a lake's fall: a rock outcrop on its highest bank with a spring's water falling from it; none: bFall false)
	bool bFall = false;
	FVector2D FallAt = FVector2D::ZeroVector;     // the outcrop's foot, at the water's edge
	float FallYaw = 0.f;                          // degrees, toward the water
};

/** the pools near a job's chunk, found once at its start (none: every question below is one test) */
struct FRDWPoolsNear34 { TArray<FRDWPool34> P; };

/** rd.Steppes34 (1; 0: the steppes as before the list) and rd.Steppes34Density (1; 0.05 to 1: the share of the appended plants laid) */
int32 RDSteppes34Switch();
float RDSteppes34Density();
/** the pools whose water or bank may reach the box (world metres); empty in a world without the steppes */
void RDPools34In(const FRDWildWorld& W, const FBox2D& B, TArray<FRDWPool34>& Out);
/** a job's pools: those near its chunk (its scatter's margin too), null when it was not asked for them or has none */
TSharedPtr<const FRDWPoolsNear34, ESPMode::ThreadSafe> RDPools34ForJob(const FRDWildWorld& W, const FRDWChunkData& D);
/** the pools' ground and water put onto a sample taken at (X, Y) */
void RDPool34Lay(const FRDWPoolsNear34* Near, double X, double Y, FRDWSample& S);
/** the same in play, from the pools shown now (nothing with the switch off): one line after a Sample whose answer must know the water */
void RDPool34Apply(const FRDWildWorld& W, double X, double Y, FRDWSample& S);
/** FRDWildWorld::Height with the pools shown now */
float RDPool34Height(const FRDWildWorld& W, double X, double Y);

/** whether the pools are shown now (1 or 0; any thread), and whether (X, Y) lies in one's water, or within a metre and a half of it, as shown now */
int32 RDPools34Shown();
bool RDPool34Wet(const FRDWildWorld& W, double X, double Y);
/** offline (RDWildProbe -Pools34): every cell of the steppes' regions: its pools, its water's share, how much of it has water within 150 m, and
 *  whether any water lies on a road or over its rim (false: some does) */
bool RDPools34Probe(const FRDWildWorld& W, FString& Txt);

/** whether (M, world metres) lies in a pool's or lake's water of the steppes as they are shown now, and the height of its face (cm, the game's z).
 *  Any thread; false with rd.Steppes34 0, before the wilds are made and outside the steppes */
CLAUDE_UE5_API bool RDPool34At(const ARDDungeonGenerator* G, FVector2D M, float& OutSurfaceCm);
/** the pool or lake nearest M within MaxM (to its water's edge; 0 and over: M is in it): its middle, its shore's point nearest M (metres) and its
 *  face (cm). False when none is */
CLAUDE_UE5_API bool RDPool34Near(const ARDDungeonGenerator* G, FVector2D M, float MaxM, FVector2D& OutMiddle, FVector2D& OutShore, float& OutSurfaceCm);

/** 0 to 1: how much of a wood stands at (X, Y): the woods of a slow noise and the galleries round the pools, their open side left bare */
float RDSteppes34Wood(const FRDWildWorld& W, double X, double Y, const FRDWPoolsNear34* Near);
/** an appended entry's share there (its Wood34 and Shore34), 0 on an outcrop's rock; 1 for every other entry */
float RDSteppes34Share(const FRDWildFoliage& F, const FRDWildWorld& W, double X, double Y, const FRDWPoolsNear34* Near);
/** whether a wading entry (bWade34: reeds, cattails, the drowned trunks) stands there: in fresh water under 0.9 m deep, or on ground within 10 m of it */
inline bool RDSteppes34Wades(const FRDWSample& Q, bool bNearWater)
{
	return Q.WaterKind != 0 ? (Q.WaterKind != 1 && Q.WaterKind != 6 && Q.Water - Q.H < 0.9f) : bNearWater;
}
/** the leaf litter on the steppes' ground there (0 to 0.8): under their woods, eased off at roads and fields; none in the water */
float RDSteppes34Litter(const FRDWildWorld& W, const FRDWSample& Q, double X, double Y, const FRDWPoolsNear34* Near);
