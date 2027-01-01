// The user's list of 2026-12-31 (docs/improvements35.txt; the plan docs/improvements35_plan.md), PR 2: the Rogue's poisons ("poisons (immediate damage,
// damage over time, debuffs, slows, confusion, paralysis, sleeps, combined effects) ... should scale all the way to tiers 4 and 5"). `989 poisons`
// makes the vials (SourceArt/list35/poisons35.json) and their recipes at the alchemist's table.
//   - A vial coats the weapon in her hand (Coats35, CoatLeft35, by the weapon): so many of its blows or bolts that land carry the poison. One blow
//     through three foes takes one of them and poisons all three.
//   - How hard it is goes by her weapon's damage a second (WeaponDps35), so it grows as her weapons do, past tier 5 too, and is worth as much on
//     daggers as on a crossbow.
//   - A foe held (asleep, paralysed, confused): a boss for a third of the time, and each hold within 20 seconds of the one before half as long;
//     under a third of a second none takes (HoldTime35). A machine neither sleeps nor is confused.
//   - Asleep: until it is struck (a poison working in it does not wake it); the blow that wakes it lands WakeMul times as hard.
//   - Confused: it goes for the nearest of its own, or wanders; what it kills so is her kill.
// rd.Poisons35 (1; 0: no vial is made or used, a coat does nothing).
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDDamage29.h"
#include "RD/RDTrap35.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDPoison35, Log, All);

static TAutoConsoleVariable<int32> CVarRDPoisons35(TEXT("rd.Poisons35"), 1,
	TEXT("The Rogue's poisons (the list of 2026-12-31): 1 (default) vials are brewed and coat her weapon; 0 none is made or used."), ECVF_Default);
bool ARDDungeonGenerator::Poisons35On() { return CVarRDPoisons35.GetValueOnGameThread() != 0; }

/** holds within this many seconds of the one before are half as long as it was; a shorter one than this takes no hold */
static constexpr float RD35HoldMemory = 20.f, RD35HoldLeast = 0.35f;
/** a confused foe's blow on its own kind */
static constexpr float RD35ConfusedBlow = 1.5f;

// ================================================================================================ a foe's side
float ARDMonster::HoldTime35(float Seconds)
{
	if (bDead || Seconds <= 0.f || !GetWorld()) return 0.f;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastHold35 > RD35HoldMemory) Holds35 = 0;
	const float T = Seconds * (bBoss || bFinalBoss ? 1.f / 3.f : 1.f) * FMath::Pow(0.5f, (float)Holds35);
	if (T < RD35HoldLeast) { ++HoldsShrugged35; return 0.f; }
	++Holds35; LastHold35 = Now;
	return T;
}

bool ARDMonster::IsConfused35() const { return GetWorld() && GetWorld()->GetTimeSeconds() < ConfusedUntil35; }
bool ARDMonster::IsAsleep35() const { return GetWorld() && GetWorld()->GetTimeSeconds() < AsleepUntil35; }
bool ARDMonster::IsParalysed35() const { return GetWorld() && GetWorld()->GetTimeSeconds() < ParalysedUntil35; }
float ARDMonster::GetChill35() const { return GetWorld() && GetWorld()->GetTimeSeconds() < ChillUntil35 ? ChillShare35 : 0.f; }

float ARDMonster::HoldStill35(float Seconds, bool bSleep, float InWakeMul)
{
	if (IsParalysed35() || IsAsleep35()) return 0.f;          // (held already: a second dose is wasted, not added)
	const float T = HoldTime35(Seconds);
	if (T <= 0.f) return 0.f;
	StunFor(T);
	(bSleep ? AsleepUntil35 : ParalysedUntil35) = GetWorld()->GetTimeSeconds() + T;
	if (bSleep) WakeMul35 = FMath::Max(InWakeMul, 1.f);
	ClipRate32(bSleep ? 0.2f : 0.f);          // (stiff as it stood; asleep on its feet, barely moving: TickCombat gives the clip its rate back)
	return T;
}

