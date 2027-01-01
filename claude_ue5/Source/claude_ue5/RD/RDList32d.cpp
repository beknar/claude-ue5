// The list of 2026-12-25, PR 12 (docs/improvements32_plan.md): the junk vehicles that cross the wasteland: "junk vehicles that are crossing the desert
// that can be fought and destroyed". Monsters like any other to her (aim, blows, spells, the name line, the loot), with a drive of their own:
//   - on its way it follows its group's line (HerdPoint32's long loop, a member behind the one before); it cannot turn on the spot: a turning circle
//     from its wheelbase and its widest steering, measured on the model; it feels ahead and steers round what stands there, backs off what it hit;
//   - it sees her: it comes at her and rams (hurt by its speed, she is thrown), drives on past and turns; one with KeepOff circles her at that
//     distance and its gunner shoots; the gun turns in its arc and fires only when it points at her and nothing stands between;
//   - a machine: sparks for blood, no flinch, smoke as it is hurt; destroyed it rolls on, burns and blows up, hurting what is near, and leaves its
//     wreck, solid; some of its crew may climb out and fight;
//   - rd.JunkCars32 0: none are laid (RDList32c.cpp, which draws the groups).
#include "RD/RDJunkCar32.h"
#include "RD/RDArmour35.h"
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDHorseAnim.h"
#include "RD/RDMistward.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList32d, Log, All);

const FRDCarKind32* ARDJunkCar32::Kind() const
{
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	return G && G->CarKinds32.IsValidIndex(KindIx) ? &G->CarKinds32[KindIx] : nullptr;
}

URDHorseAnimInstance* ARDJunkCar32::Anim() const { return Cast<URDHorseAnimInstance>(GetMesh()->GetAnimInstance()); }

int32 ARDJunkCar32::FindKind32() const { return Section->Generator->CarKinds32.IndexOfByPredicate([this](const FRDCarKind32& K) { return K.Def == MonsterName; }); }

float ARDJunkCar32::GroundZ32(const FVector& P) const { return Section->Generator->WildGroundZ(P); }

ARDMonster* ARDJunkCar32::SpawnCrew32(const FRDMonsterDef& Def, const FVector& P, float AtYaw, int32 CrewSeed)
{
	ARDDungeonGenerator* G = Section->Generator; ARDMonster* M = G->SpawnWildMonsterAt(Def, P, AtYaw, CrewSeed, Tier, 1.f, FString());
	if (M) { M->bAggro = true; G->WildRoamers.Add(M); }
	return M;
}

void ARDJunkCar32::Init()
{
	const ARDDungeonGenerator* G = Section->Generator;
	KindIx = FindKind32();
	const FRDCarKind32* K = Kind(); if (!K) return;
	USkeletalMeshComponent* M = GetMesh();
	bBlend32 = true; bMachine32 = true;
	M->SetAnimInstanceClass(URDHorseAnimInstance::StaticClass());
	if (URDHorseAnimInstance* A = Anim()) A->PlayClip(K->Drive, true, 0.f, 0.f);
	M->bEnableUpdateRateOptimizations = false;
	GetCharacterMovement()->DisableMovement(); GetCharacterMovement()->SetComponentTickEnabled(false);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Yaw = GetActorRotation().Yaw; Side = (GetUniqueID() & 1) ? 1.f : -1.f;
	// (its body: boxes on its own frame, solid to her and to the others that walk, seen by no trace of the world: her blows and bolts take its balls)
	for (const FBox& B : K->Boxes)
	{
		UBoxComponent* C = NewObject<UBoxComponent>(this);
		C->SetupAttachment(M); C->SetRelativeLocation(B.GetCenter()); C->SetBoxExtent(B.GetExtent());
		C->SetCollisionObjectType(ECC_Pawn); C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); C->SetCollisionResponseToChannel(ECC_RDAlly, ECR_Block);
		C->SetCanEverAffectNavigation(false); C->RegisterComponent(); Boxes.Add(C);
	}
	for (int32 I = 0; I < K->Seats.Num(); ++I)
	{
		const FRDCarSeat32& S = K->Seats[I];
		if (S.Bodies.Num() == 0) continue;
		const FRDCarMan32& Mn = S.Bodies[(GetUniqueID() / 7u + I * 3u) % (uint32)S.Bodies.Num()];
		if (!Mn.Mesh) continue;
		USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(this);
		C->SetSkeletalMeshAsset(Mn.Mesh); C->SetupAttachment(M, S.Bone); C->SetRelativeTransform(Mn.Seat); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent(); if (Mn.Clip) C->PlayAnimation(Mn.Clip, true);
		C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; Crew.Add(C);
	}
	if (const FRDSoundSet* Set = G->Sounds.Find(TEXT("Car.Engine")); Set && Set->Sounds.Num() > 0)
	{
		Engine = NewObject<UAudioComponent>(this);
		Engine->bAutoActivate = false; Engine->SetupAttachment(M); Engine->SetSound(Set->Sounds[GetUniqueID() % Set->Sounds.Num()]); Engine->SetVolumeMultiplier(Set->Volume);
		Engine->bAllowSpatialization = true; Engine->bOverrideAttenuation = true;
		Engine->AttenuationOverrides.bAttenuate = true; Engine->AttenuationOverrides.bSpatialize = true;
		Engine->AttenuationOverrides.AttenuationShapeExtents = FVector(Set->InnerRadius); Engine->AttenuationOverrides.FalloffDistance = Set->FalloffDistance;
		Engine->RegisterComponent(); Engine->Play(SR.FRandRange(0.f, 3.f));
	}
}

