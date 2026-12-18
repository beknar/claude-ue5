// The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md), PR 9: "early evening in Brokenspire has
// graphical slowdowns at around 17:00, 18:00, 07:00, in the town square, where there are a lot of shadows near the fires. fix these
// performance problems without dropping graphical quality."
//   Read from the code (what differs in the square at those hours from 11:00):
//   1. The sun, low and turning. The day's clock turns the sun four times a second (RDTownDay.cpp's TickDayNight / ApplyDayNight's
//      SetWorldRotation), at 16 degrees at 07:00 and 17:00 and at the horizon at 18:00, still casting (SunUp 0.4). Every turn of a
//      directional light is a new key of its virtual shadow map's clipmap cache: the next frame is drawn uncached and the one after it
//      re-caches the static and the dynamic pages (the engine's VirtualShadowMapCacheManager.cpp, FVirtualShadowMapPerLightCacheEntry::
//      Update), two heavy frames four times a second; with the light near level every page's column runs through the whole town, so each
//      re-cache draws far more of it than at 11:00 (60 degrees). The engine's own advice for a light that invalidates often but not every
//      frame is r.Shadow.Virtual.Cache.ForceInvalidateDirectional 1 ("to keep the performance consistent"): rd.Dusk29Sun 1 sets it while
//      the low sun turns inside a town's walls, and puts back what it found when the sun is high or still (a pause), when she leaves the
//      walls, when the switch is turned off and when play ends. The look is the same (the same sun, the same shadows). -RDPerf never saw it:
//      it holds the hour every frame (RDList16.cpp), so its sun stood still; -RDPerfClock29 lets the clock run while it measures.
//   2. The crowd's churn at 07:00 only (RDList24f.cpp's CrowdWant24 ramps the square's crowd in from 06:30 to 08:30; the wanderers too,
//      RDList25h.cpp): members made and taken while it ramps. Not touched here (a change of the look); measured by the hours.
//   3. The fire baskets (RDTownPlan.cpp's TS_Lamp: 320 cd, 26 m, shadows, flicker 0.18) and the torches burn all day: their flicker sets
//      the intensity alone (RDSection.cpp's flicker tick), which keeps their proxies and their shadow caches (a local light's cache key is
//      its transform); rd.TownLod's near rule turns a shadow on and off at 18 / 20 m and rd.TorchMega26 moves a torch out of MegaLights
//      while it casts (both as the camera moves, not by the hour). The tests' lines (GetDusk29Lines) count every square light's moves and
//      re-casts (a new proxy, its shadow, visibility or MegaLights flag changed) per frame: none every frame.
//   4. No light switches on at 17:00 or 18:00: a building's lights follow who is awake in it (RDTownGame.cpp's TickTownLights) and the
//      residents come home from 19:00.
//   And: the clutter's instanced pieces (ARDClutter26, ARDSquareLife24) are movable, so the virtual shadow maps cache them as dynamic and
//   draw them again into every page a walker invalidates, every frame the crowd walks; laid and still, they are static. rd.Dusk29Clutter 1
//   gives each such component with no world position offset the cache's Static behaviour once its instance count has held
//   rd.Dusk29ClutterStable seconds (its proxy made again: its pages drawn once more), Auto again the moment its count changes. The look is
//   the same (nothing of it moves).
//   rd.Dusk29 0: everything as before (the variable put back, the clutter's Auto back, the sun turned every step).
//   rd.Dusk29Sun 2 (for measuring only, a change of the look): the low sun turned only every rd.Dusk29SunStep seconds (its shadows step).
//   -RDDusk29=<n>, -RDDusk29Sun=<n> on the command line; -RDPerfHours=<h,...> the cities' squares and streets at those hours
//   (pipeline/perf_mistward.ps1 -Hours 7,11,17,18).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDClutter26.h"
#include "RD/RDSquareLife24.h"
#include "RD/RDSquare24.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RHI.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29h, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDDusk29(TEXT("rd.Dusk29"), 0,
		TEXT("The list of 2026-12-17 (PR 9): the town square at dawn and dusk: 1 the low sun's shadow cache kept steady while it turns (rd.Dusk29Sun) and the still clutter's shadows cached (rd.Dusk29Clutter); 0 everything as before (the default: its gain NOT SHOWN in the editor, PR #282's review; the Shipping package's by-hour measure decides); -RDDusk29=<n> on the command line"));
	TAutoConsoleVariable<int32> CVarRDDusk29Sun(TEXT("rd.Dusk29Sun"), 1,
		TEXT("rd.Dusk29: the low sun (under rd.Dusk29SunLow) turning inside a town's walls: 0 as before; 1 r.Shadow.Virtual.Cache.ForceInvalidateDirectional 1 while it turns (every frame drawn the one way, not two heavy frames a turn; the look unchanged); 2 the sun turned only every rd.Dusk29SunStep s (its shadows step: for measuring only); -RDDusk29Sun=<n> on the command line"));
	TAutoConsoleVariable<float> CVarRDDusk29SunLow(TEXT("rd.Dusk29SunLow"), 30.f,
		TEXT("rd.Dusk29Sun: the sun's height (degrees) under which its rule holds (16 at 07:00 and 17:00, 0 at 18:00, 60 at 11:00; 90: at any height)"));
	TAutoConsoleVariable<float> CVarRDDusk29SunHold(TEXT("rd.Dusk29SunHold"), 2.f,
		TEXT("rd.Dusk29Sun 1: seconds the variable is held after the sun last turned (the clock turns it four times a second; a pause stops it)"));
	TAutoConsoleVariable<float> CVarRDDusk29SunStep(TEXT("rd.Dusk29SunStep"), 1.f,
		TEXT("rd.Dusk29Sun 2: seconds between two turns of the low sun (the day's clock turns it every 0.25 s)"));
	TAutoConsoleVariable<int32> CVarRDDusk29SunWhere(TEXT("rd.Dusk29SunWhere"), 0,
		TEXT("rd.Dusk29Sun: 0 inside a town's walls only; 1 anywhere (the wilds too: for measuring)"));
	TAutoConsoleVariable<int32> CVarRDDusk29Clutter(TEXT("rd.Dusk29Clutter"), 1,
		TEXT("rd.Dusk29: the town clutter's movable instanced pieces with no world position offset cached as static shadow casters once their count has held rd.Dusk29ClutterStable s (Auto again when it changes); 0 the engine's Auto (as before)"));
	TAutoConsoleVariable<float> CVarRDDusk29ClutterStable(TEXT("rd.Dusk29ClutterStable"), 3.f,
		TEXT("rd.Dusk29Clutter: seconds a component's instance count must hold before it is cached as static"));
	TAutoConsoleVariable<int32> CVarRDDusk29Track(TEXT("rd.Dusk29Track"), 0,
		TEXT("rd.Dusk29: the town square's lights tracked every frame for the tests' lines (their moves, re-casts and intensity changes); 1 on (ResetDusk29(true) turns it on too)"));

	const FName RDL29hFireTag(TEXT("F0.18"));          // (the fire basket's flicker tag, RDSection::AddLight; RDTownPlan.cpp's TS_Lamp)
	const TCHAR* RDL29hForceName = TEXT("r.Shadow.Virtual.Cache.ForceInvalidateDirectional");
	enum : uint8 { RDL29hFire = 0, RDL29hTorch = 1, RDL29hOther = 2 };

	bool RDL29hOn() { return CVarRDDusk29.GetValueOnGameThread() != 0; }
	int32 RDL29hSunMode() { return RDL29hOn() ? FMath::Clamp(CVarRDDusk29Sun.GetValueOnGameThread(), 0, 2) : 0; }
	bool RDL29hClutterOn() { return RDL29hOn() && CVarRDDusk29Clutter.GetValueOnGameThread() != 0; }
	const TCHAR* RDL29hKindName(uint8 K) { return K == RDL29hFire ? TEXT("fire") : K == RDL29hTorch ? TEXT("torch") : TEXT("other"); }

	uint8 RDL29hKind(const UPointLightComponent* L)
	{
		if (RDIsTorch26(L)) return RDL29hTorch;
		if (L->ComponentHasTag(RDL29hFireTag) && L->AttenuationRadius >= 2000.f) return RDL29hFire;
		return RDL29hOther;
	}

	/** a component whose material moves its vertices (world position offset): its shadow must follow it, never cached as static */
	bool RDL29hWpo(const UPrimitiveComponent* C)
	{
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
			if (const UMaterialInterface* M = C->GetMaterial(I))
				if (M->IsUsingWorldPositionOffset_Concurrent(GMaxRHIShaderPlatform)) return true;
		return false;
	}

	void RDL29hBehaviour(UInstancedStaticMeshComponent* C, EShadowCacheInvalidationBehavior B)
	{
		if (!C || C->ShadowCacheInvalidationBehavior == B) return;
		C->ShadowCacheInvalidationBehavior = B;
		if (C->IsRegistered()) C->MarkRenderStateDirty();          // (its proxy made again: its pages drawn once under the new behaviour)
	}

	/** the engine's variable set while Want (what it held kept) and put back when not */
	void RDL29hForce(ARDDungeonGenerator& G, bool bWant)
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(RDL29hForceName);
		if (!V) return;
		if (bWant && G.DuskForceWas29 < 0)
		{
			G.DuskForceWas29 = V->GetInt();
			if (G.DuskForceWas29 != 1) V->Set(1, ECVF_SetByCode);
			++G.DuskForceChanges29;
			UE_LOG(LogRDList29h, Log, TEXT("RDDUSK29 the low sun turns (%.1f degrees): %s 1 (was %d)"), G.DuskElev29, RDL29hForceName, G.DuskForceWas29);
		}
		else if (!bWant && G.DuskForceWas29 >= 0)
		{
			if (G.DuskForceWas29 != 1) V->Set(G.DuskForceWas29, ECVF_SetByCode);
			UE_LOG(LogRDList29h, Log, TEXT("RDDUSK29 %s put back to %d (the sun %.1f degrees)"), RDL29hForceName, G.DuskForceWas29, G.DuskElev29);
			G.DuskForceWas29 = -1;
			++G.DuskForceChanges29;
		}
	}

	/** the town's square: its middle and the radius its lights are tracked within (the square's half diagonal and 30 m) */
	bool RDL29hSquare(const ARDSection* S, FVector& C, float& R)
	{
		if (!S || S->TownSquare.Width() <= 0 || S->TownSquare.Height() <= 0) return false;
		const FVector A = S->LocalToWorld(S->TownSquare.Min), B = S->LocalToWorld(S->TownSquare.Max);
		C = (A + B) * 0.5;
		R = (float)FVector::Dist2D(A, B) * 0.5f + 3000.f;
		return true;
	}

	/** the clutter's movable instanced components: found once a second, each cached as static while its count holds */
	void RDL29hTickIsms(ARDDungeonGenerator& G, double Now)
	{
		if (Now - G.DuskIsmScan29 >= 1.0)
		{
			G.DuskIsmScan29 = Now;
			G.DuskIsms29.RemoveAll([](const ARDDungeonGenerator::FDuskIsm29& D) { return !D.C.IsValid(); });
			TArray<AActor*, TInlineAllocator<4>> Owners;
			if (G.Clutter26) Owners.Add(G.Clutter26.Get());
			if (G.SquareLife24) Owners.Add(G.SquareLife24.Get());
			for (AActor* A : Owners)
			{
				TInlineComponentArray<UInstancedStaticMeshComponent*> Cs(A);
				for (UInstancedStaticMeshComponent* C : Cs)
				{
					if (!C || !C->IsRegistered() || C->Mobility != EComponentMobility::Movable) continue;
					if (G.DuskIsms29.ContainsByPredicate([C](const ARDDungeonGenerator::FDuskIsm29& D) { return D.C.Get() == C; })) continue;
					ARDDungeonGenerator::FDuskIsm29 D;
					D.C = C; D.Count = C->GetInstanceCount(); D.Since = Now; D.Was = (uint8)C->ShadowCacheInvalidationBehavior; D.bWpo = RDL29hWpo(C);
					G.DuskIsms29.Add(D);
				}
			}
		}
		const bool bOn = RDL29hClutterOn();
		const double Stable = FMath::Max(0.f, CVarRDDusk29ClutterStable.GetValueOnGameThread());
		for (ARDDungeonGenerator::FDuskIsm29& D : G.DuskIsms29)
		{
			UInstancedStaticMeshComponent* C = D.C.Get();
			if (!C) continue;
			const int32 N = C->GetInstanceCount();
			if (N != D.Count)
			{
				// (laid again or more laid: Auto at once, so the new instances' shadows are drawn)
				D.Count = N; D.Since = Now;
				if (D.bStatic) { RDL29hBehaviour(C, (EShadowCacheInvalidationBehavior)D.Was); D.bStatic = false; }
			}
			const bool bWant = bOn && !D.bWpo && N > 0 && C->CastShadow && C->Mobility == EComponentMobility::Movable
				&& D.Was == (uint8)EShadowCacheInvalidationBehavior::Auto && Now - D.Since >= Stable;
			if (bWant && !D.bStatic) { RDL29hBehaviour(C, EShadowCacheInvalidationBehavior::Static); D.bStatic = true; }
			else if (!bWant && D.bStatic) { RDL29hBehaviour(C, (EShadowCacheInvalidationBehavior)D.Was); D.bStatic = false; }
		}
	}

	/** the square's lights (tests): gathered every 2 s, each compared with its last frame */
	void RDL29hTickLights(ARDDungeonGenerator& G, ARDSection* S, const APawn* P, double Now)
	{
		if (Now - G.DuskLightScan29 >= 2.0)
		{
			G.DuskLightScan29 = Now;
			FVector C = FVector::ZeroVector; float R = 0.f;
			if (!RDL29hSquare(S, C, R))
			{
				if (!P) return;
				C = P->GetActorLocation(); R = 4000.f;
			}
			G.DuskSquare29 = C; G.DuskSquareR29 = R;
			G.DuskLights29.RemoveAll([](const ARDDungeonGenerator::FDuskLight29& D) { return !D.L.IsValid(); });
			TArray<AActor*, TInlineAllocator<4>> Owners;
			if (S) Owners.Add(S);
			if (G.Square24) Owners.Add(G.Square24.Get());
			if (G.SquareLife24) Owners.Add(G.SquareLife24.Get());
			if (G.Clutter26) Owners.Add(G.Clutter26.Get());
			for (AActor* A : Owners)
			{
				TInlineComponentArray<UPointLightComponent*> Ls(A);
				for (UPointLightComponent* L : Ls)
				{
					if (!L || !L->IsRegistered() || FVector::Dist2D(L->GetComponentLocation(), C) > R) continue;
					if (G.DuskLights29.ContainsByPredicate([L](const ARDDungeonGenerator::FDuskLight29& D) { return D.L.Get() == L; })) continue;
					ARDDungeonGenerator::FDuskLight29 D;
					D.L = L; D.Kind = RDL29hKind(L); D.Loc = L->GetComponentLocation(); D.Proxy = L->SceneProxy;
					D.bCast = L->CastShadows; D.bVis = L->IsVisible() && !L->bHiddenInGame; D.bMega = L->bAllowMegaLights; D.Intensity = L->Intensity;
					G.DuskLights29.Add(D);
				}
			}
		}
		for (ARDDungeonGenerator::FDuskLight29& D : G.DuskLights29)
		{
			const UPointLightComponent* L = D.L.Get();
			if (!L) continue;
			const FVector Loc = L->GetComponentLocation();
			const void* Px = L->SceneProxy;
			const bool bCast = L->CastShadows, bVis = L->IsVisible() && !L->bHiddenInGame, bMega = L->bAllowMegaLights;
			if (FVector::DistSquared(Loc, D.Loc) > 0.01) { ++D.Moved; ++D.MovedS; }
			// (a re-cast: its proxy made again (MarkRenderStateDirty: a fresh shadow cache entry), or its shadow, visibility or MegaLights changed)
			if (Px != D.Proxy || bCast != D.bCast || bVis != D.bVis || bMega != D.bMega) { ++D.Recast; ++D.RecastS; }
			if (L->Intensity != D.Intensity) { ++D.Intens; ++D.IntensS; }
			D.Loc = Loc; D.Proxy = Px; D.bCast = bCast; D.bVis = bVis; D.bMega = bMega; D.Intensity = L->Intensity;
		}
	}
}

