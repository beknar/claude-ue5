// The user's list of 2026-12-28 (its plan docs/improvements34_plan.md), PR 10b: "are there any wilderness runs so that the classes can find any crafting
// materials they need for their class equipment?" RDRunSim.cpp's run out of doors, asked for on the map brokenspire with "mode": "wild":
//   {"hero", "seed" (the continent too: another seed is another world), "mode": "wild", "land": 1..30 (0: any tier's), "biome": "<name>" ("": any),
//    "minutes": 60 (of game time), "wall_minutes", "deaths", "steal": false (true: a lock is opened though someone would notice), "towns": true (her
//    recipes made at a town's stations half way and at the end), "kit", "dt", "difficulty", "keep_items", "commit"}
//   - she is put in the land asked for (the start line says where), then she walks. The places are the world's own lists (herb patches, veins, wood,
//     caches, scenery with something to gather, structures, farmsteads, ruins, camps, houses, villages); what lies there is what the game laid: piles,
//     uses, containers, the hidden collectibles, animals, the tables and ovens. Each is taken with F, as a player takes it, and only when F names it.
//   - autoplay (TickAutoplay) walks the points it is given, fights and drinks; it needs no set of rooms for that. The way over the land is this file's:
//     A* over the world's own ground (no water, no lava, no slope steeper than she walks), round what stands there by sweeps of her own size.
//   - what a player could not do is written: "travel" (another place of the land when nothing is left or ten minutes gave nothing; a town and back by
//     the map), "rescue" (she stood a minute; back to where she fell). A place she does not reach in its time is an "aside".
//   - not done: caves (another map), the structures' levers, climbs and wards (their chests: "held"), trades, talk, riding, swimming.
//   - the chunks of land are worked out on other threads by the real clock: two runs of one seed walk the same world but need not walk it alike.
#include "RD/RDRunSim.h"
#include "CollisionQueryParams.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDMistward.h"
#include "RD/RDTown.h"
#include "RD/RDWild.h"
#include "RD/RDList34h.h"
#include "Components/CapsuleComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDRunWild, Log, All);

namespace
{
	enum ERDWildGoal { RDWgNone, RDWgPlace, RDWgHers, RDWgPile, RDWgUse, RDWgBox, RDWgReward, RDWgAnimal, RDWgStation };
	const TCHAR* const RDWildGoalNames[] = { TEXT("none"), TEXT("place"), TEXT("hers"), TEXT("pile"), TEXT("use"), TEXT("box"), TEXT("reward"), TEXT("animal"), TEXT("table") };

	/** RDRunSim.cpp's RDRunFar: autoplay's goal while the pilot leads */
	const FVector RDWildRunFar(1e7, 1e7, 0.0);

	double RDWildRunRnd(double V, double To = 10.0) { return FMath::RoundToDouble(V * To) / To; }
	TSharedRef<FJsonObject> RDWildRunLine() { return MakeShared<FJsonObject>(); }
	FVector2D RDWildRunM(const FVector& L) { return FVector2D(L.X / 100.0, L.Y / 100.0); }
	FString RDWildRunKind(ERDItemKind K) { return StaticEnum<ERDItemKind>()->GetNameStringByValue((int64)K); }
	void RDWildRunCounts(const TSharedRef<FJsonObject>& O, const TCHAR* Key, const TMap<FString, int32>& M)
	{
		const TSharedRef<FJsonObject> S = MakeShared<FJsonObject>(); for (const TPair<FString, int32>& P : M) S->SetNumberField(P.Key, P.Value);
		O->SetObjectField(Key, S);
	}
	FString RDWildRunName(const FString& S) { return S.Replace(TEXT(" "), TEXT("")).Replace(TEXT("_"), TEXT("")).ToLower(); }

	/** the uses of the scenery that give something for nothing */
	bool RDWildRunGives(const FString& Use) { for (const TCHAR* D : { TEXT("do=loot"), TEXT("do=forage"), TEXT("do=fish"), TEXT("do=honey") }) if (Use.Contains(D)) return true; return false; }

	/** what F would do here that a gatherer does not want: another map, a trade, a talk, a climb, a door shut again */
	bool RDWildRunRefused(const FString& What)
	{
		for (const TCHAR* P : { TEXT("go down"), TEXT("ride"), TEXT("get off"), TEXT("climb"), TEXT("talk"), TEXT("speak"), TEXT("ask"), TEXT("close"), TEXT("step into"), TEXT("trade"), TEXT("buy"), TEXT("sell"),
			TEXT("leave an offering"), TEXT("bake"), TEXT("use the"), TEXT("rest"), TEXT("light"), TEXT("mend"), TEXT("pull"), TEXT("go up"), TEXT("enter"), TEXT("greet"), TEXT("see what"), TEXT("follow") }) if (What.StartsWith(P)) return true;
		return What.Contains(TEXT("lift"));
	}
}

/** the world's seed of a wild run (0: this game is none): a new game's continent is drawn from the clock, a run's from its job */
int32 RDRunWildSeed()
{
	static int32 Seed = -1; if (Seed >= 0) return Seed;
	Seed = 0; FString Text; TSharedPtr<FJsonObject> O; FString Mode;
	if (RDRunText(Text) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) && O.IsValid() && O->TryGetStringField(TEXT("mode"), Mode) && (Mode == TEXT("wild") || Mode == TEXT("campaign")))
	{ Seed = 1; O->TryGetNumberField(TEXT("seed"), Seed); Seed = FMath::Max(1, Seed); }
	return Seed;
}

void URDRunSim::ReadWild(const TSharedRef<FJsonObject>& O)
{
	O->TryGetNumberField(TEXT("land"), WildLand); O->TryGetStringField(TEXT("biome"), WildBiome); O->TryGetNumberField(TEXT("minutes"), WildMinutes);
	O->TryGetBoolField(TEXT("steal"), bWildSteal); O->TryGetBoolField(TEXT("towns"), bWildTowns);
	WildMinutes = FMath::Clamp(WildMinutes, 1.0, 1440.0);
}

// ================================================================================================ the land asked for
const TArray<FRDWildPlace>& URDRunSim::WildCell(int32 Of, FIntPoint C)
{
	if (const TArray<FRDWildPlace>* Had = WildCells.Find(FIntVector(C.X, C.Y, Of))) return *Had;
	if (WildCells.Num() > 20000) WildCells.Reset();
	TArray<FRDWildPlace> P; const FRDWildWorld& W = *Gen->Wild;
	if (Of == 0) { W.PoisIn(C, P); if (RDPools34Shown() != 0) P.RemoveAll([&W](const FRDWildPlace& Q) { return RDPool34Drowns(W, Q.At); }); } else if (Of == 1) W.SceneryIn(C, P); else if (Of == 2) W.SitesIn(C, P); else W.PlacesIn(C, P);
	return WildCells.Add(FIntVector(C.X, C.Y, Of), MoveTemp(P));
}

/** what a place is worth to a gatherer (0: nothing) and its name in the tallies */
float URDRunSim::WildWorth(const FRDWildPlace& P, FString& Src) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (P.Poi >= 0)
	{
		if (!G->WildPoiKinds.IsValidIndex(P.Poi) || G->IsWildPoiUsed(P.Id)) return 0.f;
		const FRDWildPoiKind& K = G->WildPoiKinds[P.Poi]; Src = TEXT("poi:") + K.Name.ToString();
		return K.Use == TEXT("resource") ? 2.5f : K.Use == TEXT("loot") ? 1.4f : K.Use == TEXT("guarded") ? 0.8f : 0.f;
	}
	if (P.Scenery >= 0)
	{
		if (!G->WildSceneryKinds.IsValidIndex(P.Scenery)) return 0.f;
		const FRDWildSceneryKind& K = G->WildSceneryKinds[P.Scenery]; Src = TEXT("scenery:") + K.Name.ToString();
		return K.Uses.ContainsByPredicate([](const FString& U) { return RDWildRunGives(U); }) ? 1.6f : !K.Loot.IsEmpty() ? 0.8f : 0.f;
	}
	if (P.Site >= 0) { Src = TEXT("site:") + (G->WildSiteKinds.IsValidIndex(P.Site) ? G->WildSiteKinds[P.Site].Name.ToString() : FString()); return 1.f; }
	Src = TEXT("place:") + P.Kind;
	return P.Kind == TEXT("farmstead") ? 1.2f : P.Kind == TEXT("ruins") || P.Kind == TEXT("camp") || P.Kind == TEXT("house") ? 0.9f : P.Kind == TEXT("village") || P.Kind == TEXT("ritual") ? 0.6f : 0.f;
}

