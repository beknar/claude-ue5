// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 22: resistance potions.
//
// Three families (979 potions, SourceArt/list29/potions29.json): the Ward Draught (one type), the Twin Ward (two) and the Volatile Ward
// (one type raised by Potions29VolatileRaise, and a vulnerability to its opposite). A potion's roll is in its item's name,
// "<family>#<type><+/-share>,..." ("Ward Draught#fire+12", "Volatile Ward#fire+30,cold-15"); the items table holds one item a family and
// FindItem takes the part before '#' (FindPotionBase29), so every reader of an item (its kind, picture, price, carry, save) takes a rolled
// potion unchanged and no save field is new. Shares are whole percents between the range's ends at the game's tier (Potions29Lo1..Lo30,
// Hi1..Hi30, straight between tier 1 and 30), none over Potions29Cap.
// Where they come from (rd.Potions29 1), only in the wilds:
//   - a wild chest (OpenWildBox): on a stream of its own by its key (its other things keep their draws), a find by Potions29BoxChance (a
//     potion Potions29BoxPotion of the time, else a component) and a family's recipe by Potions29RecipeChance;
//   - a herb spot (a resource point of interest): a component by Potions29HerbChance, on a stream of its own by its id;
//   - a potion found takes its first type from the biome's terrain types (Potions29Terrain) where the biome has any, its others from
//     those and the anywhere types; a component is of the biome's own type by Potions29BiomeBias, a volatile of the biome by
//     Potions29VolatileBias, else of an anywhere type;
//   - every potion, component and recipe item is out of every draw of the dungeons and towns (CaveItemAllowed16, RecipeOfTier14), whatever
//     the switch.
// Brewed at the alchemist's table (Craft): the recipes' parts are any components; the potion's types are the components' types, its
// shares rolled at the tier where she brews (BrewTier29); two of one type make one stronger term; a volatile component (sulfur bloom,
// nightshade) makes the Volatile Ward.
// Drunk (UseItem): an effect on her (ERDItemKind::Resist29, the item's name kept: carried between the levels and saved as every effect),
// for Potions29Seconds; the same potion again renews it; its terms count in ResistSum29 with her armour's and every other term, capped at
// 75 % a type by PR 15's one formula.
// rd.Potions29 0: no potion, component or recipe drawn anywhere, the families' recipes refused, the effects on her counting nothing: the
// game as before.
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29s, Log, All);

static TAutoConsoleVariable<int32> CVarRDPotions29(TEXT("rd.Potions29"), 1,
	TEXT("The list of 2026-12-17, PR 22: the resistance potions (1: found in the wilds' chests and herb spots, brewed at the alchemist's ")
	TEXT("table, drunk for their resistances; 0: none drawn anywhere, their recipes refused, the effects on her counting nothing, as before)"));

bool ARDDungeonGenerator::Potions29On() { return CVarRDPotions29.GetValueOnGameThread() != 0; }

/** a type's word in a potion's name ("fire") */
static FString RDL29sWord(ERDDamageType T) { return FString(RDDamageTypeName(T)).ToLower(); }

/** a comma or semicolon list of type names as types (unknown names left out) */
static TArray<ERDDamageType> RDL29sTypes(const FString& S)
{
	TArray<FString> Parts; S.Replace(TEXT(";"), TEXT(",")).ParseIntoArray(Parts, TEXT(","), true);
	TArray<ERDDamageType> Res;
	for (const FString& Pt : Parts) { const ERDDamageType T = RDDamageTypeParse(Pt.TrimStartAndEnd()); if (T != ERDDamageType::None) Res.AddUnique(T); }
	return Res;
}

/** every type but None */
static TArray<ERDDamageType> RDL29sAll()
{
	TArray<ERDDamageType> Res;
	for (int32 I = 1; I < RDDamageTypeCount; ++I) Res.Add((ERDDamageType)I);
	return Res;
}

/** a share as a signed whole percent ("+12", "-5") */
static FString RDL29sSigned(float S)
{
	const int32 P = FMath::RoundToInt(S * 100.f);
	return FString::Printf(TEXT("%s%d"), P < 0 ? TEXT("-") : TEXT("+"), FMath::Abs(P));
}

/** a share as a whole percent, from 0 to 1 */
static float RDL29sPct(float S) { return FMath::RoundToFloat(S * 100.f) / 100.f; }

