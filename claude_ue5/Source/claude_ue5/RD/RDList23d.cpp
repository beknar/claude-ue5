// The user's list of 2026-12-03, the second (docs/improvements23.txt; the plan docs/improvements23_plan.md), PR 4: "there are no monsters that
// guard the dungeon entrance in ashenreach. there should be monsters that guard every dungeon entrance."
//  - every city with a dungeon of its own (Vel Morrath, Ashenreach, Graymourne, Kethrys Spire, Heaven) has guards in the hall before its way
//    down, as Brokenspire's Mistward Hall has (SpawnTownGuards): kinds of its dungeon's own by name (959 guards writes TownGuards23 from
//    SourceArt/list23/guards23.json), at its dungeon's first game tier, on the hall's free tiles between its door and the gate (4.5 m off
//    the gate), leashed to the hall (HomeRoom: the town's militia leave them be), kept dead per town (GuardsDead, swapped per town as
//    before). Brokenspire's quest goal "guards" counts Brokenspire's dead only.
//  - each wild cave mouth (the landmark tower's, RDList15h.cpp) has two or three of the cave's kinds of its tier round it, laid while she
//    is within 250 m of it and gone past 400 m or when the mouth goes; one killed stays dead (WildKilled, its own range: (14 << 40) + the
//    tower's square x 4 + n).
// rd.Guards23 0: neither (the cities' halls empty and the mouths unguarded, as before).

#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDMonster.h"
#include "RD/RDWild.h"
#include "RD/RDGameInstance.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23d, Log, All);

static TAutoConsoleVariable<int32> CVarRDGuards23(TEXT("rd.Guards23"), 1,
	TEXT("The list of 2026-12-03, the second (PR 4): 1 = guards in every city's dungeon hall (a town built after it changes) and round every wild cave's mouth; 0 = Brokenspire's hall only, as before"));
bool RDGuards23On() { return CVarRDGuards23.GetValueOnGameThread() != 0; }

namespace
{
	/** a cave mouth's guard's key in WildKilled: (14 << 40) + its tower's square (each axis offset into 16 bits) x 4 + n */
	int64 RDG23CaveKey(const FIntPoint& Cell, int32 N)
	{
		const int64 Sq = ((int64)(uint16)(Cell.X + 32768) << 16) | (int64)(uint16)(Cell.Y + 32768);
		return (14LL << 40) + Sq * 4 + (N & 3);
	}

	/** a city's line of TownGuards23: "<town>|<least>|<most>|<tier>|<kind>,<kind>,...[|<title>]" */
	struct FRDG23Line { FString Town, Title; int32 Least = 0, Most = 0, Tier = 1; TArray<FString> Kinds; };
	bool RDG23Parse(const FString& S, FRDG23Line& Out)
	{
		TArray<FString> P; S.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 5) return false;
		Out.Town = P[0]; Out.Least = FCString::Atoi(*P[1]); Out.Most = FCString::Atoi(*P[2]); Out.Tier = FMath::Max(1, FCString::Atoi(*P[3]));
		P[4].ParseIntoArray(Out.Kinds, TEXT(","), true);
		for (FString& K : Out.Kinds) K.TrimStartAndEndInline();
		Out.Title = P.Num() > 5 ? P[5] : FString();
		return !Out.Town.IsEmpty() && Out.Kinds.Num() > 0;
	}
}

bool ARDDungeonGenerator::CityGuardsLine23(FString& Town, int32& Least, int32& Most, int32& Tier, TArray<int32>& Kinds, FString& Title) const
{
	Kinds.Reset();
	if (!bTown || bTownHome || TownName.IsEmpty()) return false;
	for (const FString& S : TownGuards23)
	{
		FRDG23Line L;
		if (!RDG23Parse(S, L) || L.Town != TownName) continue;
		for (const FString& Nm : L.Kinds)
		{
			const FName N(*Nm);
			const int32 K = Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Name == N && D.Mesh; });
			if (K >= 0) Kinds.Add(K);
		}
		Town = L.Town; Least = FMath::Min(L.Least, L.Most); Most = FMath::Max(L.Least, L.Most); Title = L.Title;
		// (the dungeon's first tier: the chain's own where it names the town (its base + 1), else the line's)
		Tier = L.Tier;
		for (const FRDChainLink& C : Chain()) if (C.Town == TownName && C.TierBase > 0) { Tier = C.TierBase + 1; break; }
		Tier = FMath::Clamp(Tier, 1, GameTierMax);
		return true;
	}
	return false;
}

