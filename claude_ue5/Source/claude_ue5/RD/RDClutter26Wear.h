// The user's list of 2026-12-09, PR 9: wear and ambience in the medieval cities (RDClutter26Wear.cpp; docs/improvements26_plan.md).
//
// The clutter's layer "wear" (PR 5's ARDClutter26, order 90: after PR 8's streets, whose fronts it reads): in every city but Heaven, the ground
// worn where people and carts go (mud and puddles where the roads meet the doors and the square, round the wells, the fountain and the stable, in
// the ground's hollows; footprints, ruts and trodden dirt along the busiest ways; the town ground's B channel painted under them), the walls
// worn (damp along the foot of old and poor walls, stains under the windows and the barrels, moss and ivy on the shaded north faces and the old
// stone), broken planks by the poor and burned houses, and the air (smoke from the chimney of every lived-in house with a hearth, more by day,
// dust in the sunlit alleys and round the carts by day, flies over the middens). Decals and effects through PR 5's AddDecal and AddFx (their
// caps rd.ClutterDecals26 and rd.ClutterFx26, drawn within 40 m), the ivy, planks and chimneys as clutter kinds through LayKind (its hard rules
// and share), the ground's paint in one pass over the ground's vertices. No mesh on a walked lane's core or a door's way; nothing it lays
// collides. rd.Wear26 0 lays none of it.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDClutter26Wear.generated.h"

class ARDClutter26;
class ARDDungeonGenerator;

/** rd.Wear26 (the layer; rd.Clutter26 the whole clutter) */
CLAUDE_UE5_API bool RDWear26On();

/** the tests' reading of the wear layer (884 wear26) */
UCLASS()
class CLAUDE_UE5_API URDWear26Lib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** "state|<town>|<on>|<wet>|<ms>|<fronts>|<from streets>|<decals>|<decals refused at the cap>|<paint circles>|<vertices painted>|<fx>|<smokes>|
	 *  <hearth buildings>|<skipped: smoked already>|<laid>", "decal|<cat>|<name>|x|y|z|nx|ny|nz|size|depth|shown", "paint|<cat>|x|y|r|strength",
	 *  "door|<bld>|x|y|<paint strength>", "fx|<cat>|<name>|x|y|z|<bld>|<active>", "smoke|<bld>|<kind>|<state>|<hearth: 1 a fire point, 2 a home
	 *  where the town has none>|x|y|z|<roof by trace>", "hearth|<bld>|<kind>|<smoked>|<why not>", "inst|<kind>|<piece>|x|y|z|<r>|<solid>|<bld>",
	 *  "count|<cat>|<n>", "refused|<why>|<n>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") static TArray<FString> GetWear26Lines(ARDDungeonGenerator* Gen);
	/** the town ground's B channel (0 to 1) read back from its vertices: the most within Radius cm of a point (XY); -1 no ground */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") static float SampleGroundB26(ARDDungeonGenerator* Gen, FVector At, float Radius);
};
