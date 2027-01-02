// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), its thirteenth PR: the bunkers' treasure and her
// guns (`988 loot` makes the things: SourceArt/list34/bunker_loot34.json).
//   - A gun is a found weapon as a crossbow is: its hold, its aim (the nearest monster before her that she can see), its clip, its wear and its bolt's
//     flight are the crossbow's (StartAttackWith, TickBolts, Burst). New here (FRDWeaponDef::Gun34): the magazine, the reload (X, the left stick
//     pressed in, or by itself once it is empty), the shells carried, several pellets in a cone, a flame thrower's cone of fire, and the noise.
//   - A gun with an empty magazine and no shells is a club: its fit's Club* values stand in its live def's place until she has shells again.
//   - Its shot is heard: a monster within its NoiseM hunts her, a wild person as at a lock broken (a wall between halves it, two stop it).
//   - What a bunker's containers, tables and prizes hold (FRDItemDef::BunkerWeight34); a set of six named things; the charms' "gas", "spells", "minions".
// rd.Guns34 (1; 0: no gun, shell or gun's blueprint in any draw; what she carries stays hers and works).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDTown.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "RD/RDMistward.h"
#include "RD/RDDamage29.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"
#include "Misc/ScopeExit.h"
#include "InputCoreTypes.h"
#include "NiagaraComponent.h"
#include "Particles/ParticleSystemComponent.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDGuns34, Log, All);

static TAutoConsoleVariable<int32> CVarRDGuns34(TEXT("rd.Guns34"), 1,
	TEXT("The bunkers' guns (the list of 2026-12-28): 1 (default) found in the bunkers with their shells and blueprints; 0 in no draw (a gun she carries stays hers)."), ECVF_Default);

bool ARDDungeonGenerator::Guns34On() { return CVarRDGuns34.GetValueOnGameThread() != 0; }

/** her montages' slot (RDCombat.cpp's) */
static const FName RDG34Slot(TEXT("DefaultSlot"));
/** a monster that heard a shot hunts her this long (s), as the fog's cough's */
static constexpr float RDG34HuntSeconds = 12.f;
/** the two ways' first walls this near each other are one wall (cm) */
static constexpr float RDG34WallCm = 120.f;
/** a puff of flame: how long it lives (s), how many a shot */
static constexpr float RDG34PuffLife = 0.5f;
static constexpr int32 RDG34Puffs = 4;

static FName RDG34Key(const FRDWeaponDef& W) { return W.Item.IsNone() ? W.Name : W.Item; }

// ================================================================================================ the magazine
bool URDCombatComponent::IsGun34(int32 Index) const
{
	return Generator && Generator->Weapons.IsValidIndex(Index) && Generator->Weapons[Index].Gun34.Magazine > 0 && !Generator->Weapons[Index].bClub34;
}

int32 URDCombatComponent::GetGunRounds34(int32 Index) const
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index)) return 0;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	const int32* N = GunMags34.Find(RDG34Key(W));
	return N ? FMath::Clamp(*N, 0, W.Gun34.Magazine) : W.Gun34.Magazine;          // (a gun found comes loaded)
}

int32 URDCombatComponent::GetGunShells34(int32 Index) const
{
	return Generator && Generator->Weapons.IsValidIndex(Index) && Generator->Weapons[Index].Gun34.Magazine > 0 ? GetItemCount(Generator->Weapons[Index].Gun34.Shell) : 0;
}

void URDCombatComponent::SetGunRounds34(int32 Index, int32 N)
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index) || Generator->Weapons[Index].Gun34.Magazine <= 0) return;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	GunMags34.Add(RDG34Key(W), FMath::Clamp(N, 0, W.Gun34.Magazine));
}

bool URDCombatComponent::SetGunMode34(int32 Index, bool bClub)
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index)) return false;
	FRDWeaponDef& W = Generator->Weapons[Index];
	if (W.Gun34.Magazine <= 0 || W.bClub34 == bClub) return false;
	// (never under an attack or a shot still flying: both read the live def)
	if (AttackTime >= 0.f && AttackIndex == Index) return false;
	for (const FBolt& B : Bolts) if (B.Weapon == Index && B.Shot34 > 0) return false;
	const int32 Ix = Generator->FindItem(W.Item);
	const FName Hero = Generator->CurrentHero;
	const FRDWeaponFit* Fit = Ix >= 0 ? Generator->Items[Ix].WeaponFits.FindByPredicate([Hero](const FRDWeaponFit& F) { return F.Hero == Hero; }) : nullptr;
	if (!Fit || (bClub && Fit->Weapon.Gun34.ClubAttacks.Num() == 0)) return false;
	const FRDWeaponDef& Own = Fit->Weapon;
	const FRDGun34& G = Own.Gun34;
	W.bClub34 = bClub;
	W.bSpell = !bClub && Own.bSpell;
	W.Attacks = bClub ? G.ClubAttacks : Own.Attacks;
	W.AttackStarts = bClub ? G.ClubStarts : Own.AttackStarts;
	W.AttackEnds = bClub ? G.ClubEnds : Own.AttackEnds;
	W.HitTimes = bClub ? G.ClubHits : Own.HitTimes;
	W.PlayRate = bClub ? G.ClubRate : Own.PlayRate;
	W.Reach = bClub ? G.ClubReach : Own.Reach;
	W.Arc = bClub ? G.ClubArc : Own.Arc;
	W.Damage = bClub ? G.ClubDamage : Own.Damage;
	W.Grip = bClub ? G.ClubGrip : Own.Grip;
	W.SoundKey = bClub ? G.ClubSound : Own.SoundKey;
	W.DamageType = bClub ? ERDDamageType::Blunt : Own.DamageType;
	if (NextOf.IsValidIndex(Index)) NextOf[Index] = 0;
	if (Index == WeaponIndex && WeaponComp) WeaponComp->SetRelativeTransform(W.Grip);
	ShowLoadedBolt(true);
	if (bClub) { ++GunClubs34; SetMessage(FString::Printf(TEXT("No %s left: the %s is a club until you find some"), *G.Shell.ToString().ToLower(), *W.Name.ToString().ToLower())); }
	return true;
}