/** is a point (m) in the land asked for */
bool URDRunSim::WildInLand(const FVector2D& P) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	return (WildLand <= 0 || G->GetWildTierAt((float)P.X, (float)P.Y) == WildLand) && (WildBiomeIx < 0 || G->Wild->BiomeAt(P.X, P.Y) == WildBiomeIx);
}

/** a point of the land asked for with something to gather round it, picked by the seed (never one she was at) */
bool URDRunSim::WildSeek(FVector2D& At)
{
	const ARDDungeonGenerator* G = Gen.Get(); const FRDWildWorld& W = *G->Wild;
	if (WildSpots.Num() == 0)
	{
		if (!WildBiome.IsEmpty())
		{
			for (int32 I = 0; I < W.Biomes.Num() && WildBiomeIx < 0; ++I) if (RDWildRunName(W.Biomes[I].Name) == RDWildRunName(WildBiome)) WildBiomeIx = I;
			if (WildBiomeIx < 0) return false;
		}
		// (a town's own ground is left out: 1.5 km clear of each, 700 m where the land has no other)
		for (const double Clear : { 1500.0, 700.0 })
		{
			for (double X = W.Xs + 375.0; X < W.Xn; X += 750.0)
				for (double Y = W.Yw + 375.0; Y < W.Ye; Y += 750.0)
				{
					double D = 1e12; const FVector2D P(X, Y);
					if (WildInLand(P) && (W.NearestTown(X, Y, D) < 0 || D > Clear)) WildSpots.Add(P);
				}
			if (WildSpots.Num() > 0) break;
		}
	}
	int32 Best = -1; FVector2D BestAt = FVector2D::ZeroVector;
	for (int32 Try = 0, Seen = 0; Try < 400 && Seen < 24 && WildSpots.Num() > 0 && Best < 8; ++Try)
	{
		FVector2D P = WildSpots[R.RandRange(0, WildSpots.Num() - 1)] + FVector2D(R.FRandRange(-350.f, 350.f), R.FRandRange(-350.f, 350.f));
		if (WildWas.ContainsByPredicate([&P](const FVector2D& Q) { return FVector2D::Distance(P, Q) < 1500.0; }) || !G->WildStandableNear(P, 60.0) || !WildInLand(P)) continue;
		++Seen; int32 N = 0; FString Src;
		const FIntPoint C = W.PoiCellOf(P.X, P.Y), Cs = W.SceneryCellOf(P.X, P.Y);
		for (int32 I = -4; I <= 4; ++I) for (int32 J = -4; J <= 4; ++J) for (const FRDWildPlace& Q : WildCell(0, C + FIntPoint(I, J))) if (WildWorth(Q, Src) >= 1.4f) ++N;
		for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J) for (const FRDWildPlace& Q : WildCell(1, Cs + FIntPoint(I, J))) if (WildWorth(Q, Src) >= 1.4f) ++N;
		if (N > Best) { Best = N; BestAt = P; }
	}
	if (Best < 0) return false;
	At = BestAt; WildWas.Add(At); return true;
}

/** the run's beginning: she is put in the land; false: this world has none of it */
bool URDRunSim::WildBegin(FString& Why)
{
	ARDDungeonGenerator* G = Gen.Get(); FVector2D At;
	if (StartAt.IsSet()) At = *StartAt / 100.0;
	else if (!WildSeek(At)) { Why = FString::Printf(TEXT("this world has no such land: tier %d, biome %s"), WildLand, WildBiome.IsEmpty() ? TEXT("any") : *WildBiome); return false; }
	if (!G->WildPutDownNear(At)) { Why = TEXT("she could not be put in the land"); return false; }
	WildT0 = LastNow; WildGainT = LastNow; WildNextTown = bWildTowns ? LastNow + WildMinutes * 30.0 : 1e18; WildLast = Her->GetActorLocation(); Open = WildTierHere();
	return true;
}

int32 URDRunSim::WildTierHere() const { const FVector2D P = RDWildRunM(Her->GetActorLocation()); return Gen->GetWildTierAt((float)P.X, (float)P.Y); }

/** where she is, on a line: metres, land, climate */
void URDRunSim::WildWhere(const TSharedRef<FJsonObject>& O, const FVector& L) const
{
	const FVector2D P = RDWildRunM(L); O->SetNumberField(TEXT("x"), FMath::RoundToDouble(P.X)); O->SetNumberField(TEXT("y"), FMath::RoundToDouble(P.Y));
	O->SetStringField(TEXT("biome"), Gen->IsInTownWalls(L) ? FString(TEXT("a town")) : Gen->Wild->BiomeName(Gen->Wild->BiomeAt(P.X, P.Y)));
}

void URDRunSim::WildStart(const TSharedRef<FJsonObject>& O) const
{
	const FRDWildWorld& W = *Gen->Wild;
	O->SetNumberField(TEXT("land"), WildLand); O->SetStringField(TEXT("asked_biome"), WildBiome); O->SetNumberField(TEXT("minutes"), WildMinutes); O->SetBoolField(TEXT("steal"), bWildSteal);
	O->SetNumberField(TEXT("world"), (double)W.Seed); O->SetBoolField(TEXT("put"), true); O->SetNumberField(TEXT("locks"), Gen->bWildLocks14 ? 1 : 0); WildWhere(O, Her->GetActorLocation());
	double D = 0.0; if (const int32 T = W.NearestTown(WildLast.X / 100.0, WildLast.Y / 100.0, D); T >= 0) { O->SetStringField(TEXT("town"), W.Towns[T].Name); O->SetNumberField(TEXT("town_km"), RDWildRunRnd(D / 1000.0)); }
}

/** carried by the pilot to another place, as nobody walks: always said */
bool URDRunSim::WildMove(double Now, const FString& Why, const FVector2D* To)
{
	ARDDungeonGenerator* G = Gen.Get(); FVector2D At; const FVector Was = Her->GetActorLocation();
	if (To) At = *To; else if (CampWalks35()) At = CampRoadOn35(500.0); else if (!WildSeek(At)) return false;          // (on the way along a road: farther on it)
	Cb->BreakOffMoves(); if (!G->WildPutDownNear(At)) return false;
	CampKm35(FVector::Dist2D(Was, Her->GetActorLocation()) / 100000.0);
	const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("why"), Why); O->SetNumberField(TEXT("km"), RDWildRunRnd(FVector::Dist2D(Was, Her->GetActorLocation()) / 100000.0, 100.0)); WildWhere(O, Her->GetActorLocation());
	Emit(TEXT("travel"), O, true); ++WildMoves; WildLanded(Now);
	return true;
}

/** she stands somewhere else than a step ago */
void URDRunSim::WildLanded(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); const FVector L = Her->GetActorLocation();
	WGoal = FWildGoal(); WildLast = MovedAt = L; MovedT = Now; bRepath = true; NextGoal = Now + 1.0; WildLowT = 0.0; WildNoneT = 0.0; WildDetour = 0.0; G->AutoplayPath = { L }; G->AutoplayGoal = RDWildRunFar;
}

// ================================================================================================ what is found
/** the item line's own part: from what, where; and the tally of it */
void URDRunSim::WildFound(const TMap<FName, int32>& Got, const TSharedRef<FJsonObject>& O)
{
	const ARDDungeonGenerator* G = Gen.Get(); const FVector L = Her->GetActorLocation();
	const FString From = LastNow - WildSrcT < 2.6 ? WildSrc : FString(TEXT("not known"));
	O->SetStringField(TEXT("from"), From); if (!WildPlace.IsEmpty()) O->SetStringField(TEXT("place"), WildPlace); WildWhere(O, L);
	const TSharedRef<FJsonObject> Ks = RDWildRunLine();
	for (const TPair<FName, int32>& P : Got)
	{
		if (const int32 Ix = G->FindItem(P.Key); Ix >= 0) Ks->SetStringField(P.Key.ToString(), RDWildRunKind(G->Items[Ix].Kind));
		WildGot.FindOrAdd(P.Key.ToString()).FindOrAdd(From) += P.Value;
	}
	O->SetObjectField(TEXT("kinds"), Ks); ++WildFinds; WildGainT = LastNow; WildDry = 0;
}

void URDRunSim::WildFrom(const FString& Src, double Now) { WildSrc = Src; WildSrcT = Now; }

