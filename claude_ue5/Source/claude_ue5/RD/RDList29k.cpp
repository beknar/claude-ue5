// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 12: the peaks alive. "the mountain
// peaks are empty: wind, birds, goats".
//   - In the peaks' biomes (PeaksBiomes29: "mountains and peaks", "mountains"; their share of the world's blend at her place at least
//     PeaksShareIn29, out under 0.6 of it) and near her only, in her view: a cone of PeaksViewHalf29 either side of the camera's way
//     within PeaksReach29 (400 m). Nothing is laid behind her; a thing laid stays while it is within PeaksKeepMore29 more of the cone
//     and goes once it is out of it (then out of her sight).
//   - The ground is read in cells of PeaksCellM29 (50 m), classified on a worker from the world's own functions (FRDWildWorld is pure:
//     the chunks are made on workers too): a ridge (a high point over its 25 m round), a crag (a steep round, rock), a ledge (gentle
//     under its middle with a drop of 6 m or more within 25 m), gentle ground.
//   - Blowing snow off the ridges along the high wind's way: plumes of our own (PeaksSnowPuffMaterial29, a soft disc 978 peaks makes,
//     on camera-facing quads of one instanced component moved each frame here: PeaksPuffsPerPlume29 puffs a plume carried downwind,
//     rising, spreading and growing, faded in and out; PeaksSnowMode29 0 a Niagara system PeaksSnowFx29 instead when one is set), crow
//     flocks circling over the crags (PeaksCrowsFx29: 978 peaks sets NS_Crows_01 when the project has it), the Niagara ones each from a
//     small pool of components; a lone soaring bird (PeaksEagleMesh29: 978 peaks imports eagle29.py's skeletal eagle with its glide and
//     its wingbeats (PeaksEagleFlap29, two beats now and then); a static mesh is moved the same way; none set: no bird, said once in the
//     log) on a circle here; a herd of mountain goats on a ledge
//     (PeaksGoatKind29, the wild animals' kind: the Tripo goat of 915 / 926 fauna) and a pair of wolves (PeaksWolfKind29) on gentle
//     ground, by a hash of the cell; the gusts heard (the sound set PeaksGustSet29, every PeaksGustWait29 s).
//   - The goats and wolves are wild animals (SpawnWildAnimalAt) marked as a herd of their own (HerdId >= 0, HerdIndex -1): the loose
//     animals' cap and 230 m drop leave them alone, a kill is not kept with the game nor waited for; they go with the rest here.
//   - rd.Peaks29 0, out of the peaks, in a town's walls or WildDropAll (DropPeaks29): everything laid taken away, nothing looked at.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "HAL/IConsoleManager.h"
#include "Async/Async.h"
#include <atomic>
DEFINE_LOG_CATEGORY_STATIC(LogRDList29k, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDPeaks29(TEXT("rd.Peaks29"), 1,
		TEXT("The peaks alive (the list of 2026-12-17, PR 12): blowing snow off the ridges, crow flocks, a soaring bird, goats, wolves and gusts in the mountains' biomes, in her view (1), or nothing laid (0)"));

	int32 RDL29kSwitch() { return CVarRDPeaks29.GetValueOnGameThread(); }

	constexpr int32 RDL29kPoolMax = 12;                // (the pool's components at most)
	constexpr int32 RDL29kCellsKept = 900;             // (the classified cells kept at most: about four times her reach's)
	constexpr uint32 RDL29kHerdBase = 0x7E290000u;     // (the peaks' herds' ids: a range of their own, never a scenery place's)
	constexpr float RDL29kTick = 0.5f;

	const FName RDL29kSnow(TEXT("snow")), RDL29kCrows(TEXT("crows")), RDL29kGoat(TEXT("goat")), RDL29kWolf(TEXT("wolf")), RDL29kEagle(TEXT("eagle")), RDL29kGust(TEXT("gust"));

	enum : uint8 { RDL29kRidge = 1, RDL29kCrag = 2, RDL29kLedge = 4, RDL29kGentle = 8 };

	/** the peaks' share of the world's blend in a sample (its first and second biomes' weights, when either is a peaks' biome) */
	float RDL29kShare(const FRDWSample& Q, const TArray<int32>& Set)
	{
		float S = Set.Contains(Q.Biome) ? Q.W1 : 0.f;
		if (Q.Biome2 != Q.Biome && Set.Contains(Q.Biome2)) S += 1.f - Q.W1;
		return S;
	}

	/** a cell's classification, from the world's own functions only (a worker calls it) */
	ARDDungeonGenerator::FRDPeakCell29 RDL29kClassify(const FRDWildWorld& W, FIntPoint Cell, float CellM, const TArray<int32>& Set)
	{
		ARDDungeonGenerator::FRDPeakCell29 Out;
		Out.P = FVector2D((Cell.X + 0.5) * CellM, (Cell.Y + 0.5) * CellM);
		FRDWSample Q; W.Sample(Out.P.X, Out.P.Y, Q, false);
		Out.Share = RDL29kShare(Q, Set);
		Out.H = W.Height(Out.P.X, Out.P.Y);
		Out.Top = Out.H;
		if (Out.Share < 0.3f || Q.WaterKind != 0 || Q.Lava > 0.3f || Q.Road > 0.3f) return Out;
		float Mx = -1e9f, Mn = 1e9f, Sum = 0.f, Near = 0.f;
		for (int32 K = 0; K < 8; ++K)
		{
			const double A = K * PI / 4.0;
			const double Cx = FMath::Cos(A), Sy = FMath::Sin(A);
			const float Hf = W.Height(Out.P.X + Cx * 25.0, Out.P.Y + Sy * 25.0);
			const float Hn = W.Height(Out.P.X + Cx * 5.0, Out.P.Y + Sy * 5.0);
			Mx = FMath::Max(Mx, Hf); Mn = FMath::Min(Mn, Hf); Sum += Hf;
			Near = FMath::Max(Near, FMath::Abs(Hn - Out.H));
		}
		Out.Top = FMath::Max(Out.H, Mx);
		const float Mean = Sum / 8.f;
		uint8 F = 0;
		if (Out.H >= Mx - 0.5f && Out.H - Mean >= 3.f) F |= RDL29kRidge;
		if (Mx - Mn >= 22.f || (Mx - Mn >= 15.f && Q.Rock >= 0.25f)) F |= RDL29kCrag;
		const bool bGentle = Near <= 1.5f;
		if (bGentle && Mn <= Out.H - 6.f) F |= RDL29kLedge;
		else if (bGentle) F |= RDL29kGentle;
		Out.Flags = F;
		return Out;
	}

	/** the angle (degrees) between the view's way on the ground and a point, from the eye */
	float RDL29kAngle(const FVector& Eye, const FVector2D& Fw, const FVector& P)
	{
		FVector2D D(P.X - Eye.X, P.Y - Eye.Y);
		if (!D.Normalize()) return 0.f;
		return (float)FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((double)FVector2D::DotProduct(D, Fw), -1.0, 1.0)));
	}

	/** the camera's eye and its way on the ground (her own way when there is no camera) */
	void RDL29kView(const UObject* Ctx, const FVector& Her, FVector& Eye, FVector2D& Fw, float& Yaw)
	{
		Eye = Her; Yaw = 0.f;
		if (const APlayerCameraManager* Pcm = UGameplayStatics::GetPlayerCameraManager(Ctx, 0)) { Eye = Pcm->GetCameraLocation(); Yaw = Pcm->GetCameraRotation().Yaw; }
		else if (const APawn* P = UGameplayStatics::GetPlayerPawn(Ctx, 0)) Yaw = P->GetActorRotation().Yaw;
		Fw = FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
	}

	/** the peaks' biomes' indexes in the world */
	TArray<int32> RDL29kSet(const FRDWildWorld& W, const TArray<FString>& Names)
	{
		TArray<int32> Set;
		for (const FString& N : Names) if (const int32* I = W.BiomeIndex.Find(N)) Set.AddUnique(*I);
		return Set;
	}

	FString RDL29kPath(const UObject* O) { return O ? O->GetPathName() : FString(TEXT("none")); }
}

