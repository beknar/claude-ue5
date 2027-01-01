// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 15: resistances on armour and monsters.
//
// The one damage formula (the plan's review, 17), on her (URDCombatComponent::ApplyDamage):
//   - the flat share first, as before (GetFlatShare29: her armour's, iron skin, a blessing, an elixir's or a meal's resistance, a guard
//     stone and a charm, capped at 0.95);
//   - then times (1 - the type's resistance): her worn set's by its kind and tier plus her timed terms' (ResistTerms29: PR 22's potions
//     and PR 23's wards add theirs there), capped at 0.75 (Resist29Cap);
//   - then times (1 + the type's vulnerabilities), applied after the cap so it never eats them (capped at Resist29HerWeakCap).
// The armour's resistances (979 resist, SourceArt/list29/armour_resist29.json):
//   - each armour item has a kind (ArmourKinds29: plate, chain, scale, leather, padded), each kind its slash, pierce and blunt at the
//     game's tier 1 and tier 30 (ArmourResist29), between them along ((t - 1) / 29) ^ Curve; the item's tier is the lowest of its Tiers;
//   - a worn out set (durability 0) gives half, as its flat share.
// A monster's (ARDMonster::ApplyDamageEx, before every other factor), from its kind's entries (FRDMonsterDef::Resists29, 979 resist,
// SourceArt/list29/monster_resist29.json):
//   - Fixed: a body's nature (a skeleton resists pierce, is weak to blunt);
//   - Tier: the magic it uses, Resist29TierLo (10 %) at the game's tier 1 rising to Resist29TierHi (75 %) at tier 30;
//   - HighTier: the second magic by its look, the same curve from the game's tier Resist29HighFrom (25);
//   - summed by type: resistances capped at 75 %, weaknesses (negative) at 50 % (Resist29WeakCap), the weakness after the cap.
// A contract's beast keeps its 75 % weakness once its signs are read, now of its words' type (ContractWeakTypes29, else keywords): with
// rd.Resist29 0 or rd.Types29 0, or a beast whose words name no type, every blow of hers as before.
// The HUD: a monster's name line shows "RESISTS FIRE 40%" or "WEAK TO BLUNT 30%" for each type she has hit it with (HerHitTypes29).
// rd.Resist29 0: no resistances: every multiplier 1, the contract's weakness on every blow of hers, no marks, no words; the game as
// before PR 15.
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDArmour35.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29n, Log, All);

static TAutoConsoleVariable<int32> CVarRDResist29(TEXT("rd.Resist29"), 1,
	TEXT("The list of 2026-12-17, PR 15: resistances by damage type count (1: her armour's by its kind and tier, her timed terms, the ")
	TEXT("monsters' by their magic, tier and nature, a contract's weakness by its type), or none (0: every number as before PR 15)"));
static TAutoConsoleVariable<int32> CVarRDResist29Log(TEXT("rd.Resist29Log"), 0,
	TEXT("1: a log line \"RDRESIST29 <who> <type> <amount after> x<multiplier>\" for every typed hit a monster or she takes (the test reads it)"));

bool RDResist29On() { return CVarRDResist29.GetValueOnGameThread() != 0; }
bool RDResist29Log() { return CVarRDResist29Log.GetValueOnGameThread() != 0; }

void RDResistNote29(const FString& Who, ERDDamageType T, float AmountAfter, float Mul)
{
	if (T == ERDDamageType::None || !RDResist29Log()) return;
	UE_LOG(LogRDList29n, Log, TEXT("RDRESIST29 %s %s %.2f x%.4f"), *Who, RDDamageTypeName(T), AmountAfter, Mul);
}

/** a physical type's place in an armour's (slash, pierce, blunt); -1: not physical */
static int32 RDL29nPhysIndex(ERDDamageType T)
{
	return T == ERDDamageType::Slash ? 0 : T == ERDDamageType::Pierce ? 1 : T == ERDDamageType::Blunt ? 2 : -1;
}

/** a game tier's place along tier 1 to the game's last, 0 to 1 */
static float RDL29nTierT(int32 GameTier)
{
	return FMath::Clamp((float)(FMath::Clamp(GameTier, 1, RDGameTierMax) - 1) / (float)FMath::Max(RDGameTierMax - 1, 1), 0.f, 1.f);
}

/** the quality words a copy of an item is named with (910's qualities, 945's bands) */
static const TCHAR* const RDL29nQualities[] = { TEXT("Fine "), TEXT("Masterwork "), TEXT("Exalted "), TEXT("Celestial "), TEXT("Divine ") };