// ================================================================================================ names
int32 ARDDungeonGenerator::FindPotionBase29(FName InItem) const
{
	if (Potions29Families.Num() == 0 || InItem.IsNone()) return -1;
	const FString Sv = InItem.ToString();
	int32 Hash = INDEX_NONE;
	// (the part before '#'; the quick bar's "#<item>" entries start with it and are not potions)
	if (!Sv.FindChar(TEXT('#'), Hash) || Hash <= 0) return -1;
	const FName BaseN(*Sv.Left(Hash));
	for (int32 I = 0; I < Items.Num(); ++I) if (Items[I].Name == BaseN) return I;
	return -1;
}

bool ARDDungeonGenerator::ParsePotion29(FName InItem, FString& OutBase, TArray<FPotionTerm29>& OutTerms)
{
	OutTerms.Reset();
	const FString Sv = InItem.ToString();
	int32 Hash = INDEX_NONE;
	if (!Sv.FindChar(TEXT('#'), Hash) || Hash <= 0) { OutBase = Sv; return false; }
	OutBase = Sv.Left(Hash);
	TArray<FString> Parts; Sv.Mid(Hash + 1).ParseIntoArray(Parts, TEXT(","), true);
	for (const FString& Pt : Parts)
	{
		int32 Sg = INDEX_NONE;
		for (int32 C = 0; C < Pt.Len(); ++C) if (Pt[C] == TEXT('+') || Pt[C] == TEXT('-')) { Sg = C; break; }
		if (Sg <= 0) continue;
		const ERDDamageType T = RDDamageTypeParse(Pt.Left(Sg));
		if (T == ERDDamageType::None) continue;
		FPotionTerm29 Tm; Tm.Type = T; Tm.Share = FCString::Atoi(*Pt.Mid(Sg)) / 100.f;
		OutTerms.Add(Tm);
	}
	return OutTerms.Num() > 0;
}

FString ARDDungeonGenerator::FormatPotion29(const FString& InBase, const TArray<FPotionTerm29>& InTerms)
{
	TArray<FString> Parts;
	for (const FPotionTerm29& Tm : InTerms) Parts.Add(RDL29sWord(Tm.Type) + RDL29sSigned(Tm.Share));
	return InBase + TEXT("#") + FString::Join(Parts, TEXT(","));
}

int32 ARDDungeonGenerator::PotionFamily29(FName InItem) const
{
	if (Potions29Families.Num() == 0 || InItem.IsNone()) return -1;
	const int32 Direct = Potions29Families.IndexOfByKey(InItem);
	if (Direct != INDEX_NONE) return Direct;
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(InItem, BaseS, Terms);
	return Potions29Families.IndexOfByKey(FName(*BaseS));
}

bool ARDDungeonGenerator::IsPotionThing29(FName InItem) const
{
	if (InItem.IsNone() || (Potions29Families.Num() == 0 && Potions29Components.Num() == 0)) return false;
	if (IsPotionDef29(InItem)) return true;
	return PotionFamily29(InItem) >= 0;
}

// ================================================================================================ the tables
void ARDDungeonGenerator::PotionRange29(int32 InGameTier, float& OutLo, float& OutHi) const
{
	const float Tt = FMath::Clamp((float)(FMath::Clamp(InGameTier, 1, RDGameTierMax) - 1) / (float)FMath::Max(RDGameTierMax - 1, 1), 0.f, 1.f);
	OutLo = FMath::Lerp(Potions29Lo1, Potions29Lo30, Tt);
	OutHi = FMath::Max(FMath::Lerp(Potions29Hi1, Potions29Hi30, Tt), OutLo);
}

TArray<ERDDamageType> ARDDungeonGenerator::PotionTerrain29(const FString& InBiome) const
{
	const FString* Ts = Potions29Terrain.Find(InBiome);
	return Ts ? RDL29sTypes(*Ts) : TArray<ERDDamageType>();
}

TArray<ERDDamageType> ARDDungeonGenerator::PotionAnywhere29() const
{
	TArray<ERDDamageType> Res = RDL29sTypes(Potions29Anywhere);
	return Res.Num() > 0 ? Res : RDL29sAll();
}