/** the cells a worker classifies: asked on the game thread, read back once bDone */
struct FRDPeaksBatch29
{
	TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> W;
	TArray<FIntPoint> Ask;
	TArray<ARDDungeonGenerator::FRDPeakCell29> Out;
	TArray<int32> Set;
	float CellM = 50.f;
	std::atomic<bool> bDone{ false };
};

void ARDDungeonGenerator::DropPeaks29(const TCHAR* Why)
{
	int32 N = 0;
	for (int32 I = 0; I < PeaksFxPool29.Num(); ++I)
	{
		UNiagaraComponent* C = PeaksFxPool29[I];
		if (C && (C->IsActive() || C->IsVisible())) { C->Deactivate(); C->SetVisibility(false); ++N; }
		if (PeaksFxKind29.IsValidIndex(I)) PeaksFxKind29[I] = 0;
	}
	auto Drop = [&N](TArray<TWeakObjectPtr<ARDWildAnimal>>& A)
	{
		for (const TWeakObjectPtr<ARDWildAnimal>& Wp : A) if (ARDWildAnimal* An = Wp.Get(); An && !An->IsDead()) { An->Destroy(); ++N; }          // (a body lies its while, as any kill's)
		A.Reset();
	};
	Drop(PeaksGoats29); Drop(PeaksWolves29);
	PeaksGoatCell29 = PeaksWolfCell29 = FIntPoint(MIN_int32, MIN_int32);
	if (PeaksEagleComp29 && PeaksEagleComp29->IsVisible()) { PeaksEagleComp29->SetVisibility(false); ++N; }
	bPeaksEagleOn29 = false;
	PeaksFlapAt29 = PeaksFlapUntil29 = -1.f;
	N += PeaksPlumes29.Num();
	PeaksPlumes29.Reset();
	if (PeaksPuffIsm29 && PeaksPuffIsm29->GetInstanceCount() > 0) PeaksPuffIsm29->ClearInstances();
	if (PeaksPuffIsm29) PeaksPuffIsm29->SetVisibility(false);
	PeaksPuffInst29 = 0;
	PeaksGustAt29 = -1.f;
	if (bPeaksLive29 || N > 0) UE_LOG(LogRDList29k, Log, TEXT("RDPEAKS29 dropped (%s): %d things"), Why ? Why : TEXT("?"), N);
	bPeaksLive29 = false;
}

namespace
{
	/** the plumes' wind: the high wind's way (unit, in plan) and its speed (m/s) */
	FVector RDL29kWindDir(const FVector2D& Dir)
	{
		const FVector D(Dir.X, Dir.Y, 0.f);
		return D.SizeSquared() > 1e-6 ? D.GetSafeNormal() : FVector(1.f, 0.f, 0.f);
	}
	/** a number in [0, 1) from a plume's draw, a puff and its round */
	float RDL29kPuffRand(uint32 Seed, int32 K, int32 Round, uint32 Salt)
	{
		return (float)(FRDWildWorld::Hash(K * 7919 + Round, (int32)(Seed & 0x7FFFFFFFu), Salt) % 100000u) / 100000.f;
	}
}

FVector ARDDungeonGenerator::PeakPlumeMid29(const FRDPeakPlume29& P) const
{
	const FVector D = RDL29kWindDir(SkyHighWindDir);
	const float Speed = FMath::Max(0.5f, PeaksPuffSpeed29) * FMath::Lerp(0.6f, 1.4f, FMath::Clamp(SkyWind, 0.f, 1.f));
	return P.Base + D * (Speed * FMath::Max(0.5f, PeaksPuffLife29) * 50.f) + FVector(0.f, 0.f, PeaksPuffRise29 * 50.f);
}

void ARDDungeonGenerator::TickPeakPuffs29(float Now)
{
	const int32 N = FMath::Clamp(PeaksPuffsPerPlume29, 2, 40);
	const int32 Want = PeaksPlumes29.Num() * N;
	if (Want == 0)
	{
		if (PeaksPuffIsm29 && PeaksPuffInst29 > 0) { PeaksPuffIsm29->ClearInstances(); PeaksPuffIsm29->SetVisibility(false); PeaksPuffInst29 = 0; }
		return;
	}
	if (!PeaksPuffIsm29)
	{
		UStaticMesh* Quad = PeaksSnowPuffMesh29 ? PeaksSnowPuffMesh29.Get() : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		if (!Quad || !PeaksSnowPuffMaterial29) { PeaksPlumes29.Reset(); return; }
		UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
		if (USceneComponent* Root = GetRootComponent()) Ism->SetupAttachment(Root);
		Ism->SetUsingAbsoluteLocation(true); Ism->SetUsingAbsoluteRotation(true); Ism->SetUsingAbsoluteScale(true);
		Ism->SetStaticMesh(Quad);
		Ism->NumCustomDataFloats = 1;          // (each puff's opacity: the material's PerInstanceCustomData 0)
		Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ism->SetCanEverAffectNavigation(false);
		Ism->SetCastShadow(false);
		Ism->bReceivesDecals = false;
		Ism->ComponentTags.Add(TEXT("rd_peaks29"));
		Ism->ComponentTags.Add(TEXT("rd_peaks29_puffs"));
		Ism->RegisterComponent();
		PeaksPuffMid29 = UMaterialInstanceDynamic::Create(PeaksSnowPuffMaterial29, this);
		if (PeaksPuffMid29) Ism->SetMaterial(0, PeaksPuffMid29.Get()); else Ism->SetMaterial(0, PeaksSnowPuffMaterial29.Get());
		PeaksPuffIsm29 = Ism;
	}
	UInstancedStaticMeshComponent* Ism = PeaksPuffIsm29;
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FVector CamAt = Cam ? Cam->GetCameraLocation() : PeaksPlumes29[0].Base + FVector(0.f, 0.f, 5000.f);
	const FVector D = RDL29kWindDir(SkyHighWindDir), S(-D.Y, D.X, 0.f);
	const float Wind = FMath::Clamp(SkyWind, 0.f, 1.f);
	const float Speed = FMath::Max(0.5f, PeaksPuffSpeed29) * FMath::Lerp(0.6f, 1.4f, Wind) * 100.f;          // (cm/s)
	const float Life = FMath::Max(0.5f, PeaksPuffLife29);
	const float S0 = FMath::Max(0.2f, (float)PeaksPuffSize29.X), S1 = FMath::Max(S0, (float)PeaksPuffSize29.Y);
	const float Strength = FMath::Lerp(0.55f, 1.f, Wind);
	TArray<FTransform> Xf; Xf.Reserve(Want);
	TArray<float> Alpha; Alpha.Reserve(Want);
	for (const FRDPeakPlume29& P : PeaksPlumes29)
	{
		const float Grown = FMath::Clamp((Now - P.Born) / 1.5f, 0.f, 1.f);          // (a new plume fades in)
		for (int32 K = 0; K < N; ++K)
		{
			const float Cycle = (Now - P.Born) / Life + (float)K / (float)N + RDL29kPuffRand(P.Seed, K, 0, 0x51u);
			const int32 Round = FMath::FloorToInt(Cycle);
			const float Tn = Cycle - (float)Round;          // (the puff's age, 0 to 1 of its life)
			const float Along = (RDL29kPuffRand(P.Seed, K, Round, 0xA1u) - 0.5f) * 1600.f;          // (where along the ridge it leaves: 16 m)
			const float Side = RDL29kPuffRand(P.Seed, K, Round, 0xB2u) - 0.5f;
			const float Lift = RDL29kPuffRand(P.Seed, K, Round, 0xC3u);
			const FVector At = P.Base + S * (Along + Side * PeaksPuffSpread29 * 200.f * Tn) + D * (Speed * Life * Tn)
				+ FVector(0.f, 0.f, (PeaksPuffRise29 * (0.6f + 0.8f * Lift) * Tn + 0.3f * FMath::Sin(Now * 1.7f + K)) * 100.f);
			const float Size = FMath::Lerp(S0, S1, FMath::Sqrt(Tn)) * (0.75f + 0.5f * Lift);          // (m: the quad is a metre)
			const FVector ToCam = (CamAt - At).GetSafeNormal();
			const FQuat Face = FRotationMatrix::MakeFromZ(ToCam.IsNearlyZero() ? FVector::UpVector : ToCam).ToQuat();
			const FQuat Spin(ToCam.IsNearlyZero() ? FVector::UpVector : ToCam, (Side * 2.f + Tn * 0.6f) * PI);
			Xf.Add(FTransform(Spin * Face, At, FVector(Size, Size, 1.f)));
			const float In = FMath::Clamp(Tn / 0.15f, 0.f, 1.f), Out = FMath::Clamp((1.f - Tn) / 0.45f, 0.f, 1.f);
			Alpha.Add(In * Out * Strength * Grown);
		}
	}
	if (PeaksPuffInst29 != Want || Ism->GetInstanceCount() != Want)
	{
		Ism->ClearInstances();
		Ism->SetWorldLocation(PeaksPlumes29[0].Base);          // (near the plumes: the instances' float places stay fine 100 km out)
		Ism->AddInstances(Xf, false, true);
		PeaksPuffInst29 = Ism->GetInstanceCount();
	}
	else Ism->BatchUpdateInstancesTransforms(0, Xf, true, false, true);
	for (int32 I = 0; I < Alpha.Num() && I < PeaksPuffInst29; ++I) Ism->SetCustomDataValue(I, 0, Alpha[I], false);
	Ism->UpdateBounds();
	Ism->MarkRenderStateDirty();
	if (!Ism->IsVisible()) Ism->SetVisibility(true);
}

