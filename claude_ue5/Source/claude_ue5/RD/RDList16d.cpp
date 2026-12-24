// The user's list of 2026-11-22 (docs/improvements16.txt; the plan docs/improvements16_plan.md), its sixth phase: the cities' lights,
// people and Heaven's dome by their distance from the camera (four times a second, TickTownLod16):
//   - a town's point lights drawn to 45 m, fading out from 35 m (they were drawn to 90 m), but the street lamps (tagged
//     RDStreetLamp16: Heaven's) kept to 90 m: an avenue is not black beyond 45 m; a light built to cast shadows casts them only within
//     18 m of the camera (20 m to let go: no flicker on the line);
//   - the townsfolk and the town's animals animated at full rate under 15 m, every second frame to 40 m, every fourth to 80 m, every
//     eighth to 110 m, and beyond 110 m not drawn, their logic ticked once a second (their day goes on: never frozen);
//   - Heaven's shield dome drawn only while the camera is outside it.
// rd.TownLod 0 puts everything back as it was (the tests' and the measures' comparison).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDList25b.h"
#include "RD/RDList25c.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList16d, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDTownLod(TEXT("rd.TownLod"), 1, TEXT("The towns' lights, people and dome by distance (1), or all drawn and ticked at full rate as before (0)"));
	const FName RDStreetLampTag16(TEXT("RDStreetLamp16"));
	const FName RDHeavenDomeTag16(TEXT("HeavenDome"));
	const FName RDForgeTaken16(TEXT("RDForgeTaken23"));
	const FName RDForgeBuiltShadow16(TEXT("S1"));
}

FName ARDDungeonGenerator::StreetLampTag16() { return RDStreetLampTag16; }

void ARDDungeonGenerator::SetHidden16(AActor* A, FName Why, bool bHide)
{
	// (one actor hidden by the distance rule ("RDDist16") or an interior ("RDInt16"), or both: the actor hidden while any of them wants it
	// (its held prop and its lantern's light go with it, PR #113's review); shown again only if these rules hid it, never one another
	// system hid)
	if (!IsValid(A)) return;
	static const FName By(TEXT("RDHidBy16"));
	if (bHide) A->Tags.AddUnique(Why); else A->Tags.Remove(Why);
	const bool bWant = A->Tags.Contains(FName(TEXT("RDDist16"))) || A->Tags.Contains(FName(TEXT("RDInt16")));
	if (bWant && !A->IsHidden()) { A->SetActorHiddenInGame(true); A->Tags.AddUnique(By); }
	else if (!bWant && A->Tags.Contains(By))
	{
		// (the list of 2026-12-24: one gone for the night meanwhile stays gone: shown here it stood with every slot faded to nothing)
		const ARDTownsfolk* T = Cast<ARDTownsfolk>(A);
		if (!T || !T->GoneForNight31()) A->SetActorHiddenInGame(false);
		A->Tags.Remove(By);
	}
}

