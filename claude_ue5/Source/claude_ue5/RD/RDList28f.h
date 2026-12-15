// The user's list of 2026-12-14 (docs/improvements28_plan.md), PR 8: the wind in the wilds' trees and tall grasses. The editor's half:
// 977 wind gives a material-attributes master (the packs' MM_DEKO, MLV's M_LayeredMaster) its world position offset through a Set
// Material Attributes node, whose attribute pins Python cannot add (they are made in PostEditChangeProperty, which wants the graph's node).
// The game's half is RDList28f.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList28f.generated.h"

class UMaterial;
class UMaterialExpression;

UCLASS()
class URDWind28 : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** editor only: the material's root attributes (what feeds MaterialAttributes) taken into SetAttributes's first input, the world position
	 *  offset attribute added to it from Wpo's first output, and the root fed by SetAttributes; false when the material uses no attributes,
	 *  its root is unconnected or SetAttributes is no Set Material Attributes node */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static bool SetAttributesWpo28(UMaterial* Material, UMaterialExpression* SetAttributes, UMaterialExpression* Wpo);
	/** editor only: what feeds the root's attributes, "<expression class>|<its name>|<output index>" ("" when nothing) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static FString RootAttributes28(UMaterial* Material);
};
