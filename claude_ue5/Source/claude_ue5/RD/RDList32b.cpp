// The user's list of 2026-12-25, PR 6 (docs/improvements32_plan.md): what a monster can do that the dinosaurs, the hordes and the vehicles need. Every
// rule is a field of its kind (FRDMonsterDef's Run ... RoarClip), off by default: a kind without them is as it was.
//   - A run: its own clip and speed, its clips crossfaded (URDHorseAnimInstance, the horse's).
//   - A blow with a way of its own: a tail strikes behind and beside; the beast turns only when none of its blows goes where its foe is.
//   - A body: balls on its bones. Her blows, bolts and spells take the nearest of them; its own blows reach from them; she is eased out of them, and
//     let through for a moment when something solid holds her there. Distances asked, no collision bodies: the capsule stays its only one.
//   - Sides: a kind fights the kinds of the sides it names, within rd.SideFights32 fights at a time; a death between them pays her nothing.
//   - Herds: one struck wakes the others of its herd (HerdId32); each runs (bFlees) or fights the one who struck.
//   - Far poses: past 35, 90 and 200 m from the camera its pose is made 20, 8 and 3 times a second, and only while drawn.
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDHorseAnim.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDBodyBones32(TEXT("rd.BodyBones32"), 1, TEXT("A big beast's neck, tail and legs can be struck and strike, and stand in her way (1), or its middle alone (0)"));
	TAutoConsoleVariable<int32> CVarRDSideFights32(TEXT("rd.SideFights32"), 8, TEXT("Fights between two sides of the wilds' creatures at a time, at most (0: none)"));
	TAutoConsoleVariable<int32> CVarRDFarPose32(TEXT("rd.FarPose32"), 1, TEXT("The great beasts' poses made less often far from the camera (1), or every frame (0)"));
}

void ARDMonster::Setup32(const FRDMonsterDef& Def)
{
	RunAnim32 = Def.Run; RunSpeed32 = Def.Run ? Def.RunSpeed : 0.f; RunClip32 = FMath::Max(Def.RunClipSpeed, 10.f);
	TurnRate32 = Def.TurnRate; Side32 = Def.Side; Foes32 = Def.Foes; SideSight32 = Def.SideSight; SideBlow32 = Def.SideBlow; bFlees32 = Def.bFlees; RoarClip32 = Def.RoarClip;
	Rests32.Reset(); for (UAnimationAsset* A : Def.Rests) if (A) Rests32.Add(A);
	Body32.Reset();
	for (int32 I = 0; I < Def.BodyBones.Num(); ++I)
		if (Def.BodyRadii.IsValidIndex(I) && GetMesh()->GetBoneIndex(Def.BodyBones[I]) != INDEX_NONE) Body32.Add({ Def.BodyBones[I], Def.BodyRadii[I] });
	if (Body32.Num() < Def.BodyBones.Num()) UE_LOG(LogTemp, Warning, TEXT("RDL32b %s: %d of its %d body bones are on its skeleton"), *Def.Name.ToString(), Body32.Num(), Def.BodyBones.Num());
	Arcs32.Reset();
	if (Def.AttackYaws.Num() > 0)
		for (int32 I = 0; I < Def.Attacks.Num(); ++I)
			if (Def.Attacks[I]) Arcs32.Add(FVector2f(Def.AttackYaws.IsValidIndex(I) ? Def.AttackYaws[I] : 0.f, Def.AttackArcs.IsValidIndex(I) ? Def.AttackArcs[I] : 120.f));
	bNew32 = RunAnim32 || Body32.Num() > 0 || Side32 != NAME_None;
	bBlend32 = RunAnim32 != nullptr || Def.Foe34.bFixed;          // (the list of 2026-12-28, PR 12: a gun on its feet turns a bone of its own)
	if (bBlend32) GetMesh()->SetAnimInstanceClass(URDHorseAnimInstance::StaticClass());
	if (Def.Leash > 0.f) WildLeash = Def.Leash;
	if (TurnRate32 > 0.f) GetCharacterMovement()->RotationRate = FRotator(0, TurnRate32, 0);
	if (RunSpeed32 > 0.f) GetCharacterMovement()->MaxAcceleration = FMath::Max(600.f, RunSpeed32 * 1.2f);
}