void ARDDungeonGenerator::TickDusk29(float Dt)
{
	static bool bRDL29hCmd = false;
	if (!bRDL29hCmd)
	{
		bRDL29hCmd = true;
		int32 N = -1;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDDusk29="), N)) { CVarRDDusk29.AsVariable()->Set(FMath::Clamp(N, 0, 1), ECVF_SetByCommandline); UE_LOG(LogRDList29h, Log, TEXT("RDDUSK29 -RDDusk29=%d"), N); }
		N = -1;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDDusk29Sun="), N)) { CVarRDDusk29Sun.AsVariable()->Set(FMath::Clamp(N, 0, 2), ECVF_SetByCommandline); UE_LOG(LogRDList29h, Log, TEXT("RDDUSK29 -RDDusk29Sun=%d"), N); }
	}
	UWorld* W = GetWorld();
	if (!W) return;
	// (the sun and the lights are read once every actor has ticked, as the frame is drawn: -RDPerf sets its held hour back after the day's
	// clock has moved it in the same frame (RDList16.cpp), a turn the renderer never sees)
	if (!DuskTickHandle29.IsValid())
		DuskTickHandle29 = FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(this, [this](UWorld* InW, ELevelTick, float) { if (InW && InW == GetWorld()) PostTickDusk29(); });
	DuskTickFrame29 = GFrameCounter;
	RDL29hTickIsms(*this, W->GetRealTimeSeconds());          // (the clutter's shadows)
}

