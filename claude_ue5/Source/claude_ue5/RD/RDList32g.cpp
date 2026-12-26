// The user's list of 2026-12-25, PR 8 and 9 (docs/improvements32_plan.md): the two new biomes' own life beside their places (the places are scenery
// kinds: SourceArt/list32/places32.json, 985 places).
//   - The wasteland's tumbleweeds: a few near her, rolling down the wind over the ground, bouncing in the gusts, more in a dust storm; none in a
//     village, a town or water. Bodies without collision: they roll past her.
//   - Its heat haze: the far view wavering near the ground in the hot hours (10 to 17), under a clear or fair sky only: a post material whose
//     strength is eased (HeatHazeMaterial32; none on the generator, none drawn).
//   - A decal laid by the scenery's layout (decal=<name>: footprints, tyre marks): MakeSceneryDecal32, called by RDWildRuin12.cpp.
//   - rd.Waste32 0: neither tumbleweeds nor haze.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "Components/DecalComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList32g, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWaste32(TEXT("rd.Waste32"), 1, TEXT("The wasteland's tumbleweeds and heat haze (1), or neither (0)"));
	TAutoConsoleVariable<float> CVarRDHeatHaze32(TEXT("rd.HeatHaze32"), 1.f, TEXT("How strong the wasteland's heat haze is at its height (1; 0 none)"));
	constexpr int32 RDL32gMaxWeeds = 7;
}

UDecalComponent* ARDDungeonGenerator::MakeSceneryDecal32(AActor* Of, USceneComponent* On, UMaterialInterface* Mat, const FVector& At, float Yaw, float LengthCm, float WidthCm)
{
	if (!Of || !Mat) return nullptr;
	UDecalComponent* D = NewObject<UDecalComponent>(Of);
	D->SetDecalMaterial(Mat);
	D->DecalSize = FVector(60.f, WidthCm * 0.5f, LengthCm * 0.5f);
	D->SetFadeScreenSize(0.004f);
	D->SetupAttachment(On);
	D->RegisterComponent();
	// (its way down is its own X; its picture's top along Yaw)
	D->SetWorldLocationAndRotation(At, FRotationMatrix::MakeFromXZ(FVector(0, 0, -1), FRotator(0.f, Yaw, 0.f).Vector()).Rotator());
	D->ComponentTags.Add(TEXT("RDDecal32"));
	return D;
}

