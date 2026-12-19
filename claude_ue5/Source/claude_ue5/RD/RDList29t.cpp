// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 23: resistance enhancements, the wards.
//
// Six families (979 wards, SourceArt/list29/wards29.json), three of each slot as the potions' (RDList29s.cpp):
//   - runes (Wards29Families 0..2: the Ward Rune of one type, the Twin Rune of two, the Volatile Rune of one raised by Wards29VolatileRaise
//     and a vulnerability to its opposite), made at the anvil, set into a weapon or a set of armour: a slot of its own beside the socket
//     stone (the plan's review, 18: the sockets are left as they are; GearWards29, gear item or weapon name -> the rolled ward);
//   - glyphs (3..5: the Ward Glyph, the Twin Glyph, the Volatile Glyph), made at the librarian's table where the map has tables (else at
//     the anvil), bound to a learned spell (SpellWards29, the spell's name -> the rolled ward); the spell readied is the one in her hands,
//     else the one cast alongside the weapon drawn (WardReadySpell29: the Warlock's fire).
// A ward's roll is in its name as a potion's ("Ward Rune#fire+9", "Volatile Glyph#cold+20,fire-12"): ParsePotion29 and FormatPotion29
// read and write it, FindItem takes the part before '#' (FindWardBase29), the HUD shows it (ItemShown29) with the badges of its other types.
// Its shares are a little lower than a potion's at the same tier (it lasts): Wards29Lo1..Hi30, straight between tier 1 and 30, none over
// Wards29Cap. The terrain's types, the anywhere types and the opposites are the potions' tables (Potions29Terrain, Potions29Anywhere,
// Potions29Opposite); the volatile herbs are the potions' too (Potions29Components' "volatile").
// One ward a piece: a second is refused with a message until the first is taken out (U, L3 on the pad, on the piece's line in the
// inventory: TakeWardOutOfLine29); a piece sold, broken down or broken gives its ward back, as a socket's stone.
// While active it counts (WardResist29, in ResistSum29 beside the potions'): a rune while its weapon is in her hands or its armour on her,
// a glyph while its spell is the one in her hands (readied); capped at 75 % a type with every other term, a vulnerability after the cap
// (the review, 17: RDResistMul29).
// Where they come from (rd.Wards29 1), only in the wilds:
//   - a wild chest (OpenWildBox): on a stream of its own by its key, a find by Wards29BoxChance (a finished ward Wards29BoxWard of the
//     time, a glyph Wards29SpellShare of those; else a rune blank Wards29BlankShare of the time, else an essence) and a family's recipe
//     by Wards29RecipeChance;
//   - a resource spot (a point of interest): an essence by Wards29HerbChance, on a stream of its own by its id;
//   - a ward found takes its first type from the biome's terrain types where it has any, its others from those and the anywhere types;
//     an essence is of the biome's own type by Wards29BiomeBias, else of an anywhere type;
//   - every ward, blank, essence and recipe item is out of every draw of the dungeons and towns (CaveItemAllowed16, RecipeOfTier14),
//     whatever the switch.
// The gear and spell wards are carried between the levels and saved (FRDCarry::GearWards29, SpellWards29: empty in an older save, which
// loads).
// rd.Wards29 0: no ward, blank, essence or recipe drawn anywhere, the families' recipes refused, none set, the wards set counting
// nothing: the game as before.
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29t, Log, All);

static TAutoConsoleVariable<int32> CVarRDWards29(TEXT("rd.Wards29"), 1,
	TEXT("The list of 2026-12-17, PR 23: the wards (1: runes and glyphs, their blanks, essences and recipes found in the wilds' chests and ")
	TEXT("resource spots, made at the anvil and the librarian's table, set into a weapon, a set of armour or a learned spell, counting while ")
	TEXT("it is in use; 0: none drawn anywhere, their recipes refused, none set, those set counting nothing, as before)"));

bool ARDDungeonGenerator::Wards29On() { return CVarRDWards29.GetValueOnGameThread() != 0; }

/** a type's word in a ward's name ("fire") */
static FString RDL29tWord(ERDDamageType T) { return FString(RDDamageTypeName(T)).ToLower(); }

/** every type but None */
static TArray<ERDDamageType> RDL29tAll()
{
	TArray<ERDDamageType> Res;
	for (int32 I = 1; I < RDDamageTypeCount; ++I) Res.Add((ERDDamageType)I);
	return Res;
}

/** a share as a signed whole percent ("+12", "-5") */
static FString RDL29tSigned(float S)
{
	const int32 P = FMath::RoundToInt(S * 100.f);
	return FString::Printf(TEXT("%s%d"), P < 0 ? TEXT("-") : TEXT("+"), FMath::Abs(P));
}

/** a share rounded to a whole percent */
static float RDL29tPct(float S) { return FMath::RoundToFloat(S * 100.f) / 100.f; }

/** a share's whole percent in [Lo, Hi] */
static float RDL29tShare(float Lo, float Hi, FRandomStream& R)
{
	const int32 A = FMath::CeilToInt(Lo * 100.f - 1e-3f), B = FMath::Max(A, FMath::FloorToInt(Hi * 100.f + 1e-3f));
	return R.RandRange(A, B) / 100.f;
}

/** a ward's terms in words: "Fire +9%, Cold -5%" */
static FString RDL29tTermsShown(const TArray<ARDDungeonGenerator::FPotionTerm29>& Terms)
{
	TArray<FString> Ws;
	for (const ARDDungeonGenerator::FPotionTerm29& Tm : Terms) Ws.Add(FString::Printf(TEXT("%s %s%%"), RDDamageTypeName(Tm.Type), *RDL29tSigned(Tm.Share)));
	return FString::Join(Ws, TEXT(", "));
}