// ------------------------------------------------------------------------------------------------ its clips
void ARDMonster::Clip32(UAnimationAsset* A, bool bLoop, float Blend, float Start, float Rate)
{
	if (!A) return;
	URDHorseAnimInstance* I = bBlend32 ? Cast<URDHorseAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
	if (!I) { GetMesh()->PlayAnimation(A, bLoop); return; }
	I->PlayClip(Cast<UAnimSequenceBase>(A), bLoop, Rate, Blend, Start);
}

void ARDMonster::ClipRate32(float Rate)
{
	if (URDHorseAnimInstance* I = bBlend32 ? Cast<URDHorseAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr) I->SetClipRate(Rate);
	else GetMesh()->SetPlayRate(Rate);
}

UAnimationAsset* ARDMonster::ClipNow32() const
{
	if (const URDHorseAnimInstance* I = bBlend32 ? Cast<URDHorseAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr) return I->GetClip();
	const UAnimSingleNodeInstance* S = GetMesh()->GetSingleNodeInstance();
	return S ? S->GetAnimationAsset() : nullptr;
}

bool ARDMonster::WantsRun32() const
{
	if (!RunAnim32 || RunSpeed32 <= 0.f) return false;
	// (into the run a third of the way from its walk to its run, back out of it a little lower: no flicker between the two)
	const float V = GetVelocity().Size2D(), At = FMath::Lerp(WalkSpeed, RunSpeed32 * SpeedScale, 0.35f);
	return V > At * (bRunning32 ? 0.85f : 1.05f);
}

void ARDMonster::GaitRate32(float Speed, float MaxRate)
{
	ClipRate32(FMath::Clamp(Speed / (bRunning32 ? RunClip32 : ClipSpeed), 0.4f, MaxRate));
}

// ------------------------------------------------------------------------------------------------ its body
bool ARDMonster::HasBody32() const
{
	return Body32.Num() > 0 && CVarRDBodyBones32.GetValueOnGameThread() != 0;
}

bool ARDMonster::BodyNear32(const FVector& From, float Zr, FVector& D, float& Dist, FVector* At) const
{
	if (!HasBody32()) return false;
	const USkeletalMeshComponent* M = GetMesh();
	const float Sc = M->GetComponentScale().X;
	bool bNear = false;
	for (const FBall32& B : Body32)
	{
		const FVector C = M->GetBoneLocation(B.Bone); const float Rr = B.R * Sc;
		if (FMath::Abs(C.Z - From.Z) - Rr > Zr) continue;
		const FVector E = (C - From) * FVector(1, 1, 0); const float G = E.Size() - Rr;
		if (G >= Dist) continue;
		Dist = G; D = E; bNear = true;
		if (At) *At = C + (From - C).GetSafeNormal() * Rr;
	}
	return bNear;
}

float ARDMonster::Gap2D32(const FVector& At) const
{
	float G = FVector::Dist2D(GetActorLocation(), At) - GetCapsuleComponent()->GetScaledCapsuleRadius();
	FVector D; BodyNear32(At, 320.f, D, G);
	return G;
}

bool ARDMonster::BodyOnSegment32(const FVector& A, const FVector& B, float Pad, float& T, FVector& At) const
{
	const USkeletalMeshComponent* M = GetMesh(); const float Sc = M->GetComponentScale().X;
	const FVector S = B - A; const float L2 = FMath::Max(S.SizeSquared(), 1e-4);
	T = 2.f;
	for (const FBall32& Bl : Body32)
	{
		const FVector C = M->GetBoneLocation(Bl.Bone); const float Rr = Bl.R * Sc;
		const float U = FMath::Clamp(FVector::DotProduct(C - A, S) / L2, 0.0, 1.0); const FVector P = A + S * U;
		if (U < T && FVector::Dist(P, C) < Rr + Pad) { T = U; At = C + (P - C).GetSafeNormal(1e-4, -S.GetSafeNormal()) * Rr * 0.9f; }
	}
	return T <= 1.f;
}

