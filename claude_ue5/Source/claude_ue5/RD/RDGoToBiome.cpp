// rd.GoToBiome <name> (the user's of 2026-12-12, after list 27): to the nearest dry, walkable point of that biome from her, put
// down as the map's teleport puts her (WildPutDownNear: dry ground she can stand on, a town far behind her let go, the chunks made
// at once). An unknown name lists the biomes' names; a part of a name is enough when only one biome has it.
//   rd.GoToBiome               the biomes' names
//   rd.GoToBiome glacial       the nearest glacial land
//   rd.GoToBiome temperate a   "temperate autumn forests" (the words joined, spaces and case left out)
// The search: rings round her every 2 km out to the continent's far corner, a point every 2 km round each; a ring's hits are
// walked back toward her in 100 m steps to the biome's edge, then 150 m into it (and on, up to 1.2 km, to where the land is its own by
// RDGBOwn: at its edge the neighbour's trees and ground still show: the steppes read as the pine forest beside them), and tried nearest first (a dry point she can
// stand on within 200 m, of the biome where she would stand, 1.5 km clear of every town) until one is taken.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDList34h.h"          // (the list of 2026-12-28, PR 15: the dinosaur steppes' pools)
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDGoToBiome, Log, All);

namespace
{
	FString RDGBKey(const FString& S)
	{
		FString K = S.ToLower();
		K.ReplaceInline(TEXT(" "), TEXT("")); K.ReplaceInline(TEXT("_"), TEXT("")); K.ReplaceInline(TEXT("-"), TEXT(""));
		return K;
	}

	constexpr double RDGBRingM = 2000.0;          // (the rings' spacing and the points' spacing round each)
	constexpr double RDGBInsideM = 150.0;         // (how far into the biome past its edge toward her)
	constexpr double RDGBFurtherM = 1200.0;       // (and no farther than this for the land to be its own)
	constexpr float RDGBOwn = 0.93f;              // (its own: the biome's weight there)
	constexpr double RDGBTownClearM = 1500.0;     // (clear of every town's ground and its walls)
	constexpr int32 RDGBMaxTries = 64;
}

FString ARDDungeonGenerator::GetBiomeNames() const
{
	if (!Wild) return FString();
	TArray<FString> N;
	for (const FRDWildBiome& B : Wild->Biomes) N.Add(B.Name);
	return FString::Join(N, TEXT(", "));
}

FString ARDDungeonGenerator::ConsoleGoToBiome(const FString& Name)
{
	// (every answer kept for the tests that run the console's command: GetLastGoToBiome)
	auto Run = [&]() -> FString
	{
		if (!bWild || !Wild || !IsWildReady()) return TEXT("no|rd.GoToBiome: the biomes are the wilds' (rd.GoTo brokenspire first)");
		// (the list of 2026-12-19: the names listed are the biomes with land, RDList30a.cpp; a name is still matched against every biome)
		const TArray<FString> Reach = GetReachableBiomes30(true);
		const FString Names = Reach.Num() ? FString::Join(Reach, TEXT(", ")) : GetBiomeNames();
		const FString Want = RDGBKey(Name);
		if (Want.IsEmpty()) return FString::Printf(TEXT("no|rd.GoToBiome <name>: %s"), *Names);
		// (the name: whole first, else the one biome whose name holds it)
		int32 B = -1; TArray<FString> Could;
		for (int32 I = 0; I < Wild->Biomes.Num(); ++I) if (RDGBKey(Wild->Biomes[I].Name) == Want) { B = I; break; }
		if (B < 0)
		{
			TArray<int32> Hits;
			for (int32 I = 0; I < Wild->Biomes.Num(); ++I) if (RDGBKey(Wild->Biomes[I].Name).Contains(Want)) { Hits.Add(I); Could.Add(Wild->Biomes[I].Name); }
			if (Hits.Num() == 1) B = Hits[0];
			else if (Hits.Num() > 1) return FString::Printf(TEXT("no|rd.GoToBiome: %s could be %s"), *Name, *FString::Join(Could, TEXT(", ")));
		}
		if (B < 0) return FString::Printf(TEXT("no|rd.GoToBiome: no biome named %s. The biomes: %s"), *Name, *Names);
		const FString Bn = Wild->Biomes[B].Name;
		APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
		if (!Her) return TEXT("no|rd.GoToBiome: no hero to move");
		const FVector2D From(Her->GetActorLocation().X / 100.0, Her->GetActorLocation().Y / 100.0);

		auto ClearOfTowns = [this](const FVector2D& P)
		{
			for (const FRDWildTown& T : Wild->Towns) if (FVector2D::Distance(P, T.Site) < RDGBTownClearM) return false;
			return true;
		};
		auto IsB = [this, B](const FVector2D& P) { return Wild->BiomeAt(P.X, P.Y) == B; };
		// (where she stands is already the biome: the nearest such point is under her)
		struct FCand { FVector2D P; double D; };
		TArray<FCand> Cands;
		if (IsB(From)) Cands.Add({ From, 0.0 });
		// (out to the continent's far corner from her)
		const double MaxR = FVector2D(FMath::Max(From.X - Wild->Xs, Wild->Xn - From.X), FMath::Max(From.Y - Wild->Yw, Wild->Ye - From.Y)).Size();
		int32 Tries = 0; FString Ok;
		const double T0 = FPlatformTime::Seconds();
		auto TryCands = [&]() -> bool
		{
			Cands.Sort([](const FCand& A, const FCand& C) { return A.D < C.D; });
			for (const FCand& C : Cands)
			{
				if (++Tries > RDGBMaxTries) return false;
				FVector2D P = C.P;
				if (!WildStandableNear(P, 200.0)) continue;
				FRDWSample S; Wild->Sample(P.X, P.Y, S, false); RDPool34Apply(*Wild, P.X, P.Y, S);
				if (S.Biome != B || !ClearOfTowns(P)) continue;
				if (!WildPutDownNear(P)) continue;
				ShowCover16(TEXT("teleport"));
				UE_LOG(LogRDGoToBiome, Display, TEXT("RDGOTOBIOME %s: at (%.0f, %.0f) m, %.2f km from her, %d tries, %.0f ms"), *Bn, P.X, P.Y, FVector2D::Distance(P, From) / 1000.0, Tries, (FPlatformTime::Seconds() - T0) * 1000.0);
				Ok = FString::Printf(TEXT("ok|%s|%.0f|%.0f|%.2f|%d"), *Bn, P.X, P.Y, FVector2D::Distance(P, From) / 1000.0, Tries);
				return true;
			}
			Cands.Reset();
			return false;
		};
		if (Cands.Num() > 0 && TryCands()) return Ok;
		for (double R = RDGBRingM; R <= MaxR + RDGBRingM && Tries <= RDGBMaxTries; R += RDGBRingM)
		{
			const int32 Na = FMath::Max(12, FMath::CeilToInt32(2.0 * PI * R / RDGBRingM));
			for (int32 Ai = 0; Ai < Na; ++Ai)
			{
				const double A = Ai * 2.0 * PI / Na;
				const FVector2D U(FMath::Cos(A), FMath::Sin(A));
				FVector2D P = From + U * R;
				if (P.X < Wild->Xs || P.X > Wild->Xn || P.Y < Wild->Yw || P.Y > Wild->Ye || !IsB(P)) continue;
				// (back toward her to the biome's edge, then a little into it)
				double D = R;
				while (D > 100.0 && IsB(From + U * (D - 100.0))) D -= 100.0;
				double In = FMath::Min(D + RDGBInsideM, R);
				for (double Q = In; Q <= D + RDGBFurtherM; Q += 100.0)
				{
					const FVector2D Pq = From + U * Q; if (!IsB(Pq)) break;
					FRDWSample Sq; Wild->Sample(Pq.X, Pq.Y, Sq, false); In = Q; if (Sq.W1 >= RDGBOwn) break;
				}
				Cands.Add({ From + U * In, In });
				if (In < R) Cands.Add({ P, R });          // (the ring's own point, should the edge be wet or steep)
			}
			if (Cands.Num() > 0 && TryCands()) return Ok;
		}
		return FString::Printf(TEXT("no|rd.GoToBiome: no dry ground of %s to stand on found (%d tried)"), *Bn, Tries);
	};
	LastGoToBiome = Run();
	return LastGoToBiome;
}

