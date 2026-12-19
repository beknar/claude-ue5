// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 19: loot tied to each place. Every
// structure (the 34 kinds of sites12.json) and every ruin (the 20 kinds of ruins12.json) has a list of its own of what its chests hold
// (SourceArt/list29/place_loot29.json, written by 978 placeloot into the generator's PlaceLoot29 as "<group>:<kind>|Item|min|max|chance;...").
// A wild container laid by a place's parts is noted with its group and kind as it is laid (NotePlaceBox29, by the key range the place's
// parts are laid under); opened, its things are a roll of its place's own line on a stream of its own (the old roll's stream is the box's
// alone and nothing after it reads it, so nothing else moves). rd.PlaceLoot29 0: the place's old string, exactly as before.
// The groups lair:, scenery: and tent: are noted as well and take a line when the json gives one (none yet: every other place keeps its
// old string).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29o, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDPlaceLoot29(TEXT("rd.PlaceLoot29"), 1,
		TEXT("the list of 2026-12-17, PR 19: a structure's or ruin's chest gives a roll of its place's own list (PlaceLoot29); 0: the place's old loot string, as before"));

	/** (the stream's salt: its own, apart from the box's old roll (0xF00D) and the recipe's (0x4EC1)) */
	constexpr uint32 RDL29oSalt = 0x2919u;

	/** a place's group by the key range its parts are laid under (LayWildParts' KeyBase), "" for one of no place */
	const TCHAR* RDL29oGroup(int64 KeyBase)
	{
		switch ((int32)(KeyBase >> 40))
		{
		case 3: return TEXT("ruin");
		case 4: return TEXT("lair");
		case 5: return TEXT("site");
		case 7: return TEXT("scenery");
		case 12: return TEXT("tent");
		default: return TEXT("");
		}
	}

	FString RDL29oJoin(const TArray<FName>& Names)
	{
		return FString::JoinBy(Names, TEXT(","), [](const FName& X) { return X.ToString(); });
	}
}

void ARDDungeonGenerator::NotePlaceBox29(int64 KeyBase, int64 Key, FName Kind)
{
	const TCHAR* Group = RDL29oGroup(KeyBase);
	if (!*Group || Kind.IsNone()) return;
	PlaceBoxKind29.Add(Key, FString::Printf(TEXT("%s:%s"), Group, *Kind.ToString()));
}

bool ARDDungeonGenerator::IsPlaceLoot29On() const
{
	return CVarRDPlaceLoot29.GetValueOnGameThread() != 0;
}

FString ARDDungeonGenerator::GetPlaceLoot29(const FString& Kind) const
{
	// ("site:mine" its group's line; a bare "mine" the first line of any group with that kind)
	const bool bGroup = Kind.Contains(TEXT(":"));
	for (const FString& L : PlaceLoot29)
	{
		FString Head, Rest;
		if (!L.Split(TEXT("|"), &Head, &Rest)) continue;
		if (bGroup ? Head == Kind : Head.EndsWith(TEXT(":") + Kind)) return Rest;
	}
	return FString();
}

FString ARDDungeonGenerator::GetPlaceBoxKind29(int64 Key) const
{
	const FString* Of = PlaceBoxKind29.Find(Key);
	return Of ? *Of : FString();
}

TArray<FString> ARDDungeonGenerator::RollPlaceLoot29(const FString& Kind, int32 Seed, int32 N) const
{
	// (N rolls of a place's line as a chest of it would give them, each on the place stream of the key Seed + i, at the world's origin
	// for its recipe's tier: "item,item,..." a roll)
	TArray<FString> Out;
	const FString Line = GetPlaceLoot29(Kind);
	if (Line.IsEmpty()) return Out;
	const uint32 WSeed = IsWildReady() ? (uint32)Wild->Seed : 0u;
	for (int32 I = 0; I < FMath::Clamp(N, 0, 10000); ++I)
	{
		const int64 K = (int64)Seed + I;
		TArray<FString> Ls; Line.ParseIntoArray(Ls, TEXT(";"), true);
		ResolveWildLoot14(Ls, FVector::ZeroVector, K);
		FRandomStream R((int32)HashCombine(GetTypeHash(K), RDL29oSalt ^ WSeed));
		Out.Add(RDL29oJoin(RollWildThings(Ls, R)));
	}
	return Out;
}

void ARDDungeonGenerator::ApplyPlaceLoot29(int64 Key, const FVector& At, TArray<FString>& Lines, TArray<FName>& Got)
{
	const FString* Of = PlaceBoxKind29.Find(Key);
	if (!Of) return;
	const FString Line = IsPlaceLoot29On() ? GetPlaceLoot29(*Of) : FString();
	if (!Line.IsEmpty())
	{
		TArray<FString> Mine; Line.ParseIntoArray(Mine, TEXT(";"), true);
		ResolveWildLoot14(Mine, At, Key);
		FRandomStream R((int32)HashCombine(GetTypeHash(Key), RDL29oSalt ^ (IsWildReady() ? (uint32)Wild->Seed : 0u)));
		Lines = MoveTemp(Mine);          // (the caller's "one at least" takes the place's first item)
		Got = RollWildThings(Lines, R);
	}
	const int32 bOwn = Line.IsEmpty() ? 0 : 1;
	LastPlaceLoot29 = FString::Printf(TEXT("%s|%lld|%d|%s"), **Of, Key, bOwn, *RDL29oJoin(Got));
	UE_LOG(LogRDList29o, Log, TEXT("RDPLACELOOT29 %s (%lld) %s: %s"), **Of, Key, bOwn ? TEXT("own list") : TEXT("old string"), *RDL29oJoin(Got));
}

bool ARDDungeonGenerator::ItemAllowed29(FName Name) const
{
	const int32 Ix = FindItem(Name);
	return Ix >= 0 && CaveItemAllowed16(Items[Ix]);
}
