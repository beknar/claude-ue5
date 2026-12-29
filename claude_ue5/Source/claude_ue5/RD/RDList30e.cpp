// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 7: "the shimmering is worse than ever,
// appearing on buildings it wasn't on before. it appears as sparkles on unlit surfaces when the inside is lit. It is difficult to show in still
// pictures and appears very visible while the game is playing but not when pictures are taken of a single instance."
//   - StartBurst30 / GetBurst30: the measure. List 23's pan (RDList23e.cpp) counts a blink only past 12 grey levels, and list 29's leak and
//     specks compare one picture lit with one dark: on a wall at night whose brightness is 5 to 15 grey levels a sparkle the eye sees in
//     motion is a few levels, and one picture holds a few of them (s30a read 0 blinks at 20 m in every setting). The burst holds a camera of
//     its own still (or turning at DegPerSec) and reads Frames frames of the game's own output in a box; for each pixel its median over the
//     frames; a spark is a pixel-frame brighter than its own median by more than rd.Burst30Abs grey levels and rd.Burst30Rel of the median
//     (a speck: and brighter than its 8 neighbours' mean in that frame by half of that: a dot, not a band). Counted over the box's dark
//     pixels (median under rd.Burst30Dark) and over all; the noise, each dark pixel's mean distance from its median. Three pictures: the
//     first frame, the frames' maximum (what a moving eye sees: the sparkles one picture misses) and the map (red where pixels sparked).
#include "RD/RDDungeonGenerator.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30e, Log, All);

void RDShimmer30Apply(int32 Mode, bool bDlss);

static TAutoConsoleVariable<float> CVarRDBurst30Abs(TEXT("rd.Burst30Abs"), 4.f,
	TEXT("The list of 2026-12-19, PR 7: a spark is a pixel brighter than its own median over the burst by more than this many grey levels (and rd.Burst30Rel of the median)"));
static TAutoConsoleVariable<float> CVarRDBurst30Rel(TEXT("rd.Burst30Rel"), 0.4f,
	TEXT("The list of 2026-12-19, PR 7: a spark is a pixel brighter than its own median over the burst by more than this share of the median (and rd.Burst30Abs)"));
static TAutoConsoleVariable<float> CVarRDBurst30Dark(TEXT("rd.Burst30Dark"), 40.f,
	TEXT("The list of 2026-12-19, PR 7: a pixel whose median over the burst is under this many grey levels is a dark one (an unlit surface)"));
// (the list of 2026-12-28, PR 4: a sparkle seen as she runs, on a wall pale with haze: a still camera's upscaler settles it, and 0.4 of a pale median asked too much)
static TAutoConsoleVariable<float> CVarRDBurst30Walk(TEXT("rd.Burst30Walk"), 0.f, TEXT("The burst's camera walks forward by this many cm a frame (0: it stands)"));
static TAutoConsoleVariable<float> CVarRDBurst30Flash(TEXT("rd.Burst30Flash"), 12.f, TEXT("A flash is a pixel brighter than itself a frame before and a frame after by more than this many grey levels"));