void ARDDungeonGenerator::PostTickDusk29()
{
	UWorld* W = GetWorld();
	if (!W) return;
	// (not in a town's tick this frame (another level's generator, play out of the town): the variable put back)
	if (DuskTickFrame29 != GFrameCounter) { RDL29hForce(*this, false); return; }
	const double Now = W->GetRealTimeSeconds();
	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	bDuskInWalls29 = P && S && IsInTownWalls(P->GetActorLocation());
	// ---- the sun: each turn counted; the variable held while the low sun turns where the rule holds
	if (DaySun)
	{
		const FQuat Q = DaySun->GetComponentQuat();
		if (bDuskSunSeen29 && Q.AngularDistance(DuskSunQuat29) > 1e-6f) { DuskSunTurnAt29 = Now; ++DuskSunTurnsS29; ++DuskSunTurnsAll29; ++DuskPerfTurns29; }
		DuskSunQuat29 = Q; bDuskSunSeen29 = true;
		DuskElev29 = (float)-DaySun->GetComponentRotation().Pitch;
	}
	const bool bWhere = CVarRDDusk29SunWhere.GetValueOnGameThread() != 0 || bDuskInWalls29;
	const bool bForce = RDL29hSunMode() == 1 && DaySun && DaySun->CastShadows && DaySun->IsVisible() && DaySun->Intensity > 0.f && !W->IsPaused()
		&& DuskElev29 < CVarRDDusk29SunLow.GetValueOnGameThread() && bWhere && Now - DuskSunTurnAt29 < CVarRDDusk29SunHold.GetValueOnGameThread();
	RDL29hForce(*this, bForce);
	++DuskFramesS29; ++DuskFramesAll29; ++DuskPerfFrames29;
	if (DuskForceWas29 >= 0) ++DuskPerfForced29;
	// ---- the square's lights (tests)
	if (bDuskTrack29 || CVarRDDusk29Track.GetValueOnGameThread() != 0) RDL29hTickLights(*this, S, P, Now);
	// ---- the last second's counts
	if (Now - DuskWindow29 >= 1.0)
	{
		DuskWindow29 = Now;
		DuskSunTurnsPub29 = DuskSunTurnsS29; DuskFramesPub29 = DuskFramesS29;
		DuskSunTurnsS29 = 0; DuskFramesS29 = 0;
		for (FDuskLight29& D : DuskLights29) { D.MovedP = D.MovedS; D.RecastP = D.RecastS; D.IntensP = D.IntensS; D.MovedS = D.RecastS = D.IntensS = 0; }
	}
}

