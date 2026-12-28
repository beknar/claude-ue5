// The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md), PR 24: quests, books and references to the
// resistance potions (PR 22) and the wards (PR 23) in the dungeons and cities, pointing out where they can be found (979 lore,
// SourceArt/list29/lore29.json).
//   - Books (items of kind Book, "<kind>#<seed>"): on the dungeons' shelves, the temples' alms shelf and the libraries (one a day, free),
//     the cities' stores (bought). Each names a component or an essence, its type, the regions it grows in and an exact place: a point of
//     a region where it grows, beside a structure where one stands near. The place is a function of the world's seed and the book's seed.
//     Read from the inventory (kept, not used up): in the wilds' world (brokenspire) its place is marked on the wilds' map and the minimap;
//     in a dungeon it is recorded and marked once she is out under the sky.
//   - Quests: every wild town's board posts board_slots notices ("find" or "bring"), and about one wild person in eight (giver_share) asks
//     her for one when she speaks to them. Taken, the place is marked. Nothing is handed in: the reward is a cache laid at the place (a
//     chest buried to its lid, a glow over it), opened with F: a recipe, a rolled potion or ward of the land's tier, and for a "bring" the
//     component itself (the review's 5th finding: rewards only in the wilds, books in towns and dungeons only point).
//   - References: the role lines of lore29.json (RoleLines entries whose ExceptTown holds "lore29").
//   - rd.Lore29 0: no book drawn, no notice, no giver, no lore line, no mark, no cache; a book read says nothing.
// Every draw is on a stream of its own: nothing else moves.
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDList34h.h"          // (the list of 2026-12-28, PR 15: the dinosaur steppes' pools)
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDTown.h"
#include "RD/RDWild.h"
#include "RD/RDSection.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29u, Log, All);

static TAutoConsoleVariable<int32> CVarRDLore29(TEXT("rd.Lore29"), 1,
	TEXT("The list of 2026-12-17, PR 24: books, quests and references to the resistance potions and the wards (1, the default). 0: no book drawn on a shelf or in a town, no notice on a board, no wild giver, no lore line said, no mark on the maps, no cache laid; a book read says nothing."));

bool ARDDungeonGenerator::Lore29On() { return CVarRDLore29.GetValueOnGameThread() != 0; }

// (ids: a book's cache key is under 0x20000000; a board's quest 0x20000000 | town x 16 + slot; a wild giver's 0x40000000 | its 500 m cell)
static constexpr int32 RDL29uBoardBit = 0x20000000, RDL29uGiverBit = 0x40000000;
static constexpr uint32 RDL29uSalt = 0x29u;

static FString RDL29uCap(const FString& S) { return S.IsEmpty() ? S : S.Left(1).ToUpper() + S.Mid(1); }

// (a place's name that brings its own article ("A titan's carcass", "An abandoned village", "The Old Watchtower") after the text's "the":
// "beside the A titan's carcass" -> "beside a titan's carcass", "the The Old Watchtower" -> "the Old Watchtower")
static void RDL29uArticles(FString& S)
{
	static const TCHAR* const Fix[][2] = {
		{ TEXT("the A "), TEXT("a ") }, { TEXT("the An "), TEXT("an ") }, { TEXT("the The "), TEXT("the ") },
		{ TEXT("The A "), TEXT("A ") }, { TEXT("The An "), TEXT("An ") }, { TEXT("The The "), TEXT("The ") },
		{ TEXT("the the "), TEXT("the ") }, { TEXT("The the "), TEXT("The ") } };          // (and "The {terrain}", whose regions carry their own "the")
	for (const auto& Pair : Fix) S.ReplaceInline(Pair[0], Pair[1], ESearchCase::CaseSensitive);
}

static FString RDL29uDir(const FVector2D& D)
{
	// (the world's X north, Y east, as the maps draw it)
	static const TCHAR* const Names[8] = { TEXT("north"), TEXT("north-east"), TEXT("east"), TEXT("south-east"), TEXT("south"), TEXT("south-west"), TEXT("west"), TEXT("north-west") };
	float A = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	if (A < 0.f) A += 360.f;
	return Names[FMath::RoundToInt(A / 45.f) % 8];
}

float ARDDungeonGenerator::LoreNum29(const TCHAR* Key, float Def) const
{
	const float* V = Lore29Num.Find(Key);
	return V ? *V : Def;
}

FString ARDDungeonGenerator::LoreText29(const FString& Key, uint32 Pick, const TMap<FString, FString>& Tokens) const
{
	const FString* Alts = Lore29Text.Find(Key);
	if (!Alts || Alts->IsEmpty()) return FString();
	TArray<FString> A; Alts->ParseIntoArray(A, TEXT("||"), true);
	if (A.Num() == 0) return FString();
	FString Out = A[Pick % (uint32)A.Num()];
	// (a token's key in its own case, and capitalised for the start of a sentence ("{thing}", "{Thing}"): a TMap<FString> is blind to
	// case, so "Thing" added after "thing" had taken its place and every "{thing}" and "{type}" stood in the text unfilled (h29g))
	for (const TPair<FString, FString>& Tk : Tokens)
	{
		Out.ReplaceInline(*FString::Printf(TEXT("{%s}"), *Tk.Key), *Tk.Value, ESearchCase::CaseSensitive);
		const FString CapKey = RDL29uCap(Tk.Key);
		// (FString's != ignores case: "Thing" != "thing" was false and no capitalised token was ever filled (i29g))
		if (!CapKey.Equals(Tk.Key, ESearchCase::CaseSensitive)) Out.ReplaceInline(*FString::Printf(TEXT("{%s}"), *CapKey), *RDL29uCap(Tk.Value), ESearchCase::CaseSensitive);
	}
	RDL29uArticles(Out);
	return Out;
}

// ================================================================================================ books
bool ARDDungeonGenerator::IsBook29(FName InItem) const
{
	return FindBookBase29(InItem) >= 0;
}

int32 ARDDungeonGenerator::FindBookBase29(FName InItem) const
{
	if (Lore29Books.Num() == 0 || InItem.IsNone()) return -1;
	const FString S = InItem.ToString();
	int32 H = INDEX_NONE;
	if (!S.FindChar(TEXT('#'), H) || H <= 0) return -1;
	const FName Base(*S.Left(H));
	if (!Lore29Books.Contains(Base)) return -1;
	const FString R = S.Mid(H + 1);
	if (R.IsEmpty() || !R.IsNumeric()) return -1;
	for (int32 I = 0; I < Items.Num(); ++I) if (Items[I].Name == Base) return I;
	return -1;
}

FName ARDDungeonGenerator::MakeBook29(int32 Base, uint32 Rand, int32 Anchor) const
{
	// (the seed: 25 bits of its draw over 4 of its anchor (a town's index, 15: a town by the seed's hash))
	if (!Lore29Books.IsValidIndex(Base)) return NAME_None;
	const int32 Seed = (int32)(((Rand & 0x1FFFFFFu) << 4) | (uint32)FMath::Clamp(Anchor < 0 ? 15 : Anchor, 0, 15));
	return FName(*FString::Printf(TEXT("%s#%d"), *Lore29Books[Base].ToString(), Seed));
}

TArray<FString> ARDDungeonGenerator::LoreBiomes29(ERDDamageType T) const
{
	// (the regions whose terrain gives the type: the potions' table (PR 22), for the essences too)
	TArray<FString> Out;
	for (const TPair<FString, FString>& Kv : Potions29Terrain) if (PotionTerrain29(Kv.Key).Contains(T)) Out.Add(Kv.Key);
	Out.Sort();
	return Out;
}