/** a pile's source: the point of interest it was laid for, else what F calls it */
FString URDRunSim::WildPileSrc(const ARDLootPile* P) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (P->bHers) return TEXT("her own");
	if (P->WildKey < -1)
		for (const ARDDungeonGenerator::FRDWildPoiLive& X : G->WildPoiLive) if (-((int64)X.Id + 2) == P->WildKey && G->WildPoiKinds.IsValidIndex(X.Kind)) return TEXT("poi:") + G->WildPoiKinds[X.Kind].Name.ToString();
	if (P->bHarvest)
	{
		for (const ARDWildAnimal* A : G->WildAnimals) if (IsValid(A) && A->IsDead() && FVector::Dist2D(A->GetActorLocation(), P->GetActorLocation()) < 300.f && G->WildFauna.IsValidIndex(A->Def)) return TEXT("animal:") + G->WildFauna[A->Def].Name.ToString();
		for (const ARDDungeonGenerator::FRDWildFarmRec& F : G->WildFarms)
			for (const TWeakObjectPtr<ARDTownAnimal>& A : F.Animals)
				if (A.IsValid() && A->IsDead14() && FVector::Dist2D(A->GetActorLocation(), P->GetActorLocation()) < 300.f && G->TownAnimals.IsValidIndex(A->Def)) return TEXT("animal:") + G->TownAnimals[A->Def].Name.ToString();
		return TEXT("kill");
	}
	return P->Owner14.IsEmpty() ? TEXT("pile") : TEXT("a body");
}

/** what every step looks at: the fight, her death, the things, the distance; a second: where she is; a minute: a line */
void URDRunSim::WildWatch(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); const FIntPoint Sc = G->WorldToSection(L);
	WatchFight(Now);
	if (C->IsDead() && !bWasDead) { WildFellAt = L; WildBack = 1; WildTown = 0; }
	WatchDeath(Now, L, Sc);
	if (const float D = FVector::Dist2D(L, WildLast); D < 500.f) WildWalked += D; WildLast = L;
	// (autoplay takes a harvest or a pile by itself where no foe is near: its words, and the pile that lay there the step before)
	if (const int32 N = G->AutoplayStats.FindRef(TEXT("opened")); N != WildOpened) { WildOpened = N; ++WildF; if (Now - WildSrcT > 0.3) WildFrom(WildNear.IsEmpty() ? G->AutoplayDoing : WildNear, Now); }
	WildNear.Reset(); { float Bd = 260.f; for (const ARDLootPile* P : G->LootPiles) if (IsValid(P)) if (const float D = FVector::Dist2D(P->GetActorLocation(), L); D < Bd) { Bd = D; WildNear = WildPileSrc(P); } }
	if (Now >= NextHalf && !bCrafting) { NextHalf = Now + 0.5; if (!C->IsDead()) WatchThings(true); WatchCounts(); }
	if (Now < NextSecond) return;
	NextSecond = Now + 1.0; Open = WildTierHere(); SayTrail(Now, L);
	int32 Piles = 0; for (const ARDLootPile* P : G->LootPiles) if (IsValid(P) && P->bHers) ++Piles;
	if (Piles < HerPiles) { const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetNumberField(TEXT("left"), Piles); Emit(TEXT("pile"), O, true); NoWear.Reset(); }
	HerPiles = Piles;
	const FString Bio = G->IsInTownWalls(L) ? FString(TEXT("a town")) : G->Wild->BiomeName(G->Wild->BiomeAt(L.X / 100.0, L.Y / 100.0)); WildSecs.FindOrAdd(FString::Printf(TEXT("%s t%d"), *Bio, Open))++;
	if (WGoal.Kind == RDWgNone && !WildPlace.IsEmpty() && FVector::Dist2D(L, WildPlaceAt) > 9000.f) WildPlace.Reset();
	if (Now >= NextCould)
	{
		// (what she can make from here on, were she at its station: the first time each)
		NextCould = Now + 5.0;
		if (const URDGameInstance* GI = URDGameInstance::Of(G)) for (; WildKnown < GI->KnownRecipes.Num(); ++WildKnown) { const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("item"), GI->KnownRecipes[WildKnown].ToString()); O->SetStringField(TEXT("place"), WildPlace); Emit(TEXT("learned"), O); }
		for (const FRDRecipe& Rc : G->Recipes)
			if (const FString N = Rc.Item.ToString(); !CouldMake.Contains(N) && !Rc.Parts.ContainsByPredicate([C](const FRDRecipePart& Pt) { return C->PartHave(Pt) < Pt.Count; }) && G->RecipeRefusal(Rc).IsEmpty())
			{
				CouldMake.Add(N, Open); const FName St = G->RecipeStation(Rc);
				const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("item"), N); O->SetStringField(TEXT("station"), St.IsNone() ? FString(TEXT("Anvil")) : St.ToString()); O->SetNumberField(TEXT("of_tier"), Rc.Tier); Emit(TEXT("could"), O);
			}
	}
	if (Now >= NextAt)
	{
		NextAt = Now + 60.0; const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetNumberField(TEXT("hp"), RDWildRunRnd(C->GetHealth() / FMath::Max(C->GetMaxHealth(), 1.f), 100.0)); O->SetNumberField(TEXT("deaths"), AllDeaths);
		O->SetStringField(TEXT("goal"), FString::Printf(TEXT("%s %s"), RDWildGoalNames[WGoal.Kind], *WGoal.Src)); O->SetStringField(TEXT("doing"), G->AutoplayDoing); O->SetNumberField(TEXT("wall_s"), RDWildRunRnd(FPlatformTime::Seconds() - StartWall));
		WildWhere(O, L); O->SetNumberField(TEXT("walked_m"), FMath::RoundToDouble(WildWalked / 100.0)); O->SetNumberField(TEXT("finds"), WildFinds); O->SetNumberField(TEXT("materials"), WildGot.Num()); O->SetNumberField(TEXT("could"), CouldMake.Num());
		O->SetNumberField(TEXT("hour"), RDWildRunRnd(G->GetTownHour())); O->SetNumberField(TEXT("pilot_s"), RDWildRunRnd(OwnWall)); O->SetNumberField(TEXT("chunks"), G->WildChunks.Num()); O->SetNumberField(TEXT("actors"), GetWorld()->GetActorCount());
		Emit(TEXT("at"), O);
	}
}

/** the run's whole, before its end line */
void URDRunSim::WildEnd()
{
	const ARDDungeonGenerator* G = Gen.Get(); if (!G) return;
	const TSharedRef<FJsonObject> O = RDWildRunLine(), Fd = RDWildRunLine(), Ks = RDWildRunLine(), Bs = RDWildRunLine();
	for (const TPair<FString, TMap<FString, int32>>& P : WildGot)
	{
		RDWildRunCounts(Fd, *P.Key, P.Value);
		if (const int32 Ix = G->FindItem(FName(*P.Key)); Ix >= 0) Ks->SetStringField(P.Key, RDWildRunKind(G->Items[Ix].Kind));
	}
	O->SetObjectField(TEXT("found"), Fd); O->SetObjectField(TEXT("kinds"), Ks); O->SetNumberField(TEXT("finds"), WildFinds); O->SetNumberField(TEXT("walked_m"), FMath::RoundToDouble(WildWalked / 100.0)); O->SetNumberField(TEXT("travels"), WildMoves);
	RDWildRunCounts(O, TEXT("places"), WildVisits); RDWildRunCounts(O, TEXT("given_up"), WildMissed); RDWildRunCounts(O, TEXT("f"), WildPressed); O->SetNumberField(TEXT("f_all"), WildF); RDWildRunCounts(O, TEXT("boxes"), WildBoxes); RDWildRunCounts(O, TEXT("seconds"), WildSecs);
	Bs->SetNumberField(TEXT("cold"), G->WildColdMeter15.Bites); Bs->SetNumberField(TEXT("heat"), G->WildHeatMeter15.Bites); O->SetObjectField(TEXT("climate_bites"), Bs);
	Emit(TEXT("wild"), O, true);
}

// ================================================================================================ the pilot
void URDRunSim::WildPlay(double Now, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	WildWatch(Now);
	C->bInventoryPausesGame = false;
	if (G->IsTownPanelOpen()) G->CloseTownPanel();          // (an open panel stops the generator's own step)
	if ((IsCampaign35() ? TierDeaths : AllDeaths) >= DeathCap) { EndRun(TEXT("not reached: deaths")); return; }          // (in a long run: the leg's)
	// (the end: the last visit to a town's stations has eight minutes of its own)
	if (Now - WildT0 > WildMinutes * 60.0 + 480.0) { EndRun(TEXT("time")); return; }
	if (C->IsDead()) { bCrafting = false; G->bAutoplay = true; HoldUntil = 0.0; return; }
	if (bCrafting) { CraftTick(Now); return; }
	// (a lock being picked: she stands by it)
	if (HoldUntil > 0.0) { if (Now < HoldUntil && !FoeNear(500.f)) { MovedT = Now; WildSrcT = Now; return; } HoldUntil = 0.0; G->bAutoplay = true; bRepath = true; }
	if (!G->bAutoplay) { G->bAutoplayIgnorePlayer = true; G->StartAutoplay(0.f, false); G->AutoplayGoal = RDWildRunFar; G->AutoplayPath = { Her->GetActorLocation() }; bRepath = true; }
	if (BlockUntil > 0.0 && (Now >= BlockUntil || !C->IsBlocking())) { C->SetBlocking(false); C->SetScriptedOnly(false); BlockUntil = 0.0; }
	const bool bFoe = G->AutoplayFoe.IsValid() && !G->AutoplayFoe->IsDead();
	if (bFoe) { if (Now >= NextAid) { NextAid = Now + 0.25; Aids(Now); } }
	else if (Now >= NextUpkeep && !C->IsAttacking() && !C->IsRolling()) { NextUpkeep = Now + 1.0; Upkeep(Now); }
	WildSteer(Now, Dt);
}