// ================================================================================================ names
int32 ARDDungeonGenerator::FindWardBase29(FName InItem) const
{
	if (Wards29Families.Num() == 0 || InItem.IsNone()) return -1;
	const FString Sv = InItem.ToString();
	int32 Hash = INDEX_NONE;
	if (!Sv.FindChar(TEXT('#'), Hash) || Hash <= 0) return -1;
	const FName BaseN(*Sv.Left(Hash));
	if (!Wards29Families.Contains(BaseN)) return -1;
	for (int32 I = 0; I < Items.Num(); ++I) if (Items[I].Name == BaseN) return I;
	return -1;
}

int32 ARDDungeonGenerator::WardFamily29(FName InItem) const
{
	if (Wards29Families.Num() == 0 || InItem.IsNone()) return -1;
	const int32 Direct = Wards29Families.IndexOfByKey(InItem);
	if (Direct != INDEX_NONE) return Direct;
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(InItem, BaseS, Terms);
	return Wards29Families.IndexOfByKey(FName(*BaseS));
}

bool ARDDungeonGenerator::IsWardThing29(FName InItem) const
{
	if (InItem.IsNone() || (Wards29Families.Num() == 0 && Wards29Essences.Num() == 0)) return false;
	if (IsWardDef29(InItem)) return true;
	return WardFamily29(InItem) >= 0;
}

// ================================================================================================ the tables and rolls
void ARDDungeonGenerator::WardRange29(int32 InGameTier, float& OutLo, float& OutHi) const
{
	const float Tt = FMath::Clamp((float)(FMath::Clamp(InGameTier, 1, RDGameTierMax) - 1) / (float)FMath::Max(RDGameTierMax - 1, 1), 0.f, 1.f);
	OutLo = FMath::Lerp(Wards29Lo1, Wards29Lo30, Tt);
	OutHi = FMath::Max(FMath::Lerp(Wards29Hi1, Wards29Hi30, Tt), OutLo);
}

FName ARDDungeonGenerator::WardEssenceOf29(ERDDamageType T) const
{
	for (const TPair<FName, FString>& Es : Wards29Essences)
		if (RDDamageTypeParse(Es.Value) == T && FindItem(Es.Key) >= 0) return Es.Key;
	return NAME_None;
}

FString ARDDungeonGenerator::RollWard29(int32 InFamily, int32 InGameTier, const TArray<ERDDamageType>& InFirst, const TArray<ERDDamageType>& InOthers, FRandomStream& R) const
{
	if (!Wards29Families.IsValidIndex(InFamily)) return FString();
	const int32 Kind = InFamily % 3;          // (0 one type, 1 two, 2 volatile: the runes 0..2 and the glyphs 3..5 alike)
	float Lo = 0.f, Hi = 0.f; WardRange29(InGameTier, Lo, Hi);
	const TArray<ERDDamageType> All = RDL29tAll();
	const TArray<ERDDamageType>& FirstPool = InFirst.Num() > 0 ? InFirst : All;
	TArray<FPotionTerm29> Terms;
	FPotionTerm29 T0; T0.Type = FirstPool[R.RandRange(0, FirstPool.Num() - 1)]; T0.Share = RDL29tShare(Lo, Hi, R);
	Terms.Add(T0);
	if (Kind == 1)
	{
		TArray<ERDDamageType> Pool2 = InOthers.Num() > 0 ? InOthers : All;
		Pool2.Remove(T0.Type);
		if (Pool2.Num() == 0) { Pool2 = All; Pool2.Remove(T0.Type); }
		FPotionTerm29 T1; T1.Type = Pool2[R.RandRange(0, Pool2.Num() - 1)]; T1.Share = RDL29tShare(Lo, Hi, R);
		Terms.Add(T1);
	}
	else if (Kind == 2)
	{
		Terms[0].Share = FMath::Min(RDL29tPct(Terms[0].Share * Wards29VolatileRaise), Wards29Cap);
		FPotionTerm29 Tv; Tv.Type = PotionOpposite29(T0.Type); Tv.Share = -RDL29tShare(Lo, Hi, R);
		Terms.Add(Tv);
	}
	for (FPotionTerm29& Tm : Terms) Tm.Share = FMath::Clamp(Tm.Share, -Wards29Cap, Wards29Cap);
	return FormatPotion29(Wards29Families[InFamily].ToString(), Terms);
}

FName ARDDungeonGenerator::RollWardFind29(const FString& InBiome, int32 InGameTier, bool bInHerb, FRandomStream& R) const
{
	const TArray<ERDDamageType> Own = PotionTerrain29(InBiome), Anyw = PotionAnywhere29();
	TArray<ERDDamageType> Others = Own; for (const ERDDamageType T : Anyw) Others.AddUnique(T);
	// (every draw made whatever comes of the ones before it: a find is the same for its key whatever the tables hold)
	const float Uw = R.FRand(), Uf = R.FRand(), Us = R.FRand(), Ub = R.FRand(), Uc = R.FRand();
	const int32 Pick = R.RandRange(0, 1 << 20);
	if (!bInHerb && Uw < Wards29BoxWard && Wards29Families.Num() > 0)
	{
		const FVector Fw(FMath::Max(Wards29FamilyWeights.X, 0.0), FMath::Max(Wards29FamilyWeights.Y, 0.0), FMath::Max(Wards29FamilyWeights.Z, 0.0));
		const double Sw = FMath::Max(Fw.X + Fw.Y + Fw.Z, 1e-6);
		const double U = Uf * Sw;
		const int32 Kind = U < Fw.X ? 0 : U < Fw.X + Fw.Y ? 1 : 2;
		const int32 Slot = Us < Wards29SpellShare && Wards29Families.Num() >= 6 ? 3 : 0;
		const int32 Fam = FMath::Min(Slot + Kind, Wards29Families.Num() - 1);
		return FName(*RollWard29(Fam, InGameTier, Own.Num() > 0 ? Own : Others, Others, R));
	}
	if (!bInHerb && Ub < Wards29BlankShare && !Wards29Blank.IsNone() && FindItem(Wards29Blank) >= 0) return Wards29Blank;
	// (an essence: the biome's own type's, else an anywhere type's)
	if (Own.Num() > 0 && Uc < Wards29BiomeBias)
		if (const FName E = WardEssenceOf29(Own[Pick % Own.Num()]); !E.IsNone()) return E;
	return Anyw.Num() > 0 ? WardEssenceOf29(Anyw[Pick % Anyw.Num()]) : NAME_None;
}

