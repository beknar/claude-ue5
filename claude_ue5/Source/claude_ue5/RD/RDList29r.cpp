// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 21a: the wilds-only enemies.
//
// The kinds (980 monsters, SourceArt/list29/wildfoes29.json) are Monsters defs of brokenspire with Tier 0, Weight 0 and the wild band 99,
// so no tier draw, dungeon, cave or summoning takes them (WildKindsForTier, the caves' filter and 910 all leave a band of 99 out). They
// come only through this file's swap, from the generator's WildFoes29 table:
//   - a draw of the wilds (a place's guards, a roamer, an ambush of the director, a scenery's guardians) is swapped for one of the table's
//     kinds WildFoes29Share of the time when one fits: its biomes ("*" any) hold the draw's biome, its band the area's tier, its places
//     (empty: any draw) one of the draw's tokens ("ruin", "ruin:<kind>", "site", "site:<kind>", "lair", "spawn", "roam", "ambush",
//     "scenery"), and a night kind (the werewolf) only by night (IsWildNight15). Each by its weight. The swap reads streams of its own
//     (2901, 2902, by the place's id, the roamer's cell, the ambush's spot), so every other draw keeps its numbers;
//   - a roamer's cell is worked out once (RoamerOf15's cache): a night kind is allowed there whatever the hour and the roamer walks by
//     night only (When 1);
//   - the giants of the table (bGiant: the dragon, the demon lord) are appended to GiantKinds18 by the stage; GiantOf18 leaves them out
//     of every cell but those in their biomes and band, where one of them takes the cell WildFoes29GiantShare of the time (a stream of its
//     own, 2911), else the cell keeps its old draw;
//   - at most rd.Giants29Max giants stand at a time (4; 0: no cap): TickGiants18 lays none past it (a cell's giant waits until one is
//     slain or taken away), nor SpawnGiantGroup29.
// rd.WildFoes29 0: the tier draw alone, no giant of the table: the wilds as before (the caches of roamers and giants are emptied when the
// switch changes).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDMonster.h"
#include "RD/RDGameInstance.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29r, Log, All);

static TAutoConsoleVariable<int32> CVarRDWildFoes29(TEXT("rd.WildFoes29"), 1,
	TEXT("The list of 2026-12-17, PR 21a: the wilds-only enemies (1: drawn by biome, place, band and hour from WildFoes29, their giants in ")
	TEXT("their biomes; 0: the tier draw alone, as before)"));
static TAutoConsoleVariable<int32> CVarRDGiants29Max(TEXT("rd.Giants29Max"), 4,
	TEXT("The list of 2026-12-17, PR 21a: the most giants standing at a time in the wilds (0: no cap, list 18's rule)"));

namespace
{
	/** the Monsters index of a def by name, with a mesh; -1 */
	int32 RDL29rDefIndex(const TArray<FRDMonsterDef>& Ms, FName Def)
	{
		for (int32 I = 0; I < Ms.Num(); ++I) if (Ms[I].Name == Def && Ms[I].Mesh) return I;
		return -1;
	}

	bool RDL29rBiomeIn(const TArray<FString>& Biomes, const FString& Biome)
	{
		for (const FString& B : Biomes) if (B == TEXT("*") || B.Equals(Biome, ESearchCase::IgnoreCase)) return true;
		return false;
	}

	bool RDL29rPlaceIn(const TArray<FString>& Places, const TArray<FString>& Tokens)
	{
		if (Places.Num() == 0) return true;
		for (const FString& P : Places) for (const FString& T : Tokens) if (P.Equals(T, ESearchCase::IgnoreCase)) return true;
		return false;
	}

	bool RDL29rNight(float Hour) { return Hour >= 20.f || Hour < 5.5f; }
}

bool ARDDungeonGenerator::WildFoes29On() { return CVarRDWildFoes29.GetValueOnGameThread() != 0; }
int32 ARDDungeonGenerator::Giants29Max() { return FMath::Max(0, CVarRDGiants29Max.GetValueOnGameThread()); }