void ARDDungeonGenerator::LoreThing29(FLoreEntry29& E, uint32 H) const
{
	// (a ward's essence or a potion's component of a type the map has, from the hash's type on)
	if (E.bWard && Wards29Essences.Num() == 0) E.bWard = false;
	if (!E.bWard && Potions29Components.Num() == 0 && Wards29Essences.Num() > 0) E.bWard = true;
	const int32 N = RDDamageTypeCount - 1;
	const int32 Start = (int32)(H % (uint32)N);
	for (int32 I = 0; I < N; ++I)
	{
		const ERDDamageType T = (ERDDamageType)(1 + (Start + I) % N);
		const FName Th = E.bWard ? WardEssenceOf29(T) : PotionComponentOf29(T);
		if (!Th.IsNone()) { E.Type = T; E.Thing = Th; break; }
	}
	const TArray<FString> Bs = LoreBiomes29(E.Type);
	TArray<FString> W;
	for (int32 I = 0; I < FMath::Min(Bs.Num(), 3); ++I) W.Add(TEXT("the ") + Bs[I]);
	E.Terrain = W.Num() == 0 ? FString() : W.Num() == 1 ? W[0] : FString::Join(TArray<FString>(W.GetData(), W.Num() - 1), TEXT(", ")) + TEXT(" or ") + W.Last();
	E.Biome = Bs.Num() > 0 ? Bs[0] : FString(TEXT("wilds"));
}

TMap<FString, FString> ARDDungeonGenerator::LoreTokens29(const FLoreEntry29& E) const
{
	TMap<FString, FString> T;
	const FString Ty = RDDamageTypeName(E.Type);
	// (lower-case keys only: LoreText29 fills "{Thing}" and "{Type}" from them, capitalised)
	T.Add(TEXT("thing"), E.Thing.ToString());
	T.Add(TEXT("type"), Ty.ToLower());
	T.Add(TEXT("terrain"), E.Terrain.IsEmpty() ? FString(TEXT("any wild land")) : E.Terrain);
	T.Add(TEXT("biome"), E.Biome); T.Add(TEXT("where"), E.Where.IsEmpty() ? FString(TEXT("somewhere out in the wilds")) : E.Where);
	T.Add(TEXT("site"), E.Site); T.Add(TEXT("recipe"), E.Recipe.IsNone() ? FString() : E.Recipe.ToString());
	T.Add(TEXT("book"), E.Book.IsNone() ? FString() : E.Book.ToString().Left(FMath::Max(0, E.Book.ToString().Find(TEXT("#")))));
	T.Add(TEXT("title"), E.Title);
	if (E.bQuest)
	{
		const FName Rw = LoreReward29(E);
		T.Add(TEXT("reward"), Rw.IsNone() ? FString(TEXT("a gatherer's store")) : ItemShown29(Rw.ToString()));
		T.Add(TEXT("count"), FString::FromInt(FMath::RoundToInt(LoreNum29(TEXT("bring_count"), 3.f))));
	}
	return T;
}

bool ARDDungeonGenerator::BookEntry29(FName InItem, FLoreEntry29& Out, bool bPlace) const
{
	const int32 Ix = FindBookBase29(InItem);
	if (Ix < 0) return false;
	const FString S = InItem.ToString();
	const int32 Hp = S.Find(TEXT("#"));
	const int32 Base = Lore29Books.IndexOfByKey(FName(*S.Left(Hp)));
	const int32 Seed = FCString::Atoi(*S.Mid(Hp + 1));
	FLoreEntry29 E;
	E.Book = InItem; E.Seed = Seed;
	E.Key = (int32)(FRDWildWorld::Hash(Seed, 2900 + Base, RDL29uSalt) % (uint32)(RDL29uBoardBit - 1)) + 1;
	const FString Subj = Lore29Subjects.IsValidIndex(Base) ? Lore29Subjects[Base] : FString(TEXT("any"));
	E.bWard = Subj == TEXT("ward") ? true : Subj == TEXT("potion") ? false : (FRDWildWorld::Hash(Seed, 2901, RDL29uSalt) & 1u) != 0;
	LoreThing29(E, FRDWildWorld::Hash(Seed, 2902, RDL29uSalt));
	// (its recipe, now and then: the family's whose component it names)
	const TArray<FName>& Rcs = E.bWard ? Wards29Recipes : Potions29Recipes;
	if (Rcs.Num() > 0 && FRDWildWorld::Rand01(Seed, 2903, RDL29uSalt) < LoreNum29(TEXT("book_recipe_share"), 0.3f))
		E.Recipe = Rcs[FRDWildWorld::Hash(Seed, 2905, RDL29uSalt) % (uint32)Rcs.Num()];
	E.Title = LoreText29(FString::Printf(TEXT("title.%s"), *Lore29Books[Base].ToString()), FRDWildWorld::Hash(Seed, 2906, RDL29uSalt), LoreTokens29(E));
	if (E.Title.IsEmpty()) E.Title = Lore29Books[Base].ToString();
	E.Name = FString::Printf(TEXT("%s cache"), *RDL29uCap(E.Thing.ToString()));
	if (bPlace && Wild && IsWildReady() && Wild->Towns.Num() > 0 && !E.Thing.IsNone())
	{
		const int32 A = Seed & 15;
		const int32 Town = A < 15 && Wild->Towns.IsValidIndex(A) ? A : (int32)(FRDWildWorld::Hash(Seed, 2904, Wild->Seed) % (uint32)Wild->Towns.Num());
		const FString Bk = E.Biome;
		PlaceLore29(E, Wild->Towns[Town].Site);
		if (!E.bPlaced) E.Biome = Bk;
	}
	Out = E;
	return true;
}

FString ARDDungeonGenerator::BookTitle29(FName InItem) const
{
	FLoreEntry29 E;
	return BookEntry29(InItem, E, false) ? E.Title : InItem.ToString();
}

FString ARDDungeonGenerator::LorePage29(FName InItem) const
{
	FLoreEntry29 E;
	if (!BookEntry29(InItem, E, bWild)) return FString();
	if (E.Thing.IsNone()) return LoreText29(TEXT("read.off"), 0, LoreTokens29(E));
	const TMap<FString, FString> T = LoreTokens29(E);
	const uint32 H = (uint32)E.Seed;
	TArray<FString> P;
	P.Add(LoreText29(E.bWard ? TEXT("page.ward.open") : TEXT("page.potion.open"), H, T));
	P.Add(LoreText29(E.Terrain.IsEmpty() ? TEXT("page.anywhere") : TEXT("page.terrain"), H >> 3, T));
	P.Add(LoreText29(E.bPlaced ? TEXT("page.place") : TEXT("page.noplace"), H >> 6, T));
	if (!E.Recipe.IsNone()) P.Add(LoreText29(TEXT("page.recipe"), H >> 9, T));
	P.Add(LoreText29(TEXT("page.close"), H >> 12, T));
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (GI && GI->LoreBooks29.Contains(InItem.ToString())) P.Add(GI->LoreCaches29.Contains(E.Key) ? TEXT("(Read. Its cache is found.)") : TEXT("(Read. Its place is on your map.)"));
	P.RemoveAll([](const FString& L) { return L.IsEmpty(); });
	return FString::Join(P, TEXT(" "));
}

