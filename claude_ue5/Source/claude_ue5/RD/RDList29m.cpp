// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 14: damage types (RDDamage29.h).
//
// Every hit carries one of twelve types (ERDDamageType). The data gives each its type (979 types):
//   - every weapon (FRDWeaponDef::DamageType);
//   - every spell (FRDSpellDef::DamageType) and every Rogue art (FRDSecondaryDef::DamageType);
//   - every monster kind's blow, shot and beam (FRDMonsterDef::BlowType, ShotType, BeamType; SourceArt/list29/monster_types29.json).
// The place that makes a hit sets the generator's HitType29 round the call (FRDHitTypeScope29):
//   - her swing (Strike), her bolts (Burst);
//   - a spell's hurt (SpellHurt: CurrentSpellType29 set where CurrentSpellElement is), a Rogue art (ArtHit);
//   - her secondary's weapon blow, a monster's shot (FMonsterShot::Type29) and the final boss's beam (FSkyBeam::Type29);
//   - the town guards' and the militia's swords, and lightning.
// Where none is set, HitTypeOn29 resolves the type:
//   - a blow of hers (HitElement "weapon": her slashes and their echoes) takes her weapon's;
//   - a monster's blow (no element) takes its BlowType;
//   - a spell's element its type (fire Fire, frost Cold, shock Lightning, shadow Shadow).
// The two receivers read it once, as the hit arrives: ARDMonster::ApplyDamageEx and URDCombatComponent::ApplyDamage. Each keeps it
// (LastHitType29) and notes it (NoteHitType29):
//   - the damage number after it is coloured by it (RDHUD.cpp);
//   - with rd.Types29Log 1, the log line "RDTYPE29 <who> <type> <amount>" (who: the monster's kind or "her"; the amount as it
//     arrived, before any share is taken off).
// Elemental Ruin targets the type of the last offense spell she cast (RuinType29: its own, else its element's, recorded with its
// element from the same spell), the type alone while hits are typed (its element with rd.Types29 0); Brittle Bones still takes a
// blow of every weapon type (HitElement "weapon", unchanged).
// The wilds' people's blows on her are Blunt. Untyped (None): traps, a burn's tick, a slash's lingering area, a fall, and every hit
// with rd.Types29 0 (the game as before).
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "Components/CapsuleComponent.h"
#include "CoreGlobals.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29m, Log, All);

static TAutoConsoleVariable<int32> CVarRDTypes29(TEXT("rd.Types29"), 1,
	TEXT("The list of 2026-12-17, PR 14: every hit carries its damage type (1: the weapon's, spell's, art's, monster's blow, shot or beam), ")
	TEXT("or none (0: every hit untyped, the game as before the list)"));
static TAutoConsoleVariable<int32> CVarRDTypes29Log(TEXT("rd.Types29Log"), 0,
	TEXT("1: a log line \"RDTYPE29 <who> <type> <amount>\" for every hit a monster or she takes (who: the monster's kind or \"her\"; the test reads it)"));

bool RDTypes29On() { return CVarRDTypes29.GetValueOnGameThread() != 0; }
bool RDTypes29Log() { return CVarRDTypes29Log.GetValueOnGameThread() != 0; }

/** a weapon def's type as the data gives it: its spell's when it is a spell of the table (a spell's own type, else its element's), else
 *  its own */
static ERDDamageType RDL29mWeaponDefType(const ARDDungeonGenerator* G, const FRDWeaponDef& W)
{
	if (W.bSpell && G && G->Spells.IsValidIndex(W.SpellIndex))
	{
		const ERDDamageType T = URDCombatComponent::SpellType29(&G->Spells[W.SpellIndex]);
		if (T != ERDDamageType::None) return T;
	}
	return W.DamageType;
}

/** a weapon def that hurts nothing (a shield's fit, the torch, her bare hands put away, a summoning or a protection) needs no type */
static bool RDL29mWeaponHurts(const ARDDungeonGenerator* G, const FRDWeaponDef& W)
{
	if (W.bUnarmed15 || W.Damage <= 0.f) return false;
	if (W.bSpell && G && G->Spells.IsValidIndex(W.SpellIndex))
	{
		const ERDSpellType T = G->Spells[W.SpellIndex].Type;
		if (T == ERDSpellType::Protection || T == ERDSpellType::Summon) return false;
	}
	return true;
}

// ================================================================================================ the hit's type
ERDDamageType ARDDungeonGenerator::HitTypeOn29(const AActor* From) const
{
	if (!RDTypes29On()) return ERDDamageType::None;
	if (HitType29 != ERDDamageType::None) return HitType29;
	const URDCombatComponent* Pc = PlayerCombat;
	const bool bHers = Pc && From && From == Pc->GetOwner();
	// (her weapon's blow, a slash and its echo: the weapon she swings)
	if (HitElement == RDHitWeapon()) return bHers ? Pc->WeaponType29() : ERDDamageType::None;
	// (a monster's blow, on her, her allies or another monster: its kind's)
	if (HitElement.IsNone())
	{
		if (const ARDMonster* Mo = Cast<ARDMonster>(From)) return Mo->BlowType29;
		return ERDDamageType::None;
	}
	// (a spell's hurt whose caller set no type: its element's; "magic" none)
	return RDDamageTypeOfElement(HitElement);
}

void ARDDungeonGenerator::NoteHitType29(const FString& Who, ERDDamageType T, float Amount)
{
	ShownType29 = T; ShownFrame29 = GFrameCounter;
	if (RDTypes29Log()) UE_LOG(LogRDList29m, Log, TEXT("RDTYPE29 %s %s %.1f"), *Who, RDDamageTypeName(T), Amount);
}

