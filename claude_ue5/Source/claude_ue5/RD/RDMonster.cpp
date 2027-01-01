#include "RD/RDMonster.h"
#include "RD/RDRogue12.h"
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDArmour35.h"
#include "RD/RDCombat.h"
#include "RD/RDBlood.h"
#include "RD/RDTown.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"

uint32 ARDMonster::NextSimId = 0;

ARDMonster::ARDMonster()
{
	if (NextSimId && !HasAnyFlags(RF_ClassDefaultObject)) SimId = NextSimId++;
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* CM = GetCharacterMovement();
	CM->bRunPhysicsWithNoController = true;
	CM->bOrientRotationToMovement = true;
	CM->RotationRate = FRotator(0, 220, 0);
	CM->MaxWalkSpeed = 140.f;
	CM->MaxAcceleration = 600.f;
	CM->BrakingDecelerationWalking = 600.f;
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
}

float RDClipLength(const UAnimationAsset* A)
{
	const UAnimSequenceBase* S = Cast<UAnimSequenceBase>(A);
	return S ? S->GetPlayLength() : 1.f;
}

void ARDMonster::Setup(ARDSection* InSection, const FRDMonsterDef& Def, int32 InSeed)
{
	Section = InSection; MonsterName = Def.Name;
	if (Section && Section->Generator && !Section->Generator->bMonstersBlockPawns)
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	// (the list of 2026-11-20: her allies are RDAlly objects, solid to her; a monster passes them as before)
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_RDAlly, ECR_Overlap);
	R.Initialize(InSeed);
	GetCapsuleComponent()->SetCapsuleSize(Def.CapsuleRadius, Def.CapsuleHalfHeight);
	USkeletalMeshComponent* M = GetMesh();
	M->SetSkeletalMesh(Def.Mesh);
	M->SetRelativeLocationAndRotation(FVector(0, 0, Def.MeshZ), FRotator(0, Def.MeshYaw, 0));
	M->SetRelativeScale3D(FVector(Def.Scale));
	// (a kind's own look over its mesh's (2026-11-07: The War Engine's iron golem, the Stone Golem in iron))
	if (Def.Material) for (int32 Sl = 0; Sl < M->GetNumMaterials(); ++Sl) M->SetMaterial(Sl, Def.Material);
	// (the list of 2026-11-22's phase 25: a kind's colour or design, slot by slot)
	for (int32 Sl = 0; Sl < Def.Materials.Num() && Sl < M->GetNumMaterials(); ++Sl) if (Def.Materials[Sl]) M->SetMaterial(Sl, Def.Materials[Sl]);
	Setup32(Def);          // (the list of 2026-12-25, PR 6: before its first clip)
	IdleAnim = Def.Idle; WalkAnim = Def.Walk;
	WalkSpeed = Def.WalkSpeed; ClipSpeed = FMath::Max(Def.WalkClipSpeed, 10.f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	bWalkingAnim = true; SetWalkingAnim(false);
	M->SetPosition(R.FRandRange(0.f, 2.f));
	WaitTime = R.FRandRange(0.5f, 5.f);
	LastPos = StepPos = GetActorLocation();
	SR.Initialize(InSeed ^ 0x2545f491);
	if (!Def.SoundSet.IsNone())
	{
		auto Key = [&Def](const TCHAR* What) { return FName(*FString::Printf(TEXT("Monster.%s.%s"), *Def.SoundSet.ToString(), What)); };
		SndStep = Key(TEXT("Step")); SndHurt = Key(TEXT("Hurt")); SndRoar = Key(TEXT("Roar")); SndAttack = Key(TEXT("Attack")); SndDeath = Key(TEXT("Death")); SndIdle = Key(TEXT("Idle"));
		StepLength = FMath::Max(Def.StepLength, 15.f);
		VoiceTimer = SR.FRandRange(1.f, 9.f);
	}
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	bCombat = G && G->bCombat;
	if (bCombat)
	{
		for (UAnimationAsset* A : Def.Attacks) if (A) { AttackAnims.Add(A); HitTimes.Add(Def.HitTimes.IsValidIndex(AttackAnims.Num() - 1) ? Def.HitTimes[AttackAnims.Num() - 1] : RDClipLength(A) * 0.45f); }
		GetHitAnim = Def.GetHit; DeathAnim = Def.Death;
		float MeanH = 1.f, MeanD = 1.f; G->MeanMonsterFactors(MeanH, MeanD, Section->Coord);
		MaxHealth = Health = FMath::Max(1.f, FMath::RoundToFloat(G->GetMonsterHealth(Section->Coord) * Def.HealthFactor / MeanH));
		Damage = FMath::Max(1.f, FMath::RoundToFloat(G->GetMonsterDamage(Section->Coord) * Def.DamageFactor / MeanD));
		ApplyDifficulty();          // (the list of 2026-11-11: the Escape menu's difficulty)
		Reach = Def.Reach; AttackInterval = Def.AttackInterval;
		AttackCooldown = R.FRandRange(0.f, 0.6f);
		// (it must keep its pose up to date while she fights it at the edge of the view)
		M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		// (level 5: the tier of its rooms makes it faster, quicker to strike, and its ability stronger)
		Tier = G->TierOf(Section->Coord); Ability = Def.Ability; Title = Def.Title;
		if (G->MaxTier > 0)
		{
			SpeedScale = G->TierValueAt(G->TierSpeed, Tier, 1.f);
			WalkSpeed *= SpeedScale; GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
			AttackInterval *= G->TierValueAt(G->TierAttackInterval, Tier, 1.f);
			AbilityPower = Ability == ERDMonsterAbility::None ? 0.f : G->TierValueAt(G->TierAbility, Tier, 1.f);
			MaxChaseScale = SpeedScale;
		}
		SetupRanged(Def);          // (mistward5: its shot, its wait scaled as its blows' interval)
		SetupHeal(Def);            // (the list of 2026-11-22's phase 25: a medic)
		SetupBoss(Def);            // (the final boss: levitating, the beam from above, the lance, wind round its fists)
		SetupTypes29(Def);         // (the list of 2026-12-17, PR 14: its blow's, shot's and beam's damage types)
		SetupResist29(Def);        // (the list of 2026-12-17, PR 15 (RDList29n.cpp): its resistances and weaknesses)
		SetupFoe34(Def);           // (the list of 2026-12-28, PR 12 (RDBunkerFoes34.cpp): a bunker's own kind)
	}
	// (level 5: parts made on its skeleton follow its body; a weapon in its hand)
	for (USkeletalMesh* PartMesh : Def.Parts)
	{
		if (!PartMesh) continue;
		USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(this);
		C->SetSkeletalMeshAsset(PartMesh);
		C->SetupAttachment(M);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		C->SetLeaderPoseComponent(M);
	}
	if (Def.WeaponMesh)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Def.WeaponMesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(M, Def.WeaponBone);
		C->RegisterComponent();
		C->SetRelativeTransform(Def.WeaponGrip);
		SetupGun32(Def, C);          // (the list of 2026-12-25, PR 11: a firearm)
	}
#if WITH_EDITOR
	SetActorLabel(FString::Printf(TEXT("RD_Monster_%s"), *Def.Name.ToString()));
	SetFolderPath(TEXT("RandomDungeon/Monsters"));
#endif
}

void ARDMonster::SetWalkingAnim(bool bWalk)
{
	const bool bRun = bWalk && WantsRun32();          // (the list of 2026-12-25, PR 6: a kind with a run)
	if (bWalk == bWalkingAnim && bRun == bRunning32) return;
	const bool bGait = bWalk && bWalkingAnim;          // (a gait into another: at the same point of the stride)
	bWalkingAnim = bWalk; bRunning32 = bRun;
	UAnimationAsset* A = bRun ? RunAnim32.Get() : bWalk ? WalkAnim.Get() : IdleAnim.Get();
	if (!A) A = IdleAnim ? IdleAnim.Get() : WalkAnim.Get();
	if (A) Clip32(A, true, 0.25f, bGait ? -1.f : 0.f);
}

FIntPoint ARDMonster::WalkableTileAt(const FVector& L) const
{
	FIntPoint T = Section->WorldToLocal(L);
	// pushed off the walkable tiles (next to furniture): the nearest walkable neighbour
	for (int32 D = 1; D <= 2 && !Section->IsWalkable(T); ++D)
		for (int32 Dx = -D; Dx <= D; ++Dx) for (int32 Dy = -D; Dy <= D; ++Dy)
			if (Section->IsWalkable(T + FIntPoint(Dx, Dy))) { T += FIntPoint(Dx, Dy); Dx = Dy = D + 1; }
	return T;
}

void ARDMonster::SetPathFromTiles(const TArray<FIntPoint>& Tiles)
{
	// straighten: skip tile centres while the straight line stays on walkable tiles of the same room / hallway
	auto Clear = [this](FIntPoint A, FIntPoint B)
	{
		const int32 Ra = Section->RoomAtLocal(A);
		if (Ra != Section->RoomAtLocal(B)) return false;
		if (Ra < 0) return false;
		const FVector Pa = Section->LocalToWorld(A), Pb = Section->LocalToWorld(B);
		const int32 Steps = FMath::CeilToInt(FVector::Dist2D(Pa, Pb) / 40.f);
		for (int32 K = 0; K <= Steps; ++K)
		{
			const FVector P = FMath::Lerp(Pa, Pb, (float)K / FMath::Max(Steps, 1));
			for (const FVector& O : { FVector(45, 45, 0), FVector(-45, 45, 0), FVector(45, -45, 0), FVector(-45, -45, 0) })
			{
				const FIntPoint T = Section->WorldToLocal(P + O);
				if (!Section->IsWalkable(T) || Section->RoomAtLocal(T) != Ra) return false;
			}
		}
		return true;
	};
	Path.Reset();
	int32 I = 0;
	while (I < Tiles.Num() - 1)
	{
		int32 J = Tiles.Num() - 1;
		while (J > I + 1 && !Clear(Tiles[I], Tiles[J])) --J;
		Path.Add(Section->LocalToWorld(Tiles[J]));
		I = J;
	}
}

void ARDMonster::CoverRound(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	// (round a lair's cover outside its walls, from From's way round to To's, 40 degrees a step, when they are more than 60 apart)
	if (CoverOutR <= 0.f) return;
	const FVector2D C(HomeAt.X, HomeAt.Y);
	const float Af = FMath::Atan2(From.Y - C.Y, From.X - C.X), At = FMath::Atan2(To.Y - C.Y, To.X - C.X);
	const float D = FMath::FindDeltaAngleRadians(Af, At);
	if (FMath::Abs(D) < FMath::DegreesToRadians(60.f)) return;
	const int32 N = FMath::CeilToInt(FMath::Abs(D) / FMath::DegreesToRadians(40.f));
	const float Rr = CoverOutR + 300.f;
	for (int32 I = 1; I < N; ++I)
	{
		const float A = Af + D * I / N;
		Out.Add(FVector(C.X + FMath::Cos(A) * Rr, C.Y + FMath::Sin(A) * Rr, From.Z));
	}
}

void ARDMonster::PickTrip()
{
	Path.Reset();
	if (!Section) return;
	if (bHold33 || Foe34.bFixed) { Goal = GetActorLocation(); WaitTime = 5.f; return; }          // (the list of 2026-12-26: at its post)
	// (the wilderness: a point round its home, straight there)
	if (bOpenGround)
	{
		const float A = R.FRandRange(0.f, 2.f * PI);
		float D = R.FRandRange(300.f, 1500.f);
		// (a lair's: inside its cover, and in through its opening when it is out of it, round the cover to it first (straight
		// to the opening from the far side ran into the walls: PR #57's review))
		if (CoverR > 0.f)
		{
			D = D / 1500.f * CoverR * 0.6f;
			if (FVector::Dist2D(GetActorLocation(), HomeAt) > CoverOutR) { CoverRound(GetActorLocation(), CoverExit, Path); Path.Add(CoverExit); }
		}
		FVector Trip = HomeAt + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
		// (the list of 2026-12-17, PR 13a: never a point in lava (RDList29l.cpp); with rd.Lava29 0 none is, and no other draw is made)
		if (Section->Generator)
			for (int32 Tr = 0; Tr < 6 && Section->Generator->LavaAtCm29(Trip, 150.f); ++Tr)
			{
				const float A2 = R.FRandRange(0.f, 2.f * PI);
				Trip = HomeAt + FVector(FMath::Cos(A2) * D, FMath::Sin(A2) * D, 0.f);
			}
		Path.Add(Trip);
		Goal = Path.Last(); StuckTime = 0.f;
		return;
	}
	const FIntPoint From = WalkableTileAt(GetActorLocation());
	FIntPoint To = Section->RandomRoomTile(R, Section->RoomAtLocal(From));
	// (Brokenspire: a room's guard walks about its own room only)
	if (HomeRoom >= 0)
	{
		const TArray<FVector> Free = Section->GetRoomFreeTiles(HomeRoom);
		if (Free.Num() == 0) { WaitTime = R.FRandRange(2.f, 4.f); return; }
		To = Section->WorldToLocal(Free[R.RandRange(0, Free.Num() - 1)]);
	}
	TArray<FIntPoint> Tiles;
	if (!Section->FindPath(From, To, Tiles) || Tiles.Num() < 2) { WaitTime = R.FRandRange(1.f, 3.f); return; }
	SetPathFromTiles(Tiles);
	Goal = Path.Last();
	StuckTime = 0.f;
}