void URDRunSim::WildDrop(double Now, const TCHAR* Why, double AsideFor)
{
	if (WGoal.Kind != RDWgNone && Why)
	{
		FAside& A = Aside.FindOrAdd(WGoal.Key); ++A.Times; A.Until = Now + AsideFor * FMath::Min(A.Times, 5); WildMissed.FindOrAdd(WGoal.Src)++;
		const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("goal"), RDWildGoalNames[WGoal.Kind]); O->SetStringField(TEXT("key"), WGoal.Key); O->SetStringField(TEXT("src"), WGoal.Src); O->SetStringField(TEXT("why"), Why); O->SetNumberField(TEXT("times"), A.Times);
		O->SetNumberField(TEXT("off_m"), RDWildRunRnd(FVector::Dist2D(WGoal.At, Her->GetActorLocation()) / 100.0)); WildWhere(O, WGoal.At); Emit(TEXT("aside"), O);
	}
	else if (WGoal.Kind != RDWgNone) WildDone.Add(WGoal.Key);
	WGoal = FWildGoal(); NextGoal = 0.0; bRepath = true;
}

/** put down where she could have walked to: near where she stands, each time in a row farther off; or beside At */
void URDRunSim::WildRescue(double Now, const FString& Why, const FVector* At)
{
	ARDDungeonGenerator* G = Gen.Get(); ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return;
	const FVector L = Ch->GetActorLocation(); FVector2D To = RDWildRunM(At ? *At : L);
	RescueRow = Now - LastRescueT < 240.0 && FVector::Dist2D(L, LastRescueAt) < 5000.f ? RescueRow + 1 : 0;
	if (!At) { const double A = R.FRandRange(0.f, 2.f * PI); To += FVector2D(FMath::Cos(A), FMath::Sin(A)) * (12.0 + 25.0 * RescueRow); } else To += FVector2D(2.5, 0.0);
	++Rescues; ++TierRescues; Cb->BreakOffMoves(); const bool bPut = G->WildPutDownNear(To);
	const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("why"), Why); O->SetStringField(TEXT("from"), FString::Printf(TEXT("%.0f,%.0f,%.0f"), L.X, L.Y, L.Z)); O->SetBoolField(TEXT("put"), bPut); O->SetNumberField(TEXT("moved_m"), RDWildRunRnd(FVector::Dist(L, Ch->GetActorLocation()) / 100.0));
	O->SetStringField(TEXT("goal"), FString::Printf(TEXT("%s %s"), RDWildGoalNames[WGoal.Kind], *WGoal.Src)); O->SetStringField(TEXT("doing"), G->AutoplayDoing); WildWhere(O, Ch->GetActorLocation()); Emit(TEXT("rescue"), O, true);
	Cb->ForgetFall(); LastRescueAt = Ch->GetActorLocation(); LastRescueT = Now;
	if (!At) WildDrop(Now, TEXT("rescued"), 300.0);
	const FWildGoal Kept = WGoal; WildLanded(Now); if (At) WGoal = Kept;
}

/** is the ground under a point there to be walked on (its chunk made, its collision cooked) */
bool URDRunSim::WildGroundIn(const FVector& P) const
{
	if (Gen->IsInTownWalls(P)) return true;
	const float Z = Gen->WildGroundZ(P); FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDWildRunGround), false, Her.Get());
	return GetWorld()->LineTraceSingleByChannel(H, FVector(P.X, P.Y, Z + 400.f), FVector(P.X, P.Y, Z - 400.f), ECC_Pawn, Q);
}

/** room for her along the ground from here toward a point, a step's height left out */
bool URDRunSim::WildClear(const FVector& From, const FVector& Dir, float Far) const
{
	const ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return true;
	const float Rad = Ch->GetCapsuleComponent()->GetScaledCapsuleRadius(), Half = Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Low = Ch->GetCharacterMovement()->MaxStepHeight + 8.f, H = FMath::Max(Half - Low * 0.5f, Rad);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDWildRunClear), false, Ch); for (const ARDMonster* M : Gen->GetMonsters()) if (IsValid(M)) Q.AddIgnoredActor(M);
	const float Lift = FMath::Max(0.f, From.Z - Half - Gen->WildGroundZ(From));          // (on a floor or a plinth: that much over the land)
	FVector A(From.X, From.Y, From.Z - Half + Low + H);
	for (float D = 0.f; D < Far;)
	{
		D = FMath::Min(D + 120.f, Far); FVector B = From + Dir * D; B.Z = Gen->WildGroundZ(B) + (Lift < 60.f ? 0.f : Lift) + Low + H; FHitResult Hit;
		if (GetWorld()->SweepSingleByChannel(Hit, A, B, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rad - 2.f, H), Q) && (Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.6f)) return false;
		A = B;
	}
	return true;
}

/** the way over the land: A* on the world's ground, straight over what is flat and dry; what it could not reach: its nearest point. Left: metres from the way's end to the goal */
bool URDRunSim::WildPath(const FVector& L, const FVector& To, TArray<FVector>& Out, double& Left) const
{
	Out.Reset(); const FRDWildWorld& W = *Gen->Wild; const FVector2D A = RDWildRunM(L), B = RDWildRunM(To); const double Far = FVector2D::Distance(A, B);
	if (Far < 9.0) { Out.Add(To); Left = 0.0; return true; }
	const double Cell = Far < 160.0 ? 4.0 : Far < 500.0 ? 7.0 : 12.0;
	struct FNode { double G = 1e18; FIntPoint From = FIntPoint::ZeroValue; float H = 0.f; float Pay = -2.f; bool bShut = false; };
	struct FOpen { double F; int32 N; FIntPoint C; bool operator<(const FOpen& O) const { return F != O.F ? F < O.F : N < O.N; } };
	TMap<FIntPoint, FNode> Ns; TArray<FOpen> Heap; int32 Count = 0;
	auto At = [&](FIntPoint C) { return A + FVector2D(C.X, C.Y) * Cell; };
	// (Pay: what a cell costs beside its length; below 0: not to be walked)
	auto Look = [&](FIntPoint C) -> FNode&
	{
		FNode& N = Ns.FindOrAdd(C); if (N.Pay > -1.5f) return N;
		const FVector2D P = At(C); FRDWSample S; W.Sample(P.X, P.Y, S, false); N.H = S.H; N.Pay = 1.f;
		if (S.WaterKind != 0) N.Pay = S.Water - S.H > 0.7f ? -1.f : 3.f;          // (she wades to the thigh; swimming is not the pilot's)
		if (S.Lava > 0.02f || W.LavaAt29(P.X, P.Y, 3.f)) N.Pay = -1.f;
		else if (N.Pay > 0.f && S.Road > 0.5f) N.Pay = 0.85f;
		if (C != FIntPoint::ZeroValue && FVector2D::Distance(P, B) > Cell * 1.5 && Gen->IsInTownWalls(FVector(P.X * 100.0, P.Y * 100.0, 0.0))) N.Pay = -1.f;
		return N;
	};
	Look(FIntPoint::ZeroValue).G = 0.0; Heap.HeapPush({ Far, Count++, FIntPoint::ZeroValue });
	FIntPoint Best = FIntPoint::ZeroValue; double BestD = Far; bool bThere = false;
	while (Heap.Num() > 0 && Ns.Num() < 9000)
	{
		FOpen O; Heap.HeapPop(O, EAllowShrinking::No); { FNode& N = Ns[O.C]; if (N.bShut) continue; N.bShut = true; }
		const double D = FVector2D::Distance(At(O.C), B); if (D < BestD) { BestD = D; Best = O.C; }
		if (D < Cell) { bThere = true; break; }
		const double G0 = Ns[O.C].G; const float H0 = Ns[O.C].H;
		for (int32 I = -1; I <= 1; ++I)
			for (int32 J = -1; J <= 1; ++J)
			{
				if (I == 0 && J == 0) continue;
				const FIntPoint C = O.C + FIntPoint(I, J); const FNode& T = Look(C); if (T.bShut || T.Pay < 0.f) continue;
				const double Step = Cell * (I != 0 && J != 0 ? UE_DOUBLE_SQRT_2 : 1.0), Slope = FMath::Abs(T.H - H0) / Step; if (Slope > 0.75) continue;
				const double Ng = G0 + Step * T.Pay * (1.0 + 2.5 * Slope); if (Ng >= T.G) continue;
				FNode& N = Ns[C]; N.G = Ng; N.From = O.C; Heap.HeapPush({ Ng + FVector2D::Distance(At(C), B), Count++, C });
			}
	}
	Left = bThere ? 0.0 : BestD; if (!bThere && BestD > Far - 15.0) return false;
	TArray<FIntPoint> Way; for (FIntPoint C = Best; C != FIntPoint::ZeroValue; C = Ns[C].From) Way.Insert(C, 0);
	for (int32 K = 0; K < Way.Num(); ++K)
	{
		// (a point where the way turns, and one each 40 m: a long leg is swept and streamed bit by bit)
		if (K + 1 < Way.Num() && K > 0 && Way[K + 1] - Way[K] == Way[K] - Way[K - 1] && K % 6 != 0) continue;
		const FVector2D P = At(Way[K]); Out.Add(FVector(P.X * 100.0, P.Y * 100.0, W.ToZ(Ns[Way[K]].H)));
	}
	if (bThere) { if (Out.Num() > 0 && FVector::Dist2D(Out.Last(), To) < Cell * 100.0) Out.Pop(); Out.Add(To); }
	return Out.Num() > 0;
}

