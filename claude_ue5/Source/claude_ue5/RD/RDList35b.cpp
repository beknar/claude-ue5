// The user's list of 2026-12-31 (docs/improvements35.txt; the plan docs/improvements35_plan.md), PR 3: the Rogue's traps ("traps (immediate damage,
// immobilize, damage over time, poisons applied to the damage, teleport elsewhere, push against a wall, drop objects on the enemy, combined
// effects)"). `989 traps` makes them (SourceArt/list35/traps35.json) and their recipes at the anvil; RDTrap35.h the trap on the floor.
//   - Laid 1.3 m before her feet (LayTrap35), set after 0.8 s, sprung by the first foe on it. Four waiting at a time.
//   - How hard it is goes by the best damage a second among her weapons, kept as it was laid.
//   - Her weapon coated as she lays it: three of the coat's blows go into the trap, and whoever it catches is poisoned with it.
//   - What it does is data (FRDTrap35): a blow round it, a hold, burning ground, a mist of poison, a push (a wall met on the way hurts and stuns),
//     stones from above, a foe set down elsewhere; the combined ones are several of these at once.
//   - A foe set down elsewhere stays in its own set of rooms (in an arena or a guarded room, in that room); bosses are not moved.
// rd.Traps35 (1; 0: none is made or laid).
#include "RD/RDTrap35.h"
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDMistward.h"
#include "RD/RDDamage29.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Particles/ParticleSystemComponent.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDTrap35, Log, All);

static TAutoConsoleVariable<int32> CVarRDTraps35(TEXT("rd.Traps35"), 1,
	TEXT("The Rogue's traps (the list of 2026-12-31): 1 (default) made at the anvil and laid before her feet; 0 none is made or laid."), ECVF_Default);
bool ARDDungeonGenerator::Traps35On() { return CVarRDTraps35.GetValueOnGameThread() != 0; }

static constexpr float RD35ArmSeconds = 0.8f, RD35TrapLife = 240.f, RD35ThrowSpeed = 1300.f;
static constexpr int32 RD35MaxTraps = 4, RD35CoatBlows = 3;

// (what stops a body: walls, and shut doors, which are movable things; not pawns, not what a body passes through)
static FCollisionResponseParams RD35Solid()
{
	FCollisionResponseContainer C(ECR_Ignore); C.SetResponse(ECC_WorldStatic, ECR_Block); C.SetResponse(ECC_WorldDynamic, ECR_Block);
	return FCollisionResponseParams(C);
}

ARDTrapLaid35::ARDTrapLaid35()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetActorEnableCollision(false);
}

UStaticMeshComponent* ARDTrapLaid35::Mesh(UStaticMesh* M, const FTransform& Xf)
{
	if (!M) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(RootComponent); C->SetRelativeTransform(Xf); C->RegisterComponent();
	return C;
}

void ARDTrapLaid35::Lay(ARDDungeonGenerator* G, const FRDItemDef& It, float InDps, const FVector& InWay, const FRDItemDef* InCoat)
{
	Gen = G; D = It.Trap35; Item = It.Name; Dps = InDps; Way = InWay.GetSafeNormal2D(1e-3f, FVector::ForwardVector);
	if (InCoat) { Coat = InCoat->Poison35; CoatItem = InCoat->Name; }
	Plate = Mesh(D.Mesh, D.MeshAt);
}

void ARDTrapLaid35::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TWeakObjectPtr<UFXSystemComponent>& F : Fx) if (F.IsValid()) F->DestroyComponent();
	Fx.Reset();
	Super::EndPlay(Reason);
}

void ARDTrapLaid35::Note(const ARDMonster* Mo, const TCHAR* What, float N)
{
	if (Did.Num() < 200) Did.Add(FString::Printf(TEXT("%s|%s|%.1f"), Mo ? *Mo->GetName() : TEXT("none"), What, N));
}