ERDDamageType ARDDungeonGenerator::PotionOpposite29(ERDDamageType T) const
{
	if (const FString* Op = Potions29Opposite.Find(FString(RDDamageTypeName(T)))) { const ERDDamageType O = RDDamageTypeParse(*Op); if (O != ERDDamageType::None && O != T) return O; }
	// (none in the table: the next type round)
	return (ERDDamageType)(((int32)T % (RDDamageTypeCount - 1)) + 1);
}

FName ARDDungeonGenerator::PotionComponentOf29(ERDDamageType T) const
{
	for (const TPair<FName, FString>& Pc : Potions29Components)
		if (RDDamageTypeParse(Pc.Value) == T && FindItem(Pc.Key) >= 0) return Pc.Key;
	return NAME_None;
}

// ================================================================================================ the rolls
/** a share's whole percent in [Lo, Hi] */
static float RDL29sShare(float Lo, float Hi, FRandomStream& R)
{
	const int32 A = FMath::CeilToInt(Lo * 100.f - 1e-3f), B = FMath::Max(A, FMath::FloorToInt(Hi * 100.f + 1e-3f));
	return R.RandRange(A, B) / 100.f;
}

FString ARDDungeonGenerator::RollPotion29(int32 InFamily, int32 InGameTier, const TArray<ERDDamageType>& InFirst, const TArray<ERDDamageType>& InOthers, FRandomStream& R) const
{
	if (!Potions29Families.IsValidIndex(InFamily)) return FString();
	float Lo = 0.f, Hi = 0.f; PotionRange29(InGameTier, Lo, Hi);
	const TArray<ERDDamageType> All = RDL29sAll();
	const TArray<ERDDamageType>& FirstPool = InFirst.Num() > 0 ? InFirst : All;
	TArray<FPotionTerm29> Terms;
	FPotionTerm29 T0; T0.Type = FirstPool[R.RandRange(0, FirstPool.Num() - 1)]; T0.Share = RDL29sShare(Lo, Hi, R);
	Terms.Add(T0);
	if (InFamily == 1)
	{
		// (a second type of another kind: of the others given, else of all)
		TArray<ERDDamageType> Pool2 = InOthers.Num() > 0 ? InOthers : All;
		Pool2.Remove(T0.Type);
		if (Pool2.Num() == 0) { Pool2 = All; Pool2.Remove(T0.Type); }
		FPotionTerm29 T1; T1.Type = Pool2[R.RandRange(0, Pool2.Num() - 1)]; T1.Share = RDL29sShare(Lo, Hi, R);
		Terms.Add(T1);
	}
	else if (InFamily == 2)
	{
		Terms[0].Share = FMath::Min(RDL29sPct(Terms[0].Share * Potions29VolatileRaise), Potions29Cap);
		FPotionTerm29 Tv; Tv.Type = PotionOpposite29(T0.Type); Tv.Share = -RDL29sShare(Lo, Hi, R);
		Terms.Add(Tv);
	}
	for (FPotionTerm29& Tm : Terms) Tm.Share = FMath::Clamp(Tm.Share, -Potions29Cap, Potions29Cap);
	return FormatPotion29(Potions29Families[InFamily].ToString(), Terms);
}

FName ARDDungeonGenerator::RollPotionFind29(const FString& InBiome, int32 InGameTier, bool bInHerb, FRandomStream& R) const
{
	const TArray<ERDDamageType> Own = PotionTerrain29(InBiome), Anyw = PotionAnywhere29();
	TArray<ERDDamageType> Others = Own; for (const ERDDamageType T : Anyw) Others.AddUnique(T);
	// (every draw made whatever comes of the ones before it: a find is the same for its key whatever the tables hold)
	const float Up = R.FRand(), Uf = R.FRand(), Uc = R.FRand();
	const int32 Pick = R.RandRange(0, 1 << 20);
	if (!bInHerb && Up < Potions29BoxPotion && Potions29Families.Num() > 0)
	{
		const FVector Fw(FMath::Max(Potions29FamilyWeights.X, 0.0), FMath::Max(Potions29FamilyWeights.Y, 0.0), FMath::Max(Potions29FamilyWeights.Z, 0.0));
		const double Sw = FMath::Max(Fw.X + Fw.Y + Fw.Z, 1e-6);
		const double U = Uf * Sw;
		const int32 Fam = FMath::Min(U < Fw.X ? 0 : U < Fw.X + Fw.Y ? 1 : 2, Potions29Families.Num() - 1);
		return FName(*RollPotion29(Fam, InGameTier, Own.Num() > 0 ? Own : Others, Others, R));
	}
	// (a component: the biome's own type's, a volatile of the biome's, else an anywhere type's)
	if (Own.Num() > 0 && Uc < Potions29BiomeBias)
	{
		const FName C = PotionComponentOf29(Own[Pick % Own.Num()]);
		if (!C.IsNone()) return C;
	}
	if (Uc >= Potions29BiomeBias && Uc < Potions29BiomeBias + Potions29VolatileBias)
	{
		TArray<FName> Vol;
		for (const TPair<FName, FString>& Vb : Potions29VolatileBiomes)
		{
			TArray<FString> Bs; Vb.Value.ParseIntoArray(Bs, TEXT(";"), true);
			if (Bs.Contains(InBiome) && FindItem(Vb.Key) >= 0) Vol.Add(Vb.Key);
		}
		if (Vol.Num() > 0) return Vol[Pick % Vol.Num()];
	}
	return PotionComponentOf29(Anyw[Pick % Anyw.Num()]);
}