int32 ARDDungeonGenerator::WildFoePick29(const FString& Biome, int32 Tier, bool bNight, bool bAnyHour, const TArray<FString>& Tokens, uint32 Salt) const
{
	// (the table's index of the kind a draw takes, or -1: the draw keeps its own)
	if (!WildFoes29On() || WildFoes29.Num() == 0) return -1;
	const uint32 Seed = Wild ? Wild->Seed : 0u;
	TArray<int32> Fit; float Sum = 0.f;
	for (int32 I = 0; I < WildFoes29.Num(); ++I)
	{
		const FRDWildFoe29& F = WildFoes29[I];
		if (F.bGiant || F.Weight <= 0.f || Tier < F.TierMin || Tier > F.TierMax) continue;
		if (F.bNight && !bNight && !bAnyHour) continue;
		if (!RDL29rBiomeIn(F.Biomes, Biome) || !RDL29rPlaceIn(F.Places, Tokens)) continue;
		if (RDL29rDefIndex(Monsters, F.Def) < 0) continue;
		Fit.Add(I); Sum += F.Weight;
	}
	if (Fit.Num() == 0) return -1;
	if (FRDWildWorld::Rand01((int32)Salt, 2901, Seed) >= WildFoes29Share) return -1;
	float U = FRDWildWorld::Rand01((int32)Salt, 2902, Seed) * Sum;
	for (const int32 I : Fit) { U -= WildFoes29[I].Weight; if (U <= 0.f) return I; }
	return Fit.Last();
}

int32 ARDDungeonGenerator::WildFoeSwap29(int32 Kind, const FVector2D& AtM, int32 Tier, uint32 Salt, const FRDWildPlace* P, const TCHAR* Ctx, bool* bNightFoe) const
{
	if (bNightFoe) *bNightFoe = false;
	if (!WildFoes29On() || WildFoes29.Num() == 0 || !Wild) return Kind;
	const FString Biome = Wild->BiomeName(P ? P->Biome : Wild->BiomeAt(AtM.X, AtM.Y));
	// (the draw's tokens: its place's kind (a ruin's or structure's own name too), else the caller's)
	TArray<FString> Tokens;
	if (P)
	{
		if (P->Kind == TEXT("ruins"))
		{
			Tokens.Add(TEXT("ruin"));
			const int32 Rk = WildRuinKindOf(*P);
			if (WildRuinKinds.IsValidIndex(Rk)) Tokens.Add(TEXT("ruin:") + WildRuinKinds[Rk].Name.ToString());
		}
		if (WildSiteKinds.IsValidIndex(P->Site)) { Tokens.Add(TEXT("site")); Tokens.Add(TEXT("site:") + WildSiteKinds[P->Site].Name.ToString()); }
		if (P->Scenery >= 0) Tokens.Add(TEXT("scenery"));
		Tokens.Add(P->Kind);
	}
	if (Ctx && *Ctx) Tokens.Add(Ctx);
	// (PR #301's review: a night kind is drawn only for a roamer (hidden by day, R.When) or an ambush (an event of its moment); a place's and a
	// scenery's guards stand for good, so their draw takes no hour and no night kind: the same place gets the same guards whenever it loads)
	const bool bTimed = bNightFoe != nullptr || (Ctx && FCString::Strcmp(Ctx, TEXT("ambush")) == 0);
	const int32 F = WildFoePick29(Biome, Tier, bTimed && IsWildNight15(), bNightFoe != nullptr, Tokens, Salt);
	if (F < 0) return Kind;
	const int32 D = RDL29rDefIndex(Monsters, WildFoes29[F].Def);
	if (D < 0) return Kind;
	if (bNightFoe) *bNightFoe = WildFoes29[F].bNight;
	return D;
}

bool ARDDungeonGenerator::IsWildFoeGiant29(FName Def) const
{
	for (const FRDWildFoe29& F : WildFoes29) if (F.Def == Def) return true;
	return false;
}

bool ARDDungeonGenerator::WildGiantOk29(FName Def, const FVector2D& AtM, int32 Tier) const
{
	if (!WildFoes29On() || !Wild) return false;
	const FString Biome = Wild->BiomeName(Wild->BiomeAt(AtM.X, AtM.Y));
	for (const FRDWildFoe29& F : WildFoes29)
		if (F.Def == Def && F.bGiant && Tier >= F.TierMin && Tier <= F.TierMax && RDL29rBiomeIn(F.Biomes, Biome)) return true;
	return false;
}

int32 ARDDungeonGenerator::LiveGiants29() const
{
	int32 N = 0;
	for (const auto& Kv : Giants18) if (const ARDMonster* M = Kv.Value.Get(); M && !M->IsDead()) ++N;
	return N;
}