// ================================================================================================ the place
bool ARDDungeonGenerator::PlaceLore29(FLoreEntry29& E, const FVector2D& Anchor) const
{
	// (cached by its key for the world it was found in)
	if (LoreSpotsSeed29 != Wild->Seed) { LoreSpots29.Reset(); LoreSpotsSeed29 = Wild->Seed; }
	if (const FLoreSpot29* Got = LoreSpots29.Find(E.Key))
	{
		E.bPlaced = Got->bOk; E.At = Got->At; E.Where = Got->Where; E.Site = Got->Site; if (Got->bOk) E.Biome = Got->Biome;
		return E.bPlaced;
	}
	const TArray<FString> Bs = LoreBiomes29(E.Type);
	const double TownClear = LoreNum29(TEXT("town_clear_m"), 900.f);
	auto Good = [&](const FVector2D& Q, bool bBiome, bool bTownClear) -> bool
	{
		if (Q.X < Wild->Xs + 800.0 || Q.X > Wild->Xn - 800.0 || Q.Y < Wild->Yw + 800.0 || Q.Y > Wild->Ye - 800.0) return false;
		FRDWSample S; Wild->Sample(Q.X, Q.Y, S, false); RDPool34Apply(*Wild, Q.X, Q.Y, S);
		if (S.WaterKind != 0 || S.Road > 0.05f || S.Lava > 0.05f || S.Field > 0.05f) return false;
		if (bBiome && Bs.Num() > 0 && !Bs.Contains(Wild->BiomeName(S.Biome))) return false;
		if (bTownClear) { double Dt = 1e12; Wild->NearestTown(Q.X, Q.Y, Dt); if (Dt < TownClear) return false; }
		const double H0 = Wild->Height(Q.X, Q.Y);
		for (int32 K = 0; K < 4; ++K) if (FMath::Abs(Wild->Height(Q.X + 4.0 * FMath::Cos(K * PI / 2.0), Q.Y + 4.0 * FMath::Sin(K * PI / 2.0)) - H0) > 1.5) return false;
		return true;
	};
	const double R0 = LoreNum29(TEXT("ring_min_m"), 1500.f), R1 = LoreNum29(TEXT("ring_max_m"), 9000.f), R2 = FMath::Max((double)LoreNum29(TEXT("far_max_m"), 40000.f), R1);
	const int32 Tries = FMath::Clamp(FMath::RoundToInt(LoreNum29(TEXT("tries"), 96.f)), 12, 1000);
	bool bOk = false; FVector2D P = Anchor;
	// (the near ring first, then wider, by the key's own draws; then the rings searched in 2 km steps; then any dry land)
	for (int32 Pass = 0; Pass < 2 && !bOk; ++Pass)
		for (int32 Try = 0; Try < Tries && !bOk; ++Try)
		{
			const int32 Band = Try * 3 / Tries;
			const double Lo = Band == 0 ? R0 : Band == 1 ? R1 : R1 * 2.2, Hi = Band == 0 ? R1 : Band == 1 ? R1 * 2.2 : R2;
			const double A = FRDWildWorld::Rand01(E.Key, 2910 + Try * 2 + Pass * 4000, Wild->Seed) * 2.0 * PI;
			const double D = Lo + (FMath::Max(Hi, Lo) - Lo) * FRDWildWorld::Rand01(E.Key, 2911 + Try * 2 + Pass * 4000, Wild->Seed);
			const FVector2D Q = Anchor + FVector2D(FMath::Cos(A), FMath::Sin(A)) * D;
			if (Good(Q, Pass == 0, true)) { P = Q; bOk = true; }
			if (Pass == 0 && Try == Tries - 1 && !bOk && Bs.Num() > 0)
			{
				const double A0 = FRDWildWorld::Rand01(E.Key, 2909, Wild->Seed) * 2.0 * PI;
				for (double R = R0; R <= R2 && !bOk; R += 2000.0)
				{
					const int32 N = FMath::Max(8, FMath::CeilToInt(2.0 * PI * R / 2000.0));
					for (int32 K = 0; K < N && !bOk; ++K)
					{
						const double AK = A0 + K * 2.0 * PI / N;
						const FVector2D QK = Anchor + FVector2D(FMath::Cos(AK), FMath::Sin(AK)) * R;
						if (Good(QK, true, true)) { P = QK; bOk = true; }
					}
				}
			}
		}
	FLoreSpot29 Sp;
	if (bOk)
	{
		// (beside a structure of the same region when one stands within site_near_m: its name is the place's)
		TArray<FRDWildPlace> Sites;
		const FIntPoint C0 = Wild->SiteCellOf(P.X, P.Y);
		for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J) Wild->SitesIn(C0 + FIntPoint(I, J), Sites);
		FRDWSample S0; Wild->Sample(P.X, P.Y, S0, false);
		double Best = LoreNum29(TEXT("site_near_m"), 1200.f); const FRDWildPlace* Near = nullptr;
		for (const FRDWildPlace& Pl : Sites)
		{
			if (Pl.Name.IsEmpty()) continue;
			const double D = FVector2D::Distance(Pl.At, P);
			if (D < Best && (Bs.Num() == 0 || Bs.Contains(Wild->BiomeName(Pl.Biome)))) { Best = D; Near = &Pl; }
		}
		if (Near)
		{
			const double Off = LoreNum29(TEXT("site_offset_m"), 30.f);
			for (int32 K = 0; K < 8; ++K)
			{
				const double A = (FRDWildWorld::Hash(E.Key, 2940, Wild->Seed) % 8u + K) * PI / 4.0;
				const FVector2D Q = Near->At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (Off + 6.0 * (K / 2));
				if (Good(Q, false, false)) { P = Q; Sp.Site = Near->Name; break; }
			}
		}
		FRDWSample S; Wild->Sample(P.X, P.Y, S, false);
		Sp.Biome = Wild->BiomeName(S.Biome);
		double Dt = 1e12; const int32 Ti = Wild->NearestTown(P.X, P.Y, Dt);
		TMap<FString, FString> T;
		T.Add(TEXT("site"), Sp.Site); T.Add(TEXT("biome"), Sp.Biome);
		if (Wild->Towns.IsValidIndex(Ti))
		{
			T.Add(TEXT("town"), Wild->Towns[Ti].Name);
			T.Add(TEXT("km"), FString::Printf(TEXT("%.1f"), FVector2D::Distance(P, Wild->Towns[Ti].Site) / 1000.0));
			T.Add(TEXT("dir"), RDL29uDir(P - Wild->Towns[Ti].Site));
		}
		Sp.Where = LoreText29(Sp.Site.IsEmpty() ? TEXT("place.point") : TEXT("place.site"), FRDWildWorld::Hash(E.Key, 2941, Wild->Seed), T);
		Sp.At = P; Sp.bOk = true;
	}
	else UE_LOG(LogRDList29u, Warning, TEXT("RDLORE29 no place for key %d (%s, %s)"), E.Key, *E.Thing.ToString(), RDDamageTypeName(E.Type));
	LoreSpots29.Add(E.Key, Sp);
	E.bPlaced = Sp.bOk; E.At = Sp.At; E.Where = Sp.Where; E.Site = Sp.Site; if (Sp.bOk) E.Biome = Sp.Biome;
	return E.bPlaced;
}

// ================================================================================================ quests
bool ARDDungeonGenerator::QuestEntry29(int32 Id, FLoreEntry29& Out, bool bPlace) const
{
	if (!Wild || !IsWildReady() || Wild->Towns.Num() == 0) return false;
	FLoreEntry29 E; E.bQuest = true; E.Quest = Id; E.Key = Id;
	FVector2D Anchor;
	if (Id & RDL29uGiverBit)
	{
		const int32 Gx = ((Id >> 10) & 0x3FF) - 256, Gy = (Id & 0x3FF) - 256;
		Anchor = FVector2D(Gx * 500.0, Gy * 500.0); E.bGiver = true;
	}
	else if (Id & RDL29uBoardBit)
	{
		const int32 Ts = Id & 0xFFFFF;
		E.Town = Ts / 16;
		if (!Wild->Towns.IsValidIndex(E.Town) || Ts % 16 >= FMath::RoundToInt(LoreNum29(TEXT("board_slots"), 2.f))) return false;
		Anchor = Wild->Towns[E.Town].Site;
	}
	else return false;
	E.bWard = (FRDWildWorld::Hash(Id, 2920, Wild->Seed) & 1u) != 0;
	LoreThing29(E, FRDWildWorld::Hash(Id, 2921, Wild->Seed));
	if (E.Thing.IsNone()) return false;
	E.bBring = FRDWildWorld::Rand01(Id, 2922, Wild->Seed) < LoreNum29(TEXT("quest_bring_share"), 0.5f);
	if (bPlace) { PlaceLore29(E, Anchor); if (!E.bPlaced) return false; }
	E.Title = LoreText29(E.bBring ? TEXT("quest.bring.title") : TEXT("quest.find.title"), FRDWildWorld::Hash(Id, 2923, Wild->Seed), LoreTokens29(E));
	E.Name = E.Title;
	Out = E;
	return true;
}

