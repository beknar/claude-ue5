// The user's of 2026-11-30: NVIDIA DLSS Super Resolution as the game's upscaler, a choice on the Options page ("Upscaler").
//   The plugin (NVIDIA's DLSS 4.5 for UE 5.9 Preview 2, v8.9.1 beta: Plugins/DLSS and Plugins/StreamlineNGXCommon, never committed: its
//   licence is NVIDIA's) is reached by name only: its library's IsDLSSSupported through reflection and its console variables, so the
//   module builds and plays the same without it (TSR, the engine's own, as before).
//   The choices: 0 TSR (r.ScreenPercentage 0: the engine's own share by the display, about half a 4K screen's width), 1 DLAA (100 %),
//   2 DLSS Quality (66.7 %), 3 Balanced (58 %), 4 Performance (50 %), 5 Ultra Performance (33.3 %). Kept in GameUserSettings.ini
//   ([RandomDungeon.Options] Upscaler); -RDUpscaler=<0..5> on the command line for one session; rd.Upscaler <0..5> in the console for now.
//   A DLSS choice on a card without DLSS draws with TSR and says so on the page (and the page's step puts it back to TSR).
//   Applied by every level's generator and the hero menu as they begin.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDSquareDynRes.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "UObject/UObjectGlobals.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"

void RDShimmer30Apply(int32 Mode, bool bDlss);          // (RDList30e.cpp)

namespace
{
	int32 RDUps31Choice = -1;          // (the session's choice: read once from the command line, else the ini)
	int32 RDUps31Supported = -1;       // (asked once of the plugin, after the engine's start)
	bool bRDUps31Plugin = false;       // (the plugin's library found: "not installed" otherwise)
	const float RDUps31Share[6] = { 0.f, 100.f, 66.667f, 58.f, 50.f, 33.333f };

	// (the player's latest choice wins: set at the variable's own priority when something higher set it before (the console, a
	// render's settings, -ExecCmds), as the plugin's own SetCVarWithCurrentPriority does; at the game setting's it was outranked and
	// "DLSS Performance" ran at a share of 100 (PR #164's review))
	void RDUps31Set(const TCHAR* Name, float V)
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			const uint32 Now = uint32(C->GetFlags()) & uint32(ECVF_SetByMask);
			C->Set(V, EConsoleVariableFlags(FMath::Max(Now, uint32(ECVF_SetByGameSetting))));
		}
	}

	FAutoConsoleCommand RDUps31Cmd(TEXT("rd.Upscaler"),
		TEXT("rd.Upscaler <0..5>: TSR (0), DLAA (1), DLSS Quality (2), Balanced (3), Performance (4), Ultra Performance (5), for this session (the Options page's Upscaler keeps a choice)"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
		{
			if (A.Num() > 0)
			{
				ARDDungeonGenerator::ApplyUpscaler31(FMath::Clamp(FCString::Atoi(*A[0]), 0, 5), false);
				// (Ultra Performance on or off changes what a town is built with: built again as from the page (PR #175's review))
				if (GEngine) for (const FWorldContext& Wc : GEngine->GetWorldContexts())
					if (UWorld* Wd = Wc.World(); Wd && Wd->IsGameWorld())
						for (TActorIterator<ARDDungeonGenerator> It(Wd); It; ++It) It->RebuildForModes21();
			}
			UE_LOG(LogTemp, Display, TEXT("rd.Upscaler: %s"), *ARDDungeonGenerator::UpscalerState31());
		}));
}

bool ARDDungeonGenerator::DlssSupported31()
{
	if (RDUps31Supported >= 0) return RDUps31Supported == 1;
	UClass* C = FindObject<UClass>(nullptr, TEXT("/Script/DLSSBlueprint.DLSSLibrary"));
	UFunction* F = C ? C->FindFunctionByName(TEXT("IsDLSSSupported")) : nullptr;
	bRDUps31Plugin = F != nullptr;
	if (!F || !GEngine) { RDUps31Supported = 0; return false; }          // (no plugin: TSR only, asked no more)
	struct { bool bRet = false; } P;
	C->GetDefaultObject()->ProcessEvent(F, &P);
	RDUps31Supported = P.bRet ? 1 : 0;
	return P.bRet;
}