void ARDJunkCar32::Tick(float Dt)
{
	ACharacter::Tick(Dt);
	++SigTicks25;
	if (!Section || !Section->Generator) return;
	if (KindIx == -2) Init();
	if (!Kind()) return;
	if (bDead) { TickDead(Dt); return; }
	TickStatus(Dt); if (!bDead) TickCurses11(Dt);
	if (bDead) return;
	RangedWaitLeft = FMath::Max(0.f, RangedWaitLeft - Dt); RamWait = FMath::Max(0.f, RamWait - Dt); SparkT = FMath::Max(0.f, SparkT - Dt); StateT += Dt;
	// (a slow frame in steps: a turn is a turn at any frame rate)
	const float Step = FMath::Min(Dt, 0.3f); const int32 N = FMath::Clamp(FMath::CeilToInt(Step / 0.034f), 1, 9);
	Think(Step);
	for (int32 I = 0; I < N; ++I) Move(Step / N);
	Ground(Step); Ram(Step); if (Stun > 0.f) Burst = 0; else Gun(Step);
	Looks(Step);
}

bool ARDJunkCar32::Sees(const AActor* A) const
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCarSight), false, this); Q.AddIgnoredActor(A);
	FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_WorldDynamic);
	return !GetWorld()->LineTraceTestByObjectType(GetActorLocation() + FVector(0, 0, 90.f), A->GetActorLocation() + FVector(0, 0, 40.f), O, Q);
}

// ================================================================================================ what it does
void ARDJunkCar32::Think(float Dt)
{
	const FRDCarKind32& K = *Kind(); ARDDungeonGenerator* G = Section->Generator;
	const FVector L = GetActorLocation(); const FVector2D L2(L), Fw(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw)));
	if (Stun > 0.f) { Stun -= Dt; Steer(L2 + Fw * 1000.0, 0.f, Dt); CombatBranch = TEXT("stun"); return; }
	URDCombatComponent* Pc = G->GetPlayerCombat();
	bool bHer = false; AActor* P = G->AggroDistance > 0.f || bAggro ? PickFoe(Pc, bHer) : nullptr;
	if (const ARDMonster* Mo = Cast<ARDMonster>(P); Mo && Mo->IsDead()) P = nullptr;
	const float Dist = P ? (float)FVector::Dist2D(P->GetActorLocation(), L) : 1e9f;
	// ---- it sees her, it loses her
	if (P && (LookT -= Dt) <= 0.f) { LookT = 0.4f; bSaw = Dist < K.SightCm * 1.8f && Sees(P); }
	if (!P) bSaw = false;
	SeenT = bSaw ? 0.f : SeenT + Dt;
	if (!bAggro && bSaw && Dist < K.SightCm * G->WildQuietScale * (bHer && Pc ? Pc->GetNoticeMul16() * RDArmourNotice35(G, Pc->GetWornArmour()) : 1.f)) { bAggro = true; G->PlaySoundAt(TEXT("Car.Horn"), L); }
	if (bAggro && (!P || Dist > K.SightCm * 1.8f || SeenT > 12.f)) { bAggro = false; State = 0; }
	CurrentFoe = bAggro ? P : nullptr;
	if (State == 3)
	{
		CombatBranch = TEXT("back");
		if (StateT > 1.7f) { State = 0; StateT = 0.f; } else { SteerNow = BackSteer; Speed = FMath::FInterpConstantTo(Speed, -320.f, Dt, K.Accel); return; }
	}
	if (!bAggro)
	{
		// (its group's line: HomeAt runs ahead of its place on it; behind it faster, ahead of it slower)
		CombatBranch = TEXT("way"); State = 0;
		const FVector2D To(HomeAt); const float D = FVector2D::Distance(To, L2);
		Steer(To, D < 250.f ? 0.f : FMath::Clamp(K.CruiseSpeed * (0.35f + D / 2600.f), 0.f, K.TopSpeed), Dt);
		return;
	}
	const FVector2D Pl(P->GetActorLocation()), Pv(P->GetVelocity()); const FVector2D D = Pl - L2; const float Ahead = FVector2D::DotProduct(D.GetSafeNormal(), Fw);
	if (K.KeepOff > 0.f)
	{
		// ---- round her at its distance, its gun on her
		CombatBranch = TEXT("round"); State = 1;
		const FVector2D Off = -D.GetSafeNormal(); const FVector2D To = Pl + Off.GetRotated(Side * (Dist > K.KeepOff * 1.6f ? 25.f : 55.f)) * K.KeepOff;
		if (StateT > 14.f) { StateT = 0.f; if (SR.FRand() < 0.4f) Side = -Side; }
		Steer(To, K.TopSpeed * 0.7f, Dt); return;
	}
	if (State == 2)
	{
		CombatBranch = TEXT("past");
		if (StateT > 4.f || FVector2D::Distance(Past, L2) < 500.f) { State = 1; StateT = 0.f; }
		else { Steer(Past, K.TopSpeed, Dt); return; }
	}
	CombatBranch = TEXT("ram");
	if (State != 1) { State = 1; StateT = 0.f; }
	if (Dist < 900.f && Ahead < 0.1f && StateT > 0.6f) { State = 2; StateT = 0.f; Past = L2 + Fw * FMath::Max(K.TurnRadius * 3.f, 2600.f); return; }
	Steer(Pl + Pv * FMath::Min(Dist / FMath::Max(Speed, 500.f), 1.2f) * 0.7f, K.TopSpeed, Dt);
}

