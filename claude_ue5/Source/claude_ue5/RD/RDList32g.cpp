// The user's list of 2026-12-25, PR 8 and 9 (docs/improvements32_plan.md): the two new biomes' own life beside their places (the places are scenery
// kinds: SourceArt/list32/places32.json, 985 places).
//   - The wasteland's tumbleweeds: a few near her, rolling down the wind over the ground, bouncing in the gusts, more in a dust storm; none in a
//     village, a town or water. Bodies without collision: they roll past her.
//   - Its heat haze: the far view wavering near the ground in the hot hours (10 to 17), under a clear or fair sky only: a post material whose
//     strength is eased (HeatHazeMaterial32; none on the generator, none drawn).
//   - A decal laid by the scenery's layout (decal=<name>: footprints, tyre marks): MakeSceneryDecal32, called by RDWildRuin12.cpp.
//   - rd.Waste32 0: neither tumbleweeds nor haze.
//   - The steppes' flying reptiles: two or three circling over the highest ground of the 500 m cell nearest her, by day (rd.Flyers32).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "Components/DecalComponent.h"
#include "Components/PostProcessComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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
	TAutoConsoleVariable<int32> CVarRDFlyers32(TEXT("rd.Flyers32"), 1, TEXT("The dinosaur steppes' flying reptiles over the high ground by day (1), or none (0)"));
	constexpr int32 RDL32gMaxWeeds = 7;
	constexpr double RDL32gFlyCell = 500.0;          // (metres: a group a cell, over the cell's highest ground)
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

void ARDDungeonGenerator::TickFlyers32(float Dt, const FVector& Her)
{
	const bool bOn = CVarRDFlyers32.GetValueOnGameThread() != 0 && bWild && Wild.IsValid() && IsWildReady() && FlyerMesh32 && FlyerGlide32 && DayLight > 0.3f;
	if ((FlyerLook32 -= Dt) <= 0.f)
	{
		FlyerLook32 = 1.f;
		// (the nearest of the cells round her whose highest ground lies in the steppes, within 350 m)
		const FVector2D H2(Her.X / 100.0, Her.Y / 100.0); FIntPoint Best(MAX_int32, 0); FVector2D BestAt = FVector2D::ZeroVector; double BestD = 350.0;
		const FIntPoint C0(FMath::FloorToInt(H2.X / RDL32gFlyCell), FMath::FloorToInt(H2.Y / RDL32gFlyCell));
		if (bOn && WildTownIdx < 0)
			for (int32 Cx = C0.X - 1; Cx <= C0.X + 1; ++Cx)
				for (int32 Cy = C0.Y - 1; Cy <= C0.Y + 1; ++Cy)
				{
					// (its highest ground asked once: 81 heights a second in every land before)
					FVector2D At = FVector2D::ZeroVector; if (FlyTops32.Num() > 2000) FlyTops32.Reset(); const FVector2D* Known = FlyTops32.Find(FIntPoint(Cx, Cy)); if (Known) At = *Known;
					double Top = -1e9; for (int32 K = 0; K < 9 && !Known; ++K)
					{
						const FVector2D Q((Cx + 0.2 + 0.3 * (K % 3)) * RDL32gFlyCell, (Cy + 0.2 + 0.3 * (K / 3)) * RDL32gFlyCell); const double Hq = Wild->Height(Q.X, Q.Y);
						if (Hq > Top) { Top = Hq; At = Q; }
					}
					if (!Known) FlyTops32.Add(FIntPoint(Cx, Cy), At);
					const double Dq = FVector2D::Distance(At, H2);
					if (Dq < BestD && Wild->BiomeName(Wild->BiomeAt(At.X, At.Y)) == TEXT("dinosaur steppes")) { BestD = Dq; Best = FIntPoint(Cx, Cy); BestAt = At; }
				}
		if (Best != FlyerCell32)
		{
			for (FFlyer32& F : Flyers32) if (F.Comp.IsValid()) F.Comp->DestroyComponent();
			Flyers32.Reset(); FlyerCell32 = Best;
			if (Best.X != MAX_int32)
			{
				FRandomStream Rf((int32)FRDWildWorld::Hash(Best.X, Best.Y, Wild->Seed ^ 0x32F1u));
				for (int32 I = 0, N = Rf.RandRange(2, 3); I < N; ++I)
				{
					FFlyer32 F; F.R = Rf.FRandRange(4500.f, 9000.f); F.A = Rf.FRandRange(0.f, 2.f * PI); F.Speed = Rf.FRandRange(950.f, 1300.f); F.Beat = Rf.FRandRange(2.f, 9.f);
					const FVector G(BestAt.X * 100.0 + Rf.FRandRange(-2000.f, 2000.f), BestAt.Y * 100.0 + Rf.FRandRange(-2000.f, 2000.f), 0.0);
					F.C = FVector(G.X, G.Y, Wild->ToZ(Wild->Height(BestAt.X, BestAt.Y)) + Rf.FRandRange(3200.f, 5200.f));
					USkeletalMeshComponent* K = NewObject<USkeletalMeshComponent>(this);
					K->SetSkeletalMesh(FlyerMesh32); K->SetMobility(EComponentMobility::Movable); K->SetCollisionEnabled(ECollisionEnabled::NoCollision); K->SetupAttachment(GetRootComponent()); K->bVisibleInRayTracing = false;
					K->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; K->ComponentTags.Add(TEXT("RDFlyer32")); K->RegisterComponent(); K->PlayAnimation(FlyerGlide32, true);
					F.Comp = K; Flyers32.Add(F);
				}
			}
		}
	}
	for (FFlyer32& F : Flyers32)
	{
		USkeletalMeshComponent* K = F.Comp.Get(); if (!K) continue;
		F.A = FMath::Fmod(F.A + F.Speed * Dt / F.R, 2.f * PI);
		const FVector P = F.C + FVector(FMath::Cos(F.A) * F.R, FMath::Sin(F.A) * F.R, FMath::Sin(F.A * 2.f + F.R) * 350.f);
		// (the mesh faces +X in its component, as the monsters' do after their turn: 985 dinofoes; it leans into its turn)
		K->SetWorldLocationAndRotation(P, FRotator(0.f, FMath::RadiansToDegrees(F.A) + 90.f, 0.f).Quaternion() * FRotator(0.f, 0.f, 16.f).Quaternion() * FRotator(0.f, FlyerYaw32, 0.f).Quaternion());
		if ((F.Beat -= Dt) <= 0.f && FlyerFlap32)
		{
			F.bFlap = !F.bFlap; F.Beat = F.bFlap ? FMath::Max(0.4f, FlyerFlap32->GetPlayLength() * 2.f) : 5.f + 6.f * FMath::Frac(F.A * 3.7f);
			K->PlayAnimation(F.bFlap ? FlyerFlap32 : FlyerGlide32, true);
		}
	}
}