FString ARDDungeonGenerator::QuestText29(const FLoreEntry29& E) const
{
	return LoreText29(E.bBring ? TEXT("quest.bring.text") : TEXT("quest.find.text"), FRDWildWorld::Hash(E.Quest, 2924, Wild ? Wild->Seed : 0u), LoreTokens29(E));
}

int32 ARDDungeonGenerator::LoreTownHere29() const
{
	return ContractTownHere15();
}

int32 ARDDungeonGenerator::AddLoreBoardLines29(TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add) const
{
	const int32 Town = Lore29On() ? LoreTownHere29() : -1;
	if (Town < 0) return 0;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	int32 Lines = 0;
	const int32 Slots = FMath::Clamp(FMath::RoundToInt(LoreNum29(TEXT("board_slots"), 2.f)), 0, 16);
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		const int32 Id = RDL29uBoardBit | (Town * 16 + Slot);
		FLoreEntry29 E;
		if (!QuestEntry29(Id, E, true) || (GI && GI->LoreCaches29.Contains(Id))) continue;          // (found: nothing to hand in)
		const TMap<FString, FString> T = LoreTokens29(E);
		const FString Label = LoreText29(TEXT("board.label"), 0, T);
		++Lines;
		if (GI && GI->LoreQuests29.Contains(Id)) Add(TEXT("none"), Label + TEXT(" (taken)"), TEXT("ON YOUR MAP"), E.Where, false, FString());
		else Add(TEXT("lore29"), Label, E.bBring ? TEXT("GATHER") : TEXT("FIND"), QuestText29(E), true, FString::FromInt(Id));
	}
	return Lines;
}

TArray<FName> ARDDungeonGenerator::LoreTownBooks29(const FString& Kind, int32 Day) const
{
	// (one a slot, or None: the temple's alms shelf and the library one a day, the store shop_books; each slot's chance by the town, the
	// day and the slot; the books of its kind: the temple a pilgrim's ("any") first, the store a gatherer's notebook)
	TArray<FName> Out;
	const int32 KindIx = Kind == TEXT("temple") ? 0 : Kind == TEXT("library") ? 1 : Kind == TEXT("shop") ? 2 : -1;
	const int32 Town = Lore29On() && Lore29Books.Num() > 0 && KindIx >= 0 ? LoreTownHere29() : -1;
	if (Town < 0) return Out;
	const int32 D = Day > 0 ? Day : GetTownDay();
	const int32 Slots = KindIx == 2 ? FMath::Clamp(FMath::RoundToInt(LoreNum29(TEXT("shop_books"), 1.f)), 0, 6) : 1;
	const float Chance = LoreNum29(KindIx == 0 ? TEXT("temple_chance") : KindIx == 1 ? TEXT("library_chance") : TEXT("shop_chance"), 0.5f);
	TArray<int32> Allowed;
	for (int32 B = 0; B < Lore29Books.Num(); ++B)
	{
		const FString Sj = Lore29Subjects.IsValidIndex(B) ? Lore29Subjects[B] : FString(TEXT("any"));
		if (KindIx == 0 ? Sj == TEXT("any") : KindIx == 2 ? Sj != TEXT("any") : true) Allowed.Add(B);
	}
	if (Allowed.Num() == 0) for (int32 B = 0; B < Lore29Books.Num(); ++B) Allowed.Add(B);
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		const uint32 S = Wild->Seed ^ 0x29B00u;
		if (FRDWildWorld::Rand01(Town * 8 + KindIx, D * 16 + Slot, S) >= Chance) { Out.Add(NAME_None); continue; }
		const int32 Base = Allowed[FRDWildWorld::Hash(Town * 8 + KindIx, D * 16 + Slot, S ^ 0x1u) % (uint32)Allowed.Num()];
		Out.Add(MakeBook29(Base, FRDWildWorld::Hash(Town * 8 + KindIx, D * 16 + Slot, S ^ 0x2u), Town < 15 ? Town : 15));
	}
	return Out;
}

void ARDDungeonGenerator::AddLoreTownLines29(const FString& Kind, TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add)
{
	const TArray<FName> Bs = LoreTownBooks29(Kind);
	if (Bs.Num() == 0) return;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const int32 Town = LoreTownHere29(), Day = GetTownDay(), Gold = GetGold();
	for (int32 Slot = 0; Slot < Bs.Num(); ++Slot)
	{
		const FName B = Bs[Slot];
		if (B.IsNone()) continue;
		const bool bHas = (PlayerCombat && PlayerCombat->GetItemCount(B) > 0) || (GI && GI->LoreBooks29.Contains(B.ToString()));
		if (Kind == TEXT("shop"))
		{
			if (bHas) continue;
			const int32 P = PriceOf(B);
			Add(TEXT("buy"), BookTitle29(B), FString::Printf(TEXT("%d g"), P), LoreText29(TEXT("shop.detail"), Slot, {}), Gold >= P, B.ToString());
			continue;
		}
		const int32* Took = GI ? GI->Counters.Find(FString::Printf(TEXT("lore29:%d:%s:%d"), Town, *Kind, Slot)) : nullptr;
		if (bHas || (Took && *Took == Day)) continue;
		Add(TEXT("lorebook29"), LoreText29(FString::Printf(TEXT("%s.label"), *Kind), Slot, {}), TEXT("FREE"),
			BookTitle29(B) + TEXT(". ") + LoreText29(FString::Printf(TEXT("%s.detail"), *Kind), Slot, {}), true, FString::Printf(TEXT("%s:%d"), *Kind, Slot));          // (":": the panel's lines are split on "|")
	}
}

bool ARDDungeonGenerator::TownLore29(FName Act, const FString& Arg)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !PlayerCombat || !Lore29On()) return false;
	if (Act == TEXT("lore29"))
	{
		const int32 Id = FCString::Atoi(*Arg);
		FLoreEntry29 E;
		if ((Id & RDL29uGiverBit) || !(Id & RDL29uBoardBit) || (Id & 0xFFFFF) / 16 != LoreTownHere29() || !QuestEntry29(Id, E, true)) return false;
		if (GI->LoreQuests29.Contains(Id) || GI->LoreCaches29.Contains(Id)) return false;
		GI->LoreQuests29.AddUnique(Id);
		SetTownNote(LoreText29(TEXT("quest.taken"), 0, LoreTokens29(E)));
		TownCount(TEXT("lore29_taken"));
		WildAutosave(TEXT("found"));
		return true;
	}
	if (Act == TEXT("lorebook29"))
	{
		FString Kind, SlotS;
		if (!Arg.Split(TEXT(":"), &Kind, &SlotS) || Kind == TEXT("shop")) return false;
		const int32 Slot = FCString::Atoi(*SlotS);
		const TArray<FName> Bs = LoreTownBooks29(Kind);
		if (!Bs.IsValidIndex(Slot) || Bs[Slot].IsNone()) return false;
		const FString Ck = FString::Printf(TEXT("lore29:%d:%s:%d"), LoreTownHere29(), *Kind, Slot);
		if (const int32* Took = GI->Counters.Find(Ck); Took && *Took == GetTownDay()) return false;
		GI->Counters.Add(Ck, GetTownDay());
		PlayerCombat->AddItem(Bs[Slot], 1);
		SetTownNote(FString::Printf(TEXT("You take %s. Read it (Enter, A) to mark its place on your map."), *BookTitle29(Bs[Slot])));
		TownCount(TEXT("lore29_books"));
		return true;
	}
	return false;
}