float ARDMonster::WakeBlow35()
{
	if (!IsAsleep35()) return 1.f;
	AsleepUntil35 = -100.f; Stun = FMath::Min(Stun, 0.05f); ++Wakes35;
	ClipRate32(1.f);
	return WakeMul35;
}

void ARDMonster::AddVenom35(float PerSecond, float Seconds, int32 Stack, FName Src, ERDDamageType Type)
{
	if (bDead || PerSecond <= 0.f || Seconds <= 0.f) return;
	// (its stacks by where it comes from: one more until there are Stack of them, then the one nearest its end anew)
	int32 N = 0; FBurn* Least = nullptr;
	for (FBurn& B : Burns) if (B.Src35 == Src) { ++N; if (!Least || B.Left < Least->Left) Least = &B; }
	if (Least && N >= FMath::Max(Stack, 1)) { Least->Left = FMath::Max(Least->Left, Seconds); Least->PerSecond = FMath::Max(Least->PerSecond, PerSecond); return; }
	FBurn B; B.PerSecond = PerSecond; B.Left = Seconds; B.Src35 = Src; B.Type35 = Type;
	Burns.Add(B);
}

int32 ARDMonster::GetVenoms35() const
{
	int32 N = 0; for (const FBurn& B : Burns) if (!B.Src35.IsNone()) ++N;
	return N;
}

void ARDMonster::VenomTick35(float& Acc, ERDDamageType Type)
{
	const float A = Acc; Acc = 0.f;
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	if (bDead || A <= 0.f || !G) return;
	FRDHitTypeScope29 Ts(G->HitType29, Type);
	const bool bKilled = ApplyDamageEx(A, Pc ? Pc->GetOwner() : nullptr, nullptr, false, false);
	G->AddHitText(GetActorLocation() + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), A, false);
	if (Pc) { Pc->DamageDealt += A; Pc->PoisonDealt35 += A; if (bKilled) ++Pc->Kills; }
}

bool ARDMonster::Poison35(const FRDPoison35& P, float Dps, FName Src, AActor* From)
{
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (bDead || bAlly || !G || !GetWorld()) return false;
	const float Now = GetWorld()->GetTimeSeconds();
	URDCombatComponent* Pc = G->GetPlayerCombat();
	++Poisoned35;
	if (P.Now > 0.f && Dps > 0.f)
	{
		FRDHitTypeScope29 Ts(G->HitType29, ERDDamageType::Necrotic);
		const float A = P.Now * Dps;
		const bool bKilled = ApplyDamageEx(A, From, nullptr, false, false);
		G->AddHitText(GetActorLocation() + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 25.f), A, false);
		if (Pc) { Pc->DamageDealt += A; Pc->PoisonDealt35 += A; if (bKilled) ++Pc->Kills; }
		if (bKilled) return true;
	}
	AddVenom35(P.Over * Dps, P.Seconds, P.Stack, Src, ERDDamageType::Necrotic);
	if (P.Slow > 0.f)
	{
		SlowFor(P.Slow, P.Seconds);
		ChillShare35 = Now < ChillUntil35 ? FMath::Max(ChillShare35, P.Slow) : P.Slow; ChillUntil35 = FMath::Max(ChillUntil35, Now + P.Seconds);
	}
	if (P.Weaken > 0.f) WeakenFor(P.Weaken, P.Seconds);
	if (P.Expose > 0.f) ExposeFor(P.Expose, P.Seconds);
	const bool bMachine = bMachine32 || Foe34.bMachine;
	if (P.Paralyse > 0.f) HoldStill35(P.Paralyse, false, 1.f);
	if (P.Sleep > 0.f && !bMachine) HoldStill35(P.Sleep, true, P.WakeMul);
	if (P.Confuse > 0.f && !bMachine && !IsConfused35())
		if (const float T = HoldTime35(P.Confuse); T > 0.f)
		{
			ConfusedUntil35 = Now + T; ++Confusions35;
			AttackTime = -1.f; bRangedSwing = bBeamSwing = bHealSwing = false; CurrentFoe = nullptr; Path.Reset(); ChaseTimer = 0.f;
		}
	return false;
}