/** the way into a wild house: to its first door's foot, over its sill, then on */
void URDRunSim::WildIndoors(const FVector& To, const FVector& L, TArray<FVector>& Out) const
{
	auto In = [](const ARDWildChunk::FHouse& H, const FVector& P) { const FVector D = FRotator(0.f, -H.Yaw, 0.f).RotateVector(P - H.C); return FMath::Abs(D.X) < H.H.X && FMath::Abs(D.Y) < H.H.Y; };
	for (const auto& Kv : Gen->WildChunks)
		if (const ARDWildChunk* Wc = Kv.Value; IsValid(Wc) && Wc->bNear)
			for (const ARDWildChunk::FHouse& H : Wc->Houses)
			{
				if (!H.bDoor15) continue; const bool bTo = In(H, To), bHere = In(H, L); if (bTo == bHere) continue;
				const FVector Foot = H.DoorFoot29.IsNearlyZero() ? H.DoorOut15 : H.DoorFoot29;
				if (bTo) { if (Out.Num() > 0) Out.Pop(); Out.Append({ Foot, H.DoorIn15, To }); } else Out.Insert({ H.DoorIn15, Foot }, 0);
				return;
			}
}

void URDRunSim::WildSteer(double Now, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); ACharacter* Ch = Cast<ACharacter>(Her.Get());
	ARDMonster* Foe = G->AutoplayFoe.IsValid() && !G->AutoplayFoe->IsDead() ? G->AutoplayFoe.Get() : nullptr;
	// ---- alive again in a town's square: back to where she fell, or, that place being her death too often, elsewhere in the land
	if (WildBack > 0)
	{
		if (WildBack == 1) { WildBack = 2; WildWait = Now + 2.0; return; }
		if (Now < WildWait || G->bTownLoading) return;
		WildBack = 0; NextTrail = Now + 1.0; WGoal = FWildGoal();
		if (IsAside(TEXT("pile"), Now)) { if (!WildMove(Now, TEXT("after her deaths there: another place of the land"))) EndRun(TEXT("no more of this land")); return; }
		// (60 m short of it: what killed her stands there)
		const float A = R.FRandRange(0.f, 2.f * PI); const FVector Off = WildFellAt + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 6000.f; WildRescue(Now, TEXT("back from the town after her death"), &Off); return;
	}
	// ---- under the land, or no ground made there yet
	if (!G->IsInTownWalls(L) && L.Z < G->WildGroundZ(L) - 400.f) { if (WildLowT <= 0.0) WildLowT = Now; else if (Now - WildLowT > 3.0) { WildRescue(Now, TEXT("under the ground"), nullptr); } return; }
	WildLowT = 0.0;
	if (FVector::Dist2D(L, MovedAt) > 150.f || Now < RestUntil) { MovedAt = L; MovedT = Now; }
	if (Now - MovedT > 60.0 && Now - C->LastHurtTime > 30.0 && Now - Fight.LastBlow > 30.0) { if (WildTown > 0) { WildTown = 9; MovedT = Now; } else WildRescue(Now, TEXT("has not moved for a minute"), nullptr); return; }
	if (Foe) { WatchFoe(Now, Foe, L); return; }
	if (bWasFoe) { bWasFoe = false; bRepath = true; G->AutoplayGoal = RDWildRunFar; }
	if (WildTown > 0) { WildTowns(Now); return; }
	G->AutoplayDoing.Reset();
	// ---- its feet stuck (autoplay gave the way up): a jump and the other side, the fourth time another goal
	if (G->AutoplayGoal != RDWildRunFar) { if (WGoal.Kind != RDWgNone && ++WGoal.Stuck >= 4) WildDrop(Now, TEXT("stuck"), 300.0); if (Ch) Ch->Jump(); WildSide = -WildSide; bRepath = true; }
	G->AutoplayGoal = RDWildRunFar; G->bAutoplayHunting = false; G->AutoplayGoalKind = 0; G->AutoplayPrey = nullptr;
	if (RestForMana(Now, L)) return;
	// ---- the time is up, or the half of it: what she can make made at a town's stations
	const bool bUp = Now - WildT0 > WildMinutes * 60.0;
	if (bUp || Now >= WildNextTown) { WildNextTown = 1e18; if (bWildTowns && WildToTown(Now)) return; if (bUp) { EndRun(TEXT("time")); return; } }
	// ---- ten minutes without a find
	if (Now - WildGainT > 600.0)
	{
		WildGainT = Now; if (++WildDry > 3) { EndRun(TEXT("nothing found at four places in a row")); return; }
		if (!WildMove(Now, TEXT("ten minutes without a find"))) EndRun(TEXT("no more of this land")); return;
	}
	if (WGoal.Kind != RDWgNone)
	{
		WGoal.Left -= Dt;
		if (WGoal.Left <= 0.0) WildDrop(Now, TEXT("time"), 900.0); else WildWork(Now, L);
		if (bCrafting || HoldUntil > 0.0 || bFinished) return;
	}
	if (WildHold > 0.0) { G->AutoplayPath = { L }; if (Now < WildHold) return; WildHold = 0.0; bRepath = true; }
	if (WGoal.Kind == RDWgNone)
	{
		if (Now >= NextGoal) { WildPick(Now, L); NextGoal = Now + 1.0; }
		if (WGoal.Kind != RDWgNone) WildNoneT = 0.0;
		else if (WildNoneT <= 0.0) WildNoneT = Now;
		else if (Now - WildNoneT > 15.0) { WildNoneT = 0.0; if (!WildMove(Now, TEXT("nothing left to gather here"))) EndRun(TEXT("no more of this land")); return; }
	}
	else if (bRepath || G->AutoplayPath.Num() == 0)
	{
		bRepath = false; TArray<FVector> P; double Left = 0.0;
		if (FVector::Dist2D(WGoal.At, L) < 80.f) P = { L };
		else if (!WildPath(L, WGoal.At, P, Left)) { WildDrop(Now, TEXT("no way over the land"), 1800.0); return; }
		else WildIndoors(WGoal.At, L, P);
		G->AutoplayPath = MoveTemp(P);
	}
	if (G->AutoplayPath.Num() == 0) { G->AutoplayPath = { L }; return; }
	// ---- what stands before her: round it; no ground before her yet: she waits for it
	if (Now < WildNextLook) return;
	WildNextLook = Now + 0.25; const FVector Next = G->AutoplayPath[0]; const float Far = FVector::Dist2D(Next, L); if (Far < 90.f) return;
	const FVector Dir = (Next - L).GetSafeNormal2D();
	if (!WildGroundIn(L + Dir * FMath::Min(Far, 900.f)) || !WildGroundIn(L)) { WildHold = Now + 1.0; G->AutoplayPath = { L }; return; }
	if (WildDoorAhead(Now, L, Dir)) return;
	if (Now < WildDetour || WildClear(L, Dir, FMath::Min(Far, 320.f))) return;
	for (const float Turn : { 35.f, 60.f, 90.f, 125.f })
		for (const float Side : { WildSide, -WildSide })
		{
			const FVector D = Dir.RotateAngleAxis(Turn * Side, FVector::UpVector); if (!WildClear(L, D, 330.f)) continue;
			FVector P = L + D * 320.f; FRDWSample S; G->Wild->Sample(P.X / 100.0, P.Y / 100.0, S, false); if ((S.WaterKind != 0 && S.Water - S.H > 0.7f) || S.Lava > 0.02f) continue;
			WildSide = Side; WildDetour = Now + 1.0; G->AutoplayPath.Insert(P, 0); return;
		}
}