void ARDDungeonGenerator::AddWardFinds29(const FVector& At, int64 Key, TArray<FName>& Got) const
{
	if (!Wards29On() || Wards29Families.Num() == 0 || !IsWildReady()) return;
	FRandomStream R((int32)HashCombine(GetTypeHash(Key), 0x2932u ^ (uint32)Wild->Seed));
	const double Xm = At.X / 100.0, Ym = At.Y / 100.0;
	const FString Bn = Wild->BiomeName(Wild->BiomeAt(Xm, Ym));
	const int32 Gt = FMath::Clamp(Wild->TierAt(Xm, Ym), 1, RDGameTierMax);
	const float Uf = R.FRand(), Ur = R.FRand();
	const int32 Rp = R.RandRange(0, 1 << 20);
	if (Uf < Wards29BoxChance)
		if (const FName F = RollWardFind29(Bn, Gt, false, R); !F.IsNone() && FindItem(F) >= 0) Got.Add(F);
	if (Ur < Wards29RecipeChance && Wards29Recipes.Num() > 0)
		if (const FName Rc = Wards29Recipes[Rp % Wards29Recipes.Num()]; FindItem(Rc) >= 0) Got.Add(Rc);
}

void ARDDungeonGenerator::AddWardHerb29(const FRDWildPlace& P, TArray<FName>& Got) const
{
	if (!Wards29On() || Wards29Essences.Num() == 0 || !IsWildReady()) return;
	FRandomStream R((int32)HashCombine(GetTypeHash(P.Id), 0x2933u ^ (uint32)Wild->Seed));
	if (R.FRand() >= Wards29HerbChance) return;
	if (const FName F = RollWardFind29(Wild->BiomeName(P.Biome), FMath::Clamp(P.Tier, 1, RDGameTierMax), true, R); !F.IsNone() && FindItem(F) >= 0) Got.Add(F);
}

// ================================================================================================ made at the anvil and the librarian's table
FName ARDDungeonGenerator::MakeWardName29(const FRDRecipe& Rc, const TMap<FName, int32>& Take) const
{
	const int32 Fam = Wards29Families.IndexOfByKey(Rc.Item);
	if (Fam == INDEX_NONE) return Rc.Item;
	const int32 Gt = BrewTier29();
	float Lo = 0.f, Hi = 0.f; WardRange29(Gt, Lo, Hi);
	FRandomStream R((int32)HashCombine(FPlatformTime::Cycles(), HashCombine(GetTypeHash(Rc.Item) ^ 0x2934u, (uint32)(PlayerCombat ? PlayerCombat->ItemsCrafted : 0))));
	// (the essences' types, one an essence taken; a volatile herb (the potions') marks the ward)
	TArray<ERDDamageType> Ts; bool bVol = Fam % 3 == 2;
	for (const TPair<FName, int32>& Tk : Take)
	{
		if (const FString* Pv = Potions29Components.Find(Tk.Key); Pv && Pv->Equals(TEXT("volatile"), ESearchCase::IgnoreCase)) { bVol = true; continue; }
		const FString* Ty = Wards29Essences.Find(Tk.Key);
		if (!Ty) continue;
		const ERDDamageType T = RDDamageTypeParse(*Ty);
		if (T != ERDDamageType::None) for (int32 K = 0; K < Tk.Value; ++K) Ts.Add(T);
	}
	if (Ts.Num() == 0)
	{
		UE_LOG(LogRDList29t, Warning, TEXT("RDWARD29 make %s: no essence taken; rolled as found"), *Rc.Item.ToString());
		return FName(*RollWard29(Fam, Gt, TArray<ERDDamageType>(), TArray<ERDDamageType>(), R));
	}
	TArray<FPotionTerm29> Terms;
	for (const ERDDamageType T : Ts)
	{
		const float S = RDL29tShare(Lo, Hi, R);
		// (PR #303's review: two essences of one type make one term, the better of the two rolls, inside the tier's range: a stronger term
		// went past it (a "Twin Rune#fire+82" at tier 30 against 30 to 60 %); a Twin's parts are two types (PlanCraft))
		if (FPotionTerm29* Same = Terms.FindByPredicate([T](const FPotionTerm29& X) { return X.Type == T; }))
			Same->Share = FMath::Max(Same->Share, S);
		else { FPotionTerm29 Tm; Tm.Type = T; Tm.Share = S; Terms.Add(Tm); }
	}
	if (bVol)
	{
		for (FPotionTerm29& Tm : Terms) Tm.Share = FMath::Min(RDL29tPct(Tm.Share * Wards29VolatileRaise), Wards29Cap);
		const ERDDamageType Op = PotionOpposite29(Terms[0].Type);
		if (!Terms.ContainsByPredicate([Op](const FPotionTerm29& X) { return X.Type == Op; }))
		{
			FPotionTerm29 Tv; Tv.Type = Op; Tv.Share = -RDL29tShare(Lo, Hi, R); Terms.Add(Tv);
		}
	}
	const FString Made = FormatPotion29(Rc.Item.ToString(), Terms);
	UE_LOG(LogRDList29t, Log, TEXT("RDWARD29 make %s at tier %d -> %s"), *Rc.Item.ToString(), Gt, *Made);
	return FName(*Made);
}

