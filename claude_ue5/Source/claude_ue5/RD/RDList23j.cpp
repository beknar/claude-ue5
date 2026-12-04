// The user's list of 2026-12-03b (docs/improvements23_plan.md), PR 10: Heaven's square vendors differ.
//   "in heaven, all of the vendors in the town square have the same name and model. change this so that the vendors differ in look, name
//   and goods sold. the names should match the gender of the model."
// The kiosks' keepers are data: 961 vendors makes "Heaven.Stalls" defs Stall20_<trade> (SpawnTownPeople takes them as every city's). What
// is code is the market's trader: it was the town's one trader def, the one the kiosks fell back to; a city with a def "Market23" of its
// "<city>.Stalls" gives it to its market's trader (SpawnTownPeople), and rd.Vendors23 0 gives the town's trader as before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDVendors23(TEXT("rd.Vendors23"), 1, TEXT("A market's trader its own def where the city has one (\"Market23\" of \"<city>.Stalls\", 961 vendors) (1), or the town's trader as before (0); read when the town's people are made"));
	const FName RDV23Market(TEXT("Market23"));
}

int32 ARDDungeonGenerator::MarketKeeper23() const
{
	if (CVarRDVendors23.GetValueOnGameThread() == 0) return -1;
	const FString Here = StallsTown21();
	for (int32 J = 0; J < Townsfolk.Num(); ++J)
		if (Townsfolk[J].Name == RDV23Market && Townsfolk[J].Town == Here && Townsfolk[J].Mesh) return J;
	return -1;
}

TArray<FString> ARDDungeonGenerator::GetMarketKeepers23() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		const ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T) || T->Stall17 >= 0 || T->TownRole != ERDTownRole::Trader || !Townsfolk.IsValidIndex(T->Def)) continue;
		const int32 B = T->GetHomeBuilding();
		if (!S->TownBlds.IsValidIndex(B) || S->TownBlds[B].Kind != TK_Store) continue;
		const FRDTownsfolkDef& D = Townsfolk[T->Def];
		const USkinnedAsset* Drawn = T->Body ? T->Body->GetSkinnedAsset() : nullptr;
		TArray<FString> Look;
		TArray<USkeletalMeshComponent*> Sk; const_cast<ARDTownsfolk*>(T)->GetComponents<USkeletalMeshComponent>(Sk);
		for (const USkeletalMeshComponent* C : Sk)
			for (int32 M = 0; C && M < C->GetNumMaterials(); ++M) Look.Add(C->GetMaterial(M) ? C->GetMaterial(M)->GetName() : TEXT("-"));
		Out.Add(FString::Printf(TEXT("%d|%d|%s|%s|%s|%s|%s|%s"), B, I, *D.Name.ToString(), Drawn ? *Drawn->GetName() : TEXT(""), *D.Title, *D.Calling,
			*FString::Join(Look, TEXT(",")), *D.Town));
	}
	return Out;
}
