// The list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 26: the Shipping package's runs of the
// list's biomes (package_mistward.ps1's lava, marsh, peaks): -RDTownGo=biome:<name> puts her in that biome by rd.GoToBiome's own way
// (the map's put-down: dry ground she can stand on, nearest first), lets the world settle, counts the frames drawn over a while in real
// time and writes "biome|<the biome where she stands>|<frames a second>|<seconds counted>" for the run to read. It measures that the
// package lays and draws the biome and runs on; the frame rate at 4K is perf_mistward.ps1's.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDPackage29, Log, All);

namespace
{
	constexpr float RDPk29SettleS = 25.f;          // (the chunks, plants and effects laid round her before the count)
	constexpr double RDPk29CountS = 15.0;          // (the frames counted over this much real time)
	constexpr int32 RDPk29Tries = 3;
}

bool ARDDungeonGenerator::TickGoBiome29(APawn* P, float Now, FString& Why)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !P || !Wild) { Why = TEXT("no wilds"); return false; }
	switch (GI->Go15Stage)
	{
	case 0:
	{
		GI->Go15Name.ReplaceInline(TEXT("_"), TEXT(" "));          // (a command line's argument holds no space)
		// (the list of 2026-12-24: "biome:lava", "biome:lava river": on a lava's bank by rd.GoToLava's way, facing it)
		// (the list of 2026-12-25: "biome:village forge" (holy, arcane): to the square of the nearest village of that kind)
		// (the list of 2026-12-26: "biome:place raiders' fort": by rd.GoToPoi's way, to the nearest of that kind)
		const FString R = GI->Go15Name.StartsWith(TEXT("place ")) ? (ConsoleGoToPlace(GI->Go15Name.Mid(6)) ? FString(TEXT("ok|")) + GI->Go15Name : FString(TEXT("no|no such place"))) : GI->Go15Name.StartsWith(TEXT("village")) ? ConsoleGoToVillage32(GI->Go15Name.Mid(7).TrimStartAndEnd()) : GI->Go15Name.StartsWith(TEXT("lava")) ? ConsoleGoToLava31(GI->Go15Name.Mid(4).TrimStartAndEnd()) : ConsoleGoToBiome(GI->Go15Name);
		UE_LOG(LogRDPackage29, Log, TEXT("RDGO29 biome %s: %s"), *GI->Go15Name, *R);
		if (!R.StartsWith(TEXT("ok|")))
		{
			if (++GI->Go15Try < RDPk29Tries) { GI->Go15At = Now + 5.f; return true; }
			Why = R; return false;
		}
		// (the list of 2026-12-31, PR 9: nobody notices her while she stands there with her first dagger: the trial package's steppes were measured in the farms, 44 frames in place of 98. Slain by a dinosaur she
		//  would have woken there; the mark says since whether she died)
		AggroDistance = 0.f;
		GI->Go15Stage = 1; GI->Go15At = Now + RDPk29SettleS;
		return true;
	}
	case 1:
		GI->Go15RealT029 = FPlatformTime::Seconds(); GI->Go15Frames29 = 0; GI->Go15Stage = 2;
		return true;
	case 2:
	{
		++GI->Go15Frames29;
		const double Dt = FPlatformTime::Seconds() - GI->Go15RealT029;
		if (Dt < RDPk29CountS) return true;
		const FVector L = P->GetActorLocation();
		const FString Here = Wild->BiomeName(Wild->BiomeAt(L.X / 100.0, L.Y / 100.0));
		// (in a village: its kind and how many of its pieces are laid in place of the biome's name)
		FString Where = Here;
		if (GI->Go15Name.StartsWith(TEXT("village")))
		{
			Where = TEXT("no village"); double Best = 25000.0;
			for (const FVillage32& V : Villages32) if (const double D = FVector2D::Distance(V.MidM * 100.0, FVector2D(L)); D < Best) { Best = D; Where = FString::Printf(TEXT("village %s %d"), VillageKind32(V.Style), V.Pieces.Num()); }
		}
		if (GI->Go15Name.StartsWith(TEXT("place ")))
		{
			// (a fort or a camp: its kind and how many of its pieces stand)
			Where = TEXT("place none"); double Best = 25000.0;
			for (const FFort33& F : Forts33) if (const double D = FVector2D::Distance(F.At * 100.0, FVector2D(L)); F.Chunk.IsValid() && WildSceneryKinds.IsValidIndex(F.Kind) && D < Best)
			{
				int32 N = 0; for (const TWeakObjectPtr<UPrimitiveComponent>& C : F.Comps) N += C.IsValid() ? 1 : 0;
				Best = D; Where = FString::Printf(TEXT("place %s %d"), *WildSceneryKinds[F.Kind].Name.ToString(), N);
			}
		}
		const URDCombatComponent* Cb29 = GetPlayerCombat();
		const double Fps = GI->Go15Frames29 / FMath::Max(Dt, 0.001);
		WriteTestMark(TEXT("biome"), FString::Printf(TEXT("%s|%.1f|%.0f%s"), *Where, Fps, Dt, Cb29 && Cb29->Deaths > 0 ? *FString::Printf(TEXT("|died %d"), Cb29->Deaths) : TEXT("")));
		UE_LOG(LogRDPackage29, Log, TEXT("RDGO29 biome %s: at %s, %.1f frames a second over %.0f s"), *GI->Go15Name, *Here, Fps, Dt);
		GI->Go15.Reset();
		return true;
	}
	}
	return true;
}