TArray<ARDMonster*> ARDTrapLaid35::Within(float Radius) const
{
	TArray<ARDMonster*> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return Out;
	const FVector L = GetActorLocation();
	for (ARDMonster* Mo : G->GetMonsters())
	{
		if (!IsValid(Mo) || Mo->IsDead() || Mo->IsAlly() || Mo->bCaged || Mo->IsBuried29() || Mo->IsPeaceful18()) continue;          // (a grazing herd walks over it)
		const FVector Ml = Mo->GetActorLocation();
		const float Feet = Ml.Z - Mo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		if (Mo->Gap2D32(L) <= Radius && Feet < L.Z + 180.f && Feet > L.Z - 120.f) Out.Add(Mo);
	}
	return Out;
}

void ARDTrapLaid35::Hurt(ARDMonster* Mo, float Amount, ERDDamageType Type)
{
	ARDDungeonGenerator* G = Gen.Get();
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	if (!G || !Pc || !IsValid(Mo) || Mo->IsDead() || Amount <= 0.f) return;
	const FVector At = FMath::Lerp(GetActorLocation() + FVector(0, 0, 30.f), Mo->GetActorLocation(), 0.7f);
	FRDHitTypeScope29 Ts(G->HitType29, Type);
	const bool bKilled = Mo->ApplyDamageAt(Amount, Pc->GetOwner(), &At);
	G->AddHitText(Mo->GetActorLocation() + FVector(0, 0, Mo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Amount, false);
	Pc->DamageDealt += Amount; Pc->TrapDealt35 += Amount;
	if (bKilled) ++Pc->Kills;
	Note(Mo, bKilled ? TEXT("killed") : TEXT("hurt"), Amount);
}

void ARDTrapLaid35::Strike(const TArray<ARDMonster*>& Ms, float Seconds, float Stun)
{
	for (ARDMonster* Mo : Ms)
	{
		Hurt(Mo, Seconds * Dps, D.Type);
		if (Stun > 0.f && IsValid(Mo) && !Mo->IsDead()) if (const float S = Mo->HoldStill35(Stun, false, 1.f); S > 0.f) Note(Mo, TEXT("stunned"), S);
	}
}

void ARDTrapLaid35::Spring(ARDMonster* By)
{
	ARDDungeonGenerator* G = Gen.Get();
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	if (!G || !Pc) { Destroy(); return; }
	State = 2; T = 0.f; Trigger = By; bStruck = false; FireNext = MistNext = 0.f;
	const FVector L = GetActorLocation();
	if (D.TriggerFx) RDMSpawnFx(this, D.TriggerFx, L + FVector(0, 0, 10.f), FRotator::ZeroRotator, D.TriggerFxScale, nullptr, false, true);
	G->PlaySoundAt(G->HasSound(D.Sound) ? D.Sound : FName(TEXT("Env.GenerateHit")), L + FVector(0, 0, 60.f));
	++Pc->TrapsSprung35;
	TArray<ARDMonster*> Ms = Within(D.Radius);
	if (By && !Ms.Contains(By)) Ms.Add(By);
	// (the coat in it: everyone it catches, before anything that kills or carries them off; a mist gives it by itself)
	if (!CoatItem.IsNone() && D.Mist <= 0.f)
		for (ARDMonster* Mo : Ms) { Mo->Poison35(Coat, Dps, FName(TEXT("TrapCoat")), Pc->GetOwner()); Note(Mo, TEXT("poisoned"), 1.f); }
	if (D.Hold > 0.f)
		for (ARDMonster* Mo : Ms)
			if ((D.bHoldAll || Mo == By) && IsValid(Mo) && !Mo->IsDead()) if (const float S = Mo->HoldStill35(D.Hold, false, 1.f); S > 0.f) Note(Mo, TEXT("held"), S);
	if (D.bDisplace)
	{
		int32 N = 0;
		for (ARDMonster* Mo : Ms) if (IsValid(Mo) && !Mo->IsDead()) Displace(Mo, N++);
	}
	if (D.Push > 0.f)
		for (ARDMonster* Mo : Ms)
			if (IsValid(Mo) && !Mo->IsDead() && !Mo->bFinalBoss && !Mo->IsFixed35())
			{
				Mo->StunFor(0.5f);
				FThrown Th; Th.Mo = Mo; Th.Dir = Way; Th.From = Mo->GetActorLocation(); Th.Left = D.Push * (Mo->IsBoss35() ? 1.f / 3.f : 1.f);
				Thrown.Add(Th);
			}
	if (D.Delay <= 0.f && D.Now > 0.f) { bStruck = true; Strike(Ms, D.Now, D.Stun); }
	// (stones on their way: from the ceiling, or from 6 m out of doors)
	if (D.Drop && D.Delay > 0.f)
		for (int32 I = 0; I < 5; ++I)
		{
			const float A = I * 1.2566f + 0.4f, R = I == 0 ? 0.f : D.Radius * 0.55f, H = 420.f + 35.f * I;
			FTransform Xf = D.DropAt; Xf.AddToTranslation(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, H)); Xf.ConcatenateRotation(FRotator(A * 40.f, A * 70.f, 0.f).Quaternion());
			if (UStaticMeshComponent* C = Mesh(D.Drop, Xf)) { C->SetVisibility(false); Drops.Add({ C, 0.f }); }
		}
	if (D.Ground > 0.f && D.GroundFx)
		for (int32 I = 0; I < 5; ++I)
		{
			const float A = I * 1.5708f, R = I == 0 ? 0.f : D.Radius * 0.6f;
			if (UFXSystemComponent* F = RDMSpawnFx(this, D.GroundFx, L + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 4.f), FRotator::ZeroRotator, D.GroundFxScale, nullptr, false, false)) Fx.Add(F);
		}
	if (D.Mist > 0.f && D.MistFx) if (UFXSystemComponent* F = RDMSpawnFx(this, D.MistFx, L + FVector(0, 0, 20.f), FRotator::ZeroRotator, D.MistFxScale, nullptr, true, false)) Fx.Add(F);
	UE_LOG(LogRDTrap35, Log, TEXT("RDTRAP35 %s sprung by %s at (%.0f, %.0f): %d caught, coat %s"), *Item.ToString(), By ? *By->MonsterName.ToString() : TEXT("none"), L.X, L.Y, Ms.Num(), *CoatItem.ToString());
}

