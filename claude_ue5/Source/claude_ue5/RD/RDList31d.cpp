// The user's list of 2026-12-24 (docs/improvements31.txt; its plan docs/improvements31_plan.md), PR 5: "night time in the cities is too dark. there
// should be some global lighting available even at midnight only if it doesn't reactivate the sparkles and shimmering that were seen before."
//   What the night is (RDTownDay.cpp's ApplyDayNight, 890's numbers): a moon without shadows (2.4 lux), 0.17 of the day's sky light, and 0.6 of a
//   stop cut from the exposure. The scene stands under the exposure's least EV by then, so the exposure is held there and the cut works in full.
//   The levers, and what each was measured to do (884 nightlight31, in Vel Morrath's dark streets at 0:00 and 2:00):
//     rd.NightMoon31      times the moon's light. It casts no shadow and is no part of Lumen's gather: it lights the open ground, a wall and a
//                         person alike. Twice it: the ground 2.4, a person 2.7 times as bright.
//     rd.NightExposure31  how much of the night's exposure cut is kept (1: all of it, as before; 0: none, 2^0.6 = 1.52 times the light on the
//                         screen, and the dark pixels' noise with it: 1.3 times).
//     rd.NightSky31       times the night's share of the sky light (Lumen's gather): what faces away from the moon has no other. Twice it is
//                         where no city's sparks rise past what two runs differ by; at three times Heaven's rose 1.6 times at 22:00 (n31r),
//                         at seven every wall is plain to see and its dark pixels flicker by twice the grey levels (n31j).
//   A post process ambient cubemap (the same light from every way) was tried first, at 0.02 to 0.2, with a cube of ours and the engine's: it
//   drew nothing that could be measured, and is not here.
//   Where: by the night (1 less ApplyDayNight's daylight), by the town (1 inside its walls, gone rd.NightReach31 m outside them; every town
//   of the wilds and Brokenspire's own) and by the open sky over the camera (gone inside a building, in place or lifted (rd.Far30), eased over
//   rd.NightEase31 s): a room is as it was. Taken at once where the view jumps (a teleport, the loading cover, a test's camera). None in a
//   dungeon or the tower level: neither has a day.
//   Every writer of the same settings, read for this: ApplyDayNight alone writes the level's post process volume (its bias); the flooded cave's
//   camera, the tower level's and the reveal's own volumes write others; the storm's flash is the sky light's (ApplyDayNight's too, times this);
//   the port's fog is the fog component's. The town's picture from above is taken at its own hour, in daylight, where the night weighs nothing.
//   rd.NightLight31 0: every factor is 1: the night before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList31d, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDL31dLight(TEXT("rd.NightLight31"), 1,
		TEXT("The cities' night: 1 some light everywhere in a city's open streets at night (rd.NightMoon31, rd.NightExposure31, rd.NightSky31); 0 the night as before"));
	TAutoConsoleVariable<float> CVarRDL31dExposure(TEXT("rd.NightExposure31"), 1.f,
		TEXT("rd.NightLight31: how much of the night's exposure cut (-0.6 stops) is kept in a city's streets: 1 all of it, as before; 0 none (1.52 times as bright); under 0 over the day's own exposure (-2 to 2)"));
	TAutoConsoleVariable<float> CVarRDL31dMoon(TEXT("rd.NightMoon31"), 1.7f,
		TEXT("rd.NightLight31: times the moon's light while she is in a city's streets (1 as before)"));
	TAutoConsoleVariable<float> CVarRDL31dSky(TEXT("rd.NightSky31"), 2.f,
		TEXT("rd.NightLight31: times the night's share of the sky light while she is in a city's streets (1 as before; it goes through Lumen's gather, whose noise is the sparkle)"));
	TAutoConsoleVariable<float> CVarRDL31dReach(TEXT("rd.NightReach31"), 100.f,
		TEXT("rd.NightLight31: how far outside a city's walls its night light has gone (m)"));
	TAutoConsoleVariable<float> CVarRDL31dEase(TEXT("rd.NightEase31"), 0.8f,
		TEXT("rd.NightLight31: the seconds its light takes to go as the camera comes under a roof, and to come back"));

	TAutoConsoleVariable<float> CVarRDL31dRays(TEXT("rd.NightRays31"), 1.f,
		TEXT("rd.NightLight31: the most one of Lumen's gather rays brings (r.Lumen.ScreenProbeGather.MaxRayIntensity) in a city's open streets at night: 1; 0 the engine's own always. A lit window hit by one ray in many blinked on the dark wall beside it (n32a, Vel Morrath: 0.0081 to 0.0090 of the dark pixels, 0.0005 with it, the picture as bright)"));
	bool bRDL31dRays = false;          // (set by us, over RDL31dRaysWas)
	float RDL31dRaysWas = 0.f;

	/** the view moved farther than this in one frame (cm): a cut, not a walk */
	constexpr double RDL31dCutCm = 3000.0;
	float RDL31dSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / FMath::Max(B - A, 1.e-3f), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

