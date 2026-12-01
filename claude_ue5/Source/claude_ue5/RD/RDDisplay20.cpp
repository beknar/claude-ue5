// The user's list of 2026-11-30 (docs/improvements20.txt, its plan docs/improvements20_plan.md), PR 1: the display's choices.
//   - "when choosing a Fullscreen display mode, you can never go back to a higher resolution than the one you've chosen": the choices
//     were the common sizes up to UGameUserSettings::GetDesktopResolution(), which is the monitor's current mode (GameUserSettings.cpp):
//     in exclusive fullscreen at 2560 x 1440, 2560 x 1440, and 4K was never offered again. The largest is the screen's own now: the
//     primary monitor's native size from its EDID (FDisplayMetrics), else the largest mode the adapter offers (never MaxResolution:
//     filled only outside the editor and taking in DSR modes above the native size; never the current rectangle, the fault itself).
//     Fullscreen's choices are the common sizes up to it that the screen offers (the driver would snap another).
//   - "for the display mode Windowed Fullscreen, the only resolution possible is the screen's own. have some common choices there": the
//     user's choice (2026-11-30): the window still covers the screen, the game renders at the chosen size and scales it up. The chosen
//     size is the view's output (r.SecondaryScreenPercentage.GameViewport = chosen / screen x 100, the engine's spatial upscale); the
//     temporal upscaler draws below it as before (TSR's own share follows the secondary size; DLSS's output is the secondary size, so a
//     DLSS mode draws its share of the chosen size). The choices: the screen's own and the common sizes below it of the screen's aspect
//     (the fraction is one for both axes). Kept in [RandomDungeon.Options] BorderlessRes ("" the screen's own); applied by Apply and as
//     every level and the hero screen begin; 0 (the engine's own) in Windowed, Fullscreen and at the screen's own, never 100.
//     Outside the editor only: the editor's play window keeps its own (as Apply leaves the editor's window alone).
//   -RDDisplayReport=<file>: the package's display runs: a line of what the game shows 4 s after -RDApplyDisplay was applied.
#include "RD/RDDungeonGenerator.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GenericPlatform/GenericApplication.h"
#include "Framework/Application/SlateApplication.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDDisplay20, Log, All);

namespace
{
	const FIntPoint RDD20Common[5] = { { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } };
	const FIntPoint RDD20MinWindow(960, 540);          // (RDMistward4.cpp's RD4MinWindow)
	FIntPoint RDD20Native(0, 0);                         // (the screen's own, found once)

	void RDD20Set(const TCHAR* Name, float V)
	{
		// (at the variable's own priority when something higher set it, as RDUpscaler31.cpp's)
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			const uint32 Now = uint32(C->GetFlags()) & uint32(ECVF_SetByMask);
			C->Set(V, EConsoleVariableFlags(FMath::Max(Now, uint32(ECVF_SetByGameSetting))));
		}
	}

	TArray<FIntPoint> RDD20Modes()
	{
		TArray<FIntPoint> M;
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(M);
		return M;
	}
}

FIntPoint ARDDungeonGenerator::ScreenNative20()
{
	if (RDD20Native.X > 0) return RDD20Native;
	FIntPoint N(0, 0);
	FDisplayMetrics Dm; FDisplayMetrics::RebuildDisplayMetrics(Dm);
	for (const FMonitorInfo& Mi : Dm.MonitorInfo)
		if (Mi.bIsPrimary && Mi.NativeWidth > 0 && Mi.NativeHeight > 0) { N = FIntPoint(Mi.NativeWidth, Mi.NativeHeight); break; }
	// (no EDID: the largest mode the adapter offers (a falling back to the current rectangle was the fault itself))
	if (N.X <= 0)
		for (const FIntPoint& R : RDD20Modes()) if (int64(R.X) * R.Y > int64(N.X) * N.Y) N = R;
	if (N.X <= 0) N = FIntPoint(Dm.PrimaryDisplayWidth, Dm.PrimaryDisplayHeight);
	if (N.X <= 0) N = FIntPoint(1920, 1080);
	RDD20Native = N;
	UE_LOG(LogRDDisplay20, Log, TEXT("RDDISPLAY20 the screen's own size %d x %d"), N.X, N.Y);
	return N;
}

TArray<FIntPoint> ARDDungeonGenerator::DisplayChoices20(int32 Mode)
{
	const FIntPoint Nat = ScreenNative20();
	TArray<FIntPoint> Rs;
	if (Mode == 1)
	{
		// (Windowed Fullscreen: the screen's own first, then the common sizes below it of its aspect)
		Rs.Add(Nat);
		const double Asp = double(Nat.X) / FMath::Max(Nat.Y, 1);
		for (const FIntPoint& R : RDD20Common)
			if (R.X < Nat.X && R.Y < Nat.Y && FMath::Abs(double(R.X) / R.Y - Asp) < 0.01) Rs.Add(R);
	}
	else
	{
		const TArray<FIntPoint> Modes = Mode == 0 ? RDD20Modes() : TArray<FIntPoint>();
		for (const FIntPoint& R : RDD20Common)
		{
			if (R.X > Nat.X || R.Y > Nat.Y) continue;
			if (Mode == 0 && Modes.Num() > 0 && !Modes.Contains(R)) continue;          // (a size the screen does not offer is snapped by the driver)
			Rs.Add(R);
		}
		if (Mode == 0 && !Rs.Contains(Nat)) Rs.Add(Nat);
		// (the list of 2026-11-11: a window grown or shrunk by its corner keeps its size, a choice of its own)
		if (Mode == 2)
			if (const UGameUserSettings* Gs = GEngine ? GEngine->GetGameUserSettings() : nullptr; Gs && Gs->GetFullscreenMode() == EWindowMode::Windowed)
			{
				const FIntPoint Now = Gs->GetScreenResolution();
				if (Now.X >= RDD20MinWindow.X && Now.Y >= RDD20MinWindow.Y && Now.X <= Nat.X && Now.Y <= Nat.Y && !Rs.Contains(Now)) Rs.Add(Now);
			}
	}
	if (Mode != 1) Rs.Sort([](const FIntPoint& A, const FIntPoint& B) { return int64(A.X) * A.Y < int64(B.X) * B.Y; });
	if (Rs.Num() == 0) Rs.Add(FIntPoint(1280, 720));
	return Rs;
}