int32 ARDDungeonGenerator::GiverQuest29(const ARDTownsfolk* T) const
{
	// (about one wild person in eight, by the 500 m cell of where they belong: not a road's traveller, the director's roamer, a structure's
	// quest person or prisoner, one with a gift, a waypoint's trader or settler)
	if (!T || !Wild || !IsWildReady() || T->IsWildDead14() || T->bRoadWalker || T->WildQuestSite != 0 || T->WildSiteKey != 0 || !T->WildGift.IsEmpty()) return 0;
	if (WildReclaimFolk15.Contains(T) || WildRoamFolk.Contains(TWeakObjectPtr<ARDTownsfolk>(const_cast<ARDTownsfolk*>(T)))) return 0;
	const FVector P = T->Post.IsNearlyZero() ? T->GetActorLocation() : T->Post;
	const int32 Gx = FMath::RoundToInt(P.X / 50000.0), Gy = FMath::RoundToInt(P.Y / 50000.0);
	if (Gx < -255 || Gx > 767 || Gy < -255 || Gy > 767) return 0;
	if (FRDWildWorld::Rand01(Gx, Gy, Wild->Seed ^ 0x2930u) >= LoreNum29(TEXT("giver_share"), 0.12f)) return 0;
	return RDL29uGiverBit | ((Gx + 256) << 10) | (Gy + 256);
}

FString ARDDungeonGenerator::WildLoreTalk29(ARDTownsfolk* T)
{
	if (!Lore29On() || !PlayerCombat) return FString();
	const int32 Id = GiverQuest29(T);
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!Id || !GI || GI->LoreQuests29.Contains(Id) || GI->LoreCaches29.Contains(Id)) return FString();          // (taken: their own lines again)
	FLoreEntry29 E;
	if (!QuestEntry29(Id, E, true)) return FString();
	GI->LoreQuests29.AddUnique(Id);
	TMap<FString, FString> Tk = LoreTokens29(E); Tk.Add(TEXT("text"), QuestText29(E));
	// (the speaker as every wild line names it: "A farmer of Windholt", a name as it is (PR #306's review))
	FString Who = T->Title;
	if (Who.StartsWith(TEXT("a ")) || Who.StartsWith(TEXT("an "))) Who = Who.Left(1).ToUpper() + Who.Mid(1);
	else if (Who.Len() > 0 && !FChar::IsUpper(Who[0])) Who = TEXT("The ") + Who;
	PlayerCombat->ShowMessage(FString::Printf(TEXT("%s: %s %s"), *Who, *LoreText29(TEXT("giver.offer"), FRDWildWorld::Hash(Id, 2925, Wild->Seed), Tk), *LoreText29(TEXT("quest.taken"), 0, Tk)));
	TownCount(TEXT("lore29_given"));
	WildAutosave(TEXT("found"));
	return TEXT("lore29");
}

void ARDDungeonGenerator::AddLoreQuestLines29(TArray<FString>& Out) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !Lore29On()) return;
	for (const int32 Id : GI->LoreQuests29)
	{
		FLoreEntry29 E;
		if (!QuestEntry29(Id, E, true)) continue;
		const bool bDone = GI->LoreCaches29.Contains(Id);
		Out.Add(FString::Printf(TEXT("lore29:%d|%s|%s|%s|%d|1|%s"), Id, E.bGiver ? TEXT("Wild") : TEXT("Board"), *E.Title, bDone ? TEXT("done") : TEXT("taken"), bDone ? 1 : 0, *E.Where));
	}
}

// ================================================================================================ reading, the marks
bool ARDDungeonGenerator::ReadBook29(FName InItem)
{
	if (!PlayerCombat) return false;
	URDGameInstance* GI = URDGameInstance::Of(this);
	const bool bWorld = bWild && Wild && IsWildReady();
	FLoreEntry29 E;
	if (!Lore29On() || !BookEntry29(InItem, E, bWorld) || E.Thing.IsNone())
	{
		TMap<FString, FString> Off; Off.Add(TEXT("title"), BookTitle29(InItem));
		PlayerCombat->ShowMessage(LoreText29(TEXT("read.off"), 0, Off));
		return false;
	}
	const bool bAgain = GI && GI->LoreBooks29.Contains(InItem.ToString());
	if (GI) GI->LoreBooks29.AddUnique(InItem.ToString());
	LastLoreRead29 = InItem.ToString();
	const TMap<FString, FString> T = LoreTokens29(E);
	if (bWorld && !E.bPlaced)          // (in the wilds with no place found for it (RDLORE29 no place): no promise of a mark to come (PR #306's review))
		PlayerCombat->ShowMessage(FString::Printf(TEXT("You read %s: %s, against %s, out in %s. None of the landmarks it names is anywhere you can find."),
			*T.FindRef(TEXT("title")), *T.FindRef(TEXT("thing")), *T.FindRef(TEXT("type")), *T.FindRef(TEXT("terrain"))));
	else PlayerCombat->ShowMessage(LoreText29(!bWorld ? TEXT("read.dungeon") : bAgain ? TEXT("read.again") : TEXT("read.wild"), 0, T));
	if (bWorld) WildAutosave(TEXT("found"));
	return true;
}

bool ARDDungeonGenerator::BookRead29(FName InItem) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	return GI && GI->LoreBooks29.Contains(InItem.ToString());
}

void ARDDungeonGenerator::LoreWanted29(TFunctionRef<void(const FLoreEntry29& E)> Each) const
{
	// (the books read and the quests taken whose caches are not opened, placed in this world)
	if (!Lore29On() || !bWild || !Wild || !IsWildReady()) return;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return;
	TSet<int32> Seen;
	for (const FString& B : GI->LoreBooks29)
	{
		FLoreEntry29 E;
		if (BookEntry29(FName(*B), E, true) && E.bPlaced && !GI->LoreCaches29.Contains(E.Key) && !Seen.Contains(E.Key)) { Seen.Add(E.Key); Each(E); }
	}
	for (const int32 Id : GI->LoreQuests29)
	{
		FLoreEntry29 E;
		if (!GI->LoreCaches29.Contains(Id) && !Seen.Contains(Id) && QuestEntry29(Id, E, true)) { Seen.Add(Id); Each(E); }
	}
}

void ARDDungeonGenerator::DrawLoreMarks29(TFunctionRef<void(const FVector2D& AtM, const FString& Name)> Each) const
{
	LoreWanted29([&](const FLoreEntry29& E) { Each(E.At, E.Name); });
}

