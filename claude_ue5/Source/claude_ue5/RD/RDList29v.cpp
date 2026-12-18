// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 25: the wilds' rewards varied with the
// new things ("Use the new items to vary rewards from quests, encounters, and points of interest in the Wilderness").
//
// One hook (RollReward29) every wild source calls where it makes its reward, with the reward's things and its gold before the land's tier
// (WildGoldAt) as they are:
//   - quest:     a wild quest's things and gold (quests12.json, FinishWildQuest);
//   - traveller: the director's people met on the way, their gift (events11.json, GiveWildGift);
//   - story:     a story's person, their gift (stories15.json, GiveWildGift: one whose person is a story's);
//   - encounter: the director's lost things laid ahead of her (a satchel: TickWildEncounters' pile);
//   - poi:       a point of interest's loot (poi.json: loot, guarded, resource; SpawnWildPoi);
//   - place:     a structure's, ruin's, lair's or tent cache's chest (the places noted by NotePlaceBox29: OpenWildBox, after the place's own
//                list of PR 19);
//   - contract:  a contract's bounty: the new things on the beast as she kills it (OnContractKilled15), its gold at the board less them.
// The table (979 rewards, SourceArt/list29/rewards29.json, the generator's Rewards29): each source's share of rewards that draw a new thing,
// times a terrain's (a biome with terrain types in the potions' table, Potions29Terrain) and the tier's (between tier 1's and tier 30's,
// straight); the mix of the draw (a potion's find, a ward's find, a recipe of either); how many; and what the drawn thing replaces so the
// value stays near what it was: "gold" (its worth taken off the gold, never under keep x the gold; if the gold carries less than half of
// it, one thing of the list as well) or "thing" (one thing of the list a new thing; none to take: its gold, else nothing). A reward of
// nothing (no thing, no gold) is left as it is.
// The new things are rolled by the potions' and wards' own finds (RollPotionFind29, RollWardFind29: a potion or a component; a ward, the
// blank or an essence; each with the land's terrain types first) and their recipe lists: none of their rules is here.
// Every draw is on a stream of its own (the source, its seed, the world's seed): the old draws of every source are unchanged, and the
// reward is the same for its seed whatever the share. Only in the wilds: every caller passes where the reward is made; none inside a
// town's walls, none off the wilds (no dungeon or town calls it; a source not in the table draws nothing).
// rd.Rewards29 0: the hook does nothing, every reward as before. rd.Rewards29Share <s> (tests, -1 by default): every source's share s.
#include "RD/RDDamage29.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29v, Log, All);

static TAutoConsoleVariable<int32> CVarRDRewards29(TEXT("rd.Rewards29"), 1,
	TEXT("The list of 2026-12-17, PR 25: the wilds' rewards (quests, the director's travellers, stories and lost things, points of interest, ")
	TEXT("the places' chests, contracts) draw a share of new things (resistance potions, wards, their parts, recipes) by the table Rewards29; ")
	TEXT("0: every reward as before"));
static TAutoConsoleVariable<float> CVarRDRewards29Share(TEXT("rd.Rewards29Share"), -1.f,
	TEXT("The list of 2026-12-17, PR 25 (tests): every source's share of rewards that draw a new thing, 0 to 1 (-1: the table's)"));

bool ARDDungeonGenerator::Rewards29On() { return CVarRDRewards29.GetValueOnGameThread() != 0; }

namespace
{
	/** a source's row of the table */
	struct FRDL29vRow
	{
		float Share = 0.f, Keep = 0.5f, Potions = 0.f, Wards = 0.f, Recipes = 0.f;
		bool bGold = false;
		int32 Count = 1;
	};

	/** the table: its sources, the new things' worth (base gold, before the land's tier) by kind, the terrain's and the tiers' factors */
	struct FRDL29vTable
	{
		TMap<FName, FRDL29vRow> Rows;
		TMap<FString, float> Worth;
		float TerrainMul = 1.f, Tier1 = 1.f, Tier30 = 1.f;
	};