bool ARDJunkCar32::Blocked(float YawOff, float Far, float& Free) const
{
	// (what stands in its way: its own width swept along a way, over the ground's rise, and land it cannot take)
	const FRDCarKind32& K = *Kind(); ARDDungeonGenerator* G = Section->Generator;
	const float A = FMath::DegreesToRadians(Yaw + YawOff); const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f), L = GetActorLocation();
	Free = Far; const float H0 = G->WildGroundZ(L); float Hp = H0;
	for (float X = 400.f; X <= Far + 1.f; X += 400.f)
	{
		const FVector Q = L + D * X; const float H = G->WildGroundZ(Q);
		FRDWSample S; if (G->Wild.IsValid()) G->Wild->Sample(Q.X / 100.0, Q.Y / 100.0, S, false);
		if (FMath::Abs(H - Hp) > 260.f || S.WaterKind != 0 || S.Lava > 0.05f) { Free = X - 400.f; break; }
		Hp = H;
	}
	FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCarFeel), false, this);
	FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FVector From(L.X, L.Y, H0 + 95.f), To = L + D * (Free + K.HalfLength); const FVector End(To.X, To.Y, G->WildGroundZ(To) + 95.f);
	if (GetWorld()->SweepSingleByObjectType(Hit, From, End, D.Rotation().Quaternion(), O, FCollisionShape::MakeBox(FVector(40.f, K.HalfWidth + 15.f, 40.f)), Q) && Hit.ImpactNormal.Z < 0.65f)
		Free = FMath::Min(Free, FMath::Max(0.f, Hit.Distance - K.HalfLength));
	return Free < Far - 1.f;
}