// ================================================================================================ the caches
FName ARDDungeonGenerator::LoreReward29(const FLoreEntry29& E) const
{
	// (a quest's: a family's recipe (quest_recipe_share), else a potion or ward of the type rolled at the place's tier)
	if (!Wild) return NAME_None;
	FRandomStream R((int32)FRDWildWorld::Hash(E.Key, 2960, Wild->Seed));
	const TArray<FName>& Rcs = E.bWard ? Wards29Recipes : Potions29Recipes;
	if (Rcs.Num() > 0 && R.FRand() < LoreNum29(TEXT("quest_recipe_share"), 0.35f)) return Rcs[R.RandRange(0, Rcs.Num() - 1)];
	const TArray<FName>& Fams = E.bWard ? Wards29Families : Potions29Families;
	if (Fams.Num() == 0) return NAME_None;
	const int32 Fam = R.RandRange(0, Fams.Num() - 1);
	const int32 Tier = FMath::Clamp(E.bPlaced ? Wild->TierAt(E.At.X, E.At.Y) : 1, 1, GameTierMax);
	const FString S = E.bWard ? RollWard29(Fam, Tier, { E.Type }, {}, R) : RollPotion29(Fam, Tier, { E.Type }, {}, R);
	return !S.IsEmpty() && FindItem(FName(*S)) >= 0 ? FName(*S) : NAME_None;
}

TArray<FName> ARDDungeonGenerator::LoreThings29(const FLoreEntry29& E) const
{
	TArray<FName> Out;
	FRandomStream R((int32)FRDWildWorld::Hash(E.Key, 2950, Wild ? Wild->Seed : 0u));
	if (!E.bQuest)
	{
		const int32 Lo = FMath::Max(1, FMath::RoundToInt(LoreNum29(TEXT("component_min"), 2.f))), Hi = FMath::Max(Lo, FMath::RoundToInt(LoreNum29(TEXT("component_max"), 4.f)));
		const int32 N = R.RandRange(Lo, Hi);
		for (int32 I = 0; I < N && !E.Thing.IsNone(); ++I) Out.Add(E.Thing);
		if (!E.Recipe.IsNone()) Out.Add(E.Recipe);
		return Out;
	}
	const FName Rw = LoreReward29(E);
	if (!Rw.IsNone()) Out.Add(Rw);
	const int32 N = E.bBring ? FMath::Max(1, FMath::RoundToInt(LoreNum29(TEXT("bring_count"), 3.f))) : (Rw.IsNone() ? 2 : 0);
	for (int32 I = 0; I < N && !E.Thing.IsNone(); ++I) Out.Add(E.Thing);
	return Out;
}

void ARDDungeonGenerator::LayLoreCache29(const FLoreEntry29& E)
{
	// (the dungeon's chest buried to its lid, as the treasure maps' (RDList15k.cpp), and a glow over it in the potions' teal)
	FLoreLaid29 L; L.E = E;
	const FVector At(E.At.X * 100.0, E.At.Y * 100.0, WildGroundZ(FVector(E.At.X * 100.0, E.At.Y * 100.0, 0.0)));
	L.Chest.Id = E.Key; L.Chest.At = At;
	const FRDPiece* Pc = Piece(TEXT("Chest"));
	UStaticMesh* BodyMesh = Pc ? Pc->Mesh.Get() : TreasureChestMesh15.Get();
	if (BodyMesh)
	{
		const FTransform W(FRotator(0.f, (float)(FRDWildWorld::Hash(E.Key, 2951, Wild->Seed) % 360u), 0.f), At);
		auto Part = [this](UStaticMesh* Sm, const FTransform& T) {
			UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
			M->SetStaticMesh(Sm);
			M->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); M->SetCollisionResponseToAllChannels(ECR_Block);
			M->RegisterComponent(); M->SetWorldTransform(T); return M; };
		UStaticMeshComponent* Body = Part(BodyMesh, Pc ? Pc->Adjust * W : W);
		UStaticMeshComponent* Lid = nullptr;
		if (Pc && Pc->Moving) Lid = Part(Pc->Moving, FTransform(W.GetRotation() * Pc->Adjust.GetRotation(), W.TransformPosition(Pc->Hinge), Pc->Adjust.GetScale3D()));
		float Top = Body->Bounds.GetBox().Max.Z;
		if (Lid) Top = FMath::Max(Top, (float)Lid->Bounds.GetBox().Max.Z);
		const FVector Down(0, 0, At.Z + 35.f - Top);
		Body->AddWorldOffset(Down); if (Lid) Lid->AddWorldOffset(Down);
		L.Chest.Mesh = Body; L.Chest.Lid = Lid; L.Chest.TopZ = At.Z + 35.f;
	}
	MakeGlow15(L.Glow, At + FVector(0, 0, 85.f), FLinearColor(0.30f, 0.95f, 0.85f), 0.2f);
	LoreLaid29.Add(E.Key, L);
	UE_LOG(LogRDList29u, Log, TEXT("RDLORE29 laid %d at (%.0f, %.0f) m: %s"), E.Key, E.At.X, E.At.Y, *E.Where);
}

void ARDDungeonGenerator::TickLore29(float Dt, const FVector& Her)
{
	// (rd.Lore29 0: none laid, as before the list: the caches laid are taken away on the first tick, not the next half second's)
	if (!Lore29On())
	{
		for (TPair<int32, FLoreLaid29>& Kv : LoreLaid29) { DropReward15(Kv.Value.Chest); DropReward15(Kv.Value.Glow); }
		if (LoreLaid29.Num() > 0) UE_LOG(LogRDList29u, Log, TEXT("RDLORE29 off: %d caches taken away"), LoreLaid29.Num());
		LoreLaid29.Reset(); LoreTickT29 = 0.f;
		return;
	}
	LoreTickT29 += Dt;
	if (LoreTickT29 < 0.5f) return;
	LoreTickT29 = 0.f;
	const FVector2D H2(Her.X / 100.0, Her.Y / 100.0);
	const double Lay = LoreNum29(TEXT("lay_m"), 300.f), Drop = FMath::Max((double)LoreNum29(TEXT("drop_m"), 450.f), Lay + 50.0);
	TSet<int32> Want;
	LoreWanted29([&](const FLoreEntry29& E)
	{
		Want.Add(E.Key);
		if (!LoreLaid29.Contains(E.Key) && FVector2D::Distance(E.At, H2) < Lay) LayLoreCache29(E);
	});
	for (auto It = LoreLaid29.CreateIterator(); It; ++It)
		if (!Want.Contains(It.Key()) || FVector2D::Distance(It.Value().E.At, H2) > Drop) { DropReward15(It.Value().Chest); DropReward15(It.Value().Glow); It.RemoveCurrent(); }
}

void ARDDungeonGenerator::LoreFirst29(const FVector& From, float& Best, int32& Kind, int32& Id) const
{
	// (a cache is reached from cache_reach_cm (it is wide, as the buried chest), but only when nothing nearer was found)
	if (!Lore29On()) return;          // (rd.Lore29 0: no cache to open, even before the tick takes it away)
	const float Reach = LoreNum29(TEXT("cache_reach_cm"), 280.f);
	for (const auto& Kv : LoreLaid29)
	{
		const float D = FVector::Dist2D(Kv.Value.Chest.At, From);
		if (D < (Kind < 0 ? Reach : Best) && FMath::Abs(Kv.Value.Chest.At.Z - From.Z) < 300.f) { Best = D; Kind = 29; Id = Kv.Key; }
	}
}

FString ARDDungeonGenerator::LoreDescribe29(int32 Id) const
{
	return LoreLaid29.Contains(Id) ? LoreText29(TEXT("cache.describe"), 0, {}) : FString();
}