void ARDMonster::PushHer32(float Dt)
{
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	ACharacter* Her = Pc ? Cast<ACharacter>(Pc->GetOwner()) : nullptr;
	if (bDead || bAlly || !HasBody32() || !Her || Pc->IsDead() || !Her->GetActorEnableCollision()) return;
	const FBoxSphereBounds Bd = GetMesh()->Bounds; const FVector L = Her->GetActorLocation();
	if (FVector::Dist2D(Bd.Origin, L) > Bd.SphereRadius + 100.f) { PinnedT32 = 0.f; return; }
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < LetUntil32) return;
	const float Hr = Her->GetCapsuleComponent()->GetScaledCapsuleRadius(), Hh = Her->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const USkeletalMeshComponent* M = GetMesh(); const float Sc = M->GetComponentScale().X;
	FVector Mv = FVector::ZeroVector; float Deep = 0.f;
	for (const FBall32& B : Body32)
	{
		const FVector C = M->GetBoneLocation(B.Bone);
		const FVector P(L.X, L.Y, FMath::Clamp(C.Z, L.Z - Hh + Hr, L.Z + Hh - Hr));
		const float In = B.R * Sc * 0.9f + Hr - FVector::Dist(P, C);
		if (In <= 0.f) continue;
		FVector E = (P - C) * FVector(1, 1, 0);
		if (E.SizeSquared() < 4.f) E = -Her->GetActorForwardVector();
		Mv += E.GetSafeNormal2D() * In; Deep = FMath::Max(Deep, In);
	}
	if (Deep <= 0.f) { PinnedT32 = FMath::Max(0.f, PinnedT32 - Dt); return; }
	Mv = Mv.GetSafeNormal2D() * FMath::Min(Deep, 900.f * Dt);
	FHitResult H; const FVector Was = L;
	Her->AddActorWorldOffset(Mv, true, &H);
	// (a slope is walked up, a wall is not)
	if (H.bBlockingHit && H.ImpactNormal.Z > 0.6f)
	{
		const FVector Up = FVector::VectorPlaneProject(Mv * (1.f - H.Time), H.ImpactNormal) + FVector(0, 0, 0.5f);
		Her->AddActorWorldOffset(Up, true, &H);
	}
	// (held there by something solid: she passes through it for a moment)
	const float Got = FVector::Dist2D(Her->GetActorLocation(), Was); PushedCm32 += Got;
	PinnedT32 = Got < Mv.Size2D() * 0.3f ? PinnedT32 + Dt : FMath::Max(0.f, PinnedT32 - Dt);
	if (PinnedT32 > 0.35f) { PinnedT32 = 0.f; LetUntil32 = Now + 1.5f; ++LetBy32; }
}

// ------------------------------------------------------------------------------------------------ its blows
bool ARDMonster::BlowReaches32(const FVector& D) const
{
	const FVector N = D.GetSafeNormal();
	if (Arcs32.Num() == 0 || !Arcs32.IsValidIndex(SwingK32)) return FVector::DotProduct(N, GetActorForwardVector()) > 0.3f;
	const float Off = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw + Arcs32[SwingK32].X, (float)N.Rotation().Yaw);
	return FMath::Abs(Off) <= Arcs32[SwingK32].Y * 0.5f + 15.f;
}

int32 ARDMonster::PickArc32(const FVector& D)
{
	TArray<int32, TInlineAllocator<8>> In;
	const float Yaw = D.Rotation().Yaw;
	for (int32 I = 0; I < Arcs32.Num() && I < AttackAnims.Num(); ++I)
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw + Arcs32[I].X, Yaw)) <= Arcs32[I].Y * 0.5f) In.Add(I);
	return In.Num() == 0 ? -1 : In[In.Num() == 1 || AttackCooldown > 0.f ? 0 : R.RandRange(0, In.Num() - 1)];
}