/** a house's door or a palisade's gate shut before her: opened, as a player does */
bool URDRunSim::WildDoorAhead(double Now, const FVector& L, const FVector& Dir)
{
	ARDDungeonGenerator* G = Gen.Get(); int32 I = -1; ARDWildChunk* Wc = G->WildDoorNear(L, 190.f, I); if (!Wc || !Wc->Doors.IsValidIndex(I) || Now < WildDoorT) return false;
	const ARDWildChunk::FDoor& D = Wc->Doors[I]; if (D.bBox || D.Target > 0.5f || FVector::DotProduct((D.At - L).GetSafeNormal2D(), Dir) < 0.5) return false;
	if (const FString What = G->DescribeNearest(L, 260.f); !What.StartsWith(TEXT("open"))) return false;
	WildDoorT = Now + 2.0; WildPressed.FindOrAdd(G->InteractNearest(L, 260.f))++; ++WildF; G->AutoplayPath.Insert(L, 0); WildDetour = Now + 1.0; return true;
}

// ================================================================================================ what she goes for
void URDRunSim::WildPick(double Now, const FVector& L)
{
	ARDDungeonGenerator* G = Gen.Get(); const FVector2D Lm = RDWildRunM(L); const URDGameInstance* GI = URDGameInstance::Of(G);
	FWildGoal Best; double Bs = 1e18;
	auto Try = [&](int32 Kind, const FString& Key, const FString& Src, const FVector& At, float Weight) -> bool
	{
		if (WildDone.Contains(Key) || IsAside(Key, Now)) return false;
		const double S = (FVector::Dist2D(At, L) / 100.0 + 4.0) / FMath::Max(Weight, 0.05f); if (S >= Bs) return false;
		Bs = S; Best = FWildGoal(); Best.Kind = Kind; Best.Key = Key; Best.Src = Src; Best.At = At; return true;
	};
	// ---- what lies there now, within 150 m
	for (ARDLootPile* P : G->LootPiles)
	{
		if (!IsValid(P)) continue; const FVector At = P->GetActorLocation(); const float D = FVector::Dist2D(At, L); if (D > (P->bHers ? 60000.f : 15000.f) || (P->bHers && IsAside(TEXT("pile"), Now))) continue;
		if (Try(P->bHers ? RDWgHers : RDWgPile, FString::Printf(TEXT("pile:%.0f,%.0f"), At.X, At.Y), WildPileSrc(P), At, P->bHers ? 20.f : 4.f)) Best.Thing = P;
	}
	for (const ARDDungeonGenerator::FSceneryUse& U : G->WildSceneryUses)
		if (U.Chunk.IsValid() && FVector::Dist2D(U.At, L) < 15000.f && G->WildSceneryKinds.IsValidIndex(U.Kind) && G->WildSceneryKinds[U.Kind].Uses.IsValidIndex(U.Use) && RDWildRunGives(G->WildSceneryKinds[U.Kind].Uses[U.Use]) && !G->IsWildSceneryUsed(U))
			Try(RDWgUse, FString::Printf(TEXT("use:%d:%d"), U.Id, U.Use), TEXT("scenery:") + G->WildSceneryKinds[U.Kind].Name.ToString(), U.At, 3.f);
	const bool bOpens = G->LockPickers.Contains(G->CurrentHero) || G->LockBreakers.Contains(G->CurrentHero);
	for (const auto& Kv : G->WildChunks)
	{
		ARDWildChunk* Wc = Kv.Value; if (!IsValid(Wc) || Wc->bMaking || !Wc->bNear) continue;
		for (int32 I = 0; I < Wc->Doors.Num(); ++I)
		{
			const ARDWildChunk::FDoor& D = Wc->Doors[I]; if (!D.bBox || !D.Pivot.IsValid() || D.Target > 0.5f || FVector::Dist2D(D.At, L) > 12000.f || (GI && GI->WildKilled.Contains(D.Key))) continue;
			const FString Key = FString::Printf(TEXT("box:%lld"), D.Key); if (WildDone.Contains(Key)) continue;
			if (!G->MechBoxWords29(D.Key).IsEmpty()) { WildDone.Add(Key); WildBoxes.FindOrAdd(TEXT("held by a mechanism"))++; continue; }
			if (!bOpens && G->IsWildBoxLocked14(D.Kind, D.Key)) { WildDone.Add(Key); WildBoxes.FindOrAdd(TEXT("locked, not hers to open"))++; continue; }
			if (Try(RDWgBox, Key, TEXT("box:") + D.Kind.ToString(), D.At, 2.5f)) { Best.Chunk = Wc; Best.Door = I; }
		}
		for (const ARDWildChunk::FStation14& S : Wc->Stations14)
		{
			TArray<FString> P; if (FVector::Dist2D(S.At, L) > 12000.f || IsAside(TEXT("table:") + S.Kind.ToString(), Now) || BestLine(S.Kind, P) < 0) continue;
			if (Try(RDWgStation, FString::Printf(TEXT("table:%s:%.0f,%.0f"), *S.Kind.ToString(), S.At.X, S.At.Y), TEXT("table:") + S.Kind.ToString(), S.At, 3.f)) Best.Station = S.Kind;
		}
	}
	const TMap<int32, ARDDungeonGenerator::FRewardLaid15>* const Laid[3] = { &G->CollectiblesLaid15, &G->MapsLaid15, &G->ChestsLaid15 }; const TCHAR* const Ln[3] = { TEXT("collectible"), TEXT("treasure map"), TEXT("buried chest") };
	for (int32 K = 0; K < 3; ++K) for (const TPair<int32, ARDDungeonGenerator::FRewardLaid15>& P : *Laid[K]) if (FVector::Dist2D(P.Value.At, L) < 15000.f && Try(RDWgReward, FString::Printf(TEXT("%s:%d"), Ln[K], P.Key), Ln[K], P.Value.At, 3.f)) Best.Door = P.Key;
	for (ARDWildAnimal* A : G->WildAnimals)
		if (IsValid(A) && !A->IsDead() && !A->bDormant && G->WildFauna.IsValidIndex(A->Def) && !G->WildFauna[A->Def].Drops.IsEmpty() && FVector::Dist2D(A->BodyCenter(), L) < 6000.f)
			if (Try(RDWgAnimal, FString::Printf(TEXT("animal:%s"), *A->GetName()), TEXT("animal:") + G->WildFauna[A->Def].Name.ToString(), A->BodyCenter(), 0.8f)) Best.Thing = A;
	for (const ARDDungeonGenerator::FRDWildFarmRec& F : G->WildFarms)
		for (const TWeakObjectPtr<ARDTownAnimal>& A : F.Animals)
			if (A.IsValid() && A->CanBeHurt14() && G->TownAnimals.IsValidIndex(A->Def) && FVector::Dist2D(A->BodyCenter14(), L) < 8000.f)
				if (Try(RDWgAnimal, FString::Printf(TEXT("animal:%s"), *A->GetName()), TEXT("animal:") + G->TownAnimals[A->Def].Name.ToString(), A->BodyCenter14(), 1.f)) Best.Thing = A.Get();
	// ---- the world's own lists, ring after ring of cells, until something nearer cannot come
	const FRDWildWorld& W = *G->Wild;
	auto Listed = [&](int32 Of, FIntPoint C0, int32 MaxRing, double CellM)
	{
		for (int32 Rg = 0; Rg <= MaxRing; ++Rg)
		{
			if (Best.Kind != RDWgNone && (Rg - 1) * CellM / 2.5 > Bs) break;
			for (int32 I = -Rg; I <= Rg; ++I)
				for (int32 J = -Rg; J <= Rg; ++J)
				{
					if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) != Rg) continue;
					for (const FRDWildPlace& P : WildCell(Of, C0 + FIntPoint(I, J)))
					{
						FString Src; const float Wt = WildWorth(P, Src); if (Wt <= 0.f || !WildInLand(P.At)) continue;
						if (Try(RDWgPlace, FString::Printf(TEXT("place:%d"), P.Id), Src, FVector(P.At.X * 100.0, P.At.Y * 100.0, W.ToZ(P.H)), Wt)) { Best.Place = P.Name; Best.Near = P.Poi >= 0 ? 600.f : P.Kind == TEXT("village") || P.Site >= 0 ? 2200.f : 1300.f; }
					}
				}
		}
	};
	Listed(0, W.PoiCellOf(Lm.X, Lm.Y), 14, 76.0); Listed(1, W.SceneryCellOf(Lm.X, Lm.Y), 3, 380.0); Listed(2, W.SiteCellOf(Lm.X, Lm.Y), 1, 1580.0); Listed(3, W.PlaceCellOf(Lm.X, Lm.Y), 1, 2000.0);
	{
		TArray<FRDWildPlace> Fs; W.FarmsteadsIn(Lm.X - 1000.0, Lm.Y - 1000.0, Lm.X + 1000.0, Lm.Y + 1000.0, Fs);
		for (const FRDWildPlace& P : Fs) { FString Src; if (WildWorth(P, Src) > 0.f && WildInLand(P.At) && Try(RDWgPlace, FString::Printf(TEXT("place:%d"), P.Id), Src, FVector(P.At.X * 100.0, P.At.Y * 100.0, W.ToZ(P.H)), 1.2f)) { Best.Place = P.Name; Best.Near = 1500.f; } }
	}
	// (on the way along a road: what lies within 200 m of her, three things between two points of the road)
	if (CampWalks35() && Best.Kind != RDWgHers)
	{
		FVector At; FString Key;
		if (CampRoad35(Now, L, Best.Kind != RDWgNone && FVector::Dist2D(Best.At, L) < 20000.f, At, Key)) { Best = FWildGoal(); Best.Kind = RDWgPlace; Best.Key = Key; Best.Src = TEXT("the road"); Best.At = At; Best.Near = 700.f; }
	}
	if (Best.Kind == RDWgNone) return;
	WGoal = Best; const double D = FVector::Dist2D(WGoal.At, L); WGoal.Left = WGoal.Kind == RDWgAnimal ? 40.0 : 35.0 + D / 170.0; bRepath = true;
	if (WGoal.Kind == RDWgPlace) { WildPlace = WGoal.Place.IsEmpty() ? WGoal.Src : WGoal.Place; WildPlaceAt = WGoal.At; }
}