void ARDDungeonGenerator::SpawnCityGuards23(ARDSection* S)
{
	if (!S || !RDGuards23On() || !HasTownDungeon() || S->CastleHallRoom < 0 || Monsters.Num() == 0) return;
	FString Town, Title; int32 Least = 0, Most = 0, Tier = 1; TArray<int32> Kinds;
	if (!CityGuardsLine23(Town, Least, Most, Tier, Kinds, Title))
	{
		UE_LOG(LogRDList23d, Warning, TEXT("RDGUARDS23 %s: no line in TownGuards23 (959 guards): its dungeon's hall unguarded"), *TownName);
		return;
	}
	if (Kinds.Num() == 0) { UE_LOG(LogRDList23d, Warning, TEXT("RDGUARDS23 %s: none of its line's kinds among the monsters"), *TownName); return; }
	if (Title.IsEmpty()) Title = FString::Printf(TEXT("Guard of %s's depths"), *TownName);
	// (the number and kinds from the town's seed, as Brokenspire's; another salt: the two never share a draw)
	FRandomStream R((int32)HashCombine((uint32)StartSeed, 0x6A4D23u));
	TownGuardsPlanned = R.RandRange(Least, Most);
	// (the hall's free tiles between its door and the gate: 4.5 m or more off the gate (room to come in and go down), off the hall's own
	// doorway (its last 1.5 m before the door, within 2.5 m of the axis); those nearest the axis first, so they stand in the way)
	const FVector Gate = S->MistgateAt;
	FVector N = S->MistgateNormal.GetSafeNormal2D();
	if (N.IsNearlyZero()) N = FVector(1.f, 0.f, 0.f);
	const FVector Side(-N.Y, N.X, 0.f);
	TArray<FVector> Free = S->GetRoomFreeTiles(S->CastleHallRoom);
	float MaxD = 0.f;
	for (const FVector& P : Free) MaxD = FMath::Max(MaxD, (float)FVector::DotProduct(P - Gate, N));
	Free.RemoveAll([&](const FVector& P)
	{
		const float D = FVector::DotProduct(P - Gate, N), Lat = FMath::Abs(FVector::DotProduct(P - Gate, Side));
		return FVector::Dist2D(P, Gate) < 450.f || D < 0.f || (D > MaxD - 150.f && Lat < 250.f);
	});
	for (int32 I = Free.Num() - 1; I > 0; --I) Free.Swap(I, R.RandRange(0, I));
	Free.StableSort([&](const FVector& A, const FVector& B)
	{
		const int32 Ba = FMath::FloorToInt(FMath::Abs(FVector::DotProduct(A - Gate, Side)) / 450.f), Bb = FMath::FloorToInt(FMath::Abs(FVector::DotProduct(B - Gate, Side)) / 450.f);
		return Ba < Bb;
	});
	const URDGameInstance* GI = URDGameInstance::Of(this);
	float MeanH = 1.f, MeanD = 1.f;
	const bool bWildMeans = MeanWildFactors(MeanH, MeanD, Tier);
	for (int32 G = 0; G < TownGuardsPlanned && G < Free.Num(); ++G)
	{
		const int32 Kind = Kinds[R.RandRange(0, Kinds.Num() - 1)];
		const bool bDead = GI && GI->GuardsDead.Contains(G);
		TownGuardSpots23.Add(FString::Printf(TEXT("%d|%s|%.0f|%.0f|%.0f|%d"), G, *Monsters[Kind].Name.ToString(), Free[G].X, Free[G].Y, Free[G].Z, bDead ? 1 : 0));
		if (bDead) continue;
		ARDMonster* M = SpawnMonsterKind(Kind, Free[G], Tier, 1.f, 1.f, 1.f, Title);
		if (!M) continue;
		// (its strength against the kinds met in the wilds at that tier (their wild bands), as an open-ground monster of the tier: a town's
		// section has no tier of the dungeon's; then its own rules again)
		if (bWildMeans) { M->bOpenGround = true; M->Empower(Tier, 1.f, 1.f, 1.f, Title); M->bOpenGround = false; }
		M->HomeRoom = S->CastleHallRoom; M->GuardIndex = G;
		TownGuards.Add(M);
	}
	UE_LOG(LogRDList23d, Log, TEXT("RDGUARDS23 %s: %d of %d guards in its hall (room %d), tier %d, %d kinds"), *TownName, TownGuards.Num(), TownGuardsPlanned, S->CastleHallRoom, Tier, Kinds.Num());
}