AActor* ARDMonster::ConfusedFoe35() const
{
	// (the nearest of its own that it could walk to: in its own rooms, on its own floor)
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G) return nullptr;
	const FVector L = GetActorLocation();
	ARDMonster* Best = nullptr; float Bd = 1400.f;
	for (ARDMonster* M : G->GetMonsters())
	{
		if (M == this || !IsValid(M) || M->IsDead() || M->IsAlly() || M->bCaged || M->IsBuried29() || M->IsPeaceful18() || M->SpanZ18(L.Z) > 260.f || (!bOpenGround && M->Section != Section)) continue;
		const float D = FVector::Dist2D(M->GetActorLocation(), L);
		if (D < Bd) { Bd = D; Best = M; }
	}
	return Best;
}

void ARDMonster::ConfusedBlow35(ARDMonster* On, float Dmg)
{
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	if (!G || !On) return;
	++ConfusedBlows35;
	const float A = Dmg * RD35ConfusedBlow;
	const bool bKilled = On->ApplyDamageAt(A, this, nullptr);
	G->AddHitText(On->GetActorLocation() + FVector(0, 0, On->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), A, false);
	if (Pc) { Pc->PoisonDealt35 += A; if (bKilled) ++Pc->Kills; }
}

FString ARDMonster::StateWords35() const
{
	FString S;
	if (GetVenoms35() > 0) S += TEXT("  POISONED");
	if (IsParalysed35()) S += TEXT("  PARALYSED");
	if (IsAsleep35()) S += TEXT("  ASLEEP");
	if (IsConfused35()) S += TEXT("  CONFUSED");
	return S;
}

FString ARDMonster::GetState35() const
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	float Ps = 0.f; for (const FBurn& B : Burns) if (!B.Src35.IsNone()) Ps += B.PerSecond;
	return FString::Printf(TEXT("%.2f|%.2f|%.2f|%.2f|%d|%.3f|%d|%d|%d|%d|%d|%d|%d|%.3f"), FMath::Max(0.f, AsleepUntil35 - Now), FMath::Max(0.f, ParalysedUntil35 - Now), FMath::Max(0.f, ConfusedUntil35 - Now),
		GetChill35(), GetVenoms35(), Ps, Poisoned35, Holds35, HoldsShrugged35, Wakes35, Confusions35, ConfusedBlows35, IsEliteOrBoss() ? 1 : 0, BlowMul());
}

// ================================================================================================ her side
static FName RD35CoatKey(const FRDWeaponDef& W) { return W.Item.IsNone() ? W.Name : W.Item; }

bool ARDDungeonGenerator::UsesPoisons35() const { return PoisonHeroes35.Contains(CurrentHero); }

FString ARDDungeonGenerator::RogueThingRefusal35(const FRDItemDef& It) const
{
	const bool bPoison = It.Kind == ERDItemKind::Poison35;
	if (!bPoison && It.Kind != ERDItemKind::Trap35) return FString();
	if (bPoison ? !Poisons35On() : !Traps35On()) return FString::Printf(TEXT("The %s is not in this game"), *It.Name.ToString());
	if (!UsesPoisons35()) return FString::Printf(TEXT("Only %s can %s the %s"), *HeroesInWords(PoisonHeroes35), bPoison ? TEXT("brew and use") : TEXT("make and lay"), *It.Name.ToString());
	return FString();
}


