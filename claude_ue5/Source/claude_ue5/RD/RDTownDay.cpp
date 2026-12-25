// Brokenspire's day and night (the user's of 2026-11-02: "create a day night cycle where a full day can elapse within a half
// hour"). The town's clock runs DayLengthSeconds for 24 hours (1800 s by default) while play runs in the town (it stands
// still under a panel's pause and in the castle, which is indoors; the game instance keeps the hour between the levels). The
// sun (the level's atmosphere sun, 881's BS_Sun) rises in the east at 6, stands highest at noon and sets in the west at 18;
// a moon made in play (the atmosphere's second light, cold and dim, no shadows) crosses the sky opposite it. The sky light,
// the height fog's light and the exposure follow the daylight; the lamps and torches burn all day as they did.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/WorldSettings.h"
#include "RD/RDCombat.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDTownDay, Log, All);

// (the list of 2026-11-08b, docs/improvements9.txt: "need a command to speed up time in the console". Two: the day's clock
// alone (the sun, the moon, the hour the townsfolk keep), and the whole game (everything moves faster, the clock too). Both
// typed at the console, the editor's or a Shipping game's own (RDConsole.cpp))
static TAutoConsoleVariable<float> CVarRDTimeSpeed(TEXT("rd.TimeSpeed"), 1.f,
	TEXT("How much faster the day's clock runs (the hour, the sun and the moon): 1 as made (a day an hour), up to 240 (a day in 15 s)."));
static TAutoConsoleVariable<float> CVarRDGameSpeed(TEXT("rd.GameSpeed"), 1.f,
	TEXT("How fast the whole game runs (the world's time dilation): 1 as made, 0.1 to 10."));

// (2026-12-23, TODO.md's "the square's slowdown at dawn and dusk": at 18:00 the sun stands exactly on the horizon and still cast: its shadow
// maps, drawn from the side through the whole town and the land beyond it, cost 7.6 to 9.7 ms of the GPU's frame in Brokenspire's and Kethrys
// Spire's squares against 4 at noon and none at 21:00, for a light that by then meets no ground and few walls. The sun is let go from the
// surfaces, Lumen's bounce and the fog as it sinks (from rd.SunLow31 degrees over the horizon to half a degree), and casts no shadow after
// that; the sky keeps its glow, for the light's own strength, which the atmosphere reads, is as before)
static TAutoConsoleVariable<float> CVarRDSunLow31(TEXT("rd.SunLow31"), 3.f,
	TEXT("The sun's height (degrees over the horizon) under which its light on the surfaces fades, gone with its shadows at half a degree; the sky's glow is kept. 0: lit and casting down to 3 degrees under the horizon, as before."));