float ARDDungeonGenerator::NightTownAt31(const FVector& At) const
{
	const ARDSection* S = bTown ? GetSection(FIntPoint::ZeroValue) : nullptr;
	if (!S || S->IsBuilding() || S->TownBorder.Num() < 3) return 0.f;
	const FVector2D P(At.X, At.Y);
	if (S->InsideTownBorder(P)) return 1.f;
	return 1.f - RDL31dSmooth(0.f, FMath::Max(CVarRDL31dReach.GetValueOnGameThread(), 0.1f) * 100.f, S->TownBorderDist(P));
}

bool ARDDungeonGenerator::NightRoofed31(const FVector& At) const
{
	// (Closed Structures' insides, wherever they are laid; a town's building under its roof, up there too (list 19's own rule, the one that clears
	// the fog in a room); a wild building's walls, near enough to a town to be lit by it)
	if (InBuilding17 >= 0 || HerTownBuilding19(At) >= 0) return true;
	return bWild && WildBuildingAt19(At) >= 0;
}

float ARDDungeonGenerator::NightWeight31() const
{
	if (CVarRDL31dLight.GetValueOnGameThread() == 0 || !bTown || bTower24) return 0.f;
	return NightTown31 * NightOpen31;
}

float ARDDungeonGenerator::NightMoonK31() const
{
	return FMath::Lerp(1.f, FMath::Clamp(CVarRDL31dMoon.GetValueOnGameThread(), 0.f, 20.f), NightWeight31() * (1.f - DayLight));
}

float ARDDungeonGenerator::NightSkyK31() const
{
	// (times the night's share, which the daylight already weighs)
	return FMath::Lerp(1.f, FMath::Clamp(CVarRDL31dSky.GetValueOnGameThread(), 0.f, 20.f), NightWeight31());
}

void ARDDungeonGenerator::ApplyNightPost31()
{
	if (!DayPost) return;
	FPostProcessSettings& Pp = DayPost->Settings;
	const float W = NightWeight31(), Night = 1.f - DayLight;
	Pp.bOverride_AutoExposureBias = true;
	Pp.AutoExposureBias = DayBias + NightExposureBias * FMath::Lerp(1.f, FMath::Clamp(CVarRDL31dExposure.GetValueOnGameThread(), -2.f, 2.f), W) * Night;
}

void ARDDungeonGenerator::TickNightRays31(bool bOff)
{
	const float Cap = CVarRDL31dRays.GetValueOnGameThread();
	const bool bOn = !bOff && Cap > 0.f && NightWeight31() * (1.f - DayLight) > 0.5f;
	if (bOn == bRDL31dRays) return;
	IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.ScreenProbeGather.MaxRayIntensity"));
	if (!V) return;
	if (bOn) RDL31dRaysWas = V->GetFloat();
	V->Set(bOn ? FMath::Min(Cap, RDL31dRaysWas) : RDL31dRaysWas, ECVF_SetByCode);
	bRDL31dRays = bOn;
	UE_LOG(LogRDList31d, Log, TEXT("RDNIGHT31 rays %s: %.2f"), bOn ? TEXT("capped") : TEXT("given back"), V->GetFloat());
}