void URDCombatComponent::GunDrawn34(int32 Index)
{
	StopReload34();
	bGun34On = Generator && Generator->Weapons.IsValidIndex(Index) && Generator->Weapons[Index].Gun34.Magazine > 0;
	if (bGun34On) SetGunMode34(Index, GetGunRounds34(Index) <= 0 && GetGunShells34(Index) <= 0);
}

void URDCombatComponent::GunGone34(FName Item)
{
	// (the last of a gun gone: the next one found comes loaded)
	// (the list of 2026-12-31: nor is it poisoned: the coat goes with the blade)
	if (Item.IsNone() || !(GunMags34.Contains(Item) || Coats35.Contains(Item)) || !Generator) return;
	if (!Generator->Weapons.ContainsByPredicate([Item](const FRDWeaponDef& W) { return RDG34Key(W) == Item; })) { GunMags34.Remove(Item); Coats35.Remove(Item); CoatLeft35.Remove(Item); }
}

// ================================================================================================ the reload
void URDCombatComponent::StopReload34()
{
	ReloadBack34 = NAME_None;
	if (ReloadLeft34 < 0.f) return;
	ReloadLeft34 = -1.f;
	if (bReloadClip34) if (USkeletalMeshComponent* M = Body()) if (UAnimInstance* Ai = M->GetAnimInstance()) Ai->StopSlotAnimation(0.15f, RDG34Slot);
	bReloadClip34 = false;
}

bool URDCombatComponent::Reload34()
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	auto Say = [&](const FString& T) { if (Now - NoManaTime > 0.6f) SetMessage(T); NoManaTime = Now; return false; };
	if (!Generator || bDead || !Generator->Weapons.IsValidIndex(WeaponIndex) || Generator->Weapons[WeaponIndex].Gun34.Magazine <= 0) return false;
	if (AttackTime >= 0.f || RollTime >= 0.f || ReloadLeft34 > 0.f) return false;
	const int32 Mag = GetGunRounds34(WeaponIndex), Have = GetGunShells34(WeaponIndex);
	const FString Shell = Generator->Weapons[WeaponIndex].Gun34.Shell.ToString().ToLower();
	if (Mag >= Generator->Weapons[WeaponIndex].Gun34.Magazine) return Say(FString::Printf(TEXT("The %s is loaded"), *Generator->Weapons[WeaponIndex].Name.ToString().ToLower()));
	if (Have <= 0) return Say(FString::Printf(TEXT("You have no %s"), *Shell));
	if (Generator->Weapons[WeaponIndex].bClub34 && !SetGunMode34(WeaponIndex, false)) return false;
	const FRDWeaponDef& W = Generator->Weapons[WeaponIndex];
	ReloadLeft34 = FMath::Max(W.Gun34.ReloadSeconds, 0.1f) / (1.f + GetHaste());
	const AActor* O = GetOwner();
	if (O && !W.Gun34.ReloadSound.IsNone()) Generator->PlaySoundAt(W.Gun34.ReloadSound, O->GetActorLocation());
	if (UAnimSequenceBase* C = W.Gun34.ReloadClip)
		if (USkeletalMeshComponent* M = Body()) if (UAnimInstance* Ai = M->GetAnimInstance())
			bReloadClip34 = Ai->PlaySlotAnimationAsDynamicMontage(C, RDG34Slot, 0.15f, 0.2f, C->GetPlayLength() / ReloadLeft34, 1, -1.f, 0.f) != nullptr;
	return true;
}