FString ARDDungeonGenerator::WardRefusal29(FName InItem) const
{
	if (!Wards29Families.Contains(InItem)) return FString();
	if (!Wards29On()) return FString::Printf(TEXT("The %s is not made (rd.Wards29 0)"), *InItem.ToString().ToLower());
	return FString();
}

// ================================================================================================ words and pictures
FString ARDDungeonGenerator::WardWords29(FName InItem) const
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(InItem, BaseS, Terms);
	const int32 Bi = FindItem(FName(*BaseS));
	const FString Looks = Bi >= 0 ? Items[Bi].Looks : FString();
	const bool bSpell = WardFamily29(InItem) >= 3;
	if (Terms.Num() == 0) return Looks;
	TArray<FString> Less, More;
	for (const FPotionTerm29& Tm : Terms)
		(Tm.Share >= 0.f ? Less : More).Add(FString::Printf(TEXT("%s %.0f%%"), *RDL29tWord(Tm.Type), FMath::Abs(Tm.Share) * 100.f));
	FString S = bSpell ? FString(TEXT("Use it to bind it to the spell in your hands: while that spell is readied,"))
	                   : FString(TEXT("Use it to set it into the weapon in your hands (or, if that holds a ward, the armour you wear): while that weapon is in your hands or that armour on you,"));
	if (Less.Num() > 0) S += FString::Printf(TEXT(" blows on you of %s less"), *FString::Join(Less, TEXT(", ")));
	if (More.Num() > 0) S += FString::Printf(TEXT("%s of %s more"), Less.Num() > 0 ? TEXT(";") : TEXT(" blows on you"), *FString::Join(More, TEXT(", ")));
	S += FString::Printf(TEXT(". One ward a piece. Resistances add with your armour's and every other, up to %.0f%% a type."), Resist29Cap * 100.f);
	return Looks.IsEmpty() ? S : Looks + TEXT(".  ") + S;
}

FName ARDDungeonGenerator::WardIcon29(FName InItem) const
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	if (!ParsePotion29(InItem, BaseS, Terms)) return NAME_None;
	return FName(*(TEXT("ward29_") + RDL29tWord(Terms[0].Type)));
}

// ================================================================================================ her
FName URDCombatComponent::WardSpellOf29(int32 Index) const
{
	if (!Generator || !Generator->Weapons.IsValidIndex(Index)) return NAME_None;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	if (!W.bSpell || W.bScroll) return NAME_None;
	if (Generator->Spells.IsValidIndex(W.SpellIndex)) return Generator->Spells[W.SpellIndex].Name;
	// (a spell weapon of no table entry: its own name; a bolt weapon (a bow) is gear)
	return W.BoltMesh ? NAME_None : W.Name;
}

FName URDCombatComponent::WardGearOf29(int32 Index) const
{
	if (!WardSpellOf29(Index).IsNone()) return NAME_None;
	return WeaponGear16(Index);
}

FName URDCombatComponent::WardReadySpell29() const
{
	// (a spell cast alongside is readied with whatever weapon is drawn: without it the Warlock could bind no glyph to her fire, nor would
	// one count (h29g: the glyph refused, "take a spell you know in your hands", her fire never in her hands))
	if (const FName Drawn = WardSpellOf29(WeaponIndex); !Drawn.IsNone()) return Drawn;
	return WardSpellOf29(GetAlongsideSpell());
}

bool URDCombatComponent::WardPieceIsHers29(FName InPiece, bool bSpell) const
{
	if (!Generator || InPiece.IsNone()) return false;
	for (int32 I = 0; I < Generator->Weapons.Num(); ++I)
		if ((bSpell ? WardSpellOf29(I) : WardGearOf29(I)) == InPiece) return true;
	if (bSpell) return false;
	const int32 Ix = Generator->FindItem(InPiece);
	return Ix >= 0 && Generator->Items[Ix].Kind == ERDItemKind::Armour && (GetItemCount(InPiece) > 0 || WornArmour == InPiece);
}

bool URDCombatComponent::SetWard29(FName InWard)
{
	if (!Generator || bDead || GetItemCount(InWard) <= 0) return false;
	const int32 Fam = Generator->WardFamily29(InWard);
	if (Fam < 0) return false;
	if (!ARDDungeonGenerator::Wards29On()) { ShowMessage(FString::Printf(TEXT("The %s's marks are dull (rd.Wards29 0)"), *Generator->ItemShown29(InWard.ToString()).ToLower())); return false; }
	if (Fam >= 3)
	{
		const FName Sp = WardReadySpell29();
		if (Sp.IsNone()) { ShowMessage(TEXT("Take a spell you know in your hands to bind the glyph to it")); ++WardsRefused29; return false; }
		return SetWardInto29(InWard, Sp, true);
	}
	const FName Hand = WardGearOf29(WeaponIndex);
	FName Into;
	if (!Hand.IsNone() && !GearWards29.Contains(Hand)) Into = Hand;
	else if (!WornArmour.IsNone() && !GearWards29.Contains(WornArmour)) Into = WornArmour;
	if (Into.IsNone())
	{
		if (Hand.IsNone() && WornArmour.IsNone()) ShowMessage(TEXT("Nothing to set it in: take a weapon in your hands or wear armour"));
		else
		{
			const FName Full = !Hand.IsNone() ? Hand : WornArmour;
			ShowMessage(FString::Printf(TEXT("Your %s holds a ward already: one a piece (U / L3 on its line in the inventory takes it out)"), *Full.ToString().ToLower()));
		}
		++WardsRefused29;
		return false;
	}
	return SetWardInto29(InWard, Into, false);
}