float URDCombatComponent::WeaponDps35(int32 Index) const
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index)) return 0.f;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	float Len = 0.f; int32 N = 0;
	for (int32 I = 0; I < W.Attacks.Num(); ++I)
	{
		if (!W.Attacks[I]) continue;
		const float A = W.AttackStarts.IsValidIndex(I) ? W.AttackStarts[I] : 0.f, E = W.AttackEnds.IsValidIndex(I) && W.AttackEnds[I] > A ? W.AttackEnds[I] : W.Attacks[I]->GetPlayLength();
		Len += E - A; ++N;
	}
	const float Cycle = N > 0 ? Len / N / FMath::Max(W.PlayRate, 0.1f) : 1.f;
	return GetDamageOf(Index) / FMath::Max(AmbushMul(Index), 1.f) / FMath::Max(Cycle, 0.3f);
}

/** a blow of weapon Index, no ambush in it */
static float RD35Blow(const URDCombatComponent* C, int32 Index) { return C->GetDamageOf(Index) / FMath::Max(C->AmbushMul(Index), 1.f); }

const FRDItemDef* URDCombatComponent::CoatOf35(int32 Index, int32* Left) const
{
	if (Left) *Left = 0;
	if (!Generator || !Generator->Weapons.IsValidIndex(Index) || Coats35.Num() == 0) return nullptr;
	const FName K = RD35CoatKey(Generator->Weapons[Index]);
	const FName* C = Coats35.Find(K); const int32* N = CoatLeft35.Find(K);
	if (!C || !N || *N <= 0) return nullptr;
	const int32 Ix = Generator->FindItem(*C);
	if (Ix < 0 || Generator->Items[Ix].Kind != ERDItemKind::Poison35) return nullptr;
	if (Left) *Left = *N;
	return &Generator->Items[Ix];
}

bool URDCombatComponent::CoatWeapon35(FName Item, int32 Index)
{
	const int32 Ix = Generator ? Generator->FindItem(Item) : -1;
	if (Ix < 0 || bDead || GetItemCount(Item) <= 0) return false;
	const FRDItemDef& It = Generator->Items[Ix];
	if (const FString No = Generator->RogueThingRefusal35(It); !No.IsEmpty()) { SetMessage(No); return false; }
	if (Index < 0) Index = WeaponIndex;
	if (!Generator->Weapons.IsValidIndex(Index)) return false;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	if (W.bUnarmed15 || W.bScroll || (W.bSpell && !W.BoltMesh) || W.Gun34.Magazine > 0)
	{
		SetMessage(FString::Printf(TEXT("The %s goes on a blade or a bolt: draw one first"), *Item.ToString()));
		return false;
	}
	const FName K = RD35CoatKey(W);
	Coats35.Add(K, Item); CoatLeft35.Add(K, FMath::Max(It.Poison35.Hits, 1));
	RemoveCarried(Item, 1);
	++Coatings35; ++ItemsUsed;
	SetMessage(FString::Printf(TEXT("You coat your %s with %s: %d blows"), *W.Shown().ToLower(), *Item.ToString(), FMath::Max(It.Poison35.Hits, 1)));
	if (const AActor* O = GetOwner()) Generator->PlaySoundAt(TEXT("Player.Drink"), O->GetActorLocation());
	return true;
}

int32 URDCombatComponent::SpendCoat35(int32 Index, int32 N)
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index)) return 0;
	const FName K = RD35CoatKey(Generator->Weapons[Index]);
	int32* L = CoatLeft35.Find(K);
	if (!L) return 0;
	const int32 T = FMath::Min(N, *L);
	*L -= T;
	if (*L <= 0)
	{
		const FName Was = Coats35.FindRef(K);
		Coats35.Remove(K); CoatLeft35.Remove(K);
		SetMessage(FString::Printf(TEXT("The %s on your %s is spent"), *Was.ToString(), *Generator->Weapons[Index].Shown().ToLower()));
	}
	return T;
}