void URDCombatComponent::FinishReload34()
{
	ReloadLeft34 = -1.f; bReloadClip34 = false;
	// (drawn only to be loaded: what she held before is in her hand again, and with it the shield, which goes with no gun)
	ON_SCOPE_EXIT
	{
		const FName Back = ReloadBack34; ReloadBack34 = NAME_None;
		if (!Back.IsNone()) if (const int32 I = Generator->Weapons.IndexOfByPredicate([Back](const FRDWeaponDef& W) { return W.Name == Back; }); I >= 0) SelectWeapon(I);
	};
	if (!IsGun34(WeaponIndex)) return;
	const FRDWeaponDef& W = Generator->Weapons[WeaponIndex];
	const FName Shell = W.Gun34.Shell;
	const int32 Mag = GetGunRounds34(WeaponIndex), Take = FMath::Min(W.Gun34.Magazine - Mag, GetItemCount(Shell));
	if (Take <= 0) return;
	RemoveCarried(Shell, Take);
	SetGunRounds34(WeaponIndex, Mag + Take);
	++GunReloads34;
	SetMessage(FString::Printf(TEXT("The %s is loaded: %d in it, %d %s more"), *W.Name.ToString().ToLower(), Mag + Take, GetItemCount(Shell), *Shell.ToString().ToLower()));
}

bool URDCombatComponent::GunReady34(int32 Index)
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index) || Generator->Weapons[Index].Gun34.Magazine <= 0) return true;
	if (ReloadLeft34 > 0.f)
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now - NoManaTime > 0.6f) SetMessage(TEXT("Reloading"));
		NoManaTime = Now;
		return false;
	}
	if (GetGunRounds34(Index) > 0) { SetGunMode34(Index, false); return IsGun34(Index); }
	if (GetGunShells34(Index) > 0)
	{
		// (the list of 2026-12-31: one not in her hand is drawn to be loaded. Left where it was it was never ready: the pilot, which strikes with any of her
		// weapons undrawn, stood off from a leech for 29 minutes with an empty pistol as her best shot)
		const FName Held = Index != WeaponIndex && Generator->Weapons.IsValidIndex(WeaponIndex) ? Generator->Weapons[WeaponIndex].Name : NAME_None;
		if (Index != WeaponIndex) SelectWeapon(Index);
		if (Index == WeaponIndex && Reload34()) ReloadBack34 = Held;
		return false;
	}
	// (none left: its last shot may still be flying: a club once it has landed)
	SetGunMode34(Index, true);
	return !IsGun34(Index);
}

void URDCombatComponent::TickGun34(float Dt)
{
	// (the flames' puffs fly on whatever she does)
	for (int32 I = Puffs34.Num() - 1; I >= 0; --I)
	{
		FPuff34& P = Puffs34[I];
		P.Left -= Dt;
		UFXSystemComponent* C = P.Fx.Get();
		if (P.Left <= 0.f || !C) { Puffs34.RemoveAtSwap(I); continue; }
		P.Vel *= FMath::Max(1.f - 1.6f * Dt, 0.f);
		C->AddWorldOffset((P.Vel + FVector(0.f, 0.f, 40.f)) * Dt);
	}
	if (!Generator || !Generator->Weapons.IsValidIndex(WeaponIndex) || Generator->Weapons[WeaponIndex].Gun34.Magazine <= 0)
	{
		StopReload34();
		if (Puffs34.Num() == 0) bGun34On = false;
		return;
	}
	if (bDead) { StopReload34(); return; }
	if (ReloadLeft34 > 0.f)
	{
		ReloadLeft34 -= Dt;
		if (ReloadLeft34 <= 0.f) FinishReload34();
		return;
	}
	if (AttackTime >= 0.f || RollTime >= 0.f) return;
	if (GetGunRounds34(WeaponIndex) > 0) { if (!IsGun34(WeaponIndex)) SetGunMode34(WeaponIndex, false); }
	else if (GetGunShells34(WeaponIndex) > 0) Reload34();          // (empty, with shells: by itself)
	else if (IsGun34(WeaponIndex)) SetGunMode34(WeaponIndex, true);
}

void URDCombatComponent::TickGunInput34(const APlayerController* PC)
{
	if (!bGun34On || !PC || !Generator || Generator->bMapOpen) return;
	if (PC->WasInputKeyJustPressed(EKeys::X) || PC->WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)) Reload34();
}