bool ARDMonster::WaitForDoor(const FVector& L, const FVector& Dir2)
{
	// (the list of 2026-12-01: a town's cemetery gate, no door edge, pushed open as a door (PR #171's review))
	if (Section->OpenGateAhead21(L, Dir2, 160.f, true) >= 0) { SetWalkingAnim(false); return true; }
	const FIntPoint Cur = Section->WorldToLocal(L);
	const FIntPoint Ahead = Section->WorldToLocal(L + Dir2.GetSafeNormal() * 160.f);
	if (Ahead != Cur && FMath::Abs(Ahead.X - Cur.X) + FMath::Abs(Ahead.Y - Cur.Y) == 1)
	{
		const int32 D = Section->DoorBetween(Cur, Ahead);
		if (D >= 0 && !Section->IsDoorOpenIndex(D))
		{
			// (asked by what the door is doing, not by how far it has got: at 240 ticks a second a leaf has not moved a
			// hundredth by the next tick, and the monster pushed and pulled it for ever)
			if (!Section->IsTargetOpen(true, D)) Section->ToggleDoor(D, L, true);
			SetWalkingAnim(false);
			return true;
		}
	}
	return false;
}

void ARDMonster::Face(const FVector& Dir, float Dt)
{
	if (Dir.IsNearlyZero(1.f)) return;
	if (Foe34.bFixed) { TurnTo34(Dir, Dt); return; }          // (the list of 2026-12-28, PR 12: its gun turns, its feet stay)
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), FRotator(0.f, Dir.Rotation().Yaw, 0.f), Dt, TurnRate32 > 0.f ? TurnRate32 : 420.f));
}

bool ARDMonster::ApplyDamage(float Amount, AActor* From)
{
	return ApplyDamageAt(Amount, From, nullptr);
}

bool ARDMonster::ApplyDamageAt(float Amount, AActor* From, const FVector* At)
{
	return ApplyDamageEx(Amount, From, At, true, true);
}

bool ARDMonster::ApplyDamageEx(float Amount, AActor* From, const FVector* At, bool bFlinch, bool bWound)
{
	if (!bCombat || bDead || Amount <= 0.f) return false;
	if (bWound) Amount *= WakeBlow35();          // (the list of 2026-12-31: a sleeper struck: it wakes, and the blow is the harder; 1 awake)
	// (the list of 2026-12-17, PR 14: the hit's damage type, kept for Elemental Ruin, the number's colour and the test's log; the
	// frame for the resistances of PR 15)
	if (Section && Section->Generator)
	{
		LastHitType29 = Section->Generator->HitTypeOn29(From);
		if (LastHitType29 != ERDDamageType::None) ++TypedHits29;
		Section->Generator->NoteHitType29(MonsterName.ToString(), LastHitType29, Amount);
	}
	// (the list of 2026-12-17, PR 15 (RDList29n.cpp): its resistance or weakness to the hit's type; 1 with rd.Resist29 0 or no type)
	LastResistMul29 = ResistMul29(LastHitType29);
	if (LastResistMul29 != 1.f) Amount *= LastResistMul29;
	RDResistNote29(MonsterName.ToString(), LastHitType29, Amount, LastResistMul29);
	Amount *= 1.f + GetCurseShare();            // (cursed: it takes more)
	// (the list of 2026-11-12's seventh phase: its armour eaten by the Rogue's acid, more from everyone; marked for death, more
	// from her)
	Amount *= 1.f + GetExposedShare();
	const bool bFromHer = From && Section && Section->Generator && Section->Generator->GetPlayerCombat() && From == Section->Generator->GetPlayerCombat()->GetOwner();
	if (bFromHer && LastHitType29 != ERDDamageType::None) HerHitTypes29 |= 1u << (uint32)LastHitType29;          // (the list of 2026-12-17, PR 15: she knows it by now)
	if (MarkUntil > 0.f && bFromHer) Amount *= 1.f + GetMarkShare();
	// (the list of 2026-11-20's thirteenth phase: a contract's beast, its weakness known; the list of 2026-12-17, PR 15: of its words' type)
	if (WeakShare15 > 0.f && bFromHer && ContractWeakHits29(LastHitType29)) Amount *= 1.f + WeakShare15;
	Amount = CurseDamageIn(Amount, From);       // (the list of 2026-11-11: the Warlock's curses, the Sunder slash)
	const float Shield = Foe34.ShieldStop > 0.f && bWound ? Shield34(From, At) : 1.f;          // (the list of 2026-12-28, PR 12: the warden's shield)
	Amount *= Shield;
	if (!IsAlly() && Section && Section->Generator) if (const ARDMonster* By = Cast<ARDMonster>(From); By && By->IsAlly()) Section->Generator->AllyDealt34 += FMath::Min(Amount, Health);
	Health = FMath::Max(0.f, Health - Amount);
	CurseAfterHit(Amount);
	LastHurtTime = GetWorld()->GetTimeSeconds();
	// (the list of 2026-11-16's tenth phase: lightning wakes no one (bNotHerKill14))
	// (the list of 2026-11-22's caves: nor the lightless bow's arrow while she is hidden (bQuietHit16))
	if (!(Section && Section->Generator && (Section->Generator->bNotHerKill14 || Section->Generator->bQuietHit16))) { bAggro = true; WaitTime = 0.f; Alarm32(From); }
	if (!bWound)
	{
		// (a burn, a cloud: no wound, no flinch; it dies all the same)
		if (Health <= 0.f) { if (Section && Section->Generator) Section->Generator->PlaySoundAt(SndDeath, GetActorLocation()); Die(); return true; }
		return false;
	}
	// (the list of 2026-12-25, PR 12: a machine: sparks where it was struck)
	if (bMachine32)
	{
		HitMachine32(At ? *At : FVector::ZeroVector);
		if (Health <= 0.f) { Die(); return true; }
		// (the list of 2026-12-28, PR 12: a drone or a gun of the bunkers is jolted by a blow, as a body flinches)
		if (Foe34.bMachine && bFlinch && !IsParalysed35() && TakeFlinch34())
		{
			AttackTime = -1.f; AttackCooldown = FMath::Max(AttackCooldown, 0.45f); Stun = 0.3f;
			if (GetHitAnim) { Clip32(GetHitAnim, false, 0.08f); Stun = FMath::Clamp(RDClipLength(GetHitAnim) * 0.6f, 0.25f, 0.55f); }
		}
		return false;
	}
	if (Shield < 1.f && Health > 0.f) return false;          // (stopped by its shield: no wound, no flinch)
	// the wound: where the weapon is nearest to it, on the attacker's side
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const FVector Center = GetActorLocation();
	const FVector FromLoc = From ? From->GetActorLocation() : Center + GetActorForwardVector() * 150.f;
	FVector Strike = FMath::Lerp(FromLoc, Center, 0.7f);
	if (From)
		if (const URDCombatComponent* C = From->FindComponentByClass<URDCombatComponent>())
			if (const UStaticMeshComponent* W = C->GetWeaponMesh())
				if (W->GetStaticMesh()) Strike = W->Bounds.GetBox().GetClosestPointTo(Center);
	if (At) Strike = *At;
	// (drawn toward its trunk on the attacker's side, at a height of its own: a blow that only met a hand or a horn would hardly show)
	const FVector ToFrom = ((FromLoc - Center) * FVector(1, 1, 0)).GetSafeNormal(1e-4f, GetActorForwardVector());
	const FVector Trunk = Center + ToFrom * GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.9f + FVector(0, 0, SR.FRandRange(-0.3f, 0.5f) * GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (!(At && HasBody32())) Strike = FMath::Lerp(Strike, Trunk, 0.6f);          // (the list of 2026-12-25, PR 6: a tail or a neck struck: the wound there)
	const float Share = Amount / FMath::Max(MaxHealth, 1.f);
	const FVector WoundAt = AddWound(Strike + SR.VRand() * FVector(6.f, 6.f, 10.f), FromLoc, Share);
	if (G)
	{
		if (URDBloodComponent* B = G->GetBlood())
		{
			const FVector Out = ((WoundAt - Center) * FVector(1.f, 1.f, 0.3f)).GetSafeNormal() * 0.6f + ((FromLoc - Center) * FVector(1.f, 1.f, 0.f)).GetSafeNormal() * 0.4f;
			B->Burst(WoundAt, Out, Health <= 0.f ? 1.f : FMath::Clamp(Share * 1.6f, 0.3f, 1.f));
		}
		G->PlaySoundAt(TEXT("Blood.Splat"), WoundAt);
		G->PlaySoundAt(Health <= 0.f ? SndDeath : SndHurt, Center);
		VoiceTimer = FMath::Max(VoiceTimer, 2.5f);
	}
	if (Health <= 0.f) { Die(); return true; }
	if (!bFlinch) return false;
	if (IsParalysed35()) return false;          // (the list of 2026-12-31: held stiff: a flinch would end the hold sooner)
	if (Foe34.FlinchGap > 0.f && !TakeFlinch34()) return false;          // (the list of 2026-12-28, PR 12)
	// (the final boss's poise: one flinch in FinalBossPoise seconds; her blows every second kept a rehearsal's boss flinching,
	// his punches lost in their wind-up and him rooted, 8 blows landed in 30 s)
	if (bFinalBoss && G && G->FinalBossPoise > 0.f)
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now - LastFlinchTime < G->FinalBossPoise) { ++FlinchesShrugged; return false; }
		LastFlinchTime = Now;
	}
	// a flinch: the blow it was winding up is lost
	AttackTime = -1.f; AttackCooldown = FMath::Max(AttackCooldown, 0.45f);
	Stun = 0.3f;
	if (GetHitAnim) { Clip32(GetHitAnim, false, 0.08f); Stun = FMath::Clamp(RDClipLength(GetHitAnim) * 0.6f, 0.25f, 0.55f); }
	return false;
}

void ARDMonster::Die()
{
	CurseOnDeath();          // (the list of 2026-11-11: Contagion's curses go on; the hunted mark ends)
	bDead = true; bAggro = false; AttackTime = -1.f; Stun = 0.f; DeadTime = 0.f;
	Burns.Reset(); CurrentFoe = nullptr;
	Path.Reset();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);       // (the body is no obstacle)
	ClipRate32(1.f);
	EndFistFx();
	if (DeathAnim) Clip32(DeathAnim, false);
	if (bNew32) { GetMesh()->SetComponentTickInterval(0.f); FarMode32 = 0; }          // (the list of 2026-12-25, PR 6: its fall at every frame)
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	// (level 5: the dead stay; one of her allies falls and is gone, its death long counted)
	bCorpse = G && G->bKeepCorpses && !bAlly && (!bMachine32 || Foe34.bMachine);
	if (G && !bAlly) G->OnMonsterKilled(this);
}

