// The list of 2026-12-25 (docs/improvements32.txt, docs/improvements32_plan.md), PR 11: survivors in arms. A kind with a firearm in its hand (FRDMonsterDef::Gun32
// beside its WeaponMesh; 985 survivors writes them):
//   - its shot leaves the barrel's end (ShotMuzzle), each gun with its own spread, pellets, sound, magazine and reload; its damage is the shot's, shared by the pellets;
//   - it keeps its distance (Keep) by walking, never by a blink; when its magazine is empty, or it is struck, it goes behind a thing that stands near (traced: what hides
//     its chest from its foe's eyes there, with a step to a side from which it sees the foe again), reloads there, steps out and shoots;
//   - rd.Guns32 0: every gunner shoots from where every other kind's shot leaves, with no reload and no cover.
#include "RDMonster.h"
#include "RDDungeonGenerator.h"
#include "RDSection.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDGuns32(TEXT("rd.Guns32"), 1, TEXT("The survivors' guns: shots from the barrel's end, reloads and cover (1), or as every other kind's shot (0): asked as one is laid"));
	enum : int32 { RDL32fOpen = 0, RDL32fTo = 1, RDL32fBehind = 2, RDL32fPeek = 3 };
	/** what stands still in the world between two points (pawns and moving things aside) */
	bool RDL32fBlocked(const UWorld* W, const FVector& A, const FVector& B, const AActor* Self, const AActor* Other)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCover32), false, Self);
		if (Other) Q.AddIgnoredActor(Other);
		FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_WorldDynamic);
		return W->LineTraceTestByObjectType(A, B, O, Q);
	}
}

void ARDMonster::SetupGun32(const FRDMonsterDef& Def, UStaticMeshComponent* Weapon)
{
	Gun32 = Def.Gun32; GunMesh32 = nullptr;
	if (Gun32.Muzzle.IsZero() || !Weapon || CVarRDGuns32.GetValueOnGameThread() == 0) return;
	GunMesh32 = Weapon; GunLeft32 = FMath::Max(Gun32.Magazine, 0);
}

bool ARDMonster::GunMuzzle32(FVector& At, FVector& Way) const
{
	if (!HasGun32()) return false;
	const FTransform T = GunMesh32->GetComponentTransform();
	At = T.TransformPosition(Gun32.Muzzle); Way = T.GetUnitAxis(EAxis::X);
	return true;
}

void ARDMonster::FireGun32(ARDDungeonGenerator* G, const FVector& From, const FVector& Aim)
{
	const int32 N = FMath::Clamp(Gun32.Pellets, 1, 12);
	const FVector Way = (Aim - From).GetSafeNormal();
	const float Far = FMath::Max((float)FVector::Dist(From, Aim), 100.f), Part = GetShotDamage() / N;
	const FRotationMatrix M(Way.Rotation());
	// (the spread a hash of its shots: never a draw of the play's streams)
	for (int32 I = 0; I < N; ++I)
	{
		const uint32 H = HashCombine(GetUniqueID(), (uint32)(++GunPellets32) * 2654435761u);
		const float A = 2.f * PI * (float)(H % 4096u) / 4096.f, S = FMath::Tan(FMath::DegreesToRadians(Gun32.Spread)) * FMath::Sqrt((float)((H >> 12) % 4096u) / 4096.f) * Far;
		const FVector At = Aim + M.GetUnitAxis(EAxis::Y) * (FMath::Cos(A) * S) + M.GetUnitAxis(EAxis::Z) * (FMath::Sin(A) * S);
		G->FireMonsterShot(this, From, At, RangedSpeed, Part, RangedRange * 1.3f, RangedFx, RangedHitFx, RangedFxScale, RangedTheme);
	}
	ShotFrom32 = From; ShotWay32 = Way; ++GunShots32;
	if (!Gun32.ShotSound.IsNone()) G->PlaySoundAt(Gun32.ShotSound, From);
	if (Gun32.Magazine > 0 && --GunLeft32 <= 0) { ReloadLeft32 = FMath::Max(Gun32.Reload, 0.1f); CoverWait32 = 0.f; }
}