// ================================================================================================ the shot
void URDCombatComponent::ShootGun34()
{
	const FRDWeaponDef* W = AttackWeapon();
	USkeletalMeshComponent* M = Body();
	AActor* O = GetOwner();
	if (!W || !M || !O || !Generator) return;
	StopCharge();
	const FRDGun34& G = W->Gun34;
	const int32 Mag = GetGunRounds34(AttackIndex);
	if (Mag <= 0) return;
	SetGunRounds34(AttackIndex, Mag - 1);
	++GunShots34; ++BoltsCast;
	const FVector Fw = O->GetActorForwardVector(), Chest = O->GetActorLocation() + FVector(0.f, 0.f, 45.f) + Fw * 15.f;
	FVector From = (W->bBoltFromWeapon && WeaponComp) ? WeaponComp->GetComponentTransform().TransformPosition(W->BoltMuzzle) : M->GetSocketLocation(W->SpellBone) + Fw * 12.f;
	ARDMonster* Tg = LastTarget.Get();
	if (Tg && Tg->IsDead()) Tg = nullptr;
	// (its muzzle is past what presses against her, or through a wall she stands at: the shot starts at her chest then)
	{
		FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDGunMuzzle34), false, O);
		const bool bWall = GetWorld()->LineTraceSingleByChannel(H, Chest, From, ECC_Visibility, Q);
		const bool bNear = Tg && FVector::Dist2D(Tg->GetActorLocation(), O->GetActorLocation()) - Tg->ReachRadius18() < FVector::Dist2D(From, O->GetActorLocation()) + 20.f;
		if (bWall || bNear) From = Chest;
	}
	FVector Dir = Fw;
	TWeakObjectPtr<ARDWildAnimal> Animal;
	if (Tg) Dir = (Tg->GetActorLocation() + FVector(0.f, 0.f, Tg->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.15f) - From).GetSafeNormal();
	else if (Generator->bWild)
	{
		// (as a bolt: with no monster, the nearest live animal within 30 degrees of her facing and 45 m, LaunchBolt's)
		ARDWildAnimal* Best = nullptr; float Bd = 4500.f;
		for (ARDWildAnimal* An : Generator->WildAnimals)
		{
			if (!IsValid(An) || An->IsDead()) continue;
			const FVector D = An->BodyCenter() - O->GetActorLocation();
			const float Dd = D.Size2D();
			if (Dd < Bd && FVector::DotProduct(D.GetSafeNormal2D(), Fw.GetSafeNormal2D()) > FMath::Cos(FMath::DegreesToRadians(30.f))) { Bd = Dd; Best = An; }
		}
		if (Best) { Animal = Best; Dir = (Best->BodyCenter() - From).GetSafeNormal(); }
	}
	if (Dir.IsNearlyZero()) Dir = Fw;
	LastGunFrom34 = LastBoltFrom = From; LastGunAim34 = Dir; LastPellets34.Reset();
	const float Whole = GetDamageOf(AttackIndex);          // (an ambush's factor with it: the shot leaves now)
	const int32 Shot = GunShots34;
	Generator->GunNoise34(From, G.NoiseM * 100.f);          // (first: a flame burns in the same moment, and who burns has no need to hear)
	if (G.bFlame) FlameGun34(*W, From, Dir, Whole);
	else
	{
		// (an ambush: counted here with all its pellets, as LaunchBolt's)
		if (bAmbushArmed) { ++Ambushes; AmbushDamage += Whole; bAmbushArmed = false; }
		// (the spread from the gun's name and the shot's number: the same fight gives the same pellets)
		FRandomStream R((int32)HashCombine(RDNameHash(RDG34Key(*W)), (uint32)Shot * 2654435761u));
		const int32 N = FMath::Max(G.Pellets, 1);
		const FRDSlashDef* Sl = SlashOf(AttackIndex);
		for (int32 K = 0; K < N; ++K)
		{
			FBolt B;
			B.At = From; B.Weapon = AttackIndex; B.bFree = false;
			if (N == 1) B.Animal = Animal;
			const FVector D = G.Spread > 0.f ? R.VRandCone(Dir, FMath::DegreesToRadians(G.Spread)) : Dir;
			LastPellets34.Add(D);
			B.Vel = D * W->BoltSpeed;
			if (Tg) B.Target = Tg;
			B.Dmg = Whole / N; B.Shot34 = Shot; B.Whole34 = Whole;
			const FRotator Rt = B.Vel.Rotation();
			if (W->BoltEffect) B.Fx = SpawnFx(W->BoltEffect, From, Rt, W->BoltEffectScale);
			if (W->BoltMesh && G.bDrawBolt)
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(O);
				C->SetMobility(EComponentMobility::Movable);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
				C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
				C->SetStaticMesh(W->BoltMesh);
				C->RegisterComponent();
				PlaceBoltMesh(C, *W, B.At, B.Vel);
				SpellComps.Add(C); B.Mesh = C;
				if (Sl && Sl->bTrail && K == 0) StartSlashTrail(*Sl, C, 2.f);
			}
			Bolts.Add(B);
		}
		if (Sl) PlaySwingSlash(*Sl, Dir * W->BoltSpeed);
	}
	if (G.MuzzleEffect) FireFx31(G.MuzzleEffect, From, Dir.Rotation(), G.MuzzleScale);
	if (UPointLightComponent* L = MakeLight(From + Dir * 20.f, W->SpellLightColor, W->SpellLightIntensity, G.bFlame ? 1100.f : 700.f)) Flashes.Add({ L, 0.f, W->SpellLightIntensity });
	Generator->PlaySoundAt(FName(*(TEXT("Player.Cast.") + WeaponSound(*W).ToString())), From);
	UE_LOG(LogRDGuns34, Verbose, TEXT("RDGUN %s shot %d: %.1f in all, %d left in it"), *W->Name.ToString(), Shot, Whole, Mag - 1);
}