/** a place the long run sends her to (RDRunCampaign35.cpp) */
void URDRunSim::CampGoal35(const FString& Key, const FString& Src, const FVector& At, float Near)
{
	WGoal = FWildGoal(); WGoal.Kind = RDWgPlace; WGoal.Key = Key; WGoal.Src = Src; WGoal.At = At; WGoal.Near = Near; WGoal.Left = 60.0 + FVector::Dist2D(At, Her->GetActorLocation()) / 120.0; bRepath = true;
	WildPlace = Src; WildPlaceAt = At;
}

/** F, when what it names is not one of the things a gatherer leaves alone; what came of it ("" nothing to press at) */
FString URDRunSim::WildPress(double Now, const FVector& L, const FString& Src)
{
	ARDDungeonGenerator* G = Gen.Get(); const FString What = G->DescribeNearest(L, 260.f); if (What.IsEmpty()) return FString();
	if (RDWildRunRefused(What)) { WildPressed.FindOrAdd(TEXT("left: ") + What)++; return TEXT("left"); }
	WatchThings(true); FString From = Src;          // (what came before this F is not of it)
	if (What.StartsWith(TEXT("take")) || What.StartsWith(TEXT("harvest the parts")) || What.StartsWith(TEXT("search the body"))) { float Bd = 260.f; for (const ARDLootPile* P : G->LootPiles) if (IsValid(P)) if (const float D = FVector::Dist2D(P->GetActorLocation(), L); D < Bd) { Bd = D; From = WildPileSrc(P); } }
	const FString Did = G->InteractNearest(L, 260.f); ++WildF; WildPressed.FindOrAdd(Did.IsEmpty() ? TEXT("nothing") : Did)++; WildFrom(From, Now); G->AutoplayNextAct = FMath::Max(G->AutoplayNextAct, (float)Now + 0.4f);
	if (G->IsTownPanelOpen()) G->CloseTownPanel();
	if (Cb->IsCraftingOpen() && !bCrafting) Cb->SetCraftingOpen(false);
	if (!bFinished) WatchThings(true);
	return Did;
}

void URDRunSim::WildWork(double Now, const FVector& L)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const float D = FVector::Dist2D(WGoal.At, L);
	auto Press = [&](float Reach) { if (D > Reach || Now < WGoal.NextTry || C->IsAttacking() || C->IsRolling()) return false; WGoal.NextTry = Now + 1.0; ++WGoal.Tries; return true; };
	auto Tired = [&]() { if (WGoal.Tries > 4) WildDrop(Now, TEXT("does not answer"), 1800.0); };
	switch (WGoal.Kind)
	{
	case RDWgPlace:
		// (there: what the game laid is picked next, one thing after another; the place itself is not gone to again)
		if (D < WGoal.Near) { WildVisits.FindOrAdd(WGoal.Src)++; WildDrop(Now, nullptr, 0.0); }
		break;
	case RDWgHers: case RDWgPile:
		if (!WGoal.Thing.IsValid()) { WildDrop(Now, nullptr, 0.0); break; }
		if (Press(200.f)) WildPress(Now, L, WGoal.Src);
		if (!WGoal.Thing.IsValid()) WildDrop(Now, nullptr, 0.0); else Tired();
		break;
	case RDWgUse:
		if (Press(220.f)) { const FString Did = WildPress(Now, L, WGoal.Src); if (Did == TEXT("scenery")) { WildVisits.FindOrAdd(WGoal.Src)++; WildDrop(Now, nullptr, 0.0); break; } }
		Tired(); break;
	case RDWgReward:
		// (taken: the game's own list has it no more)
		if (Press(180.f)) WildPress(Now, L, WGoal.Src);
		if (!(WGoal.Src == TEXT("collectible") ? G->CollectiblesLaid15 : WGoal.Src == TEXT("treasure map") ? G->MapsLaid15 : G->ChestsLaid15).Contains(WGoal.Door)) { if (WGoal.Tries > 0) WildVisits.FindOrAdd(WGoal.Src)++; WildDrop(Now, nullptr, 0.0); break; }
		Tired(); break;
	case RDWgBox:
	{
		ARDWildChunk* Wc = WGoal.Chunk.Get(); if (!Wc || !Wc->Doors.IsValidIndex(WGoal.Door)) { WildDrop(Now, nullptr, 0.0); break; }
		if (Wc->Doors[WGoal.Door].Target > 0.5f) { WildDrop(Now, nullptr, 0.0); break; }
		const FString Kind = Wc->Doors[WGoal.Door].Kind.ToString(); if (!Press(165.f)) { Tired(); break; }
		const FString Did = WildPress(Now, L, WGoal.Src);
		if (Did == TEXT("container") || Did == TEXT("break")) WildBoxes.FindOrAdd((Did == TEXT("break") ? TEXT("broken: ") : TEXT("opened: ")) + Kind)++;
		else if (Did == TEXT("warn29"))
		{
			// (someone would see or hear it: left alone, or, the job saying so, the second F within two seconds)
			if (!bWildSteal) { WildBoxes.FindOrAdd(TEXT("locked, someone would notice"))++; WildDrop(Now, nullptr, 0.0); break; }
			WGoal.NextTry = Now + 0.5;
		}
		else if (Did == TEXT("pick") || Did == TEXT("picking"))
		{
			WildBoxes.FindOrAdd(TEXT("picked: ") + Kind)++; G->bAutoplay = false; HoldUntil = Now + G->WildPickSeconds14 + 0.4; if (ACharacter* Ch = Cast<ACharacter>(Her.Get())) Ch->GetCharacterMovement()->StopMovementImmediately();
			break;
		}
		else if (Did == TEXT("locked")) { WildBoxes.FindOrAdd(TEXT("locked, not hers to open"))++; WildDrop(Now, nullptr, 0.0); break; }
		if (Wc->Doors.IsValidIndex(WGoal.Door) && Wc->Doors[WGoal.Door].Target > 0.5f) WildDrop(Now, nullptr, 0.0); else Tired();
		break;
	}
	case RDWgAnimal: WildHunt(Now, L); break;
	case RDWgStation:
		if (D < 210.f && !FoeNear(900.f) && !C->IsAttacking() && !C->IsRolling())
		{
			FVector At; FName Kind; if (!G->WildStationNear14(L, At, Kind) || Kind != WGoal.Station) { if (Now >= WGoal.NextTry) { WGoal.NextTry = Now + 1.0; ++WGoal.Tries; } Tired(); break; }
			const FName St = WGoal.Station; Aside.Add(TEXT("table:") + St.ToString(), { Now + 300.0, 1 }); WildDrop(Now, nullptr, 0.0); WildCraft(Now, St);
		}
		break;
	default: break;
	}
}

/** a station's panel opened as F opens it; CraftTick makes what she wants of it */
void URDRunSim::WildCraft(double Now, FName Station)
{
	ARDDungeonGenerator* G = Gen.Get(); WatchThings(true); if (ACharacter* Ch = Cast<ACharacter>(Her.Get())) Ch->GetCharacterMovement()->StopMovementImmediately();
	bCrafting = true; CraftAt = Station; CraftActs = 0; NextCraft = Now + 0.3; G->bAutoplay = false; Feature(TEXT("station"), Station.IsNone() ? FString(TEXT("Anvil")) : Station.ToString()); G->OpenStation14(Station);
}