FVector ARDMonster::ArcWay32(const FVector& D) const
{
	// (turned head on, a kind that strikes only behind it or beside it never struck: 888 dinos32, w32b's Stegosaurus and Ankylosaurus)
	float Best = 1e9f, Way = 0.f; const float Yaw = D.Rotation().Yaw;
	for (int32 I = 0; I < Arcs32.Num() && I < AttackAnims.Num(); ++I)
	{
		const float Off = FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw + Arcs32[I].X, Yaw));
		if (Off < Best) { Best = Off; Way = Arcs32[I].X; }
	}
	return Arcs32.Num() == 0 ? D : D.RotateAngleAxis(-Way, FVector::UpVector);
}

// ------------------------------------------------------------------------------------------------ sides and herds
int32 ARDDungeonGenerator::CountSideFights32() const
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - SideFightsAt32 < 0.5f && Now >= SideFightsAt32) return SideFights32;
	SideFightsAt32 = Now; SideFights32 = 0;
	for (const ARDMonster* M : GetMonsters())
		if (M && !M->IsDead() && !M->IsAlly()) if (const ARDMonster* F = Cast<ARDMonster>(M->GetCurrentFoe()); F && !F->IsAlly()) ++SideFights32;
	return SideFights32;
}

bool ARDMonster::FightsSide32(const ARDMonster* Other) const
{
	return Other && Other != this && !Other->IsAlly() && Other->Side32 != NAME_None && Foes32.Contains(Other->Side32);
}

AActor* ARDMonster::SideFoe32(float BestD) const
{
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const bool bSides = CVarRDSideFights32.GetValueOnGameThread() > 0 && !(G && G->bBunker34);          // (list 34, PR 12: who shares a bunker does not fight before she comes)
	if (!G) return nullptr;
	const FVector L = GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds();
	// (the one that struck it or its herd, for 20 s, while it is not too far)
	if (AActor* S = Striker32.Get(); S && Now - StruckAt32 < 20.f && FVector::Dist2D(S->GetActorLocation(), L) < FMath::Max(SideSight32 * 1.5f, 3000.f))
	{
		const ARDMonster* Sm = Cast<ARDMonster>(S);
		if (Sm ? bSides && !Sm->IsDead() : bPassive18) return S;          // (she struck a grazer: it fights back whatever the switch says)
	}
	if (!bSides || bPassive18 || Foes32.Num() == 0) return nullptr;
	// (else the nearest of a side it fights, looked for twice a second)
	if (Now >= SideNext32)
	{
		SideNext32 = Now + 0.4f + 0.2f * FMath::Frac(GetUniqueID() * 0.618034f);
		const ARDMonster* Was = SideCache32.Get(); ARDMonster* Best = nullptr; float Bd = SideSight32;
		for (ARDMonster* M : G->GetMonsters())
		{
			if (!M || M->IsDead() || M->IsBuried29() || !FightsSide32(M)) continue;
			// (the one it is after already is kept while no other is much nearer)
			// (and the weak before the strong: one that is hurt, one that runs (the young, the light), counts as nearer)
			const float Far = FVector::Dist2D(M->GetActorLocation(), L); if (Far >= SideSight32 * (M == Was ? 1.4f : 1.f)) continue;
			const float D = Far * (M == Was ? 0.7f : 1.f) * (M->bFlees32 ? 0.75f : 1.f) * FMath::Lerp(0.6f, 1.f, FMath::Clamp(M->Health / FMath::Max(M->MaxHealth, 1.f), 0.f, 1.f));
			if (D < Bd) { Bd = D; Best = M; }
		}
		if (Best && Best != Was && G->CountSideFights32() >= CVarRDSideFights32.GetValueOnGameThread()) Best = nullptr;
		SideCache32 = Best;
	}
	ARDMonster* F = SideCache32.Get();
	return F && !F->IsDead() && FVector::Dist2D(F->GetActorLocation(), L) < BestD ? F : nullptr;
}