void URDCombatComponent::FlameGun34(const FRDWeaponDef& W, const FVector& From, const FVector& Dir, float Dmg)
{
	AActor* O = GetOwner();
	const FRDGun34& G = W.Gun34;
	const FVector L = O->GetActorLocation(), Fw = Dir.GetSafeNormal2D().IsNearlyZero() ? O->GetActorForwardVector() : Dir.GetSafeNormal2D();
	const float MinCos = FMath::Cos(FMath::DegreesToRadians(G.FlameAngle)), Reach = W.Reach;
	const FName HitSound = HitSoundOf(W);
	const FRDSlashDef* Sl = SlashOf(AttackIndex);
	bool bAny = false;
	// (every one in the cone that she can see, once a shot; the wilds' animals and people and a town's dummies as a blow's)
	for (ARDMonster* Mo : Generator->GetMonsters())
	{
		if (!Mo || Mo->IsDead() || Mo->IsBuried29()) continue;
		FVector D = (Mo->GetActorLocation() - L) * FVector(1, 1, 0);
		float Dist = D.Size() - Mo->ReachRadius18();
		FVector BodyAt; const bool bBody = Mo->BodyNear32(L, 200.f, D, Dist, &BodyAt);
		if (Dist > Reach || Mo->SpanZ18(L.Z) > 260.f) continue;
		if (Dist > 40.f && FVector::DotProduct(D.GetSafeNormal(), Fw) < MinCos) continue;
		if (!CanSee(L + FVector(0.f, 0.f, 50.f), Mo)) continue;
		Generator->PlaySoundAt(HitSound, Mo->GetActorLocation());
		const FName WasElement = Generator->HitElement; Generator->HitElement = RDHitWeapon();
		bool bKilled;
		{
			FRDHitTypeScope29 Ts(Generator->HitType29, W.DamageType != ERDDamageType::None ? W.DamageType : ERDDamageType::Fire);
			bKilled = Mo->ApplyDamageAt(Dmg, O, bBody ? &BodyAt : nullptr);
		}
		Generator->HitElement = WasElement;
		Generator->AddHitText(bBody ? BodyAt + FVector(0, 0, 60.f) : Mo->GetActorLocation() + FVector(0, 0, Mo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Dmg, false);
		DamageDealt += Dmg; ++HitsLanded; ++BoltsOnMonsters; bAny = true;
		if (bKilled) ++Kills;
		if (Sl) SlashHit(*Sl, Mo, Dmg, bBody ? BodyAt : Mo->GetActorLocation(), true);
		if (bAmbushArmed) AmbushDamage += Dmg;
	}
	if (bAmbushArmed) { ++Ambushes; bAmbushArmed = false; }
	if (bAny) { LastHitTime = GetWorld()->GetTimeSeconds(); WearOut(AttackIndex); }
	if (Generator->bTown) Generator->HitTownDummiesInArc(L, Fw, Reach, MinCos, 1.f, HitSound, Dmg);
	if (Generator->bWild)
	{
		Generator->HitWildAnimalsInArc(L, Fw, Reach, MinCos, Dmg, HitSound);
		Generator->HitFarmAnimalsInArc14(L, Fw, Reach, MinCos, Dmg, HitSound);
		Generator->HitWildFolkInArc14(L, Fw, Reach, MinCos, Dmg, HitSound, O);
	}
	// (its look: puffs of fire thrown out in the cone, slowing as they go; TickGun34 moves them, TimedFx ends them)
	if (G.FlameEffect)
		for (int32 K = 0; K < RDG34Puffs; ++K)
		{
			const float A = FMath::DegreesToRadians(G.FlameAngle * 0.7f * (K - (RDG34Puffs - 1) * 0.5f) / FMath::Max((RDG34Puffs - 1) * 0.5f, 0.5f));
			const FVector D = Dir.RotateAngleAxisRad(A, FVector::UpVector);
			LastPellets34.Add(D);
			if (UFXSystemComponent* C = SpawnFx(G.FlameEffect, From + D * 10.f, D.Rotation(), G.FlameScale))
			{
				TimedFx.Add({ C, RDG34PuffLife, true });
				Puffs34.Add({ C, D * Reach * (1.9f + 0.25f * (K % 2)), RDG34PuffLife });
			}
		}
}

// ================================================================================================ its lines
FString URDCombatComponent::GunLine34(int32 Index) const
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index) || Generator->Weapons[Index].Gun34.Magazine <= 0) return FString();
	if (Index == WeaponIndex && ReloadLeft34 > 0.f) return TEXT("reloading");
	const int32 Mag = GetGunRounds34(Index), Have = GetGunShells34(Index);
	return Mag <= 0 && Have <= 0 ? FString(TEXT("club")) : FString::Printf(TEXT("%d / %d"), Mag, Have);
}

FString URDCombatComponent::GunWords34(int32 Index) const
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index) || Generator->Weapons[Index].Gun34.Magazine <= 0) return FString();
	const FRDGun34& G = Generator->Weapons[Index].Gun34;
	FString S = FString::Printf(TEXT("A gun: %d of %d in it, %d %s carried."), GetGunRounds34(Index), G.Magazine, GetGunShells34(Index), *G.Shell.ToString().ToLower());
	if (G.bFlame) S += TEXT("  It throws fire over everything before you.");
	else if (G.Pellets > 1) S += FString::Printf(TEXT("  %d pellets a shot: the nearer, the more of them hit."), G.Pellets);
	S += FString::Printf(TEXT("  X (the left stick pressed in) reloads it. With none left it is a club. Its shot is heard %.0f m off."), G.NoiseM);
	return S;
}

