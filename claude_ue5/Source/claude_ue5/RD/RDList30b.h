// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 4: the wilds' floating plants and the
// trees that sway in step. The editor's half: 981 sway gives list 28's sway (977 wind's Custom node "Wind28" in every copy under
// /Game/RandomDungeon/Wild) a phase and a frequency of each instance's own (PerInstanceRandom times MPC_RD_Wind's Phase30). The game's
// half is RDList30b.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList30b.generated.h"

class UMaterial;
class UMaterialParameterCollection;

UCLASS()
class URDWind30 : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** editor only: every Custom node of the material whose description is Desc gets Code; one without an input named "R" is given it, fed by
	 *  PerInstanceRandom times Mpc's scalar Phase (made once; a node already fed is left fed). "<customs>|<given R>|<code changed>" or
	 *  "error|<why>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor")
	static FString Sway30(UMaterial* Material, const FString& Desc, const FString& Code, UMaterialParameterCollection* Mpc, FName Phase);
};
