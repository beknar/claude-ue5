// The list of 2026-12-28, PR 4: "in ashenreach, there are sparkles on the dungeon building when you're far away but as you approach, the sparkles disappear". The
// foundry's brick has light mortar lines two or three texels wide: from 60 m on each is thinner than a pixel, the upscaler reads its maps sharper than the screen
// shows, and a line is there in one frame and gone in the next. Stage 987 `foundry` makes a copy of the material with softer maps and less shine (BrickFrom34 /
// BrickTo34); a town's pieces are given it here. rd.Brick34 0: the pack's own, put back where it was.
// The bricks stand out of the wall by a few centimetres: from 60 m each edge is a small part of a pixel, facing up or aside, and flashes white in the sun or the sky as
// the pixel's one sample meets it (seen in the packaged game: none with the wall's fallback mesh, no white line without the sky's reflection). FlatNormal34 puts a node
// into the copy's master by which the wall is lit as its flat face from afar.
#include "RD/RDList34f.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionGetMaterialAttributes.h"
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialInterface.h"

bool URDBrick34::FlatNormal34(UMaterial* Material, UMaterialExpression* Flat, UMaterialExpression* GetAttributes, UMaterialExpression* SetAttributes)
{
#if WITH_EDITOR
	UMaterialExpressionGetMaterialAttributes* Ga = Cast<UMaterialExpressionGetMaterialAttributes>(GetAttributes);
	UMaterialExpressionSetMaterialAttributes* Sa = Cast<UMaterialExpressionSetMaterialAttributes>(SetAttributes);
	if (!Material || !Flat || !Ga || !Sa || !Material->bUseMaterialAttributes || !Material->GetEditorOnlyData()) return false;
	UMaterialEditorOnlyData* Ed = Material->GetEditorOnlyData();
	FMaterialAttributesInput& Root = Ed->MaterialAttributes;
	UMaterialExpression* Old = Root.Expression; const int32 OldOut = Root.OutputIndex; FExpressionInput* In = Flat->GetInput(0);
	if (!Old || Old == Sa || !In) return false;
	Ga->MaterialAttributes.Connect(OldOut, Old);
	const int32 Out = Ga->CreateOrGetOutputAttribute(MP_Normal);
	if (Out == INDEX_NONE) return false;
	In->Connect(Out, Ga);
	if (Sa->Inputs.Num() == 0) Sa->Inputs.Add(FMaterialAttributesInput());
	Sa->Inputs[0].Connect(OldOut, Old);
	if (!Sa->ConnectInputAttribute(MP_Normal, Flat, 0)) return false;
	Root.Connect(0, Sa);
	if (Ed->FrontMaterial.IsConnected())
		if (UMaterialExpressionSubstrateConvertMaterialAttributes* Cv = Cast<UMaterialExpressionSubstrateConvertMaterialAttributes>(Ed->FrontMaterial.Expression)) Cv->MaterialAttributes.Connect(0, Sa);
	Material->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}

static TAutoConsoleVariable<int32> CVarRDBrick34(TEXT("rd.Brick34"), 1, TEXT("The towns' brick that sparkles from afar drawn with softer maps (1), or the pack's own (0)"));

void ARDDungeonGenerator::TickBrick34(ARDSection* S)
{
	if (!S || S->IsBuilding() || BrickFrom34.Num() == 0 || BrickFrom34.Num() != BrickTo34.Num()) return;
	const int32 Want = CVarRDBrick34.GetValueOnGameThread() != 0 ? 1 : 0; const double Now = FPlatformTime::Seconds();
	if (BrickFor34.Get() == S && BrickMode34 == Want && Now < BrickNext34) return;
	BrickNext34 = Now + 2.0;
	TInlineComponentArray<UStaticMeshComponent*> Ms(S);
	if (BrickFor34.Get() == S && BrickMode34 == Want && BrickComps34 == Ms.Num()) return;
	BrickFor34 = S; BrickMode34 = Want; BrickComps34 = Ms.Num(); BrickSet34 = 0;
	const TArray<TObjectPtr<UMaterialInterface>>& From = Want ? BrickFrom34 : BrickTo34; const TArray<TObjectPtr<UMaterialInterface>>& To = Want ? BrickTo34 : BrickFrom34;
	for (UStaticMeshComponent* M : Ms)
		for (int32 I = 0; M && I < M->GetNumMaterials(); ++I)
		{
			const UMaterialInterface* Mi = M->GetMaterial(I); if (!Mi) continue;
			const int32 K = From.IndexOfByPredicate([&](const TObjectPtr<UMaterialInterface>& X) { return X.Get() == Mi; });
			if (K >= 0 && To[K]) { M->SetMaterial(I, To[K]); ++BrickSet34; }
		}
}