void ARDDungeonGenerator::AddPotionFinds29(const FVector& At, int64 Key, TArray<FName>& Got) const
{
	if (!Potions29On() || Potions29Families.Num() == 0 || !IsWildReady()) return;
	FRandomStream R((int32)HashCombine(GetTypeHash(Key), 0x2922u ^ (uint32)Wild->Seed));
	const double Xm = At.X / 100.0, Ym = At.Y / 100.0;
	const FString Bn = Wild->BiomeName(Wild->BiomeAt(Xm, Ym));
	const int32 Gt = FMath::Clamp(Wild->TierAt(Xm, Ym), 1, RDGameTierMax);
	const float Uf = R.FRand(), Ur = R.FRand();
	const int32 Rp = R.RandRange(0, 1 << 20);
	if (Uf < Potions29BoxChance)
		if (const FName F = RollPotionFind29(Bn, Gt, false, R); !F.IsNone() && FindItem(F) >= 0) Got.Add(F);
	if (Ur < Potions29RecipeChance && Potions29Recipes.Num() > 0)
		if (const FName Rc = Potions29Recipes[Rp % Potions29Recipes.Num()]; FindItem(Rc) >= 0) Got.Add(Rc);
}

void ARDDungeonGenerator::AddPotionHerb29(const FRDWildPlace& P, TArray<FName>& Got) const
{
	if (!Potions29On() || Potions29Components.Num() == 0 || !IsWildReady()) return;
	FRandomStream R((int32)HashCombine(GetTypeHash(P.Id), 0x2923u ^ (uint32)Wild->Seed));
	if (R.FRand() >= Potions29HerbChance) return;
	if (const FName F = RollPotionFind29(Wild->BiomeName(P.Biome), FMath::Clamp(P.Tier, 1, RDGameTierMax), true, R); !F.IsNone() && FindItem(F) >= 0) Got.Add(F);
}

// ================================================================================================ brewing
int32 ARDDungeonGenerator::BrewTier29() const
{
	if (TestBrewTier29 > 0) return FMath::Clamp(TestBrewTier29, 1, RDGameTierMax);
	const AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	if (Her && IsWildReady())
	{
		const FVector L = Her->GetActorLocation();
		return FMath::Clamp(Wild->TierAt(L.X / 100.0, L.Y / 100.0), 1, RDGameTierMax);
	}
	return FMath::Clamp(GetGameTier(), 1, RDGameTierMax);
}