namespace
{
	void RDGoToBiomeCommand(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
	{
		ARDDungeonGenerator* G = nullptr;
		if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) { G = *It; break; }
		if (!G) { Ar.Log(TEXT("rd.GoToBiome: no generator in this world")); return; }
		const FString R = G->ConsoleGoToBiome(FString::Join(Args, TEXT(" ")));
		FString Kind, Rest; R.Split(TEXT("|"), &Kind, &Rest);
		FString Say = Rest;
		if (Kind == TEXT("ok"))
		{
			TArray<FString> P; R.ParseIntoArray(P, TEXT("|"), false);
			Say = P.Num() >= 5 ? FString::Printf(TEXT("rd.GoToBiome: to %s, %s km away"), *P[1], *P[4]) : R;
		}
		Ar.Log(Say);
		UE_LOG(LogRDGoToBiome, Display, TEXT("%s"), *Say);
		// (the list of 2026-12-19: a line too long for the HUD points at the console, where it wraps, instead of being cut at 157 letters)
		// (the list of 2026-12-19: a line too long for the HUD keeps what it says and leaves its list to the console, which has it whole;
		//  PR #310's review: an unknown or a part matching many still says so)
		FString Hud = Say;
		if (Say.Len() > 160)
		{
			int32 At = Say.Find(TEXT("The biomes: "));
			if (At != INDEX_NONE) Hud = Say.Left(At) + TEXT("The biomes' names are in the console (help rd.GoToBiome).");
			else if ((At = Say.Find(TEXT(" could be "))) != INDEX_NONE)
			{
				int32 N = 1;
				for (const TCHAR C : Say.Mid(At)) if (C == TEXT(',')) ++N;
				Hud = Say.Left(At) + FString::Printf(TEXT(" could be %d biomes; their names are in the console."), N);
			}
			else Hud = FString::Printf(TEXT("rd.GoToBiome: %d biomes; their names in the console (help rd.GoToBiome)"), G->GetReachableBiomes30(true).Num());
		}
		if (G->GetPlayerCombat()) G->GetPlayerCombat()->ShowMessage(Hud);
	}

	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDGoToBiomeCmd(TEXT("rd.GoToBiome"),
		TEXT("For testing: to the nearest dry, walkable point of a biome from her (the map's teleport): rd.GoToBiome <name or a part of it>; with no name, the biomes' names"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDGoToBiomeCommand));
}