	/** "a=1,b=x" as a map */
	TMap<FString, FString> RDL29vKv(const FString& S)
	{
		TMap<FString, FString> Out;
		TArray<FString> Parts; S.ParseIntoArray(Parts, TEXT(","), true);
		for (const FString& P : Parts)
		{
			FString K, V;
			if (P.Split(TEXT("="), &K, &V)) Out.Add(K.TrimStartAndEnd().ToLower(), V.TrimStartAndEnd());
		}
		return Out;
	}

	float RDL29vF(const TMap<FString, FString>& M, const TCHAR* K, float D)
	{
		const FString* V = M.Find(K);
		return V && !V->IsEmpty() ? FCString::Atof(**V) : D;
	}

	/** the lines: "worth|potion=14,ward=22,...", "mod|terrain=1.25,tier1=0.8,tier30=1.2",
	 *  "source|<name>|share=0.4,replaces=gold,keep=0.5,count=1,potions=0.45,wards=0.35,recipes=0.2" */
	FRDL29vTable RDL29vParse(const TArray<FString>& Lines)
	{
		FRDL29vTable T;
		for (const FString& L : Lines)
		{
			TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
			if (F.Num() < 2) continue;
			const FString Head = F[0].TrimStartAndEnd().ToLower();
			if (Head == TEXT("worth"))
			{
				for (const TPair<FString, FString>& Kv : RDL29vKv(F[1])) T.Worth.Add(Kv.Key, FCString::Atof(*Kv.Value));
			}
			else if (Head == TEXT("mod"))
			{
				const TMap<FString, FString> M = RDL29vKv(F[1]);
				T.TerrainMul = RDL29vF(M, TEXT("terrain"), 1.f); T.Tier1 = RDL29vF(M, TEXT("tier1"), 1.f); T.Tier30 = RDL29vF(M, TEXT("tier30"), 1.f);
			}
			else if (Head == TEXT("source") && F.Num() >= 3)
			{
				const TMap<FString, FString> M = RDL29vKv(F[2]);
				FRDL29vRow R;
				R.Share = FMath::Max(RDL29vF(M, TEXT("share"), 0.f), 0.f);
				R.bGold = M.FindRef(TEXT("replaces")).Equals(TEXT("gold"), ESearchCase::IgnoreCase);
				R.Keep = FMath::Clamp(RDL29vF(M, TEXT("keep"), 0.5f), 0.f, 1.f);
				R.Count = FMath::Clamp((int32)RDL29vF(M, TEXT("count"), 1.f), 1, 4);
				R.Potions = FMath::Max(RDL29vF(M, TEXT("potions"), 0.f), 0.f);
				R.Wards = FMath::Max(RDL29vF(M, TEXT("wards"), 0.f), 0.f);
				R.Recipes = FMath::Max(RDL29vF(M, TEXT("recipes"), 0.f), 0.f);
				T.Rows.Add(FName(*F[1].TrimStartAndEnd()), R);
			}
		}
		return T;
	}

	FString RDL29vJoin(const TArray<FName>& Names)
	{
		return FString::JoinBy(Names, TEXT(","), [](const FName& X) { return X.ToString(); });
	}
}

// ================================================================================================ the table
float ARDDungeonGenerator::RewardShare29(FName Source, const FString& Biome, int32 Tier) const
{
	const FRDL29vTable Tb = RDL29vParse(Rewards29);
	const FRDL29vRow* Row = Tb.Rows.Find(Source);
	if (!Row) return 0.f;
	const float Over = CVarRDRewards29Share.GetValueOnGameThread();
	if (Over >= 0.f) return FMath::Clamp(Over, 0.f, 1.f);
	const float Tt = (float)(FMath::Clamp(Tier, 1, RDGameTierMax) - 1) / (float)FMath::Max(RDGameTierMax - 1, 1);
	const float Terrain = PotionTerrain29(Biome).Num() > 0 ? Tb.TerrainMul : 1.f;
	return FMath::Clamp(Row->Share * Terrain * FMath::Lerp(Tb.Tier1, Tb.Tier30, Tt), 0.f, 1.f);
}