void ARDDungeonGenerator::TickWaste32(float Dt, const FVector& Her)
{
	const bool bOn = CVarRDWaste32.GetValueOnGameThread() != 0 && bWild && Wild.IsValid() && IsWildReady();
	const FVector2D H2(Her.X / 100.0, Her.Y / 100.0);
	if ((WasteLook32 -= Dt) <= 0.f)
	{
		WasteLook32 = 0.5f;
		bInWaste32 = bOn && WildTownIdx < 0 && Wild->BiomeName(Wild->BiomeAt(H2.X, H2.Y)) == TEXT("wasteland");
	}
	// ---- the haze: eased over some seconds as she comes in, the hour climbs or the sky clouds over
	const float Hot = FMath::Clamp(FMath::Min(TownHour - 9.f, 18.f - TownHour), 0.f, 1.f) * FMath::Clamp(1.f - 1.6f * FMath::Max3(SkyFog, SkyRain, 0.f), 0.f, 1.f);
	Haze32 = FMath::FInterpConstantTo(Haze32, bInWaste32 ? Hot * FMath::Max(0.f, CVarRDHeatHaze32.GetValueOnGameThread()) : 0.f, Dt, 0.25f);
	if (Haze32 > 0.001f && HeatHazeMaterial32 && !HazePost32)
	{
		HazePost32 = NewObject<UPostProcessComponent>(this);
		HazePost32->bUnbound = true; HazePost32->SetupAttachment(GetRootComponent()); HazePost32->RegisterComponent();
		HazeMid32 = UMaterialInstanceDynamic::Create(HeatHazeMaterial32, this);
		HazePost32->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, HazeMid32));
	}
	if (HazePost32)
	{
		HazePost32->bEnabled = Haze32 > 0.001f;
		if (HazeMid32) HazeMid32->SetScalarParameterValue(TEXT("Strength"), Haze32);
	}
	// ---- the tumbleweeds
	if (!TumbleweedMesh32) return;
	Weeds32.RemoveAll([](const FWeed32& W) { return !W.Comp.IsValid(); });
	const FVector Wd = FVector(SkyHighWindDir.X, SkyHighWindDir.Y, 0.f).GetSafeNormal(UE_SMALL_NUMBER, FVector(1, 0, 0));
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bDust = WeatherName(Weather) == TEXT("dust");
	const int32 Want = bInWaste32 ? (bDust ? RDL32gMaxWeeds : 4) : 0;
	const float Half = FMath::Max((float)TumbleweedMesh32->GetBoundingBox().GetExtent().Z, 10.f);
	if (Weeds32.Num() < Want && Now >= NextWeed32)
	{
		NextWeed32 = Now + WeedRand32.FRandRange(1.5f, bDust ? 3.f : 8.f);
		const FVector S(-Wd.Y, Wd.X, 0.f);
		const FVector At = Her - Wd * WeedRand32.FRandRange(3500.f, 6500.f) + S * WeedRand32.FRandRange(-3500.f, 3500.f);
		FRDWSample Sm; Wild->Sample(At.X / 100.0, At.Y / 100.0, Sm, false);
		if (Sm.WaterKind == 0)
		{
			FWeed32 W; W.Scale = WeedRand32.FRandRange(0.7f, 1.35f); W.Speed = WeedRand32.FRandRange(230.f, 430.f); W.Phase = WeedRand32.FRandRange(0.f, 10.f); W.Drift = WeedRand32.FRandRange(-0.25f, 0.25f);
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(TumbleweedMesh32); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(GetRootComponent()); C->SetCachedMaxDrawDistance(9000.f); C->bVisibleInRayTracing = false; C->ComponentTags.Add(TEXT("RDWeed32")); C->RegisterComponent();
			W.Comp = C; W.At = FVector(At.X, At.Y, WildGroundZ(At)); W.Spin = FRotator(WeedRand32.FRandRange(0.f, 360.f), WeedRand32.FRandRange(0.f, 360.f), 0.f).Quaternion();
			C->SetWorldTransform(FTransform(W.Spin, W.At + FVector(0, 0, Half * W.Scale), FVector(W.Scale)));
			Weeds32.Add(W);
		}
	}
	for (int32 I = Weeds32.Num() - 1; I >= 0; --I)
	{
		FWeed32& W = Weeds32[I]; UStaticMeshComponent* C = W.Comp.Get();
		const double Far = FVector::DistSquared2D(W.At, Her);
		if (!C || Far > FMath::Square(9500.0) || (Want == 0 && Far > FMath::Square(2500.0)) || !bOn) { if (C) C->DestroyComponent(); Weeds32.RemoveAtSwap(I); continue; }
		// (a gust drives it on and lifts it; between gusts it slows, never quite still)
		const float G = 0.5f + 0.5f * FMath::Sin(Now * 0.55f + W.Phase) * FMath::Sin(Now * 0.21f + W.Phase * 1.7f), V = W.Speed * (0.35f + 1.1f * G) * (bDust ? 1.7f : 1.f);
		const FVector Way = (Wd + FVector(-Wd.Y, Wd.X, 0.f) * (W.Drift + 0.25f * FMath::Sin(Now * 0.4f + W.Phase))).GetSafeNormal();
		const float R = Half * W.Scale;
		W.At += Way * V * Dt;
		const float Gz = WildGroundZ(W.At);
		// (its hops: thrown up by the ground it meets at speed, pulled down again)
		W.Up -= 700.f * Dt; W.Lift = FMath::Max(0.f, W.Lift + W.Up * Dt);
		if (W.Lift <= 0.f) { W.Up = V > W.Speed && WeedRand32.FRand() < 2.5f * Dt ? WeedRand32.FRandRange(120.f, 260.f) : 0.f; }
		W.At.Z = Gz;
		W.Spin = (FQuat(FVector(-Way.Y, Way.X, 0.f), V * Dt / R) * W.Spin).GetNormalized();
		C->SetWorldTransform(FTransform(W.Spin, W.At + FVector(0, 0, R * 0.94f + W.Lift), FVector(W.Scale)));
		W.Gone += V * Dt;
	}
}

FString ARDDungeonGenerator::GetWaste32Line() const
{
	// (tests: "in the wasteland|haze|haze drawn|weeds|each: x y z ground z, cm rolled, lift;...")
	FString S;
	for (const FWeed32& W : Weeds32) S += FString::Printf(TEXT("%s%.0f %.0f %.0f %.0f %.0f %.0f"), S.IsEmpty() ? TEXT("") : TEXT(";"), W.At.X, W.At.Y, W.Comp.IsValid() ? W.Comp->GetComponentLocation().Z : 0.0, WildGroundZ(W.At), W.Gone, W.Lift);
	return FString::Printf(TEXT("%d|%.3f|%d|%d|%s"), bInWaste32 ? 1 : 0, Haze32, HazePost32 && HazePost32->bEnabled ? 1 : 0, Weeds32.Num(), *S);
}