void ARDDungeonGenerator::TickPeaks29(float Dt, const FVector& Her)
{
	UWorld* Wd = GetWorld();
	if (!Wd || !Wild.IsValid()) return;
	const bool bOn = RDL29kSwitch() != 0;
	if (!bOn)
	{
		if (bPeaksLive29 || bPeaksIn29) { DropPeaks29(TEXT("switch 0")); bPeaksIn29 = false; }
		return;
	}
	const FRDWildWorld& W = *Wild;
	if (PeaksWorld29 != (const void*)Wild.Get())
	{
		DropPeaks29(TEXT("a new world"));
		PeaksCells29.Reset(); PeaksBatch29.Reset(); PeaksClassified29 = 0;
		PeaksWorld29 = (const void*)Wild.Get();
	}
	const float Now = Wd->GetTimeSeconds();

	// ---- the bird's glide, each frame (a circle over its high ground, banked into the turn, its height breathing a little)
	if (bPeaksEagleOn29 && PeaksEagleComp29)
	{
		const float R = FMath::Max(10.f, PeaksEagleR29) * 100.f;
		PeaksEagleA29 = FMath::Fmod(PeaksEagleA29 + FMath::Max(1.f, PeaksEagleSpeed29) * 100.f / R * Dt, 2.f * PI);
		const FVector P = PeaksEagleC29 + FVector(FMath::Cos(PeaksEagleA29) * R, FMath::Sin(PeaksEagleA29) * R, FMath::Sin(Now * 0.23f) * 250.f);
		const float TangentYaw = FMath::RadiansToDegrees(PeaksEagleA29) + 90.f;
		PeaksEagleComp29->SetWorldLocationAndRotation(P, FRotator(0.f, TangentYaw + PeaksEagleYaw29, PeaksEagleBank29));
		// (a skeletal bird beats its wings now and then: two beats of PeaksEagleFlap29, then its glide again)
		if (USkeletalMeshComponent* Kc = Cast<USkeletalMeshComponent>(PeaksEagleComp29.Get()); Kc && PeaksEagleFlap29)
		{
			const float FlapLo = FMath::Max(1.f, (float)PeaksFlapWait29.X), FlapHi = FMath::Max(FlapLo, (float)PeaksFlapWait29.Y);
			if (PeaksFlapUntil29 > 0.f && Now >= PeaksFlapUntil29)
			{
				PeaksFlapUntil29 = -1.f;
				if (PeaksEagleAnim29) Kc->PlayAnimation(PeaksEagleAnim29, true);
				PeaksFlapAt29 = Now + FMath::FRandRange(FlapLo, FlapHi);
			}
			else if (PeaksFlapUntil29 < 0.f && (PeaksFlapAt29 < 0.f || PeaksFlapAt29 > Now + FlapHi)) PeaksFlapAt29 = Now + FMath::FRandRange(FlapLo * 0.3f, FlapHi);
			else if (PeaksFlapUntil29 < 0.f && Now >= PeaksFlapAt29)
			{
				Kc->PlayAnimation(PeaksEagleFlap29, true);
				const UAnimSequenceBase* Flap = Cast<UAnimSequenceBase>(PeaksEagleFlap29.Get());
				PeaksFlapUntil29 = Now + 2.f * FMath::Max(0.3f, Flap ? Flap->GetPlayLength() : 0.8f);
			}
		}
	}
	TickPeakPuffs29(Now);

	PeaksClock29 -= Dt;
	if (PeaksClock29 > 0.f) return;
	PeaksClock29 = RDL29kTick;

	// ---- in the peaks? (their share at her place; out under 0.6 of the share that brings them, in no town's walls)
	const TArray<int32> Set = RDL29kSet(W, PeaksBiomes29);
	{
		FRDWSample Q; W.Sample(Her.X / 100.0, Her.Y / 100.0, Q, false);
		PeaksShare29 = RDL29kShare(Q, Set);
		PeaksBiomeAt29 = W.BiomeName(Q.Biome);
	}
	const bool bInWalls = IsInTownWalls(Her) || IsInLoadedTown(Her);
	const bool bWasIn = bPeaksIn29;
	bPeaksIn29 = !bInWalls && Set.Num() > 0 && PeaksShare29 >= (bWasIn ? PeaksShareIn29 * 0.6f : PeaksShareIn29);
	if (!bPeaksIn29)
	{
		if (bWasIn || bPeaksLive29) DropPeaks29(bInWalls ? TEXT("a town") : TEXT("out of the peaks"));
		return;
	}
	if (!bWasIn) UE_LOG(LogRDList29k, Log, TEXT("RDPEAKS29 in the peaks (%s, share %.2f)"), *PeaksBiomeAt29, PeaksShare29);

	FVector Eye; FVector2D Fw; float ViewYaw = 0.f;
	RDL29kView(this, Her, Eye, Fw, ViewYaw);
	const double Reach = FMath::Clamp((double)PeaksReach29, 50.0, 1000.0);
	const float Half = FMath::Clamp(PeaksViewHalf29, 10.f, 90.f), KeepHalf = FMath::Min(Half + FMath::Max(0.f, PeaksKeepMore29), 180.f);
	const float CellM = FMath::Clamp(PeaksCellM29, 20.f, 200.f);
	const FVector2D H2(Her.X / 100.0, Her.Y / 100.0);
	auto CellOf = [CellM](const FVector2D& Pm) { return FIntPoint(FMath::FloorToInt(Pm.X / CellM), FMath::FloorToInt(Pm.Y / CellM)); };
	auto CellW = [&](const FRDPeakCell29& C, float Up) { return FVector(C.P.X * 100.0, C.P.Y * 100.0, W.ToZ(C.H) + Up); };

	// ---- the cells: a finished batch taken in, far ones forgotten, the missing ones within the reach asked (in her view first)
	if (PeaksBatch29.IsValid() && PeaksBatch29->bDone.load())
	{
		if (PeaksBatch29->W.Get() == Wild.Get())
			for (int32 I = 0; I < PeaksBatch29->Ask.Num() && I < PeaksBatch29->Out.Num(); ++I) { PeaksCells29.Add(PeaksBatch29->Ask[I], PeaksBatch29->Out[I]); ++PeaksClassified29; }
		PeaksBatch29.Reset();
	}
	if (PeaksCells29.Num() > RDL29kCellsKept)
		for (auto It = PeaksCells29.CreateIterator(); It; ++It) if (FVector2D::Distance(It->Value.P, H2) > Reach * 1.6) It.RemoveCurrent();
	if (!PeaksBatch29.IsValid())
	{
		const FIntPoint C0 = CellOf(H2);
		const int32 Rn = FMath::CeilToInt(Reach / CellM) + 1;
		TArray<TPair<double, FIntPoint>> Miss;
		for (int32 Y = -Rn; Y <= Rn; ++Y) for (int32 X = -Rn; X <= Rn; ++X)
		{
			const FIntPoint Ce(C0.X + X, C0.Y + Y);
			if (PeaksCells29.Contains(Ce)) continue;
			const FVector2D Pm((Ce.X + 0.5) * CellM, (Ce.Y + 0.5) * CellM);
			const double D = FVector2D::Distance(Pm, H2);
			if (D > Reach + CellM) continue;
			const float Ang = RDL29kAngle(Eye, Fw, FVector(Pm.X * 100.0, Pm.Y * 100.0, Eye.Z));
			Miss.Add(TPair<double, FIntPoint>(D + (Ang <= KeepHalf ? 0.0 : 10000.0), Ce));
		}
		if (Miss.Num() > 0)
		{
			Miss.Sort([](const TPair<double, FIntPoint>& A, const TPair<double, FIntPoint>& B) { return A.Key < B.Key; });
			TSharedPtr<FRDPeaksBatch29, ESPMode::ThreadSafe> B = MakeShared<FRDPeaksBatch29, ESPMode::ThreadSafe>();
			B->W = Wild; B->Set = Set; B->CellM = CellM;
			for (int32 I = 0; I < Miss.Num() && I < FMath::Clamp(PeaksCellBatch29, 4, 512); ++I) B->Ask.Add(Miss[I].Value);
			PeaksBatch29 = B;
			AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [B]()
			{
				B->Out.Reserve(B->Ask.Num());
				for (const FIntPoint& Ce : B->Ask) B->Out.Add(RDL29kClassify(*B->W, Ce, B->CellM, B->Set));
				B->bDone.store(true);
			});
		}
	}

	// ---- the candidates in her view (the cells within the reach, the cone, not behind her)
	struct FRDL29kCand { FIntPoint Cell; double D = 0.0; float Ang = 0.f; const FRDPeakCell29* C = nullptr; };
	TArray<FRDL29kCand> Ridges, Crags, Ledges, Gentles, Highs;
	for (const TPair<FIntPoint, FRDPeakCell29>& Kv : PeaksCells29)
	{
		const FRDPeakCell29& C = Kv.Value;
		if (C.Flags == 0 || C.Share < PeaksShareIn29 * 0.6f) continue;
		const double D = FVector2D::Distance(C.P, H2);
		if (D > Reach) continue;
		const FVector Pw = CellW(C, 0.f);
		const float Ang = RDL29kAngle(Eye, Fw, Pw);
		if (Ang > Half) continue;
		if (IsInTownWalls(Pw)) continue;
		const FRDL29kCand Cd{ Kv.Key, D, Ang, &C };
		if (C.Flags & RDL29kRidge) Ridges.Add(Cd);
		if (C.Flags & RDL29kCrag) Crags.Add(Cd);
		if (C.Flags & RDL29kLedge) Ledges.Add(Cd);
		if (C.Flags & RDL29kGentle) Gentles.Add(Cd);
		if (C.Flags & (RDL29kRidge | RDL29kCrag)) Highs.Add(Cd);
	}
	PeaksCand29.Reset();
	PeaksCand29.Add(RDL29kSnow, Ridges.Num()); PeaksCand29.Add(RDL29kCrows, Crags.Num()); PeaksCand29.Add(RDL29kGoat, Ledges.Num()); PeaksCand29.Add(RDL29kWolf, Gentles.Num()); PeaksCand29.Add(RDL29kEagle, Highs.Num());
	auto ByD = [](const FRDL29kCand& A, const FRDL29kCand& B) { return A.D < B.D; };
	Ridges.Sort(ByD); Crags.Sort(ByD); Ledges.Sort(ByD); Gentles.Sort(ByD);
	Highs.Sort([](const FRDL29kCand& A, const FRDL29kCand& B) { return A.C->Top > B.C->Top; });
	// (a thing laid stays while it is within the wider cone and the reach (a tenth more), then goes: it is out of her sight by then)
	auto Kept = [&](const FVector& P) { return FVector::Dist2D(P, Her) <= Reach * 110.0 && RDL29kAngle(Eye, Fw, P) <= KeepHalf; };

	// ---- the effects: the snow off the ridges, the flocks over the crags (from the pool)
	{
		// (the snow: a Niagara system (PeaksSnowMode29 2, or 0 with one set) or the plumes of our own (1, or 0 with none set))
		const bool bSnowFx = PeaksSnowFx29 && (PeaksSnowMode29 == 2 || PeaksSnowMode29 == 0);
		const bool bSnowPuffs = !bSnowFx && PeaksSnowMode29 != 2 && PeaksSnowPuffMaterial29;
		const int32 SnowMax = bSnowFx ? FMath::Clamp(PeaksSnowMax29, 0, RDL29kPoolMax) : 0;
		const int32 PlumeMax = bSnowPuffs ? FMath::Clamp(PeaksSnowMax29, 0, 8) : 0;
		const int32 CrowMax = PeaksCrowsFx29 ? FMath::Clamp(PeaksCrowsMax29, 0, RDL29kPoolMax - SnowMax) : 0;
		const bool bBirds = DayLight > 0.3f;          // (the crows roost at night)
		while (PeaksFxCell29.Num() < PeaksFxPool29.Num()) PeaksFxCell29.Add(FIntPoint(MIN_int32, MIN_int32));
		while (PeaksFxKind29.Num() < PeaksFxPool29.Num()) PeaksFxKind29.Add(0);
		int32 Live[3] = { 0, 0, 0 };
		for (int32 I = 0; I < PeaksFxPool29.Num(); ++I)
		{
			UNiagaraComponent* C = PeaksFxPool29[I];
			const uint8 Kd = PeaksFxKind29[I];
			if (!C || Kd == 0) continue;
			const bool bStay = Kd == 1 ? (Live[1] < SnowMax && Kept(C->GetComponentLocation())) : (bBirds && Live[2] < CrowMax && Kept(C->GetComponentLocation() - FVector(0, 0, PeaksCrowsUp29 * 100.f)));
			if (bStay) { ++Live[Kd]; continue; }
			C->Deactivate(); C->SetVisibility(false); PeaksFxKind29[I] = 0; PeaksFxCell29[I] = FIntPoint(MIN_int32, MIN_int32);
		}
		{
			// (a plume stays while its middle is kept, as a laid thing: then out of her sight)
			int32 Plumes = 0;
			for (int32 I = PeaksPlumes29.Num() - 1; I >= 0; --I)
			{
				if (Plumes < PlumeMax && Kept(PeakPlumeMid29(PeaksPlumes29[I]))) { ++Plumes; continue; }
				PeaksPlumes29.RemoveAt(I);
			}
		}
		auto Taken = [&](const FIntPoint& Ce)
		{
			for (int32 I = 0; I < PeaksFxCell29.Num(); ++I) if (PeaksFxKind29[I] != 0 && PeaksFxCell29[I] == Ce) return true;
			for (const FRDPeakPlume29& Pl : PeaksPlumes29) if (Pl.Cell == Ce) return true;
			return false;
		};
		auto Lay = [&](uint8 Kd, UNiagaraSystem* Sys, const FRDL29kCand& Cd, const FVector& At, float Yaw, float Scale)
		{
			int32 Slot = INDEX_NONE;
			for (int32 I = 0; I < PeaksFxPool29.Num(); ++I) if (PeaksFxKind29[I] == 0 && PeaksFxPool29[I]) { Slot = I; break; }
			if (Slot == INDEX_NONE)
			{
				if (PeaksFxPool29.Num() >= RDL29kPoolMax) return false;
				UNiagaraComponent* Nc = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
				if (USceneComponent* Root = GetRootComponent()) Nc->SetupAttachment(Root);
				Nc->SetUsingAbsoluteLocation(true); Nc->SetUsingAbsoluteRotation(true); Nc->SetUsingAbsoluteScale(true);
				Nc->SetAutoActivate(false);
				Nc->ComponentTags.Add(TEXT("rd_peaks29"));
				Nc->RegisterComponent();
				Slot = PeaksFxPool29.Add(Nc); PeaksFxCell29.Add(FIntPoint(MIN_int32, MIN_int32)); PeaksFxKind29.Add(0);
			}
			UNiagaraComponent* C = PeaksFxPool29[Slot];
			if (C->GetAsset() != Sys) C->SetAsset(Sys);
			C->SetWorldLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
			C->SetWorldScale3D(FVector(Scale));
			C->SetVisibility(true); C->Activate(true);
			PeaksFxKind29[Slot] = Kd; PeaksFxCell29[Slot] = Cd.Cell;
			++PeaksMade29.FindOrAdd(Kd == 1 ? RDL29kSnow : RDL29kCrows);
			++Live[Kd];
			return true;
		};
		const float WindYaw = FMath::RadiansToDegrees(FMath::Atan2(SkyHighWindDir.Y, SkyHighWindDir.X));
		for (const FRDL29kCand& Cd : Ridges)
		{
			if (bSnowFx ? Live[1] >= SnowMax : PeaksPlumes29.Num() >= PlumeMax) break;
			if (Cd.D < PeaksSnowMinM29 || Taken(Cd.Cell)) continue;
			if (bSnowFx) { Lay(1, PeaksSnowFx29, Cd, CellW(*Cd.C, 80.f), WindYaw, FMath::Max(0.05f, PeaksSnowScale29) * FMath::Lerp(0.7f, 1.3f, FMath::Clamp(SkyWind, 0.f, 1.f))); continue; }
			FRDPeakPlume29 Pl;
			Pl.Cell = Cd.Cell; Pl.Base = CellW(*Cd.C, 120.f); Pl.Born = Now;
			Pl.Seed = FRDWildWorld::Hash(Cd.Cell.X, Cd.Cell.Y, W.Seed ^ 0x5A0Fu);
			PeaksPlumes29.Add(Pl);
			++PeaksMade29.FindOrAdd(RDL29kSnow);
		}
		if (PeaksPuffMid29) PeaksPuffMid29->SetScalarParameterValue(TEXT("Light"), FMath::Lerp(0.12f, 1.f, FMath::Clamp(DayLight, 0.f, 1.f)));
		TArray<FVector, TInlineAllocator<4>> FlockAt;
		for (int32 I = 0; I < PeaksFxPool29.Num(); ++I) if (PeaksFxKind29[I] == 2 && PeaksFxPool29[I]) FlockAt.Add(PeaksFxPool29[I]->GetComponentLocation());
		for (const FRDL29kCand& Cd : (Crags.Num() > 0 ? Crags : Ridges))
		{
			if (!bBirds || Live[2] >= CrowMax) break;
			if (Cd.D < PeaksCrowsMinM29 || Taken(Cd.Cell)) continue;
			const FVector At(Cd.C->P.X * 100.0, Cd.C->P.Y * 100.0, W.ToZ(Cd.C->Top) + PeaksCrowsUp29 * 100.f);
			bool bNear = false;
			for (const FVector& F : FlockAt) if (FVector::Dist2D(F, At) < 12000.f) { bNear = true; break; }          // (two flocks 120 m apart at least)
			if (bNear) continue;
			if (Lay(2, PeaksCrowsFx29, Cd, At, (float)(FRDWildWorld::Hash(Cd.Cell.X, Cd.Cell.Y, W.Seed ^ 0xC0u) % 360u), FMath::Max(0.05f, PeaksCrowsScale29))) FlockAt.Add(At);
		}
	}

	// ---- the goats on a ledge, the wolves on gentle ground: one herd and one pack at a time, by a hash of the cell
	auto Alive = [](TArray<TWeakObjectPtr<ARDWildAnimal>>& A) { A.RemoveAll([](const TWeakObjectPtr<ARDWildAnimal>& Wp) { return !Wp.IsValid(); }); int32 N = 0; for (const TWeakObjectPtr<ARDWildAnimal>& Wp : A) if (!Wp->IsDead()) ++N; return N; };
	auto Herd = [&](TArray<TWeakObjectPtr<ARDWildAnimal>>& A, FIntPoint& HerdCell, FVector& HerdAt, FName Kind, FName Tag, const TArray<FRDL29kCand>& Cands, float Chance, int32 NMin, int32 NMax, float MinM, uint32 Salt)
	{
		Alive(A);          // (the gone ones taken out)
		if (A.Num() > 0)
		{
			// (the herd goes once its place is out of the wider cone or the reach, and none of it is in the cone: out of her sight. PR #296's
			// review: a herd she killed counted as none alive and another was laid at once on the next ledge in her view: the dead hold it
			// too while they lie where she sees them; and a struck one fleeing past her side was taken away as she turned after it: a living
			// one fleeing or within 60 m of her keeps it, whatever the angle)
			bool bSeen = Kept(HerdAt);
			for (const TWeakObjectPtr<ARDWildAnimal>& Wp : A)
			{
				const FVector P = Wp->GetActorLocation();
				if (Kept(P) || (!Wp->IsDead() && (Wp->GetState() == 3 || FVector::Dist2D(P, Her) < 6000.0))) { bSeen = true; break; }
			}
			if (bSeen) return;
			for (const TWeakObjectPtr<ARDWildAnimal>& Wp : A) Wp->Destroy();
			A.Reset(); HerdCell = FIntPoint(MIN_int32, MIN_int32);
		}
		if (Kind.IsNone()) return;
		for (const FRDL29kCand& Cd : Cands)
		{
			if (Cd.D < FMath::Max((double)MinM, (double)PeaksHerdM29.X) || Cd.D > (double)PeaksHerdM29.Y || Cd.Cell == HerdCell) continue;
			if (FRDWildWorld::Rand01(Cd.Cell.X, Cd.Cell.Y, W.Seed ^ Salt) >= Chance) continue;
			FRandomStream Rs((int32)FRDWildWorld::Hash(Cd.Cell.X, Cd.Cell.Y, W.Seed ^ Salt ^ 0x5EEDu));
			const int32 Count = Rs.RandRange(NMin, NMax);
			const uint32 Id = RDL29kHerdBase + ((uint32)(++PeaksHerdN29) & 0xFFFFu);
			int32 Made = 0;
			for (int32 I = 0; I < Count; ++I)
			{
				const float A0 = Rs.FRandRange(0.f, 2.f * PI), D0 = Rs.FRandRange(150.f, 800.f);
				FVector Q(Cd.C->P.X * 100.0 + FMath::Cos(A0) * D0, Cd.C->P.Y * 100.0 + FMath::Sin(A0) * D0, 0.f);
				FRDWSample Sq; W.Sample(Q.X / 100.0, Q.Y / 100.0, Sq, false);
				if (Sq.WaterKind != 0) continue;
				Q.Z = WildGroundZ(Q);
				if (ARDWildAnimal* An = SpawnWildAnimalAt(Kind, Q))
				{
					An->HerdId = (int32)Id; An->HerdIndex = -1;          // (their own herd: not the loose animals' cap nor drop, a kill kept with nothing)
					A.Add(An); ++Made;
				}
			}
			if (Made == 0)
			{
				if (!bPeaksKindSaid29) UE_LOG(LogRDList29k, Warning, TEXT("RDPEAKS29 no %s laid: the wild animals' kind %s is not among WildFauna with a mesh"), *Tag.ToString(), *Kind.ToString());
				bPeaksKindSaid29 = true;
				return;
			}
			HerdCell = Cd.Cell; HerdAt = FVector(Cd.C->P.X * 100.0, Cd.C->P.Y * 100.0, W.ToZ(Cd.C->H));
			PeaksMade29.FindOrAdd(Tag) += Made;
			UE_LOG(LogRDList29k, Log, TEXT("RDPEAKS29 %d %s at (%.0f, %.0f) m, %.0f m off, %.0f deg from her view"), Made, *Tag.ToString(), Cd.C->P.X, Cd.C->P.Y, Cd.D, Cd.Ang);
			return;
		}
	};
	Herd(PeaksGoats29, PeaksGoatCell29, PeaksGoatAt29, PeaksGoatKind29, RDL29kGoat, Ledges, PeaksGoatChance29, 3, 5, 50.f, 0x60A7u);
	Herd(PeaksWolves29, PeaksWolfCell29, PeaksWolfAt29, PeaksWolfKind29, RDL29kWolf, Gentles, PeaksWolfChance29, 2, 2, 90.f, 0x3017u);

	// ---- the soaring bird: over the highest ground in her view, gone once its circle is out of the wider cone
	if (bPeaksEagleOn29 && !Kept(PeaksEagleC29 - FVector(0, 0, PeaksEagleUp29 * 100.f)))
	{
		bPeaksEagleOn29 = false;
		if (PeaksEagleComp29) PeaksEagleComp29->SetVisibility(false);
	}
	if (!bPeaksEagleOn29 && DayLight > 0.3f)
	{
		if (!PeaksEagleMesh29)
		{
			if (!bPeaksEagleSaid29) UE_LOG(LogRDList29k, Warning, TEXT("RDPEAKS29 no soaring bird: PeaksEagleMesh29 is not set (978 peaks found none)"));
			bPeaksEagleSaid29 = true;
		}
		else
		{
			for (const FRDL29kCand& Cd : Highs)
			{
				if (Cd.D < 80.0) continue;
				if (!PeaksEagleComp29)
				{
					USceneComponent* Nc = nullptr;
					if (UStaticMesh* Sm = Cast<UStaticMesh>(PeaksEagleMesh29.Get()))
					{
						UStaticMeshComponent* Mc = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
						Mc->SetStaticMesh(Sm); Nc = Mc;
					}
					else if (USkeletalMesh* Km = Cast<USkeletalMesh>(PeaksEagleMesh29.Get()))
					{
						USkeletalMeshComponent* Kc = NewObject<USkeletalMeshComponent>(this, NAME_None, RF_Transient);
						Kc->SetSkeletalMeshAsset(Km); Nc = Kc;
					}
					if (!Nc)
					{
						if (!bPeaksEagleSaid29) UE_LOG(LogRDList29k, Warning, TEXT("RDPEAKS29 no soaring bird: %s is neither a static nor a skeletal mesh"), *RDL29kPath(PeaksEagleMesh29));
						bPeaksEagleSaid29 = true;
						break;
					}
					if (USceneComponent* Root = GetRootComponent()) Nc->SetupAttachment(Root);
					Nc->SetUsingAbsoluteLocation(true); Nc->SetUsingAbsoluteRotation(true); Nc->SetUsingAbsoluteScale(true);
					if (UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(Nc)) { Pc->SetCollisionEnabled(ECollisionEnabled::NoCollision); Pc->SetCastShadow(false); }
					Nc->ComponentTags.Add(TEXT("rd_peaks29"));
					Nc->RegisterComponent();
					PeaksEagleComp29 = Nc;
					if (USkeletalMeshComponent* Kc = Cast<USkeletalMeshComponent>(Nc); Kc && PeaksEagleAnim29) Kc->PlayAnimation(PeaksEagleAnim29, true);
				}
				PeaksEagleR29 = FMath::Max(15.f, PeaksEagleRadius29);
				PeaksEagleC29 = FVector(Cd.C->P.X * 100.0, Cd.C->P.Y * 100.0, W.ToZ(Cd.C->Top) + PeaksEagleUp29 * 100.f);
				PeaksEagleA29 = (float)(FRDWildWorld::Hash(Cd.Cell.X, Cd.Cell.Y, W.Seed ^ 0xEA61u) % 628u) / 100.f;
				PeaksEagleComp29->SetWorldScale3D(FVector(FMath::Max(0.05f, PeaksEagleScale29)));
				PeaksEagleComp29->SetVisibility(true);
				PeaksFlapAt29 = -1.f;
				if (PeaksFlapUntil29 > 0.f)
				{
					PeaksFlapUntil29 = -1.f;
					if (USkeletalMeshComponent* Kc = Cast<USkeletalMeshComponent>(PeaksEagleComp29.Get()); Kc && PeaksEagleAnim29) Kc->PlayAnimation(PeaksEagleAnim29, true);
				}
				bPeaksEagleOn29 = true;
				++PeaksMade29.FindOrAdd(RDL29kEagle);
				UE_LOG(LogRDList29k, Log, TEXT("RDPEAKS29 a soaring bird over (%.0f, %.0f) m, %.0f m off"), Cd.C->P.X, Cd.C->P.Y, Cd.D);
				break;
			}
		}
	}
	else if (bPeaksEagleOn29 && DayLight <= 0.3f) { bPeaksEagleOn29 = false; if (PeaksEagleComp29) PeaksEagleComp29->SetVisibility(false); }

	// ---- the gusts heard (from up the wind, a little over her)
	{
		const float Lo = FMath::Max(1.f, (float)PeaksGustWait29.X), Hi = FMath::Max(Lo, (float)PeaksGustWait29.Y);
		if (PeaksGustAt29 < 0.f || PeaksGustAt29 > Now + Hi) PeaksGustAt29 = Now + FMath::FRandRange(Lo * 0.3f, Hi);
		else if (Now >= PeaksGustAt29)
		{
			PeaksGustAt29 = Now + FMath::FRandRange(Lo, Hi);
			const FVector From = Her - FVector(SkyHighWindDir.X, SkyHighWindDir.Y, 0.f) * 1500.f + FVector(0, 0, 300.f);
			if (PlaySoundAt(PeaksGustSet29, From, PeaksGustVolume29 * FMath::Lerp(0.6f, 1.2f, FMath::Clamp(SkyWind, 0.f, 1.f)))) { ++PeaksGusts29; ++PeaksMade29.FindOrAdd(RDL29kGust); }
			else if (!bPeaksGustSaid29) { UE_LOG(LogRDList29k, Warning, TEXT("RDPEAKS29 no gust heard: the sound set %s is not among Sounds (978 peaks)"), *PeaksGustSet29.ToString()); bPeaksGustSaid29 = true; }
		}
	}
	bPeaksLive29 = true;
}