bool ARDDungeonGenerator::DuskSunTurn29(const FRotator& Want)
{
	if (!DaySun || RDL29hSunMode() != 2) return true;
	const UWorld* W = GetWorld();
	const double Now = W ? W->GetRealTimeSeconds() : 0.0;
	const float Dot = (float)FVector::DotProduct(DaySun->GetComponentRotation().Vector(), Want.Vector());
	const float Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f)));
	const bool bWhere = CVarRDDusk29SunWhere.GetValueOnGameThread() != 0 || bDuskInWalls29;
	// (a jump of the hour (SetTownHour), a high sun, a sun that casts nothing or outside the walls: turned at once)
	if (Deg > 2.f || !DaySun->CastShadows || -Want.Pitch >= CVarRDDusk29SunLow.GetValueOnGameThread() || !bWhere) { DuskSunStepAt29 = Now; return true; }
	if (Now - DuskSunStepAt29 < FMath::Max(0.f, CVarRDDusk29SunStep.GetValueOnGameThread())) { ++DuskSunHeld29; return false; }
	DuskSunStepAt29 = Now;
	return true;
}

void ARDDungeonGenerator::EndPlayDusk29()
{
	if (DuskTickHandle29.IsValid()) { FWorldDelegates::OnWorldPostActorTick.Remove(DuskTickHandle29); DuskTickHandle29.Reset(); }
	RDL29hForce(*this, false);
	for (FDuskIsm29& D : DuskIsms29)
		if (D.bStatic) { RDL29hBehaviour(D.C.Get(), (EShadowCacheInvalidationBehavior)D.Was); D.bStatic = false; }
	DuskIsms29.Reset(); DuskLights29.Reset();
	bDuskSunSeen29 = false; bDuskTrack29 = false;
}