ERDDamageType ARDDungeonGenerator::WeaponType29(int32 Index) const
{
	return Weapons.IsValidIndex(Index) ? RDL29mWeaponDefType(this, Weapons[Index]) : ERDDamageType::None;
}

ERDDamageType URDCombatComponent::WeaponType29() const
{
	if (!Generator) return ERDDamageType::None;
	const int32 I = AttackTime >= 0.f && Generator->Weapons.IsValidIndex(AttackIndex) ? AttackIndex : WeaponIndex;
	return Generator->WeaponType29(I);
}

ERDDamageType URDCombatComponent::SpellType29(const FRDSpellDef* S)
{
	if (!S) return ERDDamageType::None;
	return S->DamageType != ERDDamageType::None ? S->DamageType : RDDamageTypeOfElement(S->Element);
}

// ================================================================================================ the monster's types
void ARDMonster::SetupTypes29(const FRDMonsterDef& Def)
{
	BlowType29 = Def.BlowType; ShotType29 = Def.ShotType; BeamType29 = Def.BeamType;
	LastHitType29 = ERDDamageType::None; TypedHits29 = 0; RuinType29 = ERDDamageType::None;
}

// ================================================================================================ tests
float ARDDungeonGenerator::TestHit29(ARDMonster* M, float Amount, ERDDamageType Type)
{
	if (!IsValid(M) || M->IsDead()) return 0.f;
	const float H0 = M->GetHealth();
	const FName Was = HitElement; HitElement = TEXT("magic");
	{
		FRDHitTypeScope29 Ts(HitType29, Type);
		M->ApplyDamage(Amount, PlayerCombat ? PlayerCombat->GetOwner() : nullptr);
	}
	HitElement = Was;
	return H0 - M->GetHealth();
}

float ARDDungeonGenerator::TestHurtHer29(float Amount, AActor* From, ERDDamageType Type)
{
	if (!PlayerCombat || PlayerCombat->IsDead()) return 0.f;
	const float H0 = PlayerCombat->GetHealth();
	{
		FRDHitTypeScope29 Ts(HitType29, Type);
		PlayerCombat->ApplyDamage(Amount, From);
	}
	return H0 - PlayerCombat->GetHealth();
}

bool ARDDungeonGenerator::TestShotAtHer29(ARDMonster* M, float Damage)
{
	const AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	if (!IsValid(M) || M->IsDead() || !Her) return false;
	const FVector Muzzle = M->GetActorLocation() + FVector(0, 0, M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.5f);
	FireMonsterShot(M, Muzzle, Her->GetActorLocation(), 1500.f, Damage, 4000.f, nullptr, nullptr, 1.f, TEXT("a test shot"));
	return true;
}

TArray<FString> ARDDungeonGenerator::GetTypes29Missing() const
{
	TArray<FString> Out;
	for (const FRDWeaponDef& W : Weapons)
		if (RDL29mWeaponHurts(this, W) && RDL29mWeaponDefType(this, W) == ERDDamageType::None) Out.Add(FString::Printf(TEXT("weapon|%s"), *W.Name.ToString()));
	for (const FRDHeroDef& H : Heroes)
		for (const TArray<FRDWeaponDef>* L : { &H.Weapons, &H.LockedWeapons, &H.LaterWeapons })
			for (const FRDWeaponDef& W : *L)
				if (RDL29mWeaponHurts(this, W) && RDL29mWeaponDefType(this, W) == ERDDamageType::None)
					Out.Add(FString::Printf(TEXT("hero|%s|%s"), *H.Name.ToString(), *W.Name.ToString()));
	for (const FRDItemDef& It : Items)
		for (const FRDWeaponFit& F : It.WeaponFits)
			if (RDL29mWeaponHurts(this, F.Weapon) && RDL29mWeaponDefType(this, F.Weapon) == ERDDamageType::None)
				Out.Add(FString::Printf(TEXT("item|%s|%s"), *It.Name.ToString(), *F.Weapon.Name.ToString()));
	for (const FRDSpellDef& S : Spells)
		if (S.Type != ERDSpellType::Protection && S.Type != ERDSpellType::Summon && S.DamageType == ERDDamageType::None)
			Out.Add(FString::Printf(TEXT("spell|%s"), *S.Name.ToString()));
	// (the Rogue's arts that strike: her blade's or her bolt's clip)
	for (const FRDSecondaryDef& D : Secondaries)
		if (D.Hero == FName(TEXT("Rogue")) && (D.Clip == FName(TEXT("dagger")) || D.Clip == FName(TEXT("crossbow"))) && D.DamageType == ERDDamageType::None)
			Out.Add(FString::Printf(TEXT("art|%s"), *D.Name.ToString()));
	for (const FRDMonsterDef& M : Monsters)
	{
		if (M.BlowType == ERDDamageType::None) Out.Add(FString::Printf(TEXT("monster|%s|blow"), *M.Name.ToString()));
		if (M.bShoots && M.ShotType == ERDDamageType::None) Out.Add(FString::Printf(TEXT("monster|%s|shot"), *M.Name.ToString()));
		if (M.bSkyBeam && M.BeamType == ERDDamageType::None) Out.Add(FString::Printf(TEXT("monster|%s|beam"), *M.Name.ToString()));
	}
	return Out;
}

FString ARDDungeonGenerator::DamageTypeName29(ERDDamageType Type)
{
	return RDDamageTypeName(Type);
}