FString ARDDungeonGenerator::GetFlyers32Line() const
{
	FString S;
	for (const FFlyer32& F : Flyers32) if (F.Comp.IsValid()) { const FVector P = F.Comp->GetComponentLocation(); S += FString::Printf(TEXT("%s%.0f %.0f %.0f %.0f %d"), S.IsEmpty() ? TEXT("") : TEXT(";"), P.X, P.Y, P.Z, P.Z - WildGroundZ(P), F.bFlap ? 1 : 0); }
	return S;
}

FString ARDDungeonGenerator::GetWaste32Line() const
{
	// (tests: "in the wasteland|haze|haze drawn|weeds|each: x y z ground z, cm rolled, lift;...")
	FString S;
	for (const FWeed32& W : Weeds32) S += FString::Printf(TEXT("%s%.0f %.0f %.0f %.0f %.0f %.0f"), S.IsEmpty() ? TEXT("") : TEXT(";"), W.At.X, W.At.Y, W.Comp.IsValid() ? W.Comp->GetComponentLocation().Z : 0.0, WildGroundZ(W.At), W.Gone, W.Lift);
	return FString::Printf(TEXT("%d|%.3f|%d|%d|%s"), bInWaste32 ? 1 : 0, Haze32, HazePost32 && HazePost32->bEnabled ? 1 : 0, Weeds32.Num(), *S);
}

// ================================================================================================ a flat piece along the slope
// (a road's 12 m of asphalt or a tar pit set level on its lowest corner's ground lies under the sand on the uphill side: laid on the plane
// that fits the ground within R of its middle, raised by the most the ground stands over that plane (30 cm at most), less its sink; by its own origin, which its kit puts
// on the ground's line, so two pieces made about one origin (the pit and its tar) stay together)
FVector RDLaySlope32(ARDDungeonGenerator* G, UStaticMeshComponent* Pc, const FVector2D& At, float Yaw, float R, float SinkCm)
{
	if (!G || !Pc || !Pc->GetStaticMesh() || R <= 1.f) return FVector::ZeroVector;
	const int32 N = 16; double H0 = 0.0, Sx = 0.0, Sy = 0.0, Sxx = 0.0; TArray<FVector> Ps;
	for (int32 I = 0; I <= N; ++I)
	{
		const double A = I * 2.0 * PI / (N / 2), D = I == N ? 0.0 : I < N / 2 ? R : R * 0.55;
		const FVector P(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.0); const double H = G->WildPartsGroundZ(FVector(At.X + P.X, At.Y + P.Y, 0.0));
		Ps.Add(FVector(P.X, P.Y, H)); H0 += H; Sx += P.X * H; Sy += P.Y * H; Sxx += P.X * P.X;
	}
	H0 /= Ps.Num(); const double Bx = Sx / Sxx, By = Sy / Sxx; double Over = 0.0;
	for (const FVector& P : Ps) Over = FMath::Max(Over, P.Z - (H0 + Bx * P.X + By * P.Y));
	const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, FVector(-Bx, -By, 1.0).GetSafeNormal()) * FRotator(0.f, Yaw, 0.f).Quaternion();
	const double Z = H0 + FMath::Min(Over, 30.0) - SinkCm; Pc->SetWorldLocationAndRotation(FVector(At.X, At.Y, Z), Q);
	return FVector(Bx, By, Z);          // (its rise a cm along X and Y, its middle's height: what is laid on it stands on that)
}