FString ARDDungeonGenerator::OpenLoreCache29(int32 Id)
{
	FLoreLaid29* L = LoreLaid29.Find(Id);
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!L || !PlayerCombat) return FString();
	if (GI && GI->LoreCaches29.Contains(Id)) { PlayerCombat->ShowMessage(LoreText29(TEXT("cache.done"), 0, {})); return FString(); }
	const TArray<FName> Things = LoreThings29(L->E);
	TMap<FName, int32> Count;
	for (const FName& N : Things) { PlayerCombat->AddItem(N, 1); Count.FindOrAdd(N) += 1; }
	if (GI) GI->LoreCaches29.AddUnique(Id);
	TArray<FString> W;
	for (const TPair<FName, int32>& C : Count) W.Add(C.Value > 1 ? FString::Printf(TEXT("%s x%d"), *ItemShown29(C.Key.ToString()), C.Value) : ItemShown29(C.Key.ToString()));
	TMap<FString, FString> T = LoreTokens29(L->E); T.Add(TEXT("things"), W.Num() ? FString::Join(W, TEXT(", ")) : FString(TEXT("nothing")));
	PlayerCombat->ShowMessage(LoreText29(TEXT("cache.open"), 0, T));
	PlaySoundAt(TEXT("Player.Loot"), L->Chest.At);
	LastLoreCache29 = FString::Printf(TEXT("%d|%s"), Id, *FString::JoinBy(Things, TEXT(","), [](const FName& N) { return N.ToString(); }));
	DropReward15(L->Chest); DropReward15(L->Glow);
	LoreLaid29.Remove(Id);
	TownCount(TEXT("lore29_caches"));
	WildAutosave(TEXT("found"));
	return TEXT("lore29");
}

// ================================================================================================ the dungeons' shelves
FName ARDDungeonGenerator::LoreShelfBook29(FIntPoint Section, int32 Index) const
{
	// (a stream of its own for each shelf, as the shelf's things: nothing it held before changes; its anchor any town, by its hash)
	if (!Lore29On() || Lore29Books.Num() == 0) return NAME_None;
	FRandomStream R((int32)HashCombine(HashCombine((uint32)SessionSeed ^ 0x29B0Cu, GetTypeHash(Section)), GetTypeHash(Index * 131 + 7)));
	if (R.FRand() >= LoreNum29(TEXT("shelf_chance"), 0.12f)) return NAME_None;
	const int32 Base = R.RandRange(0, Lore29Books.Num() - 1);
	return MakeBook29(Base, (uint32)R.RandRange(0, 0x1FFFFFF), 15);
}

// ================================================================================================ tests
FString ARDDungeonGenerator::TestGiveBook29(int32 InBase, int32 InRand, int32 InTown)
{
	const FName B = MakeBook29(InBase, (uint32)InRand, InTown);
	if (B.IsNone() || FindItem(B) < 0 || !PlayerCombat) return FString();
	PlayerCombat->AddItem(B, 1);
	return B.ToString();
}

bool ARDDungeonGenerator::TestReadBook29(FName InItem)
{
	return PlayerCombat && PlayerCombat->UseItem(InItem);
}

FString ARDDungeonGenerator::GetLoreBook29(FName InItem) const
{
	FLoreEntry29 E;
	if (!BookEntry29(InItem, E, bWild)) return FString();
	const URDGameInstance* GI = URDGameInstance::Of(this);
	return FString::Printf(TEXT("%d|%s|%s|%s|%s|%d|%.1f|%.1f|%s|%s|%s|%d|%d|%d"), E.Key, *E.Title, RDDamageTypeName(E.Type), *E.Thing.ToString(), *E.Recipe.ToString(),
		E.bPlaced ? 1 : 0, E.At.X, E.At.Y, *E.Where, *E.Biome, *E.Site, GI && GI->LoreBooks29.Contains(InItem.ToString()) ? 1 : 0, E.bWard ? 1 : 0, GI && GI->LoreCaches29.Contains(E.Key) ? 1 : 0);
}

FString ARDDungeonGenerator::GetLoreQuest29(int32 Id) const
{
	FLoreEntry29 E;
	if (!QuestEntry29(Id, E, true)) return FString();
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const FName Rw = LoreReward29(E);
	return FString::Printf(TEXT("%d|%s|%s|%s|%d|%d|%.1f|%.1f|%s|%s|%s|%d|%d"), Id, *E.Title, RDDamageTypeName(E.Type), *E.Thing.ToString(), E.bBring ? 1 : 0, E.bWard ? 1 : 0,
		E.At.X, E.At.Y, *E.Where, *E.Biome, *Rw.ToString(), GI && GI->LoreQuests29.Contains(Id) ? 1 : 0, GI && GI->LoreCaches29.Contains(Id) ? 1 : 0);
}

TArray<FString> ARDDungeonGenerator::GetLoreMarks29() const
{
	TArray<FString> Out;
	LoreWanted29([&](const FLoreEntry29& E) { Out.Add(FString::Printf(TEXT("%d|%.1f|%.1f|%s"), E.Key, E.At.X, E.At.Y, *E.Name)); });
	return Out;
}

FString ARDDungeonGenerator::GetLoreCache29(int32 Key) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const int32 bOpened = GI && GI->LoreCaches29.Contains(Key) ? 1 : 0;
	if (const FLoreLaid29* L = LoreLaid29.Find(Key))
		return FString::Printf(TEXT("1|%.1f|%.1f|%.1f|%d|%s"), L->Chest.At.X / 100.0, L->Chest.At.Y / 100.0, L->Chest.At.Z, bOpened,
			*FString::JoinBy(LoreThings29(L->E), TEXT(","), [](const FName& N) { return N.ToString(); }));
	FString Out = FString::Printf(TEXT("0|0|0|0|%d|"), bOpened);
	LoreWanted29([&](const FLoreEntry29& E) { if (E.Key == Key) Out = FString::Printf(TEXT("0|%.1f|%.1f|0|%d|%s"), E.At.X, E.At.Y, bOpened, *FString::JoinBy(LoreThings29(E), TEXT(","), [](const FName& N) { return N.ToString(); })); });
	return Out;
}

FString ARDDungeonGenerator::TestOpenLoreCache29(int32 Key)
{
	return OpenLoreCache29(Key);
}

TArray<FString> ARDDungeonGenerator::GetLoreBoard29() const
{
	TArray<FString> Out;
	const int32 Town = LoreTownHere29();
	if (Town < 0) return Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const int32 Slots = FMath::Clamp(FMath::RoundToInt(LoreNum29(TEXT("board_slots"), 2.f)), 0, 16);
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		const int32 Id = RDL29uBoardBit | (Town * 16 + Slot);
		FLoreEntry29 E;
		if (!QuestEntry29(Id, E, true)) { Out.Add(FString::Printf(TEXT("%d|%d|none"), Slot, Id)); continue; }
		const FString St = GI && GI->LoreCaches29.Contains(Id) ? TEXT("done") : GI && GI->LoreQuests29.Contains(Id) ? TEXT("taken") : TEXT("offered");
		Out.Add(FString::Printf(TEXT("%d|%d|%s|%s|%.1f|%.1f|%s"), Slot, Id, *St, *E.Title, E.At.X, E.At.Y, *E.Where));
	}
	return Out;
}

bool ARDDungeonGenerator::TestTakeLoreQuest29(int32 Id)
{
	return TownLore29(TEXT("lore29"), FString::FromInt(Id));
}

TArray<int32> ARDDungeonGenerator::TestLoreShelves29(int32 N) const
{
	// {shelves, books (LoreShelfBook29), books through ShelfLootOf, bad (a book FindItem does not take)}
	int32 Books = 0, Via = 0, Bad = 0;
	for (int32 I = 0; I < N; ++I)
	{
		const FIntPoint S(I % 5, (I / 5) % 5);
		const FName B = LoreShelfBook29(S, 1000 + I);
		if (!B.IsNone()) { ++Books; if (FindItem(B) < 0 || !IsBook29(B)) ++Bad; }
		for (const FName& L : ShelfLootOf(S, 1000 + I)) if (IsBook29(L)) { ++Via; break; }
	}
	return { N, Books, Via, Bad };
}