int32 ARDDungeonGenerator::Upscaler31()
{
	if (RDUps31Choice < 0)
	{
		int32 M = 0, Cmd = -1;
		if (GConfig) GConfig->GetInt(TEXT("RandomDungeon.Options"), TEXT("Upscaler"), M, GGameUserSettingsIni);
		if (FParse::Value(FCommandLine::Get(), TEXT("RDUpscaler="), Cmd)) M = Cmd;
		RDUps31Choice = FMath::Clamp(M, 0, 5);
	}
	return RDUps31Choice;
}

FString ARDDungeonGenerator::UpscalerName31(int32 Mode)
{
	// (the page has no room for a line of words under it at 1080 lines: the value says what it draws)
	static const TCHAR* N[6] = { TEXT("TSR, the engine's own"), TEXT("DLAA (draws 100 %)"), TEXT("DLSS Quality (draws 67 %)"), TEXT("DLSS Balanced (draws 58 %)"),
		TEXT("DLSS Performance (draws 50 %)"), TEXT("DLSS Ultra Performance (draws 33 %)") };
	const int32 M = FMath::Clamp(Mode, 0, 5);
	if (M > 0 && !DlssSupported31()) return bRDUps31Plugin ? TEXT("TSR (DLSS needs an NVIDIA RTX card)") : TEXT("TSR (DLSS is not installed)");
	return N[M];
}

void ARDDungeonGenerator::ApplyUpscaler31(int32 Mode, bool bKeep)
{
	const int32 M = FMath::Clamp(Mode, 0, 5);
	RDUps31Choice = M;
	if (bKeep && GConfig) { GConfig->SetInt(TEXT("RandomDungeon.Options"), TEXT("Upscaler"), M, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	const bool bDlss = M > 0 && DlssSupported31();
	// (the square's dynamic resolution is TSR's: let go before DLSS draws a frame at its share, or NGX asserts (RDSquareDynRes.cpp))
	if (bDlss) RDSquareDynResStopNow(TEXT("DLSS chosen"));
	RDUps31Set(TEXT("r.NGX.DLSS.Enable"), bDlss ? 1.f : 0.f);
	RDUps31Set(TEXT("r.ScreenPercentage"), bDlss ? RDUps31Share[M] : 0.f);
	RDShimmer30Apply(M, bDlss);          // (the list of 2026-12-19, PR 7: DLSS's preset under Ultra Performance, RDList30e.cpp)
}

FString ARDDungeonGenerator::UpscalerState31()
{
	const IConsoleVariable* E = IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Enable"));
	const IConsoleVariable* S = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
	const IConsoleVariable* A = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
	return FString::Printf(TEXT("%d|%d|%d|%.1f|%d|%s"), Upscaler31(), DlssSupported31() ? 1 : 0, E ? E->GetInt() : -1, S ? S->GetFloat() : -1.f,
		A ? A->GetInt() : -1, *UpscalerName31(Upscaler31()));
}

bool ARDDungeonGenerator::SetUpscaler31(int32 Mode)
{
	if (Mode < 0 || Mode > 5) return false;
	ApplyUpscaler31(Mode, true);
	// (the list of 2026-12-01: Ultra Performance on or off changes the town's buildings (Immersive, Heaven's glass, the planks): a town built
	// the other way is built again where she stands, as the Structures line does)
	// (PR #175's review: the rebuild alone: SetStructures17 would also write the Structures option and drop a -RDStructures= of the session)
	if (!bMenuDryRun) RebuildForModes21();
	return true;
}

namespace
{
	TAutoConsoleVariable<int32> CVarRDUpWindows21(TEXT("rd.UpWindows21"), 1, TEXT("While DLSS Ultra Performance is the upscaler: Immersive Interiors, Heaven's glass see-through, no window covered (1), or as with any other upscaler (0: tests' with and without); a town built after the change"));
}

FString ARDDungeonGenerator::GetTownBuilt21() const
{
	const ARDSection* S = const_cast<ARDDungeonGenerator*>(this)->GetSection(FIntPoint::ZeroValue);
	return S ? FString::Printf(TEXT("%d|%d|%d"), S->BldClosed17 ? 1 : 0, S->BldUp21 ? 1 : 0, S->See21) : FString(TEXT("none"));
}

bool ARDDungeonGenerator::UpWindows21()
{
	// (where DLSS draws: a card without it draws Ultra Performance's choice with TSR, and the towns are as with TSR (PR #175's review))
	return Upscaler31() == 5 && DlssSupported31() && CVarRDUpWindows21.GetValueOnGameThread() != 0;
}