/** a text's words: lowercased, split on anything not a letter a to z (979's contract_type splits the same) */
static TArray<FString> RDL29nSplitWords(const FString& Text)
{
	TArray<FString> Out;
	FString Cur;
	const FString Lw = Text.ToLower();
	for (int32 Ci = 0; Ci < Lw.Len(); ++Ci)
	{
		const TCHAR Ch = Lw[Ci];
		if (Ch >= TCHAR('a') && Ch <= TCHAR('z')) Cur.AppendChar(Ch);
		else if (!Cur.IsEmpty()) { Out.Add(Cur); Cur.Reset(); }
	}
	if (!Cur.IsEmpty()) Out.Add(Cur);
	return Out;
}

/** a contract's words' type by keywords (the stage's table comes first): an element's word, then a blunt, a piercing or a cutting one.
 *  Whole words only ("ice" is not in "slice", "cut" not in "execute", "fall" not in "fallen"): each keyword's forms are listed
 *  ('|' between them, no prefix match), a form of several words matching the same words in a row; 979's WORD_TYPES is the same table */
static ERDDamageType RDL29nWordsType(const FString& Words)
{
	struct FRDL29nKw { const TCHAR* Forms; ERDDamageType Type; };
	static const FRDL29nKw Keys[] = {
		{ TEXT("fire|fires"), ERDDamageType::Fire }, { TEXT("flame|flames"), ERDDamageType::Fire },
		{ TEXT("burn|burns|burned|burnt|burning"), ERDDamageType::Fire },
		{ TEXT("frost"), ERDDamageType::Cold }, { TEXT("cold"), ERDDamageType::Cold }, { TEXT("ice"), ERDDamageType::Cold },
		{ TEXT("lightning"), ERDDamageType::Lightning }, { TEXT("storm|storms"), ERDDamageType::Lightning },
		{ TEXT("silver|silvered"), ERDDamageType::Radiant }, { TEXT("holy"), ERDDamageType::Radiant },
		{ TEXT("crack|cracks|cracked|cracking"), ERDDamageType::Blunt }, { TEXT("crush|crushes|crushed|crushing"), ERDDamageType::Blunt },
		{ TEXT("shell|shells"), ERDDamageType::Blunt }, { TEXT("fall|falls"), ERDDamageType::Blunt },
		{ TEXT("spear|spears"), ERDDamageType::Pierce }, { TEXT("stab|stabs|stabbed|stabbing"), ERDDamageType::Pierce },
		{ TEXT("thrust|thrusts|thrusting"), ERDDamageType::Pierce }, { TEXT("pierce|pierces|pierced|piercing"), ERDDamageType::Pierce },
		{ TEXT("arrow|arrows"), ERDDamageType::Pierce }, { TEXT("belly|bellies"), ERDDamageType::Pierce },
		{ TEXT("cut|cuts|cutting"), ERDDamageType::Slash }, { TEXT("slash|slashes|slashed|slashing"), ERDDamageType::Slash },
		{ TEXT("blade|blades"), ERDDamageType::Slash }, { TEXT("joint|joints"), ERDDamageType::Slash }, { TEXT("neck|necks"), ERDDamageType::Slash } };
	const TArray<FString> Ws = RDL29nSplitWords(Words);
	for (const FRDL29nKw& K : Keys)
	{
		TArray<FString> Forms;
		FString(K.Forms).ParseIntoArray(Forms, TEXT("|"));
		for (const FString& Form : Forms)
		{
			const TArray<FString> Fw = RDL29nSplitWords(Form);
			if (Fw.Num() == 0) continue;
			for (int32 Wi = 0; Wi + Fw.Num() <= Ws.Num(); ++Wi)
			{
				bool bAll = true;
				for (int32 Fi = 0; Fi < Fw.Num() && bAll; ++Fi) bAll = Ws[Wi + Fi] == Fw[Fi];
				if (bAll) return K.Type;
			}
		}
	}
	return ERDDamageType::None;
}

// ================================================================================================ the armour's table
FVector ARDDungeonGenerator::ArmourResistAt29(FName InKind, int32 InGameTier) const
{
	const FRDArmourResist29* Ar = ArmourResist29.FindByPredicate([InKind](const FRDArmourResist29& E) { return E.Kind == InKind; });
	if (!Ar) return FVector::ZeroVector;
	const float Along = FMath::Pow(RDL29nTierT(InGameTier), FMath::Max(Ar->Curve, 0.05f));
	return FVector(FMath::Lerp(Ar->Slash1, Ar->Slash30, Along), FMath::Lerp(Ar->Pierce1, Ar->Pierce30, Along), FMath::Lerp(Ar->Blunt1, Ar->Blunt30, Along));
}

