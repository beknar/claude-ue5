// The user's list of 2026-12-31 (docs/improvements35.txt; the plan docs/improvements35_plan.md), PRs 4 to 6: the Warrior's forge, the Martial Artist's
// own armour, the later spells against groups and the Dexterity Rings' other uses. Their data by `989 forge,wraps,spells,rings`.
//   - The forge (rd.Forge35): works of its own for tiers 2 to 5 and their qualities after ("Forged ...", FRDItemDef::Make35 "Forged"): never found
//     or sold, and made without one having been found first (that rule stays for the tier 1 things she has).
//   - The wraps (rd.Wraps35): sets only the Martial Artist has a fit for (Make35 "Wraps"), and the five materials they are made of ("WrapMat"):
//     in no draw of the dungeons, stores or armories; for her alone a container or a wild chest holds a material besides its own things now and
//     then, and rarely a set (WrapsOf35, a stream of its own, so every other draw is what it was); her towns sell the materials.
//   - Group strength (rd.Group35): a spell with Group35 deals that share more for every further foe it reaches, up to eight foes (a whip: three). All at once (a
//     fireball, a nova): by how many; one after the other (a spear through a row, a chain): each by its place, twice the share a step, so the sum
//     over the row is the same. Against one foe nothing changes.
//   - The Dexterity Ring (rd.DexRings35): beside its damage with ranged weapons, by its rank (1 to 10; a quality's more, to 16): blows and shots
//     faster, blows on her missed, the Rogue's energy back sooner, her poisons and traps stronger, and half its share on her daggers.
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList35c, Log, All);

