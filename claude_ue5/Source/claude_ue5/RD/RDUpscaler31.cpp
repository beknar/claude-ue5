// The user's of 2026-11-30: NVIDIA DLSS Super Resolution as the game's upscaler, a choice on the Options page ("Upscaler").
//   The plugin (NVIDIA's DLSS 4.5 for UE 5.9 Preview 2, v8.9.1 beta: Plugins/DLSS and Plugins/StreamlineNGXCommon, never committed: its
//   licence is NVIDIA's) is reached by name only: its library's IsDLSSSupported through reflection and its console variables, so the
//   module builds and plays the same without it (TSR, the engine's own, as before).
//   The choices: 0 TSR (r.ScreenPercentage 0: the engine's own share by the display, about half a 4K screen's width), 1 DLAA (100 %),
//   2 DLSS Quality (66.7 %), 3 Balanced (58 %), 4 Performance (50 %), 5 Ultra Performance (33.3 %). Kept in GameUserSettings.ini
//   ([RandomDungeon.Options] Upscaler); -RDUpscaler=<0..5> on the command line for one session; rd.Upscaler <0..5> in the console for now.
//   A DLSS choice on a card without DLSS draws with TSR and says so on the page.
#include "RD/RDDungeonGenerator.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	int32 RDUps31Choice = -1;          // (the session's choice: read once from the command line, else the ini)
	int32 RDUps31Supported = -1;       // (asked once of the plugin, after the engine's start)
	const float RDUps31Share[6] = { 0.f, 100.f, 66.667f, 58.f, 50.f, 33.333f };

	void RDUps31Set(const TCHAR* Name, float V)
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByGameSetting);
	}

	FAutoConsoleCommand RDUps31Cmd(TEXT("rd.Upscaler"),
		TEXT("rd.Upscaler <0..5>: TSR (0), DLAA (1), DLSS Quality (2), Balanced (3), Performance (4), Ultra Performance (5), for this session (the Options page's Upscaler keeps a choice)"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
		{
			if (A.Num() > 0) ARDDungeonGenerator::ApplyUpscaler31(FMath::Clamp(FCString::Atoi(*A[0]), 0, 5), false);
			UE_LOG(LogTemp, Display, TEXT("rd.Upscaler: %s"), *ARDDungeonGenerator::UpscalerState31());
		}));
}

bool ARDDungeonGenerator::DlssSupported31()
{
	if (RDUps31Supported >= 0) return RDUps31Supported == 1;
	UClass* C = FindObject<UClass>(nullptr, TEXT("/Script/DLSSBlueprint.DLSSLibrary"));
	UFunction* F = C ? C->FindFunctionByName(TEXT("IsDLSSSupported")) : nullptr;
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
	if (M > 0 && !DlssSupported31()) return TEXT("TSR (DLSS needs an NVIDIA RTX card)");
	return N[M];
}

void ARDDungeonGenerator::ApplyUpscaler31(int32 Mode, bool bKeep)
{
	const int32 M = FMath::Clamp(Mode, 0, 5);
	RDUps31Choice = M;
	if (bKeep && GConfig) { GConfig->SetInt(TEXT("RandomDungeon.Options"), TEXT("Upscaler"), M, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	const bool bDlss = M > 0 && DlssSupported31();
	RDUps31Set(TEXT("r.NGX.DLSS.Enable"), bDlss ? 1.f : 0.f);
	RDUps31Set(TEXT("r.ScreenPercentage"), bDlss ? RDUps31Share[M] : 0.f);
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
	return true;
}