bool URDCombatComponent::PoisonHit35(int32 Index, ARDMonster* Mo)
{
	if (Coats35.Num() == 0 || !IsValid(Mo) || Mo->IsDead() || !ARDDungeonGenerator::Poisons35On()) return false;
	const FRDItemDef* C = CoatOf35(Index);
	if (!C) return false;
	// (its damage at once is a share of the blow itself: a second's worth to every blow would pay quick daggers twice what it pays a crossbow)
	const float Ds = WeaponDps35(Index);
	FRDPoison35 P = C->Poison35; P.Now *= RD35Blow(this, Index) / FMath::Max(Ds, 0.01f);
	Mo->Poison35(P, Ds * PoisonMul35(), C->Family35, GetOwner());
	++PoisonBlows35;
	return true;
}

FString URDCombatComponent::GetCoatLine35() const
{
	int32 L = 0; const FRDItemDef* C = CoatOf35(WeaponIndex, &L);
	return FString::Printf(TEXT("%s|%d|%d|%d|%d|%.1f|%.2f"), C ? *C->Name.ToString() : TEXT("none"), L, C ? C->Poison35.Hits : 0, Coatings35, PoisonBlows35, PoisonDealt35, WeaponDps35(WeaponIndex));
}

FName URDCombatComponent::BestThing35(ERDItemKind Kind, bool bBoss) const
{
	// (of each family she carries its highest grade; of those the family used least so far, so that a fight sees them all; against a boss,
	// who is held for a third of the time, those that hurt)
	FName Best = NAME_None; int32 Bu = MAX_int32, Bg = -1;
	TMap<FName, const FRDItemDef*> Top;
	for (const FName& N : CarriedOrder)
	{
		const int32 Ix = Generator ? Generator->FindItem(N) : -1;
		if (Ix < 0 || Generator->Items[Ix].Kind != Kind || GetItemCount(N) <= 0) continue;
		const FRDItemDef& It = Generator->Items[Ix];
		const FRDItemDef*& T = Top.FindOrAdd(It.Family35);
		if (!T || It.Grade35 > T->Grade35) T = &It;
	}
	for (const TPair<FName, const FRDItemDef*>& Kv : Top)
	{
		const FRDItemDef& It = *Kv.Value;
		const bool bHurts = Kind == ERDItemKind::Poison35 ? It.Poison35.Now > 0.f || It.Poison35.Over > 0.f || It.Poison35.Weaken > 0.f : It.Trap35.Now > 0.f || It.Trap35.Burn > 0.f || It.Trap35.Mist > 0.f;
		const int32 U = AutoUsed35.FindRef(It.Family35) + (bBoss && !bHurts ? 1000 : 0);
		if (U < Bu || (U == Bu && It.Grade35 > Bg)) { Bu = U; Bg = It.Grade35; Best = It.Name; }
	}
	return Best;
}

bool URDCombatComponent::AutoCoat35(int32 Index, bool bBoss)
{
	if (!Generator || !ARDDungeonGenerator::Poisons35On() || !Generator->UsesPoisons35() || CoatOf35(Index) || !Generator->Weapons.IsValidIndex(Index)) return false;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	if (W.bUnarmed15 || (W.bSpell && !W.BoltMesh) || W.Gun34.Magazine > 0) return false;
	const FName N = BestThing35(ERDItemKind::Poison35, bBoss);
	if (N.IsNone() || !CoatWeapon35(N, Index)) return false;
	++AutoUsed35.FindOrAdd(Generator->Items[Generator->FindItem(N)].Family35);
	return true;
}

// ================================================================================================ in words
static FString RD35Num(float V) { return V >= 10.f ? FString::Printf(TEXT("%.0f"), V) : FString::Printf(TEXT("%.1f"), V); }