void ARDTrapLaid35::Displace(ARDMonster* Mo, int32 N)
{
	ARDDungeonGenerator* G = Gen.Get();
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	const AActor* Her = Pc ? Pc->GetOwner() : nullptr;
	if (!G || !Her || Mo->IsBoss35() || Mo->IsFixed35()) { Note(Mo, TEXT("not moved"), 0.f); return; }
	const FVector Hl = Her->GetActorLocation(), From = Mo->GetActorLocation();
	const float Hh = Mo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const uint32 H = HashCombine((uint32)G->SessionSeed, HashCombine((uint32)Pc->TrapsSprung35, (uint32)N) * 2654435761u);
	FVector To = FVector::ZeroVector;
	if (!Mo->bOpenGround && Mo->Section)
	{
		ARDSection* S = Mo->Section;
		const int32 Own = S->RoomAt(From);
		const bool bStay = G->IsArenaHolding() || Mo->IsRoomGuard35();          // (an arena is won by its last foe: none leaves it)
		TArray<FVector> Cs;
		for (int32 R = 0; R < S->GetNumRooms(); ++R)
		{
			if (bStay ? R != Own : (R == Own || G->IsRoomLocked(S->Coord, R))) continue;
			const TArray<FVector> Fr = S->GetRoomFreeTiles(R);
			if (bStay) Cs.Append(Fr); else if (Fr.Num() >= 6) Cs.Add(Fr[Fr.Num() / 2]);
		}
		Cs.Sort([&Hl](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, Hl) > FVector::DistSquared2D(B, Hl); });
		// (one of the farther half)
		if (Cs.Num() > 0) To = Cs[H % (uint32)FMath::Max(Cs.Num() / 2, 1)] + FVector(0, 0, Hh + 6.f);
	}
	else
		for (int32 K = 0; K < 14 && To.IsZero(); ++K)
		{
			// (out of doors: 25 to 40 m off, on ground it can stand on)
			const float A = ((H >> 3) % 628u) / 100.f + K * 0.9f, R = 2500.f + (H % 1500u);
			const FVector P = Hl + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
			FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(RD35Displace), false, Mo); Q.AddIgnoredActor(Her);
			if (GetWorld()->LineTraceSingleByObjectType(Hit, P + FVector(0, 0, 1500.f), P - FVector(0, 0, 2500.f), FCollisionObjectQueryParams(ECC_WorldStatic), Q) && Hit.ImpactNormal.Z > 0.75f && FMath::Abs(Hit.ImpactPoint.Z - Hl.Z) < 900.f)
				To = Hit.ImpactPoint + FVector(0, 0, Hh + 6.f);
		}
	if (To.IsZero()) { Note(Mo, TEXT("not moved"), 0.f); return; }
	if (D.TriggerFx) RDMSpawnFx(this, D.TriggerFx, From, FRotator::ZeroRotator, D.TriggerFxScale, nullptr, false, true);
	Mo->SetDown35(To, D.Lost);
	Note(Mo, TEXT("moved"), FVector::Dist2D(From, Mo->GetActorLocation()));
}