namespace
{
struct FRDBurst30
{
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<ACameraActor> Cam;
	TWeakObjectPtr<AActor> OldTarget;
	TWeakObjectPtr<APlayerController> Pc;
	FViewport* Vp = nullptr;
	FDelegateHandle Handle;
	FRotator Rot = FRotator::ZeroRotator;
	float Rate = 0.f;
	int32 Frames = 48, Warm = 15, Seen = 0;
	double FirstT = 0.0, LastRecT = 0.0;
	FIntRect Roi;
	FString Dir, File, Result;
	TArray<TArray<uint8>> Lum;
	TArray<FColor> First;
	bool bRunning = false;
};
FRDBurst30 GRDBurst30;

void RDB30Finish(const FString& Result)
{
	FRDBurst30& P = GRDBurst30;
	if (P.Handle.IsValid()) { UGameViewportClient::OnViewportRendered().Remove(P.Handle); P.Handle.Reset(); }
	if (APlayerController* Pc = P.Pc.Get())
	{
		AActor* Back = P.OldTarget.IsValid() ? P.OldTarget.Get() : Pc->GetPawn();
		if (Back) Pc->SetViewTarget(Back);
	}
	if (ACameraActor* C = P.Cam.Get()) C->Destroy();
	P.Cam.Reset(); P.Vp = nullptr; P.bRunning = false;
	P.Result = Result;
	P.Lum.Empty(); P.First.Empty();
	UE_LOG(LogRDList30e, Log, TEXT("RDBURST30 %s: %s"), *P.File, *Result);
}

void RDB30SavePng(const FString& Path, int32 W, int32 H, const TArray<FColor>& Px)
{
	if (Px.Num() != W * H) return;
	TArray64<uint8> Png;
	FImageUtils::PNGCompressImageArray(W, H, TArrayView64<const FColor>(Px.GetData(), Px.Num()), Png);
	FFileHelper::SaveArrayToFile(Png, *Path);
}

FString RDB30Measure(FRDBurst30& P, float Fps)
{
	const int32 W = P.Roi.Width(), H = P.Roi.Height(), N = P.Lum.Num(), Np = W * H;
	const float Abs_ = FMath::Max(1.f, CVarRDBurst30Abs.GetValueOnGameThread()), Rel = FMath::Max(0.f, CVarRDBurst30Rel.GetValueOnGameThread());
	const float DarkT = CVarRDBurst30Dark.GetValueOnGameThread();
	TArray<uint8> Med; Med.SetNumUninitialized(Np);
	TArray<uint8> Mx; Mx.SetNumZeroed(Np);
	TArray<uint8> V; V.SetNumUninitialized(N);
	for (int32 I = 0; I < Np; ++I)
	{
		for (int32 K = 0; K < N; ++K) { V[K] = P.Lum[K][I]; Mx[I] = FMath::Max(Mx[I], V[K]); }
		// (the median by counting: 256 bins)
		int32 Hist[256] = {}; for (int32 K = 0; K < N; ++K) ++Hist[V[K]];
		int32 Acc = 0, M = 0; for (; M < 256; ++M) { Acc += Hist[M]; if (Acc * 2 >= N) break; }
		Med[I] = (uint8)FMath::Min(M, 255);
	}
	int64 DarkPx = 0, SparkD = 0, SpeckD = 0, SparkA = 0, SpeckA = 0, NA = 0;
	double NoiseD = 0.0, LumS = 0.0, LumD = 0.0;
	TArray<uint16> Hits; Hits.SetNumZeroed(Np);
	const int32 Mg = 2;
	for (int32 Y = Mg; Y < H - Mg; ++Y)
		for (int32 X = Mg; X < W - Mg; ++X)
		{
			const int32 I = Y * W + X;
			const float Md = Med[I];
			const bool bDark = Md < DarkT;
			const float T = FMath::Max(Abs_, Rel * Md);
			LumS += Md; ++NA;
			if (bDark) { ++DarkPx; LumD += Md; }
			double Dev = 0.0;
			for (int32 K = 0; K < N; ++K)
			{
				const TArray<uint8>& L = P.Lum[K];
				const float Lv = L[I];
				Dev += FMath::Abs(Lv - Md);
				if (Lv - Md <= T) continue;
				const float Nb = (L[I - 1] + L[I + 1] + L[I - W] + L[I + W] + L[I - W - 1] + L[I - W + 1] + L[I + W - 1] + L[I + W + 1]) / 8.f;
				const bool bSpeck = Lv - Nb > 0.5f * T;
				++SparkA; if (bSpeck) ++SpeckA;
				if (bDark) { ++SparkD; if (bSpeck) ++SpeckD; }
				if (Hits[I] < 65535) ++Hits[I];
			}
			if (bDark) NoiseD += Dev / N;
		}
	int64 Flash = 0; const int32 Ft = FMath::Max(1, FMath::RoundToInt32(CVarRDBurst30Flash.GetValueOnGameThread()));
	for (int32 K = 1; K + 1 < N; ++K)
		for (int32 Y = Mg; Y < H - Mg; ++Y)
			for (int32 X = Mg; X < W - Mg; ++X) { const int32 I = Y * W + X; if (P.Lum[K][I] - FMath::Max(P.Lum[K - 1][I], P.Lum[K + 1][I]) > Ft) ++Flash; }
	const double Pf = (double)FMath::Max<int64>(NA, 1) * FMath::Max(1, N - 2);
	const double Pd = (double)FMath::Max<int64>(DarkPx, 1) * N, Pa = (double)FMath::Max<int64>(NA, 1) * N;
	if (!P.Dir.IsEmpty())
	{
		RDB30SavePng(FPaths::Combine(P.Dir, P.File + TEXT("_first.png")), W, H, P.First);
		// (the frames' maximum: what a moving eye takes in over the burst; brightened 3 times so a dark wall's sparkles show)
		TArray<FColor> Img; Img.SetNumUninitialized(Np);
		for (int32 I = 0; I < Np; ++I) { const uint8 G = (uint8)FMath::Min(255, Mx[I] * 3); Img[I] = FColor(G, G, G, 255); }
		RDB30SavePng(FPaths::Combine(P.Dir, P.File + TEXT("_max.png")), W, H, Img);
		for (int32 I = 0; I < Np; ++I) { const uint8 G = (uint8)FMath::Min(255, Med[I] * 3); Img[I] = FColor(G, G, G, 255); }
		RDB30SavePng(FPaths::Combine(P.Dir, P.File + TEXT("_median.png")), W, H, Img);
		for (int32 I = 0; I < Np; ++I)
		{
			const uint8 G = (uint8)FMath::Min(255, Med[I] * 2);
			Img[I] = Hits[I] ? FColor((uint8)FMath::Clamp(140 + Hits[I] * 20, 0, 255), 0, 0, 255) : FColor(G, G, G, 255);
		}
		RDB30SavePng(FPaths::Combine(P.Dir, P.File + TEXT("_map.png")), W, H, Img);
	}
	return FString::Printf(TEXT("done|%d|%d|%d|%.1f|%.2f|%.2f|%.4f|%.6f|%.6f|%.6f|%.6f|%.3f|%.6f"), N, W, H, Fps, LumS / FMath::Max<int64>(NA, 1),
		DarkPx ? LumD / DarkPx : 0.0, (double)DarkPx / FMath::Max<int64>(NA, 1), SparkD / Pd, SpeckD / Pd, SparkA / Pa, SpeckA / Pa, DarkPx ? NoiseD / DarkPx : 0.0, Flash / Pf);
}

void RDB30Frame(FViewport* Vp)
{
	FRDBurst30& P = GRDBurst30;
	if (!P.bRunning || Vp != P.Vp) return;
	if (!P.Gen.IsValid() || !P.Cam.IsValid()) { RDB30Finish(TEXT("fail|the world or the camera went away")); return; }
	const double T = FPlatformTime::Seconds();
	if (P.Seen < P.Warm) ++P.Seen;
	else
	{
		TArray<FColor> Px;
		if (!Vp->ReadPixels(Px, FReadSurfaceDataFlags(RCM_UNorm, CubeFace_MAX), P.Roi) || Px.Num() != P.Roi.Area()) { RDB30Finish(TEXT("fail|the frame was not read")); return; }
		if (P.Lum.Num() == 0) { P.First = Px; for (FColor& C_ : P.First) C_.A = 255; P.FirstT = T; }
		P.LastRecT = T;
		TArray<uint8>& Lm = P.Lum.AddDefaulted_GetRef();
		Lm.SetNumUninitialized(Px.Num());
		for (int32 I = 0; I < Px.Num(); ++I) Lm[I] = (uint8)FMath::Clamp(FMath::RoundToInt32(0.2126f * Px[I].R + 0.7152f * Px[I].G + 0.0722f * Px[I].B), 0, 255);
		if (P.Lum.Num() >= P.Frames)
		{
			const float Fps = P.LastRecT > P.FirstT ? (float)((P.Lum.Num() - 1) / (P.LastRecT - P.FirstT)) : 0.f;
			RDB30Finish(RDB30Measure(P, Fps));
			return;
		}
	}
	if (const float Wk = CVarRDBurst30Walk.GetValueOnGameThread(); Wk != 0.f) P.Cam->AddActorWorldOffset(FRotator(0.f, P.Rot.Yaw, 0.f).Vector() * Wk);
	if (P.Rate != 0.f) { P.Rot.Yaw += P.Rate / 20.f; P.Cam->SetActorRotation(P.Rot); }
}
}

