// The user's list of 2026-12-09 (docs/improvements26.txt, "In graymourne, the docks need more clutter and chaos to make them look organic"; the plan
// docs/improvements26_plan.md), PR 6: Graymourne's docks, a layer of PR 5's clutter (RDClutter26.h). RDClutter26Docks.cpp.
//   - FRDDocks26: the harbour read for the clutter (ARDSection::Clutter26Docks): the main quay's edge and its way inland, the piers' middles from
//     their roots, the ramps' heads, the gangplanks' landings, the quay's way (the line along the quay most free of the town's own things), and
//     the band of quay ground 1.2 to 13.5 m from the water as DockEdge points (their way out from the water)
//   - the walked ways (ARDSection::Clutter26DockLanes, added to PR 5's Clutter26Lanes): kind 4 a ramp's head, a gangplank's landing, a pier's
//     root; kind 5 the quay's way. No clutter of any kind stands on them (the points' DPath; the layer's own points asked again)
//   - URDDocks26Lib::GetDocks26Lines: the tests' lines (884 docks26)
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RD/RDClutter26.h"
#include "RDClutter26Docks.generated.h"

class ARDDungeonGenerator;

/** Graymourne's harbour as the docks' clutter reads it (world, z 0) */
struct FRDDocks26
{
	bool bOk = false;
	/** the main quay's edge (the harbour's side with the most open ground beyond it) and the way inland from it */
	FVector EdgeA = FVector::ZeroVector, EdgeB = FVector::ZeroVector, Land = FVector::ForwardVector;
	/** each pier: its middle line from the quay (root) to its end (tip), its way out (U) and half its width */
	struct FPier { FVector Root = FVector::ZeroVector, Tip = FVector::ZeroVector, U = FVector::ForwardVector; float Half = 300.f; FVector Lo = FVector::ZeroVector, Hi = FVector::ZeroVector; };
	TArray<FPier> Piers;
	/** each gangplank: its end on the pier (its landing) and the pier's middle across from it */
	TArray<TPair<FVector, FVector>> Planks;
	/** each ramp: its head on the quay and the way inland from it */
	TArray<TPair<FVector, FVector>> Ramps;
	/** the quay's way: along the quay where the town's own things leave the most room (none: QuayHalf 0) */
	FVector QuayA = FVector::ZeroVector, QuayB = FVector::ZeroVector;
	float QuayHalf = 0.f, QuayOff = 0.f;
	int32 QuayFree = 0, QuaySamples = 0;
	/** the harbour's water's rectangle (world) */
	FVector WaterLo = FVector::ZeroVector, WaterHi = FVector::ZeroVector;
	/** the band of quay ground (DockEdge points, their Out away from the water) */
	TArray<FRDClutterPoint26> Band;
	/** whether a point stands on a pier's deck */
	bool OnPier(const FVector& P) const
	{
		for (const FPier& Pr : Piers) if (P.X >= Pr.Lo.X && P.X <= Pr.Hi.X && P.Y >= Pr.Lo.Y && P.Y <= Pr.Hi.Y) return true;
		return false;
	}
};

/** rd.Docks26 (the docks' layer on, 1) */
bool RDDocks26On();

UCLASS()
class CLAUDE_UE5_API URDDocks26Lib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** tests: "docks|on|ms|band|racks|chimneys|smokes|gulls|mud|own laid|why", "edge|...", "quay|...", "pier|...", "ramp|...", "plank|...",
	 *  "rack|...", "chimney|...", "dw|<kind>|<piece>|x|y|z|<water cm>|<r>|<solid>|<zone>|<on a pier>|<wetness>" (each dock instance) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26")
	static TArray<FString> GetDocks26Lines(ARDDungeonGenerator* Gen);
};
