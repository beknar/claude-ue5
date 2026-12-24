// The user's list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md), PR 3: the volcanoes' plants. The editor's
// half: 983 plants reads each plant's low outline off its mesh (FootPoints31) and puts the dead trees' own sway beside the pack's in a copy
// of their master (LerpWpo31). The game's half is RDList31b.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList31b.generated.h"

class UMaterial;
class UMaterialExpression;
class UStaticMesh;

UCLASS()
class URDPlants31 : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** editor only: where a plant's mesh meets the ground (cm in the mesh's frame at scale 1, its LOD 0's source vertices): of its vertices at
	 *  most BandCm over its lowest one, the farthest out in each of twelve sectors round their middle, the one nearest half that way in every
	 *  other sector, and the lowest of all. Empty when the mesh has no source */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static TArray<FVector> FootPoints31(UStaticMesh* Mesh, float BandCm);

	/** editor only: the mean vertex colour of the mesh's vertices at most BandCm over its lowest: "<has colours 0/1>|<r>|<g>|<b>|<a>" (0..1; a mesh
	 *  without any is drawn white) or "error|<why>": an offset weighted by it is held at the foot only where that is near 0 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static FString FootColor31(UStaticMesh* Mesh, float BandCm);

	/** editor only: the material's world position offset made Lerp(what it was, New, Alpha): Lerp a Linear Interpolate node; on a
	 *  material-attributes master GetAttributes and SetAttributes (a Get and a Set Material Attributes node) read the offset out of the root's
	 *  attributes and put the lerp back into them, every other attribute carried through; on another both may be null. "" or "error|<why>"
	 *  (nothing of the root changed then) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static FString LerpWpo31(UMaterial* Material, UMaterialExpression* New, UMaterialExpression* Alpha,
		UMaterialExpression* Lerp, UMaterialExpression* GetAttributes, UMaterialExpression* SetAttributes);

	/** the dead trees' rule (the material's Custom node "DeadTree31") at a tree's place, world cm: "<speed x>|<phase rad>|<bearing deg>|
	 *  <strength x>|<moves s>|<rests s>|<its clock's offset s>|<combination>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") static FString DeadTreeRule31(double X, double Y);
};