bool ARDDungeonGenerator::StartBurst30(FVector At, FRotator Rot, float Fov, float DegPerSec, int32 Frames, int32 Warm, float RoiX0, float RoiY0, float RoiX1, float RoiY1, const FString& Dir, const FString& File)
{
	if (GRDBurst30.bRunning) RDB30Finish(TEXT("fail|stopped by a new burst"));
	UWorld* Wd = GetWorld();
	APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0);
	UGameViewportClient* Gvc = Wd ? Wd->GetGameViewport() : nullptr;
	if (!Wd || !Pc || !Gvc || !Gvc->Viewport) { GRDBurst30.Result = TEXT("fail|no game viewport"); return false; }
	const FIntPoint Sz = Gvc->Viewport->GetSizeXY();
	FRDBurst30& P = GRDBurst30;
	P = FRDBurst30();
	P.Roi = FIntRect(FMath::Clamp(FMath::RoundToInt32(RoiX0 * Sz.X), 0, Sz.X - 1), FMath::Clamp(FMath::RoundToInt32(RoiY0 * Sz.Y), 0, Sz.Y - 1),
		FMath::Clamp(FMath::RoundToInt32(RoiX1 * Sz.X), 1, Sz.X), FMath::Clamp(FMath::RoundToInt32(RoiY1 * Sz.Y), 1, Sz.Y));
	if (P.Roi.Width() < 32 || P.Roi.Height() < 32) { P.Result = TEXT("fail|the box is too small"); return false; }
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACameraActor* Cam = Wd->SpawnActor<ACameraActor>(At, Rot, Sp);
	if (!Cam) { P.Result = TEXT("fail|no camera"); return false; }
	Cam->GetCameraComponent()->SetFieldOfView(Fov);
	Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
	P.Gen = this; P.Cam = Cam; P.Pc = Pc; P.OldTarget = Pc->GetViewTarget(); P.Vp = Gvc->Viewport;
	P.Rot = Rot; P.Rate = DegPerSec; P.Frames = FMath::Clamp(Frames, 8, 240); P.Warm = FMath::Clamp(Warm, 0, 600);
	P.Dir = Dir; P.File = File; P.bRunning = true; P.Result = TEXT("running|0");
	Pc->SetViewTarget(Cam);
	P.Handle = UGameViewportClient::OnViewportRendered().AddStatic(&RDB30Frame);
	UE_LOG(LogRDList30e, Log, TEXT("RDBURST30 %s at (%.0f, %.0f, %.0f) yaw %.1f pitch %.1f, %.1f deg/s, box %s"), *File, At.X, At.Y, At.Z, Rot.Yaw, Rot.Pitch, DegPerSec, *P.Roi.ToString());
	return true;
}