/** an animal: up to it by the straight way, a blow or a bolt whenever one is ready; its things lie by it as a harvest and are picked as a pile */
void URDRunSim::WildHunt(double Now, const FVector& L)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); ARDWildAnimal* W = Cast<ARDWildAnimal>(WGoal.Thing.Get()); ARDTownAnimal* T = Cast<ARDTownAnimal>(WGoal.Thing.Get());
	if ((!W && !T) || (W && W->IsDead()) || (T && T->IsDead14())) { if (W || T) WildVisits.FindOrAdd(WGoal.Src)++; WildDrop(Now, nullptr, 0.0); return; }
	const FVector At = W ? W->BodyCenter() : T->BodyCenter14(); const float Rad = W ? W->BodyRadius() : T->BodyRadius14(), D = FVector::Dist2D(At, L);
	if (Now >= WGoal.NextWay) { WGoal.NextWay = Now + 0.5; if (FVector::Dist2D(At, WGoal.At) > 100.f || D < 900.f) { WGoal.At = At; if (D < 1500.f) G->AutoplayPath = { At }; else bRepath = true; } }
	if (C->IsAttacking() || C->IsRolling() || FMath::Abs(At.Z - L.Z) > 220.f) return;
	int32 Pick = -1; float Bd = -1.f, Reach = 0.f;
	for (int32 I = 0; I < G->Weapons.Num(); ++I)
	{
		const FRDWeaponDef& X = G->Weapons[I]; if (X.bScroll || X.Attacks.Num() == 0 || C->GetMana() < X.ManaCost || C->GetCooldownLeft(I) > 0.f) continue;
		if (X.bSpell && !X.BoltMesh && !(G->Spells.IsValidIndex(X.SpellIndex) && G->Spells[X.SpellIndex].Kind == ERDSpellKind::Bolt)) continue;
		const float Rg = X.bSpell ? FMath::Min(X.BoltRange > 0.f ? X.BoltRange * 0.8f : X.Reach, 2500.f) : X.Reach * 0.8f + Rad; Reach = FMath::Max(Reach, Rg); if (Rg < D) continue;
		if (const float Dm = C->GetDamageOf(I); Dm > Bd) { Bd = Dm; Pick = I; }
	}
	if (Pick < 0) return;
	Her->SetActorRotation(FRotator(0.f, (At - L).Rotation().Yaw, 0.f)); if (C->StartAttackWith(Pick)) WildFrom(WGoal.Src, Now);
}

// ================================================================================================ a town's stations
/** by the map to the nearest town she knows, when a station there would make something of hers (a recipe never made, stock, worn gear) */
bool URDRunSim::WildToTown(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); const FVector2D P = RDWildRunM(Her->GetActorLocation()); bool bWants = false; TArray<FString> Ln;
	for (const FName St : { FName(NAME_None), FName(TEXT("Forge")), FName(TEXT("Alchemist")), FName(TEXT("Librarian")), FName(TEXT("Oven")) }) if (BestLine(St, Ln) >= 0 && WantLine(Ln) >= 2) { bWants = true; break; }
	if (!bWants) return false;
	int32 Best = 0; double Bd = 1e18; for (int32 I = 0; I < G->Wild->Towns.Num(); ++I) if (I == 0 || G->WildFound.Contains(FRDWildWorld::TownIdBase + I)) if (const double D = FVector2D::Distance(P, G->Wild->Towns[I].Site); D < Bd) { Bd = D; Best = I; }
	WildBackTo = P; Cb->BreakOffMoves(); if (!G->TravelToTown16(G->Wild->Towns[Best].Name)) return false;
	const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("why"), TEXT("to a town's stations, by the map")); O->SetStringField(TEXT("town"), G->Wild->Towns[Best].Name); O->SetNumberField(TEXT("km"), RDWildRunRnd(Bd / 1000.0)); Emit(TEXT("travel"), O, true); ++WildMoves;
	WildLanded(Now); WildTown = 1; WildWait = Now + 3.0; WildTownT = Now; WildSt.Reset(); return true;
}

/** 1: waits for the town; 2: walks to the next station; 3: works there; 9: back */
void URDRunSim::WildTowns(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); ARDSection* S = G->GetSection(FIntPoint::ZeroValue); TArray<FString> Ln;
	G->AutoplayGoal = RDWildRunFar; if (G->AutoplayPath.Num() == 0) G->AutoplayPath = { L };
	if (WildTown != 9 && Now - WildTownT > 420.0) WildTown = 9;
	if (WildTown == 1)
	{
		if (Now < WildWait || G->bTownLoading || !S || S->IsBuilding()) return;
		for (const TPair<FName, FVector>& X : StationsOf(S))
		{
			const int32 Had = WildSt.IndexOfByPredicate([&X](const TPair<FName, FVector>& Y) { return Y.Key == X.Key; });
			if (Had == INDEX_NONE) WildSt.Add(X); else if (FVector::Dist2D(X.Value, L) < FVector::Dist2D(WildSt[Had].Value, L)) WildSt[Had] = X;
		}
		TArray<FString> Ns; for (const TPair<FName, FVector>& X : WildSt) Ns.Add(X.Key.IsNone() ? FString(TEXT("Anvil")) : X.Key.ToString());
		const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("town"), G->TownName); O->SetStringField(TEXT("stations"), FString::Join(Ns, TEXT(", "))); Emit(TEXT("town"), O, true);
		WildTown = 2; WildStT = 0.0; return;
	}
	if (WildTown == 2)
	{
		while (WildSt.Num() > 0 && WildStT <= 0.0 && BestLine(WildSt[0].Key, Ln) < 0) WildSt.RemoveAt(0);
		if (WildSt.Num() == 0 || !S) { WildTown = 9; return; }
		const FVector At = WildSt[0].Value; const float D = FVector::Dist2D(At, L);
		if (D < 210.f && !C->IsAttacking()) { const FName St = WildSt[0].Key; WildSt.RemoveAt(0); WildStT = 0.0; MovedT = Now; WildCraft(Now, St); return; }
		if (WildStT <= 0.0) { WildStT = Now; bRepath = true; }
		if (bRepath || (G->AutoplayPath.Num() == 1 && FVector::Dist2D(G->AutoplayPath[0], L) < 90.f))
		{
			bRepath = false; FGoal Gl; Gl.At = At; Gl.Sec = S->Coord; TArray<FVector> P;
			if (PathTo(S, L, Gl, P)) G->AutoplayPath = P; else WildStT = FMath::Min(WildStT, Now - 1000.0);
		}
		if (Now - WildStT > 100.0)
		{
			// (not reached on foot in a hundred seconds: beside it, and that is said; from there not either: left)
			const int32 Rm = S->RoomAt(At); TArray<FVector> F; if (Rm >= 0) F = S->GetRoomFreeTiles(Rm); F.StableSort([&At](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, At) < FVector::DistSquared2D(B, At); });
			if (WildStPut == WildSt[0].Key.ToString() || F.Num() == 0) { WildSt.RemoveAt(0); WildStT = 0.0; WildMissed.FindOrAdd(TEXT("a town's station"))++; return; }
			WildStPut = WildSt[0].Key.ToString(); WildStT = Now - 80.0; ++Rescues; ++TierRescues; const TSharedRef<FJsonObject> O = RDWildRunLine(); O->SetStringField(TEXT("why"), TEXT("a town's station not reached on foot")); O->SetStringField(TEXT("goal"), WildStPut); O->SetNumberField(TEXT("moved_m"), RDWildRunRnd(FVector::Dist2D(L, F[0]) / 100.0)); Emit(TEXT("rescue"), O, true);
			if (ACharacter* Ch = Cast<ACharacter>(Her.Get())) { C->BreakOffMoves(); Ch->SetActorLocation(F[0] + FVector(0.f, 0.f, Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f), false, nullptr, ETeleportType::TeleportPhysics); Ch->GetCharacterMovement()->StopMovementImmediately(); C->ForgetFall(); }
			MovedAt = F[0]; MovedT = Now; WildLast = F[0]; bRepath = true;
		}
		return;
	}
	// ---- done: the run's end, or back to where she was
	WildTown = 0; WildStPut.Reset(); WildGainT = Now;
	if (Now - WildT0 > WildMinutes * 60.0) { EndRun(TEXT("time")); return; }
	const FVector2D Back = WildBackTo; if (!WildMove(Now, TEXT("back from the town, by the map"), &Back) && !WildMove(Now, TEXT("back from the town, another place"))) EndRun(TEXT("no more of this land"));
}
