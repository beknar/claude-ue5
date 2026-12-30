// The user's list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md), PR 13's second half: the ships' logs.
//   Elias Driftwood sells the logs of lost ships. Read, a log marks one shipwreck of the wilds' coast (list 12's structure "shipwreck") on her
//   maps: the nearest to Graymourne that no log, map or digging of hers has taken, so every log is a wreck of its own. A chest is buried beside
//   it, dug as a treasure map's (TickRewards15 lays it, RewardInteract15 digs it: the buried chest's own gold and things, a tier's).
//   A log can be read anywhere; its wreck is looked for once she is under the open sky (a ring of the structures' cells after a ring, 2 ms a
//   frame). The wrecks' ids are saved with the game (URDGameInstance::ShipLogs31); with none left the log is given back.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDList34h.h"          // (the list of 2026-12-28, PR 15: the dinosaur steppes' pools)
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "HAL/PlatformTime.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList31f, Log, All);

FString ARDDungeonGenerator::LogShip31(int32 WreckId) const
{
	return ShipLogShips31.Num() > 0 ? ShipLogShips31[FRDWildWorld::Hash(WreckId, 3113, Wild ? (uint32)Wild->Seed : 1u) % (uint32)ShipLogShips31.Num()] : FString(TEXT("a lost ship"));
}

int32 ARDDungeonGenerator::UseShipLog31(FName Item)
{
	if (ShipLogItem31.IsNone() || Item != ShipLogItem31) return -1;
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !PlayerCombat) return 0;
	if (GI->ShipLogs31.Contains(-1)) { PlayerCombat->ShowMessage(TEXT("You are still working out where the last log's ship went down: get under the open sky")); return 0; }
	GI->ShipLogs31.Add(-1);
	WreckRing31 = -1;
	PlayerCombat->ShowMessage(IsWildReady() ? TEXT("You read the log to its last entry, and the bearings in it") : TEXT("You read the log to its last entry: you will know the place once you are under the open sky"));
	return 1;
}

bool ARDDungeonGenerator::WreckSpot31(const FRDWildPlace& P, FVector2D& Spot) const
{
	// (18 to 60 m from the hull, on the land's side of it: dry, off the roads, over the tide, gentle; by the place's own hash, the same every look
	// (the caves' maps ask 16 spots of 22 to 35 m: by the sea half of them are water))
	for (int32 Try = 0; Try < 64; ++Try)
	{
		const float Ang = FRDWildWorld::Rand01(P.Id, 3120 + Try, Wild->Seed) * 2.f * PI, Far = 18.f + 42.f * (Try / 64.f);
		const FVector2D Q = P.At + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * Far;
		FRDWSample Sm; Wild->Sample(Q.X, Q.Y, Sm, false); RDPool34Apply(*Wild, Q.X, Q.Y, Sm);
		if (Sm.WaterKind != 0 || Sm.Lava > 0.05f || Sm.Road > 0.05f) continue;
		const double H0 = Wild->Height(Q.X, Q.Y);
		if (H0 < 0.5) continue;
		bool bSteep = false;
		for (int32 K = 0; K < 4 && !bSteep; ++K) bSteep = FMath::Abs(Wild->Height(Q.X + 3.0 * FMath::Cos(K * PI / 2.0), Q.Y + 3.0 * FMath::Sin(K * PI / 2.0)) - H0) > 1.4;
		if (!bSteep) { Spot = Q; return true; }
	}
	return false;
}