void ARDTrapLaid35::TickThrown(float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	for (int32 I = Thrown.Num() - 1; I >= 0; --I)
	{
		FThrown& Th = Thrown[I];
		ARDMonster* Mo = Th.Mo.Get();
		if (!Mo || Mo->IsDead()) { Thrown.RemoveAt(I); continue; }
		const float Step = FMath::Min(Th.Left, RD35ThrowSpeed * Dt);
		const UCapsuleComponent* Cap = Mo->GetCapsuleComponent();
		// (a ball at its chest, swept: a step or a slope under its feet is no wall, a wall is)
		const float Rb = FMath::Clamp(Cap->GetScaledCapsuleRadius() * 0.8f, 15.f, 80.f);
		const FVector L = Mo->GetActorLocation();
		FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(RD35Throw), false, Mo);
		const bool bWall = GetWorld()->SweepSingleByChannel(Hit, L, L + Th.Dir * (Step + Cap->GetScaledCapsuleRadius() - Rb + 4.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Rb), Q, RD35Solid()) && Hit.ImpactNormal.Z < 0.6f;
		if (bWall)
		{
			Note(Mo, TEXT("wall"), FVector::Dist2D(Th.From, L));
			if (D.Wall > 0.f) Hurt(Mo, D.Wall * Dps, ERDDamageType::Blunt);
			if (IsValid(Mo) && !Mo->IsDead()) if (const float S = Mo->HoldStill35(D.WallStun, false, 1.f); S > 0.f) Note(Mo, TEXT("stunned"), S);
			if (G) G->PlaySoundAt(TEXT("Env.BodyFall"), L);
			Thrown.RemoveAt(I); continue;
		}
		Mo->SetActorLocation(L + Th.Dir * Step, false, nullptr, ETeleportType::TeleportPhysics);
		if ((Th.Left -= Step) <= 1.f) { Note(Mo, TEXT("thrown"), FVector::Dist2D(Th.From, Mo->GetActorLocation())); Thrown.RemoveAt(I); }
	}
}

