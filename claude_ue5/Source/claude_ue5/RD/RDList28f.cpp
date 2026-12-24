// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 8: the wind in the wilds' trees and
// tall grasses. 977 wind gives the dressed biomes' trees, tall grasses and jungle plants swaying copies of their materials (a trunk bent
// by its height, leaves fluttering, the grasses gustier), driven by 890's MPC_RD_Wind ("Strength" the sky's wind, "Sway28" this file's
// switch, "Dir28" the high clouds' way), and drives the packs' own wind (Wildlands' and the scanned foliage's MPC_GlobalFoliage_01, the
// tropical and jungle MPC_Wind) from the same wind. Its cost: a moving material redraws its virtual shadow map pages every frame and
// costs the offset's evaluation in every view, so each swaying component of the wilds (tagged rdw_wind28) has its offset switched off
// past rd.WildWindDist28 and its shadow kept in the cache (Rigid: the shadow does not follow the sway) unless rd.WildWindShadow28 is 0.
// rd.WildWind28 scales the sway (0: still: the offset off on every swaying component, the packs' intensity 0).
#include "RD/RDList28f.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#include "Materials/MaterialParameterCollection.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28f, Log, All);

namespace
{
	TAutoConsoleVariable<float> CVarRDWildWind28(TEXT("rd.WildWind28"), 1.f,
		TEXT("The wind in the wilds' trees and tall grasses (977 wind): the sway's scale (1 as made; 0 still: the offset off on every swaying component and the packs' own wind at 0)"));
	TAutoConsoleVariable<int32> CVarRDWildWindDist28(TEXT("rd.WildWindDist28"), 80,
		TEXT("The distance (m) past which a swaying plant of the wilds stands still (its world position offset off, a component's WorldPositionOffsetDisableDistance); 0: never"));
	TAutoConsoleVariable<int32> CVarRDWildWindShadow28(TEXT("rd.WildWindShadow28"), 1,
		TEXT("The swaying plants' shadows: 1 kept in the shadow cache (Rigid: they do not follow the sway, no virtual shadow map page redrawn by it); 0 the engine's Auto (redrawn every frame they sway)"));

	const FName RDL28fTag(TEXT("rdw_wind28"));

	/** a component's wind by the switches; only what changed is set (each setter dirties its render state) */
	void RDL28fApply(UHierarchicalInstancedStaticMeshComponent* H, float Switch, int32 DistM, int32 Shadow)
	{
		if (!H) return;
		const bool bEval = Switch > 0.f;
		if (H->bEvaluateWorldPositionOffset != bEval) H->SetEvaluateWorldPositionOffset(bEval);
		const int32 Dcm = DistM > 0 ? DistM * 100 : 0;
		if (H->WorldPositionOffsetDisableDistance != Dcm) H->SetWorldPositionOffsetDisableDistance(Dcm);
		const EShadowCacheInvalidationBehavior B = Shadow == 1 ? EShadowCacheInvalidationBehavior::Rigid : EShadowCacheInvalidationBehavior::Auto;
		if (H->ShadowCacheInvalidationBehavior != B)
		{
			H->ShadowCacheInvalidationBehavior = B;
			if (H->IsRegistered()) H->MarkRenderStateDirty();
		}
	}

	const TCHAR* RDL28fShadowName(EShadowCacheInvalidationBehavior B)
	{
		switch (B)
		{
		case EShadowCacheInvalidationBehavior::Auto: return TEXT("auto");
		case EShadowCacheInvalidationBehavior::Always: return TEXT("always");
		case EShadowCacheInvalidationBehavior::Rigid: return TEXT("rigid");
		default: return TEXT("static");
		}
	}

	/** a pack's line "<intensity parameter>|<default>|<direction parameter or ->" */
	bool RDL28fPack(const FString& Line, FName& Intensity, float& Default, FName& Dir)
	{
		TArray<FString> P; Line.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 2 || P[0].IsEmpty()) return false;
		Intensity = FName(*P[0]); Default = FCString::Atof(*P[1]);
		Dir = P.Num() > 2 && !P[2].IsEmpty() && P[2] != TEXT("-") ? FName(*P[2]) : NAME_None;
		return true;
	}
}