void ARDMonster::ApplyDifficulty()
{
	// (the list of 2026-11-11: "a difficulty option from easy to fair to difficult to hell ... scale the encounters up or down":
	// its hit points and blows by the difficulty; in hell a share are elites (a roll from its own id, never a stream the play
	// draws from). Not on her summons and allies)
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G || !bCombat || bAlly || G->bSpawningAlly) return;
	const float K = G->DifficultyMul();
	bool bElite = false;
	if (G->Difficulty >= 3 && G->HellEliteShare > 0.f)
		bElite = (float)(HashCombine(RDNameHash(MonsterName), (uint32)GetUniqueID() * 2654435761u) % 10000u) / 10000.f < G->HellEliteShare;
	DiffHealthMul = DiffDamageMul = 1.f;
	if (K == 1.f && !bElite) return;
	DiffHealthMul = K * (bElite ? G->EliteHealthMul : 1.f); DiffDamageMul = K * (bElite ? G->EliteDamageMul : 1.f);
	MaxHealth = Health = FMath::Max(1.f, FMath::RoundToFloat(MaxHealth * DiffHealthMul));
	Damage = FMath::Max(1.f, FMath::RoundToFloat(Damage * DiffDamageMul));
	if (!bDifficultyCounted) { bDifficultyCounted = true; ++G->DifficultyScaled; if (bElite) ++G->ElitesMade; }
	bHellElite = bElite;
}

// ------------------------------------------------------------------------------------------------ mistward
void ARDMonster::Empower(int32 InTier, float HealthMul, float DamageMul, float ScaleMul, const FString& InTitle)
{
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G || !bCombat) return;
	// (its kind's share of its tier's average, as Setup does for its own section's tier)
	const FRDMonsterDef* Def = G->MonsterDef34(MonsterName);
	const float Hf = Def ? Def->HealthFactor : 1.f, Df = Def ? Def->DamageFactor : 1.f;
	const float RefH = G->MonsterReferenceHealth > 0.f ? G->MonsterReferenceHealth : G->PlayerMaxHealth;
	const float RefD = G->MonsterReferenceBlow > 0.f ? G->MonsterReferenceBlow : G->GetAverageWeaponDamage();
	float MeanH = 1.f, MeanD = 1.f;
	// (the means of the kinds of that tier: a set of rooms of it)
	const FIntPoint TierSection(FMath::Max(InTier - 1, 0), 0);
	// (PR #34's review: in the wilds the kinds met at its tier (their wild bands): a dungeon tier's past 10 has none)
	if (!(bOpenGround && G->MeanWildFactors(MeanH, MeanD, InTier))) G->MeanMonsterFactors(MeanH, MeanD, TierSection);
	MaxHealth = Health = FMath::Max(1.f, FMath::RoundToFloat(RefH * G->TierValueAt(G->TierHealth, InTier, 1.f) * Hf / MeanH * HealthMul));
	Damage = FMath::Max(1.f, FMath::RoundToFloat(RefD * G->TierValueAt(G->TierDamage, InTier, 1.f) * Df / MeanD * DamageMul));
	ApplyDifficulty();          // (the list of 2026-11-11: made again from its tier's, so the difficulty goes on once)
	Tier = InTier;
	if (G->MaxTier > 0)
	{
		const float Sp = G->TierValueAt(G->TierSpeed, InTier, 1.f);
		WalkSpeed = (Def ? Def->WalkSpeed : WalkSpeed) * Sp; SpeedScale = Sp; MaxChaseScale = Sp;
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		AttackInterval = (Def ? Def->AttackInterval : AttackInterval) * G->TierValueAt(G->TierAttackInterval, InTier, 1.f);
		AbilityPower = Ability == ERDMonsterAbility::None ? 0.f : G->TierValueAt(G->TierAbility, InTier, 1.f);
	}
	if (Def) SetupRanged(*Def);    // (mistward5: the shot's wait follows the interval just set)
	if (Def) SetupBoss(*Def);      // (the final boss: its beam's wait too)
	if (ScaleMul != 1.f)
	{
		// (bigger: its capsule and its mesh, its feet kept on the floor; its reach grows with it)
		UCapsuleComponent* Cap = GetCapsuleComponent();
		const float R0 = Cap->GetUnscaledCapsuleRadius(), H0 = Cap->GetUnscaledCapsuleHalfHeight();
		Cap->SetCapsuleSize(R0 * ScaleMul, H0 * ScaleMul);
		USkeletalMeshComponent* M = GetMesh();
		const FVector Rel = M->GetRelativeLocation();
		M->SetRelativeLocation(FVector(Rel.X, Rel.Y, Rel.Z * ScaleMul));
		M->SetRelativeScale3D(M->GetRelativeScale3D() * ScaleMul);
		BaseMeshZ *= ScaleMul; HoverHeight *= ScaleMul; HoverBob *= ScaleMul; DeathDrop *= ScaleMul;     // (the final boss: it floats as high for its size)
		AddActorWorldOffset(FVector(0, 0, H0 * (ScaleMul - 1.f) + 2.f));
		Reach *= ScaleMul;
		// (the list of 2026-11-27's seventh phase: its step its size: a giant stopped at every kerb a man steps over)
		GetCharacterMovement()->MaxStepHeight *= ScaleMul;
	}
	if (!InTitle.IsEmpty()) Title = InTitle;
}

void ARDMonster::Release(const FVector& Doorway, const FVector& Exit)
{
	if (!bCaged) return;
	// (out of its cell it comes for her at once: noticing her needs a tile path, and from inside its cell there was none,
	// so a freed monster stood in the open cell)
	bCaged = false; bAggro = true; Path.Reset(); ChaseTimer = 0.f; WaitTime = 0.f; StuckTime = 0.f;
	// (the tile path from inside its cell to her may not exist: it walks out through the door first)
	CellDoorway = Doorway; CellExit = Exit; ReleasedUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 8.f : -1.f;
	Roar();
}