FName ARDDungeonGenerator::ArmourKindOf29(FName InItem, bool* bMapped) const
{
	if (bMapped) *bMapped = true;
	if (InItem.IsNone()) return NAME_None;
	if (const FName* Kd = ArmourKinds29.Find(InItem)) return *Kd;
	// (a copy of a set under a quality's word: its set's kind)
	FString Base = InItem.ToString();
	for (int32 Pass = 0; Pass < 2; ++Pass)
		for (const TCHAR* Qw : RDL29nQualities)
			if (Base.StartsWith(Qw))
			{
				Base = Base.Mid(FCString::Strlen(Qw));
				if (const FName* Kd = ArmourKinds29.Find(FName(*Base))) return *Kd;
			}
	if (bMapped) *bMapped = false;
	// (none: by its type, the user's table's words)
	const int32 Ix = FindItem(InItem);
	const FString Ty = Ix >= 0 ? Items[Ix].ArmourType.ToLower() : FString();
	if (Ty.Contains(TEXT("plate")) || Ty.Contains(TEXT("heavy"))) return TEXT("plate");
	if (Ty.Contains(TEXT("partial")) || Ty.Contains(TEXT("medium"))) return TEXT("scale");
	return TEXT("leather");
}

int32 ARDDungeonGenerator::ArmourTierOf29(FName InItem) const
{
	const int32 Ix = FindItem(InItem);
	if (Ix < 0 || Items[Ix].Tiers.Num() == 0) return 1;
	int32 Lo = Items[Ix].Tiers[0];
	for (const int32 Tv : Items[Ix].Tiers) Lo = FMath::Min(Lo, Tv);
	return FMath::Clamp(Lo, 1, RDGameTierMax);
}

float ARDDungeonGenerator::ResistShareOf29(const FRDResist29& InR, int32 InGameTier) const
{
	switch (InR.Rule)
	{
	case ERDResistRule29::Tier:
		return InR.Share * FMath::Lerp(Resist29TierLo, Resist29TierHi, RDL29nTierT(InGameTier));
	case ERDResistRule29::HighTier:
		return InGameTier >= Resist29HighFrom ? InR.Share * FMath::Lerp(Resist29TierLo, Resist29TierHi, RDL29nTierT(InGameTier)) : 0.f;
	default:
		return InR.Share;
	}
}

ERDDamageType ARDDungeonGenerator::ContractWeakType29(const FString& InName, const FString& InWords) const
{
	if (const ERDDamageType* Got = ContractWeakTypes29.Find(InName)) return *Got;
	return RDL29nWordsType(InWords);
}

FString ARDDungeonGenerator::ArmourResistWords29(FName InItem) const
{
	if (!RDResist29On() || ArmourResist29.Num() == 0) return FString();
	const FName Kd = ArmourKindOf29(InItem);
	const int32 Tr = ArmourTierOf29(InItem);
	const FVector Rv = ArmourResistAt29(Kd, Tr);
	if (Rv.IsNearlyZero(1e-3)) return FString();
	const FString KindWord = Kd.ToString().Left(1).ToUpper() + Kd.ToString().Mid(1);
	return FString::Printf(TEXT("  %s, tier %d: of what is left, a slash takes %.0f%% less, a pierce %.0f%%, a blunt blow %.0f%%."),
		*KindWord, Tr, FMath::Min((float)Rv.X, Resist29Cap) * 100.f, FMath::Min((float)Rv.Y, Resist29Cap) * 100.f, FMath::Min((float)Rv.Z, Resist29Cap) * 100.f);
}

void ARDDungeonGenerator::LogResistTable29() const
{
	if (bResistLogged29) return;
	bResistLogged29 = true;
	int32 KindsN = 0, EntriesN = 0;
	for (const FRDMonsterDef& D : Monsters) if (D.Resists29.Num() > 0) { ++KindsN; EntriesN += D.Resists29.Num(); }
	UE_LOG(LogRDList29n, Log, TEXT("RDRESIST29 table: %d armour kinds, %d armour items mapped, %d monster kinds with %d entries, %d contract types; rd.Resist29 %d"),
		ArmourResist29.Num(), ArmourKinds29.Num(), KindsN, EntriesN, ContractWeakTypes29.Num(), RDResist29On() ? 1 : 0);
}