bool ARDDungeonGenerator::WildWindComp28(UHierarchicalInstancedStaticMeshComponent* H)
{
	// (the list of 2026-12-17, PR 3 (RDList29b.cpp): a plant of rd.Float29Masters' materials drawn without its offset; a swaying one's set
	// again below by its own rule)
	extern void RDFloat29Comp(UHierarchicalInstancedStaticMeshComponent*);
	SyncBob31();          // (the list of 2026-12-24's PR 3, RDList31b.cpp: the bases 983 plants found bobbing, for that rule)
	RDFloat29Comp(H);
	if (!H || !H->GetStaticMesh() || WildWindMats28.Num() == 0) return false;
	if (WildWindSetNum28 != WildWindMats28.Num())
	{
		WildWindSet28.Reset();
		for (const TObjectPtr<UMaterialInterface>& M : WildWindMats28) if (M) WildWindSet28.Add(M.Get());
		WildWindSetNum28 = WildWindMats28.Num();
	}
	bool bSway = false;
	for (int32 S = 0; S < H->GetNumMaterials() && !bSway; ++S)
		if (const UMaterialInterface* M = H->GetMaterial(S)) bSway = WildWindSet28.Contains(M);
	if (!bSway) return false;
	// (the list of 2026-12-19, PR 4 (RDList30b.cpp): a plant whose base bobs it (the heather's M_HeatherFlower_Master: its offset a noise
	// in x, y and z alike) is left still though its material is in the wind's set; 977 wind's own copies hold at the foot and keep swaying)
	extern bool RDFloat30Keep(const UHierarchicalInstancedStaticMeshComponent*);
	if (RDFloat30Keep(H)) return false;
	H->ComponentTags.AddUnique(RDL28fTag);
	RDL28fApply(H, CVarRDWildWind28.GetValueOnGameThread(), CVarRDWildWindDist28.GetValueOnGameThread(), CVarRDWildWindShadow28.GetValueOnGameThread());
	return true;
}

// (the list of 2026-12-19's PR 4, RDList30b.cpp: MPC_RD_Wind's Phase30 from rd.SwayPhase30)
void RDSwayPhase30(UObject* Ctx, UMaterialParameterCollection* Mpc);
// (the list of 2026-12-24's PR 3, RDList31b.cpp: its DeadTrees31 from rd.DeadTrees31)
void RDDeadTrees31(UObject* Ctx, UMaterialParameterCollection* Mpc);

void ARDDungeonGenerator::ApplyWildWind28(float Wind)
{
	WildWindLast28 = Wind;
	const float Sw = FMath::Max(0.f, CVarRDWildWind28.GetValueOnGameThread());
	const int32 Dist = FMath::Max(0, CVarRDWildWindDist28.GetValueOnGameThread());
	const int32 Shadow = CVarRDWildWindShadow28.GetValueOnGameThread();
	// (our copies: the switch and the way; a collection written by 890 alone has neither, and is left as it is)
	if (WindCollection)
	{
		if (WindCollection->GetScalarParameterByName(TEXT("Sway28"))) UKismetMaterialLibrary::SetScalarParameterValue(this, WindCollection, TEXT("Sway28"), Sw);
		if (WindCollection->GetVectorParameterByName(TEXT("Dir28"))) UKismetMaterialLibrary::SetVectorParameterValue(this, WindCollection, TEXT("Dir28"), FLinearColor(SkyHighWindDir.X, SkyHighWindDir.Y, 0.f, 0.f));
		RDSwayPhase30(this, WindCollection);
		RDDeadTrees31(this, WindCollection);
	}
	// (the packs' own wind: its default at the wind 977 calls the reference, more in a storm, none at the switch's 0; its speed is left
	// at its default: a speed changed mid-sway jumps every plant's phase)
	const float Gain = FMath::Clamp(Wind / FMath::Max(0.01f, WildWindPackRef28), 0.f, FMath::Max(0.f, WildWindPackMax28)) * Sw;
	for (int32 I = 0; I < WildWindPackMpcs28.Num() && I < WildWindPackParams28.Num(); ++I)
	{
		UMaterialParameterCollection* Mpc = WildWindPackMpcs28[I];
		FName In, Dir; float Def = 1.f;
		if (!Mpc || !RDL28fPack(WildWindPackParams28[I], In, Def, Dir)) continue;
		if (Mpc->GetScalarParameterByName(In)) UKismetMaterialLibrary::SetScalarParameterValue(this, Mpc, In, Def * Gain);
		if (!Dir.IsNone() && Mpc->GetVectorParameterByName(Dir)) UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, Dir, FLinearColor(SkyHighWindDir.X, SkyHighWindDir.Y, 0.f, 0.f));
	}
	// (a switch changed: every swaying component of the chunks made so far)
	if (Sw == WildWindAppliedSwitch28 && Dist == WildWindAppliedDist28 && Shadow == WildWindAppliedShadow28) return;
	const bool bFirst = WildWindAppliedSwitch28 < 0.f;
	WildWindAppliedSwitch28 = Sw; WildWindAppliedDist28 = Dist; WildWindAppliedShadow28 = Shadow;
	int32 N = 0;
	for (const auto& Kv : WildChunks)
	{
		ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
				if (H && H->ComponentHasTag(RDL28fTag)) { RDL28fApply(H, Sw, Dist, Shadow); ++N; }
	}
	if (!bFirst || N > 0)
		UE_LOG(LogRDList28f, Log, TEXT("RDL28f the wind: rd.WildWind28 %.2f, rd.WildWindDist28 %d m, rd.WildWindShadow28 %d onto %d swaying components (%d materials, %d packs)"),
			Sw, Dist, Shadow, N, WildWindMats28.Num(), WildWindPackMpcs28.Num());
}