int32 ARDDungeonGenerator::HomeGuardsDead23() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return 0;
	// (the game instance's fields hold the current town's; Brokenspire's are in the store while another town is current. A dungeon's level
	// always has Brokenspire's in the fields: the way down swaps them back)
	if (HomeTownName.IsEmpty() || GI->CurrentTown.IsEmpty() || GI->CurrentTown == HomeTownName) return GI->GuardsDead.Num();
	const FRDTownSave* B = GI->TownStore.Find(HomeTownName);
	return B ? B->GuardsDead.Num() : 0;
}

bool ARDDungeonGenerator::HomeHallClear23() const
{
	// (another city's own hall cleared is not the Mistward Hall: before, the number planned was the last town's, so Brokenspire's left over
	// from a visit, and a city with no guards read as cleared)
	if (HomeTownName.IsEmpty()) return false;
	FRandomStream R((int32)HashCombine((uint32)HomeTownSeed, 0x6A4Du));
	const int32 Planned = R.RandRange(FMath::Min(TownGuardsMin, TownGuardsMax), FMath::Max(TownGuardsMin, TownGuardsMax));
	return Planned > 0 && HomeGuardsDead23() >= Planned;
}

FString ARDDungeonGenerator::GetTownGuards23() const
{
	FString Town, Title; int32 Least = 0, Most = 0, Tier = 0; TArray<int32> Kinds;
	CityGuardsLine23(Town, Least, Most, Tier, Kinds, Title);
	TArray<FString> Names;
	for (const int32 K : Kinds) Names.AddUnique(Monsters[K].Name.ToString());
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return FString::Printf(TEXT("%s|%d|%d|%d|%d|%s|%d|%d|%s"), *TownName, Tier, TownGuardsPlanned, GetTownGuards().Num(), S ? S->CastleHallRoom : -1,
		*FString::Join(Names, TEXT(",")), Least, Most, *Title);
}

