// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 12: who lives in the bunkers. Eight kinds made in Blender
// (pipeline/blender_numpy/bunkerfoes34.py; 988 foes, SourceArt/list34/bunker_foes34.json) beside the wasteland's lost, the soldiers and the aliens. What they do
// that no monster did (FRDFoe34, every field off by default):
//   - ONE BURSTS (the spore carrier; a drone's and a gun's last spark is the same with nothing in it): BurstAfter seconds after it is killed, long enough to step
//     back; what stands near it is hurt too, and counted hers.
//   - ONE HOLDS A SHIELD (the warden): most of a hit from before it is stopped, with a clang and no wound; it is open behind, at its sides, while it is stunned and
//     while its baton falls.
//   - TWO ARE MACHINES (the sentry gun, the spider drone): sparks for blood; they leave their wrecks as the dead leave their bodies.
//   - ONE STANDS ON ITS FEET (the sentry gun): its swivel turns at her about its own axis; it never takes a step, and it shoots at any distance under its range.
//   - A SHOT OF SEVERAL ROUNDS (the sentry gun, the nail gun): the shot's damage shared by them, each from the barrel's end.
//   - A FLINCH NO SOONER THAN FlinchGap after the last (the chained brute, the machines), and a blow that knocks her down (his chains).
// And the second tier's own lines of kinds, and a bunker's boss: one of these eight by the game's tier, with a name (BunkerDeepLines34, BunkerBossLines34).
#include "RD/RDMonster.h"
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDHorseAnim.h"
#include "RD/RDMistward.h"
#include "RD/RDSection.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDBunkerFoes34, Log, All);

// ------------------------------------------------------------------------------------------------ what it is
void ARDMonster::SetupFoe34(const FRDMonsterDef& Def)
{
	Foe34 = Def.Foe34;
	if (Foe34.bMachine) bMachine32 = true;
	// (nothing to burst with: it never does)
	bBurst34 = Foe34.BurstCm <= 0.f && !Foe34.BurstFx;
	if (!Foe34.MuzzleBone.IsNone() && GetMesh()->GetBoneIndex(Foe34.MuzzleBone) == INDEX_NONE)
	{
		UE_LOG(LogRDBunkerFoes34, Warning, TEXT("RDFOE34 %s: no bone %s for its muzzle"), *Def.Name.ToString(), *Foe34.MuzzleBone.ToString());
		Foe34.MuzzleBone = NAME_None;
	}
	if (Foe34.bFixed && GetMesh()->GetBoneIndex(Foe34.TurnBone) == INDEX_NONE)
		UE_LOG(LogRDBunkerFoes34, Warning, TEXT("RDFOE34 %s: no bone %s to turn"), *Def.Name.ToString(), *Foe34.TurnBone.ToString());
}

// ------------------------------------------------------------------------------------------------ the gun on its feet
FVector ARDMonster::AimWay34() const
{
	return Foe34.bFixed ? FRotator(0.f, GetActorRotation().Yaw + AimYaw34, 0.f).Vector() : GetActorForwardVector();
}

void ARDMonster::TurnTo34(const FVector& Dir, float Dt)
{
	const float Want = FRotator::NormalizeAxis(Dir.Rotation().Yaw - GetActorRotation().Yaw);
	const float Off = FMath::FindDeltaAngleDegrees(AimYaw34, Want), Most = (TurnRate32 > 0.f ? TurnRate32 : 120.f) * Dt;
	AimYaw34 = FRotator::NormalizeAxis(AimYaw34 + FMath::Clamp(Off, -Most, Most));
}

void ARDMonster::TickFoe34(float Dt)
{
	// (left alone it looks ahead again, its idle's own sweep over that)
	if (!bDead && !bAggro && AimYaw34 != 0.f) AimYaw34 = FMath::FInterpConstantTo(AimYaw34, 0.f, Dt, 40.f);
	if (URDHorseAnimInstance* A = Cast<URDHorseAnimInstance>(GetMesh()->GetAnimInstance()))
	{
		A->Turns32.Reset();
		A->Turns32.Add({ Foe34.TurnBone, FQuat(Foe34.TurnAxis.GetSafeNormal(1e-4f, FVector::UpVector), FMath::DegreesToRadians(AimYaw34)) });
	}
}

