// The user's list of 2026-12-14 (docs/improvements28_plan.md), PR 14: the grass's colour from the ground. The editor's half: 977 blend
// copies the wilds' grasses' and flowers' materials and puts a blend of their base colour toward the ground's colour at the plant's root
// (the instance's custom data) between their base colour and what feeds it. Python cannot reach that feed: on a material without
// attributes it is the root's pin, or (Substrate, which the project has on) the conversion's Shading Models node or the UE4 legacy
// function the editor put before the root; on a material-attributes master it is the attributes, read through a Get Material Attributes
// node whose output pins are made in C++. The game's half is RDList28l.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList28l.generated.h"

class UMaterial;
class UMaterialExpression;

UCLASS()
class URDBlend28 : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** editor only: Blend (a node whose first input is the base colour before it, e.g. a Custom node with "Base" first) put between the
	 *  material's base colour and what fed it. Without attributes: the feed is the Substrate conversion's Shading Models node's BaseColor,
	 *  the UE4 legacy function's first input, or the root's BaseColor pin (in that order: whichever the material's front material reads).
	 *  With attributes: GetAttributes (a Get Material Attributes node) reads the root's attributes and gives its BaseColor output to Blend,
	 *  SetAttributes (a Set Material Attributes node) takes the root's attributes in its first input and Blend as its BaseColor, and feeds
	 *  the root (and the Substrate conversion node, when one reads the attributes). The attributes' world position offset (977 wind's) is
	 *  carried through. False when nothing feeds the base colour (a constant), the front material is another Substrate tree, or the nodes
	 *  are not of their kinds (the attributes' path may have wired its Get node before it failed: 977 blend deletes a copy it was refused on) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static bool BlendBaseColor28(UMaterial* Material, UMaterialExpression* Blend, UMaterialExpression* GetAttributes, UMaterialExpression* SetAttributes);
	/** editor only: what feeds the material's base colour, "<kind>|<expression class>|<its name>|<output index>" (kind: root, substrate_models,
	 *  legacy_function, attributes, front:<class> (another Substrate tree: not taken)); "" when nothing does */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static FString BaseColorFeed28(UMaterial* Material);
};