FString ARDDungeonGenerator::GetWildWind28Info() const
{
	int32 Comps = 0, On = 0;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
				if (H && H->ComponentHasTag(RDL28fTag)) { ++Comps; if (H->bEvaluateWorldPositionOffset) ++On; }
	}
	float Sway = -1.f;
	if (WindCollection && WindCollection->GetScalarParameterByName(TEXT("Sway28")))
		Sway = UKismetMaterialLibrary::GetScalarParameterValue(const_cast<ARDDungeonGenerator*>(this), WindCollection, TEXT("Sway28"));
	TArray<FString> Packs;
	for (int32 I = 0; I < WildWindPackMpcs28.Num() && I < WildWindPackParams28.Num(); ++I)
	{
		UMaterialParameterCollection* Mpc = WildWindPackMpcs28[I];
		FName In, Dir; float Def = 1.f;
		if (!Mpc || !RDL28fPack(WildWindPackParams28[I], In, Def, Dir)) continue;
		const float V = Mpc->GetScalarParameterByName(In) ? UKismetMaterialLibrary::GetScalarParameterValue(const_cast<ARDDungeonGenerator*>(this), Mpc, In) : -1.f;
		Packs.Add(FString::Printf(TEXT("%s:%s=%.3f(default %.3f)"), *Mpc->GetName(), *In.ToString(), V, Def));
	}
	return FString::Printf(TEXT("%.2f|%d|%d|%d|%d|%d|%d|%.3f|%.3f|%s"), CVarRDWildWind28.GetValueOnGameThread(), CVarRDWildWindDist28.GetValueOnGameThread(),
		CVarRDWildWindShadow28.GetValueOnGameThread(), WildWindMats28.Num(), WildWindPackMpcs28.Num(), Comps, On, WildWindLast28, Sway, *FString::Join(Packs, TEXT(";")));
}

TArray<FString> ARDDungeonGenerator::GetWildWind28Lines(float MaxM) const
{
	TArray<FString> Out;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) return Out;
	const FVector At = P->GetActorLocation();
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				if (!H || !H->ComponentHasTag(RDL28fTag) || !H->GetStaticMesh() || H->GetInstanceCount() == 0) continue;
				const FBoxSphereBounds B = H->Bounds;
				if (FVector::Dist2D(B.Origin, At) - B.SphereRadius > MaxM * 100.f) continue;
				TArray<FString> Ms;
				for (int32 S = 0; S < H->GetNumMaterials(); ++S) { const UMaterialInterface* M = H->GetMaterial(S); Ms.Add(M ? M->GetName() : FString(TEXT("-"))); }
				Out.Add(FString::Printf(TEXT("%s|%s|%d|%d|%s|%d"), *H->GetStaticMesh()->GetName(), *FString::Join(Ms, TEXT(",")), H->bEvaluateWorldPositionOffset ? 1 : 0,
					H->WorldPositionOffsetDisableDistance, RDL28fShadowName(H->ShadowCacheInvalidationBehavior), H->GetInstanceCount()));
			}
	}
	return Out;
}

bool URDWind28::SetAttributesWpo28(UMaterial* Material, UMaterialExpression* SetAttributes, UMaterialExpression* Wpo)
{
#if WITH_EDITOR
	UMaterialExpressionSetMaterialAttributes* S = Cast<UMaterialExpressionSetMaterialAttributes>(SetAttributes);
	if (!Material || !S || !Wpo || !Material->bUseMaterialAttributes) return false;
	if (!Material->GetEditorOnlyData()) return false;
	FMaterialAttributesInput& Root = Material->GetEditorOnlyData()->MaterialAttributes;
	UMaterialExpression* Old = Root.Expression;
	const int32 OldOut = Root.OutputIndex;
	if (!Old || Old == S) return false;
	if (S->Inputs.Num() == 0) S->Inputs.Add(FMaterialAttributesInput());
	S->Inputs[0].Connect(OldOut, Old);
	if (!S->ConnectInputAttribute(MP_WorldPositionOffset, Wpo, 0)) return false;
	Root.Connect(0, S);
	Material->MarkPackageDirty();
	UE_LOG(LogRDList28f, Log, TEXT("RDL28f %s: its attributes (%s, output %d) through %s with the world position offset of %s"), *Material->GetName(), *Old->GetName(), OldOut, *S->GetName(), *Wpo->GetName());
	return true;
#else
	return false;
#endif
}

FString URDWind28::RootAttributes28(UMaterial* Material)
{
#if WITH_EDITOR
	if (!Material || !Material->bUseMaterialAttributes) return FString();
	if (!Material->GetEditorOnlyData()) return FString();
	const FMaterialAttributesInput& Root = Material->GetEditorOnlyData()->MaterialAttributes;
	if (!Root.Expression) return FString();
	return FString::Printf(TEXT("%s|%s|%d"), *Root.Expression->GetClass()->GetName(), *Root.Expression->GetName(), Root.OutputIndex);
#else
	return FString();
#endif
}