void ARDDungeonGenerator::TickTownLod16(float Dt)
{
	TownLodTimer16 -= Dt;
	if (TownLodTimer16 > 0.f) return;
	TownLodTimer16 = 0.25f;
	const bool bOn = CVarRDTownLod.GetValueOnGameThread() != 0;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	// ---- the town's lights, gathered once per section once it is built (the saved Brokenspire's too: what they were built with is read
	// from them); gathered while a wilderness city was still being built, they missed nearly all its lights (884 dist16's first run)
	if (S && S->IsBuilding()) return;
	const int32 NowLights = S ? S->NumLights : 0;          // (counted by AddLight: no walk of the section's components each tick)
	// (the list of 2026-12-09, PR 3: gathered again when rd.TorchShadow26 changes: the torches' shadows by it, RDList26c.cpp)
	if (S != TownLodFor16.Get() || NowLights != TownLodLightsSeen16 || RDTorchStamp26() != TownLodTorch26)
	{
		TownLodLightsSeen16 = NowLights;
		TownLodTorch26 = RDTorchStamp26();
		// (those changed before are put back first: a light gathered again keeps what it was built with)
		for (FTownLight16& Tl : TownLights16) if (UPointLightComponent* L = Tl.L.Get()) { L->MaxDrawDistance = Tl.Draw0; L->MaxDistanceFadeRange = Tl.Fade0; if (L->CastShadows != Tl.bShadows) L->SetCastShadows(Tl.bShadows); }
		TownLodFor16 = S; TownLights16.Reset(); TownDome16 = nullptr;
		if (S)
		{
			TArray<UPointLightComponent*> Ls; S->GetComponents<UPointLightComponent>(Ls);
			for (UPointLightComponent* L : Ls)
			{
				FTownLight16 Tl; Tl.L = L; Tl.bShadows = L->CastShadows || (RDForgeShadow25On() && L->ComponentHasTag(RDForgeBuiltShadow16)); Tl.bLamp = L->ComponentHasTag(RDStreetLampTag16); Tl.Draw0 = L->MaxDrawDistance; Tl.Fade0 = L->MaxDistanceFadeRange;
				RDTorchGather26(L, Tl.bShadows);          // (the list of 2026-12-09, PR 3: a torch casts by rd.TorchShadow26, within 18 m as the rest)
				TownLights16.Add(Tl);
			}
			TArray<UStaticMeshComponent*> Ms; S->GetComponents<UStaticMeshComponent>(Ms);
			for (UStaticMeshComponent* M : Ms) if (M->ComponentHasTag(RDHeavenDomeTag16)) { TownDome16 = M; break; }
		}
		bTownLodApplied16 = !bOn;          // (applied below)
	}
	if (bOn != bTownLodApplied16)
	{
		for (FTownLight16& Tl : TownLights16)
		{
			UPointLightComponent* L = Tl.L.Get(); if (!L) continue;
			if (bOn && !Tl.bLamp) { L->MaxDrawDistance = 4500.f; L->MaxDistanceFadeRange = 1000.f; }
			else { L->MaxDrawDistance = Tl.Draw0; L->MaxDistanceFadeRange = Tl.Fade0; }
			if (!bOn && L->CastShadows != Tl.bShadows) L->SetCastShadows(Tl.bShadows);
			RDTorchMega26(L, L->CastShadows);
			L->MarkRenderStateDirty();
		}
		bTownLodApplied16 = bOn;
	}
	TownShadowing16 = 0;
	if (bOn)
		for (FTownLight16& Tl : TownLights16)
		{
			UPointLightComponent* L = Tl.L.Get(); if (!L || !Tl.bShadows) continue;
			if (RDThatchFarOwns27(L) || ShimmerOwns29(L)) continue;          // (the list of 2026-12-11, PR 9: a thatched building's light casting to its drawn distance, RDList27i.cpp; the list of 2026-12-17, PR 7: any lit building's, RDList29f.cpp)
			const float D = FVector::Dist(L->GetComponentLocation(), Cam);
			// (the list of 2026-12-07, PR 3: a forge light list 23 takes from shadows (RDList23e.cpp) stays without; one built to cast is known by
			// its S1 tag, gathered while taken or not)
			const bool bWant = D < (L->CastShadows ? 2000.f : 1800.f) && !(RDForgeShadow25On() && L->ComponentHasTag(RDForgeTaken16));
			if (bWant != L->CastShadows) L->SetCastShadows(bWant);
			RDTorchMega26(L, bWant);          // (the list of 2026-12-09, PR 3: a casting torch out of MegaLights by rd.TorchMega26)
			if (bWant) ++TownShadowing16;
		}
	// (the list of 2026-12-11, PR 9: rd.ThatchFar27 over the thatched buildings' lights, after the near rule: RDList27i.cpp)
	ThatchFar27(S, Cam, bOn);
	Shimmer29(S, Cam, bOn);          // (the list of 2026-12-17, PR 7: list 27's rule for every building lit inside, after it: RDList29f.cpp)
	// ---- the people and animals
	auto Band = [&](AActor* A)
	{
		const float D = FVector::Dist(A->GetActorLocation(), Cam);
		const int32 B = !bOn ? 0 : D < 1500.f ? 0 : D < 4000.f ? 1 : D < 8000.f ? 2 : D < 11000.f ? 3 : 4;
		static const float Rate[5] = { 0.f, 1.f / 30.f, 1.f / 15.f, 1.f / 7.5f, 1.f };
		TInlineComponentArray<USkeletalMeshComponent*> Ms(A);
		// (the list of 2026-12-07, PR 3: a body the animation budget drives keeps no interval of its own (the budget slows it), its parts too)
		for (USkeletalMeshComponent* M : Ms)
		{
			const USkeletalMeshComponent* Ld = Cast<USkeletalMeshComponent>(M ? M->LeaderPoseComponent.Get() : nullptr);
			const float Want = M && (RDNpcBudgeted25(M) || RDNpcBudgeted25(Ld)) ? 0.f : Rate[B];
			if (M && !FMath::IsNearlyEqual(M->PrimaryComponentTick.TickInterval, Want)) M->SetComponentTickInterval(Want);
		}
		// (beyond 110 m hidden whole (its held prop and lantern with it); its logic ten times a second: its steps and pushes were written for a
		// frame's time, and a second's tick moved a pen's animal through its fence (PR #113's review))
		SetHidden16(A, TEXT("RDDist16"), B == 4);
		// (the list of 2026-12-07, PR 3: a townsperson's tick is the significance manager's while it drives them (RDList25c.cpp))
		if (!(RDSigFolkOn25() && A->IsA<ARDTownsfolk>())) A->SetActorTickInterval(B == 4 ? 0.1f : 0.f);
		++TownBands16[B];
	};
	for (int32& N : TownBands16) N = 0;
	for (ARDTownsfolk* T : TownPeople) if (IsValid(T)) Band(T);
	for (ARDTownAnimal* A : TownAnimalActors) if (IsValid(A)) Band(A);
	// ---- the dome from outside only
	if (UStaticMeshComponent* Dm = TownDome16.Get(); Dm && S)
	{
		const bool bOutside = !bOn || FVector::Dist(Cam, Dm->GetComponentLocation()) > S->HeavenDomeRadius;
		if (Dm->IsVisible() != bOutside) Dm->SetVisibility(bOutside);
	}
}