FIntPoint ARDDungeonGenerator::BorderlessRes20()
{
	FString S;
	if (GConfig) GConfig->GetString(TEXT("RandomDungeon.Options"), TEXT("BorderlessRes"), S, GGameUserSettingsIni);
	FString Xs, Ys;
	if (S.Split(TEXT("x"), &Xs, &Ys)) { const FIntPoint R(FCString::Atoi(*Xs), FCString::Atoi(*Ys)); if (R.X > 0 && R.Y > 0) return R; }
	return ScreenNative20();
}

void ARDDungeonGenerator::SetBorderlessRes20(FIntPoint Res)
{
	const FIntPoint Nat = ScreenNative20();
	const bool bOwn = Res.X <= 0 || Res.X >= Nat.X;
	if (GConfig)
	{
		GConfig->SetString(TEXT("RandomDungeon.Options"), TEXT("BorderlessRes"), bOwn ? TEXT("") : *FString::Printf(TEXT("%dx%d"), Res.X, Res.Y), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

float ARDDungeonGenerator::BorderlessShare20()
{
	// (the secondary percentage the display asks for: 0 (the engine's own) unless Windowed Fullscreen at a chosen size below the screen's)
	const UGameUserSettings* Gs = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Gs || Gs->GetFullscreenMode() != EWindowMode::WindowedFullscreen) return 0.f;
	const FIntPoint Nat = ScreenNative20(), R = BorderlessRes20();
	if (R.X >= Nat.X || R.X <= 0) return 0.f;
	return 100.f * float(R.X) / float(Nat.X);
}

void ARDDungeonGenerator::ApplyBorderless20()
{
	if (GIsEditor) return;          // (the editor's play window keeps its own)
	const float P = BorderlessShare20();
	RDD20Set(TEXT("r.SecondaryScreenPercentage.GameViewport"), P);
	UE_LOG(LogRDDisplay20, Log, TEXT("RDDISPLAY20 secondary screen percentage %.2f (%s)"), P, P > 0.f ? TEXT("windowed fullscreen drawn at a chosen size") : TEXT("the engine's own"));
}

FString ARDDungeonGenerator::DisplayState20()
{
	const IConsoleVariable* Sp2 = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"));
	const IConsoleVariable* Sp = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
	const UGameUserSettings* Gs = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	FIntPoint Vp(0, 0);
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport) Vp = GEngine->GameViewport->Viewport->GetSizeXY();
	const float P2 = Sp2 ? Sp2->GetFloat() : 0.f;
	const FIntPoint Out = P2 > 0.f ? FIntPoint(FMath::RoundToInt32(Vp.X * P2 / 100.f), FMath::RoundToInt32(Vp.Y * P2 / 100.f)) : Vp;
	auto L = [](const TArray<FIntPoint>& A) { FString S; for (const FIntPoint& R : A) S += FString::Printf(TEXT("%s%dx%d"), S.IsEmpty() ? TEXT("") : TEXT(","), R.X, R.Y); return S; };
	const FIntPoint Nat = ScreenNative20(), Bl = BorderlessRes20();
	return FString::Printf(TEXT("display|mode=%d|res=%dx%d|native=%dx%d|borderless=%dx%d|secondary=%.2f|screenpct=%.2f|viewport=%dx%d|output=%dx%d|fs=%s|bl=%s|win=%s"),
		Gs ? (int32)Gs->GetFullscreenMode() : -1, Gs ? Gs->GetScreenResolution().X : 0, Gs ? Gs->GetScreenResolution().Y : 0, Nat.X, Nat.Y, Bl.X, Bl.Y,
		P2, Sp ? Sp->GetFloat() : -1.f, Vp.X, Vp.Y, Out.X, Out.Y, *L(DisplayChoices20(0)), *L(DisplayChoices20(1)), *L(DisplayChoices20(2)));
}

TArray<FString> ARDDungeonGenerator::GetResolutionChoicesFor20(int32 Mode) const
{
	TArray<FString> Out;
	for (const FIntPoint& R : DisplayChoices20(FMath::Clamp(Mode, 0, 2))) Out.Add(FString::Printf(TEXT("%dx%d"), R.X, R.Y));
	return Out;
}

void ARDDungeonGenerator::TickDisplayReport20()
{
	if (DisplayReportAt20 <= 0.0 || FPlatformTime::Seconds() < DisplayReportAt20) return;
	DisplayReportAt20 = 0.0;
	FString F;
	if (!FParse::Value(FCommandLine::Get(), TEXT("RDDisplayReport="), F)) return;
	const FString S = DisplayState20();
	FFileHelper::SaveStringToFile(S, *F);
	UE_LOG(LogRDDisplay20, Log, TEXT("RDDISPLAY20 report %s"), *S);
}