void ARDDungeonGenerator::SearchWreck31(URDGameInstance* GI, int32 Slot, const FVector2D& Her)
{
	const int32 Want = WildSiteKinds.IndexOfByPredicate([this](const FRDWildSiteKind& K) { return K.Name == ShipLogKind31; });
	FVector2D Mid = Her;
	for (const FRDWildTown& Tw : Wild->Towns) if (Tw.Name == ShipLogTown31) Mid = Tw.Site;
	const int32 Rmax = FMath::CeilToInt(ShipLogKm31 * 1000.0 / FRDWildWorld::SiteCellM);
	if (WreckRing31 < 0) { WreckRing31 = 0; WreckStep31 = 0; WreckAsked31 = 0; WreckCand31.Reset(); }
	const FIntPoint C0 = Wild->SiteCellOf(Mid.X, Mid.Y);
	const double T0 = FPlatformTime::Seconds();
	int32 Found = -1;
	while (Want >= 0 && WreckRing31 <= Rmax && FPlatformTime::Seconds() - T0 < 0.002)
	{
		// (the ring's cells in turn: its four sides)
		const int32 Rg = WreckRing31, Cells = Rg == 0 ? 1 : 8 * Rg;
		if (WreckStep31 < Cells)
		{
			FIntPoint Off(0, 0);
			if (Rg > 0)
			{
				const int32 Side = WreckStep31 / (2 * Rg), Kk = WreckStep31 % (2 * Rg);
				Off = Side == 0 ? FIntPoint(-Rg + Kk, -Rg) : Side == 1 ? FIntPoint(Rg, -Rg + Kk) : Side == 2 ? FIntPoint(Rg - Kk, Rg) : FIntPoint(-Rg, Rg - Kk);
			}
			++WreckStep31; ++WreckAsked31;
			TArray<FRDWildPlace> Ps; Wild->SitesIn(C0 + Off, Ps);
			for (const FRDWildPlace& P : Ps)
			{
				FVector2D Sp;
				if (P.Site != Want || GI->ShipLogs31.Contains(P.Id) || GI->TreasureMaps15.Contains(P.Id) || GI->TreasuresDug15.Contains(P.Id) || !WreckSpot31(P, Sp)) continue;
				WreckCand31.Add(P);
			}
			continue;
		}
		// (a ring asked: the nearest, once nothing of the next ring can be nearer)
		double Bd = 1e18;
		for (int32 I = 0; I < WreckCand31.Num(); ++I) { const double Dd = FVector2D::Distance(WreckCand31[I].At, Mid); if (Dd < Bd) { Bd = Dd; Found = I; } }
		if (Found >= 0 && (Bd <= Rg * FRDWildWorld::SiteCellM || Rg == Rmax)) break;
		Found = -1;
		++WreckRing31; WreckStep31 = 0;
	}
	if (Found >= 0)
	{
		const FRDWildPlace P = WreckCand31[Found];
		WreckRing31 = -1; WreckCand31.Reset();
		GI->ShipLogs31[Slot] = P.Id;
		GI->TreasureMaps15.AddUnique(P.Id);
		WildMarked15.Add(P.Id); GI->WildMarked15.AddUnique(P.Id); WildMarkedCacheFor15 = -1;
		ShipLogLook31 = 0.f;
		if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("The log of %s: its wreck is marked on your map, a chest buried beside it"), *LogShip31(P.Id)));
		UE_LOG(LogRDList31f, Log, TEXT("RDLOG31 %s: wreck %d at (%.0f, %.0f) m, %.1f km from %s, %d cells asked"), *LogShip31(P.Id), P.Id, P.At.X, P.At.Y,
			FVector2D::Distance(P.At, Mid) / 1000.0, *ShipLogTown31, WreckAsked31);
		WildAutosave(TEXT("found"));
	}
	else if (Want < 0 || WreckRing31 > Rmax)
	{
		// (every wreck of the coast has been told: the log is hers again)
		UE_LOG(LogRDList31f, Warning, TEXT("RDLOG31 no wreck left within %.0f km (%d cells asked): the log given back"), ShipLogKm31, WreckAsked31);
		WreckRing31 = -1; WreckCand31.Reset();
		GI->ShipLogs31.RemoveAt(Slot);
		if (PlayerCombat) { PlayerCombat->AddItem(ShipLogItem31, 1); PlayerCombat->ShowMessage(TEXT("The bearings lead to no wreck you do not know already")); }
	}
}

void ARDDungeonGenerator::TickShipLogs31(float Dt, const FVector& Her)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || GI->ShipLogs31.Num() == 0 || !IsWildReady()) return;
	if (const int32 Wait = GI->ShipLogs31.Find(-1); Wait != INDEX_NONE) SearchWreck31(GI, Wait, FVector2D(Her.X / 100.0, Her.Y / 100.0));
	ShipLogLook31 -= Dt;
	if (ShipLogLook31 > 0.f) return;
	ShipLogLook31 = 1.f;
	// (each wreck's chest: its spot told to the buried chests before they ask (as the cave maps'))
	for (const int32 Id : GI->ShipLogs31)
	{
		if (Id < 0 || GI->TreasuresDug15.Contains(Id)) continue;
		if (const FTreasureSpot15* Was = TreasureSpots15.Find(Id); Was && Was->Landmark == TEXT("wreck")) continue;
		FRDWildPlace P; FVector2D Sp;
		if (!Wild->FindPlace(Id, P) || !WreckSpot31(P, Sp)) continue;
		FTreasureSpot15 Ts; Ts.LmAt = P.At; Ts.Landmark = TEXT("wreck"); Ts.Spot = Sp;
		TreasureSpots15.Add(Id, Ts);
	}
}

TArray<FString> ARDDungeonGenerator::GetShipLogs31() const
{
	TArray<FString> Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	Out.Add(FString::Printf(TEXT("search|%d|%d|%d"), GI && GI->ShipLogs31.Contains(-1) ? 1 : 0, WreckRing31, WreckAsked31));
	if (!GI || !IsWildReady()) return Out;
	for (const int32 Id : GI->ShipLogs31)
	{
		FRDWildPlace P; FVector2D Sp = FVector2D::ZeroVector;
		if (Id < 0 || !Wild->FindPlace(Id, P)) continue;
		WreckSpot31(P, Sp);
		Out.Add(FString::Printf(TEXT("log|%d|%.1f|%.1f|%.1f|%.1f|%d|%d|%s"), Id, P.At.X, P.At.Y, Sp.X, Sp.Y, IsWildMarked15(Id) ? 1 : 0, GI->TreasuresDug15.Contains(Id) ? 1 : 0, *LogShip31(Id)));
	}
	return Out;
}

int32 ARDDungeonGenerator::ForgetShipLogs31()
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return 0;
	const TArray<int32> Ids = GI->ShipLogs31;
	for (const int32 Id : Ids)
	{
		if (Id < 0) continue;
		WildMarked15.Remove(Id); WildFound.Remove(Id); GI->WildMarked15.Remove(Id); GI->TreasureMaps15.Remove(Id); GI->TreasuresDug15.Remove(Id); TreasureSpots15.Remove(Id);
		if (FRewardLaid15* Rl = ChestsLaid15.Find(Id)) { DropReward15(*Rl); ChestsLaid15.Remove(Id); }
	}
	GI->ShipLogs31.Reset(); WreckRing31 = -1; WreckCand31.Reset(); WildMarkedCacheFor15 = -1;
	return Ids.Num();
}