FString ARDDungeonGenerator::GetBurst30() const
{
	return GRDBurst30.bRunning ? FString::Printf(TEXT("running|%d"), GRDBurst30.Lum.Num()) : GRDBurst30.Result;
}

void ARDDungeonGenerator::StopBurst30()
{
	if (GRDBurst30.bRunning) RDB30Finish(TEXT("fail|stopped"));
}

// ---- rd.Shimmer30: DLSS's preset under Ultra Performance. The sparkle on the dark walls of buildings lit inside is DLSS Ultra
// Performance's: at the same 33 % TSR read 0.0019 of the dark pixel-frames sparking where DLSS UP read 0.0033, DLSS Performance 0.0010
// and DLAA 0.0009 (s30i, Vel Morrath at 22:00, 17 views). Of its levers the preset decides it: preset L (the plugin's default for Ultra
// Performance) against M (Performance's), the median of the six worst views' sparkle 0.10 and 0.11 of L's in Brokenspire (two passes, L's
// two within 0.98) and 0.53 to 0.68 in Vel Morrath, no view worse, and M the cheaper (s30l); presets J and K 2 to 3 times L's (s30k).
// Lumen's bounce from the town's lights (their indirect intensity 0: s30j), list 29's lights (s30g), MegaLights' samples and Lumen's own
// filters (s30g, s30h) changed nothing beyond the runs' own spread. Only while DLSS Ultra Performance draws, and only over the plugin's
// default: a preset someone chose (a value other than 0 set above a game setting: an ini, the command line, the console), or one changed
// while the rule holds it, is theirs and left alone; what stood before is given back, at its own value, when the rule lets go (PR #315's
// review: it had written over a chosen preset and given back 0).
static TAutoConsoleVariable<int32> CVarRDShimmer30(TEXT("rd.Shimmer30"), 1,
	TEXT("The list of 2026-12-19, PR 7: while DLSS Ultra Performance is the upscaler, DLSS's preset M (1, the default: the sparkle on the dark walls of buildings lit inside a tenth to a half of preset L's) or the plugin's own L (0)"),
	FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*)
	{
		// (set from an ini or the command line as the module loads: nothing to apply yet, and DlssSupported31 would keep its "no" for good)
		if (!GEngine || !GIsRunning) return;
		const int32 M = ARDDungeonGenerator::Upscaler31();
		RDShimmer30Apply(M, M > 0 && ARDDungeonGenerator::DlssSupported31());
	}));