FString ARDDungeonGenerator::GetTownLod16() const
{
	// (tests: "<on>|<lights>|<built to shadow>|<shadowing now>|<street lamps>|<people and animals by band: full|half|quarter|eighth|not drawn>|<dome drawn>")
	int32 Sh = 0, La = 0;
	for (const FTownLight16& Tl : TownLights16) { if (Tl.bShadows) ++Sh; if (Tl.bLamp) ++La; }
	const UStaticMeshComponent* Dm = TownDome16.Get();
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), CVarRDTownLod.GetValueOnGameThread(), TownLights16.Num(), Sh, TownShadowing16, La,
		TownBands16[0], TownBands16[1], TownBands16[2], TownBands16[3], TownBands16[4], Dm ? (Dm->IsVisible() ? 1 : 0) : -1);
}

TArray<FString> ARDDungeonGenerator::GetTownLodLines16() const
{
	// (tests: a line a townsperson or animal: "<name>|<distance from the camera cm>|<its body's tick interval>|<drawn>|<x>|<y>")
	TArray<FString> Out;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return Out;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	auto Add = [&](const AActor* A, const USkeletalMeshComponent* M)
	{
		if (!IsValid(A) || !M) return;
		const FVector L = A->GetActorLocation();
		Out.Add(FString::Printf(TEXT("%s|%.0f|%.4f|%d|%.0f|%.0f|%d|%d"), *A->GetName(), FVector::Dist(L, Cam), M->PrimaryComponentTick.TickInterval, M->IsVisible() && !A->IsHidden() ? 1 : 0, L.X, L.Y,
			A->Tags.Contains(FName(TEXT("RDInt16"))) ? 1 : 0, A->PrimaryActorTick.TickInterval > 0.05f ? 1 : 0));
	};
	for (const ARDTownsfolk* T : TownPeople) if (IsValid(T)) Add(T, T->GetBody());
	for (const ARDTownAnimal* A : TownAnimalActors) if (IsValid(A)) Add(A, A->GetBody());
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetTownLightLines16() const
{
	// (tests: a line a town light: "<distance from the camera cm>|<built to shadow>|<casting now>|<street lamp>|<draw distance cm>")
	TArray<FString> Out;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return Out;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	for (const FTownLight16& Tl : TownLights16)
		if (const UPointLightComponent* L = Tl.L.Get())
			Out.Add(FString::Printf(TEXT("%.0f|%d|%d|%d|%.0f"), FVector::Dist(L->GetComponentLocation(), Cam), Tl.bShadows && !L->ComponentHasTag(RDForgeTaken16) ? 1 : 0, L->CastShadows ? 1 : 0, Tl.bLamp ? 1 : 0, L->MaxDrawDistance));
	return Out;
}