FString ARDDungeonGenerator::RewardKind29(FName Item) const
{
	if (Item.IsNone()) return FString();
	if (Potions29Recipes.Contains(Item) || Wards29Recipes.Contains(Item)) return TEXT("recipe");
	if (!Wards29Blank.IsNone() && Item == Wards29Blank) return TEXT("blank");
	if (Wards29Essences.Contains(Item)) return TEXT("essence");
	if (Potions29Components.Contains(Item)) return TEXT("component");
	if (Item.ToString().Contains(TEXT("#")))
	{
		if (WardFamily29(Item) >= 0) return TEXT("ward");
		if (PotionFamily29(Item) >= 0) return TEXT("potion");
	}
	if (Wards29Families.Contains(Item)) return TEXT("ward");
	if (Potions29Families.Contains(Item)) return TEXT("potion");
	return FString();
}

// ================================================================================================ the hook
bool ARDDungeonGenerator::RollReward29(FName Source, const FString& Biome, int32 Tier, uint32 Seed, TArray<FName>& Things, int32& BaseGold, const FVector* At, TArray<FName>* OutNew)
{
	if (OutNew) OutNew->Reset();
	if (!Rewards29On() || Rewards29.Num() == 0) return false;
	// (only in the wilds: never inside a town's walls; a caller off the wilds passes nothing and is never one of the table's sources)
	if (At && (!bWild || !IsWildReady() || IsInTownWalls(*At))) return false;
	const FRDL29vTable Tb = RDL29vParse(Rewards29);
	const FRDL29vRow* Row = Tb.Rows.Find(Source);
	if (!Row) return false;
	if (Things.Num() == 0 && BaseGold <= 0) return false;          // (a reward of nothing is left as it is)
	const int32 Gt = FMath::Clamp(Tier, 1, RDGameTierMax);
	FRandomStream R((int32)HashCombine(Seed, HashCombine(GetTypeHash(Source), 0x2925u ^ (IsWildReady() ? (uint32)Wild->Seed : 0u))));
	const float Share = RewardShare29(Source, Biome, Gt);
	if (R.FRand() >= Share) return false;
	// (the mix: the sides whose things are on (rd.Potions29, rd.Wards29) and on the map)
	const bool bP = Potions29On() && Potions29Families.Num() > 0;
	const bool bW = Wards29On() && Wards29Families.Num() > 0;
	TArray<FName> Recs;
	if (bP) for (const FName& Rc : Potions29Recipes) if (FindItem(Rc) >= 0) Recs.Add(Rc);
	if (bW) for (const FName& Rc : Wards29Recipes) if (FindItem(Rc) >= 0) Recs.Add(Rc);
	const float Wp = bP ? Row->Potions : 0.f, Ww = bW ? Row->Wards : 0.f, Wr = Recs.Num() > 0 ? Row->Recipes : 0.f;
	const float Sum = Wp + Ww + Wr;
	if (Sum <= 0.f) return false;
	TArray<FName> New;
	for (int32 K = 0; K < Row->Count; ++K)
	{
		// (every draw made whatever comes of the ones before it)
		const float U = R.FRand() * Sum;
		const int32 Pick = R.RandRange(0, 1 << 20);
		FName F;
		if (U < Wp) F = RollPotionFind29(Biome, Gt, false, R);
		else if (U < Wp + Ww) F = RollWardFind29(Biome, Gt, false, R);
		else F = Recs[Pick % Recs.Num()];
		if (!F.IsNone() && FindItem(F) >= 0) New.Add(F);
	}
	if (New.Num() == 0) return false;
	// ---- what they replace: their worth off the gold, or a thing of the list each
	float Worth = 0.f;
	for (const FName& F : New) { const float* W = Tb.Worth.Find(RewardKind29(F)); Worth += W ? *W : 5.f; }
	const int32 Off = FMath::Max(FMath::RoundToInt(Worth), 1);
	const int32 Gold0 = BaseGold;
	TArray<FString> Replaced;
	auto TakeThing = [&]() -> bool
	{
		// (the last thing of the list that is no new thing, recipe or named ring)
		for (int32 I = Things.Num() - 1; I >= 0; --I)
		{
			const FName N = Things[I];
			if (IsPotionThing29(N) || IsWardThing29(N)) continue;
			const int32 Ix = FindItem(N);
			if (Ix >= 0 && (Items[Ix].Kind == ERDItemKind::Recipe || Items[Ix].Kind == ERDItemKind::Ring)) continue;
			Replaced.Add(N.ToString());
			Things.RemoveAt(I);
			return true;
		}
		return false;
	};
	auto TakeGold = [&](int32 Want) -> int32
	{
		const int32 Floor = FMath::CeilToInt(Gold0 * Row->Keep);
		const int32 Take = FMath::Clamp(FMath::Min(Want, BaseGold - Floor), 0, BaseGold);
		BaseGold -= Take;
		return Take;
	};
	if (Row->bGold && Gold0 > 0)
	{
		const int32 Took = TakeGold(Off);
		if (Took * 2 < Off) TakeThing();          // (the gold could not carry half of it: a thing of the list as well)
	}
	else
	{
		for (int32 K = 0; K < New.Num(); ++K)
			if (!TakeThing() && Gold0 > 0) { TakeGold(Off - (Gold0 - BaseGold)); break; }
	}
	Things.Append(New);
	if (OutNew) *OutNew = New;
	if (!bRewardTest29)
	{
		LastReward29 = FString::Printf(TEXT("%s|%u|1|%s|%s|%d|%d|%.3f|%s|%d"), *Source.ToString(), Seed, *RDL29vJoin(New), *FString::Join(Replaced, TEXT(",")), Gold0, BaseGold, Share, *Biome, Gt);
		RewardLog29.Add(LastReward29);
		if (RewardLog29.Num() > 64) RewardLog29.RemoveAt(0, RewardLog29.Num() - 64);
		UE_LOG(LogRDList29v, Log, TEXT("RDREWARD29 %s (%u) at %s tier %d: %s for %s%sgold %d -> %d"), *Source.ToString(), Seed, *Biome, Gt, *RDL29vJoin(New),
			*FString::Join(Replaced, TEXT(",")), Replaced.Num() > 0 ? TEXT(", ") : TEXT(""), Gold0, BaseGold);
	}
	return true;
}

