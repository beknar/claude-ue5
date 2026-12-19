// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 14: damage types.
//
// Every hit carries a type (ERDDamageType). The types come from the data (979 types):
//   - a weapon's FRDWeaponDef::DamageType;
//   - a spell's FRDSpellDef::DamageType, and a Rogue art's FRDSecondaryDef::DamageType;
//   - a monster kind's FRDMonsterDef::BlowType, ShotType and BeamType.
// The place that makes a hit sets the generator's HitType29 round its call (FRDHitTypeScope29). When none is set, the type is resolved
// from the generator's HitElement, her weapon or the monster's blow (ARDDungeonGenerator::HitTypeOn29, RDList29m.cpp). The receivers
// (ARDMonster::ApplyDamageEx, URDCombatComponent::ApplyDamage) read it once and keep it (LastHitType29).
// rd.Types29 0: every hit untyped (None), as before. This is the frame for the resistances of PR 15 and for PRs 16, 22 and 23.
#pragma once

#include "CoreMinimal.h"
#include "RDDamage29.generated.h"

/** a hit's damage type (None: untyped: a trap, a burn's tick, a fall, or every hit with rd.Types29 0) */
UENUM(BlueprintType)
enum class ERDDamageType : uint8
{
	None,
	Slash,
	Pierce,
	Blunt,
	Fire,
	Cold,
	Lightning,
	Wind,
	Shadow,
	Necrotic,
	Radiant,
	Force,
	Psychic
};

/** the number of types, None included */
constexpr int32 RDDamageTypeCount = 13;

/** a type's name as the HUD, the log and the json write it ("Slash"; None: "None") */
inline const TCHAR* RDDamageTypeName(ERDDamageType T)
{
	static const TCHAR* const Names[RDDamageTypeCount] = { TEXT("None"), TEXT("Slash"), TEXT("Pierce"), TEXT("Blunt"), TEXT("Fire"), TEXT("Cold"),
		TEXT("Lightning"), TEXT("Wind"), TEXT("Shadow"), TEXT("Necrotic"), TEXT("Radiant"), TEXT("Force"), TEXT("Psychic") };
	const int32 I = (int32)T;
	return I >= 0 && I < RDDamageTypeCount ? Names[I] : TEXT("None");
}

/** a type by its name (case ignored; unknown: None) */
inline ERDDamageType RDDamageTypeParse(const FString& S)
{
	for (int32 I = 1; I < RDDamageTypeCount; ++I)
		if (S.Equals(RDDamageTypeName((ERDDamageType)I), ESearchCase::IgnoreCase)) return (ERDDamageType)I;
	return ERDDamageType::None;
}

/** the colour of a type's damage numbers (None: the HUD's own: red on her, yellow on a foe) */
inline FLinearColor RDDamageTypeColour(ERDDamageType T)
{
	switch (T)
	{
	case ERDDamageType::Slash: return FLinearColor(0.92f, 0.92f, 0.95f);
	case ERDDamageType::Pierce: return FLinearColor(0.78f, 0.86f, 0.62f);
	case ERDDamageType::Blunt: return FLinearColor(0.86f, 0.70f, 0.50f);
	case ERDDamageType::Fire: return FLinearColor(1.00f, 0.45f, 0.10f);
	case ERDDamageType::Cold: return FLinearColor(0.45f, 0.85f, 1.00f);
	case ERDDamageType::Lightning: return FLinearColor(1.00f, 0.95f, 0.30f);
	case ERDDamageType::Wind: return FLinearColor(0.60f, 1.00f, 0.80f);
	case ERDDamageType::Shadow: return FLinearColor(0.68f, 0.45f, 1.00f);
	case ERDDamageType::Necrotic: return FLinearColor(0.50f, 0.90f, 0.35f);
	case ERDDamageType::Radiant: return FLinearColor(1.00f, 0.98f, 0.75f);
	case ERDDamageType::Force: return FLinearColor(0.55f, 0.65f, 1.00f);
	case ERDDamageType::Psychic: return FLinearColor(1.00f, 0.50f, 0.85f);
	default: return FLinearColor(1.f, 1.f, 1.f);
	}
}

/** a spell's element (the list of 2026-11-11: "fire", "frost", "shock", "shadow"; Elemental Ruin's) as a type; "weapon", "magic" or
 *  none: None */