void ARDDungeonGenerator::ResetDusk29(bool bTrack)
{
	bDuskTrack29 = bTrack;
	const UWorld* W = GetWorld();
	DuskReset29 = W ? W->GetRealTimeSeconds() : 0.0;
	DuskSunTurnsAll29 = 0; DuskSunHeld29 = 0; DuskFramesAll29 = 0; DuskForceChanges29 = 0;
	for (FDuskLight29& D : DuskLights29) D.Moved = D.Recast = D.Intens = 0;
	DuskLightScan29 = -100.0;          // (gathered again on the next frame)
}

TArray<FString> ARDDungeonGenerator::GetDusk29Lines() const
{
	TArray<FString> Out;
	const UWorld* W = GetWorld();
	const double Now = W ? W->GetRealTimeSeconds() : 0.0;
	const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(RDL29hForceName);
	int32 Static = 0, Elig = 0, Wpo = 0;
	for (const FDuskIsm29& D : DuskIsms29)
	{
		if (!D.C.IsValid()) continue;
		if (D.bWpo) { ++Wpo; continue; }
		++Elig;
		if (D.bStatic) ++Static;
	}
	int32 Casting = 0, VisCasting = 0, MovedP = 0, RecastP = 0, IntensP = 0;
	for (const FDuskLight29& D : DuskLights29)
	{
		if (!D.L.IsValid()) continue;
		if (D.bCast) { ++Casting; if (D.bVis) ++VisCasting; }
		MovedP += D.MovedP; RecastP += D.RecastP; IntensP += D.IntensP;
	}
	// "dusk29|<rd.Dusk29>|<sun mode>|<sun low>|<sun step>|<clutter>|<hour>|<sun elevation>|<sun casting>|<sun turns last s>|<sun turns since
	//  reset>|<turns held (mode 2) since reset>|<ForceInvalidateDirectional now>|<held by the rule>|<its changes since reset>|<clutter static>|
	//  <clutter eligible>|<clutter with offset>|<lights>|<casting>|<visible casting>|<moved last s>|<re-cast last s>|<intensity changes last s>|
	//  <frames last s>|<frames since reset>|<seconds since reset>|<in the walls>|<tracking>"
	Out.Add(FString::Printf(TEXT("dusk29|%d|%d|%.1f|%.2f|%d|%.3f|%.2f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.1f|%d|%d"),
		CVarRDDusk29.GetValueOnGameThread(), RDL29hSunMode(), CVarRDDusk29SunLow.GetValueOnGameThread(), CVarRDDusk29SunStep.GetValueOnGameThread(),
		RDL29hClutterOn() ? 1 : 0, TownHour, DuskElev29, DaySun && DaySun->CastShadows ? 1 : 0, DuskSunTurnsPub29, DuskSunTurnsAll29, DuskSunHeld29,
		V ? V->GetInt() : -1, DuskForceWas29 >= 0 ? 1 : 0, DuskForceChanges29, Static, Elig, Wpo, DuskLights29.Num(), Casting, VisCasting, MovedP, RecastP,
		IntensP, DuskFramesPub29, DuskFramesAll29, Now - DuskReset29, bDuskInWalls29 ? 1 : 0, (bDuskTrack29 || CVarRDDusk29Track.GetValueOnGameThread() != 0) ? 1 : 0));
	// "l29|<fire|torch|other>|<x>|<y>|<z>|<distance from her cm>|<casting>|<visible>|<megalights>|<intensity>|<moved since reset>|<re-cast since
	//  reset>|<intensity changes since reset>|<moved last s>|<re-cast last s>|<intensity changes last s>", nearest her first
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = P ? P->GetActorLocation() : DuskSquare29;
	TArray<const FDuskLight29*> Ls;
	for (const FDuskLight29& D : DuskLights29) if (D.L.IsValid()) Ls.Add(&D);
	Ls.Sort([&Her](const FDuskLight29& A, const FDuskLight29& B) { return FVector::DistSquared(A.Loc, Her) < FVector::DistSquared(B.Loc, Her); });
	for (const FDuskLight29* D : Ls)
		Out.Add(FString::Printf(TEXT("l29|%s|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%.1f|%d|%d|%d|%d|%d|%d"), RDL29hKindName(D->Kind), D->Loc.X, D->Loc.Y, D->Loc.Z,
			FVector::Dist(D->Loc, Her), D->bCast ? 1 : 0, D->bVis ? 1 : 0, D->bMega ? 1 : 0, D->Intensity, D->Moved, D->Recast, D->Intens, D->MovedP, D->RecastP, D->IntensP));
	return Out;
}

