// The list of 2026-12-19 (docs/improvements30.txt), PR 3: "help rd.GoToBiome" names every biome the world has land of, so a
// player can see what rd.GoToBiome takes. The console's help appends a command's extra lines through RDConsoleHelpExtra30
// (RDConsole.cpp's HelpFor), wrapped at the console's width as every line is. rd.GoToBiome with no name names the same biomes, and
// the HUD's one line points at the console instead of cutting the list at 157 letters.
//   rd.Help30 1   the extra lines (0: help prints the command's own help alone, as list 29 did)
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"

static TAutoConsoleVariable<int32> CVarRDHelp30(TEXT("rd.Help30"), 1,
	TEXT("help <name>'s extra lines for a command that has them (help rd.GoToBiome: the biomes the world has land of). 0: the command's own help alone"));

namespace
{
	constexpr double RDH30StepM = 1000.0;          // (the continent sampled every km: a region's cell is about 7 km)
}

TArray<FString> ARDDungeonGenerator::GetReachableBiomes30(bool bNamesOnly) const
{
	TArray<FString> Out;
	if (!bWild || !Wild.IsValid() || !IsWildReady()) return Out;
	if (Reach30Of != Wild.Get() || Reach30Seed != Wild->Seed || Reach30.Num() == 0)
	{
		// (land only: a biome's cells out at sea are no place to stand; the world is a pure function of its seed, so once a world)
		TArray<int32> Cells; Cells.SetNumZeroed(Wild->Biomes.Num());
		const double T0 = FPlatformTime::Seconds();
		int32 Land = 0;
		for (double X = Wild->Xs + RDH30StepM * 0.5; X < Wild->Xn; X += RDH30StepM)
			for (double Y = Wild->Yw + RDH30StepM * 0.5; Y < Wild->Ye; Y += RDH30StepM)
			{
				if (Wild->Continent(X, Y) <= 0.f) continue;
				++Land;
				const int32 B = Wild->BiomeAt(X, Y);
				if (Cells.IsValidIndex(B)) ++Cells[B];
			}
		Reach30.Reset();
		for (int32 I = 0; I < Cells.Num(); ++I) if (Cells[I] > 0) Reach30.Add(FString::Printf(TEXT("%s|%d"), *Wild->Biomes[I].Name, Cells[I]));
		Reach30Of = Wild.Get(); Reach30Seed = Wild->Seed;
		UE_LOG(LogTemp, Display, TEXT("RDHELP30 the biomes with land: %d of %d (%d km cells of land, %.0f ms)"), Reach30.Num(), Cells.Num(), Land, (FPlatformTime::Seconds() - T0) * 1000.0);
	}
	if (!bNamesOnly) return Reach30;
	for (const FString& L : Reach30) { FString N, C; Out.Add(L.Split(TEXT("|"), &N, &C) ? N : L); }
	return Out;
}

/** help <name>'s extra lines (RDConsole.cpp's HelpFor): rd.GoToBiome's biomes; nothing for every other name */
void RDConsoleHelpExtra30(const FString& Name, UWorld* World, TArray<FString>& Out)
{
	if (CVarRDHelp30.GetValueOnGameThread() == 0) return;
	if (!Name.Equals(TEXT("rd.GoToBiome"), ESearchCase::IgnoreCase)) return;
	ARDDungeonGenerator* G = nullptr;
	if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) { G = *It; break; }
	if (!G || !G->bWild)
	{
		Out.Add(TEXT("  Biomes: the wilds' (rd.GoTo brokenspire first, then help rd.GoToBiome again)"));
		return;
	}
	const TArray<FString> B = G->GetReachableBiomes30(true);
	if (B.Num() == 0) { Out.Add(TEXT("  Biomes: the world is still being made; ask again in a moment")); return; }
	// (one line: the console wraps it at its width, a continuation under the line's own text)
	Out.Add(FString::Printf(TEXT("  Biomes (%d, every one with land): %s"), B.Num(), *FString::Join(B, TEXT(", "))));
	Out.Add(TEXT("  A part of a name is enough when only one biome has it (rd.GoToBiome glac)."));
}