FName ARDDungeonGenerator::BrewName29(const FRDRecipe& Rc, const TMap<FName, int32>& Take) const
{
	const int32 Fam = Potions29Families.IndexOfByKey(Rc.Item);
	if (Fam == INDEX_NONE) return MakeWardName29(Rc, Take);          // (the list of 2026-12-17, PR 23: a ward's roll of the essences taken; any other recipe its item)
	const int32 Gt = BrewTier29();
	float Lo = 0.f, Hi = 0.f; PotionRange29(Gt, Lo, Hi);
	FRandomStream R((int32)HashCombine(FPlatformTime::Cycles(), HashCombine(GetTypeHash(Rc.Item), (uint32)(PlayerCombat ? PlayerCombat->ItemsCrafted : 0))));
	// (the components' types, one a component taken; a volatile one marks the brew)
	TArray<ERDDamageType> Ts; bool bVol = Fam == 2;
	for (const TPair<FName, int32>& Tk : Take)
	{
		const FString* Ty = Potions29Components.Find(Tk.Key);
		if (!Ty) continue;
		if (Ty->Equals(TEXT("volatile"), ESearchCase::IgnoreCase)) { bVol = true; continue; }
		const ERDDamageType T = RDDamageTypeParse(*Ty);
		if (T != ERDDamageType::None) for (int32 K = 0; K < Tk.Value; ++K) Ts.Add(T);
	}
	if (Ts.Num() == 0)
	{
		UE_LOG(LogRDList29s, Warning, TEXT("RDPOTION29 brew %s: no typed component taken; rolled as found"), *Rc.Item.ToString());
		return FName(*RollPotion29(Fam, Gt, TArray<ERDDamageType>(), TArray<ERDDamageType>(), R));
	}
	TArray<FPotionTerm29> Terms;
	for (const ERDDamageType T : Ts)
	{
		const float S = RDL29sShare(Lo, Hi, R);
		if (FPotionTerm29* Same = Terms.FindByPredicate([T](const FPotionTerm29& X) { return X.Type == T; }))
			Same->Share = FMath::Min(RDL29sPct(FMath::Max(Same->Share, S) + 0.5f * FMath::Min(Same->Share, S)), Potions29Cap);          // (two of one type: one stronger term)
		else { FPotionTerm29 Tm; Tm.Type = T; Tm.Share = S; Terms.Add(Tm); }
	}
	if (bVol)
	{
		for (FPotionTerm29& Tm : Terms) Tm.Share = FMath::Min(RDL29sPct(Tm.Share * Potions29VolatileRaise), Potions29Cap);
		const ERDDamageType Op = PotionOpposite29(Terms[0].Type);
		if (!Terms.ContainsByPredicate([Op](const FPotionTerm29& X) { return X.Type == Op; }))
		{
			FPotionTerm29 Tv; Tv.Type = Op; Tv.Share = -RDL29sShare(Lo, Hi, R); Terms.Add(Tv);
		}
	}
	const FString Made = FormatPotion29(Rc.Item.ToString(), Terms);
	UE_LOG(LogRDList29s, Log, TEXT("RDPOTION29 brew %s at tier %d -> %s"), *Rc.Item.ToString(), Gt, *Made);
	return FName(*Made);
}

FString ARDDungeonGenerator::PotionRefusal29(FName InItem) const
{
	if (!Potions29Families.Contains(InItem)) return FString();
	if (!Potions29On()) return FString::Printf(TEXT("The %s is not brewed (rd.Potions29 0)"), *InItem.ToString().ToLower());
	return FString();
}

// ================================================================================================ words and pictures
FString ARDDungeonGenerator::ItemShown29(const FString& InItem) const
{
	if (InItem.Contains(TEXT("#")) && IsBook29(FName(*InItem))) return BookTitle29(FName(*InItem));          // (the list of 2026-12-17, PR 24: a book its title)
	int32 Hash = INDEX_NONE;
	if (!InItem.FindChar(TEXT('#'), Hash) || Hash <= 0) return InItem;
	FString BaseS; TArray<FPotionTerm29> Terms;
	if (!ParsePotion29(FName(*InItem), BaseS, Terms)) return InItem;
	TArray<FString> Ws;
	for (const FPotionTerm29& Tm : Terms) Ws.Add(FString::Printf(TEXT("%s %s%%"), RDDamageTypeName(Tm.Type), *RDL29sSigned(Tm.Share)));
	return FString::Printf(TEXT("%s (%s)"), *BaseS, *FString::Join(Ws, TEXT(", ")));
}

FString ARDDungeonGenerator::PotionWords29(FName InItem) const
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(InItem, BaseS, Terms);
	const int32 Bi = FindItem(FName(*BaseS));
	const FString Looks = Bi >= 0 ? Items[Bi].Looks : FString();
	if (Terms.Num() == 0) return Looks;
	TArray<FString> Less, More;
	for (const FPotionTerm29& Tm : Terms)
		(Tm.Share >= 0.f ? Less : More).Add(FString::Printf(TEXT("%s %.0f%%"), *RDL29sWord(Tm.Type), FMath::Abs(Tm.Share) * 100.f));
	FString S = FString::Printf(TEXT("Drunk, for %.0f minutes:"), Potions29Seconds / 60.f);
	if (Less.Num() > 0) S += FString::Printf(TEXT(" blows on you of %s less"), *FString::Join(Less, TEXT(", ")));
	if (More.Num() > 0) S += FString::Printf(TEXT("%s of %s more"), Less.Num() > 0 ? TEXT(";") : TEXT(" blows on you"), *FString::Join(More, TEXT(", ")));
	S += FString::Printf(TEXT(". Resistances add with your armour's and every other, up to %.0f%% a type."), Potions29Cap * 100.f);
	return Looks.IsEmpty() ? S : Looks + TEXT(".  ") + S;
}