bool URDCombatComponent::SetWardInto29(FName InWard, FName InPiece, bool bSpell)
{
	if (!Generator || bDead || GetItemCount(InWard) <= 0) return false;
	const int32 Fam = Generator->WardFamily29(InWard);
	if (Fam < 0) return false;
	FString BaseS; TArray<ARDDungeonGenerator::FPotionTerm29> Terms;
	const FString Shown = Generator->ItemShown29(InWard.ToString());
	if (!ARDDungeonGenerator::Wards29On()) { ShowMessage(FString::Printf(TEXT("The %s's marks are dull (rd.Wards29 0)"), *Shown.ToLower())); ++WardsRefused29; return false; }
	if (!ARDDungeonGenerator::ParsePotion29(InWard, BaseS, Terms)) { ShowMessage(TEXT("This ward is blank: nothing is cut in it")); ++WardsRefused29; return false; }
	if ((Fam >= 3) != bSpell)
	{
		ShowMessage(bSpell ? TEXT("A rune is set into a weapon or armour: a glyph binds to a spell") : TEXT("A glyph binds to a spell: a rune is set into a weapon or armour"));
		++WardsRefused29; return false;
	}
	if (!WardPieceIsHers29(InPiece, bSpell))
	{
		ShowMessage(FString::Printf(TEXT("You have no %s to set it in"), *InPiece.ToString().ToLower()));
		++WardsRefused29; return false;
	}
	TMap<FName, FName>& Slots = bSpell ? SpellWards29 : GearWards29;
	if (const FName* Old = Slots.Find(InPiece))
	{
		ShowMessage(FString::Printf(TEXT("Your %s holds a ward already (%s): one a piece; take it out first (U / L3 on its line in the inventory)"),
			*InPiece.ToString(), *Generator->ItemShown29(Old->ToString())));
		++WardsRefused29;
		UE_LOG(LogRDList29t, Log, TEXT("RDWARD29 refused %s into %s %s: it holds %s"), *InWard.ToString(), bSpell ? TEXT("spell") : TEXT("gear"), *InPiece.ToString(), *Old->ToString());
		return false;
	}
	RemoveCarried(InWard, 1);
	Slots.Add(InPiece, InWard);
	++WardsSet29;
	ShowMessage(bSpell ? FString::Printf(TEXT("The %s is bound to %s: %s while it is readied"), *BaseS.ToLower(), *InPiece.ToString(), *RDL29tTermsShown(Terms))
	                   : FString::Printf(TEXT("The %s is set into your %s: %s while it is in use"), *BaseS.ToLower(), *InPiece.ToString(), *RDL29tTermsShown(Terms)));
	PlayUiSound(TEXT("Player.Craft"), TEXT("Player.Loot"));
	UE_LOG(LogRDList29t, Log, TEXT("RDWARD29 set %s into %s %s"), *InWard.ToString(), bSpell ? TEXT("spell") : TEXT("gear"), *InPiece.ToString());
	return true;
}

bool URDCombatComponent::TakeWardOut29(FName InPiece, bool bSpell)
{
	if (!Generator || InPiece.IsNone()) return false;
	TMap<FName, FName>& Slots = bSpell ? SpellWards29 : GearWards29;
	const FName* W = Slots.Find(InPiece);
	if (!W) { ShowMessage(FString::Printf(TEXT("Your %s holds no ward"), *InPiece.ToString().ToLower())); return false; }
	const FName Back = *W;
	Slots.Remove(InPiece);
	AddItem(Back, 1);
	ShowMessage(FString::Printf(TEXT("The %s comes out of your %s: back in your pack"), *Generator->ItemShown29(Back.ToString()).ToLower(), *InPiece.ToString()));
	UE_LOG(LogRDList29t, Log, TEXT("RDWARD29 out %s of %s %s"), *Back.ToString(), bSpell ? TEXT("spell") : TEXT("gear"), *InPiece.ToString());
	return true;
}

bool URDCombatComponent::TakeWardOutOfLine29()
{
	if (!Generator) return false;
	const TArray<FString> L = GetInventoryLines();
	if (!L.IsValidIndex(InventoryCursor)) return false;
	TArray<FString> P; L[InventoryCursor].ParseIntoArray(P, TEXT("|"), false);
	if (P.Num() >= 5 && P[0] == TEXT("weapon"))
	{
		const int32 Wi = FCString::Atoi(*P[4]);
		if (const FName Sp = WardSpellOf29(Wi); !Sp.IsNone()) return SpellWards29.Contains(Sp) && TakeWardOut29(Sp, true);
		const FName Gr = WardGearOf29(Wi);
		return !Gr.IsNone() && GearWards29.Contains(Gr) && TakeWardOut29(Gr, false);
	}
	if (P.Num() >= 2 && P[0] == TEXT("armour")) return GearWards29.Contains(FName(*P[1])) && TakeWardOut29(FName(*P[1]), false);
	return false;
}

void URDCombatComponent::ReturnWard29(FName InGear)
{
	const FName* W = InGear.IsNone() ? nullptr : GearWards29.Find(InGear);
	if (!W) return;
	const FName Back = *W;
	GearWards29.Remove(InGear);
	AddItem(Back, 1);
	SetMessage(FString::Printf(TEXT("The %s comes out of the %s: back in your pack"), Generator ? *Generator->ItemShown29(Back.ToString()).ToLower() : *Back.ToString(), *InGear.ToString()));
}