bool ARDDungeonGenerator::RollRewardAt29(FName Source, const FVector& At, uint32 Seed, TArray<FName>& Things, int32& BaseGold)
{
	if (!Rewards29On() || !IsWildReady()) return false;
	const double Xm = At.X / 100.0, Ym = At.Y / 100.0;
	return RollReward29(Source, Wild->BiomeName(Wild->BiomeAt(Xm, Ym)), FMath::Clamp(Wild->TierAt(Xm, Ym), 1, RDGameTierMax), Seed, Things, BaseGold, &At);
}

// ================================================================================================ the contracts
void ARDDungeonGenerator::ContractReward29(int32 Id, const FContract15& C, const FVector& At)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !IsWildReady() || !PlayerCombat || C.Line < 0) return;
	const FString Key = FString::Printf(TEXT("rewards29:contract:%d"), Id);
	if (GI->Counters.Contains(Key)) return;          // (once a contract)
	const int32 Base0 = FMath::Max(FMath::RoundToInt(ContractGold15), 0);
	int32 Base = Base0;
	TArray<FName> Got;
	const FString Bn = Wild->BiomeName(Wild->BiomeAt(C.Lair.X, C.Lair.Y));
	if (!RollReward29(TEXT("contract"), Bn, C.Tier, HashCombine((uint32)Id, 0x2926u), Got, Base, &At)) return;
	// (the gold taken off the bounty, kept with the game (its counters are saved) for the board's line and its claim)
	GI->Counters.Add(Key, FMath::Max(Base0 - Base, 0));
	TArray<FName> Order; TMap<FName, int32> N;
	for (const FName& G : Got) { if (!N.Contains(G)) Order.Add(G); N.FindOrAdd(G)++; }
	for (const FName& G : Order) PlayerCombat->AddItem(G, N[G]);
	if (Order.Num() > 0)
	{
		LastFound = Order[0]; LastFoundList = Order; LastFoundTime = GetWorld()->GetTimeSeconds(); ItemsFound += Order.Num();
		PlayerCombat->ShowMessage(FString::Printf(TEXT("On the beast: %s (taken from its bounty)"),
			*FString::JoinBy(Order, TEXT(", "), [this](const FName& X) { return ItemShown29(X.ToString()); })));
		PlaySoundAt(TEXT("Player.Loot"), At);
	}
}