void ARDJunkCar32::Steer(const FVector2D& To, float Want, float Dt)
{
	const FRDCarKind32& K = *Kind(); const FVector2D L(GetActorLocation()); const FVector2D D = To - L;
	float Ang = FMath::FindDeltaAngleDegrees(Yaw, (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)));
	// (inside its turning circle: straight on until it can come round to it)
	const float S = Ang < 0.f ? -1.f : 1.f; const float Yr = FMath::DegreesToRadians(Yaw + 90.f * S);
	if (FMath::Abs(Ang) > 20.f && FVector2D::Distance(L + FVector2D(FMath::Cos(Yr), FMath::Sin(Yr)) * K.TurnRadius, To) < K.TurnRadius * 1.05f) Ang = 0.f;
	// (felt ahead five times a second: the free way nearest to the one it wants)
	if ((FeelT -= Dt) <= 0.f)
	{
		FeelT = 0.2f; FeelYaw = 0.f; const float Far = FMath::Clamp(FMath::Abs(Speed) * 1.3f + 500.f, 700.f, 2400.f); float Free = 0.f;
		const float A0 = FMath::Clamp(Ang, -35.f, 35.f);
		if (Blocked(A0, Far, Free))
		{
			float Best = Free, By = A0;
			for (const float O : { 18.f, -18.f, 36.f, -36.f, 58.f, -58.f }) { float Fr = 0.f; Blocked(A0 + O, Far, Fr); if (Fr > Best + 150.f) { Best = Fr; By = A0 + O; } if (Fr >= Far - 1.f) break; }
			FeelYaw = By - A0; if (FMath::Abs(FeelYaw) < 1.f && Free < 250.f) FeelYaw = S * 60.f;
		}
	}
	if (FeelYaw != 0.f) { Ang = FMath::Clamp(Ang, -35.f, 35.f) + FeelYaw; Want = FMath::Min(Want, K.TopSpeed * 0.55f); }
	SteerNow = FMath::FInterpConstantTo(SteerNow, FMath::Clamp(Ang / 22.f, -1.f, 1.f), Dt, 2.6f);
	Want *= 1.f - 0.45f * FMath::Abs(SteerNow);
	Speed = FMath::FInterpConstantTo(Speed, Want, Dt, Want < Speed ? K.Accel * 2.f : K.Accel);
}

void ARDJunkCar32::Move(float Dt)
{
	const FRDCarKind32& K = *Kind(); if (FMath::Abs(Speed) < 1.f) return;
	Yaw = FRotator::NormalizeAxis(Yaw + FMath::RadiansToDegrees(Speed / FMath::Max(K.TurnRadius, 100.f) * SteerNow) * Dt);
	const FVector D = FRotator(0, Yaw, 0).Vector() * FMath::Sign(Speed), L = GetActorLocation(); const float St = FMath::Abs(Speed) * Dt;
	FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCarMove), false, this);
	FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_WorldDynamic);
	const FVector A(L.X, L.Y, L.Z + 25.f), B = A + D * (K.HalfLength + St);
	if (GetWorld()->SweepSingleByObjectType(Hit, A, B, D.Rotation().Quaternion(), O, FCollisionShape::MakeBox(FVector(10.f, K.HalfWidth * 0.85f, 45.f)), Q) && Hit.ImpactNormal.Z < 0.65f
		&& !(Hit.bStartPenetrating && FVector::DotProduct(D, Hit.ImpactNormal) > 0.1f))          // (already in something: the way out of it is open)
	{
		if (FMath::Abs(Speed) > 250.f) { ++Crashes; Section->Generator->PlaySoundAt(TEXT("Car.Crash"), Hit.ImpactPoint, FMath::Clamp(FMath::Abs(Speed) / K.TopSpeed, 0.3f, 1.f)); HitMachine32(Hit.ImpactPoint); }
		// (off it: back the other way from where it stands; one that hit something behind it goes on)
		if (Speed > 0.f) { State = 3; StateT = 0.f; const float Ap = FMath::FindDeltaAngleDegrees(Yaw, (float)(Hit.ImpactPoint - L).Rotation().Yaw); BackSteer = Ap > 0.f ? 0.9f : -0.9f; }
		else { State = 0; StateT = 0.f; }
		Speed = 0.f; return;
	}
	SetActorLocation(FVector(L.X + D.X * St, L.Y + D.Y * St, L.Z), false, nullptr, ETeleportType::TeleportPhysics); Driven += St * 0.01f;
}

void ARDJunkCar32::Ground(float Dt)
{
	// (its wheels' ground: its height, its pitch and its roll from the four of them)
	const FRDCarKind32& K = *Kind(); const FVector L = GetActorLocation(); const FRotationMatrix Rm(FRotator(0, Yaw, 0));
	const FVector X = Rm.GetUnitAxis(EAxis::X), Y = Rm.GetUnitAxis(EAxis::Y); float H[4];
	for (int32 I = 0; I < 4; ++I) H[I] = GroundZ32(L + X * (I < 2 ? K.AxleF : K.AxleR) + Y * (I & 1 ? 1.f : -1.f) * K.HalfTrack);
	const float Zf = (H[0] + H[1]) * 0.5f, Zr = (H[2] + H[3]) * 0.5f, Wb = FMath::Max(K.AxleF - K.AxleR, 50.f);
	const float P1 = FMath::RadiansToDegrees(FMath::Atan2(Zf - Zr, Wb)), R1 = -FMath::RadiansToDegrees(FMath::Atan2((H[1] + H[3] - H[0] - H[2]) * 0.5f, K.HalfTrack * 2.f));
	const float Sm = FMath::Abs(Speed) < 1.f && Rise == 0.f ? 1.f : FMath::Clamp(Dt * 9.f, 0.f, 1.f);
	Pitch = FMath::Lerp(Pitch, P1, Sm); Roll = FMath::Lerp(Roll, R1, Sm);
	const float Z = FMath::Lerp(Zr, Zf, -K.AxleR / Wb), Hh = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	SetActorLocationAndRotation(FVector(L.X, L.Y, Z + Hh), FRotator(0, Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics); Rise = 1.f;
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -Hh), FRotator(Pitch, 0, Roll));
}