FString ARDDungeonGenerator::PotionEffectWords29(FName InItem, float Left, bool bChip)
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(InItem, BaseS, Terms);
	const float L = FMath::CeilToFloat(Left);
	TArray<FString> Ws;
	for (const FPotionTerm29& Tm : Terms)
		Ws.Add(bChip ? FString::Printf(TEXT("%s %s%%"), *FString(RDDamageTypeName(Tm.Type)).ToUpper(), *RDL29sSigned(Tm.Share))
		             : FString::Printf(TEXT("%s %.0f%% %s"), *RDL29sWord(Tm.Type), FMath::Abs(Tm.Share) * 100.f, Tm.Share >= 0.f ? TEXT("less") : TEXT("more")));
	return bChip ? FString::Printf(TEXT("WARD %s  %.0fs"), *FString::Join(Ws, TEXT(" ")), L)
	             : FString::Printf(TEXT("%s: blows of %s: %.0f s left"), *BaseS, *FString::Join(Ws, TEXT(", ")), L);
}

FName ARDDungeonGenerator::PotionIcon29(FName InItem) const
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	if (!ParsePotion29(InItem, BaseS, Terms)) return NAME_None;
	return FName(*(TEXT("potion29_") + RDL29sWord(Terms[0].Type)));
}

TArray<ERDDamageType> ARDDungeonGenerator::PotionBadges29(FName InItem) const
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	TArray<ERDDamageType> Res;
	if (!ParsePotion29(InItem, BaseS, Terms)) return Res;
	for (int32 I = 1; I < Terms.Num(); ++I) Res.Add(Terms[I].Type);
	return Res;
}

// ================================================================================================ her
bool URDCombatComponent::DrinkPotion29(FName InItem)
{
	if (!Generator) return false;
	FString BaseS; TArray<ARDDungeonGenerator::FPotionTerm29> Terms;
	if (!ARDDungeonGenerator::Potions29On()) { SetMessage(FString::Printf(TEXT("The %s does nothing (rd.Potions29 0)"), *Generator->ItemShown29(InItem.ToString()).ToLower())); return false; }
	if (!ARDDungeonGenerator::ParsePotion29(InItem, BaseS, Terms)) { SetMessage(FString::Printf(TEXT("The %s has gone flat: nothing in it"), *InItem.ToString().ToLower())); return false; }
	// (the same potion again renews it; another adds to it)
	Effects.RemoveAll([InItem](const FEffect& E) { return E.Kind == ERDItemKind::Resist29 && E.Item == InItem; });
	const float Secs = FMath::Max(Generator->Potions29Seconds, 1.f);
	Effects.Add({ ERDItemKind::Resist29, Terms[0].Share, Secs, InItem });
	SetMessage(FString::Printf(TEXT("Drank the %s for %.0f s"), *Generator->ItemShown29(InItem.ToString()).ToLower(), Secs));
	int32& N = Carried.FindOrAdd(InItem);
	if (--N <= 0) { Carried.Remove(InItem); CarriedOrder.Remove(InItem); }
	++ItemsUsed;
	if (AActor* O = GetOwner()) Generator->PlaySoundAt(TEXT("Player.Drink"), O->GetActorLocation());
	UE_LOG(LogRDList29s, Log, TEXT("RDPOTION29 drunk %s for %.0f s"), *InItem.ToString(), Secs);
	return true;
}

void URDCombatComponent::PotionResist29(ERDDamageType InType, float& OutPos, float& OutNeg) const
{
	if (InType == ERDDamageType::None || !ARDDungeonGenerator::Potions29On()) return;
	for (const FEffect& E : Effects)
	{
		if (E.Kind != ERDItemKind::Resist29 || E.Left <= 0.f) continue;
		FString BaseS; TArray<ARDDungeonGenerator::FPotionTerm29> Terms;
		ARDDungeonGenerator::ParsePotion29(E.Item, BaseS, Terms);
		for (const ARDDungeonGenerator::FPotionTerm29& Tm : Terms)
			if (Tm.Type == InType) { if (Tm.Share >= 0.f) OutPos += Tm.Share; else OutNeg -= Tm.Share; }
	}
}