// ------------------------------------------------------------------------------------------------ the caves' mouths
void ARDDungeonGenerator::TickCaveGuards23(const FVector& Her)
{
	const bool bOn = RDGuards23On() && bWild && bCombat && IsWildReady() && CaveMouth15.IsValid() && CaveCell15.X != INT32_MAX;
	const float D = bOn ? FVector::Dist2D(Her, CaveMouthAt15) : MAX_flt;
	// (laid and every one of them gone by another's hand (the wilds' monsters cleared, a restart): laid again, the killed left out)
	if (CaveGuardsCell23.X != INT32_MAX && CaveGuards23.Num() > 0 && !CaveGuards23.ContainsByPredicate([](const TObjectPtr<ARDMonster>& M) { return IsValid(M); }))
	{
		CaveGuards23.Reset(); CaveGuardsCell23 = FIntPoint(INT32_MAX, INT32_MAX);
	}
	const bool bLaid = CaveGuardsCell23.X != INT32_MAX;
	// (gone: the mouth moved to another tower or went, she is 400 m off, or the switch is off)
	if (bLaid && (!bOn || CaveGuardsCell23 != CaveCell15 || D > 40000.f))
	{
		for (ARDMonster* M : CaveGuards23) if (IsValid(M)) M->Destroy();
		CaveGuards23.Reset();
		CaveGuardsCell23 = FIntPoint(INT32_MAX, INT32_MAX);
	}
	if (!bOn || CaveGuardsCell23 == CaveCell15 || D > 25000.f) return;
	CaveGuardsCell23 = CaveCell15;
	CaveGuards23.Reset();
	const int32 Tier = FMath::Clamp(Wild->TierAt(WildLandmarkAt.X, WildLandmarkAt.Y), 1, GameTierMax);
	TArray<int32> Kinds; CaveKinds15(Tier, Kinds);
	if (Kinds.Num() == 0) { UE_LOG(LogRDList23d, Warning, TEXT("RDGUARDS23 the cave %d_%d (tier %d): no cave kind"), CaveCell15.X, CaveCell15.Y, Tier); return; }
	URDGameInstance* GI = URDGameInstance::Of(this);
	FRandomStream R((int32)FRDWildWorld::Hash(CaveCell15.X, CaveCell15.Y, Wild->Seed + 2323u));
	const int32 Num = FMath::Clamp(R.RandRange(FMath::Min(CaveGuards23Count.X, CaveGuards23Count.Y), FMath::Max(CaveGuards23Count.X, CaveGuards23Count.Y)), 0, 4);
	const FVector Out = CaveMouthOut15.GetSafeNormal2D();
	const FVector Side(-Out.Y, Out.X, 0.f);
	const float Face = Out.Rotation().Yaw;
	int32 Laid = 0;
	for (int32 I = 0; I < Num; ++I)
	{
		// (the draws first, so one killed leaves the others where they stood: a row across the way in, 4.5 to 7.5 m out before the mouth)
		const int32 Kind = Kinds[R.RandRange(0, Kinds.Num() - 1)];
		const float Fwd = R.FRandRange(450.f, 750.f), Lat = (I - (Num - 1) * 0.5f) * 320.f + R.FRandRange(-60.f, 60.f);
		const int64 Key = RDG23CaveKey(CaveCell15, I);
		if (GI && GI->WildKilled.Contains(Key)) continue;
		const FVector At = CaveMouthAt15 + Out * Fwd + Side * Lat;
		const FVector Ground(At.X, At.Y, WildGroundZ(At));
		ARDMonster* M = SpawnWildMonsterAt(Monsters[Kind], Ground, Face, (int32)FRDWildWorld::Hash(CaveCell15.X * 4 + I, CaveCell15.Y, Wild->Seed + 2324u), Tier, 1.f, TEXT("Cave Guard"));
		if (!M) continue;
		M->WildKey = Key;
		CaveGuards23.Add(M);
		++Laid;
	}
	UE_LOG(LogRDList23d, Log, TEXT("RDGUARDS23 the cave %d_%d (tier %d): %d of %d guards at its mouth"), CaveCell15.X, CaveCell15.Y, Tier, Laid, Num);
}

TArray<FString> ARDDungeonGenerator::GetCaveGuards23() const
{
	// (tests: "cell|<x>_<y>|<planned>|<laid>" then a line a guard "<key>|<kind>|<x>|<y>|<z>|<dead 0/1>|<tier>|<max health>|<laid at x>|<y>|<z>", then the keys of the
	// tower's square kept dead "dead|<n>|<key>...")
	TArray<FString> Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	int32 Alive = 0;
	for (const ARDMonster* M : CaveGuards23) if (IsValid(M) && !M->IsDead()) ++Alive;
	Out.Add(FString::Printf(TEXT("cell|%d_%d|%d|%d"), CaveGuardsCell23.X, CaveGuardsCell23.Y, CaveGuards23.Num(), Alive));
	for (const ARDMonster* M : CaveGuards23)
	{
		if (!IsValid(M)) continue;
		const FVector L = M->GetActorLocation();
		Out.Add(FString::Printf(TEXT("%lld|%s|%.0f|%.0f|%.0f|%d|%d|%.0f|%.0f|%.0f|%.0f"), M->WildKey, *M->MonsterName.ToString(), L.X, L.Y, L.Z, M->IsDead() ? 1 : 0, M->Tier, M->GetMaxHealth(),
			M->HomeAt.X, M->HomeAt.Y, M->HomeAt.Z));
	}
	if (GI && CaveCell15.X != INT32_MAX)
	{
		FString Dead; int32 Nd = 0;
		for (int32 I = 0; I < 4; ++I) { const int64 K = RDG23CaveKey(CaveCell15, I); if (GI->WildKilled.Contains(K)) { Dead += FString::Printf(TEXT("|%lld"), K); ++Nd; } }
		Out.Add(FString::Printf(TEXT("dead|%d%s"), Nd, *Dead));
	}
	return Out;
}