TArray<FString> ARDDungeonGenerator::GetPeaks29Lines() const
{
	TArray<FString> L;
	L.Add(FString::Printf(TEXT("switch|%d|%d|%.3f|%s"), RDL29kSwitch(), bPeaksIn29 ? 1 : 0, PeaksShare29, *PeaksBiomeAt29));
	const FRDSoundSet* Gs = Sounds.Find(PeaksGustSet29);
	auto Kind = [this](FName K) { for (const FRDWildFauna& F : WildFauna) if (F.Name == K) return F.Mesh ? 1 : 0; return 0; };
	L.Add(FString::Printf(TEXT("sys|snow|%s|%d"), *RDL29kPath(PeaksSnowFx29), PeaksSnowFx29 ? 1 : 0));
	L.Add(FString::Printf(TEXT("sys|snow_puffs|%s|%d"), *RDL29kPath(PeaksSnowPuffMaterial29), PeaksSnowPuffMaterial29 ? 1 : 0));
	L.Add(FString::Printf(TEXT("sys|eagle_flap|%s|%d"), *RDL29kPath(PeaksEagleFlap29), PeaksEagleFlap29 ? 1 : 0));
	L.Add(FString::Printf(TEXT("sys|crows|%s|%d"), *RDL29kPath(PeaksCrowsFx29), PeaksCrowsFx29 ? 1 : 0));
	L.Add(FString::Printf(TEXT("sys|eagle|%s|%d"), *RDL29kPath(PeaksEagleMesh29), PeaksEagleMesh29 ? 1 : 0));
	L.Add(FString::Printf(TEXT("sys|eagle_anim|%s|%d"), *RDL29kPath(PeaksEagleAnim29), PeaksEagleAnim29 ? 1 : 0));
	L.Add(FString::Printf(TEXT("sys|gust|%s|%d"), *PeaksGustSet29.ToString(), Gs ? Gs->Sounds.Num() : 0));
	L.Add(FString::Printf(TEXT("sys|goat|%s|%d"), *PeaksGoatKind29.ToString(), Kind(PeaksGoatKind29)));
	L.Add(FString::Printf(TEXT("sys|wolf|%s|%d"), *PeaksWolfKind29.ToString(), Kind(PeaksWolfKind29)));
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = P ? P->GetActorLocation() : FVector::ZeroVector;
	FVector Eye; FVector2D Fw; float ViewYaw = 0.f;
	RDL29kView(this, Her, Eye, Fw, ViewYaw);
	const float Half = FMath::Clamp(PeaksViewHalf29, 10.f, 90.f);
	L.Add(FString::Printf(TEXT("view|%.0f|%.0f|%.0f|%.1f|%.1f|%.0f"), Eye.X, Eye.Y, Eye.Z, ViewYaw, Half, PeaksReach29));
	TMap<FName, TPair<int32, int32>> Counts;
	for (const FName& K : { RDL29kSnow, RDL29kCrows, RDL29kGoat, RDL29kWolf, RDL29kEagle }) Counts.Add(K, TPair<int32, int32>(0, 0));
	auto Thing = [&](FName K, const FVector& At, bool bLive)
	{
		const float Ang = RDL29kAngle(Eye, Fw, At);
		const float D = FVector::Dist2D(At, Her) / 100.f;
		const bool bIn = bLive && Ang <= Half && D <= PeaksReach29;
		L.Add(FString::Printf(TEXT("thing|%s|%.0f|%.0f|%.0f|%.1f|%d|%d|%.1f"), *K.ToString(), At.X, At.Y, At.Z, D, bIn ? 1 : 0, bLive ? 1 : 0, Ang));
		TPair<int32, int32>& C = Counts.FindOrAdd(K);
		if (bLive) ++C.Key;
		if (bIn) ++C.Value;
	};
	for (int32 I = 0; I < PeaksFxPool29.Num(); ++I)
	{
		const UNiagaraComponent* C = PeaksFxPool29[I];
		const uint8 Kd = PeaksFxKind29.IsValidIndex(I) ? PeaksFxKind29[I] : 0;
		if (!C || Kd == 0) continue;
		Thing(Kd == 1 ? RDL29kSnow : RDL29kCrows, C->GetComponentLocation(), C->IsActive() && C->IsVisible());
	}
	const bool bPuffsShown = PeaksPuffIsm29 && PeaksPuffIsm29->IsVisible() && PeaksPuffInst29 > 0;
	for (const FRDPeakPlume29& Pl : PeaksPlumes29) Thing(RDL29kSnow, PeakPlumeMid29(Pl), bPuffsShown);
	for (const TWeakObjectPtr<ARDWildAnimal>& Wp : PeaksGoats29) if (const ARDWildAnimal* An = Wp.Get()) Thing(RDL29kGoat, An->GetActorLocation(), !An->IsDead());
	for (const TWeakObjectPtr<ARDWildAnimal>& Wp : PeaksWolves29) if (const ARDWildAnimal* An = Wp.Get()) Thing(RDL29kWolf, An->GetActorLocation(), !An->IsDead());
	if (bPeaksEagleOn29 && PeaksEagleComp29) Thing(RDL29kEagle, PeaksEagleComp29->GetComponentLocation(), PeaksEagleComp29->IsVisible());
	for (const TPair<FName, TPair<int32, int32>>& Kv : Counts) L.Add(FString::Printf(TEXT("count|%s|%d|%d"), *Kv.Key.ToString(), Kv.Value.Key, Kv.Value.Value));
	for (const TPair<FName, int32>& Kv : PeaksMade29) L.Add(FString::Printf(TEXT("made|%s|%d"), *Kv.Key.ToString(), Kv.Value));
	for (const TPair<FName, int32>& Kv : PeaksCand29) L.Add(FString::Printf(TEXT("cand|%s|%d"), *Kv.Key.ToString(), Kv.Value));
	int32 Nr = 0, Nc = 0, Nl = 0, Ng = 0;
	for (const TPair<FIntPoint, FRDPeakCell29>& Kv : PeaksCells29)
	{
		Nr += (Kv.Value.Flags & RDL29kRidge) ? 1 : 0; Nc += (Kv.Value.Flags & RDL29kCrag) ? 1 : 0;
		Nl += (Kv.Value.Flags & RDL29kLedge) ? 1 : 0; Ng += (Kv.Value.Flags & RDL29kGentle) ? 1 : 0;
	}
	L.Add(FString::Printf(TEXT("cells|%d|%d|%d|%d|%d|%d|%d"), PeaksCells29.Num(), Nr, Nc, Nl, Ng, PeaksBatch29.IsValid() ? PeaksBatch29->Ask.Num() : 0, PeaksClassified29));
	const UWorld* Wd = GetWorld();
	L.Add(FString::Printf(TEXT("gusts|%d|%.1f"), PeaksGusts29, PeaksGustAt29 < 0.f || !Wd ? -1.f : PeaksGustAt29 - Wd->GetTimeSeconds()));
	L.Add(FString::Printf(TEXT("eagle|%d|%.0f|%.0f|%.0f|%.0f|%d|%d"), bPeaksEagleOn29 ? 1 : 0, PeaksEagleC29.X, PeaksEagleC29.Y, PeaksEagleC29.Z, PeaksEagleR29, bPeaksEagleSaid29 ? 1 : 0, PeaksFlapUntil29 > 0.f ? 1 : 0));
	const bool bFxSnow = PeaksSnowFx29 && (PeaksSnowMode29 == 2 || PeaksSnowMode29 == 0);
	L.Add(FString::Printf(TEXT("puffs|%d|%d|%d|%d"), PeaksPlumes29.Num(), PeaksPuffIsm29 ? PeaksPuffIsm29->GetInstanceCount() : 0, PeaksSnowMode29, (!bFxSnow && PeaksSnowMode29 != 2 && PeaksSnowPuffMaterial29) ? 1 : 0));
	return L;
}

