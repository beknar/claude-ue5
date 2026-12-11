// The user's list of 2026-12-09, PR 8: the medieval cities' streets (RDClutter26Streets.cpp; docs/improvements26_plan.md).
//
// The clutter's layer "streets" (PR 5's ARDClutter26, order 80): every medieval city's storage and trade buildings, houses and places of work
// dressed along their walls, by their doors and under their windows, from the rule table's "Street*" kinds (SourceArt/list26/
// clutter26_streets.json, 975 level), laid through ARDClutter26::LayKind (the hard rules, apart, the share, piles, decals) at places of the
// layer's own: each building's measured outer face (its wall pieces' mesh bounds through their Adjust; a trace for the cathedral's and the
// foundry's own shells), never on a lane's core, a door's way, a one-tile street or more than a metre into a street.
//
// For PR 9 (wear and ambience): RDStreetFronts26 gives the building fronts the layer laid along (each side of each building that faces the open
// ground: its ends on the measured face, its way out, the building's kind, state, wealth and hearth), RDStreetWallFace26 a building's measured
// face, and RDStreetLaid26 which building each of the layer's instances belongs to.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDClutter26Streets.generated.h"

class ARDClutter26;
class ARDDungeonGenerator;

/** a building's front the streets layer laid along: one side of a building, the run of its wall that faces the open ground */
struct FRDStreetFront26
{
	/** the building (ARDSection::TownBlds), its kind (ERDTownKind), its state (0 lived in, 1 burned, 2 boarded), its storeys */
	int32 Bld = -1; uint8 Kind = 0; uint8 State = 0; int32 Storeys = 1;
	/** the side as a way out across the town's tiles (FTownBld::DoorSide's order: 0 -X, 1 +X, 2 -Y, 3 +Y) and its way out (world, unit, z 0) */
	int32 Side = 0; FVector Out = FVector::ForwardVector;
	/** the run's ends on the measured outer face (world, the ground's z) and the face's distance out of the wall's line (cm) */
	FVector A = FVector::ZeroVector, B = FVector::ZeroVector; float Face = 0.f;
	/** the door's side; a hearth inside (its fire point), the quarter's wealth (0 poor to 1 rich) */
	bool bDoorSide = false; bool bHearth = false; FVector HearthAt = FVector::ZeroVector; float Wealth = 0.5f;
	/** the run lies along an alley (a building across the open tile) */
	bool bAlley = false;
};

/** one of the layer's instances: its index in ARDClutter26::Laid, its building, its kind's name, its centre's distance off the measured face
 *  and its back's gap to the face (cm), whether its tile is a street's */
struct FRDStreetLaid26
{
	int32 Laid = -1; int32 Bld = -1; FName Kind; float FaceDist = 0.f, Gap = 0.f; bool bRoad = false;
	/** a pile's pieces and its own record: the C.Laid index of the pile's own record ("pile:<design>"); -1 a piece of its own */
	int32 Pile = -1;
};

/** rd.Streets26 (the layer; rd.Clutter26 the whole clutter) */
CLAUDE_UE5_API bool RDStreets26On();
/** the fronts the layer laid along in this clutter's town (empty before it ran, or in Heaven) */
CLAUDE_UE5_API const TArray<FRDStreetFront26>& RDStreetFronts26(const ARDClutter26& C);
/** a building's measured outer face, cm out of its wall's line (-1 unknown) */
CLAUDE_UE5_API float RDStreetWallFace26(const ARDClutter26& C, int32 Bld);
/** the layer's instances (indices into C.Laid, valid while nothing has cleared the clutter since) */
CLAUDE_UE5_API const TArray<FRDStreetLaid26>& RDStreetLaid26(const ARDClutter26& C);

/** the tests' reading of the streets layer (884 streets26) */
UCLASS()
class CLAUDE_UE5_API URDStreets26Lib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** "state|<town>|<on>|<fronts>|<laid>|<ms>|<buildings>|<skipped buildings>", "front|<bld>|<kind>|<state>|<side>|<ax>|<ay>|<bx>|<by>|<outx>|<outy>|
	 *  <face>|<door side>|<hearth>|<wealth>|<storeys>|<alley>", "inst|<kind>|<piece>|<bld>|<bld kind>|<zone>|<x>|<y>|<z>|<face dist>|<gap>|<road>|
	 *  <solid>|<r>|<top>", "line|<ax>|<ay>|<az>|<bx>|<by>|<bz>|<cloths>", "refused|<why>|<n>", "count|<kind>|<n>", "bldcount|<bld kind>|<n>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") static TArray<FString> GetStreets26Lines(ARDDungeonGenerator* Gen);
};