void ARDTrapLaid35::Tick(float Dt)
{
	Super::Tick(Dt);
	ARDDungeonGenerator* G = Gen.Get();
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	if (!G || !Pc) { Destroy(); return; }
	T += Dt;
	if (State == 0) { if (T >= RD35ArmSeconds) { State = 1; T = 0.f; G->PlaySoundAt(TEXT("Env.Generate"), GetActorLocation()); } return; }
	if (State == 1)
	{
		if (T > RD35TrapLife) { Destroy(); return; }
		if ((Look -= Dt) > 0.f) return;
		Look = 0.05f;
		const TArray<ARDMonster*> On = Within(D.Step);
		if (On.Num() > 0) Spring(On[0]);
		return;
	}
	if (State >= 3) return;
	const FVector L = GetActorLocation();
	TickThrown(Dt);
	// ---- the stones: seen once they fall, on the floor at the trap's Delay
	for (FDrop& Dr : Drops)
		if (UStaticMeshComponent* C = Dr.C.Get())
		{
			const FVector R = C->GetRelativeLocation();
			if (T < D.Delay - 0.45f || R.Z <= 12.f) continue;
			if (!C->IsVisible()) C->SetVisibility(true);
			Dr.Vel += 2600.f * Dt;
			C->SetRelativeLocation(FVector(R.X, R.Y, FMath::Max(R.Z - Dr.Vel * Dt, 10.f)));
		}
	if (!bStruck && D.Delay > 0.f && T >= D.Delay && D.Now > 0.f)
	{
		bStruck = true;
		if (D.HitFx) RDMSpawnFx(this, D.HitFx, L + FVector(0, 0, 15.f), FRotator::ZeroRotator, D.HitFxScale, nullptr, false, true);
		G->PlaySoundAt(TEXT("Env.BodyFall"), L);
		Strike(Within(D.Radius), D.Now, D.Stun);
	}
	if (T <= D.Ground && T >= FireNext)
	{
		FireNext += 0.5f;
		for (ARDMonster* Mo : Within(D.Radius)) { if (FireNext < 0.6f) Note(Mo, TEXT("burning"), D.Burn * Dps); Mo->AddVenom35(D.Burn * Dps, 2.f, 1, FName(TEXT("TrapFire")), ERDDamageType::Fire); }
	}
	if (T <= D.Mist && T >= MistNext)
	{
		MistNext += 1.f;
		for (ARDMonster* Mo : Within(D.Radius)) { Mo->Poison35(CoatItem.IsNone() ? D.Own : Coat, Dps, FName(TEXT("TrapMist")), Pc->GetOwner()); Note(Mo, TEXT("poisoned"), 1.f); }
	}
	const float End = FMath::Max3(D.Ground, D.Mist, D.Delay) + 1.4f;
	if (T >= End && Thrown.Num() == 0) { State = 3; SetLifeSpan(6.f); for (const TWeakObjectPtr<UFXSystemComponent>& F : Fx) if (F.IsValid()) F->Deactivate(); if (Plate) Plate->SetVisibility(false); }
}

// ================================================================================================ a foe's side
void ARDMonster::SetDown35(const FVector& To, float Lost)
{
	if (bDead) return;
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	AttackTime = -1.f; Path.Reset(); CurrentFoe = nullptr; bAggro = false; bHunting = false; WaitTime = 1.f; HomeAt = To; CoverR = CoverOutR = 0.f; CoverExit = FVector::ZeroVector;
	LoseHerFor(Lost);
}

// ================================================================================================ her side
float URDCombatComponent::TrapDps35() const
{
	float B = 0.f;
	if (Generator)
		for (int32 I = 0; I < Generator->Weapons.Num(); ++I)
			if (const FRDWeaponDef& W = Generator->Weapons[I]; !W.bScroll && !W.bUnarmed15 && (!W.bSpell || W.BoltMesh) && W.Gun34.Magazine <= 0) B = FMath::Max(B, WeaponDps35(I));
	return B * PoisonMul35();
}