bool ARDDungeonGenerator::GiantCapped29() const
{
	const int32 Mx = Giants29Max();
	return Mx > 0 && LiveGiants29() >= Mx;
}

void ARDDungeonGenerator::WildFoesTick29()
{
	// (the caches worked out with the switch as it was are emptied when it changes: the roamers' and giants' cells are drawn again)
	const int32 On = WildFoes29On() ? 1 : 0;
	if (WildFoesSeen29 >= 0 && WildFoesSeen29 != On) ResetWildFoes29();
	WildFoesSeen29 = On;
}

void ARDDungeonGenerator::ResetWildFoes29()
{
	RoamerCache15.Reset();
	GiantCache18.Reset();
	// (PR #301's review: the roamers and giants standing were drawn with the switch as it was, and their ids stay in the cells drawn again:
	// they are taken away and laid again from the new draw by the next tick; the dead are left, a test's giants too)
	int32 Gone = 0;
	for (auto It = Roamers15.CreateIterator(); It; ++It)
	{
		ARDMonster* M = It.Value().Get();
		if (M && M->IsDead()) continue;
		if (M) { M->Destroy(); ++Gone; }
		RoamerAngles15.Remove(It.Key()); It.RemoveCurrent();
	}
	for (auto It = Giants18.CreateIterator(); It; ++It)
	{
		ARDMonster* M = It.Value().Get();
		if ((M && M->IsDead()) || It.Key() >= 0x3FFFF0) continue;
		if (M) { M->Destroy(); ++Gone; }
		GiantAngles18.Remove(It.Key()); It.RemoveCurrent();
	}
	UE_LOG(LogRDList29r, Log, TEXT("RDWILDFOES29 reset: rd.WildFoes29 %d, %d kinds in the table, %d roamers and giants laid again"), WildFoes29On() ? 1 : 0, WildFoes29.Num(), Gone);
}

TArray<FString> ARDDungeonGenerator::GetWildFoes29() const
{
	// (tests: "<def>|<title>|<biomes />|<places />|<tier min>|<tier max>|<weight>|<night>|<giant>|<def index>|<def weight>|<wild min>-<wild max>|
	// <blow>|<shot>|<giant kind index>")
	TArray<FString> Out;
	for (const FRDWildFoe29& F : WildFoes29)
	{
		const int32 D = RDL29rDefIndex(Monsters, F.Def);
		const int32 Gk = GiantKinds18.IndexOfByPredicate([&](const FRDGiantKind18& G) { return G.Def == F.Def; });
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%s|%d|%d|%.2f|%d|%d|%d|%.2f|%d-%d|%s|%s|%d"), *F.Def.ToString(), *F.Title, *FString::Join(F.Biomes, TEXT("/")),
			*FString::Join(F.Places, TEXT("/")), F.TierMin, F.TierMax, F.Weight, F.bNight ? 1 : 0, F.bGiant ? 1 : 0, D,
			D >= 0 ? Monsters[D].Weight : -1.f, D >= 0 ? Monsters[D].WildTierMin : -1, D >= 0 ? Monsters[D].WildTierMax : -1,
			D >= 0 ? RDDamageTypeName(Monsters[D].BlowType) : TEXT("?"), D >= 0 ? RDDamageTypeName(Monsters[D].ShotType) : TEXT("?"), Gk));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::TestDrawWildFoes29(const FString& Biome, int32 Tier, float Hour, const FString& Place, int32 N, int32 Seed) const
{
	// (tests: N draws of a wild place in a biome at a tier and an hour (below 0: the game's), as the swap makes them: the kind drawn each
	// time, its tier draw's first; Place the draw's tokens, comma separated ("ruin,ruin:barrow"; empty: a plain place))
	TArray<FString> Out;
	TArray<int32> Kinds; WildKindsForTier(Tier, Kinds);
	if (Kinds.Num() == 0) return Out;
	TArray<FString> Tokens; Place.ParseIntoArray(Tokens, TEXT(","), true);
	// (as WildFoeSwap29: the hour counts for an ambush's draw only)
	const bool bNight = Tokens.Contains(TEXT("ambush")) && (Hour < 0.f ? IsWildNight15() : RDL29rNight(Hour));
	for (int32 I = 0; I < N; ++I)
	{
		const uint32 Salt = FRDWildWorld::Hash(I, Seed, 2906u);
		int32 K = Kinds[Salt % (uint32)Kinds.Num()];
		const int32 F = WildFoePick29(Biome, Tier, bNight, false, Tokens, Salt);
		if (F >= 0) { const int32 D = RDL29rDefIndex(Monsters, WildFoes29[F].Def); if (D >= 0) K = D; }
		Out.Add(Monsters.IsValidIndex(K) ? Monsters[K].Name.ToString() : FString(TEXT("?")));
	}
	return Out;
}