TArray<FString> ARDDungeonGenerator::TestLoreTownBooks29(const FString& Kind, int32 Days) const
{
	TArray<FString> Out;
	const int32 D0 = Days > 0 ? 1 : GetTownDay(), D1 = Days > 0 ? Days : GetTownDay();          // (0: today's)
	for (int32 D = D0; D <= D1; ++D)
	{
		const TArray<FName> Bs = LoreTownBooks29(Kind, D);
		for (int32 S = 0; S < Bs.Num(); ++S) if (!Bs[S].IsNone()) Out.Add(FString::Printf(TEXT("%d|%d|%s|%s|%d"), D, S, *Bs[S].ToString(), *BookTitle29(Bs[S]), FindItem(Bs[S]) >= 0 ? 1 : 0));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::TestLoreRoleLines29(ERDTownRole InRole) const
{
	// ("n|<lore lines in the pool>|<the pool>", then each lore line in the pool (RoleLines entries marked "lore29" in ExceptTown))
	TArray<FString> Pool; TownLinePool(-1, InRole, Pool);
	TSet<FString> Lore;
	for (const FRDRoleLines& L : RoleLines) if (L.ExceptTown.Contains(TEXT("lore29"))) for (const FString& Ln : L.Lines) Lore.Add(Ln);
	TArray<FString> Got;
	for (const FString& Ln : Pool) if (Lore.Contains(Ln)) Got.Add(Ln);
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("n|%d|%d"), Got.Num(), Pool.Num()));
	Out.Append(Got);
	return Out;
}

TArray<FString> ARDDungeonGenerator::TestLoreGivers29(float RadiusM) const
{
	// ("n|<people within the radius>|<givers>", then each giver: "id|x|y|z|taken|done|title|name")
	TArray<FString> Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	if (!Her) return Out;
	int32 People = 0, Givers = 0;
	TArray<FString> Lines;
	for (const ARDTownsfolk* T : WildPeople14())
	{
		if (!IsValid(T) || FVector::Dist2D(T->GetActorLocation(), Her->GetActorLocation()) > RadiusM * 100.f) continue;
		++People;
		const int32 Id = GiverQuest29(T);
		if (!Id) continue;
		FLoreEntry29 E;
		if (!QuestEntry29(Id, E, true)) continue;
		++Givers;
		const FVector P = T->GetActorLocation();
		Lines.Add(FString::Printf(TEXT("%d|%.1f|%.1f|%.1f|%d|%d|%s|%s"), Id, P.X / 100.0, P.Y / 100.0, P.Z, GI && GI->LoreQuests29.Contains(Id) ? 1 : 0, GI && GI->LoreCaches29.Contains(Id) ? 1 : 0, *E.Title, *T->Title));
	}
	Out.Add(FString::Printf(TEXT("n|%d|%d"), People, Givers));
	Out.Append(Lines);
	return Out;
}

float ARDDungeonGenerator::TestSetLoreNum29(const FString& Key, float Value)
{
	const float Old = LoreNum29(*Key, -1.f);
	Lore29Num.Add(Key, Value);
	if (Key.EndsWith(TEXT("_m")) || Key == TEXT("tries")) LoreSpots29.Reset();          // (the places move with the rings)
	return Old;
}

TArray<FString> ARDDungeonGenerator::TestLoreTexts29(int32 PerBook) const
{
	// ("<what>|<text>": PerBook books of each kind (its title, its pages, the read messages, the cache's opening), every town's board
	// notices (the label, the notice, its taken line), PerBook wild givers round Brokenspire's cell (the offer); placed in the wilds' world)
	TArray<FString> Out;
	const int32 Pb = FMath::Clamp(PerBook, 0, 64);
	auto Opened = [this](const FLoreEntry29& E) -> FString
	{
		TArray<FString> W;
		for (const FName& N : LoreThings29(E)) W.AddUnique(ItemShown29(N.ToString()));
		TMap<FString, FString> T = LoreTokens29(E); T.Add(TEXT("things"), W.Num() ? FString::Join(W, TEXT(", ")) : FString(TEXT("nothing")));
		return LoreText29(TEXT("cache.open"), 0, T);
	};
	for (int32 Base = 0; Base < Lore29Books.Num(); ++Base)
		for (int32 I = 0; I < Pb; ++I)
		{
			const FName B = MakeBook29(Base, FRDWildWorld::Hash(Base, I, 0x29E7u) & 0x1FFFFFFu, I % 16);
			FLoreEntry29 E;
			if (!BookEntry29(B, E, bWild)) continue;
			const TMap<FString, FString> T = LoreTokens29(E);
			Out.Add(TEXT("title|") + E.Title);
			Out.Add(TEXT("page|") + LorePage29(B));
			Out.Add(TEXT("read|") + LoreText29(E.bPlaced ? TEXT("read.wild") : TEXT("read.dungeon"), 0, T));
			if (E.bPlaced) { Out.Add(TEXT("again|") + LoreText29(TEXT("read.again"), 0, T)); Out.Add(TEXT("where|") + E.Where); Out.Add(TEXT("open|") + Opened(E)); }
		}
	if (bWild && Wild && IsWildReady())
	{
		const int32 Slots = FMath::Clamp(FMath::RoundToInt(LoreNum29(TEXT("board_slots"), 2.f)), 0, 16);
		TArray<int32> Ids;
		for (int32 Ti = 0; Ti < FMath::Min(Wild->Towns.Num(), 15); ++Ti) for (int32 Slot = 0; Slot < Slots; ++Slot) Ids.Add(RDL29uBoardBit | (Ti * 16 + Slot));
		const FVector2D C0 = Wild->Towns.Num() > 0 ? Wild->Towns[0].Site : FVector2D::ZeroVector;
		for (int32 I = 0; I < Pb; ++I)
		{
			const int32 Gx = FMath::RoundToInt(C0.X / 500.0) + (I % 5) * 7 - 14, Gy = FMath::RoundToInt(C0.Y / 500.0) + (I / 5) * 7 - 14;
			if (Gx >= -255 && Gx <= 767 && Gy >= -255 && Gy <= 767) Ids.Add(RDL29uGiverBit | ((Gx + 256) << 10) | (Gy + 256));
		}
		for (const int32 Id : Ids)
		{
			FLoreEntry29 E;
			if (!QuestEntry29(Id, E, true)) continue;
			TMap<FString, FString> T = LoreTokens29(E);
			Out.Add(TEXT("quest|") + E.Title);
			Out.Add(TEXT("notice|") + QuestText29(E));
			Out.Add(TEXT("label|") + LoreText29(TEXT("board.label"), 0, T));
			Out.Add(TEXT("taken|") + LoreText29(TEXT("quest.taken"), 0, T));
			Out.Add(TEXT("open|") + Opened(E));
			if (E.bGiver)
			{
				T.Add(TEXT("text"), QuestText29(E));
				for (uint32 K = 0; K < 3; ++K) Out.Add(TEXT("offer|") + LoreText29(TEXT("giver.offer"), K, T));
				Out.Add(TEXT("giver|") + LoreText29(TEXT("giver.taken"), (uint32)Id, T));
			}
		}
	}
	return Out;
}

FString ARDDungeonGenerator::GetLastLore29() const
{
	return FString::Printf(TEXT("%s|%s"), *LastLoreRead29, *LastLoreCache29);
}

void ARDDungeonGenerator::TestForgetLore29()
{
	if (URDGameInstance* GI = URDGameInstance::Of(this)) { GI->LoreBooks29.Reset(); GI->LoreQuests29.Reset(); GI->LoreCaches29.Reset(); }
	for (TPair<int32, FLoreLaid29>& Kv : LoreLaid29) { DropReward15(Kv.Value.Chest); DropReward15(Kv.Value.Glow); }
	LoreLaid29.Reset(); LoreSpots29.Reset(); LastLoreRead29.Reset(); LastLoreCache29.Reset();
}