// ================================================================================================ her
float URDCombatComponent::GetFlatShare29() const
{
	return FMath::Clamp(GetArmour() + GetSkinBonus() + GetBlessArmour() + GetResistBuff14() + GetSocketBonus16(TEXT("guard")) + GetCharm16(TEXT("guard")), 0.f, 0.95f);
}

float URDCombatComponent::ArmourResist29(ERDDamageType InType) const
{
	const int32 Pi = RDL29nPhysIndex(InType);
	if (Pi < 0 || !Generator) return 0.f;
	FName KindR = NAME_None; int32 TierR = 1; float HalfR = 1.f;
	if (!Generator->TestArmourKind29.IsNone()) { KindR = Generator->TestArmourKind29; TierR = Generator->TestArmourTier29; }
	else
	{
		if (WornArmour.IsNone()) return 0.f;
		const int32 Ix = Generator->FindItem(WornArmour);
		if (Ix < 0) return 0.f;
		KindR = Generator->ArmourKindOf29(WornArmour); TierR = Generator->ArmourTierOf29(WornArmour);
		// (worn out, its durability at 0: half, as its flat share)
		if (Generator->Items[Ix].Durability > 0.f && GetArmourWear(WornArmour) <= 0.f) HalfR = 0.5f;
	}
	const FVector Rv = Generator->ArmourResistAt29(KindR, TierR);
	return (float)Rv[Pi] * HalfR;
}

void URDCombatComponent::ResistSum29(ERDDamageType InType, float& OutArmour, float& OutPos, float& OutNeg) const
{
	OutArmour = OutPos = OutNeg = 0.f;
	if (InType == ERDDamageType::None || !RDResist29On()) return;
	OutArmour = ArmourResist29(InType);
	if (OutArmour >= 0.f) OutPos += OutArmour; else OutNeg -= OutArmour;
	OutNeg += RDArmourWeak35(Generator, WornArmour, InType);          // (the user's of 2027-01-01: medium and heavy armour carry fire, cold and lightning to her (RDList35d.cpp))
	// (PR 22's potions and PR 23's wards: their terms of this type, while they last)
	const float NowT = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (const FResistTerm29& Tm : ResistTerms29)
		if (Tm.Type == InType && (Tm.Until < 0.f || NowT < Tm.Until))
		{
			if (Tm.Share >= 0.f) OutPos += Tm.Share; else OutNeg -= Tm.Share;
		}
	PotionResist29(InType, OutPos, OutNeg);          // (the list of 2026-12-17, PR 22: the potions drunk, by their names' terms)
	WardResist29(InType, OutPos, OutNeg);          // (the list of 2026-12-17, PR 23: the wards in the weapon in her hands, the armour on her, the spell readied)
}

float URDCombatComponent::ResistMul29(ERDDamageType InType) const
{
	if (InType == ERDDamageType::None || !Generator || !RDResist29On()) return 1.f;
	Generator->LogResistTable29();
	float ArmR = 0.f, PosR = 0.f, NegR = 0.f;
	ResistSum29(InType, ArmR, PosR, NegR);
	if (PosR == 0.f && NegR == 0.f) return 1.f;
	return RDResistMul29(PosR, NegR, Generator->Resist29Cap, Generator->Resist29HerWeakCap);
}

void URDCombatComponent::AddResistTerm29(ERDDamageType InType, float InShare, float Seconds, FName InSource)
{
	const float NowT = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	ResistTerms29.RemoveAll([NowT](const FResistTerm29& Tm) { return Tm.Until >= 0.f && NowT >= Tm.Until; });
	if (InType == ERDDamageType::None || InShare == 0.f) return;
	FResistTerm29 Nt; Nt.Type = InType; Nt.Share = InShare; Nt.Until = Seconds > 0.f ? NowT + Seconds : -1.f; Nt.Source = InSource;
	ResistTerms29.Add(Nt);
}

void URDCombatComponent::ClearResistTerms29(FName InSource)
{
	if (InSource.IsNone()) ResistTerms29.Reset();
	else ResistTerms29.RemoveAll([InSource](const FResistTerm29& Tm) { return Tm.Source == InSource; });
}

// ================================================================================================ a monster
void ARDMonster::SetupResist29(const FRDMonsterDef& Def)
{
	Resists29 = Def.Resists29;
	HerHitTypes29 = 0; WeakType29 = ERDDamageType::None; LastResistMul29 = 1.f;
}