ARDMonster* ARDDungeonGenerator::SpawnWildFoe29(FName Def, float Xm, float Ym, int32 Tier)
{
	// (tests: one of the table's kinds at a point as the wilds lay it; a giant of the table as SpawnTestGiant18 lays its kind)
	if (!Wild) return nullptr;
	const int32 Gk = GiantKinds18.IndexOfByPredicate([&](const FRDGiantKind18& G) { return G.Def == Def; });
	if (Gk >= 0 && IsWildFoeGiant29(Def)) return SpawnTestGiant18(Gk, Xm, Ym, Tier, 0.5f);
	const int32 D = RDL29rDefIndex(Monsters, Def);
	if (D < 0) return nullptr;
	const FVector Ground(Xm * 100.0, Ym * 100.0, WildGroundZ(FVector(Xm * 100.0, Ym * 100.0, 0.0)));
	return SpawnWildMonsterAt(Monsters[D], Ground, 0.f, 2905, FMath::Clamp(Tier, 1, GameTierMax), 1.f, FString());
}

int32 ARDDungeonGenerator::CountLiveGiants29() const { return LiveGiants29(); }

TArray<FString> ARDDungeonGenerator::GetLiveGiants29() const
{
	// (tests: every giant standing: "<id>|<def>|<title>|<x>|<y>|<z>|<test 0/1>")
	TArray<FString> Out;
	for (const auto& Kv : Giants18)
	{
		const ARDMonster* M = Kv.Value.Get();
		if (!M || M->IsDead()) continue;
		const FVector L = M->GetActorLocation();
		Out.Add(FString::Printf(TEXT("%d|%s|%s|%.0f|%.0f|%.0f|%d"), Kv.Key, *M->MonsterName.ToString(), *M->GetTitle(), L.X, L.Y, L.Z, Kv.Key >= 0x3FFFF0 ? 1 : 0));
	}
	return Out;
}

int32 ARDDungeonGenerator::SpawnGiantGroup29(FName Def, float Xm, float Ym, int32 Tier, int32 N)
{
	// (tests: a group of N giants of a giant kind (GiantKinds18's by its def) in a ring round a point, laid while fewer than rd.Giants29Max
	// stand; kept under test ids (0x400000 + n: ClearTestGiants18 takes them); -> how many were laid)
	const int32 Gk = GiantKinds18.IndexOfByPredicate([&](const FRDGiantKind18& G) { return G.Def == Def; });
	if (Gk < 0 || !Wild) return 0;
	int32 Laid = 0;
	for (int32 I = 0; I < N; ++I)
	{
		if (GiantCapped29()) break;
		FGiant18 R; R.Kind = Gk; R.Id = 0x400000 + I; R.Tier = FMath::Clamp(Tier, 1, GameTierMax - 1); R.U = 0.5f;
		const float A = I * 2.f * PI / FMath::Max(N, 1);
		R.C = FVector2D(Xm + 40.0 * FMath::Cos(A), Ym + 40.0 * FMath::Sin(A)); R.Radius = 0.f;
		const FVector Ground(R.C.X * 100.0, R.C.Y * 100.0, WildGroundZ(FVector(R.C.X * 100.0, R.C.Y * 100.0, 0.0)));
		if (ARDMonster* M = LayGiant18(R, Ground, GiantKinds18[Gk].Title)) { Giants18.Add(R.Id, M); GiantAngles18.Add(R.Id, 0.0); ++Laid; }
	}
	UE_LOG(LogRDList29r, Log, TEXT("RDWILDFOES29 group of %d %s asked: %d laid, %d standing (rd.Giants29Max %d)"), N, *Def.ToString(), Laid, LiveGiants29(), Giants29Max());
	return Laid;
}