bool ARDMonster::FindCover32(const FVector& Foe, FVector& Behind, FVector& Peek, bool& bRound) const
{
	// (behind the things that stand round it: 20 points at fixed distances missed a wall 5 m off: 888 survivors32, f32e)
	const UWorld* W = GetWorld();
	const FVector L = GetActorLocation(), Eye = Foe + FVector(0, 0, 40.f), Off = ((L - Foe) * FVector(1, 1, 0)).GetSafeNormal();
	const float Hh = GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Rr = GetCapsuleComponent()->GetScaledCapsuleRadius() + 5.f;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCoverGround32), false, this); Q.AddIgnoredActor(CurrentFoe.Get());
	FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic); O.AddObjectTypesToQuery(ECC_WorldDynamic);
	// (a band struck in a ruin all look at once: none asks more than 500 questions, each beginning another way)
	int32 Asked = 0;
	auto Stand = [&](FVector& C) -> bool
	{
		// (the ground there, no more than a step a metre up or down; nothing in its body's way there)
		Asked += 3;
		FHitResult H; if (!W->LineTraceSingleByObjectType(H, C + FVector(0, 0, 60.f), C - FVector(0, 0, 500.f), FCollisionObjectQueryParams(ECC_WorldStatic), Q) || H.bStartPenetrating) return false;
		C.Z = H.ImpactPoint.Z + Hh; return FMath::Abs(C.Z - L.Z) < FVector::Dist2D(C, L) * 0.5f + 30.f && H.ImpactNormal.Z > 0.75f && !W->OverlapAnyTestByObjectType(C + FVector(0, 0, 15.f), FQuat::Identity, O, FCollisionShape::MakeSphere(Rr), Q);
	};
	float Best = 1e9f; const int32 I0 = (int32)(GetUniqueID() % 24u);
	for (int32 I = 0; I < 24 && Asked < 500; ++I)
	{
		const float A = 2.f * PI * ((I + I0) % 24) / 24.f; ++Asked; const FVector To0 = L - FVector(0, 0, Hh * 0.3f); FHitResult Th;
		if (!W->LineTraceSingleByObjectType(Th, To0, To0 + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 1200.f, O, Q) || Th.bStartPenetrating || Th.ImpactNormal.Z > 0.6f) continue;
		for (const float Dq : { 90.f, 180.f, 290.f, 420.f })
		{
			FVector Cc = Th.ImpactPoint + Off * Dq; Cc.Z = L.Z; const float ToFoe = FVector::Dist2D(Cc, Foe);
			if (ToFoe < Gun32.Keep * 0.5f || ToFoe > RangedRange || FVector::Dist2D(Cc, L) >= Best || !Stand(Cc)) continue;
			// (hidden at its chest, by a thing close before it: a hill far off is no cover)
			const FVector Chest = Cc + FVector(0, 0, Hh * 0.35f), To = (Eye - Chest).GetSafeNormal();
			if (!RDL32fBlocked(W, Chest, Chest + To * 320.f, this, nullptr)) continue;
			const bool bStraight = !RDL32fBlocked(W, L, Cc, this, nullptr);
			// (and a step to a side from which it sees its foe; the thing between them, it goes round by that side)
			const FVector Side = FVector::CrossProduct(FVector::UpVector, To).GetSafeNormal2D(); bool bGot = false;
			for (const float S : { 170.f, -170.f, 280.f, -280.f, 400.f, -400.f })
			{
				FVector Pk = Cc + Side * S; Pk.Z = L.Z; if (!Stand(Pk)) continue;
				const FVector Pc = Pk + FVector(0, 0, Hh * 0.35f);
				if (RDL32fBlocked(W, Chest, Pc, this, nullptr) || RDL32fBlocked(W, Pc, Eye, this, CurrentFoe.Get()) || (!bStraight && RDL32fBlocked(W, L, Pk, this, nullptr))) continue;
				const float Cost = (bStraight ? FVector::Dist2D(L, Cc) : FVector::Dist2D(L, Pk) + FMath::Abs(S)) + FMath::Abs(S) * 0.5f; bGot = true;
				if (Cost < Best) { Best = Cost; Behind = Cc; Peek = Pk; bRound = !bStraight; }
				break;
			}
			if (bGot) break;
		}
	}
	return Best < 1e8f;
}