int32 ARDMonster::ResistTier29() const
{
	const ARDDungeonGenerator* Gn = Section ? Section->Generator.Get() : nullptr;
	return FMath::Clamp(Gn ? Gn->GlobalTier(Tier) : Tier, 1, RDGameTierMax);
}

void ARDMonster::ResistSum29(ERDDamageType InType, float& OutPos, float& OutNeg) const
{
	OutPos = OutNeg = 0.f;
	const ARDDungeonGenerator* Gn = Section ? Section->Generator.Get() : nullptr;
	if (InType == ERDDamageType::None || !Gn || !RDResist29On()) return;
	const int32 Gt = ResistTier29();
	for (const FRDResist29& Re : Resists29)
		if (Re.Type == InType)
		{
			const float Sh = Gn->ResistShareOf29(Re, Gt);
			if (Sh >= 0.f) OutPos += Sh; else OutNeg -= Sh;
		}
}

float ARDMonster::ResistMul29(ERDDamageType InType) const
{
	const ARDDungeonGenerator* Gn = Section ? Section->Generator.Get() : nullptr;
	if (InType == ERDDamageType::None || !Gn || !RDResist29On() || Resists29.Num() == 0) return 1.f;
	Gn->LogResistTable29();
	float PosR = 0.f, NegR = 0.f;
	ResistSum29(InType, PosR, NegR);
	if (PosR == 0.f && NegR == 0.f) return 1.f;
	return RDResistMul29(PosR, NegR, Gn->Resist29Cap, Gn->Resist29WeakCap);
}

bool ARDMonster::ContractWeakHits29(ERDDamageType InType) const
{
	if (!RDResist29On() || !RDTypes29On() || WeakType29 == ERDDamageType::None) return true;
	return InType == WeakType29;
}

FString ARDMonster::ResistMarks29() const
{
	if (HerHitTypes29 == 0 || !RDResist29On()) return FString();
	FString Out;
	for (int32 Ti = 1; Ti < RDDamageTypeCount; ++Ti)
	{
		if (!(HerHitTypes29 & (1u << (uint32)Ti))) continue;
		const ERDDamageType Ty = (ERDDamageType)Ti;
		float Mul = ResistMul29(Ty);
		if (WeakShare15 > 0.f && WeakType29 == Ty && RDTypes29On()) Mul *= 1.f + WeakShare15;          // (a contract's known weakness)
		const int32 Pc = FMath::RoundToInt((1.f - Mul) * 100.f);
		if (Pc > 0) Out += FString::Printf(TEXT("  RESISTS %s %d%%"), *FString(RDDamageTypeName(Ty)).ToUpper(), Pc);
		else if (Pc < 0) Out += FString::Printf(TEXT("  WEAK TO %s %d%%"), *FString(RDDamageTypeName(Ty)).ToUpper(), -Pc);
	}
	return Out;
}

// ================================================================================================ tests
FVector ARDDungeonGenerator::GetArmourResist29(FName InKind, int32 InGameTier) const
{
	return ArmourResistAt29(InKind, InGameTier);
}

FString ARDDungeonGenerator::GetArmourResistLine29(FName InItem) const
{
	bool bMap = false;
	const FName Kd = ArmourKindOf29(InItem, &bMap);
	const int32 Tr = ArmourTierOf29(InItem);
	const FVector Rv = ArmourResistAt29(Kd, Tr);
	return FString::Printf(TEXT("%s|%s|%d|%.4f|%.4f|%.4f|%d"), *InItem.ToString(), *Kd.ToString(), Tr, Rv.X, Rv.Y, Rv.Z, bMap ? 1 : 0);
}

void ARDDungeonGenerator::SetTestArmour29(FName InKind, int32 InGameTier)
{
	TestArmourKind29 = InKind; TestArmourTier29 = FMath::Clamp(InGameTier, 1, RDGameTierMax);
	UE_LOG(LogRDList29n, Log, TEXT("RDRESIST29 test armour %s at tier %d"), *InKind.ToString(), TestArmourTier29);
}

float ARDDungeonGenerator::GetHerResist29(ERDDamageType InType) const
{
	return PlayerCombat ? 1.f - PlayerCombat->ResistMul29(InType) : 0.f;
}