bool ARDMonster::TickFixed34(AActor* P, const FVector& D, float Dist, float Dz, float Gap, float Dt)
{
	const ARDDungeonGenerator* G = Section->Generator;
	if (bShoots && G->bMonsterRanged && TryShoot(P, D, Dist, Dz, Gap, Dt)) { CombatBranch = TEXT("shoot"); return true; }
	// (between two bursts, or with something in the way: it follows its foe with its barrels)
	CombatBranch = TEXT("aim");
	Face(D, Dt); SetWalkingAnim(true);
	return true;
}

void ARDMonster::TickVolley34(AActor* P)
{
	if (Foe34.Shots <= 1) return;
	if (!bHitDone) { Volley34 = 1; return; }
	if (!bRangedSwing || Volley34 >= Foe34.Shots || AttackTime < AttackHit + Volley34 * FMath::Max(Foe34.ShotGap, 0.02f)) return;
	++Volley34;
	ReleaseShot(P);
}

// ------------------------------------------------------------------------------------------------ struck
float ARDMonster::Shield34(const AActor* From, const FVector* At)
{
	if (!From || Stun > 0.f || (AttackTime >= 0.f && !bRangedSwing && SwingK32 == Foe34.ShieldDown)) return 1.f;
	const FVector Off = (From->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (Off.IsNearlyZero() || FVector::DotProduct(Off, GetActorForwardVector()) < FMath::Cos(FMath::DegreesToRadians(Foe34.ShieldArc))) return 1.f;
	++Blocks34;
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const float Now = GetWorld()->GetTimeSeconds();
	if (G && Now - BlockedAt34 > 0.12f)
	{
		BlockedAt34 = Now;
		const float R0 = GetCapsuleComponent()->GetScaledCapsuleRadius();
		const FVector Where = At ? *At : GetActorLocation() + Off * (R0 + 15.f) + FVector(0, 0, 25.f);
		if (Foe34.SparkFx) RDMSpawnFx(this, Foe34.SparkFx, Where, Off.Rotation(), Foe34.SparkScale, nullptr, false, true);
		G->PlaySoundAt(TEXT("Monster.BunkerWarden.Block"), Where);
	}
	return 1.f - FMath::Clamp(Foe34.ShieldStop, 0.f, 0.95f);
}

bool ARDMonster::TakeFlinch34()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - FlinchAt34 < Foe34.FlinchGap) { ++Poise34; return false; }
	FlinchAt34 = Now;
	return true;
}

void ARDMonster::HitMachine32(const FVector& At)
{
	if (!Foe34.bMachine) return;
	const float Now = GetWorld()->GetTimeSeconds();
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G || (Now - BlockedAt34 < 0.12f && Health > 0.f)) return;
	BlockedAt34 = Now;
	const FVector P = At.IsNearlyZero() ? GetMesh()->Bounds.Origin : At;
	if (Foe34.SparkFx) RDMSpawnFx(this, Foe34.SparkFx, P, (P - GetActorLocation()).Rotation(), Foe34.SparkScale, nullptr, false, true);
	G->PlaySoundAt(Health <= 0.f ? SndDeath : SndHurt, P);
	VoiceTimer = FMath::Max(VoiceTimer, 2.f);
}