namespace
{
	/** the sun's height over the horizon (degrees) at an hour: 0 at 6 and 18, MaxElev at noon, below the horizon at night */
	float RDTDSunElevation(float Hour, float MaxElev) { return MaxElev * FMath::Sin((Hour - 6.f) / 12.f * PI); }
	/** its compass way (the yaw of the way to it): a half turn from its rising at 6 to its setting at 18 */
	float RDTDSunAzimuth(float Hour) { return 90.f + (Hour - 6.f) * 15.f; }
	/** a light's rotation that shines from a point in the sky at (elevation, azimuth) */
	FRotator RDTDLightFrom(float Elev, float Azim) { return FRotator(-Elev, Azim + 180.f, 0.f); }
	float RDTDSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

void ARDDungeonGenerator::BeginDayNight()
{
	DaySun = nullptr; DayMoon = nullptr; DaySky = nullptr; DayFog = nullptr; DayPost = nullptr;
	if (!bTown || !bDayNight) return;
	UWorld* W = GetWorld();
	for (TActorIterator<ADirectionalLight> It(W); It; ++It)
		if (UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(It->GetLightComponent()); L && L->IsUsedAsAtmosphereSunLight()) { DaySun = L; break; }
	for (TActorIterator<ASkyLight> It(W); It; ++It) { DaySky = It->GetLightComponent(); break; }
	for (TActorIterator<AExponentialHeightFog> It(W); It; ++It) { DayFog = It->GetComponent(); break; }
	for (TActorIterator<APostProcessVolume> It(W); It; ++It) if (It->bUnbound) { DayPost = *It; break; }
	if (!DaySun) { UE_LOG(LogRDTownDay, Warning, TEXT("RDDAY no atmosphere sun in the level: no day and night")); return; }
	// (what the level was saved with is the day's light: read once a play, before the clock has changed anything (the PR
	// review's find: begun again, the night's dimmed sun would have become the day's))
	if (!bDayBaseRead)
	{
		DaySunLux = DaySun->Intensity; DaySunColor = DaySun->GetLightColor();
		DaySunIndirect31 = DaySun->IndirectLightingIntensity; DaySunScatter31 = DaySun->VolumetricScatteringIntensity;
		DaySkyLight = DaySky ? DaySky->Intensity : 1.f;
		DayFogLight = DayFog ? DayFog->FogInscatteringLuminance : FLinearColor(0.4f, 0.45f, 0.5f);
		DayFogSky31 = DayFog ? DayFog->SkyAtmosphereAmbientContributionColorScale : FLinearColor::White;
		DayBias = DayPost ? DayPost->Settings.AutoExposureBias : 0.f;
		bDayBaseRead = true;
	}
	// the moon: a second atmosphere light, dim and cold, without shadows (one: a moon made before is kept)
	if (!IsValid(DayMoonKept))
	{
		DayMoonKept = NewObject<UDirectionalLightComponent>(this, MakeUniqueObjectName(this, UDirectionalLightComponent::StaticClass(), TEXT("RDMoon")));
		DayMoonKept->SetupAttachment(RootComponent);
		DayMoonKept->SetMobility(EComponentMobility::Movable);
		DayMoonKept->SetAtmosphereSunLight(true);
		DayMoonKept->SetAtmosphereSunLightIndex(1);
		DayMoonKept->SetCastShadows(false);
		DayMoonKept->SetLightColor(FLinearColor(0.55f, 0.66f, 1.f));
		DayMoonKept->SetIntensity(0.f);
		DayMoonKept->RegisterComponent();
	}
	DayMoon = DayMoonKept;
	// the hour: the game's (back from the castle), else -RDTownHour=<h> (a reel), else the morning
	URDGameInstance* GI = URDGameInstance::Of(this);
	float H = TownStartHour;
	float Cmd = -1.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("RDTownHour="), Cmd) && Cmd >= 0.f && (!GI || GI->TownHour < 0.f)) H = Cmd;
	if (GI && GI->TownHour >= 0.f) { H = GI->TownHour; TownDay = GI->TownDay; }
	TownHour = FMath::Fmod(H, 24.f);
	ApplyDayNight();
	BeginSky7();
	UE_LOG(LogRDTownDay, Log, TEXT("RDDAY begun: day %d at %s (a day lasts %.0f s), sun %.1f lux, sky %.2f, exposure bias %.2f"), TownDay, *GetTownClock(), DayLengthSeconds, DaySunLux, DaySkyLight, DayBias);
}

void ARDDungeonGenerator::TickGameSpeed()
{
	// (rd.GameSpeed: set on the world when it is typed (a change), so a test's own time dilation is left alone otherwise; a
	// new level starts at 1 and takes it again)
	const float Want = FMath::Clamp(CVarRDGameSpeed.GetValueOnGameThread(), 0.1f, 10.f);
	UWorld* W = GetWorld();
	if (!W || !W->GetWorldSettings()) return;
	if (Want == GameSpeedApplied) return;
	W->GetWorldSettings()->SetTimeDilation(Want);
	UE_LOG(LogRDTownDay, Log, TEXT("RDTIME the game's speed %.2fx (was %.2fx)"), Want, GameSpeedApplied);
	if (PlayerCombat && (Want != 1.f || GameSpeedApplied != 1.f)) PlayerCombat->ShowMessage(FString::Printf(TEXT("Game speed: %.2gx"), Want));
	GameSpeedApplied = Want;
}