TArray<FString> URDCombatComponent::GetPotionsCarried29() const
{
	TArray<FString> Res;
	for (const FName& Nm : CarriedOrder)
		if (Generator && Generator->IsPotionThing29(Nm)) Res.Add(FString::Printf(TEXT("%s|%d"), *Nm.ToString(), GetItemCount(Nm)));
	return Res;
}

TArray<FString> URDCombatComponent::GetPotionEffects29() const
{
	TArray<FString> Res;
	for (const FEffect& E : Effects) if (E.Kind == ERDItemKind::Resist29) Res.Add(FString::Printf(TEXT("%s|%.1f"), *E.Item.ToString(), E.Left));
	return Res;
}

void URDCombatComponent::ClearPotions29()
{
	Effects.RemoveAll([](const FEffect& E) { return E.Kind == ERDItemKind::Resist29; });
	TArray<FName> Gone;
	for (const FName& Nm : CarriedOrder) if (Generator && Generator->IsPotionThing29(Nm)) Gone.Add(Nm);
	for (const FName& Nm : Gone) RemoveCarried(Nm, GetItemCount(Nm));
}

// ================================================================================================ tests
FVector2D ARDDungeonGenerator::GetPotionRange29(int32 InGameTier) const
{
	float Lo = 0.f, Hi = 0.f; PotionRange29(InGameTier, Lo, Hi);
	return FVector2D(Lo, Hi);
}

TArray<FString> ARDDungeonGenerator::GetPotionTerms29(FName InItem) const
{
	FString BaseS; TArray<FPotionTerm29> Terms;
	ParsePotion29(InItem, BaseS, Terms);
	TArray<FString> Res = { FString::Printf(TEXT("base|%s|%d"), *BaseS, PotionFamily29(InItem)) };
	for (const FPotionTerm29& Tm : Terms) Res.Add(FString::Printf(TEXT("%s|%.2f"), RDDamageTypeName(Tm.Type), Tm.Share));
	return Res;
}

FString ARDDungeonGenerator::TestPotionRoll29(int32 InFamily, int32 InGameTier, const FString& InBiome, int32 Seed) const
{
	FRandomStream R(Seed);
	const TArray<ERDDamageType> Own = PotionTerrain29(InBiome);
	TArray<ERDDamageType> Others;
	if (!InBiome.IsEmpty()) { Others = Own; for (const ERDDamageType T : PotionAnywhere29()) Others.AddUnique(T); }
	return RollPotion29(InFamily, InGameTier, Own.Num() > 0 ? Own : Others, Others, R);
}

TArray<FString> ARDDungeonGenerator::TestPotionFinds29(const FString& InBiome, double InX, double InY, int32 InGameTier, int32 Seed, int32 N, bool bInHerb) const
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
		const FName F = RollPotionFind29(Bn, Gt, bInHerb, R);
		Res.Add(F.IsNone() ? FString(TEXT("-")) : F.ToString());
	}
	return Res;
}