void URDCombatComponent::WardResist29(ERDDamageType InType, float& OutPos, float& OutNeg) const
{
	if (InType == ERDDamageType::None || !Generator || !ARDDungeonGenerator::Wards29On()) return;
	if (GearWards29.Num() == 0 && SpellWards29.Num() == 0) return;
	auto Add = [&](const FName* W)
	{
		if (!W) return;
		FString BaseS; TArray<ARDDungeonGenerator::FPotionTerm29> Terms;
		ARDDungeonGenerator::ParsePotion29(*W, BaseS, Terms);
		for (const ARDDungeonGenerator::FPotionTerm29& Tm : Terms)
			if (Tm.Type == InType) { if (Tm.Share >= 0.f) OutPos += Tm.Share; else OutNeg -= Tm.Share; }
	};
	// (the weapon in her hands, the armour on her, the spell readied (in her hands, or cast alongside): each its own ward)
	const FName Hand = WardGearOf29(WeaponIndex);
	if (!Hand.IsNone()) Add(GearWards29.Find(Hand));
	if (!WornArmour.IsNone() && WornArmour != Hand) Add(GearWards29.Find(WornArmour));
	if (const FName Sp = WardReadySpell29(); !Sp.IsNone()) Add(SpellWards29.Find(Sp));
}

FString URDCombatComponent::WardTag29(FName InPiece, bool bSpell) const
{
	const FName* W = InPiece.IsNone() ? nullptr : (bSpell ? SpellWards29 : GearWards29).Find(InPiece);
	if (!W) return FString();
	FString BaseS; TArray<ARDDungeonGenerator::FPotionTerm29> Terms;
	ARDDungeonGenerator::ParsePotion29(*W, BaseS, Terms);
	TArray<FString> Ws;
	for (const ARDDungeonGenerator::FPotionTerm29& Tm : Terms) Ws.Add(FString::Printf(TEXT("%s %s%%"), *FString(RDDamageTypeName(Tm.Type)).ToUpper(), *RDL29tSigned(Tm.Share)));
	return FString::Printf(TEXT("   WARD %s"), *FString::Join(Ws, TEXT(" ")));
}

FString URDCombatComponent::WardPieceWords29(FName InPiece, bool bSpell) const
{
	if (!Generator || InPiece.IsNone() || Generator->Wards29Families.Num() == 0) return FString();
	if (const FName* W = (bSpell ? SpellWards29 : GearWards29).Find(InPiece))
	{
		FString BaseS; TArray<ARDDungeonGenerator::FPotionTerm29> Terms;
		ARDDungeonGenerator::ParsePotion29(*W, BaseS, Terms);
		return FString::Printf(TEXT("  Its ward: a %s (%s), counting while %s%s. U / L3 takes it out."), *BaseS.ToLower(), *RDL29tTermsShown(Terms),
			bSpell ? TEXT("this spell is readied") : TEXT("it is in use (in your hands, or worn)"), ARDDungeonGenerator::Wards29On() ? TEXT("") : TEXT(" (rd.Wards29 0: counting nothing)"));
	}
	return bSpell ? FString(TEXT("  No glyph bound: a ward glyph (made at a librarian's table) can be bound to it."))
	              : FString(TEXT("  Its ward slot is empty: a ward rune (made at an anvil) can be set in it, beside its socket."));
}

FString URDCombatComponent::WardWeaponWords29(int32 Index) const
{
	if (const FName Sp = WardSpellOf29(Index); !Sp.IsNone()) return WardPieceWords29(Sp, true);
	return WardPieceWords29(WardGearOf29(Index), false);
}

FString URDCombatComponent::WardWeaponTag29(int32 Index) const
{
	if (const FName Sp = WardSpellOf29(Index); !Sp.IsNone()) return WardTag29(Sp, true);
	return WardTag29(WardGearOf29(Index), false);
}

FString URDCombatComponent::WardItemWords29(FName InItem) const
{
	if (!Generator) return FString();
	const int32 Ix = Generator->FindItem(InItem);
	if (Ix < 0 || (Generator->Items[Ix].Kind != ERDItemKind::Armour && Generator->Items[Ix].Kind != ERDItemKind::Weapon)) return FString();
	return WardPieceWords29(InItem, false);
}

// ================================================================================================ tests
TArray<FString> URDCombatComponent::GetWards29() const
{
	TArray<FString> Out;
	const FName Hand = WardGearOf29(WeaponIndex), Sp = WardReadySpell29();
	for (const TPair<FName, FName>& Kv : GearWards29)
		Out.Add(FString::Printf(TEXT("gear|%s|%s|%d"), *Kv.Key.ToString(), *Kv.Value.ToString(), (Kv.Key == Hand || Kv.Key == WornArmour) ? 1 : 0));
	for (const TPair<FName, FName>& Kv : SpellWards29)
		Out.Add(FString::Printf(TEXT("spell|%s|%s|%d"), *Kv.Key.ToString(), *Kv.Value.ToString(), Kv.Key == Sp ? 1 : 0));
	return Out;
}

TArray<FString> URDCombatComponent::GetWardTargets29() const
{
	TArray<FString> Out;
	if (!Generator) return Out;
	for (int32 I = 0; I < Generator->Weapons.Num(); ++I)
	{
		if (const FName Sp = WardSpellOf29(I); !Sp.IsNone()) { Out.Add(FString::Printf(TEXT("spell|%d|%s"), I, *Sp.ToString())); continue; }
		if (const FName Gr = WardGearOf29(I); !Gr.IsNone()) Out.Add(FString::Printf(TEXT("weapon|%d|%s"), I, *Gr.ToString()));
	}
	for (const FName& Nm : CarriedOrder)
	{
		const int32 Ix = Generator->FindItem(Nm);
		if (Ix >= 0 && Generator->Items[Ix].Kind == ERDItemKind::Armour) Out.Add(FString::Printf(TEXT("armour|%s|%d"), *Nm.ToString(), WornArmour == Nm ? 1 : 0));
	}
	return Out;
}