void ARDMonster::Alarm32(AActor* From)
{
	if (Side32 == NAME_None || !From || From == this || bAlly) return;
	const float Now = GetWorld()->GetTimeSeconds();
	auto Wake = [&](ARDMonster* M)
	{
		if (M->bDead) return;
		if (!M->bAggro) { M->Path.Reset(); M->ChaseTimer = 0.f; M->StuckTime = 0.f; }
		M->Striker32 = From; M->StruckAt32 = Now; M->bAggro = true; M->WaitTime = 0.f;
		if (M->bFlees32) { if (Now > M->FleeUntil32) ++M->Flees32; M->FleeUntil32 = Now + 8.f + 3.f * FMath::Frac(M->GetUniqueID() * 0.618034f); }
	};
	const bool bSpread = HerdId32 >= 0 && !(Striker32.Get() == From && Now - StruckAt32 < 1.f);
	Wake(this);
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!bSpread || !G) return;
	// (struck by another monster: those that run all run, of those that fight only as many as the sides' fights leave room for)
	const ARDMonster* Fm = Cast<ARDMonster>(From); int32 Room = Fm && !Fm->IsAlly() ? CVarRDSideFights32.GetValueOnGameThread() - G->CountSideFights32() - 1 : MAX_int32;
	for (ARDMonster* M : G->GetMonsters())
		if (M && M != this && M->HerdId32 == HerdId32 && FVector::Dist2D(M->GetActorLocation(), GetActorLocation()) < 8000.f)
			if (M->bFlees32 || M->GetCurrentFoe() || --Room >= 0) Wake(M);
}

bool ARDMonster::IsBusyElsewhere32() const
{
	const ARDMonster* F = Cast<ARDMonster>(CurrentFoe.Get());
	return (F && !F->IsAlly()) || (GetWorld() && GetWorld()->GetTimeSeconds() < FleeUntil32);
}

bool ARDDungeonGenerator::ShotHitsSide32(ARDMonster* From, const FVector& A, const FVector& B, float Pad, float Damage, FVector& EndAt)
{
	// (a raider's rounds went through the zombies they were aimed at, and hurt none: the review of 2026-12-26)
	if (!IsValid(From) || From->Side32 == NAME_None || CVarRDSideFights32.GetValueOnGameThread() <= 0) return false;
	ARDMonster* Best = nullptr; float Bt = 2.f; FVector At = B;
	for (ARDMonster* M : GetMonsters())
	{
		if (!IsValid(M) || M == From || M->IsDead() || M->bCaged || M->IsBuried29() || !(From->FightsSide32(M) || M->FightsSide32(From))) continue;
		float T = 2.f; FVector P = B;
		if (M->HasBody32()) { if (!M->BodyOnSegment32(A, B, Pad, T, P)) continue; }
		else
		{
			const UCapsuleComponent* Cap = M->GetCapsuleComponent(); const float Cr = Cap->GetScaledCapsuleRadius(), H = FMath::Max(Cap->GetScaledCapsuleHalfHeight() - Cr, 0.f); const FVector C = M->GetActorLocation(); FVector Q;
			FMath::SegmentDistToSegmentSafe(A, B, C - FVector(0, 0, H), C + FVector(0, 0, H), P, Q);
			if (FVector::Dist(P, Q) > Cr + Pad) continue;
			T = FVector::Dist(A, P) / FMath::Max(FVector::Dist(A, B), 1.0);
		}
		if (T < Bt) { Bt = T; Best = M; At = P; }
	}
	if (!Best) return false;
	{ TGuardValue<bool> Ng(bNotHerKill14, true); ++From->SideBlows32; Best->ApplyDamageAt(Damage * From->SideBlow32, From, &At); }
	Best->Alarm32(From); EndAt = At; return true;
}

bool ARDMonster::TickFlee32(float Dt)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now >= FleeUntil32)
	{
		if (FleeUntil32 > 0.f && bAggro) { bAggro = false; FleeUntil32 = -100.f; Striker32 = nullptr; Path.Reset(); WaitTime = 1.5f; GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul(); }
		return false;
	}
	const AActor* S = Striker32.Get();
	const FVector L = GetActorLocation();
	FVector Away = S ? (L - S->GetActorLocation()) * FVector(1, 1, 0) : GetActorForwardVector();
	if (Away.IsNearlyZero(1.f)) Away = GetActorForwardVector();
	Away.Normalize();
	// (held up by a rock or a trunk: round it)
	if (StuckTime > 0.4f) Away = (Away + FVector(-Away.Y, Away.X, 0) * (((int32)(StuckTime / 0.8f)) % 2 ? 1.2f : -1.2f)).GetSafeNormal();
	if (Section && Section->Generator) Away = Section->Generator->LavaSteer29(this, L, Away);
	AttackTime = -1.f; CurrentFoe = nullptr;
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed32(WalkSpeed * 1.8f) * SpeedMul();
	AddMovementInput(Away, 1.f);
	const float V = GetVelocity().Size2D();
	SetWalkingAnim(V > 25.f);
	if (bWalkingAnim) GaitRate32(V, 2.2f);
	StuckTime = FVector::Dist2D(L, LastPos) < 30.f * Dt ? StuckTime + Dt : FMath::Max(0.f, StuckTime - Dt);
	LastPos = L;
	return true;
}