// ------------------------------------------------------------------------------------------------ it bursts
void ARDMonster::Burst34()
{
	bBurst34 = true;
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G) return;
	++Bursts34;
	const FVector C = GetMesh()->Bounds.Origin;
	if (Foe34.BurstFx) RDMSpawnFx(this, Foe34.BurstFx, C, FRotator::ZeroRotator, Foe34.BurstFxScale, nullptr, false, true);
	G->PlaySoundAt(FName(*(SndDeath.ToString().Replace(TEXT(".Death"), TEXT(".Burst")))), C);
	if (Foe34.BurstCm <= 0.f || bAlly) return;
	TGuardValue<ERDDamageType> Type(BlowType29, Foe34.BurstType != ERDDamageType::None ? Foe34.BurstType : BlowType29);
	// (a wall between them stops it)
	auto Reaches = [&](const AActor* A) -> bool
	{
		FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDBurst34), false, this); Q.AddIgnoredActor(A);
		return !GetWorld()->LineTraceSingleByObjectType(H, C + FVector(0, 0, 40.f), A->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
	};
	auto Hurt = [&](float D) { return Damage * Foe34.BurstShare * (1.f - 0.6f * D / Foe34.BurstCm); };
	if (URDCombatComponent* Pc = G->GetPlayerCombat(); Pc && Pc->GetOwner() && !Pc->IsDead())
	{
		const float D = FVector::Dist(Pc->GetOwner()->GetActorLocation(), C);
		if (D < Foe34.BurstCm && Reaches(Pc->GetOwner()))
		{
			++BurstHer34;
			const float Dmg = Hurt(D);
			Pc->ApplyDamage(Dmg, this);
			if (Ability != ERDMonsterAbility::None && !Pc->bLastBlowAbsorbed && !Pc->IsDead()) Pc->ApplyMonsterAbility(Ability, AbilityPower, Dmg);
		}
	}
	for (ARDMonster* M : G->GetMonsters())
	{
		if (!M || M == this || M->IsDead()) continue;
		const float D = FVector::Dist(M->GetActorLocation(), C);
		if (D < Foe34.BurstCm && Reaches(M)) { ++BurstOthers34; M->ApplyDamageAt(Hurt(D), this, nullptr); }
	}
	UE_LOG(LogRDBunkerFoes34, Verbose, TEXT("RDFOE34 %s burst: her %d, others %d"), *MonsterName.ToString(), BurstHer34, BurstOthers34);
}

FString ARDMonster::GetFoeLine34() const
{
	const FVector M = ShotMuzzle(), W = AimWay34();
	return FString::Printf(TEXT("%d|%d|%d|%d|%.1f|%d|%d|%d|%.1f %.1f %.1f|%.3f %.3f %.3f|%d|%d"), Bursts34, Blocks34, Foe34.bMachine ? 1 : 0, Foe34.bFixed ? 1 : 0,
		FRotator::NormalizeAxis(GetActorRotation().Yaw + AimYaw34), Volley34, Poise34, Knocks34, M.X, M.Y, M.Z, W.X, W.Y, W.Z, BurstHer34, BurstOthers34);
}

// ------------------------------------------------------------------------------------------------ a bunker's boss
int32 ARDDungeonGenerator::BunkerBoss34(int32 GameTier, FString& Name, FVector& Mul) const
{
	for (const FString& L : BunkerBossLines34)
	{
		TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() < 4 || GameTier < FCString::Atoi(*F[0]) || GameTier > FCString::Atoi(*F[1])) continue;
		const int32 K = Monsters.IndexOfByPredicate([&F](const FRDMonsterDef& D) { return D.Mesh && D.Name.ToString() == F[2]; });
		if (K == INDEX_NONE) { UE_LOG(LogRDBunkerFoes34, Warning, TEXT("RDFOE34 no kind %s for the boss of tier %d"), *F[2], GameTier); continue; }
		Name = F[3];
		auto Num = [&F](int32 I) { const float V = F.IsValidIndex(I) ? FCString::Atof(*F[I]) : 1.f; return V > 0.f ? V : 1.f; };
		Mul = FVector(Num(4), Num(5), Num(6));
		return K;
	}
	return -1;
}

FString ARDDungeonGenerator::GetBunkerBoss34(int32 GameTier) const
{
	FString Name; FVector Mul = FVector::OneVector;
	const int32 K = BunkerBoss34(GameTier, Name, Mul);
	return K < 0 ? FString(TEXT("none")) : FString::Printf(TEXT("%s|%s|%.2f|%.2f|%.2f"), *Monsters[K].Name.ToString(), *Name, Mul.X, Mul.Y, Mul.Z);
}