FString URDCombatComponent::GetGunState34(int32 Index) const
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index)) return FString();
	const FRDWeaponDef& W = Generator->Weapons[Index];
	return FString::Printf(TEXT("%s|%d|%d|%s|%d|%d|%.2f|%d|%d|%d|%d|%d"), *W.Name.ToString(), GetGunRounds34(Index), W.Gun34.Magazine, *W.Gun34.Shell.ToString(), GetGunShells34(Index),
		W.bClub34 ? 1 : 0, FMath::Max(ReloadLeft34, 0.f), GunShots34, GunReloads34, GunClubs34, Generator->GunHeard34, Generator->GunHeardFolk34);
}

// ================================================================================================ the set, the charms' new goods
int32 URDCombatComponent::SetPieces34() const
{
	if (!Generator || Generator->Set34.Num() == 0) return 0;
	uint32 Mask = 0;
	auto Add = [&](FName N) { if (const int32* P = N.IsNone() ? nullptr : Generator->Set34.Find(N)) Mask |= 1u << (*P & 31); };
	for (const FRDWeaponDef& W : Generator->Weapons) Add(W.Item);
	Add(WornArmour); Add(WornShield);
	for (const TPair<uint8, FName>& R : WornRings) Add(R.Value);
	return FMath::CountBits(Mask);
}

float URDCombatComponent::SetBonus34(FName Stat) const
{
	if (!Generator || Generator->Set34.Num() == 0) return 0.f;
	int32 N = -1; float V = 0.f;
	for (const TPair<int32, FRDCharm16>& B : Generator->SetBonus34)
	{
		if (B.Value.Good != Stat) continue;
		if (N < 0) N = SetPieces34();
		if (N >= B.Key) V += B.Value.GoodAmount;
	}
	return V;
}

float URDCombatComponent::GasGuard34() const { return FMath::Clamp(GetCharm16(TEXT("gas")), 0.f, 0.9f); }

float ARDDungeonGenerator::MinionCharm34() const { return PlayerCombat ? FMath::Max(1.f + PlayerCombat->GetCharm16(TEXT("minions")), 0.1f) : 1.f; }

// ================================================================================================ heard
int32 ARDDungeonGenerator::GunNoise34(const FVector& At, float Reach)
{
	GunHeard34 = GunHeardFolk34 = 0;
	UWorld* W = GetWorld();
	AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	if (!W || !Her || Reach <= 0.f) return 0;
	const TArray<ARDMonster*> All = GetMonsters();
	bool bFight = false;          // (a foe on her: people do not take a shot in a fight for a crime)
	TArray<ARDMonster*> Near;
	for (ARDMonster* M : All)
	{
		if (!IsValid(M) || M->IsDead() || M->IsAlly() || M->IsPeaceful18() || M->bPassive18 || M->bCaged) continue;
		const float D = FVector::Dist(M->GetActorLocation(), At);
		if (M->IsAggro()) { bFight |= D < 4000.f; continue; }
		if (D <= Reach && !M->IsBuried29()) Near.Add(M);
	}
	if (Near.Num() > 0)
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(RDGunHeard34), false, Her);
		for (ARDMonster* M : All) if (M) Q.AddIgnoredActor(M);
		for (ARDMonster* M : Near)
		{
			// (a wall between: the first met from each end; near each other they are one wall, which halves the reach; else two, which stop it)
			const FVector Ear = M->GetActorLocation() + FVector(0.f, 0.f, 40.f);
			FHitResult A, B; float R = Reach;
			if (W->LineTraceSingleByChannel(A, At, Ear, ECC_Visibility, Q))
			{
				const bool bBack = W->LineTraceSingleByChannel(B, Ear, At, ECC_Visibility, Q);
				R = !bBack || FVector::Dist(A.ImpactPoint, B.ImpactPoint) <= RDG34WallCm ? Reach * 0.5f : 0.f;
			}
			if (FVector::Dist(M->GetActorLocation(), At) > R) continue;
			M->bHunting = true;
			M->HuntUntil = FMath::Max(M->HuntUntil, (float)W->GetTimeSeconds() + RDG34HuntSeconds);
			++GunHeard34; bFight = true;
		}
	}
	// (the wilds' people, as a lock broken: RDList29c.cpp's hearing, its walls too; not while she is in a fight)
	if (bWild && !bFight)
		for (ARDTownsfolk* T : TArray<ARDTownsfolk*>(WildPeople14()))
		{
			if (!IsValid(T) || T->IsWildDead14() || T->IsWildHostile14() || (T->WildSiteCage.IsValid() && !T->bWildGiven)) continue;
			int32 Walls = 0; float Dist = 0.f, R = 0.f;
			if (!WildHearsAt29(T->GetActorLocation(), At, true, Walls, Dist, R)) continue;
			if (T->MakeWildHostile14(Her, false)) ++GunHeardFolk34;
		}
	if (GunHeardFolk34 > 0) PlayerCombat->ShowMessage(TEXT("Your shot is heard: they turn on you"));
	if (GunHeard34 + GunHeardFolk34 > 0) UE_LOG(LogRDGuns34, Log, TEXT("RDGUNNOISE %d monsters and %d people heard it"), GunHeard34, GunHeardFolk34);
	return GunHeard34 + GunHeardFolk34;
}

