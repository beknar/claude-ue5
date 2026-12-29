// The list of 2026-12-28, PR 4: the editor's part of the far brick (stage 987 `foundry`).
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList34f.generated.h"

class UMaterial;
class UMaterialExpression;

UCLASS()
class URDBrick34 : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** editor only: a material made of attributes: its normal taken through Flat (a Custom node whose first input is the normal, in tangent space, and whose output is the
	 *  new one) by GetAttributes and SetAttributes; false when the material is no such one or they are already in it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static bool FlatNormal34(UMaterial* Material, UMaterialExpression* Flat, UMaterialExpression* GetAttributes, UMaterialExpression* SetAttributes);
};