TArray<FString> ARDDungeonGenerator::TestPotionRolls29(int32 N, int32 Seed) const
{
	// (rolls of the three families over tiers 1 to 30 from every type: the types and pairs seen, the vulnerabilities, the largest share,
	// those out of their range, and the plain shares' least and greatest at tiers 1, 10, 20 and 30)
	FRandomStream R(Seed);
	TSet<int32> TypesSeen, Pairs; int32 Vulns = 0, Bad = 0, Made = 0; float MaxS = 0.f;
	TMap<int32, FVector2D> AtTier;
	TArray<FString> BadL;
	for (int32 K = 0; K < FMath::Clamp(N, 0, 1000000); ++K)
	{
		const int32 Gt = 1 + K % RDGameTierMax, Fam = (K / RDGameTierMax) % FMath::Max(Potions29Families.Num(), 1);
		const FString Nm = RollPotion29(Fam, Gt, TArray<ERDDamageType>(), TArray<ERDDamageType>(), R);
		FString BaseS; TArray<FPotionTerm29> Terms;
		if (!ParsePotion29(FName(*Nm), BaseS, Terms)) { ++Bad; continue; }
		++Made;
		float Lo = 0.f, Hi = 0.f; PotionRange29(Gt, Lo, Hi);
		const float HiV = FMath::Min(FMath::Max(Hi * Potions29VolatileRaise, Hi), Potions29Cap);
		bool bOk = true;
		for (const FPotionTerm29& Tm : Terms)
		{
			TypesSeen.Add((int32)Tm.Type);
			MaxS = FMath::Max(MaxS, FMath::Abs(Tm.Share));
			if (Tm.Share < 0.f) { ++Vulns; bOk &= -Tm.Share >= Lo - 0.0051f && -Tm.Share <= Hi + 0.0051f; continue; }
			bOk &= Tm.Share >= Lo - 0.0051f && Tm.Share <= (Fam == 2 ? HiV : Hi) + 0.0051f && Tm.Share <= Potions29Cap + 1e-4f;
			if (Fam == 0 && (Gt == 1 || Gt == 10 || Gt == 20 || Gt == 30))
			{
				FVector2D& Mm = AtTier.FindOrAdd(Gt, FVector2D(1.0, 0.0));
				Mm.X = FMath::Min(Mm.X, (double)Tm.Share); Mm.Y = FMath::Max(Mm.Y, (double)Tm.Share);
			}
		}
		if (Fam == 1 && Terms.Num() == 2 && Terms[0].Type != Terms[1].Type)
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
		float Lo = 0.f, Hi = 0.f; PotionRange29(Gt, Lo, Hi);
		const FVector2D* Mm = AtTier.Find(Gt);
		Res.Add(FString::Printf(TEXT("tier|%d|%.2f|%.2f|%.2f|%.2f"), Gt, Mm ? Mm->X : -1.0, Mm ? Mm->Y : -1.0, Lo, Hi));
	}
	return Res;
}

TArray<int32> ARDDungeonGenerator::TestPotionDraws29(int32 N, int32 Seed) const
{
	// (the dungeons' and towns' draws: N container picks by LootListOf's rule and weights at game tiers 1 to 30, N recipe draws, the
	// towns' stock, every stall's trades, and every container of the sections standing)
	int32 Allowed = 0;
	for (const FRDItemDef& It : Items) if (IsPotionThing29(It.Name) && CaveItemAllowed16(It)) ++Allowed;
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
			if (Last && IsPotionThing29(Last->Name)) ++LootHit;
		}
		const FName Rc = RecipeOfTier14(Gt, R);
		++RecipeDraws;
		if (IsPotionThing29(Rc)) ++RecipeHit;
	}
	int32 StockHit = 0;
	for (const FName& Nm : TownStock()) if (IsPotionThing29(Nm)) ++StockHit;
	int32 StallHit = 0;
	for (int32 Tr = 0; Tr < 12; ++Tr)
		for (const FRDItemDef& It : Items) if (StallSells17(Tr, It) && CaveItemAllowed16(It) && IsPotionThing29(It.Name)) ++StallHit;
	int32 RealHit = 0, RealN = 0;
	for (const TPair<FIntPoint, TObjectPtr<ARDSection>>& Sp : Sections)
	{
		const ARDSection* S = Sp.Value.Get();
		if (!S) continue;
		for (int32 I = 0; I < S->GetNumContainers() && RealN < 2000; ++I)
			for (const FName& Nm : LootListOf(Sp.Key, I)) { ++RealN; if (IsPotionThing29(Nm)) ++RealHit; }
	}
	UE_LOG(LogRDList29s, Log, TEXT("RDPOTION29 draws: loot %d / %d, recipes %d / %d, stock %d, stalls %d, allowed %d, containers %d / %d"),
		LootHit, LootDraws, RecipeHit, RecipeDraws, StockHit, StallHit, Allowed, RealHit, RealN);
	return { LootHit, LootDraws, RecipeHit, RecipeDraws, StockHit, StallHit, Allowed, RealHit, RealN };
}

bool ARDDungeonGenerator::TestSetRecipeKnown29(FName InItem, bool bKnown)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || InItem.IsNone()) return false;
	const bool bWas = GI->KnownRecipes.Contains(InItem);
	if (bKnown) GI->KnownRecipes.AddUnique(InItem); else GI->KnownRecipes.Remove(InItem);
	return bWas;
}