namespace
{
	bool bRDShimmer30Set = false;          // (r.NGX.DLSS.Preset is this rule's: given back when it lets go)
	int32 RDShimmer30Was = 0;              // (what stood before it, and at what priority)
	uint32 RDShimmer30By = 0;
	bool bRDShimmer30Theirs = false;       // (said once: a chosen preset left alone)
}

void RDShimmer30Apply(int32 Mode, bool bDlss)
{
	IConsoleVariable* P = IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Preset"));
	if (!P) return;          // (no plugin: TSR draws, nothing to choose)
	const bool bOn = CVarRDShimmer30.GetValueOnGameThread() != 0 && bDlss && Mode == 5;
	const uint32 By = uint32(P->GetFlags()) & uint32(ECVF_SetByMask);
	if (bRDShimmer30Set && P->GetInt() != 13)
	{
		// (changed while the rule held it: whoever changed it chose it)
		bRDShimmer30Set = false;
		UE_LOG(LogRDList30e, Log, TEXT("RDSHIMMER30 the preset changed to %d by someone else: theirs, left alone"), P->GetInt());
		return;
	}
	if (bOn)
	{
		if (bRDShimmer30Set) return;
		if (P->GetInt() != 0 && By > uint32(ECVF_SetByGameSetting))
		{
			if (!bRDShimmer30Theirs) UE_LOG(LogRDList30e, Log, TEXT("RDSHIMMER30 preset %d chosen elsewhere: left alone"), P->GetInt());
			bRDShimmer30Theirs = true;
			return;
		}
		RDShimmer30Was = P->GetInt(); RDShimmer30By = By;
		P->Set(13, EConsoleVariableFlags(FMath::Max(By, uint32(ECVF_SetByGameSetting))));
		bRDShimmer30Set = true;
		UE_LOG(LogRDList30e, Log, TEXT("RDSHIMMER30 DLSS Ultra Performance with preset M"));
	}
	else if (bRDShimmer30Set)
	{
		P->Set(RDShimmer30Was, EConsoleVariableFlags(FMath::Max(RDShimmer30By, uint32(ECVF_SetByGameSetting))));
		bRDShimmer30Set = false;
		UE_LOG(LogRDList30e, Log, TEXT("RDSHIMMER30 the preset given back (%d)"), RDShimmer30Was);
	}
}

FString ARDDungeonGenerator::GetShimmer30() const
{
	const IConsoleVariable* P = IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Preset"));
	return FString::Printf(TEXT("shimmer30|%d|%d|%d"), CVarRDShimmer30.GetValueOnGameThread(), Upscaler31(), P ? P->GetInt() : -1);
}