FVector2D URDCombatComponent::GetWardResist29(ERDDamageType InType) const
{
	float Pos = 0.f, Neg = 0.f;
	WardResist29(InType, Pos, Neg);
	return FVector2D(Pos, Neg);
}

void URDCombatComponent::ClearWards29(bool bCarried)
{
	GearWards29.Reset(); SpellWards29.Reset();
	if (!bCarried || !Generator) return;
	TArray<FName> Gone;
	for (const FName& Nm : CarriedOrder) if (Generator->IsWardThing29(Nm)) Gone.Add(Nm);
	for (const FName& Nm : Gone) RemoveCarried(Nm, GetItemCount(Nm));
}

FVector2D ARDDungeonGenerator::GetWardRange29(int32 InGameTier) const
{
	float Lo = 0.f, Hi = 0.f; WardRange29(InGameTier, Lo, Hi);
	return FVector2D(Lo, Hi);
}

FString ARDDungeonGenerator::TestWardOf29(int32 InFamily, const FString& InTerms) const
{
	if (!Wards29Families.IsValidIndex(InFamily)) return FString();
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(FName(*(Wards29Families[InFamily].ToString() + TEXT("#") + InTerms)), BaseS, Terms);
	for (FPotionTerm29& Tm : Terms) Tm.Share = FMath::Clamp(Tm.Share, -Wards29Cap, Wards29Cap);
	return Terms.Num() > 0 ? FormatPotion29(Wards29Families[InFamily].ToString(), Terms) : FString();
}

FString ARDDungeonGenerator::TestWardRoll29(int32 InFamily, int32 InGameTier, const FString& InBiome, int32 Seed) const
{
	FRandomStream R(Seed);
	const TArray<ERDDamageType> Own = PotionTerrain29(InBiome);
	TArray<ERDDamageType> Others;
	if (!InBiome.IsEmpty()) { Others = Own; for (const ERDDamageType T : PotionAnywhere29()) Others.AddUnique(T); }
	return RollWard29(InFamily, InGameTier, Own.Num() > 0 ? Own : Others, Others, R);
}

TArray<FString> ARDDungeonGenerator::TestWardFinds29(const FString& InBiome, double InX, double InY, int32 InGameTier, int32 Seed, int32 N, bool bInHerb) const
{
	TArray<FString> Res;
	FString Bn = InBiome; int32 Gt = InGameTier;
	if (Bn.IsEmpty() && IsWildReady()) Bn = Wild->BiomeName(Wild->BiomeAt(InX, InY));
	if (Gt <= 0) Gt = IsWildReady() ? Wild->TierAt(InX, InY) : GetGameTier();
	Gt = FMath::Clamp(Gt, 1, RDGameTierMax);
	Res.Add(FString::Printf(TEXT("biome|%s|tier|%d"), *Bn, Gt));
	for (int32 K = 0; K < FMath::Clamp(N, 0, 100000); ++K)
	{
		FRandomStream R((int32)HashCombine((uint32)Seed, (uint32)K * 2654435761u));
		const FName F = Wards29On() ? RollWardFind29(Bn, Gt, bInHerb, R) : NAME_None;
		Res.Add(F.IsNone() ? FString(TEXT("-")) : F.ToString());
	}
	return Res;
}

TArray<FString> ARDDungeonGenerator::TestWardRolls29(int32 N, int32 Seed) const
{
	// (rolls of the six families over tiers 1 to 30 from every type: the types and pairs seen, the vulnerabilities, the largest share,
	// those out of their range, and a Ward Rune's shares' least and greatest at tiers 1, 10, 20 and 30)
	FRandomStream R(Seed);
	TSet<int32> TypesSeen, Pairs; int32 Vulns = 0, Bad = 0, Made = 0; float MaxS = 0.f;
	TMap<int32, FVector2D> AtTier;
	TArray<FString> BadL;
	const int32 NF = FMath::Max(Wards29Families.Num(), 1);
	for (int32 K = 0; K < FMath::Clamp(N, 0, 1000000); ++K)
	{
		const int32 Gt = 1 + K % RDGameTierMax, Fam = (K / RDGameTierMax) % NF;
		const FString Nm = RollWard29(Fam, Gt, TArray<ERDDamageType>(), TArray<ERDDamageType>(), R);
		FString BaseS; TArray<FPotionTerm29> Terms;
		if (!ParsePotion29(FName(*Nm), BaseS, Terms)) { ++Bad; continue; }
		++Made;
		float Lo = 0.f, Hi = 0.f; WardRange29(Gt, Lo, Hi);
		const float HiV = FMath::Min(FMath::Max(Hi * Wards29VolatileRaise, Hi), Wards29Cap);
		const int32 Kind = Fam % 3;
		bool bOk = true;
		for (const FPotionTerm29& Tm : Terms)
		{
			TypesSeen.Add((int32)Tm.Type);
			MaxS = FMath::Max(MaxS, FMath::Abs(Tm.Share));
			if (Tm.Share < 0.f) { ++Vulns; bOk &= -Tm.Share >= Lo - 0.0051f && -Tm.Share <= Hi + 0.0051f; continue; }
			bOk &= Tm.Share >= Lo - 0.0051f && Tm.Share <= (Kind == 2 ? HiV : Hi) + 0.0051f && Tm.Share <= Wards29Cap + 1e-4f;
			if (Fam == 0 && (Gt == 1 || Gt == 10 || Gt == 20 || Gt == 30))
			{
				FVector2D& Mm = AtTier.FindOrAdd(Gt, FVector2D(1.0, 0.0));
				Mm.X = FMath::Min(Mm.X, (double)Tm.Share); Mm.Y = FMath::Max(Mm.Y, (double)Tm.Share);
			}
		}
		if (Kind == 1 && Terms.Num() == 2 && Terms[0].Type != Terms[1].Type)
			Pairs.Add(FMath::Min((int32)Terms[0].Type, (int32)Terms[1].Type) * 16 + FMath::Max((int32)Terms[0].Type, (int32)Terms[1].Type));
		if (!bOk) { ++Bad; if (BadL.Num() < 8) BadL.Add(FString::Printf(TEXT("%s@%d"), *Nm, Gt)); }
	}
	TArray<FString> Res;
	Res.Add(FString::Printf(TEXT("made|%d"), Made));
	Res.Add(FString::Printf(TEXT("types|%d"), TypesSeen.Num()));
	Res.Add(FString::Printf(TEXT("pairs|%d"), Pairs.Num()));
	Res.Add(FString::Printf(TEXT("vulns|%d"), Vulns));
	Res.Add(FString::Printf(TEXT("max|%.2f"), MaxS));
	Res.Add(FString::Printf(TEXT("bad|%d|%s"), Bad, *FString::Join(BadL, TEXT(";"))));
	for (const int32 Gt : { 1, 10, 20, 30 })
	{
		float Lo = 0.f, Hi = 0.f; WardRange29(Gt, Lo, Hi);
		const FVector2D* Mm = AtTier.Find(Gt);
		Res.Add(FString::Printf(TEXT("tier|%d|%.2f|%.2f|%.2f|%.2f"), Gt, Mm ? Mm->X : -1.0, Mm ? Mm->Y : -1.0, Lo, Hi));
	}
	return Res;
}