bool ARDMonster::TickGunner32(AActor* P, const FVector& D, float Dist, float Dz, float Gap, float Dt)
{
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G || !G->bMonsterRanged) return false;
	const FVector L = GetActorLocation(), Fw = D.GetSafeNormal2D();
	CoverWait32 = FMath::Max(0.f, CoverWait32 - Dt);
	// (reloading: its sound and clip once, wherever it stands)
	if (ReloadLeft32 > 0.f)
	{
		if (ReloadLeft32 >= Gun32.Reload && AttackTime < 0.f) { if (!Gun32.ReloadSound.IsNone()) G->PlaySoundAt(Gun32.ReloadSound, L); ++Reloads32; }
		ReloadLeft32 -= Dt;
		if (ReloadLeft32 <= 0.f)
		{
			ReloadLeft32 = 0.f; GunLeft32 = Gun32.Magazine;
			if (bReloadClip32 && !bWalkingAnim && IdleAnim) Clip32(IdleAnim, true);
			bReloadClip32 = false;
		}
	}
	// (standing, it reloads with its hands; on the way anywhere it walks as it walks)
	auto Stand = [&]()
	{
		Face(D, Dt);
		if (bWalkingAnim) bReloadClip32 = false;
		SetWalkingAnim(false);
		if (ReloadLeft32 > 0.4f && Gun32.ReloadClip && !bReloadClip32 && AttackTime < 0.f) { Clip32(Gun32.ReloadClip, false); bReloadClip32 = true; }
	};
	if (Gap <= Reach * 0.7f) { CoverState32 = RDL32fOpen; return false; }          // (at arm's length: its blows)
	const float Pace = WalkSpeed * SpeedMul(), Fast = FMath::Max(Pace, RunSpeed32 * SpeedMul());
	auto WalkBy = [&](const FVector& Dir, float Speed)
	{
		GetCharacterMovement()->MaxWalkSpeed = Speed;
		AddMovementInput(G->LavaSteer29(this, L, Dir.GetSafeNormal2D()), 1.f);
		const float Vs = GetVelocity().Size2D();
		SetWalkingAnim(Vs > 25.f);
		if (bWalkingAnim) GaitRate32(Vs, 2.2f);
		StuckTime = FVector::Dist2D(L, LastPos) < 30.f * Dt ? StuckTime + Dt : FMath::Max(0.f, StuckTime - Dt);
		LastPos = L;
	};
	auto Go = [&](const FVector& To, float Speed) { WalkBy(To - L, Speed); };
	// (to cover, when it must reload or has just been struck)
	const bool bStruck = GetWorld()->GetTimeSeconds() - LastHurtTime < 1.f;
	if (CoverState32 == RDL32fOpen && Gun32.bCover && CoverWait32 <= 0.f && (ReloadLeft32 > 0.8f || bStruck))
	{
		CoverWait32 = 4.f;
		if (FindCover32(P->GetActorLocation(), CoverAt32, PeekAt32, bCoverRound32)) { CoverState32 = RDL32fTo; CoverGo32 = 6.f; }
	}
	if (CoverState32 != RDL32fOpen)
	{
		CoverGo32 -= Dt;
		const bool bAt = FVector::Dist2D(L, CoverState32 == RDL32fPeek || (CoverState32 == RDL32fTo && bCoverRound32) ? PeekAt32 : CoverAt32) < 60.f;
		if (CoverGo32 <= 0.f || StuckTime > 0.8f) { CoverState32 = RDL32fOpen; StuckTime = 0.f; }
		else if (CoverState32 == RDL32fTo)
		{
			CombatBranch = TEXT("to_cover32");
			if (!bAt) { Go(bCoverRound32 ? PeekAt32 : CoverAt32, Fast); return true; }
			if (bCoverRound32) { bCoverRound32 = false; Go(CoverAt32, Fast); return true; }
			CoverState32 = RDL32fBehind; CoverGo32 = 8.f;
		}
		if (CoverState32 == RDL32fBehind)
		{
			CombatBranch = TEXT("cover32"); CoverTime32 += Dt;
			Stand();
			if (ReloadLeft32 <= 0.f && RangedWaitLeft <= 0.4f) { CoverState32 = RDL32fPeek; CoverGo32 = 4.f; }
			return true;
		}
		if (CoverState32 == RDL32fPeek)
		{
			if (TryShoot(P, D, Dist, Dz, Gap, Dt)) { CombatBranch = TEXT("shoot"); if (AttackTime >= 0.f) { CoverState32 = RDL32fOpen; CoverWait32 = 1.5f; } return true; }
			CombatBranch = TEXT("peek32");
			if (!bAt) { Go(PeekAt32, Pace); return true; }
			CoverState32 = RDL32fOpen;
		}
	}
	if (TryShoot(P, D, Dist, Dz, Gap, Dt)) { CombatBranch = TEXT("shoot"); return true; }
	const float Keep = FMath::Min(Gun32.Keep, RangedRange * 0.85f);
	if (Dist < Keep * 0.8f) { CombatBranch = TEXT("back32"); WalkBy(-Fw, Dist < Keep * 0.45f ? Fast : Pace); return true; }
	if (Dist <= RangedRange * 0.95f && (RangedWaitLeft > 0.f || ReloadLeft32 > 0.f)) { CombatBranch = TEXT("keep32"); Stand(); return true; }
	return false;          // (too far, or no sight of its foe: it comes on)
}

FString ARDMonster::GetGunLine32() const
{
	FVector A = FVector::ZeroVector, W = FVector::ZeroVector; GunMuzzle32(A, W);
	auto S = [](const FVector& V, int32 Dg) { return FString::Printf(TEXT("%.*f %.*f %.*f"), Dg, V.X, Dg, V.Y, Dg, V.Z); };
	return FString::Printf(TEXT("%d|%d|%d|%d|%.2f|%d|%.1f|%s|%s|%s|%s|%s"), GunShots32, GunPellets32, GunLeft32, Reloads32, ReloadLeft32, CoverState32, CoverTime32, *S(A, 1), *S(W, 3), *S(ShotFrom32, 1), *S(ShotWay32, 3), *S(CoverAt32, 1));
}