// ================================================================================================ what a bunker holds
bool ARDDungeonGenerator::GunHero34() const
{
	for (const FRDItemDef& It : Items)
		if (It.bGun34 && It.Kind == ERDItemKind::Weapon && It.WeaponFits.ContainsByPredicate([this](const FRDWeaponFit& F) { return F.Hero == CurrentHero; })) return true;
	return false;
}

float ARDDungeonGenerator::BunkerWeightOf34(const FRDItemDef& It, int32 Tier, bool bGunHero) const
{
	if (It.BunkerWeight34 <= 0.f || !ItemOfTier(It, Tier)) return 0.f;
	// (guns, their shells and blueprints; the shells for a hero who has a gun to load)
	if (It.bGun34 && (!Guns34On() || (It.Kind != ERDItemKind::Weapon && !bGunHero))) return 0.f;
	// (a weapon or shield she cannot wield now and then only: iron for the anvil)
	const bool bNotHers = It.WeaponFits.Num() > 0 && !It.WeaponFits.ContainsByPredicate([this](const FRDWeaponFit& F) { return F.Hero == CurrentHero; });
	return It.BunkerWeight34 * (bNotHers ? 0.2f : 1.f);
}

static bool RDG34IsGear(const FRDItemDef& It) { return It.Kind == ERDItemKind::Weapon || It.Kind == ERDItemKind::Shield || It.Kind == ERDItemKind::Armour; }

void ARDDungeonGenerator::BunkerPool34(int32 Tier, int32 What, TArray<FName>& Names, TArray<float>& Weights) const
{
	// (What: 0 gear, 1 the other things, 2 shells alone, 3 prizes (gear, charms and useful things, no parts), 4 what lies on an armory's table)
	const bool bGunHero = GunHero34();
	for (const FRDItemDef& It : Items)
	{
		const float V = BunkerWeightOf34(It, Tier, bGunHero);
		if (V <= 0.f) continue;
		const bool bGear = RDG34IsGear(It), bShell = It.bGun34 && It.Kind == ERDItemKind::Component;
		bool bIn = false;
		switch (What)
		{
		case 0: bIn = bGear; break;
		case 1: bIn = !bGear; break;
		case 2: bIn = bShell; break;
		case 3: bIn = bGear || (It.Kind != ERDItemKind::Component && It.Kind != ERDItemKind::Recipe); break;
		default: bIn = (It.Kind == ERDItemKind::Weapon || It.Kind == ERDItemKind::Shield) && !Set34.Contains(It.Name) && PickupMeshOf(It.Name) != nullptr; break;
		}
		if (bIn) { Names.Add(It.Name); Weights.Add(V); }
	}
}

FName ARDDungeonGenerator::BunkerDraw34(const TArray<FName>& Names, const TArray<float>& Weights, float U01) const
{
	float Sum = 0.f;
	for (const float V : Weights) Sum += V;
	float U = U01 * Sum;
	for (int32 K = 0; K < Names.Num(); ++K) { U -= Weights[K]; if (U < 0.f) return Names[K]; }
	return Names.Num() > 0 ? Names.Last() : NAME_None;
}