void ARDDungeonGenerator::TickDayNight(float Dt)
{
	if (!DaySun || DayLengthSeconds <= 0.f || Dt <= 0.f || GetWorld()->IsPaused()) return;
	TownHour += Dt * FMath::Clamp(CVarRDTimeSpeed.GetValueOnGameThread(), 0.f, 240.f) * 24.f / DayLengthSeconds;
	if (TownHour >= 24.f) { TownHour -= 24.f; ++TownDay; }
	if (URDGameInstance* GI = URDGameInstance::Of(this)) { GI->TownHour = TownHour; GI->TownDay = TownDay; }
	TickNight31(Dt);          // (the list of 2026-12-24, PR 5: the cities' night light eased with the camera, every frame: RDList31d.cpp)
	// (the lights four times a second: a quarter second is 1/7200 of the day, and every change sends the lights, the sky
	// light and the fog to the render thread again (the PR review's find: they were set every frame))
	DayApplyT += Dt;
	if (DayApplyT < 0.25f) return;
	DayApplyT = 0.f;
	ApplyDayNight();
}

void ARDDungeonGenerator::ApplyDayNight()
{
	if (!DaySun) return;
	const float Elev = RDTDSunElevation(TownHour, DayMaxSunElevation), Azim = RDTDSunAzimuth(TownHour);
	// (daylight: 0 at night (the sun 6 degrees under the horizon), 1 once it is 12 over it; the sun warmer near the horizon)
	DayLight = RDTDSmooth(-6.f, 12.f, Elev);
	const float SunUp = RDTDSmooth(-3.f, 4.f, Elev);
	// (the list of 2026-11-04: the weather's clouds dim the sun, the moon and the sky light)
	const float Cv = bSky7 ? SkyCover : 0.f;
	const FRotator SunRot = RDTDLightFrom(FMath::Max(Elev, -10.f), Azim);
	if (DuskSunTurn29(SunRot)) DaySun->SetWorldRotation(SunRot);          // (the list of 2026-12-17, PR 9: rd.Dusk29Sun 2 turns a low sun in steps: RDList29h.cpp)
	DaySun->SetIntensity(DaySunLux * SunUp * FMath::Lerp(0.55f, 1.f, RDTDSmooth(0.f, 25.f, Elev)) * FMath::Lerp(1.f, 0.28f, Cv * Cv));
	const FLinearColor Low(1.f, 0.55f, 0.28f), High(1.f, 0.96f, 0.9f);
	DaySun->SetLightColor(FMath::Lerp(Low, High, RDTDSmooth(2.f, 30.f, Elev)) * DaySunColor);
	// (rd.SunLow31: the low sun's light on the surfaces faded out before its shadows are let go, so nothing it was kept from lights up)
	const float Low31 = CVarRDSunLow31.GetValueOnGameThread();
	const float Surface = Low31 > 0.f ? RDTDSmooth(0.5f, FMath::Max(Low31, 0.6f), Elev) : 1.f;
	if (Surface != DaySunSurface31)
	{
		DaySun->SetDiffuseScale(Surface); DaySun->SetSpecularScale(Surface);
		DaySun->SetIndirectLightingIntensity(DaySunIndirect31 * Surface); DaySun->SetVolumetricScatteringIntensity(DaySunScatter31 * Surface);
		DaySunSurface31 = Surface;
	}
	DaySun->SetCastShadows(SunUp > 0.01f && Surface > 0.f);
	if (DayMoon)
	{
		const float Me = -Elev * 0.75f;      // (the moon opposite, not as high)
		DayMoon->SetWorldRotation(RDTDLightFrom(FMath::Max(Me, -10.f), Azim + 180.f));
		// (the list of 2026-12-24, PR 5: rd.NightMoon31's and rd.NightSky31's factors, 1 but in a city's streets at night: RDList31d.cpp)
		NightMoonBase31 = MoonLux * RDTDSmooth(-2.f, 8.f, Me) * FMath::Lerp(1.f, 0.35f, Cv * Cv);
		NightMoonPut31 = NightMoonK31();
		DayMoon->SetIntensity(NightMoonBase31 * NightMoonPut31);
	}
	// (the list of 2026-11-16's tenth phase: a lightning strike's flash on top)
	const float SkyRest = FMath::Lerp(1.f, 0.7f, Cv) * (1.f + LightningSkyBoost14 * LightningFlash14);
	NightSkyBase31 = DaySkyLight * FMath::Lerp(NightSkyShare, 1.f, DayLight) * SkyRest;
	NightSkyPut31 = NightSkyK31();
	if (DaySky) DaySky->SetIntensity(DaySkyLight * FMath::Lerp(NightSkyShare * NightSkyPut31, 1.f, DayLight) * SkyRest);
	if (DayFog)
	{
		// (in the wilds the fog by the low sun dims and warms toward FogLowSunShare of the sun's low colour, as the sky by the
		// horizon does: in its daylight grey it lit the far land white under a dusky sky (884 horizonprobe, 17:30); 0 at night
		// and with the sun high, so noon's and night's are as before)
		const float Dusk = bSky7 && bWild ? RDTDSmooth(-6.f, 0.f, Elev) * (1.f - RDTDSmooth(4.f, 28.f, Elev)) : 0.f;
		const FLinearColor DuskTint = FMath::Lerp(FLinearColor::White, Low * FogLowSunShare, Dusk);
		// (the list of 2026-11-14: a whiteout's white and a dust storm's brown, eased in with the weather (SkyFogTint))
		const FLinearColor Haze31 = FMath::Lerp(FLinearColor::White, CityHazePlan31 == 4 ? CityHazeTintMage31 : CityHazeTint31, FMath::Clamp(CityHaze31, 0.f, 1.f));
		DayFog->SetFogInscatteringColor(DayFogLight * FMath::Lerp(0.12f, 1.f, DayLight) * DuskTint * SkyFogTint * Haze31);
		// (the sky's own share of the fog is blue: tinted without it, Ashenreach's brown haze read mauve (f31b))
		const FLinearColor Sky31 = DayFogSky31 * Haze31;
		if (!Sky31.Equals(DayFog->SkyAtmosphereAmbientContributionColorScale, 1.e-3f)) DayFog->SetSkyAtmosphereAmbientContributionColorScale(Sky31);
	}
	// (the exposure's bias, DayBias + NightExposureBias by night, and rd.NightLight31's share of it kept and ambient light: RDList31d.cpp)
	ApplyNightPost31();
}

void ARDDungeonGenerator::SetTownHour(float Hour)
{
	TownHour = FMath::Fmod(FMath::Max(0.f, Hour), 24.f);
	if (URDGameInstance* GI = URDGameInstance::Of(this)) { GI->TownHour = TownHour; GI->TownDay = TownDay; }
	ApplyDayNight();
}

FString ARDDungeonGenerator::GetTownClock() const
{
	const int32 Mins = FMath::FloorToInt(TownHour * 60.f);
	return FString::Printf(TEXT("%02d:%02d"), (Mins / 60) % 24, Mins % 60);
}

FString ARDDungeonGenerator::GetDayNightState() const
{
	const float Elev = RDTDSunElevation(TownHour, DayMaxSunElevation);
	return FString::Printf(TEXT("%d|%.3f|%.2f|%.3f|%.2f|%.3f|%.3f|%.2f"), TownDay, TownHour, Elev, DayLight, DaySun ? DaySun->Intensity : -1.f,
		DayMoon ? DayMoon->Intensity : -1.f, DaySky ? DaySky->Intensity : -1.f, DayPost ? DayPost->Settings.AutoExposureBias : 0.f);
}