// ================================================================================================ its ram, its gun
void ARDJunkCar32::Ram(float Dt)
{
	const FRDCarKind32& K = *Kind(); ARDDungeonGenerator* G = Section->Generator; URDCombatComponent* Pc = G->GetPlayerCombat();
	const FTransform Xf = GetMesh()->GetComponentTransform(); const FVector Fw = FRotator(0, Yaw, 0).Vector() * (Speed < 0.f ? -1.f : 1.f);
	auto Push = [&](ACharacter* C) -> bool
	{
		// (her capsule against its boxes, in its own frame: how far she is in one, and the shortest way out sideways or ahead)
		const UCapsuleComponent* Cap = C->GetCapsuleComponent(); const float R0 = Cap->GetScaledCapsuleRadius() + 3.f, Hh = Cap->GetScaledCapsuleHalfHeight(); const FVector Q = Xf.InverseTransformPosition(C->GetActorLocation());
		FVector Out = FVector::ZeroVector; float Deep = 0.f;
		for (const FBox& B : K.Boxes)
		{
			if (Q.Z - Hh > B.Max.Z - 8.f || Q.Z + Hh < B.Min.Z) continue;
			const float Px = FMath::Min(Q.X - (B.Min.X - R0), (B.Max.X + R0) - Q.X), Py = FMath::Min(Q.Y - (B.Min.Y - R0), (B.Max.Y + R0) - Q.Y);
			if (Px <= 0.f || Py <= 0.f || FMath::Min(Px, Py) <= Deep) continue;
			Deep = FMath::Min(Px, Py); Out = Px < Py ? FVector(Q.X > B.GetCenter().X ? 1 : -1, 0, 0) : FVector(0, Q.Y > B.GetCenter().Y ? 1 : -1, 0);
		}
		if (Deep <= 0.f) return false;
		C->AddActorWorldOffset(Xf.TransformVectorNoScale(Out).GetSafeNormal2D() * Deep, true); return true;
	};
	if (Pc && Pc->GetOwner() && !Pc->IsDead())
		if (ACharacter* Her = Cast<ACharacter>(Pc->GetOwner()); Her && FVector::Dist2D(Her->GetActorLocation(), GetActorLocation()) < K.HalfLength + 200.f && Push(Her))
			if (FMath::Abs(Speed) > 350.f && RamWait <= 0.f && Stun <= 0.f && FVector::DotProduct((Her->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(), Fw) > 0.2f)
			{
				RamWait = 1.4f; ++Rams; bAggro = true;
				Pc->ApplyDamage(Damage * K.RamShare * FMath::Clamp(FMath::Abs(Speed) / K.TopSpeed, 0.3f, 1.f) * BlowMul(), this);
				G->PlaySoundAt(TEXT("Car.Ram"), Her->GetActorLocation());
				if (Pc->bLastBlowLanded29 && !Pc->IsDead()) G->Knock29(this, Pc);
				State = 2; StateT = 0.f; Past = FVector2D(GetActorLocation() + Fw * FMath::Max(K.TurnRadius * 3.f, 2600.f));
			}
	if (RamWait <= 0.f && Speed > 350.f && Stun <= 0.f)
		for (ARDMonster* M : G->GetMonsters())
		{
			if (!M || M == this || M->IsDead() || FVector::DistSquared2D(M->GetActorLocation(), GetActorLocation()) > FMath::Square(K.HalfLength + 250.f)) continue;
			if (!(M->IsAlly() || FightsSide32(M) || M->FightsSide32(this)) || M->bMachine32 || !Push(M)) continue;
			RamWait = 0.7f; ++Rams; TGuardValue<bool> Ng(G->bNotHerKill14, true); M->ApplyDamageAt(Damage * K.RamShare * BlowMul(), this, nullptr); M->Alarm32(this); G->PlaySoundAt(TEXT("Car.Ram"), M->GetActorLocation()); break;
		}
}

FVector ARDJunkCar32::Muzzle() const
{
	const FRDCarKind32& K = *Kind();
	return GetMesh()->GetSocketTransform(TEXT("gun_pitch")).TransformPosition(K.Muzzle);
}

void ARDJunkCar32::Gun(float Dt)
{
	const FRDCarKind32& K = *Kind(); if (!K.bGun) return;
	AActor* P = CurrentFoe.Get(); float Ty = 0.f, Tp = 0.f, Dist = 0.f; bool bIn = false;
	if (P)
	{
		const FVector At = P->GetActorLocation() + FVector(0, 0, 20.f) + P->GetVelocity() * 0.12f; const FTransform Bx = GetMesh()->GetSocketTransform(TEXT("body"));
		const FVector Q = Bx.InverseTransformPositionNoScale(At) - K.GunAt; Dist = Q.Size();
		Ty = FMath::RadiansToDegrees(FMath::Atan2(Q.Y, Q.X)); Tp = FMath::RadiansToDegrees(FMath::Atan2(Q.Z, FVector2D(Q.X, Q.Y).Size()));
		bIn = (K.bGunRound || (Ty >= K.GunYawMin && Ty <= K.GunYawMax)) && Tp >= K.GunPitchMin - 2.f && Tp <= K.GunPitchMax + 2.f;
		if (!K.bGunRound) Ty = FMath::Clamp(Ty, K.GunYawMin, K.GunYawMax); Tp = FMath::Clamp(Tp, K.GunPitchMin, K.GunPitchMax);
	}
	const float Go = 110.f * Dt; const float Dy = K.bGunRound ? FMath::FindDeltaAngleDegrees(GunYaw, Ty) : Ty - GunYaw;
	GunYaw = FRotator::NormalizeAxis(GunYaw + FMath::Clamp(Dy, -Go, Go)); GunPitch += FMath::Clamp(Tp - GunPitch, -Go, Go);
	if (!P || !bIn || Burst > 0 ? false : RangedWaitLeft <= 0.f && bShoots && !IsSilenced() && Dist < RangedRange && FMath::Abs(Dy) < 5.f && FMath::Abs(Tp - GunPitch) < 5.f && bSaw) { Burst = FMath::Max(K.Burst, 1); BurstT = 0.f; }
	if (Burst <= 0) return;
	if (!P) { Burst = 0; return; }
	if ((BurstT -= Dt) > 0.f) return;
	BurstT = K.BurstGap; if (--Burst == 0) RangedWaitLeft = RangedWait;
	const FVector From = Muzzle(); FVector Aim = P->GetActorLocation() + FVector(0, 0, 20.f); Aim += P->GetVelocity() * (FVector::Dist(From, Aim) / RangedSpeed) * 0.5f + SR.VRand() * FVector::Dist(From, Aim) * K.Spread;
	if (RangedMuzzleFx) RDMSpawnFx(this, RangedMuzzleFx, From, (Aim - From).Rotation(), RangedFxScale, nullptr, true, true);
	Section->Generator->FireMonsterShot(this, From, Aim, RangedSpeed, GetShotDamage() / FMath::Max(K.Burst, 1), RangedRange * 1.3f, RangedFx, RangedHitFx, RangedFxScale, RangedTheme);
	Section->Generator->PlaySoundAt(TEXT("Car.Gun"), From); ++Shots; ++ShotsFired;
}

// ================================================================================================ its looks
void ARDJunkCar32::Looks(float Dt)
{
	const FRDCarKind32& K = *Kind();
	if (URDHorseAnimInstance* A = Anim())
	{
		A->PlayClip(K.Drive, true, Speed / FMath::Max(K.DriveCms, 10.f), 0.2f, -1.f);
		A->Turns32.Reset();
		const FQuat Sq(FVector::UpVector, FMath::DegreesToRadians(SteerNow * K.SteerDeg));
		A->Turns32.Add({ TEXT("steer_l"), Sq }); A->Turns32.Add({ TEXT("steer_r"), Sq });
		if (K.bGun) { A->Turns32.Add({ TEXT("gun_yaw"), FQuat(FVector::UpVector, FMath::DegreesToRadians(GunYaw)) }); A->Turns32.Add({ TEXT("gun_pitch"), FRotator(GunPitch, 0, 0).Quaternion() }); }
		// (its body leans out of a turn and sits back as it pulls away)
		A->Turns32.Add({ TEXT("body"), FRotator(0.f, 0.f, FMath::Clamp(SteerNow * Speed / K.TopSpeed * 3.5f, -4.f, 4.f)).Quaternion() });
	}
	if (Engine) { Engine->SetPitchMultiplier(0.75f + 0.75f * FMath::Clamp(FMath::Abs(Speed) / K.TopSpeed, 0.f, 1.f)); }
	const APawn* Hp = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	const float Dh = Hp ? FVector::Dist2D(Hp->GetActorLocation(), GetActorLocation()) : 0.f; const bool bNear = Dh < 9000.f;
	auto Off = [](TWeakObjectPtr<UFXSystemComponent>& W) { if (UFXSystemComponent* C = W.Get()) RDFxEnd31(C); W.Reset(); };
	if (bNear && Exhausts.Num() == 0 && K.ExhaustFx)
		for (int32 I = 0; I < K.Exhausts.Num(); ++I) Exhausts.Add(RDMSpawnFx(this, K.ExhaustFx, K.Exhausts[I], K.ExhaustTurn, K.ExhaustScale, GetMesh(), false, false));
	if (!bNear && Exhausts.Num() > 0) { for (auto& E : Exhausts) Off(E); Exhausts.Reset(); }
	const bool bDust = bNear && FMath::Abs(Speed) > 300.f;
	if (bDust && !Dust.IsValid() && K.DustFx) Dust = RDMSpawnFx(this, K.DustFx, FVector(K.AxleR, 0, 15.f), FRotator(0, 180.f, 0), K.DustScale, GetMesh(), false, false);
	if (!bDust && Dust.IsValid()) Off(Dust);
	const bool bSmoke = bNear && Health < MaxHealth * 0.5f;
	if (bSmoke && !Smoke.IsValid() && K.SmokeFx) Smoke = RDMSpawnFx(this, K.SmokeFx, K.EngineAt, FRotator::ZeroRotator, K.SmokeScale, GetMesh(), false, false);
	if (!bSmoke && Smoke.IsValid()) Off(Smoke);
}

void ARDJunkCar32::HitMachine32(const FVector& At)
{
	if (SparkT > 0.f || KindIx < 0) return;
	SparkT = 0.12f; const FRDCarKind32& K = *Kind();
	const FVector P = At.IsNearlyZero() ? GetMesh()->GetComponentTransform().TransformPosition(K.EngineAt) : At;
	if (K.SparkFx) RDMSpawnFx(this, K.SparkFx, P, (P - GetActorLocation()).Rotation(), K.SparkScale, nullptr, false, true);
	Section->Generator->PlaySoundAt(TEXT("Car.Hit"), P);
}

// ================================================================================================ its end
void ARDJunkCar32::TickDead(float Dt)
{
	const FRDCarKind32& K = *Kind(); DeadTime += Dt;
	if (!bBoomed)
	{
		// (it rolls on, slower, its clip throwing a wheel and its door)
		if (Speed != 0.f) { Speed = FMath::FInterpConstantTo(Speed, 0.f, Dt, K.TopSpeed * 0.8f); const float S0 = Speed; Move(FMath::Min(Dt, 0.1f)); if (State == 3) { State = 0; Speed = 0.f; } else Speed = S0; Ground(Dt); }
		if (Engine) { Engine->FadeOut(0.6f, 0.f); Engine = nullptr; }
		if (!Fire.IsValid() && K.FireFx) Fire = RDMSpawnFx(this, K.FireFx, K.EngineAt, FRotator::ZeroRotator, K.FireScale, GetMesh(), false, false);
		if (DeadTime >= K.BoomAfter) Boom();
		return;
	}
	if (DeadTime > K.BoomAfter + K.BurnSeconds && Fire.IsValid()) { RDFxEnd31(Fire.Get()); Fire.Reset(); }
	SetActorTickInterval(1.f);
	const APawn* Hp = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	if (Hp && FVector::Dist2D(Hp->GetActorLocation(), GetActorLocation()) > 42000.f) { Section->SpawnedMonsters.Remove(this); Destroy(); }
}

void ARDJunkCar32::Boom()
{
	bBoomed = true; const FRDCarKind32& K = *Kind(); ARDDungeonGenerator* G = Section->Generator; const FVector C = GetMesh()->GetComponentTransform().TransformPosition(K.EngineAt);
	if (K.BoomFx) RDMSpawnFx(this, K.BoomFx, C, FRotator::ZeroRotator, K.BoomScale, nullptr, false, true);
	G->PlaySoundAt(TEXT("Car.Boom"), C);
	for (auto& E : Exhausts) if (UFXSystemComponent* F = E.Get()) RDFxEnd31(F);
	Exhausts.Reset(); for (auto* W : { &Smoke, &Dust }) if (UFXSystemComponent* F = W->Get()) RDFxEnd31(F);
	// ---- what is near it is hurt, less the farther off
	if (URDCombatComponent* Pc = G->GetPlayerCombat(); Pc && Pc->GetOwner() && !Pc->IsDead())
	{
		const float D = FVector::Dist(Pc->GetOwner()->GetActorLocation(), C);
		if (D < K.BoomCm) { Pc->ApplyDamage(Damage * K.BoomShare * (1.f - 0.7f * D / K.BoomCm), this); if (D < K.BoomCm * 0.6f && !Pc->IsDead()) G->Knock29(this, Pc); }
	}
	{ TGuardValue<bool> Ng(G->bNotHerKill14, true); for (ARDMonster* M : G->GetMonsters()) if (M && M != this && !M->IsDead()) { const float D = FVector::Dist(M->GetActorLocation(), C); if (D < K.BoomCm) M->ApplyDamageAt(Damage * K.BoomShare * (1.f - 0.7f * D / K.BoomCm), this, nullptr); } }
	// ---- its wreck in its place, the pieces it threw round it
	for (USkeletalMeshComponent* M : Crew) if (M) M->DestroyComponent();
	Crew.Reset(); for (UBoxComponent* B : Boxes) if (B) B->DestroyComponent();
	Boxes.Reset(); GetMesh()->SetHiddenInGame(true); GetMesh()->SetComponentTickEnabled(false);
	auto Lay = [&](UStaticMesh* Sm, const FTransform& Xf, bool bSolid) -> UStaticMeshComponent*
	{
		if (!Sm) return nullptr;
		UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this); S->SetStaticMesh(Sm); S->SetupAttachment(GetCapsuleComponent()); S->SetWorldTransform(Xf);
		S->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); S->RegisterComponent(); return S;
	};
	Wreck = Lay(K.Wreck, GetMesh()->GetComponentTransform(), true);
	for (int32 I = 0; I < K.Debris.Num(); ++I)
	{
		const float A = SR.FRandRange(0.f, 2.f * PI), D = K.HalfLength + SR.FRandRange(60.f, 380.f); FVector P = GetActorLocation() + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * D; P = Near32(P); P.Z = GroundZ32(P);
		Lay(K.Debris[I], FTransform(FRotator(0, SR.FRandRange(0.f, 360.f), 0), P), false);
	}
	// ---- her standing in it: out of it
	if (URDCombatComponent* Pc = G->GetPlayerCombat(); Pc && Pc->GetOwner())
		if (FVector::Dist2D(Pc->GetOwner()->GetActorLocation(), GetActorLocation()) < K.HalfWidth) Pc->GetOwner()->AddActorWorldOffset(FRotator(0, Yaw + 90.f, 0).Vector() * (K.HalfWidth + 80.f), true);
	// ---- some of its crew climb out
	for (int32 I = 0; I < K.Seats.Num(); ++I)
	{
		if (K.CrewDefs.Num() == 0 || SR.FRand() > K.CrewShare) continue;
		const FName Dn = K.CrewDefs[SR.RandRange(0, K.CrewDefs.Num() - 1)]; const FRDMonsterDef* Md = G->Monsters.FindByPredicate([&](const FRDMonsterDef& X) { return X.Name == Dn; });
		if (!Md) continue;
		FVector P = GetActorLocation() + FRotator(0, Yaw + (I & 1 ? 90.f : -90.f), 0).Vector() * (K.HalfWidth + 120.f + 40.f * I); P = Near32(P); P.Z = GroundZ32(P);
		SpawnCrew32(*Md, P, Yaw, (int32)GetUniqueID() + I * 31);
	}
	UE_LOG(LogRDList32d, Log, TEXT("RDCAR32 %s blew up at (%.0f, %.0f) after %.0f m, %d rams, %d shots, %d crashes"), *MonsterName.ToString(), C.X, C.Y, Driven, Rams, Shots, Crashes);
}

FString ARDJunkCar32::GetCarLine32() const
{
	return FString::Printf(TEXT("%.0f|%.2f|%.1f|%d|%.1f|%d|%d|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%d"), Speed, SteerNow, Yaw, State, Driven, Crashes, Rams, Shots, GunYaw, GunPitch, Pitch, Roll,
		Anim() ? Anim()->GetPhase() * 360.f : -1.f, DeadTime, Wreck ? 1 : 0);
}