void ARDDungeonGenerator::BunkerLootOf34(FIntPoint Section, int32 Index, int32 Fixed, TArray<FName>& Out) const
{
	// (the container's own picks are drawn as in the castle and then put aside: gear always for a bunker's, other things BunkerLootShare34 of the time;
	// what the rules put there (a guarded ring, the start room's) and the tomes, tokens, keys and recipes stay)
	const int32 Tier = TierOf(Section);
	FRandomStream R((int32)HashCombine(HashCombine((uint32)SessionSeed ^ 0xB0234u, GetTypeHash(Section)), GetTypeHash(Index * 7907 + 11)));
	TArray<FName> Gear, Rest, Shells; TArray<float> Gw, Rw, Sw;
	BunkerPool34(Tier, 0, Gear, Gw); BunkerPool34(Tier, 1, Rest, Rw); BunkerPool34(Tier, 2, Shells, Sw);
	bool bGun = false;
	for (int32 K = FMath::Max(Fixed, 0); K < Out.Num(); ++K)
	{
		const float A = R.FRand(), U = R.FRand();
		const int32 Ix = FindItem(Out[K]);
		if (Ix < 0) continue;
		const FRDItemDef& It = Items[Ix];
		if (It.bBunker34) continue;
		const bool bGear = RDG34IsGear(It);
		if (!bGear && (It.Kind == ERDItemKind::Tome || It.Kind == ERDItemKind::Token || It.Kind == ERDItemKind::Key || It.Kind == ERDItemKind::Recipe || It.Kind == ERDItemKind::Ring
			|| It.Kind == ERDItemKind::Teleport || It.Kind == ERDItemKind::Slash)) continue;
		if (!bGear && A >= BunkerLootShare34) continue;
		if (const FName N = bGear ? BunkerDraw34(Gear, Gw, U) : BunkerDraw34(Rest, Rw, U); !N.IsNone()) Out[K] = N;
	}
	for (const FName& N : Out) if (const int32 Ix = FindItem(N); Ix >= 0) bGun |= Items[Ix].bGun34 && Items[Ix].Kind == ERDItemKind::Weapon;
	// (shells besides: always with a gun, else now and then)
	if (Shells.Num() > 0 && (R.FRand() < BunkerShellShare34 || bGun))
	{
		const float U = R.FRand();
		FName S = BunkerDraw34(Shells, Sw, U);
		if (bGun)
			for (const FName& N : Out)
				if (const int32 Ix = FindItem(N); Ix >= 0 && Items[Ix].bGun34 && Items[Ix].Kind == ERDItemKind::Weapon && Items[Ix].WeaponFits.Num() > 0)
				{ const FName Own = Items[Ix].WeaponFits[0].Weapon.Gun34.Shell; if (FindItem(Own) >= 0) S = Own; break; }
		if (!S.IsNone() && !Out.Contains(S)) Out.Add(S);
	}
}

FName ARDDungeonGenerator::BunkerPickup34(FIntPoint Section, int32 Index) const
{
	TArray<FName> N; TArray<float> V;
	BunkerPool34(TierOf(Section), 4, N, V);
	const uint32 H = HashCombine(HashCombine((uint32)SessionSeed ^ 0x9C4Bu, GetTypeHash(Section)), GetTypeHash(Index * 131 + 7));
	return BunkerDraw34(N, V, (float)(H % 10007u) / 10007.f);
}

TArray<FName> ARDDungeonGenerator::BunkerPrizes34(int32 Tier, uint32 Salt, int32 Count) const
{
	TArray<FName> N, Out; TArray<float> V;
	BunkerPool34(Tier, 3, N, V);
	for (int32 K = 0; Out.Num() < FMath::Min(Count, N.Num()) && K < Count * 16; ++K)
		Out.AddUnique(BunkerDraw34(N, V, (float)(HashCombine(Salt, (uint32)K * 7919u + 13u) % 10007u) / 10007.f));
	return Out;
}

FName ARDDungeonGenerator::BunkerSetPiece34(int32 GameTier) const
{
	// (what the bunker's boss leaves: a piece of the set she has none of and can use, else any of its tier, by the bunker's key)
	uint32 Has = 0;
	auto Mark = [&](FName N) { if (const int32* P = Set34.Find(N)) Has |= 1u << (*P & 31); };
	if (PlayerCombat) for (const TPair<FName, int32>& P : Set34) if (PlayerCombat->GetItemCount(P.Key) > 0) Mark(P.Key);
	for (const FRDWeaponDef& W : Weapons) Mark(W.Item);
	TArray<FName> New, Any;
	for (const FRDItemDef& It : Items)
	{
		const int32* P = Set34.Find(It.Name);
		if (!P || (It.Tiers.Num() > 0 && !It.Tiers.Contains(GameTier)) || (It.bGun34 && !Guns34On())) continue;
		Any.Add(It.Name);
		if (Has & (1u << (*P & 31))) continue;
		const bool bHers = It.Kind == ERDItemKind::Armour ? ArmourRefusal(It, It.Name.ToString()).IsEmpty()
			: It.WeaponFits.Num() == 0 || It.WeaponFits.ContainsByPredicate([this](const FRDWeaponFit& F) { return F.Hero == CurrentHero; });
		if (bHers) New.Add(It.Name);
	}
	const TArray<FName>& L = New.Num() > 0 ? New : Any;
	return L.Num() > 0 ? L[HashCombine((uint32)SessionSeed ^ 0x5E734u, FCrc::StrCrc32(*DungeonKey)) % (uint32)L.Num()] : NAME_None;
}

TArray<FString> ARDDungeonGenerator::TestDrawBunker34(int32 Tier, int32 N, int32 Seed) const
{
	// (tests: N draws of each pool of a tier: "<pool>|<item>|<times>")
	TArray<FString> Out;
	FRandomStream R(Seed);
	for (int32 What = 0; What <= 4; ++What)
	{
		TArray<FName> Nm; TArray<float> V; TMap<FName, int32> Got;
		BunkerPool34(Tier, What, Nm, V);
		if (Nm.Num() == 0) continue;
		for (int32 K = 0; K < N; ++K) ++Got.FindOrAdd(BunkerDraw34(Nm, V, R.FRand()));
		for (const TPair<FName, int32>& G : Got) Out.Add(FString::Printf(TEXT("%d|%s|%d"), What, *G.Key.ToString(), G.Value));
	}
	return Out;
}