static TAutoConsoleVariable<int32> CVarRDForge35(TEXT("rd.Forge35"), 1,
	TEXT("The Warrior's forge beyond tier 1 (the list of 2026-12-31): 1 (default) she forges works of her own for tiers 2 to 5 and on; 0 tier 1's things alone."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDWraps35(TEXT("rd.Wraps35"), 1,
	TEXT("The Martial Artist's own armour (the list of 2026-12-31): 1 (default) its materials are found and it is made; 0 neither."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDGroup35(TEXT("rd.Group35"), 1,
	TEXT("The later spells against groups (the list of 2026-12-31): 1 (default) a spell deals more for every further foe it reaches; 0 as before."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDDexRings35(TEXT("rd.DexRings35"), 1,
	TEXT("The Dexterity Rings' other uses (the list of 2026-12-31): 1 (default) speed, evasion, energy, poisons and traps, daggers; 0 ranged damage alone."), ECVF_Default);

/** foes a spell's group strength counts; a whip's: the three it reaches of a pack round her (its share is the greatest for that, and would be five times the blow with eight before it) */
static constexpr int32 RD35GroupMost = 8, RD35GroupLash = 3;
static int32 RD35Most(const FRDSpellDef& S) { return S.Kind == ERDSpellKind::Lash ? RD35GroupLash : RD35GroupMost; }
/** what one rank of a Dexterity Ring gives: faster blows, blows missed, energy back sooner, stronger poisons and traps; the share of its damage
 *  her daggers take */
static constexpr float RD35DexHaste = 0.015f, RD35DexEvade = 0.01f, RD35DexEnergy = 0.05f, RD35DexPoison = 0.03f, RD35DexDagger = 0.5f;
/** the most she evades by ring and armour together */
static constexpr float RD35EvadeMost = 0.35f;
/** a container or chest that holds a wrap material besides, and a set */
static constexpr float RD35MatShare = 0.16f, RD35WrapShare = 0.012f;

// ================================================================================================ group strength
float ARDDungeonGenerator::Group35(const FRDSpellDef& S, int32 Foes, bool bInTurn)
{
	if (S.Group35 <= 0.f || CVarRDGroup35.GetValueOnGameThread() == 0) return 1.f;
	return 1.f + S.Group35 * (bInTurn ? 2.f : 1.f) * (float)FMath::Clamp(Foes - 1, 0, RD35Most(S) - 1);
}

float ARDDungeonGenerator::Near35(const FRDSpellDef& S)
{
	return S.Group35 > 0.f && CVarRDGroup35.GetValueOnGameThread() != 0 ? S.Near35 : 0.f;
}

FString ARDDungeonGenerator::GroupWords35(const FRDSpellDef& S)
{
	if (S.Group35 <= 0.f || CVarRDGroup35.GetValueOnGameThread() == 0) return FString();
	if (S.Kind == ERDSpellKind::Drain) return FString::Printf(TEXT(", and %.0f%% of it from each other foe close to the one it drains"), S.Group35 * 100.f);
	return (S.Near35 > 0.f ? FString::Printf(TEXT(", half of it to others within %.1f m of the first it strikes"), S.Near35 / 100.f) : FString())
		+ FString::Printf(TEXT(", %.0f%% more for every further foe it reaches (up to %d)"), S.Group35 * 100.f, RD35Most(S));
}

// ================================================================================================ the Dexterity Ring, the wraps' own gifts
float URDCombatComponent::DexRank35() const
{
	return CVarRDDexRings35.GetValueOnGameThread() == 0 ? 0.f : FMath::Clamp(GetRingBonus(ERDRingKind::Dexterity) * 10.f, 0.f, 16.f);
}
float URDCombatComponent::DexHaste35() const { return DexRank35() * RD35DexHaste; }
float URDCombatComponent::DexEnergy35() const { return 1.f + DexRank35() * RD35DexEnergy; }
float URDCombatComponent::PoisonMul35() const { return 1.f + DexRank35() * RD35DexPoison; }
float URDCombatComponent::DexDagger35(const FRDWeaponDef& W) const
{
	// (a hero of bolts and daggers whose ring did nothing for her blades: the Rogue; the Martial Artist's fists and knives have all of it already)
	const bool bBlade = W.WeaponType.IsEmpty() ? W.Name.ToString().Contains(TEXT("Dagger")) : W.WeaponType.Equals(TEXT("short blades"), ESearchCase::IgnoreCase);          // (her own pair has no type)
	return W.bSpell || !bBlade || DexRank35() <= 0.f || !Generator || Generator->DexterityBoosts(W.WeaponType) ? 0.f : GetRingBonus(ERDRingKind::Dexterity) * RD35DexDagger;
}
float URDCombatComponent::Evade35() const { return FMath::Min(DexRank35() * RD35DexEvade + ArmourPerk16().Evade35, RD35EvadeMost); }

FString URDCombatComponent::DexWords35(const FRDItemDef& It) const
{
	if (It.RingKind != ERDRingKind::Dexterity || CVarRDDexRings35.GetValueOnGameThread() == 0 || !Generator) return FString();
	const float R = FMath::Clamp(It.Amount * 10.f, 0.f, 16.f);
	FString S = FString::Printf(TEXT("  Blows and shots %.0f%% faster, %.0f%% of the blows on you miss"), R * RD35DexHaste * 100.f, R * RD35DexEvade * 100.f);
	if (Generator->UsesPoisons35()) S += FString::Printf(TEXT(", dexterity energy back %.0f%% sooner, poisons and traps %.0f%% stronger, +%.0f%% damage with daggers"), R * RD35DexEnergy * 100.f, R * RD35DexPoison * 100.f, It.Amount * RD35DexDagger * 100.f);
	return S + TEXT(".");
}

FString URDCombatComponent::ArmourWords35(const FRDItemDef& It) const
{
	const FRDArmourPerk16* P = Generator ? Generator->ArmourPerks16.Find(It.Name) : nullptr;
	if (!P || (P->Evade35 <= 0.f && P->Mana35 <= 0.f)) return FString();
	FString S;
	if (P->Evade35 > 0.f) S += FString::Printf(TEXT("  %.0f%% of the blows on you miss."), P->Evade35 * 100.f);
	if (P->Mana35 > 0.f) S += FString::Printf(TEXT("  Your chi comes back %.0f%% sooner."), P->Mana35 * 100.f);
	return S;
}

FString URDCombatComponent::GetDexLine35() const
{
	// (tests: "rank|faster|evade|energy|poison and traps|daggers' share|energy a second's factor|evaded so far")
	const FRDWeaponDef* W = Generator && Generator->Weapons.IsValidIndex(WeaponIndex) ? &Generator->Weapons[WeaponIndex] : nullptr;
	return FString::Printf(TEXT("%.2f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%d"), DexRank35(), DexHaste35(), Evade35(), DexEnergy35(), PoisonMul35(), W ? DexDagger35(*W) : 0.f, 1.f + ArmourPerk16().Mana35, Evaded35);
}

// ================================================================================================ the forge's works, the wraps and their materials
bool ARDDungeonGenerator::WearsWraps35() const
{
	// (whoever a set has a fit for: the Martial Artist)
	if (CVarRDWraps35.GetValueOnGameThread() == 0) return false;
	for (const FRDItemDef& It : Items) if (It.Make35 == TEXT("Wraps")) return ArmourRefusal(It, FString()).IsEmpty();
	return false;
}

FString ARDDungeonGenerator::MakeRefusal35(const FRDItemDef& It) const
{
	if (It.Make35 == TEXT("Forged") && CVarRDForge35.GetValueOnGameThread() == 0) return TEXT("The forge makes only what you have found (rd.Forge35 0)");
	if (It.Make35 == TEXT("Forged") && It.Tiers.Num() > 0 && FMath::Max(It.Tiers) < GetGameTier() - 4) return TEXT("You forge better than that now");          // (the panel's list kept short)
	if (It.Make35 == TEXT("Wraps"))
	{
		if (CVarRDWraps35.GetValueOnGameThread() == 0) return TEXT("No wraps are made (rd.Wraps35 0)");
		return ArmourRefusal(It, It.Name.ToString().ToLower());
	}
	return FString();
}

bool ARDDungeonGenerator::TownSells35(const FRDItemDef& It) const
{
	return It.Make35 == TEXT("WrapMat") && WearsWraps35();
}

FName ARDDungeonGenerator::WrapThing35(int32 Gt, int32 Salt) const
{
	// (a material of the land's or room's tier in the game, now and then; a set, rarely)
	FRandomStream R((int32)HashCombine((uint32)Salt, 0x35A7C3u));
	const float U = R.FRand();
	const bool bSet = U < RD35WrapShare;
	if (!bSet && U >= RD35WrapShare + RD35MatShare) return NAME_None;
	TArray<FName> Of;
	for (const FRDItemDef& It : Items) if (It.Make35 == (bSet ? TEXT("Wraps") : TEXT("WrapMat")) && It.Tiers.Contains(Gt)) Of.Add(It.Name);
	return Of.Num() > 0 ? Of[R.RandRange(0, Of.Num() - 1)] : NAME_None;
}

void ARDDungeonGenerator::WrapsOf35(FIntPoint Section, int32 Index, TArray<FName>& Out) const
{
	if (!WearsWraps35()) return;
	const uint32 Salt = HashCombine(HashCombine((uint32)SessionSeed ^ 0x3535u, GetTypeHash(Section)), GetTypeHash(Index * 7907 + 11));
	if (const FName N = WrapThing35(GlobalTier(TierOf(Section)), (int32)Salt); !N.IsNone()) Out.Add(N);
}

void ARDDungeonGenerator::AddWraps35(const FVector& At, int64 Key, TArray<FName>& Got) const
{
	if (!WearsWraps35()) return;
	if (const FName N = WrapThing35(FMath::Max(GetWildTierAt(At.X / 100.f, At.Y / 100.f), 1), (int32)HashCombine(GetTypeHash(Key), 0x3535u ^ (Wild ? (uint32)Wild->Seed : 0u))); !N.IsNone()) Got.Add(N);
}