// ================================================================================================ -RDPerf (RDList16.cpp)
void ARDDungeonGenerator::PerfHours29()
{
	FString Hs;
	if (!FParse::Value(FCommandLine::Get(), TEXT("RDPerfHours="), Hs, false) || Hs.IsEmpty()) return;
	TArray<FString> Parts;
	Hs.ParseIntoArray(Parts, TEXT(","), true);
	TArray<float> Hours;
	for (const FString& Pt : Parts)
	{
		const FString T = Pt.TrimStartAndEnd();
		if (T.IsEmpty() || !T.IsNumeric()) continue;
		const float H = FCString::Atof(*T);
		if (H >= 0.f && H < 24.f) Hours.AddUnique(H);
	}
	if (Hours.Num() == 0) { UE_LOG(LogRDList29h, Warning, TEXT("RDPERF29 -RDPerfHours=%s: no hour read"), *Hs); return; }
	// (each city's square and street at noon stands for its kind: made again at every hour asked, its noon place replayed for an hour no
	// earlier run measured; the homes and the biomes as they were)
	TArray<FPerf16Place> Out;
	for (const FPerf16Place& Pl : Perf16Places)
	{
		if (Pl.Kind != TEXT("square") && Pl.Kind != TEXT("street")) { Out.Add(Pl); continue; }
		if (Pl.Hour != 12.f) continue;
		const FPerf16Place* Noon = Perf16Replay.Find(FString::Printf(TEXT("%s|%s|%.0f"), *Pl.Kind, *Pl.Name, 12.f));
		for (const float H : Hours)
		{
			FPerf16Place Ph = Pl; Ph.Hour = H;
			if (Noon) { Ph.bFixed = true; Ph.At = Noon->At; Ph.Yaw = Noon->Yaw; }
			Out.Add(Ph);
		}
	}
	Perf16Places = MoveTemp(Out);
	UE_LOG(LogRDList29h, Log, TEXT("RDPERF29 -RDPerfHours=%s: %d hours, %d places"), *Hs, Hours.Num(), Perf16Places.Num());
}

bool ARDDungeonGenerator::PerfClock29() const
{
	static const bool bClock = FParse::Param(FCommandLine::Get(), TEXT("RDPerfClock29"));
	return bClock;
}

void ARDDungeonGenerator::PerfDuskBegin29()
{
	DuskPerfFrames29 = 0; DuskPerfTurns29 = 0; DuskPerfForced29 = 0;
}

FString ARDDungeonGenerator::PerfDuskLine29(const FString& Kind, const FString& Name, float Hour) const
{
	int32 Static = 0, Elig = 0;
	for (const FDuskIsm29& D : DuskIsms29) if (D.C.IsValid() && !D.bWpo) { ++Elig; if (D.bStatic) ++Static; }
	return FString::Printf(TEXT("dusk29|%s|%s|%.0f|%d|%d|%d|%.1f|%d|%d|%d|%d|%d/%d"), *Kind, *Name, Hour, CVarRDDusk29.GetValueOnGameThread(), RDL29hSunMode(),
		PerfClock29() ? 1 : 0, DuskElev29, DaySun && DaySun->CastShadows ? 1 : 0, DuskPerfFrames29, DuskPerfTurns29, DuskPerfForced29, Static, Elig);
}