bool URDCombatComponent::LayTrap35(FName Item)
{
	const int32 Ix = Generator ? Generator->FindItem(Item) : -1;
	const ACharacter* C = Cast<ACharacter>(GetOwner());
	UWorld* W = GetWorld();
	if (Ix < 0 || !C || !W || bDead || GetItemCount(Item) <= 0) return false;
	const FRDItemDef& It = Generator->Items[Ix];
	if (const FString No = Generator->RogueThingRefusal35(It); !No.IsEmpty()) { SetMessage(No); return false; }
	const float Now = W->GetTimeSeconds();
	if (IsAttacking() || RollTime >= 0.f || Now < TrapReady35 || Generator->IsRidingOrSwimming()) { SetMessage(TEXT("Not in the middle of a move")); return false; }
	Generator->LaidTraps35.RemoveAll([](const TWeakObjectPtr<ARDTrapLaid35>& X) { return !X.IsValid(); });
	int32 N = 0; for (const TWeakObjectPtr<ARDTrapLaid35>& X : Generator->LaidTraps35) N += X->IsWaiting() ? 1 : 0;
	if (N >= RD35MaxTraps) { SetMessage(FString::Printf(TEXT("%d traps of yours are waiting already"), N)); return false; }
	// (before her feet; a wall or a chest in the way: at her feet)
	const FVector L = C->GetActorLocation(), Fw = (C->GetActorForwardVector() * FVector(1, 1, 0)).GetSafeNormal();
	const float Hh = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RD35Lay), false, C);
	FHitResult H; FVector At = L + Fw * 130.f;
	if (W->SweepTestByChannel(L, At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(25.f), Q, RD35Solid())) At = L;
	if (!W->LineTraceSingleByObjectType(H, At + FVector(0, 0, 40.f), At - FVector(0, 0, Hh + 150.f), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) { SetMessage(TEXT("No floor to lay it on")); return false; }
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARDTrapLaid35* Tr = W->SpawnActor<ARDTrapLaid35>(ARDTrapLaid35::StaticClass(), FTransform(FRotator(0.f, Fw.Rotation().Yaw, 0.f), H.ImpactPoint + FVector(0, 0, 1.f)), Sp);
	if (!Tr) return false;
	const FRDItemDef* Coat = ARDDungeonGenerator::Poisons35On() ? CoatOf35(WeaponIndex) : nullptr;
	Tr->Lay(Generator, It, TrapDps35(), Fw, Coat);
	if (Coat) SpendCoat35(WeaponIndex, RD35CoatBlows);
	Generator->LaidTraps35.Add(Tr);
	RemoveCarried(Item, 1);
	TrapReady35 = Now + 0.7f; ++TrapsLaid35; ++ItemsUsed;
	SetMessage(FString::Printf(TEXT("%s laid%s"), *Item.ToString(), Tr->CoatItem.IsNone() ? TEXT("") : *FString::Printf(TEXT(", poisoned with %s"), *Tr->CoatItem.ToString())));
	PlayArtClip(TEXT("blade"));          // (a low sweep of her arm, as her other arts are cast)
	Generator->PlaySoundAt(TEXT("Env.DoorOpen"), H.ImpactPoint);
	return true;
}

bool URDCombatComponent::AutoTrap35(int32 Foes, float Gap, bool bBoss)
{
	if (!Generator || !ARDDungeonGenerator::Traps35On() || !Generator->UsesPoisons35() || !GetWorld() || GetOwner() == nullptr) return false;
	if ((Foes < 3 && !bBoss) || Gap < 120.f || Gap > 1000.f || GetWorld()->GetTimeSeconds() < AutoTrapNext35) return false;
	// (one waiting near her is enough; the foes come over it as she gives ground)
	for (const TWeakObjectPtr<ARDTrapLaid35>& X : Generator->LaidTraps35)
		if (X.IsValid() && X->IsWaiting() && FVector::Dist2D(X->GetActorLocation(), GetOwner()->GetActorLocation()) < 500.f) return false;
	const FName N = BestThing35(ERDItemKind::Trap35, bBoss);
	AutoTrapNext35 = GetWorld()->GetTimeSeconds() + (N.IsNone() ? 2.f : 3.f);
	if (N.IsNone() || !LayTrap35(N)) return false;
	++AutoUsed35.FindOrAdd(Generator->Items[Generator->FindItem(N)].Family35);
	return true;
}

// ================================================================================================ the game's
void ARDDungeonGenerator::ClearTraps35()
{
	for (const TWeakObjectPtr<ARDTrapLaid35>& X : LaidTraps35) if (X.IsValid()) X->Destroy();
	LaidTraps35.Reset();
}

TArray<FString> ARDDungeonGenerator::GetTrapLines35() const
{
	TArray<FString> Out;
	for (const TWeakObjectPtr<ARDTrapLaid35>& X : LaidTraps35)
		if (X.IsValid()) Out.Add(FString::Printf(TEXT("%s|%d|%.0f|%.0f|%.0f|%s|%s"), *X->Item.ToString(), X->State, X->GetActorLocation().X, X->GetActorLocation().Y, X->GetActorLocation().Z, *X->CoatItem.ToString(), *FString::Join(X->Did, TEXT(";"))));
	return Out;
}