// ------------------------------------------------------------------------------------------------ standing, and far off
void ARDMonster::TickRest32(float Dt)
{
	if (bWalkingAnim) { RestLeft32 = 0.f; return; }
	if (RestLeft32 > 0.f)
	{
		if ((RestLeft32 -= Dt) <= 0.f) { Clip32(IdleAnim, true, 0.4f); RestLeft32 = -SR.FRandRange(1.f, 4.f); }
		return;
	}
	if (RestLeft32 < 0.f) { RestLeft32 = FMath::Min(0.f, RestLeft32 + Dt); return; }
	UAnimationAsset* A = Rests32[SR.RandRange(0, Rests32.Num() - 1)];
	const float Len = RDClipLength(A) * (float)SR.RandRange(1, 3);
	Clip32(A, true, 0.4f);
	RestLeft32 = Len; WaitTime = FMath::Max(WaitTime, Len + 0.5f);
}

void ARDMonster::TickFar32(float Dt)
{
	if (bDead || (FarNext32 -= Dt) > 0.f) return;
	FarNext32 = 0.4f;
	const APlayerCameraManager* Cm = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const float D = Cm ? FVector::Dist(Cm->GetCameraLocation(), GetMesh()->Bounds.Origin) - GetMesh()->Bounds.SphereRadius * 0.5f : 0.f;
	const int32 Mode = CVarRDFarPose32.GetValueOnGameThread() == 0 || D < 3500.f ? 0 : D < 9000.f ? 1 : D < 20000.f ? 2 : 3;
	const bool bWalk34 = GetVelocity().Size2D() >= 10.f;          // (the list of 2026-12-28, PR 8: a walker's pose as often as it moves)
	if (Mode == FarMode32 && bWalk34 == bFarWalk34) return;
	FarMode32 = Mode; bFarWalk34 = bWalk34;
	static const float Iv[4] = { 0.f, 1.f / 20.f, 1.f / 8.f, 1.f / 3.f };
	GetMesh()->SetComponentTickInterval(FarInterval34(Mode, Iv[Mode]));
	GetMesh()->VisibilityBasedAnimTickOption = Mode == 0 ? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones : EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}

// ------------------------------------------------------------------------------------------------ the tests
FString ARDMonster::GetLine32() const
{
	const UAnimationAsset* C = ClipNow32();
	return FString::Printf(TEXT("%s|%d|%s|%d|%.0f|%s|%d|%d|%s|%d|%d|%.2f|%d|%d|%.0f|%d"), *Side32.ToString(), HerdId32, *CombatBranch.ToString(), (int32)bRunning32, GetVelocity().Size2D(), C ? *C->GetName() : TEXT("-"),
		FarMode32, HasBody32() ? Body32.Num() : 0, Striker32.IsValid() ? *Striker32->GetName() : TEXT("-"), (int32)bAggro, (int32)IsPeaceful18(), PinnedT32, SideBlows32, Flees32, PushedCm32, LetBy32);
}

TArray<FString> ARDMonster::GetBalls32() const
{
	TArray<FString> Out; const USkeletalMeshComponent* M = GetMesh();
	for (const FBall32& B : Body32) { const FVector C = M->GetBoneLocation(B.Bone); Out.Add(FString::Printf(TEXT("%.1f|%.1f|%.1f|%.1f"), C.X, C.Y, C.Z, B.R * M->GetComponentScale().X)); }
	return Out;
}