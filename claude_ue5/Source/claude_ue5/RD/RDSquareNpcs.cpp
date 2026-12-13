// The town square's people counted, capped and set (the user's of 2026-12-12):
//   rd.SquareCount            every NPC in the square of the city she is in now, by kind
//   rd.SquareNPCs <n>         the square's people for this city by day (the crowd makes up the rest); rd.SquareNPCs reset: the Crowd line's
//   rd.SquareCap <n>          the most people in any square (130)
// Who is in the square: the crowd's members of every kind (the crowd, shoppers, porters, riders, the trolley, children, wanderers) while
// not fading out, the square's figures (performers, the crier, the director's people, the procession; not its animals), and every
// townsperson (keepers, workers, the doomsayer, townsfolk passing) and town guard standing on the square's tiles at its height.
// Only the crowd's own number is set: the others come from their own rules, so the cap and a setting are met by the crowd.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "RD/RDCrowd24.h"
#include "RD/RDSquare24.h"
#include "RD/RDTown.h"
#include "RD/RDMonster.h"
#include "RD/RDCombat.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDSquareNpcs, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDSquareCap(TEXT("rd.SquareCap"), 130,
		TEXT("The most NPCs in a town square at once (130); the crowd makes way for the others under it. 0: no cap"));
	/** how high over or under the square's middle someone may stand and be in it (the insides lifted 20 km are not) */
	constexpr double RDSqNZ = 3000.0;
	/** the counters' prefix for a city's setting (the game instance's, kept with the game) */
	const TCHAR* RDSqNKey = TEXT("squarenpcs:");
}

int32 ARDDungeonGenerator::SquareCap() const
{
	return FMath::Max(0, CVarRDSquareCap.GetValueOnGameThread());
}

FString ARDDungeonGenerator::SquareCity() const
{
	return bTownHome ? FString(TEXT("Brokenspire")) : TownName;
}

int32 ARDDungeonGenerator::GetSquareSetting(const FString& City) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const int32* V = GI ? GI->Counters.Find(FString(RDSqNKey) + City) : nullptr;
	return V ? *V : -1;
}

FString ARDDungeonGenerator::GetSquareNpcs() const
{
	// "<city>|<total>|<crowd>|<shoppers>|<passers>|<children>|<wanderers>|<figures>|<keepers>|<workers>|<townsfolk>|<guards>|<cap>|<setting>|<crowd wanted>"
	// (no square: "-|0|...")
	const ARDSection* S = const_cast<ARDDungeonGenerator*>(this)->GetSection(FIntPoint::ZeroValue);
	const bool bSq = bTown && S && S->TownSquare.Area() > 0;
	int32 NCrowd = 0, Shop = 0, Pass = 0, Kids = 0, Wand = 0, Figs = 0, Keep = 0, Work = 0, Folk = 0, Guards = 0;
	if (bSq)
	{
		const FVector Mid = (S->LocalToWorld(S->TownSquare.Min) + S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1))) * 0.5f;
		auto In = [&](const FVector& P) { return FMath::Abs(P.Z - Mid.Z) < RDSqNZ && S->TownSquare.Contains(S->WorldToLocal(P)); };
		if (const ARDCrowd24* C = Crowd24.Get())
			for (const FRDCrowdMember24& M : C->Members)
			{
				if (M.FadeDir < 0) continue;
				if (M.Kind == 0) { ++NCrowd; continue; }          // (the square's crowd, counted as the crowd's pass counts it)
				if (!In(M.Pos)) continue;
				if (M.Kind == 1) ++Shop; else if (M.Kind == 6) ++Kids; else if (M.Kind == 7) ++Wand; else ++Pass;
			}
		if (const ARDSquare24* Q = Square24.Get())
			for (const FRDSqFig24& F : Q->Figs) if (!F.bDone && F.FadeDir >= 0 && F.Def >= 0 && In(F.Pos)) ++Figs;
		for (const ARDTownsfolk* T : TownPeople)
		{
			if (!IsValid(T) || T->IsHidden() || !In(T->GetActorLocation())) continue;
			if (T->Stall17 >= 0) ++Keep; else if (T->bWork24) ++Work; else ++Folk;
		}
		for (const ARDMonster* M : TownGuards) if (IsValid(M) && !M->IsDead() && In(M->GetActorLocation())) ++Guards;
	}
	const int32 Total = NCrowd + Shop + Pass + Kids + Wand + Figs + Keep + Work + Folk + Guards;
	const ARDCrowd24* C = Crowd24.Get();
	return FString::Printf(TEXT("%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), bSq ? *SquareCity() : TEXT("-"), Total, NCrowd, Shop, Pass, Kids, Wand,
		Figs, Keep, Work, Folk, Guards, SquareCap(), bSq ? GetSquareSetting(SquareCity()) : -1, C ? C->Want : 0);
}

