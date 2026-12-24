// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 7: the sea's goods.
//   "in the city of graymourne, there should be vendors selling fish and other products of the sea. make new food items and new assets if
//   necessary": Graymourne's food stall is the fishmonger's. Its name, its words and its stock are the sea's (954 sea writes them from
//   SourceArt/list21/sea21.json: the twelve sea foods, each a copy of a food of the game with its own picture and words, weight 0: never in
//   a chest, sold here and cooked at the oven); every other stand, and the town's stores that sell food, as before.
//   (The slashes' pictures, the list's other half of this PR, are data only: 954 slashicons.)
#include "RD/RDDungeonGenerator.h"

bool ARDDungeonGenerator::IsSeaStall21(int32 Trade) const
{
	return SeaStallTrade21 >= 0 && Trade == SeaStallTrade21 && SeaStallItems21.Num() > 0 && !SeaStallTown21.IsEmpty() && TownName == SeaStallTown21;
}

FString ARDDungeonGenerator::StallTitle21(int32 Trade) const
{
	return IsSeaStall21(Trade) && !SeaStallName21.IsEmpty() ? SeaStallName21 : StallName17(Trade, TownPlan == 5);
}

FString ARDDungeonGenerator::StallWords21(int32 Trade) const
{
	return IsSeaStall21(Trade) && !SeaStallBody21.IsEmpty() ? SeaStallBody21 : StallBody17(Trade);
}

TArray<FName> ARDDungeonGenerator::StallStockAt21(int32 Trade, bool* bAllFit) const
{
	if (!IsSeaStall21(Trade)) return PortStock31(Trade, StallStock17(Trade, bAllFit), bAllFit);          // (the list of 2026-12-24, PR 12: a port's goods on the other stands)
	// (the sea's goods in the table's order, those the map has and the store would price (food fits every hero))
	TArray<FName> Out;
	for (const FName& N_ : SeaStallItems21) if (FindItem(N_) >= 0 && PriceOf(N_) > 0) Out.Add(N_);
	if (bAllFit) *bAllFit = Out.Num() > 0;
	return Out;
}

FString ARDDungeonGenerator::GetSeaStall21(int32 Trade) const
{
	TArray<FString> S;
	for (const FName& N_ : StallStockAt21(Trade)) S.Add(FString::Printf(TEXT("%s:%d"), *N_.ToString(), PriceOf(N_)));
	return FString::Printf(TEXT("%d|%s|%s"), IsSeaStall21(Trade) ? 1 : 0, *StallTitle21(Trade), *FString::Join(S, TEXT(";")));
}