inline ERDDamageType RDDamageTypeOfElement(FName Element)
{
	if (Element == FName(TEXT("fire"))) return ERDDamageType::Fire;
	if (Element == FName(TEXT("frost"))) return ERDDamageType::Cold;
	if (Element == FName(TEXT("shock"))) return ERDDamageType::Lightning;
	if (Element == FName(TEXT("shadow"))) return ERDDamageType::Shadow;
	return ERDDamageType::None;
}

/** rd.Types29 (1: hits carry their types; 0: every hit None, as before the list of 2026-12-17) and rd.Types29Log (1: a line
 *  "RDTYPE29 <who> <type> <amount>" a hit, for the test) (RDList29m.cpp) */
bool RDTypes29On();
bool RDTypes29Log();

// the list of 2026-12-17, PR 15 (RDList29n.cpp): resistances on armour and monsters
/** how a monster kind's resistance to a type is reckoned (FRDResist29::Rule) */
UENUM(BlueprintType)
enum class ERDResistRule29 : uint8
{
	/** Share as it is, at every tier (a body's nature: a skeleton resists pierce, is weak to blunt) */
	Fixed,
	/** the magic curve at its game tier (the generator's Resist29TierLo at tier 1 to Resist29TierHi at tier 30), times Share */
	Tier,
	/** the same curve, but only at the game's tiers Resist29HighFrom and up (25-30: the second magic resistance, by its look) */
	HighTier
};

/** a monster kind's resistance (a positive share: it takes that share less) or weakness (negative: it takes that share more) to one
 *  type (979 resist, SourceArt/list29/monster_resist29.json) */
USTRUCT(BlueprintType)
struct FRDResist29
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType Type = ERDDamageType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Share = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDResistRule29 Rule = ERDResistRule29::Fixed;
};

/** an armour kind's resistances to the three physical types: at the game's tier 1 and tier 30, between them along (t - 1) / 29 raised to
 *  Curve (979 resist, SourceArt/list29/armour_resist29.json) */
USTRUCT(BlueprintType)
struct FRDArmourResist29
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Slash1 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Slash30 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Pierce1 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Pierce30 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Blunt1 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Blunt30 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Curve = 1.f;
};

/** the one damage formula (the plan's review, 17): the resistances to a type summed and capped (Cap, 0.75), times one plus the
 *  vulnerabilities summed, applied after the cap so it never eats them (capped at WeakCap); the multiplier on a blow of that type. The
 *  flat share (her armour's, capped at 0.95) is taken before it, apart */
inline float RDResistMul29(float Pos, float Neg, float Cap, float WeakCap)
{
	return (1.f - FMath::Clamp(Pos, 0.f, Cap)) * (1.f + FMath::Clamp(Neg, 0.f, WeakCap));
}

/** rd.Resist29 (1: resistances count; 0: none, every number as before PR 15) and rd.Resist29Log (1: a line "RDRESIST29 <who> <type>
 *  <amount> x<multiplier>" for every typed hit) (RDList29n.cpp) */
bool RDResist29On();
bool RDResist29Log();
/** with rd.Resist29Log 1, a typed hit's line "RDRESIST29 <who> <type> <amount after> x<multiplier>" */
void RDResistNote29(const FString& Who, ERDDamageType T, float AmountAfter, float Mul);

// the list of 2026-12-17, PR 16 (RDList29z.cpp): the damage numbers on the cards
/** rd.Cards29 (1: the hero menu's weapons, a found weapon's line and a scroll's line name their damage's type; 0: as before PR 16), and
 *  never with rd.Types29 0 */
bool RDCards29On();
/** a type's word and a space for a card ("Slash "), "" for None or with rd.Cards29 0 */
FString RDCardTypeWord29(ERDDamageType T);

/** the type of a hit being made, set on the generator's HitType29 for the scope of the call that deals it, and put back after */
struct FRDHitTypeScope29
{
	ERDDamageType& Ref;
	ERDDamageType Was;
	FRDHitTypeScope29(ERDDamageType& InRef, ERDDamageType T) : Ref(InRef), Was(InRef) { InRef = T; }
	~FRDHitTypeScope29() { Ref = Was; }
	FRDHitTypeScope29(const FRDHitTypeScope29&) = delete;
	FRDHitTypeScope29& operator=(const FRDHitTypeScope29&) = delete;
};