int32 ARDDungeonGenerator::SquareCrowdWant(int32 Base, float Hour) const
{
	// (the crowd's pass asks this five times a second: everyone but the crowd itself counted where they stand)
	const FString L = GetSquareNpcs();
	TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false);
	if (P.Num() < 15 || P[0] == TEXT("-")) return Base;
	const int32 Total = FCString::Atoi(*P[1]);
	const int32 Others = Total - FCString::Atoi(*P[2]);
	SquareTotalLast = Total;
	int32 Want = Base, Limit = MAX_int32;
	if (const int32 Set = GetSquareSetting(P[0]); Set >= 0)
	{
		// (a city's setting is its square's people by day; the morning and evening follow the crowd's own ramp)
		const int32 Noon = CrowdWant24(12.f);
		const float Share = Noon > 0 ? (float)CrowdWant24(Hour) / (float)Noon : 0.f;
		Limit = FMath::RoundToInt32(Set * Share);
		Want = FMath::Max(0, Limit - Others);
	}
	if (const int32 Cap = SquareCap(); Cap > 0) { Want = FMath::Min(Want, FMath::Max(0, Cap - Others)); Limit = FMath::Min(Limit, Cap); }
	// (the others' share: the crowd goes first; once it is gone and the square is still over, the shoppers and wanderers are thinned a
	// little each pass (0.1 a second), and given back as slowly once the square is 3 under; keepers, workers, performers and passing
	// townsfolk are never thinned)
	if (Limit == MAX_int32) SquareOthersShare = 1.f;
	else if (Want == 0 && Total > Limit) SquareOthersShare = FMath::Max(0.f, SquareOthersShare - 0.02f);
	else if (Total < Limit - 3) SquareOthersShare = FMath::Min(1.f, SquareOthersShare + 0.02f);
	return Want;
}

FString ARDDungeonGenerator::SetSquareNpcs(int32 N)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!bTown || !S || S->TownSquare.Area() <= 0) return TEXT("no|rd.SquareNPCs: she is in no city with a square");
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return TEXT("no|rd.SquareNPCs: no game instance");
	const FString City = SquareCity(), Key = FString(RDSqNKey) + City;
	if (N < 0)
	{
		GI->Counters.Remove(Key);
		UE_LOG(LogRDSquareNpcs, Log, TEXT("RDSQUARENPCS %s: the Crowd line's again (%s)"), *City, *CrowdName24(CrowdChoice24()));
		return FString::Printf(TEXT("ok|rd.SquareNPCs: %s's square back to the Crowd line's (%s)"), *City, *CrowdName24(CrowdChoice24()));
	}
	const int32 Cap = SquareCap();
	const int32 Set = Cap > 0 ? FMath::Min(N, Cap) : N;
	GI->Counters.Add(Key, Set);
	if (Crowd24) Crowd24->bFilled = false;          // (to the new number in a few seconds, where they stand, as a town entered by day)
	UE_LOG(LogRDSquareNpcs, Log, TEXT("RDSQUARENPCS %s: %d set (%d asked, cap %d)"), *City, Set, N, Cap);
	return FString::Printf(TEXT("ok|rd.SquareNPCs: %s's square set to %d by day%s"), *City, Set,
		Set < N ? *FString::Printf(TEXT(" (the cap is %d)"), Cap) : TEXT(""));
}

namespace
{
	ARDDungeonGenerator* RDSqNGenerator(UWorld* World)
	{
		if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) return *It;
		return nullptr;
	}

	void RDSqNSay(ARDDungeonGenerator* G, FOutputDevice& Ar, const FString& Say)
	{
		Ar.Log(Say);
		UE_LOG(LogRDSquareNpcs, Display, TEXT("%s"), *Say);
		if (G && G->GetPlayerCombat()) G->GetPlayerCombat()->ShowMessage(Say.Len() > 160 ? Say.Left(157) + TEXT("...") : Say);
	}

	void RDSquareCountCommand(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
	{
		ARDDungeonGenerator* G = RDSqNGenerator(World);
		if (!G) { Ar.Log(TEXT("rd.SquareCount: no generator in this world")); return; }
		TArray<FString> P; G->GetSquareNpcs().ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 15 || P[0] == TEXT("-")) { RDSqNSay(G, Ar, TEXT("rd.SquareCount: she is in no city with a square")); return; }
		const int32 Set = FCString::Atoi(*P[13]);
		RDSqNSay(G, Ar, FString::Printf(TEXT("rd.SquareCount: %s people in %s's square (cap %s, %s): crowd %s, shoppers %s, passers %s, children %s, wanderers %s, performers and others %s, keepers %s, workers %s, townsfolk %s, guards %s"),
			*P[1], *P[0], *P[12], Set >= 0 ? *FString::Printf(TEXT("set to %d"), Set) : TEXT("the Crowd line's"),
			*P[2], *P[3], *P[4], *P[5], *P[6], *P[7], *P[8], *P[9], *P[10], *P[11]));
	}

	void RDSquareNpcsCommand(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
	{
		ARDDungeonGenerator* G = RDSqNGenerator(World);
		if (!G) { Ar.Log(TEXT("rd.SquareNPCs: no generator in this world")); return; }
		const FString A = Args.Num() > 0 ? Args[0].TrimStartAndEnd().ToLower() : FString();
		if (A.IsEmpty() || (A != TEXT("reset") && !A.IsNumeric()))
		{
			RDSqNSay(G, Ar, FString::Printf(TEXT("rd.SquareNPCs <0-%d | reset>: the people in this city's square by day"), G->SquareCap()));
			return;
		}
		FString K, Say; G->SetSquareNpcs(A == TEXT("reset") ? -1 : FMath::Max(0, FCString::Atoi(*A))).Split(TEXT("|"), &K, &Say);
		RDSqNSay(G, Ar, Say);
	}

	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDSquareCountCmd(TEXT("rd.SquareCount"),
		TEXT("Counts every NPC in the town square of the city she is in, by kind"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDSquareCountCommand));
	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDSquareNpcsCmd(TEXT("rd.SquareNPCs"),
		TEXT("rd.SquareNPCs <n>: the NPCs in this city's square by day (up to rd.SquareCap, 130; the crowd makes up the rest); rd.SquareNPCs reset: the Crowd line's"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDSquareNpcsCommand));
}