FString URDCombatComponent::PoisonWords35(const FRDPoison35& P, float Dps) const
{
	TArray<FString> W;
	if (P.Now > 0.f) W.Add(FString::Printf(TEXT("%s more damage at once"), *RD35Num(P.Now * RD35Blow(this, WeaponIndex) * PoisonMul35())));
	if (P.Over > 0.f) W.Add(FString::Printf(TEXT("%s damage a second for %.0f s%s"), *RD35Num(P.Over * Dps), P.Seconds, P.Stack > 1 ? *FString::Printf(TEXT(" (up to %d times over)"), P.Stack) : TEXT("")));
	if (P.Weaken > 0.f) W.Add(FString::Printf(TEXT("its blows %.0f%% weaker"), P.Weaken * 100.f));
	if (P.Expose > 0.f) W.Add(FString::Printf(TEXT("it takes %.0f%% more from everyone"), P.Expose * 100.f));
	if (P.Slow > 0.f) W.Add(FString::Printf(TEXT("its step and its blows %.0f%% slower"), P.Slow * 100.f));
	if (P.Confuse > 0.f) W.Add(FString::Printf(TEXT("confused for %.1f s: it turns on its own"), P.Confuse));
	if (P.Sleep > 0.f) W.Add(FString::Printf(TEXT("asleep for %.1f s or until it is struck, and that blow lands %.1f times as hard"), P.Sleep, P.WakeMul));
	if (P.Paralyse > 0.f) W.Add(FString::Printf(TEXT("paralysed for %.1f s"), P.Paralyse));
	FString S = FString::Join(W, TEXT(";  "));
	if (P.Weaken > 0.f || P.Expose > 0.f || P.Slow > 0.f) S += FString::Printf(TEXT("  (for %.0f s)"), P.Seconds);
	return S;
}

FString URDCombatComponent::ThingWords35(const FRDItemDef& It) const
{
	if (!Generator) return FString();
	FString S;
	if (It.Kind == ERDItemKind::Poison35)
	{
		S = FString::Printf(TEXT("Coats the weapon in your hand: the next %d blows or bolts of it that land carry it:  "), It.Poison35.Hits) + PoisonWords35(It.Poison35, WeaponDps35(WeaponIndex) * PoisonMul35()) + TEXT(".");
		if (It.Poison35.Confuse > 0.f || It.Poison35.Sleep > 0.f || It.Poison35.Paralyse > 0.f) S += TEXT("  A boss is held for a third of that, and every foe for half as long each time again.");
	}
	else if (It.Kind == ERDItemKind::Trap35)
	{
		const FRDTrap35& T = It.Trap35; const float Ds = TrapDps35();
		TArray<FString> W;
		if (T.Hold > 0.f) W.Add(FString::Printf(TEXT("holds %s for %.1f s"), T.bHoldAll ? TEXT("everyone on it") : TEXT("who steps in it"), T.Hold));
		if (T.Now > 0.f) W.Add(FString::Printf(TEXT("%s damage to everyone within %.1f m"), *RD35Num(T.Now * Ds), T.Radius / 100.f));
		if (T.Stun > 0.f) W.Add(FString::Printf(TEXT("stunned for %.1f s"), T.Stun));
		if (T.Burn > 0.f) W.Add(FString::Printf(TEXT("the ground burns for %.0f s: %s damage a second"), T.Ground, *RD35Num(T.Burn * Ds)));
		if (T.Mist > 0.f) W.Add(FString::Printf(TEXT("a cloud for %.0f s of your weapon's poison, or of its own"), T.Mist));
		if (T.Push > 0.f) W.Add(FString::Printf(TEXT("throws them %.0f m back; against a wall %s damage and stunned for %.1f s"), T.Push / 100.f, *RD35Num(T.Wall * Ds), T.WallStun));
		if (T.bDisplace) W.Add(FString::Printf(TEXT("sets them down far off, and they have lost you for %.0f s"), T.Lost));
		S = TEXT("Laid before your feet, set a moment later, sprung by the first foe on it:  ") + FString::Join(W, TEXT(";  ")) + TEXT(".  A coated weapon puts three of its blows into it: everyone it catches is poisoned.  Four at a time.");
	}
	if (const FString No = Generator->RogueThingRefusal35(It); !No.IsEmpty()) S += TEXT("  ") + No + TEXT(".");
	return S;
}