float ARDMonster::GetDrawnBottom(float Percentile, bool bBodyOnly) const
{
	// (its skinned vertices as drawn now, a spread of them: its body's (or with the parts made on its skeleton: a weapon
	// part's tip on the floor would lift a whole orc); the Percentile-th lowest of them, not the lowest: a tail or a strap
	// dragging is not where it stands)
	TArray<float> Zs;
	TInlineComponentArray<USkeletalMeshComponent*> Ms(this);
	for (USkeletalMeshComponent* M : Ms)
	{
		if (bBodyOnly && M != GetMesh()) continue;
		const FSkeletalMeshRenderData* RD = M ? M->GetSkeletalMeshRenderData() : nullptr;
		if (!RD || RD->LODRenderData.Num() == 0) continue;
		const int32 LODIdx = FMath::Clamp(RD->GetPendingFirstLODIdx(0), 0, RD->LODRenderData.Num() - 1);
		const FSkeletalMeshLODRenderData& LOD = RD->LODRenderData[LODIdx];
		const FPositionVertexBuffer& PB = LOD.StaticVertexBuffers.PositionVertexBuffer;
		FSkinWeightVertexBuffer* SW = M->GetSkinWeightBuffer(LODIdx);
		const int32 Num = (int32)PB.GetNumVertices();
		if (Num <= 0 || !PB.GetVertexData() || !SW || !SW->GetNeedsCPUAccess() || (int32)SW->GetNumVertices() != Num) continue;
		TArray<FMatrix44f> RefToLocals;
		M->CacheRefToLocalMatrices(RefToLocals);
		const FTransform Xf = M->GetComponentTransform();
		const int32 Step = FMath::Max(1, Num / 6000);
		for (int32 V = 0; V < Num; V += Step)
			Zs.Add((float)Xf.TransformPosition(FVector(USkinnedMeshComponent::GetSkinnedVertexPosition(M, V, LOD, *SW, RefToLocals))).Z);
	}
	if (Zs.Num() == 0) return 0.f;
	Zs.Sort();
	const float Lo = Zs[FMath::Clamp(FMath::FloorToInt32(Percentile * (Zs.Num() - 1)), 0, Zs.Num() - 1)];
	return Lo - (GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

// ------------------------------------------------------------------------------------------------ level 5: corpses, allies, the spells' hold
void ARDMonster::LayDead()
{
	bDead = true; bCorpse = true; bBodyDown = true; bAggro = false; Health = 0.f; bBurst34 = true;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (DeathAnim) { if (bBlend32) Clip32(DeathAnim, false, 0.f, RDClipLength(DeathAnim)); else { GetMesh()->PlayAnimation(DeathAnim, false); GetMesh()->SetPosition(RDClipLength(DeathAnim)); } }
	// (it is frozen a moment later, once its pose at the clip's end has been taken)
	bFrozen = false; DeadTime = 0.f; FreezeAt = 0.25f;
}

void ARDMonster::Freeze()
{
	// (a corpse costs nothing: its pose held, no ticking)
	bFrozen = true;
	// (a drone's drop finished first: frozen half way it hung in the air (PR #132's review))
	if (DeathDrop > 0.f) { HoverNow = -DeathDrop; USkeletalMeshComponent* Mz = GetMesh(); const FVector Rl = Mz->GetRelativeLocation(); Mz->SetRelativeLocation(FVector(Rl.X, Rl.Y, BaseMeshZ + HoverNow)); }
	GetMesh()->bPauseAnims = true;
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	SetActorTickEnabled(false);
}

bool ARDMonster::SetStrength(int32 InTier, float InMaxHealth, float InDamage)
{
	if (bDead) return false;
	const float NewH = FMath::Max(1.f, InMaxHealth), NewD = FMath::Max(1.f, InDamage);
	const bool bTierChanges = InTier > 0 && InTier != Tier;
	if (!bTierChanges && FMath::IsNearlyEqual(NewH, MaxHealth) && FMath::IsNearlyEqual(NewD, Damage)) return false;
	const float Share = MaxHealth > 0.f ? Health / MaxHealth : 1.f;
	MaxHealth = NewH; Health = FMath::Max(1.f, FMath::RoundToFloat(MaxHealth * Share)); Damage = NewD;
	// (its speed, blows' pace and ability as a monster of the new tier, as Empower sets them: a summon called after the tier
	// opened has them, so one called before must too (the PR review's find))
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (bTierChanges && G && G->MaxTier > 0)
	{
		Tier = InTier;
		const FRDMonsterDef* Def = G->MonsterDef34(MonsterName);
		const float Sp = ARDDungeonGenerator::TierValue(G->TierSpeed, InTier, 1.f);
		WalkSpeed = (Def ? Def->WalkSpeed : WalkSpeed / FMath::Max(SpeedScale, 0.01f)) * Sp; SpeedScale = Sp; MaxChaseScale = Sp;
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		if (Def) AttackInterval = Def->AttackInterval * ARDDungeonGenerator::TierValue(G->TierAttackInterval, InTier, 1.f);
		AbilityPower = Ability == ERDMonsterAbility::None ? 0.f : ARDDungeonGenerator::TierValue(G->TierAbility, InTier, 1.f);
		if (Def && bShoots) RangedWait = Def->RangedCooldown * (Def->AttackInterval > 0.f ? AttackInterval / Def->AttackInterval : 1.f);
	}
	return true;
}

void ARDMonster::BecomeAlly(float Seconds, float InHealth, float InDamage)
{
	const bool bRise = bDead;
	bAlly = true; bDead = false; bCorpse = false; bFrozen = false; bBodyDown = false;
	bHellElite = false; DiffHealthMul = DiffDamageMul = 1.f;          // (PR #47's review: hers is no elite of hell's)
	MaxHealth = Health = FMath::Max(1.f, InHealth); Damage = FMath::Max(1.f, InDamage);
	AllySeconds = Seconds; AllyLeft = Seconds;
	bAggro = false; AttackTime = -1.f; Path.Reset(); DeadTime = 0.f; CurrentFoe = nullptr; Burns.Reset(); SlowUntil = CurseUntil = -100.f;
	SetActorTickEnabled(true);
	USkeletalMeshComponent* M = GetMesh();
	M->bPauseAnims = false;
	M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	// (they walk through each other and the monsters; the list of 2026-11-20 (item 2): she no longer walks through them)
	const ARDDungeonGenerator* Gn = Section ? Section->Generator.Get() : nullptr;
	SetAllyCollision15(Gn ? Gn->bAllySolid15 : false);
	// (and her camera passes them: one behind her pulled it into her back)
	TArray<UPrimitiveComponent*> Prims; GetComponents<UPrimitiveComponent>(Prims);
	for (UPrimitiveComponent* P : Prims) if (P) P->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	if (bRise && DeathAnim)
	{
		// (a corpse rises: its death clip played backward)
		const float L = RDClipLength(DeathAnim);
		if (bBlend32) Clip32(DeathAnim, false, 0.f, L, -1.4f); else { M->PlayAnimation(DeathAnim, false); M->SetPosition(L); M->SetPlayRate(-1.4f); }
		Stun = L / 1.4f;
	}
	else { bWalkingAnim = true; SetWalkingAnim(false); }
}

float ARDMonster::GetSlowShare() const
{
	const UWorld* W = GetWorld();
	return W && W->GetTimeSeconds() < SlowUntil ? SlowShare : 0.f;
}

float ARDMonster::GetCurseShare() const
{
	const UWorld* W = GetWorld();
	return W && W->GetTimeSeconds() < CurseUntil ? CurseShare : 0.f;
}

void ARDMonster::SlowFor(float Share, float Seconds)
{
	if (bDead) return;
	const float Now = GetWorld()->GetTimeSeconds();
	SlowShare = Now < SlowUntil ? FMath::Max(SlowShare, Share) : Share;
	SlowUntil = FMath::Max(SlowUntil, Now + Seconds);
}

void ARDMonster::CurseFor(float Share, float Seconds)
{
	if (bDead) return;
	const float Now = GetWorld()->GetTimeSeconds();
	CurseShare = Now < CurseUntil ? FMath::Max(CurseShare, Share) : Share;
	CurseUntil = FMath::Max(CurseUntil, Now + Seconds);
}

void ARDMonster::AddBurn(float PerSecond, float Seconds, float DrainShare)
{
	if (bDead || PerSecond <= 0.f || Seconds <= 0.f) return;
	Burns.Add({ PerSecond, Seconds, DrainShare });
}

void ARDMonster::BlindFor(float Share, float Seconds)
{
	if (bDead) return;
	const float Now = GetWorld()->GetTimeSeconds();
	BlindShare = Now < BlindUntil ? FMath::Max(BlindShare, Share) : Share;
	BlindUntil = FMath::Max(BlindUntil, Now + Seconds);
}

float ARDMonster::GetBlindShare() const
{
	const UWorld* W = GetWorld();
	return W && W->GetTimeSeconds() < BlindUntil ? BlindShare : 0.f;
}

void ARDMonster::StunFor(float Seconds)
{
	if (bDead || Seconds <= 0.f) return;
	// (held where it stands: its swing broken off, its flinch played)
	AttackTime = -1.f; Stun = FMath::Max(Stun, Seconds); bStunHeld = true;
	if (GetHitAnim) Clip32(GetHitAnim, false, 0.08f);
	GetCharacterMovement()->StopMovementImmediately();
}

void ARDMonster::Knock(const FVector& Velocity)
{
	if (bDead) return;
	LaunchCharacter(Velocity + FVector(0, 0, 160.f), true, true);
	AttackTime = -1.f; Stun = FMath::Max(Stun, 0.45f);
}

void ARDMonster::PullToward(const FVector& To, float Speed, float Dt)
{
	if (bDead) return;
	const FVector D = (To - GetActorLocation()) * FVector(1, 1, 0);
	if (D.Size() < 60.f) return;
	AddActorWorldOffset(D.GetSafeNormal() * FMath::Min(Speed * Dt, D.Size() - 50.f), true);
}

void ARDMonster::TickStatus(float Dt)
{
	if (bDead || Burns.Num() == 0) return;
	// (burns: their hurt a second, counted out every half second; a share of it goes back to her)
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	float Drain = 0.f;
	for (int32 I = Burns.Num() - 1; I >= 0; --I)
	{
		FBurn& B = Burns[I];
		const float T = FMath::Min(Dt, B.Left);
		(B.Src35.IsNone() ? BurnAcc : B.Type35 == ERDDamageType::Fire ? FireAcc35 : VenomAcc35) += B.PerSecond * T; Drain += B.PerSecond * T * B.Drain;
		if ((B.Left -= Dt) <= 0.f) Burns.RemoveAt(I);
	}
	if (Pc && Drain > 0.f) Pc->HealBy(Drain);
	BurnTick -= Dt;
	if (BurnTick <= 0.f || Burns.Num() == 0)
	{
		BurnTick = 0.5f;
		const float A = BurnAcc; BurnAcc = 0.f;
		if (A > 0.f)
		{
			AActor* From = Pc ? Pc->GetOwner() : nullptr;
			if (G) G->AddHitText(GetActorLocation() + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), A, false);
			if (Pc) Pc->CountSpellDamage(A);
			if (ApplyDamageEx(A, From, nullptr, false, false) && Pc) ++Pc->Kills;
		}
		VenomTick35(VenomAcc35, ERDDamageType::Necrotic); VenomTick35(FireAcc35, ERDDamageType::Fire);          // (the list of 2026-12-31)
	}
}

AActor* ARDMonster::PickFoe(URDCombatComponent* Pc, bool& bFoePlayer) const
{
	bFoePlayer = false;
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G) return nullptr;
	if (IsPeaceful18()) return nullptr;          // (a peaceful giant takes no foe, no prey: the wilds' people and animals included)
	const FVector L = GetActorLocation();
	AActor* Best = nullptr; float BestD = 0.f;
	if (bAlly)
	{
		// (her ally: the nearest monster within reach of its senses that is not far from her)
		const AActor* Her = Pc ? Pc->GetOwner() : nullptr;
		BestD = G->AggroDistance * 0.9f;
		for (ARDMonster* Mo : G->GetMonsters())
		{
			if (!Mo || Mo->IsDead() || Mo->SpanZ18(L.Z) > 300.f) continue;
			if (Mo->IsPeaceful18()) continue;          // (her allies leave a peaceful giant be)
			if (Her && FVector::Dist2D(Mo->GetActorLocation(), Her->GetActorLocation()) > 1800.f) continue;
			const float D = FVector::Dist2D(Mo->GetActorLocation(), L);
			if (D < BestD) { BestD = D; Best = Mo; }
		}
		return Best;
	}
	if (IsConfused35()) return ConfusedFoe35();          // (the list of 2026-12-31: confused: the nearest of its own, or no one)
	// (the list of 2026-12-25, PR 6: a peaceful kind of a side, struck: the one that struck it, no one else)
	if (bPassive18 && Side32 != NAME_None)
	{
		AActor* Sf = SideFoe32(MAX_flt);
		bFoePlayer = Pc && Sf && Sf == Pc->GetOwner();
		return bFoePlayer && (Pc->IsDead() || Pc->IsHidden()) ? nullptr : Sf;
	}
	// (a monster: her, unless she is veiled; or one of her allies nearer)
	// (the list of 2026-11-12's seventh phase: the Rogue's decoys first (her double, the coin): a monster within one's draw goes for
	// it; and one in her smoke has lost her)
	const float NowF = GetWorld()->GetTimeSeconds();
	for (const TWeakObjectPtr<ARDArtProp>& Wp : G->ArtProps)
	{
		ARDArtProp* Ap = Wp.Get();
		if (!Ap || !Ap->bDecoy || NowF > Ap->Until) continue;
		if (FVector::Dist2D(Ap->GetActorLocation(), L) <= Ap->Radius && FMath::Abs(Ap->GetActorLocation().Z - L.Z) < 400.f) return Ap;
	}
	if (Pc && Pc->GetOwner() && !Pc->IsDead() && !Pc->IsHidden() && NowF >= LostHerUntil)          // (mistward6: or in stealth)
	{
		Best = Pc->GetOwner(); bFoePlayer = true;
		BestD = FVector::Dist2D(Best->GetActorLocation(), L);
	}
	for (ARDMonster* A : G->GetAllies())
	{
		const float D = FVector::Dist2D(A->GetActorLocation(), L);
		if (D > G->AggroDistance || FMath::Abs(A->GetActorLocation().Z - L.Z) > 300.f) continue;
		if (!Best || D < BestD * 0.85f) { Best = A; BestD = D; bFoePlayer = false; }
	}
	// (the list of 2026-11-11: a town's guard that fights it, close by)
	for (const TWeakObjectPtr<ARDTownsfolk>& Gw : G->FightingGuards)
	{
		ARDTownsfolk* Gd = Gw.Get();
		if (!Gd || !Gd->IsFighting()) continue;
		const float D = FVector::Dist2D(Gd->GetActorLocation(), L);
		if (D > 600.f || FMath::Abs(Gd->GetActorLocation().Z - L.Z) > 300.f) continue;
		if (!Best || D < BestD * 0.85f) { Best = Gd; BestD = D; bFoePlayer = false; }
	}
	// (the list of 2026-11-16's eighth phase: a person of the wilds near it and nearer than her ("a random monster encounter comes
	// across a wandering NPC before it reaches the player: it attacks the NPC instead"))
	// (a test's quiet (no noticing) holds for the prey too, as for a hunt (PR #86's review))
	if (bOpenGround && G->bWild && G->bWildFolkHurt14 && G->WildFolkPreyCm14 > 0.f && G->AggroDistance > 0.f)
		for (ARDTownsfolk* T : G->WildPeople14())
		{
			if (!IsValid(T)) continue;
			const float D = FVector::Dist2D(T->GetActorLocation(), L);
			if (D > G->WildFolkPreyCm14 || FMath::Abs(T->GetActorLocation().Z - L.Z) > 300.f) continue;
			if ((Best && D >= BestD * 0.85f) || !G->IsWildPrey14(T, L)) continue;
			Best = T; BestD = D; bFoePlayer = false;
		}
	// (the list of 2026-12-25, PR 6: one of a side it fights, nearer)
	if (Side32 != NAME_None) if (AActor* Sf = SideFoe32(Best ? BestD * 0.85f : MAX_flt)) { Best = Sf; bFoePlayer = false; }
	return Best;
}

bool ARDMonster::FollowPlayer(float Dt, URDCombatComponent* Pc)
{
	const AActor* Her = Pc ? Pc->GetOwner() : nullptr;
	CurrentFoe = nullptr;
	if (!Her) { SetWalkingAnim(false); return true; }
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const FVector L = GetActorLocation(), Hl = Her->GetActorLocation();
	const float Dist = FVector::Dist2D(L, Hl);
	// (left far behind, or on another floor: it comes to her side, left or right of her (behind her is where her camera
	// is), the side with room)
	if (Dist > 2600.f || FMath::Abs(Hl.Z - L.Z) > 500.f)
	{
		const float Sgn = (GetUniqueID() & 1) ? 1.f : -1.f;
		FVector Side = Hl + Her->GetActorRightVector() * (240.f * Sgn) - Her->GetActorForwardVector() * 40.f;
		// (mistward4: to a spot no other ally stands on: all of one side came to the same one; toward her front first)
		if (G && G->bAllySpacing)
		{
			FVector Spot;
			if (G->FindAllySpot(Hl, Her->GetActorRightVector() * Sgn, GetCapsuleComponent()->GetScaledCapsuleRadius(), this, Spot, Her->GetActorForwardVector()))
			{
				// (the list of 2026-11-20: on open ground, on the ground under the spot (her height is not the slope's beside her))
				FVector Gd;
				if (bOpenGround && G->WildGroundAt15(Spot, Hl.Z - Her->GetSimpleCollisionHalfHeight(), GetCapsuleComponent()->GetScaledCapsuleRadius(), GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Gd)) { ArriveAt15(Gd); return true; }
				SetActorLocation(Spot + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 80.f), false, nullptr, ETeleportType::TeleportPhysics);
				Path.Reset();
				return true;
			}
		}
		FHitResult Hh; FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDAllySide), false, this); Qp.AddIgnoredActor(Her);
		if (GetWorld()->SweepSingleByChannel(Hh, Hl, Side, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(45.f), Qp))
		{
			const FVector Other = Hl - Her->GetActorRightVector() * (240.f * Sgn) - Her->GetActorForwardVector() * 40.f;
			FHitResult H2;
			Side = GetWorld()->SweepSingleByChannel(H2, Hl, Other, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(45.f), Qp)
				? Hl + Her->GetActorForwardVector() * 200.f : Other;
		}
		if (FVector Gd; bOpenGround && G && G->WildGroundAt15(Side, Hl.Z - Her->GetSimpleCollisionHalfHeight(), GetCapsuleComponent()->GetScaledCapsuleRadius(), GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Gd)) { ArriveAt15(Gd); return true; }
		SetActorLocation(Side + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 80.f), false, nullptr, ETeleportType::TeleportPhysics);
		Path.Reset();
		return true;
	}
	// (the list of 2026-11-20 (item 3): in her way while she presses toward it: off her line first)
	if (const FVector Yd = AllyYield15(); !Yd.IsNearlyZero())
	{
		Path.Reset();
		GetCharacterMovement()->MaxWalkSpeed = FMath::Max(WalkSpeed, 250.f) * SpeedMul();
		AddMovementInput(Yd, 1.f);
		SetWalkingAnim(Walks34(GetVelocity().Size2D()));
		return true;
	}
	// (by her: it waits; mistward4: stepping out of another ally, or out of her, first)
	const FVector Push = AllySpacingPush();
	if (Dist < 380.f)
	{
		Path.Reset();
		if (Push.Size() > 0.05f)
		{
			GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul();
			AddMovementInput(Push.GetSafeNormal(), FMath::Clamp(Push.Size() * 1.5f, 0.35f, 1.f));
			SetWalkingAnim(Walks34(GetVelocity().Size2D()));
		}
		else SetWalkingAnim(false);
		return true;
	}
	GetCharacterMovement()->MaxWalkSpeed = FMath::Min(WalkSpeed * (G ? G->ChaseSpeedScale : 1.5f), 330.f) * SpeedMul();
	ChaseTimer -= Dt;
	if (ChaseTimer <= 0.f || Path.Num() == 0)
	{
		ChaseTimer = 0.5f;
		TArray<FIntPoint> Tiles; Path.Reset();
		// (open ground: straight to her, no tiles (the list of 2026-11-20, the wilds))
		if (!bOpenGround)
		{
			const FIntPoint From = WalkableTileAt(L), To = WalkableTileAt(Hl);
			if (Section && Section->FindPath(From, To, Tiles) && Tiles.Num() >= 2) SetPathFromTiles(Tiles);
		}
		if (Path.Num() == 0) Path.Add(Hl);
	}
	const FVector Dir2 = FVector(Path[0].X - L.X, Path[0].Y - L.Y, 0);
	if (!bOpenGround && WaitForDoor(L, Dir2)) return true;
	if (Dir2.Size() < 70.f && Path.Num() > 1) { Path.RemoveAt(0); return true; }
	AddMovementInput(AllySteer(Dir2), 1.f);
	const float Speed = GetVelocity().Size2D();
	SetWalkingAnim(Walks34(Speed));
	if (bWalkingAnim) GaitRate32(Speed, 2.2f);
	return true;
}

