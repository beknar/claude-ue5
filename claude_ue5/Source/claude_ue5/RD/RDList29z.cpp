// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 16: the damage numbers on the cards.
//
// PR 14 put a weapon's and a spell's type beside its number where she holds it (the weapons' slots on the HUD, the weapon's panel in the
// inventory) and on a tome's line; three cards still said a number with no type:
//   - the hero menu's card (RDHeroSelect.cpp): "23 damage a blow" for each weapon and spell she starts with; now "23 Slash damage a blow"
//     (the menu's heroes carry their weapons' types: 979 types' menu part writes them on mistward_castle_select);
//   - a found weapon's line in the inventory (ARDHUD::DescribeItem, ERDItemKind::Weapon): its durability alone; now its blow's number
//     and type besides, "A blow: 23 Slash damage", by her hero's fit (another hero's fit said so when hers is none);
//   - a scroll's line: the spell it casts and its tier; now "Its hurt is Fire damage" for a spell that hurts.
// The armour's line has had its resistances by type since PR 15 (ArmourResistWords29), a potion's and a ward's their rolls since PRs 22
// and 23, a monster's name line its resistances and weaknesses once she has hit it with that type (ResistMarks29): those are left.
// rd.Cards29 0: the three cards as before PR 16. With rd.Types29 0 (every hit untyped) no card names a type.
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDCards29(TEXT("rd.Cards29"), 1,
	TEXT("The list of 2026-12-17, PR 16: the damage types on the cards (1: the hero menu's weapons, a found weapon's line and a scroll's ")
	TEXT("line name the type of their damage; 0: the cards as before PR 16)"));

bool RDCards29On() { return CVarRDCards29.GetValueOnGameThread() != 0 && RDTypes29On(); }

FString RDCardTypeWord29(ERDDamageType T)
{
	return RDCards29On() && T != ERDDamageType::None ? FString(RDDamageTypeName(T)) + TEXT(" ") : FString();
}

/** a fit's weapon's type as PR 14 resolves it: a spell of the table its spell's, else its own */
static ERDDamageType RDL29zFitType(const ARDDungeonGenerator* G, const FRDWeaponDef& W)
{
	if (W.bSpell && G && G->Spells.IsValidIndex(W.SpellIndex))
	{
		const ERDDamageType T = URDCombatComponent::SpellType29(&G->Spells[W.SpellIndex]);
		if (T != ERDDamageType::None) return T;
	}
	return W.DamageType;
}

FString ARDDungeonGenerator::CardWords29(const FRDItemDef& It) const
{
	if (!RDCards29On()) return FString();
	if (It.Kind == ERDItemKind::Weapon)
	{
		// (her hero's fit, else the first: what a blow of it does before her own bonuses)
		const FRDWeaponFit* Fit = It.WeaponFits.FindByPredicate([this](const FRDWeaponFit& F) { return F.Hero == CurrentHero; });
		const bool bHers = Fit != nullptr;
		if (!Fit && It.WeaponFits.Num() > 0) Fit = &It.WeaponFits[0];
		if (!Fit || Fit->Weapon.Damage <= 0.f) return FString();
		const ERDDamageType T = RDL29zFitType(this, Fit->Weapon);
		return FString::Printf(TEXT("  A blow: %.0f %sdamage%s."), Fit->Weapon.Damage, *RDCardTypeWord29(T),
			bHers ? TEXT(" (before your own bonuses)") : TEXT(" (in the hands it fits)"));
	}
	if (It.Kind == ERDItemKind::Scroll)
	{
		const int32 Si = FindSpell(It.Spell);
		if (Si < 0) return FString();
		const FRDSpellDef& Sp = Spells[Si];
		if (Sp.Type == ERDSpellType::Protection || Sp.Type == ERDSpellType::Summon) return FString();
		const ERDDamageType T = URDCombatComponent::SpellType29(&Sp);
		return T != ERDDamageType::None ? FString::Printf(TEXT("  Its hurt is %s damage."), RDDamageTypeName(T)) : FString();
	}
	return FString();
}

FString ARDDungeonGenerator::GetCardWords29(FName InItem) const
{
	const int32 Ix = FindItem(InItem);
	return Ix >= 0 ? CardWords29(Items[Ix]) : FString();
}