FString ARDDungeonGenerator::GetHerResistLine29(ERDDamageType InType) const
{
	if (!PlayerCombat) return FString();
	float ArmR = 0.f, PosR = 0.f, NegR = 0.f;
	PlayerCombat->ResistSum29(InType, ArmR, PosR, NegR);
	const FName Wa = PlayerCombat->GetWornArmour();
	const FName Kd = TestArmourKind29.IsNone() ? ArmourKindOf29(Wa) : TestArmourKind29;
	const int32 Tr = TestArmourKind29.IsNone() ? ArmourTierOf29(Wa) : TestArmourTier29;
	return FString::Printf(TEXT("%s|%.4f|%.4f|%.4f|%.4f|%.4f|%s|%s|%d"), RDDamageTypeName(InType), ArmR, PosR, NegR, PlayerCombat->ResistMul29(InType),
		PlayerCombat->GetFlatShare29(), *Wa.ToString(), *Kd.ToString(), Tr);
}

void ARDDungeonGenerator::TestAddResist29(ERDDamageType InType, float InShare, float Seconds)
{
	if (PlayerCombat) PlayerCombat->AddResistTerm29(InType, InShare, Seconds, TEXT("test"));
}

void ARDDungeonGenerator::TestClearResist29()
{
	if (PlayerCombat) PlayerCombat->ClearResistTerms29(TEXT("test"));
	TestArmourKind29 = NAME_None; TestArmourTier29 = 1;
}

float ARDDungeonGenerator::GetMonsterResist29(ARDMonster* Mon, ERDDamageType InType) const
{
	return IsValid(Mon) ? 1.f - Mon->ResistMul29(InType) : 0.f;
}

FString ARDDungeonGenerator::GetMonsterResistLine29(ARDMonster* Mon) const
{
	if (!IsValid(Mon)) return FString();
	FString Ent;
	for (int32 Ti = 1; Ti < RDDamageTypeCount; ++Ti)
	{
		float PosR = 0.f, NegR = 0.f;
		Mon->ResistSum29((ERDDamageType)Ti, PosR, NegR);
		if (PosR == 0.f && NegR == 0.f) continue;
		if (!Ent.IsEmpty()) Ent += TEXT(",");
		Ent += FString::Printf(TEXT("%s:%.4f:%.4f"), RDDamageTypeName((ERDDamageType)Ti), PosR, NegR);
	}
	return FString::Printf(TEXT("%d|%s|%s"), Mon->ResistTier29(), *Mon->ResistMarks29().TrimStartAndEnd(), *Ent);
}

TArray<FString> ARDDungeonGenerator::GetResist29Table(int32 InGameTier) const
{
	TArray<FString> Out;
	for (const FRDArmourResist29& Ar : ArmourResist29)
	{
		const FVector Rv = ArmourResistAt29(Ar.Kind, InGameTier);
		Out.Add(FString::Printf(TEXT("armour|%s|%.4f|%.4f|%.4f"), *Ar.Kind.ToString(), Rv.X, Rv.Y, Rv.Z));
	}
	for (const FRDItemDef& It : Items)
		if (It.Kind == ERDItemKind::Armour)
		{
			bool bMap = false;
			const FName Kd = ArmourKindOf29(It.Name, &bMap);
			Out.Add(FString::Printf(TEXT("item|%s|%s|%d|%d"), *It.Name.ToString(), *Kd.ToString(), ArmourTierOf29(It.Name), bMap ? 1 : 0));
		}
	for (const FRDMonsterDef& D : Monsters)
		for (int32 Ti = 1; Ti < RDDamageTypeCount; ++Ti)
		{
			float PosR = 0.f, NegR = 0.f; bool bAny = false;
			for (const FRDResist29& Re : D.Resists29)
				if (Re.Type == (ERDDamageType)Ti)
				{
					bAny = true;
					const float Sh = ResistShareOf29(Re, InGameTier);
					if (Sh >= 0.f) PosR += Sh; else NegR -= Sh;
				}
			if (bAny) Out.Add(FString::Printf(TEXT("monster|%s|%s|%.4f|%.4f"), *D.Name.ToString(), RDDamageTypeName((ERDDamageType)Ti), PosR, NegR));
		}
	return Out;
}

void ARDDungeonGenerator::TestContractWeak29(ARDMonster* Mon, float InShare, ERDDamageType InType)
{
	if (!IsValid(Mon)) return;
	Mon->WeakShare15 = FMath::Max(InShare, 0.f); Mon->WeakType29 = InType;
}

TArray<FString> ARDDungeonGenerator::GetContractWeak29() const
{
	ParseContracts15();
	TArray<FString> Out;
	for (const FContractKind15& K : ContractKinds15)
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%s"), *K.Name, *K.Kind.ToString(), *K.Weak, RDDamageTypeName(K.WeakType29)));
	return Out;
}