FString ARDDungeonGenerator::FindPeaks29Stand(float Xm, float Ym, float RadiusM, float MinShare) const
{
	if (!Wild.IsValid()) return TEXT("none|0|no world");
	const FRDWildWorld& W = *Wild;
	const TArray<int32> Set = RDL29kSet(W, PeaksBiomes29);
	if (Set.Num() == 0) return TEXT("none|0|no peaks biome");
	const double R = FMath::Clamp((double)RadiusM, 50.0, 4000.0);
	const double Step = FMath::Max(60.0, R / 30.0);
	const float CellM = FMath::Clamp(PeaksCellM29, 20.f, 200.f);
	const double Reach = FMath::Clamp((double)PeaksReach29, 50.0, 1000.0);
	const float Half = FMath::Clamp(PeaksViewHalf29, 10.f, 90.f);
	// (the stands: in the peaks, gentle under her, the highest over their 60 m round first)
	struct FRDL29kStand { FVector2D P; float H = 0.f, Over = 0.f, Share = 0.f; };
	TArray<FRDL29kStand> Stands;
	int32 Looked = 0;
	for (double Y = -R; Y <= R; Y += Step) for (double X = -R; X <= R; X += Step)
	{
		if (X * X + Y * Y > R * R) continue;
		const FVector2D Pm(Xm + X, Ym + Y);
		++Looked;
		const float H = W.Height(Pm.X, Pm.Y);
		float Mx = -1e9f, Sum = 0.f, Near = 0.f;
		for (int32 K = 0; K < 8; ++K)
		{
			const double A = K * PI / 4.0;
			const float Hf = W.Height(Pm.X + FMath::Cos(A) * 60.0, Pm.Y + FMath::Sin(A) * 60.0);
			Mx = FMath::Max(Mx, Hf); Sum += Hf;
			Near = FMath::Max(Near, FMath::Abs(W.Height(Pm.X + FMath::Cos(A) * 3.0, Pm.Y + FMath::Sin(A) * 3.0) - H));
		}
		const float Over = H - Sum / 8.f;
		if (Near > 1.2f || Over < 4.f || H < Mx - 2.f) continue;
		FRDWSample Q; W.Sample(Pm.X, Pm.Y, Q, false);
		const float Sh = RDL29kShare(Q, Set);
		if (Sh < MinShare || Q.WaterKind != 0 || IsInTownWalls(FVector(Pm.X * 100.0, Pm.Y * 100.0, 0.0))) continue;
		Stands.Add({ Pm, H, Over, Sh });
	}
	if (Stands.Num() == 0) return FString::Printf(TEXT("none|%d"), Looked);
	Stands.Sort([](const FRDL29kStand& A, const FRDL29kStand& B) { return A.Over > B.Over; });
	if (Stands.Num() > 6) Stands.SetNum(6);
	// (each stand's cells within the reach, the view turned in 16 ways: the most kinds in one view, then the most cells)
	TMap<FIntPoint, FRDPeakCell29> Cells;
	FString Best; int32 BestScore = -1;
	for (const FRDL29kStand& S : Stands)
	{
		const FIntPoint C0(FMath::FloorToInt(S.P.X / CellM), FMath::FloorToInt(S.P.Y / CellM));
		const int32 Rn = FMath::CeilToInt(Reach / CellM);
		TArray<FRDPeakCell29> Near;          // (copies: the map grows as it is filled)
		int32 Ar = 0, Ac = 0, Al = 0;
		for (int32 Y = -Rn; Y <= Rn; ++Y) for (int32 X = -Rn; X <= Rn; ++X)
		{
			const FIntPoint Ce(C0.X + X, C0.Y + Y);
			const FRDPeakCell29* Found = Cells.Find(Ce);
			const FRDPeakCell29 C = Found ? *Found : Cells.Add(Ce, RDL29kClassify(W, Ce, CellM, Set));
			const double D = FVector2D::Distance(C.P, S.P);
			if (D > Reach || D < 25.0 || C.Flags == 0) continue;
			Near.Add(C);
			Ar += (C.Flags & RDL29kRidge) ? 1 : 0; Ac += (C.Flags & RDL29kCrag) ? 1 : 0; Al += (C.Flags & RDL29kLedge) ? 1 : 0;
		}
		for (int32 Yi = 0; Yi < 16; ++Yi)
		{
			const float Yaw = Yi * 22.5f;
			const FVector2D Fw(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
			const FVector Eye(S.P.X * 100.0, S.P.Y * 100.0, 0.0);
			int32 Vr = 0, Vc = 0, Vl = 0;
			for (const FRDPeakCell29& C : Near)
			{
				if (RDL29kAngle(Eye, Fw, FVector(C.P.X * 100.0, C.P.Y * 100.0, 0.0)) > Half - 5.f) continue;
				Vr += (C.Flags & RDL29kRidge) ? 1 : 0; Vc += (C.Flags & RDL29kCrag) ? 1 : 0; Vl += (C.Flags & RDL29kLedge) ? 1 : 0;
			}
			const int32 Score = ((Vr > 0) + (Vc > 0) + (Vl > 0)) * 1000 + FMath::Min(Vr, 50) + FMath::Min(Vc, 50) + FMath::Min(Vl, 50);
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = FString::Printf(TEXT("ok|%.0f|%.0f|%.1f|%.2f|%.1f|%d|%d|%d|%.1f|%d|%d|%d|%d"), S.P.X, S.P.Y, S.H, S.Share, S.Over, Ar, Ac, Al, Yaw, Vr, Vc, Vl, Looked);
			}
		}
	}
	return Best.IsEmpty() ? FString::Printf(TEXT("none|%d"), Looked) : Best;
}