bool ARDMonster::TickCombat(float Dt)
{
	ARDDungeonGenerator* G = Section->Generator;
	TickStatus(Dt);
	TickCurses11(Dt);          // (the list of 2026-11-11: Doom's burst, the mark's end)
	if (bDead)
	{
		// the body lies a while, then sinks into the floor and is gone (level 5: it stays; an ally of hers is gone)
		DeadTime += Dt;
		if (!bBurst34 && DeadTime >= Foe34.BurstAfter) Burst34();          // (the list of 2026-12-28, PR 12: one full of spores)
		if (!bBodyDown && DeadTime > 0.8f)
		{
			// it is down: the thud, and a pool spreads under it
			bBodyDown = true;
			const FVector Body = GetMesh()->Bounds.Origin;
			G->PlaySoundAt(TEXT("Env.BodyFall"), Body);
			if (URDBloodComponent* B = Foe34.bMachine ? nullptr : G->GetBlood()) B->Pool(Body, 150.f + 2.f * GetCapsuleComponent()->GetScaledCapsuleRadius());
		}
		if (bAlly) { if (DeadTime > 2.5f) G->ConsumeCorpse(this); return true; }
		if (bCorpse)
		{
			// (frozen once its death clip has played; one laid dead at once, a moment after)
			if (!bFrozen && DeadTime > (FreezeAt > 0.f ? FreezeAt : (DeathAnim ? RDClipLength(DeathAnim) + 0.3f : 1.f))) Freeze();
			return true;
		}
		if (DeadTime > G->CorpseSeconds) AddActorWorldOffset(FVector(0, 0, -45.f * Dt));
		if (DeadTime > G->CorpseSeconds + 3.f) { Section->SpawnedMonsters.Remove(this); Destroy(); }
		return true;
	}
	// (her ally: its time runs out, and it falls)
	if (bAlly && AllySeconds > 0.f && (AllyLeft -= Dt) <= 0.f) { Health = 0.f; Die(); return true; }
	AttackCooldown = FMath::Max(0.f, AttackCooldown - Dt);
	RangedWaitLeft = FMath::Max(0.f, RangedWaitLeft - Dt);
	HealWaitLeft = FMath::Max(0.f, HealWaitLeft - Dt);
	BeamWaitLeft = FMath::Max(0.f, BeamWaitLeft - Dt);
	CombatBranch = TEXT("none");
	if (Stun > 0.f)
	{
		CombatBranch = TEXT("stun");
		Stun -= Dt;
		if (Stun <= 0.f) { bStunHeld = false; bWalkingAnim = true; ClipRate32(1.f); SetWalkingAnim(false); }
		return true;
	}
	URDCombatComponent* Pc = G->GetPlayerCombat();
	// (mistward: locked in its cell, it waits)
	if (bCaged) { SetWalkingAnim(false); return true; }
	// (the list of 2026-12-17, PR 21b: an ambusher of the wilds lies hidden until she comes near or it is struck (RDList29y.cpp; none with
	// rd.WildBehave29 0))
	if (B29.Kind != 0 && bOpenGround && TickAmbush29(Dt)) return true;
	// (the list of 2026-11-11: Curse of Dread: it runs from her; after the stun and the cell (PR #48's review: a held or caged
	// one ran on), and after the shot's and beam's waits have counted down)
	if (TickFear(Dt)) { CombatBranch = TEXT("fear"); return true; }
	if (bFlees32 && TickFlee32(Dt)) { CombatBranch = TEXT("flee"); return true; }          // (the list of 2026-12-25, PR 6)
	// the one it fights (level 5: her or her allies; her ally fights the monsters)
	bool bFoePlayer = false;
	AActor* P = AttackTime >= 0.f && CurrentFoe.IsValid() ? CurrentFoe.Get() : PickFoe(Pc, bFoePlayer);
	if (AttackTime >= 0.f && P) bFoePlayer = Pc && P == Pc->GetOwner();
	if (const ARDMonster* Fm = Cast<ARDMonster>(P); Fm && Fm->IsDead()) P = nullptr;
	if (const ARDTownsfolk* Ft = Cast<ARDTownsfolk>(P); Ft && !Ft->IsFighting() && !Ft->CanBeHurt14()) P = nullptr;          // (a guard beaten back; a person of the wilds dead)
	// (the eighth phase: a person of the wilds it is after: it notices and loses it by its own distances, quiet or not)
	ARDTownsfolk* const PreyT = Cast<ARDTownsfolk>(P) && !Cast<ARDTownsfolk>(P)->IsFighting() ? Cast<ARDTownsfolk>(P) : nullptr;
	if (!P || (bFoePlayer && Pc->IsDead()))
	{
		CurrentFoe = nullptr;
		if (IsPeaceful18()) CombatBranch = TEXT("graze");          // (a peaceful giant: no foe taken, it grazes)
		if (bAlly) return FollowPlayer(Dt, Pc);
		if (bAggro || AttackTime >= 0.f) { bAggro = false; AttackTime = -1.f; Path.Reset(); WaitTime = 1.f; bWalkingAnim = true; SetWalkingAnim(false); GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul(); }
		return false;
	}
	const FVector L = GetActorLocation(), Pl = P->GetActorLocation();
	// (PR #152's review: by its capsule's span, as her blows reach it: a 6 m giant's middle stood 2 to 3 m over her and it swung and never hit)
	FVector D = Pl - L; const float Dz = SpanZ18(Pl.Z); D.Z = 0.f;
	const float Dist = D.Size();
	const ARDMonster* FoeMo = Cast<ARDMonster>(P);
	const float FoeRad = FoeMo ? FoeMo->GetCapsuleComponent()->GetScaledCapsuleRadius() : 36.f;
	float Gap = Dist - GetCapsuleComponent()->GetScaledCapsuleRadius() - FoeRad;       // (between the two capsules)
	// (the list of 2026-12-25, PR 6: from its body, nearer than its capsule; of two big beasts, from either's)
	if (HasBody32()) { FVector Db; float G2 = Gap + FoeRad; if (BodyNear32(Pl, 260.f, Db, G2)) Gap = G2 - FoeRad; }
	if (FoeMo && FoeMo->HasBody32()) Gap = FMath::Min(Gap, FoeMo->Gap2D32(L) - GetCapsuleComponent()->GetScaledCapsuleRadius());
	if (AttackTime >= 0.f)
	{
		CombatBranch = TEXT("swing");
		AttackTime += Dt;
		if (Arcs32.Num() == 0) Face(D, Dt);          // (the list of 2026-12-25, PR 6: a blow with a way of its own is not turned)
		if (bHealSwing) if (ARDMonster* Ht = HealTarget.Get(); Ht && Ht != this) { FVector Dh = Ht->GetActorLocation() - L; Dh.Z = 0.f; Face(Dh, Dt); }          // (facing its patient)
		if (!bHitDone && AttackTime >= AttackHit && bHealSwing)
		{
			// (the list of 2026-11-22's phase 25: the medic's heal reaches its patient)
			bHitDone = true;
			ReleaseHeal();
		}
		else if (!bHitDone && AttackTime >= AttackHit && bRangedSwing)
		{
			// (mistward5: its shot leaves its hand; the generator flies it)
			bHitDone = true;
			ReleaseShot(P);
		}
		else if (!bHitDone && AttackTime >= AttackHit && bBeamSwing)
		{
			// (the final boss: the mark where its foe stands, the light from above after)
			bHitDone = true;
			ReleaseBeam(P);
		}
		else if (!bHitDone && AttackTime >= AttackHit)
		{
			bHitDone = true;
			// the blow lands if its foe is still in reach and in front of it (a curse on it: weaker)
			// (the third list: a blinded monster's blow misses its share of the time; the roll a hash of its swings, never a
			// stream the play draws from)
			const float Blind = GetBlindShare();
			const bool bMissBlind = Blind > 0.f && (float)(HashCombine(GetUniqueID(), (uint32)(++Swings * 2654435761u)) % 10000u) / 10000.f < Blind;
			if (bMissBlind) ++BlindMisses;
			if (!bMissBlind && Gap <= Reach + 30.f && Dz < 260.f && BlowReaches32(D))
			{
				float Dmg = Damage * BlowMul();          // (a curse, the Weaken slash)
				// (the sixth phase: the Summoner's soul harvest on her summons' blows a while)
				if (bAlly && GetWorld()->GetTimeSeconds() < AllyBoostUntil) Dmg *= AllyBoost;
				// (mistward6: a blow that passes a hidden Rogue by carries no poison, weakness or slowness either)
				if (bFoePlayer) { const bool bHerHidden = Pc->IsStealthed(); Pc->ApplyDamage(Dmg, this); if (Pc->bLastBlowLanded29) ++B29.HerLanded; if (Foe34.Knock >= 0 && SwingK32 == Foe34.Knock && Pc->bLastBlowLanded29 && !Pc->bLastBlowAbsorbed) { ++Knocks34; G->Knock29(this, Pc); } if (Ability != ERDMonsterAbility::None && !IsSilenced() && !bHerHidden && !Pc->bLastBlowAbsorbed) Pc->ApplyMonsterAbility(Ability, AbilityPower, Dmg); }
				else if (ARDMonster* Fc = Cast<ARDMonster>(P); Fc && !bAlly && !Fc->IsAlly() && IsConfused35()) ConfusedBlow35(Fc, Dmg);          // (the list of 2026-12-31: her doing)
				else if (ARDMonster* Fs = Cast<ARDMonster>(P); Fs && !bAlly && !Fs->IsAlly())
				{
					// (the list of 2026-12-25, PR 6: two sides: a death that is no doing of hers pays her nothing)
					TGuardValue<bool> Ng(G->bNotHerKill14, true);
					++SideBlows32; Fs->ApplyDamageAt(Dmg * SideBlow32, this, nullptr);
					Fs->Alarm32(this);
				}
				else if (ARDMonster* Fm = Cast<ARDMonster>(P)) { Fm->ApplyDamageAt(Dmg, this, nullptr); G->AddHitText(Fm->GetActorLocation() + FVector(0, 0, Fm->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Dmg, false); }
				else if (ARDTownsfolk* Ft = Cast<ARDTownsfolk>(P))
				{
					// (the list of 2026-11-11: a guard; the list of 2026-11-16's eighth phase: a person of the wilds)
					if (Ft->IsFighting()) Ft->TakeGuardBlow(Dmg, this);
					else { G->AddHitText(Ft->GetActorLocation() + FVector(0, 0, 80.f), Dmg, false); Ft->TakeWildHit14(Dmg, this); }
				}
				++HitsLanded;
			}
		}
		TickVolley34(P);          // (the list of 2026-12-28, PR 12: the rounds after the first)
		if (AttackTime >= AttackLen)
		{
			// (a shot: its own longer wait; its blows may follow at once when its foe closes in)
			if (bHealSwing) { HealWaitLeft = HealWait; bHealSwing = false; HealTarget = nullptr; }
			else if (bRangedSwing) { RangedWaitLeft = RangedWait / (1.f - FMath::Min(GetChill35(), 0.8f)); bRangedSwing = false; }
			else if (bBeamSwing) { BeamWaitLeft = BeamWait; bBeamSwing = false; }
			else AttackCooldown = AttackInterval / (bAlly ? FMath::Max(AllyPace, 0.1f) : 1.f) * (1.f + CurseAmount11(ERDCurseEffect::Lethargy)) / (1.f - FMath::Min(GetChill35(), 0.8f));          // (an ally: the Summoner's frenzy; Hex of Lethargy's slower blows)
			EndFistFx();
			AttackTime = -1.f; bWalkingAnim = true; SetWalkingAnim(false);
		}
		return true;
	}
	// (the list of 2026-11-22's phase 25: a medic heals its side before anything else it would do, its blows too (in reach of her it struck
	// and never healed))
	if (bHeals && !bAlly && CellExit.IsZero() && !IsConfused35() && TryHeal(Dt)) { CombatBranch = TEXT("heal"); return true; }
	ChaseTimer -= Dt;
	const bool bSameSection = !FoeMo || FoeMo->Section == Section;
	// (Brokenspire: a room's guard takes no foe outside its room; one it was after walks out, and it goes back about the room)
	if (HomeRoom >= 0 && !bAlly && Section->RoomAt(Pl) != HomeRoom)
	{
		CombatBranch = TEXT("home");
		if (bAggro) { bAggro = false; Path.Reset(); WaitTime = 0.5f; GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul(); CurrentFoe = nullptr; }
		return false;
	}
	// (the list of 2026-11-10: an ambush hunts her: it makes its way to her at once, from beyond its noticing distance, and no
	// distance or leash drops it while the hunt lasts (a minute, or until she is 150 m off); after it, its home is where it is)
	// (a test's quiet (no noticing at all) holds for a hunt too; nor across a great height (PR #38's review))
	const bool bHunt = bHunting && !bAlly && G->AggroDistance > 0.f && GetWorld()->GetTimeSeconds() < HuntUntil && Dist < 15000.f && Dz < 900.f;
	// (its home moved: a lair's cover is no longer its (PR #57's review: its old opening, maybe 100 m off, would still have been
	// taken as its way out))
	if (bHunting && !bHunt) { bHunting = false; HomeAt = L; CoverR = CoverOutR = 0.f; CoverExit = FVector::ZeroVector; }
	if (bHunt && !bAggro) { bAggro = true; Path.Reset(); WaitTime = 0.f; ChaseTimer = 0.f; StuckTime = 0.f; Roar(); }
	if (!bAggro && !bAlly)
	{
		// (a peaceful giant notices no one: it walks its round and grazes until it is struck (bAggro, set by any blow))
		if (bPassive18) { CombatBranch = TEXT("graze"); return false; }
		CombatBranch = TEXT("unseen");
		// it notices its foe when it is near and there is a way to it that is not much longer than the straight line
		// (open ground: seen from farther than in a hall; a test's quiet (0) holds there too)
		float Aggro = bOpenGround && G->AggroDistance > 0.f ? FMath::Max(G->AggroDistance, G->WildAggroDistance) : G->AggroDistance;
		// (the final boss: his band fighting her, he joins them from as far as she would be lost from (a rehearsal's band fought
		// her for 20 s while he wandered 77 m off, unaware of her))
		if (bFinalBoss && G->AggroDistance > 0.f && G->bFinalBandFighting) Aggro = FMath::Max(Aggro, FMath::Max(G->LoseDistance * 0.9f, 4000.f));
		// (the list of 2026-11-14's third phase: "a soft floor of needles that muffles footsteps, good for stealth": out in the wilds,
		// her steps on a quiet floor are heard from less far)
		// (a hunting monster never comes here: bHunt sets bAggro above)
		// (the list of 2026-12-25, PR 11: one with a gun looks as far as it shoots: a marksman 28 m off, its range 45 m, never saw her)
		if (bOpenGround && Aggro > 0.f && HasGun32()) Aggro = FMath::Max(Aggro, RangedRange * 0.9f);
		if (bOpenGround) Aggro *= G->WildQuietScale;
		// (the list of 2026-11-22's caves: the spelunker's armour's quiet steps: she is noticed from a share of the distance)
		if (G->GetPlayerCombat() && P == G->GetPlayerCombat()->GetOwner()) Aggro *= G->GetPlayerCombat()->GetNoticeMul16();
		// (the user's of 2027-01-01: her medium or heavy armour is heard from farther; one with a gun, which sees already nearly as far as it shoots, never
		// from where it would lose her again at once)
		const float HeardK = G->GetPlayerCombat() && P == G->GetPlayerCombat()->GetOwner() ? RDArmourNotice35(G, G->GetPlayerCombat()->GetWornArmour()) : 1.f;
		if (HeardK > 1.f) Aggro = bOpenGround && HasGun32() ? FMath::Max(Aggro, FMath::Min(Aggro * HeardK, RangedRange * 1.1f)) : Aggro * HeardK;
		if (PreyT && G->AggroDistance > 0.f) Aggro = G->WildFolkPreyCm14;
		if (FoeMo && !FoeMo->IsAlly() && G->AggroDistance > 0.f) Aggro = SideSight32;          // (the list of 2026-12-25, PR 6: one of another side)
		if (NoticeCap >= 0.f) Aggro = FMath::Min(Aggro, NoticeCap);          // (lying low in an ambush, the list of 2026-11-14)
		if (Dist > Aggro || Dz > (bOpenGround ? 700.f : 300.f) || ChaseTimer > 0.f) return false;
		// (open ground: one past its leash walks home first and notices her again within 0.8 of it: it took her and dropped
		// her again each tick at the leash's edge, standing there and never striking back)
		if (bOpenGround && FVector::Dist2D(L, HomeAt) > WildLeash * 0.8f) return false;
		ChaseTimer = 0.4f;
		TArray<FIntPoint> Tiles;
		const FIntPoint From = WalkableTileAt(L), To = WalkableTileAt(Pl);
		if (!bOpenGround && bSameSection && From != To && (!Section->FindPath(From, To, Tiles) || Tiles.Num() * G->TileSize > Dist * 2.f + 1200.f)) return false;
		if (!bSameSection && Dist > G->AggroDistance * 0.6f * HeardK) return false;
		bAggro = true; Path.Reset(); WaitTime = 0.f; ChaseTimer = 0.f; StuckTime = 0.f;
		Roar();
	}
	bAggro = true;
	CurrentFoe = P;
	float Lose = bOpenGround && G->LoseDistance > 1.f ? FMath::Max(G->LoseDistance, G->WildAggroDistance * 1.8f) : G->LoseDistance;
	if (bFinalBoss && G->bFinalBandFighting) Lose = FMath::Max(Lose, 4500.f);
	if (bOpenGround && G->AggroDistance > 0.f && HasGun32()) Lose = FMath::Max(Lose, RangedRange * 1.2f);
	if (FoeMo && !FoeMo->IsAlly() && !bAlly && G->AggroDistance > 0.f) Lose = FMath::Max(Lose, SideSight32 * 1.5f);
	if (PreyT && G->AggroDistance > 0.f) { Lose = FMath::Max(Lose, G->WildFolkPreyCm14 * 1.6f); if (Dist < 1500.f) PreyT->ScareWild14(this); }
	if (!bHunt && (Dist > Lose || Dz > (bOpenGround ? 900.f : 400.f) || (bOpenGround && !bAlly && FVector::Dist2D(L, HomeAt) > WildLeash)))
	{
		CombatBranch = TEXT("lost");
		bAggro = false; Path.Reset(); WaitTime = 1.f; GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul(); CurrentFoe = nullptr;
		return bAlly ? FollowPlayer(Dt, Pc) : false;
	}
	// (the list of 2026-12-17, PR 21b: out in the wilds a pack's ring round her, a caster's distance, a charge, a swoop (RDList29y.cpp;
	// none with rd.WildBehave29 0))
	if (B29.Kind != 0 && bOpenGround && !bAlly && !IsConfused35() && TickBehave29(P, bFoePlayer, D, Dist, Dz, Gap, Dt)) return true;
	// (the list of 2026-12-25, PR 11: a gunner keeps its distance and goes behind what stands near to reload (RDList32f.cpp))
	if (HasGun32() && Gun32.Keep > 0.f && !bAlly && CellExit.IsZero() && !IsConfused35() && TickGunner32(P, D, Dist, Dz, Gap, Dt)) return true;
	if (Foe34.bFixed && TickFixed34(P, D, Dist, Dz, Gap, Dt)) return true;          // (the list of 2026-12-28, PR 12: a gun on its feet)
	if (Gap <= Reach * 0.7f)
	{
		CombatBranch = TEXT("reach");
		// (the list of 2026-12-25, PR 6: a kind whose blows have ways of their own: it turns only while none of them goes where its foe is)
		const int32 Ka = Arcs32.Num() > 0 ? PickArc32(D) : -1;
		if (Ka < 0) Face(ArcWay32(D), Dt);
		if (AttackCooldown <= 0.f && AttackAnims.Num() > 0 && (Arcs32.Num() > 0 ? Ka >= 0 : FVector::DotProduct(D.GetSafeNormal(), GetActorForwardVector()) > 0.6f))
		{
			const int32 K = Arcs32.Num() > 0 ? Ka : R.RandRange(0, AttackAnims.Num() - 1);
			SwingK32 = K;
			Clip32(AttackAnims[K], false);
			AttackLen = RDClipLength(AttackAnims[K]); AttackHit = FMath::Clamp(HitTimes[K], 0.05f, AttackLen); AttackTime = 0.f; bHitDone = false;
			bRangedSwing = false;         // (a shot cut short by a flinch or a stun must not make this blow a shot)
			bHealSwing = false;
			bBeamSwing = false;
			if (FistFx.Num() > 0 && FistBones.Num() > 0) StartFistFx();      // (the final boss: wind round its fists)
			++AttacksMade;
			G->PlaySoundAt(SndAttack, L);
			VoiceTimer = FMath::Max(VoiceTimer, 2.f);
		}
		// (the final boss: round her between his blows)
		else if (bFinalBoss && !bAlly && AttackCooldown > 0.2f) CircleStep(D, Gap, Dt);
		else if (const FVector Push = AllySpacingPush(); Push.Size() > 0.15f)
		{
			// (mistward4: her ally in another one at the foe: a step aside, round the foe, still facing it)
			AddMovementInput(Push.GetSafeNormal(), 0.6f);
			SetWalkingAnim(Walks34(GetVelocity().Size2D()));
		}
		else SetWalkingAnim(false);
		return true;
	}
	// (mistward5: out of reach of its blows, in its range, with a sight line: it stands and shoots)
	// (the final boss: at middle range the light from above; farther, its lance)
	// (the final boss struck while his band is up: he comes in to his fists, no lance or light on the way (a test's, struck at
	// 9 m, threw and called and never came))
	const bool bProvoked = bFinalBoss && !bAlly && G->FinalBandNear > G->FinalBossCloseBand && GetWorld()->GetTimeSeconds() - LastHurtTime < G->FinalBossStruckHold;
	if (!bProvoked && bSkyBeam && CellExit.IsZero() && !IsConfused35() && TrySkyBeam(P, D, Dist, Dz, Gap, Dt)) { CombatBranch = TEXT("beam"); return true; }
	if (!bProvoked && bShoots && G->bMonsterRanged && CellExit.IsZero() && !IsConfused35() && TryShoot(P, D, Dist, Dz, Gap, Dt)) { CombatBranch = TEXT("shoot"); return true; }
	// (the final boss: back from her, circling, while his band fights her)
	if (bFinalBoss && !bAlly && bFoePlayer && CellExit.IsZero() && TickFinalHold(P, D, Dist, Dz, Dt)) { CombatBranch = TEXT("hold"); return true; }
	// (the final boss just out of his blows' reach between them (she stands off a little): round her, closing in, not pressing
	// on her shield (a rehearsal's stood 2 m off her, still, between his few blows))
	if (bFinalBoss && !bAlly && Gap <= Reach * 1.4f && AttackCooldown > 0.2f) { CombatBranch = TEXT("circle"); CircleStep(D, Gap, Dt); return true; }
	// (mistward: just out of its cell: through its door first, then at her)
	// (the middle of a cell's front is where its bars meet its door: straight from the cell's middle to the exit it walked
	// into the bars and stuck there; it goes to the door's gap first)
	if (!CellExit.IsZero())
	{
		const bool bLate = GetWorld()->GetTimeSeconds() > ReleasedUntil;
		if (!CellDoorway.IsZero() && (bLate || FVector::Dist2D(L, CellDoorway) < 75.f)) CellDoorway = FVector::ZeroVector;
		if (FVector::Dist2D(L, CellExit) < 90.f || bLate) CellExit = FVector::ZeroVector;
		else { Path.Reset(); if (!CellDoorway.IsZero()) Path.Add(CellDoorway); Path.Add(CellExit); Path.Add(Pl); ChaseTimer = 0.35f; }
	}
	// the chase: over the tile grid to its foe's tile, then straight at it (across a section's border: straight)
	CombatBranch = TEXT("chase");
	if (ChaseTimer <= 0.f || Path.Num() == 0)
	{
		ChaseTimer = 0.35f;
		const FIntPoint From = WalkableTileAt(L), To = WalkableTileAt(Pl);
		TArray<FIntPoint> Tiles;
		Path.Reset();
		// (a lair's in its cover after her outside it: out through the opening first (inside its walls' radius, not only its own
		// circle: past the circle it had dropped the opening and run at the walls), then round the cover toward her if she is
		// on its far side)
		if (bOpenGround && CoverR > 0.f && FVector::Dist2D(Pl, HomeAt) > CoverOutR)
		{
			if (FVector::Dist2D(L, HomeAt) < CoverOutR && FVector::Dist2D(L, CoverExit) > 120.f)
			{
				const FVector Gw = (CoverExit - HomeAt).GetSafeNormal2D();
				// (behind the opening's inner point: to it first, so the way out runs along the opening, not across a wall)
				const FVector In = HomeAt + Gw * CoverR * 0.5f;
				if (FVector::DotProduct(L - HomeAt, Gw) < CoverR * 0.5f - 50.f) Path.Add(FVector(In.X, In.Y, L.Z));
				Path.Add(CoverExit);
				CoverRound(CoverExit, Pl, Path);
			}
			// (out of it, near: round it, not across it, to her on its far side)
			else if (FVector::Dist2D(L, HomeAt) < CoverOutR + 600.f) CoverRound(L, Pl, Path);
		}
		if (bOpenGround || From == To || FMath::Abs(From.X - To.X) + FMath::Abs(From.Y - To.Y) == 1) Path.Add(Pl);
		else if (bSameSection && Section->FindPath(From, To, Tiles) && Tiles.Num() >= 2) { SetPathFromTiles(Tiles); if (Path.Num() > 0) Path.Last() = Pl; }
		else if (!bSameSection && Dist < 900.f) Path.Add(Pl);
		if (Path.Num() == 0)
		{
			CombatBranch = TEXT("nopath");
			bAggro = false; WaitTime = 1.f; GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul(); CurrentFoe = nullptr;
			return bAlly ? FollowPlayer(Dt, Pc) : false;
		}
	}
	GetCharacterMovement()->MaxWalkSpeed = ChaseSpeed32(FMath::Min(WalkSpeed * G->ChaseSpeedScale, G->MaxChaseSpeed * MaxChaseScale)) * SpeedMul();
	const FVector Dir2 = FVector(Path[0].X - L.X, Path[0].Y - L.Y, 0);
	if (!bOpenGround && WaitForDoor(L, Dir2)) { CombatBranch = TEXT("door"); return true; }
	if (Dir2.Size() < 70.f && Path.Num() > 1) { Path.RemoveAt(0); return true; }
	// (the list of 2026-11-20 (item 3): her ally in her way steps off her line, even on its way to a foe)
	if (bAlly) if (const FVector Yd = AllyYield15(); !Yd.IsNearlyZero()) { CombatBranch = TEXT("yield"); AddMovementInput(Yd, 1.f); SetWalkingAnim(true); return true; }
	FVector Side = FVector::ZeroVector;
	if (StuckTime > 0.5f) { const FVector Fw = Dir2.GetSafeNormal(); Side = FVector(-Fw.Y, Fw.X, 0) * (((int32)(StuckTime / 0.8f)) % 2 ? 1.f : -1.f); }
	// (mistward4: her allies chasing one monster keep apart, and come at it from either side)
	{
		FVector Mv = bAlly ? AllySteer(Dir2.GetSafeNormal() + Side * 0.9f) : (Dir2.GetSafeNormal() + Side * 0.9f).GetSafeNormal();
		// (the list of 2026-12-17, PR 13a: out in the wilds, turned off a lava line ahead (RDList29l.cpp; unchanged with rd.Lava29 0))
		if (bOpenGround && G) Mv = G->LavaSteer29(this, L, Mv);
		AddMovementInput(Mv, 1.f);
	}
	const float Speed = GetVelocity().Size2D();
	SetWalkingAnim(Walks34(Speed));
	if (bWalkingAnim) GaitRate32(Speed, 2.2f);
	StuckTime = FVector::Dist2D(L, LastPos) < 30.f * Dt ? StuckTime + Dt : FMath::Max(0.f, StuckTime - Dt);
	LastPos = L;
	if (StuckTime > 3.f) { StuckTime = 0.f; Path.Reset(); }
	return true;
}

void ARDMonster::KeepFeetOnFloor()
{
	const UCapsuleComponent* Cap = GetCapsuleComponent();
	if (!Cap || bFinalBoss || IsDead()) return;
	const float HH = Cap->GetScaledCapsuleHalfHeight();
	const FVector L = GetActorLocation();
	FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDMonsterFeet), false, this);
	// (down its middle from its top: the first static thing under its middle is the floor it stands in. Static geometry only, its
	// section's or the wilds' ground (PR #62's review: by the WorldStatic channel another pawn's capsule answered, and a monster
	// could have been set on her or on another monster); lifted at most 60 cm (the sewers' were 29 and 40), never onto furniture
	// it stands beside more than that)
	FCollisionObjectQueryParams Obj; Obj.AddObjectTypesToQuery(ECC_WorldStatic);
	if (GetWorld()->LineTraceSingleByObjectType(H, L + FVector(0, 0, HH), L - FVector(0, 0, HH + 150.f), Obj, Q)
		&& H.ImpactPoint.Z < L.Z && H.ImpactPoint.Z > L.Z - HH + 2.f && H.ImpactPoint.Z < L.Z - HH + 60.f)
		SetActorLocation(FVector(L.X, L.Y, H.ImpactPoint.Z + HH + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
}

/** the list of 2026-12-31, PR 8: a monster that fell out of a dungeon's floor (the hero's own safety net, for them): set down on the nearest free tile of its set. Nothing
 *  brought it back before; a tier opens at a share of its monsters slain, and one out of the world is never slain (no run was seen stopped by it) */
static bool RDMonsterFell35(ARDMonster* M, const ARDSection* S, const ARDDungeonGenerator* G)
{
	const FVector L = M->GetActorLocation();
	if (!G || G->FallResetDepth <= 0.f || L.Z > S->GetActorLocation().Z - G->FallResetDepth) return false;
	// (the floor of the set it stands in, as for her: after her down a stair it is 4.5 m under its own set's floor and has not fallen)
	const ARDSection* At = G->GetSection(G->WorldToSection(L));
	if (L.Z > (At ? FMath::Min(At->FloorZAt(L), (float)At->GetActorLocation().Z) : (float)S->GetActorLocation().Z) - G->FallResetDepth) return false;
	FVector Best = FVector::ZeroVector; double Bd = 1e18;
	// (never behind a locked door, unless it is that room's own: nobody could reach it there)
	for (int32 I = 0; I < S->GetNumRooms(); ++I)
		if (I == M->HomeRoom || !G->IsRoomLocked(S->Coord, I))
			for (const FVector& X : S->GetRoomFreeTiles(I)) if (const double D = FVector::DistSquared2D(X, L); D < Bd) { Bd = D; Best = X; }
	if (Bd > 1e17) return false;
	M->SetActorLocation(FVector(Best.X, Best.Y, S->FloorZAt(Best) + M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
	M->GetCharacterMovement()->StopMovementImmediately();
	UE_LOG(LogTemp, Warning, TEXT("RDGEN a monster fell out at (%.0f, %.0f, %.0f): set down at (%.0f, %.0f)"), L.X, L.Y, L.Z, Best.X, Best.Y);
	return true;
}

void ARDMonster::Tick(float Dt)
{
	Super::Tick(Dt);
	++SigTicks25;          // (the list of 2026-12-07, PR 3: counted for the significance manager's probe)
	if (!Section) return;
	if (!bOpenGround && !IsDead() && Section->Generator && !Section->Generator->bTown && !Section->Generator->bWild && RDMonsterFell35(this, Section, Section->Generator)) Path.Reset();
	if (FeetCheckLeft > 0.f) { FeetCheckLeft -= Dt; KeepFeetOnFloor(); }
	if (bAlly)
	{
		// (an ally the player's camera is in, or nearly: hidden while it is, so it never fills the view)
		const APlayerCameraManager* Cm = UGameplayStatics::GetPlayerCameraManager(this, 0);
		if (Cm)
		{
			const UCapsuleComponent* Cap = GetCapsuleComponent();
			const float Cr = Cap->GetScaledCapsuleRadius(), Ch = Cap->GetScaledCapsuleHalfHeight();
			const FVector Cc = GetActorLocation(), A0 = Cc - FVector(0, 0, Ch), A1 = Cc + FVector(0, 0, Ch);
			const float Cd = FMath::PointDistToSegment(Cm->GetCameraLocation(), A0, A1);
			const bool bHide = Cd < Cr + 70.f;
			if (bHide != IsHidden()) SetActorHiddenInGame(bHide);
		}
	}
	TickSounds(Dt);
	TickHover(Dt);             // (the final boss: it floats)
	if (bNew32) { TickFar32(Dt); PushHer32(Dt); }          // (the list of 2026-12-25, PR 6)
	if (bOpenGround && Body32.Num() > 0) TickLean34(Dt);          // (the list of 2026-12-28, PR 16: a long body along the ground's slope)
	if (Foe34.bFixed) TickFoe34(Dt);          // (the list of 2026-12-28, PR 12: its gun's turn)
	if (B29.Kind != 0) TickBehaveBody29(Dt);          // (the list of 2026-12-17, PR 21b: its kind looked up, its body's lift (RDList29y.cpp))
	bCircling = false;
	const bool bFought = bCombat && TickCombat(Dt);
	// (the final boss stepping round her keeps facing her: not turned to where it moves)
	if (bFinalBoss) GetCharacterMovement()->bOrientRotationToMovement = !bCircling;
	if (bFought) return;
	if (WaitTime > 0.f)
	{
		WaitTime -= Dt;
		SetWalkingAnim(false);
		if (Rests32.Num() > 0) TickRest32(Dt);          // (the list of 2026-12-25, PR 6: it grazes, it looks about)
		if (WaitTime <= 0.f && Path.Num() == 0) PickTrip();
		return;
	}
	if (Path.Num() == 0) { WaitTime = R.FRandRange(2.f, 6.f); return; }
	const FVector L = GetActorLocation();
	const FVector Target = Path[0];
	const FVector Dir2 = FVector(Target.X - L.X, Target.Y - L.Y, 0);
	GetCharacterMovement()->MaxWalkSpeed = (HerdSpeed34 > 0.f ? HerdSpeed34 : WalkSpeed) * SpeedMul();      // (level 5: a spell may slow it; list 34: a herd's own pace)
	// a closed door between here and the next waypoint: push it open and wait
	if (WaitForDoor(L, Dir2)) return;
	// the player ahead: step aside toward the wall away from her (hallways are 3 m wide), wait if she is right there
	FVector Side = FVector::ZeroVector;
	if (const AActor* P = Section->Generator ? Section->Generator->GetTrackedActor() : UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector Dp = (P->GetActorLocation() - L) * FVector(1, 1, 0);
		const FVector Fw = Dir2.GetSafeNormal();
		if (!bCombat && Dp.Size() < 400.f && FVector::DotProduct(Dp.GetSafeNormal(), Fw) > 0.2f)
		{
			const FVector Rt(-Fw.Y, Fw.X, 0);
			Side = Rt * (FVector::DotProduct(Dp, Rt) > 0.f ? -1.f : 1.f);
			if (Dp.Size() < 170.f) { AddMovementInput(Side, 0.5f); SetWalkingAnim(Walks34(GetVelocity().Size2D())); StuckTime = 0.f; return; }
		}
	}
	if (Dir2.Size() < 70.f)
	{
		Path.RemoveAt(0);
		if (Path.Num() == 0) { ++TripsDone; WaitTime = R.FRandRange(3.f, 9.f); }
		return;
	}
	// brushing furniture / a barrel in a hallway: slide sideways for a moment (alternating sides per attempt)
	if (StuckTime > 0.5f && Side.IsZero())
	{
		const FVector Fw = Dir2.GetSafeNormal();
		Side = FVector(-Fw.Y, Fw.X, 0) * ((Repaths + (int32)(StuckTime / 0.8f)) % 2 ? 1.f : -1.f);
	}
	{
		FVector Mv = (Dir2.GetSafeNormal() + Side * 0.9f).GetSafeNormal();
		// (the list of 2026-12-17, PR 13a: out in the wilds, turned off a lava line ahead (RDList29l.cpp; unchanged with rd.Lava29 0))
		if (bOpenGround && Section->Generator) Mv = Section->Generator->LavaSteer29(this, L, Mv);
		AddMovementInput(Mv, Side.IsZero() ? 1.f : 0.7f);
	}
	const float Speed = GetVelocity().Size2D();
	// (the list of 2026-12-28: pressed against another out in the open it lurched between 0 and 38 cm/s, never slow for long enough to be held up, and its walk went on and off
	// twice a second (888 gait34's record): slow is by its own pace there, and while it is slow its walk goes on; then a longer rest)
	extern bool RDGait34On(); const bool bOpen34 = bOpenGround && RDGait34On();
	if (!bOpen34 || !bWalkingAnim || StuckTime < 0.2f) SetWalkingAnim(Walks34(Speed));
	if (bWalkingAnim) GaitRate32(Speed, 1.6f);
	// stuck (furniture corner, another monster): pick another trip
	StuckTime = FVector::Dist2D(L, LastPos) < (bOpen34 ? FMath::Max(30.f, 0.45f * GetCharacterMovement()->MaxWalkSpeed) : 30.f) * Dt ? StuckTime + Dt : FMath::Max(0.f, StuckTime - Dt * (bOpen34 ? 0.5f : 1.f));
	LastPos = L;
	if (StuckTime > 2.5f) { ++Repaths; StuckTime = 0.f; Path.Reset(); WaitTime = R.FRandRange(0.5f, 2.f) * (bOpen34 ? 6.f : 1.f); if (bOpen34) SetWalkingAnim(false); HoldUntil34 = GetWorld()->GetTimeSeconds() + WaitTime; }
}

// ------------------------------------------------------------------------------------------------ wounds
FVector ARDMonster::AddWound(const FVector& Strike, const FVector& From, float Share)
{
	USkeletalMeshComponent* M = GetMesh();
	const FVector Center = GetActorLocation();
	const FVector Away = ((Center - From) * FVector(1, 1, 0)).GetSafeNormal(1e-4f, -GetActorForwardVector());
	const float MeshScale = FMath::Max((float)M->GetComponentScale().X, 0.01f);
	FWound Wd;
	Wd.Radius = FMath::Clamp(12.f + 26.f * Share, 14.f, 25.f);
	FVector World = Strike;
	// the vertex nearest to the weapon with the pose as it is now (a spread of the mesh's vertices is enough), rather on
	// the attacker's side and not inside a wound it already has
	const FSkeletalMeshRenderData* RD = M->GetSkeletalMeshRenderData();
	if (RD && RD->LODRenderData.Num() > 0)
	{
		const int32 LODIdx = FMath::Clamp(RD->GetPendingFirstLODIdx(0), 0, RD->LODRenderData.Num() - 1);
		const FSkeletalMeshLODRenderData& LOD = RD->LODRenderData[LODIdx];
		const FPositionVertexBuffer& PB = LOD.StaticVertexBuffers.PositionVertexBuffer;
		FSkinWeightVertexBuffer* SW = M->GetSkinWeightBuffer(LODIdx);
		const int32 Num = (int32)PB.GetNumVertices();
		if (Num > 0 && PB.GetVertexData() && SW && SW->GetNeedsCPUAccess() && (int32)SW->GetNumVertices() == Num)
		{
			TArray<FMatrix44f> RefToLocals;
			M->CacheRefToLocalMatrices(RefToLocals);
			const FTransform Xf = M->GetComponentTransform();
			const int32 Step = FMath::Max(1, Num / 1200);
			float Best = MAX_flt;
			// (a monster spawned this frame has no bone matrices yet: the skinning read past the empty array (a test's arrow
			// struck one): the nearest bone below instead)
			// (a body that follows a leader pose reads the leader's bones through its bone map, which is made on its first tick:
			// empty before it, read past too)
			const bool bPose = RefToLocals.Num() > 0 && RefToLocals.Num() >= M->GetNumBones() && (!M->LeaderPoseComponent.IsValid() || M->GetLeaderBoneMap().Num() > 0)
				&& M->GetNumComponentSpaceTransforms() > 0;
			for (int32 V = SR.RandRange(0, Step - 1); bPose && V < Num; V += Step)
			{
				const FVector P = Xf.TransformPosition(FVector(USkinnedMeshComponent::GetSkinnedVertexPosition(M, V, LOD, *SW, RefToLocals)));
				float Cost = FVector::Dist(P, Strike) + 0.8f * FVector::DotProduct(P - Center, Away) + 0.5f * FVector::Dist2D(P, Center);
				const FVector3f Ref = PB.VertexPosition(V);
				for (const FWound& O : Wounds) if (FVector3f::Dist(Ref, O.Ref) < O.Radius / MeshScale * 1.3f) Cost += 30.f;
				if (Cost < Best) { Best = Cost; Wd.Vertex = V; Wd.Ref = Ref; World = P; }
			}
		}
	}
	if (Wd.Vertex < 0)
	{
		// (no vertex data to read: the nearest bone, with a wound big enough to reach the skin around it)
		FVector BoneAt = Center;
		Wd.Bone = M->FindClosestBone(Strike, &BoneAt);
		const int32 BI = M->GetBoneIndex(Wd.Bone);
		if (BI != INDEX_NONE && M->GetSkeletalMeshAsset())
			Wd.Ref = FVector3f(FAnimationRuntime::GetComponentSpaceTransformRefPose(M->GetSkeletalMeshAsset()->GetRefSkeleton(), BI).GetLocation());
		Wd.Radius *= 2.2f;
		World = BoneAt;
	}
	if (Wounds.Num() < MaxWounds) Wounds.Add(Wd);
	else
	{
		// it cannot carry more: the nearest wound opens further
		int32 Near = 0;
		for (int32 I = 1; I < Wounds.Num(); ++I) if (FVector3f::Dist(Wounds[I].Ref, Wd.Ref) < FVector3f::Dist(Wounds[Near].Ref, Wd.Ref)) Near = I;
		Wounds[Near].Radius = FMath::Min(Wounds[Near].Radius * 1.15f, 30.f);
		World = GetWoundLocation(Near);
	}
	PushWounds();
	return World;
}

void ARDMonster::PushWounds()
{
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	USkeletalMeshComponent* M = GetMesh();
	if (!WoundMID)
	{
		if (!G || !G->WoundMaterial) return;
		WoundMID = UMaterialInstanceDynamic::Create(G->WoundMaterial, this);
		WoundMID->SetVectorParameterValue(TEXT("Seed"), FLinearColor(SR.FRandRange(0.f, 100.f), SR.FRandRange(0.f, 100.f), SR.FRandRange(0.f, 100.f), 0.f));
		M->SetOverlayMaterial(WoundMID);
	}
	const float MeshScale = FMath::Max((float)M->GetComponentScale().X, 0.01f);
	for (int32 I = 0; I < Wounds.Num(); ++I)
		WoundMID->SetVectorParameterValue(FName(*FString::Printf(TEXT("Wound%d"), I)), FLinearColor(Wounds[I].Ref.X, Wounds[I].Ref.Y, Wounds[I].Ref.Z, Wounds[I].Radius / MeshScale));
	WoundMID->SetScalarParameterValue(TEXT("Bleed"), 1.f - Health / FMath::Max(MaxHealth, 1.f));
}

FVector ARDMonster::GetWoundLocation(int32 Index) const
{
	if (!Wounds.IsValidIndex(Index)) return GetActorLocation();
	const FWound& Wd = Wounds[Index];
	USkeletalMeshComponent* M = GetMesh();
	if (Wd.Vertex < 0) return Wd.Bone.IsNone() ? GetActorLocation() : M->GetBoneLocation(Wd.Bone);
	const FSkeletalMeshRenderData* RD = M->GetSkeletalMeshRenderData();
	if (!RD || RD->LODRenderData.Num() == 0) return GetActorLocation();
	const int32 LODIdx = FMath::Clamp(RD->GetPendingFirstLODIdx(0), 0, RD->LODRenderData.Num() - 1);
	const FSkeletalMeshLODRenderData& LOD = RD->LODRenderData[LODIdx];
	FSkinWeightVertexBuffer* SW = M->GetSkinWeightBuffer(LODIdx);
	if (!SW || Wd.Vertex >= (int32)LOD.StaticVertexBuffers.PositionVertexBuffer.GetNumVertices()) return GetActorLocation();
	return M->GetComponentTransform().TransformPosition(FVector(USkinnedMeshComponent::GetSkinnedVertexPosition(M, Wd.Vertex, LOD, *SW)));
}

// ------------------------------------------------------------------------------------------------ sound
void ARDMonster::Roar()
{
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const float Now = GetWorld()->GetTimeSeconds();
	if (!G || Now - RoarTime < 8.f) return;
	RoarTime = Now;
	G->PlaySoundAt(SndRoar, GetActorLocation());
	VoiceTimer = FMath::Max(VoiceTimer, 3.5f);
	// (the list of 2026-12-25, PR 6: it stands and roars)
	if (RoarClip32 && AttackTime < 0.f && !bDead) { Clip32(RoarClip32, false, 0.2f); Stun = FMath::Max(Stun, RDClipLength(RoarClip32) * 0.9f); }
}

void ARDMonster::TickSounds(float Dt)
{
	ARDDungeonGenerator* G = Section->Generator;
	if (!G || bDead || B29.bBuried) return;          // (PR #305's review: a hidden ambusher makes no sound)
	const AActor* P = G->GetTrackedActor();
	if (!P) return;
	const FVector L = GetActorLocation();
	const bool bNear = FVector::DistSquared(L, P->GetActorLocation()) < 3200.f * 3200.f;
	// a footstep for every StepLength of ground it covers
	StepDist += FVector::Dist2D(L, StepPos); StepPos = L;
	if (StepDist >= StepLength)
	{
		StepDist = 0.f;
		if (bNear && !SndStep.IsNone()) G->PlaySoundAt(SndStep, L - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	}
	// its voice now and then: a growl while it wanders, more often on the chase
	VoiceTimer -= Dt;
	if (VoiceTimer <= 0.f)
	{
		VoiceTimer = bAggro ? SR.FRandRange(2.5f, 5.f) : SR.FRandRange(7.f, 15.f);
		if (bNear && !SndIdle.IsNone() && AttackTime < 0.f && Stun <= 0.f) G->PlaySoundAt(SndIdle, L);
	}
	// wounded: it drips, faster the less it has left
	if (Wounds.Num() > 0 && bNear)
	{
		DripTimer -= Dt;
		if (DripTimer <= 0.f)
		{
			DripTimer = SR.FRandRange(0.25f, 0.7f) / FMath::Clamp(1.f - Health / FMath::Max(MaxHealth, 1.f), 0.25f, 1.f);
			if (URDBloodComponent* B = G->GetBlood()) B->Drip(GetWoundLocation(SR.RandRange(0, Wounds.Num() - 1)));
		}
	}
}