TArray<int32> ARDDungeonGenerator::TestWardDraws29(int32 N, int32 Seed) const
{
	// (the dungeons' and towns' draws: N container picks by LootListOf's rule and weights at game tiers 1 to 30, N recipe draws, the
	// towns' stock, every stall's trades, and every container of the sections standing)
	int32 Allowed = 0;
	for (const FRDItemDef& It : Items) if (IsWardThing29(It.Name) && CaveItemAllowed16(It)) ++Allowed;
	FRandomStream R(Seed);
	int32 LootHit = 0, LootDraws = 0, RecipeHit = 0, RecipeDraws = 0;
	for (int32 K = 0; K < FMath::Clamp(N, 0, 100000); ++K)
	{
		const int32 Gt = 1 + K % RDGameTierMax;
		auto InT = [this, Gt](const FRDItemDef& It) { return (It.Tiers.Num() == 0 || It.Tiers.Contains(Gt)) && It.Kind != ERDItemKind::Recipe && !(bRecipes14 && IsLockedRecipe14(It.Name)) && CaveItemAllowed16(It); };
		float Sum = 0.f;
		for (const FRDItemDef& It : Items) if (InT(It)) Sum += FMath::Max(It.Weight, 0.f);
		if (Sum > 0.f)
		{
			float U = R.FRand() * Sum; const FRDItemDef* Last = nullptr;
			for (const FRDItemDef& It : Items) { if (!InT(It) || It.Weight <= 0.f) continue; Last = &It; U -= It.Weight; if (U < 0.f) break; }
			++LootDraws;
			if (Last && IsWardThing29(Last->Name)) ++LootHit;
		}
		const FName Rc = RecipeOfTier14(Gt, R);
		++RecipeDraws;
		if (IsWardThing29(Rc)) ++RecipeHit;
	}
	int32 StockHit = 0;
	for (const FName& Nm : TownStock()) if (IsWardThing29(Nm)) ++StockHit;
	int32 StallHit = 0;
	for (int32 Tr = 0; Tr < 12; ++Tr)
		for (const FRDItemDef& It : Items) if (StallSells17(Tr, It) && CaveItemAllowed16(It) && IsWardThing29(It.Name)) ++StallHit;
	int32 RealHit = 0, RealN = 0;
	for (const TPair<FIntPoint, TObjectPtr<ARDSection>>& Sp : Sections)
	{
		const ARDSection* S = Sp.Value.Get();
		if (!S) continue;
		for (int32 I = 0; I < S->GetNumContainers() && RealN < 2000; ++I)
			for (const FName& Nm : LootListOf(Sp.Key, I)) { ++RealN; if (IsWardThing29(Nm)) ++RealHit; }
	}
	UE_LOG(LogRDList29t, Log, TEXT("RDWARD29 draws: loot %d / %d, recipes %d / %d, stock %d, stalls %d, allowed %d, containers %d / %d"),
		LootHit, LootDraws, RecipeHit, RecipeDraws, StockHit, StallHit, Allowed, RealHit, RealN);
	return { LootHit, LootDraws, RecipeHit, RecipeDraws, StockHit, StallHit, Allowed, RealHit, RealN };
}

TArray<int32> ARDDungeonGenerator::TestWardBoxes29(int32 N, int32 Seed) const
{
	// (N wild chests' ward finds as OpenWildBox adds them (AddWardFinds29), at the land round her, each by its own key: {finds, wards,
	// blanks, essences, recipes})
	int32 Finds = 0, WardsN = 0, Blanks = 0, Ess = 0, Recs = 0;
	const AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	const FVector At = Her ? Her->GetActorLocation() : FVector::ZeroVector;
	for (int32 K = 0; K < FMath::Clamp(N, 0, 100000); ++K)
	{
		TArray<FName> Got;
		AddWardFinds29(At + FVector((K % 50) * 300.0, (K / 50) * 300.0, 0.0), (int64)HashCombine((uint32)Seed, (uint32)K) | ((int64)0x29 << 40), Got);
		for (const FName& G : Got)
		{
			++Finds;
			if (WardFamily29(G) >= 0) ++WardsN;
			else if (G == Wards29Blank) ++Blanks;
			else if (Wards29Essences.Contains(G)) ++Ess;
			else if (Wards29Recipes.Contains(G)) ++Recs;
		}
	}
	return { Finds, WardsN, Blanks, Ess, Recs };
}