int32 ARDDungeonGenerator::ContractRewardOff29(int32 Id, const FContract15& C) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const int32* Off = GI ? GI->Counters.Find(FString::Printf(TEXT("rewards29:contract:%d"), Id)) : nullptr;
	if (!Off || *Off <= 0 || ContractGold15 <= 0.f) return 0;
	// (in the bounty's own scale: ContractGoldOf15's by the tier)
	return FMath::RoundToInt(*Off * (float)ContractGoldOf15(C) / ContractGold15);
}

// ================================================================================================ tests
float ARDDungeonGenerator::GetRewardShare29(const FString& Source, const FString& Biome, int32 Tier) const
{
	return RewardShare29(FName(*Source), Biome, Tier);
}

TArray<FString> ARDDungeonGenerator::TestRollRewards29(const FString& Source, const FString& Biome, int32 Tier, int32 Seed, int32 N, const FString& Things, int32 Gold, bool bAtPoint, double AtX, double AtY)
{
	// (N rewards of a source through the game's own hook, each from the same reward (Things "Item|n;...", Gold before the land's tier) on
	// the seed Seed mixed with its index: "share|<s>|biome|<b>|tier|<t>", then "<drawn 0/1>|<gold after>|<new,...>|<things after,...>"
	// each; bAtPoint: made at (AtX, AtY) m, the wilds' own checks with it)
	TArray<FString> Res;
	const int32 Gt = FMath::Clamp(Tier, 1, RDGameTierMax);
	Res.Add(FString::Printf(TEXT("share|%.4f|biome|%s|tier|%d"), RewardShare29(FName(*Source), Biome, Gt), *Biome, Gt));
	TArray<FName> Base;
	TArray<FString> Ts; Things.ParseIntoArray(Ts, TEXT(";"), true);
	for (const FString& T : Ts)
	{
		FString Nm, Cn;
		if (!T.Split(TEXT("|"), &Nm, &Cn)) { Nm = T; Cn = TEXT("1"); }
		if (FindItem(FName(*Nm)) < 0) continue;
		for (int32 K = 0; K < FMath::Max(1, FCString::Atoi(*Cn)); ++K) Base.Add(FName(*Nm));
	}
	const FVector P(AtX * 100.0, AtY * 100.0, IsWildReady() ? WildGroundZ(FVector(AtX * 100.0, AtY * 100.0, 0.0)) : 0.0);
	TGuardValue<bool> Quiet(bRewardTest29, true);
	for (int32 K = 0; K < FMath::Clamp(N, 0, 100000); ++K)
	{
		TArray<FName> Th = Base, New; int32 G = Gold;
		const bool bD = RollReward29(FName(*Source), Biome, Gt, HashCombine((uint32)Seed, (uint32)K * 2654435761u), Th, G, bAtPoint ? &P : nullptr, &New);
		Res.Add(FString::Printf(TEXT("%d|%d|%s|%s"), bD ? 1 : 0, G, *RDL29vJoin(New), *RDL29vJoin(Th)));
	}
	return Res;
}

FString ARDDungeonGenerator::GetRewardKindOf29(FName Item) const
{
	return RewardKind29(Item);
}