void ARDDungeonGenerator::TickNight31(float Dt)
{
	TickNightRays31();
	// (by day nothing weighs anything; the first frame of the evening takes its weights at once, while the night weighs next to nothing)
	if (!DaySun || !bTown || bTower24 || DayLight >= 1.f) return;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const double Now = FPlatformTime::Seconds();
	const bool bCut = Now - NightTickAt31 > 1.0 || IsCoverUp16() || FVector::DistSquared(Cam, NightCam31) > RDL31dCutCm * RDL31dCutCm;
	NightTickAt31 = Now;
	NightCam31 = Cam;
	NightLookT31 -= Dt;
	if (bCut || NightLookT31 <= 0.f)
	{
		NightLookT31 = 0.1f;
		NightTownWant31 = NightTownAt31(Cam);
		NightOpenWant31 = NightTownWant31 > 0.f && NightRoofed31(Cam) ? 0.f : 1.f;
	}
	if (bCut) { NightTown31 = NightTownWant31; NightOpen31 = NightOpenWant31; }
	else
	{
		const float Speed = 1.f / FMath::Max(CVarRDL31dEase.GetValueOnGameThread(), 0.01f);
		NightTown31 = FMath::FInterpConstantTo(NightTown31, NightTownWant31, Dt, Speed);
		NightOpen31 = FMath::FInterpConstantTo(NightOpen31, NightOpenWant31, Dt, Speed);
	}
	// (the volume's numbers cost nothing to write; the lights are sent to the render thread again only when their own factor has changed)
	const float Km = NightMoonK31(), Ks = NightSkyK31();
	if (!FMath::IsNearlyEqual(Km, NightMoonPut31, 0.002f) || !FMath::IsNearlyEqual(Ks, NightSkyPut31, 0.002f)) ApplyDayNight();
	else ApplyNightPost31();
	const int32 On = CVarRDL31dLight.GetValueOnGameThread();
	if (DayLight <= 0.f && NightTown31 >= 1.f && On != NightSaid31)
	{
		NightSaid31 = On;
		UE_LOG(LogRDList31d, Log, TEXT("RDNIGHT31 %s"), *GetNightLight31());
	}
}

FString ARDDungeonGenerator::GetNightLight31() const
{
	const FPostProcessSettings* Pp = DayPost ? &DayPost->Settings : nullptr;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	FString Out = FString::Printf(TEXT("night31|%d|%.3f|%.4f|%d|%.4f|%.4f|%.3f|%.3f|%.5f|"), CVarRDL31dLight.GetValueOnGameThread(), TownHour,
		DayMoon ? DayMoon->Intensity : -1.f, DayMoon && DayMoon->CastShadows ? 1 : 0, DaySky ? DaySky->Intensity : -1.f, Pp ? Pp->AutoExposureBias : 0.f,
		Pp ? Pp->AutoExposureMinBrightness : 0.f, Pp ? Pp->AutoExposureMaxBrightness : 0.f, 0.f);          // (the last: the ambient light's, tried and taken out)
	Out += FString::Printf(TEXT("%.4f|%.4f|%.4f|%d|"), 1.f - DayLight, NightTown31, NightOpen31, NightRoofed31(Cam) ? 1 : 0);
	Out += FString::Printf(TEXT("%.4f|%.4f|%.4f|"), NightMoonBase31, NightSkyBase31, DayBias + NightExposureBias * (1.f - DayLight));
	Out += FString::Printf(TEXT("%.3f|%.5f|%.3f|%.3f|%.3f"), CVarRDL31dExposure.GetValueOnGameThread(), 0.f,
		0.f, CVarRDL31dMoon.GetValueOnGameThread(), CVarRDL31dSky.GetValueOnGameThread());
	return Out;
}
